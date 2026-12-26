# 204 · [z]f: quattro pulizie piccole (due doppioni, uno spreco a menu aperto, la riga di Esc)

Stato: pronto · Dopo: 203 (le suite che si lanciano alla fine) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Quattro punti trovati nel codice scritto dopo la beta.16 sono sistemati, senza cambiare il comportamento.

## Perché
Analisi della qualità del codice del 26/12; Zyruel ha scelto di mettere in coda tutto.

## Da fare
`git merge dev` all'inizio. I numeri di riga sono di `b84f9ad`: cerca il testo.

1. **Rallentamenti delle prove.** La riga `if (wchar_t ms[16]; GetEnvironmentVariableW(L"ZF_…", ms, 16) - 1u < 15u)
   Sleep(…)` è identica in `listing.cpp` (`ZF_LETTURA_LENTA`), `links.cpp` (`ZF_LNK_LENTO`), `dirsize.cpp`
   (`ZF_TOTALE_LENTO`) e `compare.cpp` (`ZF_CONTENUTO_LENTO`). Una funzione sotto `#ifdef ZF_DEV` in
   `listing.cpp` (incluso per primo dei quattro; lo includono anche due programmi di `prove\`, da ricompilare).
2. **La voce di nome X nella vista** è cercata in `app.cpp:1217` (`onListing`, `pendingSelect`: controlla che `l`
   sia `A.cur`), `shell.cpp:697` (`SM_RENAME`), `tabs.cpp:251` (`selectByName`) e `fileops.cpp:1722`
   (`renameHitRow`, confronto esatto e non `_wcsicmp`: resta esatto). Una funzione sola, dichiarata in `app.h`.
3. **Menu aperto.** `menuAimCheck` chiama a ogni frame `selectedTwoFolders` (`menu.cpp:138`), che costruisce il
   vettore di tutte le voci selezionate solo per vedere se sono due. Con `selCount(nullptr) != 2` si esce prima
   (a selezione vuota `selectedEntries` dà una voce, il cursore: mai due). La usano anche il menu (`menu.cpp:449`)
   e "Confronta" (`compare.cpp:1434`). Misura il controllo con 100.000 file tutti selezionati, prima e dopo, con
   una riga temporanea nel registro (oggi 6 ms, `ARCHITETTURA.md`), e aggiorna il numero.
4. **La riga di Esc** in `onKey` (`input.cpp`, circa riga 353) concatena 11 chiamate con un commento lungo una
   riga: una funzione che le chiama nello stesso ordine (l'ordine conta: prima ciò che il mouse ha in mano),
   con il commento diviso accanto a ognuna.

Prima di finire: le prove con `--finti` compilano una copia **sostituendo righe esatte del sorgente** (`FINTI`
in `filtro-casella-prova.py`, `FINTI_DI_QUI` in `destinazione-vaia-prova.py`): se tocchi una di quelle righe,
aggiorna l'ancora.

Compilare: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'`. Alla fine, una volta:
`python -I -X utf8 prove/menu-lista-prova.py`, `python -I -X utf8 prove/filtro-casella-prova.py --finti` e, tra
`bash prove/dati-dev.sh salva` e `rimetti`, `python -I -X utf8 prove/destinazione-vaia-prova.py`; poi `/controllo`.

## Fuori dal compito
Calcolare il controllo del menu solo quando la lista cambia (se la misura lo chiede, proponilo); lo stato del
cursore (205) e della rinomina (206); `appWndProc` (208).

## Da chiedere a Zyruel
Niente.

## Fatto quando
Zero avvisi; le quattro variabili dei rallentamenti si leggono in un punto solo; le tre suite passano (un caso già elencato in
`docs/z-f/da-sistemare.md` che fallisce anche senza la modifica si dice e non si insegue); il numero del punto 3
prima e dopo.
