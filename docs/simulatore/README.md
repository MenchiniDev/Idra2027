# Simulatori degli occhi D85

Due pagine che fanno girare nel browser la stessa logica del firmware `EyeD85_mandibola` / `EyeD85_mostro`
(umori, sguardi, battiti, guardia palpebre `LID_GUARD_*`, comandi seriali `1`–`9`, `r`, `s`, `t`, `k`, `b`, `w`).

| Pagina | Cosa mostra |
|---|---|
| `banco_occhi.html` | la maschera in 2D: bulbi, palpebre e mandibola mossi dal firmware simulato |
| `meccanica_occhi/` | i pezzi STL dell'assieme D85 montati in 3D, con i servo simulati; i pezzi che si compenetrano per almeno 0,8 mm diventano **rossi** e finiscono nella lista "Collisioni" con la profondità |

## Aprirle sul PC
La pagina 3D carica `parti.txt` e `parti.json`, quindi serve un piccolo server locale:

```
cd docs/simulatore
python -m http.server 8766
```

poi aprire `http://localhost:8766/banco_occhi_index.html` oppure `http://localhost:8766/meccanica_occhi/index.html`.
(`banco_occhi.html` e `meccanica_occhi/meccanica-occhi.html` sono le versioni pubblicate come artifact,
senza intestazione; gli `index` le avvolgono per il browser.)

## Collisioni
Non contano i giunti: pezzi stampati insieme (palpebre + tiranti + squadretta, CoreY, XAxis), perni nei supporti,
linguette nei bulbi, e qualsiasi coppia che si tocca già nella posa di montaggio. Il resto viene controllato
ogni 70 ms (BVH di `three-mesh-bvh`). La cinematica dell'asse Y è approssimata a un parallelogramma, quindi
qualche millimetro di errore è possibile: vale come indicazione, la prova vera resta sulla testa.

## Rigenerare i pezzi
Dopo aver cambiato `mechanical/scripts/generate_eyemech.py`:

```
python docs/simulatore/tools/export_asm.py . <cartella_temp>
python docs/simulatore/tools/pack.py <cartella_temp> <cartella_temp>
```

poi convertire `parti.bin` in base64 dentro `meccanica_occhi/parti.txt` e copiare `parti.json`.

## Guardia palpebre (`LID_GUARD_MAP` nel firmware)
La tabella del firmware è stata misurata qui: per ogni posizione di X e Y (passo 10° e 7°) la massima apertura
delle palpebre senza collisioni (`bancoDebug.probe(gradiX, gradiY, apertura)` dalla console della pagina 3D).
Verificata su una griglia fine (441 posizioni, palpebre al massimo consentito) e con 4 giri lunghi a servo in
movimento (mostro e mandibola, testa 1 e 2): zero collisioni; senza guardia, 65 collisioni in 24 s.
