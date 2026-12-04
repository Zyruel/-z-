# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

Due parti: **Da decidere** (la voce aspetta una scelta di Zyruel: "è voluto?", quale delle due
strade) e **Da correggere** (la strada è chiara, o l'ha già scelta Zyruel). La sessione che
aggiunge una voce da decidere la chiede a fine sessione con `/zw:decide`, se Zyruel c'è; decisa,
la voce passa in "Da correggere" con "deciso da Zyruel il …, motivo: …". Il 2/12/2026 10 voci su
15 aspettavano una decisione e il file sembrava "sempre pieno".

## Da decidere

- [ ] **Rettangolo e Ctrl+rotellina: la lista e l'anteprima di una cartella fanno diverso** (visto da
  Claude il 3/12 nelle prove della 1.0.0-beta.12, da chiarire se è voluto; `listmouse.cpp`, il
  rettangolo durante lo zoom). Nella lista (2/12) un rettangolo partito dallo spazio vuoto si chiude
  a Ctrl+rotellina, la selezione resta e muovendo non si seleziona niente fino al rilascio.
  Nell'anteprima di una cartella (Icone piccole, partito dallo spazio vuoto dopo l'ultima voce,
  Ctrl+rotellina con `prove\rotella.py` col tasto premuto) il rettangolo continua: l'angolo resta
  nello stesso punto dello schermo, nella vista nuova, e muovendo verso l'alto seleziona le voci
  che tocca, fino alle prime righe. La selezione non salta (la prova chiedeva questo), ma le due
  liste non si comportano allo stesso modo.

## Da correggere

- [ ] **Rilettura della tendina dei profili che rimette l'elenco vecchio** (controllo del 038,
  `profiles.cpp`, `profilesReadThread`; deciso da Zyruel il 4/12 di rinviarla, motivo proposto da
  Claude: finestra di tempo minima). Una rilettura partita prima di una scrittura di profili.txt
  può arrivare dopo l'elenco scritto e rimettere quello vecchio. Proposta: la rilettura porta la
  generazione scritta alla partenza e si scarta se nel frattempo ne è arrivata una più nuova.
- [ ] **Script per le prove con più finestre in `prove\`** (038, strumenti). Due sessioni di fila
  hanno scritto nello scratchpad gli stessi aiuti (`zf.py`: avviare z-f-dev, Ctrl+N, posare le
  finestre, tasti e mouse, cattura e confronto dei pixel, memoria, chiusura per HWND) e una decina
  di script costruiti sopra, persi a fine sessione. Proposta: `prove\finestre-prova.py` con quegli
  aiuti e le prove del 038 (impostazioni tra finestre, menu della shell e chiusura, profili.txt
  bloccato, aperture e chiusure ripetute), richiamato da `/prova`.
- [ ] **Chiudere l'ultima finestra di prova costa 32–50 ms in `WM_CLOSE`** (visto da Claude nel 038,
  registro del 3/12 e del 4/12, "messaggio lento 0x0010"; c'era già prima delle correzioni del
  controllo). Dentro c'è `WM_DESTROY` (schede, appunti, dialoghi, OLE). La finestra sparisce subito
  dopo e nessuno aspetta, ma la causa non è misurata. Proposta: i tempi delle parti di `WM_DESTROY`
  nel registro per una prova, poi decidere se spostarne una su un thread.
- [ ] **Avvio ibrido: `g_hw` resta se la prima finestra chiude prima del passaggio alla GPU**
  (controllo del 038, `hybrid.cpp`; deciso da Zyruel il 4/12 di rinviarla, motivo proposto da
  Claude: caso raro). Il device GPU preparato resta fino alla fine del processo (circa 26 MB sulla
  GPU). Proposta: in `winStateFree` della prima finestra, se il passaggio non è avvenuto, liberarlo
  o darlo alla prossima finestra che si apre.

- [ ] **`thQueuesTakeBack` filtra le code una voce alla volta** (controllo del 033, `thumbs.cpp`).
  Con le richieste di più finestre nelle stesse code, riprendere quelle di questa finestra ricostruisce
  ogni deque sotto `THS.lock`, dove prima bastava uno scambio (`client < 0`: cambio di zoom, uscita
  dalla griglia). Costo non misurato; proposta: lo scambio come prima quando nelle code ci sono solo
  richieste di questa finestra, e una misura con qualche migliaio di richieste.
- [ ] **"[z]f al posto di Explorer" mentre la scrittura è già in corso: niente avviso**
  (controllo del 033, `integration.cpp`, `toggleDefault`). Il secondo clic non fa niente e non lo
  dice (DESIGN §7, "Avvisi"); dal 038 può venire da un'altra finestra. Proposta: un `notice`.

- [ ] **Build zig di prova senza toccare `build\z-f-dev.exe`** (prompt 032, strumenti). Nel 032 il
  comando zig con `-Wall -Wextra` (quello della skill `/prova`, sezione 1) è stato scritto a mano
  4 volte, con l'uscita nello scratchpad per non sostituire l'exe MSVC da misurare, una volta con
  e una senza `ZF_DEV`. `build_zig.bat` non ha `-Wall -Wextra` e scrive sempre `build\z-f-dev.exe`:
  gli servono gli avvisi e un'uscita a scelta (o una modalità "verifica" che compila le due
  varianti e dice solo gli avvisi).

- [ ] **Gli avvisi di creazione e rinomina non dicono su cosa o dove** (controllo del 3/12, minore;
  `fileops.cpp`). "Impossibile creare il file: accesso negato (codice 5)" non dice quale file né
  dove; lo stesso "Impossibile creare la cartella" e "Impossibile rinominare" (`onFsDone`):
  aggiungere il nome (`j->name`). "Annullata la creazione di Nuovo file.txt" non dice in quale
  cartella, e così per la nuova cartella (`invertNotice`, `UW_MKDIR`/`UW_MKFILE`: `where` c'è già).
  DESIGN §9 e §7, "Avvisi": cosa e dove.

- [ ] **Un menu con separatori non scorre** (controllo del 3/12, non prioritario; `menuPlace` in
  `menu.cpp`, `if (!seps && …)`). Il menu di un file ha 14 voci e 5 separatori, circa 410 px a
  100%: in una finestra bassa (circa 300 px) Proprietà e Altre opzioni… escono dal fondo e non si
  raggiungono. Far scorrere anche i menu con i separatori, o contarli nel calcolo delle voci visibili.

- [ ] **Due notifiche e una rilettura da sole aprendo la cartella di `prove\cartella.sh`** (visto
  il 2/12 notte provando l'osservatore, causa non cercata). Aperta la cartella di prova (con
  collegamento, zip, json, file nascosti) e senza toccare niente, F12 dice "2 notifiche · 1
  ricariche" poco dopo l'apertura, anche aspettando 3 s dopo averla creata; in una cartella con
  solo tre `.txt` 0 e 0. Forse [z]f stesso tocca qualcosa leggendola (destinazione del
  collegamento, icone della shell, anteprima del primo elemento) e l'osservatore lo vede: una
  lettura in più a ogni apertura di cartelle così. Da cercare togliendo un tipo di file alla volta.

- [ ] **Rinomina fuori vista con la lista più bassa di una voce** (visto da Claude il 3/12 nelle
  prove della 1.0.0-beta.12, minore; funzione sospetta: lo scorrimento che porta in vista la voce
  all'apertura della rinomina, `beginRename` in `app.cpp`). Finestra alta 680 px a 100%, anteprima
  in basso, lista alta circa 260 px, vista Icone grandi: la voce in basso, tagliata sopra, col nome
  visibile; Rinomina dal menu la fa scorrere fino a mostrarne la cima, e il nome con la casella
  della rinomina finisce sotto la barra in fondo, invisibile (la rinomina è aperta: con la
  rotellina si vede). Con una voce più alta della lista conviene mostrare la casella, non la cima.

- [ ] **Cartella aperta rinominata cambiando solo le maiuscole** (`watch.cpp`, `onDirMoved`;
  `app.cpp`, ramo refresh di `onListing`; dal ricontrollo del 3/12, minore). "Foto" → "foto": senza
  una rilettura in corso [z]f non fa niente e il percorso resta "Foto"; con una rilettura in corso
  (una notifica appena arrivata) segue, con "Cartella spostata in …\foto", ma il titolo resta
  "Foto" perché il ramo refresh confronta i percorsi senza badare alle maiuscole. Proposta del
  ricontrollo: seguire sempre la rinomina di sole maiuscole, senza avviso, e confrontare con
  `wcscmp` per `updateTitle`.

- [ ] **La coppia di eventi "uno a testa" scritta tre volte** (`watch.cpp`: stop e confronto in
  `startWatch`, stop in `previewWatchPath`; dal ricontrollo del 3/12, pulizia). Creare l'evento,
  duplicarlo e chiudere tutto se qualcosa fallisce si ripete con piccole differenze (lì è nato un
  handle non azzerato dopo un `DuplicateHandle` fallito, corretto). Proposta: una funzione
  `eventPair(manuale, loro, mio)` che in caso di errore lascia nulli tutti e due.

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

- [ ] **Il glifo di un preferito resta fermo, il cestino entra alla sua sinistra** (`sidebar.cpp`,
  `sideOffAt`, `favTrashIn`; deciso da Zyruel il 2/12/2026, motivo: niente si sposta sotto il
  mouse; le strade non prese in `idee.md`). Oggi il cestino entra e spinge il glifo a sinistra:
  misurato il 2/12 sera con `prove\clic.py`, già 37 ms dopo l'arrivo sul glifo di
  `\\127.0.0.1\nonesiste` il clic arma il cestino ("Togli?") invece di aprire il menu del glifo.
  Da fare: il glifo resta nella sua colonna e il cestino entra alla sua sinistra, a `GAP_M`, con la
  stessa dissolvenza (il nome si accorcia di una colonna in più); cambia DESIGN §7 ("voci non
  raggiungibili", dove oggi c'è "spinge il glifo alla sua sinistra").

- [ ] **Sotto il pannello F12 non passa niente** (`input.cpp`, `listmouse.cpp`; deciso da Zyruel
  il 2/12/2026, motivo: come gli altri pannelli sovrapposti). Oggi sopra il pannello non compare il
  tooltip di ciò che sta sotto (`tipTarget`, `A.statsX/Y/W/H`), ma hover, manina e clic arrivano
  alla lista: sopra una riga con la destinazione di un collegamento compare la manina, e il clic
  sul pannello apre la cartella della destinazione (o seleziona la voce sotto). Da fare: col mouse
  dentro il pannello niente hover né clic su ciò che sta sotto; poi si toglie il "da fare" da
  DESIGN ("Pannello F12").

- [ ] **Indietro e Avanti ritrovano la voce di ogni passo** (`app.cpp`, `goBack`, cronologia;
  deciso da Zyruel il 2/12/2026, motivo: si riprende da dove si era; le strade non prese in
  `idee.md`). Oggi la cronologia ricorda solo i percorsi e Alt+← apre la cartella con il cursore
  sulla prima voce: entrati in "link" da `z-f-prova` e tornati con Alt+←, il cursore era su
  "dati-avvio-confronto" e non su "link". Da fare: ogni passo della cronologia ricorda la voce
  sotto il cursore e Indietro/Avanti la ritrovano per nome (`remapByName`), da qualunque salto si
  torni (Su, preferito, "Vai a"); va scritto in DESIGN.

- [ ] **Un "messaggio lento 0x0020" (WM_SETCURSOR) di 27,8 ms all'avvio** (z-f-dev, 30/11, prove
  del prompt 009): il mouse era sopra la finestra mentre compariva. Il gestore fa solo test di
  posizione in memoria; al riavvio nello stesso punto non si è ripetuto. Forse il primo
  caricamento del cursore di Windows: da guardare se torna.

- [ ] **Un atlante delle miniature per l'anteprima** (`thumbs.cpp`; deciso da Zyruel il 2/12/2026,
  motivo: le miniature non devono mai restare vuote; costa 16 MB di memoria video). Oggi lista e
  anteprima in Icone usano un atlante solo (`kThAtlas`, 64 MB), con i posti grandi quanto il
  riquadro più grande in uso. Provato da Claude il 2/12 sera a 100% (96 DPI, 2560 × 1440) con
  `griglia-prova.py`, la lista in Icone al 20% a finestra ingrandita e l'anteprima di una
  cartella di 150 foto in Icone grandi: posti da 256 px, quindi 256, e F12 "256 sulla GPU
  (64 MB)"; con l'anteprima a destra stretta al minimo la lista ne mostra circa 270, occupa tutti
  i posti e le miniature dell'anteprima restano vuote (solo i nomi). A 175% i posti sono 81 e il
  limite arriva prima. Da fare: un atlante piccolo solo per l'anteprima (2048 px, 16 MB, 64 posti
  da 256 px), creato al primo uso, e i posti dell'atlante della lista che seguono solo il riquadro
  della lista (al 20% migliaia di posti); misurare in F12 e aggiornare ARCHITETTURA ("Memoria").
  La prova a 175% di `prove\da-verificare.md` si rifà dopo.

- [ ] **Pannello F12 con l'anteprima in basso: copre anche l'anteprima** (`render.cpp`, pannello
  statistiche; deciso da Zyruel il 2/12/2026, motivo: serve leggere tutto). Oggi il pannello sta
  tra la riga del percorso e le barre della lista, e con l'anteprima in basso le barre sono quelle
  sopra l'anteprima (`A.footY` = `A.prevY`): visto il 2/12 sera a 984 × 672, 8 righe per colonna,
  16 delle circa 70; con la lista al minimo (`PREVIEW_LIST_ROWS`) 2–3. Da fare: con `A.prevBottom`
  il pannello scende fino alle barre dell'anteprima; cambia DESIGN ("Pannello F12", "tra la riga
  del percorso e le barre della lista").

- [ ] **F5 riconta anche le sottocartelle dirette** (`dirsize.cpp`, `dirSizeForget` dalla
  ricarica in `app.cpp`; deciso da Zyruel il 2/12/2026, motivo: F5 deve mostrare il vero). Oggi la
  ricarica dimentica il totale della cartella aperta e di quelle sopra, non delle sottocartelle,
  che restano "fresche" per `DS_FRESH` (60 s): un file messo in una sottocartella non cambia la
  sua dimensione né il suo gruppo per Dimensione con F5, solo dopo un minuto. Da fare: F5 (non le
  ricariche da notifica) dimentica anche i totali delle sottocartelle dirette; aggiornare
  ARCHITETTURA ("I risultati restano in memoria per `DS_FRESH`").

- [ ] **Allargando Tipo o Data cede Nome, non Destinazione** (`app.cpp`, `layoutItems`, e
  `listmouse.cpp`, `colSetWidth`; visto l'1/12): DESIGN (colonne di Dettagli) dice "allargando una
  colonna, lo spazio lo cede Destinazione, fino al suo minimo", come il commit a6150e0, ma a
  finestra larga cede Nome (prende quello che avanza) e Destinazione resta com'è; Destinazione
  cede solo quando Nome è al minimo. Da correggere il codice secondo DESIGN e riscrivere la prova
  "Nome non si muove" di `prove\da-verificare.md` (tolta il 2/12 in 3dc5b24).
