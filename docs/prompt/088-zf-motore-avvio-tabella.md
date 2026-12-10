# 088 · [z]f sul motore del 086: avvio, barra della lista, F12, larghezze, tooltip
Stato: in corso · Dopo: — (086 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto (eseguito da Opus, scelta di Zyruel) · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
[z]f chiama dal motore i cinque punti del 086 e non ne ha più copie sue, con lo stesso
comportamento di prima.

## Perché
Seconda parte del 086, divisa dal 087 (D-023): il motore su `dev-core`, ogni app lo adotta sul suo
ramo.

## Da leggere
- Il commit del 086 su `dev-core` (`core/avvio.cpp`, `core/table-rows.cpp`, `core/tooltip.cpp`,
  `core/stats.cpp`, `core/table-cols.cpp`) e `prove/motore-minimo.cpp`, che usa tutto.
- `docs/z-f/ARCHITETTURA.md`, "Avvio, finestra e rendering".

## Da fare
1. `git merge dev`, poi `git merge dev-core` in `dev-zf`; `core/avvio.cpp` in `z-f.cpp` dopo
   `core/loop.cpp`.
2. Per ogni punto, cosa chiamare e cosa togliere (l'elenco del 086):
   - **avvio** (`main.cpp`): `enableDpiAwareness` è del motore (togliere quella di `main.cpp`;
     `launcher.cpp` la chiama già col suo nome); `d3dPreloadStart()` al posto di `d3dPreload` e del
     suo thread; `winClassRegister(inst)` al posto di `WNDCLASSEXW` + `viewRegister` (resta
     `launcherRegister`); `startShow()` per `s.show`; `winShowFirst(A.hwnd, show)` al posto di
     `activateLater` + `ShowWindow`; via il `SetForegroundWindow` dopo il primo frame (lo fa
     `loopStep` con `UI.activateLater`, che poi torna false: il registro della prova lo legge subito
     dopo `winShowFirst`); `fgBefore` si legge prima di `winShowFirst`;
     `firstWait([&] { return A.cur && A.sideFastDone; }, { WM_APP_LISTING, WM_APP_START, WM_APP_SIDEBAR })`
     al posto del ciclo con `< 100` (mette lui `stWait` e `dirty`); `probeQuantile(v, 50)` e
     `(v, 90)` al posto di `sort` e indice. Deduzione da verificare: oggi senza attivazione
     dopo e senza posto [z]f passa `SW_SHOWDEFAULT`, `winShowFirst` passa `show`, che è lo stesso
     valore di `STARTUPINFO` (un collegamento "Ridotta a icona" lo prova);
   - **barra della lista** (nel `PaneScope` dell'anteprima come oggi): `tableThumb(A, lines(), …)`
     al posto di `thumbRect`, `tableScrollBarAt` di `scrollbarAt`, `tableTrackStart`/`Len` di
     `trackStart`/`trackLen`, `tableScrollBarDraw` del disegno in `render.cpp`,
     `tableScrollBarDown` della pressione (il clic a destra delle voci, `x >= itemsRight()`, resta
     preso anche fuori dalla barra, come oggi), `tableScrollBarMove` di `listThumbDrag`,
     `tableScrollBarEnd(…, true)` al rilascio e in `WM_CAPTURECHANGED`; `draggingThumb` e
     `dragOffset` diventano `thumbDrag` e `thumbGrab` di `TableLines`. Nuovo: Esc durante il
     trascinamento chiama `tableScrollBarEnd(…, false)` (in `NOVITA.md`). Oggi il trascinamento
     della barra non è un gesto in corso (`appBusy`, la catena di Esc): tasti e scorciatoie restano
     attivi. Se farlo diventare gesto cambia troppo, lo si scrive in `da-sistemare.md`;
   - **F12**: `statsToggle()` al tasto F12; `statsAt` di [z]f usa `statsCovers` del motore per il rettangolo; `appStatsReset()` azzera `prevPaneMax`, `dropUiMax`,
     `mqMax`, `crumbMax`, `th.texMax`, `th.syncMax`, `th.cellsMax`;
   - **larghezze** (`settings.cpp`): `tableColsSettingsText(kCols, A, d, shared)` e
     `tableColsSettingsApply(kCols, A, k, v)` al posto delle righe `colonna_` (il 4000 è
     `ui::COL_MAX`);
   - **tooltip** (`tooltip.cpp`): `tipMouseMove` diventa `tipAllowed()` + `tipTarget` +
     `tipTrack(x, y, kind, index, owner)`, e quando restituisce true [z]f mette `preview`,
     `rowName` e `rowDir`; `owner` esce da `TooltipExtra` (ora è del motore). `TIP_HEADER` e
     `TIP_COLFILTER` diventano `TIP_TABLE_SORT` e `TIP_TABLE_COLFILTER` con `tableTipHeadAt` (solo
     in Dettagli: in Elenco e Icone l'intestazione ha le etichette di [z]f, e resta `colAt`),
     `tableTipSort(kCols, A, c, menu)` (la riga "Tasto destro…" la mette il motore: `menu`
     `TIP_MENU_GROUPS` dove `tableMenuCols` ha i gruppi, `TIP_MENU_COLS` dove no, come nel riquadro) e
     `tableTipColFilter(kCols, A, FileRows(A.cur), c, shortcutsOf(M_FILTER_CLEAR))`, dopo
     `colFilterable`; `TIP_FILTER` diventa `TIP_TABLE_FILTER` con `tableFilterFieldAt`/
     `tableFilterClearAt` (via `fltFieldAt`, `fltClearAt`; una barra che non si disegna più, come
     quella dell'anteprima chiusa, mette `fltW` a 0) e `tableTipFilter`, nell'anteprima con la riga
     "Tastiera qui" in `extra`. I tipi di [z]f restano sotto `TIP_TABLE` (0x1000).
3. `docs/z-f/ARCHITETTURA.md` (con `core/avvio.cpp` nella tabella dei moduli) e le regole di [z]f
   (`.claude/rules/z-f.md`) senza i nomi tolti.

## Fuori dal compito
`core/`: un difetto del motore trovato qui si scrive e si corregge su `dev-core` con un prompt suo.
Niente che cambi il comportamento di [z]f, tranne Esc sulla barra di scorrimento.

## Fatto quando
- Zero avvisi con MSVC e zig; `--prova-avvio` come prima.
- `prove/confronto.sh` dal commit prima dell'unione: catture uguali.
- In `app/z-f/` nessuna definizione dei nomi tolti (`git grep`).
