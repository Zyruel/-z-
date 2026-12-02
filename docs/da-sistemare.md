# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

- [ ] **Cartella spostata durante un'apertura: due casi limite lasciati** (`watch.cpp`,
  `onDirMoved`; `app.cpp`, `onListing`; dai controlli del 2/12 notte, non provati). Uno: durante
  l'attesa l'osservatore guarda ancora il nome vecchio, quindi un secondo spostamento della stessa
  cartella nella stessa attesa non arriva e `A.movedTo` resta il primo (proposta: `startWatch(n)`
  nel ramo `A.loading`, che cambia `watchGen` e non `A.gen`). Due, dubbio: se la cartella che si
  sta aprendo è dentro quella spostata e la lettura riesce, la lista resta su un percorso che non
  c'è più; di solito Windows rifiuta di rinominare una cartella con una lettura aperta dentro di
  lei, quindi forse non succede (proposta: nel ramo riuscito, con `movedTo` e `l->path` dentro
  `A.cur->path`, rileggere al percorso ribasato).

- [ ] **Domanda per Zyruel: dissolvenza sui glifi della tendina dei profili** (dal prompt 017,
  punto 2). Sui glifi salva ed elimina il fondo compare di colpo; nel cestino dei preferiti entra
  in dissolvenza il glifo intero (con l'hover della voce), ma anche lì il fondo sotto il mouse
  compare di colpo. Le voci di menu hanno l'hover senza dissolvenza (`drawPanelItem`): i glifi
  seguono la voce. Proposta di Claude: scriverlo in DESIGN §7 come differenza voluta (nella
  tendina i glifi seguono l'hover del menu, che è immediato), non aggiungere la dissolvenza.

- [ ] **Domanda per Zyruel: copia "nome (2)" visibile ma fuori dallo schermo** (dal prompt 019).
  Se la selezione è cambiata il cursore non va sulla copia e, se la copia non è nascosta da filtro
  o gruppo chiuso ma solo fuori dalla parte visibile della lista, nessun avviso: DESIGN lo prevede
  solo per filtro e gruppo chiuso. Avviso anche lì ("Copia creata: … più in basso"), o scritto che
  non serve (la copia si trova scorrendo)?

- [ ] **Domanda per Zyruel: il nome dato a mano a un preferito-cartella si perde** (`sidebar.cpp`,
  `sideThread` e `sideSlowThread`; trovato il 2/12 con `prove\preferiti-formato.sh`). ARCHITETTURA
  dice il nome in `preferiti.txt` "facoltativo, modificabile a mano", ma per una cartella il nome
  della shell lo sostituisce sempre (`favShellName`), e alla riscrittura sparisce
  (`…\documenti<tab>Carte` diventa `…\documenti`); un file invece tiene il suo. Il campo oggi fa da
  copia del nome di Windows per le unità lente. Proposta di Claude: il nome scritto a mano vince
  anche per le cartelle (serve distinguerlo dalla copia del nome di Windows, per esempio scrivendo
  la copia solo per le voci lente), oppure ARCHITETTURA dice che vale solo per i file. La prova
  controlla il comportamento di oggi: va cambiata con la scelta.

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

- [ ] **Il glifo di un preferito scivola via da sotto il mouse** (DESIGN §7, scelta di Zyruel: il
  cestino entra e spinge il glifo a sinistra). Arrivando sul glifo dalla lista, in circa 100 ms il
  glifo si sposta di una colonna e sotto il puntatore entra il cestino: un clic poco dopo arma il
  cestino ("Togli?") invece di aprire il menu del glifo. È ciò che si era visto il 29/11 (n. 27
  della revisione, che correggeva solo il clic durante la dissolvenza: fatta nel prompt 009).
  Domanda per Zyruel: va bene così (la conferma sul posto non toglie niente da sola) o il glifo
  resta fermo nella colonna e il cestino entra alla sua sinistra? Misurato il 2/12 sera con
  `prove\clic.py` (mouse e clic veri, dalla lista al glifo di `\\127.0.0.1\nonesiste`): già a
  37 ms dall'arrivo il glifo è scivolato abbastanza e il clic arma il cestino ("Togli?"), perché
  `sideOffAt` guarda dove sta il glifo in quel momento.

- [ ] **Cambiamenti tra la lettura e il nuovo osservatore** (`app.cpp`, `onListing`, e
  `watch.cpp`, `startWatch`; dal ricontrollo del 2/12 sera, c'era già prima, da misurare).
  L'osservatore della cartella aperta parte in `onListing`, dopo la lettura, e il suo primo
  `ReadDirectoryChangesW` arriva dopo l'apertura della cartella sul suo thread (in rete anche
  secondi): un file creato tra la fine della lettura e quel momento non compare finché non arriva
  un'altra notifica (per esempio la cartella di uscita di una compilazione in corso). Proposta del
  ricontrollo: far partire l'osservatore della cartella nuova insieme alla lettura e confrontare
  `changeLast` con quello. Un caso vicino: riaperta la stessa cartella, `startWatch` riparte
  comunque (cambia `watchGen`) e scarta una notifica arrivata dopo la lettura ma prima del
  riavvio (pochi millisecondi); proposta: non riavviare l'osservatore se guarda già quella
  cartella (`samePath`, `A.watching`, senza `A.movedTo`).

- [ ] **Rinomina che cambia solo le maiuscole durante una riapertura** (`fileops.cpp`,
  `listSelectNow`; dal ricontrollo del 2/12 sera, dubbio, caso stretto): il `refreshAgain` messo
  da `listSelectNow` durante un'apertura si azzera se nessuna notifica è arrivata durante la
  lettura. In una cartella senza osservatore (`WATCH_UNAVAILABLE`), riaperta mentre si rinomina
  un file cambiando solo le maiuscole, `selectAfterApply` ritrova il nome senza badare alle
  maiuscole e il nome vecchio resta. Proposta: `listSelectNow` durante un'apertura segna anche
  `A.changeLast`.

- [ ] **Domanda per Zyruel: sotto il pannello F12 arrivano hover e clic** (`input.cpp`,
  `listmouse.cpp`; dal controllo del 2/12 sera). Dal 2/12 sopra il pannello non compare il
  tooltip di ciò che sta sotto (`tipTarget`, `A.statsX/Y/W/H`), ma nessun gestore del mouse guarda
  il pannello: sopra una riga con la destinazione di un collegamento compare la manina, e il clic
  sul pannello apre la cartella della destinazione (o seleziona la voce sotto). Il pannello è
  diagnostica, non un pannello da usare. Proposta di Claude: col mouse dentro il pannello niente
  hover né clic su ciò che sta sotto, come per gli altri pannelli sovrapposti; oppure scritto in
  DESIGN che il pannello lascia passare il mouse.

- [ ] **Indietro non ritrova la voce da cui si torna** (`app.cpp`, `goBack`; visto il 2/12 sera,
  da decidere): la cronologia ricorda solo i percorsi e Alt+← apre la cartella con il cursore
  sulla prima voce. Entrati in "link" da `z-f-prova` e tornati con Alt+←, il cursore era su
  "dati-avvio-confronto" e non su "link"; Su (Backspace) invece mette il cursore sulla cartella
  da cui si sale. Proposta di Claude: se la cartella che si lascia sta dentro quella a cui si
  torna, Indietro la seleziona come Su (`navigate(p, 2, figlia)`); lo stesso Avanti all'inverso
  non serve (si scende in una cartella).

- [ ] **Un "messaggio lento 0x0020" (WM_SETCURSOR) di 27,8 ms all'avvio** (z-f-dev, 30/11, prove
  del prompt 009): il mouse era sopra la finestra mentre compariva. Il gestore fa solo test di
  posizione in memoria; al riavvio nello stesso punto non si è ripetuto. Forse il primo
  caricamento del cursore di Windows: da guardare se torna.

- [ ] **Atlante delle miniature con lista e anteprima in Icone a misure diverse** (`thumbs.cpp`).
  I posti sono grandi quanto il riquadro più grande in uso (calano solo quando quello scende alla
  metà o meno): a 175% l'anteprima in Icone grandi ha riquadri di 448 px, quindi nell'atlante
  stanno 81 miniature; con la lista in Icone piccole a tutto schermo se ne vedono di più, e quelle
  oltre restano vuote. Con una lista sola l'atlante segue lo zoom (provato: da 100 a 20% a tutto
  schermo, tutte le miniature). Da provare a 175% con le due liste; se serve, un atlante per misura
  o righe dell'atlante per misura. Dalla 1.0.0-beta.7 l'anteprima aperta in Icone conta anche
  mentre mostra un file (così le miniature della lista non lampeggiano scorrendo tra cartelle e
  file): il limite vale anche allora. Provato il 28/11 a 100% (riquadri di 256 px, 256 posti):
  lista in Icone a 20% con circa 220 miniature visibili e anteprima in Icone grandi, tutte piene
  anche scorrendo. A 175% resta da provare (`prove\da-verificare.md`): lì i posti sono 81, ma
  anche le miniature visibili sono circa un terzo. Provato da Claude il 2/12 sera, ma **a 100%**
  (il monitor era a 96 DPI, 2560 × 1440, controllato dopo con `GetDpiForSystem`: la prova a 175%
  resta da fare), con `griglia-prova.py`, la lista in Icone al 20% a finestra ingrandita e
  l'anteprima di una cartella di 150 foto in Icone grandi: posti da 256 px, quindi 256, e F12
  "256 sulla GPU (64 MB)". Con l'anteprima a destra larga metà finestra (circa 240 miniature nella
  lista) o in basso, tutte piene, anche scorrendo; con l'anteprima a destra stretta al minimo la
  lista ne mostra circa 270, occupa tutti i posti e le miniature dell'anteprima restano vuote
  (solo i nomi): il limite c'è già a 100%, e a 175% (81 posti) arriva prima. Proposta di
  Claude, da decidere perché costa memoria video: un atlante per l'anteprima, piccolo (2048 px,
  16 MB, 64 posti da 256 px), separato da quello della lista, i cui posti seguono allora il
  riquadro della sola lista (al 20% molto più piccoli: migliaia di posti nei 64 MB di oggi).

- [ ] **Molte schede in una finestra stretta finiscono sotto riduci, ingrandisci e chiudi**
  (`tabs.cpp`, `tabWidth`; trovato provando il prompt 013, l'1/12). Una scheda non scende sotto
  `TAB_MIN`: al minimo della finestra (420 px logici) senza profilo 6 schede ci stanno, 9 no, e le
  ultime con "+" si disegnano sopra i pulsanti di sistema (il nome di un profilo ora si toglie
  prima, `titleLayout`: lo stesso limite di 9). Proposta: sotto `TAB_MIN` le schede si stringono
  ancora fino al solo titolo accorciato, o scorrono con la rotellina sulla barra delle schede.

- [ ] **Pannello F12 con l'anteprima in basso** (`render.cpp`, pannello statistiche; dal controllo
  delle correzioni dell'1/12, dubbio): il pannello sta tra la riga del percorso e le barre della
  lista, e con l'anteprima in basso le barre sono quelle sopra l'anteprima (`A.footY` = `A.prevY`):
  con la lista al minimo (`PREVIEW_LIST_ROWS`) ci stanno 2–3 righe per colonna e la maggior parte
  delle righe si perde. Visto da Claude il 2/12 sera a 984 × 672 con l'anteprima in basso: 8 righe
  per colonna, 16 delle circa 70. Proposta: con `A.prevBottom` il pannello copre anche
  l'anteprima, fino alle sue barre (cambia DESIGN, "tra la riga del percorso e le barre della
  lista": da decidere).

- [ ] **F5 non riconta le sottocartelle cambiate** (`dirsize.cpp`, `dirSizeForget` dalla ricarica
  in `app.cpp`; visto l'1/12, minore): la ricarica dimentica il totale della cartella aperta e di
  quelle sopra, non delle sottocartelle, che restano "fresche" per `DS_FRESH` (60 s): un file messo
  in una sottocartella non cambia la sua dimensione né il suo gruppo per Dimensione con F5, solo
  dopo un minuto. Proposta, da decidere con Zyruel: F5 (non le ricariche da notifica) dimentica
  anche i totali delle sottocartelle dirette.

- [ ] **Allargando Tipo o Data cede Nome, non Destinazione** (`app.cpp`, `layoutItems`, e
  `listmouse.cpp`, `colSetWidth`; visto l'1/12, da decidere): il commit a6150e0 dice "allargando
  Data o Dimensione, lo spazio lo cede Destinazione" e una prova di `prove\da-verificare.md`
  chiedeva "Nome non si muove" (tolta il 2/12 in 3dc5b24, si riscrive dopo la scelta), ma a
  finestra larga cede Nome (prende quello che avanza) e Destinazione resta com'è; Destinazione
  cede solo quando Nome è al minimo. Da decidere con Zyruel quale dei due vuole, poi correggere il
  codice o riscrivere la prova.
