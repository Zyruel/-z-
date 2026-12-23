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

- [ ] **[z]t: il secondo clic di un doppio clic sull'interruttore dà "Una scrittura è già in
  corso"** (prova del prompt 098, il 12/12, visto a schermo con i messaggi). Il DESIGN di [z]t §7
  dice che il secondo clic rimette la riga com'era; invece la prima scrittura (`runSetRun`, 0,07 ms
  sul thread) non ha ancora consegnato e `runSet` (`app/z-t/run.cpp`) rifiuta la seconda: la riga
  resta spenta, con l'avviso. Le strade: ricordare la richiesta e scriverla quando torna la prima
  (la riga cambia subito come ora), o togliere dal DESIGN che il secondo clic torna indietro.

- [ ] **[z]t: il PID dei Servizi in `C_ACCENT` sulla riga selezionata** (controllo del prompt
  098, il 12/12, dubbio). Sul fondo della selezione il contrasto scende a circa 4,3:1, e con il
  mouse sopra (`C_SEL_HOVER`) a circa 3,5:1: lo stesso motivo per cui il testo secondario passa a
  `C_DIM_SEL`. Le strade: un accento per la selezione in `theme.h`, o 3,5:1 accettato e scritto in
  DESIGN di [z]t §7. Vale anche per i collegamenti del pannello di dettaglio? Lì non c'è selezione.

- [ ] **Motore: con un'altra applicazione davanti il cursore del filtro resta** (prompt 185, 23/12/2026; dal codice,
  non provato; `core/table-rows.cpp`, `tableFilterBarDraw`). Filtro scritto in [z]f, poi si passa a un'altra app: il
  cursore del campo si vede ancora, ma ciò che si scrive va altrove. La scelta di Zyruel elenca pannelli, rinomina,
  menu a comparsa e altro riquadro o lista, non questo. (a) Resta così: la regola vale dentro la finestra; (b) anche
  con la finestra senza tastiera il cursore se ne va, come nelle caselle di Windows: il motore può farlo da sé, senza
  le app. Proposta di Claude: (b), per lo stesso motivo (un solo cursore dice dove finisce quello che scrivi).

- [ ] **[z]t: dopo un file trascinato la finestra può non avere la tastiera** (controllo del prompt 187, 23/12/2026;
  dal codice, non provato: serve un trascinamento vero, in `prove\da-verificare.md`). `WM_DROPFILES`
  (`app/z-t/input.cpp`) non attiva la finestra: se Windows lascia davanti quella da cui si è trascinato, Canc va a lei,
  e da [z]f o da Esplora file elimina il file scelto lì. (a) Al rilascio [z]t prova a venire in primo piano
  (`SetForegroundWindow`; Windows può rifiutare); (b) resta così: un clic sulla finestra prima di Canc. Proposta di
  Claude: provare prima a mano, e se è così (a), perché si trascina il file proprio per arrivare a quei processi.

- [ ] **Il cursore del filtro durante un gesto del mouse o uno spostamento da tastiera** (controllo del prompt 187;
  dal codice, non provato). Trascinando un bordo o una barra di scorrimento ciò che si scrive si scarta, ma il cursore
  del campo resta; lo stesso con «Sposta» o «Ridimensiona» del menu di sistema, dove le frecce muovono la finestra (in
  [z]t si vede con «Ridimensiona», che ridisegna). La scelta di Zyruel non nomina i gesti. (a) Resta: il cursore non
  lampeggia via a ogni trascinamento; (b) si nasconde finché il gesto dura, in ogni app. Proposta di Claude: (a).

## Da correggere

- [ ] **[z]t: un totale fermo sull'ultimo valore se la sua lettura smette per sempre** (ricontrollo
  del prompt 095, il 12/12, dubbio, mai visto). `onProcs` (`app/z-t/procs.cpp`) copia I/O e Rete
  solo quando il giro li ha, così una scheda appena trovata non svuota Rete per un secondo. Se però
  dopo letture buone `GetIfTable2` fallisce a ogni giro, o nessun disco risponde più a
  `IOCTL_DISK_PERFORMANCE`, Rete o I/O restano per sempre sull'ultimo numero. Proposta: contare i
  giri di fila senza valore e, oltre `NET_RESCAN`, tornare a "non ancora".

- [ ] **[z]t: la domanda del nome di un handle può fermare il thread** (controllo del prompt 075, il
  12/12, probabile, mai visto). `handlePath` (`app/z-t/aperti.cpp`) chiama
  `GetFinalPathNameByHandleW` su una copia dell'handle di un altro processo: su un file aperto in
  modo sincrono con una lettura che non finisce (una cartella con `ReadDirectoryChangesW` sincrono)
  aspetta il lock dell'oggetto. Il thread dell'interfaccia non aspetta, ma il dettaglio non si
  aggiorna più (`detAsked` resta pieno) o la lista resta su "Cerco chi lo tiene aperto…". La
  strada: la domanda su un thread di servizio con un'attesa massima, che si abbandona se non torna
  (un meccanismo nuovo: un prompt suo).
- [ ] **[z]t: l'anello di "Cerco chi lo tiene aperto…" non dura un giro** (controllo del prompt 075,
  sicuro). DESIGN comune §5 vuole almeno un giro (`SPIN_PERIOD`); un file con il Restart Manager
  arriva in 40–70 ms e l'anello è un lampo. La strada: tenere i risultati fino a un giro dalla
  partenza (`core/update.cpp` lo fa con `checkAt`).
- [ ] **[z]t: la cache del dettaglio tiene l'elenco dei file aperti di 64 processi** (controllo del
  prompt 075, dubbio). Con i diritti e la sezione aperta, processi con migliaia di file (System, i
  browser) possono fare qualche MB di stringhe. La strada: i file solo nella voce del processo col
  cursore, o un tetto per voce; prima misurare.


Dalla catena 171-176:

- [ ] **Motore: un Ctrl+X fallito può rimettere il testo in un altro filtro** (controlli del 177 e del 178;
  `core/table-rows.cpp`, `tableFilterClipRestore`). La casella si riconosce da indirizzo, tastiera e testo rimasto, uguali
  tra schede, riquadri, lista e anteprima, parti di [z]t e tra una cartella e la successiva. Ctrl+A, Ctrl+X con gli appunti
  occupati, prima dell'esito si cambia scheda, parte o cartella e si clicca il campo vuoto: il testo tagliato compare lì.
  L'incolla tardivo è già scartato (`fltPaste`): al taglio serve lo stesso, un segno che `tableFilterBlur` e il cambio
  del filtro da fuori (`tableFilterSync`, `onListing`) tolgono.

- [ ] **Motore: un Ctrl+V che non apre gli appunti non dà avviso** (revisione del 178; `core/text.cpp`,
  `clipGetText`). Un altro programma tiene gli appunti oltre `CLIP_WAIT_MAX`: nella casella non entra niente e nessuno
  lo dice, mentre Ctrl+C e Ctrl+X avvisano (DESIGN comune §9). `ClipText` porti l'esito di `clipOpen`.

- [ ] **Motore: «Clic per modificare il testo» è scritto in ogni app** (revisione del 178; `tooltip.cpp` di [z]f,
  `input.cpp` di [z]t; il programma minimo lo dice in un altro modo). La riga è di ogni campo che si clicca: passi in
  `tableTipFilter` e nel tooltip del campo in DESIGN comune §7.

- [ ] **Motore: con la finestra stretta, trascinare un bordo per allargare una colonna ne salva la larghezza
  ristretta** (trovato provando il 175, c'era già prima; `core/table-cols.cpp`, `tableColSetWidth` con `tableColMax`).
  Programma minimo a 700 px (colonne già cedute a `COL_MIN`): il bordo di Dimensione trascinato di 30 px a sinistra
  non si muove, ma la larghezza scelta passa da 90 a 48, e allargando la finestra Dimensione resta a 48. Il massimo è
  `room` meno le altre come si vedono, quindi la richiesta viene tagliata sotto la scelta di prima. Da fare: un
  trascinamento che allarga non salva meno della scelta di prima.

- [ ] **[z]f: il nascondersi delle colonne è scritto due volte** (175; `app/z-f/app.cpp`, `layoutItems`, il ciclo
  su `need` prima di `tableColsPlace`). Il motore ora fa lo stesso con `TableCols::hideUnfit`: sul ramo di [z]f,
  dopo l'unione di `dev-core`, si accende in `kCols` (`columns.cpp`) e il ciclo si toglie. Perché valgano le regole del
  DESIGN comune §7 (prompt 179) servono anche: `&A.colFilter` a `tableColsPlace` (una colonna con un filtro cede per
  ultima) e una disposizione nuova dopo ogni cambio dei filtri delle colonne; la lista a `tableMenuCols` (parametro
  `lay`, per «non ci sta»). Il conto del menu non sa quali colonne l'app non mostrerebbe a nessuna larghezza
  (`colWanted`: Questo PC, Destinazione senza collegamenti): dopo `tableMenuCols` si svuota `keys` di quelle voci (lì
  `menuOpenHeader` già ritocca la voce dello Stato, che va compresa). Poi la voce in `NOVITA.md`.

- [ ] **Motore: le prove del programma minimo si lanciano una per una a mano** (179). `--prova-filtro`, `--prova-colonne`,
  `--prova-testi`, `--prova-tooltip` e `--prova-menu=N` vogliono ciascuna l'avvio ridotto a icona, `finestra-prova.py
  <pid> dietro`, l'attesa, la chiusura per PID e la conta delle righe a 0 nel registro. Serve uno script in `prove\` che
  le lanci tutte ed esca con 1 se una riga è a 0 (per `--prova-menu` con i numeri attesi di `/prova`).

- [ ] **«Vai a» col percorso di uno zip: deve aprirlo come cartella** (revisione del 172; `gotoRunAsk` in `goto.cpp`,
  `runAnalyze` in `runcmd.cpp`). Oggi il percorso di un `.zip` scritto in «Vai a» mostra la sola riga `Esegui:` e Invio lo apre
  col programma associato (nella prova del 172 il [z]f installato, da `z-f-dev`). **Deciso da Zyruel il 22/12/2026:** il
  percorso di uno zip da solo, senza parametri, si apre come cartella; motivo: uno zip si comporta allo stesso modo da ogni
  via. Con parametri dopo il percorso resta «Esegui». Aggiornare DESIGN §7.

- [ ] **Voci lente nel registro durante le prove del 170 (21/12/2026, 21:25–21:48)**, `build\z-f-log.txt` è condiviso da tutti i
  processi e la riga non dice quale: `messaggio lento 0x0020` (`WM_SETCURSOR`) 45,30 ms alle 21:25:01 e 46,10 / 46,29 ms alle 21:27:22–24,
  25,81 ms alle 21:28:06; `oggetto della shell lento 0x0001` 27,16 ms alle 21:28:10 (queste prima o durante il primo avvio di
  `motore-minimo.exe`: da attribuire); alle 21:48:21 la riga F12 «messaggio più lento 0x8034 21,15 ms, 1 sopra 8 ms» (z-f-dev ridotto a icona).
  Nessun `0x0201` né «frame lento» / «Present lento» in quel periodo. Da fare: dire da quale processo vengono (il PID nel registro?)
  e se `0x0020` da 45 ms ricorre col mouse sulle liste di z-f-dev.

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
- [ ] **`prove\confronto-prova.py`: le prove con coordinate fisse: rimisurate, non ancora lanciate con i clic veri; tre vanno
  riscritte** (prompt 168, 21/12/2026). Le coordinate sono ora dell'area interna 984 × 672 a 96 DPI (`origine(w)`, non
  `GetWindowRect`: la finestra ha 8 px di bordo a sinistra), misurate su foto di `finestra-prova.py` e controllate con i
  messaggi (menu «Raggruppa per…» → «Stato», `rotella_in`). `gesti`, `gruppi`, `allineate`, `misura-vista`, `cursore` e
  `copia-differenze` (`DA_PROVARE`) usano clic e tasti veri (`Prova`): partono con `ZF_COORDINATE_RIMISURATE=1`, a PC fermo,
  e vanno lanciate una volta prima di togliere il nome da `COORDINATE`. Lanciate il 21/12/2026 (prompt 169, foto guardate):
  `gruppi`, `allineate` e `misura-vista` passano (tolte da `DA_PROVARE`); `gesti`, `cursore` e `copia-differenze` restano.
  `gesti`: dopo Fine il clic su `riga(4)` cade su f103, una riga vera (le righe vuote del riquadro destro stanno a `riga(3)`,
  y 189; la vista dopo Fine è allineata in basso, non con le vuote «in coda»): è la coordinata (e il commento dello script, che
  si aspetta f119 in `riga(0)`), non il programma; da riscrivere con le righe prese dalla foto. `cursore`: nella foto 4 il
  Maiusc+clic su «solo-cartella-a» (y 223, la riga è lì) in un riquadro non attivo attiva il riquadro ma lascia selezionato
  solo `data.txt` (la prova si aspetta 3 voci: data.txt, dimensione.txt, solo-cartella-a).
  Riprovato isolato il 22/12 (prompt 172, messaggi e poi mouse vero; rifatto a messaggi dalla revisione del 172): **non è un difetto**, è il DESIGN §7: il primo clic,
  anche col Maiusc, sul riquadro non attivo lo attiva e basta (`data.txt` resta il solo selezionato) e il secondo
  Maiusc+clic estende (3 voci). È `prova_cursore` che si aspetta 3 voci dopo un clic solo: va riscritta con due.
  `copia-differenze`: la foto `-copia-mista.png` non ha più l'avviso «1 elemento copiato…; 1 saltata» (dura 2,5 s e la foto
  arriva dopo): la prova va rifatta con la foto a 0 ms, non è un esito. `menu`,
  `misura-filtro-stato` e `seguente` (`STATO_ASSENTE`) cliccano il titolo e l'imbuto della colonna Stato, che il confronto non
  ha più (lo stato è la colonna di mezzo): da riscrivere (il filtro per stato e l'ordine per stato non ci sono: prima
  decidere se servono), non da rimisurare; `contenuto-grande` ha perso l'argomento `ordina` per lo stesso motivo.

- [ ] **Estrazione da uno zip che non si ferma se il file è un blocco Deflate solo** (prompt 172, 22/12; `zInflate`,
  `app/z-f/zip.cpp`). Il controllo di annullamento sta tra un blocco e l'altro (`(++blocks & 15) == 0`): certi compressori veloci
  scrivono tutto il file in **un blocco solo**, seguito da un blocco finale vuoto (lo `zlib-ng` di Python 3.14 con
  `compresslevel=1`: BFINAL 0, BTYPE 1, 1 GB; sotto i 16 blocchi il controllo non scatta mai). Con
  uno zip così Esc, il rilascio del tasto e il trascinamento annullato non fermano l'estrazione: va fino in fondo (1024 MB,
  2,9–3 s, misurato in `build\z-f-log.txt`, «zip: estrazione») e il file intero resta nella cartella temporanea. Con uno zip
  normale (zlib livello 6) si ferma subito e il file a metà si toglie (provato lo stesso giorno). Idea: controllare anche dentro il
  blocco, ogni N byte di uscita (per esempio a ogni `flush`).
- [ ] **`Prova.davanti`: la stessa modifica in [z]t** (prompt 146b, 162). In [z]f `Prova.davanti` (`prove\finestre-prova.py`) ora
  va davanti senza tasti (`_davanti_senza_tasti`: `AttachThreadInput` e `SetForegroundWindow`, solo a PC fermo da `LIBERO_S`)
  quando davanti non c'è una finestra della prova; `finestre-prova.py` deve restare uguale in [z]f e [z]t: la stessa modifica
  nel repository di [z]t. Stesso file, anche `Prova.rotella(h, scatti, fx=None, fy=None)` (prompt 168): la rotellina in un punto dell'area
  interna a frazioni fx, fy; senza, al centro della finestra come prima.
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

- [ ] **`tabella-misura.exe verifica` va in errore di memoria** (visto al prompt 176; `prove\tabella-misura.cpp` o il
  motore della tabella, `dev-core`). `build.bat prova prove\tabella-misura.cpp`, poi `build\tabella-misura.exe
  verifica`: "Segmentation fault" (uscita 139), anche compilato col `build.bat` di prima e anche sul codice di
  `200728d` (`bash prove\confronto.sh` si ferma lì, sull'exe "prima"). La causa non è cercata: finché c'è, la
  verifica "prima e dopo" della tabella non si può fare.
- [ ] **`prove\grafico-misura.cpp` non compila più** (visto al prompt 176, `dev-core`): `core/text.cpp(627)`, errore
  C2129, `workStartFailed` dichiarata e mai definita nel programma; anche col `build.bat` di prima. Gli manca la
  parte del motore che la definisce (o il suo stub).
- [ ] **Le prove delle protezioni di `build.bat` non sono in `prove\`** (prompt 176). Ambiente finto (`PATH`, `CL`,
  `ComSpec`, `CD`, variabili di Visual Studio), strumenti finti, script piantati nella radice e due compilazioni insieme
  (release e dev, due release) sono stati provati con script usa e getta: un aggiornamento di Visual Studio o un cambio
  di `build.bat` li vorrebbe di nuovo. Un `prove\build-ambiente.py` che li rifà, con l'ambiente impostato solo nel
  processo della prova.
- [ ] **Le due prove della casella del filtro rifanno le stesse parti** (controllo del prompt 184).
  `filtro-casella-prova.py` ([z]f, su `dev-zf` dal prompt 183) e `zt-filtro-casella-prova.py` hanno ciascuna la
  sua `Finestra` (messaggi, `lontano`, `vedi`, `resta`), `ritaglio`, `letti` e il giro di `--caso`. Una correzione
  a una non arriva all'altra. Proposta: portare queste parti in `finestra-prova.py`, uguale nelle due app, e far
  usare quelle ai due script.

