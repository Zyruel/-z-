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

- [ ] **`trayStart` torna `true` con il mutex di un `trayRun` che nasce e non crea la finestra** (`core/tray.cpp`,
  prompt 151, 19/12; il prompt lasciava la scelta a chi lo eseguiva, qui scelto da Claude: nota, non confermato).
  Scenario: il launcher (`trayRun`) ha preso il mutex e la sua classe o finestra falliscono (già nel registro del
  suo processo) e chiude il mutex; `trayStart` di [z]f, in quel millisecondo, ha visto il mutex preso e ha
  detto `true` senza fare un'icona: niente icona fino alla chiamata dopo di `trayStart`. Due strade: lasciare la
  nota (consigliata: la finestra nasce in millisecondi e non nasce quasi mai, e un nuovo tentativo costa un thread
  che aspetta a ogni chiamata) oppure un nuovo tentativo dopo qualche decimo di secondo, se `trayFind` non
  trova la finestra.

## Da correggere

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

- [ ] **Commenti stantii sul `trayQuit` del motore** (prompt 151, 19/12, sicuro): dopo l'unione di `dev-core`
  `trayQuit` aspetta che la finestra sparisca e il mutex si liberi, non l'uscita del processo, e il tasto Menu
  è un gesto della tastiera come Invio e Spazio. Da aggiornare su `dev-zf` (i numeri di riga cambiano, si
  cerca il testo): in `app/z-f/launcher.cpp` il commento di `iconStart` («massimo ui::TRAY_WAIT_MS): l'opzione
  si libera solo dopo»), `iconStop` («aspetta l'uscita del processo, che libera il mutex»), la riga di
  `launcherMenuRun` («Invio o Spazio sull'icona») e il commento di `appTrayClick`; in `app/z-f/app.h` quello di
  `iconStop` («e aspetta che finisca»). La skill `/controllo` è già aggiornata (`4da5d98`, su `dev`).

- [ ] **`trayQuit` torna `false` anche quando la finestra dell'icona rifiuta il messaggio (UIPI), e `iconStop` lo
  ignora** (revisione del prompt 151, 19/12, dubbio): con un'icona accesa da un processo elevato di una versione
  senza il filtro, «Toglila» non fa niente e non dice niente (prima era uguale, aspettando 3 s). Da guardare su
  `dev-zf` dopo l'unione: `iconStop` può dare un avviso (DESIGN comune §7, «Avvisi») se `trayQuit` torna `false`
  e `trayFind` trova ancora la finestra.

- [ ] **`fileGet` ripete i codici di rete di `netDown` (`app/z-f/app.cpp`) e ne lascia fuori alcuni** (revisione
  del prompt 151, 19/12, dubbio): `netDown` elenca gli stessi `ERROR_NETWORK_UNREACHABLE`, `ERROR_HOST_UNREACHABLE`,
  `ERROR_BAD_NETPATH` e il motore non può chiamarlo; mancano in `fileGet` `ERROR_SEM_TIMEOUT`,
  `ERROR_NETNAME_DELETED`, `ERROR_NO_NETWORK`, `ERROR_CONNECTION_UNAVAIL`, che per un server spento danno «non si
  legge (codice N)». Inoltre la soglia `UPD_NET_SLOW_MS` (5 s) presume che un nome sbagliato dia
  `ERROR_BAD_NETPATH` subito: su questo PC sì (2–30 ms per tre nomi), in una rete con una risoluzione lenta
  (NetBIOS) un nome sbagliato oltre 5 s direbbe «non risponde». Strada: un solo elenco in `core/` usato da tutti e due.

- [ ] **Skill `/controllo`: `trayThread` e l'attesa di `trayStop` non sono tra le eccezioni** (`.claude/skills/
  controllo/SKILL.md`, righe dell'elenco «thread che vivono quanto qualcosa» e delle eccezioni scritte;
  controllo del prompt 134, in `.claude/` della cartella principale): ogni controllo li segnala di nuovo,
  come `popupNoticeThread`. Aggiungere i tre nomi con una riga di motivo ciascuno.

- [ ] **`sidebarLayout` rifà l'hover di ⚙ da un punto che può essere vecchio** (`/code-review` del prompt
  150, nit; il limite è scritto nel commento di `sidebarLayout`). `Sidebar::optsX`/`optsY` si aggiornano solo
  quando l'app chiama `sidebarOptionsHover`; con un menu, le opzioni o «Vai a» aperti l'app non la chiama
  (`optionsMouseMove` esce prima, `hoverFollowList` in [z]f no). Scenario: il mouse sta su ⚙, si apre un menu,
  il mouse si sposta, la finestra cambia altezza: ⚙ si accende dove cade il vecchio punto, fino al
  movimento successivo. Strada: l'app dà `sidebarOptionsHover(-1, 0)` quando smette di seguire il mouse
  (come `hoverClear`), oppure il motore controlla `GetCursorPos`; si decide nel 152, che guarda anche il
  doppione in `hoverFollowList`.

- [ ] **`saveFailLog`: una scrittura saltata non azzera la riga** (`/code-review` del prompt 150, nit; è la
  regola chiesta: una riga per nome finché l'esito non cambia). La riga si azzera solo con una scrittura
  riuscita. Scenario: `profili.txt` fallisce per disco pieno (una riga), poi una scrittura è saltata
  (`make` mette `write` a `false`, nessuna modifica in attesa), poi fallisce di nuovo con lo stesso codice: nessuna
  seconda riga, e il registro sembra dire che il secondo fallimento non c'è stato. Strada: azzerare la riga
  anche per una scrittura saltata, o lasciare e dirlo in ARCHITETTURA (già dice «torna dopo una scrittura
  riuscita»).
