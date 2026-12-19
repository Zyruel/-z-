# 146 · Confronto, fase 3: le righe allineate, con le righe vuote "manca"
Stato: in corso · ramo dev-zf · Dopo: — (il 145 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con il confronto acceso, i due riquadri hanno la stessa riga per lo stesso nome: dove manca una voce
c'è una riga vuota "manca"; scorrimento, cursore e riga in vista sono lo stesso indice nei due
riquadri; le righe vuote si saltano in selezione, frecce e operazioni.

## Perché
Fase 3 di `docs/z-f/DESIGN.md` §10 (prompt 045): è la scelta "liste allineate" (Zyruel, 19/12), la
parte più rischiosa del confronto: tocca la geometria della lista.

## Da leggere
- `docs/z-f/DESIGN.md` §10 e §7 "Lista", "Riquadri"; `docs/z-f/ARCHITETTURA.md`: la lista, i gruppi.
- `app/z-f/app.cpp` (`itemRect`, `itemAt`, `remapByName`, `applyFilter`), `app/z-f/app.h` (`ListPane`,
  `lines()`), `core/table-rows.cpp` (geometria a linee, selezione, cursore), `app/z-f/columns.cpp`
  (`FileRows`), `app/z-f/render.cpp` (`drawListItems`, `layoutItems`).

## Da fare
1. **Prima di scrivere codice:** decidere sul codice come si rappresenta una riga vuota: un indice
   sentinella nella vista (Deduzione), o una sorgente di righe fatta dall'unione (`Row {a, b, stato}`,
   12 byte). Se serve cambiare il motore (`core/table-rows.cpp`, `core/table.h`), quella parte nasce
   in `dev-core`: il prompt si divide in 146a (motore) e 146b ([z]f), con le dipendenze. Scrivere la
   scelta in DESIGN §10 e in `ARCHITETTURA.md`.
2. Le righe di ciascun riquadro dall'unione (`Row`); il filtro "solo differenze" e i gruppi per stato
   sulle righe unite (0,18 ms a 100.000 righe).
3. Disegno: riga vuota con "manca" e la tinta; scorrimento, cursore e riga in vista comuni (un indice).
4. Selezione, frecce, Invio, Canc, Incolla, trascinamento e menu contestuale saltano o ignorano le
   righe vuote. Prove per ognuno.
5. Nome uguale, cartella da un lato e file dall'altro: due righe, ognuna "solo qui". Nomi che
   differiscono solo per maiuscole o accenti: lo spareggio dell'unione (minuscolo) e quello di `order`
   (nome com'è) possono dare un altro ordine nei due lati (`prove/confronto-cartelle-misura.cpp`,
   `crossCmp`): provarli e, se serve, spareggiare nello stesso modo.
6. Prove a schermo: 100%, 175%, 100.000 voci, rotellina, Pag↑/↓, Home/Fine.

## Fuori dal compito
Azioni (147), per contenuto e cartelle con differenze (148).

## Da chiedere a Zyruel
- Con il confronto acceso, l'ordine è per nome in tutti e due (l'unione si fa lì: Deduzione). Che cosa
  fanno gli altri ordinamenti di colonna (spenti, o le righe unite per nome con l'ordine solo dentro
  i gruppi)?
- I gruppi per stato: le intestazioni dei gruppi stanno alla stessa altezza nei due riquadri?
- Le proposte di DESIGN §10 su cursore e gesti (cursore su una riga vuota, rotellina che scorre
  anche l'altro riquadro) e su Elenco e Icone (nessuno stato).

## Fatto quando
Righe allineate e usabili con tastiera e mouse nei due riquadri; il frame non peggiora (misurato);
zero avvisi; `/controllo` sul codice della fase.
