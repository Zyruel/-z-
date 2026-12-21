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

Nessuna voce aperta: le undici del 21/12/2026 le ha decise Zyruel (sotto, in «Da correggere»; chi, quando e il motivo in `locale/scelte-design.md`).

## Da correggere

Decise da Zyruel il 21/12/2026 (i motivi sono proposti da Claude: le scelte consigliate le ha confermate senza un motivo suo, le altre le ha scelte lui):

- [ ] **Scelte del 21/12/2026 da fare nel codice: resta una, delle prove a schermo** (tre le ha fatte il 162, la quarta il 164:
  la chiusura lenta dopo una GPU persa di giorno non si riproduce, limite scritto in ARCHITETTURA, «Una chiusura lenta»; resta da
  provare di notte con lo schermo spento).
  (e) Una prova con un trascinamento vero del bordo (mouse vero) che dica se i 25–95 ms di `WM_SIZE`
  si sentono; poi si sceglie tra tenere (scrivere i valori in `/prova` §6) e `render()` senza vsync nel ciclo dei frame
  (`core/loop.cpp`).
- [ ] **`prove\finestre-prova.py` è cambiato in [z]f e deve restare uguale in [z]t** (162: `Prova.davanti`, `porta_davanti` portata lì). Una sessione di
  [z]t (`dev-zt`) copia il file dal ramo di [z]f; da qui non si tocca la copia di [z]t.
- [ ] **Scelte del 21/12/2026 da scrivere nei documenti: resta `/prova` §6** (il 162 ha scritto il resto in DESIGN §7 e §10). La
  skill `prova` è in `.claude/`, che una sessione figlia non cambia: i due messaggi lenti isolati della notte del 149 (`WM_PAINT`
  66 ms, `WM_APP_PREVIEW` 40 ms: se tornano, guardare cosa girava sul PC) vanno tra i valori che la skill dice normali; e
  `.claude/rules/z-f.md` («File di [z]f») dice eccezione `z-f.nuovo-<pid>.exe` e le copie `.old` di `updStage` (fuori da
  `saveDataAsync`, serve l'handle aperto). Le due modifiche le applica la sessione madre.

- [ ] **`prove\confronto-ordine-prova.py`: l'ordine per Data non viene mai applicato** (prova, trovato il 21/12 nelle prove a
  schermo del rilascio). Nel ciclo di `prova_ordine`, `clic(100, 500)` rende attivo il riquadro sinistro e poi `clic(726, 85)`
  cade sull'intestazione «Data modifica» del **destro**, non attivo: il primo clic su un riquadro non attivo lo attiva e basta
  (prompt 157), quindi l'ordine resta Dimensione e le foto `ordine-data-*.png` mostrano ancora «Dimensione ↓»: le righe
  «uguali» confrontano due foto con lo stesso ordine di prima e la prova passa senza provare niente su Data. Da correggere:
  attivare il riquadro dell'intestazione prima di cliccarla (come fa il clic su `(800, 500)` per il destro), o cliccare
  la Data del sinistro (x 212) e poi, dopo aver attivato il destro, quella del destro (x 726). Verificato a mano con
  `ord2.py` (messaggi, stessi riquadri attivati prima): per Nome, Data e Dimensione le righe sotto la prima sono identiche
  pixel per pixel se l'ordine si dà dal sinistro o dal destro, e l'ordine per Data è quello atteso (fff, ccc, eee, bbb, ddd,
  ggg, aaa). Nota per chi riprova: nel sinistro la colonna Data sta a x 208–250 e l'imbuto compare sulla sua parte destra
  al passaggio del mouse: un clic a x 230 apre il menu del filtro invece di ordinare.
- [ ] **Il confronto: due nit del controllo del 162** (`dirsize.cpp`, `compare.cpp`/`menu.cpp`). (a) `DS.keep` (per `dsTrim`) protegge
  solo le sottocartelle dell'attivo: i totali dell'altro lato, nella finestra del confronto, possono essere tolti dalla cache oltre
  `kDsCacheMax` (caso raro, solo con cache piena) e si rifanno al giro dopo. (b) `cmpCopyRight(&vertical)` e le voci «Copia ↓/↑»
  (`menu.cpp`) servivano ai riquadri uno sopra l'altro: la finestra del confronto ha sempre i due lati affiancati, quindi il ramo
  verticale è forse irraggiungibile (si può dividere una finestra del confronto? non verificato); se non lo è, si toglie.
- [ ] **«Chiudi» dal menu dell'icona, se l'icona non si toglie, apre una finestra completa solo per dirlo** (dubbio;
  `launcher.cpp`, `launcherAct` `LCH_QUIT`). Senza finestre di [z]f, `launcherNotice` lancia un processo con `--avviso=`:
  per questo avviso va meglio l'avviso a comparsa del motore (`popupNoticeShow`).
- [ ] **Documenti: `docs/core/DESIGN.md` (ramo `dev-core`)** (nit). §2 ha ancora la *Proposta* di `C_GRAPH_2` (decisa e costruita?);
  §8 dice le eccezioni alle scorciatoie dei menu: `M_CMP_WITH_SEL` («Confronta con…» sulla cartella selezionata) non ha
  scorciatoia, perché parte da un'altra cartella di Alt+C, e va scritto lì.
- [ ] **«Vai a» per il confronto: un limite** (`cmpFolderOk`, `gotoScopeOk`, `goto.cpp`). Una cartella vera chiamata `backup.zip` si
  rifiuta («Una cartella chiamata .zip non si confronta», scritto in DESIGN §7) perché `zipPathLike` guarda solo il nome:
  per accettarla servirebbe `Listing::zipLen` per le schede e per le sottocartelle proposte da «Vai a».

- [ ] **`appSettingsText` corregge a mano la riga `barra_laterale=`** (159, `settings.cpp`: `d.find(kSideKey)`
  e il carattere dopo; la lunghezza del nome non è più un numero fisso, il resto è rimasto). Funziona perché il motore scrive quella riga con il valore in un carattere solo; accoppia [z]f
  al formato di `sidebarSettingsText` (`core/sidebar.cpp`). Scenario: se il motore cambia la riga (due cifre, un
  nome), la finestra del confronto scrive il valore sbagliato nel file. Correzione: un richiamo del motore (un
  valore che `sidebarSettingsText` usa al posto di `UI.sidebar.visible`), nel ramo `dev-core`.

- [ ] **Memoria privata della finestra principale (notte del 149: +0,30 MB per giro): causa corretta e confermata, resta un
  residuo di circa 0,03 MB per giro** (prompt 159). Prova lunga con la build normale (1000 giri con tutte le operazioni, 2 h
  20 min, 43 campioni): pendenza dei soli giri multipli di 50 +0,034 MB per giro dal giro 50 (+0,030 dal 200), cioè un
  decimo di prima; la curva sale fino al giro 500 (136,6 MB) e dopo è quasi piatta: 142,7 al 700, 145,7 all'800, 145,6 al
  1000 (circa +0,018 MB per giro dal 500). I campioni «tempo» cadono sui picchi dei giri con 5000 file e non si
  confrontano con quelli ai giri tondi. Misurato prima della correzione (`stabilita.py --solo finestra`, 150–300 giri, un giro = una finestra aperta
  e chiusa senza toccarla): +0,15 MB per giro, uguale con `--gpu=warp` e `--gpu=hw`, quindi non è il driver; un
  contatore delle allocazioni di `operator new` per punto di chiamata (provvisorio, fuori dal repository) ha mostrato
  116 cartelle lette vive su 120 finestre chiuse: `Listing` di `A.cur` e delle schede (`listRun`) e dell'anteprima
  (`pvRun`), puntatori nudi che nessun distruttore liberava alla chiusura. Corretto in `panes.cpp` (`tabListsFree`,
  `pvFree`, da `panesFree`): con la correzione, stessa prova +0,01 MB per giro e allocazioni vive piatte; nel giro
  completo (tutte le operazioni) le allocazioni vive tra il giro 30 e il 69 salgono di 48 KB in tutto. Il residuo non
  è spiegato: o è la fine dell'assestamento (heap che si frammenta, cache delle miniature e delle icone), o è memoria che
  non passa da `new` (heap di sistema, texture, driver). Da fare, solo se serve: la stessa prova con 3000 giri
  (`python -I -X utf8 prove/stabilita.py --exe <copia di build\z-f-dev.exe> --giri 3000 --campione-giri 100 --episodio 0
  --senza-finale`, circa 7 ore) per vedere se dopo il giro 1000 la curva resta piatta; con 0,03 MB per giro una notte da
  8 ore (circa 3400 giri) cresce di 100 MB al massimo, contro oltre 1 GB di prima.
- [ ] **`handle-tipi.py`: l'analisi del file `--csv` e il confronto di due istantanee `--nomi` si fanno ancora a mano**
  (prompt 159, ritrovati tre volte con Python in linea: i salti del totale tra due campioni, i tipi che crescono tra due
  finestre di tempo, i nomi in più tra due istantanee). Da fare: `--salti N` (stampa i campioni dove il totale cambia di
  almeno N) e `--confronta a.txt b.txt` (nomi in più o in meno per tipo).
- [ ] **`nome.z-nuovo` resta se il processo muore tra la copia accanto e il cambio di nome** (resto della voce sulla
  sostituzione senza Cestino, prompt 147 e 157). `runSync` (`fileops.cpp`) copia la nuova accanto alla vecchia con
  `syncTempName`; se [z]f finisce (crash, spegnimento) prima del `MoveFileExW`, il temporaneo resta nella cartella e
  nessuno lo ripulisce (compare come «solo qui» nel confronto). Da fare: toglierlo all'apertura della cartella, o
  scriverlo come limite.
- [ ] **Due finestre chiuse insieme durante lo scambio dell'exe escono tutte e due, e il consenso può perdere la sua
  finestra** (controllo del 158; `fileops.cpp`, `closeBusy`, `winsLast`, `main.cpp` `g_winsOpen`). (a) Con due
  finestre visibili e lo scambio in corso, «Chiudi tutte le finestre» dalla barra delle applicazioni manda due `WM_CLOSE`
  a due thread: `winsLast()` guarda `g_winsOpen`, che scende solo nel `WM_DESTROY` (`winsClosing`), quindi se il secondo
  `WM_CLOSE` arriva prima del `WM_DESTROY` del primo vede ancora 2 e nessuna delle due aspetta: il processo esce a scambio
  in corso. Lo stesso per due finestre nascoste in attesa di operazioni sui file che finiscono insieme (`closeIfIdle`). La
  decisione «sono l'ultima» e il decremento non sono un'operazione sola. Da fare, se serve: un contatore di finestre che
  stanno uscendo (`g_winsLeaving`, preso con `InterlockedIncrement` al momento di decidere di non aspettare e rilasciato dopo
  `winsClosing`), e un flag per finestra; non fatto nella revisione perché tocca il conteggio da cui dipende la
  sessione (`sessionLeave`) e non si può provare con due thread veri qui. (b) La finestra proprietaria del consenso di
  Windows (`updAdminStart`, `j->owner = UI.hwnd`) può essere chiusa subito se non è l'ultima: il consenso resta senza
  proprietario, ma Windows lo mostra lo stesso (non provato col consenso vero); l'esito, se la finestra non c'è più,
  passa da `updOrphan` e `updSwapEnded` richiama chi aspetta (letto nel codice, non provato).

- [ ] **Un lotto di esiti rifà la vista durante un gesto, se la vista dipende dallo Stato** (controllo del prompt 148,
  dubbio; `onCmpDeep`). Ora `onCmpDeep` rifà la vista solo con ordinamento, gruppo o filtro per Stato
  (`cmpViewUsesState`): negli altri casi solo `A.dirty`, e la prova `contenuto-grande ordina` lo mostra giusto.
  Resta il caso con l'ordine per Stato e un gesto in corso (rettangolo, trascinamento): ogni lotto (100 ms)
  riordina e le voci si muovono sotto il mouse. Da provare con una visita lunga; se serve, tenere il lotto finché
  il gesto dura.
- [ ] **Copia → e Copia ←: la cartella di arrivo creata dalla copia resta, vuota, dopo Ctrl+Z** (prompt 147, 19/12; documentata
  in DESIGN §7 dal 162, che la tiene com'è: resta l'idea di toglierla). Quando la cartella di fronte «manca» la crea `runSync`
  (`dirsCreate`) e non è nell'operazione d'annullamento, perché potrebbe aver preso altro nel frattempo. Registrarla come
  `IF_EMPTYOK` non basta: `runInvert` toglie gli `IK_CREATED` in un lotto solo, dopo il ciclo, e a quel punto la cartella non è
  ancora vuota (i file sono ancora dentro: `RemoveDirectoryW` fallisce e la cartella finirebbe nel lotto del Cestino insieme ai
  suoi file); serve un terzo passaggio dopo il lotto, e per Ctrl+Y l'ordine inverso (la cartella prima dei file: `placeFree`).
  Si fa insieme a un lavoro sull'annullamento. Anche le cartelle madri create da `dirsCreate` sono nella stessa condizione.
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
- [ ] **`prove\confronto-prova.py`: le prove con coordinate fisse si fermano finché non sono rimisurate nella finestra del confronto**
  (162; `COORDINATE` in `confronto-prova.py`: `menu`, `allineate`, `misura-vista`, `misura-filtro-stato`, `seguente`, `cursore`,
  `gesti`, `gruppi`, `copia-differenze`, `contenuto-grande`). Le coordinate sono di una finestra con la barra laterale, due
  schede e senza la colonna di mezzo (larga 2552 px a 96 DPI); la finestra del confronto nasce senza barra laterale, né
  schede, con la colonna di mezzo (`CMP_COL_W`): le colonne e le righe cadono altrove (le righe di `confronto-messaggi-prova.py`
  sono state rimisurate: 984×672 a 96 DPI). Da fare in una sessione di prove a schermo: misurare con una foto, aggiornare le
  coordinate, poi `ZF_COORDINATE_RIMISURATE=1` (o togliere il nome da `COORDINATE`).
- [ ] **`Prova.davanti`: la stessa modifica in [z]t** (prompt 146b, 162). In [z]f `Prova.davanti` (`prove\finestre-prova.py`) ora
  va davanti senza tasti (`_davanti_senza_tasti`: `AttachThreadInput` e `SetForegroundWindow`, solo a PC fermo da `LIBERO_S`)
  quando davanti non c'è una finestra della prova; `finestre-prova.py` deve restare uguale in [z]f e [z]t: la stessa modifica
  nel repository di [z]t.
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

- [ ] **«Solo a sinistra» e «Solo a destra»: due casi di bordo** (21/12/2026, `/controllo` della modifica; `compare.cpp`
  `CmpRows::first`, `columns.cpp` `FileRows::bucket`). (a) `first` si legge alla costruzione, le etichette di
  `colValueLabel` a ogni disegno: se i due riquadri cambiassero posto con un filtro o un gruppo per Stato attivo, i titoli
  seguirebbero il posto nuovo e le righe no, finché la vista non si rifà per un altro motivo. Nella finestra del confronto
  la disposizione è fissa (da verificare che nessun gesto la cambi). (b) Col confronto acceso ma le righe non valide
  (`cmpViewBuild` ritorna false: righe in calcolo, liste cambiate) la vista ripiega sulle voci del riquadro, che non sanno
  il lato: dà sempre la chiave 2, e un filtro su «Solo a destra» dà una lista vuota per qualche fotogramma. Strada: invalidare
  la vista al cambio di disposizione; nel ripiego tenere il filtro dello Stato com'era (o confrontare con `cmpFirstSide`).
  Provate a messaggi: `prove\confronto-filtro-prova.py` (menu, filtro, gruppi), non le due cose di sopra né i riquadri uno
  sull'altro («Solo sopra» e «Solo sotto»).
