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
