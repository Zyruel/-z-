# Prove da fare a mano

Solo le prove che restano: quella fatta si toglie (`docs/README.md`), e cosa è stato provato, da
chi e come resta nella storia di git di questo file. Una prova fatta solo in parte resta come voce
aperta, con tra parentesi la parte già provata. Le sezioni vanno dalla più nuova, in cima, alla più
vecchia, senza numero: `## Titolo (z-f-dev, mese anno)`, e un rimando le cita per titolo. Una
prova che Claude non può fare (un giudizio a occhio, 175%, un tasto tenuto, un'altra app, una rete
o un server veri) non sta qui: va in `prove/solo-zyruel.md`, con la marca `(Zyruel)` o `(lavoro)`
all'inizio, nella sezione con lo stesso titolo. Qui restano le prove che Claude può fare con lo
schermo (`/prove-schermo`) o con gli script. Le voci vecchie si segnano quando una sessione di prove
le incontra. Le idee per dopo sono in `docs/z-f/idee.md`, le piccole cose da sistemare in
`docs/z-f/da-sistemare.md`; le versioni vecchie sono in `build\` (`z-f-0.N.exe`).

## [z]t: le prove con i diritti (prompt 233, z-t-dev, dicembre 2026)

Venivano da `prove/solo-zyruel.md`: Zyruel risponde alle richieste di Windows, il resto lo fa lo script del prompt 233.
 I servizi sono quelli finti dello script (`z-t-prova-…`), mai quelli del PC, anche dove una voce ne nomina uno vero.

- [ ] "Riavvia come amministratore" dal menu di una riga dei Servizi, con un filtro scritto:
      accettando, [z]t si riapre sui Servizi con lo stesso filtro e lo scudo in `C_ACCENT`.
- [ ] con i diritti, Ferma su un servizio avviato: la riga dice "Arresto…" subito, poi
      "Fermo", e l'avviso "… fermato"; Avvia lo riporta ad "Avviato" passando da "Avvio…"; Riavvia
      passa da "Arresto…" ad "Avvio…" e torna "Avviato", con un PID nuovo se il servizio ha un
      processo suo.
- [ ] con i diritti, Ferma su un servizio da cui altri dipendono (per esempio "Chiamata di
      procedura remota (RPC)" non si ferma): l'avviso dice perché, la riga torna com'era.
- [ ] con i diritti, Avvia su un servizio Disabilitato: l'avviso "… è disabilitato: non si
      avvia"; il tipo di avvio non cambia.
- [ ] con i diritti, più righe scelte (avviate e ferme insieme): Avvia agisce solo sulle
      ferme, Ferma solo sulle avviate, e l'avviso conta i servizi.
- [ ] con i diritti, filtro Stato "Avviato" e gruppi per Avvio, il mouse sulla tabella: fermato un servizio dal
      menu, la riga resta finché il mouse è sulla tabella; un clic su un'intestazione di gruppo chiude e apre solo quel
      gruppo; uscendo dalla tabella la riga sparisce (Claude, 31/12: lo stesso sulle App di avvio, su chiavi finte, va bene).
- [ ] con i diritti, un servizio fermato con il mouse fermo sul suo PID: mano e sottolineatura spariscono
      (Claude, 31/12: mano, `C_TEXT` e sottolineatura sul PID, niente sulla cella vuota e a sinistra del numero).
- [ ] [z]t con i diritti (lo scudo) e un file trascinato da Esplora file o da [z]f, che non li hanno: il
      trascinamento arriva, e dopo il rilascio [z]t è davanti (prima di Canc, guardarlo).
- [ ] con i diritti, una cartella e una DLL di sistema trovano anche i processi degli altri utenti, e
      l'avviso "Senza diritti si cerca solo tra i processi dell'utente" non compare.
- [ ] **Diritti**: lo scudo in fondo a destra (o "Riavvia come amministratore" nel menu)
      apre la richiesta di Windows; accettando [z]t si riapre con i diritti, nella stessa parte e
      con lo stesso filtro, lo scudo è azzurro e dopo l'avvio non resta una finestra vecchia;
      rifiutando un avviso lo dice e [z]t resta com'è; con i diritti Canc su un programma
      innocuo aperto come amministratore (un Blocco note) non dà più "Accesso negato" (mai su un processo
      di Windows: terminarne uno critico ferma il PC con una schermata blu); le impostazioni dell'istanza con i
      diritti sono quelle di `%APPDATA%` dell'utente che ha accettato.
- [ ] **Processi critici, con i diritti:** un solo Canc su `csrss.exe` deve dare l'avviso "è indispensabile a
      Windows" e nessuna domanda; se compare "Terminare?" non ripremere: Esc, e scriverlo in `da-sistemare.md`. Serve
      una build da `d9a4c6b` o dopo (una più vecchia non ha la protezione: con quella non si preme). Meglio prima
      `z-t-dev.exe`: il controllo è lo stesso, viene prima del blocco di prova, e se sbagliasse il blocco («Build di
      prova: …») fermerebbe comunque il gesto.
- [ ] **Apri percorso con i diritti** (lo scudo azzurro) apre Esplora file anche con [z]f predefinito.

## [z]t: le prove a PC libero (prompt 234, z-t-dev, dicembre 2026)

Venivano da `prove/solo-zyruel.md`: vogliono il mouse vero, gli appunti o lo schermo. L'elenco delle App di avvio si legge
soltanto. La finestra che chiede di salvare si prova con `processo-prova.exe ignora`, che non si chiude; a 175% si prova
con `--scala=1.75`.

- [ ] In `build\z-t-dev.exe`, con `build\processo-prova.exe dorme` avviato (un file che nessuno tiene aperto
  non dà righe), un clic nel campo del filtro, poi `build\processo-prova.exe` trascinato davvero da Esplora file sulla
  finestra: la casella non c'è più e Canc chiede «Terminare?». **Prima di premerlo** guarda se dopo il rilascio [z]t è
  la finestra con la tastiera: se non lo è, Canc andrebbe a Esplora file e lì eliminerebbe il file trascinato (non
  premerlo). Da [z]f va bene (Claude, 31/12, mouse vero, dopo la correzione: uno e più file, e dalla parte Servizi, [z]t
  viene davanti e Canc arriva a lui); da Esplora file non è provato.
- [ ] A 175%, con `build\z-t-dev.exe --new-window`: l'icona nella barra del titolo, nella
      barra delle applicazioni e in Alt+Tab è "[t]", nitida, senza alone scuro; è diversa da quella
      di [z]f ("[f]") quando le due app sono aperte insieme.
- [ ] l'elenco di [z]t è quello di Gestione attività, scheda App di avvio: le stesse voci, gli
      stessi stati. Da guardare: le voci di Citrix in `HKLM\…\Run` (Analytics, Connection Center,
      Redirector, Device Posture) per [z]t sono accese, perché `StartupApproved\Run` non le nomina; le
      spegne solo `StartupApproved\Run32`, che vale per `WOW6432Node\…\Run`, dove adesso non ci sono.
      Se Gestione attività le dà spente, Windows legge Run32 anche per Run e [z]t va corretto.
- [ ] **Apri percorso** (Ctrl+Invio, o il percorso nel pannello): si apre la cartella
      dell'exe con l'exe selezionato, in [z]f se è il file explorer predefinito, altrimenti in
      Esplora file; con più righe selezionate si apre quella del cursore, e senza percorso (un processo di
      sistema) c'è un avviso e basta.
- [ ] **Copia** (Ctrl+C): incollata altrove, la riga è testo con le colonne che si
      vedono separate da tabulazioni; avviso "Riga copiata"/"Righe copiate".
- [ ] **Una finestra vera che chiede di salvare:** in `build\z-t.exe` ricompilato (`z-t-dev.exe` agisce solo su
      `processo-prova.exe`), un Blocco note di prova con del testo e un solo Canc: il Blocco note chiede se salvare, la riga
      dice "Chiusura…" e dopo 2 s "Terminare?"; annullando nel Blocco note la domanda si toglie con Esc e non si perde
      niente.
- [ ] [prompt 107, la barra di scorrimento di Prestazioni] In z-t-dev con "Per processore" aperto, mouse vero (a 175% e a 100%): il cursore si prende e si trascina fluido fino in fondo, un clic sulla traccia lo porta lì e continua a trascinare, Esc a metà trascinamento rimette la pagina com'era, Alt+Tab a metà non lascia la pagina attaccata al mouse; la barra a misura delle tabelle (larghezza, margine, pillola), la griglia non cambia larghezza quando la barra compare. Con i messaggi alla finestra (96 DPI) tutto questo è provato, tranne l'aspetto a 175% e Alt+Tab vero (WM_CAPTURECHANGED simulato).
- [ ] [da «[z]t: finestra, elenco dei processi, aggiornamento al secondo (prompt 071)»] A 175%, in `build\z-t-dev.exe`: le colonne PID, CPU, Memoria e I/O larghe abbastanza per "999,9 MB" e "99,9 MB/s", le icone degli exe nitide, la barra in fondo con il conteggio e il filtro.

## I tooltip dei testi troncati del pannello (prompt 230, z-t-dev, dicembre 2026)

Il contenuto è provato a messaggi (`prove\zt-blocco-prova.py`); il tooltip vero vuole la finestra attiva:
- mouse fermo su una riga di comando lunghissima: il tooltip sta tutto nella finestra e finisce con «…»;
- mouse fermo su un figlio con il nome troncato, finché quel figlio finisce: il tooltip si chiude, non
  resta con il nome di prima;
- mouse fermo su un processo che non si apre, a pannello chiuso: la riga «Accesso negato».

## Il cursore del mouse al primo movimento (prompt 229, z-t-dev, dicembre 2026)

Provato a messaggi (`prove\zt-blocco-prova.py --caso "cursore del mouse"`), chiedendo il cursore per un punto dato.
Col mouse vero:
- un solo salto del mouse su un totale della barra laterale (mano), sul suo bordo (ridimensiona) e su una voce
  (freccia): il cursore giusto subito, senza un secondo movimento.

## Le tre correzioni del rilascio della 1.0.0-beta.18 (z-f-dev, dicembre 2026)

Scritte durante il rilascio: compilate e rilette, mai provate sull'app. Sono nella beta.18 pubblicata.

- Rinominare la cartella A confermando col clic sulla riga e, senza toccare z-f-dev, aprire da fuori il percorso di
  prima (`z-f-dev.exe <percorso di A>`): un avviso o l'errore di cartella che non c'è, mai niente in silenzio.
- Nel confronto, con una rinomina ancora in corso sulla voce sotto il cursore, non selezionata, Ctrl+Alt+→ su altre
  voci selezionate: la copia parte, senza «Rinomina in corso». Con la voce rinominata selezionata, l'avviso esce.
- «Vai a», un comando su un percorso lento a verificare, Invio, e nel frattempo la cartella aperta cambia (una
  rinomina finita): l'anello resta e, senza esito, la voce scelta si apre a 1,5 s dal primo Invio, non oltre.

## Trascinare sul nome che si sta scrivendo (prompt 215, z-f-dev, dicembre 2026)

Provato con un messaggio di prova che chiama la destinazione del trascinamento (`prove\filtro-casella-prova.py --caso
"trascinare sulla cartella"`), senza un trascinamento vero.

- F2 su una cartella, un nome scritto e non confermato, un file trascinato da una finestra di Explorer aperta dalla
  prova (`Prova.explorer`, `Prova.trascina`) sulla sua riga: cursore di divieto, nessuna etichetta «Sposta in …»; al
  rilascio non succede niente e la casella resta.

## Totali al ritorno sulla finestra (prompt 215, z-f-dev, dicembre 2026)

Provato a messaggi (`prove\confronto-messaggi-prova.py cache-altro-lato` e `collegamenti-al-ritorno`, con il
`WM_ACTIVATE` mandato dalla prova). Con il primo piano vero:
- due finestre di z-f-dev su cartelle con sottocartelle grandi e la «Dimensione cartelle» accesa, passando dall'una
  all'altra col mouse prima che il conto finisca: quella davanti riprende a contare senza altri gesti.

## Le prove del programma minimo che vogliono il primo piano (motore, dicembre 2026)

Le altre di `prove\motore-prove.py` passano; queste tre Windows non le lascia passare davanti a un programma di un
altro, e lo script le dà per non provate:
- da un terminale in primo piano, `python -I -X utf8 prove/motore-prove.py`: `popup`, `icona` e `solo-icona` `ok`
  (`popup` provata solo sulle righe di giri vecchi del registro, `icona` mai per intero).
