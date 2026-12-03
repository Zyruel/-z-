# 032 · Processo unico, fase 1: lo stato della finestra in thread_local, misurato
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
`A`, la parte di `G` che è della finestra e gli `static` di finestra sono `thread_local`, con
ancora una finestra per processo, e le misure dicono se il modello regge (DESIGN §10, "Tutte le
finestre in un solo processo": la condizione di Zyruel).

## Perché
Prima fase del processo unico (prompt 030). Zyruel ha scelto un thread per finestra "solo se si
riesce a rimanere stabili a consumo basso e prestazioni elevate": questa fase lo misura prima di
cambiare il modo in cui si aprono le finestre.

## Da leggere
- `docs/DESIGN.md` §10, "Tutte le finestre in un solo processo"; `docs/idee.md`, stessa voce.
- `src/app.h` (`struct App`, `} A;`), `src/gfx.cpp` (`struct Gfx`, `static Gfx G`, `g_hw`).
- I thread che usano `A.hwnd`: `icons.cpp` (`iconThread`), `thumbs.cpp` (`thThread`),
  `dirsize.cpp` (`DS.hwnd`), `links.cpp` (`LK.hwnd`), `integration.cpp` (`defaultThread`),
  `options.cpp` (`settingsDirThread`).

## Da fare
1. Misurare prima (build MSVC): frame (F12, barra di stato), avvio (`--prova-avvio`), memoria.
2. `App A` e la parte di finestra di `Gfx` in `thread_local`; il device resta in `G` per ora.
3. Gli `static` dei moduli: dividere quelli di finestra (`thread_local`) da quelli del processo.
   Mappa grezza del 3/12 (da ricontrollare, `grep -nE '^\s*static [^(]*;' src/*.cpp`):
   - *di finestra:* `g_dayEnd`, `g_dropTarget`, `g_fieldDrag`, gli `static` di `menu.cpp`,
     `g_vsyncToken`, `g_sm*` e `g_shellCalls`, i flag di giro di `sidebar.cpp`, `FS` e
     `g_frame` (`text.cpp`, i caratteri dipendono dai DPI della finestra), `g_sizeRefilter`, tutto
     `watch.cpp`, `g_zipRunning`/`g_zipGen`, l'accumulatore della rotellina in `input.cpp`;
   - *del processo:* shader, `g_gpuPref`, ibrido (`g_hw*`), `g_listingIds`, `g_punctRank`,
     impostazioni (`g_saveLock`, `g_pendingWrites`…), profili, `g_msgRestart`, zip, le strutture
     `I`, `TH`, `DS`, `LK`, `Upd`, `FileDialogs` (la loro coda per finestra si vede in 033).
4. I sei thread sopra ricevono la finestra nella richiesta, come gli altri (`r->hwnd`).
5. Nella build di prova, un accesso ad `A` fuori da un thread di finestra si ferma con un
   messaggio chiaro (per esempio `A` come funzione che controlla un flag `thread_local`).
6. Verificare (To verify oggi): se MSVC costruisce `App` in ogni thread di lavoro all'avvio del
   thread (costo e memoria per thread), e se zig compila e inizializza i `thread_local` non banali.
7. Misurare dopo, come al passo 1. Se il frame supera 1 ms o l'avvio peggiora oltre il rumore,
   fermarsi e portare i numeri a Zyruel: la riserva è un thread UI per tutte (`idee.md`).

## Fuori dal compito
Più finestre nello stesso processo (033); il device comune (036).

## Fatto quando
- Zero avvisi con MSVC e zig; [z]f si usa come prima; il controllo della build di prova non scatta
  in una sessione di prove normale.
- Le misure prima e dopo sono in `ARCHITETTURA.md`, e DESIGN §10 dice se la condizione regge.
