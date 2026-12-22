# 180 · [z]f: uno zip in «Vai a» si apre, e le destinazioni aspettano il gesto
Stato: in corso · Dopo: 177 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Il percorso di un `.zip` scritto in «Vai a» si apre come cartella, e con l'ordine per Destinazione le
righe non si muovono sotto un gesto, in nessuna lista.

## Perché
Due scelte di Zyruel del 22/12/2026 (motivi in `locale/scelte-design.md`). Dopo il 177 perché toccano
gli stessi file.

## Da leggere
- `docs/z-f/da-sistemare.md`: «Vai a col percorso di uno zip» (su `dev`), «Ordine per Destinazione»
  (su `dev-zf`).
- `goto.cpp` (`gotoRunAsk`), `runcmd.cpp` (`runAnalyze`), `links.cpp` (`linksApplyHere`,
  `linksDrivesFill`), `rowsHeld`; `docs/z-f/DESIGN.md` §7.

## Da fare
1. `/zw:fix` per ogni voce: il caso che fallisce a messaggi, poi il codice.
   - Uno zip da solo, senza parametri, si apre come cartella; con parametri resta «Esegui».
   - Le destinazioni in arrivo aspettano `rowsHeld()` in tutte le liste, senza perdersi.
2. DESIGN §7, `NOVITA.md` (versione in corso), ARCHITETTURA dove cambia.

## Fuori dal compito
Le altre voci di `da-sistemare.md`. Il motore (`core/`).

## Fatto quando
- Zero avvisi MSVC e zig; prove a messaggi che fallivano e ora passano; le due voci tolte.
