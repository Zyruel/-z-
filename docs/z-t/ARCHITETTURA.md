# [z]t — architettura

Com'è fatto [z]t: come funziona l'elenco dei processi, cosa si può leggere di Windows e quanto
costa, cosa [z]t chiede al motore della suite. L'interfaccia è in `docs/z-t/DESIGN.md`; i
componenti del motore (`core/`) sono descritti in `docs/z-f/ARCHITETTURA.md`.

## Come funziona

- **Una finestra sola:** all'avvio un mutex `Local\z-t-istanza` (`z-t-dev-istanza` per la build
  di prova); se c'è già, il secondo [z]t cerca la finestra della classe `z-t` per al più
  `FWD_WAIT`, la porta davanti e finisce.
- **Avvio**, con le funzioni del motore (`core/avvio.cpp`): prima della finestra parte il thread
  che prepara Direct3D (`d3dPreloadStart`); dopo la sua creazione, e prima che si mostri, la
  lettura di `impostazioni.txt` e il thread dei processi (vogliono la finestra a cui consegnare).
  La finestra si mostra senza attivarsi (`winShowFirst`, e `loopStep` la attiva dopo il primo
  frame); carattere, icone e swapchain si preparano sul thread dell'interfaccia, che poi aspetta al
  più `FIRST_WAIT` del motore (100 ms, `firstWait`) impostazioni e prima lettura, così il primo
  frame ha già l'elenco.
- **La lettura** (`procs.cpp`, `procsRead`) è un lavoro periodico del motore (`WorkEvery` in
  `core/work.h`): un giro subito, il secondo dopo `READ_SECOND` (250 ms, la prima stima della CPU),
  poi ogni `READ_PERIOD` (1 s). Ridotta a icona (`appResized`, `IsIconic`) la lettura si ferma, e al
  ripristino riparte con un giro subito e il secondo dopo 250 ms. Ogni giro:
  - `NtQuerySystemInformation(SystemProcessInformation)` nel buffer del thread (1 MB, si allarga se
    non basta); il processo inattivo (PID 0) non c'è;
  - CPU e I/O come differenza dalla lettura prima, per chiave (PID più ora di avvio, `procKey`),
    divisa per il tempo trascorso; se la lettura prima è più vecchia di `READ_STALE` periodi (dopo
    una pausa) i valori restano vuoti per un giro;
  - nome e percorso solo per le chiavi che il thread non ha mai visto: il percorso da
    `SystemProcessIdInformation` senza aprire il processo, da `\Device\…` alla lettera dell'unità
    con `QueryDosDevice` (la tabella delle unità si fa una volta);
  - il risultato (`ProcSnap`) va alla finestra con `workPost` e una generazione di `workGen`.
- **La presa** (`onProcs`, thread dell'interfaccia): scarta una generazione superata, aggiunge le
  righe nuove (indice stabile, `byKey` dalla chiave all'indice), aggiorna i valori, segna `gone`
  chi non c'è più (con gli ultimi valori). Le icone le chiede il disegno a `icons.cpp`, per
  percorso.
- **Ordine fermo** (`frozen`): con il mouse sulla tabella, un bordo o la barra trascinati, o per
  `FREEZE_KEYS` (3 s) dopo un tasto di movimento, le righe nuove si aggiungono in fondo e l'ordine
  non si rifà (`stale`). Quando l'ordine si libera (il mouse esce, `TIMER_UNFREEZE`) o con un clic
  sull'intestazione, `tableRebuild` toglie le righe finite (`procsCompact`, che rimappa selezione,
  ancora e `byKey`), ordina con `tableSort` e rifà la vista con `tableFilterInto`. Cursore e
  selezione seguono la riga, non la posizione; finché l'utente non ha mosso il cursore, resta sulla
  prima riga.
- **La tabella** è quella del motore: `App` eredita `TableState`, `TableLayout`, `TableLines`,
  `TableFilterBar` e `TableWin`; la sorgente delle righe è `ProcRows` (confronto per colonna, poi
  nome, poi PID; testo del filtro: nome o PID). Le colonne sono `kColDefs`, le larghezze e l'ordine
  si salvano in `impostazioni.txt` (`ordine`, `ordine_decrescente`, `dettaglio`, `dettaglio_larghezza`; le larghezze `colonna_<chiave>`
  le scrive il motore, `tableColsSettingsText`). Del motore sono anche la barra di scorrimento
  (`tableScrollBarDown`/`Move`/`End`/`Draw`) e i tooltip del titolo di una colonna e del campo del
  filtro (`tableTipHeadAt`, `tableFilterFieldAt`, poi `tableTipSort` e `tableTipFilter` in
  `appTipBuild`).
- **Il disegno** (`render.cpp`) è virtualizzato: solo le righe in vista, i numeri a destra, uno
  zero come cella vuota (`procCell`), le righe finite in `C_FAINT`, il cursore solo con la finestra
  attiva.
- **Le azioni** (`azioni.cpp`) girano sul thread dell'interfaccia: sono chiamate che tornano
  subito (`OpenProcess` con il solo accesso che serve, `TerminateProcess`, `SetPriorityClass`,
  `SetProcessAffinityMask`, `SetProcessInformation` per la modalità efficienza, `PostMessage`
  WM_CLOSE alle finestre di primo livello trovate con `EnumWindows`) e `actEach` ne misura il tempo
  (oltre `LOG_ACT`, 4 ms, va nel registro; F12 ha la riga "azione"). Si agisce sulle righe scelte
  (`actRows`: indici di riga ricalcolati a ogni azione, mai tenuti tra due frame); l'esito si conta
  (`ActRes`) e `actReport` dà un solo avviso. Ciò che può bloccarsi va su un thread (sotto).
  - **Sospendi e Riprendi** (`NtSuspendProcess`/`NtResumeProcess` da ntdll con `GetProcAddress`)
    aspettano i thread di ogni processo: vanno su un thread (`suspendRun`, con una copia di PID, ora
    di avvio, chiave e nome: mai `A.procs` da lì) e `onSuspendDone` mette lo stato e l'avviso.
  - **Un solo lavoro per volta** (`g_susBusy`): `Proc::suspended` cambia a lavoro finito, e due
    Sospendi di fila sospenderebbero due volte. Dopo l'esito la lettura non lo cambia per
    `SUSPEND_HOLD` (`Proc::susHold`): una già partita è di prima. [z]t non sospende se stesso.
    Misura: F12 "sospendi (thread)", registro oltre `LOG_SUSPEND` (50 ms).
  - **Chiudi in due tempi:** `Proc::act` è `ACT_NONE`, `ACT_CLOSING` (WM_CLOSE mandato, il
    `TIMER_CLOSE` aspetta `CLOSE_WAIT`) o `ACT_CONFIRM` ("Terminare?"). Alla scadenza `actAlive`
    (`GetExitCodeProcess`) dice se il processo c'è ancora; senza finestre si passa subito alla
    conferma. L'albero è "stesso padre, avviato dopo" (`procIsChild`: i PID si riusano, la sola
    `ppid` non basta). `actCloseTimer` misura `actAlive` come le altre azioni.
  - **La conferma:** lo stato per riga resta in `Proc::act`, l'armarsi e le regole sono del motore
    (`confirm*`, un solo id `CONFIRM_PROC`: `confirmSet` dove una riga passa a `ACT_CONFIRM`,
    `confirmDraw` per la domanda in `render.cpp`). Un secondo Canc o il clic su "Terminare?"
    (`confirmPress` con `procAskAt`, che usa `confirmAt` del motore) chiama `actTerminate` (tutte le
    righe in conferma; [z]t stesso chiude la sua finestra).
  - **Annullare:** il mouse che esce dalla riga o dalla finestra (`actHover` → `confirmHover`, da
    `WM_MOUSEMOVE`, `WM_MOUSELEAVE` e `hoverFollow`; le righe seguono il motore); un tasto non
    modificatore (`confirmKey`), un clic altrove, il tasto destro, il cursore, il filtro, l'ordine e
    F12 (`actCancel`, che spegne anche il motore). `actConfirmCheck` (da `onProcs`) lo spegne se
    l'ultima riga è finita. La ripetizione automatica (bit 30 di `lParam`) non conta; un
    modificatore da solo non annulla (Maiusc+Canc).
  - **Sospeso:** si legge dalla stessa lettura: tutti i thread in attesa con motivo "Suspended"
    (`NtThread`, 80 byte dopo `SYSTEM_PROCESS_INFORMATION`); la priorità di base (`kPrioBase`: 4, 6,
    8, 10, 13) dice il livello mostrato.
  - **Apri percorso** e **diritti** su un thread (`ZF_WORK`, risultato con `WM_APP_ACTDONE`): la
    prima legge `Directory\shell` in HKCU e, se il predefinito è [z]f, lancia `z-f.exe /select,…`,
    altrimenti (e sempre con i diritti: la chiave in HKCU la può riscrivere un programma senza diritti)
    `SHOpenFolderAndSelectItems`; la seconda è `ShellExecuteEx` con `runas`, che si
    ferma sulla richiesta di Windows. Se riesce, la vecchia istanza si chiude da sola (WM_CLOSE);
    la nuova aspetta il suo processo (`--dopo=`, `ELEVATE_WAIT`) e parte con `--filtro=`.
  - **Il menu** (`menuProc`, il processo del cursore): una voce per azione con la sua scorciatoia
    (`kKeys` → `shortcutFor`); "Priorità…" e "Affinità…" aprono un secondo menu al posto del primo.
    Dopo il clic su una voce il secondo clic di un doppio clic non conta (`g_menuClickAt`), salvo su
    una voce a spunta che lascia il menu aperto (`g_menuKeepOpen`: conta due volte); chiuso il menu,
    `menuAfter` rimette hover e ordine fermo in pari col mouse.
  - **I tasti del menu:** il tasto che ha chiuso il menu (`g_menuKeyHeld`) e il tasto Menu non
    agiscono con la ripetizione automatica; Maiusc+F10 è un tasto di sistema (`WM_SYSKEYDOWN`, e
    `WM_SYSKEYUP` di F10 e Alt non va a `DefWindowProc`).
- **Il pannello di dettaglio** (`dettaglio.cpp`): occupa a destra `detWidth` (`DETAIL_W`, bordo
  trascinabile tra `DETAIL_MIN` e `DETAIL_MAX` della finestra; `detailPlace` dà il bordo destro
  alla tabella). I collegamenti (padre, figli) tengono la chiave del processo, non la riga: le
  righe si compattano tra un frame e il clic.
  - Ciò che costa sta su un thread (`detailRun`, `ZF_WORK`): descrizione ed editore dalla versione
    dell'exe, utente dal token, riga di comando (`NtQueryInformationProcess`, classe 60), servizi
    ospitati (`EnumServicesStatusEx`), connessioni TCP (`GetExtendedTcpTable`). `version.dll` e
    `iphlpapi.dll` si caricano una volta sul thread, solo da System32, alla prima lettura: dopo il
    primo frame (il cursore e `DETAIL_DELAY`), mai prima. Il processo si apre con `actOpenId`, che
    controlla l'ora di avvio: un PID riusato non dà i dati di un altro.
  - Una richiesta per volta (`detAsked`, la prossima in `detQueued`: quella del pannello vale più di
    quella di un tooltip), dopo `DETAIL_DELAY` (80 ms) dall'ultimo spostamento del cursore, con una
    cache per chiave (64 voci) rinnovata dopo `DETAIL_REFRESH` (5 s).
  - I grafici di CPU e Memoria sono i 60 campioni (`HIST_N`) che `onProcs` scrive in `cpuH`/`memH` a
    ogni giro con differenze.
  - Percorso e riga di comando si spezzano in righe con `textLineEnd` del motore (dopo uno spazio o
    un `\`, fino a `DETAIL_WRAP_MAX` caratteri): `detWrap` a ogni frame, senza memo. Misurato:
    "dettaglio (disegno)" in F12 0,02 ms (peggiore 0,03) con percorso e comando su due righe.
  - L'intestazione ha l'icona grande dell'exe (`iconBigForKey` con la chiave di `drawProcIcon`, il
    percorso; `.exe` se manca; `drawIconBig`), che arriva dal thread delle icone del motore: nessun
    lavoro nostro per frame oltre la ricerca in cache; misurata nello stesso "dettaglio (disegno)".
  - Il tooltip di una riga (`TIP_PROC`, a pannello chiuso) prende descrizione, comando e utente dalla
    stessa cache: se mancano `appTipWait` li chiede e il tooltip aspetta al più `TIP_INFO_WAIT`;
    `onDetail` lo mostra appena arrivano. Il percorso e i collegamenti del pannello, e il suo bordo,
    hanno il loro tooltip (`TIP_DET_PATH`, `TIP_DET_LINK`, `TIP_DET_EDGE`).

*Misurato* (10/12/2026, build di prova MSVC con il pannello aperto, `z-t-dev.exe --prova-avvio` e
prove a schermo con i processi di `prove\processo-prova.cpp`, 315–318 processi):

- contenuto a schermo 37–51 ms dall'avvio, prima lettura consegnata a 32–40 ms (il primo avvio dopo
  la compilazione, a freddo, 89 e 81 ms);
- un giro sul thread 4,0–4,7 ms, di cui `NtQuerySystemInformation` quasi tutto: la parte di [z]t
  (differenze, percorsi delle righe nuove) è sotto 0,1 ms. La chiamata costa 1,2 ms ripetuta
  subito, 4,3–4,5 ms una volta al secondo o ogni 250 ms (programma di prova a parte): è il costo
  "a freddo" di Windows, non del buffer;
- la presa sul thread dell'interfaccia 0,08 ms, il frame 0,06 ms di mediana (0,08 al 90%, 0,15–0,18
  al 99%);
- ridotta a icona: 4,6–7,2 milioni di cicli in 5 s, contro 170–240 milioni con la finestra aperta
  (`QueryProcessCycleTime`);
- azioni e dettaglio (F12, "azione", "dettaglio (thread)", "dettaglio (disegno)"): un'azione sul
  thread dell'interfaccia 0,03 ms, una sospensione sul suo thread 0,03 ms (con processi di prova
  piccoli: con processi grandi e tanti thread costa di più, per questo sta su un thread), una
  lettura del dettaglio 1,2 ms sul thread, il disegno del pannello 0,02 ms (0,04 al peggio). Nel
  registro nessuna riga di "azione sui processi lenta" (4 ms) né di "dettaglio lento" (300 ms).
  Il solo messaggio lento (25–32 ms) è la prima presa con le icone.

Il registro `z-t-log.txt` scrive un giro sul thread oltre `LOG_READ` (8 ms) e una presa oltre
`LOG_MERGE` (4 ms); F12 mostra lettura, "di cui Windows", presa e ordine fermo o libero, e a ogni
apertura e chiusura azzera i peggiori (`statsToggle`, e `appStatsReset` per lettura e presa).

## Moduli

| File | Cosa fa |
| --- | --- |
| `app/z-t/z-t.cpp` | unity build: i file di `core/` (con gli avvisi di funzioni inutilizzate spenti solo per loro, con zig) e i moduli di [z]t |
| `app/z-t/id.h`, `risorse.h`, `z-t.rc` | nome, versione, prefisso dei tag, cartella dei dati; l'icona (per ora quella di [z]f) |
| `app/z-t/messaggi.h` | i messaggi dei thread (`WM_APP_PROCS`, `WM_APP_SETLOAD`, `WM_APP_DETAIL`, `WM_APP_ACTDONE`) |
| `app/z-t/theme.h` | misure e tempi di [z]t: larghezze delle colonne, periodi della lettura, soglie del registro |
| `app/z-t/app.h` | `Proc`, le colonne (`kColDefs`), lo stato della finestra `App`, le dichiarazioni anticipate |
| `app/z-t/procs.cpp` | la lettura sul thread, la presa, la sorgente delle righe, l'ordine fermo |
| `app/z-t/azioni.cpp` | chiudi (gentile, conferma sul posto, albero), sospendi, priorità, affinità, efficienza, apri percorso, copia, diritti, menu del tasto destro |
| `app/z-t/dettaglio.cpp` | il pannello di dettaglio: letture sul thread, cache, disegno, collegamenti, bordo trascinabile |
| `app/z-t/render.cpp` | misure della finestra (`layout`), righe, barra in fondo con lo scudo, frame |
| `app/z-t/input.cpp` | mouse, tastiera, scorciatoie, timer, richiami del motore, impostazioni |
| `app/z-t/main.cpp` | istanza unica, avvio, impostazioni, la prova d'avvio (`--prova-avvio`) |

## Cosa si legge dei processi

Tutte le misure con `prove\processi-prova.cpp` (`build.bat prova prove\processi-prova.cpp
advapi32.lib user32.lib shell32.lib ole32.lib iphlpapi.lib rstrtmgr.lib`, poi
`build\processi-prova.exe [sezione]`), senza diritti di amministratore, su Windows 11 (build
26300), Ryzen 9 7900 a 24 processori logici, con 272 processi. Il programma non chiude né cambia
niente: apre processi, servizi e chiavi solo per sapere se l'accesso c'è.

- **Elenco** (sezione `elenco`): `NtQuerySystemInformation(SystemProcessInformation)` in un
  buffer di 1 MB dà in una chiamata nome, PID, padre, sessione, thread, handle, tempi di CPU,
  working set privato, commit, contatori di I/O. *Misurato:* 0,98 ms di mediana (0,77–1,29), anche
  copiando le righe (0,96); Toolhelp32 3,97 ms, e solo nome, PID, padre e thread. Si usa la prima.
  Sono chiamate ripetute una dopo l'altra: una volta al secondo costa circa 4,5 ms ("Come
  funziona").
- **CPU** (`cpu`): differenza dei tempi (utente più kernel) tra due letture, diviso tempo trascorso
  per numero di processori; un processo si riconosce da PID più ora di avvio, perché i PID si
  riusano. *Misurato:* la differenza per 272 processi 0,015 ms; la somma dei processi (6,0%)
  coincide con `GetSystemTimes` (5,9%).
- **Memoria** (`memoria`): il working set privato è nella stessa lettura, senza aprire i processi.
  *Misurato:* nessun processo a zero; il commit coincide con `GetProcessMemoryInfo` entro il 5% in
  127 su 128.
- **Percorso dell'exe** (`percorsi`): `SystemProcessIdInformation` lo dà per PID senza aprire il
  processo (`\Device\HarddiskVolumeN\…`, da tradurre con `QueryDosDevice`). *Misurato:* 269 su 271
  in 0,13 ms in tutto (i due senza sono System e Registry); `OpenProcess` più
  `QueryFullProcessImageName` 128 su 271 in 2,3 ms. 107 exe diversi.
- **Icone** (`icone`): `SHGetFileInfo` come `icons.cpp`. *Misurato:* la prima chiamata 18 ms, poi
  1,1 ms di mediana a icona (0,4–3,9), 301 ms per 105 exe: su un thread, mai prima del primo frame.
- **Accesso senza diritti** (`accesso`): nella sessione dell'utente 126 processi su 134 si aprono
  (lettura limitata, token, riga di comando, chiusura); non si aprono csrss, winlogon, fontdrvhost,
  dwm e i servizi di schede video e altri programmi. Dei 135 processi delle altre sessioni (i
  servizi) nessuno. Tre processi elevati dell'utente si chiudono lo stesso: dipende da come sono
  stati avviati, quindi una chiusura si prova e un errore si dice. Tutte le aperture: 2,2 ms.
- **Disco e rete per processo** (`io`): i contatori di I/O della lettura contano letture e
  scritture di file, comprese la cache e le condivisioni di rete, non il disco fisico: la colonna si
  chiama I/O. `GetExtendedTcpTable` dà le connessioni per processo (100 di 29 processi, 0,52 ms),
  non i byte. I byte di rete per processo chiedono ETW, gli eventi del kernel: senza diritti
  l'avvio della sessione dà accesso negato (errore 5), sia il logger del kernel sia una sessione
  privata. **Rete per processo: non fattibile senza diritti**; con i diritti, da misurare.
- **Totali** (`sistema`): memoria (`GlobalMemoryStatusEx`, 0,003 ms), rete (`GetIfTable2`, 1,1 ms),
  disco fisico (`IOCTL_DISK_PERFORMANCE` su `\\.\PhysicalDrive0` aperto senza accesso: funziona
  senza diritti, 0,025 ms). GPU: da misurare nella fase delle prestazioni (D3DKMT o i contatori
  "GPU Engine").
- **File aperti** (`aperti [file]`):
  - chi tiene aperto un file: il Restart Manager (`RmGetList`), 37–52 ms a domanda; trova anche
    processi di altri utenti (System e Registry su `NTUSER.DAT`, Vivaldi sulla sua cronologia). Su
    `kernel32.dll` risponde con l'errore 6: le DLL di sistema sono da capire;
  - i file aperti da un processo: l'elenco di tutti gli handle del sistema
    (`SystemExtendedHandleInformation`, 117.000 handle in 7–8 ms, 8 MB), poi una copia di ogni
    handle di tipo File dei processi che si aprono con `PROCESS_DUP_HANDLE` (121 su 266) e il suo
    percorso solo se è un file su disco (`GetFileType`, perché su una pipe la domanda del nome può
    bloccarsi). *Misurato:* 6.970 handle di file, 3.680 copiati, 2.374 con il percorso, 60–64 ms. Su
    un thread, a richiesta.
- **Servizi** (`servizi`): `EnumServicesStatusEx` 292 servizi, 131 avviati in 121 processi, 1,3 ms;
  avviare o fermare chiede i diritti (accesso negato su Spooler).
- **App di avvio** (`avvio`): le chiavi `Run` e `StartupApproved\Run` dell'utente e di tutti, e le
  due cartelle Esecuzione automatica, in 0,5 ms. Senza diritti si cambiano solo quelle dell'utente.

## Cosa chiede al motore

Per il piano del motore: ciò che [z]t usa di [z]f, oltre a finestra, cornice, tema,
ciclo dei messaggi, F12, registro dei rallentamenti, impostazioni con `saveDataAsync`, `notice` e
aggiornamento con il prefisso `z-t-v`.

- **Tabella generica**, il pezzo più grande:
  - colonne con una funzione che dà il valore della riga, una che dà il testo e il confronto per
    l'ordine; numeri a destra; menu delle colonne, larghezze trascinabili, virtualizzazione;
  - righe riconosciute da una chiave (PID più ora di avvio), non dalla posizione: selezione,
    cursore e hover seguono la riga a ogni aggiornamento (come `remapByName` per i nomi);
  - valori che cambiano ogni secondo senza rifare la tabella, e **ordine fermo**: la permutazione
    resta finché la tabella non la libera, le righe nuove in fondo, quelle finite in `C_FAINT`;
  - filtro per testo e per colonna con le fasce di valori (`TableFilter`, `tableValues`, in
    `core/table.h`); gruppi con i totali delle colonne dei numeri nell'intestazione.
- **Barra laterale** generica: voci con conteggio, e la barra d'uso delle unità per i totali.
- **Pannello di dettaglio** a destra come l'anteprima: righe etichetta e valore (`tipRow`,
  `fileRows`), collegamenti, sezioni che si aprono e leggono a richiesta.
- **Menu** con sottomenu, scelta sola e voci a spunta che non chiudono (`MenuItem::keep`).
- **Conferma sul posto** del motore (`confirm*`, `core/draw.cpp`): lo stato per riga e "Chiusura…" sono
  di [z]t (`Proc::act`, `kConfirmText`, `actCancel`); `IC_SHIELD` (lo scudo, `0xEA18` del font di
  icone) è in `theme.h`.
- **A capo, avviso degli appunti e icona grande** del motore: `textLineEnd`, `clipSetNotice` (il
  ramo di `WM_APP_CLIPSET` è una riga), `iconBigForKey`/`drawIconBig`.
- **Lavoro periodico** nel componente dei thread: `WorkEvery` in `core/work.h` (la lettura dei
  processi).
- **Icone degli exe** da `icons.cpp` per percorso, e la descrizione dalla versione dell'exe, letta
  sullo stesso thread.
- **Aprire un percorso** nel file explorer predefinito con il file selezionato (`shellOpenStart`
  e la forma `/select,`).
- **Grafici** (fase delle prestazioni): un componente nuovo, linee degli ultimi 60 secondi.
