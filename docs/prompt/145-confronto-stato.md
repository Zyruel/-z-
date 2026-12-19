# 145 · Confronto, fase 2: lo stato di ogni voce, la colonna Stato e la tinta
Stato: in corso · ramo dev-zf · Dopo: — (il 144 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
L'interruttore Confronta di due riquadri collegati calcola lo stato di ogni voce (uguale, diverso,
solo qui) e lo mostra nella colonna Stato con una tinta di riga; "solo differenze", gruppi e
ordinamento per stato vengono dai menu delle colonne. Le righe vuote non ci sono ancora.

## Perché
Fase 2 di `docs/z-f/DESIGN.md` §10 (prompt 045). Misura (`prove/confronto-cartelle-misura.cpp`, dati
finti, mediana di 20 giri): l'unione per nome costa 0,3 ms a 10.000 voci e a 100.000 voci 5,8–9,4 ms
(7,8–12,9 con un vettore nuovo a ogni ricalcolo, l'uso vero) a PC scarico, fino a 22 ms a PC carico;
l'hash dei nomi 17–23 ms, circa 2 volte. Va su un thread con la generazione. Ordinare per nome 100.000
voci costa circa 50 ms: serve se la lista è ordinata per un'altra colonna.

## Da leggere
- `docs/z-f/DESIGN.md` §10 e §7 "Colonne", "Gruppi"; `docs/core/DESIGN.md` §2 (colori), §3 (misure).
- `docs/z-f/ARCHITETTURA.md`: la lista, le colonne di Dettagli, gruppi, totali delle cartelle,
  osservatore.
- `app/z-f/columns.cpp` (`FileRows`, `colBucket`, `kCols`, `colText`), `core/table.h`
  (`TableFilter`, `tableGroupsBuild`), `app/z-f/watch.cpp`, `core/work.h` (`workStart`, `workGen`).
- `prove/confronto-cartelle-misura.cpp` (il programma di misura del 19/12, ancora fuori dal ramo:
  si porta qui; l'unione e lo stato sono lì, con il codice vero).

## Da fare
1. Il calcolo: l'unione per nome delle due `Listing` (cartelle prima, chiave naturale, poi il nome
   minuscolo) su un thread con la generazione; il risultato è lo stato di ogni voce di ogni lato.
   Si rifà a ogni rilettura di uno dei due (osservatore). Diverso = dimensione, o data oltre 2 s.
2. La colonna Stato (`COL_STATE`, dentro `TABLE_COLS`): testo, `colBucket` per filtro e gruppi,
   ordinamento; mostrata solo con il confronto acceso. Verificare sul codice che i menu delle colonne
   la prendano da lì (era una Deduzione) e dire dove no.
3. La tinta di riga: colori nuovi (uguale, diverso, solo qui) nelle due colonne del tema. Verificare se
   `ZF_COLORS_APP` in `id.h` ammette nomi nuovi; se no, il colore nasce in `dev-core` (prompt a parte).
   Scriverli in `docs/core/DESIGN.md` §2 (la tabella dei colori) con il rapporto di contrasto.
4. L'interruttore Confronta (sopra Collega) e il suo posto nell'interfaccia: da DESIGN §10, "Proposta".
5. Misura con F12 e `build\z-f-log.txt` (due cartelle da 100.000 voci con `prove/cartella.sh`), prove a
   schermo, 100% e 175%.

## Fuori dal compito
Righe vuote e scorrimento comune (146), azioni (147), per contenuto e cartelle con differenze (148).

## Da chiedere a Zyruel
I tre colori e il testo della tinta (con uno screenshot, DESIGN comune §2); se la colonna Stato sta in
Dettagli per tutti i riquadri collegati o solo con il confronto acceso.

## Fatto quando
Lo stato è giusto sulle due cartelle finte (conteggi uguali alla misura); il frame non peggiora
(misurato); zero avvisi; `/controllo` sul codice della fase.
