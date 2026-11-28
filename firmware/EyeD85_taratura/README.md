# EyeD85_taratura — fine corsa di X, Y, palpebre (e mandibola)

Sketch di taratura per la testa D85 **con le squadrette già montate** (per montarle serve invece
`EyeD85_zero`, che porta tutto a 90°). Gira su **ESP32 DevKit** (SDA = GPIO21, SCL = GPIO22) e su ESP8266,
stessi canali di `EyeD85_mandibola`: 0 = mandibola, 4 = X, 6 = Y, 10 / 11 = palpebre sx / dx.

All'accensione parte dai valori attuali di `EyeD85_mandibola/config.h`: occhi al centro, palpebre aperte,
bocca chiusa, velocità 60 °/s. Monitor seriale **115200**, comandi + Invio.

## Procedura
1. `x` seleziona X. Con `+` / `-` (1°) o `++` / `--` (5°), oppure `x130`, avvicinarsi al fine corsa
   **verso la destra di chi guarda** finché non tocca, poi tornare indietro di 2–3°: `3` lo memorizza.
   Verso sinistra: stessa cosa e `1`. Al centro (occhi dritti) `2`.
2. Prova dinamica: `w0` (velocità massima, come nel movimento casuale) e `v`: il servo va avanti e indietro
   tra 1 e 3. Se batte o ronza agli estremi, `w60`, togliere qualche grado e rimemorizzare. `c` o un
   altro comando ferma la prova.
3. Lo stesso per `y` (1 = basso, 2 = centro, 3 = alto), poi `k` con `w0`: X e Y insieme sui 4 angoli.
4. Palpebre: `s` e `d`, 1 = **chiuse** (si toccano appena), 3 = **aperte**. Prova con `v`.
5. Mandibola (facoltativo): `j`, 1 = chiusa (denti che si toccano appena, **non oltre**), 3 = aperta.
6. `p` stampa le righe `CAL_X`, `CAL_Y`, `CAL_LID_L`, `CAL_LID_R`, `CAL_JAW` da incollare in
   `EyeD85_mandibola/config.h`; poi ricaricare `EyeD85_mandibola`.

## Comandi
| Comando | Cosa fa |
|---|---|
| `x` `y` `s` `d` `j` | seleziona X, Y, palpebre sinistra, palpebre destra, mandibola |
| `x75` (`y..`, `s..`, `d..`, `j..`) | porta quel servo a 75° (decimali ammessi) |
| `+` `-` / `++` `--` | servo selezionato ±1° / ±5° |
| `1` `2` `3` | memorizza estremo −1 / centro (solo X, Y) / estremo +1 |
| `g1` `g2` `g3` | torna al valore memorizzato |
| `v` | prova dinamica tra 1 e 3 del servo selezionato, 1 s per estremo |
| `k` | X e Y insieme: centro, 4 angoli, sinistra, destra, in giro |
| `t130,136,142` | sequenza di valori (fino a 12), andata e ritorno |
| `w60` / `w0` | velocità in °/s / massima del servo |
| `c` | riposo (occhi al centro, palpebre aperte, bocca chiusa) |
| `p` | righe `CAL_*` per `config.h` |
| `o` | impulsi spenti: servo liberi |
| `?` / `h` | stato con i valori memorizzati / aiuto |

Restare dentro la corsa libera: un SG90 contro un fermo va in stallo (~0.7 A) e scalda, il DS3225 (2–3 A)
rompe i pezzi.
