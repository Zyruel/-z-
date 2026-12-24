# 196 · [z]f: per Destinazione nessuna azione su una voce che non si vede

Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con l'ordine per Destinazione e il cursore mai mosso, Canc e Ctrl+C agiscono solo su ciò che si vede anche nei tre casi
rimasti: un lato del confronto senza voci in vista, dopo il cambio di lato, dopo un clic nel vuoto.

## Perché
Tre voci di `docs/z-f/da-sistemare.md`, «Da correggere» (dal 194 e dalla sua revisione), decise da Zyruel il 24/12/2026.

## Da leggere
- Le tre voci di `da-sistemare.md`; `docs/z-f/DESIGN.md` §7, colonna Destinazione.
- `app/z-f/app.cpp`: `cursorHeld`, `firstWholeItem`, `cursorUntouched`, `cursorToView`, `resort`, `openSelected`, e in
  `onListing` la chiamata a `cursorToView`.
- `app/z-f/compare.cpp`: `cmpCursorFollow`, `cmpOtherCursorToView`; `shell.cpp`: `selectedEntries`, `beginRename`;
  `listmouse.cpp`: `mqPress`; `fileops.cpp`: dove si usa `cursorUntouched` (`selMark`).
- `prove/destinazione-vaia-prova.py` (36 casi), il caso del confronto compreso.

## Da fare
1. `git merge dev`. Si parte da `dev-zf` `8ae59eb`.
2. Con `/zw:fix`, prima i casi che falliscono in `destinazione-vaia-prova.py` (con le eliminazioni e gli appunti che la
   prova ha già; mai gli appunti o il Cestino veri).
3. **Lato senza voci in vista** (solo righe vuote o intestazioni di gruppi chiusi): nessuna voce selezionata, e Canc,
   Ctrl+C e Invio non agiscono su nessuna. Oggi `selectedEntries` senza selezione prende la voce del cursore e
   `openSelected` usa `A.sel`: scegli il modo (per esempio nessun cursore, `A.sel = -1`, dopo aver controllato che
   frecce, F2, menu e disegno lo reggano: non verificato). Una voce che spunta solo in parte non è questo caso.
   Ctrl+X e Maiusc+Canc allo stesso modo (*Proposta* di Claude, stesso motivo: segnala così nel DESIGN).
4. **Cursore e voce selezionata su due righe** (dopo F6, Tab, clic): la regola «prima voce in vista» vale per la sola
   voce selezionata anche se il cursore è altrove; `cmpCursorFollow` resta com'è. Controlla in quali altri modi si
   arriva a cursore mai mosso e selezione altrove, e `selMark`.
5. **Clic nel vuoto** (`mqPress` toglie la selezione): senza nessuna selezione il solo cursore passa alla prima voce in
   vista, e niente diventa selezionato. Un cursore mosso resta com'è.
6. DESIGN §7, ARCHITETTURA e NOVITA; togli le tre voci da `da-sistemare.md`.
7. Compila e prova: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi, poi
   `destinazione-vaia-prova.py` e `filtro-casella-prova.py` (la prima con `dati-dev.sh salva|rimetti`).

## Fuori dal compito
`core/` (se serve una modifica al motore, nasce su `dev-core`: fermati e dillo); la rinomina nell'anteprima (197); le
regole decise su che cosa conta come «mosso»; `.claude/` (tempi e conteggi nuovi nel resoconto).

## Fatto quando
- I casi nuovi falliscono senza le modifiche e passano con; quelli di prima passano.
- MSVC e zig senza avvisi; `/controllo` sui file toccati, ogni rilievo corretto o scritto.
- Le tre voci non sono più in `da-sistemare.md`.
