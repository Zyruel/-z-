# 162 · Correzioni del confronto in una finestra sua, dopo la 1.0.0-beta.16
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Le voci aperte di `docs/z-f/da-sistemare.md` che riguardano il confronto e le sue prove sono corrette o decise; restano quelle di memoria, rete e scambio dell'exe, per un secondo prompt.

## Perché
Al rilascio della 1.0.0-beta.16 il file aveva 34 voci aperte (soglia 15, `/rilascio` §2) e il controllo ne ha aggiunte
altre: quelle che non si correggevano nel rilascio (nit, dubbi, scelte) sono scritte lì, in «Da correggere» sotto
«Dal controllo e dalla revisione del rilascio 1.0.0-beta.16». Le prove del collegamento provano una funzione tolta
(«Collega a…») e falliscono.

## Da leggere
- `docs/z-f/da-sistemare.md`, le voci del confronto: «Vai a» per il confronto, le prove del collegamento, i nit del
  rilascio beta.16, `cmpVerdict*`, `cmpParallel`, `runSync`, il lotto di esiti durante un gesto, i nit del `/code-review`
  del 145 e del 155, la copia delle liste a ogni rilettura.
- `docs/z-f/DESIGN.md` §7 «Confrontare» e §10; `docs/z-f/ARCHITETTURA.md`, la sezione del confronto.

## Da fare
Con `/zw:fix` per ogni gruppo (prima i casi che la correzione tocca, poi il codice), un gruppo alla volta, `/controllo`
sul codice di ognuno:
1. **Finestra del confronto:** hover dell'interruttore in `hoverFollowList`, presa del bordo della colonna di mezzo senza
   `COL_GRIP`, i tre dubbi di «Vai a», il collegamento che non riesce e chiude la finestra senza dire perché, la cartella di
   partenza sparita o rinominata (deciso il 21/12: la finestra si chiude con un avviso che dice perché); Destinazione e
   totali delle cartelle letti anche per l'altro riquadro del confronto (deciso il 21/12; `linksQueueCurrent`,
   `dirsize.cpp`); la presa del bordo tra due colonne che vale subito anche in un riquadro non attivo (deciso il 21/12;
   `colBorderAt`, DESIGN §7). Le scelte del 21/12 sono nella voce «Scelte del 21/12/2026 da fare nel codice» di
   `da-sistemare.md`.
   **Documenti** (si scrivono con questo gruppo): la voce «Scelte del 21/12/2026 da scrivere nei documenti» di `da-sistemare.md` (nessun codice: DESIGN
   §7 e §10, `/prova` §6 senza toccare la skill, che la fa la sessione madre).
2. **Codice che non può più girare:** `pairCheck`/`pairBreak` fuori dalle schede e dalla chiusura dei riquadri, la misura di
   `COL_STATE` in `listmouse.cpp`.
3. **Prove:** togliere quelle del collegamento (`riquadri-prova.py`, `correzioni-messaggi-prova.py`, le parti di
   `confronto-prova.py`, `confronto-messaggi-prova.py` e `finestre-prova.py` con Alt+L) e portare ciò che serve a entrare da
   «Confronta con…» o «Confronta»; la guardia di coordinate nelle prove di `confronto-prova.py`; `porta_davanti` in
   `Prova.davanti`; una prova per il conto `g_cmpOnWins`. La modifica alla skill `prova` la fa la sessione madre.
4. **Il disco del confronto:** `g_cmpV` dopo `cmpVerdictsClear`, `cmpVerdictDrop` sotto il lock esclusivo, `cmpParallel`,
   `runSync` che rilegge e non si annulla, la cartella creata da Copia → che resta dopo Ctrl+Z (documentarla se si tiene).
5. **Misure:** una riga in F12 per la colonna di mezzo, la misura di `runSync` con la sostituzione a tre tempi.

## Fuori dal compito
Le voci di memoria e stabilità (+0,30 MB per giro, handle), la rete (`fileGet`, «Vai a» con un percorso di rete,
`saveFailLog`) e lo scambio dell'exe: un altro prompt, sono di altre aree. Le scelte restano a Zyruel.

## Da chiedere a Zyruel
Niente: le undici scelte di «Da decidere» le ha prese il 21/12/2026 (cartella di partenza sparita, colori `C_CMP_*`, primo
clic con il destro, riordino a ogni filtro, Destinazione e totali, bordo di colonna, ecc.).

## Fatto quando
- Le voci del confronto sono tolte da `da-sistemare.md`, o decise e scritte.
- Zero avvisi MSVC, `/controllo` sul codice toccato, le prove che restano passano con `prove\finestra-prova.py`.
