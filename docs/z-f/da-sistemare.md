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

- [ ] **Il confronto: il clic su un riquadro non attivo cade su un'altra voce se l'ordine cambia** (prompt 146b, 19/12,
  dubbio). Attivare l'altro riquadro rifà le righe nel suo ordine (`cmpLeadChanged`, prima che il clic sia letto): con
  ordini diversi la riga cliccata è un'altra voce. Due strade: il primo clic su un riquadro non attivo fa solo da
  attivazione, oppure la voce si calcola prima del riordino e si seleziona quella. Il cursore dell'altro riquadro
  (prompt 146c) è fatto (`cmpCursorFollow`, in `paneActivate`); come si comporta il clic, con quel cursore, non è
  stato provato: da vedere prima di decidere.
- [ ] **Il confronto: il tasto destro su una riga vuota «manca»** (prompt 146c, 19/12, dubbio). Oggi apre il menu
  dello spazio vuoto della lista (Incolla, Nuova cartella…) e non cambia la selezione (`itemAt` dà -1, `menu.cpp`).
  Due strade: lasciarlo così (come il rettangolo e il trascinamento, che partono «come dallo spazio vuoto»), oppure
  nessun menu. Da scrivere in DESIGN §7, "Righe allineate", dopo la scelta.
- [ ] **Il confronto con una cartella mancante dice «manca» due volte** (prompt 146c, 19/12, dubbio). Una cartella
  che dall'altra parte non c'è mostra il messaggio «manca» nella colonna Nome (`render.cpp`) e, per ogni voce
  dell'altro lato, la riga vuota con «manca» nella colonna Stato. Due strade: tenere il messaggio (dice che è la
  cartella a mancare) o toglierlo col confronto acceso (lo dicono già le righe).
- [ ] **`C_FAINT` per «manca»** (prompt 146c, 19/12, dubbio). `docs/core/DESIGN.md` §2 dice che `C_FAINT` non va
  per un testo che porta un'informazione; «manca» la ripete l'altro lato («solo qui»), ma l'uso non è nell'elenco
  del DESIGN comune. Due strade: aggiungere l'uso alla riga di `C_FAINT` (su `dev-core`), oppure usare `C_DIM`.
- [ ] **`z-f-crash.txt` tiene solo l'ultimo crash e non dice quando** (prompt 140, 19/12, dubbio). 
  `crashFilter` (`app/z-f/main.cpp:12`) lo apre con `CREATE_ALWAYS`: ogni crash cancella quello di
  prima, e il file ha solo codice, indirizzo e modulo, senza data, PID né versione. In `build\` del
  progetto c'è un crash solo (10/12, 0xC0000005 in z-f-dev) e non si può sapere se ce ne siano stati altri.
  Due strade: scrivere in coda (`OPEN_ALWAYS` e posizione in fondo) con data e ora, PID e la versione
  (`ZF_TAG`), con un tetto di dimensione; oppure lasciarlo così (un crash è raro e il file serve a chi lo
  vede subito). Vale solo per i crash che passano dal filtro: uno stack overflow o un processo ucciso no.
  `prove\stabilita.py` ne tiene una copia ogni volta che cambia.
- [ ] **«Collega a…» con più di due riquadri: un clic sulla scheda di un altro riquadro lo collega e subito lo
  scioglie** (controllo del prompt 144, 19/12, dubbio). La scelta del riquadro da collegare si consuma con
  il primo riquadro che diventa attivo (`paneActivate` → `pairPicked`): un clic sul titolo di una scheda non
  attiva di quel riquadro lo attiva (collega, avviso «Riquadri collegati») e poi cambia la scheda, quindi
  `pairCheck` scioglie con «Riquadri scollegati: è cambiata la scheda». Due avvisi di fila e niente
  collegamento. Due strade: la scelta non si consuma con un clic sulla fila delle schede (solo sul contenuto
  del riquadro), oppure lo si lascia (è il comportamento coerente con «cambiare scheda scioglie»).
- [ ] **I glifi dei gruppi nella banda non hanno una scorciatoia** (controllo del prompt 143, 19/12, dubbio).
  ▯ ha Ctrl+B e i profili Ctrl+Shift+P, e il tooltip lo dice (DESIGN comune §8: ogni elemento
  interattivo ha il tooltip con la scorciatoia); ☆ e il monitor, a barra chiusa, aprono il menu di un
  gruppo e non hanno un tasto, quindi il tooltip dà solo il nome e «Clic per aprire…». Due strade: una
  scorciatoia per ognuno (voce di menu, `kShortcuts`, riga «Scorciatoia» nel tooltip), oppure si lascia
  così: il menu è per chi usa il mouse con la barra chiusa, e con la barra aperta ci sono già le voci.
- [ ] **La mappa dei posti costa qualche ns in più alle ricerche dei gruppi, anche senza confronto**
  (prompt 146a, 19/12, misurato). Con 2000 gruppi e 100.000 voci, senza mappa, `tableItemAlong` passa da
  6,9 a 9,1 ns, `tablePageStep` da 638 a 863 ns, `tableItemsInSpan` da 14,9 a 16,0 ns; senza gruppi
  nessuna differenza misurabile (1,10 ns). Causa probabile (deduzione, non provata): `Group` è passato da
  64 a 72 byte (`slot0`, `slots`), quindi la ricerca binaria tocca più righe di cache, più un controllo in
  `tableSlotted`. In un frame sono circa 100 ns (una cinquantina di righe), mai visibili. Due strade:
  tenere (consigliata: i due campi servono, e il costo c'è solo con migliaia di gruppi) oppure riportare
  `Group` a 64 byte (togliere un campo, per esempio `total` ricavandolo da `n` e `closed`) e rimisurare.
  Prova e misure: `prove\tabella-posti-prova.cpp` (intestazione del file per il confronto col codice di prima).
- [ ] **Esc su un file premuto e non trascinato: il cursore resta spostato** (controllo delle correzioni
  prima della 1.0.0-beta.15, 18/12, dubbio). Premuto sul nome di una voce non selezionata (il rettangolo
  armato, `mqCancel`), Esc prima del rilascio rimette selezione e cursore di prima. Premuto su icona o nome
  di una voce già selezionata (il trascinamento armato, `dragCancelArmed`), la selezione non cambia ma il
  cursore resta sulla voce premuta (`A.sel = r` alla pressione, `input.cpp`). Due strade:
  `dragCancelArmed` rimette anche il cursore di prima (come il rettangolo), oppure si lascia così (la
  selezione è già quella di prima) e il DESIGN §7, "Rettangolo", lo dice.
- [ ] **Il tasto Windows da solo chiude i menu del motore, non «Vai a»** (controllo delle correzioni prima
  della 1.0.0-beta.15, 18/12). `menuKey` (`core/menu.cpp`) salta da soli Maiusc, Ctrl e Alt, ma non Win:
  Win premuto con un menu aperto lo chiude. [z]f invece tratta Win come gli altri modificatori
  (`keyIsModifier`, `app.h`: «Vai a» in attesa resta). Due strade: una sola lista dei modificatori nel
  motore, usata dai menu e da «Vai a» (Win da solo non chiude un menu), oppure si lascia così e un
  commento in `menuKey` dice perché.
- [ ] **Il tasto Menu sull'icona vicino all'orologio apre il menu senza voce evidenziata** (controllo delle
  correzioni prima della 1.0.0-beta.15, 18/12). Il tasto Menu (o Maiusc+F10) sull'icona arriva come
  `WM_CONTEXTMENU`, come il destro, e `appTrayClick` lo riceve con `right`: il menu si apre senza la
  prima voce evidenziata, mentre Invio e Spazio la evidenziano. Due strade: conta come gesto della
  tastiera (prima voce evidenziata, DESIGN comune §7, «come ogni menu aperto dalla tastiera»), oppure
  vale come il destro e il DESIGN comune §7 lo scrive.

## Da correggere

- [ ] **Il confronto, la vista allineata: tre cose del riquadro che segue** (prompt 146b e 146c, 19/12, sicuro):
  - il riquadro che segue ha nell'intestazione i segni di ordine e filtro *suoi* (per esempio «Dimensione ↓»,
    visto nella foto `allineate-filtro`) mentre le righe seguono chi comanda: mostrare i segni di chi comanda
    (`tableHeadDraw`);
  - un clic su un titolo di gruppo del riquadro che segue cambia il suo `groupClosed`, che la vista allineata
    ignora: il gruppo deve chiudersi in chi comanda (e quindi nei due);
  - il titolo di un gruppo raggruppato per Stato nel riquadro che segue non ha il nome (si legge «· 40» e non
    «Solo qui · 40»; foto `gruppi-4-inizio`, prompt 146c): il nome del valore si ricava dalle voci del
    riquadro, e nel riquadro che segue il gruppo è fatto di posti senza voce.
- [ ] **Il confronto, il cursore che segue il cambio di riquadro: tre nit** (prompt 146c, 19/12;
  `cmpCursorFollow`, `app/z-f/compare.cpp`):
  - la distanza è solo sul posto: con un posto vuoto in fondo a un gruppo, a parità vince la voce successiva anche se
    è nel gruppo dopo (oltre l'intestazione); preferire una voce vicina dello stesso gruppo;
  - si muove solo `A.sel`, non `A.anchor`: Maiusc+freccia subito dopo il cambio di riquadro seleziona dall'ancora
    vecchia al cursore spostato;
  - la ricerca della voce più vicina è scritta a mano sul vettore dei posti: spostarla nel motore come
    `tableSlotNearest` (`core/table-rows.cpp`, su `dev-core`, con CLAUDE.md), usando anche `tableSlotOf`/`tableSlotItem`
    (e `cellAt` in `listmouse.cpp` ha un caso simile).
- [ ] **`prove\confronto-prova.py`: coordinate fisse e `rotella_in`** (prompt 146c, 19/12, dubbio). Le prove `gesti` e
  `gruppi` hanno le coordinate di una finestra a tutto schermo a 175% e non controllano la scala: con un'altra i
  clic cadono su altre righe e la prova passa lo stesso (le foto sono da guardare); mettere un `Ferma` se la scala
  o la finestra non sono quelle. `rotella_in` è `Prova.rotella` (`finestre-prova.py`, comune con [z]t) con un punto
  scelto: dare a `Prova.rotella` due parametri `fx, fy` nei due repository.
- [ ] **`prove\confronto-prova.py`: `porta_davanti` va portata in `Prova.davanti`** (prompt 146b, 19/12, sicuro).
  Con il PC fermo da ore Windows non lascia attivare la finestra di prova col solo Alt (`Prova.davanti`, in
  `prove\finestre-prova.py`, che deve restare uguale in [z]f e [z]t): la funzione locale (`AttachThreadInput` e
  `SetForegroundWindow`, solo a PC fermo) va messa lì come secondo tentativo, nei due repository, e tolta da qui.
- [ ] **Il confronto: una rilettura mostra per un attimo la vista normale** (prompt 146b, 19/12, probabile).
  Rileggendo una delle due cartelle `Listing::id` cambia e `cmpViewBuild` dà `false` finché non arriva il nuovo
  esito (`onCompare`): in quell'attimo `applyFilter` fa la vista normale, senza mappa. Se si vede come uno
  sfarfallio, tenere le righe vecchie per nome (`remapByName`) fino all'esito.
- [ ] **Il menu del filtro conta le voci, non le righe** (prompt 146b, 19/12, sicuro; `app/z-f/menu.cpp`,
  `tableValues`). Con il confronto i conteggi accanto ai valori (Tipo, Stato…) sono quelli delle voci del
  riquadro, non delle righe unite: la somma può non tornare con le righe mostrate.
- [ ] **Il confronto, tre nit del secondo `/code-review` del prompt 145** (`app/z-f/compare.cpp`):
  - `cmpCarry` guarda 32 voci avanti nella lista di prima: dopo più di 32 voci tolte di fila (una
    cancellazione di massa) le seguenti restano senza stato fino al risultato, e con il filtro «solo
    differenze» la vista si svuota per qualche frame (selezione e scorrimento persi). Da fare se capita:
    una tabella dei nomi (come `remapByName`) oltre la finestra;
  - `cmpMerge` abbina per nome minuscolo dentro un gruppo con la stessa chiave con un doppio ciclo,
    quadratico nel gruppo: migliaia di nomi che differiscono solo per maiuscole o accenti allungano il
    thread (che non blocca l'interfaccia). Da fare: ordinare il gruppo per nome minuscolo;
  - `cmpSnap` si fida di `PaneState::order` come ordine per nome quando l'ordinamento è Nome crescente
    e la lunghezza coincide: se un riordino rimandato lo lasciasse vecchio, l'unione sbaglierebbe senza
    dirlo (dubbio: non l'ho visto; `listReload` mette l'ordine della lettura, già ordinato). Da fare:
    una verifica a basso costo in `cmpRun` nelle build di sviluppo.

- [ ] **Il confronto copia le due liste sul thread UI a ogni rilettura, senza limite di frequenza**
  (`app/z-f/compare.cpp`, `cmpStart`, `/code-review` del prompt 145, nit). Con due cartelle grandi e
  occupate (Download con 100.000 voci per lato) ogni notifica dell'osservatore costa circa 2,5 ms sul
  thread UI (misurato) e avvia un thread. Non rompe niente, e la rilettura stessa è già raggruppata
  dall'osservatore (`WATCH_BATCH`); da fare, se serve: non partire se un calcolo è ancora in volo e
  rifarlo al suo arrivo. Il numero reale si guarda con F12, «confronto», in una cartella che cambia.

- [ ] **Con un indirizzo di rete che non risponde nella riga di comando la finestra compare dopo 21 s**
  (prompt 140, 19/12, misurato tre volte: 21,5 · 21,1 s e una terza nella prova breve;
  `prove\stabilita.py`, episodio «rete»: `z-f-dev.exe --new-window \\192.0.2.1\prova`, un indirizzo
  che non risponde). *Misurato:* il processo parte e la finestra non c'è per 21 s; poi c'è e risponde
  (WM_NULL 0,03–0,05 ms per i 10 s dopo). *Deduzione dal codice, non misurata dentro la chiamata:* è
  `resolveStartArg` (`app/z-f/main.cpp:69`), che chiede `GetFileAttributesW` sull'argomento prima di
  creare la finestra («qui il thread non serve ancora l'interfaccia») e su SMB aspetta il timeout.
  Vale per ogni percorso di rete che non risponde dato come argomento (un collegamento a un server
  spento, un `/select,`). Contro il principio 3 (CLAUDE.md: il thread dell'interfaccia non aspetta il
  disco) e il 6. Strada: la finestra compare subito col percorso come arriva e la domanda «è un file
  da selezionare?» si fa su un thread (o con un tetto di tempo), come le letture della lista.
- [ ] **Il DESIGN comune non nomina i glifi dei gruppi tra i pulsanti della cornice** (controllo del prompt
  143, 19/12; è di `dev-core`: da qui non si tocca). `docs/core/DESIGN.md` (§7, doppio clic: «su ⚙ ▯ ☆ ˅ ◨ e
  sul pulsante dei profili conta come un clic») elenca i pulsanti di [z]f; con i glifi della banda
  (☆ Preferiti, il monitor Questo PC, solo a barra chiusa) l'elenco va completato: il doppio clic su un
  glifo non fa niente di più di un clic (il secondo clic con il menu aperto è scartato).
- [ ] **Il caso `server` di `prove\aggiornamento-cartella.py` fallisce una volta su tre o quattro** (18/12,
  visto nel prompt 141): stato 5, nel registro «errore di rete (codice 12030)» durante il download, cioè la
  connessione chiusa dal server di prova (`prove\aggiornamenti-prova.py`) anche dopo il secondo tentativo
  di `httpGet` (`UPD_TRIES`). Il codice di rete non è stato toccato dal 141. Da vedere se è il server di
  prova (un thread solo, Connection: close) o il tentativo che non basta.
- [ ] **Chiudere l'ultima finestra durante il consenso dello scambio** (controllo del 141, 18/12, dubbio):
  `updSwapRun` è nel lotto di `IFileOperation` mentre il processo può uscire (`U.running` non frena
  l'uscita come `closePending` per `foRun`). Se esce dopo che `z-f.exe` è stato spostato e prima della
  copia, resta la copia di prima nella cartella dei dati e manca l'exe. Da vedere: far aspettare l'uscita
  finché lo scambio è in corso, o lasciare così (la finestra di consenso di Windows resta, e il lotto
  della shell di norma finisce da sé).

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
