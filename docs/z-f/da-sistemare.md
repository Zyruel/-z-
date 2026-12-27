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

- [ ] **[z]f: menu chiuso da sé col mouse fermo, il tooltip non torna** (prove a schermo del 27/12, mouse vero). Destro su
  una voce, mouse fermo su un'altra riga, il file della voce rinominato da fuori: il menu si chiude e la riga sotto il
  mouse si riaccende, ma il tooltip non compare (aspettati 5 s); compare appena il mouse si muove. La prova scritta col
  menu che si chiude da sé si aspettava il tooltip; il DESIGN comune (§7, "Tooltip") non dice niente di questo caso.
  Deduzione dal codice: `tipTrack` (`core/tooltip.cpp`) parte dai movimenti del mouse, e `menuAimClose` (`menu.cpp`) non
  lo richiama. Scelta: deve tornare da solo, o resta così (come dopo Esc: non provato).

- [ ] **[z]f: con la casella del nome aperta, trascinando sulla sua riga l'etichetta dice «Sposta in …»** (prove a
  schermo del 27/12, prompt 202). F2 su una cartella, nome nuovo scritto e non confermato, un file trascinato col destro
  da Explorer sulla riga: l'etichetta dice «Sposta in sotto» (il nome di prima); al rilascio il nome si applica e non
  succede altro (nessun menu, nessuna copia). Il DESIGN ("Ciò che si sta rinominando non si apre col nome di prima")
  dice che trascinandoci sopra il cursore è il divieto; il codice lo dà solo a rinomina partita (`renameInFlight`,
  `drag.cpp`). Scelta: divieto anche a casella aperta, o così (il rilascio conferma il nome).

- [ ] **[z]f: il confronto «Per contenuto» legge con 32 thread anche un disco ottico** (revisione del 181). `cmpDeepStart`
  (`compare.cpp`) usa `slowPath`, che tiene insieme rete e ottiche: con un lato su CD o DVD sono 32 letture insieme, e
  una testina che salta tra 32 file può andare molto più piano di una che ne legge uno alla volta (deduzione, non
  misurato: non c'è un disco da provare). Il motivo scritto in DESIGN §10 («ogni file costa un'attesa») vale per la
  rete. Che le ottiche contino come la rete era una scelta di Claude da confermare. Scelta: 32 (così), 16 come in
  locale, o poche (1–2) solo per le ottiche.

- [ ] **[z]f: nel confronto il filtro vuoto si stringe per far posto all'avanzamento** (prompt 182). Il prompt dice che
  filtro, conteggi e interruttore hanno la precedenza, e anche che «il filtro si adatta a ciò che resta»: com'è, il
  filtro vuoto e non in uso si stringe fino al minimo (a 100%, con la finestra di partenza, si legge «Filtra …») e
  l'avanzamento sta intero più spesso; mentre si usa tiene la sua larghezza. Scelta: così (consiglio di Claude: il
  filtro vuoto non dice niente di più), oppure il filtro tiene sempre la sua larghezza e l'avanzamento si accorcia o
  va via prima.

## Da correggere

- [ ] **[z] (motore): un'animazione continua chiede frame anche a finestra ridotta o nascosta** (revisione del 182).
  `render` (`core/loop.cpp`) non guarda se la finestra si vede e usa le misure che aveva (`gfxResize` ignora 0×0),
  quindi un `drawSpinner` in attesa continua a disegnare. Misurato con l'anello del confronto: 94 ms di CPU al secondo
  a icona, 59 nascosta; lì è corretto in `cmpColDraw`. Per gli altri anelli (una voce di «Vai a», una condivisione che
  si riapre nella barra laterale, il controllo degli aggiornamenti) è una deduzione, non misurata. Da fare da
  `dev-core`: non animare una finestra che non si vede.

- [ ] **[z]f: `destinazione-vaia-prova.py`, un blocco si è fermato nella suite intera** (prompt 182, 27/12, una volta su
  una). Dopo «confronto, cursore e selezione su due righe» la prova è uscita con «nessuna copia finta aspettava di
  essere lasciata andare» (il blocco «copia mentre il lato resta senza voci in vista», deduzione dall'ordine). Lo stesso
  blocco da solo, e poi i 19 casi rimasti insieme, passano. La causa non è capita: se si ripete, guardare il registro
  della copia finta prima di cambiare i tempi.

- [ ] **[z]f: nel confronto una cartella ferma in una sola chiamata non ha l'anello finché non torna** (`/controllo`
  del 182). La cartella in visita si annuncia al primo giro dopo `LOADING_AFTER` (`cmpDeepRun`, `watch.tick`): durante
  una `FindFirstFileExW` o `FindNextFileW` bloccata (disco che si sveglia, condivisione lenta mentre elenca) non ne
  arriva nessuno e la riga resta ⋯ «In coda». Con «Per contenuto», appena si leggono i file l'anello compare; senza, in
  rete le cartelle non si visitano. Strada: un messaggio all'inizio di ogni visita e la soglia contata
  dall'interfaccia, con il timer 28.

- [ ] **[z]f: nel confronto, entrando in una cartella lenta a leggersi il calcolo di prima continua** (revisione del 181,
  c'era già prima). `cmpLatest` cambia quando la cartella nuova arriva (`cmpListingArrived`), non quando la navigazione
  parte: fino ad allora il lavoro di prima legge, e ora con 32 thread a I/O normale sulla stessa rete dell'elenco che si
  aspetta. Misurato con `ZF_LETTURA_LENTA=2500` e `prove\confronto-messaggi-prova.py ferma naviga`: «superato» dopo
  2,56 s invece che subito. Da fare: fermare il lavoro alla partenza della navigazione, senza togliere le righe, e
  vedere che una lettura fallita o annullata non le lasci «in calcolo» per sempre.

- [ ] **[z]f: il tasto Menu apre il menu due volte, alla pressione e al rilascio** (prove a schermo del 27/12, tasto vero,
  copia con gli appunti finti: due «menu aperto» nel registro a ogni pressione). Il menu resta aperto, ma al rilascio
  l'evidenziazione torna sulla prima voce; Esc lo chiude e il tasto lo riapre. Deve aprirsi una volta sola. Visto nel
  codice: `case VK_APPS` in `onKey` e, al rilascio, il `WM_CONTEXTMENU` di Windows in `msgContextMenu` (`input.cpp`).
  Le due strade ci sono anche nel codice della 1.0.0-beta.16 (letto, non provato su quella build).

- [ ] **[z]f: «Apri con» e altri comandi usano il nome di prima di ciò che si sta rinominando** (prompt 206 e sua
  revisione, visto leggendo il codice, non provato). Serve una rinomina lenta (rete): riaperto il menu sulla voce che ha
  ancora il nome di prima, «Apri» non fa niente (`openSelected` chiede `renameBlocks`), «Apri con» passa il percorso alla
  shell (`openWith`, `shell.cpp`). Da fare: `openWith` chiede `renameBlocks` come fa `openSelected`. Vedere anche, per la
  stessa cosa: il menu completo di Windows (`M_MORE`), il terminale (`openTerminal`, `shell.cpp`: la cartella aperta,
  rinominata da un altro riquadro), «Apri in una nuova finestra» (`M_NEW_WINDOW`, `menu.cpp`) e il confronto in una
  finestra nuova (`cmpWinOpen`, `main.cpp`), che nasce senza sapere della rinomina. E «Apri percorso file»
  (`M_LINK_OPEN`, `M_SIDE_REVEAL`, `menu.cpp`): `linkReveal` non chiede della destinazione, che il clic sulla colonna
  (`linkOpen`) invece chiede; si apre la cartella che la contiene, con la voce cercata col nome di prima.

- [ ] **[z]f: la prova della casella del filtro si è fermata una volta, causa non trovata** (prompt 190, mentre si
  usava il PC). «il cursore del campo non si trova» al blocco `cursore_altra_lista`. Dal codice, due cause possibili,
  non provate: il filtro rimasto vuoto (la "o" mandata non è arrivata), o la finestra senza il fuoco, che non disegna il
  cursore (la finestra ora è disabilitata e non lo prende più). Non si è ripetuta nei 12 lanci interi dopo, a PC fermo.
  Da fare: se ricapita, guardare `build\casella-cursore.png` (`--foto`): dice quale delle due.

- [ ] **[z]f: le altre prove a messaggi possono prendere la tastiera di chi usa il PC** (prompt 190). L'app chiama `SetFocus`
  a ogni clic: una finestra di prova può andare in primo piano, ricevere ciò che si scrive e perdere il cursore del
  filtro a metà di un caso. La `Finestra` di `prove/finti.py` la disabilita (`EnableWindow`), e con lei le prove che
  la usano; restano la finestra del confronto di `menu-lista-prova.py` e le prove su `finestra-prova.py`,
  `finestre-prova.py` (non provate). Da fare: disabilitare anche le loro finestre, dove il caso non ha bisogno del
  fuoco.

- [ ] **[z]f: la prova dell'ordine per Destinazione si ferma a volte su «zzlk non si è aperta», causa non trovata**
  (revisione del 200, mentre si usava il PC). `destinazione-vaia-prova.py` intera: 3 lanci su 4 fermi in tre punti
  diversi, il quarto senza falliti. In uno l'intestazione era ordinata per Nome invece che per Destinazione, al caso
  dopo Ctrl+1, Ctrl+2 e Ctrl+W: forse un tasto con Ctrl letto dopo che `con` ha già rimesso la tastiera (non
  provato). Da fare: se ricapita, far salvare la foto ad `apri_zzlk` prima di uscire, e negli altri due casi
  guardare che cosa distingue l'intestazione. Stesso giro: `filtro-casella-prova.py --finti` intera ha dato un
  fallito su 189 («il clic sul vuoto delle schede dell'altro riquadro non lo attiva»), passato 3 volte su 3 da solo;
  la foto del fallimento mostra il riquadro giusto attivo e la casella aperta.

- [ ] **[z]f: nella prova dell'ordine per Destinazione, il caso «un riconfronto dopo il primo calcolo finito» a volte
  fallisce nel giro intero** (prompt 201 e 203; `prove/destinazione-vaia-prova.py`, `riconfronto_a_calcolo_finito`;
  `app/z-f/compare.cpp`). Canc agisce su `c30` invece che su `c20`: nella foto la lista è in fondo e in vista non
  c'è nessuna riga selezionata. Causa non trovata, non è detto se sbaglia il codice o il caso.
  - Col 203 falliva 6 giri interi su 6 quando l'avvio della finestra usciva prima, sugli schermi già visti; con
    l'attesa intera passa 3 su 3. Il perché dell'effetto non è noto.
  - Mai da solo (13 lanci) né con i soli casi del confronto, né in una copia che registrava o chiedeva alla finestra
    cursore e selezione.
  - Da fare: la copia di prova tiene in memoria chi sposta la selezione e lo dice solo al fallimento (un giro fatto
    così è passato).
  - Nel 201, una volta ciascuno, anche «cursore mosso, destinazioni arrivate con la rilettura» e «Maiusc+Canc
    annullato»: nel 203 non si sono ripetuti.
  - Nel 208 è fallito di nuovo nel giro intero (`c30`, 1 su 71) ed è passato da solo.

- [ ] **[z]f: la prova `cache-altro-lato` fallisce a volte nel lato destro** (prompt 201;
  `prove/confronto-messaggi-prova.py`). «I totali delle cartelle restano», 0 punti chiari a destra: 2 lanci su 4 col
  codice del 201 e 1 su 3 con quello di prima. Causa non cercata. Da fare: guardare la foto di un lancio fallito e
  capire se il totale manca o non è ancora arrivato quando la prova guarda.
  - Nella revisione del 182, confrontando due cartelle di 3 sottocartelle identiche (10 o 3.000 file ognuna), il lato
    destro non ha i totali, nemmeno 6 s dopo, il sinistro sì: con la build del 182 e con quella di prima (foto).

- [ ] **[z]f: «Rinomina» del menu completo di Windows su una voce sparita non dice niente** (23/12/2026; c'era già
  prima). Se intanto un filtro l'ha nascosta, o ha cambiato nome da fuori, `onShellMenu` (`app/z-f/shell.cpp`) non la
  trova e non fa niente, senza avviso. Le altre voci usano i nomi presi all'apertura: non colpiscono un altro file.
  Dal codice, non provato. Da fare: un avviso col nome.

- [ ] **[z]f: una voce chiesta per nome con una lettera accentata in un'altra cassa non si trova** (revisione del
  204; c'era già prima). `viewIndexOfName` (`app/z-f/app.cpp`) confronta con `_wcsicmp`, che senza `setlocale` pareggia
  solo A–Z (misurato su `ucrtbase`: `È.txt` e `è.txt` diversi), mentre `selectAfterApply` abbassa anche le accentate.
  Scenario: un'altra app chiede `/select,…\È.txt` e su disco c'è `è.txt`: la cartella si apre e la voce non è
  selezionata. Da fare: `CompareStringOrdinal` senza badare alle maiuscole, con il caso di prova.

Dalla catena 171-176:

- [ ] **[z]t: Backspace dalla lista taglia a metà un'emoji nel filtro** (revisione del 174; `app/z-t/input.cpp`,
  `VK_BACK`). `A.filter.pop_back()` toglie una sola delle due unità UTF-16: nel campo resta un carattere spaiato e serve
  un secondo Backspace. Il motore ha `textPrevPos` (`core/text.cpp`), che [z]f usa dal 177: [z]t la usa sul suo ramo,
  quando collega la casella.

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

- [ ] **[z]t: nel campo del filtro strettissimo il tooltip nomina ancora la ×** (prompt 179). Il motore non la
  disegna più quando lascerebbe meno di un'altezza di testo, ma `tableTipFilter` la elenca finché l'app non gli dice di
  no: passare `cross` = `fltClearFits` dove chiama `tableTipFilter` ([z]f lo fa dal 177), dopo l'unione di `dev-core`.

- [ ] **Motore: le prove del programma minimo si lanciano una per una a mano** (179). `--prova-filtro`, `--prova-colonne`,
  `--prova-testi`, `--prova-tooltip` e `--prova-menu=N` vogliono ciascuna l'avvio ridotto a icona, `finestra-prova.py
  <pid> dietro`, l'attesa, la chiusura per PID e la conta delle righe a 0 nel registro. Serve uno script in `prove\` che
  le lanci tutte ed esca con 1 se una riga è a 0 (per `--prova-menu` con i numeri attesi di `/prova`).

- [ ] **Voci lente nel registro durante le prove del 170 (21/12/2026, 21:25–21:48)**, `build\z-f-log.txt` è condiviso da tutti i
  processi e la riga non dice quale: `messaggio lento 0x0020` (`WM_SETCURSOR`) 45,30 ms alle 21:25:01 e 46,10 / 46,29 ms alle 21:27:22–24,
  25,81 ms alle 21:28:06; `oggetto della shell lento 0x0001` 27,16 ms alle 21:28:10 (queste prima o durante il primo avvio di
  `motore-minimo.exe`: da attribuire); alle 21:48:21 la riga F12 «messaggio più lento 0x8034 21,15 ms, 1 sopra 8 ms» (z-f-dev ridotto a icona).
  Nessun `0x0201` né «frame lento» / «Present lento» in quel periodo. Da fare: dire da quale processo vengono (il PID nel registro?)
  e se `0x0020` da 45 ms ricorre col mouse sulle liste di z-f-dev. Nel 195 (24/12), durante le prove a messaggi: quattro
  «Present lento» di 42–47 ms, circa 60 ms dopo un «finestra chiusa: liberata» (16:34, 16:52, 17:07, 17:49; i primi tre
  prima delle modifiche del 195), causa non cercata.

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

