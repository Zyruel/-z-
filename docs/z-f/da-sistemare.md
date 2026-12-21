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

- [ ] **Scelte del 21/12/2026 da fare nel codice.** (a) Confronto: Destinazione e totali delle cartelle si leggono anche per l'altro
  riquadro (`linksQueueCurrent`, `dirsize.cpp`), così le righe non cambiano posto quando lo si attiva; DESIGN §7, «Riquadri non
  attivi», scrive l'eccezione. (b) La presa del bordo tra due colonne vale subito anche in un riquadro non attivo (`colBorderAt`,
  `input.cpp`), come il bordo dell'anteprima; DESIGN §7 («tranne la presa di un bordo») va riscritto. (c) Se una cartella di
  partenza della finestra del confronto sparisce o è rinominata da fuori, la finestra si chiude con un avviso che dice perché
  (`pair.cpp` `pairNavigated`, `watch.cpp` `folderGone`). (d) Motore: cercare perché «resto di DestroyWindow» costa circa 70 ms
  (fino a 119) con la swapchain persa, nella chiusura dopo una GPU persa (37 episodi su 43 `gpu` della notte del 149; `core/gfx.cpp`,
  `core/loop.cpp`; ARCHITETTURA, «Una chiusura lenta»). (e) Una prova con un trascinamento vero del bordo (mouse vero) che dica se
  i 25–95 ms di `WM_SIZE` si sentono; poi si sceglie tra tenere (scrivere i valori in `/prova` §6) e `render()` senza vsync nel
  ciclo dei frame (`core/loop.cpp`).
- [ ] **Scelte del 21/12/2026 da scrivere nei documenti (nessun codice).** Si tengono così: il riordino a ogni filtro del confronto
  (circa 10 ms a 100.000 voci per Data, Dimensione e Tipo; DESIGN §7, *Ordine, gruppi e filtri*, con i numeri); il destro su un
  riquadro non attivo attiva e apre il menu sulla voce sotto il mouse (DESIGN §7, «Il primo clic»); la conferma «Sposta nel
  Cestino?» di Windows, se l'utente l'ha accesa, compare anche per le sostituzioni di Copia → e ← (DESIGN §7); i due messaggi lenti
  isolati della notte del 149 (`WM_PAINT` 66 ms, `WM_APP_PREVIEW` 40 ms: se tornano, guardare cosa girava sul PC; `/prova` §6);
  il confronto non si salva né si riapre in un riavvio per aggiornamento (togliere il segno *Proposta di Claude* dal DESIGN §10);
  i quattro colori `C_CMP_*` restano in `core/theme.h` e nel DESIGN comune §2 (D-012, scelta di Zyruel).

I motivi qui sotto sono stati proposti da Claude e scelti da Zyruel tra le ragioni offerte, non scritti con parole sue. Il
lavoro del motore è nel prompt 156 (`dev-core`), quello di [z]f nel 157 e nel 158 (`dev-zf`).

Dal controllo e dalla revisione del rilascio 1.0.0-beta.16 (21/12/2026; il resto è stato corretto nel rilascio), nit e dubbi:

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
- [ ] **La finestra del confronto: hover dell'interruttore «Per contenuto» e presa del bordo** (nit/dubbio). (a)
  `A.cmpSwHover` si aggiorna solo in `WM_MOUSEMOVE`: con il mouse fermo sull'interruttore, un menu aperto da tastiera e chiuso
  con Esc lo lascia evidenziato fino al movimento dopo; `hoverFollowList` (`input.cpp`) segue già `CH.hover` e dovrebbe
  ricalcolarlo con `cmpSwitchAt`. (b) `paneEdgeAt` (`panes.cpp`) allarga di `COL_GRIP` da tutti e due i lati la presa della
  colonna di mezzo: copre le barre di scorrimento delle liste vicine (cursore di ridimensionamento e clic che prende il bordo
  invece della barra), mentre il DESIGN dice «tutto il corpo della colonna»; per la colonna di mezzo senza il `COL_GRIP`.
- [ ] **Codice che non può più girare dopo «Collega a…» tolto** (nit). `pairCheck`/`pairBreak` in `tabActivate`, `tabClose`,
  `tabDragEnd` e `paneClose` (`A.pair.on` esiste solo nella finestra del confronto, che non ha schede né chiusura dei
  riquadri: rete di sicurezza scritta in `pair.cpp`); la misura di `COL_STATE` in `listmouse.cpp` (il ramo con `kCmpMissText`:
  la colonna non è più dei lati). Si possono togliere in un ciclo con un po' di tempo, o tenere come rete.
- [ ] **Misure del confronto in una finestra sua** (dubbio). La colonna di mezzo (`cmpColDraw`, `cmpColEachRow`) non ha una
  riga in F12 né un `hitchLog` (ARCHITETTURA dice «senza una misura sua»: c'è solo la preparazione del frame); la misura di
  `runSync` con la sostituzione a tre tempi (copia accanto, Cestino, rinomina) è del 19/12, prima della scelta del 20/12:
  da rifare, e Copia → in una cartella che «manca» (`dirsCreate`) non si annulla del tutto con Ctrl+Z (la cartella resta,
  vedi la voce sotto): scriverlo in DESIGN §7, «Copia → e Copia ←».
- [ ] **«Chiudi» dal menu dell'icona, se l'icona non si toglie, apre una finestra completa solo per dirlo** (dubbio;
  `launcher.cpp`, `launcherAct` `LCH_QUIT`). Senza finestre di [z]f, `launcherNotice` lancia un processo con `--avviso=`:
  per questo avviso va meglio l'avviso a comparsa del motore (`popupNoticeShow`).
- [ ] **Documenti e regole: i file del cambio dell'exe, il riferimento a `idee.md`, due *Proposta*** (nit).
  `z-f.nuovo-<pid>.exe` e le copie `.old` di `updStage` finiscono in `%APPDATA%\z-f` fuori da `saveDataAsync` (giusto: serve
  l'handle tenuto aperto): una riga in `.claude/rules/z-f.md` («File di [z]f») che li dice eccezione (la modifica a `.claude/`
  la fa la sessione che ha il permesso); `idee.md` riga ~407 cita «DESIGN §10, «Il confronto in una finestra sua»» (la sezione
  è §7 «Confrontare»); `docs/core/DESIGN.md` §2 ha ancora la *Proposta* di `C_GRAPH_2` (decisa e costruita?); DESIGN §10 dice
  che un file letto si ricorda «per coppia (percorsi, dimensioni e date), non con un hash», ma `g_cmpV` usa un hash a 64 bit
  della coppia (collisione trascurabile): precisare che non è un hash del contenuto.
- [ ] **«Vai a» per il confronto: tre dubbi del controllo del 161** (`goto.cpp`, `menu.cpp`). (a) `cmpFolderOk` e `gotoScopeOk`
  usano `zipPathLike` (solo il nome): una cartella vera chiamata `backup.zip` è rifiutata («né un archivio»), e una
  sottocartella `x.zip` proposta da «Vai a» non passa da `gotoScopeOk` (si guarda solo il padre). Strada: `Listing::zipLen`
  per le schede e rifiutare i nomi `.zip` alla scelta, oppure scriverlo come limite. (b) Invio su un percorso incollato prima
  della fine della lettura non fa niente e non avvisa, perché la riga del percorso scritto compare solo con `d.ok`
  (`gotoWaitStart` potrebbe aspettare l'esito). (c) Il suggerimento non dice la cartella di partenza (con Alt+C o la scheda
  non attiva non si vede cosa sta a sinistra): `tipRow(L"Con", GT.cmpFrom)` nel tooltip. In più: `M_CMP_WITH_SEL` non ha
  scorciatoia (parte da un'altra cartella di Alt+C): scriverlo tra le eccezioni di DESIGN comune §8.
- [ ] **Le prove del collegamento dei riquadri provano una funzione tolta** (161, `prove\`): con «Collega a…» (Alt+L)
  fuori dal programma, `riquadri-prova.py` (`collegati`, `collegati-manca`, `collegati-profilo`, `collegati-scelta`),
  `correzioni-messaggi-prova.py` (`collega-vedi`, `collega-schede`, `collega-contenuto`) e le parti di
  `confronto-prova.py`, `confronto-messaggi-prova.py` e `finestre-prova.py` che accendono il confronto con Alt+L e
  Alt+C falliscono (cercano la riga `collegati=` o la voce nel menu delle schede). Correzione: togliere quelle
  prove, e portare ciò che serve ancora (il confronto, il contenuto, le righe vuote) a entrare da «Confronta con…»
  o da «Confronta» con due cartelle; `prove\riquadri-prova.py` e la voce di `/prova` §3 (`correzioni-messaggi-prova.py
  <collega-…>`) si aggiornano con loro. La modifica a `.claude/skills/prova` la fa chi ha il permesso di cambiare `.claude/`.

- [ ] **`appSettingsText` corregge a mano la riga `barra_laterale=`** (159, `settings.cpp`: `d.find(kSideKey)`
  e il carattere dopo; la lunghezza del nome non è più un numero fisso, il resto è rimasto). Funziona perché il motore scrive quella riga con il valore in un carattere solo; accoppia [z]f
  al formato di `sidebarSettingsText` (`core/sidebar.cpp`). Scenario: se il motore cambia la riga (due cifre, un
  nome), la finestra del confronto scrive il valore sbagliato nel file. Correzione: un richiamo del motore (un
  valore che `sidebarSettingsText` usa al posto di `UI.sidebar.visible`), nel ramo `dev-core`.
- [ ] **La finestra del confronto che non riesce a collegare i due lati si chiude senza dire perché** (159,
  `compare.cpp` `cmpWinSetup`). Se `pairMake` fallisce (radice vuota: non successo in prova) la finestra posta
  `WM_CLOSE` e l'avviso «Impossibile collegare…» sparisce con lei; `winRun` continua i passi d'avvio fino alla chiusura.
  Scenario: una cartella scelta da «Confronta» che sparisce tra il menu e l'apertura. Correzione: dare l'avviso nella
  finestra di partenza (l'esito va a chi l'ha aperta) o aprire la finestra solo con le due cartelle già lette.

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
