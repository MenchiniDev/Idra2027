# Palpebre scavate — più gioco per il bulbo (teste 2 e 4) — ⏳ DA STAMPARE

Sulle teste 2 e 4, quando si muove l'asse X, il bulbo ha un po' di gioco e va a premere contro le palpebre:
dove le due palpebre si incontrano e sotto la palpebra inferiore. Misurato sull'assieme 3D, l'interno delle
palpebre stava a 43,4–44 mm dal centro del bulbo, con il bulbo di raggio 42,7: solo **0,8–1,3 mm** di gioco.

Le nuove `Palpebre_L_PIP` / `Palpebre_R_PIP` (in `../pezzi/`) sono le stesse, con l'interno del guscio scavato
a una sfera di **45,5 mm** di raggio attorno al centro del bulbo:

| | prima | adesso |
|---|---|---|
| gioco tra bulbo e palpebre (davanti) | 0,8–1,3 mm | **2,8 mm** |
| parete del guscio | ~4,5 mm | **2,5 mm** |

Il taglio vale per le due palpebre (superiore e inferiore), che girano attorno allo stesso asse del bulbo, quindi
il gioco resta lo stesso in ogni posizione. È limitato alla zona davanti all'occhio (fino a 38 mm dal centro, a
destra e a sinistra), così gli anelli dei perni, i tiranti e la squadretta non cambiano. I giunti
print-in-place sono quelli di prima.

Script: [`scava_palpebre.py`](scava_palpebre.py) (rifà i due STL partendo da quelli originali della commit
`997b2d9`; `python scava_palpebre.py 45.5`). Da qui in poi anche le teste nuove usano le palpebre scavate (sono
quelle in `../pezzi/`); i `.3mf` già pronti nelle cartelle delle altre teste hanno ancora quelle vecchie.

![sezione prima/dopo](anteprime/sezione_prima_dopo.png)

## Piatti
- piatto 1: palpebre **sinistre** della testa 2 **e** della testa 4 (la testa 4, a occhio singolo, usa solo la sinistra);
- piatto 2: palpebre **destre** della testa 2.

Si stampano come le altre palpebre: A1 0.4, 0.20 mm, PLA Basic, supporti tree(auto) 30°. Dopo la stampa togliere
i supporti e muovere a mano i giunti finché girano liberi. Le squadrette originali dei servo si rimontano come
prima: la taratura non cambia.

<!-- tabella piatti: generata da mechanical/scripts/teste_D85.py -->

| Stampato | File da aprire in Bambu Studio | Pezzi | Contenuto | Tempo | Filamento | Altezza max |
|---|---|---|---|---|---|---|
| ☐ | [`Palpebre_1di2_sx_testa2_e_testa4.3mf`](Palpebre_1di2_sx_testa2_e_testa4.3mf) | 2 | 2 `Palpebre_L_PIP` | 9 h 36 min | 222 g | 122 mm |
| ☐ | [`Palpebre_2di2_dx_testa2.3mf`](Palpebre_2di2_dx_testa2.3mf) | 1 | `Palpebre_R_PIP` | 4 h 50 min | 111 g | 122 mm |
| | **Totale** | **3** | **2 piatti** | **~14 h 26 min** | **~0.33 kg** | |

![Palpebre_1di2_sx_testa2_e_testa4](anteprime/Palpebre_1di2_sx_testa2_e_testa4.png)
![Palpebre_2di2_dx_testa2](anteprime/Palpebre_2di2_dx_testa2.png)

Tempi e grammi con `~` sono stime (media per pezzo misurata nei G-code dei piatti della testa 1, supporti compresi, senza riscaldamento e calibrazione iniziale): quelli esatti li dà Bambu Studio dopo *Slice*.
