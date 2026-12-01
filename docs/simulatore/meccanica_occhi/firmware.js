// Stessa logica di EyeD85_mostro / EyeD85_mandibola (firmware/), portata in JS. Usa log(testo, mostro) definita dalla pagina.
// ================= configurazione (da config.h) =================
const CAL = {
  1: { X: [54, 90, 139], Y: [10, 45, 80], L: [90, 170], R: [90, 10] },
  2: { X: [40, 80, 120], Y: [10, 45, 80], L: [90, 170], R: [80, 10] },
};
const BASE = {
  RANGE_X: 1, RANGE_Y: 1, EXTREME_PROB: 0.40,
  LID_GUARD_MARGIN: 0.05, LID_GUARD_MIN_OPEN: 0.10,
  LID_GUARD_MAP: [[88,88,88,88,88,88],[100,100,100,100,100,88],[100,100,100,100,97,75],[100,100,100,100,86,64],
    [100,100,100,92,75,53],[100,98,91,81,64,42],[92,86,80,69,52,30],[80,75,69,58,41,19],[69,64,58,47,30,6],
    [58,53,45,36,17,-4],[47,41,34,23,5,-12]],
  LID_OPEN_REST: 0.95, LID_LOOK_DOWN: 0.50, LID_LOOK_UP: 0.10, LID_REST_MIN: 0.30,
  FIX_MIN_MS: 250, FIX_MAX_MS: 1600, SACCADE_BASE_MS: 120, SACCADE_PER_UNIT: 180,
  NEW_POINT_PROB: 0.80, GLANCE_PROB: 0.10,
  BLINK_CLOSE_MS: 110, BLINK_HOLD_MS: 50, BLINK_OPEN_MS: 190, WINK_HOLD_MS: 450,
  SPEED_SCALE: 1, FIXED_MOOD: 1,
  JAW_CLOSED: 10, JAW_OPEN: 60, JAW_MAX_TRAVEL: 90, JAW_EVENT_MIN_MS: 2500, JAW_EVENT_MAX_MS: 9000,
  JAW_FULL_MS: 220, JAW_REST: 0, JAW_SYNC_EYES: 1,
};
const SKETCH = {
  mandibola: { BLINK_MIN_MS: 1500, BLINK_MAX_MS: 4500, DOUBLE_BLINK_PROB: 0.15, BLINK_AFTER_BIG: 0.35, WINK_PROB: 0.08,
    MICRO_AMP: 0.05, MOSTRO: false },
  mostro: { BLINK_MIN_MS: 3500, BLINK_MAX_MS: 9000, DOUBLE_BLINK_PROB: 0.05, BLINK_AFTER_BIG: 0.10, WINK_PROB: 0.04,
    MICRO_AMP: 0, MOSTRO: true,
    TREMOR_MIN_MS: 3000, TREMOR_MAX_MS: 10000, TREMOR_AMP_MIN: 0.25, TREMOR_AMP_MAX: 0.45,
    TREMOR_HALF_MIN_MS: 70, TREMOR_HALF_MAX_MS: 110, TREMOR_HALF_MIN: 6, TREMOR_HALF_MAX: 16,
    SCATTI_PROB: 0.15, SCATTI_MIN: 2, SCATTI_MAX: 5, SCATTI_AMP_MIN: 0.50, SCATTI_AMP_MAX: 0.90,
    SCATTI_MOVE_MS: 110, SCATTI_HOLD_MIN_MS: 60, SCATTI_HOLD_MAX_MS: 220 },
};
const MOODS = [
  { name: "calmo", fix: 1.3, speed: 0.85, range: 0.85, blink: 1.20, lid: 0.00 },
  { name: "curioso", fix: 1.0, speed: 1.00, range: 1.00, blink: 1.00, lid: 0.05 },
  { name: "agitato", fix: 0.45, speed: 1.25, range: 1.00, blink: 0.60, lid: 0.10 },
  { name: "assonnato", fix: 1.6, speed: 0.65, range: 0.75, blink: 1.60, lid: -0.35 },
];
const JAW_W = [[10,10,20,40,20],[25,20,10,25,20],[40,30,0,10,20],[5,5,70,10,10]];
const JAW_FREQ = [1.4, 1.0, 0.6, 1.8];
const JAW_NAMES = ["morso", "ruggito", "sbadiglio", "borbottio", "scatto"];
let C, cal, cornerOn = true;

// ================= utilita' =================
const rnd = (a, b) => a + Math.floor(Math.random() * (b - a));          // random(a,b) di Arduino
const frand = (a, b) => a + (b - a) * Math.random();
const chance = p => Math.random() < p;
const clamp = (v, lo, hi) => v < lo ? lo : (v > hi ? hi : v);
const easeOut = t => { t = 1 - t; return 1 - t * t * t; };
const easeInOut = t => t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2;
class Move {
  constructor() { this.from = 0; this.to = 0; this.cur = 0; this.t0 = 0; this.dur = 0; this.smooth = false; }
  go(target, ms, sm, now) { this.from = this.cur; this.to = target; this.t0 = now; this.dur = Math.max(0, Math.round(ms)); this.smooth = sm; if (!this.dur) this.cur = target; }
  done(now) { return this.dur === 0 || now - this.t0 >= this.dur; }
  update(now) { if (this.done(now)) { this.cur = this.to; return; } const t = (now - this.t0) / this.dur;
    this.cur = this.from + (this.to - this.from) * (this.smooth ? easeInOut(t) : easeOut(t)); }
}
const axisDeg = (c, v) => { v = clamp(v, -1, 1); return v >= 0 ? c[1] + (c[2] - c[1]) * v : c[1] + (c[1] - c[0]) * v; };
const degAxis = (c, d) => { const up = c[2] - c[1], dn = c[1] - c[0]; const s = d - c[1];
  return (Math.sign(s) === Math.sign(up) || s === 0) ? s / up : s / dn; };
const lidDeg = (c, v) => c[0] + (c[1] - c[0]) * clamp(v, 0, 1);
const degLid = (c, d) => (d - c[0]) / (c[1] - c[0]);
const jawClampDeg = d => clamp(d, C.JAW_CLOSED - C.JAW_MAX_TRAVEL, C.JAW_CLOSED + C.JAW_MAX_TRAVEL);
const jawDeg = v => jawClampDeg(C.JAW_CLOSED + (C.JAW_OPEN - C.JAW_CLOSED) * clamp(v, 0, 1));

// ================= stato (come nel .ino) =================
let S;
function resetState() {
  S = {
    now: 0, mode: "random", mood: C.FIXED_MOOD,
    gazeX: new Move(), gazeY: new Move(), lid: new Move(), jaw: new Move(),
    fixX: 0, fixY: 0, microX: 0, microY: 0, lidLevel: C.LID_OPEN_REST, holdX: 0, holdY: 0, holdJaw: C.JAW_CLOSED,
    blinkPhase: 0, blinksPending: 0, blinkMask: 3, lastWink: 2, blinkHoldUntil: 0,
    nextGazeAt: rnd(300, 1500), nextMicroAt: 0, nextBlinkAt: 0,
    jawSteps: [], jawI: 0, jawAct: 0, jawDemo: 0, jawBusy: false, jawMoving: false, jawEyes: 0, jawHoldUntil: 0, nextJawAt: rnd(2000, 5000),
    tremX: 0, tremAmp: 0, tremSign: 1, tremN: 0, tremHalf: 70, tremNextAt: 0, nextTremorAt: 0,
    scattiN: 0, scattiAmp: 0, scattiSide: 1, scattiBackX: 0, scattiNextAt: 0,
    cmd: { x: 0, y: 0, l: 0, r: 0, j: 0 }, act: null, cx: 0, cy: 0,
  };
  scheduleBlink(0);
  if (C.MOSTRO) scheduleTremor(0);
  const cmd = degreesFor(0, 0, S.lidLevel, S.lidLevel, jawDeg(C.JAW_REST));
  S.cmd = cmd; S.act = { ...cmd };
}

// ---------- palpebre ----------
function lidRest() {
  const y = S.gazeY.cur + S.microY;
  const follow = y < 0 ? C.LID_LOOK_DOWN * y : C.LID_LOOK_UP * y;
  const jawFx = S.jawEyes > 0 ? 0.30 : (S.jawEyes < 0 ? -0.45 : 0);
  return clamp(C.LID_OPEN_REST + MOODS[S.mood].lid + follow + C.JAW_SYNC_EYES * jawFx, C.LID_REST_MIN, 1);
}
const fixationMs = () => Math.round(clamp(frand(C.FIX_MIN_MS, C.FIX_MAX_MS) * MOODS[S.mood].fix, 150, 12000));
function scheduleBlink(now) { S.nextBlinkAt = now + Math.round(frand(C.BLINK_MIN_MS, C.BLINK_MAX_MS) * MOODS[S.mood].blink); }
function startBlink(now, allowDouble, mask) {
  if (S.blinkPhase) return;
  S.blinkMask = mask;
  S.blinksPending = (allowDouble && mask === 3 && chance(C.DOUBLE_BLINK_PROB)) ? 1 : 0;
  S.blinkPhase = 1; S.lid.cur = S.lidLevel;
  S.lid.go(0, C.BLINK_CLOSE_MS / C.SPEED_SCALE, false, now);
  log(mask === 3 ? "battito" : "occhiolino " + (mask === 1 ? "sinistro" : "destro"));
}
function updateBlink(now) {
  const roar = S.jawEyes > 0 && C.JAW_SYNC_EYES > 0;
  if (S.blinkPhase === 1 && S.lid.done(now)) {
    let hold = S.blinkMask === 3 ? C.BLINK_HOLD_MS : C.WINK_HOLD_MS;
    if (S.mood === 3) hold *= frand(3, 12);
    if (roar) hold = 0;
    S.blinkHoldUntil = now + hold; S.blinkPhase = 2;
  } else if (S.blinkPhase === 2 && now >= S.blinkHoldUntil) {
    S.lid.go(S.lidLevel, C.BLINK_OPEN_MS / (MOODS[S.mood].speed * C.SPEED_SCALE), true, now); S.blinkPhase = 3;
  } else if (S.blinkPhase === 3) {
    S.lid.to = S.lidLevel;
    if (S.lid.done(now)) {
      if (S.blinksPending && !roar) { S.blinksPending--; S.blinkPhase = 0; startBlink(now, false, 3); }
      else { S.blinkPhase = 0; scheduleBlink(now); }
    }
  }
  S.lid.update(now);
}

// ---------- mostro: tremito e scatti ----------
function scheduleTremor(now) { S.nextTremorAt = now + rnd(C.TREMOR_MIN_MS, C.TREMOR_MAX_MS); }
function startTremor(now) {
  S.tremN = rnd(C.TREMOR_HALF_MIN, C.TREMOR_HALF_MAX + 1); S.tremAmp = frand(C.TREMOR_AMP_MIN, C.TREMOR_AMP_MAX);
  S.tremHalf = rnd(C.TREMOR_HALF_MIN_MS, C.TREMOR_HALF_MAX_MS + 1); S.tremSign = chance(0.5) ? 1 : -1;
  S.tremNextAt = now; S.microX = S.microY = 0;
  log(`tremito (±${S.tremAmp.toFixed(2)}, ${S.tremN} mezze da ${S.tremHalf} ms)`, true);
}
function updateTremor(now) {
  if (!S.tremN || now < S.tremNextAt) return;
  S.tremN--; S.tremX = S.tremN ? S.tremSign * S.tremAmp : 0; S.tremSign = -S.tremSign; S.tremNextAt = now + S.tremHalf;
  if (!S.tremN) scheduleTremor(now);
}
function startScatti(now) {
  S.gazeX.cur += S.microX; S.gazeY.cur += S.microY; S.microX = S.microY = 0;
  S.gazeY.go(S.gazeY.cur, 0, false, now);
  S.scattiN = rnd(C.SCATTI_MIN, C.SCATTI_MAX + 1); S.scattiAmp = frand(C.SCATTI_AMP_MIN, C.SCATTI_AMP_MAX) * C.RANGE_X;
  S.scattiSide = S.gazeX.cur > 0 ? -1 : 1; S.scattiBackX = S.gazeX.cur; S.scattiNextAt = now;
  log(`scatti (${S.scattiN} fino a ±${S.scattiAmp.toFixed(2)})`, true);
}
function updateScatti(now) {
  if (!S.scattiN || !S.gazeX.done(now) || now < S.scattiNextAt) return;
  S.scattiN--;
  const tx = S.scattiN ? S.scattiSide * S.scattiAmp : S.scattiBackX;
  S.scattiSide = -S.scattiSide;
  const d = Math.round(C.SCATTI_MOVE_MS / C.SPEED_SCALE);
  S.gazeX.go(tx, d, false, now);
  S.scattiNextAt = now + d + rnd(C.SCATTI_HOLD_MIN_MS, C.SCATTI_HOLD_MAX_MS + 1);
  if (!S.scattiN) { S.fixX = tx; S.nextGazeAt = S.scattiNextAt + fixationMs(); S.nextMicroAt = S.scattiNextAt; }
}

// ---------- sguardo ----------
function pickGaze(now) {
  if (C.MOSTRO && chance(C.SCATTI_PROB)) { startScatti(now); return; }
  const M = MOODS[S.mood]; const rx = C.RANGE_X * M.range, ry = C.RANGE_Y * M.range; let tx, ty;
  if (chance(0.05)) { tx = frand(-0.1, 0.1); ty = frand(-0.1, 0.1); }
  else if (chance(C.EXTREME_PROB)) { tx = (chance(0.5) ? rx : -rx) * frand(0.75, 1); ty = chance(0.5) ? (chance(0.5) ? ry : -ry) * frand(0.6, 1) : frand(-ry, ry); }
  else if (chance(C.NEW_POINT_PROB)) { tx = frand(-rx, rx); ty = frand(-ry, ry); }
  else { tx = S.fixX + frand(-0.3, 0.3); ty = S.fixY + frand(-0.25, 0.25); }
  tx = clamp(tx, -C.RANGE_X, C.RANGE_X); ty = clamp(ty, -C.RANGE_Y, C.RANGE_Y);
  S.gazeX.cur += S.microX; S.gazeY.cur += S.microY; S.microX = S.microY = 0;
  const dist = Math.hypot(tx - S.gazeX.cur, ty - S.gazeY.cur);
  let dur = Math.round((C.SACCADE_BASE_MS + C.SACCADE_PER_UNIT * dist) / (M.speed * C.SPEED_SCALE));
  const glance = chance(C.GLANCE_PROB); if (glance) dur = Math.round(dur * frand(3, 6));
  S.gazeX.go(tx, dur, glance, now); S.gazeY.go(ty, dur, glance, now);
  S.fixX = tx; S.fixY = ty; S.nextGazeAt = now + dur + fixationMs(); S.nextMicroAt = now + dur + rnd(150, 500);
  const roar = S.jawEyes > 0 && C.JAW_SYNC_EYES > 0;
  if (dist > 0.6 && !glance && !roar && chance(C.BLINK_AFTER_BIG)) startBlink(now, true, 3);
}

// ---------- guardia palpebre + uscita ----------
function lidGuardAt(x, y) {   // apertura massima palpebre senza collisioni (tabella LID_GUARD_MAP)
  if (!cornerOn) return 1;
  const M = C.LID_GUARD_MAP, dx = Math.abs(axisDeg(cal.X, x) - cal.X[1]), dy = (axisDeg(cal.Y, y) - cal.Y[1]) * (cal.Y[2] >= cal.Y[1] ? 1 : -1);
  const c = clamp(dx / 10, 0, 5), r = clamp((35 - dy) / 7, 0, 10), c0 = c >= 5 ? 4 : Math.floor(c), r0 = r >= 10 ? 9 : Math.floor(r);
  const fc = c - c0, fr = r - r0;
  const a = M[r0][c0] + (M[r0][c0 + 1] - M[r0][c0]) * fc, b = M[r0 + 1][c0] + (M[r0 + 1][c0 + 1] - M[r0 + 1][c0]) * fc;
  const v = (a + (b - a) * fr) / 100;
  return v >= 0.999 ? 1 : v - C.LID_GUARD_MARGIN;
}
function guardClip(x, y) {
  x = clamp(x, -1, 1); y = clamp(y, -1, 1);
  if (lidGuardAt(x, y) >= C.LID_GUARD_MIN_OPEN) return [x, y];
  let lo = 0, hi = 1;
  for (let i = 0; i < 10; i++) { const m = (lo + hi) / 2; if (lidGuardAt(x * m, y * m) >= C.LID_GUARD_MIN_OPEN) lo = m; else hi = m; }
  return [x * lo, y * lo];
}
const cornerClip = guardClip;
function degreesFor(x, y, l, r, jd, ax = x, ay = y) {
  [x, y] = guardClip(x, y); [ax, ay] = guardClip(ax, ay);
  let lidMax = Math.min(lidGuardAt(x, y), lidGuardAt(ax, ay));
  if (C.MOSTRO && S.tremN) {
    const p = guardClip(S.gazeX.cur + S.tremAmp, S.gazeY.cur), m = guardClip(S.gazeX.cur - S.tremAmp, S.gazeY.cur);
    lidMax = Math.min(lidMax, lidGuardAt(...p), lidGuardAt(...m));
  }
  l = Math.min(l, lidMax); r = Math.min(r, lidMax);
  S.cx = x; S.cy = y;
  return { x: clamp(axisDeg(cal.X, x), 0, 180), y: clamp(axisDeg(cal.Y, y), 0, 180),
           l: clamp(lidDeg(cal.L, l), 0, 180), r: clamp(lidDeg(cal.R, r), 0, 180), j: clamp(jd, 0, 180) };
}

// ---------- mandibola ----------
function jawAdd(steps, to, want, smooth, hold) {
  to = clamp(to, 0, 1); const from = steps.length ? steps[steps.length - 1].to : S.jaw.cur;
  let ms = Math.round(want / (MOODS[S.mood].speed * C.SPEED_SCALE)); const minMs = Math.round(Math.abs(to - from) * C.JAW_FULL_MS);
  if (ms < minMs) ms = minMs; steps.push({ to, ms, smooth, hold: Math.round(hold) });
}
function startJaw(now, act) {
  if (act < 0) { const w = JAW_W[S.mood]; let r = rnd(0, w.reduce((a, b) => a + b, 0)); act = 0;
    for (let i = 0; i < 5; i++) { if (r < w[i]) { act = i; break; } r -= w[i]; } }
  const st = []; S.jawEyes = 0; const rest = C.JAW_REST;
  if (act === 0) { const n = 1 + rnd(0, S.mood === 2 ? 5 : 2);
    for (let i = 0; i < n; i++) { jawAdd(st, frand(n > 2 ? 0.30 : 0.50, 1), 130, false, rnd(30, 110)); jawAdd(st, rest, 100, false, rnd(50, n > 2 ? 90 : 220)); } }
  else if (act === 1) { S.jawEyes = 1; S.blinksPending = 0; if (S.blinkPhase === 2) S.blinkHoldUntil = now;
    jawAdd(st, frand(0.92, 1), 380, true, rnd(80, 200)); const n = 4 + rnd(0, 7);
    for (let i = 0; i < n; i++) jawAdd(st, frand(0.84, 1), rnd(70, 140), false, 0);
    st[st.length - 1].hold = rnd(300, 1200); jawAdd(st, rest, 650, true, 0); }
  else if (act === 2) { S.jawEyes = -1; jawAdd(st, frand(0.80, 1), rnd(900, 1600), true, rnd(700, 2000)); jawAdd(st, rest, rnd(900, 1500), true, 0); }
  else if (act === 3) { const n = 3 + rnd(0, 7);
    for (let i = 0; i < n; i++) { jawAdd(st, frand(0.12, 0.45), rnd(90, 200), false, rnd(0, 60)); jawAdd(st, frand(0, 0.08), rnd(80, 160), false, rnd(0, 120)); }
    jawAdd(st, rest, 150, false, 0); }
  else { act = 4; const n = chance(0.35) ? 2 : 1;
    for (let i = 0; i < n; i++) { jawAdd(st, frand(0.20, 0.50), 90, false, rnd(30, 90)); jawAdd(st, rest, 90, false, rnd(60, 150)); } }
  S.jawSteps = st; S.jawI = 0; S.jawAct = act; S.jawBusy = true; S.jawMoving = true;
  S.jaw.go(st[0].to, st[0].ms, st[0].smooth, now);
  log("mandibola: " + JAW_NAMES[act]);
}
function scheduleJaw(now) { S.nextJawAt = now + Math.round(frand(C.JAW_EVENT_MIN_MS, C.JAW_EVENT_MAX_MS) * JAW_FREQ[S.mood]); }
function updateJaw(now) {
  if (S.jawBusy) {
    if (S.jawMoving) { if (S.jaw.done(now)) { S.jawHoldUntil = now + S.jawSteps[S.jawI].hold; S.jawMoving = false; } }
    else if (now >= S.jawHoldUntil) {
      if (++S.jawI < S.jawSteps.length) { const s = S.jawSteps[S.jawI]; S.jaw.go(s.to, s.ms, s.smooth, now); S.jawMoving = true; }
      else { S.jawBusy = false; const big = S.jawAct === 1 || S.jawAct === 2; S.jawEyes = 0;
        if (S.jawDemo) S.nextJawAt = now + 1200; else scheduleJaw(now);
        if (big && C.JAW_SYNC_EYES > 0 && chance(0.6)) startBlink(now, false, 3); }
    }
  } else if (now >= S.nextJawAt) {
    if (S.jawDemo) { const a = S.jawDemo - 1; S.jawDemo = S.jawDemo < 5 ? S.jawDemo + 1 : 0; startJaw(now, a); }
    else startJaw(now, -1);
  }
  S.jaw.update(now);
}

// ---------- passo da 10 ms (update() del firmware) ----------
function step(now) {
  if (S.mode === "hold") { S.cmd = degreesFor(S.holdX, S.holdY, 1, 1, jawClampDeg(S.holdJaw)); return; }
  const weird = S.tremN || S.scattiN;
  if (!weird && S.gazeX.done(now) && now >= S.nextGazeAt) pickGaze(now);
  if (C.MOSTRO) { updateScatti(now); }
  S.gazeX.update(now); S.gazeY.update(now);
  if (C.MOSTRO) { if (!weird && S.gazeX.done(now) && now >= S.nextTremorAt) startTremor(now); updateTremor(now); }
  if (C.MICRO_AMP > 0 && !S.tremN && !S.scattiN && S.gazeX.done(now) && now >= S.nextMicroAt) {
    S.microX = frand(-C.MICRO_AMP, C.MICRO_AMP); S.microY = frand(-C.MICRO_AMP, C.MICRO_AMP) * 0.7; S.nextMicroAt = now + rnd(200, 700);
  }
  updateJaw(now);
  const roar = S.jawEyes > 0 && C.JAW_SYNC_EYES > 0;
  if (!S.blinkPhase && !roar && now >= S.nextBlinkAt) {
    let mask = 3; if (chance(C.WINK_PROB)) mask = chance(0.5) ? 1 : 2; startBlink(now, true, mask);
  }
  S.lidLevel += (lidRest() - S.lidLevel) * 0.1;
  updateBlink(now);
  const lidL = (S.blinkPhase && (S.blinkMask & 1)) ? S.lid.cur : S.lidLevel;
  const lidR = (S.blinkPhase && (S.blinkMask & 2)) ? S.lid.cur : S.lidLevel;
  S.cmd = degreesFor(S.gazeX.cur + S.microX + S.tremX, S.gazeY.cur + S.microY, lidL, lidR, jawDeg(S.jaw.cur), S.gazeX.to, S.gazeY.to);
}

// ---------- servo simulati (velocita' massima) ----------
let eyeSpeed = 420; const JAW_SPEED = 375;   // DS3225: 0.16 s / 60 gradi
function servoFollow(dtMs) {
  const k = (s) => s * dtMs / 1000;
  for (const key of ["x", "y", "l", "r", "j"]) {
    const max = k(key === "j" ? JAW_SPEED : eyeSpeed);
    const d = S.cmd[key] - S.act[key]; S.act[key] += clamp(d, -max, max);
  }
}

