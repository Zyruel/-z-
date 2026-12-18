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

Nessuna voce (18/12: le tre del gruppo F sono decise, D-033, D-034, D-035).

## Da correggere

- [ ] **Dubbi del `/controllo` del gruppo F sui gesti in corso** (18/12, tre, da provare prima di
  correggere): (a) `WM_RBUTTONUP` non è inibito: con un gesto del sinistro in corso, destro premuto
  (ignorato), sinistro rilasciato e poi destro rilasciato, `DefWindowProc` manda `WM_CONTEXTMENU` a
  gesto finito e si apre il menu senza che il clic sia stato elaborato (vale anche per i gesti di
  prima; correzione: un flag in `WM_RBUTTONDOWN` inibito, consumato da `WM_RBUTTONUP`); (b) con la
  selezione in una casella o la barra di una tabella, se la finestra perde il fuoco senza che
  Windows tolga la cattura (Alt+Tab col tasto ancora giù), `g_fieldDrag`/`barDrag` restano veri fino
  al primo movimento del mouse e tutti i tasti tranne Esc non fanno niente (i messaggi alla finestra non
  tengono un tasto: da provare a mano, o con `WM_CAPTURECHANGED` mandato a mano); (c) dopo Esc col sinistro ancora premuto
  tornano hover e tooltip fino al rilascio, perché `pvDragCancel` e `fieldDragCancel` non mettono
  `MQ.lost` come `mqEnd`: solo estetico.

- [ ] **Shift+F12 e Ctrl+F12 non aprono più le statistiche** (gruppo B, 18/12): F12 è ora una voce di
  `kShortcuts` (`M_STATS`) e la tabella vuole i modificatori esatti; prima `onKey` non li guardava.
  Voluto dalla regola di `CLAUDE.md` ("Scorciatoie"); da scrivere in DESIGN se si tiene.

- [ ] **`CLAUDE.md`, "Componenti da riusare del motore", va allineato al codice** (gruppo B, 18/12;
  tocca la suite, serve il sì di Zyruel): `drawField` non è più in `core/text.cpp` ma in
  `core/draw.cpp` e non prende più `scale`; manca `workStartFailed` (`core/notice.h`: l'avviso quando
  un lavoro chiesto dall'utente non parte, subito dopo un `workStart` fallito) e le funzioni
  `sidebarSettingsText`/`sidebarSettingsKey` (chiavi della barra laterale per profili e riavvio).
- [ ] **Dubbi della fase 1 del gruppo B, non corretti** (`/controllo` del 18/12):
  - `onDefaultDone` (`integration.cpp`): «Impossibile modificare il registro» senza il codice
    dell'errore; il thread `defaultRun` consegna solo ok/non ok (serve passare il codice nel `lParam`);
  - il thread IQ_EXT delle icone riparte dopo che altri thread sono stati rilasciati: ordine da
    controllare.
- [ ] **Piccole cose dal controllo del rilascio 1.0.0-beta.14** (c'erano già nella 1.0.0-beta.13,
  spostate nel motore o nell'app; dubbi):
  - `confirmAt` del motore non lo usa nessuna app (`favTrashAt`, `profMenuMove` rifanno la zona);
  - `iconFor` (`icons.cpp`) costruisce una stringa per voce a ogni frame: misurare in F12 con una
    cartella di `.exe` e `.lnk`;
  - `SidebarRow::rightText` è una `std::wstring` costruita per ogni unità a ogni frame (il frame
    misurato è uguale a prima).

- [ ] **La fine dell'intestazione di un gruppo in Elenco ricopia i margini del nome** (trovato da
  `/controllo` nel prompt 080, dubbio): `tableGroupHeadsDraw` (`core/table-rows.cpp`) toglie
  `GAP_XS + GAP_S` come fa `listParts` (`app.cpp`) per il nome in una colonna. C'era già, tutto in
  [z]f; ora il conto è in due posti tra motore e app, e se `listParts` cambia l'intestazione non lo
  segue. Da fare: la rientranza della fine del nome in un campo di `TableLines`, messa da
  `layoutItems`.

- [ ] **I principi in un posto solo: `docs/core/DESIGN.md` §1** (deciso da Zyruel il 10/12, motivo:
  una cosa in un posto, perché due testi quasi uguali prima o poi divergono e DESIGN è già il più
  completo ed è della suite; motivo proposto da Claude, scelto da Zyruel). Oggi i principi di
  `CLAUDE.md` (parte della suite) e DESIGN §1 dicono quasi le stesse cose con parole diverse (il
  prompt 064 li ha spostati senza riscriverli). Da fare: DESIGN §1 tiene il testo completo, con
  quello che c'è solo in `CLAUDE.md` (frame sotto 1 ms, `PostMessage` con il contatore di
  generazione); `CLAUDE.md` tiene i nomi dei principi, il rimando a DESIGN §1 e le regole del codice.
- [ ] **Coerenza e pulizia dal `/controllo tutto` del 068** (10/12; fatto il resto nel gruppo B,
  restano):
  - doppioni: `errWhy` (`fileops.cpp`) e `errText` (`app.cpp`) dicono cose simili con testi
    diversi; `parentPath` (`fileops.cpp`) e `parentOf` (`app.cpp`);
  - dubbi: `render()` chiamato direttamente aspetta il vsync fino a 100 ms sul thread UI
    (ridimensionamento); `CreateProcess` sul thread dell'icona; lavoro rifatto a ogni frame in
    `drawTooltip`, `drawOptions`, `drawCrumbs`; `shortcutFor` al posto di `shortcutsOf` in sei
    tooltip; `MenuItem::icon` 3 e 4 senza nome; lock tenuto in `dsEachDir`.

- [ ] **I numeri di F12 su una cartella, con due build, scritti nel registro** (la misura "lettura di una
  cartella grande" dei piani, come WinSxS; gruppo E, 18/12): aprire F12 e fotografare ora è un comando
  (`finestra-prova.py <pid> tasto 0x7B`, poi `foto`: nessuna finestra davanti), ma i numeri si leggono
  ancora dall'immagine. Da fare, ed è un meccanismo nuovo del motore (`core/stats.cpp`, solo `ZF_DEV`, su
  `dev-core`): un modo di far scrivere nel registro le righe di F12 (per esempio un messaggio alla finestra,
  `WM_APP_…`, che scrive le righe una volta). Va deciso da Zyruel e diventa un prompt; fino ad allora si
  leggono dall'immagine. Rifatto a mano nel 061 e nel 062 (16 aperture).
- [ ] **12030 negli aggiornamenti: la ripetizione non è provata con la prova che lo mostrava** (gruppo D,
  18/12): `httpGet` ripete una volta la GET che finisce con 12030 prima della risposta. Con il client a parte
  (`prove\winhttp-giri.cpp` contro un server Python come quello di prova, 4000 GET) l'errore usciva in 0,1–0,4
  su cento e con la ripetizione mai; ma `aggiornamenti-casi.py … --giri=20` lo mostrava molto più spesso (4 su 20),
  forse perché lì il client è un processo appena avviato. Da fare: `aggiornamenti-casi.py` con una build
  di prova a versione bassa e `--giri=20`, e se esce ancora, capire la differenza con il client a parte.
- [ ] **Chiusa l'ultima finestra, il processo non finisce entro 5 s** (visto da Claude il 10/12 nelle
  misure del prompt 061, `finestre-prova.py giri 10`, z-f-dev con `--new-window`: "processo finito
  NO" con la build di prima del 061 e con quella nuova; la prima va chiusa per PID, la nuova finisce
  da sola più tardi). Gruppo D, 18/12: con la correzione del crash (la `wWinMain` esce con `ExitProcess`) un giro da 10
  è finito ("processo finito OK") e 25 chiusure con `--new-window` sono finite tutte in ~120 ms; Deduzione: lo teneva vivo
  un distruttore degli statici. Da riprovare con `finestre-prova.py giri 10` due o tre volte (vuole il PC fermo da 20 s) e,
  se è sempre OK, chiudere. Se torna, `prove\uscita-prova.cpp` (pile dei thread dopo la chiusura). Prima da capire cosa lo tiene vivo con
  `prove\uscita-prova.cpp` (pile dei thread dopo la chiusura), poi correggere.
- [ ] **Icona ferma ad aspettare Explorer: l'opzione dice «già accesa»** (gruppo C, 18/12, dubbio): finiti
  i tentativi il processo `--icona` resta vivo anche senza icona (deciso il 10/12); `iconStart`
  (`trayFind`) lo trova e non ne avvia un altro, quindi se Explorer recupera senza mandare
  `TaskbarCreated` l'icona manca finché non si spegne e riaccende l'opzione (o «Chiudi» e nuovo avvio).
  Da decidere se basta, o se un secondo `--icona` deve far ritentare quello che c'è.
- [ ] **GPU e WARP, dalla revisione del rilascio 1.0.0-beta.13** (rimandati da Zyruel il 9/12: casi
  rari dopo una GPU persa):
  - `gpuRecovered` (`core/hybrid.cpp`) scarta il device nuovo mentre il WARP della finestra si costruisce
    su un thread (`A.warpPending`): con due reimpostazioni di fila la finestra resta sul WARP e
    torna alla GPU solo dopo `GPU_REGAIN` (~5 s). Tenere il device più nuovo e provarlo in
    `onOwnWarp` prima di adottare il WARP. Gruppo F, 18/12: il danno è al più 5 s su un WARP dopo
    due perdite di GPU di fila, e il WARP disegna; il cambio tocca la sequenza di `gpuRecovered`/
    `onOwnWarp`, che si prova solo con `ZF_GPU_PERSA`, e non c'è un modo di rifiutare la swapchain per
    provare il ramo del WARP. Proposta di Claude: lasciare finché non si vede;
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

  Gruppo F, 18/12: nessuno dei quattro è stato corretto. Il codice di un profilo con più finestre
  ha un'unica sequenza di consegne (`ProfGather`, `ProfApply`, `profilesLoaded`) e ognuno di questi
  casi chiede una scelta, non una riga: cosa salvare se una finestra non risponde (un profilo
  incompleto o niente), cosa fare di una parte che non trova la finestra, se le finestre in partenza
  contano. Servono un prompt per i profili e le decisioni di Zyruel; senza un caso visto restano qui.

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
