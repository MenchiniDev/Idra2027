// =====================================================================
//  EyeD85_taratura — occhi D85 + mandibola: taratura dei fine corsa
// =====================================================================
//  Scheda: ESP32 DevKit (SDA = GPIO21, SCL = GPIO22) oppure ESP8266
//  (SDA = GPIO4/D2, SCL = GPIO5/D1), PCA9685 all'indirizzo 0x40.
//  Canali come EyeD85_mandibola: 0 = mandibola (DS3225), 4 = X, 6 = Y,
//  10 / 11 = palpebre sinistra / destra.
//
//  Parte dai valori ATTUALI di EyeD85_mandibola/config.h (le squadrette
//  sono gia' montate): occhi al centro, palpebre aperte, bocca chiusa.
//  Si muove un servo alla volta, si memorizzano gli estremi e 'p' stampa
//  le righe CAL_* da incollare in EyeD85_mandibola/config.h.
//
//  Seriale 115200, comandi terminati da Invio:
//    x y s d j   seleziona: X, Y, palpebre Sinistra, palpebre Destra, Jaw
//    x75         servo X a 75 gradi (idem y.., s.., d.., j..; decimali ok)
//    + / -       servo selezionato +1 / -1 grado   (++ / -- = 5 gradi)
//    1 2 3       memorizza la posizione del servo selezionato come
//                  1 = estremo -1: sinistra di chi guarda / basso /
//                      palpebre CHIUSE / bocca CHIUSA
//                  2 = centro (solo X e Y)
//                  3 = estremo +1: destra di chi guarda / alto /
//                      palpebre APERTE / bocca APERTA
//    g1 g2 g3    porta il servo selezionato sul valore memorizzato
//    v           prova DINAMICA: il servo selezionato va avanti e indietro
//                tra i suoi estremi 1 e 3 alla velocita' impostata con 'w'
//                (con w0 = alla massima velocita' del servo, come nel
//                movimento casuale: li' si vede se sfora e batte)
//    k           angoli: X e Y insieme sui 4 angoli e al centro, in giro
//    t130,136    sequenza: il servo selezionato passa per i valori elencati
//                (fino a 12), TOUR_MS su ognuno, andata e ritorno
//    w60         velocita' degli spostamenti in gradi/s (w0 = massima)
//    c           tutto a riposo: occhi al centro, palpebre aperte, bocca chiusa
//    p           stampa le righe da incollare in EyeD85_mandibola/config.h
//    o           spegne gli impulsi: servo liberi, si girano a mano
//    ?           stato        h  aiuto
//  Qualsiasi comando (tranne ? e p) ferma v / k / t.
//  Restare DENTRO la corsa libera: un SG90 contro un fermo assorbe ~0.7 A
//  e scalda, il DS3225 della mandibola 2-3 A e rompe i pezzi.
//
//  Librerie: solo Wire (inclusa nel core).
// =====================================================================
#include <Wire.h>
#if defined(ESP8266)
  #include <ESP8266WiFi.h>                 // ESP32: il WiFi resta spento se non lo si avvia
#endif

// ----------------------------------------------------------- hardware
#if defined(ESP32)
const uint8_t PIN_SDA = 21, PIN_SCL = 22;   // ESP32 DevKit
#else
const uint8_t PIN_SDA = 4, PIN_SCL = 5;     // NodeMCU / D1 mini: D2, D1
#endif
uint8_t PCA_ADDR = 0x40;                   // cercata da 0x40 a 0x4F (ponticelli A0-A3 sulla scheda)
const float    PCA_OSC_HZ = 25000000.0f;    // come EyeD85_mandibola
const uint16_t ATTACH_STEP_MS = 250;        // avvio un servo alla volta
const uint16_t UPDATE_MS = 10;
const uint16_t TOUR_MS = 1000;              // tempo su ogni punto di v / k / t
const float    SLEW_DEFAULT = 60.0f;        // gradi/s all'avvio (comando w)

// Tipi di servo: assi con centro, palpebre e mandibola con due estremi
enum Kind : uint8_t { AXIS, LID, JAW };

struct Joint {
  const char *name;
  char key;
  uint8_t ch;
  Kind kind;
  float usMin, usMax, span;   // impulso a 0 gradi, a 'span' gradi
  float mark[3];              // -1 / centro / +1 memorizzati (gradi)
  float rest;                 // posizione all'avvio e con 'c'
  float target, cur;
  int lastTicks;
};

// Valori di partenza = taratura salvata in EyeD85_mandibola/config.h della
// testa su cui si carica: TESTA 1 o 2 (EyeD85_mandibola), 3 = occhio singolo
// (EyeD85_singolo, NodeMCU su COM8; sul canale 11 non c'e' nessun servo)
#define TESTA 2
Joint J[] = {
#if TESTA == 4
  // occhio singolo con ESP32 (EyeD85_singolo, ritarata il 02/12/2026)
  { "X (sx/dx)",         'x', 4,  AXIS, 544, 2400, 180, {  40,  75, 110 }, 75,  0, 0, -1 },
  { "Y (su/giu')",       'y', 6,  AXIS, 544, 2400, 180, { 135, 157.5, 180 }, 157.5, 0, 0, -1 },
  { "palpebre sinistra", 's', 10, LID,  544, 2400, 180, { 100, 100, 170 }, 170, 0, 0, -1 },
  { "palpebre destra",   'd', 11, LID,  544, 2400, 180, { 100, 100, 170 }, 170, 0, 0, -1 },
#elif TESTA == 3
  { "X (sx/dx)",         'x', 4,  AXIS, 544, 2400, 180, {  60,  95, 130 }, 95,  0, 0, -1 },
  { "Y (su/giu')",       'y', 6,  AXIS, 544, 2400, 180, {   0,  20,  40 }, 20,  0, 0, -1 },
  { "palpebre sinistra", 's', 10, LID,  544, 2400, 180, { 105, 105, 180 }, 180, 0, 0, -1 },
  { "palpebre destra",   'd', 11, LID,  544, 2400, 180, { 105, 105, 180 }, 180, 0, 0, -1 },
#elif TESTA == 1
  { "X (sx/dx)",         'x', 4,  AXIS, 544, 2400, 180, { 100, 125, 150 }, 125, 0, 0, -1 },
  { "Y (su/giu')",       'y', 6,  AXIS, 544, 2400, 180, {  40,  60,  80 }, 60,  0, 0, -1 },
  { "palpebre sinistra", 's', 10, LID,  544, 2400, 180, {  60,  60, 110 }, 110, 0, 0, -1 },
  { "palpebre destra",   'd', 11, LID,  544, 2400, 180, {  80,  80,  20 }, 20,  0, 0, -1 },
#else
  { "X (sx/dx)",         'x', 4,  AXIS, 544, 2400, 180, {  60,  85, 110 }, 85,  0, 0, -1 },
  { "Y (su/giu')",       'y', 6,  AXIS, 544, 2400, 180, {  40,  70, 100 }, 70,  0, 0, -1 },
  { "palpebre sinistra", 's', 10, LID,  544, 2400, 180, { 110, 110, 170 }, 170, 0, 0, -1 },
  { "palpebre destra",   'd', 11, LID,  544, 2400, 180, {  50,  50,   0 }, 0,   0, 0, -1 },
#endif
  { "mandibola",         'j', 0,  JAW,  500, 2500, 180, { 10, 35,  60 }, 10,  0, 0, -1 },
};
const uint8_t N_JOINTS = sizeof(J) / sizeof(J[0]);
enum { IX, IY, ILL, ILR, IJAW };

uint8_t sel = IX;
float slewDegS = SLEW_DEFAULT;
bool pulses = false, pcaOk = false;
uint32_t lastUpdate = 0, lastCharAt = 0, lastPcaTry = 0;
char line[64];
uint8_t lineLen = 0;

// Sequenza (v / k / t): punti con il valore di X e, per k, di Y
const uint8_t TOUR_MAX = 12;
float tourA[TOUR_MAX], tourB[TOUR_MAX];
uint8_t tourLen = 0, tourSel = 0, tourIdx = 0;
bool tourPair = false, tourLoop = false;    // pair: X+Y insieme; loop: giro invece di andata/ritorno
int8_t tourDir = 1;
uint32_t tourNext = 0;

// ----------------------------------------------------------- PCA9685
float pcaHz = 50.0f;
void pcaWrite8(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(PCA_ADDR); Wire.write(reg); Wire.write(v); Wire.endTransmission();
}
bool pcaBegin() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);
  bool found = false;
  for (uint8_t a = 0x40; a <= 0x4F && !found; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { PCA_ADDR = a; found = true; }
  }
  if (!found) return false;
  uint8_t pre = (uint8_t)(PCA_OSC_HZ / (4096.0f * 50.0f) + 0.5f) - 1;
  pcaHz = PCA_OSC_HZ / (4096.0f * (pre + 1));
  pcaWrite8(0x00, 0x10);                     // MODE1: sleep (per cambiare prescaler)
  pcaWrite8(0xFE, pre);                      // PRE_SCALE
  pcaWrite8(0x00, 0x20);                     // MODE1: sveglia + auto-incremento
  delay(1);
  pcaWrite8(0x00, 0xA0);                     // restart
  pcaWrite8(0x01, 0x04);                     // MODE2: totem-pole
  return true;
}
void pcaChannel(uint8_t ch, uint16_t on, uint16_t off) {
  Wire.beginTransmission(PCA_ADDR);
  Wire.write(0x06 + 4 * ch);
  Wire.write(on & 0xFF); Wire.write(on >> 8); Wire.write(off & 0xFF); Wire.write(off >> 8);
  Wire.endTransmission();
}

float degToUs(const Joint &j, float deg) { return j.usMin + (j.usMax - j.usMin) * deg / j.span; }

void writeJoint(Joint &j) {
  int ticks = (int)(degToUs(j, j.cur) * 4096.0f * pcaHz / 1000000.0f + 0.5f);
  if (ticks == j.lastTicks) return;
  j.lastTicks = ticks;
  pcaChannel(j.ch, 0, ticks);
}

void pulsesOff() {
  for (uint8_t i = 0; i < N_JOINTS; i++) { pcaChannel(J[i].ch, 0, 0x1000); J[i].lastTicks = -1; }
  pulses = false;
}

// ----------------------------------------------------------- seriale
const char *markName(const Joint &j, uint8_t k) {
  static const char *const AX[]  = { "estremo -1 (sx di chi guarda / basso)", "centro", "estremo +1 (dx di chi guarda / alto)" };
  static const char *const LD[]  = { "CHIUSE", "-", "APERTE" };
  static const char *const JW[]  = { "CHIUSA", "-", "APERTA" };
  return j.kind == AXIS ? AX[k] : j.kind == LID ? LD[k] : JW[k];
}

void printJoint(const Joint &j) {
  Serial.print(j.name); Serial.print(F(" (canale ")); Serial.print(j.ch); Serial.print(F("): "));
  Serial.print(j.target, 1); Serial.print(F(" gradi = "));
  Serial.print(degToUs(j, j.target), 0); Serial.println(F(" us"));
}

void printStatus() {
  Serial.print(F("EyeD85_taratura  PCA9685 0x")); Serial.print(PCA_ADDR, HEX);
  Serial.print(pcaOk ? F(" ok") : F(" NON TROVATA"));
  Serial.print(pulses ? F("  impulsi ON") : F("  impulsi OFF (servo liberi)"));
  Serial.print(F("  velocita' ")); if (slewDegS > 0) { Serial.print(slewDegS, 0); Serial.println(F(" gradi/s")); } else Serial.println(F("MAX"));
  for (uint8_t i = 0; i < N_JOINTS; i++) {
    const Joint &j = J[i];
    Serial.print(i == sel ? F(" > ") : F("   ")); Serial.print(j.key); Serial.print(' '); printJoint(j);
    Serial.print(F("       memorizzati: 1 = ")); Serial.print(j.mark[0], 1);
    if (j.kind == AXIS) { Serial.print(F("  2 = ")); Serial.print(j.mark[1], 1); }
    Serial.print(F("  3 = ")); Serial.println(j.mark[2], 1);
  }
}

void printHelp() {
  Serial.println(F("x y s d j = seleziona (X, Y, palpebra Sx, palpebra Dx, mandibola) | x75 = X a 75 gradi"));
  Serial.println(F("+ - ++ -- = 1 / 5 gradi | 1 2 3 = memorizza estremo -1 / centro / +1 | g1 g2 g3 = vai al memorizzato"));
  Serial.println(F("v = prova dinamica tra 1 e 3 | k = angoli X+Y | t130,136 = sequenza | w60 = gradi/s (w0 = max)"));
  Serial.println(F("c = riposo | p = righe per config.h | o = servo liberi | ? = stato"));
}

void printConfig() {
  Serial.println(F("// --- da incollare in EyeD85_mandibola/config.h (e EyeD85_random/config.h) ---"));
  static const char *const VAR[] = { "AxisCal CAL_X     = { ", "AxisCal CAL_Y     = { ",
                                     "LidCal  CAL_LID_L = { ", "LidCal  CAL_LID_R = { ",
                                     "JawCal CAL_JAW = { " };
  for (uint8_t i = 0; i < N_JOINTS; i++) {
    const Joint &j = J[i];
    Serial.print(F("const ")); Serial.print(VAR[i]);
    Serial.print(j.mark[0], 1); Serial.print(F("f, "));
    if (j.kind == AXIS) { Serial.print(j.mark[1], 1); Serial.print(F("f, ")); }
    Serial.print(j.mark[2], 1); Serial.println(F("f };"));
  }
}

Joint *jointByKey(char c) {
  for (uint8_t i = 0; i < N_JOINTS; i++) if (J[i].key == c) { sel = i; return &J[i]; }
  return nullptr;
}

void moveTo(Joint &j, float deg) {
  j.target = constrain(deg, 0.0f, j.span);
  pulses = true;
  printJoint(j);
}

void startTour(uint8_t n, bool pair, bool loopMode) {
  tourLen = n; tourSel = sel; tourPair = pair; tourLoop = loopMode;
  tourIdx = 0; tourDir = 1; tourNext = millis(); pulses = true;
}

void command() {
  char c = line[0];
  Joint &S = J[sel];
  if (c != '?' && c != 'p') tourLen = 0;     // un comando ferma la sequenza
  if (Joint *j = jointByKey(c)) {
    if (line[1]) moveTo(*j, atof(line + 1));
    else { Serial.print(F("selezionato: ")); printJoint(*j); }
  } else if (c == '+' || c == '-') {
    float step = line[1] == c ? 5.0f : 1.0f;
    moveTo(S, S.target + (c == '+' ? step : -step));
  } else if (c >= '1' && c <= '3') {
    uint8_t k = c - '1';
    if (k == 1 && S.kind != AXIS) { Serial.println(F("solo X e Y hanno il centro: 1 = chiuse/chiusa, 3 = aperte/aperta")); return; }
    S.mark[k] = S.target;
    Serial.print(S.name); Serial.print(F(": ")); Serial.print(markName(S, k));
    Serial.print(F(" = ")); Serial.print(S.target, 1); Serial.println(F(" gradi"));
  } else if (c == 'g') {
    uint8_t k = line[1] - '1';
    if (k > 2 || (k == 1 && S.kind != AXIS)) { Serial.println(F("g1, g3 (g2 solo per X e Y)")); return; }
    moveTo(S, S.mark[k]);
  } else if (c == 'v') {
    tourA[0] = S.mark[0]; tourA[1] = S.mark[2];
    startTour(2, false, false);
    Serial.print(F("prova dinamica ")); Serial.print(S.name); Serial.print(F(": "));
    Serial.print(S.mark[0], 1); Serial.print(F(" <-> ")); Serial.print(S.mark[2], 1);
    Serial.print(F(" a ")); if (slewDegS > 0) { Serial.print(slewDegS, 0); Serial.println(F(" gradi/s")); } else Serial.println(F("velocita' MAX"));
  } else if (c == 'k') {
    const Joint &X = J[IX], &Y = J[IY];
    const float px[] = { X.mark[1], X.mark[0], X.mark[2], X.mark[2], X.mark[0], X.mark[1], X.mark[0], X.mark[2] };
    const float py[] = { Y.mark[1], Y.mark[2], Y.mark[2], Y.mark[0], Y.mark[0], Y.mark[1], Y.mark[1], Y.mark[1] };
    for (uint8_t i = 0; i < 8; i++) { tourA[i] = px[i]; tourB[i] = py[i]; }
    startTour(8, true, true);
    Serial.println(F("angoli: centro, alto-sx, alto-dx, basso-dx, basso-sx, centro, sx, dx (in giro)"));
  } else if (c == 't') {
    char *p = line + 1;
    uint8_t n = 0;
    while (*p && n < TOUR_MAX) {
      char *end;
      double v = strtod(p, &end);
      if (end == p) break;
      tourA[n++] = constrain(v, 0.0, (double)S.span);
      p = end;
      if (*p == ',') p++; else break;
    }
    if (n < 2) { Serial.println(F("sequenza: almeno 2 valori, es. t130,136,142")); return; }
    startTour(n, false, false);
    Serial.print(F("sequenza ")); Serial.print(S.name); Serial.print(F(": ")); Serial.print(n); Serial.println(F(" valori"));
  } else if (c == 'w') {
    slewDegS = max(0.0f, (float)atof(line + 1));
    Serial.print(F("velocita': ")); if (slewDegS > 0) { Serial.print(slewDegS, 0); Serial.println(F(" gradi/s")); } else Serial.println(F("MAX (quella del servo)"));
  } else if (c == 'c') {
    for (uint8_t i = 0; i < N_JOINTS; i++) J[i].target = J[i].rest;
    pulses = true;
    Serial.println(F("riposo: occhi al centro, palpebre aperte, bocca chiusa"));
  } else if (c == 'p') {
    printConfig();
  } else if (c == 'o') {
    pulsesOff();
    Serial.println(F("impulsi OFF: servo liberi"));
  } else if (c == '?') {
    printStatus();
  } else {
    printHelp();
  }
}

// Comandi terminati da Invio; senza fine riga partono dopo 80 ms di silenzio
void handleSerial(uint32_t now) {
  while (Serial.available()) {
    char c = Serial.read();
    lastCharAt = now;
    if (c == '\n' || c == '\r') {
      if (lineLen) { line[lineLen] = 0; command(); lineLen = 0; }
    } else if (c != ' ' && lineLen < sizeof(line) - 1) {
      line[lineLen++] = c;
    }
  }
  if (lineLen && now - lastCharAt > 80) { line[lineLen] = 0; command(); lineLen = 0; }
}

void tourStep(uint32_t now) {
  if (!tourLen || (int32_t)(now - tourNext) < 0) return;
  if (tourPair) {
    J[IX].target = tourA[tourIdx]; J[IY].target = tourB[tourIdx];
    Serial.print(F("X = ")); Serial.print(tourA[tourIdx], 1); Serial.print(F("  Y = ")); Serial.println(tourB[tourIdx], 1);
  } else {
    Joint &j = J[tourSel];
    j.target = tourA[tourIdx];
    Serial.print(j.name); Serial.print(F(" = ")); Serial.println(j.target, 1);
  }
  tourNext = now + TOUR_MS;
  if (tourLoop) { tourIdx = (tourIdx + 1) % tourLen; return; }
  if (tourIdx + tourDir < 0 || tourIdx + tourDir >= tourLen) tourDir = -tourDir;
  tourIdx += tourDir;
}

// ----------------------------------------------------------- main
void startServos() {
  for (uint8_t i = 0; i < N_JOINTS; i++) {
    J[i].cur = J[i].target;
    J[i].lastTicks = -1;
    writeJoint(J[i]);
    delay(ATTACH_STEP_MS);
  }
  pulses = true;
}

void setup() {
  Serial.begin(115200);
#if defined(ESP8266)
  WiFi.mode(WIFI_OFF);
#endif
  delay(200);
  for (uint8_t i = 0; i < N_JOINTS; i++) J[i].target = J[i].rest;
  Serial.println();
  Serial.println(F("EyeD85_taratura: occhi al centro, palpebre aperte, bocca chiusa"));
  pcaOk = pcaBegin();
  if (pcaOk) startServos();
  else Serial.println(F("ERRORE: PCA9685 non risponde (SDA/SCL, VCC 3.3 V, GND comune, indirizzo)"));
  printStatus();
  printHelp();
  lastUpdate = lastPcaTry = millis();
}

void loop() {
  uint32_t now = millis();
  handleSerial(now);
  if (now - lastUpdate < UPDATE_MS) return;
  float maxStep = slewDegS > 0 ? slewDegS * (now - lastUpdate) / 1000.0f : 1000.0f;
  lastUpdate = now;
  if (!pcaOk) {
    if (now - lastPcaTry > 2000) {
      lastPcaTry = now;
      pcaOk = pcaBegin();
      if (pcaOk) { Serial.println(F("PCA9685 trovata")); startServos(); }
    }
    return;
  }
  if (!pulses) return;
  tourStep(now);
  for (uint8_t i = 0; i < N_JOINTS; i++) {
    Joint &j = J[i];
    j.cur += constrain(j.target - j.cur, -maxStep, maxStep);
    writeJoint(j);
  }
}
