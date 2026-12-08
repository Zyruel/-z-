# 043 · Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata che divide
Stato: pronto · Dopo: 042 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Si trascinano file da un riquadro all'altro (anche sulle loro anteprime e schede), e una scheda
trascinata sul bordo di un riquadro lo divide.

## Perché
Fase 5 di "Riquadri affiancati" (`docs/DESIGN.md` §10): Zyruel ha scelto anche il trascinamento
della scheda per dividere.

## Da leggere
- `docs/DESIGN.md` §10, "Riquadri affiancati"; §7 "Trascinamento dei file", "Barra del titolo".
- `docs/ARCHITETTURA.md`, "Trascinamento"; `src/drag.cpp`, `src/tabs.cpp`.

## Da fare
1. `drag.cpp`: la destinazione è la lista, l'anteprima o la scheda sotto il mouse in qualunque
   riquadro, con le regole di oggi; `DRAG_SPRING` sulle schede di ogni riquadro.
2. Scheda trascinata: dentro la sua fila cambia posto (se oggi si può), su un'altra fila passa a
   quel riquadro, sul bordo di un riquadro (fascia da `theme.h`) mostra l'area del riquadro nuovo
   e al rilascio divide. Descrivere l'area evidenziata in DESIGN §7 prima di disegnarla.
3. Esc annulla; prove a schermo in una cartella di prova (`prove/cartella.sh`).

## Fuori dal compito
Profili.

## Da chiedere a Zyruel
Se una scheda trascinata fuori dalla finestra apre una finestra nuova (oggi c'è?).

## Fatto quando
- Copia e spostamento tra riquadri funzionano e si annullano (`undoPush`); la scheda divide;
  zero avvisi.
