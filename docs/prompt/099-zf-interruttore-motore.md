# 099 · [z]f adotta l'interruttore del motore
Stato: bozza · Dopo: — (097 chiuso, `69223a9` su `dev-core`) · In parallelo con: 098 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Le righe con interruttore delle opzioni di [z]f usano `drawSwitch` del motore (097), con lo
stesso aspetto e la stessa animazione di oggi.

## Perché
Decisione di Zyruel del 12/12/2026: un interruttore solo nella suite, non una copia per app.

## Da leggere
- `app/z-f/options.cpp` (il disegno dell'interruttore, intorno alla riga 594, con `TAU_TAB_LINE`).

## Da fare
1. `git merge dev`, poi `git merge dev-core`.
2. Il richiamo è ora `notice(text, info, uint32_t icon = 0)` (`core/app-richiami.h`, 097): la
   definizione in `shell.cpp` prende `icon` e lo passa a `noticeSet`, altrimenti le chiamate sono
   ambigue e non compila; l'avviso si disegna con `drawNotice` (`core/notice.h`) al posto del
   `drawText` di `render.cpp` (e dei riquadri, se ne hanno uno loro).
3. Il disegno dell'interruttore in `options.cpp` → `drawSwitch`; `TAU_TAB_LINE` resta solo per la
   scheda attiva, se la usa ancora.
4. Catture prima e dopo delle opzioni (z-f-dev, `prove\dev.bat`): uguali; zero avvisi MSVC e zig;
   `/controllo`.

## Fatto quando
Nessun disegno dell'interruttore in `app/z-f/`; le catture uguali.
