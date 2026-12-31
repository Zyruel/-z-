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
  premerlo). Da [z]f va bene (Claude, 31/12, mouse vero, dopo la correzione: uno e più file, e dalla parte Servizi, [z]t
  viene davanti e Canc arriva a lui); da Esplora file non è provato.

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
all'avvio (la si rimette com'era subito dopo). Serve `build\z-t.exe` ricompilato (`build.bat z-t`): `z-t-dev.exe` rifiuta
le app di avvio vere («Build di prova: …», prompt 218).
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
che non serve in quel momento (per esempio "Spooler di stampa" senza stampe in corso). Serve `build\z-t.exe`
ricompilato (`build.bat z-t`): `z-t-dev.exe` rifiuta ogni servizio («Build di prova: …», prompt 218).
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
- [ ] (Zyruel) con i diritti, filtro Stato "Avviato" e gruppi per Avvio, il mouse sulla tabella: fermato un servizio dal
      menu, la riga resta finché il mouse è sulla tabella; un clic su un'intestazione di gruppo chiude e apre solo quel
      gruppo; uscendo dalla tabella la riga sparisce (Claude, 31/12: lo stesso sulle App di avvio, su chiavi finte, va bene).
- [ ] (Zyruel) con i diritti, un servizio fermato con il mouse fermo sul suo PID: mano e sottolineatura spariscono
      (Claude, 31/12: mano, `C_TEXT` e sottolineatura sul PID, niente sulla cella vuota e a sinistra del numero).

## [z]t: file aperti, con i diritti (prompt 075, z-t-dev, dicembre 2026)

Claude ha provato il trascinamento da [z]f senza diritti (31/12: uno e più file, con l'avviso).
- [ ] (Zyruel) [z]t con i diritti (lo scudo) e un file trascinato da Esplora file o da [z]f, che non li hanno: il
      trascinamento arriva, e dopo il rilascio [z]t è davanti (prima di Canc, guardarlo);
- [ ] (Zyruel) con i diritti, una cartella e una DLL di sistema trovano anche i processi degli altri utenti, e
      l'avviso "Senza diritti si cerca solo tra i processi dell'utente" non compare.

## [z]t: Prestazioni, il lampeggio (prompt 101, z-t-dev, dicembre 2026)

- [ ] (Zyruel) un clic su CPU nella barra laterale: il lampeggio del grafico è un istante, non un colpo (Claude, 31/12:
      il fondo si accende appena e in circa 0,1 s sbiadisce).

## [z]t: la barra laterale con Processi e i totali (prompt 095, z-t-dev, dicembre 2026)

- [ ] (Zyruel) la barra di Rete si riempie scaricando un file grande, e il numero di Rete è quello di
      Gestione attività (non due o tre volte tanto: le interfacce filtro non contano); con il cavo
      staccato o il Wi-Fi spento Rete dice "0 KB/s";
- [ ] (Zyruel) una chiavetta USB inserita con [z]t aperto si espelle senza "dispositivo in uso", e la sua copia fa
      salire I/O;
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
      rifiutando un avviso lo dice e [z]t resta com'è; con i diritti Canc su un programma
      innocuo aperto come amministratore (un Blocco note) non dà più "Accesso negato" (mai su un processo
      di Windows: terminarne uno critico ferma il PC con una schermata blu); le impostazioni dell'istanza con i
      diritti sono quelle di `%APPDATA%` dell'utente che ha accettato;
- [ ] (Zyruel) **Processi critici, con i diritti:** un solo Canc su `csrss.exe` deve dare l'avviso "è indispensabile a
      Windows" e nessuna domanda; se compare "Terminare?" non ripremere: Esc, e scriverlo in `da-sistemare.md`. Serve
      una build da `d9a4c6b` o dopo (una più vecchia non ha la protezione: con quella non si preme). Meglio prima
      `z-t-dev.exe`: il controllo è lo stesso, viene prima del blocco di prova, e se sbagliasse il blocco («Build di
      prova: …») fermerebbe comunque il gesto;
- [ ] (Zyruel) **Una finestra vera che chiede di salvare:** in `build\z-t.exe` ricompilato (`z-t-dev.exe` agisce solo su
      `processo-prova.exe`), un Blocco note di prova con del testo e un solo Canc: il Blocco note chiede se salvare, la riga
      dice "Chiusura…" e dopo 2 s "Terminare?"; annullando nel Blocco note la domanda si toglie con Esc e non si perde
      niente;
- [ ] (Zyruel) **Apri percorso con i diritti** (lo scudo azzurro) apre Esplora file anche con [z]f predefinito;
- [ ] (Zyruel) il giudizio a occhio sulle parole ("Chiusura…", "Terminare?", "Sospeso", "Affinità
      di … cambiata", "Riavvia come amministratore"), sull'attesa di 2 s (`CLOSE_WAIT`) e sul posto
      dello scudo (`docs/z-t/DESIGN.md` §5, segnati Proposta).

## Passata a 175% ([z]t, z-t-dev, dicembre 2026)

Le prove di [z]t da fare sul monitor di Zyruel, a 175%, in una passata sola; tra parentesi quadre la
sezione di origine.

- [ ] (Zyruel) [prompt 107, la barra di scorrimento di Prestazioni] In z-t-dev con "Per processore" aperto, mouse vero (a 175% e a 100%): il cursore si prende e si trascina fluido fino in fondo, un clic sulla traccia lo porta lì e continua a trascinare, Esc a metà trascinamento rimette la pagina com'era, Alt+Tab a metà non lascia la pagina attaccata al mouse; la barra a misura delle tabelle (larghezza, margine, pillola), la griglia non cambia larghezza quando la barra compare. Con i messaggi alla finestra (96 DPI) tutto questo è provato, tranne l'aspetto a 175% e Alt+Tab vero (WM_CAPTURECHANGED simulato).
- [ ] (Zyruel) [da «[z]t: Prestazioni, i grafici (prompt 101)»] A 175% in z-t-dev: la pagina Prestazioni (`PERF_COL_MIN` 360, `PERF_GRAPH_H` 120, `PERF_EACH_MIN` 120, `PERF_EACH_H` 48: le misure proposte, da scegliere), quando passa a una colonna, la griglia dei processori, le righe sotto i grafici che non si tagliano; i grafici del pannello di dettaglio alti `DETAIL_GRAPH_H`. Se va bene le misure diventano Deciso in DESIGN di [z]t §7.
- [ ] (Zyruel) [da «[z]t: finestra, elenco dei processi, aggiornamento al secondo (prompt 071)»] A 175%, in `build\z-t-dev.exe`: le colonne PID, CPU, Memoria e I/O larghe abbastanza per "999,9 MB" e "99,9 MB/s", le icone degli exe nitide, la barra in fondo con il conteggio e il filtro.
- [ ] (Zyruel) [da «Tipo come colonna» e dai prompt 073, 074 e 092] A 125% e a 175%, il giudizio a occhio: Tipo che finisce in "…" nella finestra stretta, il nome dei gruppi accorciato prima dei totali con tutte le colonne, l'icona grande nell'intestazione del pannello, "Sospeso" nella colonna CPU. Con `--scala=1.75` e `--scala=1.25` Claude (31/12) ha visto l'icona al suo posto e "Sospeso" intero; i gruppi con tutte le colonne solo a 100%.

## Da guardare dopo il push e al prossimo rilascio (dicembre 2026)

- [ ] (Zyruel, importante) [da «L'aggiornamento da una cartella (prompt 124)»] Al prossimo rilascio, il percorso reale da GitHub di [z]f e [z]t con il codice del 124 (non lanciare un rilascio solo per questo).

## Percorso di rete scritto in «Vai a»: si apre una cartella vuota (z-f, visto al lavoro il 30/11/2026)

- (lavoro) Visto da Zyruel su un Windows Server, non riprodotto. Scrivendo `\\server\condivisione\sub` e Invio si apriva
  «sub» vuota; con `\\server\condivisione\` e Invio la condivisione si apriva e mostrava SUB. Da guardare, se ricapita: se
  aprendo SUB dalla condivisione si vedono i suoi file; che cosa dicono titolo, barra di stato e avviso della cartella
  vuota; le righe di `z-f-log.txt` di quel momento (in particolare «elenco: cartella vuota senza «.»», con il codice 2, di
  `enumFindFirst`: è proprio questo caso, ma la scrive anche un volume montato in una cartella, vuoto); se si ripete
  riscrivendo il percorso intero (forse un collegamento DFS o l'enumerazione basata sull'accesso, non verificato).
  Ciò che si sa: se le sottocartelle della condivisione non sono ancora arrivate, `gotoSearchPath` (`goto.cpp`) ha solo
  la voce col testo scritto e Invio apre il percorso così com'è scritto; `FindFirstFileExW` su `\\localhost\c$` non fa
  differenza di maiuscole, e una sottocartella che non c'è dà 3 (`ERROR_PATH_NOT_FOUND`, «Percorso non trovato»), non il
  2 che `enumFindFirst` scambia per «radice vuota». `ERROR_FILE_NOT_FOUND` vale «vuota» per ogni cartella, non solo per
  una radice. `prove\rete.ps1` chiede il consenso di Windows e non è stata lanciata.
