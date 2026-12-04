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
  liste non si comportano allo stesso modo. Deduzione di Claude il 4/12, da verificare: è la
  stessa regola (DESIGN, "si chiude … se la vista passa tra Elenco e Dettagli o Icone";
  `mqAxisLost` in `listmouse.cpp`), che chiude il rettangolo solo quando le linee cambiano asse;
  nell'anteprima lo zoom restava in Icone. Se nella lista uno zoom dentro Icone lo lascia
  continuare, la voce si toglie.

## Da correggere

- [ ] **Chiudere una finestra costa a volte 30–55 ms in `WM_CLOSE`** (visto da Claude nel 038,
  registro del 3/12 e del 4/12, "messaggio lento 0x0010", anche con finestre non ultime; c'era già
  prima delle correzioni del controllo). La finestra sparisce subito dopo e nessuno aspetta.
  `WM_DESTROY` non è mai comparso da solo come messaggio lento (oltre 25 ms): il tempo può essere
  fuori dal nostro gestore, in `DestroyWindow` (finestre figlie con la swapchain, DWM). *Dal 4/12
  notte* `WM_CLOSE` misura le parti quando la chiusura è lenta (righe `chiusura: …`, elenco in
  ARCHITETTURA, "Misure e diagnostica"); nelle prove `giri 10` e `tre 012` di quella notte non è successo. Alla
  prossima volta che compare: leggere le righe e decidere se spostare qualcosa su un thread.

- [ ] **Una rilettura in più aprendo una cartella con sottocartelle non lette da un'ora** (visto il
  2/12 notte nella cartella di `prove\cartella.sh`, "2 notifiche · 1 ricariche" in F12; *causa
  trovata* il 4/12 notte). Leggere una sottocartella (dimensioni, anteprima, [z]f stesso) aggiorna
  la sua ora dell'ultimo accesso, perché su questo PC la gestisce il sistema
  (`fsutil behavior query disablelastaccess` = 2), e l'osservatore riceve "modificato" su di lei
  anche senza `FILE_NOTIFY_CHANGE_LAST_ACCESS`: si rilegge tutta la cartella per niente. Provato
  senza [z]f con un osservatore in Python: elencare `foto` e `documenti` dà una notifica ciascuna
  (`lavoro` no: l'aveva appena letta Compress-Archive); creazione, scrittura e "cambio" della
  cartella restano uguali, cambia solo l'accesso. Proposta (da provare): `ReadDirectoryChangesExW`
  con `ReadDirectoryNotifyExtendedInformation` (Windows 10 1709+) in `watch.cpp`, e una notifica
  fatta solo di "modificato" con data di scrittura e di cambio anteriori all'inizio della lettura
  non rilegge; dove non c'è (rete, FAT) resta com'è ora. In una cartella con molte sottocartelle è
  una lettura intera in più alla prima apertura.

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

- [ ] **Un "messaggio lento 0x0020" (WM_SETCURSOR) di 27,8 ms all'avvio** (z-f-dev, 30/11, prove
  del prompt 009): il mouse era sopra la finestra mentre compariva. Il gestore fa solo test di
  posizione in memoria; al riavvio nello stesso punto non si è ripetuto. Forse il primo
  caricamento del cursore di Windows: da guardare se torna.
