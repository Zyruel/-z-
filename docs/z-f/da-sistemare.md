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

- [ ] **`trayStart` torna `true` con il mutex di un `trayRun` che nasce e non crea la finestra** (`core/tray.cpp`,
  prompt 151, 19/12; il prompt lasciava la scelta a chi lo eseguiva, qui scelto da Claude: nota, non confermato).
  Scenario: il launcher (`trayRun`) ha preso il mutex e la sua classe o finestra falliscono (già nel registro del
  suo processo) e chiude il mutex; `trayStart` di [z]f, in quel millisecondo, ha visto il mutex preso e ha
  detto `true` senza fare un'icona: niente icona fino alla chiamata dopo di `trayStart`. Due strade: lasciare la
  nota (consigliata: la finestra nasce in millisecondi e non nasce quasi mai, e un nuovo tentativo costa un thread
  che aspetta a ogni chiamata) oppure un nuovo tentativo dopo qualche decimo di secondo, se `trayFind` non
  trova la finestra.

## Da correggere

- [ ] **Esc su un file premuto e non trascinato: il cursore resta spostato** (controllo delle correzioni
  prima della 1.0.0-beta.15, 18/12; deciso da Zyruel il 19/12/2026, motivo: un solo comportamento per Esc,
  come il rettangolo; prompt 152). Premuto su icona o nome di una voce già selezionata (il trascinamento
  armato, `dragCancelArmed`), la selezione non cambia ma il cursore resta sulla voce premuta (`A.sel = r` alla
  pressione, `input.cpp`); il rettangolo (`mqCancel`) rimette selezione e cursore. Da fare: `dragCancelArmed`
  rimette anche il cursore di prima. Strada non scelta in `idee.md`.
- [ ] **Il tasto Windows da solo chiude i menu del motore, non «Vai a»** (controllo delle correzioni prima
  della 1.0.0-beta.15, 18/12; deciso da Zyruel il 19/12/2026, motivo: una cosa in un posto solo; prompt 150 per
  il motore e 152 per [z]f). `menuKey` (`core/menu.cpp`) salta da soli Maiusc, Ctrl e Alt, ma non Win; [z]f
  tratta Win come gli altri modificatori (`keyIsModifier`, `app.h`). Da fare: una sola lista dei modificatori
  nel motore, usata dai menu e da «Vai a». Strada non scelta in `idee.md`.
- [ ] **Il tasto Menu sull'icona vicino all'orologio apre il menu senza voce evidenziata** (controllo delle
  correzioni prima della 1.0.0-beta.15, 18/12; deciso da Zyruel il 19/12/2026, motivo: il DESIGN comune §7 dice
  già «come ogni menu aperto dalla tastiera»; prompt 151). Il tasto Menu (o Maiusc+F10) arriva come
  `WM_CONTEXTMENU`, come il destro, e `appTrayClick` lo riceve con `right`. Da fare: distinguere il gesto della
  tastiera e evidenziare la prima voce. Strada non scelta in `idee.md`.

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
