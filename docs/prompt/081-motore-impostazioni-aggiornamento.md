# 081 · Il motore in core/: impostazioni, aggiornamento, icone, scorciatoie; il programma minimo
Stato: pronto · Dopo: 070 (il 078 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Il salvataggio dei file (`saveDataAsync`), le impostazioni comuni, l'aggiornamento, le icone della
shell e il meccanismo delle scorciatoie sono in `core/`; un programma minimo in `prove\`
(finestra, pannello, menu, tooltip, avviso) si compila con il solo `core/`: la prova che il motore
sta in piedi da solo.

## Perché
`locale/piani/motore.md`, le righe del 081: la terza parte del vecchio 068. `update.cpp` arriva qui
già con repository e prefisso del tag come parametri (070).

## Da leggere
- `locale/piani/motore.md`: "Le regole del motore", le righe del 081, "La divisione di `base.h`"
  (`WinLive : WinLiveExtra` per le icone; `WM_APP_ICON`, `WM_APP_UPDATE`, `WM_APP_UPDCLEAN`).
- `docs/z-f/ARCHITETTURA.md`: impostazioni e file di [z]f, aggiornamento, icone.
- `app/z-f/settings.cpp`, `update.cpp`, `icons.cpp`, `options.cpp` (`kShortcuts` e dintorni).

## Da fare
1. `/prova` sul commit prima: avvio, lettura delle impostazioni, icone della lista (F12).
2. Una famiglia per volta: impostazioni (`core/settings.cpp`, le chiavi comuni nel motore, le altre
   con `appSettingsText`/`appSettingsApply`; la cartella dei dati da `ZF_ID`); `update.cpp` (il
   riavvio con le schede con `appRestartSave`/`appRestartLoad`, i testi dal nome dell'app);
   `icons.cpp` (con `WinLive : WinLiveExtra`); le scorciatoie (`core/shortcuts.cpp`,
   `appShortcuts`, `appMenuRun`); i numeri dei timer del motore in un intervallo loro in
   `core/base.h`, come i `WM_APP` (oggi `TIMER_GPU` 4 e `TIMER_GPU_LOST` 13 sono in mezzo a quelli
   di [z]f, 1–24 in `input.cpp`), con i timer del tooltip gestiti da `uiWndProc` (deciso da Zyruel
   il 10/12/2026, nel 078).
3. `prove\motore-minimo.cpp`: include solo `core/`, definisce i richiami vuoti o minimi, apre una
   finestra con un pannello, un menu, un tooltip e un avviso; `build.bat prova` lo compila.
4. CLAUDE.md (con il sì di Zyruel: anche "Scorciatoie") e `docs/z-f/ARCHITETTURA.md`.

## Fuori dal compito
La tabella (069); i tag e le Release (070, già fatto); cambiare formato o nome dei file di [z]f.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova` come prima (i numeri); `prove/aggiornamenti-prova.py` passa;
  impostazioni e profili si leggono dai file di prima (una copia di `%APPDATA%\z-f-dev`).
- `prove\motore-minimo.cpp` compila senza avvisi e si apre (screenshot nel resoconto).
- `git grep -nE "\bA\." core/` vuoto; nessuna funzione definita due volte.
