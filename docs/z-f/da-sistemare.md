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

- [ ] **Il colore della seconda serie dei grafici, `C_GRAPH_2`** (nit di documenti, `docs/core/DESIGN.md` §2, ramo
  `dev-core`). È ancora *Proposta* (#FFA94D scuro, #B35A00 chiaro), e nel codice è già così (`core/theme.h`). Scelta:
  va bene così (nel DESIGN comune diventa Deciso) o un altro colore.

## Da correggere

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

Decise da Zyruel il 21/12/2026 (i motivi sono proposti da Claude: le scelte consigliate le ha confermate senza un motivo suo, le altre le ha scelte lui):

- [ ] **Scelte del 21/12/2026 da fare nel codice: resta una, delle prove a schermo** (tre le ha fatte il 162, la quarta il 164:
  la chiusura lenta dopo una GPU persa di giorno non si riproduce, limite scritto in ARCHITETTURA, «Una chiusura lenta»; resta da
  provare di notte con lo schermo spento).
  (e) Una prova con un trascinamento vero del bordo (mouse vero) che dica se i 25–95 ms di `WM_SIZE`
  si sentono; poi si sceglie tra tenere (scrivere i valori in `/prova` §6) e `render()` senza vsync nel ciclo dei frame
  (`core/loop.cpp`). **Prova fatta il 21/12/2026** (Claude, mouse vero con `SendInput`, finestra 1000 × 700 di z-f-dev a 96 DPI
  trascinata per l'angolo in basso a destra: 700 movimenti in 6,3 s, la finestra da circa 734 × 538 a 1235 × 851 px, a 100% e con
  `--scala=1.75`; 8 catture dello schermo a metà trascinamento per prova): nel registro nessun «messaggio lento» `0x0005` né
  `0x0047` e nessun «Present lento»; una sola «attesa vsync lunga» (63 ms, a 175%, alla chiusura); frame mediana 0,05–0,08 ms,
  99% 0,20 ms su circa 717 frame; nelle catture nessun pixel nero puro nelle ultime 6 colonne e righe dell'area interna (sempre
  i colori dello sfondo). Limite: 8 foto ferme non dicono se le righe sfarfallano tra un frame e l'altro, e col mouse vero i
  25–95 ms non sono comparsi: la breve di stabilità (`PostMessage`, senza trascinamento vero) ha invece 3 volte «messaggio
  lento 0x0005» e 3 «0x0047» da circa 70 ms e 2 «Present lento» da 69 ms nello stesso istante, al giro 3 (da che gesto
  nascano non è stato cercato). La scelta resta a Zyruel.

- [ ] **Voci lente nel registro, causa non cercata** (prove del 170 e del 195). Ogni riga di `build\z-f-log.txt` ha il PID
  (214): alla prossima volta si sa da quale processo vengono. Restano da capire `messaggio lento 0x0020`
  (`WM_SETCURSOR`) da 45–46 ms (21/12, 21:25–21:28; non si sa se ricorre col mouse sulle liste di z-f-dev) e i «Present
  lento» di 42–47 ms, circa 60 ms dopo un «finestra chiusa: liberata» (24/12, quattro, i primi tre prima delle modifiche
  del 195).

- [ ] **Il consenso dell'aggiornamento senza la finestra che l'ha chiesto** (165; motore, `dev-core`): chiusa la finestra
  proprietaria (`j->owner`, `updAdminStart`) mentre il consenso è aperto, il consenso resta senza proprietaria e l'esito passa da
  `updOrphan` (non provato col consenso vero). Tenerla viva vorrebbe un'informazione del motore (`U.asker`).
