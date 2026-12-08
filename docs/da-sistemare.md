# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

Due parti: **Da decidere** (la voce aspetta una scelta di Zyruel: "è voluto?", quale delle due
strade) e **Da correggere** (la strada è chiara, o l'ha già scelta Zyruel). La sessione che
aggiunge una voce da decidere la chiede a fine sessione con `/zw:decide`, se Zyruel c'è; decisa,
la voce passa in "Da correggere" con "deciso da Zyruel il …, motivo: …". Il 2/12/2026 10 voci su
15 aspettavano una decisione e il file sembrava "sempre pieno".

## Da decidere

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

- [ ] **Scheda trascinata: punti minori del controllo del prompt 043** (9/12; i punti 1, 3, 8, 9 del
  controllo sono già corretti):
  - il `RECT` della finestra nuova è in coordinate dello schermo (`ClientToScreen`), ma
    `WinStart::place` va in `SetWindowPlacement`, che vuole quelle dell'area di lavoro: con la barra
    delle applicazioni in alto o a sinistra, o su un secondo schermo, la finestra nasce spostata
    (`tabdrag.cpp`, `main.cpp`). Da provare con la barra spostata; correzione: `GetMonitorInfo`,
    `rcWork` meno `rcMonitor`;
  - Esc con la scheda solo premuta (sotto la soglia) annulla il gesto ma continua nella catena e
    svuota selezione o filtro: `tabDragEnd` torna `d.on`, non `armed` (`input.cpp`);
  - il bersaglio non guarda "Vai a" aperto (`gotoIsOpen()`), né in `tabdrag.cpp` né in `drag.cpp`;
  - il rilascio di una scheda non ha una misura (`hitchLog` con `ui::LOG_MSG` attorno a
    `tabDragCommit` e una riga "Misurato" in ARCHITETTURA);
  - DESIGN §7 "Barra del titolo" (scheda trascinata) ha date e "Zyruel/Claude" (vanno in
    `locale/scelte-design.md`) e una voce di 122 parole; ARCHITETTURA, "Scheda trascinata", ne ha
    una di 312 e un'altra (riquadri) di 121: da dividere.
- [ ] **DESIGN §7, "Riquadri": storia e voce lunga** (dal controllo delle correzioni del prompt 042,
  8/12; `documenti.py`). La voce "Riquadri non attivi" ha 104 parole (soglia 100), e lei e "Avvisi
  dei riquadri" hanno "(Zyruel, 8/12: …)": data e provenienza vanno in `locale/scelte-design.md`,
  in DESIGN resta il motivo. Proposta: l'osservatore perso in una voce a sé.

- [ ] **`prove/cartella.sh --apri` con la misura della finestra** (prompt 041): nelle prove dei
  riquadri la finestra di prova si è aperta 6 volte e ogni volta si è dovuto chiamare anche
  `sposta.ps1` col PID per portarla a 2300 × 1250. Proposta: un'opzione `--misura L A` che lo fa.

- [ ] **`prove/avvio-confronto.sh` senza l'attesa del PC fermo** (prompt 040): quando Zyruel dice
  che lascia il PC fermo, lo script aspetta lo stesso 2 minuti di inattività. Nel 040 si è usata
  una copia nello scratchpad senza quel controllo. Proposta: un'opzione `--subito`.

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

- [ ] **Tempi del passaggio WARP → GPU scritti come numeri** (`/controllo` del prompt 036, c'erano
  già prima): in `onGpuReady` (`hybrid.cpp`) i 150 ms dall'ultimo input, i 2000 ms di attesa
  massima e il timer di 50 ms vanno in `theme.h` (`ui::GPU_SWITCH_*`).
- [ ] **GPU persa, casi rari rimasti** (ricontrollo del prompt 036, `hybrid.cpp`; nessuno visto
  nelle prove):
  - una finestra ripiegata sul suo WARP dopo una swapchain fallita sul device nuovo non torna più
    sulla GPU finché il device del processo non cambia: un timer che le rimanda `WM_APP_GPU`;
  - nessuna attesa tra un ripristino e l'altro se ogni device nuovo nasce già perso: in
    `gpuRecoverThread` un `Sleep(ui::GPU_RETRY)` se l'ultimo è di meno di `GPU_RETRY` fa;
  - una swapchain che non si crea né sul device nuovo né su WARP fa creare e buttare un WARP a
    ogni `GPU_RETRY`: tenere il WARP fra un tentativo e l'altro, o allungare l'intervallo;
  - (c'era già prima) con `A.gpuLost` `render` esce lasciando `A.dirty`: senza l'oggetto d'attesa
    della swapchain (Windows 7 e 8) il ciclo dei messaggi gira a vuoto finché il ripristino non
    arriva; azzerare `A.dirty` lì (`gpuRecovered` lo rimette).

- [ ] **Crash non riconosciuti dopo un `WM_ENDSESSION` che non chiude** (`/controllo` del prompt
  035, incerto): `sessionEnd` (`tabs.cpp`) mette `g_sessionClean` per sempre. Con
  `ENDSESSION_CLOSEAPP` (un installer che chiede di chiudere le app) il processo può continuare, e
  da lì `schede.txt` resta senza `aperto=`: un crash dopo non riapre le finestre. Proposta: con
  `lParam & ENDSESSION_CLOSEAPP` non metterlo, o toglierlo al primo salvataggio dopo.
- [ ] **Una finestra chiusa durante un'operazione sui file resta in `schede.txt`** (ricontrollo
  del prompt 035, probabile): in `closePending` (`closeDeferred`, `fileops.cpp`) è nascosta ma
  resta in `g_session` e conta in `winsClosing`. Copia lunga in A, si chiude A e poi B: B esce dal
  file come non ultima, poi A come ultima, e con riapri_schede torna A. Proposta: in
  `closeDeferred` toglierla dalla sessione come una chiusura non ultima.
- [ ] **`schede.txt` che c'è ma non si legge all'avvio** (controllo finale del prompt 035, incerto):
  con l'antivirus che lo tiene aperto, o un altro [z]f principale che lo sta rinominando,
  `readDataLines` (`sideFastThread`) dà zero righe: il crash di prima non si riconosce e la
  sessione si sovrascrive. Proposta: riprovare come `profilesReadRetry` quando il file c'è ma non
  si apre.
- [ ] **Ultima finestra chiusa mentre una nuova non parte** (controllo finale del prompt 035,
  incerto): con Direct3D che non parte nella nuova, `sessionLeave` di lei (ultima, senza
  `sessionOn`) riscrive `schede.txt` vuoto e pulito, e con riapri_schede la sessione è persa; con
  `CreateWindowEx` che fallisce (`main.cpp`, `winsClosing` senza `sessionLeave`) il file resta con
  `aperto=` e l'avvio dopo dà l'avviso senza finestre. Proposta: nel ramo `last` senza `sessionOn`
  non riscrivere se `g_session` è vuoto; dopo `CreateWindowEx` fallita, se era l'ultima, la
  scrittura pulita.
- [ ] **`prove\finestre.ps1` mostra una finestra per processo** (prompt 035): con il processo
  unico le altre finestre dello stesso processo non compaiono (usa `MainWindowHandle`). Nel 035
  uno script dello scratchpad le ha elencate con `EnumWindows` sulla classe `z-f-dev`: diventa il
  modo di `finestre.ps1`, una riga per finestra con il PID.
- [ ] **Dopo un aggiornamento il primo salvataggio ha solo la finestra principale** (ricontrollo
  del prompt 035, incerto): le altre si aprono dopo il passaggio alla GPU, che nell'ibrido può
  superare 1 s; se la versione nuova cade in quel momento, l'avvio dopo riapre solo la principale.
  Proposta: in `onStartTabs` una voce provvisoria in `g_session` per ogni `RestartRest`.

- [ ] **Quattro voci di ARCHITETTURA oltre le 100 parole**, scritte nel prompt 034 (`/controllo`,
  `documenti.py`): in "Avvio, finestra e rendering" l'istanza unica, il mutex e le finestre
  separate; in "Aggiornamento automatico" il riavvio di tutte le finestre. Da dividere in voci più
  corte, poi `documenti.py riallinea`.
- [ ] **Le prove del 034 in `prove\finestre-prova.py`:** cartella da fuori con e senza
  `finestre_separate`, nella finestra più in alto (con `davanti`), con la prima finestra chiusa, e
  il riavvio con due finestre (anche ridotte a icona) col messaggio `z-f-dev.riavvio`. Scritte
  nello scratchpad nel 034 e perse a fine sessione: diventano le prove `esterno` e `riavvio`.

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
