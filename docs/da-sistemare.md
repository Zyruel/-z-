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

- [ ] **Icona all'avvio di Windows: cosa fare dopo i tentativi, e l'exe spostato** (dal controllo del
  057, 9/12). Due punti: (1) se all'accesso l'area di notifica non è pronta, l'icona riprova ogni 3 s
  per un minuto e poi il processo esce: se Explorer ci mette di più, niente icona fino al prossimo
  accesso. Strada: restare vivi aspettando solo `TaskbarCreated` (nessuna CPU, circa 1,7 MB), invece di
  uscire. (2) Il prompt 057 prevedeva "se [z]f si sposta, si riscrive all'avvio": non c'è (come per "al
  posto di Explorer"); la voce `Run` punta al vecchio percorso, e al prossimo accesso non parte niente
  finché non si riapre l'interruttore dall'exe nuovo (spento, con la nota azzurra). Strada: riscrivere
  la voce al primo avvio di `z-f.exe` se già accesa con un altro percorso (una lettura del registro in
  più all'avvio, da misurare).
- [ ] **Come si riavvia l'icona dopo "Chiudi"** (Zyruel, 10/12, dalla prova del 057). "Chiudi" toglie
  l'icona fino al prossimo accesso (DESIGN §7) e in [z]f non c'è niente che la riaccenda: restano
  `z-f.exe --icona` da Win+R, spegnere e riaccendere l'opzione (due clic e due scritture nel
  registro) o uscire da Windows. Strade: (1) un comando "Mostra l'icona" nel menu del tasto destro e
  in "Vai a", che fa solo `iconStart()` senza toccare il registro (consigliata); (2) un pulsante
  sotto l'interruttore nelle opzioni, visibile solo con l'opzione accesa e l'icona assente; (3)
  scrivere il comando di Win+R nella spiegazione dell'opzione. Vale anche se il launcher diventa
  [z]l (`docs/idee.md`, "Il launcher come [z]l").
- [ ] **`schede.txt` tenuto da un altro programma oltre i 100 ms all'avvio: la sessione si perde**
  (visto da Claude il 9/12 con `finestre-prova.py bloccato`, blocco di 1,5 s). La lettura
  all'avvio (`sideFastThread`) riprova `SAVE_TRIES` volte a `SAVE_RETRY` (5 × 20 ms); poi tratta il
  file come mancante: il crash di prima non si riconosce, le schede non si riaprono e la sessione
  viene sovrascritta alla prima scrittura. Con un blocco di 70 ms (un antivirus) tutto torna.
  Strade: lasciare così (un blocco di oltre 100 ms è raro); oppure, dopo i tentativi, non
  riscrivere `schede.txt` finché non si è riuscito a leggerlo (rilettura più tardi, con un avviso).
- [ ] **Riquadro stretto in Dettagli: il nome sparisce** (visto da Claude l'8/12 nelle prove del
  prompt 041, z-f-dev a 100%, due riquadri affiancati con la finestra alla misura minima, ognuno
  largo circa 340 px, tutte le colonne visibili). Le voci mostrano l'icona e "…" al posto del
  nome, e nell'intestazione "Nome" non si vede: le altre colonne, ognuna al minimo `COL_MIN`, non
  lasciano a Nome i suoi `COL_NAME_MIN` (DESIGN §7, "Lista"). Con i riquadri una lista stretta
  diventa normale. Strade: nascondere da sole le colonne che non ci stanno, partendo da
  Destinazione e Attributi; oppure alzare `PANE_MIN_W` (oggi 340, proposta di Claude) a quanto
  serve con tutte le colonne (circa 450). Da capire se con un riquadro solo, alla finestra minima,
  succede lo stesso (Deduzione: sì, la lista è larga circa 210 px).
- [ ] **Riquadri: clic che oggi attivano il riquadro, o no** (dal controllo del prompt 041, 8/12;
  casi dubbi, da chiarire se sono voluti). DESIGN §7 dice "si attiva con un clic in qualunque
  punto", ma:
  - un clic su ⚙ o sul pulsante dei profili, che sono della finestra, attiva anche il riquadro in
    alto a sinistra e ne rilegge la cartella;
  - lo spazio vuoto della fila di schede in alto di un riquadro non attivo trascina la finestra
    (`HTCAPTION`) senza attivarlo;
  - i tasti laterali del mouse sopra la barra del titolo arrivano come `WM_APPCOMMAND` e navigano il
    riquadro attivo, non quello sotto il mouse (sulla lista, `WM_XBUTTONDOWN`, quello sotto);
  - tasto destro e clic centrale sulla presa del bordo tra due riquadri (cursore ↔) attivano il
    riquadro da quel lato e aprono il menu della lista o una scheda nuova.
- [ ] **Riquadri: piccoli costi e attese da valutare** (dal ricontrollo del prompt 041, 8/12; casi
  dubbi, effetto piccolo):
  - i timer 11 e 12 dell'anteprima sono uno per la finestra: la richiesta di un riquadro non
    attivo rimanda il "caricamento…" di quello attivo, e viceversa;
  - i caratteri del Markdown sono della finestra (`styleReset` in `pvSetResult`): un riquadro non
    attivo che mostra un file non Markdown fa rifare l'impaginazione a quello attivo;
  - `panesMinSize` usa la barra laterale com'è: stringendo la finestra si ferma prima che la barra
    ceda fino a `SIDE_MIN`;
  - l'avviso di F6 con un riquadro solo scrive i tasti a mano invece di prenderli da `kShortcuts`.
- [ ] **Riquadri: l'esito di un lavoro compare nel riquadro attivo quando finisce** (dal controllo
  delle correzioni del prompt 042, 8/12; non visto a schermo). Gli avvisi dati dentro il `PaneOn`
  di un riquadro (osservatore, lettura) vanno nella sua barra, ma gli esiti dei lavori (`onFileJob`,
  `onFsDone`, annulla, `onZipJob`) arrivano nel riquadro attivo nel momento in cui finiscono:
  Incolla nel riquadro A, clic su B prima della fine, e "N elementi copiati in …" compare in B.
  "Estrazione dall'archivio…" si rinnova (`zipOnTimer`) nel riquadro attivo di quel momento: dopo
  F6 per circa 1 s si vede in tutti e due. DESIGN §7, "Avvisi dei riquadri", dice "nel riquadro da
  cui viene". Strade: i lavori portano l'id del riquadro che li ha chiesti (`paneActiveId` alla
  partenza, vicino a `hereNow`) e l'esito va lì in un `PaneOn`; oppure DESIGN dice che l'esito di
  un lavoro arriva nel riquadro attivo alla fine, dove si sta guardando.
- [ ] **Riquadri: zip e Questo PC riletti a ogni attivazione** (dal controllo delle correzioni del
  prompt 042, 8/12; c'era già prima). Dentro uno zip e in Questo PC non c'è un osservatore
  (`startWatch` esce subito), quindi `A.watching` resta falso e `watchRetry` li tratta come
  osservatori persi: ogni clic o F6 che attiva il riquadro rilegge l'archivio o le unità, su un
  thread. Anche all'arrivo di un'unità, per uno zip su quella lettera. Strade: `watchRetry` salta
  gli zip (F5 rilegge l'archivio se è cambiato) e Questo PC; oppure tenerlo, perché la rilettura
  costa poco e mostra le unità o l'archivio aggiornati. Un caso dubbio dallo stesso controllo:
  `panesDriveArrived` non fa niente se `WM_DEVICECHANGE` arriva dentro un `PaneOn`
  (`g_paneOther`); nessun caso concreto trovato, da rimandare all'uscita o da spiegare nel commento.

- [ ] **Rettangolo e Ctrl+rotellina: la lista e l'anteprima di una cartella fanno diverso** (visto da
  Claude il 3/12 nelle prove della 1.0.0-beta.12, da chiarire se è voluto; `listmouse.cpp`, il
  rettangolo durante lo zoom). Nella lista (2/12) un rettangolo partito dallo spazio vuoto si chiude
  a Ctrl+rotellina, la selezione resta e muovendo non si seleziona niente fino al rilascio.
  Nell'anteprima di una cartella (Icone piccole, partito dallo spazio vuoto dopo l'ultima voce,
  Ctrl+rotellina con `prove\rotella.py` col tasto premuto) il rettangolo continua: l'angolo resta
  nello stesso punto dello schermo, nella vista nuova, e muovendo verso l'alto seleziona le voci
  che tocca, fino alle prime righe. La selezione non salta (la prova chiedeva questo), ma le due
  liste non si comportano allo stesso modo. Deduzione di Claude il 4/12, da verificare: è la
  stessa regola (DESIGN, "si chiude … se la vista passa tra Elenco e Dettagli o Icone";
  `mqAxisLost` in `listmouse.cpp`), che chiude il rettangolo solo quando le linee cambiano asse;
  nell'anteprima lo zoom restava in Icone. Se nella lista uno zoom dentro Icone lo lascia
  continuare, la voce si toglie.

## Da correggere

- [ ] **Uno script per provare il menu del launcher** (proposta della chiusura del 055): in quella
  sessione sono serviti due script a mano (posizione della finestra, clic) e molti `SendKeys`; se
  i prompt 056–057 li riusano, un `prove\menu-prova.py` accanto a `finestre-prova.py`. (Il 056 ha
  aggiunto `prove\icona-prova.py` per i messaggi dell'icona; la posizione della finestra del menu e i
  clic sulle voci restano a mano.)

- [ ] **GPU e WARP, dalla revisione del rilascio 1.0.0-beta.13** (rimandati da Zyruel il 9/12: casi
  rari dopo una GPU persa):
  - `gpuRecovered` (`hybrid.cpp`) scarta il device nuovo mentre il WARP della finestra si costruisce
    su un thread (`A.warpPending`): con due reimpostazioni di fila la finestra resta sul WARP e
    torna alla GPU solo dopo `GPU_REGAIN` (~5 s). Tenere il device più nuovo e provarlo in
    `onOwnWarp` prima di adottare il WARP;
  - una seconda finestra a cui il device del processo rifiuta la swapchain (`main.cpp`, `winRun`)
    crea il suo WARP con `gdevCreate(true)` sul suo thread UI: passare anch'essa da
    `ownWarpThread`/`WM_APP_WARP`, o scrivere perché all'avvio va bene;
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
  - la rilettura di `schede.txt` (`sideFastThread`) ripete `profilesReadRetry`: un solo helper di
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
    libera `winDrainPosted`: quella parte del profilo non si apre, e nessuna finestra nuova la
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
