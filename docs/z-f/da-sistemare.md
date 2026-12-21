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

Nessuna voce aperta (le undici del 21/12/2026 e quella della copia delle liste del confronto le ha decise Zyruel; chi, quando e il motivo in `locale/scelte-design.md`).

## Da correggere

Decise da Zyruel il 21/12/2026 (i motivi sono proposti da Claude: le scelte consigliate le ha confermate senza un motivo suo, le altre le ha scelte lui):

- [ ] **Scelte del 21/12/2026 da fare nel codice: resta una, delle prove a schermo** (tre le ha fatte il 162, la quarta il 164:
  la chiusura lenta dopo una GPU persa di giorno non si riproduce, limite scritto in ARCHITETTURA, «Una chiusura lenta»; resta da
  provare di notte con lo schermo spento).
  (e) Una prova con un trascinamento vero del bordo (mouse vero) che dica se i 25–95 ms di `WM_SIZE`
  si sentono; poi si sceglie tra tenere (scrivere i valori in `/prova` §6) e `render()` senza vsync nel ciclo dei frame
  (`core/loop.cpp`). **Prova fatta il 21/12/2026** (Claude, mouse vero con `SendInput`, finestra 1000 × 700 di z-f-dev a 96 DPI
  trascinata per l'angolo in basso a destra: 700 movimenti in 6,3 s, la finestra da circa 734 × 538 a 1235 × 851 px, a 100% e con
  `--scala=1.75`; 8 catture dello schermo a metà trascinamento per prova): nel registro nessun «messaggio lento» `0x0005` né
  `0x0047` e nessun «Present lento»; una sola «attesa vsync lunga» (63 ms, a 175%, alla chiusura); frame mediana 0,05–0,08 ms,
  99% 0,20 ms su circa 717 frame; nelle catture nessun pixel nero puro nelle ultime 6 colonne e righe dell'area interna (sempre
  i colori dello sfondo). Limite: 8 foto ferme non dicono se le righe sfarfallano tra un frame e l'altro, e col mouse vero i
  25–95 ms non sono comparsi: la breve di stabilità (`PostMessage`, senza trascinamento vero) ha invece 3 volte «messaggio
  lento 0x0005» e 3 «0x0047» da circa 70 ms e 2 «Present lento» da 69 ms nello stesso istante, al giro 3 (da che gesto
  nascano non è stato cercato). La scelta resta a Zyruel.
- [ ] **`prove\finestre-prova.py` è cambiato in [z]f e deve restare uguale in [z]t** (162: `Prova.davanti`, `porta_davanti` portata lì). Una sessione di
  [z]t (`dev-zt`) copia il file dal ramo di [z]f; da qui non si tocca la copia di [z]t.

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
- [ ] **L'avviso della chiusura del confronto è tagliato: la causa non si legge** (prove a schermo del 21/12/2026, Claude;
  `app/z-f/pair.cpp:118` e `watch.cpp:556`, `cmpWinClose`; `POPNOTICE_W_MAX` = 420 px in `core/theme.h`, DESIGN comune §7).
  Passi: `confronto-messaggi-prova.py chiude-rinomina` (o a mano: «Confronta con…», poi rinominare o cancellare da fuori una
  delle due cartelle) e una foto dell'avviso a comparsa subito dopo (la finestra `z-f-dev-popup-avviso`, visibile circa 30 ms
  dopo l'evento): a 100%, `--scala=1.75` e `--scala=2` il testo, di 90 caratteri, arriva a «Il confronto si chiude: una delle
  due cartelle è stata eliminata, spo…» (420 × 35, 735 × 62 e 840 × 72 px) e «spostata o rinominata», cioè proprio la causa
  nel caso della rinomina, non si legge. Uguale per cartella rinominata e sparita, di a e di b. Da correggere: un testo più
  corto che entri in 420 px (per esempio «Il confronto si chiude: una cartella è stata eliminata o spostata») o l'avviso che
  va a capo (DESIGN comune §7 dice la larghezza fra 220 e 420 px e non dice cosa succede a un testo più lungo). Le foto non
  sono salvate: si rifanno con la prova.
- [ ] **`prove\confronto-azioni-prova.py rete` è vecchia** (prova, 21/12/2026, falliva 2 volte su 2). Dal 157 la sostituzione
  senza Cestino (le due cartelle viste come `\\localhost\C$`) fa chiedere alla shell «Eliminare questi 2 elementi
  definitivamente?»; il passo finale della prova (liberata l'origine, di nuovo Ctrl+Alt+←: «la stessa copia sostituisce, senza
  Cestino») non risponde a quella finestra (foto `confronto-azioni-9-rete-libero.png`): `dimensione.txt` di a resta com'era, restano `data.txt.z-nuovo` e
  `dimensione.txt.z-nuovo` e a fine prova il processo non finisce (lo chiude lo script per PID). Il caso è provato da
  `confronto-messaggi-prova.py rete-conferma no|si`, passato lo stesso giorno. Da correggere: la prova risponde con
  `premi(h, "si")` come `rete-conferma`, o si toglie.
- [ ] **La coda delle dimensioni e delle destinazioni non conta l'altro riquadro se la finestra del confronto nasce dietro**
  (dubbio, prove a schermo del 21/12/2026; `dirsize.cpp`, `dirSizeQueueCurrent`/`dsMayQueue`). Passi: cartelle a e b con
  sottocartelle di dimensioni diverse e collegamenti `.lnk` con destinazioni diverse (colonna Destinazione e «Dimensione
  cartelle» accese), `confronto-messaggi-prova.py` (la finestra del confronto nasce ridotta e torna sotto le altre, senza
  attivarsi). Dopo 20 s il riquadro **sinistro** ha totali e destinazioni, il **destro** (attivo dopo F6) no: «Dimensione»
  vuota sulle cartelle e «Destinazione» vuota sui collegamenti. Portata davanti la finestra (`Prova.davanti`), con due F6 e 8
  secondi di attesa, resta uguale; con F5 arrivano tutti. Con la finestra che nasce davanti (`confronto-prova.py`, Alt+C
  vero) i due riquadri sono pieni entro qualche secondo, quindi è un caso di finestra in secondo piano: DESIGN §7 dice
  che la coda segue la finestra attiva e finisce il conto quando si torna da lei. Da decidere se «portata davanti» deve
  bastare a far ripartire la coda per l'altro riquadro, o se è un limite voluto.
- [ ] **Il confronto: due nit del controllo del 162** (`dirsize.cpp`, `compare.cpp`/`menu.cpp`). (a) `DS.keep` (per `dsTrim`) protegge
  solo le sottocartelle dell'attivo: i totali dell'altro lato, nella finestra del confronto, possono essere tolti dalla cache oltre
  `kDsCacheMax` (caso raro, solo con cache piena) e si rifanno al giro dopo. (b) `cmpCopyRight(&vertical)` e le voci «Copia ↓/↑»
  (`menu.cpp`) servivano ai riquadri uno sopra l'altro: la finestra del confronto ha sempre i due lati affiancati, quindi il ramo
  verticale è forse irraggiungibile (si può dividere una finestra del confronto? **verificato il 21/12: no**, `cmpWinRefuses` in
  `menu.cpp` rifiuta «Dividi a destra» e «Dividi in basso» e Alt+Maiusc+→ e ↓ danno «Questo comando non c'è nella finestra del
  confronto», senza schede né trascinamento di riquadri: i due lati non cambiano mai posto, quindi `cmpLayoutMoved` e il ramo
  verticale non sono raggiungibili nella finestra del confronto); si toglie.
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
  8 ore (circa 3400 giri) cresce di 100 MB al massimo, contro oltre 1 GB di prima. Prompt 165 (21/12/2026): la prova da
  3000 giri non è stata lanciata (circa 7 ore, il PC resta occupato): Zyruel ha detto no (21/12/2026), non si lancia; la
  voce resta aperta solo se la memoria torna a salire.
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
  comunque: `ERROR_FILE_NOT_FOUND` vale "vuota" per ogni cartella, non solo per una radice. Nel 165 `enumFindFirst` ha avuto
  una riga di registro («elenco: cartella vuota senza «.»», con il codice 2) quando la cartella non è una radice: se compare,
  al lavoro, è proprio questo caso (anche un volume montato in una cartella, vuoto, la scrive). Non riprodotto qui:
  `prove\rete.ps1` chiede il consenso di Windows e non è stata lanciata.
- [ ] **Il consenso dell'aggiornamento senza la finestra che l'ha chiesto** (165; motore, `dev-core`): chiusa la finestra
  proprietaria (`j->owner`, `updAdminStart`) mentre il consenso è aperto, il consenso resta senza proprietaria e l'esito passa da
  `updOrphan` (non provato col consenso vero). Tenerla viva vorrebbe un'informazione del motore (`U.asker`).

- [ ] **`UPD_NET_SLOW_MS` e i nomi di rete sbagliati: un dubbio** (revisione del prompt 151, 19/12; `netDown` e `fileGet` usano
  ora lo stesso elenco di `core/base.h`, 167 e unione in `dev-zf`). La soglia `UPD_NET_SLOW_MS` (5 s) presume che un nome
  sbagliato dia `ERROR_BAD_NETPATH` subito (su questo PC sì: 2–30 ms per tre nomi); in una rete con una risoluzione lenta
  (NetBIOS) un nome sbagliato oltre 5 s direbbe «non risponde». Proposta di Claude, non da fare, da decidere con Zyruel
  se mai si vede. Visto il 167: `ERROR_NO_NET_OR_BAD_PATH` (1203) conta come «non risponde» da solo, come in `netDown`,
  anche se Windows lo dà pure per un percorso di rete malformato.

