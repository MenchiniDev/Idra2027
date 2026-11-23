# Supporto del servo della mandibola (DS3225, 25 kg)

Due pezzi stampati, uniti da 2 viti M4 che scorrono in un'asola: il servo della mandibola sta in una **culla**
appesa a un **piatto incollato a caldo sotto la base degli occhi**, con l'**altezza regolabile** (corsa 26 mm).
È il supporto dei primi piatti di stampa (ramo `teste-piatti-D85`, `mechanical/jaw/`), rimesso qui identico:
stessi STL, byte per byte.

![Supporto mandibola](../../docs/img/mandibola_jawmount.png)

| Pezzo | Cosa fa |
|---|---|
| `JawMount_Culla` | piastra con la **finestra del servo** (corpo nella finestra, orecchie avvitate sulla piastra, albero orizzontale perpendicolare alla piastra) + **braccio verso l'alto con l'asola**; costole sul retro. 64 × 94.6 × 14 mm |
| `JawMount_Testa` | **piatto 64 × 44** da incollare a caldo sotto la base degli occhi (gli 8 fori passanti si riempiono di colla e fanno da rivetti) + **codolo** con 2 fori M4 che si appoggia davanti al braccio della culla; 3 fazzoletti. 64 × 44 × 66 mm |

Servo: **DSservo DS3225 (Red)**, 25 kg: corpo 40 × 20 × 40.4, orecchie 54.5, fori 49.5 × 10 (fori pilota Ø2.6
nella piastra per autofilettanti M3; per viti M3 passanti allargarli a 3.2).

**Altezza** dalla "bocca" del servo (bordo superiore della finestra) alla faccia superiore del piatto, cioè al
fondo della base: **72–98 mm** (85 a metà corsa).

## Viti
| Dove | Viti | Dadi | Rondelle |
|---|---|---|---|
| Servo → culla | 4 × **M3×12** autofilettanti (o le viti del servo) | — | — |
| Testa → culla (asola) | 2 × **M4×25** | 2 × M4 | 4 × M4 |

## Montaggio
1. Servo nella **culla**: corpo nella finestra, orecchie sulla piastra, 4 autofilettanti.
2. **Codolo** della testa davanti al braccio della culla, 2 viti M4 con rondelle nei fori del codolo e nell'asola,
   dadi dietro, poco stretti.
3. Sulla testa: trovare la posizione e l'altezza in cui l'albero del servo è sull'asse della cerniera della
   mandibola (albero parallelo all'asse degli occhi), serrare le 2 viti.
4. **Incollare a caldo** il piatto sotto la base, abbondando: la colla passa negli 8 fori e fa da rivetto.
5. Squadretta del servo sulla mandibola. Taratura della corsa (chiusa / aperta) col firmware: comando `m<gradi>`
   e `CAL_JAW` in `firmware/EyeD85_mandibola/config.h` (canale 0 della PCA9685).

## Stampa
- La culla si stampa **sulla faccia anteriore** (costole in su), la testa **col piatto sul piano** e il codolo in
  piedi (alta 66 mm): come nella figura dei primi piatti.
- Piatto pronto in [`stampa/`](stampa/): i 2 pezzi della mandibola insieme alle palpebre sinistre e ai pezzi
  dell'occhio singolo (contenuto, tempi e grammi nel suo `README.md`).

## Rigenerare
```bash
pip install trimesh manifold3d numpy
python mechanical/mandibola/generate_jaw_mount.py                      # corsa 72..98 mm
python mechanical/mandibola/generate_jaw_mount.py --hmin 60 --hmax 86  # altra corsa (sempre 26 mm)
```
Con i valori di serie lo script rifà gli STL di `pezzi/` identici a questi.

Gli altri supporti sono sul ramo `archivio`: guida + slitta del 19/11 (flangia imbullonata sotto l'estremità
sinistra della base, corsa 80 mm) in `mechanical/mandibola_guida_slitta/`, traversa + braccio + culla dell'11/11
in `mechanical/mandibola/`.
