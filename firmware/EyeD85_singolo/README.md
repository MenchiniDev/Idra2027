# EyeD85_singolo — testa a occhio singolo, carattere "sentinella" (ESP8266 + PCA9685)

Per la testa con **un solo occhio** (`mechanical/eyes/eyemech_D85/Testa_3_occhio_singolo`), **senza mandibola**.
Stessa logica di [`EyeD85_mandibola`](../EyeD85_mandibola/README.md) (sguardi, battiti, guardia palpebre
`LID_GUARD_*`), con un carattere suo che usa soprattutto l'**asse Y**.

## Collegamenti
| Canale PCA9685 | Servo |
|---|---|
| 4 | X — sinistra/destra |
| 6 | Y — su/giù |
| 10 | palpebre |

NodeMCU (ESP8266): SDA = D2, SCL = D1, VCC della PCA = 3V3, GND in comune; V+ dei servo dall'alimentatore.
Consumo misurato in movimento: 0,03–0,08 A.

## Taratura (`config.h`, `TESTA 3`)
Fatta il 01/12/2026 con `taratura_guidata.ps1 -Port COM8`:

```
const AxisCal CAL_X     = { 60.0f, 95.0f, 130.0f };
const AxisCal CAL_Y     = { 0.0f, 20.0f, 40.0f };
const LidCal  CAL_LID_L = { 105.0f, 180.0f };
```

Fuori da 60–130 l'asse X si incastra (soprattutto con la Y al centro) e il servo va in stallo: non allargarlo.

## Carattere "sentinella"
- **Y su tutta la corsa**, spesso tutta in alto o tutta in basso; le palpebre seguono lo sguardo (scendono
  guardando giù).
- **X meno della Y ma presente**: il 40 % delle volte resta vicina a dov'è (scarto fino a 0,25), le altre va a un punto nuovo fino all'85 % della corsa.
- **squadrare** (20 % delle volte): su e giù lento 2–4 volte, come chi ti guarda dalla testa ai piedi;
- **sguardo dal basso** (12 %): abbassa di scatto, resta 0,7–1,8 s, poi rialza lentissimo (1,4–2,6 s).
- Umore fisso **calmo**, battiti ogni 2,5–6 s, niente occhiolini.

## Comandi (Monitor seriale 115200)
`c`, `1`–`9` (pose ferme), `r` (movimento casuale), `b` (battito), `w`, `s` come in `EyeD85_mandibola`, più:
- `q` — squadrare, adesso;
- `g` — sguardo dal basso, adesso.

## Regolazioni (`config.h`)
- `RANGE_X`, `X_STAY_PROB`, `X_DRIFT` — quanto usa la X;
- `RANGE_Y`, `EXTREME_PROB` — quanto va agli estremi della Y;
- `SQUADRA_*`, `DALBASSO_*` — frequenza e tempi dei due gesti;
- `JAW_ON = false` — la mandibola resta spenta (canale 0 senza impulsi).

## Compilare e caricare
Scheda **NodeMCU 1.0 (ESP-12E Module)**, core esp8266:

```
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 -u -p COM8 .
```
