// =====================================================================
//  EyeD85_mostro — configurazione (unico file da toccare per tarare)
// =====================================================================
//  Come EyeD85_mandibola (stessa taratura, stessi angoli tagliati) con
//  movimenti MOSTRUOSI: pochi battiti, tremiti veloci sinistra/destra e
//  sguardi a scatti da un lato all'altro (parametri MOSTRO_* in fondo).
//  Occhi + MANDIBOLA:
//  Occhi EyeMech D85 (mechanical/eyes/eyemech_D85): 4 servo SG90/MG90S
//  e il servo grande della mandibola (DS3225, 25 kg) sulla stessa PCA9685,
//  comandata da un ESP8266 (ESP-12F) oppure da un ESP32 (DevKit).
//    mandibola: canale 0, 0 = chiusa, 1 = tutta aperta
//    X        : i due bulbi insieme, sinistra/destra
//    Y        : i due bulbi insieme, su/giu'
//    palpebre : un servo per occhio (superiore + inferiore insieme)
//
//  Convenzione dei valori (indipendente da come e' montato il servo):
//    X        : -1 = verso la sinistra di chi guarda gli occhi, 0 = davanti,
//               +1 = verso la destra di chi guarda
//    Y        : -1 = in basso, 0 = davanti, +1 = in alto
//    palpebre :  0 = chiuse, 1 = tutte aperte
//  La taratura e' in GRADI del servo, come nel codice di Will
//  (0..180 = 544..2400 us). I valori si trovano con lo sketch EyeD85_zero:
//  il suo comando 'p' stampa le righe CAL_* gia' pronte da incollare qui.
//  Se un asse va al contrario basta scambiare neg/pos.
// =====================================================================
#pragma once
#include <stdint.h>

// ---------------------------------------------------------------------
//  Hardware
// ---------------------------------------------------------------------
#if defined(ESP32)
const uint8_t PIN_SDA = 21;                // ESP32 DevKit: I2C standard GPIO21 = SDA
const uint8_t PIN_SCL = 22;                //               GPIO22 = SCL
#else
const uint8_t PIN_SDA = 4;                 // GPIO4 = D2 (NodeMCU, Wemos D1 mini)
const uint8_t PIN_SCL = 5;                 // GPIO5 = D1
#endif
const uint8_t PCA_ADDR = 0x40;             // indirizzo I2C della PCA9685 (default)
const float   PCA_OSC_HZ = 25000000.0f;    // oscillatore interno (tarare se il centro e' spostato)
const uint8_t CH_X = 4, CH_Y = 6, CH_LID_L = 10, CH_LID_R = 11;   // canali PCA9685 (0-based)
const float   US_0 = 544.0f, US_180 = 2400.0f;                    // gradi -> microsecondi

// ---------------------------------------------------------------------
//  Taratura (gradi del servo) = corsa massima usata. Provata sulla D85
//  montata (25/10/2026, con EyeD85_zero):
//    X : gradi bassi = occhi verso la sinistra di chi guarda; ritarato il
//        24/11/2026 sulla testa con ESP32 (EyeD85_taratura): corsa libera
//        20..110, centro a meta' (65);
//    Y : 50 = sguardo in basso, libero; in alto a 130 tocca la base, a 124
//        e' libero da fermo ma nel movimento batte ancora, anche a 119
//        (il servo sfora con i pezzi pesanti): 53..109;
//    palpebre : 90 = chiuse (squadrette montate a 90 come Will), 80 gradi
//        di corsa fino ad aperte: sinistra 90 -> 170, destra 90 -> 10.
//  Restare DENTRO la corsa libera: un SG90 contro un fermo va in stallo,
//  assorbe ~0.7 A e scalda.
// ---------------------------------------------------------------------
//  28/11/2026: ritarata con taratura_guidata.ps1 (servo nuovi); i valori di X
//  e Y erano stati scritti scambiati (cavi X/Y invertiti) e sono stati rimessi
//  al loro posto: X sul canale 4, Y sul canale 6.
//  29/11/2026: TESTA sceglie la taratura della testa su cui si carica.
//    1 = testa 1: X e palpebre come prima (54-90-139, sx 90->170, dx 90->10),
//        Y presa dalla testa 2 (prima 53-90-109: lo sguardo era troppo in basso)
//    2 = testa 2: taratura del 28/11/2026
//    3 = testa 3, occhio singolo su NodeMCU (13/12/2026, come EyeD85_singolo):
//        solo occhio sinistro, niente palpebra destra (canale 11) e niente mandibola
//  13/12/2026: testa 1 aggiornata alla taratura dell'08/12/2026 (come EyeD85_mandibola)
#define TESTA 3
struct AxisCal { float neg, mid, pos; };   // gradi a -1, 0, +1
struct LidCal  { float closed, open; };     // gradi a 0 e 1
#if TESTA == 3
const AxisCal CAL_X     = { 65.0f, 92.5f, 120.0f };
const AxisCal CAL_Y     = { 0.0f, 20.0f, 40.0f };
const LidCal  CAL_LID_L = { 105.0f, 180.0f };
const LidCal  CAL_LID_R = { 105.0f, 180.0f };   // canale 11: nessun servo su questa testa
#elif TESTA == 1
const AxisCal CAL_X     = { 100.0f, 125.0f, 150.0f };
const AxisCal CAL_Y     = { 40.0f, 60.0f, 80.0f };
const LidCal  CAL_LID_L = { 60.0f, 110.0f };
const LidCal  CAL_LID_R = { 80.0f, 20.0f };
#else
const AxisCal CAL_X     = { 40.0f, 80.0f, 120.0f };
const AxisCal CAL_Y     = { 10.0f, 45.0f, 80.0f };
const LidCal  CAL_LID_L = { 90.0f, 170.0f };
const LidCal  CAL_LID_R = { 80.0f, 10.0f };
#endif

// ---------------------------------------------------------------------
//  Range del movimento (frazione della corsa tarata, 0..1): movimento
//  "teatrale", usa tutta la corsa. Per uno sguardo piu' naturale:
//  RANGE_X 0.9, RANGE_Y 0.7, EXTREME_PROB 0.
// ---------------------------------------------------------------------
const float RANGE_X = 1.00f;
const float RANGE_Y = 1.00f;
const float EXTREME_PROB = 0.40f;    // prob. di guardare verso un bordo o un angolo

// ---------------------------------------------------------------------
//  Guardia palpebre (29/11/2026), misurata sul simulatore 3D dell'assieme
//  (docs/simulatore/): con X verso un lato o la pupilla in basso, le palpebre
//  APERTE arretrano e il loro tirante sbatte contro il tirante nero di X.
//  Invece di tagliare il movimento degli occhi si limita l'apertura delle
//  palpebre: LID_GUARD_MAP = apertura massima (%) senza collisioni, per
//  gradi del servo dal centro (vale per tutte e due le teste).
//  Righe: Y da +35 (su) a -35 (giu') gradi, passo 7.
//  Colonne: |X| da 0 a 50 gradi (sinistra o destra), passo 10.
//  Negativo = picchia anche a palpebre chiuse: li' gli occhi vengono
//  riavvicinati al centro (solo negli angoli in basso).
//  LID_GUARD_MARGIN = margine tolto ai valori misurati (stampe, giochi);
//  LID_GUARD_MIN_OPEN = sotto questa apertura gli occhi non ci vanno
//  (sennò sembrerebbero chiusi). LID_GUARD = false spegne tutto.
// ---------------------------------------------------------------------
const bool   LID_GUARD          = true;
const float  LID_GUARD_MARGIN   = 0.05f;
const float  LID_GUARD_MIN_OPEN = 0.10f;
const int8_t LID_GUARD_MAP[11][6] = {
  //  0   10   20   30   40   50   |X| gradi
  {  88,  88,  88,  88,  88,  88 },   // Y +35 (tutto su: palpebra inferiore contro il telaio X)
  { 100, 100, 100, 100, 100,  88 },   //   +28
  { 100, 100, 100, 100,  97,  75 },   //   +21
  { 100, 100, 100, 100,  86,  64 },   //   +14
  { 100, 100, 100,  92,  75,  53 },   //    +7
  { 100,  98,  91,  81,  64,  42 },   //     0
  {  92,  86,  80,  69,  52,  30 },   //    -7
  {  80,  75,  69,  58,  41,  19 },   //   -14
  {  69,  64,  58,  47,  30,   6 },   //   -21
  {  58,  53,  45,  36,  17,  -4 },   //   -28
  {  47,  41,  34,  23,   5, -12 },   // Y -35 (tutto giu')
};

// Palpebre a riposo e come seguono lo sguardo su/giu'
const float LID_OPEN_REST = 0.95f;   // apertura normale (occhi sgranati)
const float LID_LOOK_DOWN = 0.50f;   // guardando in basso scendono (fino a -0.50)
const float LID_LOOK_UP   = 0.10f;   // guardando in alto si aprono un po' di piu'
const float LID_REST_MIN  = 0.30f;

// ---------------------------------------------------------------------
//  Tempi (ms), poi moltiplicati per l'umore. SG90: ~0.1 s / 60 gradi a
//  5 V senza carico; i pezzi della D85 sono grandi, SPEED_SCALE li
//  rallenta tutti insieme.
// ---------------------------------------------------------------------
const uint16_t FIX_MIN_MS        = 250;   // quanto resta fermo a guardare un punto
const uint16_t FIX_MAX_MS        = 1600;
const uint16_t SACCADE_BASE_MS   = 120;   // spostamento rapido dello sguardo
const uint16_t SACCADE_PER_UNIT  = 180;   // + ms per ogni unita' di distanza
const float    NEW_POINT_PROB    = 0.80f; // prob. di un punto nuovo invece di un piccolo spostamento
const float    GLANCE_PROB       = 0.10f; // prob. di uno spostamento lento (scansione)
const uint16_t BLINK_MIN_MS      = 3500;  // intervallo tra battiti di ciglia
const uint16_t BLINK_MAX_MS      = 9000;  // mostro: sbatte poco
const uint16_t BLINK_CLOSE_MS    = 110;
const uint16_t BLINK_HOLD_MS     = 50;
const uint16_t BLINK_OPEN_MS     = 190;
const float    DOUBLE_BLINK_PROB = 0.05f;
const float    BLINK_AFTER_BIG   = 0.10f; // prob. di sbattere dopo un grande spostamento
const float    WINK_PROB         = 0.04f; // prob. che un battito sia un occhiolino
const uint16_t WINK_HOLD_MS      = 450;
const float    MICRO_AMP         = 0.0f;  // micro-movimenti durante la fissazione (0 = off)
// Umore: -1 = cambia a caso ogni MOOD_MIN_MS..MOOD_MAX_MS tra tutti quelli
// della tabella MOODS nel .ino; oppure fisso, per dare a ogni testa il suo:
//   0 = calmo, 1 = curioso, 2 = agitato, 3 = assonnato
const int8_t   FIXED_MOOD        = 1;
const uint32_t MOOD_MIN_MS       = 60000UL;   // l'umore cambia ogni 1-4 minuti
const uint32_t MOOD_MAX_MS       = 240000UL;

// ---------------------------------------------------------------------
//  MOSTRO: movimenti strani
//  Tremito: durante una fissazione la X oscilla veloce sinistra/destra di
//  poco attorno al punto guardato (come un nistagmo), la Y resta ferma.
//  Scatti: invece di una saccade normale, 2-5 spostamenti rapidi della X da
//  un lato all'altro (la Y resta dov'e'), poi torna al punto di prima.
//  Comandi seriali: t = tremito adesso, k = scatti adesso.
// ---------------------------------------------------------------------
const uint32_t TREMOR_MIN_MS      = 3000;   // ogni quanto puo' partire un tremito
const uint32_t TREMOR_MAX_MS      = 10000;
const float    TREMOR_AMP_MIN     = 0.25f;  // ampiezza (frazione della mezza corsa X): solo medi e grandi,
const float    TREMOR_AMP_MAX     = 0.45f;  // quelli piccoli sulla testa in movimento non si vedono
const uint16_t TREMOR_HALF_MIN_MS = 70;     // durata di mezza oscillazione
const uint16_t TREMOR_HALF_MAX_MS = 110;
const uint8_t  TREMOR_HALF_MIN    = 6;      // quante mezze oscillazioni
const uint8_t  TREMOR_HALF_MAX    = 16;
const float    SCATTI_PROB        = 0.15f;  // prob. che uno spostamento sia a scatti
const uint8_t  SCATTI_MIN         = 2;      // quanti scatti sinistra/destra
const uint8_t  SCATTI_MAX         = 5;
const float    SCATTI_AMP_MIN     = 0.50f;  // fin dove arriva la X (0..1)
const float    SCATTI_AMP_MAX     = 0.90f;
const uint16_t SCATTI_MOVE_MS     = 110;    // durata di ogni scatto
const uint16_t SCATTI_HOLD_MIN_MS = 60;     // pausa tra uno scatto e l'altro
const uint16_t SCATTI_HOLD_MAX_MS = 220;

// Scala globale della velocita': < 1 per bulbi grandi/pesanti
const float SPEED_SCALE = 1.0f;

// Avvio: un servo alla volta (meno spunto sull'alimentazione)
const uint16_t ATTACH_STEP_MS = 250;

// ---------------------------------------------------------------------
//  MANDIBOLA: servo DS3225 (25 kg) sul canale 0 della PCA9685.
//  Il DS3225 vuole impulsi da 500 a 2500 us: sulla versione "180" sono
//  0..180 gradi, sulla versione "270" 0..270 (scritto sull'etichetta o
//  sulla scatola): in quel caso JAW_DEG_SPAN = 270.
//  Gradi: 0 = chiusa (squadretta montata col servo a 0 e la bocca chiusa),
//  60 = tutta aperta, da tarare insieme sulla testa (comando m<gradi>,
//  es. m45). "Chiusa" = denti che si toccano appena, NON oltre: un servo
//  da 25 kg che spinge contro il cranio va in stallo (2-3 A) e scalda.
// ---------------------------------------------------------------------
const uint8_t CH_JAW = 0;
const float   JAW_US_MIN = 500.0f, JAW_US_MAX = 2500.0f, JAW_DEG_SPAN = 180.0f;
struct JawCal { float closed, open; };     // gradi a 0 (chiusa) e 1 (tutta aperta)
#if TESTA == 1
const JawCal CAL_JAW = { 40.0f, 70.0f };   // 08/12/2026: tarata sul pezzo con taratura_mandibola.ps1
#else
const JawCal CAL_JAW = { 10.0f, 60.0f };   // 10 = chiusa (0 era troppo), 60 = aperta; da tarare sul pezzo
#endif
const float  JAW_MAX_TRAVEL = 90.0f;       // sicurezza: mai piu' di 90 gradi dalla chiusura (anche col comando m)

// Ritmo e velocita'
const uint16_t JAW_EVENT_MIN_MS = 2500;    // pausa tra un'azione e l'altra (poi x umore)
const uint16_t JAW_EVENT_MAX_MS = 9000;
const uint16_t JAW_FULL_MS      = 220;     // tempo minimo per TUTTA la corsa (DS3225: 0.16 s / 60
                                           // gradi a 5 V, a vuoto): piu' veloce sforza solo il servo
const float    JAW_REST         = 0.00f;   // apertura a riposo (0 = chiusa; 0.05 = un filo aperta)
const float    JAW_SYNC_EYES    = 1.0f;    // 1 = gli occhi reagiscono (sgranati col ruggito, palpebre
                                           // giu' con lo sbadiglio, niente battiti durante il ruggito);
                                           // 0 = occhi e mandibola indipendenti
