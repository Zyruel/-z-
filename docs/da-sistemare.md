# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

- [ ] **Preferito-file diventato cartella, clic e subito un'altra cartella: l'avviso non si vede**
  (prove a schermo di Claude, 2/12 sera, due volte; prova in `prove\da-verificare.md`, "Preferiti-
  file, avvisi e anello"). Un preferito-file in una cartella di prova, il file rinominato e una
  cartella creata col suo nome, poi il clic sul preferito e il clic su un preferito-cartella mandati
  insieme alla finestra per PID: si resta nell'altra cartella (Indietro porta a quella di prima, non
  al preferito) e il preferito diventa cartella, ma "Il preferito … ora è una cartella: si apre con
  un altro clic" non compare (barra guardata ogni 0,6 s per 4 s). Sospetto: l'esito arriva mentre
  l'altra cartella si sta caricando, `notice` in `onFavOpen` (`sidebar.cpp`) scrive `A.error` e
  `onListing` (`app.cpp`, "if (A.noticeKeep) … else A.error.clear()") lo cancella quando la lista
  arriva. Deduzione dal codice, non verificata con il registro.

- [ ] **Copia "nome (2)" nell'anteprima di una cartella, nascosta dal filtro dell'anteprima:
  l'avviso è "2 elementi copiati in lavoro"** (prove a schermo di Claude, 2/12 sera, due volte;
  prova in `prove\da-verificare.md`, "Preferito-file con la rete caduta; avviso della copia
  nascosta"). Cartella `lavoro` selezionata, anteprima in basso, due file grandi copiati e incollati
  con la tastiera nell'anteprima, filtro "txt" scritto nell'anteprima prima di incollare o durante
  la copia: le copie si fanno in `lavoro`, nell'anteprima il filtro le nasconde, ma l'avviso nella
  barra della lista è quello di una copia altrove, non "Copie create, la prima è …, nascosta dal
  filtro" come nella lista principale. Sospetto: in `fileops.cpp`, esito della copia, il ramo
  `copyHere` per l'anteprima (`PV.selectNote`) o `selMark` con `previewPaneFor` non vale qui, o
  l'avviso "nascosta" di `app.cpp` (intorno a "nascosta dal filtro") è solo della lista principale.

- [ ] **Doppio clic sul cestino della tendina dei profili col secondo rilascio su "Crea profilo…":
  si apre la casella del nome** (prove a schermo di Claude, 2/12 sera; prova in
  `prove\da-verificare.md`, "Profili e barra del titolo"). Pressione, rilascio e doppio clic sul
  cestino dell'ultimo profilo, poi il rilascio sulla voce sotto, "Crea profilo…" (messaggi mandati
  per PID come li manda Windows): compare "Nome del profilo". Sulla voce di un profilo invece non
  si apre niente, come vuole la prova. In `profMenuExec` (`profiles.cpp`) il ramo di
  `M_PROFILE_NEW` viene prima del controllo `A.menu.pressedDbl`, che il commento vuole valido anche
  "sulla voce accanto". Innocuo (Esc chiude la casella), ma contro la regola.

- [ ] **Una rilettura in più dopo una navigazione arrivata entro `WATCH_BATCH` da un cambiamento**
  (trovato il 2/12 col registro, cercando la causa delle due voci di Nuova cartella e preferito).
  Il timer 3 dell'osservatore (`onDirChanged`, `watch.cpp`), armato da un cambiamento della
  cartella che si lascia, sopravvive a `navigate` e a `startWatch`: scatta dopo `onListing` e
  `requestRefresh` rilegge la cartella appena arrivata, che la lettura della navigazione ha già
  fresca. Misurato in una copia strumentata: Nuova cartella e subito il clic sul preferito della
  stessa cartella, lettura completa a .586 e rilettura a .646 con le stesse voci. Costa una lettura
  per navigazione, solo in quella finestra di 50 ms. Proposta di Claude: in `onListing` (lettura
  riuscita, non di ricarica) `KillTimer(3)` e `A.changePending = false`, come già
  `A.refreshAgain = false`; nel ramo d'errore il timer resta, perché si resta nella cartella.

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
  resta fermo nella colonna e il cestino entra alla sua sinistra?

- [ ] **Uno strumento di prova fatto a mano nel prompt 009** (`prove\`): uno script che manda
  movimento e clic insieme alla finestra di un PID in un punto dello screenshot (come
  `rotella.py`), per i clic durante una dissolvenza (quello dei dati di rete è fatto:
  `prove\rete-prova.sh`). Proposta: `prove\clic.py`, da scrivere in una sessione con lo schermo:
  un `WM_MOUSEMOVE` mandato alla finestra fa partire `TrackMouseEvent`, che dà subito
  `WM_MOUSELEAVE` se il mouse vero non è sopra la finestra, e il codice che legge
  `GetCursorPos`/`GetKeyState` non vede il clic mandato; serve provarlo con il mouse vero portato
  prima sulla finestra dallo strumento dello schermo.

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
  anche le miniature visibili sono circa un terzo.

- [ ] **Molte schede in una finestra stretta finiscono sotto riduci, ingrandisci e chiudi**
  (`tabs.cpp`, `tabWidth`; trovato provando il prompt 013, l'1/12). Una scheda non scende sotto
  `TAB_MIN`: al minimo della finestra (420 px logici) senza profilo 6 schede ci stanno, 9 no, e le
  ultime con "+" si disegnano sopra i pulsanti di sistema (il nome di un profilo ora si toglie
  prima, `titleLayout`: lo stesso limite di 9). Proposta: sotto `TAB_MIN` le schede si stringono
  ancora fino al solo titolo accorciato, o scorrono con la rotellina sulla barra delle schede.

- [ ] **Il pannello F12 in una finestra bassa è tagliato in alto** (trovato l'1/12): in una finestra
  alta 672 px fisici le prime righe ("Cartella corrente" e i tempi del frame) restano fuori, senza
  modo di vederle. Proposta: il pannello scorre con la rotellina, come la tendina dei profili.

- [ ] **Pannello F12 con l'anteprima in basso** (`render.cpp`, pannello statistiche; dal controllo
  delle correzioni dell'1/12, dubbio): il pannello sta tra la riga del percorso e le barre della
  lista, e con l'anteprima in basso le barre sono quelle sopra l'anteprima (`A.footY` = `A.prevY`):
  con la lista al minimo (`PREVIEW_LIST_ROWS`) ci stanno 2–3 righe per colonna e la maggior parte
  delle righe si perde. Proposta: con `A.prevBottom` il pannello copre anche l'anteprima, fino
  alle sue barre.

- [ ] **Cartella aperta rinominata da fuori mentre se ne apre un'altra** (`watch.cpp`,
  `onDirMoved`; dal controllo del 2/12, c'era già prima, probabile, non provato): durante
  `A.loading` l'osservatore è ancora sulla cartella aperta, e la sua rinomina chiama
  `navigate(n, …, true)`, che cambia `A.gen`: la lettura in corso si scarta e `A.loading` non torna
  più falso ("caricamento…" senza fine). Proposta: con `A.loading` non toccare `A.gen`, segnare il
  percorso nuovo e `A.refreshAgain`.

- [ ] **Destinazione di un collegamento nell'anteprima di una cartella** (`input.cpp`,
  `WM_LBUTTONDOWN`/`WM_LBUTTONUP`, e `listHoverAt`; letto nel codice il 2/12, dubbio, non provato):
  la pressione calcola `A.linkPress` nel `PaneScope` dell'anteprima, il rilascio confronta
  `A.linkPressFor` con la lista principale, e `listHoverAt` accende il fondo della destinazione
  solo nella principale. Se l'anteprima in Dettagli mostra la colonna Destinazione, lì il clic non
  apre niente. Da guardare a schermo prima di decidere se serve.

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

- [ ] **Tooltip delle voci sotto il pannello F12** (`tooltip.cpp`, `tipTarget`; visto a schermo
  l'1/12 sera, dubbio): col pannello F12 aperto, il mouse sopra il pannello mostra il tooltip
  della voce della lista o della barra laterale che sta sotto, disegnato sopra il pannello. Da
  capire se il pannello deve fermare l'hover come gli altri pannelli sovrapposti.
