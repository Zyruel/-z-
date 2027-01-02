---
paths:
  - "core/**"
  - "app/**"
  - "prove/motore-minimo.cpp"
---

# Componenti da riusare del motore

Parte delle convenzioni del codice di `CLAUDE.md`, caricata quando si legge il codice.

- **Componenti da riusare del motore** (`core/`; quelli di un'app sono nelle sue regole, per [z]f
  `.claude/rules/z-f.md`). Il motore chiede all'app quello che è suo con i richiami di
  `core/app-richiami.h`, chiamate dirette, mai puntatori a funzione:
  - i pannelli sovrapposti: `panelEnter` (dissolvenza d'ingresso) e `drawPanel` (ombra, fondo,
    contorno), in `core/draw.cpp`: ogni pannello nuovo passa da lì;
  - il menu (`menuAdd`, `menuPlace`, `core/menu.cpp`), anche per gli elenchi che scorrono, con le
    voci a spunta che non lo chiudono (`MenuItem::keep`), e con la casella di ricerca per gli elenchi
    lunghi (`menu.search = true` prima di `menuPlace`, `menuChar`, `appMenuQuery`: DESIGN comune);
  - il menu fuori da ogni finestra dell'app (`core/popup.cpp`): `popupMenuRun(PopupMenuReq&)` su un
    thread con `workStart`, la scelta in `chosen` a finestra chiusa (DESIGN comune §7);
  - l'avviso fuori da ogni finestra dell'app (`core/popup.cpp`): `popupNoticeShow(PopupNoticeReq)` da
    un thread qualsiasi; chi sta per finire, e con lui il processo, aspetta che `popupNoticeBusy` sia
    falso, ricontrollando ogni `ui::POPNOTICE_POLL` (DESIGN comune §7);
  - l'icona nell'area di notifica (`core/tray.cpp`, facoltativo): `trayRun` per un processo con la sola
    icona, `trayStart`/`trayStop` (thread suo) per un'app con le finestre, `trayFind`/`trayQuit` da un
    altro processo; l'app dà `appTrayIcon`, `appTrayTip`, `appTrayClick` (di solito il menu a comparsa,
    `core/popup.cpp`): non si riscrive in un'app (DESIGN comune §7);
  - le voci e la barra di scorrimento degli elenchi nei pannelli (`drawPanelItem`,
    `drawPanelScroll`), la stessa barra in orizzontale (`drawPanelScrollH`) e il suo cursore per il
    mouse (`panelThumb`), in `core/draw.cpp`;
  - `drawSpinner` (`core/draw.cpp`), l'anello di punti di un lavoro in corso (almeno un giro):
    l'unica animazione continua, solo dove l'utente guarda (DESIGN §5);
  - le barre in fondo: `drawBarBand`, `drawBarCount`, `drawBarView`/`barViewW` (`core/draw.cpp`),
    disegnate da destra;
  - il grafico degli ultimi secondi (`core/graph.cpp`): la storia `GraphHist` dell'app,
    solo sul thread dell'interfaccia (`graphInit`, `graphPush` col campione che il thread consegna,
    `graphAt`, `graphMax`), la scala `graphTop` (fissa, o sul massimo tondo anche nell'unità dei
    byte), `graphDraw`, il campione sotto il mouse `graphAgeAt` e il tooltip `graphTip`
    (`core/tooltip.cpp`);
  - il titolo che apre e chiude (`core/draw.cpp`, DESIGN comune §7): `drawFoldArrow` (la freccia
    ˅/›), `drawFoldName` (il nome) e `drawFold` (i due affiancati, con la fine del nome per il clic);
    il clic e lo stato aperto/chiuso sono dell'app;
  - l'interruttore `drawSwitch` (`core/draw.cpp`, `ui::TAU_SWITCH`), con un'animazione per
    interruttore dell'app (sotto zero: niente animazione alla comparsa);
  - il pulsante a icona che apre solo un menu (`core/draw.cpp`, DESIGN comune §7):
    `drawUiIconMenu`, l'icona con la ˅ piccola sul suo angolo e il ritaglio del fondo, e
    `uiIconMenuW` per impaginarlo; in [z]f i profili;
  - la conferma sul posto ("Elimina?", "Togli?"), una per finestra in `UI.confirm` con le regole
    del DESIGN comune §7: `confirmSet`, `confirmHover`, `confirmKey`, `confirmPress`,
    `confirmCancel`, `confirmDraw`/`confirmAt` (`core/draw.cpp`); l'app dice dove sta la domanda e
    che cosa fa il secondo gesto (in [z]f gli id a gruppi `CONFIRM_FAV`, `CONFIRM_PROFILE`);
  - la barra laterale (`core/sidebar.cpp`), stato in `UI.sidebar` con le regole del
    DESIGN comune §7: `sidebarLayout`, `sidebarShow`, `sidebarWheel`/`sidebarScrollClamp`,
    `sidebarHoverSet`, il bordo con il gesto dei bordi della tabella (`sidebarEdgeAt`,
    `sidebarChosen`/`sidebarShown`/`sidebarWidthSet`, `sidebarEdgeReset`), il disegno con
    `sidebarDrawBegin`, `sidebarSection` e `sidebarRow` (un glifo facoltativo, `glyph`, un codice
    `IC_*`, nel titolo e al posto dell'icona della shell; testo a destra, barra d'uso, ciò che l'app
    aggiunge in un lambda), `sidebarNote`; le opzioni (⚙ in basso a sinistra, regola della suite:
    barra in fondo e, a barra nascosta, banda): `sidebarLayout(…, opts)`, `sidebarOptionsAt`/
    `sidebarOptionsHover`, `sidebarFootDraw`, il tooltip `sidebarTipOptions`; il contenuto, l'hit
    test e il clic su ⚙ sono dell'app; le chiavi
    della barra laterale in `impostazioni.txt` e nei dati per profili e riavvio
    (`sidebarSettingsText`, `sidebarSettingsKey`: definite in `core/sidebar.cpp`, le
    usa `core/settings.cpp`; l'app che tiene la barra chiusa senza volerlo nel file mette
    `Sidebar::savedVisible`, 0 o 1, e non corregge il testo a mano);
  - il tooltip (`core/tooltip.cpp`): a ogni movimento del mouse `tipAllowed`, poi l'elemento sotto
    il mouse a `tipTrack` (ritardo, comparsa veloce tra elementi vicini); il contenuto con `tipRow`;
    quelli della tabella con `tableTipHeadAt` (titolo e imbuto di una colonna), `tableTipSort`,
    `tableTipColFilter` e `tableTipFilter` (il campo del filtro con la sua ×);
  - gli avvisi: `Notice` e `noticeSet` (`core/notice.h`), con un'icona facoltativa prima del testo
    (`IC_SHIELD` per i diritti), disegnati con `drawNotice`; l'app li dà con il suo `notice()`;
    l'avviso dell'esito di una copia negli appunti, `clipSetNotice`, e quello di un Ctrl+V che non li
    apre, `clipTextNotice` (su `WM_APP_CLIPTEXT`, anche col testo vuoto), gli stessi in ogni app;
    quando un lavoro chiesto dall'utente non parte, `workStartFailed` (subito dopo il
    `workStart` fallito: dà l'avviso con il codice di sistema);
  - il lavoro su un thread con un risultato per la finestra: `workStart`/`workPost`, con `ZF_WORK`
    accanto alla struttura (`core/work.h`); le generazioni con `workGen`; il lavoro periodico
    (`WorkEvery`: `workEveryStart`, `workEveryPause` da ridotta a icona, `workEveryStop`);
  - `TextField` (`core/text.cpp`) e `drawField` (anche il suggerimento a campo vuoto, "Cerca…";
    in `core/draw.cpp`, senza `scale`), `drawTextMarked` per evidenziare le lettere trovate da una ricerca, il testo
    negli appunti con `clipSetText` e `clipAskText` (su un thread, con l'esito alla finestra; un taglio
    non riuscito torna nella casella solo se `ClipSet::gen` è il suo `TextField::cutGen`), il
    testo su più righe con `textLineEnd` (a capo dopo i caratteri di rottura: lo spazio, o `L" \\"`
    per i percorsi), in `core/text.cpp`;
  - il frame e il ciclo dei messaggi (`render`, `loopStep`, `core/loop.cpp`): la classe della
    finestra ha `uiWindowProc`, che misura i messaggi e dà a `uiWndProc` quelli comuni (area non
    client, dimensione, DPI, GPU, i timer del motore dal 101, icone, aggiornamento e riavvio,
    impostazioni dalle altre finestre) e
    all'app gli altri (`appWndProc`); il contenuto lo disegna `appDrawWindow`;
  - il pannello F12 (`drawStats`, `core/stats.cpp`), con le righe dell'app in `appStatsRows`; il
    tasto F12 chiama `statsToggle`, che azzera i peggiori (quelli dell'app in `appStatsReset`); ciò
    che sta sotto il pannello lo dice `statsCovers`;
  - l'avvio di una finestra (`core/avvio.cpp`): `enableDpiAwareness`, `d3dPreloadStart`,
    `winClassRegister`, `winShowFirst` con `startShow` (compare senza attivarsi, `loopStep` la attiva
    dopo il primo frame), `firstWait` per le prime letture (`FIRST_WAIT`), `probeQuantile` e
    `probeFirstFrameLog` («primo frame», dal `main`) per `--prova-avvio`;
  - la cornice (`core/chrome.cpp`): area non client, – □ ×, menu di sistema, icona della finestra;
    i punti della barra del titolo che sono dell'app li dice `appTitleHit`;
  - le finestre del processo (`core/windows.cpp`): `winsEach`, le impostazioni alle altre con
    `winsShare`, `WinStart` e il posto con `winPlaceSet`;
  - chi sta usando il PC (`core/utente.cpp`, prima di `settings.cpp`): `userWho`, una sola per la suite, su
    un thread; di chi sono i dati, `dataUser` (su un thread) e `dataUserNow` (non aspetta, per
    l'interfaccia). La cartella dei dati si tocca solo dentro un `DataIo` (`DATA_READ`, `DATA_REMOVE`,
    `DATA_WRITE`), su un thread e per il tempo di un file, con `zfDataPath`, `dataOpen` e `dataDelete`,
    mai con `%APPDATA%` o `HKEY_CURRENT_USER` a mano: con i diritti di un altro account sarebbero
    dell'amministratore (DESIGN comune §7);
  - i file dei dati (`core/settings.cpp`): la cartella `zfDataPath` (da `ZF_ID`), letti con
    `readDataLines` su un thread (`readDataRetry` se il file può essere momentaneamente bloccato) e scritti solo con `saveDataAsync` (temporaneo poi rinominato); in
    `impostazioni.txt` le chiavi del motore e quelle dell'app (`appSettingsText`/
    `appSettingsApply`), `settingsSave` dopo ogni cambio, `fontSizeStep`, `themeApply`;
    `impostazioni.txt` si legge con `settingsRead` e l'esito va a `settingsLoaded` (un file che c'è e non
    si legge non si riscrive; le chiavi sconosciute restano, quindi `appSettingsText` scrive sempre tutte
    le sue); quelle
    cambiate in un'altra finestra le riceve il motore (`settingsFromOther`), all'app restano
    `appSettingsOtherBefore`/`appSettingsOther`;
  - lo stato del motore di una finestra (`core/stato.cpp`): `coreStateNew` e `coreStateFree`,
    chiamati dall'app con il suo stato; l'altezza di una riga `rowHeightNow` (`core/ui.h`) e la
    misura delle icone della shell `iconSetScaled` (al cambio di DPI la rifà il motore);
  - la riga della versione (`core/update.cpp`): `updRowLayout`/`updRowDraw`/`updRowAt`, con il
    clic sulla versione `updOpenRelease` (le novità) e sul glifo `updClick` (aggiorna, apre la
    Release o controlla): non si riscrivono in un'app; dove sta lo dice l'app agli avvisi
    (`appUpdatePlace`);
  - l'aggiornamento (`core/update.cpp`): `updCheck`, `drawUpdateIcon`, il riavvio di tutte le
    finestre (`updRestartAll`, `restartLaunch`, con `appRestartSave`/`appRestartArgs`); nomi e tag
    da `id.h` (`ZF_NAME`, `ZF_FILE`, `ZF_TAG`);
  - aprire con la shell un file o un indirizzo da un thread: `shellOpenNow` (`core/update.cpp`;
    `quiet` quando l'errore lo dice già chi chiama);
  - le icone della shell (`core/icons.cpp`): `iconForKey` sulle code del thread, `drawIcon`; l'icona
    grande per l'intestazione di un pannello con `iconBigForKey` e `drawIconBig`; da dove viene
    l'icona di una voce lo dice l'app;
  - la tabella, i dati (`core/table.h`): lo stato `TableState` (ordine, vista, selezione, filtri,
    gruppi, ordinamento), che la lista dell'app eredita; `tableSort`, `tableFilterInto` (filtro per
    testo e per colonna, `TableFilter`), `tableValues` (i valori di una colonna con i conteggi),
    `tableGroupsBuild`, `tableFilterText`. Sono template sulla sorgente delle righe, una struttura
    dell'app che dice per colonna confronto, valore e testo (in [z]f `FileRows`): niente puntatori a
    funzione nel confronto (prove\tabella-misura.cpp);
  - la tabella, le colonne (`core/table-cols.cpp`): le definizioni `TableCols` (in [z]f
    `kCols`), la disposizione di una lista `TableLayout` (`tableColsPlace`, che con
    `TableCols::hideUnfit` nasconde le colonne che non stanno nemmeno al minimo,
    `tableColStart`/`End`, i bordi) e le colonne della finestra `TableWin` (larghezze scelte, colonne mostrate); le
    larghezze (`tableColSetWidth`, il trascinamento `tableDragStart`/`Move`/`End` su una struttura
    dell'app con i suoi bordi, in [z]f `FileEdges`; `tableColFit`, con `digitsWidth` di
    `core/text.cpp`); l'intestazione
    (`tableHeadDraw`, con l'imbuto del filtro); i menu delle colonne, dei gruppi e del filtro
    (`tableMenuCols`, `tableMenuGroups`, `tableMenuFilter`); le larghezze in `impostazioni.txt`
    (`tableColsSettingsText`, `tableColsSettingsApply`, fino a `COL_MAX`); la misura di un bordo qualsiasi
    che si trascina si tiene con `edgeChosen`, si scrive con `edgeText` e si rilegge con `edgeRead`: mai
    `lroundf` e `_wtoi`, che riaprono di un pixel diversa;
  - la tabella, le righe (`core/table-rows.cpp`): la geometria a linee di una lista `TableLines`
    (in [z]f data con `lines()`, che rilegge la vista corrente) e il campo del filtro
    `TableFilterBar`, che la lista dell'app eredita (casella dopo un clic, se l'app chiama
    `tableFilterPress`/`Drag`/`DragEnd`/`Key`/`Char`/`Paste`/`ClipRestore`/`Blur`: DESIGN comune §7; `tableFilterForget` dove
    cambia il filtro di cui la casella è la voce, per esempio al cambio di cartella);
    la selezione (`tableSel*`, `tableSelEach`), i
    gruppi nella geometria, lo scorrimento e il cursore in vista (`tableEnsureVisible`, con il
    richiamo `appRowShowEnd`), la tastiera per linee (`tableLineStep`/`tablePageStep`), la mappa dei
    posti delle liste allineate (`TableState::slot`, `tableSlotItem`/`tableSlotsInSpan`/`tableSlotAlong`/
    `tableSlotNearest`: la voce di un posto, i posti tra due posizioni, la posizione lungo l'asse, la voce
    più vicina a un posto, per il cursore che cambia lista; la usa il confronto di due cartelle), il disegno
    (`tableItemBgDraw`, `tableCursorDraw`, `tableGroupHeadsDraw`, `tableFilterBarDraw`, con il numero di
    righe del suggerimento dato dall'app, col richiamo `appKeysElsewhere` e con
    `tableFilterFieldAt`/`tableFilterClearAt` per il mouse); la barra di scorrimento della lista
    (`tableThumb`, `tableScrollBarDraw`, `tableScrollBarDown`/`Move`/`End`, Esc che annulla);
  - le scorciatoie (`core/shortcuts.cpp`): la tabella dell'app (in [z]f `kShortcuts`, data con
    `appShortcuts`) è l'elenco di riferimento. Ogni tasto può indicare la voce di menu che fa la
    stessa cosa: `menuAdd` la mostra da sola (`shortcutFor`), e una voce nuova con scorciatoia si
    collega lì, non si scrive a mano. Un tasto che esegue solo un comando si scrive con
    `K(comando, modificatori, tasto)` e l'app lo esegue con `shortcutCmd`; il nome si ricava dal
    tasto (`keyName`). A mano solo i tasti che dipendono dal contesto (frecce, Esc, Backspace…).
