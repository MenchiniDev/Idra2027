// =====================================================================
//  EyeD85_calmo — configurazione (unico file da toccare per tarare)
// =====================================================================
//  PERSONALITA' CALMA: come EyeD85_mandibola (stessa taratura CAL_*, da
//  ritrovare con EyeD85_taratura) ma movimenti lenti e rilassati, sempre
//  larghi su tutta la corsa. Occhi + MANDIBOLA:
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
//  13/12/2026: TESTA sceglie la taratura della testa, uguale a EyeD85_mandibola
//    1 = testa 1 (ritarata 08/12/2026), 2 = testa 2 (28/11/2026)
#define TESTA 1
struct AxisCal { float neg, mid, pos; };   // gradi a -1, 0, +1
struct LidCal  { float closed, open; };     // gradi a 0 e 1
#if TESTA == 1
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
//  Range del movimento (frazione della corsa tarata, 0..1): personalita'
//  calma ma LARGA, usa tutta la corsa e guarda spesso verso bordi e angoli.
// ---------------------------------------------------------------------
const float RANGE_X = 1.00f;
const float RANGE_Y = 1.00f;
const float EXTREME_PROB = 0.55f;    // prob. di guardare verso un bordo o un angolo

// Palpebre a riposo e come seguono lo sguardo su/giu'
const float LID_OPEN_REST = 0.85f;   // apertura normale (rilassata, non sgranata)
const float LID_LOOK_DOWN = 0.45f;   // guardando in basso scendono (fino a -0.50)
const float LID_LOOK_UP   = 0.10f;   // guardando in alto si aprono un po' di piu'
const float LID_REST_MIN  = 0.30f;

// ---------------------------------------------------------------------
//  Tempi (ms), poi moltiplicati per l'umore. SG90: ~0.1 s / 60 gradi a
//  5 V senza carico; i pezzi della D85 sono grandi, SPEED_SCALE li
//  rallenta tutti insieme.
// ---------------------------------------------------------------------
const uint16_t FIX_MIN_MS        = 900;    // quanto resta fermo a guardare un punto
const uint16_t FIX_MAX_MS        = 3500;
const uint16_t SACCADE_BASE_MS   = 260;   // spostamento rapido dello sguardo
const uint16_t SACCADE_PER_UNIT  = 420;   // + ms per ogni unita' di distanza
const float    NEW_POINT_PROB    = 0.90f; // prob. di un punto nuovo invece di un piccolo spostamento
const float    GLANCE_PROB       = 0.35f; // prob. di uno spostamento lento (scansione)
const float    GLANCE_MUL_MIN    = 2.0f;  // la scansione dura 2-4 volte una saccade
const float    GLANCE_MUL_MAX    = 4.0f;
const uint16_t BLINK_MIN_MS      = 3000;  // intervallo tra battiti di ciglia
const uint16_t BLINK_MAX_MS      = 8000;
const uint16_t BLINK_CLOSE_MS    = 170;
const uint16_t BLINK_HOLD_MS     = 90;
const uint16_t BLINK_OPEN_MS     = 340;
const float    DOUBLE_BLINK_PROB = 0.08f;
const float    BLINK_AFTER_BIG   = 0.25f; // prob. di sbattere dopo un grande spostamento
const float    WINK_PROB         = 0.03f; // prob. che un battito sia un occhiolino
const uint16_t WINK_HOLD_MS      = 600;
const float    MICRO_AMP         = 0.02f; // micro-movimenti durante la fissazione (0 = off)
// Umore: -1 = cambia a caso ogni MOOD_MIN_MS..MOOD_MAX_MS tra tutti quelli
// della tabella MOODS nel .ino; oppure fisso, per dare a ogni testa il suo:
//   0 = calmo, 1 = curioso, 2 = sognante, 3 = assonnato
const int8_t   FIXED_MOOD        = -1;
const uint32_t MOOD_MIN_MS       = 90000UL;   // l'umore cambia ogni 1.5-5 minuti
const uint32_t MOOD_MAX_MS       = 300000UL;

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
const uint16_t JAW_EVENT_MIN_MS = 6000;    // pausa tra un'azione e l'altra (poi x umore)
const uint16_t JAW_EVENT_MAX_MS = 16000;
const uint16_t JAW_FULL_MS      = 300;     // tempo minimo per TUTTA la corsa (DS3225: 0.16 s / 60
                                           // gradi a 5 V, a vuoto): piu' veloce sforza solo il servo
const float    JAW_REST         = 0.00f;   // apertura a riposo (0 = chiusa; 0.05 = un filo aperta)
const float    JAW_SYNC_EYES    = 1.0f;    // 1 = gli occhi reagiscono (sgranati col ruggito, palpebre
                                           // giu' con lo sbadiglio, niente battiti durante il ruggito);
                                           // 0 = occhi e mandibola indipendenti
