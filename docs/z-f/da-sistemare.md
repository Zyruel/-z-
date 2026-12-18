# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

Due parti: **Da decidere** (la voce aspetta una scelta di Zyruel: "è voluto?", quale delle due
strade) e **Da correggere** (la strada è chiara, o l'ha già scelta Zyruel). La sessione che
aggiunge una voce da decidere la chiede a fine sessione con `/zw:decide`, se Zyruel c'è; decisa,
la voce passa in "Da correggere" con "deciso da Zyruel il …, motivo: …". Una voce si corregge
con `/zw:fix` (CLAUDE.md, "Il lavoro"). Il 2/12/2026 10 voci su
15 aspettavano una decisione e il file sembrava "sempre pieno".

## Da decidere

- [ ] **La misura delle icone della shell si arrotonda al più vicino, non con `px()`**
  (`iconSetScaled`, `core/icons.cpp`; controllo del prompt 084, il 10/12; il codice c'era già in
  [z]f). `lroundf(LIST_ICON * scala)` è un secondo arrotondamento fuori da `px()`, scritto solo nel
  commento di `theme.h`, non in DESIGN §3 tra le eccezioni (c'è solo `ROW_EXTRA`). Alle scale a
  passi del 25% dà gli stessi pixel; a una scala personalizzata no (110%: 18 invece di 17). Le
  strade: `px(ui::LIST_ICON)`, o l'eccezione scritta in DESIGN §3 e nella lista di `/controllo`.

- [ ] **Tre contorni di 2 px dal 200%: tornano a 1 px** (deciso da Zyruel il 10/12, `/controllo
  tutto` del 068; motivo non detto, l'opzione diceva "1 px come le altre", DESIGN §3 "Linee e
  bordi: 1 px, anche ad alta risoluzione"). Oggi sono `max(1, floor(scala))`: il contorno
  dell'interruttore spento (`options.cpp:701`), il bordo del trascinamento dei file
  (`drag.cpp:903`) e il contorno del cursore della lista (`render.cpp:289`). Scartato: scrivere
  l'eccezione in DESIGN.
  Dalla chiusura del gruppo B (18/12): **in conflitto con una scelta più recente**, quella del
  12/12 in `locale/scelte-design.md` ("Interruttore: il contorno spesso quanto la scala, 2 px dal
  200%, eccezione ai bordi di 1 px di §3"). Anche il cursore di `drawField` (`core/draw.cpp`) usa
  `max(1, floor(scala))`. Non toccato: serve una scelta sola per i tre contorni e il campo.

- [ ] **`PV.selDrag`, `PV.barDrag` e `g_fieldDrag` non sono nei gesti in corso** (`/controllo` del
  18/12, dubbio; `gestureBusy`, `input.cpp`). Durante la selezione del testo nell'anteprima, la barra
  delle tabelle Markdown o la selezione in una casella di testo, rotellina, clic centrale e
  scorciatoie restano attive. DESIGN §7 non li elenca come gesti. Strade: aggiungerli a
  `gestureBusy` e scriverlo in DESIGN, o lasciarli e scrivere che non lo sono.

## Da correggere

- [ ] **`recentLoaded({})` segna le cartelle recenti come lette anche se il file non si è letto**
  (`sidebar.cpp:242`, `goto.cpp`; `/controllo` del 18/12, dubbio): `RC.loaded = true` con le
  impostazioni illeggibili, e col ritorno anticipato di `recentLoaded` nessun'altra finestra lo
  ripara; un salvataggio dopo può riscrivere `recenti.txt` con un elenco parziale. Da fare: segnare
  `loaded` solo a lettura riuscita.

- [ ] **Shift+F12 e Ctrl+F12 non aprono più le statistiche** (gruppo B, 18/12): F12 è ora una voce di
  `kShortcuts` (`M_STATS`) e la tabella vuole i modificatori esatti; prima `onKey` non li guardava.
  Voluto dalla regola di `CLAUDE.md` ("Scorciatoie"); da scrivere in DESIGN se si tiene.

- [ ] **Il launcher, prima che esca** (`/controllo` del rilascio 1.0.0-beta.14; nella versione
  pubblicata l'opzione è nascosta, `kIconAutoShown`):
  - `iconStart` (`launcher.cpp`) usa ora `ui::FWD_POLL` come passo: da verificare che l'attesa sia in
    tempo reale (`GetTickCount64`, come `forwardToRunning`) e non a giri di `Sleep` da 15,6 ms;
  - l'ombra del menu è quella di Windows (`CS_DROPSHADOW`), DESIGN §7 dice quella di `drawPanel`:
    allineare il DESIGN o il codice (dubbio);
  - il codice d'icona 4 usato come "è un file" in `launcherExec`; il ramo `LCH_FILE` di
    `launcherAct` che ripete `favOpenRun` (dubbi).

- [ ] **Piccole cose dal controllo del rilascio 1.0.0-beta.14** (c'erano già nella 1.0.0-beta.13,
  spostate nel motore o nell'app; dubbi):
  - `confirmAt` del motore non lo usa nessuna app (`favTrashAt`, `profMenuMove` rifanno la zona);
  - `iconFor` (`icons.cpp`) costruisce una stringa per voce a ogni frame: misurare in F12 con una
    cartella di `.exe` e `.lnk`;
  - `SidebarRow::rightText` è una `std::wstring` costruita per ogni unità a ogni frame (il frame
    misurato è uguale a prima).

- [ ] **Un crash alla chiusura del processo principale** (trovato provando il prompt 094; c'era già
  prima). z-f-dev avviato senza argomenti, con `schede.txt` di prova, e chiuso per PID (`taskkill`
  senza `/F`) scrive `z-f-crash.txt`: eccezione 0xC0000005 a `+ 0x1EA4E` dell'exe, dopo "chiusura:
  file salvati" nel registro. Due volte su tre il 12/12: con la build di `dev-zf` prima del 094
  (commit `9c31301`) e con quella del 094, allo stesso indirizzo. Le finestre aperte con
  `--new-window` (processi non principali) si sono chiuse senza errori in 12 prove. La mappa della
  build (`LINK=/MAP`) mette l'indirizzo in `std::unordered_map<uint64_t, DirSize>::try_emplace`
  (+0x9e), la cache di `dirsize.cpp`: Deduzione, un thread delle dimensioni che scrive nella cache
  mentre l'uscita del processo la distrugge. Da fare: `/zw:fix`, con `uscita-prova.cpp` per le pile.

- [ ] **La fine dell'intestazione di un gruppo in Elenco ricopia i margini del nome** (trovato da
  `/controllo` nel prompt 080, dubbio): `tableGroupHeadsDraw` (`core/table-rows.cpp`) toglie
  `GAP_XS + GAP_S` come fa `listParts` (`app.cpp`) per il nome in una colonna. C'era già, tutto in
  [z]f; ora il conto è in due posti tra motore e app, e se `listParts` cambia l'intestazione non lo
  segue. Da fare: la rientranza della fine del nome in un campo di `TableLines`, messa da
  `layoutItems`.

- [ ] **`prove\finestre.ps1` non vede il menu del launcher né il DPI** (prompt 067): la finestra
  `z-f-dev-menu` risulta "(senza finestra)", e per sapere la scala di ogni finestra è servito uno
  script scritto sul momento (`EnumWindows` con thread, classe, `GetDpiForWindow` e rettangolo, il
  processo reso DPI-aware). Da fare: in `finestre.ps1` le finestre senza titolo e la colonna DPI.
- [ ] **I principi in un posto solo: `docs/core/DESIGN.md` §1** (deciso da Zyruel il 10/12, motivo:
  una cosa in un posto, perché due testi quasi uguali prima o poi divergono e DESIGN è già il più
  completo ed è della suite; motivo proposto da Claude, scelto da Zyruel). Oggi i principi di
  `CLAUDE.md` (parte della suite) e DESIGN §1 dicono quasi le stesse cose con parole diverse (il
  prompt 064 li ha spostati senza riscriverli). Da fare: DESIGN §1 tiene il testo completo, con
  quello che c'è solo in `CLAUDE.md` (frame sotto 1 ms, `PostMessage` con il contatore di
  generazione); `CLAUDE.md` tiene i nomi dei principi, il rimando a DESIGN §1 e le regole del codice.
- [ ] **`schede.txt` tenuto da un altro programma oltre i 100 ms all'avvio: non sovrascriverlo**
  (deciso da Zyruel il 10/12, motivo: la sessione salvata è un dato dell'utente e un blocco
  momentaneo non deve cancellarla, per quanto raro; motivo proposto da Claude, scelto da Zyruel;
  visto da Claude il 9/12 con `finestre-prova.py bloccato`, blocco di 1,5 s). La lettura
  all'avvio (`sideFastRun`) riprova `SAVE_TRIES` volte a `SAVE_RETRY` (5 × 20 ms); poi tratta il
  file come mancante: il crash di prima non si riconosce, le schede non si riaprono e la sessione
  viene sovrascritta alla prima scrittura. Con un blocco di 70 ms (un antivirus) tutto torna. Da
  fare: dopo i tentativi non si riscrive `schede.txt` finché non si è riuscito a leggerlo
  (rilettura più tardi, con un avviso).
  Fatto in `dev-zf` il 18/12 con una variante di Claude: dopo i tentativi il processo non riscrive
  `schede.txt` per quella sessione (`g_sessionProc = 0`, `onStartTabs`) e lo dice con un avviso,
  invece di rileggerlo più tardi. Da confermare da Zyruel; poi la voce si toglie.

- [ ] **Con la scheda in mano passano ancora Alt+F4 e Alt+Spazio** (`/controllo tutto` del 062,
  probabile; il resto della voce "Un gesto in corso inibisce tutto" è fatto in `gestureBusy`,
  `input.cpp`): `WM_SYSKEYDOWN` li lascia a Windows perché non sono in `kShortcuts`. Da fare:
  fermarli durante il gesto, se si vuole la regola alla lettera.

- [ ] **Coerenza e pulizia dal `/controllo tutto` del 068** (10/12; fatto il resto nel gruppo B,
  restano):
  - doppioni: `errWhy` (`fileops.cpp`) e `errText` (`app.cpp`) dicono cose simili con testi
    diversi; `parentPath` (`fileops.cpp`) e `parentOf` (`app.cpp`);
  - dubbi: `render()` chiamato direttamente aspetta il vsync fino a 100 ms sul thread UI
    (ridimensionamento); `CreateProcess` sul thread dell'icona; lavoro rifatto a ogni frame in
    `drawTooltip`, `drawOptions`, `drawCrumbs`; `shortcutFor` al posto di `shortcutsOf` in sei
    tooltip; `MenuItem::icon` 3 e 4 senza nome; lock tenuto in `dsEachDir`.

- [ ] **Il controllo degli aggiornamenti col server di prova a volte finisce con "errore di rete
  12030"** (visto da Claude il 10/12 nelle prove del prompt 070, z-f-dev MSVC, con
  `prove\aggiornamenti-casi.py … --giri=20`): 4 su 20 con una pagina sola, 2 su 20 con il codice di
  prima del 070, circa 5 su 45 a due pagine. C'era già prima, le pagine non c'entrano. Il server
  accetta la connessione, risponde, e dopo non riceve niente; nel registro manca "pagine chieste",
  quindi fallisce la lettura della prima pagina. Esclusa la finestra della prova prima ancora in
  chiusura (lo script la aspetta). Con GitHub non visto (2 controlli): forse è il server di prova
  (la chiusura con `shutdown`, già sospettata per il 12030 nel suo commento). L'esito è un errore
  senza avviso, e il controllo si rifà all'ora dopo. Da capire con un client WinHTTP a parte contro
  il server di prova, poi correggere il server o `httpGet`.
- [ ] **`finestre-prova.py`: tasti e catture senza la finestra davanti** (chiusura del prompt 068):
  nel 068 una finestra di Windows davanti a tutto impediva le prove con la tastiera, e le prove del
  menu, dei profili, degli avvisi e del launcher sono state fatte con uno script scritto lì
  (`PostMessage` di tasti e clic, catture con `PrintWindow`, confronto dei pixel tra due build).
  Il metodo è in `/prova` ("Senza la finestra davanti"); da portare in `finestre-prova.py` come
  comandi `tasto`, `clic`, `cattura` e `confronta`.
- [ ] **`finestre-prova.py cornice`: la cornice provata senza il mouse vero, con due build**
  (chiusura del prompt 078): nel 078 l'ha fatta uno script scritto lì, fuori dal repository.
  - `WM_NCHITTEST` su una griglia di punti, dal bordo superiore alla riga del percorso, ogni 12 px
    in orizzontale e 3 in verticale, con la finestra a 1200 × 800: l'esito di ogni punto
    (`HTCLIENT`, `HTCAPTION`, `HTMAXBUTTON`…);
  - poi □, □, – e × mandati come `WM_NCLBUTTONDOWN`/`UP` (`HTMAXBUTTON`, `HTMINBUTTON`,
    `HTCLOSE`), con `IsZoomed`/`IsIconic` dopo ognuno e il processo finito dopo ×;
  - con `--exe` della build di prima, le due griglie confrontate riga per riga.

  Serve quando si tocca `core/chrome.cpp`, `appTitleHit` o la barra del titolo. Non prova lo snap
  layout, il menu di sistema e gli hover: quelli vogliono il mouse vero.
- [ ] **`finestre-prova.py`: un comando per i numeri di F12 su una cartella, con due build** (la
  misura "lettura di una cartella grande" dei piani, come WinSxS): nel prompt 061 l'ha fatta uno
  script scritto lì (`avvia`, `posa`, attesa, F12, `png`, per ogni exe), e i numeri si leggono
  dall'immagine. Meglio se il comando li stampa: F12 li ha già, basterebbe scriverli nel registro.
  Rifatto a mano nel 062 (WinSxS, Dimensione, miniature: 16 aperture lette dall'immagine). F12 si
  può aprire con `PostMessage(WM_KEYDOWN, VK_F12)` alla finestra di prova, anche senza il primo
  piano e senza tastiera vera: va bene anche quando c'è una finestra di Windows davanti.
- [ ] **Chiusa l'ultima finestra, il processo non finisce entro 5 s** (visto da Claude il 10/12 nelle
  misure del prompt 061, `finestre-prova.py giri 10`, z-f-dev con `--new-window`: "processo finito
  NO" con la build di prima del 061 e con quella nuova; la prima va chiusa per PID, la nuova finisce
  da sola più tardi). Da capire cosa lo tiene vivo con
  `prove\uscita-prova.cpp` (pile dei thread dopo la chiusura), poi correggere.
- [ ] **L'icona resta viva dopo i tentativi** (deciso da Zyruel il 10/12, prompt 057; motivo: deve
  comparire comunque, anche con un Explorer lento, senza aspettare il prossimo accesso). Oggi, se
  all'accesso l'area di notifica non è pronta, l'icona riprova ogni `ICON_RETRY_MS` al massimo
  `ICON_RETRY_MAX` volte e poi il processo esce (`iconAddRetry`, `launcher.cpp`). Da fare: finiti i
  tentativi a tempo il processo resta acceso e aspetta solo `TaskbarCreated` (nessuna CPU, circa
  1,7 MB); poi DESIGN §7 ("Launcher", la riga che dice "poi il processo esce"), ARCHITETTURA (il
  nuovo tentativo) e la prova di "uscita e rientro da Windows" in `prove/solo-zyruel.md`. Con
  `/zw:fix`, in una sessione sua (CLAUDE.md, "Il lavoro").
- [ ] **Uno script per provare il menu del launcher** (proposta della chiusura del 055): in quella
  sessione sono serviti due script a mano (posizione della finestra, clic) e molti `SendKeys`; se
  i prompt 056–057 li riusano, un `prove\menu-prova.py` accanto a `finestre-prova.py`. (Il 056 ha
  aggiunto `prove\icona-prova.py` per i messaggi dell'icona; la posizione della finestra del menu e i
  clic sulle voci restano a mano.)

- [ ] **GPU e WARP, dalla revisione del rilascio 1.0.0-beta.13** (rimandati da Zyruel il 9/12: casi
  rari dopo una GPU persa):
  - `gpuRecovered` (`core/hybrid.cpp`) scarta il device nuovo mentre il WARP della finestra si costruisce
    su un thread (`A.warpPending`): con due reimpostazioni di fila la finestra resta sul WARP e
    torna alla GPU solo dopo `GPU_REGAIN` (~5 s). Tenere il device più nuovo e provarlo in
    `onOwnWarp` prima di adottare il WARP;
  - una seconda finestra a cui il device del processo rifiuta la swapchain (`main.cpp`, `winRun`)
    crea il suo WARP con `gdevCreate(true)` sul suo thread UI: passare anch'essa da
    `ownWarpRun`/`WM_APP_WARP`, o scrivere perché all'avvio va bene;
  - misure mancanti in ARCHITETTURA: il WARP su un thread (`onOwnWarp` sul thread UI, con
    `ZF_GPU_PERSA` e una swapchain rifiutata) e la scheda trascinata (misurata il 9/12 con 2 e 3
    riquadri; manca una serie di trascinamenti con 4 riquadri).
  - la prova a schermo delle guide della scheda trascinata (trascinare con `WM_MOUSEMOVE` e
    `MK_LBUTTON`, catture a ogni passo, rilascio su una guida) è stata scritta a mano
    nello scratchpad della sessione e si perde: da portare come `guide` in `prove\riquadri-prova.py`
    (usa `finestre-prova.py`; `zona()` di cattura con `cattura.ps1` vuole la larghezza dello schermo
    come sesto argomento).

- [ ] **Prove a schermo con la copia di una cartella: le voci uguali fanno comparire una finestra
  di Windows "Sostituisci o ignora"** che blocca la finestra proprietaria (la X non risponde). Non è
  di [z]f: `cartella.sh dest` mette `file-01…` che coincidono con quelli di una cartella grande.
  Per provare una copia lunga: destinazione vuota (la prova passa per `dest` svuotata).

- [ ] **Punti dubbi del `/controllo` del 9/12 su sessione e GPU** (non corretti, certezza "dubbio"):
  - `final` di `sessionLeave` si calcola da tre contatori letti fuori da `g_sessionLock`
    (`winsClosing`, `winHidden`, `winsShownLast`): due finestre che chiudono insieme potrebbero
    risultare tutte e due l'ultima, e restare nel file; da calcolare dentro il lock;
  - la rilettura di `schede.txt` (`sideFastRun`) ripete `profilesReadRetry`: un solo helper di
    rilettura con tentativi, usato da tutti e due;
  - ricontrollo del 9/12 sulle correzioni (certezza "dubbio", gravità bassa): una nascosta senza voce
    (chiusa entro 1 s dall'avvio) entra in `sessionLeave` con `hideSeq` 0 e può risultare più
    vecchia di un'altra nascosta; dopo `sessionReshown` il file resta quello pulito di prima fino al
    timer 23 (1 s), e una finestra ancora in `WM_DESTROY` risulta `IsWindow`; `winsClosing` e
    `winHidden(false)` non sono sotto lo stesso lock; con `ownWarp` e un menu lasciato aperto il
    timer 4 si riarma ogni `GPU_REGAIN` senza contare; la prova `nascosta` dipende dal tempo
    (il Cestino non deve finire prima della consegna) e lascia 6000 file di prova nel Cestino a
    ogni esecuzione;
  - con la GPU persa e `GPU_RETRY_SLOW` ogni tentativo crea e butta un WARP sul thread UI, senza
    fine (fermarsi non si può: la finestra non disegna): tenere il WARP tra un tentativo e l'altro.
    Ora i tentativi falliti lasciano una riga nel registro, e quelli di una finestra su un WARP suo
    si fermano dopo `GPU_REGAIN_TRIES`.

- [ ] **Profili con tutte le finestre, casi rari** (ricontrollo del prompt 037, `profiles.cpp`;
  nessuno visto nelle prove, tutti con finestre che si aprono o si chiudono nello stesso istante;
  da sistemare con il prompt 044, che torna sui profili):
  - il nome sul pulsante delle altre finestre (`PROF_NAMED`, `profileShow`) si perde se intanto
    arriva in quella finestra l'elenco di un'altra scrittura di `profili.txt` (`profilesLoaded`)
    che non ha ancora il profilo: il pulsante resta senza nome;
  - un salvataggio aspetta tutte le parti senza limite di tempo (`ProfGather::left`): una finestra
    che non risponde (ferma in un ciclo modale della shell) lo tiene in sospeso, senza avviso;
  - una parte da applicare (`ProfApply`) mandata a una finestra che proprio allora chiude la
    libera `workDrain`: quella parte del profilo non si apre, e nessuna finestra nuova la
    sostituisce;
  - le finestre ancora in partenza (`WinLive::starting`, `profOthers`) non sono né riusate né
    chiuse da "al posto delle schede": restano accanto a quelle del profilo.

- [ ] **Chiudere una finestra costa a volte 30–55 ms in `WM_CLOSE`** (visto da Claude nel 038,
  registro del 3/12 e del 4/12, "messaggio lento 0x0010", anche con finestre non ultime; c'era già
  prima delle correzioni del controllo). La finestra sparisce subito dopo e nessuno aspetta.
  `WM_DESTROY` non è mai comparso da solo come messaggio lento (oltre 25 ms): il tempo può essere
  fuori dal nostro gestore, in `DestroyWindow` (finestre figlie con la swapchain, DWM). *Dal 4/12
  notte* `WM_CLOSE` misura le parti quando la chiusura è lenta (righe `chiusura: …`, elenco in
  ARCHITETTURA, "Misure e diagnostica"); nelle prove `giri 10` e `tre 012` di quella notte non è successo. Alla
  prossima volta che compare: leggere le righe e decidere se spostare qualcosa su un thread.

- [ ] **Percorso di rete scritto in "Vai a": si apre una cartella vuota invece della cartella giusta**
  (visto da Zyruel al lavoro il 30/11 su un Windows Server, non riprodotto). Scrivendo
  `\\server\condivisione\sub` e Invio si apriva "sub" vuota; con `\\server\condivisione\` e Invio
  la condivisione si apriva e mostrava SUB. Se le sottocartelle della condivisione non sono ancora
  arrivate, `gotoSearchPath` (`goto.cpp`) ha solo la voce col testo scritto e Invio apre il
  percorso così come è scritto. Due ipotesi scartate il 30/11 con `FindFirstFileExW` su
  `\\localhost\c$` (Windows): il minuscolo non conta (si apre), e una sottocartella che non c'è dà
  3 (`ERROR_PATH_NOT_FOUND`, "Percorso non trovato"), non il 2 che `enumFindFirst` (`listing.cpp`)
  scambia per "radice vuota". Resta da sapere, al lavoro: se aprendo SUB dalla condivisione si
  vedono i suoi file; che cosa dicevano titolo, barra di stato e avviso della cartella vuota; le
  righe di `z-f-log.txt` di quel momento; se si ripete scrivendo di nuovo il percorso intero
  (forse un collegamento DFS o l'enumerazione basata sull'accesso, non verificato). Da notare
  comunque: `ERROR_FILE_NOT_FOUND` vale "vuota" per ogni cartella, non solo per una radice.

- [ ] **Un "messaggio lento 0x0020" (WM_SETCURSOR) di 27,8 ms all'avvio** (z-f-dev, 30/11, prove
  del prompt 009): il mouse era sopra la finestra mentre compariva. Il gestore fa solo test di
  posizione in memoria; al riavvio nello stesso punto non si è ripetuto. Forse il primo
  caricamento del cursore di Windows: da guardare se torna.
