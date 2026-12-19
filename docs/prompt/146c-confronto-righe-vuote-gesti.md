# 146c · Confronto, fase 3c: le righe vuote "manca", lo scorrimento comune e i gesti
Stato: in corso · ramo dev-zf · Dopo: — (il 146b è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con il confronto acceso le righe vuote "manca" si vedono, i due riquadri scorrono insieme, il cursore salta le
righe vuote e ogni gesto (clic, rotellina, tastiera, trascinamento, menu) funziona con loro.

## Perché
Terza parte del 146 (DESIGN §10, "Liste allineate"): dopo il 146b le viste hanno la mappa dei posti, ma le
righe vuote non si disegnano e lo scorrimento è di ogni riquadro.

## Da leggere
- `docs/z-f/DESIGN.md` §10 e §7 "Lista", "Riquadri", "Confrontare"; `docs/z-f/ARCHITETTURA.md`: "Righe
  allineate: la rappresentazione".
- `app/z-f/render.cpp` (`drawListItems`, `drawItemBg`), `app/z-f/app.cpp` (`itemAt`, `itemRect`, `listWheel`,
  `ensureVisible`), `app/z-f/input.cpp`, `listmouse.cpp`, `drag.cpp`, `panes.cpp`.

## Da fare
1. Disegno: per i posti senza voce (`tableSlotsInSpan`, `tableSlotItem(st, ln, posto)`, la posizione con
   `tableSlotAlong`) una riga vuota con "manca" in
   C_FAINT nella colonna Stato; la tinta di *solo qui* dell'altro lato (*Proposta*, vedi sotto). Il resto della
   riga resta senza testo.
2. `itemAt`: un clic su una riga vuota non fa niente (nemmeno deseleziona); il rettangolo di selezione, il
   trascinamento e il rilascio sopra una riga vuota si comportano come sul vuoto della lista.
3. Scorrimento comune: `scrollY` e `scrollTarget` del riquadro attivo si copiano nell'altro (rotellina,
   barra di scorrimento, tastiera, `ensureVisible`, cambio di geometria), in un posto solo.
4. Cursore: quando si attiva l'altro riquadro il suo cursore va alla voce dello stesso posto, o la più vicina se
   lì manca (prima la successiva) (*Proposta*, DESIGN §10); Home, Fine, Pag↑/↓ e le frecce passano da
   `tableLineStep`/`tablePageStep` (voci vere).
5. Operazioni con cursore e selezione accanto a righe vuote: Invio, Canc, Incolla, trascinamento, menu
   contestuale, tooltip, anteprima, rinomina, ricerca digitando. Una prova per ognuna (`prove\finestra-prova.py`).
6. Prove a schermo: 100% e 175%, 100.000 voci, rotellina, Pag↑/↓, Home/Fine, gruppi per Stato; frame misurato
   con F12 (non peggiora rispetto al confronto di prima del 146).
7. Documenti: le righe allineate passano da §10 a §7 del DESIGN ("Confrontare", "Lista"), `ARCHITETTURA.md` (da
   *Progetto* a descrizione), `NOVITA.md`, `prove\da-verificare.md` per ciò che i messaggi non possono fare.

8. Dal 146b, in `docs/z-f/da-sistemare.md`: i segni di ordine e filtro del riquadro che segue, il titolo di
   gruppo cliccato nel riquadro che segue, lo scorrimento non comune, e (da decidere) il clic su un riquadro
   non attivo quando l'ordine cambia. Le due prove nuove, `confronto-prova.py allineate` e `schede`, vanno
   rifatte con le righe vuote visibili.

## Fuori dal compito
Le azioni Copia → e Copia ← (147); il confronto per contenuto e le cartelle con differenze (148).

## Da chiedere a Zyruel
- La tinta della riga vuota: la stessa di *solo qui* dell'altro lato (verde, la Proposta di DESIGN §10), o
  nessuna (la riga vuota resta neutra e dice solo "manca").

## Fatto quando
Le righe vuote si vedono nei due riquadri con "manca"; lo scorrimento è comune; ogni gesto del punto 5 provato;
il frame non peggiora (misurato); zero avvisi; `/controllo` sul codice della fase; i documenti aggiornati.
