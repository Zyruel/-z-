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

- [ ] **Motore: il suggerimento del filtro conta anche le righe finite** (controllo del prompt 238; motore, `dev-core`).
  `tableFilterBarDraw` (`core/table-rows.cpp`) scrive «Filtra N processi…» con `view.size()`. In [z]t, a ordine fermo,
  ci sono anche le righe grigie dei processi finiti: il conteggio in fondo dice 290 e il suggerimento 293, fino al
  riordino. Serve un numero dato dall'app, come fanno i conteggi in fondo.
- [ ] **Motore: due avvisi dell'aggiornamento dicono «dalle opzioni»** (prompt 238, punto D14; motore, `dev-core`).
  `core/update.cpp`, gli avvisi di `UP_READY`, `UP_ADMIN` e `UP_MANUAL`: [z]t non ha le opzioni, e chi legge non sa dove
  andare. Il posto deve dirlo l'app.
- [ ] **[z]t: un'app di Windows sospesa può restare «App con finestre»** (prompt 238, da verificare). Ridotta a icona,
  la sua finestra può stare fuori dalla cornice, come finestra di primo livello: `winOwner` (`app/z-t/procs.cpp`) la
  conta come sua. Non visto: la prova usa una cornice finta. Per DESIGN di [z]t §4 una sospesa conta lo stesso.
- [ ] **Motore: con i diritti di un altro account, impostazioni e tema sono dell'amministratore** (prompt 240; motore,
  `dev-core`). `zfDataPath` e la lettura del tema (`core/settings.cpp`) usano l'account del processo: [z]t riaperto con
  la password di un altro account ha le colonne e il tema dell'altro, e salva lì. Le app di avvio sono già di chi usa il PC.
- [ ] **Motore: il percorso lungo è scritto due volte** (prompt 239). `longPath` (`app/z-f/listing.cpp`) e `pathLong`
  (`app/z-t/nomi.cpp`) mettono tutti e due `\\?\` davanti: vanno in `core/`, sul ramo `dev-core`, e le due app lo usano.

- [ ] **[z]t e [z]f con i diritti: la pagina delle novità si apre nel browser predefinito, con i diritti** (prompt 233,
  dedotto da «Apri percorso», dove la shell avviava il verbo di HKCU; non provato). `updOpenRelease` →
  `shellOpenNow` (`core/update.cpp`) usa l'associazione scritta nel registro dell'utente, che un programma senza diritti
  può riscrivere. Con i diritti: farlo aprire alla shell del desktop, che gira senza, con `shellDesktopOpen`
  (`app/z-t/azioni.cpp`, provata), da portare nel motore. In `dev-core`.
  In [z]t il programma eredita anche il privilegio di debug. Zyruel ha scelto di correggerla dopo la 0.1.0-beta.1.

- [ ] **DESIGN comune §7, Interruttore: manca il colore di quello che [z]t non cambia** (01/01/2027). L'elenco dei colori
  che l'app cambia dice solo selezionata e sparita; per le app in pacchetto [z]t lo attenua (acceso `C_DIM`, spento
  `C_FAINT`, DESIGN [z]t §7). Una riga in `docs/core/DESIGN.md`, in `dev-core`.

- [ ] **[z]f: all'unione del motore del prompt 235, leggere `impostazioni.txt` con `settingsRead`** (ramo `dev-zf`).
  `sidebar.cpp` legge con `readDataLines` e `settingsLoaded(lines)` prende le righe per lette: un file bloccato
  all'avvio si riscrive con i predefiniti. Passare l'esito a `settingsLoaded(lines, read)`. Nello stesso giro: il
  commento di `griglia_dimensione` in `settings.cpp` («non si riscrive»: ora la riga resta nel file), la riga in
  NOVITA.md e, in ARCHITETTURA, che [z]f la legge così.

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
- [ ] **Una larghezza trascinata riapre di 1 px più larga** (prompt 230, letto nel codice; motore, `dev-core`). `tableEdgeSet`
  tiene `(w + 0,5) / scala` e `impostazioni.txt` la scrive con `lroundf` (colonne, barra laterale, pannello di [z]t,
  anteprima di [z]f): 380 px diventano 381 alla riapertura. A scala 100%; agli altri zoom lo stesso per arrotondamento.
- [ ] **DESIGN comune §7: «prendono il posto delle barre di oggi» è storia** (controllo del prompt 095; motore,
  `dev-core`).
- [ ] **[z]t: riaperto durante lo scambio dell'exe non compare** (controllo del prompt 108; dedotto dal
  codice, non provato, caso stretto). Finestra chiusa col consenso di amministratore ancora in attesa:
  il processo resta nascosto col suo mutex (`WM_CLOSE`, `UI.closePending`), un secondo [z]t la trova in
  `otherInstance` (`app/z-t/main.cpp`), la porta davanti senza mostrarla ed esce. **Scelta di Zyruel**
  (prompt 231: serve un meccanismo nuovo tra le due istanze): **A** (*Proposta*) lasciare com'è, il caso
  chiede di chiudere [z]t mentre il consenso è aperto e di riaprirlo prima di rispondere; **B** il secondo [z]t
  manda al primo un messaggio registrato "rimostrati": il primo si rimostra e non esce a scambio finito. Dal
  prompt 237 il meccanismo c'è, per la chiusura durante un'azione sui servizi (`kClosingProp`, `closeWaitUndo`,
  `app/z-t/servizi-azioni.cpp`): per B basta mettere la proprietà anche durante lo scambio.
- [ ] **[z]t: uscire da Windows a metà di un Riavvia può lasciare il servizio fermo** (`/code-review` del prompt 237,
  dedotto dal codice). Nessuno gestisce `WM_QUERYENDSESSION`: chiudendo la sessione fra l'arresto e l'avvio il processo
  muore e il servizio resta fermo fino a che qualcuno lo avvia (allo spegnimento non conta: i servizi ripartono col PC).
  **Scelta di Zyruel:** **A** (*Proposta*) lasciare com'è, il caso è stretto; **B** chiedere a Windows di aspettare
  (`ShutdownBlockReasonCreate`), cioè la sua schermata «un'app impedisce di uscire».
- [ ] **[z]t: il secondo clic ricordato sull'interruttore si perde se si chiude subito** (`/code-review` del prompt 229,
  dedotto dal codice). La richiesta si scrive quando torna la prima (`onRunDone`, `app/z-t/run.cpp`): chiusa la finestra
  prima, la voce resta allo stato del primo clic. La scrittura dura meno di 1 ms: serve un registro fermo. Non corretto
  (prompt 231): vuole un meccanismo nuovo alla chiusura, cioè nascondere la finestra e aspettare la scrittura (come fa
  lo scambio dell'exe) o scrivere dal thread dell'interfaccia; un secondo thread non basta, muore col processo.
- [ ] **[z]t resta appeso all'uscita se un altro programma chiude un handle su cui [z]t è fermo** (controllo del
  prompt 232, riprodotto con uno script, non nell'uso). Un programma legge una cartella in modo sincrono e da un
  altro thread ne chiude l'handle senza uscire: la copia di `nomi.cpp` resta l'ultima, e chiuderla (anche alla
  fine del processo) aspetta il lock dell'oggetto. La finestra si chiude, il processo `z-t.exe` resta finché quella
  lettura finisce. Chiudere un handle mentre si legge è un errore dell'altro programma, e senza copia il nome non si
  chiede: *Proposta* lasciare così.
- [ ] **Due casi di `zt-blocco-prova.py` caduti una volta nel giro intero, causa non dimostrata** (prompt 230 e
  231): «chiusura gentile di una finestra che non si chiude: nessuna «Chiusura…»» e «figlio in vista: sparito il
  padre il cursore va sul figlio che chiede». Passano da soli e nel giro intero del 231 (65 su 65). Ipotesi, non
  provata: il PC era in uso in quel giro (il terzo caso caduto lo diceva), e il mouse vero sopra la finestra di prova
  toglie la conferma, come in DESIGN. Se ricapitano, il primo ora stampa che cosa ha visto.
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
