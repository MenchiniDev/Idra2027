# Piatto: supporto mandibola + palpebre sinistre + pezzi dell'occhio singolo

**1 piatto = 1 file**, tutto insieme sulla A1:
- i **2 pezzi del supporto della mandibola**, identici a quelli della figura dei primi piatti: `JawMount_Culla`
  (culla del servo con l'asola) e `JawMount_Testa` (piatto da incollare + codolo) — vedi [`../README.md`](../README.md);
- le **palpebre sinistre** già montate, `Palpebre_L_PIP` (le stesse delle teste a occhio singolo);
- i pezzi dell'**occhio singolo**: `XAxisA_singolo` (la metà dell'asse X con la sede del servo X, accorciata) e
  `CoreY_PIP` (il telaio con il gancio dell'asse Y).

Gli stessi pezzi del piatto 1 delle teste 3 e 4 (`Testa3_1di2_palpebre_CoreY_assiX`) **senza le 2 chiavette della
base**, più il supporto della mandibola.

## Come mandare in stampa
Aprire `Mandibola_palpebre-sx_CoreY_assiX.3mf` in **Bambu Studio** (pezzi già disposti, A1 0.4, 0.20 mm, Bambu PLA
Basic, supporti tree(auto) 30°, piatto Textured PEI), controllare piatto e supporti, **Taglia piatto**, **Stampa
piatto**. Dopo la stampa: nelle palpebre, nel `CoreY` e nell'asse X togliere i supporti e muovere a mano i giunti
print-in-place finché girano liberi.

Distanza minima tra i pezzi 3.9 mm, 3 mm dal bordo. Anteprima in `anteprime/`, STL già posizionati in `stl/`
(per rifare il piatto a mano), disposizione in `layout_piatti.json`.

<!-- tabella piatti: generata da mechanical/scripts/teste_D85.py -->

| Stampato | File da aprire in Bambu Studio | Pezzi | Contenuto | Tempo | Filamento | Altezza max |
|---|---|---|---|---|---|---|
| ☐ | [`Mandibola_palpebre-sx_CoreY_assiX.3mf`](Mandibola_palpebre-sx_CoreY_assiX.3mf) | 5 | `JawMount_Culla` + `JawMount_Testa` + `Palpebre_L_PIP` + `CoreY_PIP` + `XAxisA_singolo` | ~12 h 43 min | ~326 g | 122 mm |
| | **Totale** | **5** | **1 piatto** | **~12 h 43 min** | **~0.33 kg** | |

![Mandibola_palpebre-sx_CoreY_assiX](anteprime/Mandibola_palpebre-sx_CoreY_assiX.png)
![Mandibola_palpebre-sx_CoreY_assiX in 3D](anteprime/Mandibola_palpebre-sx_CoreY_assiX_3d.png)

Tempi e grammi con `~` sono stime (media per pezzo misurata nei G-code dei piatti della testa 1, supporti compresi, senza riscaldamento e calibrazione iniziale): per i 2 pezzi della mandibola la stima viene dal piatto di ristampa già tagliato (`teste-piatti-D85`). Quelli esatti li dà Bambu Studio dopo *Slice*.
