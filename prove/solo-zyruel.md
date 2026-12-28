# Prove che solo Zyruel può fare

Le prove aperte che Claude non può fare, tolte da `da-verificare.md` il 9/12/2026. Ogni voce
comincia con la sua marca:

- `(Zyruel)`: serve il tuo PC o la tua mano: il monitor a 175%, un'altra app (il desktop, il
  browser), un'unità o un telefono veri, il registro di Windows, un giudizio a occhio o una scelta.
  Un tasto tenuto mentre il mouse è premuto e un trascinamento da o verso una finestra di Explorer
  aperta dalla prova li fa Claude con `Prova.trascina` e `Prova.explorer` (`finestre-prova.py`,
  prompt 137), a PC libero.
- `(lavoro)`: serve una rete o un server veri (una condivisione, un NAS, un'unità di rete).
  Un'unità di rete `Z:` vera sul PC stesso la dà `prove\rete.ps1` (prompt 138, 18/12: condivisione
  SMB sul loopback, `su|cade|torna|giu`, un UAC per creare o togliere la condivisione, che accetta
  Zyruel): le voci che chiedono solo un'unità di rete le prova Claude. Restano `(lavoro)` quelle che
  vogliono un server che non risponde (attese di secondi: sul loopback la condivisione tolta dà
  errore subito, e un'unità non si collega a un indirizzo che non risponde), il mouse vero sopra un
  elemento (l'hover non resta con i messaggi), i dialoghi di Windows (Connetti, Ricollega…), una
  condivisione lenta o una cartella del telefono.

Le voci già marcate `(Zyruel)` o `(lavoro)` sono le originali; quelle a cui la marca è stata
aggiunta il 9/12 sono dedotte da Claude dal testo (`(lavoro)` se nomina un server, un NAS o una
rete, `(Zyruel)` per il resto): se una marca è sbagliata, o una voce la sa fare Claude, rimettila in
`da-verificare.md`. La «Passata a 175%», quando c'è, sta in cima e raccoglie le prove da fare sul
monitor di Zyruel, con la sezione di origine tra parentesi quadre; le altre sezioni vanno dalla più
nuova alla più vecchia, con lo stesso titolo di `da-verificare.md`, e valgono le stesse regole: la prova fatta si toglie (cosa è stato provato, da
chi e come resta nella storia di git), una prova fatta solo in parte resta con tra parentesi la
parte già provata. Le prove da fare con lo schermo, a PC libero, sono in `da-verificare.md`
(`/prove-schermo`). **Le voci scadono:** a ogni rilascio quelle delle sezioni di due versioni
prima si tolgono, dopo il sì di Zyruel (`/rilascio` §2); resta solo chi porta `(Zyruel,
importante)` o `(lavoro, importante)`.

## [z]t: un file trascinato e la tastiera (prompt 187, z-t-dev, dicembre 2026)

- [ ] (Zyruel) In `build\z-t-dev.exe`, con `build\processo-prova.exe dorme` avviato (un file che nessuno tiene aperto
  non dà righe), un clic nel campo del filtro, poi `build\processo-prova.exe` trascinato davvero da Esplora file sulla
  finestra: la casella non c'è più e Canc chiede «Terminare?». **Prima di premerlo** guarda se dopo il rilascio [z]t è
  la finestra con la tastiera: se non lo è, Canc andrebbe a Esplora file e lì eliminerebbe il file trascinato (non
  premerlo). Deciso il 24/12/2026: se succede, [z]t viene in primo piano al rilascio (`da-sistemare.md`).

## [z]t: l'icona "[t]" (prompt 105, z-t-dev, dicembre 2026)

Claude ha letto l'icona dal `.exe` (`PrivateExtractIcons`) a 28, 32 e 56 px: "[t]" in blu su
quadrato arrotondato scuro, parentesi e lettera nitide. La finestra di prova avviata a icona non si
cattura, quindi barra del titolo e barra delle applicazioni non le ha viste nessuno.
- [ ] (Zyruel) A 175%, con `build\z-t-dev.exe --new-window`: l'icona nella barra del titolo, nella
      barra delle applicazioni e in Alt+Tab è "[t]", nitida, senza alone scuro; è diversa da quella
      di [z]f ("[f]") quando le due app sono aperte insieme.

## [z]t: App di avvio, sul registro vero (prompt 076, fase 3, z-t-dev, dicembre 2026)

Claude ha provato accendere e spegnere solo su chiavi di prova (`--avvio-prova=<chiave>`, sotto
`HKCU\Software\z-t-prova`): il tuo registro l'ha soltanto letto. Meglio su una voce che non serve
all'avvio (la si rimette com'era subito dopo).
- [ ] (Zyruel) l'elenco di [z]t è quello di Gestione attività, scheda App di avvio: le stesse voci, gli
      stessi stati. Da guardare: le voci di Citrix in `HKLM\…\Run` (Analytics, Connection Center,
      Redirector, Device Posture) per [z]t sono accese, perché `StartupApproved\Run` non le nomina; le
      spegne solo `StartupApproved\Run32`, che vale per `WOW6432Node\…\Run`, dove adesso non ci sono.
      Se Gestione attività le dà spente, Windows legge Run32 anche per Run e [z]t va corretto.
- [ ] (Zyruel) spegni con un clic sull'interruttore una tua voce (per esempio Steam): in Gestione
      attività risulta "Disabilitato"; dopo un riavvio di Windows non parte. Riaccendila con Spazio.
- [ ] (Zyruel) con i diritti ("Riavvia come amministratore" dal menu: [z]t si riapre sulle App di avvio),
      spegni e riaccendi una voce "Registro di tutti" o "Cartella di tutti"; senza diritti l'avviso
      "App di avvio di tutti gli utenti: servono i diritti di amministratore" e la voce non cambia.
- [ ] (Zyruel) a 175%: l'interruttore nella colonna Stato (misura, colori sulla riga selezionata) e
      le parole di Dove (DESIGN §7, *Proposta*).

## [z]t: Servizi, le azioni (prompt 076, fase 2, z-t-dev, dicembre 2026)

Servono i diritti e servizi veri: Claude non avvia né ferma i servizi del tuo PC. Meglio su un servizio
che non serve in quel momento (per esempio "Spooler di stampa" senza stampe in corso).
- [ ] (Zyruel) "Riavvia come amministratore" dal menu di una riga dei Servizi, con un filtro scritto:
      accettando, [z]t si riapre sui Servizi con lo stesso filtro e lo scudo in `C_ACCENT`.
- [ ] (Zyruel) con i diritti, Ferma su un servizio avviato: la riga dice "Arresto…" subito, poi
      "Fermo", e l'avviso "… fermato"; Avvia lo riporta ad "Avviato" passando da "Avvio…"; Riavvia
      passa da "Arresto…" ad "Avvio…" e torna "Avviato", con un PID nuovo se il servizio ha un
      processo suo.
- [ ] (Zyruel) con i diritti, Ferma su un servizio da cui altri dipendono (per esempio "Chiamata di
      procedura remota (RPC)" non si ferma): l'avviso dice perché, la riga torna com'era.
- [ ] (Zyruel) con i diritti, Avvia su un servizio Disabilitato: l'avviso "… è disabilitato: non si
      avvia"; il tipo di avvio non cambia.
- [ ] (Zyruel) con i diritti, più righe scelte (avviate e ferme insieme): Avvia agisce solo sulle
      ferme, Ferma solo sulle avviate, e l'avviso conta i servizi.

## [z]t: la barra laterale con Processi e i totali (prompt 095, z-t-dev, dicembre 2026)

- [ ] (Zyruel) la barra di Rete si riempie scaricando un file grande, e il numero di Rete è quello di
      Gestione attività (non due o tre volte tanto: le interfacce filtro non contano); con il cavo
      staccato o il Wi-Fi spento Rete dice "0 KB/s";
- [ ] (Zyruel) a 175%: l'aspetto della barra, l'ordine delle voci e dei totali e le parole delle
      etichette (DESIGN §3, *Proposta*).

## [z]t: pannello di dettaglio e azioni sui processi (prompt 073, z-t-dev, dicembre 2026)

Non si possono fare senza toccare il tuo PC (il file explorer predefinito è [z]f, gli appunti
contengono altro, la richiesta di Windows vuole la tua mano):
- [ ] (Zyruel) **Apri percorso** (Ctrl+Invio, o il percorso nel pannello): si apre la cartella
      dell'exe con l'exe selezionato, in [z]f se è il file explorer predefinito, altrimenti in
      Esplora file; con più righe selezionate si apre quella del cursore, e senza percorso (un processo di
      sistema) c'è un avviso e basta;
- [ ] (Zyruel) **Copia** (Ctrl+C): incollata altrove, la riga è testo con le colonne che si
      vedono separate da tabulazioni; avviso "Riga copiata"/"Righe copiate";
- [ ] (Zyruel) **Diritti**: lo scudo in fondo a destra (o "Riavvia come amministratore" nel menu)
      apre la richiesta di Windows; accettando [z]t si riapre con i diritti, nella stessa parte e
      con lo stesso filtro, lo scudo è azzurro e dopo l'avvio non resta una finestra vecchia;
      rifiutando un avviso lo dice e [z]t resta com'è; con i diritti Canc su un servizio (csrss,
      un processo di sistema) non dà più "Accesso negato"; le impostazioni dell'istanza con i
      diritti sono quelle di `%APPDATA%` dell'utente che ha accettato;
- [ ] (Zyruel) il giudizio a occhio sulle parole ("Chiusura…", "Terminare?", "Sospeso", "Affinità
      di … cambiata", "Riavvia come amministratore"), sull'attesa di 2 s (`CLOSE_WAIT`) e sul posto
      dello scudo (`docs/z-t/DESIGN.md` §5, segnati Proposta).

## A che punto è il confronto (prompt 182, z-f-dev, dicembre 2026)

- (Zyruel) il giudizio sui testi: «In lettura» / «Si sta leggendo il contenuto» (o «Si sta guardando dentro la
  cartella»), «In coda» / «Si legge dopo le altre»; e sulle foto `build\avz-avz-foto-*.png` (anello, avanzamento nella
  barra, filtro stretto, riquadro destro stretto);
- (lavoro) in rete al lavoro: il confronto di due cartelle grandi dice a che punto è.

## Questo PC riletto sotto un gesto (prompt 199, z-f-dev, dicembre 2026)

- (Zyruel) con una chiavetta e almeno un'unità di rete collegata: Questo PC ordinato per Destinazione in una finestra
  così bassa da non mostrare tutte le unità, un clic su un'unità in vista e la barra di scorrimento tenuta col mouse (o
  un file trascinato sopra la lista) mentre si inserisce la chiavetta: la lista non scorre, anche se la riga del
  cursore si sposta fuori vista.

## Appunti in ritardo sotto un menu (z-f-dev, dicembre 2026)

- (Zyruel) con gli appunti tenuti aperti da un altro programma: clic nel campo del filtro con del testo, Ctrl+A,
  Ctrl+X, Giù su un file che il testo nasconderebbe, subito il tasto Menu tenuto giù. Dopo un secondo il testo
  torna e il menu si chiude; lasciando il tasto non si riapre.

## Zip in «Vai a» e ordine per Destinazione (prompt 180, z-f-dev, dicembre 2026)

- (Zyruel) lista ordinata per Destinazione con dei collegamenti ancora da leggere, un file trascinato
  sopra la finestra da un'altra app: le righe non si muovono finché non lo si porta via o lo si rilascia.
- (lavoro) Questo PC ordinato per Destinazione con un'unità di rete mappata: entrandoci con un clic le
  unità compaiono già in ordine, senza saltare mezzo secondo dopo.

## Lo schermo bloccato e le finestre nuove (prompt 149, z-f-dev, dicembre 2026)

- (Zyruel) Con il PC **bloccato** (Win+L; lo sblocco chiede la tua password, che Claude non può dare) una finestra
  nuova di z-f-dev si apre e si chiude lo stesso: lanciare `prove\stabilita.py --breve --forza` (con `--exe` su una
  copia), bloccare subito il PC, sbloccarlo dopo 4–5 minuti e leggere `resoconto.md`: giri fatti, nessuna riga anomala
  nuova, schede verificate o «non verificata» (la foto dello schermo non funziona da bloccato). Non provato: la notte del
  20/12 il PC non si è bloccato (non c'è l'evento nel registro di Windows, ma il registro di sicurezza non è leggibile
  senza amministratore).

## Il motore: il cursore del filtro con un'altra applicazione davanti (prompt 189, motore-minimo, dicembre 2026)

Provato con i messaggi di fuoco alla finestra (`motore-minimo.exe --prova-filtro`).

- (Zyruel) In `build\motore-minimo.exe`, con un filtro scritto (cursore nella casella, poi solo nella lista): con Alt+Tab e con un clic su un'altra applicazione il cursore sparisce, tornando ricompare; ridotta a icona e ripresa dalla barra delle applicazioni, il cursore c'è.

## Passata a 175% ([z]t, z-t-dev, dicembre 2026)

Le prove di [z]t da fare sul monitor di Zyruel, a 175%, in una passata sola; tra parentesi quadre la
sezione di origine.

- [ ] (Zyruel) [prompt 107, la barra di scorrimento di Prestazioni] In z-t-dev con "Per processore" aperto, mouse vero (a 175% e a 100%): il cursore si prende e si trascina fluido fino in fondo, un clic sulla traccia lo porta lì e continua a trascinare, Esc a metà trascinamento rimette la pagina com'era, Alt+Tab a metà non lascia la pagina attaccata al mouse; la barra a misura delle tabelle (larghezza, margine, pillola), la griglia non cambia larghezza quando la barra compare. Con i messaggi alla finestra (96 DPI) tutto questo è provato, tranne l'aspetto a 175% e Alt+Tab vero (WM_CAPTURECHANGED simulato).
- [ ] (Zyruel) [da «[z]t: Prestazioni, i grafici (prompt 101)»] A 175% in z-t-dev: la pagina Prestazioni (`PERF_COL_MIN` 360, `PERF_GRAPH_H` 120, `PERF_EACH_MIN` 120, `PERF_EACH_H` 48: le misure proposte, da scegliere), quando passa a una colonna, la griglia dei processori, le righe sotto i grafici che non si tagliano; i grafici del pannello di dettaglio alti `DETAIL_GRAPH_H`. Se va bene le misure diventano Deciso in DESIGN di [z]t §7.
- [ ] (Zyruel) [da «[z]t: finestra, elenco dei processi, aggiornamento al secondo (prompt 071)»] A 175%, in `build\z-t-dev.exe`: le colonne PID, CPU, Memoria e I/O larghe abbastanza per "999,9 MB" e "99,9 MB/s", le icone degli exe nitide, la barra in fondo con il conteggio e il filtro.

## Un percorso di rete non fa aspettare la finestra (prompt 154, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con `prove\rete-avvio.py` (`cartella file select nonesiste muta risponde file-rete`)
e foto: `\\192.0.2.1\prova` dà la finestra a 15 ms con «caricamento…» e, dopo il timeout, l'avviso sulla cartella
utente; un file su `\\localhost\C$` apre la cartella sopra con la voce selezionata e non duplica la scheda.
Rifatto nella revisione dello stesso giorno (5 giri per caso, foto): consegnato a un [z]f acceso, il file di
rete passa alla scheda che già mostra la cartella (una sola scheda, voce selezionata); un secondo e un terzo
percorso consegnati mentre il primo, di rete muta, sta ancora leggendo aprono ognuno la sua scheda.

- (lavoro) Con una lettera di rete mappata a un server vero che poi non risponde: `z-f-dev.exe --new-window
  Z:\cartella\file.txt` mostra la finestra subito. Provata il 19/12 (revisione del 154) con `Y:` su
  `\\127.0.0.1\C$` che risponde: `GetDriveTypeW` dà 4 (rete) in 0,02 ms, la finestra compare a 16 ms e la
  lettura riconosce il file (`avvio: è un file?` 1). Con il server spento non si è potuto provare (un'unità
  collegata a un indirizzo che non risponde non si crea, e definirne una a mano è stato rifiutato): resta la
  deduzione che `GetDriveTypeW` non va in rete. Anche un `.lnk` e uno zip su una condivisione.
- (lavoro) Un file di rete aperto da fuori mentre la sua scheda è ancora in lettura e si passa a un'altra scheda e
  si torna: la lista deve aprirsi sulla cartella con la voce, non dare «Non è una cartella» (`TabState::pendingAsk`;
  la parte di codice è scritta, non provata).

## Il confronto per contenuto (prompt 148, z-f-dev, dicembre 2026)

- (lavoro) Il confronto per contenuto di due cartelle su una condivisione di rete vera (una LAN, un NAS): quanto
  ci mette e se gli altri programmi e il server rallentano. La misura su questo PC è sul loopback (27/12/2026,
  2.000 coppie da 16 KB: 1,2–1,9 s con file nuovi, con le 32 letture insieme della rete), e una rete vera ha più
  latenza. Anche su un disco rotativo, dove 16 letture insieme possono costare più di una alla volta, e su un
  disco ottico, che ne prende 32.
- (Zyruel) Le sei scelte prese al posto tuo nel 148: contenuto a blocchi e non un hash, file grandi per intero,
  tetti della visita (200.000 voci, 8 GiB), rete senza guardia, Copia → e ← che saltano le cartelle con
  differenze, esiti ricordati.

## Copia → e ← e Canc senza Cestino (prompt 157, z-f-dev, dicembre 2026)

Provato il 20/12 da Claude con messaggi alla finestra e la conferma della shell premuta con UI Automation
(`prove\confronto-messaggi-prova.py rete-conferma|grande|rete-elimina|locale|locale-elimina`), con la conferma
dell'eliminazione spenta in Windows. Resta:

- [ ] (Zyruel) Con la conferma dell'eliminazione **accesa** in Windows (Cestino, Proprietà, «Visualizza conferma
  eliminazione»; è un'impostazione di sistema, le prove non la toccano): Canc su un file locale chiede «Sposta nel
  Cestino?», come Explorer; Copia ← di una «diversa» su un disco locale lo chiede per ogni file che sostituisce
  (`da-sistemare.md`, «Da decidere»). Poi rimettere l'impostazione com'era.

## «Confronta con…» e «Vai a» per il confronto (prompt 161, z-f-dev, dicembre 2026)

Provato il 21/12 da Claude con messaggi alla finestra e finestre vere, a 100%: Alt+C, il menu di una
cartella e quello di una scheda, solo cartelle in «Vai a», Alt+L che non fa niente, un `schede.txt` con
`collegati=` aperto anche dopo un crash. Resta:

- [ ] (Zyruel) A 175% e a 200%: il giudizio a occhio sul suggerimento «Confronta con quale cartella?…» e sulle voci
  «Confronta con…» (Claude, 21/12, con `--scala=1.75` e `--scala=2` su un monitor a 100%: il suggerimento e la voce di
  menu si leggono interi, senza troncamenti, il pannello di «Vai a» sta dentro la finestra; non vale per Windows a
  175% vero), e «Vai a» che si apre dalla voce di menu, con la cartella scelta che finisce a destra.

## La rinomina rimasta aperta con un'altra applicazione davanti (prompt 195, z-f-dev, dicembre 2026)

- [ ] (Zyruel) F2 su un file, un nome con `<` e Invio (la casella resta aperta), poi Alt+Tab vero verso un'altra
  applicazione: la casella del nome non ha il cursore; tornando nella finestra ricompare e si scrive lì. (Claude: a
  messaggi, `WM_KILLFOCUS` e `WM_SETFOCUS` mandati a una finestra disabilitata: passa.)

## Da guardare dopo il push e al prossimo rilascio (dicembre 2026)

- [ ] (Zyruel, importante) [da «L'aggiornamento da una cartella (prompt 124)»] Al prossimo rilascio, il percorso reale da GitHub di [z]f e [z]t con il codice del 124 (non lanciare un rilascio solo per questo).

## Voci che tolgono qualcosa in fondo ai menu (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 3/12 (DESIGN, "Menu contestuale"). Provate da Claude a schermo
il 4/12 sera: menu di un file (anche nello zip, che finisce con "Sposta nel Cestino" spento), di un
preferito, di un percorso di rete; glifo di un preferito e di un percorso di rete che non
rispondono (`prove\rete-prova.sh`, tolti subito dopo): "Ricollega…", separatore, "Togli dai
preferiti"/"Elimina percorso di rete", menu sotto la riga. «Disconnetti» nel menu del glifo di
un'unità di rete (18/12, prompt 138, `Z:` → `\\127.0.0.1\prova` con la condivisione tolta da
`rete.ps1 cade`, glifo rosso in barra laterale): il menu della riga è Apri, Apri in nuova scheda,
Ricollega…, Disconnetti, Proprietà; «Disconnetti» da solo tra separatori, prima di Proprietà.
(Con la condivisione tolta l'errore è immediato; col server che non risponde il glifo è lo stesso
stato, ma non si prova.)
