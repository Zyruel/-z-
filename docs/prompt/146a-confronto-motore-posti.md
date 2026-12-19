# 146a · Confronto, fase 3a: il motore misura in posti (righe vuote nella geometria)
Stato: in corso · ramo dev-core · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
La geometria della tabella del motore sa che una riga può mancare: con una mappa dei *posti* accanto
alla vista, voci, gruppi, scorrimento e clic si misurano in posti, e senza la mappa tutto resta com'è.

## Perché
Prima parte del 146 (le righe allineate del confronto, DESIGN §10 di [z]f), diviso come il 146 stesso
prevedeva: il motore nasce in `dev-core`, [z]f lo usa col 146b. La rappresentazione è scelta e scritta
in `dev-zf` (`docs/z-f/ARCHITETTURA.md`, "Confronto di due riquadri collegati", "Righe allineate: la
rappresentazione"; questo ramo non l'ha ancora): qui sotto c'è quanto serve al motore.

## Da leggere
- `core/table.h` (`TableState`, `Group`), `core/table-rows.cpp` (tutta la geometria a linee: `tableGroupLines`,
  `tableGroupLen`, `tableContentLen`, `tableItemAlong`, `tableItemsInSpan`, `tableLineStep`, `tablePageStep`).
- `prove/motore-minimo.cpp` (come si prova il motore: `build.bat motore [avvio]`); `docs/core/DESIGN.md`, "La
  tabella".

## Da fare
1. In `TableState`: `std::vector<uint32_t> slot` (per ogni indice della vista il suo posto, crescente) e
   `uint32_t slots` (i posti totali). Vuota = nessuna mappa: il posto di una voce è il suo indice. In `Group`:
   `slot0` e `slots` (primo posto del gruppo e quanti ne ha: lo stesso numero nei due riquadri; le voci `n` sono
   di meno dove ne mancano).
2. La geometria in posti quando la mappa c'è, solo con `perLine == 1` e senza `across` (Dettagli): le linee di
   un gruppo sono `slots`, non `n`; `tableItemAlong` usa `slot[vi] - slot0` del gruppo; `tableContentLen` senza
   gruppi usa `slots`; `tableItemsInSpan` dà le voci vere che stanno nei posti tra le due posizioni.
3. Due funzioni nuove: `tableSlotItem(st, slot)` (la voce vera di un posto, o -1 per una riga vuota, ricerca
   binaria; nei gruppi il posto è assoluto) e `tableSlotsInSpan(st, ln, a0, a1, first, last)` (i posti, anche
   vuoti, che stanno anche in parte tra a0 e a1), per disegnare le righe vuote e per il clic.
4. `tableLineStep` e `tablePageStep` non cambiano (contano voci vere: le righe vuote si saltano da sole);
   provarlo. Il cursore, `tableEnsureVisible` e la barra di scorrimento seguono `tableContentLen` e
   `tableItemAlong`: provarli con la mappa.
5. Una prova in `prove\` (non a schermo) che confronta la geometria con una mappa identità (nessuna riga vuota)
   con quella senza mappa (uguali, per ogni funzione del punto 2) e con righe vuote e gruppi (valori attesi
   scritti a mano), più il caso `across`/`perLine > 1` che ignora la mappa.
6. Misura (principio 2): le funzioni senza la mappa non peggiorano (`prove\tabella-misura.cpp` o un confronto
   di `tableItemAlong` su 100.000 voci prima e dopo); la mappa costa una ricerca binaria per clic e per riga
   vuota disegnata. Scrivere i numeri in `docs/z-f/ARCHITETTURA.md`, nella stessa sezione.
7. [z]t non cambia: compilarlo e controllare che parta (la mappa è sempre vuota lì).

## Fuori dal compito
[z]f (l'unione, le viste, il disegno: 146b e 146c); `core/table.h` oltre ai campi e alle funzioni del punto 3;
la barra laterale e il resto del motore.

## Da chiedere a Zyruel
Niente: le scelte sono in DESIGN §10 di [z]f.

## Fatto quando
`build.bat motore avvio` senza avvisi (MSVC e zig); la prova del punto 5 passa; senza mappa i risultati sono
quelli di prima (misurato); [z]t compila e parte; `/controllo` sul codice della fase; la sezione "La tabella"
di `docs/core/DESIGN.md` e `docs/z-f/ARCHITETTURA.md` aggiornate.
