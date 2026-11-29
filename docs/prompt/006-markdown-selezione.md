# 006 · Markdown letto: selezione, copia e misure finali
Stato: pronto · Dopo: 005 · In parallelo con: —

## Obiettivo
Nel Markdown letto si seleziona col mouse come nel testo di oggi e Ctrl+C copia il testo che si vede; la funzione è misurata, documentata e pronta per la versione.

## Perché
Terza parte del vecchio prompt 004. La copia del testo visibile (e non del Markdown con i segni) l'ha scelta Zyruel il 29/11/2026: DESIGN.md, "Markdown letto", **selezione**.

## Da leggere
DESIGN.md §7 "Markdown letto" (selezione) e "testo" (colori della selezione); ARCHITETTURA.md, "Testo" (*Selezione*) e "Testo formattato" (*Markdown*); in `preview.cpp` la selezione di oggi (`pvTextHit`, `previewTextDown`, `pvSelectWord`, `pvSelectLine`, `previewTextCopy`, `previewTextAll`, `pvSelTick`) e l'impaginazione del Markdown fatta nel 005.

## Da fare
1. Dal punto all'offset nel file con l'impaginazione del 005 (righe alte diverse, caratteri diversi, segni nascosti che non si possono prendere). La selezione resta due offset nel file (`PV.selAnchor`, `PV.selCaret`).
2. Disegno della selezione (stessi colori e regole del testo di oggi), trascinamento con lo scorrimento automatico, doppio clic sulla parola, triplo clic sul paragrafo (il blocco).
3. Ctrl+C e il menu del testo: il testo visibile tra i due offset, `MS_SOFT` come spazio, `MS_HARD` e il passaggio tra due blocchi come a capo, senza segni; Ctrl+A tutto.
4. Misure finali della funzione intera, documenti (ARCHITETTURA, NOVITA, README "Cosa sa fare" se serve), prove a mano rimaste in `prove\da-verificare.md`.

## Fuori dal compito
Tabelle, immagini, link cliccabili (in `idee.md`).

## Da chiedere a Zyruel
Se il triplo clic sul paragrafo intero (il blocco) gli va bene, o se preferisce la riga visiva.

## Fatto quando
Misurati e scritti in ARCHITETTURA: exe prima del 004 (1 267 200 byte) e dopo, `decodeMs`, frame scorrendo e trascinando la selezione, memoria, oggetti GDI con un `.md` aperto e dopo, svuotamenti dell'atlante. Zero avvisi con MSVC, `/controllo` sui file cambiati.
