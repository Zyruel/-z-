# Gli script di `prove\`

Dettaglio della sezione 3: una voce per script o variabile; si cerca il nome. «Sezione N» o «§N» senza altro è una sezione di [SKILL.md](SKILL.md).

- `cartella.sh <nome> [numero di file] [--apri [--davanti] [--scala N] [--misura L A]]`: la cartella di prova con file finti (file-NN,
  testo, JSON, XML, Markdown, un binario, sottocartelle, uno zip, un collegamento, file e cartella
  nascosti) in `%LOCALAPPDATA%\Temp\z-f-prova\<nome>`, rifatta da capo; stampa il percorso Windows
  e, con `--apri`, il PID della finestra di prova (con `--misura L A` portata a L × A pixel veri, come
  `sposta.ps1`). `cartella.sh --via <nome>` toglie una cartella qualsiasi di
  `%LOCALAPPDATA%\Temp\z-f-prova` (anche quelle fatte a mano da una prova; nome in minuscole,
  cifre e trattini): è il modo di cancellarle, al posto di `rm -rf "$R/…"` (5 degli 11 blocchi
  della guardia zw nella 1.0.0-beta.15 erano lì); le cartelle di prova nuove si fanno lì
  dentro, non in `Temp`. Al posto
  di `mkdir` e `rm -rf "$S/…"` a mano (4 blocchi della guardia zw nella 1.0.0-beta.11).
  **Si cancellano solo elementi di prova** (le cartelle di `cartella.sh`, quelle fatte dalla
  sessione nello scratchpad, i `.tmp` di prova in `%APPDATA%\z-f-dev`), e con il percorso scritto
  intero: niente `rm -rf "$S/…"` né `rm "$D"/*.tmp` con una variabile, che fermano la guardia zw e
  il controllo di sicurezza di Claude Code (7 blocchi nella 1.0.0-beta.12). Una cartella di prova
  su `\\127.0.0.1\c$` si toglie dal suo percorso locale.
  Aperta, quella cartella dà da sola 2 notifiche e 1 ricarica: le date di `foto` e `documenti`,
  appena scritte, NTFS le corregge nella cartella sopra al primo accesso (ARCHITETTURA,
  "Sottocartelle appena scritte"). Per contare notifiche e ricariche in F12 serve una cartella con
  solo qualche `.txt`;
- `ZF_LETTURA_LENTA=<ms>` (variabile d'ambiente, solo z-f-dev): ogni lettura di una cartella dura
  `<ms>` in più dopo l'ultima voce, come una rete lenta. Per i cambiamenti durante un'apertura
  (cartella creata o rinominata da Bash mentre la lista legge):
  `ZF_LETTURA_LENTA=4000 cmd //c ".\\prove\\dev.bat <cartella>" > /dev/null 2>&1`. L'uscita va
  in un file o in `/dev/null`: con `$(…)` Bash aspetta anche la finestra, che eredita la pipe
  (2/12, uno script bloccato). Il ritardo vale anche per la prima lettura dopo l'avvio, che parte
  più di un secondo dopo `dev.bat`. Una sottocartella mostrata dall'anteprima, o letta in quel
  momento, impedisce di rinominare le cartelle che la contengono ("Permission denied"): per le
  rinomine si chiude l'anteprima (Alt+P);
- `osservatore-prova.cpp` (`build.bat prova prove\osservatore-prova.cpp`, poi
  `build\osservatore-prova.exe <cartella>`): la data della cartella che usa l'osservatore
  (`WATCH_MISSED`) cambia creando, rinominando ed eliminando; su una condivisione si prova al lavoro;
- `accesso-prova.cpp` (`build.bat prova prove\accesso-prova.cpp user32.lib`, poi
  `build\accesso-prova.exe <cartella>`): le notifiche estese di una sottocartella letta, con un
  attributo cambiato e compressa, confrontate con la lettura della cartella; con
  `<cartella> --osserva <s>` mostra per s secondi ogni notifica e che cosa diceva la lettura di
  quella voce (per vedere che cosa arriva mentre [z]f apre la cartella);
- `ZF_LNK_LENTO=<ms>` (variabile d'ambiente, solo z-f-dev): la lettura di ogni collegamento dura `<ms>`
  in più, per le destinazioni che arrivano durante un gesto (ordine per Destinazione);
- `ZF_GPU_PERSA=<ms>` (variabile d'ambiente, solo z-f-dev): la finestra che disegna dopo `<ms>`
  dalla sua nascita fa come se il Present avesse perso il device, una volta per processo: il
  ripristino si prova senza reimpostare il driver vero (che tocca tutti i programmi). Nel registro
  "GPU persa" (0x887A0007) e "GPU ripristinata";
- `ZF_ICONA_FALLISCI=<n>` (variabile d'ambiente, solo z-f-dev): i primi `n` tentativi di aggiungere
  l'icona nell'area di notifica falliscono, come con un Explorer lento all'accesso. Con 21 (1 + 20 a
  tempo, 63 s) il processo `--icona` deve restare vivo, e `prove\icona-prova.py taskbar` rimette
  l'icona (riga "aggiunta dopo i tentativi falliti"); si avvia con `Start-Process` di PowerShell con
  la variabile impostata nella sessione, e si chiude con `prove\icona-prova.py chiudi`;
- `dati-dev.sh salva|rimetti|mostra [nome]`: i file di `%APPDATA%\z-f-dev` copiati prima di una
  prova che li cambia (profili, preferiti, impostazioni) e rimessi dopo, con le finestre di prova
  chiuse; `mostra` dice cosa è cambiato. Si lancia da Bash (da PowerShell `bash` non c'è e il
  `rimetti` non parte); la copia `dati-<nome>` si cancella solo dopo aver letto «rimessi: …», mai
  nello stesso comando (18/12: `rimetti` non partito e copia cancellata, a mano si è ripulito
  `recenti.txt`);
- `preferiti-formato.sh`: la prova di `preferiti.txt` senza schermo (righe vecchie e nuove, zip,
  cartella segnata `file`, nome dato a mano, UTF-8, file che manca): z-f-dev ridotta a icona e
  senza attivarsi (non prende la tastiera), il file riscritto confrontato con quello atteso, i dati
  di prima rimessi. Con le finestre di z-f-dev chiuse;
- `rete.ps1 su|cade|torna|giu|mostra`: un'unità di rete vera sul PC (condivisione SMB `prova` e `Z:` → `\\127.0.0.1\prova`, DRIVE_REMOTE); creare e togliere la condivisione vuole l'amministratore (un UAC a comando, lo accetta Zyruel), `Z:` no. `cade` toglie la condivisione e lascia `Z:`, `torna` la rimette, `giu` pulisce: sempre `giu` a fine prova (SMB è in ascolto anche per la rete di casa);
- `rete-prova.sh crea|togli|mostra`: i dati di prova della rete senza un server (tre percorsi di
  rete di Windows in Network Shortcuts, verso una cartella su C:, la stessa da `\\localhost\C$` e
  un indirizzo che non risponde; cinque preferiti finti in `%APPDATA%\z-f-dev`). I percorsi di rete
  valgono per tutto l'account: si vedono anche in Explorer e nelle finestre vere di [z]f di
  Zyruel, quindi `togli` appena finita la prova;
- `rete-avvio.py [--giri N] [--attesa S] [caso …]` (154): il tempo alla finestra con un percorso dato
  sulla riga di comando (cartella, file, `/select,`, percorso che non c'è, rete che non risponde
  `\\192.0.2.1\prova`, file su `\\localhost\C$`); ogni caso è un processo `z-f-dev` suo, esito OK
  sotto 200 ms;
- `finti.py` (207): le funzioni comuni delle prove a messaggi di [z]f (la finestra di prova, la copia con appunti e
  Cestino finti, il suo registro, i dati di `z-f-dev`, il conto dei casi e `--caso`); le tre prove lo importano, non
  si lancia da solo. Lo stato della tastiera che scrive (`premuti`, `con`) può non tenere un tasto: sul PC di prova
  restano modificatori e Invio, non lettere, frecce, Canc e tasto Menu (`premuti` si ferma). Per quelli serve un
  cambio nella copia finta;
- `gesti.py` (223): i gesti a messaggi e la cattura in un posto solo, con DLL sue; lo importano `finestra-prova.py`,
  `confronto-prova.py` e `finti.py`, non si lancia da solo;
- `fermata-prova.py` (223): la fermata dei gesti di `finti.Finestra` senza finestre né gesti veri (user32 sostituito,
  le cartelle «fuori» sono solo nomi); pochi secondi, si lancia quando cambia `finti.py`;
- `menu-lista-prova.py`: il menu della lista si chiude se cambia ciò su cui agirebbe; a soli messaggi, con Cestino e
  appunti finti (la copia di `finti.py`, che compila da sé);
- `filtro-casella-prova.py` (177): la casella del campo del filtro a soli messaggi (lista, anteprima, schede,
  riquadri; `--exe <file>` per un'altra build; un caso che fallisce salva da sé `build\casella-N.png` e `.txt`).
  Mentre si corregge: `--caso <testo>` (ripetibile) fa solo i blocchi con un caso che lo contiene (11–15 s);
  `--finti` (compila la copia di `finti.py`) aggiunge incolla e taglio a menu aperto. Ctrl, Maiusc e AltGr
  con lo stato dei tasti della sola finestra di prova, niente appunti veri. La suite intera dura circa 10 minuti:
  **una volta per prompt, alla fine** (`CLAUDE.md`, "Provare");
- `destinazione-vaia-prova.py` (186): l'ordine per Destinazione e l'icona dello zip in «Vai a», a soli messaggi
  (`--exe <file>`; un caso che fallisce salva da sé `build\destinazione-N.png` e `.txt`); con `prove/dati-dev.sh salva|rimetti` intorno. Mentre si corregge: `--caso <testo>`
  (ripetibile) fa solo i blocchi con un caso che lo contiene (13–50 s). La suite intera dura circa 9 minuti:
  **una volta per prompt, alla fine** (`CLAUDE.md`, "Provare");
- `dati-non-letti-prova.py`: i file dei dati di [z]f bloccati, assenti o letti tardi, con una APPDATA finta: chi non
  si è letto non si riscrive, e l'avviso lo dice. Circa 5 minuti, `--caso <testo>`, `--exe <file>`; i ganci
  `ZF_PROVA_UTENTE` (`altro`, `nessuno`, `diritti`) e `ZF_PROVA_UTENTE_ATTESA=<ms>` sono solo di z-f-dev;
- `zt-filtro-casella-prova.py` (178): la stessa casella in [z]t, a soli messaggi (`--exe <file>`, `--foto` salva
  `build\casella-zt-N.png`; `--caso <testo>`, ripetibile, mentre si corregge: solo i blocchi con un caso che lo
  contiene nel nome, in 3–15 s invece di circa 2 minuti); vuole `build\processo-prova.exe` (`build.bat prova
  prove\processo-prova.cpp user32.lib advapi32.lib`), usa chiavi finte in `HKCU\Software\z-t-prova` e rimette
  `impostazioni.txt` di `z-t-dev`;
- `a-parte.py <script.py | programma.exe> …`: lancia una prova su un desktop di Windows invisibile, così non prende il
  fuoco; `--lascia` avvia una finestra, ne scrive il PID e torna. Interrotto, chiude anche ciò che ha avviato. Ogni
  altra voce di questo elenco che apre finestre si lancia da qui (SKILL.md §2);
- `zt-avvio-prova.py`: le App di avvio di [z]t, a soli messaggi, con chiavi, cartelle e manifesti finti in
  `HKCU\Software\z-t-prova\avvio` (quelle vere solo lette): sorgenti che non si leggono, server spento, exe del
  comando, app in pacchetto. Vuole `build\z-t-dev.exe` e `build\processo-prova.exe`, senza diritti; circa 3 minuti,
  `--caso <testo>` (ripetibile) mentre si corregge;
- `zt-passaggio-prova.py`: «Riavvia come amministratore» di [z]t, dal vecchio al nuovo, senza la richiesta di Windows;
  l'altro account si imita negando il processo e il mutex. Circa 1 minuto, `--caso <testo>` (ripetibile);
- `zt-servizi-prova.py`: Avvia, Ferma e Riavvia di [z]t su un gestore dei servizi finto, in memoria
  (`--servizi-finti=<file>`, `app/z-t/devservizi.cpp`), senza diritti e senza toccare servizi di Windows: esiti, tempi
  lunghi (accorciati con `ZF_FRETTA`), dipendenti, chiusura a metà. Circa 4 minuti, `--caso <testo>` (ripetibile). Gli
  stessi casi sul gestore vero sono in `zt-diritti-prova.py --solo prova_azioni_finite`, col «Sì» di Zyruel;
- `zt-letture-prova.py`: i totali, i grafici e l'elenco di [z]t quando una lettura manca, arriva tardi, si pianta o il PC
  ha dormito (finto: `devAsk` 20 guasta le letture, `DEV_*` in `app/z-t/totali.cpp`), e chi entra e chi esce a ordine
  fermo. Senza diritti, `--caso <testo>` (ripetibile);
- `zt-aperti-prova.py`: «chi tiene aperto» e il pannello di [z]t: ogni tipo di percorso, gli esiti, la ricerca che
  riparte, il processo finito, le letture guaste e lente (`devAsk` 56, `DEVO_*` in `app/z-t/nomi.cpp`). Senza diritti,
  circa 3 minuti, `--caso <testo>` (ripetibile), `--exe <file>` per un'altra build di prova;
- `zt-blocco-prova.py` (218): il blocco della build di prova di [z]t (`app/z-t/devguard.cpp`), a soli messaggi: ogni
  gesto su una copia di `processo-prova.exe` con un altro nome o in un'altra cartella la lascia com'era e dà l'avviso,
  lo stesso gesto su `processo-prova.exe` funziona; servizi e app di avvio vere solo con la funzione che giudica.
  Vuole `build\z-t-dev.exe` e `build\processo-prova.exe`, usa chiavi finte in `HKCU\Software\z-t-prova\blocco` e
  rimette `impostazioni.txt` di `z-t-dev`; `--caso <testo>` (ripetibile). I casi «riga grigia» (224) spostano la
  finestra di prova sotto il mouse vero (il mouse non si muove); quello col mouse sopra la tabella la mette anche
  davanti alle altre, solo a PC libero. Con solo il desktop sotto il cursore, o per il caso «resta» con il PC in uso,
  dicono «non provata» ed escono con 1;
- `zt-colonne-prova.py`: le colonne di [z]t con la finestra stretta, a soli messaggi (circa 45 s per scala;
  `--caso <testo>`, `--scala <1.25>`);
- `blocco-prova.py` (217): il blocco della build di prova (`app/z-f/devguard.cpp`), a soli messaggi: ogni
  gesto su una voce fuori dalla cartella delle prove la lascia com'era e dà l'avviso, lo stesso gesto
  dentro funziona; giunzione, collegamento fisico, percorsi scritti in altri modi, `--file-veri`, la
  lista dell'anteprima. Compila da sé la copia di `finti.py` (`--exe <file>` per un'altra copia finta);
  cartelle in `%LOCALAPPDATA%\Temp\z-f-prova\blocco` e `…\Temp\z-f-fuori\blocco`. `--caso <testo>`
  (ripetibile); intero circa 3 minuti;
- `clic-rimandato-prova.py` (155): il clic rimandato su una voce già selezionata con la cartella che
  cambia a tasto premuto (messaggi alla finestra, foto in `build\clic-rimandato-N.png`);
- `giunzione-prova.py [unità]`: la cartella aperta rinominata o spostata da fuori, in 8 casi (giunzioni
  con `mklink /J` verso una cartella altrove o accanto, cartelle normali, solo maiuscole, dentro una
  giunzione); legge il titolo di z-f-dev ridotta a icona, senza mouse né tastiera. Con una lettera
  (`Z`, da `net use Z: \\127.0.0.1\C$`, senza amministratore) la prova passa da un'unità collegata.
  Con `prove/dati-dev.sh salva|rimetti` intorno: la finestra scrive `recenti.txt` di z-f-dev;
- `libero.ps1`: da quanti secondi il PC non riceve mouse né tastiera; le prove che portano finestre
  in primo piano partono solo a PC libero, controllato **prima** di avviare qualsiasi finestra o
  menu di prova (anche una sola, anche con un messaggio simulato: il menu prende il fuoco);
- `icona-prova.py clic|destro|chiudi|taskbar|resta` (prompt 056; `resta`, 215: «Icona non tolta» è un avviso a
  comparsa e non apre finestre, da solo; per pochi secondi si vedono un'icona e l'avviso): al processo `z-f-dev.exe --icona` manda i
  messaggi di Explorer (il clic sull'icona in X, Y dello schermo, "Chiudi", TaskbarCreated) senza
  muovere mouse né tastiera. Il clic vero sull'icona non si simula: `prove\solo-zyruel.md`;
- `finestre.ps1`: le finestre di z-f-dev con PID, posizione, misura e DPI (pixel veri, per
  `sposta.ps1`), titolo e riga di comando; al posto di `Get-CimInstance` scritto a mano. Tutte le
  finestre di ogni processo, dall'alto in basso, con quella in primo piano, ingrandita, ridotta o
  nascosta e il posto da non ingrandita (quello di un profilo). Anche quelle di servizio senza
  titolo: il menu a comparsa (`z-f-dev-popup`), l'avviso e la finestra nascosta dell'icona;
- `finestre-prova.py <prova>` (`python -I prove/finestre-prova.py …`): più finestre dello stesso
  processo (Ctrl+N) senza lo strumento dello schermo, con tasti veri, catture e confronto dei
  pixel. Prove: `impostazioni` (un'opzione di [z]f arriva all'altra finestra, una della finestra
  no), `tre [ordine]` (Alt+Su cambia solo la sua finestra, chiusura in quell'ordine, processo
  finito), `giri [n]` (memoria e mediana di "finestra nuova: contenuto"), `menu` (menu della shell
  aperto in una: l'altra risponde e scorre; la finestra del menu sparisce con la sua finestra),
  `profili` (`profili.txt` bloccato, scritto allo sblocco col processo vivo), `scorri [s]` (memoria
  con 1, 2 e 3 finestre, poi due che scorrono insieme: frame e attese del contesto D3D nel registro
  alla chiusura di ogni finestra, `devFrameStats`, solo `ZF_DEV`; con `--exe` della build di prima
  per il confronto della memoria), `persa` (GPU persa simulata con `ZF_GPU_PERSA` e due finestre:
  una perdita, un ripristino per ognuna, tutte e due ridisegnano; il confronto dei pixel vuole la
  rotellina verso dove la lista può scorrere, e con finestre larghe cambia poco), `esterno
  [separate]` (cartelle consegnate da fuori: scheda della finestra più in alto, o finestra nuova con
  `finestre_separate`; anche con la prima chiusa), `riavvio [icona]` (il riavvio dopo un
  aggiornamento: finestre e posti di prima, la ridotta a icona resta tale; `riavvio uno` e
  `aggiornamento` non mandano tasti e girano in fondo, senza attivarsi (`ZF_DIETRO`); `esterno`, `riavvio`,
  `nascosta`, `crash`, `bloccato` e `aggiornamento` vogliono nessun altro z-f-dev aperto, anche con
  `--forza`), `nascosta` (due finestre, la copia
  di 6000 file nella prima, tutte e due chiuse e una cartella da fuori con `finestre_separate`:
  `schede.txt` torna "aperto=" con la sola finestra nuova; vuole anche lei nessun altro z-f-dev
  aperto; con `nascosta scheda` senza `finestre_separate`: la principale nascosta torna visibile),
  `crash` (due finestre, processo ucciso per PID: `schede.txt` resta con "aperto=" e le due
  finestre, il processo nuovo le riapre) e `bloccato` (come `crash`, con `schede.txt` tenuto 70 ms
  all'avvio, `ZF_BLOCCO_S`: le finestre tornano; oltre i 100 ms la sessione si perde, da-sistemare);
  senza tastiera, quando la finestra di prova non viene davanti (col PC fermo da ore le altre si
  fermano): `riavvio uno` (la sola principale e il messaggio `z-f-dev.riavvio`: processo nuovo,
  riga di comando con `--riavvio`/`--finestra`, posto) e `aggiornamento` (il controllo chiesto
  dalla seconda di due finestre con `z-f-dev.controlla`, solo `ZF_DEV`, e la seconda chiusa prima
  dell'esito: la prima controlla di nuovo; il server di prova è nello script; nel registro
  "aggiornamento: esito senza finestra" è giusto, e così "errore di rete 12030" del primo controllo
  o di quello tenuto 4 s: è il server di prova, come in `da-sistemare.md`). Un argomento `--` in
  più (`--aggiorna-da`, `--gpu`) fa un processo a sé, che non riceve le cartelle da fuori: per il
  principale serve anche `--principale` (`main.cpp`; nel prompt 084 la consegna aspettava 15 s);
  `apri [n]` lascia n
  finestre aperte per le prove a schermo e stampa PID e HWND (poi `rimetti`, a finestre chiuse).
  Usa una sua cartella con 200 `.txt` (`%LOCALAPPDATA%\Temp\z-f-prova\finestre`), rimette i dati
  di `%APPDATA%\z-f-dev` a processo finito, stampa le righe nuove del registro; vuole una build
  con `ZF_DEV` (`--exe` per un'altra), parte solo a PC fermo da 20 s e senza altri z-f-dev aperti
  (`--forza` salta questi due: i tasti della prova stessa contano come uso del PC, quindi una prova
  subito dopo un'altra lo vuole) e si ferma se davanti non c'è una sua finestra. Con il PC fermo da
  ore (Zyruel lontano) una finestra nuova non va davanti e la prova si ferma con ogni build (prompt
  067, anche quella di prima): due finestre dello stesso processo senza tastiera si hanno col menu
  del launcher dentro un [z]f acceso (`icona-prova.py clic`, anche su un altro schermo). Gli aiuti (avvia, nuova, posa, davanti, tasto, scrivi, rotella, cattura,
  diversi, png, memoria, chiudi) si usano da uno script dello scratchpad con
  `runpy.run_path(…)["Prova"]()`, come scritto in cima. Per mettere davanti una finestra serve
  `davanti` (un Alt vero): `SetWindowPos(HWND_TOP, SWP_NOACTIVATE)` da un altro processo torna 1
  ma non cambia l'ordine sopra quella attiva (5/12, prompt 034). Tutte le prove passate il 4/12 a 100%.
  **Come libreria serve anche per provare una funzione a schermo senza lo strumento dello schermo**
  (e quindi senza il permesso da concedere): da uno script dello scratchpad `Prova().avvia(cartella)`,
  `davanti`, `tasto`, `scrivi`, `png` e `cattura.ps1` per una zona; i processi lanciati si cercano con
  `processi()` prima e dopo e si chiudono per PID. Il mouse vero (un `SendInput` assoluto, per il
  tooltip o un clic centrale) si manda solo dopo `_nostra_davanti()`, e a passi ravvicinati: un
  salto solo non fa partire il tooltip. Per un tempo (il ritardo del tooltip, cosa c'è a 100 ms da
  un clic) `png()` non va: `cattura.ps1` arriva circa 1 s dopo; si usa `cattura()`, una `BitBlt`
  nel processo in pochi ms, salvata in BMP (prompt 068). Le coordinate di un punto del PNG di `png()` valgono dal
  `GetWindowRect` della finestra, non dall'area interna. Serve il PC fermo (`libero.ps1`); una
  schermata intera mostra il desktop di Zyruel: per il pannello bastano le zone. Il DPI del PC è
  `GetDpiForSystem()`: a 96 le prove a 175% si fanno con `--scala=1.75` (`motore-minimo`; in [z]f dal prompt 136), tranne ciò che disegna Windows (menu della shell, dialoghi, ombra di DWM);
- **Un'opzione a schermo con i tasti veri, senza lo strumento dello schermo** (i messaggi di
  `finestra-prova.py` non tengono Ctrl, sezione 4; Zyruel in remoto: `request_access` non si può
  approvare, `libero.ps1` dice migliaia di secondi): `cartella.sh <nome> --apri --davanti` per il PID,
  `Prova()` con `p.pid = <pid>` (non serve `avvia`), `davanti`, `tasto(0xBC, CTRL)` per le opzioni, `rotella`
  e `png`; il clic vero con `clic.py <pid> x y` (la x del PNG di `png()` meno 8, il bordo di DWM; la y
  uguale). Il guard non lascia cancellare chiavi di registro, nemmeno quelle di prova di z-f-dev
  (prompt 057: `HKCU\Software\z-f-dev` resta). Quella chiave non è nel registro di Zyruel: Claude è
  un'app MSIX e le scritture in HKCU dei suoi processi vanno in un registro privato (Deduzione: il
  suo `reg delete` ha dato "chiave non trovata", il `reg query` di Claude la vede), quindi non gli si
  chiede di cancellarla e la voce `Run` che Claude legge può essere solo quella vera di Zyruel;
- **Senza la finestra davanti** (PC fermo da ore, o davanti una finestra di sistema da non toccare:
  prompt 068): è il modo normale di provare a schermo, `finestra-prova.py` (sezione 4). Dopo
  `os.environ["ZF_DIETRO"] = "1"` e `Prova().avvia(cartella)`, `foto`, `clic`, `tasto` e `testo` valgono con il suo PID, e così si
  confrontano i pixel di due build (menu col tasto Menu, voce attiva, avvisi, la tendina dei profili
  dal suo pulsante, il menu del launcher con `icona-prova.py destro X Y` e poi
  `finestra-prova.py <pid> --classe popup foto|muovi|clic`: il PID è quello che dice `elenco` o
  `finestre.ps1`, di solito [z]f acceso; senza `--classe` i comandi vanno alla finestra principale);
- `prove\confronto-messaggi-prova.py <vedi|menu|rete-conferma no|si|locale|grande no|si|primo-clic|doppio-clic
  [stesso-ordine]|gruppi-stato|rete-elimina|lotto-gesto [premuto] [fine]|lotto-gesto doppio [destro]|lotto-totali|cache-altro-lato|collegamenti-al-ritorno|barra-salvata|ferma [naviga] [rete]|riapre [finito]|avanzamento [cartelle|file|senza|cambi|ridotta|vedi]>`
  (dal 157): le prove del confronto a soli messaggi, con una
  finestra ridotta e senza tasti veri; alla finestra della shell si risponde con `prove\premi-shell.ps1`.
  `--exe <file>` prova una build di prima. `lotto-gesto`, `lotto-totali` e `cache-altro-lato` (dal 171)
  usano `ZF_CONTENUTO_LENTO=<ms>` (ogni gruppo del confronto per contenuto dura di più),
  `ZF_TOTALE_LENTO=<ms>` (ogni conto di una cartella dura di più) e `ZF_CACHE_PIENA` (cache delle
  dimensioni piena, ogni totale scaduto), solo z-f-dev. `ferma` e `riapre` (dal 181) usano
  `ZF_CONFRONTO_FILE_LENTO=<ms>` (ogni coppia di una visita dura di più). `avanzamento` (dal 182) usa
  anche `ZF_CONTENUTO_FILE_LENTO=<ms>` (ogni file di un gruppo dura di più), `ZF_CARTELLA_LENTA=<ms>`
  (ogni cartella visitata dura di più) e `ZF_LOG_AVANZAMENTO` (il registro dice coppie e righe in
  lettura). Per dire "nessun frame continuo" si contano i frame alla chiusura con due attese
  diverse. Le prove con tasti veri
  (`confronto-azioni-prova.py`, `riquadri-prova.py`) vogliono il PC fermo;
- `riquadri-prova.py <prova>` (`python -I -X utf8 prove/riquadri-prova.py …`, usa `finestre-prova.py`
  e le sue regole): i riquadri salvati e riaperti, con finestre vere. `crash` (3 riquadri, processo
  ucciso per PID: il testo di `schede.txt` torna uguale), `profilo` (salva con "Crea profilo…",
  chiude un riquadro, riapre il profilo), `vecchi` (file di prima: un riquadro), `stretta` (profilo
  con più riquadri di quanti ne stiano nel posto salvato: la finestra si allarga ai minimi),
  `cattive` (file scritti male: un riquadro con le schede di tutti), `riavvio`, `nuova` (profilo
  con 2 finestre "in una finestra nuova"), `aggiungi` (cartella data all'avvio, dopo le schede
  salvate), `chiusa` (chiusura normale e `riapri_schede`), `sparite` (3 riquadri, due su cartelle che non ci
  sono più: ognuno ripiega da sé sulla cartella utente), `sparite-schede` (3 schede, 2 su cartelle
  sparite, aperte una dopo l'altra con Ctrl+2 e Ctrl+3: ripiegano tutte e due). Screenshot in
  `%LOCALAPPDATA%\Temp\z-f-prova\riquadri-*.png`;
- `istanza.bat`: istanza unica e `/select`;
- uno zip grande per provare l'annullamento dell'estrazione si fa con `zlib` a livello 6: lo `zlib-ng`
  di Python 3.14 con `compresslevel=1` scrive un solo blocco Deflate, che `zInflate` non interrompe
  (172, `da-sistemare.md`);
- in `z-f-dev` non si preme Invio in "Vai a" su una riga "Esegui: …": apre il file col programma
  associato (per uno `.zip` con parametri, il [z]f installato di Zyruel). Dal 180 uno zip da solo,
  senza parametri, si apre come cartella: prima di Invio si guarda che la riga non sia "Esegui" (172);
- `memoria.ps1 -Ids <pid>[,<pid>…]`: working set, memoria privata, memoria GPU, thread e handle
  di ogni PID (da Bash: `powershell -NoProfile -File prove/memoria.ps1 -Ids <pid>,<pid>`). Nel
  tempo, in sola lettura anche su un [z]f aperto (112): `-Every 1 -For 600 -Csv <file>` scrive ogni
  secondo working set privato (la colonna Memoria di [z]t: 21 MB a riposo contro 75 di privata),
  working set, privata, GPU, CPU (un core = 100; il Task Manager divide per i processori logici),
  thread e handle; `-Soglia <MB>` stampa i salti. Un campione costa 0,8 s: un picco di meno di un
  secondo non si vede, si cerca con un ciclo a 50 ms come `dirsize-profondo.py`. Il CSV si legge con
  `python -I -X utf8` (`csv.DictReader`), non a occhio; per un [z]f in uso si prende il PID con
  `Get-Process`, non lo si chiude;
- `dirsize-profondo.py [livelli]` (112): `z-f-dev` ridotta a icona su un albero di 3000 livelli
  (`\\?\`, sotto `%LOCALAPPDATA%\Temp\z-f-prova\profondo112`), F5, picco di memoria privata e di
  handle ogni 20 ms; esce con 1 se supera di 40 MB quella di prima (era +199 MB). Toglie l'albero.
  `dirsize-ricontare.py [secondi]`: un file che cambia ogni 5 s nella cartella aperta, F12
  fotografato all'inizio, alla fine, dopo un ingresso e dopo F5: "N cartelle" della riga
  "dimensione cartelle (thread)" deve restare 5, poi 10 e 15. Un picco di memoria che dura meno
  di un campione di `memoria.ps1` si cerca prima con `Get-Process` a 50 ms (`.Refresh()`);
- `stabilita.py [--ore 8] [--giri N] [--episodio 25] [--campione 300] [--avvii 30] [--senza-finale] [--forza] [--solo <operazione>] [--campione-giri N] [--attesa S] [--opzioni "…"]`
  (140): la stabilità in una sessione lunga, per una notte. Una principale di `z-f-dev` che resta
  aperta e intorno un ciclo di giri: una finestra nuova (cartella consegnata da fuori con
  `finestre_separate=1`, quindi niente Ctrl+N), entra e torna, F5, filtro, «Vai a» (F4), anteprima
  (Alt+P), tasti, rotellina, ridimensiona, riduci e ripristina, poi chiusa; sulla principale una
  scheda (+ e clic centrale), F12, la cartella con 5000 file in una finestra sua; ogni N giri a
  rotazione un episodio in un processo suo (GPU persa `ZF_GPU_PERSA`, lettura lenta
  `ZF_LETTURA_LENTA`, `\\192.0.2.1\prova` che non risponde: la finestra deve comparire subito).
  Ogni 5 minuti (e ai giri 10, 100, 200…) memoria privata e working set, handle, thread (da
  `memoria.ps1`), GDI e USER (`GetGuiResources`: F12 non li mostra), le righe nuove del registro
  non normali (§6) e `z-f-crash.txt` (dal 158 in coda, ogni voce con data e ora, PID e versione, tetto
  64 KB), di cui tiene una copia delle voci nuove. Alla fine cicli di avvio e chiusura, un crash forzato per PID con la ripresa
  (`schede.txt`) e `build\stabilita\<data-ora>\resoconto.md` (con `eventi.txt` e `campioni.csv`).
  **Niente tasti né mouse veri e niente schermo**: solo `PostMessage`, `SendMessageTimeout` e
  `WM_CLOSE`, quindi gira anche con lo schermo spento (con la sola eccezione di una cattura
  all'inizio per verificare le schede: se non va, le salta); tiene sveglio il sistema
  (`SetThreadExecutionState`), non parte a batteria né con altri `z-f-dev` aperti né con il PC
  fermo da meno di 20 s (`--forza` salta il secondo e il terzo), e se durante il ciclo qualcuno usa il
  PC aspetta. `--breve` (12 giri, un episodio ogni 4, 3 avvii, circa 5 minuti) è la prova dello
  script; un file `build\stabilita\STOP` lo ferma dopo il giro in corso. La soglia (Deciso, 18/12): privata,
  handle, GDI, USER o thread oltre il 10% dal giro 10 al giro 100, a finestre chiuse. Dal 21/12 un
  secondo criterio, sulla sola memoria privata: la retta dei campioni dal giro 50 oltre 0,10 MB per
  giro dà un SÌ nel resoconto, e con meno di 4 campioni «non valutabile» (`SOGLIA_PENDENZA`; Deciso con
  Zyruel il 21/12: criterio, soglia e regola; il motivo è proposto da Claude); l'handle resta un'informazione
  perché sale a gradino. Le cartelle
  di prova sono in `%LOCALAPPDATA%\Temp\z-f-prova\stabilita-ciclo` e le toglie lui;
- `handle-tipi.py <pid> [--nomi] [--csv f] [--ogni N --per M]` (159): gli handle di un processo per
  tipo. Una prova di più ore va lanciata staccata dall'app, con `Invoke-CimMethod -ClassName
  Win32_Process -MethodName Create` da PowerShell: un lavoro in background della sessione o
  `Start-Process` muoiono quando l'app si chiude;
- `crash-prova.cpp` e `uscita-scambio-prova.cpp` (dal 158, `build.bat prova`): il registro dei crash col
  codice vero del filtro (tre processi che cedono: tre voci in coda con data, PID e versione; il file di
  prima resta; il tetto; il filtro senza allocare, con l'heap bloccato) e la chiusura dell'ultima finestra
  durante lo scambio dell'exe, con una finestra vera e il motore vero (lo stato dello scambio lo mette la
  prova: il consenso di Windows non si clicca). `correzioni-messaggi-prova.py esc-ricarica [--exe <file>]`: Esc dopo la
  ricarica, a soli messaggi;
- `cattura.ps1 <x> <y> <larghezza> <altezza> <file.png> [-colori]`: una zona dello schermo coi
  pixel veri (coordinate dello screenshot dello strumento), per i colori che lo screenshot
  schiarisce (sezione 4, tema chiaro); con `-colori` stampa anche i colori della zona, i più
  frequenti prima, al posto di PowerShell o Python in linea sul PNG;
- `rotella-cattura.ps1 -procId <pid> -scatti " -3" -x … -y … -w … -h … -pre <file>`: rotellina
  mandata alla finestra nel punto del mouse e catture della zona ogni 30 ms, per vedere lo
  scorrimento morbido a metà (lo screenshot dello strumento arriva a animazione finita); con
  `-scatti 0` solo le catture, subito dopo un file creato da fuori. Parametri per nome: un `-3`
  da solo PowerShell lo legge come nome di parametro (1/12);
- `avvio.bat [volte] [exe]`: tempi di avvio con `--prova-avvio` (nel registro "prova avvio:
  contenuto", "primo fuoco", "icone", cioè la prima icona vera al posto dei segnaposto, e "icona
  fin.", l'icona della finestra con la misura grande nel codice; poi 120 frame di seguito, "frame"
  e "frame 90%", il tempo trascorso di un frame senza schermo né F12; la finestra si chiude dopo i frame;
  predefiniti 10 volte e `build\z-f-dev.exe`). `--prova-avvio` è un'opzione `--`: il processo non
  è il principale e non misura quello che fa solo lui (lettura di `schede.txt`, aggiornamenti;
  prompt 035). Ogni
  avvio porta una finestra in primo piano: **solo a PC libero**. Per confrontare due build,
  `avvio-confronto.sh` (sezione 7). Da Bash si lancia con `cmd //c 'prove\avvio.bat 1'` (o `1 build\z-t-dev.exe`
  per [z]t): **mai** `cmd //c 'start "" /wait …'`, perché cmd riceve `start \"\" /wait`, legge `\\` come
  programma e la shell mostra «Impossibile trovare '\\'» sullo schermo di Zyruel (18/12/2026). Da
  PowerShell, `Start-Process -Wait`;
- `rotella.py <pid> <scatti> [ctrl|maiusc|semplice] [x y]`: rotellina, Ctrl+rotellina e
  Maiusc+rotellina mandate alla finestra di quel PID (`WM_MOUSEWHEEL`, senza toccare mouse e
  tastiera), nel punto x y della finestra (pixel veri dall'angolo dell'area interna: la x dello
  screenshot per il suo fattore di scala, meno l'origine data da `ClientToScreen`) o al centro.
  Lo strumento dello schermo non tiene Ctrl né Maiusc con la rotellina (prompt 007: Maiusc+su ha
  fatto scorrere in verticale): lo zoom della lista e lo scorrimento di lato delle tabelle del
  Markdown si provano da qui (`python -I prove/rotella.py <pid> 1`), poi si guarda con uno
  screenshot. La rotellina orizzontale invece la manda lo strumento (`scroll` a destra o a
  sinistra). Funziona anche col tasto del mouse premuto dallo strumento (2/12: Ctrl+rotellina
  durante un rettangolo);
- `sposta.ps1 <pid> <x> <y> <larghezza> <altezza>`: sposta e ridimensiona la finestra di quel PID
  senza attivarla (pixel veri dello schermo). Serve a portarla fuori dalla zona coperta dello
  screenshot (sezione 4), a una misura precisa (984 × 672, la larghezza minima), a ridimensionarla
  durante un trascinamento e a spostare una seconda finestra di prova senza cambiare chi è attiva;
- `predefinito.bat`: [z]f al posto di Explorer (apre cartelle come un altro programma e simula
  Win+E); `ripristina-explorer.bat` è l'emergenza che rimette Explorer;
- `hw.bat`, `warp.bat`, `ibrido.bat`: GPU (WinSxS con `--gpu=hw`, `--gpu=warp`, ibrido);
  `msvc.bat` apre WinSxS con `build\z-f.exe`; `home.bat`, `desktop.bat`, `system32.bat` aprono
  z-f-dev lì;
- `aggiornamenti-prova.py <cartella>`: un server locale che fa da GitHub, per provare
  l'aggiornamento con `--aggiorna-da=http://127.0.0.1:8766` su una **copia** dell'exe in una
  cartella di prova (l'exe viene sostituito); con `--altre=N`, `--tag=` e `/vecchio` le Release di
  più app, il prefisso dei tag e il 301 (intestazione dello script). Per provare con il vero GitHub:
  `--aggiorna-da="https://api.github.com/repos/Zyruel/-z-/releases?x="` (quello che [z]f aggiunge
  finisce nel parametro `x`), su una copia con la versione abbassata in `id.h`;
- `aggiornamenti-casi.py <exe> <cartella> [caso…] [--prima] [--giri=N]`: i casi della prova degli
  aggiornamenti (una pagina, due app, ponte, 301) uno dopo l'altro, con il server di prova, una
  copia di z-f-dev per caso, l'esito letto dal registro e la finestra chiusa per PID; esce con 1 se
  un caso non torna. Rifiuta `z-f.exe` (scriverebbe nei dati veri);
- `clic.py <pid> <x> <y> [attesa_ms] [--da <x0> <y0>] [--destro]`: mouse e clic veri
  (`SendInput`) nella finestra di quel PID, il clic `attesa_ms` dopo l'arrivo sul punto
  (predefinito 30), arrivando da x0 y0; coordinate dentro la finestra come `rotella.py`
  (l'origine la dà `ClientToScreen`). Per ciò che cambia nei primi 100 ms sotto il mouse (glifo
  di un preferito, cestino, dissolvenze) e per un clic a un tempo preciso dopo un cambiamento da
  fuori (2/12: un file creato e, 15 ms dopo, il clic su un preferito, da uno script dello
  scratchpad che importa `clic.py` con `runpy`). La finestra deve essere davanti (prima un clic
  dello strumento sulla barra del titolo), altrimenti non fa niente; muove il mouse vero, quindi
  solo con Zyruel che lo sa. I messaggi mandati con `PostMessage` non bastano: `WM_MOUSEMOVE` fa
  partire `TrackMouseEvent`, che dà subito `WM_MOUSELEAVE` se il mouse vero è altrove;
- cartelle di prova con file finti: `griglia-prova.py` (griglia e miniature; vuole Pillow, che
  qui è nei pacchetti dell'utente: si lancia senza `-I`, che li esclude, 2/12),
  `anteprima-prova.py` (anteprima), `formattata-prova.py` (anteprima formattata: JSON, XML e
  Markdown, piccoli e grandi, sbagliati e tagliati a 256 KB). Senza schermo, `formattata-tokenizer.py`
  copia i tokenizer veri di `preview.cpp` in un programma a parte che dice classi, nodi e tempo
  di un file, e con `--righe` il Markdown com'è letto (i passi in cima allo script). Gli spazi
  a fine riga nei file finti si scrivono `\x20`: lo strumento Edit li toglie (nel 004 i "due
  spazi che vanno a capo" erano spariti);
- misure e confronti a parte, senza interfaccia: `zip-prova.cpp`, `collegamenti-prova.cpp`,
  `dialoghi-prova.cpp`, `shell-verbi.cpp`, `colonne-nascoste-prova.cpp` (le colonne nascoste per spazio e «non ci sta», senza finestra), `vai-a-misura.cpp`, `vai-a-esegue-prova.cpp` (`app\z-f\runcmd.cpp` incluso com'è: file e comandi di "Vai a", 28 casi e il tempo; `build.bat prova prove\vai-a-esegue-prova.cpp user32.lib advapi32.lib`), `costi-frame.cpp`,
  `ime-avvio.cpp`, `coda-miniature-misura.cpp` (`thQueuesTakeBack` con code miste, com'era e
  com'è), `processi-prova.cpp` (per [z]t: cosa si legge dei processi senza diritti e quanto costa,
  per sezioni; il comando di compilazione in cima al file, i numeri in `docs/z-t/ARCHITETTURA.md`), `icona-grande-prova.cpp`, `icona-misure.cpp` (l'icona di [z]f a ogni misura
  da 100% a 225% senza cambiare il DPI: tempo e immagine), `device-misura.cpp` (memoria e tempi
  di uno o due device Direct3D e di una o due swapchain nello stesso processo: un caso per
  processo con l'argomento `A`, `B` o `C`, PID stampato, poi `memoria.ps1`), `tls-prova.cpp`
  (un oggetto `thread_local` con costruttore: in quanti thread lo costruiscono MSVC e zig, e il
  costo di un thread; prompt 032), `tabella-misura.cpp` ([z]f intero senza `wWinMain`: ordine,
  filtri, valori e gruppi su 100.000 voci finte, e dal prompt 079 le colonne: geometria, bordi,
  intestazione, imbuto, larghezze, adattamento, i tre menu; con `verifica` un'impronta di ogni risultato, per
  dire se due versioni del codice si comportano allo stesso modo; si esegue da `build\misura`,
  perché il registro va accanto all'exe; prima e dopo un cambio con `confronto.sh`, sezione 7),
  `tabella-posti-prova.cpp` (il motore da solo, senza finestra, `build.bat prova prove\tabella-posti-prova.cpp
  user32.lib`: la mappa dei posti della tabella, controlli con l'uscita 1 se uno non passa; con `misura` anche
  i tempi su 100.000 voci; per il confronto col codice di prima, vedi l'intestazione del file; prompt 146a),
  `colori-prova.cpp` (il motore da solo: stampa tutti i `C_*` nei due temi e `WINDOW_*`, `NOTICE_*` con
  l'`id.h` di un'app trovato con `/I`, per esempio `build.bat prova prove\colori-prova.cpp /Iapp\z-f`;
  con `/DPROVA_APP` un'app d'esempio che cambia accento, finestra e avviso d'errore. Per il prima e il
  dopo di una modifica a `core/theme.h`: `git archive HEAD core -o x.tar`, estratto in una cartella con
  `prove\colori-prova.cpp` e `build.bat`, e le due stampe ordinate a confronto);
  come si compilano è scritto in cima a ognuno. Un
  programma che include [z]f e cambia `A.cur` azzera prima vista, ordine e cursore, come
  `onListing`; con l'uscita rediretta in un file, `setvbuf(stdout, nullptr, _IONBF, 0)`, o un crash
  sembra avvenire dove finisce il buffer;
- `online-prova.cpp`: file solo online senza OneDrive (una radice di sincronizzazione finta con
  l'API Cloud Files di Windows). `passi` misura le chiamate di [z]f su segnaposto nuovi;
  `attendi <secondi>` resta in ascolto mentre si prova z-f-dev sulla cartella con
  `prove\dev.bat`, e alla fine dice quanti file ha scaricato ogni processo.
- `uscita-prova.cpp <pid> [secondi]`: cosa tiene vivo un processo dopo la chiusura. Si avvia
  subito dopo `taskkill //PID <pid>` (senza `/F`) e scrive le pile dei thread quando cambiano,
  fino all'uscita (solo nomi di modulo e offset: per le funzioni di [z]f si ricompila con
  `cmd //c '.\build.bat z-f dev map'` e si cercano gli offset nel .map, base `0x140000000`; con un
  `build.bat` di prima del 176, finché il ramo dell'app non unisce `dev-core`, si ricompila con
  `LINK='/MAP:build\z-f-dev.map' cmd //c '.\build.bat z-f dev'`).
- `winhttp-giri.cpp <url> [giri] [proxy|senza] [nuova|unica] [riprova]`: una GET WinHTTP ripetuta
  contro il server di prova degli aggiornamenti, con la sequenza di `httpGet`; dice quale chiamata
  fallisce e con che codice (12030). Si compila con `build.bat prova prove\winhttp-giri.cpp winhttp.lib`.
- `tema-avvio.cpp [volte] [exe] [opzione]`: il tema all'avvio, a schermo. Avvia z-f-dev in una
  finestra separata e scrive i cambi di colore di quattro punti della finestra (letti dallo schermo
  ogni 6 ms circa) col tempo dall'avvio; il tema lo decide `%APPDATA%\z-f-dev\impostazioni.txt`.
  Porta la finestra in primo piano: **solo a PC libero**. Legge con una `BitBlt` sola per lettura:
  un `GetPixel` per punto costa decine di ms (prompt 010: due letture per avvio).
- `appunti-prova.cpp`: gli appunti occupati da un altro programma. `occupa <secondi>
  [senza-finestra]` li tiene aperti, `fermo <secondi>` li possiede e non risponde ai messaggi
  (chi li svuota lo aspetta), `chi` dice proprietario e testo; si prova intanto Copia percorso o
  Taglia in una casella di z-f-dev.
