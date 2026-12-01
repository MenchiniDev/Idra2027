// =====================================================================
//  EyeD85_mostro — occhi EyeMech D85 + MANDIBOLA, movimenti MOSTRUOSI
// =====================================================================
//  Come EyeD85_mandibola (stessa taratura e angoli tagliati) ma "mostro":
//  sbatte poco le palpebre, ogni tanto la X trema veloce sinistra/destra di
//  poco (tremito) e a volte lo sguardo scatta piu' volte da un lato
//  all'altro (scatti). Parametri MOSTRO in config.h; comandi in piu':
//    t   tremito adesso          k   scatti adesso
// ---------------------------------------------------------------------
//  Identico a EyeD85_random per gli occhi, piu' la mandibola (servo DS3225
//  da 25 kg sul canale 0 della stessa PCA9685) che si muove anche lei a
//  caso: morsi (a volte a raffica, denti che battono), ruggiti (bocca
//  spalancata che trema), sbadigli lenti, borbottii (tante piccole
//  aperture, come se parlasse), scatti. Quali e quanto spesso dipende
//  dall'umore; col ruggito gli occhi si sgranano, con lo sbadiglio le
//  palpebre calano (JAW_SYNC_EYES in config.h).
//
//  Scheda: ESP8266 (ESP-12F, NodeMCU/Wemos D1 mini) o ESP32 (DevKit) con una
//  PCA9685 su I2C. 4 servo: X e Y muovono insieme i due bulbi, ogni occhio
//  ha il suo servo palpebre (superiore + inferiore insieme); 1 servo mandibola.
//  Taratura e range in config.h (occhi: valori trovati con EyeD85_zero).
//
//  Comportamento (come EyeNode_random, per una sola testa, ma "teatrale":
//  usa tutta la corsa tarata e guarda spesso verso bordi e angoli):
//    fissazione di un punto con micro-movimenti -> saccade verso un nuovo
//    punto (a volte uno spostamento lento di scansione); le palpebre
//    seguono lo sguardo (guardando in basso si abbassano); battiti di
//    ciglia casuali, a volte doppi, spesso dopo un grande spostamento,
//    ogni tanto un occhiolino; "umore" che cambia ogni 1-4 minuti
//    (calmo, curioso, agitato, assonnato).
//
//  Seriale 115200, comandi di una lettera:
//    c   sguardo al centro tarato, palpebre tutte aperte (verifica taratura)
//    1-9 sguardo fermo a un estremo della taratura, come sul tastierino
//        numerico visto da chi guarda gli occhi: 6 = tutto a destra,
//        4 = a sinistra, 8 = in alto, 2 = in basso, 7 9 1 3 = angoli,
//        5 = centro; palpebre tutte aperte
//    r   riprende il movimento casuale
//    b   battito di ciglia
//    w   occhiolino (alterna sinistra/destra)
//    m   mandibola: un'azione a caso adesso
//    n   mandibola: le 5 azioni una dopo l'altra (morso, ruggito,
//        sbadiglio, borbottio, scatto), per vederle
//    m45 TARATURA: mandibola ferma a 45 gradi (decimali ammessi; occhi al
//        centro, palpebre aperte); 'r' per ripartire
//    s   stato
//
//  Librerie: solo Wire (inclusa nel core).
// =====================================================================
#include <Wire.h>
#include <math.h>
#if defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif
#if defined(ESP32) && !defined(LED_BUILTIN)
  #define LED_BUILTIN 2                      // ESP32 DevKit: LED blu sul GPIO2
#endif
#include "config.h"

const uint16_t UPDATE_MS = 10;
const uint8_t LID_L = 1, LID_R = 2, LID_BOTH = 3;    // maschera delle palpebre che sbattono

enum Mode { MODE_RANDOM, MODE_HOLD };

// ----------------------------------------------------------- utilita'
static float frand(float a, float b) { return a + (b - a) * (random(0, 10001) / 10000.0f); }
static bool chance(float p) { return random(0, 10000) < (long)(p * 10000.0f); }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float easeOutCubic(float t) { t = 1.0f - t; return 1.0f - t * t * t; }
static float easeInOutCubic(float t) {
  if (t < 0.5f) return 4.0f * t * t * t;
  float u = -2.0f * t + 2.0f;
  return 1.0f - u * u * u / 2.0f;
}

// Movimento interpolato da 'from' a 'to' in 'dur' ms
struct Move {
  float from = 0, to = 0, cur = 0;
  uint32_t t0 = 0;
  uint16_t dur = 0;
  bool smooth = false;     // false = saccade (parte veloce), true = lento in/out
  void go(float target, uint16_t ms, bool sm, uint32_t now) {
    from = cur; to = target; t0 = now; dur = ms; smooth = sm;
    if (ms == 0) cur = to;
  }
  bool done(uint32_t now) const { return dur == 0 || now - t0 >= dur; }
  void update(uint32_t now) {
    if (done(now)) { cur = to; return; }
    float t = (now - t0) / (float)dur;
    cur = from + (to - from) * (smooth ? easeInOutCubic(t) : easeOutCubic(t));
  }
};

// ----------------------------------------------------------- umori
struct Mood { const char *name; float fix, speed, range, blink, lid; uint8_t weight; };
const Mood MOODS[] = {
  // nome        fissaz. veloc. ampiezza battiti palpebre peso
  { "calmo",     1.3f,   0.85f, 0.85f,   1.20f,  0.00f,   15 },
  { "curioso",   1.0f,   1.00f, 1.00f,   1.00f,  0.05f,   40 },
  { "agitato",   0.45f,  1.25f, 1.00f,   0.60f,  0.10f,   35 },
  { "assonnato", 1.6f,   0.65f, 0.75f,   1.60f, -0.35f,   10 },
};
const uint8_t MOOD_SLEEPY = 3, N_MOODS = sizeof(MOODS) / sizeof(MOODS[0]);

// ----------------------------------------------------------- PCA9685
// Driver minimo (come EyeNode_2servo), senza librerie esterne
float pcaHz = 50.0f;
void pcaWrite8(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(PCA_ADDR); Wire.write(reg); Wire.write(v); Wire.endTransmission();
}
bool pcaBegin() {
#if defined(ESP8266) || defined(ESP32)
  Wire.begin(PIN_SDA, PIN_SCL);
#else
  Wire.begin();
#endif
  Wire.setClock(100000);
  Wire.beginTransmission(PCA_ADDR);
  if (Wire.endTransmission() != 0) return false;
  uint8_t pre = (uint8_t)(PCA_OSC_HZ / (4096.0f * 50.0f) + 0.5f) - 1;
  pcaHz = PCA_OSC_HZ / (4096.0f * (pre + 1));
  pcaWrite8(0x00, 0x10);                     // MODE1: sleep (per cambiare prescaler)
  pcaWrite8(0xFE, pre);                      // PRE_SCALE
  pcaWrite8(0x00, 0x20);                     // MODE1: sveglia + auto-incremento
  delay(1);
  pcaWrite8(0x00, 0xA0);                     // restart
  pcaWrite8(0x01, 0x04);                     // MODE2: uscite totem-pole
  return true;
}
void pcaChannel(uint8_t ch, uint16_t on, uint16_t off) {
  Wire.beginTransmission(PCA_ADDR);
  Wire.write(0x06 + 4 * ch);
  Wire.write(on & 0xFF); Wire.write(on >> 8); Wire.write(off & 0xFF); Wire.write(off >> 8);
  Wire.endTransmission();
}

struct Out {                       // un canale della PCA9685, comandato in gradi
  uint8_t ch = 0;
  int lastTicks = -1;
  float deg = 90;
  float us0 = US_0, us1 = US_180, span = 180.0f;   // gradi 0..span = us0..us1
  void write(float d) {
    deg = clampf(d, 0.0f, span);
    float us = us0 + (us1 - us0) * deg / span;
    int ticks = (int)(us * 4096.0f * pcaHz / 1000000.0f + 0.5f);
    if (ticks == lastTicks) return;
    lastTicks = ticks;
    pcaChannel(ch, 0, ticks);
  }
};

static float axisDeg(const AxisCal &c, float v) {
  v = clampf(v, -1.0f, 1.0f);
  return v >= 0 ? c.mid + (c.pos - c.mid) * v : c.mid + (c.mid - c.neg) * v;
}
static float lidDeg(const LidCal &c, float v) {
  return c.closed + (c.open - c.closed) * clampf(v, 0.0f, 1.0f);
}
// gradi della mandibola, mai oltre JAW_MAX_TRAVEL dalla chiusura
static float jawClampDeg(float d) {
  return clampf(d, CAL_JAW.closed - JAW_MAX_TRAVEL, CAL_JAW.closed + JAW_MAX_TRAVEL);
}
static float jawDeg(float v) {
  return jawClampDeg(CAL_JAW.closed + (CAL_JAW.open - CAL_JAW.closed) * clampf(v, 0.0f, 1.0f));
}

// ----------------------------------------------------------- stato
Out outX, outY, outLidL, outLidR, outJaw;
Mode mode = MODE_RANDOM;
uint8_t mood = FIXED_MOOD >= 0 ? FIXED_MOOD : 1;
Move gazeX, gazeY, lid;
float fixX = 0, fixY = 0, microX = 0, microY = 0, lidLevel = LID_OPEN_REST;
float holdX = 0, holdY = 0;                // sguardo nella posa ferma (MODE_HOLD)
uint8_t blinkPhase = 0, blinksPending = 0, blinkMask = LID_BOTH;   // fase: 0 nessuna, 1 chiusura, 2 chiuse, 3 apertura
uint8_t lastWink = LID_R;
uint32_t blinkHoldUntil = 0, nextGazeAt = 0, nextMicroAt = 0, nextBlinkAt = 0, nextMoodAt = 0;
uint32_t lastUpdate = 0, lastPcaTry = 0;
// mostro: tremito (X che oscilla veloce attorno al punto) e scatti (X da un lato all'altro)
float tremX = 0, tremAmp = 0, scattiAmp = 0, scattiBackX = 0;
int8_t tremSign = 1, scattiSide = 1;
uint8_t tremN = 0, scattiN = 0;
uint16_t tremHalf = 70;
uint32_t tremNextAt = 0, nextTremorAt = 0, scattiNextAt = 0;
bool pcaOk = false;

// ----------------------------------------------------------- mandibola
enum JawAct { JAW_MORSO, JAW_RUGGITO, JAW_SBADIGLIO, JAW_BORBOTTIO, JAW_SCATTO, N_JAW_ACTS };
const char *const JAW_NAMES[N_JAW_ACTS] = { "morso", "ruggito", "sbadiglio", "borbottio", "scatto" };
// quanto e' probabile ogni azione, per umore (calmo, curioso, agitato, assonnato)
const uint8_t JAW_W[4][N_JAW_ACTS] = {
  // morso ruggito sbadiglio borbottio scatto
  {  10,    10,      20,       40,       20 },   // calmo
  {  25,    20,      10,       25,       20 },   // curioso
  {  40,    30,       0,       10,       20 },   // agitato
  {   5,     5,      70,       10,       10 },   // assonnato
};
const float JAW_FREQ[4] = { 1.4f, 1.0f, 0.6f, 1.8f };   // x pausa tra le azioni (agitato = piu' spesso)
const uint8_t JAW_MAX_STEPS = 32;
struct JawStep { float to; uint16_t ms; bool smooth; uint16_t hold; };
JawStep jawSteps[JAW_MAX_STEPS];
uint8_t jawN = 0, jawI = 0, jawAct = 0;
uint8_t jawDemo = 0;                        // comando 'n': 0 = spento, k = prossima azione da mostrare (indice k-1)
bool jawBusy = false, jawMoving = false;
int8_t jawEyes = 0;                         // +1 ruggito (occhi sgranati), -1 sbadiglio (palpebre giu')
Move jaw;
uint32_t jawHoldUntil = 0, nextJawAt = 0;
float holdJawDeg = CAL_JAW.closed;          // mandibola nella posa ferma (MODE_HOLD)

void pickMood(uint32_t now) {
  uint16_t total = 0;
  for (uint8_t i = 0; i < N_MOODS; i++) total += MOODS[i].weight;
  long r = random(0, total);
  for (uint8_t i = 0; i < N_MOODS; i++) {
    if (r < MOODS[i].weight) { mood = i; break; }
    r -= MOODS[i].weight;
  }
  if (FIXED_MOOD >= 0 && FIXED_MOOD < N_MOODS) mood = FIXED_MOOD;   // umore fisso (config.h)
  nextMoodAt = now + random(MOOD_MIN_MS, MOOD_MAX_MS);
  Serial.print(F("umore: ")); Serial.println(MOODS[mood].name);
}

// Apertura delle palpebre a riposo: dipende dall'umore e dallo sguardo su/giu'
float lidRest() {
  float y = gazeY.cur + microY;
  float follow = y < 0 ? LID_LOOK_DOWN * y : LID_LOOK_UP * y;
  float jawFx = jawEyes > 0 ? 0.30f : (jawEyes < 0 ? -0.45f : 0.0f);
  return clampf(LID_OPEN_REST + MOODS[mood].lid + follow + JAW_SYNC_EYES * jawFx, LID_REST_MIN, 1.0f);
}

uint16_t fixationMs() {
  return (uint16_t)clampf(frand(FIX_MIN_MS, FIX_MAX_MS) * MOODS[mood].fix, 150, 12000);
}

void scheduleBlink(uint32_t now) {
  nextBlinkAt = now + (uint32_t)(frand(BLINK_MIN_MS, BLINK_MAX_MS) * MOODS[mood].blink);
}

void startBlink(uint32_t now, bool allowDouble, uint8_t mask) {
  if (blinkPhase) return;
  blinkMask = mask;
  blinksPending = (allowDouble && mask == LID_BOTH && chance(DOUBLE_BLINK_PROB)) ? 1 : 0;
  blinkPhase = 1;
  lid.cur = lidLevel;
  lid.go(0.0f, (uint16_t)(BLINK_CLOSE_MS / SPEED_SCALE), false, now);
}

void updateBlink(uint32_t now) {
  switch (blinkPhase) {
    case 1:
      if (lid.done(now)) {
        uint16_t hold = blinkMask == LID_BOTH ? BLINK_HOLD_MS : WINK_HOLD_MS;
        if (mood == MOOD_SLEEPY) hold = (uint16_t)(hold * frand(3.0f, 12.0f));   // palpebre "pesanti"
        if (jawEyes > 0 && JAW_SYNC_EYES > 0) hold = 0;                           // ruggito: riapre subito
        blinkHoldUntil = now + hold;
        blinkPhase = 2;
      }
      break;
    case 2:
      if ((int32_t)(now - blinkHoldUntil) >= 0) {
        lid.go(lidLevel, (uint16_t)(BLINK_OPEN_MS / (MOODS[mood].speed * SPEED_SCALE)), true, now);
        blinkPhase = 3;
      }
      break;
    case 3:
      lid.to = lidLevel;                     // riapre fin dove intanto e' arrivato lo sguardo
      if (lid.done(now)) {
        if (blinksPending && !(jawEyes > 0 && JAW_SYNC_EYES > 0)) {   // niente doppio battito col ruggito
          blinksPending--; blinkPhase = 0; startBlink(now, false, LID_BOTH);
        }
        else { blinkPhase = 0; scheduleBlink(now); }
      }
      break;
  }
  lid.update(now);
}

// ----------------------------------------------------------- mostro
void scheduleTremor(uint32_t now) { nextTremorAt = now + random(TREMOR_MIN_MS, TREMOR_MAX_MS); }

void startTremor(uint32_t now) {
  tremN = random(TREMOR_HALF_MIN, TREMOR_HALF_MAX + 1);
  tremAmp = frand(TREMOR_AMP_MIN, TREMOR_AMP_MAX);
  tremHalf = random(TREMOR_HALF_MIN_MS, TREMOR_HALF_MAX_MS + 1);
  tremSign = chance(0.5f) ? 1 : -1;
  tremNextAt = now;
  microX = microY = 0;
  Serial.println(F("tremito"));
}

void updateTremor(uint32_t now) {
  if (!tremN) return;
  if ((int32_t)(now - tremNextAt) >= 0) {
    tremN--;
    tremX = tremN ? tremSign * tremAmp : 0.0f;   // l'ultima mezza oscillazione torna al punto
    tremSign = -tremSign;
    tremNextAt = now + tremHalf;
    if (!tremN) scheduleTremor(now);
  }
}

void startScatti(uint32_t now) {
  gazeX.cur += microX; gazeY.cur += microY;  // parte da dove l'occhio e' davvero
  microX = microY = 0;
  gazeY.go(gazeY.cur, 0, false, now);        // la Y resta ferma
  scattiN = random(SCATTI_MIN, SCATTI_MAX + 1);
  scattiAmp = frand(SCATTI_AMP_MIN, SCATTI_AMP_MAX) * RANGE_X;
  scattiSide = gazeX.cur > 0 ? -1 : 1;       // il primo scatto va dall'altra parte
  scattiBackX = gazeX.cur;
  scattiNextAt = now;
  Serial.println(F("scatti"));
}

void updateScatti(uint32_t now) {
  if (!scattiN || !gazeX.done(now) || (int32_t)(now - scattiNextAt) < 0) return;
  scattiN--;
  float tx = scattiN ? scattiSide * scattiAmp : scattiBackX;   // l'ultimo torna al punto di prima
  scattiSide = -scattiSide;
  uint16_t d = (uint16_t)(SCATTI_MOVE_MS / SPEED_SCALE);
  gazeX.go(tx, d, false, now);
  scattiNextAt = now + d + random(SCATTI_HOLD_MIN_MS, SCATTI_HOLD_MAX_MS + 1);
  if (!scattiN) {
    fixX = tx;
    nextGazeAt = scattiNextAt + fixationMs();
    nextMicroAt = scattiNextAt;
  }
}

void pickGaze(uint32_t now) {
  if (chance(SCATTI_PROB)) { startScatti(now); return; }
  const Mood &M = MOODS[mood];
  float rx = RANGE_X * M.range, ry = RANGE_Y * M.range, tx, ty;
  if (chance(0.05f)) { tx = frand(-0.1f, 0.1f); ty = frand(-0.1f, 0.1f); }        // torna a guardare davanti
  else if (chance(EXTREME_PROB)) {                                                 // verso un bordo o un angolo
    tx = (chance(0.5f) ? rx : -rx) * frand(0.75f, 1.0f);
    ty = chance(0.5f) ? (chance(0.5f) ? ry : -ry) * frand(0.6f, 1.0f) : frand(-ry, ry);
  }
  else if (chance(NEW_POINT_PROB)) { tx = frand(-rx, rx); ty = frand(-ry, ry); }   // punto nuovo
  else { tx = fixX + frand(-0.3f, 0.3f); ty = fixY + frand(-0.25f, 0.25f); }      // piccolo spostamento vicino
  tx = clampf(tx, -RANGE_X, RANGE_X);
  ty = clampf(ty, -RANGE_Y, RANGE_Y);

  gazeX.cur += microX; gazeY.cur += microY;  // la saccade parte da dove l'occhio e' davvero
  microX = microY = 0;
  float dist = hypotf(tx - gazeX.cur, ty - gazeY.cur);
  float sp = M.speed * SPEED_SCALE;
  uint16_t dur = (uint16_t)((SACCADE_BASE_MS + SACCADE_PER_UNIT * dist) / sp);
  bool glance = chance(GLANCE_PROB);
  if (glance) dur = (uint16_t)(dur * frand(3.0f, 6.0f));
  gazeX.go(tx, dur, glance, now);
  gazeY.go(ty, dur, glance, now);
  fixX = tx; fixY = ty;
  nextGazeAt = now + dur + fixationMs();
  nextMicroAt = now + dur + random(150, 500);
  bool roaring = jawEyes > 0 && JAW_SYNC_EYES > 0;          // col ruggito niente battiti
  if (dist > 0.6f && !glance && !roaring && chance(BLINK_AFTER_BIG)) startBlink(now, true, LID_BOTH);
}

// Guardia palpebre (config.h, LID_GUARD_*): apertura massima delle palpebre senza collisioni
// nel punto (x, y), dalla tabella misurata sul simulatore 3D (interpolata)
static float lidGuardAt(float x, float y) {
  if (!LID_GUARD) return 1.0f;
  float dx = fabsf(axisDeg(CAL_X, x) - CAL_X.mid);
  float dy = (axisDeg(CAL_Y, y) - CAL_Y.mid) * (CAL_Y.pos >= CAL_Y.mid ? 1.0f : -1.0f);
  float c = clampf(dx / 10.0f, 0.0f, 5.0f), r = clampf((35.0f - dy) / 7.0f, 0.0f, 10.0f);
  int c0 = c >= 5.0f ? 4 : (int)c, r0 = r >= 10.0f ? 9 : (int)r;
  float fc = c - c0, fr = r - r0;
  float a = LID_GUARD_MAP[r0][c0] + (LID_GUARD_MAP[r0][c0 + 1] - LID_GUARD_MAP[r0][c0]) * fc;
  float b = LID_GUARD_MAP[r0 + 1][c0] + (LID_GUARD_MAP[r0 + 1][c0 + 1] - LID_GUARD_MAP[r0 + 1][c0]) * fc;
  float v = (a + (b - a) * fr) / 100.0f;
  return v >= 0.999f ? 1.0f : v - LID_GUARD_MARGIN;
}
// dove le palpebre dovrebbero stare quasi chiuse (angoli in basso) gli occhi si riavvicinano al centro
static void guardClip(float &x, float &y) {
  x = clampf(x, -1.0f, 1.0f);
  y = clampf(y, -1.0f, 1.0f);
  if (lidGuardAt(x, y) >= LID_GUARD_MIN_OPEN) return;
  float lo = 0.0f, hi = 1.0f;
  for (uint8_t i = 0; i < 10; i++) {
    float m = (lo + hi) * 0.5f;
    if (lidGuardAt(x * m, y * m) >= LID_GUARD_MIN_OPEN) lo = m; else hi = m;
  }
  x *= lo; y *= lo;
}

// (ax, ay) = dove sta andando lo sguardo: le palpebre si abbassano gia' prima che l'occhio ci arrivi
void writeServos(float x, float y, float lidL, float lidR, float ax, float ay) {
  guardClip(x, y);
  guardClip(ax, ay);
  float lidMax = fminf(lidGuardAt(x, y), lidGuardAt(ax, ay));
  if (tremN) {   // tremito: l'occhio salta da una parte all'altra, valgono entrambi i lati
    float p = gazeX.cur + tremAmp, q = gazeY.cur, m = gazeX.cur - tremAmp, n = gazeY.cur;
    guardClip(p, q); guardClip(m, n);
    lidMax = fminf(lidMax, fminf(lidGuardAt(p, q), lidGuardAt(m, n)));
  }
  lidL = fminf(lidL, lidMax);
  lidR = fminf(lidR, lidMax);
  outX.write(axisDeg(CAL_X, x));
  outY.write(axisDeg(CAL_Y, y));
  outLidL.write(lidDeg(CAL_LID_L, lidL));
  outLidR.write(lidDeg(CAL_LID_R, lidR));
}

// ----------------------------------------------------------- mandibola
void scheduleJaw(uint32_t now) {
  nextJawAt = now + (uint32_t)(frand(JAW_EVENT_MIN_MS, JAW_EVENT_MAX_MS) * JAW_FREQ[mood]);
}

// aggiunge un passo: va a 'to' (0..1) in almeno 'want' ms (diviso per la velocita' dell'umore, ma mai piu'
// veloce di JAW_FULL_MS per tutta la corsa), poi resta ferma 'hold' ms
void jawAdd(float to, uint16_t want, bool smooth, uint16_t hold) {
  if (jawN >= JAW_MAX_STEPS) return;
  to = clampf(to, 0.0f, 1.0f);
  float from = jawN ? jawSteps[jawN - 1].to : jaw.cur;
  float sp = MOODS[mood].speed * SPEED_SCALE;
  uint16_t ms = (uint16_t)(want / sp);
  uint16_t minMs = (uint16_t)(fabsf(to - from) * JAW_FULL_MS);
  if (ms < minMs) ms = minMs;
  jawSteps[jawN++] = { to, ms, smooth, hold };
}

void startJaw(uint32_t now, int8_t act) {   // act < 0 = a caso secondo l'umore
  if (act < 0) {
    uint16_t total = 0;
    for (uint8_t i = 0; i < N_JAW_ACTS; i++) total += JAW_W[mood][i];
    long r = random(0, total);
    act = 0;
    for (uint8_t i = 0; i < N_JAW_ACTS; i++) {
      if (r < JAW_W[mood][i]) { act = i; break; }
      r -= JAW_W[mood][i];
    }
  }
  jawN = jawI = 0;
  jawEyes = 0;
  const float rest = JAW_REST;
  switch (act) {
    case JAW_MORSO: {                       // apre di scatto e chiude di colpo; agitato: denti che battono
      uint8_t n = 1 + random(0, mood == 2 ? 5 : 2);
      for (uint8_t i = 0; i < n; i++) {
        jawAdd(frand(n > 2 ? 0.30f : 0.50f, 1.0f), 130, false, random(30, 110));
        jawAdd(rest, 100, false, random(50, n > 2 ? 90 : 220));
      }
      break;
    }
    case JAW_RUGGITO: {                     // spalancata, trema, poi richiude lenta
      jawEyes = 1;
      blinksPending = 0;                    // un battito gia' iniziato riapre subito, il secondo no
      if (blinkPhase == 2) blinkHoldUntil = now;
      jawAdd(frand(0.92f, 1.0f), 380, true, random(80, 200));
      uint8_t n = 4 + random(0, 7);
      for (uint8_t i = 0; i < n; i++) jawAdd(frand(0.84f, 1.0f), random(70, 140), false, 0);
      jawSteps[jawN - 1].hold = random(300, 1200);
      jawAdd(rest, 650, true, 0);
      break;
    }
    case JAW_SBADIGLIO: {                   // lenta, tutta aperta, ferma, chiude lenta
      jawEyes = -1;
      jawAdd(frand(0.80f, 1.0f), random(900, 1600), true, random(700, 2000));
      jawAdd(rest, random(900, 1500), true, 0);
      break;
    }
    case JAW_BORBOTTIO: {                   // tante piccole aperture irregolari, come se parlasse
      uint8_t n = 3 + random(0, 7);
      for (uint8_t i = 0; i < n; i++) {
        jawAdd(frand(0.12f, 0.45f), random(90, 200), false, random(0, 60));
        jawAdd(frand(0.0f, 0.08f), random(80, 160), false, random(0, 120));
      }
      jawAdd(rest, 150, false, 0);
      break;
    }
    default: {                              // scatto: piccolo tic nervoso, a volte doppio
      act = JAW_SCATTO;
      uint8_t n = chance(0.35f) ? 2 : 1;
      for (uint8_t i = 0; i < n; i++) {
        jawAdd(frand(0.20f, 0.50f), 90, false, random(30, 90));
        jawAdd(rest, 90, false, random(60, 150));
      }
      break;
    }
  }
  jawAct = act;
  jawBusy = true;
  jawMoving = true;
  jaw.go(jawSteps[0].to, jawSteps[0].ms, jawSteps[0].smooth, now);
  Serial.print(F("mandibola: ")); Serial.println(JAW_NAMES[act]);
}

void updateJaw(uint32_t now) {
  if (jawBusy) {
    if (jawMoving) {
      if (jaw.done(now)) { jawHoldUntil = now + jawSteps[jawI].hold; jawMoving = false; }
    } else if ((int32_t)(now - jawHoldUntil) >= 0) {
      if (++jawI < jawN) {
        jaw.go(jawSteps[jawI].to, jawSteps[jawI].ms, jawSteps[jawI].smooth, now);
        jawMoving = true;
      } else {                              // azione finita
        jawBusy = false;
        bool big = jawAct == JAW_RUGGITO || jawAct == JAW_SBADIGLIO;
        jawEyes = 0;
        if (jawDemo) nextJawAt = now + 1200;    // comando 'n': la prossima azione della sequenza
        else scheduleJaw(now);
        if (big && JAW_SYNC_EYES > 0 && chance(0.6f)) startBlink(now, false, LID_BOTH);
      }
    }
  } else if ((int32_t)(now - nextJawAt) >= 0) {
    if (jawDemo) {
      int8_t a = jawDemo - 1;
      jawDemo = jawDemo < N_JAW_ACTS ? jawDemo + 1 : 0;
      startJaw(now, a);
    } else {
      startJaw(now, -1);
    }
  }
  jaw.update(now);
  outJaw.write(jawDeg(jaw.cur));
}

void update(uint32_t now) {
  if (mode == MODE_HOLD) { writeServos(holdX, holdY, 1.0f, 1.0f, holdX, holdY); outJaw.write(jawClampDeg(holdJawDeg)); return; }
  if ((int32_t)(now - nextMoodAt) >= 0) pickMood(now);

  bool weird = tremN || scattiN;              // tremito o scatti in corso
  if (!weird && gazeX.done(now) && (int32_t)(now - nextGazeAt) >= 0) pickGaze(now);
  updateScatti(now);
  if (!weird && gazeX.done(now) && (int32_t)(now - nextTremorAt) >= 0) startTremor(now);
  updateTremor(now);
  gazeX.update(now);
  gazeY.update(now);
  if (MICRO_AMP > 0 && !tremN && !scattiN && gazeX.done(now) && (int32_t)(now - nextMicroAt) >= 0) {   // micro-movimenti
    microX = frand(-MICRO_AMP, MICRO_AMP);
    microY = frand(-MICRO_AMP, MICRO_AMP) * 0.7f;
    nextMicroAt = now + random(200, 700);
  }

  updateJaw(now);
  bool roaring = jawEyes > 0 && JAW_SYNC_EYES > 0;          // col ruggito niente battiti
  if (!blinkPhase && !roaring && (int32_t)(now - nextBlinkAt) >= 0) {
    uint8_t mask = LID_BOTH;
    if (chance(WINK_PROB)) mask = chance(0.5f) ? LID_L : LID_R;
    startBlink(now, true, mask);
  }
  lidLevel += (lidRest() - lidLevel) * 0.1f;
  updateBlink(now);

  float lidL = (blinkPhase && (blinkMask & LID_L)) ? lid.cur : lidLevel;
  float lidR = (blinkPhase && (blinkMask & LID_R)) ? lid.cur : lidLevel;
  writeServos(gazeX.cur + microX + tremX, gazeY.cur + microY, lidL, lidR, gazeX.to, gazeY.to);
}

// Posizione iniziale, un servo alla volta (meno spunto sull'alimentazione)
void startServos() {
  float lv = lidRest();
  outX.write(axisDeg(CAL_X, 0));        delay(ATTACH_STEP_MS);
  outY.write(axisDeg(CAL_Y, 0));        delay(ATTACH_STEP_MS);
  outLidL.write(lidDeg(CAL_LID_L, lv)); delay(ATTACH_STEP_MS);
  outLidR.write(lidDeg(CAL_LID_R, lv)); delay(ATTACH_STEP_MS);
  jaw.cur = jaw.to = JAW_REST;
  outJaw.write(jawDeg(JAW_REST));       delay(ATTACH_STEP_MS);   // mandibola chiusa
  uint32_t now = millis();
  nextGazeAt = now + random(300, 1500);
  scheduleTremor(now);
  scheduleBlink(now);
  nextJawAt = now + random(2000, 5000);
}

void updateLed(uint32_t now) {
  bool on;
  if (!pcaOk) on = (now % 200) < 100;                       // PCA9685 non trovata
  else if (mode != MODE_RANDOM) on = true;
  else on = (now % 3000) < 80;                              // un lampo ogni 3 s
#if defined(ESP8266)
  digitalWrite(LED_BUILTIN, !on);                           // LED del modulo: acceso a LOW
#else
  digitalWrite(LED_BUILTIN, on);
#endif
}

void printStatus() {
  Serial.print(F("EyeD85_mostro  PCA9685 0x")); Serial.print(PCA_ADDR, HEX);
  Serial.print(pcaOk ? F(" ok") : F(" NON TROVATA"));
  Serial.print(F("  modo=")); Serial.print(mode == MODE_RANDOM ? F("casuale") : F("fermo"));
  Serial.print(F("  umore=")); Serial.println(MOODS[mood].name);
  const Out *const OUTS[] = { &outX, &outY, &outLidL, &outLidR, &outJaw };
  static const char *const NAMES[] = { "X", "Y", "palpebre sx", "palpebre dx", "mandibola" };
  for (uint8_t i = 0; i < 5; i++) {
    Serial.print(i ? F("  ") : F("gradi: ")); Serial.print(NAMES[i]);
    Serial.print(F(" (canale ")); Serial.print(OUTS[i]->ch); Serial.print(F(")="));
    Serial.print(OUTS[i]->deg, 1);
  }
  Serial.println();
}

void handleSerial(uint32_t now) {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r' || c == ' ') continue;
    if (c == 'c' || (c >= '1' && c <= '9')) {   // posa ferma, tastierino numerico (c = 5)
      uint8_t k = c == 'c' ? 4 : c - '1';
      holdX = (float)(k % 3) - 1.0f;
      holdY = (float)(k / 3) - 1.0f;
      mode = MODE_HOLD;
      holdJawDeg = jawDeg(JAW_REST);
      static const char *const POSE[] = { "in basso a sinistra", "in basso", "in basso a destra",
                                          "a sinistra", "al centro", "a destra",
                                          "in alto a sinistra", "in alto", "in alto a destra" };
      Serial.print(F("FERMO ")); Serial.print(POSE[k]);
      float px = holdX, py = holdY;
      guardClip(px, py);
      Serial.print(F(" (di chi guarda): X=")); Serial.print(axisDeg(CAL_X, px), 1);
      Serial.print(F(" Y=")); Serial.print(axisDeg(CAL_Y, py), 1);
      Serial.println(F(" gradi, palpebre aperte; 'r' per ripartire"));
    } else if (c == 'r') {
      mode = MODE_RANDOM;
      nextGazeAt = now;
      tremN = scattiN = 0; tremX = 0;
      scheduleTremor(now);
      jaw.cur = jaw.to = clampf((outJaw.deg - CAL_JAW.closed) / (CAL_JAW.open - CAL_JAW.closed), 0.0f, 1.0f);
      jawBusy = false;
      jawDemo = 0;
      nextJawAt = now + 500;                 // la mandibola torna a riposo con la prossima azione
      Serial.println(F("movimento casuale"));
    } else if (c == 'm') {
      int k = Serial.peek();
      if ((k >= '0' && k <= '9') || k == '.' || k == '-') {   // m45 = taratura: mandibola ferma a 45 gradi
        float d = Serial.parseFloat();
        holdJawDeg = jawClampDeg(d);
        holdX = holdY = 0;
        mode = MODE_HOLD;
        float us = JAW_US_MIN + (JAW_US_MAX - JAW_US_MIN) * clampf(holdJawDeg, 0.0f, JAW_DEG_SPAN) / JAW_DEG_SPAN;
        Serial.print(F("FERMO: mandibola a ")); Serial.print(holdJawDeg, 1);
        Serial.print(F(" gradi (")); Serial.print(us, 0);
        Serial.print(F(" us), chiusa = ")); Serial.print(CAL_JAW.closed, 1);
        Serial.print(F(", aperta = ")); Serial.print(CAL_JAW.open, 1);
        Serial.println(F("; 'r' per ripartire"));
      } else if (mode != MODE_RANDOM) {
        Serial.println(F("prima 'r' (movimento casuale)"));
      } else if (jawBusy) {
        Serial.println(F("mandibola gia' in movimento, riprovare tra poco"));
      } else {
        startJaw(now, -1);
      }
    } else if (c == 'n') {
      if (mode != MODE_RANDOM) {
        Serial.println(F("prima 'r' (movimento casuale)"));
      } else {
        jawDemo = 1;                         // parte appena finisce l'azione in corso
        if (!jawBusy) nextJawAt = now;
        Serial.println(F("mandibola: le 5 azioni in fila"));
      }
    } else if (c == 'b') {
      startBlink(now, false, LID_BOTH);
    } else if (c == 'w') {
      lastWink = lastWink == LID_L ? LID_R : LID_L;
      startBlink(now, false, lastWink);
    } else if (c == 't' || c == 'k') {
      if (mode != MODE_RANDOM) Serial.println(F("prima 'r' (movimento casuale)"));
      else if (tremN || scattiN) Serial.println(F("gia' in corso, riprovare tra poco"));
      else if (c == 't') startTremor(now);
      else startScatti(now);
    } else if (c == 's') {
      printStatus();
    } else {
      Serial.println(F("comandi: c r b w s m n t k (tremito, scatti), m45 mandibola ferma a 45 gradi, 1-9 posa ferma (4/6 sx/dx, 8/2 su/giu', 5 centro)"));
    }
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Serial.setTimeout(30);                     // per leggere i gradi dopo 'm' (m45)
#if defined(ESP8266)
  WiFi.mode(WIFI_OFF);                       // niente WiFi: meno consumo e niente riconnessioni
  randomSeed(ESP.random());                  // generatore hardware: ogni accensione e' diversa
#elif defined(ESP32)
  randomSeed(esp_random());                  // generatore hardware dell'ESP32
#else
  randomSeed(analogRead(A0) ^ micros());
#endif
  delay(200);
  Serial.println();
  outX.ch = CH_X;
  outY.ch = CH_Y;
  outLidL.ch = CH_LID_L;
  outLidR.ch = CH_LID_R;
  outJaw.ch = CH_JAW;
  outJaw.us0 = JAW_US_MIN; outJaw.us1 = JAW_US_MAX; outJaw.span = JAW_DEG_SPAN;
  pcaOk = pcaBegin();
  if (pcaOk) startServos();
  else Serial.println(F("ERRORE: PCA9685 non risponde (cavi SDA/SCL, VCC 3.3 V, GND comune, indirizzo)"));
  pickMood(millis());
  printStatus();
  lastUpdate = lastPcaTry = millis();
}

void loop() {
  uint32_t now = millis();
  handleSerial(now);
  if (now - lastUpdate < UPDATE_MS) return;
  lastUpdate = now;
  updateLed(now);
  if (!pcaOk) {                              // riprova ogni 2 s (es. PCA9685 collegata dopo)
    if (now - lastPcaTry > 2000) {
      lastPcaTry = now;
      pcaOk = pcaBegin();
      if (pcaOk) { Serial.println(F("PCA9685 trovata")); startServos(); }
    }
    return;
  }
  update(now);
}

