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

## Passata a 175% (z-f-dev, dicembre 2026)

Le prove da fare sul monitor di Zyruel, a 175%, raccolte qui il 9/12/2026 da sezioni diverse;
tra parentesi quadre la sezione di origine (le sezioni rimaste senza altre prove, come «XML
formattato nell'anteprima» e «Scorciatoie della revisione prima della 1.0.0-beta.10», non ci sono
più: la loro storia è in git). Gli screenshot di Claude sono a 100% e ridotti: per
l'aspetto da vicino (nitidezza, allineamenti, troncamenti) serve il tuo schermo. Si fa in una
passata sola, con `prove\dev.bat` e una cartella di prova (`prove/cartella.sh`).

- [ ] (Zyruel) [da «Il motore: l'icona nell'area di notifica (prompt 130)»] A 175% in `build\motore-minimo.exe --icona`: l'icona piccola è nitida e il menu si apre nel punto del clic.
- [ ] (Zyruel) [da «Il motore: l'avviso a comparsa (prompt 126)»] A 175% in `build\motore-minimo.exe` (Ctrl+N): la distanza dall'angolo, l'altezza delle righe e la larghezza dell'avviso. (Claude, 21/12: l'avviso a comparsa di z-f-dev, lo stesso codice, a 100%, `--scala=1.75` e `--scala=2`, foto circa 30 ms dopo la richiesta: carattere nitido, fondo scuro con angoli arrotondati, testo rosso d'errore con lo stesso margine ai due lati; 420 × 35, 735 × 62 e 840 × 72 px, in proporzione. Il messaggio «Il confronto si chiude…» però è troncato a «spo…»: voce di `da-sistemare.md`. La distanza dall'angolo dello schermo non è misurata: la foto è della sola finestra.)
- [ ] (Zyruel) [da «Il launcher nel menu a comparsa del motore (prompt 127)»] A 175%: il menu del launcher (col processo solo menu e con [z]f acceso) si apre nel punto del clic, con le icone dei preferiti nitide e il corpo del testo come una finestra. (Claude, 21/12, `z-f-dev.exe --menu=900,300 --scala=1.75` e `--scala=2` su un monitor a 100%, [z]f spento: si apre nel punto indicato, testo e icone di cartelle e `.txt` nitidi, a 200% sale per non uscire dallo schermo; i preferiti `.exe` e `.lnk` del `preferiti.txt` di z-f-dev puntano a file che non ci sono più e non hanno icona. Il giudizio e Windows a 175% vero restano a Zyruel.) (Claude, 21/12, seconda passata con foto del menu a `--scala=1.75` (265 × 986 px) e `--scala=2` (300 × 1136): 16 voci di preferiti più «Nuova finestra», «Opzioni…» e «Chiudi» con i due filetti, righe regolari, testo e icone nitidi, nessun taglio; icone assenti solo per i preferiti che non esistono. L'icona nell'area di notifica non si è potuta fotografare: la cattura della barra delle applicazioni è venuta bianca, e l'icona del tray non segue `--scala`.)

## Il motore: il cursore del filtro con un'altra applicazione davanti (prompt 189, motore-minimo, dicembre 2026)

Provato con i messaggi di fuoco alla finestra (`motore-minimo.exe --prova-filtro`).

- (Zyruel) In `build\motore-minimo.exe`, con un filtro scritto (cursore nella casella, poi solo nella lista): con Alt+Tab e con un clic su un'altra applicazione il cursore sparisce, tornando ricompare; ridotta a icona e ripresa dalla barra delle applicazioni, il cursore c'è.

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

## «Confronta con…» e «Vai a» per il confronto (prompt 161, z-f-dev, dicembre 2026)

Provato il 21/12 da Claude con messaggi alla finestra e finestre vere, a 100%: Alt+C, il menu di una
cartella e quello di una scheda, solo cartelle in «Vai a», Alt+L che non fa niente, un `schede.txt` con
`collegati=` aperto anche dopo un crash. Resta:

- [ ] (Zyruel) A 175% e a 200%: il giudizio a occhio sul suggerimento «Confronta con quale cartella?…» e sulle voci
  «Confronta con…» (Claude, 21/12, con `--scala=1.75` e `--scala=2` su un monitor a 100%: il suggerimento e la voce di
  menu si leggono interi, senza troncamenti, il pannello di «Vai a» sta dentro la finestra; non vale per Windows a
  175% vero), e «Vai a» che si apre dalla voce di menu, con la cartella scelta che finisce a destra.

## ⚙ in basso, ▯ per primo e la banda (prompt 117, z-f-dev, dicembre 2026)

- [ ] (Zyruel) Il pallino di una versione nuova pronta su ⚙, in fondo alla barra laterale e nella
  banda, e il tooltip che lo dice: serve un aggiornamento vero (il motore lo disegna, già provato
  in `motore-minimo`; qui resta il collegamento con `updBadge`).

## «Vai a»: Invio aspetta l'esito della verifica (prompt 111, z-f-dev, dicembre 2026)

- [ ] (Zyruel) A occhio: la riga «Esegui:» non sfarfalla scrivendo `cmd /k dir` a tasti veloci. Claude, 21/12: 11
  fotogrammi di `BitBlt` subito dopo ogni carattere (`c`, `cm`, `cmd`, `cmd `, … `cmd /k dir`): «Esegui:» c'è già
  da `cmd` in poi, mai una lista vuota in mezzo; `c` e `cm` mostrano ancora la voce di una cartella
  (`conta.bat`, `documenti`), che sparisce a `cmd`. Il giudizio sullo sfarfallio a occhio è tuo.

## La memoria e la CPU a riposo (prompt 112, z-f-dev, dicembre 2026)

- [ ] (Zyruel) Il tuo [z]f di tutti i giorni con la build nuova, aperto qualche ora con [z]t: la
  memoria privata (colonna "Memoria") non fa più i picchi a oltre 200 MB e la CPU a riposo resta a
  0. Se i picchi tornano, `prove\memoria.ps1 -Ids <pid> -Every 1 -For 600 -Csv <file>` dice quando
  e il numero di handle.

## La rinomina rimasta aperta con un'altra applicazione davanti (prompt 195, z-f-dev, dicembre 2026)

- [ ] (Zyruel) F2 su un file, un nome con `<` e Invio (la casella resta aperta), poi Alt+Tab vero verso un'altra
  applicazione: la casella del nome non ha il cursore; tornando nella finestra ricompare e si scrive lì. (Claude: a
  messaggi, `WM_KILLFOCUS` e `WM_SETFOCUS` mandati a una finestra disabilitata: passa.)

## Da guardare dopo il push e al prossimo rilascio (dicembre 2026)

- [ ] (Zyruel) Dopo il push: il `README.md` di suite su GitHub si legge bene (impaginazione, link, immagini).
- [ ] (Zyruel) [da «Il motore: il menu con la casella di ricerca (prompt 122)»] In `build\motore-minimo.exe`, Ctrl+K: l'aspetto del menu con la casella di ricerca va bene. Poi la scelta sull'altezza che segue le voci (`locale/idee.md`).
- [ ] (Zyruel, importante) [da «L'aggiornamento da una cartella (prompt 124)»] Al prossimo rilascio, il percorso reale da GitHub di [z]f e [z]t con il codice del 124 (non lanciare un rilascio solo per questo).
- [ ] (Zyruel) [da da-sistemare.md, 18/12] Alt+Tab vero con un gesto in corso (tasto del mouse giù su una barra di tabella, sulla casella di rinomina, sulla casella di «Vai a» con Ctrl+P): tornando nella finestra i tasti funzionano e Esc chiude il gesto. Con `WM_CAPTURECHANGED` mandato a mano è provato (barra di tabella e rinomina); manca solo che Windows lo mandi davvero con Alt+Tab. (Claude, 21/12, con tasto del mouse e Alt+Tab veri di `SendInput`, andata e ritorno: nella barra di scorrimento della lista, nella casella di rinomina (F2) e nella casella di «Vai a» (Ctrl+P) i tasti funzionano al ritorno a tasto ancora giù, lo scorrimento resta dove era, Esc chiude la rinomina e svuota poi chiude «Vai a»; resta la barra di una tabella del Markdown letto nell'anteprima, non provata.) Se non lo manda, `g_fieldDrag`/`barDrag` restano veri fino al primo movimento del mouse e tutti i tasti tranne Esc non fanno niente.

## Il motore: correzioni prima della 1.0.0-beta.15 (motore-minimo, dicembre 2026)

- [ ] (Zyruel) Il tasto Menu (o Maiusc+F10) sull'icona vicino all'orologio (prompt 151, 19/12): selezionata
  l'icona con Win+B e le frecce, il menu si apre con la prima voce evidenziata, come con Invio; il destro
  vero del mouse no. Provato da Claude solo con i messaggi come li manda Windows 11 per Invio (il tasto
  Menu come `WM_CONTEXTMENU` nel punto dell'icona, mouse altrove): che Windows 11 faccia lo stesso col
  tasto vero non è verificato. (Claude, 21/12: tentato con Win+B, le frecce e il tasto Menu veri, non riuscito: l'icona
  di `z-f-dev.exe --icona` sta nell'area nascosta, e con i tasti simulati il fuoco è finito sull'icona di un'altra app,
  il cui menu è rimasto aperto; non si riprova da script.)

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

## Il lavoro sui thread, gli altri moduli (prompt 062, z-f-dev, dicembre 2026)

Provati da Claude il 10/12 a schermo: WinSxS con la colonna Dimensione, l'anteprima (JSON,
cartella), lo zip (dentro, copia e incolla fuori, trascinamento verso i Preferiti), un file
trascinato nei Preferiti, le miniature, la barra laterale con le unità di rete, 10 finestre nuove
chiuse a lettura in corso. Restano:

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

- [ ] (Zyruel) Dopo il prompt 131 l'icona è quella del motore (`core/tray.cpp`, stessa classe, stesso
  mutex, stesso messaggio "Chiudi"): con `build\z-f-dev.exe --icona` è nitida a 175% come prima, il
  tooltip dice "[z]f" e il clic vero apre il menu. Provato da Claude con messaggi (clic, doppio clic,
  destro, `TaskbarCreated`, "Chiudi", un secondo `--icona`, l'opzione accesa e spenta), a 100%: non l'ha
  vista a occhio.

### L'opzione "Icona di [z]f all'avvio di Windows" (prompt 057)

Provata da Claude il 9/12 con `z-f-dev` sulla chiave di prova (`HKCU\Software\z-f-dev\ProvaRun`, che
Windows non legge), con tasti e clic veri da script e PC fermo: l'interruttore acceso scrive la voce e
avvia l'icona (6 ms di scrittura, icona pronta in 30 ms), il secondo `--icona` esce, spento toglie voce e
icona (0,14 ms), registro pulito. Servono a te, sul registro vero (`z-f.exe`):

## Il menu del launcher (prompt 055, z-f-dev, dicembre 2026)

Provato da Claude il 9/12 a 100% con `build\z-f-dev.exe --menu=x,y`, tasti e mouse veri, catture dei
pixel: [z]f spento (processo solo per il menu: cartella → un [z]f normale con la cartella; file → la
sua app; file che non c'è → un [z]f con l'avviso; Esc, clic fuori e perdita del fuoco finiscono il
processo), [z]f acceso (il menu nel suo processo; cartella → scheda, Nuova finestra, Opzioni… con
il pannello aperto, avviso d'errore nella finestra più in alto), il bordo dello schermo (si apre
verso sinistra e in alto), 60 preferiti (scorrono con la rotellina), registro pulito.

- [ ] (Zyruel) Dal 127 il menu è quello del motore (`core/popup.cpp`): col mouse vero, un clic fuori
  dal menu lo chiude (Claude l'ha provato con il messaggio alla finestra), il clic su una voce la
  sceglie, e il clic sull'icona a menu aperto non lo riapre.

## Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata (z-f-dev, dicembre 2026)

(Il contesto e le altre prove di questa sezione sono in `da-verificare.md`, sotto lo stesso titolo.)

- (Zyruel) quanto dura il rilascio di una scheda (nel registro compare "scheda trascinata: rilascio lento"
  solo oltre `LOG_MSG`: se non compare, è sotto la soglia); (provati da Claude il 18/12, prompt 137,
  con `Prova.trascina`: Esc con la scheda solo premuta, sotto la soglia, annulla e lascia selezione
  e filtro; un file trascinato da Explorer con "Vai a" aperto non ha bersaglio, mostra il divieto
  e non sposta niente);

## Giunzione rinominata, rinomina su un'unità collegata (z-f-dev, dicembre 2026)

Provato da Claude il 18/12 con `prove\giunzione-prova.py` (8 casi, anche su `Z:` → `\\127.0.0.1\C$`).

- [ ] (Zyruel) Un link simbolico a cartella (`mklink /D`: vuole la modalità sviluppatore o
  l'amministratore) aperto e rinominato da fuori, anche con la destinazione nella stessa cartella:
  la lista segue il nome nuovo, come per una giunzione. (Claude, 21/12: non provabile da qui, la modalità sviluppatore è
  spenta e `mklink /D` dà «privilegi insufficienti»; senza amministratore resta a Zyruel.)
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
