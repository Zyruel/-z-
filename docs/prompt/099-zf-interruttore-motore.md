# 099 · [z]f adotta l'interruttore del motore
Stato: bozza · Dopo: 097 · In parallelo con: 098 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Le righe con interruttore delle opzioni di [z]f usano `drawSwitch` del motore (097), con lo
stesso aspetto e la stessa animazione di oggi.

## Perché
Decisione di Zyruel del 12/12/2026: un interruttore solo nella suite, non una copia per app.

## Da leggere
- `app/z-f/options.cpp` (il disegno dell'interruttore, intorno alla riga 594, con `TAU_TAB_LINE`).

## Da fare
1. `git merge dev`, poi `git merge dev-core`.
2. Il disegno dell'interruttore in `options.cpp` → `drawSwitch`; `TAU_TAB_LINE` resta solo per la
   scheda attiva, se la usa ancora.
3. Catture prima e dopo delle opzioni (z-f-dev, `prove\dev.bat`): uguali; zero avvisi MSVC e zig;
   `/controllo`.

## Fatto quando
Nessun disegno dell'interruttore in `app/z-f/`; le catture uguali.
