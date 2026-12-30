# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

Due parti: **Da decidere** (la voce aspetta una scelta di Zyruel: "è voluto?", quale delle due
strade) e **Da correggere** (la strada è chiara, o l'ha già scelta Zyruel). La sessione che
aggiunge una voce da decidere la chiede a fine sessione con `/zw:decide`, se Zyruel c'è; decisa,
la voce passa in "Da correggere" con "deciso da Zyruel il …, motivo: …". Una voce si corregge
con `/zw:fix` (CLAUDE.md, "Il lavoro"). Il 2/12/2026 10 voci su
15 aspettavano una decisione e il file sembrava "sempre pieno".

## Da decidere

## Da correggere

- [ ] **Menu del launcher: un preferito-file con l'icona sua che non esiste più resta senza icona** (prova 170; prompt
  221, `dev-core`). Deciso da Zyruel il 30/12/2026: si ripiega sull'icona del tipo (`iconExt`), motivo: il menu si
  comporta come la barra laterale. Non scelta: lasciare il posto vuoto.

- [ ] **[z]f: `/code-review` e `/controllo` della 1.0.0-beta.18, rilievi minori non corretti** (rilascio della beta.18).
  - `goto.cpp` (`gotoExec`): la riga di uno zip (`dir == -2`) non rifà la verifica se la cartella aperta cambia nome.
    Invio dopo la rinomina darebbe «percorso non trovato»; caso stretto, non provato.
  - `launcher.cpp` (`launcherNoticeWait`) legge lo stato privato di `core/popup.cpp` (`NoticeLock`,
    `g_noticeRunning`): serve un richiamo del motore (`dev-core`).
  - `devguard.cpp`, solo build di prova: `devOpen` somiglia a `finalPathOf` (`watch.cpp`); il costo di
    `devListedInside` non ha una riga «Misurato:» in ARCHITETTURA.
  - `drag.cpp` (`dropProbe`, solo build di prova) legge il file di `ZF_PROVA_RILASCIO` sul thread dell'interfaccia:
    scrivere l'eccezione in `/controllo`, o passare il percorso nel messaggio.
  - `/controllo`, «Eccezioni scritte»: manca `CmpVisit` (memoria condivisa tra il lavoro del confronto e il timer 28).

- [ ] **[z]t: la riga grigia di un processo finito resta in una vista filtrata** (218, visto da `zt-blocco-prova.py`; ramo
  `dev-zt`). Con un filtro attivo e dopo aver usato la tastiera, la riga è rimasta oltre 15 secondi. Causa non cercata:
  può essere l'ordine fermo mentre si usa la lista (`procs.cpp`). Lo script la salta.

- [ ] **[z]t: `--scala` non vale per la finestra principale** (218, revisione; ramo `dev-zt`). `app/z-t/main.cpp` mette
  `UI.scale` da `GetDpiForWindow` e non da `scaleInitial`, contro il DESIGN comune («Scala forzata»): le foto di [z]t a
  175% partirebbero alla scala dello schermo. Letto nel codice, non provato.

- [ ] **[z]f: nel confronto Canc e Ctrl+Z portano le due liste in fondo** (prompt 216, a messaggi, tre volte su tre). Due
  cartelle da 80 file, lista in cima, un file di sinistra eliminato (la vista resta in cima) e rimesso con Ctrl+Z: il file
  torna, ma le due liste scorrono fino alle ultime righe e in vista non c'è nessuna selezione. Causa non cercata; in una
  finestra senza confronto non provato. Si rivede con `confronto-prova.py gesti` (foto `-gesti-10-annulla.png`).

- [ ] **[z]f: `confronto-prova.py` rifà per conto suo i gesti a messaggi e la cattura** (216, `/controllo`).
  `ProvaMsg` (`premuti`, `tasto`, `scrivi`, `clicca`, `cattura`, `png_grezzo`) ripete `finti.Finestra` e
  `finestra-prova.py`, e il suo `premuti` non controlla che i modificatori restino premuti. Non si importano com'è perché
  `finestra-prova.py` e `finestre-prova.py` mettono i loro `argtypes` sulle stesse DLL (`ctypes.windll`). Da fare: i gesti e
  la cattura in un modulo con DLL sue (`WinDLL`), usato da tutti e due; `finestra-prova.py` è uguale in [z]t.

- [ ] **[z]f: il launcher guarda lo stato interno dell'avviso a comparsa del motore** (215, `/controllo`).
  `launcherNoticeWait` (`app/z-f/launcher.cpp`) legge `g_noticeRunning` sotto `NoticeLock`, che sono di
  `core/popup.cpp`: un cambio del motore lì romperebbe l'attesa di «Icona non tolta» senza avvisi. Da fare sul
  ramo `dev-core`: una funzione del motore che dice se un avviso è ancora a schermo (o che lo aspetta), e [z]f la usa.

- [ ] **[z]f: una prova a messaggi perde un Ctrl se intanto si scrive sulla tastiera vera** (216, suite intere con il PC
  in uso). La finestra di prova, anche dietro le altre, legge i modificatori veri: un F2 è arrivato con Maiusc
  (`[vera: maiusc]` nel registro dei tasti) e dal 216 un tasto mandato senza modificatori aspetta che non ce ne sia
  premuto nessuno. Resta il verso opposto: un Ctrl+V di `con` è stato letto come V e la suite si è fermata su «nessuna
  copia finta aspettava di essere lasciata andare». Deduzione: chi scrive intanto azzera il tasto che la prova ha messo.
  Da fare: nella copia finta i modificatori li dice la prova, non la tastiera.

  Lo stesso messaggio si era fermato una volta nel 182 (blocco «copia mentre il lato resta senza voci in vista», dedotto
  dall'ordine); che la causa fosse questa è una deduzione.

- [ ] **[z]f: le suite a messaggi vanno avanti anche se un passo di preparazione non è riuscito** (217, suite intere con il
  PC in uso; rilanciati da soli i casi passano). Tre casi, il primo pericoloso:
  - `filtro-casella-prova.py`, `scheda_dentro`/`non_apre`: la finestra stava una cartella più su, e F2 ha rinominato la
    cartella di prova stessa (`casella` in `r-lento`). Alla riapertura il percorso mancava, [z]f ha aperto la cartella
    dell'utente e i casi dopo hanno premuto F2 lì: 16 rifiuti di `devguard.cpp`, nessun file toccato. Dal 217 `apri`
    (`finti.py`) e `avvia` (`finestre-prova.py`) si fermano se la cartella non c'è. Resta da fare: prima di F2, Canc e
    Ctrl+V controllare il titolo della finestra (la cartella aperta), come `blocco-prova.py`.
  - `copia_del_confronto_con_la_voce_in_rinomina`: Copia → con «Niente di selezionato». Ipotesi: i 2 s fissi dopo
    l'apertura del confronto non bastano.
  - `destinazione-vaia-prova.py`, `lista_scorsa` e `piu_voci_selezionate` (una volta ciascuno): causa non trovata.

- [ ] **[z]f: `destinazione-vaia-prova.py`, «zzlk non si è aperta» con la cartella aperta** (216, una volta, blocco
  `piu_voci_selezionate`). La foto mostra «zzlk» aperta e in ordine per Destinazione, l'Invio letto senza modificatori:
  `apri_zzlk` non ha riconosciuto l'intestazione in 200 foto. Causa non trovata. Se ricapita, `destinazione-fermata-testa-attesa.png`
  e `-testa-ora.png` in `build\` dicono se la lista è arrivata tardi o l'intestazione è diversa.

- [ ] **[z]f: la prova della casella del filtro si è fermata una volta su «il cursore del campo non si trova»**
  (prompt 190, mentre si usava il PC; blocco `cursore_altra_lista`). Causa non trovata (un menu lento ad aprirsi non
  la riproduce). Se ricapita, `build\casella-cursore.txt` e le foto del campo senza menu e col menu dicono se il filtro
  era vuoto, se la finestra aveva il fuoco e che cosa è stato confrontato.

- [ ] **[z]f: `destinazione-vaia-prova.py`, l'intestazione rimasta ordinata per Nome dopo Ctrl+1, Ctrl+2 e Ctrl+W**
  (revisione del 200, mentre si usava il PC; una volta). Non riprodotto. Ipotesi non provata: un tasto con Ctrl letto
  dopo che `con` ha rimesso la tastiera. Dal 216 quella strada ferma la prova subito («il tasto … non è stato letto
  entro 3 s») e `ordine_destinazione` controlla che l'intestazione sia cambiata: se ricapita, guardare
  `build\destinazione-fermata.*`.

- [ ] **Voci lente nel registro, causa non cercata** (prove del 170 e del 195). Ogni riga di `build\z-f-log.txt` ha il PID
  (214): alla prossima volta si sa da quale processo vengono. Restano da capire `messaggio lento 0x0020`
  (`WM_SETCURSOR`) da 45–46 ms (21/12, 21:25–21:28; non si sa se ricorre col mouse sulle liste di z-f-dev) e i «Present
  lento» di 42–47 ms, circa 60 ms dopo un «finestra chiusa: liberata» (24/12, quattro, i primi tre prima delle modifiche
  del 195).

- [ ] **Il consenso dell'aggiornamento senza la finestra che l'ha chiesto** (165; motore, `dev-core`): chiusa la finestra
  proprietaria (`j->owner`, `updAdminStart`) mentre il consenso è aperto, il consenso resta senza proprietaria e l'esito passa da
  `updOrphan` (non provato col consenso vero). Tenerla viva vorrebbe un'informazione del motore (`U.asker`).

- [ ] **`regole.sh`: forme di push e di `--no-verify` che l'hook non ferma** (220 e sua revisione, lette nel codice o
  provate solo sulla copia; `dev`). Passavano anche prima: `git.exe push origin main`, `git push origin +dev`,
  `"--force"` tra virgolette, `git -C "a b" push origin main`, `(cd x && git push origin main)`, `git --no-pager` e due
  `-C` di fila, `refs/heads/main`, un comando preceduto da tabulazione, `git commit -m x \` e a capo `--no-verify`.
  Con la patch del 220: un `<<` aritmetico o una riga continuata nel corpo di un heredoc possono spezzare il comando,
  `--del` abbreviato passa in `locale`, e una here-string con apostrofi dispari blocca ancora per errore. Le modifiche
  all'hook le applica Zyruel. `main` ha anche `.githooks/pre-push` e la protezione di GitHub (non ricontrollati).

- [ ] **Menu del launcher: l'icona di un preferito-file solo online può far scaricare il file** (revisione del 221;
  dedotto dal codice, non provato; c'era già prima). `popupItemIcon` (`core/popup.cpp`) chiede alla shell l'icona dal
  percorso vero; la barra laterale lo evita con `onlineOnly` (`app/z-f/icons.cpp`), e i file solo online non si leggono.
  `PopupItem` non porta gli attributi: serve un campo del motore (`dev-core`) che `launcherFavsRead` riempie.

- [ ] **`--prova-icone-menu` non vede se il posto resta vuoto mentre l'icona arriva** (revisione del 221,
  `prove/motore-minimo.cpp`): togliendo `iconFailed` dalla condizione la prova passa lo stesso, contro DESIGN comune §7.
