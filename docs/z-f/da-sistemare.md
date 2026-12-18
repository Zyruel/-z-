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

- [ ] **Gesto in corso con Alt+Tab vero** (18/12; il resto dei dubbi del gruppo F è chiuso nel gruppo K):
  se Windows non toglie la cattura quando la finestra perde il fuoco con il tasto ancora giù,
  `g_fieldDrag`/`barDrag` restano veri fino al primo movimento del mouse e tutti i tasti tranne Esc non
  fanno niente. Con `WM_CAPTURECHANGED` mandato a mano il gesto finisce e i tasti tornano (provato su
  barra di tabella e casella di rinomina), ma che Windows lo mandi davvero con Alt+Tab si può solo
  provare a mano (i messaggi non mandano Alt+Tab). Non provata nemmeno la casella di «Vai a» (si apre
  con Ctrl+P): usa lo stesso `fieldMouseDown` della casella di rinomina, provata.

- [ ] **Coerenza e pulizia dal `/controllo tutto` del 068** (10/12; fatto il resto nel gruppo B,
  restano):
  - doppioni: `errWhy` (`fileops.cpp`) e `errText` (`app.cpp`) dicono cose simili con testi
    diversi (gruppo H, 18/12: non unite, il perché è scritto nel commento di `errText`: la frase per
    chi apre l'avviso e quella dopo i due punti; se Zyruel le vuole una sola, si sceglie il testo).
  Chiusi nel gruppo K (18/12): l'attesa del vsync in `WM_SIZE` è tra le eccezioni scritte
  (ARCHITETTURA, "Attese sul thread UI"; la misura c'è già in F12 e nel registro), `drawTooltip` e
  `drawOptions` ricalcolano solo nei frame con il pannello che si anima (a riposo non si disegna:
  `A.dirty`), i tooltip di "Vai a" dicono «Invio» perché lì un clic apre.

- [ ] **Icona ferma ad aspettare Explorer: l'opzione dice «già accesa»** (gruppo C, 18/12, dubbio; Zyruel il
  18/12: lasciare com'è): finiti ad aspettare Explorer: l'opzione dice «già accesa»** (gruppo C, 18/12, dubbio): finiti
  i tentativi il processo `--icona` resta vivo anche senza icona (deciso il 10/12); `iconStart`
  (`trayFind`) lo trova e non ne avvia un altro, quindi se Explorer recupera senza mandare
  `TaskbarCreated` l'icona manca finché non si spegne e riaccende l'opzione (o «Chiudi» e nuovo avvio).
  Se si vede succedere: un secondo `--icona` che fa ritentare quello che c'è.

- [ ] **GPU e WARP: provare i rami nuovi** (gruppo K, 18/12, già in codice: `UI.newerDev` tiene il device
  più nuovo mentre il WARP si crea e `onOwnWarp` lo prova per primo; `UI.spareWarp` tiene il WARP che non ha
  dato la swapchain per il tentativo dopo). Provati solo i percorsi di sempre (`finestre-prova.py persa`);
  i rami nuovi no, perché non c'è un modo di far rifiutare la swapchain a una finestra o di far perdere il
  device due volte di fila. Servirebbe una variabile di prova accanto a `ZF_GPU_PERSA`. Restano anche:
  - misure mancanti in ARCHITETTURA: il WARP su un thread (con `ZF_GPU_PERSA` e una swapchain rifiutata) e
    la scheda trascinata (misurata il 9/12 con 2 e 3 riquadri; manca una serie di trascinamenti con 4
    riquadri);
  - la prova a schermo delle guide della scheda trascinata (trascinare con `WM_MOUSEMOVE` e
    `MK_LBUTTON`, catture a ogni passo, rilascio su una guida) è stata scritta a mano
    nello scratchpad della sessione e si perde: da portare come `guide` in `prove\riquadri-prova.py`
    (usa `finestre-prova.py`; `zona()` di cattura con `cattura.ps1` vuole la larghezza dello schermo
    come sesto argomento).

- [ ] **Due finestre che finiscono nello stesso istante, una nascosta e una visibile** (gruppo K, 18/12,
  dubbio, rarissimo): `g_winsOpen` e `g_winsHidden` (`main.cpp`) sono due atomici letti uno dopo l'altro
  (`winsShownLast`): se si leggono sfasati, nel `schede.txt` può restare la finestra nascosta, più vecchia,
  al posto di quella visibile, e al prossimo avvio si riapre quella. Una correzione vera vuole un contatore
  unico impacchettato (un meccanismo nuovo); riordinare i decrementi sposta solo l'errore. La prova
  `nascosta` ora copia 6000 file (Ctrl+C, Ctrl+V) invece di usare il Cestino, ma dipende ancora dal tempo:
  la copia deve durare fino alla consegna da fuori.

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
  contano. Gruppo K, 18/12: Zyruel ha scelto di lasciarli finché non si vedono; restano qui.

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
  **Torna (18/12, check-up 113):** 22 righe nel registro di quel giorno, 26–64 ms, e nelle tre
  controllate subito dopo "prova avvio: primo fuoco" di un `--prova-avvio`, cioè senza mouse sopra la
  finestra: l'ipotesi del cursore sopra la finestra non basta. Da guardare con F12 aperto e un
  avvio normale (non `--prova-avvio`), per vedere se compare anche lì.

- [ ] **`prove\vai-a-misura.cpp` è una copia del codice di `goto.cpp` del 26/11**: `foldText`,
  `fuzzyScore`, `fuzzyRest`, `gotoChildPath`, `gotoTop` e il ciclo di `gotoSearchFuzzy` sono copiati, e
  `goto.cpp` è cambiato dopo (ultima volta il 18/12, d809e70). Misura l'algoritmo di allora, non quello
  di oggi. Da far includere il codice vero come `tabella-misura.cpp` (unity build con `ZF_NO_MAIN`),
  o da togliere se basta il confronto in finestra con F12 (check-up 113: "Vai a" 0,69 ms a tasto in
  System32 contro 0,73 della build del 10/12).

- [ ] **`prove\aggiornamento-cartella.py`, il caso «server» a volte fallisce** (18/12, prompt 138): in
  10 giri uguali, 4 volte «stato 5 (atteso 3)» con `errore di rete (codice 12030)` al download, sia con la
  cartella di lavoro su `Z:` (`\\127.0.0.1\prova`, 2 giri su 6) sia su disco locale (2 su 4), mai gli
  altri sei casi. Il server (`aggiornamenti-prova.py`) risponde bene a mano; sembra una corsa tra
  l'avvio del server e la prova (il programma controlla la porta con una connessione e basta). Da
  guardare prima di fidarsi di un esito «NO» di quel caso.
- [ ] **Una cartella degli aggiornamenti su un server di rete che non risponde dice «manca releases.json»**
  (18/12, prompt 138): `\\192.0.2.1\prova` → il controllo dura 21 s sul thread del lavoro (nessun blocco)
  e poi l'avviso è «nella cartella degli aggiornamenti manca releases.json» (`fileGet`, `core/update.cpp`:
  `ERROR_BAD_NETPATH` e `ERROR_BAD_NET_NAME` valgono «manca»). È un testo voluto per una condivisione
  scritta male, ma per un server spento dice una cosa che non si sa; un testo che dica «non risponde» per
  i codici di rete (`ERROR_NETWORK_UNREACHABLE`, `ERROR_BAD_NETPATH` dopo l'attesa) è da decidere.
