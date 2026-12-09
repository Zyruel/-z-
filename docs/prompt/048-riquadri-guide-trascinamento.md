# 048 · Riquadri: guide visibili quando si trascina una scheda
Stato: bozza · Dopo: 047 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Trascinando una scheda compaiono, in primo piano sopra la finestra, dei riquadri-guida che dicono
dove la cartella si può affiancare; quello sotto il mouse si colora d'accento attenuato e al
rilascio la cartella si affianca lì.

## Perché
Richiesta di Zyruel (9/12/2026): oggi la divisione non si vede finché il mouse non entra nella
fascia `PANE_DROP_EDGE` (un quarto del lato, `theme.h:227`) del corpo di un riquadro
(`tabDragTarget`, `tabdrag.cpp:85`); solo lì compare l'area del riquadro nuovo, con l'aspetto del
rettangolo di selezione (`C_MARQUEE`, bordo `C_SEL_EDGE`; DESIGN §7 "scheda trascinata"). Chi
trascina non sa dove può rilasciare.

## Da leggere
DESIGN §7 "Barra del titolo" → "scheda trascinata" e §10 "Riquadri affiancati"; `src/tabdrag.cpp`
(`tabDragTarget`, `tabDragCommit`, `drawTabDrag`); `paneSplitOk`; `drawPanel` e `panelEnter`
(`render.cpp`) per comparsa e aspetto; `C_ACCENT`, `C_MARQUEE` in `theme.h`.

## Da fare
1. Chiedere a Zyruel le scelte sotto; scrivere risposte e motivi in DESIGN §7 (al posto della
   fascia di oggi), le strade non prese in `idee.md`, prima del codice.
2. Le guide compaiono quando parte il trascinamento (oltre `SM_CXDRAG`), con la dissolvenza dei
   pannelli, e spariscono al rilascio o con Esc. Non ci sono dove la divisione non si può
   (`paneSplitOk`, scheda unica del suo riquadro): stesse regole di oggi.
3. Sopra una guida: guida in accento attenuato e, sotto, l'area del riquadro nuovo come oggi
   (da confermare); al rilascio `tabDragCommit` con quel riquadro e quel lato. Linea
   d'inserimento sulle file di schede e rilascio fuori dalla finestra restano come sono.
4. Misure e colori nuovi in `theme.h` (`px()`), animazioni con `approach`/`ui::TAU_*`.
5. Provare (`/prova`, cartella di prova): 1, 2, 4 riquadri; riquadro al minimo (guida assente);
   scala 175%; Esc; frame sotto 1 ms durante il trascinamento (F12).

## Fuori dal compito
Trascinamento dei file tra riquadri; il cartellino col titolo della scheda; profili.

## Da chiedere a Zyruel
1. Forma delle guide: **A (consigliata):** in ogni riquadro una croce di 4 riquadretti al centro
   (sinistra, destra, sopra, sotto), che si raggiunge con poco movimento; **B:** 4 bande lungo i
   bordi di ogni riquadro (come la fascia di oggi, ma visibili); **C:** solo nel riquadro sotto il
   mouse (meno rumore, ma non si vedono gli altri).
2. Al centro della croce un quinto riquadretto "sposta la scheda in questo riquadro"? (Oggi lo
   fa il rilascio sulla sua fila di schede.)
3. Colore della guida scelta: `C_ACCENT` con trasparenza (quanto: proposta 60%, come
   `C_SEL_EDGE_PARENT`) o `C_MARQUEE` più pieno; e se l'area del riquadro nuovo resta visibile.

## Fatto quando
Con 2 e 4 riquadri, appena parte il trascinamento di una scheda si vedono le guide di ogni lato
dove si può dividere; quella sotto il mouse cambia colore; il rilascio affianca la cartella da quel
lato; Esc annulla senza cambiare niente. Zero avvisi MSVC, `build\z-f-log.txt` pulito, DESIGN §7,
ARCHITETTURA ("Trascinamento") e `NOVITA.md` aggiornati.
