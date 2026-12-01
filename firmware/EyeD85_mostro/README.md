# EyeD85_mostro — occhi D85 + mandibola, movimenti mostruosi (ESP32/ESP8266 + PCA9685)

Uguale a [`EyeD85_mandibola`](../EyeD85_mandibola/README.md): stessi collegamenti, stessa taratura (`TESTA`
in `config.h`), stessa guardia palpebre (`LID_GUARD_*`), stessa mandibola e stessi comandi. Cambia il carattere degli occhi:

- **pochi battiti di ciglia**: uno ogni 3.5–9 s, raramente doppi o occhiolini;
- **tremito**: ogni 3–10 s, durante una fissazione, la X oscilla veloce sinistra/destra di poco
  (25–45 % della mezza corsa, 70–110 ms per mezza oscillazione, 6–16 mezze oscillazioni), la Y resta ferma;
- **scatti**: il 15 % degli spostamenti diventa 2–5 scatti rapidi della X da un lato all'altro
  (fino al 50–90 % della corsa), poi lo sguardo torna dov'era.

Umore fisso `curioso` (`FIXED_MOOD = 1`). Niente micro-movimenti (`MICRO_AMP = 0`): sulla testa in movimento non si vedrebbero. Comandi in più (Monitor seriale 115200): `t` tremito adesso,
`k` scatti adesso.

Regolazioni in `config.h`, blocco **MOSTRO**: `TREMOR_*` (ogni quanto, ampiezza, velocità, durata del tremito),
`SCATTI_*` (probabilità, quanti, fin dove, velocità); `BLINK_*` per i battiti.
