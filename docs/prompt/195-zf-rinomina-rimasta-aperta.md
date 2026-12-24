# 195 · [z]f: con la rinomina rimasta aperta tasti, filtro e cursore vanno dove ci si aspetta

Stato: in corso · Dopo: 193, 194 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con la casella del nome rimasta aperta (nome non valido): il clic nella casella le ridà i tasti, il filtro dell'altra
lista resta una casella, Ctrl+A ed Esc restano della rinomina anche dopo un clic nel testo dell'anteprima.

## Perché
Tre voci di `docs/z-f/da-sistemare.md`, «Da correggere» (dal 192 e dalla sua revisione), decise da Zyruel il
24/12/2026, più la voce del cursore nelle altre caselle, corretta nel motore dal 193.

## Da leggere
- Le quattro voci di `da-sistemare.md`; `docs/z-f/DESIGN.md` §7 («Barra di stato», il campo del filtro) e §8
  («Durante una rinomina la tastiera resta alla casella»).
- `app/z-f/input.cpp`: `fieldAt`, `fieldMouseDown`, `filterFieldPress`, `listHasKeys`, `appKeysElsewhere`, l'inizio di
  `onKey` (`filterKey`, `previewTextKey`, poi `A.renaming`).
- `app/z-f/preview.cpp`: `filterFocusKeep`, `previewTextKey`, `previewKeysFor`.
- `prove/filtro-casella-prova.py`, i blocchi `cursore_rinomina_rimasta*` e `rinomina_e_anteprima`.

## Da fare
1. `git merge dev`, `git merge dev-core` (il 193).
2. Con `/zw:fix`, prima i casi che falliscono in `filtro-casella-prova.py`, con le due liste scambiate anche.
3. `fieldMouseDown`: un clic nella casella di una rinomina (lista o anteprima, `fieldAt` le distingue) chiama
   `previewKeysFor` per la lista di quella casella. Le altre caselle restano come sono.
4. `filterFocusKeep`: la casella del filtro di una lista si perde con la rinomina **di quella lista**, non dell'altra.
   Il resto (tasti nell'altra lista o nel testo dell'anteprima) resta.
5. `previewTextKey`: con `A.renaming`, Ctrl+A ed Esc non sono suoi (vanno alla casella, Esc annulla la rinomina);
   Ctrl+C copia ancora il testo selezionato. Ctrl+V, Ctrl+X e le lettere già vanno alla casella.
6. Un caso per il cursore: rinomina aperta e `WM_KILLFOCUS`, la casella del nome non ha il cursore.
7. I comandi della finestra (Tab, F6, Ctrl+T, Ctrl+W, Alt+frecce) **restano fermi** con la rinomina aperta: è deciso
   (DESIGN §8), non si cambia.
8. DESIGN §7 e §8, ARCHITETTURA e NOVITA; togli le quattro voci da `da-sistemare.md`; in `prove\solo-zyruel.md` la
   rinomina con Alt+Tab vero. Dalla revisione del 193: la riga di NOVITA «Con un'altra applicazione davanti il campo
   del filtro non mostra il cursore» deve dire «nessuna casella» (filtro, rinomina, «Vai a», ricerca), e la frase
   di ARCHITETTURA su `WM_KILLFOCUS` che vale per ogni casella (`drawField`), non solo per il filtro.
9. Compila e prova: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi, poi
   `filtro-casella-prova.py` e `destinazione-vaia-prova.py` (la seconda con `dati-dev.sh salva|rimetti`; dopo il 194
   ha 35 casi). `/controllo` anche sulle righe di `onListing` in `app.cpp` cambiate per ultime dalla revisione del 194
   (`0bdfb88`): sono provate ma non ricontrollate.

## Fuori dal compito
`core/` (se serve una modifica al motore, nasce su `dev-core`: fermati e dillo); l'ordine per Destinazione (194);
`.claude/` (tempi e conteggi delle prove in `/prova`: scrivi i nuovi nel resoconto).

## Fatto quando
- I casi nuovi falliscono senza le modifiche e passano con; quelli di prima passano.
- MSVC e zig senza avvisi; `/controllo` sui file toccati, ogni rilievo corretto o scritto.
- Le quattro voci non sono più in `da-sistemare.md`.
