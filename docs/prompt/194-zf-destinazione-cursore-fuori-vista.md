# 194 · [z]f: per Destinazione il cursore non resta selezionato fuori vista

Stato: pronto · Dopo: — · In parallelo con: 193 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
In ordine per Destinazione, un cursore mai mosso non resta selezionato su una voce finita fuori vista, e Ctrl+Spazio,
tasto Menu e F2 contano come cursore mosso.

## Perché
Due voci di `docs/z-f/da-sistemare.md`, «Da correggere», decise da Zyruel il 24/12/2026: Canc e Ctrl+C agiscono solo
su ciò che si vede; con quei tre gesti si è agito sulla voce, con il filtro non la si è scelta.

## Da leggere
- `docs/z-f/DESIGN.md` §7, colonna Destinazione; le due voci di `da-sistemare.md`.
- `app/z-f/app.cpp`: `cursorHeld`, `resort`, `rebuildView`, `itemsInSpan`; chi scrive `cursorMoved`.
- `app/z-f/input.cpp`, `case VK_SPACE` e `case VK_APPS` in `onKey` (e Maiusc+F10, se passa da un'altra strada);
  `app/z-f/shell.cpp`, `beginRename`.
- `prove/destinazione-vaia-prova.py` (intestazione: come si lancia).

## Da fare
1. Con `/zw:fix`, prima i casi che falliscono in `destinazione-vaia-prova.py`: (a) cursore mai mosso, arrivate le
   destinazioni la riga selezionata è la prima in vista e la lista è rimasta in cima; (b) dopo Ctrl+Spazio, e dopo F2
   poi Esc, sulla prima voce la lista la segue e Indietro la ritrova; (c) dopo il solo filtro no.
2. In `resort`, ramo `quiet` (destinazioni arrivate): se l'ordine è per Destinazione, `cursorMoved` è falso e l'unica
   selezionata è la voce del cursore, cursore e selezione passano alla prima voce in vista. `cursorMoved` resta falso.
   Con più voci selezionate (Ctrl+A) la selezione non si tocca.
3. `cursorMoved = true` per Ctrl+Spazio, tasto Menu e `beginRename` (vale anche nell'anteprima di una cartella, dentro
   il suo `PaneScope`). Il filtro non lo cambia.
4. Guarda la finestra del confronto ordinata per Destinazione (non verificato: se le righe si riordinano all'arrivo,
   vale lo stesso; se la strada è diversa e non ovvia, scrivilo in `da-sistemare.md`).
5. DESIGN [z]f §7, colonna Destinazione; ARCHITETTURA e NOVITA; togli le due voci da `da-sistemare.md`.
6. Compila e prova: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi;
   `bash prove/dati-dev.sh salva destinazione`, la prova, `bash prove/dati-dev.sh rimetti destinazione`.

## Fuori dal compito
La casella della rinomina e il filtro con la rinomina aperta (195); `core/`; `.claude/`. Nelle prove Canc non si
preme: si guarda quale riga è selezionata.

## Fatto quando
- I casi nuovi falliscono senza la modifica e passano con; i 18 di prima passano ancora.
- MSVC e zig senza avvisi; `/controllo` sui file toccati, ogni rilievo corretto o scritto.
- Le due voci non sono più in `da-sistemare.md` e DESIGN §7 dice le due regole.
