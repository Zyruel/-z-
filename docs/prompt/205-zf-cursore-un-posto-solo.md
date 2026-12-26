# 205 · [z]f: un posto solo segna che il cursore l'ha scelto l'utente

Stato: pronto · Dopo: 204 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Chi porta il cursore su una voce per scelta dell'utente non deve più ricordarsi `cursorMoved = true`: passa da
una funzione. Il comportamento non cambia.

## Perché
Analisi del 26/12: il segno è scritto a mano in 14 punti, più i ripristini dopo Esc. Il prossimo punto
dimenticato è un difetto (in ordine per Destinazione: Canc o Ctrl+C su una voce non scelta, o la lista che non
segue). Zyruel ha scelto di mettere in coda tutto.

## Da leggere
`app/z-f/app.h` (`TabList`: `cursorMoved`, `selGestures`); `app.cpp` (`cursorHeld`, `cursorActs`,
`cursorToView`); `docs/z-f/DESIGN.md` §7, la colonna Destinazione.

## Da fare
`git merge dev` all'inizio. I numeri di riga sono di `b84f9ad` e il 204 li sposta: cerca il testo.

1. In `app.cpp`, dichiarata in `app.h`: una funzione che mette il cursore su una voce e lo segna scelto (nome e
   forma proposti: `cursorSet(vi)`), e una per "si è agito sulla voce dov'è già".
2. Passano dalla prima: `app.cpp` (`selectAfterApply`, `onListing` con `pendingSelect`, `moveCursorTo`),
   `drag.cpp` (`dragCursorTo`, `dragRelease`), `listmouse.cpp` (`mqPress`, `mqUpdate`), `menu.cpp`
   (`onContextMenu` col mouse), `shell.cpp` (`SM_RENAME`), `tabs.cpp` (`selectByName`).
3. Dalla seconda: `openSelected`, Ctrl+Spazio (`input.cpp`), il menu da tastiera (`menu.cpp`), `beginRename`.
4. Restano come sono, perché sposta il programma o si ripristina: gli altri `A.sel =` di `app.cpp`
   (`applyFilter` e dintorni, `viewKeepSel`, `cursorToView`, `listReload`), `compare.cpp` (compreso
   `cmpCursorFollow`, che copia il segno), `preview.cpp`, `mqStart`, `mqCancel`, `dragCursorRestore`. Accanto
   alla funzione, due righe che dicono questa regola. Se un punto non rientra in nessuno dei due gruppi, fermati
   e dillo invece di cambiarne il comportamento.

Le prove con `--finti` compilano una copia **sostituendo righe esatte del sorgente** (`FINTI`, `FINTI_DI_QUI`):
se tocchi una di quelle righe, aggiorna l'ancora.

Compilare: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'`. Alla fine, una volta:
`python -I -X utf8 prove/menu-lista-prova.py`, `python -I -X utf8 prove/filtro-casella-prova.py --finti` e, tra
`bash prove/dati-dev.sh salva` e `rimetti`, `python -I -X utf8 prove/destinazione-vaia-prova.py`; poi `/controllo`.
Aggiorna `ARCHITETTURA.md` dove nomina `cursorMoved`.

## Fuori dal compito
La rinomina (206). Raccogliere in una struttura i quattro campi salvati da rettangolo e trascinamento: proponilo
se accorcia, non farlo.

## Da chiedere a Zyruel
Niente.

## Fatto quando
`cursorMoved = true` compare solo dentro le due funzioni; zero avvisi; le tre suite passano (un caso già elencato
in `docs/z-f/da-sistemare.md` che fallisce anche senza la modifica si dice e non si insegue).
