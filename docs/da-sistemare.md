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

- [ ] **"Present lento" alla prima immagine di una finestra nuova** (registro delle prove di Claude
  del 4/12 sera, da capire; `render.cpp`, `A.firstGpuPresent`): una delle tre finestre aperte con
  Ctrl+N ha scritto `Present lento 17,28 ms` subito prima di `finestra nuova: contenuto 44,20 ms`.
  Forse è la swapchain nuova, come "primo Present GPU" all'avvio, e la voce dovrebbe chiamarsi così
  (e stare tra le voci normali di `/prova` §6); se no, un rallentamento vero da guardare.

- [ ] **Una giunzione aperta come cartella, rinominata da fuori: la lista resta sul nome vecchio**
  (controllo del 4/12, da verificare; `watch.cpp`, `pathShown`). Se la cartella aperta è proprio
  una giunzione (`C:\Users\utente\Documenti` → `D:\Documenti`), `GetFinalPathNameByHandleW` dà la
  destinazione, che non cambia rinominando la giunzione: `pathShown` ridà il percorso mostrato,
  `onDirMoved` lo prende per "tornata al suo nome" e la lista resta su un percorso che non c'è più.
  Prima seguiva la destinazione (`D:\Documenti`). Caso raro; proposta: se dopo la rimozione segnalata
  dalla cartella sopra il percorso è uguale a quello osservato (con le maiuscole), mandare quello vero.
  Simile e raro: la cartella sopra rinominata tra la sua apertura e `finalPathOf(c->parent)` dà
  radici sbagliate (proposta: se gli ultimi nomi di `par` e del percorso vero differiscono, niente
  radici).

- [ ] **`thQueuesTakeBack` con le code miste, non misurato** (controllo del 4/12, `thumbs.cpp`).
  Quando tutte le richieste sono di questa finestra e lista si fa lo scambio; con richieste di
  altre finestre o dell'altra lista la coda si conta e poi si ricostruisce, due passate sotto
  `THS.lock`. Da misurare con qualche migliaio di richieste e due finestre in Icone.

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

- [ ] **Build zig di prova senza toccare `build\z-f-dev.exe`** (prompt 032, strumenti). Nel 032 il
  comando zig con `-Wall -Wextra` (quello della skill `/prova`, sezione 1) è stato scritto a mano
  4 volte, con l'uscita nello scratchpad per non sostituire l'exe MSVC da misurare, una volta con
  e una senza `ZF_DEV`. `build_zig.bat` non ha `-Wall -Wextra` e scrive sempre `build\z-f-dev.exe`:
  gli servono gli avvisi e un'uscita a scelta (o una modalità "verifica" che compila le due
  varianti e dice solo gli avvisi).

- [ ] **Due notifiche e una rilettura da sole aprendo la cartella di `prove\cartella.sh`** (visto
  il 2/12 notte provando l'osservatore, causa non cercata). Aperta la cartella di prova (con
  collegamento, zip, json, file nascosti) e senza toccare niente, F12 dice "2 notifiche · 1
  ricariche" poco dopo l'apertura, anche aspettando 3 s dopo averla creata; in una cartella con
  solo tre `.txt` 0 e 0. Forse [z]f stesso tocca qualcosa leggendola (destinazione del
  collegamento, icone della shell, anteprima del primo elemento) e l'osservatore lo vede: una
  lettura in più a ogni apertura di cartelle così. Da cercare togliendo un tipo di file alla volta.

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
