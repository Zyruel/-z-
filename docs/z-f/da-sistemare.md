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

- [ ] **[z]f: la sessione di prima può perdersi aprendo con `--profilo` o riavviando subito** (revisione dell'unione del
  motore, gennaio 2027; letto nel codice, c'era già). La finestra principale aperta con `--profilo` non legge `schede.txt` e
  poi lo sostituisce: dopo un crash le finestre di prima non tornano (da decidere: il profilo scelto vale di più?). Un riavvio
  per aggiornamento chiesto prima che la principale abbia letto le schede salva solo la cartella della riga di comando.
- [ ] **[z]f: con i diritti di un altro account, i percorsi di rete e le cartelle predefinite sono dell'amministratore**
  (unione del motore, gennaio 2027; letto nel codice, non provato). `netPlacesRead` (`lnk.cpp`) legge `Network
  Shortcuts` da `%APPDATA%` del processo, e i preferiti del primo avvio (`sideRun`) vengono da `SHGetKnownFolderPath`
  senza token: non sono file dei dati di [z]f e non si riscrive niente, ma la barra mostra cose di un altro. Lo stesso
  per i programmi scritti nel percorso: `runAppPaths` (`runcmd.cpp`) legge gli App Paths dell'HKEY_CURRENT_USER
  dell'amministratore.

- [ ] **[z]t: lo stesso per `impostazioni.txt`** (ramo `dev-zt`). `main.cpp`: `setLoadRun` con `settingsRead` e l'esito
  a `settingsLoaded`; il ramo del thread che non parte passa `false`.

- [ ] **[z]f: «Vai a», il Tab sulla riga di uno zip con la cartella rinominata non dà segno mentre si riverifica**
  (revisione del 222; dubbio, non provato su una rete). `gotoComplete` (`goto.cpp`): sulla riga di uno zip il Tab rifà
  la verifica e non fa altro. Su disco la riga cambia subito; con una verifica lenta (zip su un server) fino all'esito
  non si vede niente (DESIGN §7, *Avvisi*) e il Tab va ripetuto.

- [ ] **[z]t: la riga grigia di un processo finito resta in una vista filtrata** (218, visto da `zt-blocco-prova.py`; ramo
  `dev-zt`). Con un filtro attivo e dopo aver usato la tastiera, la riga è rimasta oltre 15 secondi. Causa non cercata:
  può essere l'ordine fermo mentre si usa la lista (`procs.cpp`). Lo script la salta.

- [ ] **[z]t: `--scala` non vale per la finestra principale** (218, revisione; ramo `dev-zt`). `app/z-t/main.cpp` mette
  `UI.scale` da `GetDpiForWindow` e non da `scaleInitial`, contro il DESIGN comune («Scala forzata»): le foto di [z]t a
  175% partirebbero alla scala dello schermo. Letto nel codice, non provato.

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

- [ ] **Il margine dell'ombra di un avviso a comparsa trattiene i clic** (revisione della 1.0.0-beta.19; motore,
  `dev-core`). La finestra è più grande del pannello di 2 × 3 punti a destra e sotto, e un clic lì non arriva a ciò che
  c'è sotto. Non basta poco: `HTTRANSPARENT` vale solo tra finestre dello stesso thread e una regione taglierebbe
  l'ombra; servirebbe seguire il mouse e rendere la finestra trasparente ai clic (meccanismo nuovo). *Proposta*: si
  tiene.
