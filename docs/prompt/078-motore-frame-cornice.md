# 078 · Il motore in core/: frame, ciclo dei messaggi, F12, cornice, GPU, finestre
Stato: pronto · Dopo: 068 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Il frame (`render`), il ciclo dei messaggi, il pannello F12 con le sezioni comuni, la cornice con
i pulsanti di sistema, il passaggio WARP → GPU e le finestre del processo sono in `core/`; [z]f
aggiunge le sue parti con i richiami dell'app; si comporta e si misura come prima.

## Perché
`locale/piani/motore.md`, "I file e le funzioni", le righe del 078: la seconda parte del vecchio 068.
Senza, [z]t dovrebbe riscrivere frame, ciclo e cornice.

## Da leggere
- `locale/piani/motore.md`: "Le regole del motore", le righe del 078, "La divisione di `base.h` e i
  messaggi" (`WM_APP_GPU`, `WM_APP_SETTINGS` ai numeri del motore).
- `docs/z-f/ARCHITETTURA.md`: frame, vsync, ibrido WARP/GPU, finestre del processo (`g_wins`, `WinLive`).
- `app/z-f/render.cpp` righe 1013–1146 (`render`) e 693–1011 (F12); `main.cpp` righe 290–440 e
  `winRun`; `chrome.cpp`; `hybrid.cpp`; `input.cpp`, `wndProc` (righe 383–420) e i casi NC, DPI, tema.

## Da fare
1. `/prova` sul commit prima: avvio, frame, F12 aperto, passaggio alla GPU nel registro.
2. Una famiglia per volta, compilando dopo ognuna: `loopStep`, `render`, `noteVsyncWait`
   (`core/loop.cpp`, con `appDrawWindow`, `appAnimating`, `appFrameBegin`); F12 (`core/stats.cpp`,
   sezioni comuni, `appStatsRows` per quelle di [z]f); `hybrid.cpp` (`appBusy` al posto di `DD`);
   la cornice comune (`core/chrome.cpp`, `appTitleHit` per lo spazio vuoto della barra del titolo);
   le finestre del processo (`core/windows.cpp`); `uiWndProc` per i messaggi comuni, chiamato per
   primo dal `wndProc` di [z]f.
3. CLAUDE.md (con il sì di Zyruel) e `docs/z-f/ARCHITETTURA.md`, come nel 068.

## Fuori dal compito
Impostazioni, aggiornamento, icone, scorciatoie (081); dividere il `switch` di `wndProc` in una
tabella; cambiare le sezioni o l'ordine delle righe di F12.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova`: avvio, frame, F12, passaggio WARP → GPU come prima (i numeri),
  log pulito; più finestre, ridimensionamento, ingrandisci e snap layout, menu di sistema provati.
- `/controllo` sui file cambiati; nessuna funzione definita due volte; `git grep -nE "\bA\." core/`
  vuoto.
