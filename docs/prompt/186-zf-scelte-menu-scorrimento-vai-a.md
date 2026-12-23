# 186 · [z]f: Invio dopo il menu, riordino per Destinazione, icona dello zip, cursore del filtro
Stato: in corso · Dopo: 185 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Le quattro scelte del 23/12/2026 su [z]f sono nel codice.

## Perché
Scelte di Zyruel del 23/12/2026, con i motivi scelti con le opzioni.

## Da leggere
`app/z-f/menu.cpp` (la chiusura del menu da sé, `a8825e9`), `app/z-f/app.cpp` (`resort`),
`app/z-f/goto.cpp` (`gotoRow`); DESIGN [z]f §7; il diff del 185 su `dev-core`.

## Da fare
Comincia con `git merge dev-core`.
1. **Menu chiuso da sé:** subito dopo, Invio e Canc non fanno niente per un attimo (motivo: non colpire un file
   che non avevi davanti). Solo quando il menu si chiude perché sono cambiati i file, non quando lo chiude
   l'utente. La durata è una costante in `theme.h` (proposta: 400 ms).
2. **Ordine per Destinazione:** se la riga col cursore era in vista prima del riordino, resta in vista;
   altrimenti lo scorrimento non si muove (motivo: non perdi la voce su cui stavi). Cambia il testo del DESIGN
   scritto dal 180.
3. **«Vai a»:** uno zip ha la sua icona, come nella lista e nella barra laterale (percorso scritto, preferiti,
   recenti).
4. **Cursore del filtro:** nascosto con pannelli, rinomina, menu a comparsa, e nel campo dell'altro riquadro o
   dell'altra lista (richiamo del 185). Il pannello non toglie la tastiera al campo.

## Fuori dal compito
Lo scorrimento nel confronto e con i totali delle cartelle resta com'è.

## Fatto quando
- Una prova per ognuno dei quattro punti, che fallisce senza la modifica; zero avvisi MSVC e zig.
- DESIGN [z]f, ARCHITETTURA e NOVITA aggiornati.
