# 089 · [z]t sul motore del 086: avvio, barra della lista, F12, larghezze, tooltip
Stato: in corso · ramo `dev-zt` · Dopo: — (086 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
`app/z-t/` non ha più copie di `core/` né di `app/z-f/` per i cinque punti del 086: [z]t li
chiama dal motore.

## Perché
Terza parte del 086, divisa dal 087 (D-023). Il controllo del 071 ha trovato in `app/z-t/` parti
uguali o quasi a [z]f; il 073 vuole i tooltip dell'intestazione del motore.

## Da leggere
- Il commit del 086 su `dev-core` (`core/avvio.cpp`, `core/table-rows.cpp`, `core/tooltip.cpp`,
  `core/stats.cpp`, `core/table-cols.cpp`) e `prove/motore-minimo.cpp`, che usa tutto come [z]t.
- `app/z-t/main.cpp`, `input.cpp`, `render.cpp`; `docs/z-t/ARCHITETTURA.md`.

## Da fare
1. `git merge dev`, poi `git merge dev-core` in `dev-zt`; `core/avvio.cpp` in `z-t.cpp` dopo
   `core/loop.cpp`. Finché `ui::FIRST_WAIT` resta in `app/z-t/theme.h`, [z]t non compila (è del motore).
2. Per ogni punto, cosa chiamare e cosa togliere (l'elenco del 086):
   - **avvio** (`main.cpp`): `d3dPreloadStart()` al posto di `d3dPreload`; `enableDpiAwareness()`
     al posto di `SetProcessDpiAwarenessContext` (in più il ripiego); `winClassRegister(inst)` al
     posto di `WNDCLASSEXW` + `viewRegister`; `winShowFirst(UI.hwnd, startShow())` al posto di
     `STARTUPINFO`, `activateLater` e `ShowWindow`; via il `SetForegroundWindow` dopo il primo
     frame (lo fa `loopStep`); `firstWait([] { return A.loaded && A.setLoaded; }, { WM_APP_SETLOAD, WM_APP_PROCS })`
     al posto del ciclo con `FIRST_WAIT`; `probeQuantile(v, 50)` al posto di `median`, `(v, 90)` per
     il 90% dei frame;
   - **barra della lista** (`input.cpp`, `render.cpp`): `tableScrollBarDown(A, A, x, y)` al posto di
     `inScrollBar` + `scrollBarDown`, `tableScrollBarMove` di `thumbDrag`, `tableScrollBarEnd(A, A,
     keep)` dentro `gestureEnd` (che resta per il bordo delle colonne), `tableScrollBarDraw(A, A)` del
     disegno in `drawRows`; via `sbDrag` e `sbFrom` (`thumbDrag` di `TableLines`, anche in
     `appBusy` e `WM_MOUSELEAVE`). Cambia: il clic sulla traccia porta lì il cursore e lo prende,
     invece di una pagina (deciso da Zyruel il 10/12/2026, `docs/core/DESIGN.md`, "Barra di
     scorrimento");
   - **F12**: `statsToggle()` al tasto F12; `statsCovers` del motore al posto di `underStats`; `appStatsReset()` azzera `A.readMax` e `A.mergeMax`;
   - **larghezze**: `tableColsSettingsText(kCols, A, d, shared)` e `tableColsSettingsApply(kCols,
     A, k, v)` al posto delle righe `colonna_` (il massimo passa da 2000 a `ui::COL_MAX`, 4000);
   - **tooltip**: in `WM_MOUSEMOVE` `tipAllowed()`, poi, fuori da `statsCovers`, `tableTipHeadAt(kCols, A, A, A, headBox(),
     x, y, UI.padX, -1, kind, index)` o, sulla barra del filtro, `tableFilterFieldAt(A, x, y)` →
     `TIP_TABLE_FILTER`, poi `tipTrack(x, y, kind, index, nullptr)`; in `appTipBuild`
     `tableTipSort(kCols, A, T.index, TIP_MENU_NONE)` (dal 073, con il menu delle colonne, l'altro valore) e `tableTipFilter(A, L"Scrivi in qualsiasi punto per filtrare
     per nome o PID", shortcutsOf(CMD_FILTER_CLEAR))`, con l'id sulla riga "Esc" di `kKeys` (come
     `prove/motore-minimo.cpp`); `fltClearAt` diventa `tableFilterClearAt(A, x, y)`.
3. `docs/z-t/ARCHITETTURA.md` senza i nomi tolti; in `docs/z-t/NOVITA.md` i comportamenti che
   cambiano (F12 che azzera i massimi, i tooltip nuovi, il clic sulla traccia).

## Fuori dal compito
`core/`: un difetto del motore si corregge su `dev-core`, con un prompt suo. Il tooltip delle righe
(073).

## Fatto quando
- Zero avvisi con MSVC e zig per [z]t; `--prova-avvio` come prima.
- `app/z-t/` non ha codice uguale a quello di [z]f per i cinque punti; `/controllo` lo conferma.
