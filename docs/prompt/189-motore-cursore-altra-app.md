# 189 · Motore: con un'altra applicazione davanti il cursore del filtro sparisce
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `.claude/worktrees/core`

## Obiettivo
Quando la finestra non ha la tastiera, il campo del filtro non disegna il cursore; tornando, ricompare.

## Perché
Scelta di Zyruel del 24/12/2026 (`locale/scelte-design.md`): un solo cursore dice dove finisce quello che scrivi,
come nelle caselle di Windows. Parte da `dev-core` `d884b43`, committato e pushato (prima, `git merge dev`).

## Da leggere
La voce «Motore: con un'altra applicazione davanti…» in `docs/z-f/da-sistemare.md`; DESIGN comune §7, «campo del
filtro»; `tableFilterBarDraw` in `core/table-rows.cpp`.

## Da fare
1. Il cursore si decide in un punto solo: `bool caret = !UI.menu.open && !appKeysElsewhere(b)` in
   `tableFilterBarDraw`; vale per la casella (`drawField` con `caret`) e per il cursore dopo il testo scritto dalla
   lista. Si aggiunge lo stato «la finestra ha perso la tastiera», tenuto dal motore (`core/loop.cpp`, dove
   `uiWndProc` guarda già `WM_ACTIVATE`), senza richiami nuovi e senza toccare le app. Al cambio `UI.dirty`.
2. **Le prove lavorano su finestre mai attivate** (avviate ridotte e messe dietro) e controllano il cursore: lo stato
   nasce «ha la tastiera» e cambia solo con i messaggi di fuoco, mai leggendo `GetForegroundWindow`. Verificare che
   `WM_ACTIVATE` o `WM_KILLFOCUS` coprano anche i menu a comparsa (`core/popup.cpp`) e la casella senza tastiera.
3. Prima del codice il caso che fallisce, in `prove/motore-minimo.cpp` (`--prova-filtro`, accanto ai casi di
   `appKeysElsewhere`): finestra disattivata, nessun cursore; riattivata, c'è. Il caso del tooltip manda già
   `WM_ACTIVATE` con `WA_INACTIVE`: non deve lasciare lo stato ai casi dopo.
4. DESIGN comune §7: all'elenco «quando ciò che si scrive non va nel campo» si aggiunge la finestra senza tastiera; e
   «durante una rinomina» diventa «durante una rinomina, se i tasti sono suoi» (scelta dello stesso giorno, il codice
   di [z]f è il prompt 192). ARCHITETTURA, il paragrafo sul cursore del campo. La voce di `da-sistemare.md` si toglie.

## Fuori dal compito
Il cursore durante i gesti del mouse (resta: già in DESIGN). Le caselle che non sono il filtro. Il codice delle app.

## Fatto quando
- Da Bash, nella copia: `cmd //c '.\build.bat motore'` senza avvisi (MSVC e zig); `--prova-filtro` di
  `build\motore-minimo.exe` (`/prova` §1) tutto a 1; il caso nuovo dà 0 senza la modifica.
- `/controllo` sui file cambiati: i rilievi corretti, o scritti in `da-sistemare.md` se chiedono una scelta.
