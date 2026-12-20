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

Quelle del ciclo del 19/12 le ha decise Zyruel il 20/12/2026: ciò che si cambia è in «Da correggere», le scelte «tenere
così» e il loro motivo sono in `DESIGN.md` §10, «Decisioni del 20/12/2026», le strade non scelte in `idee.md`. Nuove,
trovate nel prompt 157:

- [ ] **Canc su un file di rete elimina per sempre senza chiedere** (trovato nel 157, non toccato: fuori dal prompt; è
  una correzione di una riga che cambia il comportamento di Elimina, quindi la scelta è di Zyruel). `recycleFlags`
  (`fileops.cpp`) mette `FOF_NOCONFIRMATION` quando in Windows la conferma dell'eliminazione è spenta (il valore di
  norma), e con quel flag la shell non avvisa più nemmeno quando elimina per sempre: provato il 20/12/2026 con
  `\\localhost\c$`, Canc su un file dà nessuna finestra e il file sparisce (Explorer chiede «Rimuovere in modo
  definitivo il file?»). Stessa cosa per un file troppo grande per il Cestino. Strada: togliere `FOF_NOCONFIRMATION`
  e la lettura di `SHGetSetSettings` (la conferma del Cestino la decide già la shell con l'impostazione di Windows,
  provato: nessuna finestra con la conferma spenta); l'altra è tenere com'è, e scriverlo nel DESIGN. Prova:
  `prove\confronto-messaggi-prova.py rete-elimina no`.
- [ ] **Il primo clic come sola attivazione: e il destro, il centrale, i tasti laterali?** (157). La decisione dice «il
  primo clic»; ho fatto solo il sinistro (`WM_LBUTTONDOWN`, `input.cpp`), perché il destro apre il menu della voce sotto
  il mouse e un destro che attiva soltanto sarebbe un gesto perso. Resta però lo stesso difetto del sinistro: con
  ordini diversi nei due riquadri e il confronto acceso il destro attiva, le righe si rifanno, e il menu è quello di
  un'altra voce. Strade: (a) lasciare così; (b) il destro attiva e apre il menu sulla voce che stava sotto prima del
  riordino; (c) il destro attiva e basta, come il sinistro (due destri per un menu).
- [ ] **La conferma «Sposta nel Cestino?» di Windows compare anche per Copia → e ←, se l'utente l'ha accesa** (157).
  Per far chiedere «eliminare definitivamente?» la sostituzione non può più passare `FOF_NOCONFIRMATION`
  (`foRun`, `stepOfCommand`), quindi con l'impostazione di Windows «Visualizza conferma eliminazione» accesa la shell chiede
  anche per ogni sostituzione che va nel Cestino. Con l'impostazione spenta (il valore di norma, quello del PC di prova)
  nessuna finestra. Strade: (a) tenere così: la scelta è quella dell'utente in Windows, come per ogni Elimina;
  (b) pagare con un controllo prima: dove l'impostazione è accesa, la sostituzione locale passa un `foRun` col flag e
  il rischio «troppo grande» resta senza avviso. Consiglio (a).
- [ ] **Il bordo di una colonna in un riquadro non attivo: attivazione o presa?** (controllo del 157). Il bordo
  dell'anteprima del riquadro appena attivato vale subito (è un gesto), il bordo tra due colonne (`colBorderAt`,
  intestazione) no: il primo clic attiva e basta, e la presa serve un secondo clic. DESIGN §7 dice «tranne la presa di
  un bordo». Strade: (a) tenere così, una regola sola per l'intestazione (consiglio); (b) anche la presa di colonna
  vale subito, e §7 lo scrive.

## Da correggere

I motivi qui sotto sono stati proposti da Claude e scelti da Zyruel tra le ragioni offerte, non scritti con parole sue. Il
lavoro del motore è nel prompt 156 (`dev-core`), quello di [z]f nel 157 (`dev-zf`).

- [ ] **Chiudere l'ultima finestra durante lo scambio dell'exe: aspettarlo** (controllo del 141; deciso da Zyruel il
  20/12/2026, motivo: «il danno è un programma che non parte più, e il costo è un controllo all'uscita»). Oggi
  `updSwapRun` (`core/update.cpp`) gira su un thread e `closeDeferred` (`fileops.cpp`) guarda solo `UH` e il menu della
  shell, non `U.running`: se il processo esce tra lo spostamento di `z-f.exe` e la copia, l'exe manca. Il motore dà
  una domanda «lo scambio è in corso?» (156), `closeDeferred` la usa come per le operazioni sui file (157).
- [ ] **Dopo un clic di sola attivazione la tastiera dell'anteprima resta com'era se il clic cade sull'intestazione o
  sulla barra in fondo** (controllo del 157, nit). `WM_LBUTTONDOWN` (`input.cpp`) assegna `PV.keys` solo per i clic
  tra `listTop` e `listTop + listH`; il vecchio codice lo assegnava per ogni clic nella lista. Le stesse tre righe
  (`pvPaneAt || pvTextAt` / area della lista) sono ripetute in `WM_RBUTTONDOWN`: una funzione sola.
- [ ] **«N non sostituiti» conta anche le voci non fatte per altro motivo, quando c'è un «No»** (controllo del 157, nit).
  In `runSync` (`fileops.cpp`) con `abort2` ogni voce non riuscita finisce in `syncKept` anche se il motivo era la
  voce sparita o un file in uso; senza «No» finisce in `fails`. Servirebbe l'esito per elemento dalla shell
  (`foRun` dà solo `aborted` per tutta l'operazione).
- [ ] **`nome.z-nuovo` resta se il processo muore tra la copia accanto e il cambio di nome** (resto della voce sulla
  sostituzione senza Cestino, prompt 147 e 157). `runSync` (`fileops.cpp`) copia la nuova accanto alla vecchia con
  `syncTempName`; se [z]f finisce (crash, spegnimento) prima del `MoveFileExW`, il temporaneo resta nella cartella e
  nessuno lo ripulisce (compare come «solo qui» nel confronto). Da fare: toglierlo all'apertura della cartella, o
  scriverlo come limite.
- [ ] **Esc su un file premuto, dopo una ricarica della cartella: ritrovare la voce per nome** (controllo del 152; deciso
  da Zyruel il 20/12/2026, motivo: «un comportamento solo»). `dragCursorTo` (`drag.cpp`) ricorda la voce per
  `Listing::id`, che una ricarica cambia: ricordare il nome e ritrovarlo, come `listReload` (`curEntry`) e il clic
  rimandato (`DD.deferEntry`). Poi il DESIGN §7, «Rettangolo», non dice più «se la cartella non è stata ricaricata».
- [ ] **`z-f-crash.txt`: scrivere in coda con data, ora, PID e versione** (prompt 140; deciso da Zyruel il 20/12/2026,
  motivo: «la notte di prova cerca i crash»). `crashFilter` (`app/z-f/main.cpp`) usa `OPEN_ALWAYS` e scrive in fondo, con un
  tetto di dimensione; `prove\stabilita.py` (che ne tiene una copia ogni volta che cambia) si adegua.
- [ ] **«Collega a…» con più di due riquadri: la scelta non si consuma col clic sulla fila delle schede** (controllo del
  144; deciso da Zyruel il 20/12/2026, motivo: «il risultato attuale non serve»). `pairPicked` (`pair.cpp`, chiamata da
  `paneActivate`): un clic sul titolo di una scheda cambia scheda e non collega; solo il contenuto del riquadro sì.

- [ ] **Un esito ricordato può rientrare in `g_cmpV` dopo `cmpVerdictsClear`** (revisione del 155, nit; `comparefs.cpp`,
  `cmpVerdictPut`). Il confronto si spegne (`cmpOff`: nuova generazione) mentre un thread di `cmpDeepRun` o `cmpParallel`
  sta ancora leggendo: un file finito dopo lo svuotamento mette il suo esito, e a confronto spento restano al più quelli
  dei file in volo (otto thread, qualche decina di byte l'uno) fino al prossimo confronto. Innocuo (limitato da
  `CMP_VERDICT_MAX`, e corretto: la chiave porta dimensioni e date). Se serve: `cmpVerdictPut` non scrive se il conto
  `g_cmpOnWins` è 0 (oggi in `compare.cpp`, dopo `comparefs.cpp`: andrebbe dichiarato prima).

- [ ] **`cmpParallel`: un gruppo di thread nuovo ogni 128 file, e la lettura di chi chiama non si annulla**
  (controllo del prompt 148; `comparefs.cpp`). L'attesa guarda ora `stop()` ogni `CMP_WAIT_MS` e annulla le letture
  dei thread che ha creato (`CancelSynchronousIo`), ma restano fino a 7 thread nuovi, con 2 MB ognuno, a ogni gruppo
  di `CMP_DEEP_GROUP_N` file, e la coppia che legge il thread chiamante finisce prima di accorgersi dello stop.
  Correzione, se serve: un gruppo di thread che vive quanto `cmpDeepRun`. L'eccezione alla regola di `workStart` è
  scritta in ARCHITETTURA e nella lista di `/controllo` (`.claude/skills/controllo`: vedi il resoconto).
- [ ] **`runSync` rilegge due file della stessa dimensione, e la rilettura non si annulla** (ricontrollo del prompt
  148; `fileops.cpp`). Se l'esito non è ricordato (esito tolto o `CMP_VERDICT_MAX` superato) la rilegge con uno
  `stop` che non ferma mai (`FileJob` non ha un flag di annullamento): due file da alcuni GB non si annullano a
  metà. Correzione: il flag di annullamento del lavoro, se `FileJob` ne ha uno (da vedere con la copia, `foRun`).
- [ ] **Un lotto di esiti rifà la vista durante un gesto, se la vista dipende dallo Stato** (controllo del prompt 148,
  dubbio; `onCmpDeep`). Ora `onCmpDeep` rifà la vista solo con ordinamento, gruppo o filtro per Stato
  (`cmpViewUsesState`): negli altri casi solo `A.dirty`, e la prova `contenuto-grande ordina` lo mostra giusto.
  Resta il caso con l'ordine per Stato e un gesto in corso (rettangolo, trascinamento): ogni lotto (100 ms)
  riordina e le voci si muovono sotto il mouse. Da provare con una visita lunga; se serve, tenere il lotto finché
  il gesto dura.
- [ ] **Copia → e Copia ←: la cartella di arrivo creata dalla copia resta, vuota, dopo Ctrl+Z** (prompt 147,
  19/12; rivista il 19/12: non si corregge nel 147, nessun dato in gioco). Quando la cartella di fronte «manca» la
  crea `runSync` (`dirsCreate`) e non è nell'operazione d'annullamento, perché potrebbe aver preso altro nel
  frattempo; dopo Ctrl+Z resta una cartella vuota. Registrarla come `IF_EMPTYOK` non basta: `runInvert` toglie
  gli `IK_CREATED` in un lotto solo, dopo il ciclo, e a quel punto la cartella non è ancora vuota (i file sono
  ancora dentro: `RemoveDirectoryW` fallisce e la cartella finirebbe nel lotto del Cestino insieme ai suoi file);
  serve un terzo passaggio dopo il lotto, e per Ctrl+Y l'ordine inverso (la cartella prima dei file, che
  altrimenti non hanno dove tornare: `placeFree`). Si fa insieme a un lavoro sull'annullamento, non qui.
  Anche le cartelle madri create da `dirsCreate` (se ne manca più d'una) sono nella stessa condizione.
- [ ] **Avvisi di Copia → e Copia ← troncati nei riquadri stretti** (prompt 147, 19/12, nit). Il testo di
  `syncNotice` («Niente da co…») si taglia quando la barra del riquadro di partenza è corta; la durata è quella di
  sempre (2,5 s) e a riquadri larghi si legge intero (provato il 19/12 a 2536 px: «4 elementi copiati in b (2
  sostituiti); 2 già uguali; conflitto: …»). La barra e il troncamento sono del motore (`core/notice.h`,
  `drawNotice`): da qui non si cambia. Strade: lasciare; o far durare di più un avviso troncato (motore, `dev-core`).
- [ ] **Il confronto, il cursore che segue il cambio di riquadro: un nit** (prompt 146c, 19/12;
  `cmpCursorFollow`, `app/z-f/compare.cpp`; gli altri due, il gruppo a parità di distanza e `A.anchor`, sono
  corretti nel prompt 153):
  - la ricerca della voce più vicina è scritta a mano sul vettore dei posti: spostarla nel motore come
    `tableSlotNearest` (`core/table-rows.cpp`, su `dev-core`, con CLAUDE.md), usando anche `tableSlotOf`/`tableSlotItem`
    (e `cellAt` in `listmouse.cpp` ha un caso simile).
- [ ] **`prove\confronto-prova.py`: `rotella_in`** (prompt 146c, 19/12, dubbio; le coordinate fisse di `gesti` e
  `gruppi` ora fermano la prova, prompt 155: le coordinate sono di una finestra larga 2552 px a 96 DPI, non a
  175% come scrivevano i commenti). `rotella_in` è `Prova.rotella` (`finestre-prova.py`, comune con [z]t) con un punto
  scelto: dare a `Prova.rotella` due parametri `fx, fy` nei due repository.
- [ ] **`prove\confronto-prova.py`: le altre prove con coordinate fisse non hanno la guardia di `gesti` e `gruppi`**
  (revisione del 155, probabile). `seguente`, `cursore`, `menu`, `allineate`, `contenuto`, `differenze`, `copia-differenze` e
  altre scrivono nei commenti «tutto schermo a 175%, foto di 2552 px»: per `gesti` e `gruppi` il 155 ha misurato che le
  coordinate sono di una finestra larga 2552 px a 96 DPI, e per le altre non è stato rimisurato. Da fare: misurare, correggere i
  commenti e dare a `ferma_se_altre_coordinate` il nome della prova (oggi lo fanno solo le due).
- [ ] **`cmpVerdictDrop` cancella sotto il lock esclusivo** (revisione del 155, dubbio; `comparefs.cpp`). `runSync` toglie
  le chiavi di tutte le coppie copiate in un solo giro di `erase`: con decine di migliaia di file un `cmpVerdictsClear` dal
  thread UI (confronto spento nello stesso istante) aspetterebbe il lock per quel tempo (non misurato). Se serve:
  `extract` sotto lock e liberare fuori, come `cmpVerdictPut`.
- [ ] **Nessuna prova osserva il conto `g_cmpOnWins`** (revisione del 155). Il conto delle finestre
  col confronto acceso non è osservabile dal di fuori: la correzione di `pairMake` (spegne il confronto di un collegamento
  che si sostituisce, 3 o più riquadri) è provata solo con la lettura del codice e la compilazione. Una voce in F12 o una riga di
  `hitchLog` in `ZF_DEV` quando il conto scende sotto zero la renderebbe provabile.
- [ ] **`prove\confronto-prova.py`: `porta_davanti` va portata in `Prova.davanti`** (prompt 146b, 19/12, sicuro).
  Con il PC fermo da ore Windows non lascia attivare la finestra di prova col solo Alt (`Prova.davanti`, in
  `prove\finestre-prova.py`, che deve restare uguale in [z]f e [z]t): la funzione locale (`AttachThreadInput` e
  `SetForegroundWindow`, solo a PC fermo) va messa lì come secondo tentativo, nei due repository, e tolta da qui.
- [ ] **Il confronto, un nit del secondo `/code-review` del prompt 145** (`app/z-f/compare.cpp`; gli altri due,
  `cmpMerge` quadratico e la verifica dell'ordine di `cmpSnap`, sono corretti nel prompt 155):
  - `cmpCarry` guarda 32 voci avanti nella lista di prima: dopo più di 32 voci tolte di fila (una
    cancellazione di massa) le seguenti restano senza stato fino al risultato, e con il filtro «solo
    differenze» la vista si svuota per qualche frame (selezione e scorrimento persi). Le righe unite
    (`cmpCarryRows`) in quel caso cadono come prima (vista normale fino al risultato: se tra le due
    letture ne sono cambiate più di 32 da entrambe le parti). Da fare se capita: una tabella dei nomi
    (come `remapByName`) oltre la finestra, per lo stato e per le righe.

- [ ] **Il confronto copia le due liste sul thread UI a ogni rilettura, senza limite di frequenza**
  (`app/z-f/compare.cpp`, `cmpStart`, `/code-review` del prompt 145, nit). Con due cartelle grandi e
  occupate (Download con 100.000 voci per lato) ogni notifica dell'osservatore costa circa 2,5 ms sul
  thread UI (misurato) e avvia un thread. Non rompe niente, e la rilettura stessa è già raggruppata
  dall'osservatore (`WATCH_BATCH`); da fare, se serve: non partire se un calcolo è ancora in volo e
  rifarlo al suo arrivo. Il numero reale si guarda con F12, «confronto», in una cartella che cambia.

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

- [ ] **`fileGet` ripete i codici di rete di `netDown` (`app/z-f/app.cpp`) e ne lascia fuori alcuni** (revisione
  del prompt 151, 19/12, dubbio): `netDown` elenca gli stessi `ERROR_NETWORK_UNREACHABLE`, `ERROR_HOST_UNREACHABLE`,
  `ERROR_BAD_NETPATH` e il motore non può chiamarlo; mancano in `fileGet` `ERROR_SEM_TIMEOUT`,
  `ERROR_NETNAME_DELETED`, `ERROR_NO_NETWORK`, `ERROR_CONNECTION_UNAVAIL`, che per un server spento danno «non si
  legge (codice N)». Inoltre la soglia `UPD_NET_SLOW_MS` (5 s) presume che un nome sbagliato dia
  `ERROR_BAD_NETPATH` subito: su questo PC sì (2–30 ms per tre nomi), in una rete con una risoluzione lenta
  (NetBIOS) un nome sbagliato oltre 5 s direbbe «non risponde». Strada: un solo elenco in `core/` usato da tutti e due.

- [ ] **`saveFailLog`: una scrittura saltata non azzera la riga** (`/code-review` del prompt 150, nit; è la
  regola chiesta: una riga per nome finché l'esito non cambia). La riga si azzera solo con una scrittura
  riuscita. Scenario: `profili.txt` fallisce per disco pieno (una riga), poi una scrittura è saltata
  (`make` mette `write` a `false`, nessuna modifica in attesa), poi fallisce di nuovo con lo stesso codice: nessuna
  seconda riga, e il registro sembra dire che il secondo fallimento non c'è stato. Strada: azzerare la riga
  anche per una scrittura saltata, o lasciare e dirlo in ARCHITETTURA (già dice «torna dopo una scrittura
  riuscita»).
