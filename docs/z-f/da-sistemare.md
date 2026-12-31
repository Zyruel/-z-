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

- [ ] **[z]t: il secondo clic di un doppio clic sull'interruttore dà "Una scrittura è già in
  corso"** (prova del prompt 098, il 12/12, visto a schermo con i messaggi). Il DESIGN di [z]t §7
  dice che il secondo clic rimette la riga com'era; invece la prima scrittura (`runSetRun`, 0,07 ms
  sul thread) non ha ancora consegnato e `runSet` (`app/z-t/run.cpp`) rifiuta la seconda: la riga
  resta spenta, con l'avviso. Le strade: ricordare la richiesta e scriverla quando torna la prima
  (la riga cambia subito come ora), o togliere dal DESIGN che il secondo clic torna indietro.

- [ ] **[z]t: il PID dei Servizi in `C_ACCENT` sulla riga selezionata** (controllo del prompt
  098, il 12/12, dubbio). Sul fondo della selezione il contrasto scende a circa 4,3:1, e con il
  mouse sopra (`C_SEL_HOVER`) a circa 3,5:1: lo stesso motivo per cui il testo secondario passa a
  `C_DIM_SEL`. Le strade: un accento per la selezione in `theme.h`, o 3,5:1 accettato e scritto in
  DESIGN di [z]t §7. Vale anche per i collegamenti del pannello di dettaglio? Lì non c'è selezione.

- [ ] **[z]t: il tooltip di un processo che non si apre non dice «Accesso negato»** (prove a schermo del 31/12). Pannello
  di dettaglio chiuso, mouse fermo su un servizio (`amdfendrsr.exe`): descrizione, percorso, avvio e padre, senza Comando
  né Utente e senza dire perché. Il DESIGN di [z]t §4 (*Proposta*) vuole «Accesso negato · 🛡 per i diritti di
  amministratore»; il pannello lo scrive già per il comando (`app/z-t/dettaglio.cpp`). Le strade: la riga anche nel
  tooltip (*Proposta*), con lo scudo del font di icone e non il carattere 🛡 (§7), o toglierla dal DESIGN.

- [ ] **[z]f: nel confronto, rimettere al posto le voci nuove costa sul thread dell'interfaccia** (222). Con 100.000 file
  comparsi tutti insieme in una cartella a confronto, `cmpCarryNew` prende 10 ms se la lista è già per nome e fino a
  60 ms in ordine a caso (`prove\confronto-stato-prova.cpp`); prima le metteva in fondo, senza ordinarle. Con poche voci
  nuove il costo non si vede. Due strade: tenerlo (*Proposta*: è un caso estremo, e senza torna lo scorrimento in fondo
  dopo Annulla), o prendere l'ordine già pronto del riquadro quando è per nome.

- [ ] **[z]f: «Vai a», allo scadere della verifica si apre la prima voce anche se somiglia poco** (222, visto nella
  prova). La verifica del comando non risponde entro 1,5 s: Invio apre la prima voce dopo la riga della verifica, per
  esempio un recente «…\interno.zip» a chi ha scritto «dentro.zip». È la regola di «Esegui» (DESIGN §7), ora anche per
  la riga di uno zip. Due strade: tenerla, o restare su «Vai a» con l'avviso «La verifica del comando non ha risposto».

## Da correggere

- [ ] **[z]f: «Vai a», il Tab sulla riga di uno zip con la cartella rinominata non dà segno mentre si riverifica**
  (revisione del 222; dubbio, non provato su una rete). `gotoComplete` (`goto.cpp`): sulla riga di uno zip il Tab rifà
  la verifica e non fa altro. Su disco la riga cambia subito; con una verifica lenta (zip su un server) fino all'esito
  non si vede niente (DESIGN §7, *Avvisi*) e il Tab va ripetuto.

- [ ] **[z]f: la fermata delle suite a messaggi non copre la rinomina col clic lento** (223, `/controllo`). Due clic
  distanziati sul nome, il testo e Invio rinominano senza passare da un tasto o da un menu che `finti.Finestra` controlli
  (`prove/finti.py`); da fuori non si sa se la casella del nome è aperta. Oggi nessuna suite lo fa, e fuori dalle cartelle
  di prova rifiuta `devguard.cpp`. Se una suite lo usa: la copia finta dica le caselle aperte, come fa già
  `filtro-casella-prova.py`, e l'Invio passi dalla fermata.

- [ ] **[z]f: due fermate delle suite a messaggi senza causa trovata** (217, suite intere con il PC in uso):
  - `copia_del_confronto_con_la_voce_in_rinomina`: Copia → con «Niente di selezionato». Nel 219 non si è riprodotto,
    nemmeno senza nessuna attesa dopo l'apertura del confronto; i 2 s fissi ora sono un'attesa sulla voce scelta
    («Copia percorso»), quindi che fossero loro la causa non è dimostrato.
  - `destinazione-vaia-prova.py`, `lista_scorsa` e `piu_voci_selezionate` (una volta ciascuno); nel 219 la suite intera
    è passata al primo lancio.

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
- [ ] **La prova dell'aggiornamento si rifà a mano ogni volta** (108: fatta due volte). Chiave di prova in
  una `LOCALAPPDATA` finta, `ZF_UPD_KEY` di prova in `id.h`, due build, firma, `releases.json`, cartella
  protetta con `icacls`. Uno script in `prove\` che prepara tutto e rimette `id.h` com'era.
- [ ] **[z]t: il gesto del bordo del pannello è rifatto a mano** (controllo prima del primo rilascio, sicuro).
  `detailDragStart`/`Move`/`End` (`app/z-t/dettaglio.cpp`) invece di `tableDragStart` del motore, come fa [z]f per l'anteprima:
  il bordo salta di qualche pixel alla presa e il doppio clic non rimette `DETAIL_W`. Proposta: un bordo in più in
  `ProcEdges` e il doppio clic come in [z]f (sceglie Zyruel: il DESIGN dice solo «trascinabile»).
- [ ] **[z]t: i testi troncati del pannello di dettaglio non si leggono per intero** (stesso controllo). Riga di comando oltre
  4 righe, file aperti, servizi e descrizione finiscono con «…» senza tooltip, contro DESIGN comune §4. Proposta: il tooltip
  col testo intero sulle righe troncate; o l'eccezione scritta nel DESIGN di [z]t §6.
- [ ] **[z]t: Servizi e App di avvio non dicono che stanno caricando** (stesso controllo, dubbio). Fino alla prima lettura
  (461 ms a freddo per l'avvio) la pagina è vuota; DESIGN comune §6 vuole «caricamento…» dopo `LOADING_AFTER`.
- [ ] **[z]t: la mano solo sui totali della barra laterale** (stesso controllo, dubbio). DESIGN di [z]t §3 dice «hover e mano come
  le voci», ma sulle voci delle parti il cursore è la freccia (`app/z-t/input.cpp`, `WM_SETCURSOR`). Sceglie Zyruel quale dei due.
- [ ] **[z]t: se i contatori della GPU non si aprono non lo dice nessuno** (stesso controllo, dubbio). `sysGpuOpen`
  (`app/z-t/totali.cpp`) esce in silenzio: il grafico manca come senza scheda. Proposta: una riga nel registro.
- [ ] **[z]t: il nome lungo di un gruppo si rimisura un carattere alla volta** (stesso controllo, dubbio, non misurato).
  `groupLabel` (`app/z-t/colonne.cpp`), a ogni frame per ogni intestazione che non ci sta. Prima misurare.
- [ ] **ARCHITETTURA di [z]t, «Cosa chiede al motore»** (stesso controllo): è scritta come una richiesta, ma quasi tutto c'è già.
  Da riscrivere come «Cosa usa del motore». In DESIGN comune §7 «prendono il posto delle barre di oggi» è storia (`dev-core`).
- [ ] **[z]t: riaperto durante lo scambio dell'exe non compare** (controllo del prompt 108; dedotto dal
  codice, non provato, caso stretto). Finestra chiusa col consenso di amministratore ancora in attesa:
  il processo resta nascosto col suo mutex (`WM_CLOSE`, `UI.closePending`), un secondo [z]t la trova in
  `otherInstance` (`app/z-t/main.cpp`), la porta davanti senza mostrarla ed esce. Proposta: il secondo
  chiede al primo di rimostrarsi e di non uscire a scambio finito.
- [ ] **[z]t: «Chiudi l'albero» su un processo con finestra e figli non chiede dei figli** (prove a schermo del 31/12,
  mouse vero, quattro volte su quattro). `processo-prova.exe chiude` con due figli `dorme`, Maiusc+Canc sul padre: il
  padre dice «Chiusura…» e si chiude, sui figli «Terminare?» non si vede e restano vivi. Succede col mouse sulla riga del
  padre (il caso normale) e col mouse fuori dalla tabella, senza muoverlo; col mouse su un figlio la domanda resta. Un
  albero senza finestre va bene. Il DESIGN di [z]t §5 dice «con la stessa conferma su ogni riga». Sospetto (Deduzione):
  `actHover` (`app/z-t/azioni.cpp`) tratta la riga in `ACT_CLOSING` come «fuori dalla conferma» e la annulla su tutte; il
  movimento del mouse forse lo manda Windows quando la finestra si chiude. *Proposta*: finché una riga dello stesso gesto è
  in «Chiusura…», la conferma dei figli aspetta e si arma alla fine dell'attesa.
- [ ] **[z]t: Esc nel filtro porta il cursore sulla prima riga** (prove a schermo del 31/12). Filtro `processo-prova`,
  un clic su un processo, Esc: la riga resta selezionata ma il cursore (e il pannello di dettaglio) passa al primo processo
  della lista, e la lista torna in cima. `filterChanged` (`app/z-t/input.cpp`) mette sempre `A.sel = 0`. In [z]f Esc lascia
  il cursore sulla sua voce (`rebuildView(true)`); il DESIGN di [z]t §4 dice «selezione e cursore seguono il
  processo». *Proposta*: come [z]f (D-045), il cursore resta togliendo o accorciando il filtro e va al primo solo scrivendo.
- [ ] **[z]t: il cursore del mouse è indietro di un movimento** (prove a schermo del 31/12, piccolo). Un solo salto del
  mouse su un totale della barra laterale o sul suo bordo: l'elemento si accende e il tooltip compare, ma il cursore resta la
  freccia finché il mouse non si muove di nuovo; col mouse mosso a mano si vede di rado. `WM_SETCURSOR`
  (`app/z-t/input.cpp`) arriva prima di `WM_MOUSEMOVE` e legge l'hover di prima (`A.sideEdgeHover`, `UI.sidebar.hover`…);
  campo del filtro e versione chiedono già il punto di adesso (`GetCursorPos`). Proposta: lo stesso per gli altri.
- [ ] **[z]t: un totale fermo sull'ultimo valore se la sua lettura smette per sempre** (ricontrollo
  del prompt 095, il 12/12, dubbio, mai visto). `onProcs` (`app/z-t/procs.cpp`) copia I/O e Rete
  solo quando il giro li ha, così una scheda appena trovata non svuota Rete per un secondo. Se però
  dopo letture buone `GetIfTable2` fallisce a ogni giro, o nessun disco risponde più a
  `IOCTL_DISK_PERFORMANCE`, Rete o I/O restano per sempre sull'ultimo numero. Proposta: contare i
  giri di fila senza valore e, oltre `NET_RESCAN`, tornare a "non ancora".
- [ ] **[z]t: la domanda del nome di un handle può fermare il thread** (controllo del prompt 075, il
  12/12, probabile, mai visto). `handlePath` (`app/z-t/aperti.cpp`) chiama
  `GetFinalPathNameByHandleW` su una copia dell'handle di un altro processo: su un file aperto in
  modo sincrono con una lettura che non finisce (una cartella con `ReadDirectoryChangesW` sincrono)
  aspetta il lock dell'oggetto. Il thread dell'interfaccia non aspetta, ma il dettaglio non si
  aggiorna più (`detAsked` resta pieno) o la lista resta su "Cerco chi lo tiene aperto…". La
  strada: la domanda su un thread di servizio con un'attesa massima, che si abbandona se non torna
  (un meccanismo nuovo: un prompt suo).
- [ ] **[z]t: l'anello di "Cerco chi lo tiene aperto…" non dura un giro** (controllo del prompt 075,
  sicuro). DESIGN comune §5 vuole almeno un giro (`SPIN_PERIOD`); un file con il Restart Manager
  arriva in 40–70 ms e l'anello è un lampo. La strada: tenere i risultati fino a un giro dalla
  partenza (`core/update.cpp` lo fa con `checkAt`).
- [ ] **[z]t: la cache del dettaglio tiene l'elenco dei file aperti di 64 processi** (controllo del
  prompt 075, dubbio). Con i diritti e la sezione aperta, processi con migliaia di file (System, i
  browser) possono fare qualche MB di stringhe. La strada: i file solo nella voce del processo col
  cursore, o un tetto per voce; prima misurare.
- [ ] **Le due prove della casella del filtro rifanno le stesse parti** (controllo del prompt 184).
  `filtro-casella-prova.py` ([z]f, su `dev-zf` dal prompt 183) e `zt-filtro-casella-prova.py` hanno ciascuna la
  sua `Finestra` (messaggi, `lontano`, `vedi`, `resta`), `ritaglio`, `letti` e il giro di `--caso`. Una correzione
  a una non arriva all'altra. Proposta: portare queste parti in `finestra-prova.py`, uguale nelle due app, e far
  usare quelle ai due script.

- [ ] **Il margine dell'ombra di un avviso a comparsa trattiene i clic** (revisione della 1.0.0-beta.19; motore,
  `dev-core`). La finestra è più grande del pannello di 2 × 3 punti a destra e sotto, e un clic lì non arriva a ciò che
  c'è sotto. Non basta poco: `HTTRANSPARENT` vale solo tra finestre dello stesso thread e una regione taglierebbe
  l'ombra; servirebbe seguire il mouse e rendere la finestra trasparente ai clic (meccanismo nuovo). *Proposta*: si
  tiene.
