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

- [ ] **Due finestre che finiscono nello stesso istante, una nascosta e una visibile** (gruppo K, 18/12,
  dubbio, rarissimo): `g_winsOpen` e `g_winsHidden` (`main.cpp`) sono due atomici letti uno dopo l'altro
  (`winsShownLast`): se si leggono sfasati, nel `schede.txt` può restare la finestra nascosta, più vecchia,
  al posto di quella visibile, e al prossimo avvio si riapre quella. Una correzione vera vuole un contatore
  unico impacchettato (un meccanismo nuovo); riordinare i decrementi sposta solo l'errore. La prova
  `nascosta` ora copia 6000 file (Ctrl+C, Ctrl+V) invece di usare il Cestino, ma dipende ancora dal tempo:
  la copia deve durare fino alla consegna da fuori.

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

- [ ] **L'icona nell'area di notifica, i punti minori del controllo del prompt 134** (`core/tray.cpp`;
  non corretti perché dubbi o da provare con un processo che qui non c'è):
  - un processo elevato (amministratore) non riceve `TaskbarCreated` né il messaggio di `trayQuit` da
    processi a integrità più bassa (UIPI): manca `ChangeWindowMessageFilterEx(hwnd, msg, MSGFLT_ALLOW,
    nullptr)` per i due messaggi dopo `CreateWindowExW`; da provare con [z]f avviato come amministratore e
    un Explorer riavviato (probabile, non provato);
  - `trayStart` torna `true` con il mutex preso da un `trayRun` che sta nascendo, anche se quello poi non
    crea la finestra e chiude il mutex: nessuna icona e l'app non riprova (finestra di millisecondi);
  - `trayQuit` aspetta fino a `ui::TRAY_WAIT_MS` l'uscita del processo anche quando l'icona è di un'app con
    le finestre, che non esce: la finestra sparisce subito e l'attesa è inutile; aspettare che `IsWindow(w)`
    sia falso, e il processo solo se ha ancora il mutex (rara);
  - `g_trayAddedAt` è un `volatile double` letto da più thread: nel resto del motore i valori condivisi sono
    `volatile LONG`; innocuo a 64 bit, da portare a un intero (decimi di ms) se si compila a 32;
  - `trayAdd` scrive `GetLastError()` nel registro dopo `Shell_NotifyIcon`, che non lo imposta (il codice è
    casuale), e non controlla `NIM_SETVERSION`: se fallisce i clic arrivano come `WM_LBUTTONUP`, che
    `trayProc` ignora, senza una riga nel registro.

- [ ] **Skill `/controllo`: `trayThread` e l'attesa di `trayStop` non sono tra le eccezioni** (`.claude/skills/
  controllo/SKILL.md`, righe dell'elenco «thread che vivono quanto qualcosa» e delle eccezioni scritte;
  controllo del prompt 134, in `.claude/` della cartella principale): ogni controllo li segnala di nuovo,
  come `popupNoticeThread`. Aggiungere i tre nomi con una riga di motivo ciascuno.

- [ ] **`saveThread`, cartella dei dati assente con una scrittura `MergeWrite`** (`core/settings.cpp`,
  `/code-review` dei prompt 118 e 119; il codice c'era già). Con `zfDataPath` vuoto il ramo salta senza
  chiamare `w.merge->done(false)`: chi aspetta l'esito (in [z]f `profilesDone`, `profili.txt`) non
  sa che non si è scritto e può credere le modifiche salvate. Da guardare con `profilesDone`: se
  accetta un `done(false)` senza `make`, basta chiamarlo prima del `continue`.

- [ ] **Tre segnalazioni del `/code-review` del prompt 119, su codice dei prompt 116 e 118**
  (non toccano il diff del 119; da correggere su `dev-core`; la quarta, `saveThread` con la cartella
  dei dati vuota, è la voce sopra):
  - `sidebarOptionsHover` (`core/sidebar.cpp`) non si aggiorna quando cambia il layout o la barra
    compare con il mouse fermo sopra ⚙: l'evidenziazione resta quella di prima fino al
    movimento successivo (nit). Da fare: rinfrescarla in `sidebarLayout`/`sidebarShow`;
  - `saveFailLog` (`core/settings.cpp`) scrive una riga a ogni salvataggio fallito, senza
    deduplicare: con il disco pieno o la cartella non scrivibile il registro cresce a ogni cambio di
    impostazione (nit). Da fare: una sola riga per nome finché l'esito non cambia;
  - `sidebarIn` (`core/sidebar.cpp`) si ferma a `listBottom`, quindi il piede con ⚙ non è
    "dentro la barra": un'app che prova `x < sidebar.w` come fa oggi [z]f considererebbe barra
    anche il piede. Da guardare quando [z]f passa a `sidebarLayout(…, true)`, prima di migrare i
    suoi test del mouse.
