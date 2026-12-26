# 206 · [z]f: lo stato della rinomina in un posto solo

Stato: pronto · Dopo: 205 (stessi file) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Lo stato "questo nome si sta rinominando / l'ha appena confermato questo clic" e le funzioni che lo leggono
stanno in un file e in una struttura, e nessun altro file scrive quelle variabili. Il comportamento non cambia.

## Perché
Analisi del 26/12: sei variabili `g_rename*` in `fileops.cpp` e `shell.cpp`, azzerate da `input.cpp`, e ogni
gesto che apre un percorso deve ricordarsi di chiedere `renameBlocks`. La revisione del 198 ha trovato un gesto
dimenticato (il clic centrale). Zyruel ha scelto di mettere in coda tutto.

## Da leggere
`docs/core/DESIGN.md` e `docs/z-f/DESIGN.md` §8 (rinomina); in `fileops.cpp` da `struct RenamePaths` a `fsStart`
e l'inizio di `onFsDone`; in `shell.cpp` da `g_renameDropped` a `endRename`; in `input.cpp` `appInput` e
`renameCommitAll`.

## Da fare
`git merge dev` all'inizio.

1. `app/z-f/rename.cpp` (posto in `z-f.cpp` e dichiarazioni in `app.h`): una struttura `thread_local` (ogni
   finestra ha il suo thread) con le sei variabili, e le funzioni `renameInFlight`, `renameBlocks`,
   `renameClicked`, `renameHitSet`, `renameHitRow`, `renameDroppedShowing`, `renameLostNotice`, `renameTyped`,
   `beginRename`, `endRename`, `renameCommitAll`.
2. `input.cpp` (`appInput`, `WM_LBUTTONDBLCLK`) e `menu.cpp` (`onContextMenu`) oggi leggono e scrivono le
   variabili: passano da funzioni del modulo.
3. Chi apre un percorso oggi chiede `renameInFlight` o `renameBlocks` in: `navigate`, `goBack`, `goForward`,
   `openSelected` (`app.cpp`), il clic su una scheda (`input.cpp`), `linkOpen`, `sideOpen`, `tabActivate`,
   `tabNew`, il rilascio (`drag.cpp`). `renameBlocks` in più ferma ciò che il clic in corso ha appena confermato.
   Accorpa i controlli (per esempio dentro `navigate` o `tabNew`) solo dove il risultato è lo stesso; dove non
   lo è, lasciali e scrivi nel modulo quale gesto usa quale e perché. Un gesto che oggi non chiede niente e
   dovrebbe: va in `docs/z-f/da-sistemare.md`, non si corregge qui.

Le prove con `--finti` compilano una copia **sostituendo righe esatte del sorgente** (`FINTI`, `FINTI_DI_QUI`):
se tocchi o sposti una di quelle righe, aggiorna l'ancora (anche il nome del file).

Compilare: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'`. Alla fine, una volta:
`python -I -X utf8 prove/menu-lista-prova.py`, `python -I -X utf8 prove/filtro-casella-prova.py --finti` e, tra
`bash prove/dati-dev.sh salva` e `rimetti`, `python -I -X utf8 prove/destinazione-vaia-prova.py`; poi `/controllo`.
Aggiorna la tabella dei moduli e la parte sulla rinomina di `ARCHITETTURA.md`.

## Fuori dal compito
Cambiare le regole della rinomina; il cursore (205); `appWndProc` (208).

## Da chiedere a Zyruel
Niente.

## Fatto quando
`g_rename` non compare fuori da `rename.cpp`; zero avvisi; le tre suite passano (un caso già elencato in
`docs/z-f/da-sistemare.md` che fallisce anche senza la modifica si dice e non si insegue).
