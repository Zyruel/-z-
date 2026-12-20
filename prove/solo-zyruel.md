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
`da-verificare.md`. In cima sta la «Passata a 175%», che raccoglie tutte le prove da fare sul
monitor di Zyruel, con la sezione di origine tra parentesi quadre; le altre sezioni vanno dalla più
nuova alla più vecchia, con lo stesso titolo di `da-verificare.md`, e valgono le stesse regole: la prova fatta si toglie (cosa è stato provato, da
chi e come resta nella storia di git), una prova fatta solo in parte resta con tra parentesi la
parte già provata. Le prove da fare con lo schermo, a PC libero, sono in `da-verificare.md`
(`/prove-schermo`). **Le voci scadono:** a ogni rilascio quelle delle sezioni di due versioni
prima si tolgono, dopo il sì di Zyruel (`/rilascio` §2); resta solo chi porta `(Zyruel,
importante)` o `(lavoro, importante)`.

## Lo schermo bloccato e le finestre nuove (prompt 149, z-f-dev, dicembre 2026)

- (Zyruel) Con il PC **bloccato** (Win+L; lo sblocco chiede la tua password, che Claude non può dare) una finestra
  nuova di z-f-dev si apre e si chiude lo stesso: lanciare `prove\stabilita.py --breve --forza` (con `--exe` su una
  copia), bloccare subito il PC, sbloccarlo dopo 4–5 minuti e leggere `resoconto.md`: giri fatti, nessuna riga anomala
  nuova, schede verificate o «non verificata» (la foto dello schermo non funziona da bloccato). Non provato: la notte del
  20/12 il PC non si è bloccato (non c'è l'evento nel registro di Windows, ma il registro di sicurezza non è leggibile
  senza amministratore).

## Passata a 175% (z-f-dev, dicembre 2026)

Le prove da fare sul monitor di Zyruel, a 175%, raccolte qui il 9/12/2026 da sezioni diverse;
tra parentesi quadre la sezione di origine (le sezioni rimaste senza altre prove, come «XML
formattato nell'anteprima» e «Scorciatoie della revisione prima della 1.0.0-beta.10», non ci sono
più: la loro storia è in git). Gli screenshot di Claude sono a 100% e ridotti: per
l'aspetto da vicino (nitidezza, allineamenti, troncamenti) serve il tuo schermo. Si fa in una
passata sola, con `prove\dev.bat` e una cartella di prova (`prove/cartella.sh`).

- [ ] (Zyruel) [da «Il motore: l'icona nell'area di notifica (prompt 130)»] A 175% in `build\motore-minimo.exe --icona`: l'icona piccola è nitida e il menu si apre nel punto del clic.
- [ ] (Zyruel) [da «Il motore: l'avviso a comparsa (prompt 126)»] A 175% in `build\motore-minimo.exe` (Ctrl+N): la distanza dall'angolo, l'altezza delle righe e la larghezza dell'avviso.
- [ ] (Zyruel) [da «Il motore: il grafico degli ultimi secondi (prompt 100)»] A 175% in `build\motore-minimo.exe` (e con `--chiaro`): la linea di 1 px (2 dal 200%) è netta nei tratti piatti e liscia in quelli obliqui; l'area al 25% e l'arancio della seconda serie si leggono nei due temi; l'area non esce dagli angoli arrotondati del fondo. Se l'aspetto va bene, `GRAPH_AREA_ALPHA` e `C_GRAPH_2` diventano Deciso in DESIGN §2 e §7.
- [ ] (Zyruel) [da «Scheda trascinata: guide visibili (prompt 048)»] A 175% e col mouse vero: la croce di guide (40 px, 6 px tra i riquadretti) è della misura giusta, le icone sono nitide e la guida scelta cambia colore senza scatti; se l'aspetto va bene lo si segna Deciso in DESIGN §7 ("Proposta di Claude" per ora). Anche il tema chiaro: il testo scuro sulla guida al 60% si legge.
- [ ] (Zyruel) [da «"Vai a" esegue file e comandi (prompt 054)»] A 175%: in "Vai a" la riga "Esegui:" (icona e testo) si legge come le altre voci del pannello, e il suo tooltip (programma, parametri, cartella di lavoro) sta nella finestra.
- [ ] (Zyruel) [da «Pannello delle opzioni dalla revisione di design», «Scorciatoie della revisione
  prima della 1.0.0-beta.10», «Piccole correzioni di da-sistemare»] Il pannello delle opzioni, con le
  descrizioni più lunghe (a 175% se ne troncano di più): le spiegazioni vanno a capo bene (a 175%
  provato da Claude il 18/12/2026 con `prove\dev.bat --scala=1.75` e le foto, prompt 136: a capo bene, senza
  tagli, nelle sezioni Aspetto, Finestra, Integrazione con Windows, File e Avvio; nelle Scorciatoie le
  etichette e i tasti troppo lunghi si troncano con «…»); le
  etichette e le descrizioni troncate hanno il tooltip col testo intero (le scorciatoie nuove della
  sezione Vista, le righe Dimensione del testo (Ctrl+/−, predefinita Ctrl+0), Barra laterale (Ctrl+B),
  Anteprima (Alt+P), Posizione dell'anteprima (Alt+Shift+P): ci vuole il mouse vero, i messaggi non danno
  il tooltip); quante lettere del nome di un'unità
  restano prima di "… (C:)" (un'unità di rete con un nome lungo: qui non c'è). (A 100% provati da Claude: l'1/12 i tooltip delle righe; il 4/12
  notte il triplo clic "nel Markdown letto: il paragrafo", il quadratino del JSON o XML, Ctrl+C ·
  Ctrl+A "quando ha la tastiera" e "Rotellina di lato · Shift+rotellina" troncate, col testo intero
  e i tasti nel tooltip; "rotellina" nella ricerca trova anche la riga nuova.)
- [ ] (Zyruel) [da «Processo unico, fase 3: cartelle da fuori e riavvio», «Una finestra per ogni
  cartella aperta da fuori»] L'opzione "Una finestra per ogni cartella aperta da fuori" (Ctrl+, →
  Integrazione con Windows): l'interruttore si accende e si spegne, e la nota, più lunga di prima,
  si legge intera e va a capo bene.
- [ ] (Zyruel) [da «Il launcher nel menu a comparsa del motore (prompt 127)»] A 175%: il menu del launcher (col processo solo menu e con [z]f acceso) si apre nel punto del clic, con le icone dei preferiti nitide e il corpo del testo come una finestra.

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

- (lavoro) Il confronto per contenuto di due cartelle su una condivisione di rete vera (una LAN, un NAS): la
  misura su questo PC è sul loopback (10.000 file da 4 KB per lato in 8,1 s con 8 thread), una rete vera ha più
  latenza e `CMP_READ_THREADS` (8) potrebbe voler essere più alto. Anche su un disco rotativo, dove 8 letture
  insieme possono costare più di una alla volta.
- (Zyruel) Le sette scelte prese al posto tuo (`docs/z-f/da-sistemare.md`, «Da decidere»): contenuto a blocchi
  e non un hash, file grandi per intero, tetti della visita (200.000 voci, 8 GiB), 8 letture insieme, rete senza
  guardia, Copia → e ← che saltano le cartelle con differenze, esiti ricordati.

## Copia → e ← e Canc senza Cestino (prompt 157, z-f-dev, dicembre 2026)

Provato il 20/12 da Claude con messaggi alla finestra e la conferma della shell premuta con UI Automation
(`prove\confronto-messaggi-prova.py rete-conferma|grande|rete-elimina|locale|locale-elimina`), con la conferma
dell'eliminazione spenta in Windows. Resta:

- [ ] (Zyruel) Con la conferma dell'eliminazione **accesa** in Windows (Cestino, Proprietà, «Visualizza conferma
  eliminazione»; è un'impostazione di sistema, le prove non la toccano): Canc su un file locale chiede «Sposta nel
  Cestino?», come Explorer; Copia ← di una «diversa» su un disco locale lo chiede per ogni file che sostituisce
  (`da-sistemare.md`, «Da decidere»). Poi rimettere l'impostazione com'era.

## Riquadri collegati (prompt 144, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con messaggi alla finestra e finestre vere (`prove\riquadri-prova.py
collegati`, `collegati-manca`, `collegati-profilo`, `collegati-scelta`), a 100%. Restano:

- [ ] (Zyruel) Col mouse vero, con tre riquadri: Alt+L e un clic sul contenuto di un altro riquadro lo
  collega; un clic fuori dall'avviso (dopo 2,5 s) è solo un clic; lo stesso comando scollega.
- [ ] (Zyruel) A 175%: l'avviso «Riquadri collegati: navigano insieme» e «Riquadri scollegati: …» si leggono
  nella barra del riquadro (in un riquadro stretto con l'anteprima aperta il testo si tronca, come per
  ogni avviso); la parola «manca» in un elenco vuoto è al suo posto.
- [ ] (Zyruel) Il doppio clic su una cartella in un riquadro porta l'altro nella stessa cartella senza
  scatti, e Alt+← / Alt+→ / Alt+↑ fanno lo stesso; la voce «Collega a…» del menu delle schede ha la
  spunta finché i riquadri sono collegati.

## ⚙ in basso, ▯ per primo e la banda (prompt 117, z-f-dev, dicembre 2026)

- [ ] (Zyruel) Il pallino di una versione nuova pronta su ⚙, in fondo alla barra laterale e nella
  banda, e il tooltip che lo dice: serve un aggiornamento vero (il motore lo disegna, già provato
  in `motore-minimo`; qui resta il collegamento con `updBadge`).

## Il menu contestuale: Nuovo in fondo, via "Mostra come…" (prompt 114, z-f-dev, dicembre 2026)

Provato il 17/12 da Claude con i messaggi alla finestra: ordine del menu su un file, su più voci,
su una cartella, dentro uno zip (voci e sfondo), in "Questo PC" (voce e sfondo) e sullo sfondo di
una cartella; la vista cambia dal controllo nella barra di stato; build MSVC senza avvisi.

- [ ] (Zyruel) Ctrl+Shift+2 e Ctrl+Shift+5 cambiano ancora la vista (lo stato dei tasti non si
  manda con i messaggi; la tabella `kShortcuts` e `menuRun` non sono cambiate).

## La memoria e la CPU a riposo (prompt 112, z-f-dev, dicembre 2026)

- [ ] (Zyruel) Il tuo [z]f di tutti i giorni con la build nuova, aperto qualche ora con [z]t: la
  memoria privata (colonna "Memoria") non fa più i picchi a oltre 200 MB e la CPU a riposo resta a
  0. Se i picchi tornano, `prove\memoria.ps1 -Ids <pid> -Every 1 -For 600 -Csv <file>` dice quando
  e il numero di handle.

## Da guardare dopo il push e al prossimo rilascio (dicembre 2026)

- [ ] (Zyruel) Dopo il push: il `README.md` di suite su GitHub si legge bene (impaginazione, link, immagini).
- [ ] (Zyruel) [da «Il motore: il menu con la casella di ricerca (prompt 122)»] In `build\motore-minimo.exe`, Ctrl+K: l'aspetto del menu con la casella di ricerca va bene. Poi la scelta sull'altezza che segue le voci (`locale/idee.md`).
- [ ] (Zyruel, importante) [da «L'aggiornamento da una cartella (prompt 124)»] Al prossimo rilascio, il percorso reale da GitHub di [z]f e [z]t con il codice del 124 (non lanciare un rilascio solo per questo).
- [ ] (Zyruel) [da da-sistemare.md, 18/12] Alt+Tab vero con un gesto in corso (tasto del mouse giù su una barra di tabella, sulla casella di rinomina, sulla casella di «Vai a» con Ctrl+P): tornando nella finestra i tasti funzionano e Esc chiude il gesto. Con `WM_CAPTURECHANGED` mandato a mano è provato (barra di tabella e rinomina); manca solo che Windows lo mandi davvero con Alt+Tab. Se non lo manda, `g_fieldDrag`/`barDrag` restano veri fino al primo movimento del mouse e tutti i tasti tranne Esc non fanno niente.

## Il motore: correzioni prima della 1.0.0-beta.15 (motore-minimo, dicembre 2026)

- [ ] (Zyruel) Il tasto Menu (o Maiusc+F10) sull'icona vicino all'orologio (prompt 151, 19/12): selezionata
  l'icona con Win+B e le frecce, il menu si apre con la prima voce evidenziata, come con Invio; il destro
  vero del mouse no. Provato da Claude solo con i messaggi come li manda Windows 11 per Invio (il tasto
  Menu come `WM_CONTEXTMENU` nel punto dell'icona, mouse altrove): che Windows 11 faccia lo stesso col
  tasto vero non è verificato.

- [ ] (Zyruel) L'icona vicino all'orologio con [z]f avviato come amministratore (prompt 151, 19/12): «Chiudi» del menu
  da un [z]f non elevato la toglie, e dopo un Explorer riavviato (`Stop-Process explorer` e `explorer.exe`, o
  `taskkill /f /im explorer.exe` da un terminale) l'icona ricompare. Il meccanismo (`ChangeWindowMessageFilterEx`)
  è provato con un processo a integrità bassa (`python -I -X utf8 prove\icona-prova.py uipi`, prima
  `build.bat motore`): un vero processo elevato qui non si può avviare (il consenso di Windows lo dà solo
  Zyruel), e `TaskbarCreated` col filtro non è stato provato. Con un'icona accesa da un processo elevato di
  una versione senza il filtro, «Chiudi» del menu dà l'avviso «Icona non tolta: c'è ancora (accesa con più diritti?)»
  (prompt 155: `iconStop` dice se la finestra c'è ancora). Il ramo dell'avviso è provato in `z-f-dev` con
  `ZF_PROVA_ICONA_RESTA=1` (la finestra come se rifiutasse il messaggio), non con un vero processo elevato.

- [ ] (Zyruel) La casella di ricerca segue la dissolvenza del menu (`drawField` con `alpha`): in
  `build\motore-minimo.exe`, Ctrl+K (il menu con ricerca nella finestra) e Esc più volte, con un testo
  scritto e selezionato. La casella compare e sparisce insieme al pannello, senza restare un attimo piena
  sopra il menu che svanisce. Un giudizio a occhio: la dissolvenza dura `DUR_MENU`.

## Correzioni del controllo del rilascio 1.0.0-beta.14 (z-f-dev, dicembre 2026)

- [ ] (lavoro) "Vai a" con la cartella aperta su un'unità di rete, con il server spento: scrivere
  `foto mare 2024` non blocca la lista, e un comando scritto dopo (`notepad`) ha la sua riga
  "Esegui:" entro pochi secondi, non dopo decine. (Resta `(lavoro)`: su `Z:` → `\\127.0.0.1\prova`
  la condivisione tolta dà errore subito (8 ms), non le attese di secondi, e un'unità collegata a
  un server che non risponde non si crea: `net use` fallisce alla connessione.)

## Frame, messaggi, F12, cornice, GPU e finestre nel motore (prompt 078, z-f-dev, dicembre 2026)

- (Zyruel) **Cambio di DPI:** una finestra trascinata da uno schermo al 100% a uno al 175% e
  ritorno (`WM_DPICHANGED`, ora nel motore): misure, testo, icone e icona della finestra giusti
  dopo ogni passaggio, la finestra non salta di posto.

## Lo stato dell'interfaccia in UiState (prompt 067, z-f-dev, dicembre 2026)

- (Zyruel) **Ogni finestra con la sua scala:** con i due schermi a scale diverse (il 10/12 erano
  tutti e due a 96 DPI), due finestre dello stesso processo (Ctrl+N), una per schermo: testo e
  misure giusti in tutte e due, anche dopo aver spostato una finestra sull'altro schermo; il menu
  del launcher aperto sull'altro schermo con la scala di quello.

## Il lavoro sui thread, gli altri moduli (prompt 062, z-f-dev, dicembre 2026)

Provati da Claude il 10/12 a schermo: WinSxS con la colonna Dimensione, l'anteprima (JSON,
cartella), lo zip (dentro, copia e incolla fuori, trascinamento verso i Preferiti), un file
trascinato nei Preferiti, le miniature, la barra laterale con le unità di rete, 10 finestre nuove
chiuse a lettura in corso. Restano:

- [ ] (Zyruel) **Un file trascinato da Explorer** in una cartella della lista di [z]f: si copia
      come prima, e l'annulla (Ctrl+Z) lo toglie. (Provato da Claude il 18/12 con il mouse vero,
      prompt 137: da Explorer sulla lista di [z]f si sposta, è la stessa unità, e Ctrl+Z lo riporta;
      resta il rilascio su una riga di cartella e tra unità diverse, dove si copia.)
- [ ] (lavoro) **Connetti unità di rete e Ricollega…** dalla barra laterale (anche su un
      preferito-file in una condivisione scollegata): il dialogo di Windows, poi la voce
      aggiornata, come prima. («Disconnetti» provato il 18/12 su `Z:` → `\\127.0.0.1\C$`: l'unità
      sparisce dalla barra laterale, la finestra che era dentro passa a Questo PC con l'avviso,
      niente blocchi. I dialoghi di Windows non si pilotano con i messaggi.)

## L'icona del launcher (prompt 056, z-f-dev, dicembre 2026)

Si prova con `build\z-f-dev.exe --icona` (l'icona è a parte dalla tua: classe, mutex e messaggi di
z-f-dev). Provato da Claude il 9/12 senza schermo, con `prove\icona-prova.py` (i messaggi di Explorer
simulati): un solo menu per più clic di fila con [z]f spento, il menu nel processo acceso con [z]f
acceso, "Chiudi" che fa uscire il processo, il secondo `--icona` che esce, memoria e DLL
(`ARCHITETTURA.md`, "Il launcher"). Il clic vero sull'icona, l'aspetto e il fuoco servono a te:

- [x] (Zyruel) Il clic vero: sinistro e destro sull'icona aprono il menu, a destra e sotto il punto
  del clic se ci sta, e con [z]f spento e acceso (`NIN_SELECT`, `WM_CONTEXTMENU`). Con l'icona
  nascosta nei "pulsanti nascosti" (la freccia ^) funziona lo stesso. L'icona è nitida a 175% e il
  tooltip dice "[z]f".
- [x] (Zyruel) Il menu prende subito la tastiera (frecce, Invio, Esc) dopo il clic sull'icona, anche
  quando l'ultimo programma attivo era un altro (`AllowSetForegroundWindow` dall'icona, e per il
  processo solo menu `launcherSpawn(…, &h)`). Con `--menu=` da Bash ha funzionato; dal clic dipende
  da chi ha l'ultimo input.
- [ ] (Zyruel) Dopo il prompt 131 l'icona è quella del motore (`core/tray.cpp`, stessa classe, stesso
  mutex, stesso messaggio "Chiudi"): con `build\z-f-dev.exe --icona` è nitida a 175% come prima, il
  tooltip dice "[z]f" e il clic vero apre il menu. Provato da Claude con messaggi (clic, doppio clic,
  destro, `TaskbarCreated`, "Chiudi", un secondo `--icona`, l'opzione accesa e spenta), a 100%: non l'ha
  vista a occhio.
- [ ] (Zyruel) Il doppio clic sull'icona non apre e richiude il menu, né ne apre due; un clic
  sull'icona a menu aperto lo chiude e il rilascio non lo riapre (dal 127 il motore tiene un menu per
  volta, `g_popupOpen`, che torna a 0 prima della scelta). Con [z]f spento: un clic mentre il processo del menu sta partendo non ne avvia un secondo.
- [ ] (Zyruel) "Chiudi" toglie l'icona e il processo esce (Gestione attività: nessun `z-f.exe
  --icona`); riavviata l'icona, la voce c'è di nuovo. Un secondo `--icona` con l'icona accesa non fa
  niente.
- [x] (Zyruel) Explorer riavviato (Gestione attività → Esplora risorse → Riavvia): l'icona ricompare
  da sola (`TaskbarCreated`). Non provato da Claude: riavviare Explorer tocca la tua sessione.
- [ ] (Zyruel) Le tre proposte aperte di `locale/scelte-design.md` §10: il posto del menu vicino
  all'icona (sopra, se l'icona è in basso), "Chiudi" che toglie solo l'icona fino al prossimo accesso
  (con il prompt 057: ora la toglie e basta), l'aspetto.
- [ ] (Zyruel) Con un secondo schermo di scala diversa: l'icona nell'area di notifica di quello schermo
  è nitida e il menu si apre con la sua scala (vale anche la voce del 055 qui sotto).

### L'opzione "Icona di [z]f all'avvio di Windows" (prompt 057)

Provata da Claude il 9/12 con `z-f-dev` sulla chiave di prova (`HKCU\Software\z-f-dev\ProvaRun`, che
Windows non legge), con tasti e clic veri da script e PC fermo: l'interruttore acceso scrive la voce e
avvia l'icona (6 ms di scrittura, icona pronta in 30 ms), il secondo `--icona` esce, spento toglie voce e
icona (0,14 ms), registro pulito. Servono a te, sul registro vero (`z-f.exe`):

- [x] (Zyruel) Accendi l'opzione in `z-f.exe`: l'icona compare subito e l'avviso dice "Icona di [z]f
  accesa a ogni avvio di Windows". `reg query HKCU\Software\Microsoft\Windows\CurrentVersion\Run /v z-f`
  dà `"…\z-f.exe" --icona`. Spegnila: l'icona sparisce, la voce non c'è più.
- [x] (Zyruel) Acceso, esci da Windows e rientra (o riavvia): l'icona c'è da sola, anche con `z-f.exe`
  chiuso, e un clic apre il menu. Se all'accesso l'icona manca, guarda `build\z-f-log.txt`: "icona
  nell'area di notifica: non si aggiunge" (fino al prompt 131 "icona del launcher: non si aggiunge")
  dice che l'area di notifica non era pronta; riprova ogni 3 secondi per un minuto
  (`ui::TRAY_RETRY_MS`, `ui::TRAY_RETRY_MAX`) e poi resta in attesa: l'icona compare appena Explorer è
  pronto (riga "aggiunta dopo i tentativi falliti"), senza aspettare un altro accesso.
- [x] (Zyruel) "Chiudi" nel menu con l'opzione accesa: l'icona sparisce, l'interruttore resta acceso, e
  torna al prossimo accesso.
- [x] (Zyruel) Con la voce che punta a un altro eseguibile (`z-f-dev.exe` nella tua, o un exe spostato)
  l'interruttore è spento e la spiegazione, azzurra, dice che un clic la assegna a questo.
- [x] (Zyruel) Il testo dell'etichetta e della spiegazione ("Vicino all'orologio, con i preferiti a un
  clic anche senza una finestra di [z]f"): vanno bene, o li cambi?
- La chiave `HKCU\Software\z-f-dev` (vuota) resta dalla prova di Claude, ma tu non la vedi: il 10/12
  `reg delete HKCU\Software\z-f-dev /f` ha dato "Impossibile trovare la chiave" in tre terminali (anche
  da amministratore) mentre `reg query` dai processi di Claude la trova. Deduzione: Claude è
  un'app a pacchetto (MSIX, `Get-AppxPackage` dà `Claude_pzs8sxrjxfjjc`) e le scritture in HKCU dei suoi
  processi vanno in un registro privato; niente da togliere per te, e il guard non lascia cancellarla
  a Claude.

## Il menu del launcher (prompt 055, z-f-dev, dicembre 2026)

Provato da Claude il 9/12 a 100% con `build\z-f-dev.exe --menu=x,y`, tasti e mouse veri, catture dei
pixel: [z]f spento (processo solo per il menu: cartella → un [z]f normale con la cartella; file → la
sua app; file che non c'è → un [z]f con l'avviso; Esc, clic fuori e perdita del fuoco finiscono il
processo), [z]f acceso (il menu nel suo processo; cartella → scheda, Nuova finestra, Opzioni… con
il pannello aperto, avviso d'errore nella finestra più in alto), il bordo dello schermo (si apre
verso sinistra e in alto), 60 preferiti (scorrono con la rotellina), registro pulito.

- [ ] (Zyruel) A 175%, a occhio: gli angoli arrotondati e l'ombra della finestra del menu (Windows
  11: `DwmSetWindowAttribute` e `CS_DROPSHADOW`) vanno d'accordo con il contorno del pannello
  (`drawPanel`), senza una cornice o un angolo quadrato dietro; le voci, le icone e il testo sono
  come nel menu contestuale della barra laterale. Proposta di Claude, da confermare insieme.
- [ ] (Zyruel) Con Windows 10 (o senza angoli arrotondati): il menu resta leggibile, con gli angoli
  del pannello e l'ombra di Windows.
  (Le prove dall'icona vera, che erano qui, sono nella sezione del prompt 056.)
- [ ] (Zyruel) Un secondo schermo con scala diversa: il menu si apre con la scala dello schermo del
  clic e dentro la sua area di lavoro.
- [ ] (Zyruel) Dal 127 il menu è quello del motore (`core/popup.cpp`): col mouse vero, un clic fuori
  dal menu lo chiude (Claude l'ha provato con il messaggio alla finestra), il clic su una voce la
  sceglie, e il clic sull'icona a menu aperto non lo riapre.

## "Vai a" esegue file e comandi (prompt 054, z-f-dev, dicembre 2026)

Il resto della sezione l'ha provato Claude il 9/12 (tasti veri e catture dei pixel con
`prove\finestre-prova.py`, a 100%): riga "Esegui:", Invio, parametri, cartella di lavoro, cartelle,
completamento `.exe`, ↓ e Tab, Ctrl+Invio, clic centrale, `.dll` con avviso e senza finestre di
Windows, tooltip, registro pulito.

- [ ] (Zyruel) Un programma che chiede l'amministratore, con UAC rifiutato: nessun avviso nella barra
  di stato (`ERROR_CANCELLED`, `gotoRunFail`). Serve la tua mano sulla finestra di UAC.

## Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- (Zyruel) un riquadro stretto: mancano le guide di lato; Esc a metà gesto con il mouse vero premuto
  (provato con messaggi del mouse e un Esc vero, non con il tasto fisico) e rilascio fuori dalle
  guide: non succede niente; scheda con un caricamento in corso,
  mossa o staccata;
- (Zyruel) quanto dura il rilascio di una scheda (nel registro compare "scheda trascinata: rilascio lento"
  solo oltre `LOG_MSG`: se non compare, è sotto la soglia); (provati da Claude il 18/12, prompt 137,
  con `Prova.trascina`: Esc con la scheda solo premuta, sotto la soglia, annulla e lascia selezione
  e filtro; un file trascinato da Explorer con "Vai a" aperto non ha bersaglio, mostra il divieto
  e non sposta niente);

## Giunzione rinominata, rinomina su un'unità collegata (z-f-dev, dicembre 2026)

Provato da Claude il 18/12 con `prove\giunzione-prova.py` (8 casi, anche su `Z:` → `\\127.0.0.1\C$`).

- [ ] (Zyruel) Un link simbolico a cartella (`mklink /D`: vuole la modalità sviluppatore o
  l'amministratore) aperto e rinominato da fuori, anche con la destinazione nella stessa cartella:
  la lista segue il nome nuovo, come per una giunzione.
- [ ] (Zyruel) Una cartella su una `Z:` collegata a un server vero, rinominata da un altro PC o da
  Explorer: la lista resta su `Z:\…`, e una rinomina di sole maiuscole non dà "Cartella spostata
  in" (con `ren` su `\\127.0.0.1\C$` va).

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
