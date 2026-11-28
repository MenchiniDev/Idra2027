# EyeD85_calmo — occhi D85 + mandibola, personalità calma

Stesso hardware, canali, comandi e taratura di [`EyeD85_mandibola`](../EyeD85_mandibola/README.md)
(ESP32 DevKit o ESP8266 + PCA9685; 0 = mandibola, 4 = X, 6 = Y, 10/11 = palpebre). Cambia il **carattere**:
movimenti più lenti e rilassati, ma sempre **larghi su tutta la corsa tarata**.

| | `EyeD85_mandibola` | `EyeD85_calmo` |
|---|---|---|
| saccade da un angolo all'altro (~2.8 unità) | ~0.6 s | ~1.4 s |
| fissazione | 0.25–1.6 s | 0.9–3.5 s |
| scansioni lente (morbide) | 10 %, 3–6× | 35 %, 2–4× |
| verso bordi e angoli | 40 % | 55 % |
| ampiezza degli umori | 0.75–1.0 | 0.9–1.0 |
| umori | calmo, curioso, **agitato**, assonnato | calmo, curioso, **sognante**, assonnato |
| palpebre a riposo | 0.95 (sgranati) | 0.85 (rilassati) |
| battiti | ogni 1.5–4.5 s, rapidi | ogni 3–8 s, lenti; pochi doppi e occhiolini |
| micro-movimenti | 0.05 | 0.02 |
| mandibola | ogni 2.5–9 s, morsi a raffica | ogni 6–16 s, soprattutto sbadigli e borbottii, un morso alla volta |

## Taratura
I valori `CAL_X`, `CAL_Y`, `CAL_LID_L`, `CAL_LID_R` e `CAL_JAW` in `config.h` si trovano con
[`EyeD85_taratura`](../EyeD85_taratura/README.md): il comando `p` stampa le righe da incollare qui.
Per sfruttare tutta l'ampiezza, gli estremi devono essere quelli **veri** della corsa libera (provati con
`w0` + `v`/`k`).

## Regolare il carattere (`config.h`)
- più lento / più veloce: `SACCADE_BASE_MS`, `SACCADE_PER_UNIT`, oppure `SPEED_SCALE` (tutto insieme);
- più o meno largo: `RANGE_X`, `RANGE_Y`, `EXTREME_PROB`;
- più o meno scansioni lente: `GLANCE_PROB`, `GLANCE_MUL_MIN/MAX`;
- umori e azioni della mandibola: tabelle `MOODS` e `JAW_W` nel `.ino`.
