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
  - La scala è quella del motore: `scaleSystem` per misurare la finestra, `scaleInitial` dopo
    averla creata, quindi vale `--scala=<n>` (DESIGN comune, «Scala forzata»). Misurato: con
    `--scala=1.75` a 96 DPI l'area interna è 1734 × 1182, senza 984 × 672.
- **La lettura** (`procs.cpp`, `procsRead`) è un lavoro periodico del motore (`WorkEvery` in
  `core/work.h`): un giro subito, il secondo dopo `READ_SECOND` (250 ms, la prima stima della CPU),
  poi ogni `READ_PERIOD` (1 s). Ridotta a icona (`appResized`, `IsIconic`, `A.minimized`) la
  lettura continua, così i grafici di Prestazioni e del pannello non hanno buchi; la presa tiene
  totali, grafici e righe (`procsCompactHidden` toglie i finiti), ma la vista, il dettaglio
  (`detailTick`) e le letture lente (`extraTick`) aspettano il ripristino (`procsStale`). I servizi
  ridotta a icona si fermano (`workEveryPause`) e al ripristino si leggono subito. Ogni giro:
  - `NtQuerySystemInformation(SystemProcessInformation)` nel buffer del thread (1 MB, si allarga se
    non basta); il processo inattivo (PID 0) non c'è;
  - CPU e I/O come differenza dalla lettura prima, per chiave (PID più ora di avvio, `procKey`),
    divisa per il tempo trascorso e mai sotto zero. Se in mezzo il PC ha dormito (`procAsleep`:
    l'orologio che conta la sospensione contro quello che non la conta, `SLEEP_MIN`) o sono passati
    più di `READ_HOLD` ms la differenza non si fa: i valori restano vuoti per un giro
    (`ProcSnap::lost`) e la lettura dopo arriva presto. Svegliandosi
    (`WM_POWERBROADCAST`) la finestra chiede subito un giro;
  - nome e percorso solo per le chiavi che il thread non ha mai visto: il percorso da
    `SystemProcessIdInformation` senza aprire il processo, da `\Device\…` alla lettera dell'unità
    con `QueryDosDevice` (la tabella delle unità si fa una volta) e dal nome corto a quello lungo
    (`procLongPath`), ma non su un percorso lento (`procSlow`); un percorso senza unità resta quello
    di Windows, con l'icona generica;
  - Thread, Handle e Commit (`NumberOfThreads`, `HandleCount`, `PagefileUsage`), la priorità di base e
    l'ora di avvio vengono dalla stessa chiamata: le colonne non costano nulla in più;
  - **le tabelle in più**, solo se servono (`g_procWant`, aggiornato da `procsWantUpdate` a ogni
    cambio di colonne o di gruppo; se ne aggiunge una dopo la prima stima della CPU, il thread fa un
    giro subito: prima, il giro a `READ_SECOND` le legge già): i servizi
    (`svcEach`) per la colonna Servizi e per il tipo, le connessioni TCP (`tcpEach`; `iphlpapi.dll`
    si carica qui, solo da System32) per Connessioni, le finestre di primo livello (`winsEnum`) per
    il tipo; `svcEach` e `tcpEach` le usa anche il pannello di dettaglio. `ProcSnap::optMs` è il
    loro tempo (F12, oltre `LOG_OPT` nel registro);
  - **di chi è una finestra** lo dice solo `winOwner`, per il tipo (`winsEnum`) e per la chiusura
    (`closeEnum`): la cornice di un'app di Windows (`ApplicationFrameWindow`) è dell'app che
    contiene, e se è vuota non è di nessuno;
  - i totali della barra laterale (`totali.cpp`, `sysRead`): la CPU dal tempo inattivo dei
    processori (`sysCpuRead`, sotto), la memoria da `GlobalMemoryStatusEx` a ogni giro; I/O e rete
    come differenza dei contatori, con gli stessi `diff` e `soon` della CPU. La prima lettura, che
    il primo frame aspetta, legge la memoria e i tempi dei processori: dischi e rete (e
    `iphlpapi.dll`) cominciano dalla seconda;
  - **la CPU totale e quella di ogni processore** sono la stessa misura, per la barra laterale e per
    i grafici: `NtQuerySystemInformation(SystemProcessorPerformanceInformation)`, un gruppo di
    processori alla volta. La somma dei processi perderebbe quelli nati e finiti tra due letture;
  - i dischi dei totali: ogni `\\.\PhysicalDrive0…15` si apre senza accesso, si legge con
    `IOCTL_DISK_PERFORMANCE` (byte, e `IdleTime` su `QueryTime` per il tempo attivo) e si chiude a
    ogni giro, così un handle non impedisce di espellere una chiavetta e un disco inserito dopo
    conta dal giro dopo;
  - la rete dei totali: le schede fisiche (`HardwareInterface`, non il loopback né le interfacce
    filtro, che ripetono i byte della loro scheda) si elencano con `GetIfTable2` ogni `NET_RESCAN`
    giri o quando una non risponde, e a ogni giro si rileggono una per una con `GetIfEntry2`;
  - le letture dei totali per Prestazioni: letture e scritture dei dischi, ricezione e invio della
    rete (le due serie dei grafici), la velocità del collegamento, memoria disponibile e impegnata
    su limite; i processi e i thread dalla lettura dei processi;
  - solo dopo la prima apertura di Prestazioni (`perfWant` scrive `g_sysPerf`; poi sempre, anche
    fuori dalla parte, così tornando i grafici sono pieni): il valore di ogni processore
    (`SysTotals::cpuEach`) e, dopo dischi e rete (`sysRead` attorno a `sysReadBase`), così un giro
    lungo non gonfia I/O e rete, la GPU da PDH (`sysGpuRead`, `\GPU Engine(*)\Utilization
    Percentage` e `\GPU Adapter Memory(*)\Dedicated Usage`);
  - la GPU: l'uso di una scheda è il suo motore più occupato (la somma delle istanze per `eng_N`);
    il nome e la memoria dedicata totale vengono da DXGI per LUID (`sysGpuNames`), e una scheda
    senza nome e senza memoria dedicata non ha il grafico. `pdh.dll` si carica, con l'apertura
    della query (`sysGpuOpen`), nel giro dopo il primo con le differenze: non ritarda la prima
    stima della CPU. Una scheda che PDH dà prima di DXGI si chiede di nuovo ogni `GPU_AGAIN` giri, al
    più `GPU_AGAIN_MAX` volte, da capo per ogni scheda nuova;
  - i costi della GPU vanno in `SysCost` (F12, `perfCost`; nel registro oltre `LOG_GPU` e
    `LOG_GPU_OPEN`). Se i contatori non si aprono il registro scrive "GPU: contatori non aperti"
    con il codice (`sysGpuFail`); la build di prova lo fa a richiesta con `ZF_PDH_GUASTO`;
  - `DISK_PERFORMANCE` e `MIB_IF_ROW2` sono definite in `totali.cpp` (base.h è l'unico che include
    file di sistema, tranne `restartmanager.h` in `aperti.cpp`), con `static_assert` sulle posizioni misurate con l'SDK;
  - il risultato (`ProcSnap`) va alla finestra con `workPost` e una generazione di `workGen`.
- **La presa** (`onProcs`, thread dell'interfaccia): scarta una generazione superata, aggiunge le
  righe nuove (indice stabile, `byKey` dalla chiave all'indice; `Proc::appKey`, il percorso senza
  badare alle maiuscole, `A.appKeys`, è la chiave del gruppo App; la descrizione di un exe già letto
  viene da `descByPath`), aggiorna i valori e quelli delle tabelle in più (solo se il giro le ha
  lette), segna `gone` chi non c'è più (con gli ultimi valori). Le icone le chiede il disegno, per
  percorso.
- **Un valore che invecchia** (DESIGN §3): un totale che il giro non ha resta quello di prima, e
  ogni misura ha la sua età (`A.seenAt[AGE_*]`).
  - `agesExpire` svuota chi ha più di `READ_HOLD` ms, con l'orologio della finestra; per l'elenco
    mette `listOld` (righe in `C_FAINT`, «Elenco non aggiornato» al posto del conteggio).
    Il suggerimento del filtro riceve il conteggio che si vede in fondo (`footCount`, in `drawFoot`), 0
    se non si vede.
  - Se il thread si pianta ci pensa `TIMER_STALE`, riarmato a ogni lettura: `procsLate` da lì fa un
    giro al secondo.
  - Una lettura non riuscita (`readMissed`) è un vuoto nei grafici.
- **Ordine fermo** (`frozen`): con il mouse sulla tabella, un bordo o la barra trascinati, per
  `FREEZE_KEYS` (3 s) dopo un tasto di movimento, e nel giro senza CPU dopo una sospensione se si
  ordina o si filtra per lei (`blindNow`), l'ordine non si rifà (`stale`, `procsFrozen`). Quando si
  libera (il mouse esce, `TIMER_UNFREEZE`) o con un clic sull'intestazione, `tableRebuild` toglie le
  righe finite (`procsCompact`, che rimappa selezione, ancora e `byKey`), ordina con `tableSort` e
  rifà la vista con `tableFilterInto` e `groupsBuild`.
  - cursore e selezione seguono la riga, non la posizione; finché l'utente non ha mosso il cursore,
    scritto nel filtro, dato "Chiudi", o tolto, accorciato o cambiato un filtro (`cursorMoved`), resta
    sulla prima riga;
  - la riga scelta (DESIGN §5) è `pick`, indice di riga rimappato da `partCompact`: la mettono
    `cursorTo`, `rowClick`, il tasto destro e `filterChanged` quando il filtro l'ha scritto l'utente
    (`wrote`). Con `cursorMoved` sta in `PartPick`, una per parte;
  - finito un gesto, chiuso un menu o cambiata parte il mouse si rimette in pari senza muoversi
    (`mouseAtCursor`): conta solo se sotto c'è la finestra di [z]t (`WindowFromPoint`). Sotto
    un'altra finestra non è sulla tabella: preso per buono terrebbe l'ordine fermo senza un
    `WM_MOUSELEAVE` che lo liberi, e le righe finite resterebbero in grigio. Per lo stesso motivo
    il rilascio che chiude un gesto non conta il punto del messaggio (`WM_LBUTTONUP`).
  - **chi entra** (`procsFrozen`): un processo nuovo (`Proc::late`) entra quando passa il filtro, in
    fondo o nel suo gruppo; con un filtro per CPU o il gruppo Utente aspetta di avere quel dato. Il
    filtro non si rivaluta per chi c'è già: cambiano i numeri (`groupSumsUpdate`);
  - **niente si sposta:** `viewPin` ricorda la riga o l'intestazione sotto il mouse (o il cursore, o
    la prima riga a vista), `procsEnter` rifà i gruppi e `viewPinHold` scorre per rimetterla
    dov'era. Se la lista è troppo corta per scorrere entrano solo i nuovi che stanno sotto, al
    secondo tentativo; gli altri aspettano il riordino;
  - **chi esce** (`procsTrimGone`): oltre `GONE_MAX` righe finite se ne vanno quelle fuori vista e
    non scelte. I conteggi (fondo, gruppi, selezionati, menu del filtro) sono dei vivi;
  - tornando a Processi, o al ripristino, nel giro senza CPU l'ordine si rifà alla lettura dopo
    (`A.blindSort`);
  - un cambio di gruppo, di filtro o di colonne, e l'arrivo dei dati che il gruppo, l'ordine o il
    filtro per Tipo aspettavano, rifanno la vista subito (`tableRebuild(true)`);
  - il clic su un gruppo (`groupToggle`) rifà i gruppi sulla vista di adesso (`viewRebuild(…, false)`:
    il filtro non si rivaluta, così una fascia di CPU non fa entrare o uscire righe) e, come in
    [z]f, il cursore di un gruppo chiuso passa alla prima voce dei gruppi dopo, senza selezionarla.
- **La tabella** è quella del motore: `App` eredita `TableState`, `TableLayout`, `TableLines`,
  `TableFilterBar` e `TableWin`; la sorgente delle righe è `ProcRows` (`colonne.cpp`: confronto per
  colonna, poi nome, poi PID, con i testi vuoti in fondo in tutti e due i versi; testo del filtro:
  nome o PID; fascia, valore e nome di un gruppo o di un filtro). Del motore sono anche la barra di
  scorrimento, i menu delle colonne e del filtro (`tableMenuCols`, `tableMenuFilter`), la geometria
  dei gruppi (`tableGroupsPlace`, `tableGroupHeadAt`, `tableGroupHeadsDraw`) e i tooltip del
  titolo, dell'imbuto e del campo del filtro (`tableTipHeadAt`, `tableTipSort`,
  `tableTipColFilter`, `tableTipFilter` in `appTipBuild`).
  - **il campo del filtro come casella** è del motore (`tableFilter*`); [z]t la collega in `input.cpp`: in
    `appWndProc` i suoi tasti vengono prima delle scorciatoie e del Canc che chiude (`tableFilterKey`, poi
    `tableFilterChar`, `WM_APP_CLIPTEXT` e `WM_APP_CLIPSET`), il clic sul campo dopo i bordi e il
    trascinamento chiuso da `gestureEnd`. La prova a messaggi è `prove/zt-filtro-casella-prova.py`;
  - **la casella perde la tastiera** al clic fuori dal campo (`appInput`, con `filterFieldAt`: F12 e il bordo
    della barra laterale vincono), in `partShow` prima di `partSwap` e con un file trascinato
    (`WM_DROPFILES`);
  - **il cursore del campo** non si disegna col menu del motore (lo sa da sé) né col menu di sistema di
    Windows: `appKeysElsewhere` legge `A.sysMenu`. In quel menu il nostro ciclo non gira: il frame senza
    cursore si disegna in `WM_ENTERMENULOOP`. È un'attesa voluta sul thread dell'interfaccia, come quella del
    `render()` di `WM_SIZE`: il vsync, al massimo `VSYNC_WAIT`, una volta a menu;
  - **il filtro non cambia sotto un menu aperto**, le cui voci agiscono sulle righe scelte: un incolla che
    arriva tardi si scarta, il testo di un taglio non riuscito torna e il menu si chiude;
  - le colonne sono `kColDefs` (17 con Nome, nell'ordine di `kColOrder`); i valori di cella sono in
    `procText`, i testi interi in `procString`;
  - **numeri interi o nascosti** (DESIGN §4): `hideUnfit` è acceso nelle tre tabelle e `colsSize`
    (`colonne.cpp`, da `layout`) dà a ogni colonna di numeri il minimo `TableLayout::colMin`: `colNeed`,
    misurato sulla sua forma più lunga (`procColForm`). Una forma nuova di `procText` o di
    `groupSumText` più lunga si scrive lì.
    - `filterChanged` rifà la disposizione, perché una colonna con un filtro cede per ultima.
    - `ProcEdges::set` dà `colNeed` come minimo al doppio clic (`fit`; se basta la larghezza
      predefinita rimette lei, che segue il carattere), e lascia tornare il bordo
      trascinato alla larghezza di partenza quando, stringendo, ricompare un'altra colonna.
    - Misurato con 16 colonne (gennaio 2027): circa 1,2 µs a disposizione, di cui 1 per `colsSize`.
      La prova a messaggi è `prove/zt-colonne-prova.py` (circa 2 minuti; `--caso`, `--scala`);
  - **Tipo** è una colonna (`COL_TYPE`, chiave `tipo`, larghezza `TYPE_W`) e anche un gruppo: il
    valore è `procTypeKey` (`procType`, o `TY_UNREAD` finché finestre e servizi non sono letti), la
    cella dice le parole di `kTypeNames` (vuota se non letto), il filtro passa da `bucket` e
    l'ordine da `less`. Il thread legge finestre e servizi solo se il tipo si vede (`typeWanted`:
    colonna mostrata o gruppo Tipo; `procsWantUpdate`); `typeSeen` dice che sono arrivati,
    `colsChanged` lo azzera quando non si vede più. Finché non è letto l'imbuto di Tipo non si apre
    (`menuOpenFilter`);
  - `impostazioni.txt`: `ordine`, `ordine_decrescente`, `dettaglio`, `dettaglio_larghezza`,
    `colonne=` (le chiavi delle colonne mostrate dopo Nome), `gruppo=` (nessuno, app, utente,
    tipo), `file_aperti` (la sezione del dettaglio), `per_processore` (Prestazioni); le larghezze
    `colonna_<chiave>` le scrive il motore (`tableColsSettingsText`), e così
    `barra_laterale` e `barra_laterale_larghezza` (la barra laterale). `dettaglio_larghezza` passa da
    `edgeText` e `edgeRead`, come le altre larghezze: riapre con gli stessi pixel.
- **I gruppi** (`colonne.cpp`): App, Utente e Tipo. App è la colonna Nome con la chiave `appKey`
  (il percorso, o il nome se non c'è) e il nome del file come testo; Utente è la colonna Utente
  ("Non letto" per chi non si legge); Tipo è la colonna Tipo (`kGroupCols`): il valore è
  `procTypeKey` (finestre, servizi, il resto). I gruppi chiusi
  (`groupClosed`) si ricordano per valore, non per indice.
  - `groupsBuild` raggruppa la vista già filtrata (`tableGroupsBuild`) tenendone una copia prima dei
    gruppi chiusi (`groupRows`), da cui `groupSumsUpdate` somma CPU, Memoria, I/O, Commit, Thread,
    Handle e Connessioni di ogni gruppo: i totali includono anche le righe di un gruppo chiuso;
  - il menu "Raggruppa per…" è nostro (`menuGroups`): `tableMenuGroups` elenca le colonne per
    titolo, e App è la colonna Nome, che non sta nel suo elenco.
- **Il disegno** (`render.cpp`) è virtualizzato: solo le righe in vista, i numeri a destra, uno
  zero come cella vuota (`procText`), i testi a sinistra con "…", le righe finite in `C_FAINT`, il
  cursore solo con la finestra attiva. Le intestazioni dei gruppi sono del motore
  (`tableGroupHeadsDraw`, con il nome accorciato da `groupLabel`); i totali li disegna
  `drawGroupTotals`, nelle colonne dei numeri. Misurato: `groupLabel`, che rimisura il nome un carattere
  alla volta, costa per chiamata 0,01 ms a 100 caratteri, 0,08 a 260, 0,45 a 600.
- **Le letture lente** (`dettaglio.cpp`, `extraRun`): Descrizione (versione dell'exe, `detVersion`),
  Utente (il token) e Riga di comando (una domanda a Windows sul processo aperto) non vengono dalla lettura al secondo
  e si fanno una volta per processo su un thread di lavoro, solo se una colonna, il gruppo Utente o un
  filtro per Utente le vogliono (`extraWant`, `Proc::have`, `exReady` per sapere che ci sono tutte).
  È un thread nostro e non quello delle icone, che è una coda del motore per le icone della shell.
  - un lavoro per volta (`exBusy`), con i processi che si vedono prima, a lotti di `EXTRA_CHUNK` che
    arrivano con `WM_APP_EXTRA`: le celle si riempiono dall'alto; la descrizione si ricorda per exe
    (`descByPath`, svuotata oltre `DESC_CACHE`);
  - `onExtra` mette i valori per chiave e, a lavoro finito, rifà la vista se l'ordine, il gruppo o il
    filtro li usano; `extraTick` (a ogni presa e a ogni cambio di colonne) chiede quello che manca;
  - un processo che non si apre (protetto) resta con la cella vuota e non si riprova.
- **Le azioni** (`azioni.cpp`) girano sul thread dell'interfaccia: sono chiamate che tornano
  subito (`OpenProcess` con il solo accesso che serve, `TerminateProcess`, `SetPriorityClass`,
  `SetProcessAffinityMask`, `SetProcessInformation` per la modalità efficienza, `PostMessage`
  WM_CLOSE alle finestre di primo livello trovate con `EnumWindows`) e `actEach` ne misura il tempo
  (oltre `LOG_ACT`, 4 ms, va nel registro; F12 ha la riga "azione"). Le righe di un'azione, in ogni
  parte, le decide un posto solo, `partSelRows` (`servizi.cpp`: indici ricalcolati a ogni azione, mai
  tenuti tra due frame); senza righe `partNoRows` dice perché, e `partRef`/`actLiveRef` dicono quale
  guida. L'esito si conta per motivo (`ActRes`) e `actReport` dà un solo avviso. Un processo finito
  di cui qualcuno tiene un handle si apre ancora: `actOpenId` guarda `GetExitCodeProcess` e lo dà per
  "non c'è più". Ciò che può bloccarsi va su un thread (sotto).
  - **Sospendi e Riprendi** (`NtSuspendProcess`/`NtResumeProcess` da ntdll con `GetProcAddress`)
    aspettano i thread di ogni processo: vanno su un thread (`suspendRun`, con una copia di PID, ora
    di avvio, chiave e nome: mai `A.procs` da lì) e `onSuspendDone` mette lo stato e l'avviso. Dopo
    Riprendi il thread rilegge chi è ancora sospeso (`procsSuspendedNow`: sospeso più volte, Windows
    ne toglie una).
  - **Un solo lavoro per volta** (`g_susBusy`): `Proc::suspended` cambia a lavoro finito, e due
    Sospendi di fila sospenderebbero due volte. Dopo l'esito la lettura non lo cambia per
    `SUSPEND_HOLD` (`Proc::susHold`): una già partita è di prima. [z]t non sospende se stesso.
    Misura: F12 "sospendi (thread)", registro oltre `LOG_SUSPEND` (50 ms).
  - **Chiudi in due tempi:** `Proc::act` è `ACT_NONE`, `ACT_CLOSING` (WM_CLOSE mandato, il
    `TIMER_CLOSE` aspetta `CLOSE_WAIT`), `ACT_CONFIRM` ("Terminare?") o `ACT_ENDED` (riga del gesto già
    finita: per `actHover` vale come una che chiede). Alla scadenza, o al secondo Canc, `actConfirmArm`
    guarda con `actAlive` (`GetExitCodeProcess`, misurato come le altre azioni) chi c'è ancora; se nessuna
    riga del gesto ha finestre si passa subito alla conferma. `ACT_CLOSING` e `ACT_CONFIRM` non stanno mai
    insieme: con la domanda già su alcune righe, il mouse sulle altre la annullerebbe. La richiesta di
    chiudersi (`closeEnum`) salta le finestre disattivate e i dialoghi di una finestra visibile.
  - **Il gesto e i PID:** `actCloseCmd` tiene un handle per riga (`g_gest`) finché il gesto dura o è
    annullato (`actGestEnd`): finché c'è, Windows non dà quel PID a un altro processo. Con l'albero
    `actGestChildren` aggiunge chi è nato intanto a ogni lettura (`actConfirmCheck`), a fine attesa e a
    "Terminare?".
  - **L'avviso della domanda:** `actAsk` arma la conferma; `actNote` tiene l'avviso con il conto finché la
    domanda c'è, e lo toglie con lei (un altro avviso ci sta sopra il suo tempo, poi il conto torna).
  - **Il cursore e la domanda:** `actCursorCheck` (da `actAsk`, in fondo a `procsViewRebuild` e al
    ripristino, `appResized`) guarda che la riga del cursore sia del gesto, o quella da cui è partito
    (`A.actCursor`); se no porta il cursore alla prima riga che chiede, o annulla con un avviso se la
    vista non ne ha: finché l'avviso si vede (`A.actHold`) un altro Canc non agisce, perché era per la
    domanda annullata. Senza, finito il padre il cursore passerebbe a un processo qualsiasi e Canc
    terminerebbe i figli.
  - **L'albero e i processi critici:** l'albero è "stesso padre, avviato dopo" (`procIsChild`: i PID si
    riusano, la sola `ppid` non basta). I processi critici (`actCritical`) si rifiutano due volte, qui e in Sospendi: prima di cominciare
    (`actCriticalRefuse`) e sull'handle su cui si agisce (`actTerminate`, `suspendRun`).
  - **Decide Windows:** `actCriticalRefuse` apre ogni riga con il diritto del gesto e raccoglie quelle rifiutate
    (`actDeniedNotice`: «Accesso negato a …»). Il controllo è lì, chiamato in tre punti: `actCloseCmd`,
    `actSuspend` e `actConfirmArm` (dopo l'attesa, per chi aveva una finestra).
  - **Chi non si può terminare** riceve `WM_CLOSE` per primo: se nessuna sua finestra la riceve, il gesto si
    ferma prima di chiedere alle altre righe. Le altre si chiedono solo dopo.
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
  - **Il mouse fermo:** `WM_MOUSEMOVE` conta solo se il punto è cambiato, perché Windows ne manda uno
    anche a mouse fermo, quando una finestra si chiude. Se prima il mouse era coperto da un'altra
    finestra vale come primo movimento, e annulla.
  - **Sospeso:** si legge dalla stessa lettura: tutti i thread in attesa con motivo "Suspended"
    (`NtThread`, 80 byte dopo `SYSTEM_PROCESS_INFORMATION`); la priorità di base (`kPrioBase`: 4, 6,
    8, 10, 13, e i valori in mezzo con `prioLevel`) dice il livello mostrato.
  - **Apri percorso** su un thread (`ZF_WORK`, risultato con `WM_APP_ACTDONE`): legge
    `Directory\shell` in HKCU e, se il predefinito è [z]f, lancia `z-f.exe /select,…`, altrimenti
    `SHOpenFolderAndSelectItems`.
  - **Apri percorso con i diritti:** `explorer.exe` di Windows (`/select,…`), che passa la cartella
    alla shell già aperta, senza diritti; se il file non c'è più, l'errore. La chiave in HKCU la può
    riscrivere un programma senza diritti, e nemmeno `SHOpenFolderAndSelectItems` va bene: in un
    processo con i diritti avvia il verbo scritto lì, con i diritti. Se la shell è di un altro account
    (`userWho`) `explorer.exe` non la raggiunge, e lo avvia lei (`shellDesktopOpen` con gli argomenti).
  - **Privilegio di debug:** con i diritti `elevatedStart` (`main.cpp`, prima del passaggio) accende
    `SeDebugPrivilege` (nel token c'è spento), dopo aver letto l'elevazione; se non si accende va nel
    registro. I programmi avviati da [z]t lo
    ereditano acceso: hanno già i diritti e potrebbero accenderlo da sé. *Misurato*
    (`LookupPrivilegeValue`, primo uso in un processo nuovo, 15 volte): 0,6 ms, solo con i diritti.
    *Misurato con i diritti* (`z-t-dev`): la ricerca di chi tiene aperta una DLL di sistema 160 ms, una cartella
    di sistema 39 ms; restano chiusi 14 processi su 302 con file aperti, tra cui `System`.
  - **Diritti**, sullo stesso thread e messaggio: `ShellExecuteEx` con `runas`, che si ferma sulla
    richiesta di Windows, e poi aspetta il processo nuovo. È la nuova istanza a chiudere la vecchia:
    `takeOver` (`main.cpp`, `--dopo=<pid>`) le manda `WM_CLOSE`, aspetta il suo processo al più
    `ELEVATE_WAIT` e parte con `--filtro=`.
    - **La vecchia non si chiude da sola:** se la nuova finisce senza averla chiusa
      (`ERROR_PROCESS_ABORTED`) resta aperta e lo dice (`onActDone`). `WM_CLOSE` azzera `g_elevating`:
      da lì la fine dell'altra non vale più «non è partita».
    - **Di un altro account** il processo vecchio si apre col privilegio di debug; senza, `takeOver`
      guarda se Windows nega ancora l'accesso. Scaduta l'attesa la nuova parte lo stesso, a meno
      che ce ne sia già un'altra oltre alla vecchia (`otherInstance`); se il mutex della vecchia è negato
      lo riprende a una lettura dopo, quando la vecchia è finita.
    - La prova a messaggi è `prove/zt-passaggio-prova.py` (circa un minuto; `--caso`).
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
  - Una richiesta per volta (`detFly`; la prossima in `detQueued`: quella del pannello vale più di quella
    di un tooltip), dopo `DETAIL_DELAY` (80 ms) dall'ultimo spostamento del cursore, con una cache per
    chiave (64 voci) rinnovata dopo `DETAIL_REFRESH` (5 s).
  - Una lettura che tarda più di `DETAIL_LATE` non ferma quella in coda (`TIMER_DETLATE`), fino a
    `DETAIL_FLY` insieme. Una partita senza i file aperti si rifà se intanto si apre la sezione. Di un
    processo finito (`DetailRes::over`) `onDetail` tiene comando e utente già in cache.
  - I grafici di CPU e Memoria sono i 60 campioni (`HIST_N`) che `procHistPut` scrive in
    `cpuH`/`memH` a ogni giro, anche i vuoti (`CPU_GAP`, `MEM_GAP`); `detHistFill` salta quelli in
    testa.
  - Percorso e riga di comando si spezzano in righe con `textLineEnd` del motore (dopo uno spazio o
    un `\`, fino a `DETAIL_WRAP_MAX` caratteri): `detWrap` a ogni frame, senza memo. Misurato:
    "dettaglio (disegno)" in F12 0,02 ms (peggiore 0,03) con percorso e comando su due righe; 0,11 ms
    con un comando di 30.000 caratteri e i file aperti, compresi i testi troncati tenuti per il tooltip
    (`detCuts`, al più `TIP_FULL_MAX` + 1 caratteri l'uno).
  - L'intestazione ha l'icona grande dell'exe (`iconBigForKey` con la chiave di `drawProcIcon`, il
    percorso; `.exe` se manca; `drawIconBig`), che arriva dal thread delle icone del motore: nessun
    lavoro nostro per frame oltre la ricerca in cache; misurata nello stesso "dettaglio (disegno)".
  - Il tooltip di una riga (`TIP_PROC`, a pannello chiuso) prende descrizione, comando e utente dalla
    stessa cache: se mancano `appTipWait` li chiede e il tooltip aspetta al più `TIP_INFO_WAIT`;
    `onDetail` lo mostra appena arrivano. Il percorso e i collegamenti del pannello, e il suo bordo,
    hanno il loro tooltip (`TIP_DET_PATH`, `TIP_DET_LINK`, `TIP_DET_EDGE`).
  - I testi che non ci stanno (una riga con `drawText` troncata, o `detWrap` che segna `cut`) vanno in
    `A.detCuts` a ogni frame; il tooltip `TIP_DET_CUT` (o quello del collegamento) li dice interi, e si
    chiude se sotto il mouse fermo il testo cambia (`tipCut`). `detCutText` si ferma a `TIP_FULL_MAX` e
    alle righe che stanno nella finestra.
  - Il bordo usa il gesto dei bordi del motore (`EDGE_DETAIL` in `ProcEdges`), con gli stessi limiti di
    `detailPlace`; il doppio clic è `detailEdgeReset`.
  - «caricamento…» (`drawFoot`) compare dove andrà il conteggio quando la prima lettura di una parte non è
    arrivata dopo `LOADING_AFTER` (`TIMER_LOADING` chiede il frame); con `ZF_LENTO=<ms>` la build di prova
    rallenta le prime letture di Servizi e App di avvio.
- **I file aperti** (`aperti.cpp`, DESIGN §6):
  - **Di un processo:** con la sezione aperta (`filesOn`) `detailRun` chiama anche `openFilesOf`:
    l'elenco di tutti gli handle (`SystemExtendedHandleInformation`, buffer da `OPEN_HANDLES_BUF`, al
    più `OPEN_HANDLES_MAX`), il numero del tipo File da un handle nostro aperto nel frattempo (cambia
    tra le versioni di Windows), poi una copia di ogni handle File del processo (`PROCESS_DUP_HANDLE`,
    con `actOpenId`) e il suo percorso solo se `GetFileType` dice disco (su una pipe la domanda del
    nome può bloccarsi). Il dettaglio in cache senza i file (`filesRead`) non basta a sezione aperta:
    `detailRequest` lo rilegge.
  - **I nomi con un'attesa massima** (`nomi.cpp`): `GetFinalPathNameByHandle` prende il lock
    dell'oggetto file, e su un file sincrono con una lettura che non finisce (una cartella con
    `ReadDirectoryChangesW` sincrono) non torna; `GetFileType` invece risponde. Lo chiede un thread di
    servizio (`workStart`), per tutti gli handle in fila, e chi chiama (dettaglio o ricerca) lo
    sorveglia: fermo sullo stesso handle per `OPEN_NAME_WAIT`, lo abbandona e ne fa partire un altro dal
    successivo. La risposta torna al thread di lavoro con un evento, non con `workPost`: alla finestra
    non va niente.
  - **Una lettura di nomi alla volta** (`NameTurn`, preso prima di leggere l'elenco degli handle), o due
    abbandonerebbero lo stesso handle. Ogni nome ha tre esiti (`nameAsk`): letto, non è un file, non si
    sa; il terzo è `skipped`, e la ricerca non può dire «nessuno». Un file eliminato e ancora aperto un
    nome ce l'ha (provato su NTFS).
  - **Limiti.** Il processo che ha l'handle fermo non si trova con quello. Se chiude il suo handle a
    lettura in corso, la copia di [z]t è l'ultima e il kernel fa aspettare anche l'uscita di [z]t
    finché la lettura finisce (`docs/z-f/da-sistemare.md`). Con una ricerca lunga in corso, il
    dettaglio a sezione aperta aspetta che finisca.
  - **L'abbandonato** resta nell'elenco dei fermi, al più `OPEN_STUCK_MAX` (poi nessun nome si chiede
    finché uno non torna), e il suo handle non si richiede. Torna quando la lettura finisce (il
    processo che legge si chiude) e chiude lui la sua copia; alla chiusura di [z]t lo ferma
    `ExitProcess`, senza attese.
  - *Misurato* (31/12/2026, MSVC, 3.039 handle di file, 1.890 percorsi, 15 giri a turni): la lettura
    di tutti i nomi 42,8 ms di mediana sul thread che chiama, 43,1 ms con il thread di servizio. Con
    un handle fermo si aspetta tra una e due volte `OPEN_NAME_WAIT`, una volta sola.
  - **Chi tiene aperto un percorso:** il filtro che comincia come un percorso (`holdIsPath`) passa a
    `holdCheck` (il percorso da cercare lo ricava `holdPathOf`), che dopo `HOLD_DELAY` (subito per un file
    trascinato, `WM_DROPFILES`) fa partire `holdRun` con una generazione (`workGen`). Con le animazioni,
    `holdRun` aspetta fino a `SPIN_PERIOD` dalla partenza prima di consegnare, così l'anello fa almeno un
    giro.
  - **C'è o non c'è** (`holdFind`): con l'unità assente, una giunzione rotta o una cartella che manca
    Windows dà lo stesso errore (3), quindi si risale ai genitori: arrivati a uno che c'è, manca; se no
    `HOLD_FAR`. Poi il percorso come lo dà Windows, in forma DOS e NT (unità mappata, `subst`, giunzione,
    nome corto); se non si apre, quello del genitore più vicino che si apre e il resto.
  - **Sul thread:** un file con il Restart Manager (`rstrtmgr.dll` caricata lì al primo uso; dà PID e
    ora di avvio, cioè la chiave). Se risponde con un errore (una cartella: 5; una DLL di sistema: 6;
    oltre 260 caratteri: 29), e sempre in rete, `holdModules` (l'exe di ogni processo, `ntExePath`, senza
    aprirlo; i moduli con `K32GetMappedFileNameW`, che dà il file e non il nome con cui è stato caricato)
    e `holdHandles`. Le chiavi hanno l'ora di avvio: un PID riusato durante la ricerca non entra.
  - **Una ricerca superata smette:** `holdStopRun` alza `NameStopFlag`, che il thread guarda tra una fase
    e l'altra, per processo e per handle; il Restart Manager non si può fermare.
  - **La lista vuota:** `holdEmptyText`, dalle riserve `HD_*` (`holdNobodyText`).
  - **La ricerca che riparte** (`holdTick`): dopo ogni lettura dei processi e tornando alla tabella, se i
    trovati sono tutti finiti. Conta solo una lettura cominciata dopo la fine della ricerca (`readAt`,
    `holdAt`): una di prima può non avere ancora un processo appena nato. `holdAgain` la ferma dopo una volta.
    Aspetta un menu, un trascinamento e una chiusura in corso: `filterChanged` annulla il gesto.
  - **Il filtro:** `onHold` mette le chiavi in `holdKeys` (un processo non ancora nella
    lettura entra alla prossima) e `ProcRows::textHas`, finché il filtro è un percorso, mostra solo quelle.
    Il resto (Canc, conferma sul posto, filtri delle colonne) è quello della tabella.
  - **Il trascinamento:** la finestra nasce con `WS_EX_ACCEPTFILES` (`DragAcceptFiles` caricherebbe
    shell32 all'avvio); `DragQueryFileW` la carica al primo file trascinato, sul thread
    dell'interfaccia (l'HDROP è del messaggio), misurata dal registro dei messaggi lenti. Con i
    diritti, `ChangeWindowMessageFilterEx` lascia passare solo `WM_DROPFILES` e `0x0049`. Un gesto in
    corso (`appBusy`) o il menu aperto scartano il file. Il file che entra nel filtro toglie la tastiera
    alla casella (`tableFilterBlur`) e porta davanti la finestra; uno scartato o col percorso troppo
    lungo no.
  - **Il primo piano dopo il trascinamento:** Windows lascia davanti la finestra da cui si è
    trascinato, quindi `SetForegroundWindow`. Windows può negarlo: il registro dice "file trascinato:
    primo piano negato". In z-t-dev con `ZF_DIETRO` (le prove a messaggi) non si chiede.
  - **Il filtro arrivato con i diritti** (`--filtro`) che è un percorso si cerca alla prima lettura.

*Misurato* (10/12/2026, build di prova MSVC con il pannello aperto, `z-t-dev.exe --prova-avvio` e
prove a schermo con i processi di `prove\processo-prova.cpp`, 315–318 processi):

- contenuto a schermo 37–51 ms dall'avvio, prima lettura consegnata a 32–40 ms (il primo avvio dopo
  la compilazione, a freddo, 89 e 81 ms);
- «prova avvio: primo frame» (18/12/2026, `probeFirstFrameLog` del motore, scritto dal blocco di `--prova-avvio` nel
  `main`): il tempo dall'inizio del `main` (`UI.stMain`) al primo frame disegnato, cioè «contenuto» senza il
  caricamento del processo prima del `main`; 3 avvii: 29,5–42,7 ms contro «contenuto» 36,6–54,9 ms;
- un giro sul thread 4,0–4,7 ms, di cui `NtQuerySystemInformation` quasi tutto: la parte di [z]t
  (differenze, percorsi delle righe nuove) è sotto 0,1 ms. La chiamata costa 1,2 ms ripetuta
  subito, 4,3–4,5 ms una volta al secondo o ogni 250 ms (programma di prova a parte): è il costo
  "a freddo" di Windows, non del buffer;
- la presa sul thread dell'interfaccia 0,08 ms, il frame 0,06 ms di mediana (0,08 al 90%, 0,15–0,18
  al 99%);
- con i tempi dei processori a ogni giro (01/01/2027, `--prova-avvio`, 292–297 processi, 3 avvii):
  un giro 5,7–6,3 ms, di cui 5,0–5,7 `NtQuerySystemInformation`; con Prestazioni aperta 6,9–8,1 ms,
  di cui 5,3–5,8; la presa 0,10–0,11 ms, il frame 0,07–0,08 ms di mediana (0,10 al 90%);
- a ordine fermo, con 60 processi al secondo che nascono e finiscono, la presa più lunga è di 0,38
  ms senza gruppi e 0,8–1,1 ms con i gruppi App (0,63 ms con l'ordine libero): oltre i 0,5 ms di
  DESIGN §8, ma solo in quel caso e una volta al secondo;
- ridotta a icona, con la lettura che continua (12/12/2026, Prestazioni mai aperta): 107–117
  milioni di cicli in 5 s, contro 173–318 milioni con la finestra aperta (`QueryProcessCycleTime`);
- azioni e dettaglio (F12, "azione", "dettaglio (thread)", "dettaglio (disegno)"): un'azione sul
  thread dell'interfaccia 0,03 ms, una sospensione sul suo thread 0,03 ms (con processi di prova
  piccoli: con processi grandi e tanti thread costa di più, per questo sta su un thread), una
  lettura del dettaglio 1,2 ms sul thread, il disegno del pannello 0,02 ms (0,04 al peggio). Nel
  registro nessuna riga di "azione sui processi lenta" (4 ms) né di "dettaglio lento" (300 ms).
  Il solo messaggio lento (25–32 ms) è la prima presa con le icone.

*Misurato con le colonne e i gruppi* (11/12/2026, build di prova MSVC, pannello di dettaglio chiuso,
284–289 processi, prove a schermo con `prove\zt-prova.py`; soglie del registro a zero per la durata
della misura):

- colonne scelte: 13 (Descrizione, Utente, PID, CPU, Memoria, Commit, I/O, Thread, Handle,
  Connessioni, Priorità, Avviato, Servizi) e gruppo Utente, F12 dopo qualche secondo: lettura
  sul thread 4,69 ms (peggiore 4,89), di cui Windows 3,73; **tabelle in più (servizi e connessioni)
  0,88 ms** (peggiore 0,95); presa sull'interfaccia 0,11 ms (0,15); colonne lente 0,16 ms sul
  thread e 0,04 sull'interfaccia; frame: preparazione 0,24 ms (peggiore 0,37), fine disegno 0,49
  (0,59); il menu del filtro si compone in 0,02 ms;
- tutte e 16 le colonne dopo Nome, con Tipo, e il gruppo Tipo (la colonna usa le tabelle in più del
  gruppo, non ne legge altre), 272–275 processi, F12 alla decima e alla trentanovesima lettura:
  lettura sul thread 5,14 ms (peggiore 5,30) e 4,66 ms (5,57), di cui Windows 3,61 e 3,45; **tabelle
  in più 1,43 ms** (1,49) **e 1,10 ms** (1,49); presa 0,12 e 0,10 ms; colonne lente 0,30 e 0,16 ms;
  frame: preparazione 0,12 e 0,36 ms, fine disegno 0,20 e 0,81 ms;
- la prima lettura lenta: **46–48 ms** sul suo thread per 284 processi (descrizione di ogni exe,
  utente e riga di comando di ognuno, 13 o 15 colonne: la riga di comando non si nota); un giro
  dopo, con i processi nuovi, 0,3–0,4 ms. Non aspetta nessuno: l'interfaccia vede i primi lotti
  (40 processi) subito;
- il contenuto a schermo resta a 43–54 ms dall'avvio con tutte le colonne in `impostazioni.txt`.

*Misurato con i file aperti* (12/12/2026, build di prova MSVC, senza diritti, 292–296 processi, prove a
schermo con `prove\finestra-prova.py`, un file tenuto aperto da un PowerShell di prova; F12, "chi tiene
aperto (thread)" e "dettaglio (thread)"):

- chi tiene aperto (02/01/2027, 313–318 processi, mediana di 5 ricerche): un file 111 ms e `explorer.exe`
  93 ms (Restart Manager), una cartella 177 ms (gli exe e i moduli di tutti, e gli handle), `kernel32.dll`
  66 ms (Restart Manager con l'errore 6, poi lo stesso), `shell32.dll` 2,6 s (quasi tutto il Restart
  Manager), `C:\` 20 ms. L'interfaccia non aspetta: la lista ha l'anello finché il thread cerca e,
  con le animazioni, per almeno un giro (`SPIN_PERIOD`), quindi questi sono i tempi della ricerca e
  non quelli che si vedono;
- la cache del dettaglio (`DETAIL_CACHE`, 64 processi) con gli elenchi dei file aperti non pesa
  (31/12/2026, sola lettura degli handle di tutti i processi: 6674 handle di file, percorsi di 102
  caratteri in media): al più 170 KB per un processo (525 file), 430 KB per i 64 più pesanti tra quelli
  apribili senza diritti, circa 1,2 MB anche contando ogni handle di tutti (64 processi, 4772 handle).
  Per questo non c'è un tetto per voce;
- il dettaglio con la sezione dei file aperti 11–20 ms sul thread (14,9 ms con 9 file), contro 1,2 ms
  senza: l'elenco di tutti gli handle è la parte grande;
- il frame resta lo stesso: preparazione 0,15–0,24 ms, disegno del pannello 0,05–0,06 ms con l'elenco
  dei file.

Il registro `z-t-log.txt` scrive un giro sul thread oltre `LOG_READ` (8 ms), una presa oltre
`LOG_MERGE` (4 ms), le tabelle in più oltre `LOG_OPT` (6 ms) e un lavoro di letture lente oltre
`LOG_EXTRA` (3 s), una ricerca di chi tiene aperto un percorso oltre `LOG_HOLD` (600 ms); F12 mostra lettura, "di cui Windows", tabelle in più, totali, presa, ordine fermo o libero,
le colonne lente (thread e interfaccia) e il menu del filtro, e a ogni apertura e chiusura azzera i
peggiori (`statsToggle`, e `appStatsReset`).

## Le parti

- **Tre tabelle e una pagina, una alla volta:** `A.part` (`PART_PROCS`, `PART_SVC`, `PART_RUN`,
  `PART_PERF`) dice la parte che si vede; ognuna ha una `PartTable` in `A.parts` con le cinque
  strutture della tabella del motore (Prestazioni una vuota: le basi di `App` restano valide per
  il codice generico, e le tabelle vere sono le prime `PART_TABLES`).
- **Il cambio di parte:** `partShow` (un clic sulla voce della barra laterale, `sidePartAt`, o
  Ctrl+1…4, `CMD_PART` + parte in `kKeys`) scambia le basi di `App` con
  quelle salvate (`partSwap`), così il codice generico (frecce, selezione, scorrimento, filtro
  scritto, bordi, menu delle colonne e del filtro, barra di scorrimento) resta com'è: le colonne
  della parte sono `partCols()`, le righe `partRows(fn)` (una lambda generica che riceve
  `ProcRows`, `SvcRows` o `RunRows`). Lo stato di una parte che non si vede si legge con
  `partSt`/`partWin`.
- **Il codice dei processi** che legge `A.view` (azioni, dettaglio, tooltip della riga, letture
  lente) esce subito fuori da Processi (`procsShown()`). Fuori da Processi `onProcs` prende i dati
  (`A.procs`, totali, conteggio) ma non rifà la vista: toglie i processi finiti e rimappa la tabella
  salvata (`procsCompactHidden`: ore sui Servizi durante una compilazione farebbero crescere
  `A.procs` senza fine), allunga `selFlags` e segna `procsStale`; tornando a Processi la vista si
  rifà riordinata, come uscendo dalla tabella.
  Il pannello di dettaglio c'è solo in Processi (`detailPlace` dà la larghezza intera alle altre).
- **Ordine fermo** come nei processi (`frozen`): una voce nuova va in fondo, una sparita resta in
  `C_FAINT` fino al riordino; con i gruppi o il filtro per Stato la vista non si rifà finché
  l'ordine è fermo (`svcRebuild`, `runRebuild`). `partViewRebuild` (template in
  `servizi.cpp`) serve a tutte e due le parti, `partCompact` (template in `procs.cpp`, che rimappa anche
  la riga scelta) anche ai processi.
- **Impostazioni** per parte con un prefisso (`servizi_ordine`, `servizi_colonne`, `servizi_gruppo`,
  `avvio_…`) e chiavi di colonna proprie (`servizio_pid`…); le larghezze le scrive il motore.
  [z]t parte sempre su Processi; `--parte=servizi`, `--parte=avvio` e `--parte=prestazioni` (la
  richiesta dei diritti, `elevateRun`) riaprono sulla parte, con il filtro di quella parte.

### Prestazioni (`prestazioni.cpp`)

- **La storia:** un `GraphHist` del motore per grafico in `A.perf` (CPU, Memoria, I/O e Rete con
  due serie, uno per processore, uno per scheda video con il suo LUID), riempito nella presa
  (`perfPush`, da `onProcs`) solo con ciò che quel giro ha misurato. Una scheda nuova parte vuota, una
  sparita perde il suo.
- **I campioni** (`storia.cpp`, anche per il pannello di dettaglio) valgono un `READ_PERIOD` l'uno:
  - `histSlots` ne conta tanti quanti il tempo passato, almeno uno: il giro a `READ_SECOND` e quelli
    in più di `procsWantUpdate` ne danno uno, e i "s fa" prima di loro sono indietro di meno di un
    secondo;
  - dopo una lettura in ritardo il valore, che è una media, li riempie tutti (`histPut`, `covers`);
    il tempo che nessuno ha misurato è un vuoto (NAN);
  - `histDraw` interrompe lì la linea, con le funzioni del motore; `histHead` scrive il valore e il
    massimo, o solo "—" se non c'è niente di misurato.
- **La pagina** (`perfPlace`, a ogni frame e a ogni layout: schede e processori arrivano con le
  letture): `PerfBox` nelle coordinate della pagina non scorsa, la griglia dei processori sotto la
  riga della CPU con le righe che servono e poi le colonne che bastano; `perfDraw` disegna solo i
  grafici a vista, con `perfTop` (per I/O e Rete il massimo della somma delle due serie). Lo
  scorrimento (`scrollY` insegue `scrollTarget` con `TAU_SCROLL`, `perfFrameBegin`), il grafico e
  il campione sotto il mouse (`perfHoverAt`, `graphAgeAt`), il tooltip (`perfTip`, `graphTip`),
  "Per processore" (`perfEachToggle`, `perfMenu`, `per_processore`).
- **La barra di scorrimento** (`perfScrollBarAt`, `perfThumb`, `perfScrollBarDraw`, `perfScrollBarDown`/
  `Move`/`End`): il gesto di quella delle tabelle (`core/table-rows.cpp`) su una pagina in pixel, con
  `panelThumb` e le stesse misure (`UI.sbW`, `GAP_XS`, `C_SCROLL`, `THUMB_MIN`): quelle del motore
  dipendono da `TableState`/`TableLines`. Lo stato è in `A.perf` (`thumbDrag`, `thumbGrab`,
  `thumbFrom`); `appBusy` lo conta e `gestureEnd` lo chiude (Esc, Alt+Tab, rilascio). La griglia
  lascia `UI.sbW` a destra (`perfPlace`, `tableMinW`), con la barra o senza.
- **Il clic su un totale** (`sideTotalAt` in `barra.cpp`, `perfFocus`): `partShow(PART_PERF)`,
  `perfPlace`, lo scorrimento al grafico con il nome in cima; `flashWait` aspetta che arrivi, poi
  un `HoverFade` (`A.perf.flash`) spegne il fondo `C_HOVER` con `TAU_HOVER_OUT`. I totali hanno
  l'hover della barra laterale con gli indici dopo le parti (`sideHoverAt`, `PART_COUNT + TOT_*`).

### Servizi (`servizi.cpp`, `servizi-azioni.cpp`)

- **La lettura** è un lavoro periodico (`WorkEvery`, `svcRead`), che parte dopo il primo frame
  (`svcStart`): `EnumServicesStatusEx` (tutti i servizi Win32, con stato e PID) a ogni giro. Un giro
  al secondo con la parte che si vede, ogni `SVC_IDLE` (10 s) altrimenti, solo per il numero degli
  avviati nella barra laterale (`svcShown`).
- **La configurazione** (`svcConfig`: avvio, account, percorso, avvio ritardato e descrizione, già
  tradotta) si legge di tutti da capo a ogni apertura della parte e dopo un'azione (`g_svcCfg`),
  subito per un servizio nuovo, ricreato o con lo stato cambiato, e degli altri `SVC_CFG_TURN` per
  giro, a turno: Windows non avvisa quando cambia. Un errore di passaggio non svuota le celle
  (`SvcInfo::cfg`, `noDelay`, `noDesc`). Un servizio che la nega senza diritti (McmSvc) resta "Non
  letto" e con le celle vuote.
- **La presa** (`onSvcs`) mette i valori per nome; la selezione (della tabella che si vede o di
  quella salvata) segue sempre il numero dei servizi.
- **Le azioni** (Avvia, Ferma, Riavvia: `svcAct`, `svcActRun`, `onSvcDone`) su un thread con
  `workStart`. `SvcRun` porta avanti tutti i servizi insieme, un passo ogni `SVC_POLL`, e ognuno tiene
  lo stesso handle dall'inizio alla fine. Le fasi (`SP_*`): aspetta di potersi fermare, si ferma,
  aspetta di potersi avviare, si avvia, si guarda ancora `SVC_SETTLE` (chi parte male cade subito).
  Prima di ogni richiesta si legge lo stato: un passaggio già in corso si aspetta.
  - **Un servizio in eliminazione** dà, ad avviarlo, l'errore di un Disabilitato:
    `ERROR_SERVICE_DISABLED`, non `ERROR_SERVICE_MARKED_FOR_DELETE`. Lo distingue `svcDeleting`, sul
    thread e in sola lettura, da `DeleteFlag` nella sua chiave del registro; senza, l'avviso direbbe
    "è disabilitato".
  - **L'ordine tra gli scelti** viene da `EnumDependentServices` (`links`, `free`); gli altri non si
    aspettano, e uno lento ferma solo chi dipende da lui.
  - **I tempi massimi** contano dall'ultimo progresso (stato o checkpoint): `SVC_SLOW`, per Riavvia
    `SVC_GIVEUP`, e in tutto `SVC_MAX` per passaggio. Il tempo in cui una chiamata di Windows blocca
    il thread vi conta poco (`SvcRun::clock`).
  - **I messaggi** (`SvcDone::what`): ora si avvia, ha finito (la riga si libera con lo stato letto
    dal thread), ci mette molto, e la fine con l'esito di tutti (`SO_*`), da cui l'avviso
    (`svcReport`).
  - La riga dice subito "Avvio…"/"Arresto…" (`Svc::act`, `svcActHold` dentro `onSvcs`) finché la
    lettura non dà lo stato nuovo o passano `SVC_HOLD` dalla fine del thread. Senza diritti nessun
    tentativo, l'avviso dei diritti. Il menu (`menuSvcRows`, `azioni.cpp`) mostra solo le azioni che
    cambiano qualcosa sulle righe scelte.
- **La chiusura con un'azione in corso** (`A.svcJobs`): `WM_CLOSE` chiama `closeWaitStart`, lo
  stesso dello scambio dell'exe; la finestra si nasconde (`UI.closePending`) e `closeIfIdle` la
  distrugge a lavoro finito, o `TIMER_SVCCLOSE` dopo `SVC_CLOSE_WAIT`. Un esito non riuscito va in
  un avviso a comparsa (`svcCloseTell`), che `wWinMain` aspetta anche prima di riaprirsi per un
  aggiornamento, e nel registro; oltre il tempo ci sono anche gli esiti già arrivati (`A.svcFails`).
  Un altro `z-t.exe` vede `kClosingProp` sulla finestra e la fa tornare (`otherInstance`,
  `closeWaitUndo`); se Windows non lascia passare la richiesta (la finestra ha i diritti) si apre da
  solo.
- **Vai al processo** (menu e doppio clic sulla cella PID): `partShow(PART_PROCS)` e `procGoto` sul
  processo con quel PID, la stessa dei collegamenti del dettaglio, che dice perché una riga non si
  vede. Un PID che non c'è è finito, o non ancora letto se l'ha portato una lettura dei servizi più
  nuova di quella dei processi (`Svc::pidGen`). Il PID si disegna in `C_ACCENT` (`drawSvcRow`) e sul
  suo testo il cursore è la mano (`svcPidAt`, `A.svcPidHover`, controllato anche a ogni frame perché
  un servizio che si ferma lo perde); un servizio fermo non ne ha. **Copia** (`svcCopy`) come
  `actCopy`.

*Misurato* (12/12/2026, build di prova MSVC, senza diritti, 292 servizi, 130–131 avviati; F12 e
`--prova-avvio`):

- un giro sul thread 0,94 ms (peggiore 1,26); con la configurazione di tutti, all'apertura della
  parte e dopo un'azione, 88–92 ms (288 ms la prima volta a freddo);
- con `SVC_CFG_TURN` configurazioni a turno (01/01/2027, 292 servizi, F12) un giro sul thread è
  4,6–5,5 ms (peggiore 5,6), di cui 3,5–4,2 di configurazione (peggiore 4,3);
- la presa sull'interfaccia 0,07–0,09 ms (peggiore 0,18); con il gruppo Stato 0,11 ms, con il
  gruppo Processo 0,22 ms (peggiore 0,24): l'ordine dei gruppi confronta i nomi dei processi da
  una mappa PID → nome (`svcHosts`, `svcHostsUpdate`) invece di costruire le etichette a ogni
  confronto, che dava 0,56 ms; il frame con la tabella dei servizi: preparazione 0,12–0,13 ms
  (peggiore 0,29), fine disegno 0,23–0,31 ms (0,63);
- il cambio di parte (`partShow`, con la vista che si rifà) sotto 0,81 ms, il messaggio più lento
  di F12 durante i cambi;
- `--parte=servizi`: il primo frame a 46–62 ms dall'avvio, come Processi (41–62 ms nella stessa
  serie), ma senza righe; la tabella piena a **161–172 ms** (4 avvii), perché la prima lettura con
  la parte aperta legge anche la configurazione di tutti. Il registro lo dice con "prova avvio:
  parte piena".

### App di avvio (`run.cpp`, `pacchetti.cpp`, `utente.cpp`)

- **Quando si legge:** su un thread (`runRead`, `workStart`) dopo il primo frame (per il numero
  delle accese), a ogni apertura della parte (`runAsk` da `partShow`: le voci cambiano quando si
  installa qualcosa, e nessuno lo dice), dopo ogni scrittura e, aperte le impostazioni di avvio di
  Windows (`A.runSettings`), a ogni ritorno a [z]t (`WM_ACTIVATE`, con qualsiasi parte: la barra
  laterale conta le accese); una per volta (`runBusy`, `runAgain`).
- **Che cosa si legge:** le app in pacchetto (sotto) e cinque sorgenti (`kRunSrc`): `Run` di HKCU,
  `Run` e `WOW6432Node\…\Run` di HKLM, le due cartelle Esecuzione automatica
  (`SHGetKnownFolderPath`). Di ogni sorgente `StartupApproved` (`Run`, `Run32`, `StartupFolder`):
  spenta = bit 0 del primo byte (`02…` accesa, `03…`+FILETIME spenta, `06…` accesa su
  SecurityHealth); una voce senza valore è accesa, un valore senza voce si ignora.
- **Un valore di `Run` senza un comando** (vuoto, o solo virgolette) non è una voce (`runReadKey`).
- **L'esito di ogni sorgente** (`RunSnap::errs`): "non c'è" (chiave o cartella inesistente) è letta e
  vuota; un altro errore, anche solo di `StartupApproved`, è "non letta", e `onRuns` lascia le sue
  righe com'erano. `runErrSet` compone l'avviso e la riga del registro, `runErrSay` lo dà con la parte
  che si vede.
- **L'exe** dal comando come lo cerca `CreateProcess` (`runExeOf`, `runProgram`): tra virgolette
  quello; senza, il primo file che esiste tra il testo fino a ogni spazio; ".exe" aggiunto se manca
  l'estensione; senza cartella System32, poi il `PATH`. Nelle voci a 32 bit `%ProgramFiles%` è prima
  "Program Files (x86)" (`runCmd32`; *Deduzione*: non provato su una voce vera). I collegamenti con
  `IShellLink` (COM inizializzato sul thread); nome ed editore con `detVersion` (`dettaglio.cpp`), a
  ogni lettura. Senza descrizione il nome è quello della voce, o del file senza ".lnk".
- **La rete non ferma l'elenco:** `runRead` cerca solo gli exe di questo PC; quelli di un altro
  (`runRemote`) e i nomi fuori da System32 (il `PATH` può avere cartelle di rete) li cerca
  `runNetRun`, un thread solo per tutti, uno alla volta (`WM_APP_RUNNET`), dopo che le righe ci sono;
  quelli non trovati si ricercano alla lettura dopo, quelli trovati restano com'erano finché il
  comando è lo stesso. Un server è spento se lo dice il codice (`netErrorCode`) o l'attesa
  (`runDead`).
- **Le consegne:** la cartella Esecuzione automatica in rete si legge per ultima: le altre voci
  arrivano prima, ma gli avvisi e gli exe in rete aspettano la fine della lettura. Oltre `RUN_PART`
  (50 ms), guardati tra un exe e l'altro e prima di ogni app in pacchetto, le voci arrivano senza
  aspettare ciò che manca.
- **La presa** (`onRuns`) riconosce una voce da sorgente e nome (`runById`); una voce che si sta
  scrivendo (`busy`) tiene lo stato chiesto; una con l'exe non ancora cercato e lo stesso comando
  tiene nome e icona di prima.
- **Le app in pacchetto** (`pacchetti.cpp`, sullo stesso thread, dopo le voci di questo PC): lo
  stato è il valore `State` di `<famiglia>\<TaskId>` in `SystemAppData`, sotto `PKG_MODEL` (in HKCU,
  `…\CurrentVersion\AppModel`): 0 spenta, 1 spenta dall'utente, 2 accesa, 3 e 4 spenta e accesa da un
  criterio, i valori di `StartupTaskState`. La chiave non è documentata: [z]t la legge e basta.
  - **Il manifesto,** solo per le famiglie con un'attività: `GetPackagesByPackageFamily` e
    `GetPackagePathByFullName`, poi XmlLite: `StartupTask` (di `desktop:` o di `uap5:`), l'app che
    la contiene, nome ed editore (solo in `Properties`), con le risorse da `SHLoadIndirectString`.
    `shlwapi` e `xmllite` si caricano lì, alla prima app in pacchetto.
  - **Di un altro account** `GetPackagesByPackageFamily` non risponde: i nomi vengono da
    `Repository\Packages` del suo registro (`pkgNames`; una chiave non documentata, che ricorda anche i
    pacchetti tolti) e `OpenPackageInfoByFullNameForUser` dice se il pacchetto è installato per lui e
    dove (`pkgDirFor`; è in `kernelbase`, non in `kernel32`). I nomi dalle risorse si cercano anche in
    `resources.pri`, perché per nome Windows legge solo i pacchetti dell'account di [z]t.
  - La riga si riconosce da famiglia e `TaskId`, mai dalla versione. Un pacchetto non installato, o
    un `TaskId` che il manifesto non ha più, non è una voce; con un manifesto che non si legge la
    voce resta, con il `TaskId` per nome. Una chiave che non si legge dà l'errore della sorgente, ma
    restano com'erano solo le righe di quella famiglia (`RunSnap::pkgUnread`).
  - `RUN_SRC_PKG` sta dopo `kRunSrc`, le sorgenti in cui si scrive: `runSet` la scarta
    (`RunItem::pkg`).
  - «Apri le impostazioni di avvio» (`runSettingsRun`): `ms-settings:startupapps`. Con i diritti la
    apre la shell del desktop, senza diritti (`shellDesktopOpen`): chi risponde a quell'indirizzo lo
    può riscrivere in HKCU un programma qualsiasi, e partirebbe con i diritti di [z]t.
  - **Limiti:** un'app installata e mai aperta può essere "Accesa" e non partire (Windows la attiva
    dalla prima apertura); un pacchetto con l'exe fuori dalla sua cartella (`AllowExternalContent`)
    avrebbe un comando sbagliato e nessuna icona (*Deduzione*: non provato); di un altro account un
    nome letto da `resources.pri` può essere in un'altra lingua.
- **Fuori dall'elenco,** come in Gestione attività: `RunOnce`, le voci dei criteri
  (`Policies\Explorer\Run`), le attività pianificate.
- **Di chi** sono le voci lo decide `userWho` (del motore, `core/utente.cpp`): l'account della sessione
  di Windows (`WTSQuerySessionInformationW`), confrontato con quello di [z]t. `userAsk` (`utente.cpp`) lo
  chiede sul thread a ogni lettura, scrittura e ricerca in rete, e dà un `DeskUser`. Di chi sono
  `impostazioni.txt` e il tema invece il motore lo decide una volta per processo (`dataUser`).
  - **Lo stesso account** si riconosce dal nome (`GetUserNameExW`), senza chiedere il SID: di un
    dominio lontano `LookupAccountNameW` può aspettare la rete o non trovarlo. Valgono HKCU e le
    funzioni normali di Windows.
  - **Un altro account:** il suo registro è `HKEY_USERS\<SID>`, e da lì vengono la cartella
    Esecuzione automatica (`User Shell Folders`) e le variabili (`userVarsRead`: `Volatile Environment`,
    poi `Environment`, con il suo `PATH` dopo quello del sistema). *Perché non il suo token:* quello di
    Explorer agli amministratori Windows lo lascia solo leggere (`TOKEN_QUERY`), e non basta per
    `SHGetKnownFolderPath`.
  - **I suoi collegamenti:** `IShellLink` riporta al profilo di chi legge una destinazione dentro il
    profilo di chi l'ha creato. `runLinkOther` usa il testo con le variabili, poi il percorso intero
    scritto nel file (`runLinkInfo`, formato [MS-SHLLINK]).
  - **Non riconosciuto** (`USER_UNKNOWN`): le sorgenti dell'utente non sono lette, le variabili sono
    solo quelle del sistema, e una scrittura non si fa.
- **L'interruttore** (`drawSwitch` del motore, un'animazione per riga in `RunItem::knob`): clic
  (solo la sua riga), Spazio (le righe scelte prendono lo stato opposto a quello del cursore; con un
  filtro scritto Spazio scrive nel filtro), menu Accendi/Spegni (`menuRunRows`, solo se cambiano
  qualcosa). `runSet` cambia subito la riga e scrive solo `StartupApproved` su un thread
  (`runSetRun`); se non riesce la riga torna com'era. Su una riga ancora in scrittura `runSet` cambia solo
  la riga, e `onRunDone` scrive l'ultima richiesta. Voci di tutti senza diritti: l'avviso dei
  diritti, niente tentativo.
- **Le prove** non scrivono il registro vero: nella build di prova `--avvio-prova=<chiave>` sposta
  le chiavi sotto `HKCU\Software\z-t-prova\<chiave>\HKCU|HKLM\…` e le cartelle nei valori
  `cartella_utente`/`cartella_tutti` di quella chiave (`runKeyOf`, `runFolder`). La prova a messaggi è
  `prove/zt-avvio-prova.py` (circa 3 minuti; `--caso`): sorgenti negate con i permessi, un server
  spento (TEST-NET-1), l'exe di ogni forma di comando, le app in pacchetto con i manifesti finti del
  valore `cartella_pacchetti` (quelle vere solo lette).
  - **Un altro account senza crearlo:** `--utente-prova=altro` fa valere l'account di [z]t come quello
    di un altro, e mette al posto di HKCU la chiave `z-t-prova\amministratore`
    (`RegOverridePredefKey`): ciò che si legge da lì si vede subito. `=nessuno` è Windows che non
    risponde, un altro testo il nome della sessione. Vale da prima di `themeStart`, quindi anche per i
    dati: la prova ha anche i casi di `impostazioni.txt` e del tema, con una `%APPDATA%` finta al posto
    di quella dell'amministratore. Le domande 82 e 83 (`devAsk`) provano il passaggio dei diritti senza
    la richiesta di Windows, e cambiano chi usa il PC a [z]t aperto (per le voci, non per i dati).
  - **Limite:** da un'app in pacchetto (Claude) Windows mette altrove i file nuovi di `%APPDATA%`, e con
    un altro account [z]t non ci scrive: lì la prova controlla la lettura e dice che il salvataggio non
    è provato.

*Misurato* (12/12/2026, build di prova MSVC, senza diritti, 22 voci vere e 6 di prova; F12 e
`--prova-avvio`):

- la lettura sul thread 461 ms la prima volta a freddo (con un gioco aperto), 69 ms la prima dopo
  l'avvio, 14–21 ms a caldo: quasi tutta è la versione degli exe; la presa 0,03–0,05 ms; il
  frame 0,17–0,19 ms di preparazione;
- con le app in pacchetto (02/01/2027, 24 voci di cui 5 in pacchetto, 12 letture a caldo): la lettura
  22–28 ms, di cui 11–14 le app in pacchetto e 0,3–0,6 chi sta usando il PC; con un altro account
  (`--utente-prova=altro`) 25–29 ms, di cui 12–14 e 1,1–1,8; la ricerca fuori da System32
  (`runNetRun`) 3,5 ms;
- `--parte=avvio`: il primo frame a 52–60 ms dall'avvio, senza righe, la tabella piena a
  **110–128 ms** (4 avvii);
- accendere o spegnere una voce sul thread (`runSetRun`, F12 "accendi, spegni (thread)") **0,07–0,08
  ms**, il peggiore 0,11 ms (8 scritture su chiavi di prova con `--avvio-prova`, 12/12/2026).

Il registro scrive una lettura dei servizi oltre `LOG_SVC` (200 ms), un'azione sui servizi oltre
`LOG_SVC_ACT` (2 s), una lettura delle App di avvio oltre `LOG_RUN` (300 ms) e una scrittura oltre
`LOG_RUN_SET` (200 ms); F12 ha le sezioni Servizi e App di avvio.

## La build di prova (`devguard.cpp`)

**`z-t-dev.exe` agisce solo sui processi di prova, e non cambia servizi né app di avvio vere**
(tutto `ZF_DEV`: in `z-t.exe` non resta niente). *Perché:* le prove mandano gesti veri (Canc, menu),
e una riga sbagliata agirebbe su un programma di chi usa il PC; il controllo negli script non basta.

- **Di prova** è un processo il cui eseguibile, chiesto a Windows sull'handle aperto
  (`QueryFullProcessImageNameW`), è `processo-prova.exe` nella cartella di `z-t-dev.exe`. Il nome
  della riga non conta: una copia con un altro nome, o in un'altra cartella, non è di prova. Se il
  processo non si apre o il percorso non si sa, no.
- **Prima di ogni gesto** (chiusura gentile, termina, albero, sospendi, riprendi, priorità,
  affinità, efficienza) `devRows` guarda tutte le righe: ne basta una non di prova e non parte
  niente, e nessuna resta in «Terminare?» o «Chiusura…». La chiusura può comprendere `z-t-dev`
  stesso. Le righe dei processi finiti escono dal gesto.
- **Gli handle controllati** (`DevHold`) restano aperti fino alla fine del gesto: intanto Windows non
  dà il loro PID a un altro processo, nemmeno per le finestre a cui va `WM_CLOSE`. Il controllo si
  rifà sull'handle su cui si agisce (`actEach`, e sul thread `suspendRun`).
- **Servizi:** avvia, ferma e riavvia solo su un servizio di prova: il nome comincia per `z-t-prova-`,
  l'eseguibile (tra virgolette) è `processo-prova.exe` della cartella di `z-t-dev`, e di prova è anche
  ciò da cui dipende. Lo controlla `devServiceOk` sull'handle aperto, sul thread delle azioni, subito
  prima di `ControlService` e `StartServiceW`; `svcAct` rifiuta prima, tutto o niente, sulla
  configurazione già letta (`devServiceName`, `devServicePath`), anche senza diritti.
- **App di avvio** (`devRunKeyOk`): si scrive solo sotto `Software\z-t-prova` di HKCU o di chi sta
  usando il PC, cioè con `--avvio-prova=<chiave>`. Senza, le voci si leggono e l'interruttore è
  rifiutato; il controllo si rifà sul thread subito prima di scrivere.
- Un rifiuto dà l'avviso «Build di prova: …» e una riga in `build\z-t-log.txt`, senza il nome del
  processo.
- **`--processi-veri`** toglie il blocco dei processi, e solo quello, per quel processo. È un
  argomento d'avvio: `elevateRun` non lo passa e nessuno script lo usa.
- **Prova:** `prove\zt-blocco-prova.py`, gesti veri su copie di `processo-prova.exe` avviate dallo
  script; per servizi e app di avvio vere chiede solo alla funzione che giudica. Ha anche i casi
  della riga in grigio (i nomi cominciano con «riga grigia»): la finestra di prova si sposta sotto
  il mouse vero, che non si tocca, coperta (la riga se ne va) o sopra le altre, senza attivarsi e
  solo a PC fermo (la riga resta). Le sue domande al
  programma (messaggio registrato `z-t-dev.prova-chiede`, `devAsk` in `input.cpp`) non toccano
  niente fuori da `z-t-dev`.
- La domanda sui servizi veri (`devAsk` 4) li apre tutti sul thread dell'interfaccia: è solo della
  build di prova, e la prova aspetta la risposta.
- **Con i diritti** (`prove\zt-diritti-prova.py`): uno script che, con un solo «Sì» a Windows,
  comanda uno `z-t-dev` con i diritti a messaggi. Fa solo le prove scritte nel file, non legge
  comandi da fuori e finisce da sé. `prove\zt-diritti-premessa.py` è il programma minimo che
  verifica che basti. `prove\zt-diritti-parziale.py` conta i processi con file aperti che non si
  aprono per leggerne gli handle.
- **Le letture guaste** si provano con `prove\zt-letture-prova.py` (circa 3 minuti; `--caso`,
  `--exe`): `devAsk` 20 guasta le letture dentro la finestra di prova (`DEV_*` in `totali.cpp`: una
  fonte che manca, un ritardo, una sospensione finta, i contatori indietro), 62–81 dicono che cosa
  si vede (`devAskRead`). Il PC non si sospende e nessuna impostazione vera cambia.
- **Chi tiene aperto e il pannello** si provano con `prove\zt-aperti-prova.py` (circa 3 minuti; `--caso`,
  `--exe`): file e cartelle finti, tenuti da `processo-prova.exe` (`tiene`, `carica`, `muto`). `devAsk` 56
  guasta le letture (`DEVO_*` in `nomi.cpp`), 57 dà i testi dell'ultimo frame, 58 dice se un processo è
  tra i trovati, 59 le ricerche in corso e i confronti dei nomi che non tornano (`holdSelfTest`: i
  percorsi di rete si provano solo così).
- **Il rifiuto di chi Windows non lascia terminare** si prova senza diritti (`zt-blocco-prova.py`) con
  `processo-prova.exe protetto`, anche con una finestra: `devAsk` 38 dice l'avviso che si vede, 39 la
  frase della lista vuota.
- **Un gestore dei servizi in memoria** (`devservizi.cpp`): con `--servizi-finti=<file>` le funzioni
  dei servizi di Windows rispondono da quel file; dei servizi veri si leggono solo i nomi degli
  avviati, per la tabella dei processi (`svcEach`). Serve a provare senza diritti arresti lenti,
  servizi che cadono, dipendenze e la chiusura a metà (`prove\zt-servizi-prova.py`); `ZF_FRETTA=<n>`
  divide i tempi massimi delle azioni.
- **I servizi finti sul gestore vero:** sette `z-t-prova-*` (`processo-prova.exe servizio <nome>`,
  avvio solo su richiesta), tolti sempre alla fine; se ne esiste già uno, lo script si ferma. Girano
  come SYSTEM, e gli eseguibili restano aperti in sola lettura finché i servizi ci sono. Se lo
  script è stato chiuso da fuori, `--togli` rimuove quelli rimasti con l'eseguibile in `build\`.
- **Argomenti:** `--solo <nomi>` sceglie le prove; `--riavvio` aspetta lo `z-t-dev` riaperto coi
  diritti da `prove\zt-diritti-riavvio.py` (senza diritti: le due richieste di «Riavvia come
  amministratore»); `--csrss` aggiunge il solo Canc su `csrss.exe`, dopo aver visto il blocco
  rifiutare un processo non di prova.

## Moduli

| File | Cosa fa |
| --- | --- |
| `app/z-t/z-t.cpp` | unity build: i file di `core/` (con gli avvisi di funzioni inutilizzate spenti solo per loro, con zig) e i moduli di [z]t |
| `app/z-t/id.h`, `risorse.h`, `z-t.rc` | nome, versione, prefisso dei tag, cartella dei dati; l'icona "[t]" (`app/z-t/z-t.ico`, scritta da `strumenti\icona.py z-t`) |
| `app/z-t/messaggi.h` | i messaggi dei thread (`WM_APP_PROCS`, `WM_APP_SETLOAD`, `WM_APP_DETAIL`, `WM_APP_ACTDONE`, `WM_APP_EXTRA`, `WM_APP_HOLD`, `WM_APP_SVCS`, `WM_APP_SVCDONE`, `WM_APP_RUNS`, `WM_APP_RUNDONE`) |
| `app/z-t/theme.h` | misure e tempi di [z]t: larghezze delle colonne, periodi della lettura, soglie del registro |
| `app/z-t/app.h` | `Proc`, `Svc`, `RunItem`, le parti (`PartTable`, `partCols`, `procsShown`), le colonne (`kColDefs`, `kColOrder`, `kColYield`, `kSvcCols`, `kRunCols`), lo stato della finestra `App`, le dichiarazioni anticipate |
| `app/z-t/colonne.cpp` | i valori e i testi delle celle, i processi come righe della tabella del motore (`ProcRows`: ordine, fasce, gruppi), i gruppi e i loro totali, i menu delle colonne, dei gruppi e del filtro, ordine, colonne e gruppo di ogni parte in `impostazioni.txt` (con i prefissi) |
| `app/z-t/totali.cpp` | i totali del sistema per la barra laterale e per Prestazioni (`SysTotals`, `sysRead`; CPU totale e per processore `sysCpuRead`, GPU da PDH `sysGpuOpen`/`sysGpuRead`/`sysGpuNames`, i costi `SysCost`), letti dal thread dei processi |
| `app/z-t/storia.cpp` | la storia dei grafici con i vuoti, per Prestazioni e per il pannello (`histSlots`, `histPut`, `histDraw`, `histHead`, `procHistPut`) |
| `app/z-t/prestazioni.cpp` | Prestazioni: la storia dei grafici (`perfPush`), il costo delle letture (`perfCost`), la pagina (`perfPlace`, `perfDraw`), lo scorrimento, il mouse e i tooltip, "Per processore", il clic su un totale (`perfFocus`) |
| `app/z-t/procs.cpp` | la lettura sul thread (anche le tabelle in più e i totali), la presa, la vista e l'ordine fermo; `partCompact`, comune alle parti |
| `app/z-t/devguard.cpp` | il blocco della build di prova (`ZF_DEV`): quali processi, servizi e chiavi di avvio si possono toccare, il rifiuto con avviso e registro |
| `app/z-t/servizi.cpp` | i Servizi: lettura periodica e configurazione, `SvcRows`, vista, riga e tooltip, Vai al processo (`procGoto`), Copia; il cambio di parte (`partSwap`, `partShow`) e `partViewRebuild`, comune a Servizi e App di avvio |
| `app/z-t/servizi-azioni.cpp` | Avvia, Ferma e Riavvia: il thread (`SvcRun`), l'esito e il suo avviso, la finestra chiusa che aspetta la fine (`closeWaitStart`, `closeIfIdle`) |
| `app/z-t/devservizi.cpp` | il gestore dei servizi in memoria per le prove (`ZF_DEV`, `--servizi-finti`) |
| `app/z-t/utente.cpp` | di chi sta usando il PC (`userWho`, del motore) il registro e le variabili (`userAsk`), anche quando i diritti sono di un altro account; i valori di una chiave (`runEachValue`), `--utente-prova` |
| `app/z-t/pacchetti.cpp` | le App di avvio in pacchetto: lo stato dal registro, i pacchetti di una famiglia (anche di un altro account), il manifesto (`pkgRead`), in sola lettura |
| `app/z-t/run.cpp` | le App di avvio: lettura di registro e cartelle su un thread, gli exe di un altro PC su un altro, `RunRows`, vista, riga con l'interruttore e tooltip, scrittura di `StartupApproved`, `--avvio-prova`; `partRows` |
| `app/z-t/azioni.cpp` | chiudi (gentile, conferma sul posto, albero), sospendi, priorità, affinità, efficienza, apri percorso, copia, diritti, menu del tasto destro (dei processi, dei Servizi, delle App di avvio), gli argomenti per riaprire [z]t com'è (`restartViewArgs`: diritti e aggiornamento) |
| `app/z-t/nomi.cpp` | il percorso di un handle di un altro processo, da un thread di servizio con un'attesa massima (`nameResolve`); le forme di un percorso e i confronti (`holdPathOf`, `pathLong`, `pathOfNt`, `pathHit`) |
| `app/z-t/aperti.cpp` | i file aperti: gli handle del sistema, i file di un processo (`openFilesOf`), chi tiene aperto un percorso (`holdRun`: Restart Manager, moduli, handle) e il filtro con un percorso |
| `app/z-t/dettaglio.cpp` | il pannello di dettaglio: letture sul thread, cache, disegno, i grafici CPU e Memoria con il grafico del motore (`detHistFill`, `detGraphAt`, `detGraphTip`), collegamenti, bordo trascinabile; le letture lente per le colonne (`extraRun`) |
| `app/z-t/barra.cpp` | la barra laterale con il componente del motore: le voci delle parti con il conteggio (`sidePartAt`), i totali con la barra d'uso, il loro tooltip e il clic (`sideTotalAt`, l'hover `sideHoverAt`), lo spazio lasciato alla tabella (`sideKeep`, con `tableMinW` di `colonne.cpp`, che usa anche il pannello di dettaglio), il bordo `EDGE_SIDE` e il suo tooltip; il pannellino di ⚙ con la riga della versione del motore (`updPanelToggle`, `drawUpdPanel`) |
| `app/z-t/render.cpp` | misure della finestra (`layout`), righe, totali dei gruppi, barra in fondo con lo scudo, frame |
| `app/z-t/input.cpp` | mouse, tastiera, scorciatoie, timer, richiami del motore, impostazioni |
| `app/z-t/main.cpp` | istanza unica, il passaggio da un [z]t senza diritti (`elevatedStart`, `takeOver`), avvio, impostazioni, la parte di partenza (`--parte=`), le chiavi di prova delle App di avvio (`--avvio-prova=`), `--processi-veri` (build di prova), la prova d'avvio (`--prova-avvio`) |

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
  coincide con `GetSystemTimes` (5,9%) se nessuno nasce e finisce tra due letture. Con 189 processi
  brevi al secondo dà 21,4% contro 37,7%: per questo la CPU totale viene dai processori.
- **Memoria** (`memoria`): il working set privato è nella stessa lettura, senza aprire i processi.
  *Misurato:* nessun processo a zero; il commit coincide con `GetProcessMemoryInfo` entro il 5% in
  127 su 128.
- **Percorso dell'exe** (`percorsi`): `SystemProcessIdInformation` lo dà per PID senza aprire il
  processo (`\Device\HarddiskVolumeN\…`, da tradurre con `QueryDosDevice`). *Misurato:* 269 su 271
  in 0,13 ms in tutto; `OpenProcess` più `QueryFullProcessImageName` 128 su 271 in 2,3 ms. 107 exe
  diversi. A Registry e Memory Compression Windows dà un nome invece del percorso: `procPath` li tiene
  senza percorso.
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
  senza diritti, 0,025 ms). GPU da PDH, CPU per processore da `NtQuerySystemInformation` (sotto,
  Prestazioni). *Misurato in [z]t (12/12/2026, F12 "totali (thread)", 291–295 processi, un gioco
  aperto):* con `GetIfTable2` a ogni giro 1,02 ms (peggiore 1,16); con `GetIfEntry2` per le schede
  già trovate e l'elenco ogni 10 giri, e i dischi aperti e chiusi a ogni giro, 0,38 ms (peggiore
  1,57, il giro dell'elenco). Presa 0,08 ms, frame 0,17 ms di mediana, prima lettura 1,5 ms.
- **Prestazioni** (`prove\gpu-cpu-misura.cpp`, senza diritti, 24 processori logici, due schede):
  - CPU per processore: 0,07–0,21 ms nel programma di prova, 48 byte a processore, nessuna DLL;
  - GPU con D3DKMT (`D3DKMTQueryStatistics`): 3,4–33 ms a giro sulla scheda con 15 motori, 7–8 ms
    per processo: troppo caro;
  - GPU con PDH: 0,28–0,51 ms la raccolta più 0,31–0,40 ms la lettura di 500 istanze; una volta
    l'apertura della query 250–305 ms e +6,6 MB di memoria privata, con `pdh.dll` in più nel
    processo. Lo stesso valore di D3DKMT.

  *Misurato in [z]t* (12/12/2026, F12, z-t-dev, 984 × 672, un gioco aperto): per processore
  0,02–0,13 ms; GPU 0,56–0,69 ms a giro (due schede); apertura di PDH 253–378 ms una volta, di cui
  `LoadLibraryEx(pdh.dll)` 0,4 ms (il giro va nel registro come "lettura processi lenta"); totali
  0,92–2,29 ms. La pagina 0,06–0,08 ms a frame (peggiore 0,11), il frame (preparazione)
  0,15–0,21 ms; il pannello di dettaglio con i grafici del motore 0,03 ms (peggiore 0,04).
- **File aperti** (`aperti [file]`):
  - chi tiene aperto un file: il Restart Manager (`RmGetList`), 37–52 ms a domanda; trova anche
    processi di altri utenti (System e Registry su `NTUSER.DAT`, Vivaldi sulla sua cronologia), e
    risponde anche per un exe in esecuzione (`explorer.exe`, 42–54 ms). Su `kernel32.dll` `RmGetList`
    dà l'errore 6 (12–15 ms), su una cartella l'errore 5 (2 ms): il Restart Manager prende solo file
    che non siano DLL di sistema;
  - le DLL dai moduli dei processi (075): `EnumProcessModulesEx` e `GetModuleFileNameEx` dei processi
    che si aprono con `PROCESS_QUERY_INFORMATION | PROCESS_VM_READ` (135 su 288): `kernel32.dll` 135
    processi in 15–22 ms (si ferma al primo modulo uguale, e kernel32 è tra i primi); un modulo che
    non c'è legge tutti i 7.483 moduli, 426 ms. Più veloce, ma solo per un modulo già caricato da
    [z]t: `GetMappedFileName` alla sua base negli altri processi (le DLL di sistema hanno la stessa
    base in tutti), 140 processi in 5,7–7,5 ms; non usato;
  - le cartelle dagli handle (075): la stessa ricerca dei file aperti da un processo, con il confronto
    del percorso, 37–58 ms; la cartella temporanea dell'utente: 25 handle di 22 processi;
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

## L'aggiornamento

Il motore (`core/update.cpp`) con il prefisso `z-t-v`; [z]t gli dà: `updStartup` dopo il primo frame
(`main.cpp`; pulizia della versione di prima, controllo al giorno), `--riavvio=`, `--finestra=` e
`--aggiorna-da=`, la finestra nell'elenco `g_wins` (la raggiunge la fine dello scambio dell'exe),
`restartKeep`/`restartQueue`/`restartLaunch` con `restartViewArgs` (la parte e il filtro passano
negli argomenti, `riavvio-<pid>.txt` si cancella e basta), l'attesa dello scambio prima di uscire
(`WM_CLOSE`, `appUpdateSwapEnded`) e `appSlowPath` (rete e dischi ottici: lì si scarica a mano).

*Misurato* (30/12/2026, build di prova MSVC, `--prova-avvio`, 6 avvii): primo frame 37,8–43,6 ms,
due avvii isolati a 94–99 ms (causa non cercata); frame 0,10 ms di mediana, 0,15 al 90%.
`updStartup` parte dopo il primo frame.

## Cosa usa del motore

Di `core/`, oltre a finestra, cornice, tema, ciclo dei messaggi, F12, registro dei rallentamenti,
impostazioni con `saveDataAsync`, `notice` e aggiornamento con il prefisso `z-t-v`:

- **La tabella**, il pezzo più grande: colonne con il valore, il testo e il confronto per l'ordine,
  numeri a destra, menu delle colonne, larghezze trascinabili, virtualizzazione; filtro per testo e
  per colonna con le fasce di valori (`TableFilter`, `tableValues`, in `core/table.h`), gruppi con i
  totali delle colonne dei numeri nell'intestazione. Di [z]t sono le righe riconosciute da una chiave
  (PID più ora di avvio) e l'**ordine fermo** con i valori che cambiano ogni secondo: le righe nuove
  in fondo o nel loro gruppo, quelle finite in `C_FAINT`.
  - [z]t usa la tabella dal motore com'è. `TABLE_COLS` è 24 (il tetto vero è 32: le maschere di
    colonna sono `uint32_t`), e le 17 colonne di [z]t ci stanno. Due cose che il motore non dà e a
    cui [z]t ha rimediato da sé:
    - **"Raggruppa per…"** (`tableMenuGroups`) elenca le colonne raggruppabili con il loro titolo:
      [z]t vuole App (la colonna Nome, che non sta nell'elenco): il suo menu (`menuGroups`) è di 14
      righe;
    - **`colonne=`**: l'elenco delle colonne mostrate si scrive e si legge in `colonne.cpp`
      (`colsSettingsText`/`colsSettingsApply`); [z]f ha lo stesso codice nelle sue impostazioni: i
      due si possono unire in `tableColsSettingsText`/`Apply`.
- **Barra laterale** del motore (`core/sidebar.cpp`): voce con conteggio e barra d'uso. Le voci di
  [z]t non hanno un'icona della shell, e il motore lascia sempre il suo spazio: [z]t lo toglie con
  un `indent` negativo (`barra.cpp`).
- **Interruttore** del motore (`drawSwitch`, `ui::TAU_SWITCH`), nelle App di avvio.
- **Avviso con un'icona** del motore (`noticeSet` con `icon`, `drawNotice`): gli avvisi dei diritti
  hanno lo scudo (`IC_SHIELD`); "Accesso negato" solo senza diritti.
- **Pannello di dettaglio** a destra come l'anteprima: righe etichetta e valore (`tipRow`,
  `fileRows`), collegamenti, sezioni che si aprono e leggono a richiesta.
- **Menu** con sottomenu, scelta sola e voci a spunta che non chiudono (`MenuItem::keep`).
- **Conferma sul posto** del motore (`confirm*`, `core/draw.cpp`): lo stato per riga e "Chiusura…" sono
  di [z]t (`Proc::act`, `kConfirmText`, `actCancel`).
- **A capo, avviso degli appunti e icona grande** del motore: `textLineEnd`, `clipSetNotice` (il
  ramo di `WM_APP_CLIPSET` è una riga) e `clipTextNotice` (un Ctrl+V che non apre gli appunti, anche
  a menu aperto), `iconBigForKey`/`drawIconBig`.
- **Lavoro periodico** nel componente dei thread: `WorkEvery` in `core/work.h` (la lettura dei
  processi).
- **Icone degli exe** da `icons.cpp` per percorso. La descrizione dalla versione dell'exe si legge
  sul thread delle letture lente di [z]t (`extraRun`, `workStart`), insieme a utente e riga di
  comando, una volta per processo: la coda delle icone del motore è per le icone della shell.
- **Aprire un percorso** nel file explorer predefinito con il file selezionato (`openRun` in
  `azioni.cpp`, la forma `/select,`).
- **Grafici** degli ultimi secondi (`core/graph.cpp`): `GraphHist`, `graphInit`, `graphPush`,
  `graphAt`, `graphMax`, `graphTop`, `graphDraw`, `graphSeries`, `graphAgeAt`, e `graphTip`
  (`core/tooltip.cpp`), per Prestazioni e per CPU e Memoria del pannello di dettaglio. I vuoti, che il
  motore non conosce, sono di [z]t (`histDraw`, `storia.cpp`).
