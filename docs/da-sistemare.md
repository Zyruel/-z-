# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

- [ ] **Uno script per la prova di `preferiti.txt` senza schermo** (dal prompt 012, fatta a mano tre
  volte): scrivere in `%APPDATA%\z-f-dev\preferiti.txt` righe vecchie e nuove su una cartella di
  prova (file, zip, cartella segnata `file` per sbaglio, nome dato a mano), avviare z-f-dev,
  rileggere il file riscritto, chiudere per PID e rimettere il file di prima. Proposta:
  `prove\preferiti-formato.sh`, con il confronto col risultato atteso.

- [ ] **Il clic su un preferito-file con la rete appena caduta non mostra niente per 20–45 s**
  (`sidebar.cpp`, `favOpening`; dal controllo del prompt 012, dubbio). L'anello c'è solo se la voce
  ha già il glifo; senza, il glifo arriva dopo l'attesa, in silenzio. Proposta: l'anello nella
  colonna del glifo anche senza glifo quando `slowPath`, o "caricamento…" dopo `LOADING_AFTER` come
  per una cartella.

- [ ] **Copia "nome (2)", Nuova cartella e Annulla rileggono la cartella due volte in locale**
  (`fileops.cpp`, `onFileJob` e `onFsDone`; dal controllo del prompt 011, dubbio). Chiedono una
  rilettura per mettere il cursore sulla voce, che si somma a quella dell'osservatore, spesso già
  arrivata. Proposta: se la voce è già in `A.cur` (o nell'anteprima) selezionarla subito, senza
  rilettura.

- [ ] **Copia "nome (2)" nascosta senza avviso se intanto si è cambiata selezione** (`fileops.cpp`,
  `onFileJob`; dal controllo del prompt 011, dubbio). Se durante la copia si scrive un filtro o
  si chiude un gruppo, `selMark` cambia: niente cursore e niente avviso, anche se la copia resta
  nascosta. Proposta: tenere l'avviso senza spostare il cursore, o dire in DESIGN §7 che
  l'avviso c'è solo col cursore.

- [ ] **"Ricollega" mentre la cartella si sta ancora aprendo** (`tabs.cpp`, `hereNow`/`stillAt`;
  `sidebar.cpp`, `onNetDone`; dal controllo prima della 1.0.0-beta.10, probabile, non provato).
  `stillAt` vuole `!A.loading`: clic su un preferito di rete spento, la lettura resta appesa
  20–45 s, intanto "Ricollega…" riesce; arriva solo "Unità G: ricollegata" e la cartella non si
  apre, anche se non si è andati altrove. Proposta: `hereNow` ricorda la cartella che si sta
  aprendo, non solo `A.cur->path`; oppure si accetta e si scrive in ARCHITETTURA.

- [ ] **Rilettura dei link di riferimento nel Markdown** (`preview.cpp`, `pvMd`; dal controllo
  prima della 1.0.0-beta.10, dubbio). Si rilegge solo se `found.size() != defs.size()`: si
  confrontano i conteggi, non le etichette, e torna solo se `found` è sempre dentro `defs` (non
  trovato un caso contrario). Proposta: scriverlo nel commento, o confrontare le etichette.

- [ ] **Commento vecchio in `pvDrawNodeBox`** (`preview.cpp`): resta "hot: sotto il mouse" di
  quando `hot` era un `bool`; la riga sotto descrive già la dissolvenza. Proposta: toglierlo.

- [ ] **Il menu della finestra aperto con Alt+Spazio finisce nel registro** (`input.cpp`,
  `wndProc`, visto il 30/11 in z-f-dev nelle prove del prompt 008). `DefWindowProc` apre il menu
  dentro `WM_SYSCHAR`, che non è tra i messaggi esclusi dalla misura: "messaggio lento 0x0106"
  lungo quanto il menu resta aperto (7,3 s nella prova), tempo dell'utente. C'era già prima del
  prompt 008. Proposta: un contatore in `WM_ENTERMENULOOP`, guardato come `g_shellCalls`.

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

- [ ] **Percorsi di rete verso una sottocartella o un percorso con lettera** (`sidebar.cpp`,
  `sideSlowThread`; `crumbs.cpp`, `crumbsBuild`; visti il 30/11 nelle prove del prompt 009 con un
  percorso di rete di prova verso una cartella su C:, c'erano già). `volumeRead` chiede
  `GetVolumeInformationW` sul percorso intero, che vuole la radice del volume: su `C:\…\cartella`
  dà 144 (`ERROR_DIR_NOT_ROOT`, provato) e la voce ha il glifo "non raggiungibile (codice 144)"
  anche se si apre; su `\\server\condivisione\cartella` è da verificare (la documentazione
  Microsoft chiede la radice, non provato su una condivisione vera). E il primo segmento del
  percorso di ogni cartella su C: prende il nome di quel percorso di rete ("Questo PC › zz-prova ›
  Users"): `crumbsBuild` prende l'ultima voce di `A.drives` con la stessa lettera, senza guardare
  se è un'unità. Proposta: lo spazio dalla radice (`volumeOf(path)` più la barra) e in
  `crumbsBuild` solo le voci `drive`.

- [ ] **Il glifo di un preferito scivola via da sotto il mouse** (DESIGN §7, scelta di Zyruel: il
  cestino entra e spinge il glifo a sinistra). Arrivando sul glifo dalla lista, in circa 100 ms il
  glifo si sposta di una colonna e sotto il puntatore entra il cestino: un clic poco dopo arma il
  cestino ("Togli?") invece di aprire il menu del glifo. È ciò che si era visto il 29/11 (n. 27
  della revisione, che correggeva solo il clic durante la dissolvenza: fatta nel prompt 009).
  Domanda per Zyruel: va bene così (la conferma sul posto non toglie niente da sola) o il glifo
  resta fermo nella colonna e il cestino entra alla sua sinistra?

- [ ] **Due strumenti di prova fatti a mano nel prompt 009** (`prove\`): uno script che manda
  movimento e clic insieme alla finestra di un PID in un punto dello screenshot (come
  `rotella.py`), per i clic durante una dissolvenza; e uno che crea e toglie i dati di prova della
  rete (percorsi di rete di prova verso cartelle locali in Network Shortcuts, preferiti finti in
  `%APPDATA%\z-f-dev`), fatti a mano due volte; i preferiti finti una terza nel prompt 010 (con
  uno script Python nello scratchpad che li aggiunge e rimette il file di prima). Proposta:
  `prove\clic.py` e `prove\rete-prova.ps1`.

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

- [ ] **Due clic centrali rapidi su una scheda con "Vai a" aperto chiudono anche la scheda**
  (`input.cpp`, `WM_MBUTTONDBLCLK`; dal controllo dell'1/12, sicuro, raro). Con la tenuta delle
  schede attiva il primo clic chiude "Vai a", il secondo arriva come doppio clic e chiude la scheda;
  col tasto sinistro no, perché `gotoDblClk` guarda `GT.closedAt`. Proposta: aggiungere alla
  condizione `!gotoIsOpen() && nowMs() - GT.closedAt >= GetDoubleClickTime()`.

- [ ] **Un doppio clic sulla × con due schede chiude la finestra** (`input.cpp`, `WM_LBUTTONDBLCLK`
  e `WM_MBUTTONDBLCLK`, `tabClose`; dal controllo dell'1/12, da decidere con Zyruel). Con la
  tenuta il secondo clic chiude la scheda arrivata sotto il mouse; se è l'ultima, `tabClose` manda
  `WM_CLOSE`. Prima il doppio clic ne chiudeva una sola. Proposta di Claude: nei due rami del
  doppio clic `A.tabs.size() > 1`, così la finestra si chiude solo con un clic suo; l'alternativa è
  lasciarlo com'è, come nei browser (DESIGN §7, "il doppio clic conta come due clic").

- [ ] **La × evidenziata resta sulla scheda sbagliata dopo Ctrl+T o Ctrl++ col mouse fermo sulla
  barra** (`app.cpp`, `titleHoldRelease`; `tabs.cpp`, `tabClose`; dal controllo dell'1/12,
  probabile, solo visivo). L'hover si rifà nel punto del cursore solo in `tabClose`: quando la
  tenuta finisce per una scheda nuova, il testo o le misure, le schede si riallargano ma
  `A.tabHover` resta quello di prima fino al primo movimento. Il clic usa già la geometria nuova.
  Proposta: le righe dell'hover di `tabClose` in una funzione (`tabHoverAtCursor`), chiamata anche
  da `titleHoldRelease`.

- [ ] **Commento `// altrove come prima` in `WM_MBUTTONDBLCLK`** (`input.cpp`; dal controllo
  dell'1/12, minore): parla del codice di prima. Proposta: "altrove il secondo clic centrale non fa
  niente (DefWindowProc)".

- [ ] **Pannello F12 con l'anteprima in basso** (`render.cpp`, pannello statistiche; dal controllo
  delle correzioni dell'1/12, dubbio): il pannello sta tra la riga del percorso e le barre della
  lista, e con l'anteprima in basso le barre sono quelle sopra l'anteprima (`A.footY` = `A.prevY`):
  con la lista al minimo (`PREVIEW_LIST_ROWS`) ci stanno 2–3 righe per colonna e la maggior parte
  delle righe si perde. Proposta: con `A.prevBottom` il pannello copre anche l'anteprima, fino
  alle sue barre.

- [ ] **Il rettangolo continua dopo una ricarica, ma dal punto di partenza di prima** (`listmouse.cpp`,
  `mqReload`; dal controllo delle correzioni dell'1/12; visto a schermo l'1/12 sera: partito da
  file-30, dopo un file nuovo in cima la selezione è file-25…29). La selezione di
  prima del clic e l'ancora si rifanno per nome, ma `MQ.x0`/`MQ.y0` restano coordinate del
  contenuto: se la ricarica mette o toglie voci sopra la riga di partenza, il rettangolo parte da
  quella accanto (Download per data, un file nuovo in cima: entra nella selezione la voce di una
  riga sopra). Proposta: in `mqPress` ricordare la voce di partenza e in `mqReload` spostare
  `y0` (in Elenco `x0`) di quanto si è spostata la sua cella, a layout fatto.

- [ ] **`mqReload` ripete la rimappatura per nome di `listReload`** (`listmouse.cpp`, `app.cpp`; dal
  controllo delle correzioni dell'1/12, minore): selezione e ancora da un Listing vecchio a uno
  nuovo per `lowerName`, con lo stesso schema. Proposta: una funzione sola in `app.cpp` usata da
  tutte e due.

- [ ] **F5 non riconta le sottocartelle cambiate** (`dirsize.cpp`, `dirSizeForget` dalla ricarica
  in `app.cpp`; visto l'1/12, minore): la ricarica dimentica il totale della cartella aperta e di
  quelle sopra, non delle sottocartelle, che restano "fresche" per `DS_FRESH` (60 s): un file messo
  in una sottocartella non cambia la sua dimensione né il suo gruppo per Dimensione con F5, solo
  dopo un minuto. Proposta, da decidere con Zyruel: F5 (non le ricariche da notifica) dimentica
  anche i totali delle sottocartelle dirette.

- [ ] **Allargando Tipo o Data cede Nome, non Destinazione** (`app.cpp`, `layoutItems`, e
  `listmouse.cpp`, `colSetWidth`; visto l'1/12, da decidere): il commit a6150e0 dice "allargando
  Data o Dimensione, lo spazio lo cede Destinazione" e `prove\da-verificare.md` chiede "Nome non si
  muove", ma a finestra larga cede Nome (prende quello che avanza) e Destinazione resta com'è;
  Destinazione cede solo quando Nome è al minimo. Da decidere con Zyruel quale dei due vuole, poi
  correggere il codice o la prova.

- [ ] **Nodo XML chiuso con un tag lungo nell'anteprima stretta** (`preview.cpp`, `pvClosedRow`;
  visto a schermo l'1/12 sera, minore): se il tag che chiude è più largo del pannello
  (`</ElementoConUnNomeMoltoLungoPerLaProvaDelTaglio>` in un'anteprima di ~37 caratteri) esce dal
  bordo, e il tag che apre diventa solo "…>" anche quando resterebbe posto per l'inizio
  (`<Elem…>`). "… N voci" si vede e si clicca. Proposta: tagliare con "…" anche il tag che chiude
  quando da solo non ci sta.

- [ ] **`prove\avvio.bat` non confronta due build** (strumento; visto l'1/12 chiudendo il prompt
  013, proposta): i giri alternati della build di prima e di quella nuova, con o senza un file di
  `%APPDATA%\z-f-dev` e con argomenti (`--profilo=`), e le mediane li ha fatti uno script scritto
  sul momento nello scratchpad, come nei prompt prima. Proposta: un `prove\avvio-confronto.sh`
  con i casi come argomenti e le mediane in fondo, citato in `/prova` sezione 7.

- [ ] **Tooltip delle voci sotto il pannello F12** (`tooltip.cpp`, `tipTarget`; visto a schermo
  l'1/12 sera, dubbio): col pannello F12 aperto, il mouse sopra il pannello mostra il tooltip
  della voce della lista o della barra laterale che sta sotto, disegnato sopra il pannello. Da
  capire se il pannello deve fermare l'hover come gli altri pannelli sovrapposti.
