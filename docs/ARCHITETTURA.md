# [z]f — come è fatto

Questo file è per chi legge o modifica il codice: come funziona ogni parte, perché è fatta così e
quanto costa. Cosa sa fare [z]f e le scorciatoie sono nel [README](../README.md); aspetto e
comportamento visibile in [`DESIGN.md`](DESIGN.md); la storia, versione per versione, in
[`NOVITA.md`](../NOVITA.md) e nei commit.

Ogni area ha tre parti: **come funziona** (funzioni, thread, file), **perché così** (le prove
fatte e le alternative scartate) e **Misurato:** (i numeri di oggi). Quando si cambia il codice si
aggiorna la sua area: una misura nuova sostituisce la vecchia, non le si aggiunge accanto.

## Nome tecnico

**[z]f** è il nome dell'applicazione. Dove le parentesi quadre darebbero problemi (file,
cartelle, registro, nomi interni di Windows) il nome tecnico è **z-f**: `z-f.exe`,
`%APPDATA%\z-f`, `z-f-log.txt`; nel codice C++ gli identificatori sono `ZF_...`.

La build di prova (`build.bat dev`, `ZF_DEV`) usa il nome **z-f-dev** (`ZF_ID` in `base.h`) per
tutto ciò con cui le finestre si riconoscono: classe della finestra, mutex dell'istanza, messaggi
tra finestre, `%APPDATA%\z-f-dev` e `%TEMP%\z-f-dev`. Le finestre di prova sono così un [z]f a
parte: non ricevono le cartelle aperte da fuori, non cambiano le opzioni delle finestre vere né
ne riscrivono i file. Restano in comune:
- il registro dei rallentamenti (`build\z-f-log.txt` accanto all'exe);
- la memoria condivisa dei dialoghi Apri e Salva (`Local\z-f-ultima-finestra`): con due nomi,
  con tutte e due le build aperte, ognuna si crederebbe l'ultima usata e farebbero saltare lo
  stesso dialogo insieme (sezione "Dialoghi Apri e Salva");
- "[z]f al posto di Explorer", che Windows ha uno solo: la build di prova legge lo stato ma non
  scrive nel registro, né dalle opzioni né con `--predefinito` (`kDefaultLocked`,
  `integration.cpp`), perché registrerebbe `z-f-dev.exe` al posto di `z-f.exe`, o spegnendolo
  toglierebbe l'integrazione vera.

Fino alla 0.15 si chiamava zx: le copie `build\zx-0.N.exe` sono di allora. Al primo avvio
`migrateLegacyData` (`settings.cpp`) sposta `%APPDATA%\zx` in `%APPDATA%\z-f`; quando si attiva o
disattiva "[z]f al posto di Explorer", `cleanupLegacyZx` (`integration.cpp`) toglie
l'integrazione del vecchio zx rimettendo i valori originali.

## Regole comuni del codice

Valgono per ogni area qui sotto, che quindi non le ripete. Le regole del codice sono in
CLAUDE.md (Principi, Convenzioni del codice); qui i dettagli che servono a seguirle.

- **Il thread dell'interfaccia non tocca mai il disco e non aspetta niente** (disco, shell, rete,
  vsync). Il lavoro lento va su un thread, che consegna il risultato alla finestra con
  `PostMessage` e un contatore di generazione: un risultato superato (l'utente è andato altrove)
  si scarta. Vale anche per le cose piccole che toccano il disco o un altro processo: creare una
  cartella, avviare un processo, aprire o chiudere un handle su una cartella (il watcher),
  scrivere il log. Un lock preso dal thread UI non si tiene mai durante una scrittura su disco.
- **Attese sul thread UI, le sole eccezioni** (volute e misurate):
  - `dwmFlush` nel passaggio WARP → GPU, una volta;
  - l'attesa della GPU con F12 aperto, per misurarla;
  - la scrittura dei file in coda (`saveFlush`) quando la finestra non c'è più: alla fine del
    processo, in `WM_ENDSESSION` e nel `WM_DESTROY` della principale, prima di liberare il mutex
    dell'istanza unica (0,2–0,8 ms, "chiusura: file salvati" nel registro). Nel caso peggiore,
    un file che un'altra finestra sta leggendo proprio allora, la rinomina si riprova fino a
    (`SAVE_TRIES` − 1) × `SAVE_RETRY` = 80 ms per file; `profili.txt` può aspettare anche il
    mutex delle altre finestre (`PROFILE_LOCK_WAIT`, 1 s) e la sua rilettura (altri 80 ms). Un
    tentativo solo perderebbe l'ultima modifica, e lì nessuno aspetta la finestra.
- **Tempi e soglie in `theme.h`**, come gli altri valori: le soglie del registro (`LOG_*`) e i
  tempi del lavoro in background (`WATCH_BATCH`, `SIDE_RELOAD`, `ZIP_TEMP_KEEP`, dimensione delle
  cartelle `DS_*`, salto dei dialoghi `FD_*`, appunti aperti da un altro programma `CLIP_*`).
- **Unità lente e file solo online**, decisi in un posto solo (`app.cpp`, solo dal thread UI):
  `slowPath` dice se un percorso è su un'unità di rete o ottica (niente letture in background,
  sempre dopo le locali: barra laterale, "Vai a", miniature, dimensione delle cartelle);
  `onlineOnly` dice se un file è un segnaposto di OneDrive e simili, che non si legge per non
  scaricarlo.
- **Niente lavoro a vuoto:** un frame si disegna solo se `A.dirty` o se un'animazione ha impostato
  `A.animActive`; a riposo [z]f non usa CPU.
- **DLL al primo uso:** shell32, ole32, WIC, mpr, winhttp e bcrypt non si pagano all'avvio, o si
  pagano su un altro thread (dettagli in "Compilare: MSVC e zig").
- **Ogni funzione si misura:** i tempi vanno nel pannello F12, i casi lenti nel registro (vedi
  "Misure e diagnostica").

## Struttura del codice

Si compila un solo file, `src/z-f.cpp`, che include i moduli nell'ordine in cui dipendono l'uno
dall'altro (*unity build*): compilazione veloce, ottimizzazione su tutto il programma, nessun
costo di collegamento. Ogni modulo comincia con una riga che dice cosa fa; le dichiarazioni
condivise sono in `app.h`.

| Modulo | Cosa contiene |
|---|---|
| `base.h` | include di sistema, misura del tempo, registro dei rallentamenti |
| `theme.h` | colori, misure e tempi dell'interfaccia con un nome per ognuno (regole d'uso in `DESIGN.md`) |
| `gfx.cpp` | D3D11: device, swapchain flip-model, shader, batch di quad (rettangoli, glifi, icone in un unico vertex buffer), ritaglio (`clipBegin`) |
| `text.cpp` | glifi rasterizzati con GDI al primo uso in un atlante RGBA (ClearType), disegno del testo, casella di testo, testo negli appunti |
| `listing.cpp` | lettura delle cartelle su thread di lavoro, chiavi di ordinamento naturale |
| `zip.cpp` | archivi zip in sola lettura: directory centrale (zip64), albero delle cartelle in memoria, inflate e CRC nostri, estrazione su un thread |
| `lnk.cpp` | lettore dei collegamenti di Windows (.lnk), senza la shell; percorsi di rete di Windows |
| `app.h` / `app.cpp` | stato; layout, selezione, filtro, navigazione, ricariche |
| `columns.cpp` | colonne della lista: ordine, titoli, testo delle celle, quali si vedono, estensioni nascoste; valori di una colonna per il filtro e i gruppi (`groupsBuild`) |
| `dirsize.cpp` | dimensione totale delle cartelle su un thread (urgenti per il tooltip, coda di sfondo per la colonna), cache |
| `links.cpp` | colonna Destinazione dei collegamenti: destinazioni lette su un thread, cache, clic ("Apri percorso file") |
| `watch.cpp` | aggiornamento in tempo reale (`ReadDirectoryChangesW`), compresi spostamento ed eliminazione della cartella aperta; la cartella dell'anteprima (`previewWatch`) |
| `icons.cpp` | icone della shell su un thread dedicato, atlante BGRA |
| `render.cpp` | disegno di un frame, voci di una lista (`drawListItems`, anche per l'anteprima), pannelli sovrapposti (`drawPanel`) e pannello F12 |
| `shell.cpp` | menu completo della shell e comandi della shell (su un thread loro), appunti, rinomina nella riga |
| `fileops.cpp` | operazioni sui file su un thread (`IFileOperation` con l'esito di ogni elemento, rinomina, nuova cartella), cronologia per annullare e ripetere |
| `tabs.cpp` | schede: scambio dello stato, barra delle schede, riapertura all'avvio |
| `sidebar.cpp` | barra laterale: preferiti (file in `%APPDATA%\z-f`), unità e percorsi di rete, letti su thread separati |
| `integration.cpp` | [z]f al posto di Explorer: chiavi in HKCU, salvataggio e ripristino dei valori precedenti |
| `update.cpp` | aggiornamento automatico dalle Release di GitHub (WinHTTP, JSON, versioni, impronta e firma con CNG), scambio dell'exe, riavvio di tutte le finestre, icona di stato |
| `filedlg.cpp` | dialoghi Apri e Salva degli altri programmi nella cartella di [z]f (`SetWinEventHook`, campo del nome da un thread) |
| `settings.cpp` | impostazioni e salvataggio atomico in background dei file in `%APPDATA%\z-f` |
| `chrome.cpp` | cornice della finestra: barra del titolo con le schede, pulsanti (anche quelli della riga del percorso), area non client e menu di sistema (`chromeSysMenu`: `DefWindowProc` non lo apre, perché la barra del titolo per lui è area client), icona della finestra |
| `crumbs.cpp` | percorso a segmenti cliccabili, menu delle sottocartelle |
| `tooltip.cpp` | tooltip: contenuto, informazioni lette su un thread (anche per l'anteprima), disegno |
| `preview.cpp` | pannello di anteprima: immagini (WIC), testo (con la selezione e la copia), testo formattato (JSON, XML, Markdown letto, anche lui con la selezione), cartelle come seconda lista (`ListPane`), informazioni; lettura e decodifica su un thread |
| `thumbs.cpp` | vista a icone: miniature (cache di Windows, WIC, shell, icone) su thread, atlante sulla GPU, per la lista e l'anteprima (`ThClient`); zoom e vista per cartella (`viste.txt`) |
| `options.cpp` | pannello delle opzioni, tabella delle scorciatoie (anche per i menu), versione |
| `goto.cpp` | "Vai a": cartelle recenti (`recenti.txt`), ricerca fuzzy, sottocartelle lette su un thread, pannello |
| `drag.cpp` | trascinamento dei file: sorgente (oggetto dati della shell), destinazione (IDropTarget), rilascio alla shell su un thread |
| `zipout.cpp` | dallo zip verso fuori: aprire, copiare e trascinare con i file estratti su un thread in `%TEMP%\z-f` |
| `listmouse.cpp` | lista col mouse: selezione col rettangolo, colonne ridimensionabili (trascinamento, adattamento al contenuto), bordi dei pannelli |
| `menu.cpp` | menu contestuale nostro (lista, voci della barra laterale, schede, rilascio col tasto destro, vista) |
| `profiles.cpp` | profili: schede e anteprima di una finestra salvate con un nome (`profili.txt`), apertura al posto delle schede o in una finestra nuova, tendina nella barra del titolo |
| `hybrid.cpp` | WARP all'avvio, poi passaggio alla GPU |
| `input.cpp` | tastiera, mouse, messaggi della finestra |
| `main.cpp` | avvio, istanza unica e ciclo dei messaggi |
| `z-f.rc` / `z-f.ico` / `risorse.h` | risorse dell'exe: l'icona, disegnata da `strumenti\icona.py`; gli ID, in comune con `base.h` |

## Misure e diagnostica

**Come funziona.**

- **Registro dei rallentamenti:** `z-f-log.txt` accanto all'eseguibile, con l'ora di ogni evento:
  - messaggi oltre `LOG_MSG` (25 ms), tranne quelli che entrano in un ciclo modale, il cui tempo
    è dell'utente: spostamento e ridimensionamento (l'elenco in `wndProc`), trascinamento e menu
    di Windows (`WM_ENTERMENULOOP`), contati da `g_shellCalls`;
  - frame con preparazione oltre `LOG_FRAME` (16 ms) e Present oltre 16 ms;
  - attese del vsync oltre `LOG_VSYNC` (34 ms);
  - oggetti e comandi della shell sul thread UI oltre 25 ms (`hitchLog`), che il conteggio dei
    messaggi non vede;
  - i casi con una soglia loro: menu e comandi della shell sul loro thread (`LOG_MENU`), ricerca
    di "Vai a" (`LOG_GOTO`), lettura ed estrazione degli zip (`LOG_ZIP`, 100 ms: "zip: elenco
    lento", "zip: estrazione" col codice in MB).

  Le soglie sono tutte in `theme.h` (`LOG_*`). Le righe vanno in una coda e le scrive un thread:
  il registro stesso non tocca il disco dal thread dell'interfaccia. Il primo Present su una
  swapchain nuova della GPU (15–30 ms per il driver) si chiama "primo Present GPU" ed è normale.
- **Pannello F12:** l'adattatore usato, i tempi di ogni fase dell'avvio e di ogni funzione (quali,
  lo dice ogni area qui sotto), il messaggio più lento e l'attesa del vsync più lunga. In fondo
  alla sezione della cartella il peso del processo: memoria privata e working set
  (`K32GetProcessMemoryInfo`, in kernel32: niente psapi.dll) e gli oggetti GDI e USER con il loro
  picco (`GetGuiResources`), il riferimento per misurare una funzione nuova. Windows limita gli
  oggetti GDI di un processo (10.000 di solito): uno che cresce a ogni uso è una perdita.
  Misurato (29/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%, finestra 984×672 sulla cartella del
  progetto, con l'anteprima aperta): all'avvio privata 83 MB, working set 71 MB, GDI 63, USER 33;
  dopo l'anteprima su una ventina di voci GDI 65, USER 32; dodici aperture delle opzioni non
  cambiano niente. Il menu completo di Windows (estensioni della shell) porta GDI a 315 e USER a
  133-135 nei primi giri, poi restano lì per altri cinque: è un livello, non una crescita a ogni
  apertura (`prove/memoria.ps1`, nello stesso momento: privata 85 MB, 1437 handle, 47 thread).
- **Barra dei tempi** (opzione `barra_tempi`, spenta di solito): lettura, ordinamento, filtro,
  costruzione del frame e avvio, dalla creazione del processo al primo frame.
- **Crash:** `crashFilter` (`main.cpp`) scrive codice e indirizzo dell'errore, relativo al modulo,
  in `z-f-crash.txt` accanto all'eseguibile.
- **Diagnostica del rendering:** `--gpu=hw` (solo GPU, attende il driver), `--gpu=warp` (solo
  rendering software).
- **Prove ripetibili** in `prove\` (avvio, tema all'avvio, istanza unica, dialoghi, appunti, zip,
  collegamenti, file solo online…), citate nelle aree che le usano; come si usano lo dice la skill `/prova`.

## Avvio, finestra e rendering

**Come funziona.**

- **Istanza unica** (`main.cpp`): se [z]f è già aperto, `z-f.exe <cartella>` consegna il percorso
  alla finestra esistente con `WM_COPYDATA` ed esce subito, prima di creare finestre o D3D. La
  finestra apre una scheda e va in primo piano; se la cartella è già aperta in una scheda (anche
  ancora in caricamento) passa a quella. Accetta anche un file (apre la cartella e lo seleziona) e
  la forma di Explorer `/select,<percorso>`. Con un'opzione `--` (`--new-window`, `--gpu=...`) si
  apre comunque una finestra separata, che non riceve le cartelle aperte da fuori. Prova:
  `prove\istanza.bat`.
- **Finestre separate** (opzione `finestre_separate`): la principale risponde a `WM_COPYDATA` con
  2 invece di 1 e chi ha avviato [z]f prosegue come una "Nuova finestra" (non principale), dopo
  aver chiuso il suo handle del mutex: altrimenti, chiusa la principale, il mutex resterebbe in
  vita e l'avvio successivo cercherebbe per 3 secondi una principale che non c'è. Per lo stesso
  motivo la principale chiude il mutex in `WM_DESTROY`, insieme alla proprietà `z-f.istanza`, e
  non a fine processo: uscire può durare secondi (vedi "Barra laterale", le voci lente). Prima di
  chiuderlo scrive i file in coda (`saveFlush`, con dentro `schede.txt`): la principale nuova può
  partire subito, e senza questo leggerebbe i file di prima. La finestra non c'è più e nessuno
  aspetta (eccezione in "Regole comuni del codice"). Misurato: 0,2–0,8 ms ("chiusura: file salvati" nel
  registro, a ogni chiusura della principale); con "Schede riaperte all'avvio" la principale chiusa e
  riaperta subito (39 ms dopo) ritrova le sue tre schede. L'attesa di una
  principale non ancora creata è a tempo (`FWD_WAIT`, `FWD_POLL`): a giri di `Sleep(10)` durava
  4,7 s invece di 3, perché ogni `Sleep` dura un passo del timer di Windows (15,6 ms).
  Misurato: principale chiusa e cartella aperta subito dopo, la finestra nuova compare 20–23 ms
  dopo l'avvio del processo (prima 4,7 s). L'opzione la
  conosce solo la principale, che ha già letto le impostazioni: il processo nuovo non tocca il
  disco prima della finestra. L'interruttore può stare in un'altra finestra, che lo comunica a
  tutte con il messaggio registrato `z-f.finestre-separate`.
- **Finestra Win32** con swapchain D3D11 in modalità flip e latenza di un frame
  (`SetMaximumFrameLatency(1)` e l'oggetto d'attesa della swapchain). La finestra compare subito
  con lo sfondo del tema.
- **Attivazione dopo il primo frame** (`main.cpp`, dopo la 0.25, deciso con Zyruel): la finestra
  si mostra con `SW_SHOWNOACTIVATE`, poi si crea D3D e si disegna il primo frame, e solo dopo
  `SetForegroundWindow`. Se chi avvia [z]f chiede la finestra ridotta a icona o ingrandita
  (`STARTUPINFO`), si mostra come prima. In F12 "attivazione (dopo il primo frame)";
  `--prova-avvio` scrive nel registro "prova avvio: contenuto" e "prova avvio: primo fuoco" (con 1
  se la finestra è in primo piano) e chiude la finestra.
- **Rendering ibrido** (predefinito, `hybrid.cpp`): il primo frame lo disegna WARP, il renderer
  software di Direct3D. Quando WARP è pronto, un thread inizializza la GPU; poi il programma passa
  alla GPU senza sfarfallio: disegna su una seconda finestra figlia posta sotto la prima, aspetta
  che il compositore mostri quel frame, poi rimuove la vecchia. Gli atlanti di glifi e icone si
  copiano dal device WARP, che vive nella RAM, a quello della GPU invece di ricostruirli. Se in
  quel momento si sta usando o trascinando la finestra, il passaggio aspetta un momento tranquillo
  (al massimo 2 s).
- **GPU persa** (driver aggiornato o reimpostato): non si disegna finché un thread non crea un
  device nuovo (GPU, altrimenti WARP); poi glifi e icone si rifanno al primo uso, anteprima e
  miniature tornano dalle copie in RAM. Nel registro: "GPU persa", "GPU ripristinata".
- **Ciclo principale:** aspetta il vsync insieme ai messaggi (`MsgWaitForMultipleObjectsEx`),
  quindi un input sveglia subito il ciclo invece di restare in coda dietro a un frame. Senza vsync
  per 100 ms (finestra coperta) si disegna comunque.
- **Testo:** tutto disegnato dalla GPU, con un atlante di glifi rasterizzati da GDI al primo uso.
  Se Windows usa ClearType i glifi hanno tre coperture per pixel, una per subpixel, fuse con lo
  sfondo dallo shader con il dual-source blending (come il testo delle app di Windows);
  altrimenti scala di grigi con lo stesso percorso.
- **Icone e testo in un solo shader:** le icone stanno in un atlante BGRA letto dallo stesso
  shader del testo; le UV con x ≥ 1 indicano l'atlante delle icone.
- **Un buffer di vertici per tutto il frame** (`gfx.cpp`): `quad` e `rrect` scrivono in coda in un
  buffer dinamico di `MAXQ` quadrati (16 384, 2,4 MB). A inizio frame `mapVB` lo mappa con
  `D3D11_MAP_WRITE_DISCARD`; quando la coda si svuota a metà frame (`flushQuads`: un ritaglio,
  l'atlante dei glifi che cambia) si continua nello stesso buffer dopo i quadrati già mandati, con
  `D3D11_MAP_WRITE_NO_OVERWRITE` e `DrawIndexed` dal vertice `base * 4`; di nuovo `DISCARD` solo
  col buffer pieno. Con `DISCARD` a ogni svuotamento il driver dava ogni volta un buffer nuovo, con
  la GPU ancora al lavoro sul vecchio, e ne teneva più d'uno. Misurato (29/11, RTX 5070 Ti,
  finestre nuove di z-f-dev con la misura di partenza, `prove\memoria.ps1`): memoria GPU
  condivisa con un Markdown letto da 16,4 a 8,0 MB, con l'anteprima di una cartella da 16,4 a
  7,9, col testo semplice 7,9 prima e dopo; memoria privata da 85,4 a 76,6 MB e da 83,9 a 75,5.
  Il frame non costa di più: Markdown da 252 KB fatto scorrere a finestra ingrandita con F12
  aperto, preparazione 0,36 ms (peggiore 0,42) prima e 0,33 (0,43) dopo, lavoro della GPU 0,06 e
  0,04 ms. Con WARP il disegno è lo stesso.
- **Tema** (`theme.h`, `settings.cpp`): i colori sono una tabella sola, `ZF_COLORS`, con il
  valore scuro e quello chiaro di ogni colore sulla stessa riga; i nomi `C_*` sono variabili che
  `themeColors` riempie con la colonna del tema in uso. `themeApply` sceglie: `tema=scuro` o
  `chiaro`, oppure `sistema` (predefinito), che legge `AppsUseLightTheme` in HKCU. Si applica
  prima di creare la finestra (il fondo che GDI disegna prima di D3D è già giusto), all'arrivo di
  `impostazioni.txt`, dalle opzioni e a `WM_SETTINGCHANGE` "ImmersiveColorSet" (Windows cambia
  modalità). Cambia anche la cornice (`DWMWA_USE_IMMERSIVE_DARK_MODE`), il fondo delle classi di
  finestra e, alla prossima apertura, il menu completo della shell (`SetPreferredAppMode` di
  uxtheme, ForceDark o ForceLight, in `enableDarkMenus`). Niente si ridisegna in anticipo: gli
  atlanti di glifi e icone hanno solo coperture e immagini, e il colore lo dà il quad, quindi
  il frame dopo il cambio è già tutto nel tema nuovo. In F12 "tema prima della finestra" e "tema:
  ultima applicazione" (anche quando il tema resta: con "Come Windows" è la lettura del registro).
  Misurato (30/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%, finestra ingrandita 2560×1392, Windows
  in scuro): prima della finestra 0,048 ms (registro, tema uguale); dalle opzioni Scuro → Chiaro
  0,086–0,095 ms, Chiaro → Come Windows (registro e cambio) 0,102–0,114 ms, Come Windows → Scuro
  (uguale, senza registro) 0,000 ms; frame dopo il cambio 0,21 ms (peggiore 0,50).
  `WM_SETTINGCHANGE` "ImmersiveColorSet" mandato alla sola finestra di prova
  (`SendMessageTimeoutW`, Windows non cambiato): 0,058–0,129 ms, tutta lettura del registro. Un
  cambio vero da Windows è quella lettura più il cambio, come Chiaro → Come Windows (deduzione: non
  provato cambiando Windows). `RegGetValueW` sul thread UI quindi non aspetta (al massimo 0,13 ms;
  HKCU è in memoria). Un tema scelto a mano diverso da quello di Windows arriva con
  `impostazioni.txt` dopo `ShowWindow`, nell'attesa prima del primo frame: per 20–30 ms
  (finestra visibile a 12–15 ms, primo frame a 35–47 ms) fondo GDI e cornice sono dell'altro tema.
  A schermo non si vede (`prove\tema-avvio.cpp`, 30/11, `tema=chiaro` e Windows in scuro: i
  colori letti dallo schermo ogni 6 ms passano da ciò che c'è dietro al chiaro senza mai
  scurirsi), perché in quei millisecondi l'animazione d'apertura di Windows tiene la finestra
  quasi trasparente. Con gli effetti di animazione di Windows spenti non è provato
  (`prove\da-verificare.md`); la correzione possibile è in `idee.md`.
- **Animazioni:** un solo meccanismo, l'avvicinamento esponenziale con una costante di tempo nota
  (`approach`, `ui::TAU_*`), più le durate fisse `ui::DUR_*`; si ridisegna solo finché qualcosa si
  muove. Quali animazioni ci sono e come si spengono: [`DESIGN.md`](DESIGN.md) §5. Un hover che
  sfuma è una `HoverFade` (`hoverFadeUpdate` una volta per frame, `hoverAlpha` per voce), una per
  elenco o gruppo di glifi: la voce attiva dei pannelli (`PopupMenu::fade`, `GT.fade`, passata a
  `drawPanelItem`, da capo a ogni apertura), i glifi della tendina dei profili
  (`PM.glyphFade`), quelli della barra laterale (`A.sideGlyphFade`). Se le voci si rifanno a
  pannello aperto (ricerca di "Vai a", profili riletti) `hoverFadeMoved` porta la voce attiva al
  suo indice nuovo. Misurato (2/12, z-f-dev a 100%, dopo menu, "Vai a", profili e cestino):
  preparazione del frame 0,20 ms, peggiore 0,34; la voce del menu entra in ~60 ms ed esce in
  ~200 ms (pixel letti dallo schermo); a riposo 16 ms di CPU in 3 s.
- **Hover col mouse fermo** (`hoverFollowList`, `input.cpp`): a ogni frame, dopo scorrimento e
  layout, voce, intestazione di gruppo, voce dell'anteprima e destinazione di un collegamento sotto
  il mouse si rileggono dalla sua posizione (`GetCursorPos`), con lo stesso codice di
  `WM_MOUSEMOVE` (`listHoverAt`); così anche bordo, colonna e imbuto del filtro nell'intestazione
  delle colonne (`colHeadHoverAt`), che dopo Esc da un menu o con Ctrl+B e Alt+P resterebbero su
  una colonna non più sotto il mouse; così la barra laterale (`sideHoverAt`: la voce, il cestino di
  un preferito, il glifo di una voce non raggiungibile) e il testo dell'anteprima (il quadratino di
  un nodo, `previewNodeHover`; la tabella del Markdown con la sua barra, `previewTableHover`). Se
  cambiano, il tooltip in arrivo si chiude, perché era della voce
  di prima. Un tooltip di gruppo aperto si confronta col gruppo che ora sta a quell'indice
  (`tipGroupFollow`, per valore e non per `Listing`, che una ricarica può rifare allo stesso
  indirizzo): un altro gruppo lo chiude, lo stesso con altre voci ne rifà il testo. Non con un tasto del mouse premuto, durante un trascinamento o con un menu o un
  pannello aperti, dove neanche `WM_MOUSEMOVE` lo aggiorna. Misurato (novembre 2026, Ryzen 9 7900):
  0,5 µs a frame per posizione, tasti e cattura; il resto è il calcolo di un `WM_MOUSEMOVE`.
- **Icona della finestra:** la classe della finestra registra l'icona generica di Windows;
  `appIconSet` (`chrome.cpp`) carica la nostra dopo il primo frame, come `dropRegister`, con
  `LoadImageW` alla misura grande e piccola del DPI della finestra, e la dà con `WM_SETICON`; di
  nuovo a ogni `WM_DPICHANGED`, liberando le vecchie. In F12 "icona della finestra"; oltre
  `LOG_MSG`, "icona della finestra lenta" nel registro.
- **Il file dell'icona** (`src\z-f.ico`, aspetto in `DESIGN.md`): risorsa dell'exe (`src\z-f.rc`,
  con l'ID `ZF_ICON` in `src\risorse.h`, incluso sia dal .rc sia da `base.h`), compilata da `rc`
  in `build.bat` e da zig stesso in `build_zig.bat`. La scrive `strumenti\icona.py`, uno script
  Pillow usato una volta come `strumenti\firma.cpp`, che legge i due colori da `theme.h` (i valori scuri): 16 e 20
  px disegnate a pixel, le altre dalla stessa geometria agganciata ai pixel, disegnata a 4× e
  ridotta con una media esatta (BOX: niente aloni scuri). Ci sono le misure di ogni DPI comune fino
  a 225% (28 e 56 per 175%, 36 e 72 per 225%), tutte in PNG. Misurato (novembre 2026): il .ico
  pesa 8,7 KB, contro 45,7 KB per le sole misure fino a 64 in BMP a 32 bit, e l'exe 37 KB in meno.
  La prima decodifica PNG del processo porta "icona della finestra" da 1,2 a 2,8 ms (mediane di
  10 avvii alternati, `prove\avvio.bat`), dopo il primo frame: il contenuto resta a 52–53 ms. Poi
  ogni misura costa 0,06–0,11 ms, come in BMP (`prove\icona-misure.cpp`). WindowsCodecs.dll non
  si aggiunge, perché la carica comunque la shell. Le misure che mancavano Windows le ricavava
  riducendone un'altra, con bordi sfumati e un alone scuro (le immagini di `prove\icona-misure.cpp`).

**Perché così.**

- WARP non deve caricare nessun driver, quindi il primo frame non aspetta la GPU, che su un PC di
  prova costa circa 140 ms. Su schermi grandi però WARP da solo sarebbe troppo lento (circa 15 ms
  a frame a 2560×1369, contro 0,2 ms della GPU): per questo poi si passa alla GPU.
- Il thread della GPU parte solo *dopo* che WARP è pronto: caricare le DLL del driver tiene
  occupato il loader lock di Windows, e farlo in parallelo bloccava WARP (misurato: da 25 a
  98 ms).
- L'icona nostra si carica dopo il primo frame: le due `LoadImageW` costano 1,3–2,7 ms e prima di
  `CreateWindowEx` ritardavano tutto l'avvio (1,6–2,8 ms, contro 0,0 dell'icona generica).
- Con la finestra coperta l'attesa del vsync può arrivare a 100 ms: per questo il ciclo aspetta
  vsync e messaggi insieme.
- L'attivazione va dopo il primo frame perché il primo fuoco di una finestra costa a Windows
  14–17 ms (il secondo 0,5 ms): avvia il Text Input Framework del thread (`textinputframework.dll`,
  `CoreMessaging.dll`, `CoreUIComponents.dll`, `wintypes.dll`, `Oleacc.dll`, `OLEAUT32.dll`…), che
  serve a IME, pannello delle emoji e dettatura. Nel registro è il "messaggio lento 0x0006" (a
  volte con dentro `0x0281`, `WM_IME_SETCONTEXT`), in `DefWindowProc`: [z]f non gestisce né
  `WM_ACTIVATE` né `WM_IME_SETCONTEXT`. Caricare prima quelle DLL su un altro thread toglie solo
  circa 3 ms: il resto è l'avvio per thread, che si fa solo sul thread della finestra.
  Disattivare il Text Input Framework per [z]f toglierebbe anche IME ed emoji: no. Le volte lente
  (25–80 ms) sono probabilmente l'attesa di un altro processo di Windows, come TextInputHost, o la
  cache del disco fredda.
- L'hover si ricalcola a ogni frame invece che dopo ogni cosa che sposta la lista (rotellina,
  scorrimento morbido, filtro, ricarica, gruppi, pannelli che si aprono): un punto solo le copre
  tutte, anche quelle che verranno, e un frame si disegna solo quando qualcosa è cambiato.

**Misurato:**

- RTX 5070 Ti: contenuto visibile a 70–81 ms, passaggio alla GPU intorno ai 200 ms;
- GPU persa (simulata): ripristino in 58 ms, di cui 36 sul thread dell'interfaccia;
- memoria (novembre 2026, RTX 5070 Ti, elenco, `prove\memoria.ps1`): una finestra con una scheda
  occupa 70 MB di working set e 84 MB di memoria privata, più 27 MB sulla GPU; con 11 schede
  (System32, SysWOW64, Program Files…) 78 e 88 MB, quindi meno di 1 MB a scheda. Quasi tutto è il
  driver della GPU caricato nel processo: con `--gpu=warp` la stessa finestra sta in 39 MB di
  working set e 22 di privata. Dopo il passaggio alla GPU WARP si scarica (`D3D10Warp.dll` non
  resta tra i moduli).
  Ogni finestra in più è un processo con il suo driver: circa 63 MB di working set e 75 di
  privata. La griglia aggiunge l'atlante delle miniature (64 MB sulla GPU) e fino a 96 MB di
  copie in RAM (sezione Miniature). Una cartella enorme pesa in proporzione: WinSxS (30.734
  voci, nomi di 95 caratteri in media) porta la finestra da 76 a 98–101 MB di privata. Quasi
  tutto è la lettura (nomi 5,6 MB, chiavi 6,2, minuscole 5,6, voci 1,2: sezione "Lettura delle
  cartelle e lista"); la cache delle dimensioni delle cartelle, con 41.000 voci, pesa da 4 a 6 MB
  (sezione "Dimensione delle cartelle");
- avvio che consegna la cartella alla principale ed esce: 11–13 ms, processo compreso (il primo
  58 ms, a disco freddo): è anche il costo in più di una finestra separata, prima del suo avvio.
- con l'icona l'exe cresce di 46 KB, quasi tutti suoi (1.050.624 → 1.097.728 byte); il contenuto
  visibile non cambia (`prove\avvio.bat`, 20 avvii alternati: mediana 52,5 ms senza, 52,9 con).
- primo fuoco con `prove\ime-avvio.cpp` (una finestra nascosta che prende il fuoco solo nel suo
  thread), 20 processi: 14–17 ms. Prima dello spostamento il registro aveva "messaggio lento
  0x0006" in 3 avvii su 91 (25,5, 58,9 e 77,6 ms), sempre 40–85 ms dopo "--- avvio", cioè in
  `ShowWindow`. Attivazione dentro `ShowWindow` e dopo il primo frame a confronto
  (`prove\avvio.bat` con `--prova-avvio`, 16 avvii alternati per build):

  | | contenuto visibile (mediana, min–max) | primo fuoco | in primo piano |
  |---|---|---|---|
  | in `ShowWindow` | 74 ms (56–120) | 29 ms (16–65), prima del frame | 16 su 16 |
  | dopo il primo frame | **51 ms** (37–63) | 11,5 ms (10–14), dopo il frame | 16 su 16 |

  Con `--prova-avvio` la chiusura subito dopo l'avvio registra "messaggio lento 0x0010" (30–100 ms,
  a volte con dentro "0x0086"): è la chiusura a metà del passaggio WARP → GPU, solo nella prova.

## Lettura delle cartelle e lista

**Come funziona.**

- **Lettura** (`listing.cpp`) su un thread: `FindFirstFileExW` con `FindExInfoBasic` e
  `FIND_FIRST_EX_LARGE_FETCH`. Lo stesso thread prepara i nomi in minuscolo per il filtro e le
  chiavi di ordinamento.
- **Memoria della lista:** nomi, minuscole e chiavi stanno in tre vettori contigui, senza una
  stringa per voce. La lista resta in memoria finché la cartella è aperta, quindi alla fine della
  lettura un vettore con più di `kListSlackMax` (1 MB) di spazio vuoto si restringe (`listTrim`).
  Le chiavi partono da 1,25 token per carattere (di solito ne servono 1,1): la stima basta e la
  copia non serve.
- **Ordinamento naturale** con chiavi precalcolate: ogni nome diventa una volta sola una sequenza
  di token da 16 bit (minuscole, accenti rimossi, numeri confrontati per valore), poi `memcmp`.
  Sostituisce `StrCmpLogicalW` (differenze in "Differenze note rispetto a Explorer").
- **Filtro** mentre si scrive: sottostringa sui nomi già in minuscolo.
- **Lista virtualizzata:** si disegnano solo le voci visibili. Dettagli, Elenco e Icone passano
  dalle stesse funzioni (`itemRect`, `itemBg`, `itemAt`, `gridParts`, `listParts` in `app.cpp`):
  le voci stanno su *linee* di `perLine` voci (una riga in Dettagli, una riga di celle in Icone,
  una colonna in Elenco) e lo scorrimento va lungo l'asse delle linee: `lineLen`, `viewLen`,
  `contentLen` e `scrollOffset` dicono quanto è lunga una linea, quanto se ne vede e di quanto si
  spostano le voci in x o in y. Così tastiera, rotellina, barra di scorrimento (orizzontale in
  Elenco), rettangolo, trascinamento e cursore sono un codice solo per le tre viste; il
  rettangolo tiene il punto di partenza in coordinate del contenuto su tutti e due gli assi. Il
  bordo destro delle voci è `itemsRight` (`app.h`): prima della barra verticale, e in Elenco, che
  non ce l'ha, fino al bordo della lista. Quando `layout` cambia la geometria (voci per linea,
  lunghezza della linea o spazio visibile), il cursore che si vedeva resta in vista
  (`cursorInView`, poi `ensureVisible`); se l'utente ha scorso lontano dal cursore, la lista resta
  dov'è. *Perché in `layout`:* le cause sono tante (anteprima, finestra, barra laterale, barra dei
  tempi) e passano tutte da lì.
  *Perché un livello di zoom e non una vista più una misura:* Ctrl+rotellina attraversa le viste
  in un solo gesto (Dettagli → Elenco → Icone), e la cartella si ricorda con un numero.
  *Misurato:* la cartella di prova da 904 file in Elenco, frame 0,05–0,10 ms, come Dettagli.
- **Selezione multipla:** la selezione è un flag per voce, quindi resiste a ordinamento, filtro e
  ricariche automatiche, che la ricostruiscono per nome. Il cursore è separato dalla selezione, con
  un'ancora per gli intervalli. Il filtro tiene le voci selezionate che restano visibili; se la
  selezione era di una sola voce, passa al primo risultato.
- **Selezione col rettangolo** (`listmouse.cpp`): ogni movimento ricalcola la selezione dalla
  copia fatta al clic (memset/memcpy più le righe toccate). Una ricarica della stessa cartella
  (`listReload`, anche nell'anteprima) rifà per nome quella copia e l'ancora (`mqReload`, col
  Listing vecchio ancora vivo) e il rettangolo continua. La rimappatura per nome è una sola,
  `remapByName` (`app.cpp`): flag di selezione e indici di voce, usata da `listReload` (selezione,
  ancora, cursore, voce in rinomina) e da `mqReload`. Il punto di partenza è in coordinate del
  contenuto, ma segue la sua voce (`MQ.start`, sullo spazio vuoto la più vicina, `cellAt`): a ogni
  `applyFilter` (ricarica, filtro, gruppi, un totale di cartella arrivato: `refilterQuiet`) e a
  ogni `layoutItems` (zoom, finestra, anteprima; cioè a ogni frame, in O(1) con l'indice di vista
  `MQ.startVi`, ricercato solo da `applyFilter` e `mqReload`, che cambiano la vista) `mqFollow` lo
  sposta quanto la sua cella
  (`itemRect`); da una voce su tutti e due gli assi, dallo
  spazio vuoto solo lungo l'asse delle linee (in Icone la voce più vicina che va a capo porterebbe
  il punto di là dalla riga). Nella ricarica `applyFilter` la salta (`MQ.cur` è ancora il Listing
  vecchio) e la chiama `mqReload` dopo la rimappatura. `MQ.cur` è il `Listing::id` (un numero unico
  per processo, dato alla creazione), non l'indirizzo: un Listing liberato fuori dalla ricarica
  (navigazione, schede, anteprima) poteva lasciare il suo indirizzo alla cartella dopo, presa per
  quella del rettangolo (premuto senza muovere, poi Alt+↑ due volte); lo stesso vale per il clic
  sulla destinazione di un collegamento (`A.linkPressFor`). Una ricarica tra pressione e rilascio
  (Download che riceve file) porta `A.linkPressFor` al Listing nuovo e ritrova la voce premuta per
  nome (`listReload`, con `remapByName`): prima il clic non apriva la cartella. Dallo spazio vuoto, una vista con le
  linee sull'altro asse (Ctrl+rotellina tra Dettagli o Icone ed Elenco, col tasto premuto;
  `mqAxisLost`) chiude il rettangolo partito, tenendo la selezione fatta: sull'asse che non segue,
  l'inizio resterebbe nella coordinata della vista di prima, anche fuori dalla lista. Lo controllano
  anche `mqUpdate` e `mqStart`, perché nell'anteprima la vista cambia subito e la geometria al
  frame dopo (`previewZoom`). Il rettangolo solo armato resta armato, così il clic sull'intestazione
  di un gruppo vale ancora, ma non parte più (`mqStart`): riprendere il punto premuto nella vista
  nuova non va, perché `layoutItems` gira prima che `viewRelayout` e `pvPaneLayout` fissino lo
  scorrimento.
  Un file nuovo dopo l'ultima voce, col rettangolo partito sotto, entra nel rettangolo (DESIGN §7).
  *Perché:* con il punto fermo, un file nuovo in cima faceva partire il rettangolo dalla voce sopra
  (visto l'1/12: da file-30, selezione file-25…29). *Provato* (prompt 016): Dettagli, Elenco,
  Icone (da una voce) e anteprima di una cartella con un file nuovo in cima; Dettagli per
  Dimensione con una cartella nuova che col totale passa nel gruppo dei file; con la build finale
  di nuovo Dettagli da file-30 (2/12). *Misurato* (2/12, `build.bat dev`, WinSxS con 30.734 voci
  tutte selezionate, F5 ripetuto, "ultima ricarica" in F12): 67,4–77,0 ms, mediana 69,1 (6
  ricariche) con `remapByName`, contro 68,5–73,8 ms, mediana 70,6 (6) con la build di prima
  (c0200f1): nessuna differenza fuori dal rumore. Lettura 29–31 ms, chiavi 9–9,6, ordinamento
  4 ms in tutte e due. Di quei tempi, 22–28 ms erano `remapByName` sul thread UI (il "messaggio
  lento 0x8001" di ogni F5 nel registro), con un nome copiato in una `std::wstring` per ogni voce
  selezionata e per ogni voce letta. Ora le due letture si scorrono insieme, perché hanno le voci
  nello stesso ordine: una voce si riconosce dal nome che nel Listing vecchio viene al suo posto; le
  poche fuori posto (aggiunte, o dopo voci tolte) si cercano scorrendo il Listing vecchio (indietro
  solo se qualche voce è stata saltata); oltre 8 si usa la tabella dei nomi selezionati, con viste
  sul Listing vecchio e senza copie. *Misurato* (2/12, `build.bat dev`, misura temporanea intorno a
  `remapByName`): WinSxS tutta selezionata, F5, da 22,5–27,9 ms a 1,2–1,3 (il messaggio intero
  da 23–28,5 a 1,9–2,0; con una voce sola selezionata era 6–7 ms); cartella di prova da 30.000
  file tutta selezionata, F5 e file aggiunti in testa e in mezzo, uno tolto in mezzo, tre tolti in
  testa, 20 aggiunti e tolti in fondo insieme: 0,7–1,2 ms ognuna (con la sola tabella per le voci
  fuori posto erano 9–12). *Provato*, con i conteggi nel registro: le voci aggiunte non
  selezionate, quella tolta esce dalla selezione (30.020 → 30.019), le altre restano; nella
  cartella di prova piccola un file nuovo in cima sposta tutte le voci e cursore e ancora seguono la
  loro voce (provato con la prima versione; la ricerca degli indici non è cambiata dopo). Chiuso col tasto premuto, `MQ.lost` tiene
  fermi hover e tooltip fino al rilascio. Comportamento: `DESIGN.md`, "Rettangolo di selezione".
- **Colonne** (`columns.cpp`): una tabella (`kCols`, per `COL_*`) dice titolo, chiave in
  `impostazioni.txt`, allineamento e verso del primo ordinamento; `kColOrder` l'ordine sullo
  schermo, `kColYield` quello in cui cedono con la finestra stretta. Layout, intestazione, celle,
  bordi, tooltip e menu delle colonne girano su queste tabelle: una colonna nuova è una riga lì più
  il suo testo in `colText`. La geometria è un array per colonna (`colX`, `colWd`, 0 = nascosta),
  scambiato con l'anteprima in `paneSwap`. Lo spazio tra due testi sta nella colonna di sinistra,
  tranne dopo una allineata a destra (Dimensione), dove sta in quella di destra (`colStart`,
  `colEnd`). Tipo, Data creazione e Attributi vengono dalla lettura: `FindFirstFileExW` dà già la
  creazione, e l'inizio dell'estensione (`Entry::extOff`) si trova sul thread di lettura, nello
  spazio di allineamento della voce; la data di creazione porta la voce da 40 a 48 byte.
  Le estensioni nascoste accorciano solo il testo disegnato (`shownLen`): nomi, filtro e percorsi
  restano interi.
- **Filtro per colonna** (`columns.cpp`): `colBucket(col, voce, ctx)` dice in quale valore di una
  colonna sta una voce, con una chiave che non dipende dalla lettura (un periodo, un anno, una
  fascia, un bit d'attributo; per Tipo l'estensione come testo, puntata dentro `Listing::lower`).
  Il filtro (`ColFilter`: le chiavi scelte per colonna, le estensioni in ordine) è della lista come
  quello per nome: sta in `App`, si scambia con `TabState` (`tabSwap`) e con `ListPane`
  (`paneSwap`), si azzera in `onListing` e resta con le ricariche, che passano da `applyFilter`.
  `filterInto` applica il filtro per nome e poi quelli delle colonne (`colMatchInit` una volta,
  `colMatches` per voce: le chiavi sotto 64 come bit, le estensioni con la ricerca binaria);
  saltando una colonna dà le voci da contare nel suo menu (`colValues`), così i numeri non cambiano
  mentre si spunta. `ColCtx` prepara una volta per applicazione ciò che serve oltre alla voce: gli
  inizi dei periodi in ora locale come FILETIME UTC (`TzSpecificLocalTimeToSystemTime`, e una
  tabella degli inizi d'anno dal 1980; prima si calcola voce per voce) e i totali delle cartelle già
  contati (`dirSizeTotals`). `applyFilter` ne prepara uno solo per filtro e gruppi (`viewCtxCols`:
  le colonne filtrate e quella dei gruppi), passato a `filterInto` e a `groupsBuild`: con filtro e
  gruppi per Dimensione i totali si leggono una volta, cioè una presa di `DS.lock` e 30.732
  ricerche in WinSxS invece di due. Con il filtro per Dimensione un totale che arriva può cambiare
  la vista: `onDirSize` arma un timer (al più una volta ogni `DS_REFILTER`, 250 ms) e
  `refilterQuiet` rifiltra senza far scorrere la lista (`viewUsesDirTotals`: anche con i gruppi
  per Dimensione). Le cartelle non ancora contate stanno in "Cartelle", spesso fuori dalla vista:
  `dirSizeQueueCurrent` mette in coda, dopo quelle visibili, anche le cartelle che passano gli
  altri filtri (`filterInto` senza Dimensione), altrimenti non entrerebbero mai; accendere o
  spegnere la dimensione delle cartelle rifiltra prima di rifare la coda.
  *Perché 250 ms e non `WATCH_BATCH`:* in WinSxS un rifiltro con filtro e gruppi per Dimensione
  costa circa 6,4 ms (le ricerche di 30.732 cartelle nella cache dei totali); ogni 50 ms, per tutto
  il conto, sarebbe più del 10% del thread UI, ogni 250 ms circa il 3%. Se non bastasse: i totali
  tenuti per voce nel `Listing`, aggiornati solo per le cartelle arrivate.
  *Il giorno:* "Oggi", "Ieri"… valgono fino a mezzanotte. Con un filtro o i gruppi per una data
  (`viewUsesDates`) `applyFilter` arma il timer 19 alla prossima mezzanotte locale
  (`dayTimerUpdate`), che rifà la vista con `refilterQuiet` e si riarma; anche `WM_TIMECHANGE` e
  il ritorno dalla sospensione (`WM_POWERBROADCAST`) passano da `onDayChange`. Senza date nella
  vista il timer è spento: a riposo nessun lavoro. Vale per la lista di App (non dall'anteprima di
  una cartella); le altre schede si ricaricano, e quindi si rifiltrano, quando tornano attive.
  *Perché le chiavi e non le etichette:* il confronto per voce resta un bit o un `wcscmp`, e il
  filtro sopravvive a una rilettura della stessa cartella.
  *Perché il menu resta aperto:* `MenuItem::keep` (voce a spunta): `menuExec` cambia la spunta e
  non chiude; il doppio clic su un menu aperto conta come un clic in più (`WM_LBUTTONDBLCLK`).
- **Gruppi** (`columns.cpp` per la tabella, `app.cpp` per la geometria): `A.groupCol` è della
  cartella (`viste.txt`, terza colonna con la chiave di `kCols`; `FolderView::group`), `A.groupClosed`
  (i valori chiusi, come `ColValue`) della scheda; tutti e due si scambiano con `TabState` e
  `ListPane`, e l'anteprima di una cartella non ha gruppi. `applyFilter`, dopo `filterInto`, chiama
  `groupsBuild`: `colBucket` per ogni voce della vista, i valori contati con `ColTally` (lo stesso
  contatore del menu del filtro, `colValues`), ordinati con `colValueBefore` (rovesciato se la lista
  è ordinata per la stessa colonna al contrario), poi la vista riordinata per gruppo con un
  ordinamento stabile per rango in O(n): dentro un gruppo resta l'ordinamento della lista. Ogni
  `Group` dice valore, `first` e `n` nella vista (0 se chiuso: le sue voci escono dalla vista come
  col filtro, quindi selezione, Ctrl+A e contatori non le vedono senza codice in più), `total` e
  `at`, l'inizio lungo l'asse. `A.view` resta di sole voci: le intestazioni stanno solo nella
  geometria. `groupsPlace` (in `layoutItems` e dopo `applyFilter`) calcola `at`: in Dettagli e Icone
  un'intestazione alta una riga e le linee del gruppo, in Elenco la prima riga in alto è delle
  intestazioni (`perLine` - 1 voci per colonna) e ogni gruppo comincia una colonna; `GROUP_GAP` tra
  i gruppi. Le funzioni della lista virtualizzata passano da lì: `itemAlong` (inizio della linea di
  una voce), `itemRect`, `itemAt`, `contentLen`, `itemsInSpan` (le voci tra due posizioni lungo
  l'asse, per il disegno e il rettangolo), `groupHeadAt` (intestazione sotto il mouse),
  `cursorInView`, `ensureVisible`, `scrollToItem`; la tastiera per linee con `lineStep` (linea
  accanto, attraverso i gruppi aperti) e `pageStep` (PagSu/PagGiù in pixel). Senza gruppi
  `A.groups` è vuota e il codice fa i conti di prima. Il clic sull'intestazione (`groupToggle`)
  vale al rilascio, come la destinazione di un collegamento, e rifiltra con `refilterQuiet`: la
  lista non scorre (un doppio clic non apre la voce che, chiudendo in fondo, finisce sotto il
  mouse: `A.groupClickAt`). Il tempo di `groupsBuild` più `groupsPlace` è `A.groupMs`: riga "gruppi" di
  F12 (con il numero di gruppi) e "gruppi lenti" nel registro oltre `LOG_MSG`.
  *Perché `A.view` di sole voci:* indici di vista, selezione, cursore, rettangolo, trascinamento e
  anteprima restano quelli di prima; una voce finta per l'intestazione avrebbe chiesto un controllo
  in ognuno.
- **Colonne ridimensionabili** (`listmouse.cpp`): il doppio clic su un bordo adatta la colonna
  senza formattare ogni voce, perché le date hanno tutte la stessa forma, per le dimensioni basta
  il valore più grande di ogni unità, e Tipo e Attributi si misurano una volta per estensione e
  per combinazione di lettere. Le larghezze valgono per tutte le cartelle e si salvano al
  rilascio in `impostazioni.txt`. Dallo stesso codice passano i bordi della barra laterale e
  dell'anteprima.
- **Aggiornamento in tempo reale** (`watch.cpp`): un thread osserva la cartella con
  `ReadDirectoryChangesW`. Le notifiche si raggruppano (al massimo una ricarica ogni
  `WATCH_BATCH`, 50 ms) e la cartella si rilegge in background, conservando selezione, scroll e
  filtro. Lo stesso thread osserva anche la cartella superiore: se la cartella corrente viene
  rinominata o spostata la segue (`GetFinalPathNameByHandleW`); se viene eliminata o finisce nel
  Cestino, risale di un livello. Aprire e chiudere le cartelle osservate lo fa il thread. Una
  rilettura che fallisce perché la condivisione non si apre (`netBlocked`: la rete cade, il thread
  perde la cartella e chiede la rilettura) non vuol dire che la cartella non c'è: la lista resta,
  la voce di rete lo dice (`listErrNotice` → `sideNetResult`) e F5 riprova; gli altri errori
  passano da `folderGone`. Fino alla 1.0.0-beta.9 anche quelli di rete risalivano di un livello.
  Durante l'apertura di un'altra cartella (`A.loading`) la cartella aperta non si rilegge, ma un
  cambiamento arrivato intanto, una ricarica scartata dalla navigazione, una voce attesa chiesta
  intanto (`listSelectNow`) o una scheda tornata attiva a metà caricamento (non osservata mentre
  non lo era) lo segnano (`refreshAgain`): se la cartella nuova non si apre (`onListing`, ramo
  d'errore) si rilegge quella in cui si resta, salvo che fosse proprio lei a non aprirsi per la
  rete (un secondo avviso uguale). La scheda tornata attiva a metà caricamento riprende a osservare
  la cartella in cui è, come ogni navigazione, così chi ci resta riceve ancora i cambiamenti. Prima quei cambiamenti si perdevano, e con loro la voce attesa di una
  Nuova cartella, che apriva la rinomina a un cambiamento molto più tardi.
  Se invece la cartella nuova si apre, `onListing` spegne anche il timer 3 (`WATCH_BATCH`) armato
  da un cambiamento della cartella lasciata, che scattando dopo rileggeva quella appena arrivata
  (una lettura in più per navigazione, in quella finestra di 50 ms), e azzera `refreshAgain`. Non
  se l'ultima notifica (`A.changeLast`) è arrivata dopo la partenza della lettura (`A.loadStart`)
  e la cartella aperta è legata a quella osservata (la stessa riaperta, quella spostata
  `A.movedTo`, una sua sottocartella, la cartella sopra): la notifica può dire un cambiamento che
  la lettura non ha visto. Allora il timer resta e, se è già scattato durante la lettura
  (`refreshAgain`), si rilegge dopo `startWatch`, insieme alla rilettura della voce attesa (una
  sola). Una cartella che non c'entra non si rilegge anche se quella lasciata cambia di continuo.
  La cartella osservata spostata o eliminata durante l'apertura (`onDirMoved`) conta come una
  notifica (`changeLast`, `refreshAgain`): se si stava aprendo la cartella sopra (Backspace), la
  sua lettura poteva avere il nome vecchio e si rilegge. Non se si apre proprio lei o una cartella
  dentro di lei: lì `onListing` cambia solo il percorso, e rileggerla era una lettura in più (sotto,
  percorso ribasato). Lo stesso timer lo spengono
  (`watchTimerStop`) il cambio di scheda e il ramo d'errore che rileggono subito, che prima
  leggevano due volte. Provato il 2/12 con `prove\clic.py`: un file
  creato da fuori e, 15 ms dopo, il clic su un preferito di un'altra cartella; F12 conta la
  notifica in più e nessuna ricarica.
  Allo stesso modo la cartella aperta rinominata, spostata o eliminata durante l'apertura di
  un'altra (`onDirMoved`) non fa partire una navigazione (fino alla 1.0.0-beta.11 lo spostamento
  cambiava `A.gen` e scartava la lettura in corso, con "caricamento…" senza fine; l'eliminazione
  sostituiva la cartella chiesta con quella sopra): il percorso nuovo si segna (`A.movedTo`, nel
  guscio della scheda se la si lascia a metà caricamento: `TabState::pendingMoved`) e, se si resta
  qui, il ramo d'errore di `onListing` la rilegge lì con "Cartella spostata in …" se l'errore non
  ha già un suo avviso (se l'altra si apre, è il percorso che va in Indietro); se è sparita, la
  rilettura (`refreshAgain`) porta a `folderGone`. A ogni spostamento seguito l'osservatore riparte
  subito dove è andata la cartella (`startWatch(n)` in `onDirMoved`, durante un'apertura e no):
  guardava il nome vecchio nella cartella sopra di prima, e un secondo spostamento non arrivava
  (durante un'apertura `movedTo` restava il primo; a lista ferma A → A0 → A lasciava la lista su
  A0, che non c'era più). Se si apriva proprio la cartella spostata o una cartella dentro di lei e
  la lettura è riuscita (finita prima dello spostamento), le voci valgono ancora: `onListing` cambia
  solo il percorso della lettura (anche `zipLen`) prima che diventi `A.cur`, con "Cartella spostata
  in …", così titolo, "Vai a", F5 e le schede usano quello nuovo; i cambiamenti dopo la lettura li
  dice il confronto della data dell'osservatore (sotto). Di solito non
  succede: con la cartella aperta da una lettura, o osservata dall'anteprima, Windows rifiuta di
  rinominare quelle che la contengono. Una cartella che durante un'apertura finisce nel Cestino
  ferma l'osservatore: riaprendo lo stesso percorso, ricreato intanto, l'osservatore guarderebbe
  la cartella nel Cestino (`watchingPath`, sotto).
  Provati il 2/12 con `ZF_LETTURA_LENTA` (sotto): entrati in `A\sub` con `A` rinominata durante la
  lettura, la lista va in `A2\sub` e Indietro in `A2`; con due rinomine nella stessa lettura in
  `A4\sub`, e "Vai a" propone `A4\sub`; A → A0 → A a lista ferma resta su `A`.
  Un avviso (`notice`) arrivato durante un'apertura ricorda la sua generazione (`A.noticeGen`) e
  resta quando quella cartella arriva: è l'esito di un lavoro partito prima (un preferito-file
  diventato cartella, una copia), non un avviso della cartella che si lascia.
- **Cambiamenti tra la lettura e l'osservatore:** l'osservatore della cartella nuova parte in
  `onListing`, dopo la lettura, e il suo primo `ReadDirectoryChangesW` arriva dopo l'apertura della
  cartella sul suo thread (in rete anche secondi). Una voce creata, rinominata o tolta in quel buco,
  o durante la lettura dopo la prima voce, non arrivava finché non cambiava altro. La lettura
  ricorda la data di modifica della cartella dalla voce "." (`Listing::dirTime`, gratis: è la prima
  voce di `FindFirstFileExW`; 0 nella radice di un'unità, che non ha ".", e negli zip), e la
  passa all'osservatore (`watchCheck`): appena pronto, l'osservatore la confronta con quella del
  suo handle (`GetFileInformationByHandleEx`, `FileBasicInfo`); diverse, manda `WATCH_MISSED`, che
  vale come una notifica (una rilettura). Il confronto si chiede con un evento dell'osservatore
  (come lo stop, ognuno chiude la sua copia), con data e generazione in due `LONG64` scritti con
  `Interlocked`: così vale anche per un osservatore già avviato, senza riavviarlo. Non vede i file
  che cambiano solo dentro (dimensione, data), che di solito continuano a cambiare e avvisano.
  `prove\osservatore-prova.cpp` controlla che "." e handle diano la stessa data e che creare,
  rinominare (anche solo le maiuscole) ed eliminare la cambino: passato su NTFS il 2/12; sulla rete
  (SMB) non provato, perché `\\localhost\C$` dalla sessione di Claude dà "percorso non trovato".
  Se su un file system le due date non coincidono, costa una rilettura per apertura: F12 conta i
  `WATCH_MISSED` ("cambiamenti prima dell'osservatore").
  Un osservatore che guarda già la cartella letta (`watchingPath`) non riparte mai, né in
  `onListing` né nella rilettura: riavviarlo scarterebbe le sue notifiche in coda (un file appena
  creato, un secondo spostamento appena visto: la lista restava su un percorso che non c'era) e
  riaprirebbe la cartella. Se era partito senza una lettura (cambio di scheda, F5 dopo un
  osservatore perso, spostamento seguito: `startWatch` senza `from`), la lettura che arriva gli
  chiede il confronto (`A.watchChecked`); se era partito da una lettura, ha visto tutto da allora.
  Misurato: il confronto, sul thread dell'osservatore, 1,38 µs (media di 1000 letture della data
  dall'handle, `prove\osservatore-prova.cpp`, NTFS, 3/12); dal `WATCH_MISSED` allo schermo è una
  rilettura come le altre (F12, "ultima ricarica"). Provato il 2–3/12 con `ZF_LETTURA_LENTA`: una
  cartella creata nel buco non compariva (F12: 0 notifiche, 0 ricariche), ora sì (1 notifica, 1
  ricarica, 1 prima dell'osservatore); senza cambiamenti nessuna ricarica in più; tornando a una
  scheda una sola ricarica, senza `WATCH_MISSED`.
- **`ZF_LETTURA_LENTA`** (solo z-f-dev): la variabile d'ambiente `ZF_LETTURA_LENTA=<ms>` allunga ogni
  lettura di una cartella dopo l'ultima voce (`enumFindFirst`), come una rete lenta, per provare
  ciò che succede tra la lettura e `onListing`.
- **Una voce attesa durante un'apertura** (`listSelectNow`) segna anche `A.changeLast`, come una
  notifica: se arriva la stessa cartella la si rilegge (`late`). Prima, in una cartella senza
  osservatore, una rinomina che cambiava solo le maiuscole durante una riapertura lasciava il nome
  vecchio: la voce attesa si trova senza badare alle maiuscole, e nessuna notifica chiedeva la
  rilettura. Non provato a schermo: serve una cartella senza osservatore (rete).

**Perché così.**

- Provata anche `GetFileInformationByHandleEx` con un buffer da 1 MB: nessun guadagno misurabile,
  quindi è stata tolta.
- Il filtro non usa `StrStrIW`: su 30.000 nomi lunghi costava circa 100 ms a ogni tasto.
- Il watcher apre e chiude le cartelle sul suo thread perché `CreateFileW` e la chiusura possono
  aspettare fino a 2 s su una condivisione di rete.

**Misurato:**

- filtro 0,4 ms su 30.000 nomi; ordinamento di 30.000 nomi 4,3 ms (MSVC);
- con le colonne nuove (WinSxS, 30.734 voci, tutte le colonne visibili): lettura 19,2 ms, chiavi
  8,9 ms, ordinamento per Attributi 5,7 ms e per Data creazione 5,3 ms; preparazione del frame
  0,49 ms (peggiore 0,64); adattamento di Tipo al contenuto 0,22 ms;
- rettangolo al massimo 0,01 ms a movimento con 30.734 voci (WinSxS); adattamento di una colonna
  0,11 ms sulle stesse voci;
- filtro per colonna su WinSxS (30.734 voci, 30.732 cartelle), MSVC, prima apertura del menu con i
  conteggi e filtro applicato (F12: "menu del filtro di una colonna", "filtro"): Tipo 0,3 e
  0,1 ms; Data modifica 0,7 e 0,5 ms; Dimensione, con i totali delle cartelle, 8,0 e 6,6 ms (era
  11,9 e 11,1 prima che `dsEachDir` continuasse l'hash della cartella invece di costruire ogni
  percorso: il resto sono le ricerche nella cache dei totali). Con filtro e gruppi per Dimensione
  insieme, mentre si contano le cartelle (tutte le fasce scelte, vista intera, mediana di circa 13
  rifiltri per giro, due giri alternati, copie strumentate col registro): filtro 6,1–6,5 ms e gruppi
  0,2 ms, somma 6,3–6,5, invece di 6,5 + 4,4 = 10,8–11,0 quando i gruppi rileggevano i totali;
- gruppi su WinSxS (30.734 voci), MSVC, finestra ingrandita (F12, "gruppi": tabella,
  riordino della vista e `groupsPlace`): Tipo 0,79 ms (3 gruppi), Data modifica 0,95, Data creazione
  0,69–1,02 (5 gruppi); Dimensione, con i totali delle cartelle, 7,6 ms, per le stesse ricerche
  nella cache dei totali del filtro: ora le fa `applyFilter` una volta, quindi in F12 stanno nella
  riga "filtro". Preparazione del frame mentre si scorre, raggruppata per Data
  creazione: Dettagli 0,23 ms, Elenco 0,58 (0,44 senza gruppi), Icone medie 0,23 (0,28 senza);
- aggiornamento in tempo reale: circa 54 ms dalla notifica allo schermo; con 1000 file spostati in
  12 s, 272 ricariche e nessun file perso.

## Schede

**Come funziona** (`tabs.cpp`).

- Ogni scheda conserva cartella, selezione, scroll, filtro, ordinamento e cronologia avanti e
  indietro. Lo stato della scheda attiva vive nei campi di sempre, quindi il resto del codice non
  sa nulla delle schede: cambiare scheda scambia quei campi con quelli salvati (O(1), nessuna
  copia).
- Solo la scheda attiva è osservata dal watcher; quando una scheda torna attiva si ricarica in
  background, e una scheda lasciata a metà caricamento riprende quando ci si torna. Le schede
  aperte in background dalla stessa scheda si accodano in ordine, come nei browser.
- **Riapertura all'avvio** (opzione `riapri_schede`, spenta di solito): uscendo (`WM_DESTROY`, e
  `WM_ENDSESSION` quando Windows si spegne, che può chiudere il processo senza `WM_DESTROY`) la
  finestra principale scrive in `%APPDATA%\z-f\schede.txt` (`tabsSerialize`) la scheda attiva e,
  per ogni scheda, cartella e voce selezionata, anche delle schede mai aperte. All'avvio senza
  cartella la prima lettura aspetta il thread veloce della barra laterale, che subito dopo
  `impostazioni.txt` legge `schede.txt` e lo consegna (`WM_APP_START`, `tabsRestore`): si apre la
  scheda attiva, le altre restano in attesa come quelle aperte in background. Avviando [z]f su
  una cartella, le schede riaperte vanno prima e quella cartella resta attiva (senza doppioni).
  Solo la finestra principale: quelle aperte con "Nuova finestra" non si riaprono, e quelle
  aperte con un'opzione `--` non salvano niente. Con un profilo in uso la prima riga è
  `profilo=<nome>`, e il nome torna sul pulsante dei profili.
- **Profili** (`profiles.cpp`, prompt 013): le righe di `tabsSerialize` più quelle dell'anteprima
  di `impostazioni.txt` (`anteprima`, `anteprima_posizione`, `anteprima_larghezza`,
  `anteprima_altezza`), salvate con un nome in `profili.txt` (un blocco per profilo che comincia con
  `profilo=<nome>`; un blocco senza nome, senza schede o con un nome già visto si salta). Il file lo
  legge il thread veloce dell'avvio (un file in più, piccolo o assente) e un thread a ogni apertura
  della tendina (`profilesRefresh`), perché ogni finestra è un processo e un'altra può averlo
  cambiato: la rilettura tiene `g_writeLock` e lascia la memoria com'è se un salvataggio di
  questa finestra è ancora in coda, un contatore di scritture scarta quella partita prima di una
  scrittura e uno delle riletture (`PF.reads`) quella partita prima di un'altra rilettura. Un file
  che c'è ma non si apre (un'altra finestra lo sta sostituendo, un antivirus) non vale "nessun
  profilo" (`profilesReadFile`): la memoria resta com'è e, se non si è letto all'avvio, un
  salvataggio lo dice invece di scrivere un elenco parziale. Si scrive intero con `saveDataAsync`,
  ma il testo lo prepara il thread di scrittura (`PendingWrite::merge`, `MergeWrite`:
  `profilesMake` e `profilesDone`): con `g_writeLock` e un mutex con nome (`Local\z-f-profili`,
  le altre finestre sono altri processi) rilegge il file e ci applica solo le modifiche di questa
  finestra (`ProfOp`, salva o elimina), così un profilo salvato intanto da un'altra finestra resta;
  il mutex resta preso fino alla rinomina. Le modifiche escono da `g_profOps` solo a file scritto, e
  l'elenco scritto torna alla finestra; se il file non si rilegge (riprovato `SAVE_TRIES` volte) o
  non si scrive, restano in coda e si riprova dopo `PROFILE_RETRY` (timer 22, `profilesRetry`), o
  prima con un altro salvataggio, al più tardi all'uscita; intanto nessuna rilettura le toglie dalla
  memoria. Dopo `PROFILE_RETRY_MAX` tentativi di fila (disco pieno, cartella non scrivibile) il
  timer si ferma e un avviso lo dice, una volta: resta il tentativo di un altro salvataggio o della
  chiusura. Alla chiusura (`g_profClosing`, da `WM_DESTROY` e `WM_ENDSESSION`) nessun messaggio alla
  finestra; `profili.txt` resta in coda per il `saveFlush` di fine processo. Una finestra aperta con `--profilo` riprova la lettura `SAVE_TRIES` volte; se il file non
  si legge lo dice ("profili.txt non si legge"), non "profilo non trovato". Provato a schermo il 2/12 (prima della 1.0.0-beta.11): un
  profilo aggiunto al file da fuori con la casella del nome aperta resta dopo Invio; con il file
  bloccato da un altro processo la tendina tiene i profili, il profilo salvato intanto resta in
  memoria e arriva nel file col salvataggio dopo lo sblocco. Misurato: rilettura e unione
  (F12, "profili: rilettura e unione") 0,24 ms con 7 profili in locale.
  - **Al posto delle schede** (`tabsReplace`): le schede del profilo entrano in attesa in fondo,
    la sua scheda attiva diventa quella della finestra con `tabActivate` (che rimette la vecchia
    nel suo guscio), poi le vecchie si chiudono con `tabClose`: nessuna lettura in più, nessuno
    stato da rifare a mano. Prima l'anteprima (`profilePreview`: `settingsApply` sulle righe del
    profilo, poi `previewPlace` e `previewToggle`, che sanno cosa liberare e ridisporre).
  - **In una finestra nuova:** `--profilo=<nome>`; il thread veloce del processo nuovo cerca il
    profilo (`profileFind`) e lo consegna come le schede da riaprire, con le righe dell'anteprima
    in fondo a quelle di `impostazioni.txt` (valgono loro, senza riscrivere il file). Un nome che
    non c'è: la cartella utente e un avviso. Il processo parte da `newWindowStart` (`menu.cpp`, lo
    stesso di "Nuova finestra" e di Esplora file per uno zip: `CreateProcessW` su un thread, un
    avviso col codice se non parte il thread o il processo; il secondo arriva dal thread con
    `WM_APP_NEWWIN`, `onNewWindowFail`).
    Un profilo con un salvataggio di questa finestra non ancora nel file (`profPendingSave`, cerca
    in `g_profOps`) aspetta in `PF.openNew` (un elenco, un nome per clic: ogni clic una finestra,
    come per un profilo già nel file): ognuno parte con la scrittura del suo ultimo salvataggio
    (`onProfilesRead`, `read` 0, quando `profPendingSave` non trova più niente); se la scrittura
    non riesce, un avviso con i loro nomi e niente finestre (troverebbero la versione di prima, o
    "non trovato"). Se una scrittura è già
    fallita (`g_profRetries`, atomico: dopo `PROFILE_RETRY_MAX` tentativi l'esito non arriva più)
    l'avviso è subito.
  - **Misurato** (1/12/2026, `--prova-avvio`, 8 giri alternati, mediane di "contenuto" e
    "icone"): build di prima del prompt (3aee222) 65,6 e 98,0 ms; build di oggi senza
    `profili.txt` 49,9 e 76,7 ms, con `profili.txt` (2 profili) 41,1 e 68,0 ms: nessun
    peggioramento, le differenze stanno nella variazione da un avvio all'altro (min–max 36–112 ms).
    Un profilo in una finestra nuova (`--profilo=Lavoro`: 2 schede, anteprima in basso su un
    file di testo) 55,9 e 81,2 ms, dentro il riferimento di 64–80 ms per il contenuto.
    Aprire un profilo al posto delle schede costa quanto aprire la sua cartella attiva: le altre
    schede non si leggono finché non diventano attive (non misurato a parte).
  - **Il nome sul pulsante** lo misura `titleLayout` (`app.cpp`, la barra del titolo: `layout()`
    la chiama a ogni frame, e da sola `tabNew`, `tabClose`, `tabsRestore` e `tabsReplace`, perché i
    clic tra un cambio di schede e il frame dopo trovino la geometria giusta): prende lo spazio che
    resta dopo le schede aperte, ognuna larga `TAB_MIN`. Un `textWidth` per chiamata, solo con un
    profilo in uso.
  - **Schede chiuse col mouse sulla barra** (`tabClose`, `titleMouseOver` con `GetCursorPos` e
    `WindowFromPoint`, così la finestra di un'altra app sopra la barra non conta):
    `A.tabHoldW` e `A.profHoldW` tengono la larghezza delle schede e del nome di prima, così la ×
    della scheda dopo arriva sotto il mouse. L'hover delle schede è `tabHoverAt` (da
    `WM_MOUSEMOVE` e da `hoverFollowList` a ogni frame, con le sue esclusioni: trascinamenti, menu,
    pannelli, tasto premuto): con una scheda nuova, la fine della tenuta, il testo o la scala la ×
    evidenziata resta quella sotto il mouse fermo. Chiusa una scheda col clic il tasto è ancora
    premuto, e `tabClose` la rifà subito con `tabHoverAtCursor` (solo col mouse sulla barra).
    `tabHit` scarta la y sotto zero (il mouse sopra la finestra). `titleHoldCheck` lascia andare
    la tenuta quando il mouse esce dalla barra (`WM_MOUSEMOVE`, `WM_MOUSELEAVE`, `WM_NCMOUSEMOVE`,
    `WM_NCMOUSELEAVE`); `titleHoldRelease` subito, e solo lei azzera i due valori, con una scheda
    nuova, un profilo aperto o salvato, `WM_SIZE`, un cambio di scala (`onDpi`) o di testo
    (`fontSizeStep`) e `WM_ACTIVATEAPP` verso un'altra app. Con la tenuta il secondo clic rapido
    (`WM_LBUTTONDBLCLK` sulla ×, `WM_MBUTTONDBLCLK` su una scheda) chiude come il primo,
    altrimenti tre clic in fretta ne chiuderebbero due. I clic chiudono con `tabClickClose`:
    l'ultima scheda solo se dal clic precedente sulla barra delle schede è passato più del tempo
    del doppio clic, perché il terzo clic rapido arriva come `WM_LBUTTONDOWN`. `tabBarPress`, in
    testa ai quattro gestori (giù e doppio, sinistro e centrale), registra ogni pressione sulla
    barra (`A.tabClickAt`, `A.tabClickPrev`), anche quella che chiude solo un menu o "Vai a".
    Il clic centrale con un menu aperto lo chiude e basta (`g_menuClickAt`), con "Vai a" aperto
    lo stesso (`gotoMouseDown`), e il secondo clic rapido allora non chiude la scheda
    (`GT.closedAt`, `g_menuClickAt`, come `gotoDblClk`). `WM_LBUTTONUP` rifà l'hover delle schede:
    dopo un clic sul +, che si sposta, un frame può non arrivare più.
    Senza tenuta, chiudendo una scheda il nome cresceva e la barra scivolava a destra: il clic dopo
    chiudeva la scheda di sinistra (dal controllo dell'1/12).

**Perché così.** La barra delle schede è sempre visibile: se comparisse alla seconda scheda, il
contenuto salterebbe in basso proprio mentre si clicca. I profili sono le schede di una finestra,
non di tutte: ogni finestra è un processo, e raccoglierle tutte vorrebbe un messaggio a ognuna
(scelta di Zyruel; l'idea di un processo solo è in `idee.md`).

## Icone

**Come funziona** (`icons.cpp`).

- Tre thread chiedono le icone alla shell (`SHGetFileInfo`):
  - `IQ_EXT`, partito da `iconInit` all'avvio: quasi tutte le icone si risolvono per estensione,
    senza toccare il disco;
  - `IQ_FILE`, partito alla prima richiesta: i tipi con un'icona propria per ogni file (exe, lnk,
    ico, url…) e le unità usano il percorso reale;
  - `IQ_SLOW`, partito alla prima richiesta: gli stessi, su un'unità di rete o ottica (`slowPath`;
    per le unità di Questo PC il tipo letto con la lista), come i thread della rete delle miniature.
    Elenco, barra laterale e menu di elenco passano tutti da `iconForKey`, che sceglie la coda.
- Da dove viene l'icona (percorso vero, cartella o estensione) lo decide una funzione sola,
  `iconSource`, usata anche dalle miniature e dall'anteprima. I percorsi di rete di Questo PC hanno
  l'icona di cartella senza chiedere niente alla rete (`iconDrive`).
- Un file solo online ha l'icona del tipo (`iconSource`), anche se il tipo avrebbe un'icona per
  file: la shell gli darebbe comunque quella generica, come in Explorer. Così, quando il file si
  scarica (aprendolo), cambiano gli attributi e con loro la chiave della cache, e l'icona vera
  arriva da sola; con la chiave per percorso restava quella generica fino al riavvio. Costa anche
  meno: una richiesta per tipo invece di una per file (15–40 ms l'una).
- Il secondo e il terzo thread aspettano che il primo abbia preparato le icone di sistema della
  shell (`shellReady`). Lo stesso aspetta l'icona grande dell'anteprima e delle miniature
  (`pvBigIcon`), che usa le stesse icone di sistema su un altro thread.
- L'alfa si ricava disegnando l'icona due volte, su nero e su bianco. Le icone vanno nell'atlante
  BGRA sulla GPU; finché un'icona non è pronta si vede un segnaposto (`render.cpp`, linguetta e
  corpo di una cartella o un foglio, con le proporzioni `PH_*` di `theme.h`), che l'icona
  sostituisce con una dissolvenza incrociata, e il thread UI non aspetta mai. Per la cache c'è anche una copia
  sulla CPU, così le icone si ricaricano quando si passa da WARP alla GPU.

**Perché così.**

- Il thread a parte per i percorsi reali esiste perché un collegamento su una condivisione
  scollegata non deve fermare le icone di tutto il resto; quello per la rete e le unità ottiche,
  perché un'unità di rete che non risponde non deve fermare le icone dei .exe e .lnk locali (la
  griglia lo faceva già).
- Le cartelle di rete di Questo PC non chiedono l'icona alla rete: una condivisione lenta faceva
  aspettare 20 s la sua icona e quelle delle unità in coda dietro, e passava la sua icona a tutte
  le cartelle.
- I due thread insieme fallivano la prima chiamata: per questo il secondo aspetta il primo.
  Misurato con `prove\icona-grande-prova.cpp` (un processo nuovo per volta, la prima
  `SHGetFileInfo` e l'icona grande di `pvBigIcon` su due thread che partono insieme): una delle
  due chiamate falliva in 40 processi su 40; con l'attesa, l'icona grande arriva in 40 su 40.
- Provato con `prove\online-prova.cpp`, che simula OneDrive con l'API Cloud Files di Windows:
  icona piccola, grande e jumbo di .exe, .ico, .lnk, .png e .jpg, nessuno scaricamento. Leggere i
  primi 256 KB invece scarica il file. Scaricati da fuori un .exe e un .lnk, elenco, griglia e
  anteprima mostrano la loro icona vera entro un secondo, senza riavviare; nessuno scaricamento da
  [z]f.

## Miniature e vista a icone

**Come funziona** (`thumbs.cpp`; comportamento visibile in `DESIGN.md`, "Viste e zoom").

- **Due liste:** la lista principale e l'anteprima di una cartella possono essere in Icone
  insieme. Ognuna è un `ThClient` (cartella, lato del riquadro, voci volute, contatore di
  generazione in `g_thLatest[]`: una richiesta vale se è di una delle due); mappa, code, thread e
  atlante sono in comune, e la chiave di una miniatura è percorso più lato (`thKey`), perché le
  due liste possono avere lati diversi. I posti dell'atlante sono grandi quanto il lato più grande
  in uso (`slotPx`): solo quando quel massimo cresce, o scende alla metà o meno, si ricomincia
  da capo. L'anteprima aperta in Icone conta anche mentre per un momento mostra un file:
  altrimenti, con la lista al 20% e l'anteprima al 100%, scorrendo tra cartelle e file l'atlante
  si rifaceva a ogni passo e le miniature della lista rientravano in dissolvenza. Risultati e potature
  li fa la chiamata della lista principale, una volta per frame; le code di una lista si
  riprendono senza toccare quelle dell'altra. Una voce in comune (stessa chiave: le icone per
  tipo, a pari lato) la chiede una lista sola: se quella la riprende senza volerla più, o smette
  di chiedere (esce da Icone, l'anteprima non mostra più una cartella: `thClientStop`), l'altra si
  risincronizza (`thOthersResync`), altrimenti la voce resterebbe vuota finché non si scorre.

- **Fonti**, in quest'ordine, per miniatura sul thread:
  1. la cache di Windows (`IThumbnailCache`, solo quelle già pronte), creando l'elemento della
     shell dalla cartella già aperta (`IShellFolder`, una volta per thread);
  2. se manca, le immagini con WIC (`pvImage` dell'anteprima);
  3. video e documenti con la shell (`SIIGBF_THUMBNAILONLY`);
  4. altrimenti l'icona grande della shell, metà del riquadro.

  Le miniature fatte con WIC si chiedono poi alla shell a riposo e a bassa priorità (al massimo
  `kThWarmMax`): entrano nella cache di Windows, anche per Explorer. I file solo online non si
  leggono; quando si scaricano (cambiano gli attributi, non data e dimensione) la voce si rifà da
  capo e la miniatura arriva.
- **Thread**, tutti sotto la priorità normale e partiti alla prima miniatura: uno per la cache di
  Windows e le icone, metà dei core fisici per WIC (da 2 a 8; 6 sul Ryzen 9 7900), uno per la
  shell, due per le cartelle di rete. In Questo PC le icone delle unità di rete e ottiche
  (`slowPath`) vanno sui thread della rete. Le code le possiede il thread UI: prima le voci
  visibili, poi una schermata nella direzione dello scorrimento, poi una dall'altra parte; uscendo
  dalla cartella le richieste in corso smettono (`PvReq::superseded`).
- **Memoria:** un atlante `kThAtlas` 4096×4096 sulla GPU (64 MB, creato al primo uso della
  griglia) e le copie in RAM fino a `kThRamMax` (96 MB); se ne vanno le meno usate di recente.
  Quando nessuna scheda è più in griglia si liberano tutte e due; tornando in griglia le miniature
  arrivano dalla cache di Windows. Al massimo `kThUploadMs` (0,25 ms) di caricamenti sulla GPU per
  frame.
- **Zoom per cartella** in `%APPDATA%\z-f\viste.txt`, le `kViewsMax` (500) più recenti: una riga
  "percorso<TAB>elenco" o "percorso<TAB>icone 40" per ogni cartella non in Dettagli. Le righe
  "griglia" delle versioni di prima valgono la misura che aveva la griglia: la vecchia
  `griglia_dimensione` di `impostazioni.txt` (piccole, medie, grandi → 40, 70, 100%; senza, 70%)
  si legge ancora in `settingsApply`, che arriva prima di `viewsLoaded`, e non si riscrive più. Il
  file delle viste si riscrive subito nella forma nuova. Ogni livello di Icone ha la sua misura delle miniature: cambiando zoom l'atlante
  si svuota e le miniature si rifanno alla misura nuova (dalla cache di Windows, meno di 1 ms
  l'una).
- F12 mostra fonti, texture, memoria, il tempo di creazione dell'atlante e la prima schermata
  completa.

**Perché così.**

- L'elemento della shell si crea dalla cartella già aperta: dal percorso intero costava 2,6 ms, di
  cui 2,3 per risolverlo.
- Le miniature WIC si rimandano alla shell perché la volta dopo costano 0,3 ms invece di una
  decodifica.
- I thread di WIC: la prima schermata di foto da 12 MP passa da 1080 ms con un thread a 294 con 4
  e 175 con 8.
- Le unità lente sui thread della rete: un'unità scollegata non ferma le miniature delle cartelle
  aperte dopo.

**Misurato** (Ryzen 9 7900, NVMe), per miniatura sul thread:

- cache di Windows 0,3–0,8 ms; WIC: foto da 12 MP 15–27 ms, JPEG 1080p 5 ms, PNG 4,5 ms; shell
  100–400 ms la prima volta;
- 400 foto mai viste: prima schermata (66) in 306–332 ms; riaperte in un processo nuovo, tutte
  dalla cache, in 103 ms; dopo che l'atlante è stato liberato, meno di 1 ms l'una;
- frame scorrendo veloce mentre arrivano le foto 0,19 ms (peggiore 0,76); WinSxS (30.734 voci) in
  griglia piccola 0,32 ms (peggiore 0,91), di cui risultati e richieste al massimo 0,04 e disegno
  delle voci 0,23;
- `drawThumb` ricostruisce chiave e percorso di ogni cella a ogni frame: misurato nella
  1.0.0-beta.8 (F12, "griglia: disegno delle voci"; RTX 5070 Ti, 2560×1392 a 175%, WinSxS in
  Icone a finestra intera scorrendo) 0,24 ms con tutte le voci, peggiore 0,59; frame 0,39
  (peggiore 0,90). Non pesa: resta così.

## Tooltip e anteprima

**Come funziona: tooltip** (`tooltip.cpp`).

- Compare dopo `TIP_DELAY` (500 ms) fermi, `TIP_DELAY_NEAR` (60 ms) passando tra elementi vicini.
  Solo a finestra attiva (`tipMouseMove` guarda `GetForegroundWindow`): il movimento che Windows
  manda al cambio di finestra attiva, col mouse ancora sopra [z]f, lo riaccenderebbe subito dopo
  il `tipHide` di `WM_ACTIVATEAPP`.
- Le informazioni dal disco le legge `readInfo` su un thread, e il tooltip le aspetta al massimo
  `TIP_INFO_WAIT` (150 ms), così compare già completo. `fileRows` e `driveRows` le mettono in
  righe, anche per l'anteprima.
  - **File:** nome completo, tipo, dimensione in byte, risoluzione delle immagini (dall'intestazione
    PNG/JPEG/GIF/BMP), date di modifica e creazione con il tempo trascorso, attributi, totale della
    selezione.
  - **Cartelle:** il contenuto (al massimo 200 ms di lettura) e la dimensione totale con il numero
    di file, che cresce mentre si conta (`dirsize.cpp`).
  - **Unità file system:** capacità, usato e libero.
  - **Schede, pulsanti, intestazioni e barra dei tempi:** cosa fanno.
- `readInfo` guarda `onlineOnly` prima di aprire un file: dei file solo online non legge né
  l'intestazione delle immagini né la destinazione di un collegamento.

**Come funziona: anteprima** (`preview.cpp`; aspetto in `DESIGN.md`, "Pannello di anteprima").
Mostra la voce sotto il cursore e la segue mentre ci si muove con le frecce.

- **Immagini** (PNG, JPEG, GIF, BMP, TIFF, ICO; WebP, HEIF, AVIF e JPEG XR se c'è il codec di
  Windows) con WIC (`pvImage`), già ridotte alla misura del pannello e disegnate 1:1, mai
  ingrandite, raddrizzate con l'orientamento EXIF. I JPEG si riducono già in decodifica (1/2, 1/4,
  1/8). Sopra `kPvImgMaxPx` (50 megapixel) da decodificare interi si mostrano solo le
  informazioni.
- **Testo** (`pvText`; codice, log, json, ini, md… e i file senza estensione nota che sembrano
  testo): codifica riconosciuta (BOM, UTF-16 anche senza BOM, UTF-8 valido, altrimenti ANSI), al
  massimo 256 KB.
  - *Il testo resta com'è:* `PvRes::text` è il testo decodificato, spostato (non copiato) da
    `pvLines`, con a capo, tabulazioni e caratteri di controllo; `lines` dà gli inizi di riga e
    `pvLineEnd` la fine prima dell'a capo (le righe spezzate a `kPvLineMax` non ne hanno). Le
    tabulazioni (ogni `ui::PREVIEW_TAB` spazi) e i caratteri di controllo (uno spazio) li trasforma solo
    `monoAdv` (`text.cpp`), usato da `pvWrap` per andare a capo e da `drawMono` per disegnare.
    Così la copia è uguale al file. Fino alla 1.0.0-beta.9 `pvLines` faceva una seconda copia
    con le tabulazioni già in spazi. Un U+FEFF in mezzo (due file con BOM uniti) resta nel
    testo e non si vede: GDI lo misura largo 0 e non accende pixel in Cascadia
    Mono, Consolas, Segoe UI e Segoe UI Semibold (provato il 30/11 con un programma che chiama
    `GetTextExtentPoint32W` ed `ExtTextOutW` come `glyphRaster`). Nel Markdown una riga che comincia
    con U+FEFF non è un titolo, come in CommonMark, che toglie solo quello in cima.
  - *Selezione:* due offset in `PvRes::text` (`PV.selAnchor`, `PV.selCaret`). `pvEachRow` è il giro
    delle righe visive da `PV.top`/`PV.topSub` (`pvTopClamp` li tiene dentro le righe: nel disegno
    e all'arrivo dello stesso file riletto, che può essere più corto, prima che il mouse li usi),
    lo stesso per `drawPvText` (fondo della selezione
    sotto ogni riga, poi il testo) e per `pvTextHit` (dal punto all'offset, a metà carattere; per
    il doppio clic, con `under`, il carattere sotto il mouse: col confine più vicino, sulla metà
    destra dell'ultima lettera di una parola si prendevano gli spazi dopo).
    Trascinando oltre il bordo alto o basso scorre col timer 20 (`pvSelTick`, ogni `DRAG_TICK`,
    con la velocità del rettangolo della lista, `dragScrollRows` in `app.cpp`: `DRAG_SCROLL` righe
    per passo, fino a `MARQUEE_SCROLL_MAX` volte più il mouse è lontano; le righe intere da
    `pvDragSteps`): niente frame continui mentre il mouse sta
    fermo dentro il testo. Doppio clic `pvSelectWord`, triplo clic (un clic entro il tempo del
    doppio clic, nello stesso punto) `pvSelectLine`, la riga del file col suo a capo. Ctrl+C manda
    la parte selezionata a `clipSetText` (sul suo thread): `previewTextCopy`, come "Seleziona
    tutto" (`previewTextAll`), è lo stesso codice per i tasti e per il menu del testo
    (`menuOpenText`, `MENU_TEXT`, voci `M_TEXT_COPY` e `M_TEXT_ALL`, con le scorciatoie scritte in
    `kShortcuts`); Ctrl+A ed Esc in `previewTextKey`,
    chiamato da `onKey` prima delle scorciatoie quando `PV.keys` e un testo è disegnato
    (`PV.textShown`). Un'altra voce toglie selezione e tastiera; lo stesso testo riletto le tiene
    (offset limitati alla lunghezza nuova). Il Markdown letto ha la sua strada per il punto, la
    parola, il paragrafo e la copia (sotto, "Markdown, selezione").
  - *Misurato* (1.0.0-beta.10, F12, RTX 5070 Ti, 2560×1392 a 175%, anteprima larga metà
    finestra; build di prima e di dopo sugli stessi file): decodifica di 256 KB a righe corte
    (UTF-8, con lettere accentate) da 0,7 a 0,4 ms, di 256 KB di un JS minimizzato su una riga da
    0,9 a 0,3 ms (niente seconda copia del testo); preparazione del frame col minimizzato a
    schermo 0,32 prima, 0,31–0,35 dopo; trascinando la selezione con lo scorrimento automatico
    0,43 ms (peggiore 0,60). Memoria privata con lo stesso file a schermo 85,7 MB prima, 84,6–85,6
    dopo (la selezione sono due interi); oggetti GDI 65 in tutte e due. Ctrl+A e Ctrl+C sul
    minimizzato: 262 144 caratteri, senza a capo dove la riga è spezzata a `kPvLineMax`.
- **Testo formattato** (JSON e JSONC, XML, Markdown, con `A.prevFormat`, opzione "Anteprima formattata";
  aspetto in DESIGN.md). Lo stesso testo, con due vettori in più in `PvRes`, fatti sul thread da
  un tokenizer dopo `pvText`, se intanto la richiesta non è stata superata (la richiesta porta
  `PvReq::format`): `pvJson` per le estensioni di
  `kJsonExt`, `pvXml` per quelle di `kXmlExt` (le tabelle accanto a `kTextExt`, e anche loro
  testo per `pvTextKind`: decide l'estensione, non il contenuto). I due tokenizer scrivono con
  `PvSynOut` (`mark` per gli intervalli, `lineOf` per la riga di un offset, `done` per ordinare
  i nodi); il resto (disegno, nodi, clic, selezione) non sa da quale formato vengono, tranne il
  tooltip (`PvRes::xml`: "Elemento").
  - *XML (`pvXml`):* un passaggio, senza validare. Tag, attributi e valori (anche su più righe;
    un valore senza la virgoletta finisce al primo `<`, che nell'XML non può contenere),
    commenti, CDATA, dichiarazioni (`<?…?>`, `<!…>` come un tag, senza nodo), entità. Una pila
    degli elementi aperti: un tag che chiude chiude il più vicino con lo stesso nome, e quelli
    aperti dentro e mai chiusi non diventano nodi; uno senza elemento aperto si colora e basta.
    Il nodo comincia nella riga del `<`; `PvNode::open` è il `>` del tag (o l'ultimo carattere
    della sua prima riga, se il tag va a capo: il testo di un nodo chiuso sta in una riga),
    `close` il `<` del tag che chiude. Gli a capo veri si contano a parte (`nlTo`, che avanza con
    gli offset), non nel ciclo come in `pvJson`, perché valori, commenti, CDATA e testo ne
    contengono. Le classi sono quelle del JSON con un altro nome (`SYN_TAG`, `SYN_ATTR`,
    `SYN_ENTITY`): i colori restano in un posto solo.
  - *Sintassi:* `PvRes::syn`, intervalli `(inizio << 3) | classe` in ordine, ognuno fino al
    successivo (non un byte per carattere); due vicini della stessa classe sono uno, gli spazi
    restano della classe di prima. `pvDrawRun` disegna un pezzo di riga a pezzi con `drawMono`,
    che ora riceve `tab0` (il testo prima, per le tabulazioni) e restituisce la larghezza.
    Vuoto: `C_TEXT` come prima.
  - *Nodi:* `PvRes::nodes` (`PvNode`: riga e offset delle due parentesi, voci dirette), solo per
    gli oggetti e gli array chiusi che contengono un a capo vero (non le righe spezzate a
    `kPvLineMax`), uno per riga (il primo che comincia), in ordine di riga. Uno non chiuso (file
    tagliato o sbagliato) non c'è. `PvNode::closed` lo cambia il thread UI; `PV.closed` tiene gli
    indici dei chiusi, così `pvShownLine` (la riga che si vede al posto di una nascosta: il nodo
    chiuso più esterno), `pvNextLine` e `pvHiddenBefore` (per la barra di scorrimento) guardano
    solo quelli. `pvEachRow` passa il nodo chiuso della riga (`cn`): una riga sola, poi la riga
    dopo il nodo; `pvRows`, `pvStepUp`/`pvStepDown` e `pvTextScroll` saltano le righe nascoste.
    `pvClosedRow` dà le tre parti della riga di un nodo chiuso, la stessa per disegno, clic
    (`pvTextHit`, `pvNodeHit`) e selezione; se la riga non ci sta in `PV.wrapW` taglia il testo
    prima della parentesi con "…" (`cut`, `cutW`, `ell`), così "… N voci" resta dentro. Nell'XML
    il tag che chiude può essere lui più largo del pannello: allora si taglia anche lui
    (`postCut`, `postW`, `ell2`) e i due tag si dividono lo spazio a metà, o il più corto resta
    intero e l'altro prende il resto. Misurato (2/12, F12, z-f-dev a 100%, anteprima in basso larga
    1880 px, un XML col nodo chiuso e i due tag di 340 caratteri tagliati, mouse mosso
    sull'anteprima): preparazione del frame 0,16 ms, peggiore 0,35; lavoro GPU 0,06 ms. Il testo
    comincia a `pvTextX`, dopo la colonna dei
    quadratini se ci sono nodi. Il clic sul quadratino passa prima della selezione
    (`previewTextDown`; in `previewTextDblClk` il secondo clic si ignora, come per i gruppi); l'hover
    da `previewNodeHover` (`WM_MOUSEMOVE`, e a ogni frame `hoverFollowList`, così segue il testo che
    scorre sotto il mouse fermo; F12 scorrendo `json_252k.json` col mouse sui quadratini, 30/11:
    preparazione del frame 0,16 ms, peggiore 0,24), in dissolvenza con `PV.nodeFade`; il tooltip `TIP_NODE` da
    `previewNodeTip`, con `PvRes` come proprietario (un altro contenuto non usa l'indice di prima).
    Un risultato dello stesso file (`same` in `onPreviewResult`) riprende i nodi chiusi per riga.
  - *Interruttore:* `previewFormatChanged` rifà la richiesta del file mostrato come una rilettura
    (`pvRequest(true)`: resta dov'era). Durante un caricamento la richiesta che aspetta un thread
    prende l'opzione nuova (`PvReq::format`); quella già sul thread si rifà (`pvRequest(false)`).
    JSON e XML hanno le stesse righe nei due modi, e `PV.top` vale per tutti e due; il Markdown
    letto scorre in pixel (`PV.mdY`) e il testo semplice a righe, quindi la posizione passa come il
    punto del file in cima (`pvTopOffset` → `PV.fmtAt`): all'arrivo `onPreviewResult` lo porta alla
    riga del testo semplice che lo contiene, o in `PV.mdAt`, che `drawPvMd` ritrova dopo
    l'impaginazione (la riga impaginata che lo contiene, col suo `s0`).
  - *Misurato* (1.0.0-beta.10, F12, RTX 5070 Ti, 2560×1392, finestra ingrandita, anteprima a
    destra; build di prima e di dopo sugli stessi file finti): exe di prova (MSVC) da 1 242 624 a
    1 260 032 byte (+17 KB, 1,4%); decodifica di un JSON da 10 KB 0,1 ms, da 252 KB (12 279
    righe, 805 voci) da 0,4 a 0,7–0,8 ms, sul thread; preparazione del frame col JSON da 252 KB a
    schermo scorrendo 0,15 ms prima, 0,16 dopo (peggiore 0,54 e 0,40); oggetti GDI 64 (picco 76)
    in tutte e due, USER 29 e 28. Memoria privata 75,5 MB prima e 72,9 dopo, working set 69,3 e
    61,8: la differenza è del rumore (le due finestre hanno avuto storie diverse). Stima, non
    misurata: per quel file circa 0,2 MB tra intervalli (4 byte l'uno) e nodi (24 byte l'uno),
    liberati cambiando voce.
  - *Misurato, XML* (1.0.0-beta.10, prompt 003, stesso PC, finestra ingrandita, anteprima a
    destra; build di prima e di dopo sugli stessi file finti di `prove\formattata-prova.py`):
    exe di prova (MSVC) da 1 261 568 a 1 267 200 byte (+5,5 KB, 0,4%). Decodifica (F12, lettura
    del testo e tokenizer) di un XML da 10 KB 0,0 ms prima e 0,1 dopo, da 251 KB (10 236 righe,
    2 275 nodi, 45 496 intervalli) 0,5 ms prima e 1,0 dopo, sul thread. Il tokenizer da solo
    (`pvXml` con `prove\formattata-tokenizer.py`, mediana di 21 giri): 0,02 ms
    sui 10 KB, 0,75 ms sui 251 KB, 0,74 su quello tagliato a 256 KB, 0,50 ms su un minimizzato
    di 93 KB (48 righe spezzate, nessun nodo); `pvJson` sui 252 KB dello stesso script 0,52 ms.
    Preparazione del frame col file da 251 KB a schermo scorrendo 0,19 ms prima, 0,23 dopo
    (peggiore 0,31 e 0,42: i pezzi colorati di ogni riga sono più `drawMono`). Memoria privata
    75,0 MB prima e 74,6 dopo, working set 64,5 e 63,0 (rumore); oggetti GDI 64 (picco 76) e
    USER 29 (picco 33) in tutte e due. Stima, non misurata: per quel file circa 0,23 MB tra
    intervalli e nodi.
  - *Markdown (`pvMd`, prompt 004; il disegno nel 005):* per le estensioni di `kMdExt`
    (`.md`, `.markdown`, tolte da `kTextExt`). Non usa `syn` e `nodes`: scrive `PvRes::md`, i
    blocchi in ordine (`MdBlock`: tipo, livello del titolo, livello di elenco e di citazione,
    spazio sopra, segno della voce), e `PvRes::mdRuns`, i pezzi di testo visibile di ogni
    blocco (`MdRun`: intervallo del file e stile `MS_*`). I segni (`#`, `**`, `` ` ``, `[](url)`,
    i `>`) restano fuori dai pezzi, quindi selezione e copia restano offset nel file; l'a capo
    dentro un paragrafo è un pezzo `MS_SOFT` (uno spazio), quello che resta `MS_HARD`. Due
    passaggi in `MdParse`: le righe vere (non quelle spezzate a `kPvLineMax`) in blocchi, con le
    regole di CommonMark semplificate (citazioni e elenchi come contenitori, righe "pigre",
    titoli `#` e sottolineati, codice recintato e rientrato, linee, tabelle, intestazione YAML
    come nel file, HTML a blocchi; prima si raccolgono le definizioni dei riferimenti); poi gli
    stili in linea di paragrafi e titoli, sulle righe unite: `\`, codice, `<indirizzo>`, link e
    immagini con una pila delle `[` (un'immagine dentro un link, come i badge, è l'una e
    l'altro), indirizzi scritti per intero, e `*` `_` `~` con le regole di CommonMark (chi apre e
    chi chiude, la regola del 3, `bottom` contro i testi pieni di segni, riportato dentro la pila
    quando la pila cala: senza, `_a* b_ *c*` lasciava `*c*` coi segni). I vettori di lavoro si
    riusano da un paragrafo all'altro. Le colonne del rientro vengono da due regole di CommonMark,
    `kMdTab` (la tabulazione arriva al multiplo di 4) e `kMdCode` (4 colonne oltre il contenitore
    sono un codice), in `mdIndent`, che con un limite fa anche `mdSkipCols`.
  - *Definizioni dei riferimenti:* si raccolgono riga per riga prima dei blocchi (`MdParse::defs`:
    un riferimento può venire prima), e una riga così può stare in un codice, nell'intestazione
    YAML o dentro un paragrafo, dove non vale. I blocchi segnano quelle vere (`found`, dove una
    definizione comincia un paragrafo): sono tra quelle raccolte, quindi se sono tante quante i link
    sono giusti; se no `pvMd` rilegge il file con quelle vere (i blocchi non dipendono dalle
    definizioni). Il costo raddoppia solo per i file con una definizione finta.
  - *Stili in linea e testi fatti apposta:* tre punti erano quadratici, con secondi sul thread
    (misurati il 30/11 col tokenizer da solo, 120–240 mila caratteri in un paragrafo):
    un'etichetta (`[testo][]`, `[etichetta]`) si confronta solo fino a `kMdLabelMax` (999)
    caratteri, come in CommonMark (`[` e `]` annidati con una definizione nel file: oltre 14 s,
    dopo 3,9 ms); dopo un link le `[` ancora aperte non fanno link, segnate con l'altezza della
    pila (`linkOff`) invece di rigirarla (`[[[…[a](b)[a](b)…`: 135 ms, dopo 2,0); le destinazioni
    (`dest`) di un paragrafo guardano in tutto al più `kMdDestScan` (16) caratteri per carattere
    del paragrafo, poi i link sono testo (`[a](` ripetuto: 9,0 s, dopo 7,0 ms; `[a](u (` ripetuto:
    1,2 s, dopo 3,9 ms). In un testo vero ogni destinazione si chiude presto: i file di
    `prove\formattata-prova.py` si leggono come prima, pezzo per pezzo (`--righe` delle due build).
    Il costo, misurato col tokenizer da solo (mediana di 21 giri, sei giri alternati delle due
    build): `md_252k.md` da 2,65 a 2,81 ms (+0,16, 6%), sul thread dell'anteprima. Il lavoro in più
    è poco (qualche confronto per `]` e per link); il resto viene da come il compilatore dispone
    `inl`: togliendo uno qualsiasi dei cambi il tempo torna quasi quello di prima, e `dest` divisa
    in due funzioni costava altri 0,1 ms. Tenuto da Zyruel il 30/11 (CLAUDE.md, principio 2),
    con questo motivo (confermato il 30/11): 0,16 ms su un thread, solo per i Markdown, contro
    secondi sul thread con i file fatti apposta.
  - *Tabelle (`MD_TABLE`):* una riga con `|` e sotto la riga `| --- |` con le stesse celle
    (`mdTableSep`, che dà l'allineamento di ogni colonna; `mdCells` divide una riga come GitHub:
    `|` ai lati facoltative, `\|` non divide). `tableRow` scrive per ogni colonna un pezzo vuoto
    `MS_CELL` con l'allineamento (`MS_LEFT`, `MS_CENTER`, `MS_RIGHT`) dove sta la `|` prima della
    cella, poi il contenuto con gli stili in linea (`inl` su una sola riga; `inCell` nasconde il
    `\` di `\|` anche nel codice); l'intestazione con `MS_BOLD`; tra due righe `MS_HARD`, e la riga
    `| --- |` resta fuori dai pezzi. Ogni riga ha le celle dell'intestazione (quelle che mancano
    vuote, quelle in più non scritte). La tabella finisce a una riga vuota o a un altro blocco
    (`starts`, ora in comune con `interrupts`, o una voce di elenco).
  - *Misurato, Markdown* (1.0.0-beta.10, prompt 004, tokenizer da solo con
    `prove\formattata-tokenizer.py`, mediana di 21 giri, file finti di `prove\formattata-prova.py`):
    0,11 ms su 10 KB, 2,8 ms su 252 KB (7 484 blocchi, 21 381 pezzi), 2,9 sul tagliato a 256 KB,
    3,1 ms su 170 KB pieni di segni senza chiusura (niente tempi quadratici); sulla stessa
    macchina `pvJson` 0,56 ms e `pvXml` 0,73 sui loro 252 KB. Più caro perché passa il testo più
    volte (0,74 ms i blocchi, il resto gli stili e i pezzi). Exe di prova (MSVC) da 1 267 200 a
    1 295 872 byte (+28 KB, 2,3%). Stima, non misurata: circa 0,4 MB tra blocchi (24 byte l'uno)
    e pezzi (12 byte) per il file da 252 KB.
  - *Markdown, disegno (`drawPvMd`, prompt 005):* `mdLayout` impagina sul thread UI tutto il
    documento in righe visive (`MdLine`: y, altezza, linea di base) fatte di pezzi (`MdPiece`: un
    tratto di `MdRun` con la x e il carattere), più un `MdBox` per blocco (righe, rientro, alto e
    basso). A capo sulle parole col carattere di ogni pezzo (`MS_SOFT` è uno spazio, `MS_HARD` va a
    capo); si rifà solo quando cambiano contenuto, larghezza o caratteri (`F.fontGen`). Il disegno
    cerca con due ricerche binarie la prima riga visibile e il primo blocco che finisce sotto il
    bordo alto (non quello della prima riga: il margine in fondo a un codice, o lo spazio della
    barra di una tabella, si vede anche con le righe del blocco tutte sopra), parte da lì e
    ritaglia il corpo (`clipBegin`). Lo
    scorrimento è in pixel (`PV.mdY`, `mdScroll`). I caratteri del Markdown (`FS`, `SF_*` in
    `text.cpp`: Semibold, corsivo, Semibold corsivo, titoli 1 e 2) si creano al primo uso e si
    liberano con `styleReset` quando l'anteprima passa ad altro; nell'atlante ogni glifo è alto
    quanto il suo carattere (`glyphRaster` con l'altezza), così i titoli non ingrandiscono gli
    altri. Il ciclo che manda a capo è `mdWrap` (pezzi di un intervallo di `MdRun` tra due x, una
    funzione per ogni riga), usato per i blocchi e per le celle. Misura e disegno passano da
    `mdAdv`: i caratteri di controllo (`monoBlank`) sono spazi anche fuori dal carattere
    dell'anteprima, e non si disegnano.
  - *Markdown, tabelle (`mdTableLayout`):* ogni riga della tabella è una `MdLine` coi pezzi di
    tutte le sue celle in ordine di file, così ricerca binaria, selezione, triplo clic (`brk`) e
    copia restano quelli dei blocchi; `MdPiece::y` porta la riga di testo dentro la cella (0 fuori
    dalle tabelle, e il disegno usa sempre `ly + p.y + ln.base`). Le colonne: per ogni cella la
    parola più lunga e il testo su una riga (con i margini del codice in linea, come `mdWrap`);
    larghe quanto il testo se la tabella ci sta, altrimenti tra le due misure in proporzione a
    quanto possono cedere; se non bastano neanche le parole, ognuna alla sua parola più lunga e la
    tabella scorre di lato (sotto, "Markdown, tabelle che scorrono"). Le x delle linee verticali in
    `PV.mdC` (`MdBox::c0`, `nc`), l'altezza di una riga di testo in `MdBox::sub` (dai caratteri
    usati in tutta la tabella). Il pezzo `MS_CELL` ha la x dell'inizio della cella: da lì contano le
    tabulazioni nel disegno, nel clic e nella selezione. Il mouse (`mdCellHit`) cerca la colonna
    tra le linee, poi la riga di testo più vicina, poi il carattere (`mdPieceHit`, lo stesso di
    `mdHit`); il doppio clic si ferma alla cella (un `MS_CELL` proprio sull'offset vuol dire la
    cella vuota solo se lo è: `a|b` a destra di "a" prende "a"); `mdCopy` mette `\t` per ogni
    `MS_CELL` tranne il primo di una riga. Due pezzi di codice
    di seguito (il `\` nascosto di `\|`) hanno un fondo solo: in `mdWrap` il secondo riprende il
    margine del primo. I vettori di lavoro (celle, righe, misure delle colonne: `MdTableWork`) si
    riusano da una tabella all'altra in `PV.mdTW` e si liberano con l'impaginazione quando
    l'anteprima passa a un altro contenuto (`pvSetResult`): `static`, terrebbero per sempre la
    capacità della tabella più grande vista.
  - *Markdown, tabelle che scorrono (prompt 007):* `mdTableLayout` scrive in `MdBox::sxMax`
    quanto la tabella è più larga della parte che si vede (dal rientro al bordo destro del testo;
    0 se ci sta) e in `MdBox::grid` dove finisce la griglia; sotto, `GAP_S` + `EDGE` per la barra.
    Lo scorrimento è in `PV.mdSX`, uno per blocco: `mdLayout` lo tiene e lo limita al massimo
    nuovo (cambio di larghezza), `onPreviewResult` lo svuota per un altro file; `mdSetX` lo
    sposta, sempre a pixel interi. Il disegno sposta i pezzi, la griglia e la selezione della
    tabella di `mdSx` (`ox` in `drawPvMd`) dentro un `clipBegin` suo (due draw call in più per
    tabella tagliata a schermo), salta i pezzi fuori dalla parte che si vede, poi rimette il
    ritaglio del corpo e disegna ombra e barra (`drawMdTableEdges`: l'ombra a strisce di 1 px
    con alfa crescente, perché non c'è una primitiva per le sfumature; la barra con
    `drawPanelScrollH`, `render.cpp`). Il mouse: `mdHit` porta la x dentro la parte che si vede e
    aggiunge lo scorrimento prima di `mdCellHit`; `mdTableAt` trova la tabella sotto il punto
    (ricerca binaria sui `MdBox`), `mdBarAt` la sua barra; la geometria del cursore è
    `panelThumb` (`render.cpp`), la stessa del disegno, attraverso `mdBar`. La tabella sotto il
    mouse è `PV.mdHot` (`previewTableHover`, da `WM_MOUSEMOVE` e dopo la rotellina), con la
    dissolvenza `PV.mdBarFade` aggiornata in `drawPreviewBody`; trascinando la selezione è quella
    della riga sotto il mouse (`mdLineTable`, in `pvDragCaret`, anche quando è il testo a scorrere
    sotto il mouse fermo, da `pvSelTick`). `WM_MOUSEHWHEEL` e Maiusc+`WM_MOUSEWHEEL` vanno a
    `previewHWheel` (frazioni dei touchpad sommate in `PV.hwheelAcc`); la barra si trascina con
    `PV.barDrag` (cattura del mouse, chiusa da `pvSelDragStop` come la selezione); `pvSelTick`
    fa scorrere di lato con `mdSelTickX`, con la velocità del verticale.
  - *Misurato, tabelle che scorrono* (prompt 007, build MSVC di prova, RTX 5070 Ti, 2560×1392 a
    175%, finestra ingrandita, anteprima larga circa 1290 px, pannello F12 aperto;
    `md_tabelle_larghe_252k.md` di `prove\formattata-prova.py`, 184 tabelle da 16 colonne, 7
    tagliate a schermo): exe di prova da 1 340 416 a 1 345 024 byte (+4,5 KB). Impaginazione 1,76
    ms dopo un cambio di larghezza (1,61 in un'altra finestra). Le tabelle che ci stanno non sono
    state rimisurate: il loro codice è lo stesso (l'impaginazione ha perso un ordinamento, il
    disegno un confronto per blocco). Preparazione del frame scorrendo di lato con la rotellina
    0,31–0,36 ms (peggiore 0,48), in verticale nella stessa finestra 0,24–0,32: lo scorrimento di
    lato non costa di più. Lavoro della GPU 0,09 ms. `WM_MOUSEHWHEEL` 0,31 ms il più lento.
    Registro senza voci nuove.
  - *Misurato, tabelle* (1.0.0-beta.10, sessione delle tabelle senza prompt; build MSVC di prova, RTX 5070 Ti,
    2560×1392 a 175%, file di `prove\formattata-prova.py`): exe di prova da 1 323 520 a 1 340 416
    byte (+16,5 KB, 1,3%). Tokenizer da solo (`prove\formattata-tokenizer.py`, mediana di 21
    giri): `md_tabelle_252k.md` (941 tabelle, 45 591 pezzi) 2,7 ms, come `md_252k.md` (2,7 ms).
    Nella finestra (F12): decodifica 3,1 ms; impaginazione la prima volta 2,96 ms (con i glifi),
    dopo un cambio di larghezza 1,56 ms (circa 10 400 righe di tabella); `md_252k.md`, senza
    tabelle, 0,92 ms dopo un cambio di larghezza (1,06 nella misura del prompt 006: niente
    peggioramento da `mdWrap`). Preparazione del frame scorrendo con la rotellina tra le tabelle
    0,13–0,20 ms; registro senza voci nuove.
  - *Misurato, disegno del Markdown* (prompt 005, build MSVC di prova, monitor a 175%,
    `md_252k.md` di `prove\formattata-prova.py`): impaginazione 1,31 ms; preparazione del frame
    scorrendo 0,15–0,16 ms (peggiore 0,29–0,36), come il testo semplice; oggetti GDI 69 (picco 76–77)
    con il `.md` aperto, 64 dopo su un altro file (i caratteri si liberano). L'atlante dei glifi
    "svuotato 0 volte" (riga nuova in F12, con l'impaginazione) non valeva: la riga stampava il
    numero con `%d` su un double e diceva sempre 0. Rifatta il 29/11 con la riga corretta, build
    MSVC di prova, schermo a 100% (non a 175%, da rifare lì: `prove\da-verificare.md`), una
    finestra nuova: `md_252k.md` fatto scorrere per 400 scatti, poi `md_10k.md`,
    `md_tabelle_252k.md` e `md_tabelle_larghe_252k.md`: svuotato 0 volte; impaginazione di
    `md_252k.md` 2,22 ms la prima volta (coi glifi da rasterizzare), oggetti GDI 68.
  - *Markdown, selezione (prompt 006):* resta due offset in `PvRes::text`, come nel testo
    semplice. `mdLayout` scrive in ogni `MdLine` dove comincia e finisce nel file il testo che si
    vede (`s0`, `s1`; una riga vuota dove sta: l'a capo del codice, o il pezzo vuoto che il
    tokenizer ora dà a una linea) e se finisce con un a capo vero (`brk`: `MS_HARD` o la fine del
    blocco) e non perché il testo va a capo da solo. Gli offset delle righe crescono: copia e
    disegno trovano la prima riga con una ricerca binaria. `mdHit` porta il punto all'offset (la
    riga con una ricerca binaria sulle y, nel vuoto tra due righe la più vicina; poi i pezzi, che
    i segni nascosti non hanno; `under` per il carattere sotto il mouse del doppio clic);
    `mdSelectWord` allarga la parola sui pezzi del blocco (`MdRun`) attraversando i segni nascosti
    ma non `MS_SOFT` e `MS_HARD`; `mdSelectPara` va fino ai `brk`; `mdCopy` mette i pezzi com'è nel
    file, `MS_SOFT` come spazio e `\r\n` dopo una riga `brk` se la selezione va oltre il suo `s1`.
    `pvTextHit`, `previewTextDown`, `previewTextDblClk`, `pvSelTick` (scorrimento in pixel con
    `mdScroll`, a righe di testo normale come la rotellina) e `previewTextCopy` scelgono con
    `pvIsMd`. Il disegno (`lineSel` in `drawPvMd`) fa un rettangolo per riga, dal primo
    all'ultimo punto selezionato (i margini del codice in linea e i segni nascosti in mezzo non
    lasciano buchi), alto fino alla riga dopo dello stesso blocco; prima il fondo del codice in
    linea, poi la selezione, poi i glifi. L'a capo largo uno spazio si disegna con la stessa
    condizione con cui si copia (`brk`, `s1`): quello che si vede è quello che si copia.
    In F12 "anteprima: copia del testo (UI)", coi caratteri: il testo da copiare (`mdCopy`, o il
    pezzo del testo semplice) e la partenza del thread degli appunti (`clipSetText`). Misurato
    (30/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%, finestra ingrandita 2560×1392, Ctrl+A e tre volte
    Ctrl+C): `md_252k.md` (249 KB, 194.403 caratteri) 0,23–0,34 ms; `md_tabelle_252k.md` (247 KB,
    174.968 caratteri, negli appunti con 10.340 tabulazioni) 0,45–0,53 ms. È anche il messaggio più
    lento (`WM_KEYDOWN`, 0,34 e 0,53 ms). La scrittura negli appunti, sul suo thread, non è misurata.
  - *Misurato, Markdown intero* (prompt 006, build MSVC di prova, RTX 5070 Ti, 2560×1392 a 175%,
    finestra ingrandita, anteprima a destra, `md_252k.md`; la build del 005 compilata a parte per
    il confronto): exe di prova da 1 267 200 byte prima del 004 a 1 315 328 dopo il 005 e
    1 323 520 dopo il 006 (+56 KB in tutto, 4,4%; la selezione +8 KB). Decodifica (F12, lettura e
    tokenizer, sul thread) 3,2–3,7 ms, contro 0,4 dello stesso file come testo semplice.
    Impaginazione: la prima 2,4–2,7 ms, perché comprende la rasterizzazione dei glifi dei caratteri
    nuovi; dopo un cambio di larghezza 1,06 ms, contro 0,98 della build del 005 nella stessa prova
    (le tre informazioni in più per riga). Preparazione del frame scorrendo con la rotellina 0,18 ms
    (peggiore 0,45), build del 005 0,19 (0,44); con tutto selezionato 0,19 (peggiore 0,34);
    trascinando la selezione con lo scorrimento automatico 0,16 (peggiore 0,45). Memoria privata
    in finestre nuove (`prove\memoria.ps1`, il file selezionato all'avvio): 88,1 MB col Markdown
    letto, 75,8 con lo stesso file come testo semplice, 84,1 col Markdown da 10 KB, 83,9 con
    l'anteprima di una cartella. Della differenza 8,4–9,1 MB erano memoria GPU condivisa (8,0 MB
    col testo semplice, 16,4–17,1 col Markdown e con la cartella), che veniva dal ritaglio del
    corpo, non dal Markdown: non c'è più (vedi "Avvio, finestra e rendering", il buffer di
    vertici); il resto, circa 4 MB tra il file da 10 KB e quello da 252 KB, cresce col file. Nella stessa prova build del 005 e del 006: 85,9 e 85,7 MB. Oggetti
    GDI 68 col `.md` aperto, 64 dopo su un altro file; atlante dei glifi "svuotato 0 volte", una
    lettura che non valeva (vedi la misura del disegno qui sopra, rifatta il 29/11). Stima,
    non misurata: la selezione aggiunge 12 byte per riga visiva (`s0`, `s1`, `brk`).
- **Cartelle:** il contenuto ordinato come la lista, al massimo `kPvDirMax` (5000) voci o
  `PREVIEW_DIR_READ` (300 ms, `theme.h`) di lettura. Il `Listing` letto passa alla **lista
  dell'anteprima** (`PV.pane`, un `ListPane`),
  che è una seconda lista vera (sotto).
- **La lista dell'anteprima: lo stato scambiato.** Tutto il codice della lista (geometria
  delle voci, disegno, selezione, rettangolo, menu, comandi, trascinamento, rinomina, tastiera)
  lavora sui campi di `App` (`A.cur`, `A.view`, `A.sel`, la geometria). Come le schede
  (`TabState`), l'anteprima tiene i suoi in un `ListPane` e li **scambia** con quelli di `App`
  per la durata di un `PaneScope` (`paneSwap`, O(1): vettori e stringhe si scambiano). Così
  `drawListItems`, `layoutItems`, `itemAt`, `menuOpen`, `mqPress`, `dragPrepare`, `beginRename`,
  `onKey`… valgono anche per l'anteprima senza saperlo.
  - *Regola:* fuori da un `PaneScope` `App` è sempre la lista principale. Quello che riguarda
    solo lei (`navigate`, `requestRefresh`, `layout`) chiesto da dentro uno scope non si fa lì:
    `navigate` mette il lavoro in `g_paneAfter`, eseguito all'uscita dallo scope (e aprire una
    cartella o uno zip dell'anteprima diventa `tabNew` in background: nell'anteprima non si
    scende); `requestRefresh` e F5 rileggono l'anteprima (`previewRefresh`).
  - *Gli stati che durano oltre un messaggio* ricordano a chi appartengono e rientrano nello
    scope quando riprendono: menu (`PopupMenu::preview`, `forPath`: se intanto la cartella è
    cambiata non si esegue, tranne il menu della vista, che è del pannello), rettangolo (`MQ.preview`), trascinamento (`DD.preview`, e
    `DD.targetPreview` per la destinazione), tooltip (`T.preview`), rinomina e nuova cartella
    (`onFsDone` guarda in quale cartella è successo: `PV.selectAfter`, `PV.renameAfter`), menu
    della shell (`onShellMenu`, Aggiorna e Rinomina).
  - *Perché così:* passare la lista come parametro a ogni funzione avrebbe toccato centinaia di
    righe in una dozzina di moduli, col rischio di rompere la lista; lo scambio riusa ogni riga
    (principio 4) e il costo è di un paio di scambi per frame.
  - *Cicli modali:* niente che pompi messaggi gira dentro uno scope. Il trascinamento prepara
    l'oggetto nello scope (`dragPrepare`) e chiama `SHDoDragDrop` dopo averlo chiuso: nel ciclo
    arrivano timer, risultati dell'anteprima e la molla delle schede, che devono trovare `App`
    com'è sempre. Per sicurezza `render`, `layout`, `tabActivate` e `onPreviewResult` dentro uno
    scope rimandano all'uscita (in una prova di sviluppo il disegno nel ciclo, con lo stato
    scambiato, cancellava il `Listing` della lista principale).
  - *Disegno:* `pvPaneLayout` calcola la geometria nello scope (`layoutItems(!A.prevBottom, …)`:
    in Dettagli niente Destinazione, perché i collegamenti dell'anteprima non si leggono, e a
    destra nemmeno Data), poi `drawListItems` disegna dentro un **ritaglio**
    (`clipBegin`/`clipEnd` in `gfx.cpp`: uno stato del rasterizzatore con lo scissor, due draw call
    in più) perché le voci che scorrono, in Elenco anche in orizzontale, non sconfinino.
  - *Tastiera:* `PV.keys` (clic nel pannello, Tab). `onKey` apre lo scope tranne che per i tasti
    della finestra (schede, cronologia, pannelli, Vai a, annulla, F12); `onChar` scrive nel filtro
    di chi ha la tastiera. Il campo del filtro (`fltX`, `fltW`, la ×, `fltLayout`, `fltFieldAt`),
    la sua misura per F12 (`filterMs`) e i contatori della barra (`ViewCounts`, `viewDirs`) sono
    nello stato scambiato, e `drawBarFilter` (`render.cpp`) lo disegna per la lista e, nello
    scope, per l'anteprima.
  - *Aggiornamento:* un secondo osservatore (`previewWatch` in `watch.cpp`, messaggio
    `WM_APP_PVCHANGED`, timer 17 per raggruppare le notifiche) segue la cartella mostrata, solo
    sulle unità locali e non dentro uno zip (lo dice `zipLen` del `Listing`, non il nome: una vera
    cartella "Backup.zip" si osserva); in rete si rilegge dopo le operazioni di [z]f
    (`onFileJob`, anche annulla e ripeti, `onFsDone`) e dopo i comandi della shell e i rilasci
    passati a lei (`onShellMenu` con `SmRes::invoked`, `onShellDrop`). Un osservatore perso
    (`WATCH_LOST`) non riparte da solo, come quello della lista: su un file system che lo perde
    subito rileggerebbe ogni `WATCH_BATCH`; riparte con un'altra cartella o con F5, dato
    nell'anteprima o nella lista (`refreshNow`: F5 è "rileggi tutto"). `pvPaneSet`
    rilegge con lo stesso codice della ricarica della lista (`listReload`, nel suo PaneScope):
    selezione per nome, cursore, scorrimento, filtro e la rinomina in corso. `previewRefresh` non
    supera una richiesta in corso: se il cursore è già su un'altra voce non fa niente (rifare la
    richiesta di un'immagine grande la annullerebbe a ogni notifica), e se una rilettura è ancora in
    corso la prossima parte quando arriva (`PV.refreshGen`, `PV.refreshAgain`), come
    `refreshAgain` della lista. Il trascinamento premuto nell'anteprima confronta il percorso della
    cartella, non il `Listing`: una rilettura della stessa cartella non lo ferma. F12 mostra
    l'osservatore ("anteprima: aggiornamento automatico", notifiche e riletture) e l'ultima
    rilettura, dalla prima notifica al risultato applicato; una notifica a cui `previewRefresh` non
    dà seguito (cursore già altrove) si dimentica, così la rilettura dopo non si misura da lì.
    *Misurato* (1.0.0-beta.8, cartella locale di 34 file, file creati da fuori uno alla volta):
    ultima rilettura 58–71 ms, di cui 50 il raggruppamento `WATCH_BATCH` e 0,1–0,2 la lettura sul
    thread; il resto è il timer e il frame. Come la ricarica della lista (62 ms nella stessa prova).
  - *Misurato* (F12, "anteprima: voci di una cartella"; RTX 5070 Ti, 2560×1392 a 175%): lista in
    Icone medie e anteprima in Icone grandi insieme, frame 0,12 ms (peggiore 0,24 scorrendo
    l'anteprima mentre arrivano le icone), voci dell'anteprima 0,01 ms. Avvio (`prove\avvio.bat`,
    4 giri alternati da 5 con la 1.0.0-beta.6, anteprima aperta): contenuto visibile in mediana a
    78 ms contro 77, prima icona a 105 contro 104, primo fuoco 11 contro 12: invariato.
- **Tutto il resto** e le unità: l'icona grande della shell (`pvBigIcon`) e le righe del tooltip.
  I file solo online non si leggono.
- **Thread:** lettura e decodifica su un thread per richiesta, con un contatore di generazione. Un
  thread alla volta: delle richieste in attesa vale solo l'ultima, quindi tenendo premuta una
  freccia non si accoda niente; dopo `PREVIEW_SLOW` (300 ms) una lettura lenta, per esempio in
  rete, non trattiene la successiva, che parte su un altro thread. WIC si carica solo alla prima
  immagine, sul thread. Sul thread dell'interfaccia resta solo la texture, una per immagine, grande
  al massimo quanto il pannello.
- F12 mostra lettura, decodifica e texture dell'ultima anteprima.
- **Posizione: a destra o in basso** (`A.prevBottom`). `layout` calcola una volta il rettangolo del
  pannello (`prevX`, `prevY`, `prevW`, `prevH`; `prevW` 0 se non si vede, in tutte e due le
  posizioni) e `footY`, il fondo della barra di stato della lista (la finestra, o l'inizio
  dell'anteprima in basso). Il resto chiede a loro: `inPreview` per i punti nel pannello,
  `barTop`/`inBar` per la barra in fondo della lista di `App` (quella principale a `footY`, nel
  `PaneScope` la banda dell'anteprima in fondo alla finestra), `inListFoot` per barra dei tempi e di
  stato; `pvGeom` e `pvPaneLayout` partono dal rettangolo. Il bordo è lo stesso `EDGE_PREVIEW`:
  `edgeVertical` dice se si trascina in verticale (cursore ↕), `colChosen` dà `prevHeight` o
  `prevWidth`, ognuna salvata a parte. In basso il pannello riempie il suo fondo di `C_BG`: le
  voci della lista non sono ritagliate, e una cella di Icone che scorre oltre la barra di stato
  verrebbe vista sotto.
  - *Perché un rettangolo:* prima la posizione era scritta in una ventina di punti come
    `x >= A.listR` e `G.h - A.statusH`; ora è in `layout`, e una terza posizione toccherebbe solo lì.
  - *La scelta:* `CH_PREVIEW_POS` (˅ accanto a ◨, `chrome.cpp`) apre `menuOpenPreview`; le
    voci, il selettore delle opzioni e Alt+Shift+P (`M_PREVIEW_SWAP`, che alterna le due
    posizioni) chiamano `previewPlace`, che salva e rifà il layout.
  - *Misurato* (F12; RTX 5070 Ti, 2560×1392 a 175%, anteprima in basso in Icone medie scorrendo
    una cartella da 2000 file): frame 0,12 ms (peggiore 0,28), voci dell'anteprima 0,02 ms
    (peggiore 0,07): come a destra.

**Perché così.** Leggere l'inizio di un file solo online lo scarica: provato con
`prove\online-prova.cpp` in una cartella di segnaposto (anteprima aperta e cursore su ogni voce,
tooltip su un JPEG), nessun file scaricato.

**Misurato:**

- una foto da 24 MP in 13–15 ms, un PNG 4000×3000 in 11 ms; 256 KB di UTF-8 in 1,5 ms; una
  cartella di 3.001 voci in 2 ms;
- creazione di WIC 1,8 ms; il codec WebP la prima volta 80 ms;
- frame con il pannello aperto su un testo lungo 0,11 ms; texture di un'immagine 0,08 ms.

## Dimensione delle cartelle

**Come funziona** (`dirsize.cpp`; opzione "Dimensione delle cartelle nella colonna",
`dimensione_cartelle`).

- Un thread somma i file sotto una cartella senza seguire junction e collegamenti, come Explorer.
  Parte dopo il primo frame.
- Il tooltip lo chiede subito (`DS_TIP`): il totale si aggiorna ogni
  `DS_PROGRESS` (100 ms, `theme.h`) mentre cresce, e si ferma se il mouse va altrove.
- La colonna Dimensione conta in background, con priorità di I/O bassa, le sottocartelle della
  cartella aperta nell'ordine della vista; con il filtro o i gruppi per Dimensione, dopo di loro,
  anche quelle che la vista non mostra perché non ancora contate (filtro per colonna, sopra). Il thread UI tiene gli indici delle voci e passa al
  thread i percorsi a pezzi di `kDsChunk` (256): finito un pezzo, il thread lo dice con
  `WM_APP_DIRSIZE` e `dirSizeRefill` gli dà il successivo. I percorsi tutti insieme erano 8 MB in
  WinSxS.
- I risultati restano in memoria per `DS_FRESH` (un minuto), con le sottocartelle dirette, così
  entrando ci sono già; una copia, uno spostamento, un'eliminazione o una ricarica li dimenticano
  prima.
- La cache ha per chiave un hash a 64 bit del percorso in minuscolo (`dsHash`), non il percorso:
  circa 100–150 byte a voce invece di 350. Due percorsi con lo stesso hash si confonderebbero, con una
  probabilità di circa 3·10⁻¹⁰ su 100.000 cartelle. Oltre `kDsCacheMax` (50.000) voci il thread,
  quando non ha altro da fare, toglie le scadute (`dsTrim`, al massimo ogni `DS_TRIM_EVERY`, 15 s), tranne le
  sottocartelle della cartella aperta, che la colonna mostra. Lo fa a blocchi di bucket, quindi il
  thread UI non aspetta il lock più di un blocco.
- Le unità di rete e ottiche (`slowPath`) si contano solo a richiesta (tooltip).

**Misurato:** tutto C:\ (18 cartelle) in 14,4 s sul thread, con i frame a 0,12 ms (peggiore
0,35). WinSxS (30.734 cartelle): contate in 6 s, 41.000 voci in cache, da 4 a 6 MB (con i
percorsi come chiave e in coda erano circa 24). La pulizia, provata con soglie più basse, ha
tolto 2.842 voci su 10.266 in 0,6 ms, con il lock tenuto al massimo 0,17 ms per blocco.

## Barra laterale

**Come funziona** (`sidebar.cpp`; aspetto e menu in `DESIGN.md`, "Barra laterale").

- **All'avvio**, `sideFastThread` (solo kernel32) legge i file di [z]f (vedi "File di [z]f e
  impostazioni") e le lettere delle unità, così il primo frame mostra già la barra. Nomi
  localizzati ("Documenti"), etichette e spazio libero arrivano dopo il primo frame, in due tempi:
  - `sideThread` legge le voci locali: unità fisse, rimovibili e RAM e i preferiti su di esse;
  - `sideSlowThread` legge le voci lente secondo `slowPath` (unità di rete e ottiche, percorsi di
    rete e preferiti su di loro), una voce alla volta, consegnata appena pronta e abbinata per
    percorso e tipo alle voci attuali. Ne gira uno alla volta: le richieste arrivate intanto ne
    fanno uno alla fine. Intanto queste voci hanno il nome generico o i valori della lettura
    precedente; una lettura che fallisce (disco tolto, server spento) li azzera, come un'unità
    vuota. I nomi dei preferiti cambiati si salvano una volta, a fine giro.
- **Voci non raggiungibili** (`SideItem::offErr`, `sideOff`, `sideNetResult`): l'errore di
  Windows dell'ultima lettura di una voce di rete. Lo scrivono `volumeRead` (una radice di rete che
  non si legge, per qualunque motivo; per un percorso di rete il percorso intero, che su una
  condivisione dice la cartella stessa (un collegamento DFS, un accesso negato lì), e la radice del
  volume (`volumeOf`) solo se Windows risponde 144, `ERROR_DIR_NOT_ROOT`: provato il 2/12,
  `C:\Users\` lo dà, e la voce aveva il glifo su un percorso che si apre; `\\localhost\C$\Users\`
  invece riesce) e, per i preferiti di rete, `sideSlowThread` con un
  `GetFileAttributesW` prima del nome dalla shell, solo per gli errori di `netBlocked` (rete che
  non risponde, credenziali rifiutate): una cartella sparita o un accesso negato non dicono niente
  della condivisione. Un preferito su un'unità trovata non raggiungibile nello stesso giro non
  aspetta di nuovo la rete. Lo scrive anche ogni navigazione e ogni rilettura (`onListing` →
  `sideNetResult`): fallita con `netBlocked`, segna le voci che contengono la cartella e i preferiti
  lì dentro; riuscita, rimette a posto le voci che la contengono e i preferiti sulla stessa unità o
  condivisione (`sameShare`, solo testo con `volumeOf`); un altro errore non cambia niente. L'avviso
  non serve (`listErrNotice`) se una voce che contiene la cartella, con la sezione aperta e la riga
  tutta nella parte scorsa della barra (`sideRowShown`), spiega l'errore: mostra ora proprio questo
  errore di rete, o è su una lettera che non c'è. Ogni stato ha l'ora in cui lo si è saputo
  (`SideItem::offAt`, `sideOffSet`): una lettura delle voci lente partita prima di una navigazione
  non lo cambia più (`offCopy`), perché una chiamata partita a server spento può tornare con
  l'errore 20–45 s dopo, quando il server è già tornato.
  67 (`ERROR_BAD_NET_NAME`) è anche una condivisione scritta male su un server acceso: resta in
  `netDown` (la voce prende il glifo), ma avviso e tooltip dicono "condivisione non trovata". `sideOff` (solo memoria, a ogni frame)
  aggiunge i preferiti su una voce non raggiungibile o su una lettera che non c'è
  (`ERROR_DEV_NOT_EXIST`). Nessuna lettura in più sul thread UI. Provato (29/11): un percorso di
  rete con il server che risponde e rifiuta l'accesso dà 1326 (`ERROR_LOGON_FAILURE`) in circa 2 s,
  non un errore di rete; lo stesso percorso da PowerShell dava 3 (`ERROR_PATH_NOT_FOUND`).
  Misurato (29/11, F12 "barra laterale: rete e ottiche"): con un preferito su un server che non
  esiste e un percorso di rete che rifiuta l'accesso il giro dura 21 040 ms, quasi tutti
  dell'attesa di Windows sul server che non c'è, che c'era già prima (la chiedeva il nome dalla
  shell, che ora per una voce non raggiungibile si salta). Su una condivisione raggiungibile il
  `GetFileAttributesW` in più per preferito non è misurato (nessuna sul PC di prova).
- **Ricollegare** (il glifo o il menu della voce, `sideReconnect` → `netThread`, `NET_RECONNECT`):
  `WNetAddConnection3W` con `CONNECT_INTERACTIVE`, così se le credenziali mancano o sono sbagliate
  Windows le chiede con la sua finestra (documentazione Microsoft, `WNetAddConnection3W`); con
  `CONNECT_PROMPT` le offre anche se ne ha di salvate, solo quando l'errore era di credenziali (per un
  server spento sarebbe una finestra inutile). La condivisione viene da `sideNetTarget`: quella
  dell'unità (`SideItem::unc`, con la lettera) o del percorso (`volumeOf`). Per una lettera prima
  si ricollega la lettera; se Windows la dà per già assegnata, la sola condivisione (da verificare
  su un'unità vera). `WNetRestoreSingleConnectionW`, che Explorer usa, non ha una pagina nella
  documentazione: non si usa. Riuscito: `sideNetResult(…, 0)` toglie subito il glifo, `sideLoad`
  rilegge spazio e voci, e la voce si apre solo se si è ancora nella scheda e nella cartella del
  clic (`hereNow` alla partenza, `stillAt` all'esito, in `tabs.cpp`: le usano anche gli zip in uno
  zip), altrimenti un avviso. Durante un caricamento `hereNow` ricorda anche la cartella che si sta
  aprendo (`A.loadPath`): si è ancora lì finché quel caricamento è in corso, o se fallisce e si
  resta nella cartella di prima; non se riesce. Il clic sul preferito di una rete spenta resta
  appeso 20–45 s, e "Ricollega…" riuscito intanto apre la voce invece di dare solo l'avviso. Senza animazioni l'anello non ha il giro minimo: nessun frame lo
  toglierebbe allo scadere. In F12 "Ricollega (dal clic, thread)": dal clic all'arrivo dell'esito,
  finestra delle credenziali compresa, poi l'esito sul thread UI (`onNetDone`) e il codice di
  Windows. Misurato (30/11/2026, z-f-dev MSVC, RTX 5070 Ti, 175%): `\\127.0.0.1\nonesiste`
  (codice 67) 3,5–17 ms, una volta 2.077 ms (la prima della sessione, nell'attesa di Windows sul
  thread); un server che non c'è (`\\192.0.2.1\prova`, codice 67) 42.105 ms; l'esito sul thread UI
  0,01 ms. Riuscito non misurato: sul PC di prova non c'è una condivisione che si possa staccare e
  riattaccare. "Elimina percorso di rete"
  manda nel Cestino la sua cartella in Network Shortcuts (`netPlacesDir`) con `recyclePaths`, quindi
  si annulla con Ctrl+Z; alla fine del lavoro `onFileJob` rilegge la barra, e così dopo Ctrl+Z e
  Ctrl+Y di un elemento in Network Shortcuts. Senza Cestino la shell lo elimina per sempre (dopo la
  sua conferma, `FOF_WANTNUKEWARNING`): `runRecycle` non ha niente da annullare e l'avviso lo dice.
- **Menu e tooltip delle voci:** il "togli" di una voce (etichetta, comando, se si può ora) è in
  `sideRemove`, per i due menu, il tooltip del glifo e il menu di un'unità nella lista di Questo
  PC; "Disconnetti" e "Connetti unità di rete…"
  sono spente con `g_netBusy`, come "Ricollega…" (`netStart` le rifiuterebbe senza dirlo). Il menu
  ricorda la voce (`PopupMenu::side`) e all'esecuzione la ritrova per percorso e tipo (`sideFind`,
  `sideSame`): una rilettura a menu aperto (`WM_DEVICECHANGE`, la fine di un'operazione di rete)
  sposta gli indici, e "Disconnetti" andrebbe all'unità che ha preso il posto. Il glifo di un
  preferito si cerca dove è disegnato in quell'istante (`favTrashIn`: quanto è entrato il cestino),
  anche durante la dissolvenza.
- **Niente "inserire un disco":** i due thread della barra (`sideThread`, `sideSlowThread`) hanno
  `SEM_FAILCRITICALERRORS` per tutto il thread (`sideNoDiskBox`), non solo per lo spazio: anche il
  nome dalla shell e l'occhiata ai preferiti su un'unità ottica o un lettore di schede vuoto
  potrebbero mostrare la finestra di sistema (documentazione Microsoft, `SetErrorMode`; non provato:
  sul PC di prova non ci sono unità ottiche).
- **Quando si rilegge:** quando si collega o scollega un'unità e quando si torna su [z]f (al
  massimo ogni `SIDE_RELOAD`, 5 s). Un'unità ottica si rilegge solo all'avvio e a
  `WM_DEVICECHANGE` (disco inserito o tolto).
- **Unità di rete:** il nome viene da `SHGetFileInfo` (quello della condivisione o dato
  dall'utente), `\\server\condivisione` da `WNetGetConnection`. mpr.dll si carica solo se c'è
  un'unità di rete o la si usa.
- **Percorsi di rete** di Windows (quelli di "Aggiungi un percorso di rete"): cartelle in
  `%APPDATA%\Microsoft\Windows\Network Shortcuts` con un `target.lnk`, letto dal nostro lettore
  (`netPlacesRead` in `lnk.cpp`, niente shell né rete), anche nella lettura veloce dell'avvio.
  Stanno in `A.drives` con `SideItem::place`, quindi anche in "Questo PC" nella lista, nel menu
  "›" di Questo PC e in "Vai a". Lo spazio lo legge `sideSlowThread`. Il menu di Windows di una di
  queste voci si chiede alla cartella che la contiene (`\\server`), perché Questo PC non sa
  interpretare un percorso intero.
- **Connettere** un'unità di rete apre il dialogo di Windows su un thread, con la finestra di [z]f
  come proprietaria, e poi apre l'unità. **Disconnettere** gira su un thread e non forza: con file
  aperti lo dice. Se la cartella aperta è sull'unità da disconnettere si passa prima a "Questo
  PC", perché il watcher la tiene aperta.
- **Aggiungere un percorso di rete** apre la procedura di Windows ("Aggiunta guidata risorse di
  rete") con il comando che usa Explorer, letto da dove lo legge Explorer:
  `CommandStore\shell\Windows.AddNetworkLocation\command` in HKLM (oggi
  `rundll32 shwebsvc.dll,AddNetPlaceRunDll`). Un thread avvia il processo e aspetta che finisca,
  poi la barra laterale si rilegge (`sideLoad`): la procedura non dice se ha creato qualcosa, e il
  percorso nuovo è una cartella in più in `Network Shortcuts`.
- **Proprietà di Questo PC** apre Impostazioni › Sistema › Informazioni (`ms-settings:about`) su
  un thread.
- **Preferiti** in `%APPDATA%\z-f\preferiti.txt`: una riga per preferito, con il nome mostrato dopo
  un tab (facoltativo; per una cartella è la copia del nome di Windows, che serve alle unità lente,
  e la riscrittura lo rifà: non è un soprannome da scrivere a mano, scelta di Zyruel del 2/12/2026)
  e, per un file, un altro tab e `file`
  (`percorso\t\tfile` se il nome è quello del file). Una riga senza il terzo campo è una cartella,
  così i file di prima si leggono come prima.
- **File tra i preferiti** (`SideItem::file`): che è un file lo dice `preferiti.txt`, così il primo
  frame ha l'icona giusta senza il disco; `sideThread` (voci locali) e `sideSlowThread` (rete e
  ottiche) lo correggono con `GetFileAttributesW`, che il secondo faceva già e il primo fa ora per
  ogni preferito locale, e il file si risalva se cambia (una riga scritta a mano, un file diventato
  cartella). Gli attributi letti restano in `SideItem::attr` (non si salvano) per l'icona. Uno zip è
  un file già dal nome (`readFavFile`, `favToggle`: anche Ctrl+D con lo zip aperto), perché
  `sideSlowStart` non tocca gli zip e su una rete nessuno lo correggerebbe. Un file tiene il suo
  nome: quello della shell perderebbe l'estensione secondo Explorer. `favPlain` distingue i file
  che si aprono con la loro app da uno zip, che si apre come una cartella (anche in una nuova scheda
  e in "Vai a"), guardando solo il nome. `sideOpen` è l'apertura di ogni voce della barra (clic, menu, clic centrale,
  Ctrl+clic): la cartella del file in una nuova scheda con `linkReveal`; il file con
  `favOpenThread`, che prima ne legge gli attributi e poi chiama la shell (`shellOpenNow`, la
  stessa chiamata del doppio clic), e consegna l'esito (`WM_APP_FAVOPEN`): un errore va a
  `listErrNotice` come per una cartella (il glifo della voce se la rete non risponde, altrimenti
  l'avviso, per esempio "Percorso non trovato"); un file dentro uno zip (solo da una riga scritta a
  mano) non c'è sul disco e finisce lì, senza la shell; riuscito toglie il glifo (`sideNetResult`);
  se intanto è diventato una cartella la corregge e la apre, se la scheda è ancora dov'era
  (`hereNow`/`stillAt`), altrimenti lo dice con un avviso. Un secondo clic sullo stesso file mentre il primo aspetta non lo riapre
  (`g_favPending`, un'apertura per file); "Ricollega…" riuscito lo riapre comunque, e l'apertura
  di prima diventa superata già al clic su "Ricollega…" (`favOpenSupersede`: la rete torna proprio
  con la ricollegatura, e l'attesa vecchia finirebbe prima che parta la nuova; `FavOpen::stale`,
  condiviso con la sua voce di `g_favPending`). Un clic sulla voce durante la ricollegatura apre
  lui, e l'esito di "Ricollega…" non riapre: se è ancora in corso (`favOpenLive`), e se ha già
  finito senza errore (`g_favOpenedInReconnect`, i file aperti da un clic tra `sideReconnect` e
  `onNetDone`; prima vedeva solo quelle in corso, e il file si apriva due volte). Ogni apertura in
  corso dentro la condivisione ricollegata (da "Ricollega…" sul file, sull'unità o sul percorso di
  rete; dentro con la regola dell'anello, `sideNetTarget` del preferito, che porta `G:\…` alla sua
  condivisione, o con `sameShare` se il preferito non c'è più) è segnata (`FavPending::reconnected`):
  il suo `GetFileAttributes` può essere partito prima della connessione, e se torna con un errore di
  rete (`netDown`) `onFavOpen` riprova con `favOpenStart(path, true)` invece di dirlo (un tentativo
  solo: quello nuovo non è segnato). Il file si apre anche se intanto la
  scheda è andata altrove: un'app non porta via dalla cartella, e il clic di prima, superato, non
  lo aprirebbe più. L'apertura superata: il suo
  thread non chiama la shell (il file si aprirebbe due volte se la rete torna), il suo esito si
  scarta anche se arriva dopo quello nuovo, e non conta più per l'anello né come apertura in corso.
  Non provato a schermo (serve una rete che cade). Se la shell non lo apre lo dice
  Windows; il codice va solo in F12.
  Mentre aspetta (una rete spenta: 20–45 s) la voce mostra l'anello nella colonna del glifo, con o
  senza glifo (`favOpening`): dopo `LOADING_AFTER` dal clic, come "caricamento…" di una cartella,
  così un file che si apre subito non lampeggia (scelta di Zyruel, prompt 015). Il frame in cui
  compare lo chiede il timer 21, armato per lo `spin` più vicino tra le aperture in corso
  (`favSpinTimer`, riarmato a ogni scatto: con più clic di fila ognuno ha il suo); `FavPending::spin`
  dice da quando si vede, e dopo l'esito la voce resta in `g_favPending`, finita (`end`), per almeno
  un giro da lì, se si è visto: per ogni file, non solo per l'ultimo cliccato. Un anello che si vede
  già (dopo "Ricollega…", `again`, o il giro finale dell'apertura di prima quando si riclicca)
  continua senza attesa.
  F12: "preferito-file aperto (thread)", dal clic all'esito, col codice se non si è aperto.
  L'icona è quella che il file ha nella lista (`iconForFile`, con `iconReal` e `iconExt` divise
  da `iconFor`): un tipo con l'icona per file (.exe, .lnk) aspetta gli attributi senza icona, così
  un file solo online non si legge (`onlineOnly`) e non si vede l'icona del tipo cambiare in quella
  vera; un file che i thread non trovano (`SideItem::attr` = `INVALID_FILE_ATTRIBUTES`) o su una
  voce non raggiungibile ha l'icona del tipo (la shell aspetterebbe la rete); un preferito nascosto,
  file o cartella, ha `C_ICON_HIDDEN`. Limiti noti: una versione di [z]f di prima legge una riga
  `percorso\t\tfile` come una cartella col nome "→file" (tornare indietro non è previsto); una
  cartella vera chiamata `x.zip` tra i preferiti è segnata file dal nome e corretta da `sideThread`
  a ogni avvio (si risalva), su una rete mai (`sideSlowStart` non tocca gli zip). Un file non riceve file trascinati; "Vai a" non elenca i preferiti-file;
  "Ricollega…" su un preferito-file lo apre con la sua app (`NetJob::openFile`). Dal menu della
  lista si aggiunge un file solo fuori da uno zip (dentro andrebbe estratto per aprirsi) e non in
  Questo PC (`selectedFav`); trascinati sui preferiti si aggiungono file e cartelle che ci sono sul
  disco (`favDropThread` ne legge gli attributi e consegna il primo scartato col suo errore e
  quanti sono: `onFavDrop` lo dice come gli altri errori, "Impossibile aggiungere ai preferiti
  nome: percorso non trovato (codice 2) (e altri 2)", o "…; resta fuori nome: …" quando una
  parte si è aggiunta); le copie temporanee estratte da uno zip per il trascinamento (`zipTempRoot`) si rifiutano
  già mentre si trascina (`DD.srcZipTemp`, calcolato una volta). `shellOpenStart` (`shell.cpp`)
  avvia il thread che apre un percorso o un indirizzo con la shell (`shellOpenNow`): il doppio clic,
  un file estratto da uno zip, la pagina dell'aggiornamento, le Proprietà di Questo PC; il
  preferito-file ha il suo thread perché prima guarda il file e consegna l'esito.
  Misurato (30/11, `prove\avvio.bat`, 20 avvii per build alternati con quella di prima): mediana di
  "prova avvio: contenuto" 39,3 e 37,6 ms contro 40,0 e 35,2 ms, cioè rumore. Il primo frame non ha
  codice nuovo oltre al terzo campo letto da `readFavFile`. Il `GetFileAttributesW` in più per
  preferito locale in `sideThread` (F12, "barra laterale: voci locali", al primo giro di una
  finestra nuova; 1/12): 16,7 ms con i 5 preferiti-cartella predefiniti, 23,6 e 23,8 ms con 17
  preferiti, 9 dei quali file (uno cancellato), tutti nella stessa cartella. Circa 0,6 ms per
  preferito in più, cartelle comprese, sul thread della barra laterale: il primo frame non aspetta.
  Il clic su un preferito-file, F12 "preferito-file aperto (thread)": 22,9 ms per un .bat.
- F12 mostra i due tempi ("barra laterale: voci locali", "rete e ottiche" con il numero di voci).
- **Nome di un'unità troncato:** `drawTextKeepTail` (`text.cpp`) mette "…" prima di " (C:)", che
  resta: due misure del testo in più, solo per le voci che non ci stanno.

**Perché così.**

- Una condivisione lenta (provata: 50–60 s per rispondere) non deve trattenere spazio e nomi delle
  unità locali: per questo le voci lente hanno il loro thread, dopo le locali.
- Chiudendo la finestra mentre `sideSlowThread` aspetta la rete (`volumeRead`), il processo resta
  vivo finché quella chiamata non torna: Windows non può fermare un thread dentro il redirector di
  rete, e la richiesta di annullarla, che fa da sé alla fine del processo, il redirector non la
  onora subito. Non si vede: la finestra sparisce subito e il mutex dell'istanza unica è già
  chiuso (`WM_DESTROY`). Dopo "Aggiorna" la pulizia della versione di prima aspetta al massimo
  `UPD_OLD_WAIT` su un thread; se non basta, la copia vecchia si toglie all'avvio dopo. Non c'è
  rimedio leggero: queste chiamate non hanno una versione asincrona, e un processo a parte per
  leggerle andrebbe contro la leggerezza.
  **Misurato** (novembre 2026) con `prove\uscita-prova.cpp`, che legge le pile dei thread del
  processo finché esce, e segni temporanei nel percorso d'uscita: il nostro codice arriva in fondo
  (`atexit`) in 0,2 s, poi resta solo `sideSlowThread` dentro `volumeRead`, e il processo esce
  dopo 3–10 s con un percorso di rete raggiunto via VPN. Nella stessa sessione, a rete sveglia,
  esce in 0,3–0,6 s, con o senza percorsi di rete; anche con `--gpu=warp` era lento, quindi non è
  la GPU.
- Le unità di rete hanno il nome della condivisione e non l'etichetta del disco sul server, che
  spesso è la stessa per tutte.
- Il dialogo per connettere ha [z]f come proprietaria perché alla chiusura [z]f torni davanti: un
  dialogo di un altro thread darebbe il fuoco alla finestra successiva.
- La procedura dei percorsi di rete non ha un'interfaccia documentata: il punto d'ingresso in
  shwebsvc.dll è interno a Windows. Leggendo il comando da `CommandStore` lo si segue se Windows lo
  cambia. Gira in un processo suo, che non può avere [z]f come proprietaria: è una finestra a sé,
  come in Explorer, e non blocca connetti e disconnetti (`g_netBusy` non la conta).
- Un'unità ottica non si rilegge al ritorno sulla finestra: il DVD si avvierebbe ogni volta.
- `ms-settings:about` sul thread dell'interfaccia costava 222 ms.

**Misurato:**

- voci locali: 16,6 ms al primo giro, 7 ms ai successivi; percorsi di rete (`netPlacesRead`)
  0,2–0,35 ms;
- con un server spento simulato (8 s di attesa su un'unità di rete): voci locali a 97–153 ms
  dall'avvio, l'unità di rete da sola dopo 8,1 s;
- "Aggiungi percorso di rete…" (novembre 2026): sul thread dell'interfaccia solo la creazione del
  thread; la procedura compare 30–140 ms dopo l'avvio del processo (tre giri), e quel processo
  occupa 4,9 MB di memoria privata finché resta aperta;
- `drawTextKeepTail`: non misurato da solo (servirebbe l'atlante dei glifi fuori dalla finestra);
  è dentro il tempo del frame: con la barra laterale stretta ("Disco lo… (C:)") la preparazione
  del frame è 0,31 ms di media (F12, 28/11).

## Percorso a segmenti e "Vai a"

**Come funziona: percorso** (`crumbs.cpp`; comportamento in `DESIGN.md`, "Barra del percorso").
Il segmento dell'unità prende il nome dalla voce dell'unità in `A.drives` (`crumbsBuild`, solo le
voci `drive`: un percorso di rete verso una cartella su C: ha la stessa lettera, e dava il suo nome
al primo segmento di ogni cartella su C:). Lo stesso per le voci di Questo PC (`driveInfo`, nome,
tooltip e anteprima): un'unità solo dalla sua radice, un percorso di rete dal suo percorso.
Un clic su un segmento ci va con selezionata la cartella da cui si arriva. Le sottocartelle del
menu "›" le legge `readSubfolders` su un thread, ordinate come la lista; se
la lettura supera `LOADING_AFTER` (150 ms) il menu si apre subito con "caricamento…". I menu lunghi
scorrono (`menuAdd`, `menuPlace`). Lo spazio vuoto apre "Vai a" dalla cartella aperta
(`gotoOpenHere`): il percorso con "\" in fondo è un percorso scritto, e le sottocartelle vengono
dalla `Listing` già aperta (`gotoDirFromListing`), senza disco. Così scrivere un percorso e
cercare una cartella sono un solo componente.

**Come funziona: "Vai a"** (`goto.cpp`; pannello in `DESIGN.md`, "Vai a").

- **Dove cerca:** cartelle recenti, preferiti, unità, cartelle aperte nelle schede e loro
  sottocartelle, e le sottocartelle dei preferiti e delle `READ_RECENTS` (20) cartelle recenti più
  usate.
- **Come:** le lettere scritte devono comparire in ordine, anche non vicine ("dl" trova
  Downloads), senza badare a maiuscole e accenti; contano l'inizio delle parole, le lettere
  consecutive e quanto una cartella è usata (visite e ultima visita). Scrivendo un percorso
  (`C:\…`, `\\server\…`, `%APPDATA%`) elenca le sottocartelle di quel livello.
- **Thread:** il thread dell'interfaccia cerca solo in memoria; le sottocartelle le legge un thread
  all'apertura del pannello (prima le unità locali, poi la rete) e restano in memoria. Una ricerca
  oltre `LOG_GOTO` (8 ms) va nel registro.
- **Recenti** in `%APPDATA%\z-f\recenti.txt` (percorso, visite, ultima visita).

**Misurato:** 0,3 ms a tasto su 20.000 nomi. Il caso peggiore (molte cartelle che arrivano dal
thread, ognuna rifà la ricerca) si misura a parte con `prove\vai-a-misura.cpp`. Dal percorso
(F4 in System32, 1/12, z-f-dev, 100%): apertura 0,28 ms con 3.403 candidati, ricerca 0,36 ms a
tasto (peggiore 0,37), sottocartelle lette sul thread in 45,1 ms (25 cartelle).

**Caso peggiore** (0.25, Ryzen 9 7900, `prove\vai-a-misura.cpp`): 30 cartelle attive con 3.000
sottocartelle ciascuna (`DIR_MAX`), 90.000 nomi. Ogni ricerca costa 2,5–5,8 ms; la peggiore è una
ricerca che sta tutta nel percorso delle cartelle, come "users\utente", perché ogni sottocartella
passa al confronto col percorso intero. Con le cartelle che arrivano una alla volta la somma è
40–70 ms, ma divisa in 30 messaggi, ognuno sotto `LOG_GOTO`, con frame in mezzo: niente da
cambiare. Con i dati veri (preferiti e 20 recenti: 25 cartelle, 248 nomi) 0,04 ms. A campo vuoto,
il caso più comune all'apertura, le cartelle che arrivano non entrano nemmeno nella ricerca.

## Menu e comandi della shell

**Come funziona.**

- **Menu nostro** (`menu.cpp`), disegnato come il resto dell'interfaccia, con le voci essenziali:
  - sui file: Apri, Apri con, Taglia, Copia, Copia percorso, Rinomina, Sposta nel Cestino, Proprietà;
  - sullo sfondo: Incolla, Annulla (e Ripeti, quando c'è), Nuova cartella (che parte già in rinomina), Aggiorna, Copia
    percorso, Apri terminale qui, Proprietà;
  - in "Questo PC": "Connetti unità di rete…" e "Aggiungi percorso di rete…" sullo sfondo,
    "Disconnetti" su un'unità di rete;
  - sulle schede: Nuova scheda, Nuova finestra, Chiudi scheda, Chiudi le altre schede.

  Non c'è un menu dell'applicazione: ⚙ apre direttamente le opzioni (`chromeExec`), dove stanno
  anche l'integrazione con Windows e la versione con l'aggiornamento.

  Le scorciatoie delle voci vengono da `kShortcuts` (`options.cpp`, `shortcutFor`). Regole del
  menu (voci disattivate o assenti, scambio con `menu_completo`): `DESIGN.md`, "Menu
  contestuale".
- **Tasti dalla tabella** (0.25, deciso con Zyruel): un tasto che esegue solo un comando è una riga
  `K(comando, modificatori, tasto)` di `kShortcuts`. `onKey` lo cerca lì (`shortcutCmd`) e lo
  esegue con lo stesso codice del menu (`menuRun(id, CmdCtx)`, con i `case` dei comandi senza voce:
  `M_BACK`, `M_FWD`, `M_UP`, `M_EDIT_PATH`, `M_SIDEBAR`); `WM_SYSKEYDOWN` e `WM_SYSCHAR` passano a
  `onKey` i tasti Alt della tabella, gli altri (Alt+F4) restano a Windows; il nome mostrato si
  ricava dal tasto (`keyName`). I modificatori devono essere esattamente quelli della tabella:
  Ctrl+Shift+W, Ctrl+Shift+T, Ctrl+Invio, Shift+Invio e Shift+F5, che prima facevano la stessa cosa
  senza il tasto in più, non fanno niente. Alt+P con un menu aperto chiude il menu, come ogni
  tasto; con "Vai a" aperto non fa niente, come Alt+frecce.
- **Indietro e Avanti senza la tastiera normale** (`historyCmd`, `input.cpp`): i tasti laterali
  del mouse alla pressione (`WM_XBUTTONDOWN`); i tasti del browser e i gesti del touchpad
  ("Spostamento indietro/avanti" di Windows) come `WM_APPCOMMAND`. Secondo la documentazione è
  `DefWindowProc` a trasformare quei tasti in `WM_APPCOMMAND`, quindi `WM_KEYDOWN` lascia passare
  `VK_BROWSER_BACK`…`VK_LAUNCH_APP2`; con un `WM_KEYDOWN` simulato (`PostMessage`/`SendMessage`)
  non succede, nemmeno in una finestra qualsiasi: serve il tasto vero.
  `WM_XBUTTONUP` invece si ferma, altrimenti `DefWindowProc` manderebbe un secondo
  `WM_APPCOMMAND` e il tasto laterale navigherebbe due volte.
- **Menu completo della shell** ("Altre opzioni…"; `shell.cpp`): lo costruisce e lo mostra un
  thread suo, con una finestra nascosta sua, mentre l'interfaccia continua a disegnare. Elimina,
  Incolla, Rinomina, Copia e Taglia tornano a [z]f con i percorsi del momento del clic, quindi
  passano dalle operazioni sui file e si annullano come i tasti. Un clic o un tasto mentre il menu
  si costruisce lo annulla. È sempre il menu classico con tutte le voci: il menu ridotto di
  Windows 11 esiste solo dentro Explorer, quindi non serve nessuna modifica di Windows.
- **Comandi della shell sullo stesso thread** (`smSend` → `smRun`): Shift+Canc, le Proprietà, "Apri con…" e
  Copia/Taglia di unità. `shellVerb` agisce sulla selezione con i verbi "delete", "properties",
  "openas", "copy", "cut"; `shellVerbPath` su un percorso intero (Proprietà della cartella aperta
  e delle voci della barra laterale), con l'oggetto chiesto alla cartella che lo contiene. La
  finestra di "Apri con" è di OpenWith.exe, un processo a parte. Se la shell non trova le voci
  (rete che non risponde, cartella sparita) non compare niente: il motivo torna nel risultato
  (`SmRes::verbErr`) e il thread UI dà l'avviso di errore (`smVerbFailed`).
- **Da tastiera:** il tasto Menu passa da `onKey`; Maiusc+F10 da `WM_SYSKEYDOWN`, che manda
  `WM_CONTEXTMENU` a [z]f stesso, alla pressione e non quando il tasto si ripete. F10 non arriva
  mai a `DefWindowProc`: al rilascio entrerebbe nella modalità menu (`SC_KEYMENU`) di una barra
  dei menu che non c'è, invisibile, fino a Esc. Con il menu della shell aperto da Maiusc+F10 sul
  suo thread, quell'Esc chiudeva solo la modalità e il menu restava a schermo, senza più
  rispondere a Esc né ai clic (lo chiudeva solo un `WM_CLOSE`). Misurato (29/11, z-f-dev): prima,
  alla prima apertura, menu rimasto a schermo dopo due Esc e nel registro un "messaggio lento
  0x0105" di 4,7 s; dopo, undici aperture e chiusure di fila, un Esc ciascuna, nessun messaggio
  lento; il menu del testo dell'anteprima si chiude anche lui al primo Esc. Lo stesso per Alt
  rilasciato da solo (`WM_SYSKEYUP` con `VK_MENU`, scelto da Zyruel il 30/11): nella stessa modalità
  i tasti dopo non arrivavano a [z]f fino a Esc (nel registro un "messaggio lento 0x0105" lungo
  quanto la modalità, 8,4 s in una prova del 29/11). Il menu di sistema resta con Alt+Spazio, che
  passa da `WM_SYSCHAR`, non dal rilascio di Alt; la strada non presa è in `idee.md`. Provato il
  30/11 in z-f-dev: Alt da solo e poi una lettera, la lettera va nel filtro; Alt+Spazio, Alt+P e
  Alt+frecce come prima; nessun "messaggio lento 0x0105".
- Nel registro "menu della shell lento" e "comando della shell lento" oltre `LOG_MENU` (50 ms, sul
  thread); in F12 "comando della shell: preparazione".

**Perché così.**

- Il menu completo non è quello predefinito perché costruirlo costa 200–450 ms (la prima volta di
  più).
- Proprietà e "Apri con…" non usano `SHObjectProperties` e `SHOpenWithDialog`: la prima analizza
  il percorso sul thread che la chiama (la finestra ha il suo thread, l'analisi no), la seconda è
  modale, e con la finestra aperta [z]f non si ridisegnava.
- Preparare l'oggetto della shell costa circa 80 µs a voce in locale e 400 µs su una condivisione:
  con molte voci sono secondi, che sul thread del menu non fermano l'interfaccia.

**Misurato:**

- il menu nostro si apre in circa 5 µs più un frame;
- oggetto della shell: 20.000 file 1,6 s in locale, 8 s su una condivisione, sul thread; una voce
  sola 8–10 ms (Proprietà di un file 9,7 ms, "Apri con…" 8,2 ms); un percorso di rete di un NAS,
  la prima volta, 22,4 s di attesa della rete, solo sul thread del menu. Shift+Canc e Proprietà
  di più voci si misurano a parte, con gli stessi passi, con `prove\shell-verbi.cpp`;
- Shift+Canc e Proprietà di più voci prima del comando (0.25, Ryzen 9 7900, file vuoti; fino ad
  allora sul thread dell'interfaccia e fuori dal registro):

  | voci | locale | `\\localhost\c$` |
  |---|---|---|
  | 20 | 8 ms (40 la prima volta) | 14 ms |
  | 500 | 38 ms | 160 ms |
  | 2.000 | 131 ms | 680 ms |
  | 20.000 | 1.620 ms (ParseDisplayName 530, QueryContextMenu 1.100) | 8.100 ms (ParseDisplayName 8.070) |

  Poi, dentro `InvokeCommand`: Shift+Canc con 20.000 voci conta gli elementi per 1,4 s prima della
  conferma (3,1 s dal tasto alla finestra) e, risposto "Sì", elimina lì dentro (21 s per 20.000
  file vuoti); Proprietà torna in 3 ms e la sua finestra arriva dopo 7 s dal suo thread. La
  condivisione era SMB verso lo stesso PC: una rete vera costa di più. Un clic durante l'attesa
  non annulla il comando (il menu sì).

## Operazioni sui file e annulla

**Come funziona** (`fileops.cpp`).

- **Copia, sposta, Cestino** passano da `foRun`: `IFileOperation`, il motore di copia di Explorer
  (stesse finestre di avanzamento, conflitti e permessi), su un thread. Un
  `IFileOperationProgressSink` dà l'esito di ogni elemento: il nome finale dopo "Mantieni
  entrambi", gli elementi saltati e, per l'eliminazione, l'elemento esatto nel Cestino (`$R…`).
  Rinomina e nuova cartella passano da `fsStart`.
- **Annulla e ripeti:** ogni operazione si registra con `undoPush`. Si annullano spostamenti
  (trascinamento, Taglia/Incolla), copie (le copie vanno nel Cestino), rinomine, cartelle nuove
  (vuote si rimuovono, altrimenti Cestino; creazione e rinomina subito dopo sono una voce sola),
  eliminazioni nel Cestino (si rimette l'elemento esatto togliendo anche il suo `$I…`) e
  collegamenti creati. Elimina e Incolla del menu completo della shell passano da [z]f come i
  tasti, quindi si annullano. Restano fuori Shift+Canc, le altre voci del menu della shell e gli
  elementi senza percorso (zip, telefoni, allegati), trascinati o incollati.
- **Prima di toccare un elemento** il thread controlla il disco: se l'elemento non c'è più, se il
  suo posto è occupato, se la cartella è sparita, se una copia è stata modificata dopo o aveva
  sostituito un file, lo salta e lo dice; non sostituisce mai niente. Se il motivo può passare
  (file in uso, Annulla nella finestra della shell, permessi), gli elementi non riusciti restano in
  cima alla cronologia e il Ctrl+Z dopo riprova. Gli avvisi dicono cosa e dove: esempi in
  `DESIGN.md`, "Avvisi".
- **Cronologia** per finestra, `UNDO_MAX` (100) operazioni, solo in memoria; con l'opzione
  `annulla_dopo_riavvio` (spenta) si salva in `%APPDATA%\z-f\annulla.txt`.
- **Chiudendo [z]f durante un'operazione** la finestra sparisce subito, ma il processo esce solo
  quando l'operazione è finita; riaprendo [z]f nel frattempo torna la stessa finestra.

**Misurato:** registrare un'operazione costa meno di un microsecondo; annullare l'eliminazione di 5
elementi 3,6 ms sul thread (mandarli nel Cestino 98 ms).

## Trascinamento

**Come funziona** (`drag.cpp`; aspetto in `DESIGN.md`, "Trascinamento dei file").

- **Destinazioni:** una cartella della lista, lo spazio vuoto (la cartella aperta), un preferito o
  un'unità (non un preferito-file), un segmento del percorso, una scheda (fermi `DRAG_SPRING`, la
  scheda si apre); tra i preferiti le cartelle e i file si aggiungono ai preferiti. Stessa unità sposta, altra unità copia; Ctrl
  copia, Shift sposta, Alt crea un collegamento; col tasto destro, al rilascio, il nostro menu.
- **Mentre il mouse si muove** l'effetto si decide senza disco né shell; il controllo "dentro sé
  stessa" si rifà solo quando cambia la destinazione. Durante il trascinamento il mouse non manda
  messaggi: quando la lista cambia sotto il mouse fermo (l'anteprima passa a un'altra cartella o la
  chiude, `applyFilter` rifà la vista per un filtro, un gruppo, una ricarica o una scheda aperta),
  `dropRetarget` segna solo che la destinazione va rifatta; la rifà `dragTick` (il timer del
  trascinamento) dopo il primo frame cominciato da quel momento, con la geometria nuova
  (`pvPaneAt` guarda l'ultimo frame), una volta sola e misurata (`dropNoteUi`). Non subito, perché
  chi cambia la lista può essere dentro `render()` o un `PaneScope`, e `dropUpdate` manda la
  descrizione dell'azione al processo sorgente (`SetData`).
- **Al rilascio** i file veri si copiano o spostano su un thread con `foRun` (`fileops.cpp`),
  e l'esito di ogni elemento entra nella cronologia di Ctrl+Z. L'elenco trascinato si legge da
  `DROPFILES` in un passaggio (`hdropPaths`).
- **Collegamenti ed elementi senza percorso** (telefoni, archivi, allegati) li riceve la shell: il
  suo `IDropTarget`, su un thread, dentro un involucro che non permette l'operazione asincrona (né
  con `IDataObjectAsyncCapability` né con il formato "AsyncFlag" degli appunti), così la chiamata
  torna solo a operazione finita. Lo stesso codice serve a Incolla senza percorsi. I collegamenti
  creati si riconoscono confrontando i .lnk della cartella prima e dopo. L'avviso dice solo quello
  che è arrivato davvero: dopo Annulla, o se l'esito non si può verificare, non dice niente.
- **Trascinare dalla lista:** sotto `kDragFastItems` (500) voci si trascina l'oggetto della shell,
  con tutti i formati di Explorer; da 500 in su un oggetto con i soli percorsi (`CF_HDROP`, come
  Copia e Taglia) e come immagine l'icona del primo elemento. L'oggetto lo prepara
  `dragObjectFor`, che serve anche al trascinamento da uno zip; in F12 "copia, taglia, trascina,
  menu (UI)", nel registro "oggetto dei file lento".
- A fine operazione, con migliaia di voci, i totali delle cartelle si dimenticano in un colpo.
- OLE per ricevere i file (`dropRegister`) si registra dopo il primo frame, non all'avvio.

**Perché così.**

- `DragQueryFileW` riparte dall'inizio a ogni voce: 20.300 voci in 10,4 s, contro 37 ms di
  `hdropPaths`.
- L'oggetto della shell costa circa 25 µs a voce (20.300 voci: 550 ms): per questo la soglia di
  500 voci.
- Dimenticare i totali delle cartelle uno a uno costava 76 ms sul thread dell'interfaccia con
  20.000 file.

**Misurato:**

- sul thread dell'interfaccia la chiamata più lenta è 6 ms (la prima entrata);
- inizio di un trascinamento con l'oggetto dei soli percorsi: 20.000 file in 10,8 ms, 600 in
  1,4 ms;
- `dropRegister` 4,7 ms.

## Appunti e rinomina

**Come funziona.**

- **Copia e Taglia di file** (`clipSetFiles`, `shell.cpp`): i percorsi sono già in memoria, quindi
  negli appunti vanno `CF_HDROP` e "Preferred DropEffect" senza toccare il disco né la shell.
  Uscendo, gli appunti vengono consegnati a Windows (`OleFlushClipboard`), così un Incolla fatto
  dopo funziona ancora. Dopo Taglia e Incolla gli appunti si svuotano, come in Explorer.
- **Incolla** legge `CF_HDROP` in un passaggio (`hdropPaths`). Funziona anche con elementi senza
  percorso (copiati da dentro uno zip in Esplora file, da un telefono o da un allegato): negli
  appunti ci sono solo i formati della shell, e l'oggetto degli appunti va alla cartella come un
  rilascio (il suo `IDropTarget`, sul thread di Incolla), che li estrae.
- **Copia nella stessa cartella** (Incolla, o trascinamento con Ctrl, dove l'elemento già si
  trova): la shell la rifiuterebbe ("la cartella di destinazione e quella di origine coincidono",
  solo Ignora o Annulla). `runTransfer` dà allora a `IFileOperation::CopyItem` un nome nuovo
  (`copyFreeName`, sul thread): il primo libero tra "nome (2)", "nome (3)"…, prima
  dell'estensione per un file ("relazione (2).docx"), in fondo per una cartella o un nome che
  comincia col punto (".gitignore (2)"). Un " (N)" già in fondo al nome si continua, come fa
  Windows: "note (5).txt" diventa "note (6).txt" (Zyruel, 30/11/2026, "come Windows"; l'altra
  strada in `idee.md`); "x (0)" e "x (1)" diventano "x (2)". Da `COPY_NAMES_DIR_READ` (8) copie in
  su i nomi della cartella si leggono una volta sola per lavoro (`dirNamesRead`,
  `FindFirstFileEx`): chiederli al disco nome per nome sono due richieste per copia prima della
  finestra di avanzamento, in rete un giro SMB ciascuna; sotto la soglia si chiede nome per nome,
  che costa meno che elencare una cartella enorme in rete per una copia sola (Zyruel, 30/11/2026).
  Se la lettura non riesce o si interrompe si torna nome per nome. Si aggiungono i nomi che arrivano nello stesso lavoro
  e sul disco non ci sono ancora: quelli delle copie e, in un Incolla misto (appunti di una
  ricerca), quelli degli elementi di altre cartelle, che arrivano col loro nome. Il nome automatico vale solo per un elemento la cui cartella è la
  destinazione: incollando da un'altra cartella su un nome che c'è già resta la finestra della
  shell a tre scelte (Zyruel, 30/11/2026). La copia si annulla come le altre (`IK_CREATED`, senza
  `IF_REPLACED`).
  - **Il cursore** va sulla prima copia, nella lista o nell'anteprima (`FileJob::copyHere`), come
    dopo Nuova cartella, perché il nome non l'ha scelto l'utente; ma solo se intanto lì non ha
    cambiato niente: `selMark` (lista o anteprima, scheda, voce del cursore, numero di
    selezionate e un'impronta dei loro nomi, la somma degli hash del nome minuscolo, che non
    dipende dall'ordine: una selezione cambiata e riportata allo stesso numero non passa per
    uguale) alla partenza in `pasteFiles` e `fileTransfer` e all'esito deve essere uguale
    (DESIGN §7, "Avvisi"). Una Nuova cartella che aspetta ancora la rilettura per la rinomina
    resta sua: la copia non le prende cursore e rinomina (e Annulla non le prende la rinomina).
  - **Se la copia non si vede**, `listReload` lo dice con un avviso, col motivo vero ("Copia
    creata: note (6).txt, nascosta dal filtro" o "…, in un gruppo chiuso": `filterTestPass` sulla
    sola voce, lo stesso controllo di `filterInto`), dal testo lasciato in `A.selectAfterNote` o
    `PV.selectNote`; con più copie "Copie create, la prima è …" (`copiesHere`, solo le "nome (N)").
    Anche quando il cursore non ci va perché intanto, nella stessa lista e scheda
    (`selMarkSameList`), si è cambiata selezione (un filtro scritto durante la copia, un gruppo
    chiuso): allora la rilettura dà solo l'avviso, se la copia è nascosta, e il cursore resta
    (`A.selectAfterQuiet`, `PV.selectQuiet`, letti solo con la nota; scelta di Zyruel, prompt 015).
  - **La voce attesa alla rilettura** (`selectAfterRefresh`, con rinomina e avviso) si dimentica
    quando arriva un'altra cartella (non se la lettura fallisce e si resta lì) o si cambia scheda
    (`selectAfterForget`): prima restava, e una
    rilettura più tardi poteva mettere il cursore su un nome uguale in un'altra cartella (valeva
    già per Nuova cartella e Annulla). Riaprendo la stessa cartella (clic sul suo preferito)
    resta: la navigazione scarta la rilettura che l'aspettava, e `onListing` la applica alla
    lettura appena arrivata (`keepAfter`, `selectAfterApply`: cursore, rinomina, avviso). Prima
    chiedeva sempre un'altra rilettura; ora solo se la voce manca: la lettura è partita prima che
    la voce ci fosse (Nuova cartella e subito il clic sul preferito), e l'osservatore riavviato da
    `startWatch` non ha visto il cambiamento. Tutto questo vale solo per un clic che arriva prima
    che la voce sia applicata: in locale la rinomina di una Nuova cartella si apre circa 60 ms
    dopo Ctrl+Shift+N (registro di una copia strumentata, 2/12). Un clic più tardo trova la
    rinomina aperta, la conferma (`renameCommitAll`, DESIGN §7) e la voce attesa non c'è più: la
    cartella riaperta parte dalla prima voce, e se la cartella nuova non si apre si resta sulla
    cartella creata, selezionata, senza rinomina.
  - **Una rilettura sola dopo l'operazione.** All'esito (`onFileJob`, `onFsDone`) la voce attesa vale
    subito se la lettura che la lista ha già la contiene (la rilettura dell'osservatore è arrivata
    prima: `listSelectNow`, `pvSelectNow`, con lo stesso `selectAfterApply` di `listReload`); se no
    la porta quella dell'osservatore. Da qui si rilegge solo dove l'osservatore non c'è o non basta
    (rete, osservatore perso), anche con la voce già applicata: il nome si confronta in minuscolo, e
    una rinomina che cambia solo le maiuscole la trova col nome di prima. Prima si rileggeva sempre,
    e in locale la cartella si leggeva due volte. Non si applica mentre si apre una cartella (`A.loading`: la voce resta per `keepAfter`)
    né nell'anteprima che sta già passando a un'altra voce (`PV.stale`, la guardia di
    `previewRefresh`). In locale si conta sulla notifica dell'osservatore, come Incolla: su
    un'unità che non avvisa la voce arriva con F5. Misurato: da misurare (ricariche in F12 prima
    e dopo, `prove\da-verificare.md`).
  - Misurato (F12, "copia nella stessa cartella: nomi liberi"), 30/11/2026, disco locale NVMe,
    5.000 file vuoti: 5,1 ms con la lettura unica della cartella (153 ms chiedendo nome per nome),
    su 25,5 s della copia. In rete da misurare.
- **Testo negli appunti** (`text.cpp`): Copia e Taglia nelle caselle e "Copia percorso" scrivono
  con `clipSetText`, Ctrl+V legge con `clipAskText`, tutti e due su un thread. Riprovano ad aprire
  gli appunti ogni `CLIP_RETRY` (50 ms) per al massimo `CLIP_WAIT_MAX` (1 s), come Windows Forms e
  WPF; proprietaria resta la finestra di [z]f. L'esito torna con `WM_APP_CLIPSET`: "Percorso
  copiato" arriva solo se il testo è negli appunti, altrimenti un avviso dice perché ("gli appunti
  sono aperti da rdpclip.exe"), e un Taglia non riuscito rimette il testo nella casella,
  selezionato. Una copia più recente vince: la precedente, se non ha ancora scritto, non scrive più
  (contatore di generazione controllato ad appunti aperti). Nel registro "appunti lenti (testo)"
  oltre 25 ms e "appunti non scritti".
- **Rinomina nella riga:** una casella di testo vera (`TextField`, la stessa della barra del
  percorso: cursore, selezione, Ctrl+frecce, appunti), con il nome preselezionato senza
  estensione; lo spostamento avviene su un thread
  (`fsStart`). La tastiera resta alla lista che rinomina (`beginRename`, `previewKeysFor`):
  durante la rinomina il tasto destro, che non apre menu (`onContextMenu`), non la passa al testo
  o all'anteprima (`WM_RBUTTONDOWN`), così Invio, Esc e Ctrl+A restano della casella.
- **Il mouse nelle caselle** (`TextField`): `drawField` lascia nella casella dove l'ha disegnata e
  in che frame (`g_frame`, contato da `render`); `fieldAt` (`input.cpp`) trova la casella sotto il
  mouse solo tra quelle dell'ultimo frame, con un pannello aperto solo la sua, e la rinomina solo
  dentro la sua lista. Pressione, trascinamento (con il mouse catturato, `g_fieldDrag`) e doppio
  clic vanno a `press`/`dragTo`; la posizione tra le lettere la trova `indexAt` con una ricerca
  binaria sulle larghezze (circa 9 misure di un prefisso per un nome di 255 caratteri, a ogni
  movimento mentre si trascina). Non misurato: da vedere in F12 trascinando in un nome lungo.

**Perché così.**

- Copia e Taglia di file senza la shell: 20.300 voci in 5,8 ms invece di 545.
- Il testo passa da un thread perché `OpenClipboard` fallisce finché un altro programma tiene
  aperti gli appunti (rdpclip, un gestore degli appunti), `EmptyClipboard` aspetta chi li
  possedeva (un altro processo, che può essere fermo) e chi possiede gli appunti può prepararne il
  contenuto solo quando servono: il thread dell'interfaccia aspetterebbe senza limite.

**Misurato** con `prove\appunti-prova.cpp`: appunti tenuti aperti 0,6 s, la copia riesce in
427 ms; tenuti aperti 3 s, avviso dopo 1,0 s; proprietario fermo 4 s, `EmptyClipboard` aspetta
3,4 s sul thread mentre la lista continua a rispondere.

## Zip

**Come funziona** (`zip.cpp`, `zipout.cpp`; comportamento in `DESIGN.md`, "Archivio zip"). Un
lettore nostro, senza dipendenze e senza zipfldr della shell.

- **Elenco:** si legge la directory centrale in fondo all'archivio (anche zip64, oltre 65.535 voci
  e 4 GB), su un thread; ne nasce un albero di cartelle con i totali già sommati (colonna
  Dimensione, tooltip, anteprima: niente conteggio), indicizzato da una tabella a indirizzamento
  aperto sui nodi, senza allocazioni. Gli ultimi `kZipKeep` (4) archivi restano in memoria, quindi
  entrare nelle sottocartelle non rilegge niente; se l'archivio cambia (dimensione o data) si
  rilegge. Nomi in UTF-8 (bit 11, o il campo Unicode di Info-ZIP) oppure nella codepage OEM del
  sistema, come li scrivono Esplora file e 7-Zip (850 in Italia), e non la 437 della specifica:
  così i nomi sono gli stessi che mostra Esplora file, maiuscole accentate comprese.
- **Percorsi:** il percorso continua oltre l'archivio (`C:\x\foto.zip\2024\mare`), quindi
  navigazione, schede, "Vai a", preferiti, filtro, ordinamento e griglia funzionano come altrove.
  Su un thread questi percorsi li riconosce `zipSplit`/`zipInside` (un `GetFileAttributes` sul
  prefisso che finisce in ".zip", solo se c'è); il thread dell'interfaccia li riconosce dalla
  cartella aperta (`Listing::zipLen`), senza disco, o con `zipPathLike` a vista dove sbagliare
  costa solo un'icona generica. Una funzione nuova che legge un file dal suo percorso passa da lì
  (in memoria con `zipReadMem`). Niente shell su questi percorsi: userebbe zipfldr.
- **Decompressione:** inflate scritto da noi (tabella diretta da 10 bit per i codici di Huffman,
  CRC-32 a 8 byte per passo) e il metodo "stored"; ogni file estratto si controlla col CRC. Gli
  altri metodi (deflate64, bzip2, LZMA, zstd) e gli zip cifrati si lasciano a Windows: l'avviso lo
  dice e si apre Esplora file su quella voce.
- **Aprire, copiare, trascinare** (`zipJobStart`): si estrae su un thread in `%TEMP%\z-f\<n>`, una
  cartella per estrazione; quelle più vecchie di `ZIP_TEMP_KEEP` (3 giorni) si tolgono
  all'estrazione dopo. Poi il doppio clic apre il file estratto, Ctrl+C mette negli appunti i file
  estratti (Incolla funziona in [z]f e in Esplora file), il trascinamento parte quando
  l'estrazione è finita, col tasto ancora premuto (rilasciando prima non parte niente e
  l'estrazione si ferma). L'oggetto dei file per il
  trascinamento è quello di `dragObjectFor`. Oltre `LOADING_AFTER` la barra di stato dice
  "Estrazione dall'archivio…", rinnovato ogni `NOTICE_RENEW` finché dura.
- **Uno zip dentro uno zip** si apre in [z]f solo se è l'ultima richiesta di apertura e l'utente è
  ancora nella scheda e nella cartella da cui l'ha chiesto (salvate nel `ZipJob` con `hereNow` e
  controllate con `stillAt`; la scheda con `TabState::id`, che non cambia chiudendone un'altra) e
  non ne sta
  caricando un'altra; la copia estratta resta in `%TEMP%\z-f` e il doppio clic successivo estrae di
  nuovo. Un file invece si apre sempre: ogni doppio clic è una richiesta, come fuori dagli zip, e
  la cartella in cui si è non conta per un programma esterno.
- **Anteprima e miniature:** immagini e testo si estraggono in memoria (`zipReadMem`; WIC da un
  `IWICStream`; del testo solo i primi 256 KB, poi l'inflate si ferma). Lo zip stesso, selezionato
  in una cartella normale, mostra nell'anteprima il suo contenuto; uno zip dentro uno zip invece
  mostra le informazioni di un file (`pvDir` risponde `ERROR_DIRECTORY` e `pvBuild` ripiega su
  `pvInfo`), perché il suo contenuto non si legge senza estrarlo. Le icone sono per
  estensione (dentro lo zip il file non c'è sul disco). Le miniature vengono sempre da WIC, anche
  quando si rifanno dopo che l'atlante o la RAM le hanno tolte (`thRestart`).
- **Sola lettura:** l'archivio non si osserva; F5 lo rilegge se è cambiato.

**Perché così.**

- zipfldr della shell rilegge l'archivio a ogni passo.
- L'albero usava una mappa di percorsi: 44 ms per 70.000 voci, contro 17 della tabella a
  indirizzamento aperto.
- Le miniature dentro lo zip non usano la cache di Windows: passerebbe dalla cartella della shell
  dentro lo zip, cioè da zipfldr.
- Uno zip nello zip si apre solo se l'utente è ancora lì: dopo un'estrazione lunga [z]f non lo
  porta via da dove è andato nel frattempo.

**Misurato:**

- elenco: 70.000 voci (zip64) in 17 ms la prima volta, poi dalla memoria (un `GetFileAttributesEx`
  per sapere se è cambiato) e l'elenco della cartella in 0,1 ms; 177 voci in 0,3 ms;
- decompressione: 138 MB di registro in 244 ms (538 MB/s), 175 file con binari incomprimibili in
  112 ms; tutti identici agli originali (sha1), anche con nomi accentati e in codepage 850
  (`prove\zip-prova.cpp`);
- uno zip di 722 MB estratto da uno zip in 480 ms; tornando alla cartella superiore o aprendo una
  scheda nuova durante l'estrazione si resta lì; trascinare un file da uno zip 4,2 ms sul thread UI
  la prima volta;
- uno zip di 1.200 foto in griglia grande, fino in fondo e ritorno: nessuna richiesta alla shell,
  2.943 decodifiche WIC da 1,28 ms.

## Collegamenti

**Come funziona** (`lnk.cpp`, `links.cpp`; colonna in `DESIGN.md`, "colonna Destinazione").

- **Lettore nostro** (`linkRead`, solo su un thread), senza la shell: LinkInfo, variabili
  d'ambiente come `%windir%`, percorso relativo. La destinazione non si tocca mai, quindi una
  condivisione irraggiungibile non rallenta niente.
- **Senza LinkInfo:** Windows la omette quando, alla creazione, la destinazione non è raggiungibile
  (un'unità di rete non collegata), e resta solo la IDList, l'elenco di elementi della shell.
  `lkIdList` ne legge solo gli elementi di un percorso: radice Computer o Rete, unità, computer e
  condivisione (il nome dal byte 5: il 4 sono i flag di descrizione e commento), poi una voce per
  cartella col nome lungo (blocco `0xBEEF0004`). Le altre radici
  (cartella dell'utente, Download, app) non si leggono: lì la LinkInfo c'è sempre.
- **Colonna Destinazione** (`colonna_destinazione`): che ci sia lo dice il thread di lettura dai
  nomi, così la lista non cambia forma. Le destinazioni le legge un thread nell'ordine della vista
  e restano in memoria per percorso e data, quindi una ricarica le ritrova subito. `linkOf` dà la
  destinazione già letta di una voce, `linkReveal` fa "Apri percorso file". Tooltip e anteprima di
  un .lnk hanno la riga "Destinazione".
- **Questo PC** usa la stessa colonna: il thread di lettura (`listThread`) dà il posto della
  destinazione alle unità di rete e ai percorsi di rete (`known`: niente da leggere per
  `linksQueueCurrent`), così la lista non cambia forma; il percorso di rete lo ha già.
  `\\server\condivisione` di un'unità lo mette il thread UI (`linksDrivesFill`) da `SideItem::unc`,
  che la barra laterale ha già letto dopo il primo frame: nessuna seconda chiamata a
  `WNetGetConnectionW` e niente mpr.dll durante la lettura, anche all'avvio in Questo PC. Si rimette
  all'arrivo della lista e di ogni voce della barra. Il clic (`linkOpen`) lì apre la destinazione
  invece di `linkReveal`. Il nome mostrato viene dalla barra laterale (`shownName`, `driveInfo`),
  al disegno: la voce resta "C:\", che serve ad aprirla: una ricerca lineare in `A.drives` per
  riga visibile. Misurato in F12 il 2/12 (Claude, 175%, 7 voci: tre percorsi di rete, un'unità
  di rete, due dischi, col tooltip aperto): frame 0,14 ms di CPU, il peggiore 0,38.
- F12 mostra il tempo del thread.

**Misurato** con `prove\collegamenti-prova.cpp` su tutti i 177 collegamenti del PC: uguali a
`IShellLink` di Windows, 0,09 ms l'uno contro 0,86; la prima lettura dopo l'avvio del PC circa
5 ms, per disco e antivirus, sul thread. La sola IDList (28/11, 72 collegamenti di Desktop e menu
Start): 35 percorsi uguali a Windows e nessuno diverso, come nei collegamenti irraggiungibili
creati dalla prova con `--crea`; 0,12 ms l'uno, come prima. La rete (28/11): Windows 11 non
salva mai una IDList di rete (`SetPath` con un percorso UNC, e anche `SetIDList`, danno la sola
LinkInfo), quindi `--crea` scrive a mano due collegamenti con la radice Rete e l'elemento di rete
vero di `SHParseDisplayName` (`\\localhost\C$\…`, `\\127.0.0.1\ADMIN$\…`): uguali a Windows
(prima senza percorso, perché il nome si leggeva dal byte dei flag); 71 collegamenti del PC
ancora tutti uguali, 0,11 ms l'uno.

## Dialoghi Apri e Salva

**Come funziona** (`filedlg.cpp`; opzione "Dialoghi Apri e Salva nella cartella di [z]f",
`dialoghi`).

- Nessuna DLL negli altri processi: `SetWinEventHook` fuori contesto dice quale finestra passa in
  primo piano. Se è un dialogo Apri o Salva (nuovo o classico), un thread scrive il percorso nel
  campo del nome, preme Apri/Salva (con una cartella il dialogo ci entra) e rimette il nome com'era.
  La scelta di una cartella non si tocca (confermare la sceglierebbe).
- **Attesa del dialogo:** prima di agire aspetta che il dialogo sia pronto (la vista dei file con
  il suo elenco), controllando ogni `FD_POLL` per al massimo `FD_WAIT_MAX`, più `FD_SETTLE`
  (150 ms) di margine. Le risposte del dialogo si aspettano al massimo `FD_MSG_WAIT` (campo del
  nome) e `FD_OK_WAIT` (Apri/Salva). Tutti i tempi stanno in `theme.h`.
- **La cartella si controlla fuori dal turno** (`fdCheckThread`, un thread per richiesta): che
  esista ancora lo chiede `GetFileAttributesW`, che su una condivisione che non risponde aspetta il
  timeout di rete. La richiesta passa al salto solo se è ancora l'ultima e non è passato
  `FD_WAIT_MAX` da quando è arrivata.
- **Un salto alla volta per dialogo** (`FdWork`): ogni dialogo ha al più un thread del salto, che
  fa l'ultima cartella controllata finché ne arrivano. Se si torna al dialogo con un'altra
  cartella durante un salto, conta l'ultima: il salto in corso, finché non ha toccato il campo del
  nome (attesa del dialogo, margine, lettura del nome), si lascia appena arriva la richiesta
  nuova; dopo va fino in fondo, e l'ultima segue. `FD_WAIT_MAX` vale dalla richiesta, non dall'inizio
  del salto: un salto che arriverebbe più tardi (dialogo lento a costruirsi, salto precedente da
  finire) si lascia, perché intanto l'utente lavora già nel dialogo. Il thread UI scrive la
  richiesta sotto un lock che i thread tengono solo per copiarla, quindi non aspetta.
- Con più finestre di [z]f agisce l'ultima usata (HWND in memoria condivisa,
  `Local\z-f-ultima-finestra`, la stessa per `z-f.exe` e la build di prova). Se nessuna l'ha
  scritta, o il suo processo è caduto, agisce la più in alto: la build di prova, che `z-f.exe`
  non conosce, cede se c'è una finestra di `z-f.exe`. Il tempo per F12
  (`A.fdJumpUs`, in µs) lo scrivono i thread dei dialoghi con `InterlockedExchange64`.

**Perché così.**

- Agire prima che il dialogo sia pronto fa cadere il programma in COMDLG32 (provato).
- Due thread sullo stesso dialogo si intreccerebbero: il secondo leggerebbe come nome "vecchio" il
  percorso messo dal primo, e il suo Apri/Salva potrebbe confermare il nome appena rimesso dal
  primo (Salva salverebbe il file).
- Un salto che ha già toccato il campo del nome va fino in fondo, perché solo così il nome proposto
  torna al suo posto.
- Il controllo della cartella dentro il turno faceva aspettare in fila, dietro una condivisione
  lenta, anche le richieste più nuove. Fuori dal turno i controlli possono essere più d'uno
  insieme, ma toccano solo il disco: sul campo del nome agisce sempre un thread solo.

**Misurato:** notifica sul thread UI al massimo 0,14 ms, salto 290 ms sul thread (quasi tutto
attesa del dialogo). Con `prove\dialoghi-prova.cpp ritorno` (Salva, cartelle locali; `ritorno`
simula il ritorno rapido senza mouse): 220 ms dalla comparsa del dialogo alla cartella, l'ultima in
coda 180 ms dopo la precedente, un salto lasciato a metà non aggiunge niente (235 ms). Con il
controllo della cartella su un thread suo (novembre 2026, stessa prova): notifica sul thread UI al
massimo 0,095 ms (crea il thread di controllo), A 254 ms dopo il ritorno, B 210 ms dopo il suo,
nessuna conferma del nome, nome proposto intatto.

## [z]f al posto di Explorer

**Come funziona** (`integration.cpp`; dalle opzioni o con
`z-f.exe --predefinito=si|no`).

- Doppio clic sulle cartelle e sugli zip del desktop, programmi che aprono una cartella o uno zip,
  Win+E e l'avvio di `explorer.exe` aprono [z]f.
- Scrive solo in HKCU: un verbo `[z]f` reso predefinito in `Classes\Directory\shell`,
  `Classes\Drive\shell` e `Classes\CompressedFolder\shell` (la classe con cui Windows apre gli
  zip in Esplora file; il verbo `open` di Windows non si tocca) e il comando di
  `CLSID\{52205fd8-…}\shell\opennewwindow` per Win+E. I valori che c'erano prima si salvano in
  `HKCU\Software\z-f\Ripristino` e si rimettono alla disattivazione.
- Uno zip passato come argomento si apre come cartella (`resolveStartArg`), non selezionato nella
  cartella che lo contiene. Se gli zip sono associati a un altro programma (7-Zip, WinRAR) Windows
  non usa `CompressedFolder` e il verbo resta inerte. Un'integrazione attivata prima della
  1.0.0-beta.6 non ha gli zip: `defaultState` la riconosce (stato 3) e un clic sull'interruttore
  li aggiunge, senza scritture nel registro all'avvio.
- Cestino, Pannello di controllo e gli altri oggetti virtuali restano a Explorer.
- Si registra l'eseguibile da cui lo si attiva: se lo si sposta o lo si cancella, prima va
  disattivato. L'aggiornamento automatico non cambia il percorso, quindi l'integrazione resta.
- Emergenza senza [z]f: `prove\ripristina-explorer.bat`. Prova: `prove\predefinito.bat`.
- La build di prova non scrive nel registro (`kDefaultLocked`; sezione "Nome tecnico"): mostra lo
  stato, e un clic sull'interruttore lo dice con un avviso.

## Aggiornamento automatico

**Come funziona** (`update.cpp`; opzioni `aggiornamenti` e `aggiornamenti_beta`; icona di stato in
`DESIGN.md`, "Versione e aggiornamento").

- **Quando:** `UPD_DELAY` (30 s) dopo il primo frame, e poi ogni `UPD_TICK` (un'ora) se l'ultimo
  controllo (`aggiornamenti_ultimo`) ha più di `UPD_EVERY` (un giorno), la finestra principale fa
  partire un thread a priorità bassa (`updCheck`). Il thread dell'interfaccia riceve solo il
  risultato (`WM_APP_UPDATE`, con un contatore di generazione).
- **Controllo:** chiede all'API pubblica di GitHub le ultime 10 Release, senza login, con WinHTTP
  (a caricamento ritardato), il proxy del sistema e tempi massimi `UPD_TIMEOUT` (10 s) e
  `UPD_TIMEOUT_READ` (30 s per leggere). Un lettore JSON nostro tiene solo `tag_name`,
  `prerelease`, `draft`, `html_url` e i file. Sceglie la versione più alta del canale (Semantic
  Versioning: `1.0.0-beta.2` < `1.0.0-beta.10` < `1.0.0-rc.1` < `1.0.0`) più nuova di quella in
  uso.
- **Download e firma:** scarica in memoria `z-f-<versione>.exe` e `z-f-<versione>.exe.sig` e
  controlla dimensione, impronta SHA-256 (il `digest` che GitHub dà per ogni file) e firma ECDSA
  P-256 con la chiave pubblica che [z]f contiene (CNG, `bcrypt.dll`, a caricamento ritardato). La
  chiave privata sta solo sul PC di chi pubblica, cifrata con DPAPI (`strumenti\firma.cpp`).
- **Scambio**, sullo stesso disco: `z-f.exe.nuovo` accanto all'exe, `z-f.exe` → `z-f.old.exe`
  (Windows permette di rinominare un exe in esecuzione), `z-f.exe.nuovo` → `z-f.exe`; se il
  secondo passo fallisce si rimette il primo. Un'altra finestra che controlla dopo lo scambio trova
  già sul disco l'exe giusto (`z-f.old.exe` c'è e l'impronta di `z-f.exe` coincide) e non scarica
  di nuovo. Dopo il primo frame (`updStartup`) la versione nuova cancella `z-f.old.exe` su un
  thread e dice "Aggiornato a [z]f …". Dopo "Aggiorna" la versione di prima la lancia mentre sta
  ancora uscendo, e finché il suo processo c'è il suo exe non si può cancellare: il thread aspetta
  che esca, al massimo `UPD_OLD_WAIT` (10 s).
- **Quando non scambia:** se la cartella non è scrivibile o la Release non ha l'exe firmato,
  l'avviso dice che c'è una versione nuova e un clic apre la sua pagina. Mai su un exe in rete né
  nelle build compilate con `ZF_DEV` (`build.bat dev`, `build_zig.bat`): lì si controlla solo con
  un clic sull'icona (`UpdJob::checkOnly`), per vedere l'icona di stato; ci si ferma prima del
  download e l'ora del controllo non si salva, così quello giornaliero di `z-f.exe`, che usa le
  stesse impostazioni, non si sposta.
- **Riavvio di tutte le finestre** (`updRestartAll`, `restartLaunch`): "Aggiorna" manda alle altre
  finestre di [z]f un messaggio registrato (`z-f.riavvio`). Ognuna salva le sue schede in
  `riavvio-<pid>.txt` e la sua posizione, si chiude (con operazioni sui file in corso aspetta che
  finiscano) e, uscendo, si riavvia con `--riavvio=<pid> --finestra=…`; `--principale` per quella
  che riceve le cartelle da fuori, che tiene anche il mutex dell'istanza unica.
- **Prove:** `--aggiorna-da=<url>` usa un server locale (`<url>/releases.json`) al posto di GitHub,
  e il controllo parte dopo `UPD_DELAY_TEST` (2 s) anche in una finestra secondaria.

**Perché così.**

- Senza login GitHub dà 60 richieste l'ora per indirizzo: ne serve una al giorno.
- La firma, oltre all'impronta, fa sì che chi entrasse nell'account GitHub non possa distribuire un
  exe che [z]f accetta.
- Lo scambio non cambia il percorso, quindi "[z]f al posto di Explorer" e i collegamenti
  continuano a funzionare.
- Su un exe in rete lo scambio lo farebbe la rete, a metà.

**Misurato** con un server locale: controllo 18 ms, download dell'exe e della firma 25 ms, tutto
sul thread; con il server spento l'errore arriva dopo 2 s, sempre sul thread.

## File di [z]f e impostazioni

**Come funziona** (`settings.cpp`).

- **I file**, in `%APPDATA%\z-f`: `impostazioni.txt`, `preferiti.txt`, `recenti.txt`, `viste.txt`,
  `profili.txt` (quando c'è un profilo), e solo con le loro opzioni `annulla.txt` e `schede.txt`; `riavvio-<pid>.txt` per un istante
  durante un aggiornamento. Si scrivono solo con `saveDataAsync`, su un thread, con un file
  temporaneo poi rinominato: un file non resta mai a metà. Il temporaneo ha il PID nel nome (due
  finestre che salvano insieme `profili.txt` non si contendono lo stesso), e la rinomina si
  riprova fino a `SAVE_TRIES` volte se un'altra finestra sta leggendo il file proprio allora
  (`readDataLines` apre anche con `FILE_SHARE_DELETE`). Il temporaneo di un processo finito a metà
  scrittura (`<file>.<pid>.tmp`) lo toglie la prima scrittura di quel file in un processo dopo
  (`saveTmpSweep`, sul thread di scrittura: all'avvio sarebbe una lettura in più della cartella;
  non da `saveFlush`, che all'uscita gira sul thread UI),
  se nessun processo ha quel PID (`OpenProcess` dà `ERROR_INVALID_PARAMETER`); quello di una
  finestra viva resta. Provato il 2/12 (prompt 019) con temporanei finti in `%APPDATA%\z-f-dev`:
  quello con un PID inesistente sparisce alla scrittura di `recenti.txt`, quello col PID di
  Explorer resta. Un file che scrivono anche le altre
  finestre passa a `saveDataAsync` una funzione `merge`, che prepara il testo sul thread di
  scrittura dal file riletto (`profili.txt`, `profilesMake`/`profilesDone`). `readDataLines` può
  dire se ha letto tutto il file (`whole`): un pezzo non vale per chi lo riscrive.
- **Le impostazioni** di `impostazioni.txt`, modificabili anche a mano: `dimensione`, `carattere`,
  `barra_laterale`, `barra_laterale_larghezza`, `barra_tempi`, `tema` (`sistema`, `scuro` o
  `chiaro`), `animazioni`, `preferiti_aperti`,
  `unita_aperte`, `colonne` (quelle mostrate), `colonna_<chiave>` per ogni colonna (`colonna_tipo`,
  `colonna_data`, `colonna_creazione`, `colonna_dimensione`, `colonna_attributi`,
  `colonna_destinazione`), `estensioni`, `anteprima`,
  `anteprima_larghezza`, `anteprima_posizione` (`destra` o `basso`), `anteprima_altezza`,
  `anteprima_vista`, `carattere_anteprima`, `anteprima_formattata`, `annulla_dopo_riavvio`, `menu_completo`,
  `dimensione_cartelle`, `dialoghi`, `riapri_schede`, `finestre_separate`, `profili_apertura`
  (`schede` o `finestra`), `aggiornamenti`,
  `aggiornamenti_beta`, `aggiornamenti_ultimo` (e, solo in lettura, `griglia_dimensione` delle
  versioni fino alla 1.0.0-beta.5). Il pannello delle opzioni (`options.cpp`) le
  cambia con effetto immediato, per sezioni: Aspetto (tema, dimensione e carattere del testo,
  animazioni), Finestra (barra laterale, anteprima, sua posizione, suo carattere e anteprima
  formattata, "Un profilo si apre"), Integrazione
  con Windows ("[z]f al posto di Explorer", "Menu completo di Windows col tasto destro", "Dialoghi
  Apri e Salva nella cartella di [z]f"…), File ("Dimensione delle cartelle nella colonna"…), Avvio
  e aggiornamenti, l'elenco delle scorciatoie con ricerca e, per ultima, Diagnostica (barra dei
  tempi). In fondo ha la versione, che apre la sua
  Release su GitHub (`kUpdThisRelease`, `shellOpenStart` su un thread), e un collegamento alla
  cartella delle impostazioni.
  Il pannello si dispone a ogni frame mentre si disegna (`drawOptions`): le aree cliccabili
  (`OP.hits`) e le scorciatoie troncate per il tooltip (`OP.tips`, lette da `optionsTipTarget`)
  sono quelle dell'ultimo frame, e l'altezza del contenuto (per lo scorrimento e la barra) si sa
  alla fine. Le spiegazioni vanno a capo con `textLineEnd` (`text.cpp`), a ogni frame: sono una
  decina di righe. Il pannello non usa il ritaglio del renderer (`clipBegin`, che serve alle voci
  dell'anteprima): si disegnano solo righe intere e i fondi sotto il mouse si tagliano a mano tra
  titolo e piede. Con la ricerca piena si disegnano solo le
  scorciatoie, così i risultati sono in cima senza calcolare dove cade la loro sezione.
  Misurato: frame con il pannello aperto 0,07–0,08 ms (barra dei tempi, z-f-dev, 2560×1440 a
  100%), anche con tutte le scorciatoie in vista.
- **Lettura all'avvio:** impostazioni, preferiti, viste, recenti, annulla, schede e profili li legge
  `sideFastThread`, e il primo frame lo aspetta al massimo 100 ms.
- **Mai sovrascritti prima della lettura:** nessuno di questi file si scrive prima che sia stato
  letto (`A.sideFastDone`), e quando arriva si unisce a ciò che è cambiato intanto:
  - impostazioni: `settingsSave` ricorda solo le chiavi diverse da quelle dell'avvio
    (`settingsMarkStart`, in `sideStartFast`) e `settingsLoaded` ne rimette i valori sopra quelli
    letti;
  - preferiti: quelli aggiunti prima vanno in fondo a quelli del file, o a quelli predefiniti del
    primo avvio (`favAdopt`);
  - viste: le griglie scelte prima restano, come le più recenti (`viewsLoaded`);
  - annulla: le operazioni fatte prima restano le più recenti (`undoLoaded`);
  - recenti: si sommano (`recentLoaded`);
  - profili: nessun salvataggio prima della lettura (`PF.loaded`).

  Dopo l'unione si salva una volta. Un avvio normale non scrive niente.

**Perché così.** Con il disco lento (antivirus all'accesso, avvio a freddo) l'utente può cambiare
qualcosa prima che i file arrivino, e salvare allora riscriveva il file con i valori predefiniti o
con la sola modifica nuova: provato con la lettura ritardata di 4 s, impostazioni tornate ai
predefiniti, tre preferiti diventati uno, due viste diventate una.

**Misurato:** `settingsMarkStart` 0,02–0,04 ms.

## Compilare: MSVC e zig

`build.bat` trova da solo `cl.exe` tramite `vswhere`. Mette anche la cartella di `vswhere` nel PATH,
perché `vcvars64.bat` lo chiama per nome: senza, scrive "vswhere.exe non è riconosciuto" (innocuo, ma
in mezzo all'uscita dove si cercano gli avvisi). Se nel PATH c'è anche `fxc.exe` (incluso nel
Windows SDK), gli shader vengono precompilati e l'avvio è più rapido; altrimenti vengono compilati
all'avvio, e la barra di stato lo segnala. Per questo `kShaderSrc` in `gfx.cpp` è una copia di
`shader.hlsl`, doppia di proposito: senza, zig e MSVC senza fxc non avrebbero shader. Chi cambia
`shader.hlsl` cambia anche lei. L'icona (`src\z-f.rc`) la compila `rc.exe`, anche lui
del Windows SDK, in `build\z-f.res`, che va al link con il resto.

Oltre alla build di rilascio (`build\z-f.exe`) e a `debug`:

- `build.bat dev` scrive la build di prova `build\z-f-dev.exe`, con le stesse opzioni più `ZF_DEV`
  (non si aggiorna, controlla solo a richiesta): si compila anche mentre `z-f.exe` è aperto;
- `build.bat prova prove\x.cpp <librerie>` compila un programma di prova con le opzioni di tutti, e
  l'exe va in `build\`. Il comando esatto è in cima a ogni file di `prove\`.

Si lancia da Bash con `cmd //c '.\build.bat …'`. Il `.\` serve dove la cartella corrente non è
nella ricerca dei comandi; da PowerShell no, perché non entra in una cartella con le parentesi
quadre.

**Senza Visual Studio:** `winget install zig.zig`, poi `build_zig.bat`, che scrive
`build\z-f-dev.exe` (la build di prova) e non tocca `build\z-f.exe`. Usa gli shader precompilati se
`build.bat` li ha già prodotti in `build\`. Le intestazioni mingw di zig (anche la 0.17) non
dichiarano `IWICBitmapSourceTransform`, la decodifica JPEG ridotta dell'anteprima: la dichiara
`base.h` quando manca, con la dichiarazione del Windows SDK. Misurato (29/11, zig 0.17.1): nessun
avviso con i flag di `build_zig.bat` né con quelli della compilazione incrociata di `/prova`;
un JPEG da 3840×2400 si decodifica in 23,1 ms, contro 21,4 della build MSVC, quindi anche con zig
passa dalla decodifica ridotta.

La build consigliata è quella MSVC. Confronto misurato sullo stesso codice e sulla stessa cartella
(WinSxS, 30.000 voci):

| | MSVC | zig |
|---|---|---|
| eseguibile | 324 KB | 668 KB |
| shader | precompilati (0 ms) | compilati all'avvio (circa 4 ms) |
| ordinamento 30k nomi | 4,3 ms | 7,5–8 ms |
| contenuto visibile | 67–73 ms | 69–81 ms (differenza nel rumore) |

**DLL a caricamento ritardato.** Con MSVC, `shell32`, `ole32`, `winhttp` e `bcrypt` si caricano
solo al primo uso (`/DELAYLOAD`):

- `winhttp` e `bcrypt` (l'aggiornamento): il primo uso arriva `UPD_DELAY` (30 s) dopo il primo
  frame;
- `shell32` e `ole32` invece si caricano comunque all'avvio, prima del primo frame: `iconInit`
  (`main.cpp`, dopo Direct3D e prima del primo `render`) avvia il thread delle icone per estensione
  (`iconThread`, `IQ_EXT`), che chiama subito `CoInitializeEx` e `SHGetFileInfoW` per preparare le
  icone di sistema della shell. Il caricamento avviene su quel thread, non su quello
  dell'interfaccia, e così le icone sono pronte prima: per queste due DLL il caricamento ritardato
  sposta il caricamento su un altro thread, ma non lo evita. È un'eccezione voluta: spostare
  l'avvio dei thread delle icone dopo il primo frame è peggio su tutto. Misurato (novembre 2026,
  `prove\avvio.bat`, 2 × 20 avvii alternati, mediane prima e dopo lo spostamento): contenuto
  58–70 → 71–85 ms, prima icona vera 86–99 → 116–131 ms ("prova avvio: icone"). In più il
  processo, chiuso appena arrivata la prima icona, restava vivo circa 7 s invece di 0,2:
  probabilmente il thread delle voci lente ancora sulla rete alla chiusura (vedi "Barra laterale",
  dove è misurato su altre chiusure).

WIC (anteprima e miniature, sul loro thread) e mpr.dll (unità di rete, `LoadLibraryExW`) si
caricano solo al primo uso.

## Controllo prima del push

`.githooks/pre-push` (attivo con `git config core.hooksPath .githooks`, una volta per copia del
repository; solo `sh`, `git`, `grep` e `sed` di Git for Windows) fa due controlli.

- **main:** blocca il push diretto su `main`, che si aggiorna solo con una pull request da `dev`.
- **Dati da non pubblicare** (il repository è pubblico). Per ogni ref in uscita prende i commit che
  il remoto non ha (`remote_sha..local_sha`; per un branch nuovo, quelli che nessun branch del
  remoto contiene) e di ciascuno guarda solo ciò che è nuovo: righe aggiunte del diff (contro il
  primo genitore), messaggio, nomi dei file, nome e email di autore e committer. Blocca:
  - le email che non sono quelle anonime di GitHub (`…@users.noreply.github.com`,
    `noreply@github.com`);
  - i percorsi della cartella di un utente (`X:\Users\…`, `X:/Users/…`, anche con le barre
    raddoppiate dei sorgenti, e `/x/Users/…` di Git Bash); ammessi `utente`, `Public`, `Default` e
    i segnaposto come `<nome>`;
  - i file `.exe`, `.sig`, `.bin`, `.pfx`, `.pem`, `.key`, `.p12`;
  - le parole di `.git/info/parole-private.txt` (una per riga, `#` per i commenti), come parole
    intere (`grep -w`) e senza distinguere maiuscole, così un nome non scatta dentro un'altra
    parola. Quel file sta in `.git`, quindi non si pusha mai, e l'hook, che è pubblico, non
    contiene nessuna parola privata; se manca, l'hook avvisa e non blocca.

  Ogni segnalazione dice commit, file e riga (o messaggio, nome di file, email); il messaggio
  finale chiede di correggere i commit (`git commit --amend`, `git rebase -i`).

**Perché così.** Il diff si percorre riga per riga in `sh`, che è lento, solo se un `grep` su
tutto il diff trova già qualcosa.

**Misurato:** un commit 0,7 s; tutta la storia pubblica (6 commit, il primo con tutto il codice)
2,9 s; il caso peggiore, una parola trovata nel primo commit, 4,9 s. Le prove sono in un
repository finto con un remoto nudo locale (21 casi, tutti passati).

## Differenze note rispetto a Explorer

L'ordinamento naturale qui è ordinale, con minuscole e accenti piegati; Explorer usa invece le
regole linguistiche di Windows. Nei casi comuni il risultato è uguale (numeri, maiuscole e
minuscole, lettere accentate). Può differire sui segni di punteggiatura: ad esempio Explorer tende
a ignorare il trattino in "co-op".
