# Lo strumento dello schermo: le regole

Dettaglio della sezione 4.3. «Sezione N» o «§N» senza altro è una sezione di [SKILL.md](SKILL.md).

Solo per ciò che 4.2 lascia fuori. Tutto qui sotto vale per `z-f-dev.exe` e, con il suo nome, per
`z-t-dev.exe`.

- **Un clic su un'icona dell'area di notifica solo se è la nostra, identificata prima** (21/12/2026:
  nella prova 170 un tasto destro su un'icona presa a caso era di un altro programma avviato come
  amministratore; il suo menu è rimasto aperto più di 12 minuti e finché c'è `SetCursorPos` e Esc
  non fanno niente). Prima del clic si legge il tooltip dell'icona (mouse fermo sopra) o si cerca la
  finestra dell'icona per PID di `--icona`; se non si riconosce, non si clicca e la voce resta a Zyruel.
  Un menu di un altro programma lasciato aperto non si chiude con tasti (Alt+F4 può chiudere il suo
  programma): lo si dice a Zyruel.
  - **Il modo più sicuro di riconoscerla** (170, 30/12/2026): `Shell_NotifyIconGetRect` con la finestra
    `<ZF_ID>-icona` del nostro PID e `uID` 1 dà il suo posto; con l'icona nascosta dà quello della «^», e
    richiamata a riquadro aperto quello dell'icona. `motore-minimo --solo-icona` non è un'icona ferma: è una
    prova che apre un menu e si chiude da sé; per un'icona che resta si usa `--icona`.

- **Il permesso (`request_access`) si dà solo sul PC, una volta per sessione**
  (https://code.claude.com/docs/en/desktop.md, "Computer use"): se Zyruel non è lì la richiesta
  viene rifiutata da sola, anche se in chat ha detto di sì o "pc libero". Nella 1.0.0-beta.10, 6
  richieste negate in 4 sessioni e quattro suoi messaggi per capire perché non succedeva niente.
  - **Zyruel lontano** (scrive dal thread del progetto o dal telefono, o dice che non è al PC):
    niente `request_access`. Si fa tutto quello che non chiede lo strumento dello schermo
    (compilazione, registro, programmi e script di `prove\`, per esempio `formattata-tokenizer.py`,
    e le prove a messaggi di 4.1, che non vogliono il permesso), si scrivono in
    `prove\da-verificare.md` (sezione 8) solo le prove che chiedono lo strumento (4.2) e lo si dice
    in una riga: "le prove con il mouse vero aspettano che tu sia al PC per premere Consenti".
  - **Zyruel al PC:** prima della richiesta gli si dice che sta per comparire e che va premuto
    "Consenti"; se non si sa dov'è, glielo si chiede.
  Prima si avvia la finestra di prova (`prove\dev.bat`), poi
  si chiede, in una sola richiesta, `["z-f-dev.exe", "File Explorer"]` (`z-t-dev.exe` per [z]t):
  - `"z-f-dev.exe"` o il percorso completo dell'exe. `"z-f-dev"` e `"[z]f"` non sono
    riconosciuti, e nemmeno l'exe se non è in esecuzione (39 richieste fallite nelle sessioni
    della 1.0.0-beta.4; lo ferma `.claude/hooks/regole.sh`). Lo stesso per i programmi di prova
    (`"dialoghi-prova.exe"`, avviato prima);
  - con `systemKeyCombos: true` lo strumento manda anche Alt+Tab e Alt+F4 (provato l'1/12: prima
    le prove con Alt+Tab restavano da fare). Con `clipboardWrite` il `type` di un testo lungo
    passa dagli appunti di Zyruel e li sostituisce: lo si dice. L'1/12 anche senza
    `clipboardWrite` un `type` con un percorso (`C:\…`, `\\server\…`) è passato dagli appunti
    ("Typed (via clipboard)"): lo si dice sempre prima di scrivere percorsi;
  - `"File Explorer"`, concesso solo per il clic: quando davanti c'è il desktop lo strumento
    rifiuta qualsiasi clic, anche quello che riporta davanti z-f-dev ("The desktop shell is
    frontmost": 13 volte in 7 sessioni della 1.0.0-beta.6, poi chiesto a parte in 5). Si usa solo
    per quel clic: niente doppio clic, tasto destro o Invio sul desktop.
- **Prima dei tasti, la finestra davanti:** un clic su z-f-dev (al centro della barra del titolo,
  lontano dai pulsanti) all'inizio di ogni batch che preme tasti. Altrimenti i tasti finiscono
  nel desktop o nella finestra di Claude e il batch si ferma (44 volte nella 1.0.0-beta.4).
  - Per riportarla davanti si clicca, **mai `open_application` su z-f-dev**: avvia una seconda
    finestra di prova (3 volte nella 1.0.0-beta.6, lo ferma `regole.sh`).
  - La finestra di avanzamento di Windows di una copia lunga va davanti e prende la tastiera:
    un tasto durante la copia va a lei (1/12, Ctrl+Shift+N perso). Prima si clicca sulla lista.
    Compare con un ritardo e può riprendere la tastiera anche dopo quel clic (prompt 015: ↓ è
    arrivato a [z]f, il "txt" del filtro subito dopo no): un filtro "durante la copia" si scrive
    prima di incollare, e durante si cambia solo il cursore, con un clic e una freccia.
  - La barra del titolo di [z]f è la barra delle schede: dopo aver ristretto la finestra il "+"
    si sposta, e un clic "al centro" può aprire una scheda (1/12). Il punto si riprende dallo
    screenshot dopo ogni cambio di dimensione.
- **Il tema chiaro non si giudica dallo screenshot:** lo strumento schiarisce i colori quasi
  bianchi (bordi `C_LINE`, righe alterne `C_CODE`, selezione `C_SEL` spariscono, il testo nero
  sembra grigio), anche nello zoom. Si guarda con `prove\cattura.ps1` (pixel veri in un PNG, poi
  Read), che però vede la barra dello strumento in alto a destra (1/12: tabelle "senza bordi" che
  invece li avevano).
- **L'exe rinominato perde il permesso:** lo strumento riconosce le finestre dal percorso
  dell'exe del processo. Con `build\z-f-dev.exe` rinominato mentre le finestre sono aperte (per
  la prova di "Nuova finestra" che non parte, o per LNK1104) le finestre spariscono dagli
  screenshot e i clic vanno al desktop, anche dopo aver rimesso il nome. Si chiede il permesso
  anche per l'exe col nome nuovo (`request_access` col percorso completo, Zyruel al PC preme
  Consenti) e le finestre tornano visibili (2/12: così è passata la prova dell'avviso "non esiste
  più"); senza, si chiudono per PID e si riaprono.
- **Nomi dei tasti:** `=` e `+` si scrivono come carattere (`ctrl+=`); `ctrl+equal` e `ctrl+plus`
  fermano il batch ("Invalid key name", 1/12).
- **`hold_key` non ripete:** tiene il tasto, ma Windows non manda le ripetizioni per i tasti
  simulati (1/12: X tenuta 2 s nel filtro scrive una X sola). Le prove "tenendo premuto" un tasto
  restano a Zyruel.
- **Niente tasti col tasto del mouse premuto:** dopo `left_mouse_down` lo strumento rifiuta ogni
  `key`, anche in una chiamata a parte (1/12: "the left mouse button is already down"). Le prove
  "trascinando…, Alt+Tab" o "…, Esc" restano a Zyruel. Un clic con un tasto (`text: "shift"`)
  preme prima il tasto, come una persona: con un menu di [z]f aperto Shift lo chiude.
- **Mouse fermo e lista che cambia:** i cambi si fanno da fuori (un file creato o rinominato da
  Bash nella cartella di prova), non coi tasti: ogni tasto chiude il tooltip (`WM_KEYDOWN` →
  `tipHide`), anche F5. I totali delle cartelle restano in cache 60 s (`DS_FRESH`): per vederli
  cambiare si aspetta un minuto con `wait` dello strumento (il `sleep` lungo di Bash è bloccato).
- **Bordi delle colonne:** la fascia è larga pochi pixel e lo screenshot non mostra la linea: si
  mette il mouse sul punto e si guarda con `cattura.ps1` (la linea compare solo sopra la fascia).
  Un bordo comanda la colonna alla sua **destra**: per allargare Tipo si trascina il suo bordo
  sinistro verso sinistra (4/12: trascinato quello di Data modifica, sembrava un difetto).
  Una rinomina da fuori che cambia solo le maiuscole si fa con `cmd //c "ren Viaggi viaggi"`: `mv`
  di Bash non la fa in un passo.
- **Alt+Tab verso una finestra concessa:** con una seconda finestra z-f-dev aperta per ultima
  (`prove\dev.bat` su un'altra cartella di prova) Alt+Tab va lì e i clic dopo restano permessi; la
  stessa finestra fa da sorgente per i "file trascinati da fuori" (1/12).
- **Ingrandire, non trascinare il bordo fuori:** un `left_click_drag` che finisce sul desktop è
  rifiutato (Explorer solo clic), quindi la finestra si allarga col pulsante ingrandisci, e un
  pannello si stringe trascinando il suo divisorio dentro la finestra.
  - Se davanti c'è un'app che non è né z-f-dev né il desktop (un desktop remoto, un programma
    di cattura), Zyruel sta usando il PC: ci si ferma e si aspetta (sopra, "Rispetto per
    Zyruel").
- **Ctrl+rotellina:** lo strumento non tiene Ctrl con la rotellina (`scroll` con `text: "ctrl"`
  non lo manda): si usa `prove\rotella.py` (sezione 3), non uno script improvvisato (un tentativo
  con Windows Forms è stato negato dal classificatore).
- **Trascinamenti nel batch:** fra `left_mouse_down` e `left_mouse_up` solo movimenti e attese,
  niente tasti (il batch viene rifiutato). Una breve `wait` prima del primo movimento evita "could
  not be verified this soon". Il mouse non esce dalla finestra di prova: sul desktop (Explorer,
  solo clic) il movimento viene rifiutato e il batch si ferma col tasto premuto (si rilascia con
  `left_mouse_up`). Per far scorrere oltre il bordo basso si ingrandisce la finestra e si va sulla
  banda in fondo (prompt 006).
  - **Mai `left_click` e subito `left_mouse_down` sullo stesso punto:** arrivano come doppio clic
    e il file si apre (4/12 sera: un .txt aperto in Notepad++, che è andato davanti col tasto del
    mouse ancora premuto, e lo ha dovuto rilasciare Zyruel). Si seleziona col clic, poi
    `mouse_move` di qualche pixel e `wait` di 1 s prima del tasto premuto.
- **Due finestre dello stesso processo** (Ctrl+N): le prove senza schermo sono in
  `finestre-prova.py` (sezione 3). `taskkill //PID` senza `/F` ne chiude una per volta: con due
  finestre si ripete (4/12). `finestre.ps1` le vede tutte, `sposta.ps1` solo la
  prima per PID. Per affiancarle: Win+→ sulla seconda, poi un clic sulla miniatura della prima
  nell'aiuto di Windows per affiancare (4/12 sera). Nell'aiuto possono comparire finestre di
  Zyruel: si clicca solo z-f-dev.
- **Nomi dei tasti di pagina:** `pagedown` e `pageup`; `Next` e `Page_Down` fermano il batch.
- **La scala del monitor si legge in F12, non si presume:** "icone 16 px" è 100%, "28 px" 175%.
  Il 4/12 notte il monitor era a 100% e due esiti erano stati scritti "a 175%" (corretti dopo).
- **Prove col mouse nella lista:** si fanno in una cartella di prova con file finti
  (`prove/cartella.sh`), mai in cartelle vere. Il trascinamento dei file parte da icona e nome di una voce selezionata, e in
  una cartella con nomi lunghi il nome occupa tutta la colonna: un punto che sembra vuoto può
  avviare uno spostamento vero (è successo in WinSxS, annullato). **Prima di premere, uno zoom
  sul punto.**
- **Le coordinate si leggono dallo screenshot intero, non dallo zoom:** l'immagine dello zoom non
  dice la sua scala, e una x stimata da lì sbaglia di qualche pixel (prompt 007: un doppio clic su
  "10" è caduto sullo spazio prima). Lo zoom serve a guardare, poi il punto si prende sullo
  screenshot. Lo stesso per il PNG di `cattura.ps1` (1/12: un clic su "… 3 voci" stimato da lì è
  caduto sulla parentesi, e sembrava un difetto).
- **Alt+Tab verso Claude:** la finestra di Claude sta sull'altro monitor, quindi dopo Alt+Tab il
  mouse resta sopra z-f-dev e Windows le manda un movimento: si prova il caso "un'altra app
  davanti che non copre il mouse" (1/12, tooltip che tornava). Chi è davanti lo dice
  `GetForegroundWindow` (da PowerShell con `Add-Type`), non lo screenshot, che non mostra Claude.
- **La finestra di avanzamento di una copia** è di z-f-dev: i clic sulla lista e il testo nel
  filtro durante la copia passano (2/12 sera). Se un batch si ferma con "Z-f-dev is not in the
  allowed applications", davanti c'è una z-f-dev di un'altra sessione (un altro exe, nel suo
  scratchpad): `prove\finestre.ps1` lo dice, e lo schermo si chiede a chi l'ha aperta.
- **Un avviso informativo dura 2,5 s** (`NOTICE_INFO`): dopo uno script da Bash il batch dello
  strumento arriva qualche secondo dopo e l'avviso è già sparito. Lo script si lancia in
  background con un'attesa (`(sleep 4; python …) &`) e il batch guarda la barra ogni 0,6 s (2/12
  sera: "Profilo … eliminato", creduto mancante, c'era).
- **Clic rapidi (doppi, tripli):** due `middle_click` o `left_click` di fila nel batch arrivano
  come due clic separati, non come doppio clic (prompt 014: due clic centrali hanno chiuso due
  schede invece di provare `WM_MBUTTONDBLCLK`). Si mandano alla finestra nel punto del mouse come
  li manda Windows (DOWN, UP, DBLCLK, UP, DOWN…) con `PostMessageW`, come fa `rotella.py`; il
  `double_click` dello strumento invece arriva come doppio clic.
- **Ciò che si sposta sotto il mouse:** lo strumento muove il mouse e clicca dopo più dei ~100 ms
  di una dissolvenza: un clic durante la dissolvenza (il cestino che entra accanto al glifo rosso
  di un preferito) si prova con `prove\clic.py` (sezione 3), con la finestra davanti (prompt 009 e
  2/12: quando il glifo scivolava, il clic a 37 ms dall'arrivo armava il cestino; dal 4/12 il
  glifo resta fermo).
- **Una zona coperta nello screenshot:** lo strumento copre con un rettangolo la finestra di
  un'app non concessa, anche quando sta dietro (prompt 016: il centro dello schermo, sopra la
  finestra ingrandita). `cattura.ps1` lì vede i pixel veri di z-f-dev (2/12: i valori di F12),
  quindi la zona si legge da lì; per cliccare si porta la finestra di prova fuori dalla zona con
  `sposta.ps1` (2/12: a sinistra, 600 × 1330), mai un clic dentro la zona coperta. La barra di
  Claude, in alto a destra e sempre in primo piano, invece copre davvero: una finestra ingrandita
  ci finisce sotto (anche per `cattura.ps1`), una larga 2000 px no.
- **Un avviso che non si vede:** sta tra il filtro e i contatori, e con la finestra di prova
  stretta e l'anteprima larga non ha spazio (prompt 009): si chiude l'anteprima (Alt+P) o si
  allarga la finestra prima di guardarlo.
- Attenzione a dove si clicca nella barra del titolo di [z]f: a destra ci sono riduci,
  ingrandisci e chiudi.
- Non usare `open_application` per un programma di confronto già aperto, perché ne apre una
  finestra nuova: per portarlo davanti basta cliccarlo.
- Lo strumento che controlla lo schermo non lascia cliccare nei dialoghi Apri/Salva: il salto
  "al ritorno" (`filedlg.cpp`) con un dialogo vero lo prova Zyruel. Senza mouse né tastiera lo
  simula `dialoghi-prova ritorno <pid di z-f-dev> <A> <B> [ms] [ms in [z]f]`, che funziona anche a
  PC bloccato (porta davanti le finestre e legge il primo piano dalla notifica).
