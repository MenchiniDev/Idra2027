# Ganci ad incastro + base completa

**2 piatti = 2 file**, qui sotto.

1. **`1di2_4ganci`**: i **4 supporti a gancio** che si incastrano nella base e reggono bulbi e palpebre, cioè
   tutti quelli di una testa a coppia:
   - 2 **cavi dentro**: i 2 `PivotCentral` (finiscono con l'anello forato in cui entrano i perni del `CoreY`);
   - 2 **pieni**: `PivotOuter_L` e `PivotOuter_R` (finiscono con il perno pieno, uno per lato).

   I pezzi sono distanziati di 12 mm (c'è spazio, così i supporti tree non si toccano).
2. **`2di2_base_completa`**: la **base intera**, le 2 metà `Base_L` + `Base_R` (quella lunga, 194 mm) incastrate come
   nel piatto 1 della testa 1, più le **2 chiavette** che le uniscono (se le hai già, toglile in Bambu Studio
   prima di tagliare).

## Come mandare in stampa
Aprire il file `.3mf` in **Bambu Studio** (pezzi già disposti, A1 0.4, 0.20 mm, Bambu PLA Basic, supporti
tree(auto) 30°, piatto Textured PEI), controllare piatto e supporti, **Taglia piatto**, **Stampa piatto**.
Anteprime in `anteprime/`, STL già posizionati in `stl/`, disposizione in `layout_piatti.json`.

<!-- tabella piatti: generata da mechanical/scripts/teste_D85.py -->

| Stampato | File da aprire in Bambu Studio | Pezzi | Contenuto | Tempo | Filamento | Altezza max |
|---|---|---|---|---|---|---|
| ☐ | [`Ganci_e_base_1di2_4ganci.3mf`](Ganci_e_base_1di2_4ganci.3mf) | 4 | `PivotOuter_L` + `PivotOuter_R` + 2 `PivotCentral` | ~2 h 55 min | ~90 g | 24 mm |
| ☐ | [`Ganci_e_base_2di2_base_completa.3mf`](Ganci_e_base_2di2_base_completa.3mf) | 4 | `Base_L` + `Base_R` + 2 `BaseKey` | ~6 h 40 min | ~236 g | 67 mm |
| | **Totale** | **8** | **2 piatti** | **~9 h 35 min** | **~0.33 kg** | |

![Ganci_e_base_1di2_4ganci](anteprime/Ganci_e_base_1di2_4ganci.png)
![Ganci_e_base_2di2_base_completa](anteprime/Ganci_e_base_2di2_base_completa.png)

Tempi e grammi con `~` sono stime (media per pezzo misurata nei G-code dei piatti della testa 1, supporti compresi, senza riscaldamento e calibrazione iniziale): quelli esatti li dà Bambu Studio dopo *Slice*.
