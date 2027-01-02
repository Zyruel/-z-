// [z]f — stato dell'applicazione e dichiarazioni condivise tra i moduli.

// Comandi delle voci di menu (menu.cpp). Le scorciatoie accanto alle voci, e nei tooltip, vengono
// da kShortcuts (options.cpp), che le lega a questi id: un id è un comando, quindi due voci che
// mostrano tasti diversi hanno id diversi.
enum MenuId { M_OPEN = 1, M_OPENWITH, M_CUT, M_COPY, M_PASTE, M_COPYPATH, M_RENAME, M_DELETE, M_PROPS, M_MORE,
              M_NEWFOLDER, M_REFRESH, M_TERMINAL,
              M_NEWFILE,     // file vuoto nella cartella mostrata, subito da rinominare (shell.cpp)
              M_NEWTAB,      // cartella selezionata, o voce della barra laterale, in una nuova scheda
              M_FAV_TOGGLE,  // cartella corrente nei preferiti (Ctrl+D)
              M_FAV_SEL,     // cartella o file selezionato nei preferiti
              M_SIDE_OPEN, M_SIDE_UP, M_SIDE_DOWN, M_SIDE_REMOVE, M_SIDE_PROPS,
              M_SIDE_REVEAL, // preferito-file: la cartella che lo contiene, con il file selezionato
              M_TAB_NEW, M_TAB_CLOSE, M_TAB_OTHERS, M_OPTIONS, M_NEW_WINDOW,
              M_DROP_COPY, M_DROP_MOVE, M_DROP_LINK, M_DROP_CANCEL, // trascinamento col tasto destro
              M_GOTO,        // "Vai a" (goto.cpp)
              M_PREVIEW,     // pannello di anteprima (preview.cpp)
              M_PREVIEW_RIGHT, M_PREVIEW_BOTTOM, // sua posizione (˅ accanto a ◨)
              M_UNDO, M_REDO, // annulla, ripeti (fileops.cpp)
              M_ICONS_S, M_ICONS_M, M_ICONS_L, M_VIEW_LIST, M_VIEW_DETAILS, // viste: Icone (40, 70, 100%), Elenco, Dettagli
              M_NET_CONNECT, M_NET_DISCONNECT, M_NET_PLACE, // unità e percorsi di rete (sidebar.cpp)
              M_NET_RECONNECT, M_NET_PLACE_DEL, // voce non raggiungibile: ricollega; percorso di rete: nel Cestino
              M_LINK_OPEN,   // collegamento: cartella della destinazione, con la destinazione selezionata (links.cpp)
              M_TEXT_COPY, M_TEXT_ALL, // testo dell'anteprima: copia la selezione, seleziona tutto (preview.cpp)
              M_PROFILE, M_PROFILE_NEW, // tendina dei profili: un profilo (la voce i è PF.v[i]), "Crea profilo…" (profiles.cpp)
              M_SPLIT_RIGHT, M_SPLIT_DOWN, // menu delle schede: divide il riquadro attivo a destra, in basso (panes.cpp)
              M_CMP_WITH,    // menu delle schede e Alt+C: "Confronta con…", "Vai a" per scegliere la cartella di destra (la scheda del menu, o la cartella del riquadro attivo con Alt+C); goto.cpp
              M_CMP_WITH_SEL, // menu della lista, con una sola cartella selezionata: "Confronta con…" su quella cartella (Alt+C parte invece dalla cartella del riquadro)
              M_CMP_TO_RIGHT, M_CMP_TO_LEFT, // menu della lista e Ctrl+Alt+→ / ←, col confronto: le voci selezionate del riquadro di sinistra a quello di destra, e viceversa (compare.cpp)
              M_CMP_NEW,     // menu della lista, con due cartelle selezionate: "Confronta", apre la finestra del confronto (compare.cpp)
              // Comandi senza voce di menu: legano i loro tasti in kShortcuts ai tooltip
              M_BACK, M_FWD, M_UP, M_EDIT_PATH, M_SIDEBAR, M_FILTER_CLEAR, M_GOTO_NEWTAB, M_GOTO_ENTER,
              M_PANE_KEYS,   // Tab: la tastiera tra la lista e l'anteprima di una cartella (preview.cpp)
              M_PROFILE_MENU, // Ctrl+Shift+P: la tendina dei profili (profiles.cpp)
              M_PREVIEW_SWAP, // Alt+Shift+P: l'anteprima da destra in basso e viceversa
              M_PANE_NEXT, M_PANE_PREV, // F6, Maiusc+F6: il riquadro successivo, il precedente (panes.cpp)
              M_FONT_STEP, M_FONT_RESET, // Ctrl++ e Ctrl+−, Ctrl+0: dimensione del testo (M_FONT_STEP: la direzione la dà CmdCtx::dir)
              M_STATS,       // F12: il pannello delle statistiche e dei tempi
              M_TAB_NEXT, M_TAB_PREV, // Ctrl+Tab, Ctrl+Shift+Tab: la scheda successiva, la precedente
              M_COLUMN,      // menu delle colonne: M_COLUMN + COL_* mostra o nasconde quella colonna (columns.cpp)
              M_COLUMN_END = M_COLUMN + COL_COUNT,
              M_COLFILTER = M_COLUMN_END, // voce del menu del filtro di una colonna (PopupMenu::vals dice quale valore)
              M_GROUP_MENU,  // "Raggruppa per…" nel menu delle colonne: apre il menu dei gruppi
              M_GROUP,       // menu dei gruppi: M_GROUP + COL_* raggruppa per quella colonna, M_GROUP + COL_NAME nessun gruppo (thumbs.cpp)
              M_GROUP_END = M_GROUP + COL_COUNT };

// "Questo PC" per la shell: è una cartella virtuale, la si raggiunge col suo CLSID
static const wchar_t kThisPc[] = L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}";

// I tipi del menu nostro (PopupMenu::kind; il menu è in core/ui.h, i campi di [z]f in menu-extra.h).
// TEXT: il testo dell'anteprima; HEADER: le colonne, dall'intestazione; FILTER: il filtro di una
// colonna (target); GROUP: "Raggruppa per…"; POS: la posizione dell'anteprima, da non confondere con
// PopupMenu::preview (un menu aperto nell'anteprima); PROFILE: la tendina dei profili (profiles.cpp);
// SIDEGROUP: le voci di un gruppo della barra laterale, dal glifo nella banda a barra chiusa (target: SIDEGRP_*)
enum { MENU_LIST, MENU_SIDE, MENU_TAB, MENU_CRUMB, MENU_DROP, MENU_VIEW, MENU_PREVIEW_POS, MENU_HEADER, MENU_FILTER, MENU_GROUP, MENU_TEXT,
       MENU_PROFILE, MENU_SIDEGROUP };
enum { SIDEGRP_FAV, SIDEGRP_PC }; // i gruppi della barra laterale: Preferiti, Questo PC (con le unità)
// Gli id della conferma sul posto (UI.confirm, core/draw.cpp), una per finestra: il cestino del
// preferito i è CONFIRM_FAV + i, l'eliminazione del profilo i CONFIRM_PROFILE + i. A gruppi, perché il
// preferito 2 non si mostri armato quando lo è il profilo 2 (la barra laterale si disegna sotto la tendina)
enum { CONFIRM_FAV = 0, CONFIRM_PROFILE = 1 << 20 };

// Un passo della cronologia: la cartella e la voce che era sotto il cursore lasciandola, che
// Indietro e Avanti ritrovano per nome ("" = la prima); untouched: il cursore non era mai stato mosso,
// e in ordine per Destinazione la voce non si chiede (stepName)
struct HistStep { std::wstring path, sel; bool untouched = false; };

// La parte di una lista che è anche di una scheda: cartella, voci, e la tabella del motore
// (core/table.h: ordine, vista, selezione, scorrimento, filtri, gruppi, ordinamento). Base di
// ListPane (la lista) e di TabState (la scheda non attiva): cambiare scheda scambia questa base
// (tabSwap, tabs.cpp) e la cronologia. Le righe della tabella sono le voci di cur (FileRows,
// columns.cpp); lo scorrimento è verticale in Dettagli e Icone, orizzontale in Elenco (scrollOffset
// dice di quanto si spostano le voci in x e in y). Il filtro per testo è quello per nome; groupCol
// è della cartella (viste.txt), groupClosed della scheda; l'anteprima non ha gruppi
struct TabList : TableState {
    Listing* cur = nullptr;
    int zoom = 0;        // vista della cartella (thumbs.cpp, ZOOM_*)
    // Il cursore è stato mosso, o messo su una voce precisa, da quando si è entrati in questa cartella:
    // quello mai mosso è nato sulla prima voce (cursorHeld, app.cpp)
    bool cursorMoved = false;
    // Quanti gesti, in questa cartella, hanno cambiato la selezione senza muovere il cursore (clic nel vuoto, un
    // rettangolo che non tocca niente, Esc, Ctrl+A): li guarda selMark, perché col cursore mai mosso la selezione la
    // toglie e la rimette anche il programma
    uint32_t selGestures = 0;
};

// Stato di una scheda. Quello della scheda attiva vive direttamente in App (il codice della vista
// non sa nulla delle schede); cambiare scheda scambia i campi: O(1), nessuna copia.
static volatile LONG g_tabIds = 0; // del processo: un numero mai usato da nessuna finestra
struct TabState : TabList {
    // Chi è la scheda, anche quando chiudendone una prima cambia il suo indice (l'esito di un lavoro
    // la ritrova così). Ogni scheda costruita ne ha uno nuovo; spostarla lo conserva.
    uint32_t id = (uint32_t)InterlockedIncrement(&g_tabIds);
    std::vector<HistStep> back, fwd;
    // L'ordinamento è tornato per nome mentre la scheda non era attiva (la sua colonna è stata
    // nascosta): l'ordine delle voci si rifà quando torna attiva, prima che la si veda
    bool resort = false;
    // Da caricare quando diventa attiva: scheda aperta in background, o lasciata a metà caricamento
    bool pending = false;
    std::wstring pendingPath; // "" = Questo PC
    std::wstring pendingSelect; // voce da selezionare all'arrivo
    bool pendingAsk = false; // il percorso viene da fuori e può essere un file (A.loadAsk, ListRequest::ask)
    int pendingHistory = 0;
    std::wstring pendingMoved; // A.movedTo della scheda lasciata a metà caricamento
};

// Cartelle tra le voci della vista, per i contatori della barra in fondo (viewDirs, render.cpp): si
// contano di nuovo solo quando cambiano Listing o numero di voci, o se dirty (un filtro diverso può
// dare lo stesso numero di voci, ma non le stesse; un Listing nuovo può stare all'indirizzo di prima)
struct ViewCounts { const Listing* forList = nullptr; size_t n = 0; int dirs = 0; bool dirty = true; };

// Una lista di voci con la sua geometria. Quella principale vive nei campi di App (il codice della
// lista non sa di altre liste); l'anteprima di una cartella (preview.cpp) ha la sua, e per
// disegnarla o agirci la si scambia con quella di App per la durata di un PaneScope: così ogni
// funzione della lista (voci, selezione, menu, rettangolo, comandi) vale anche nell'anteprima, come
// le schede con TabState. Fuori da un PaneScope, App è sempre la lista principale.
// App eredita da ListPane: lo scambio è di una riga (paneSwap) e il codice della lista resta scritto
// con A. La navigazione della lista principale (cronologia, caricamento, osservatore) è in ListNav,
// che il PaneScope non scambia: l'anteprima non naviga.
// La parte che è anche della scheda (TabList) è la base: vedi tabSwap.
// Le colonne di Dettagli (colX, colWd: core/table-cols.cpp, layoutItems) sono nella base TableLayout;
// la geometria delle voci, l'hover, il cursore che scivola (core/table-rows.cpp, layoutItems) nella
// base TableLines; il campo del filtro nella barra in fondo (drawBarFilter) nella base TableFilterBar.
struct ListPane : TabList, TableLayout, TableLines, TableFilterBar {
    double filterMs = 0; // F12: ultimo filtro applicato (applyFilter)
    ViewCounts counts;   // cartelle tra le voci della vista (viewDirs)
    HoverFade linkFade;
    int linkHover = -1;               // destinazione di un collegamento sotto il mouse (links.cpp)
    float listFade = 1;               // lista nuova che entra in dissolvenza
    bool renaming = false;
    bool renameMerge = false; // rinomina partita da sola dopo Nuova cartella o Nuovo file: con la creazione è una voce sola di Annulla
    TextField renameField;
    int renameEntry = -1;
    // Geometria (layoutItems), oltre a quella di TableLines: le voci stanno su linee, righe in
    // Dettagli (una voce ciascuna) e in Icone (perLine voci), colonne di perLine voci in Elenco, che
    // scorre in orizzontale (across). listR, in TableLines, è il bordo destro della lista con la barra
    // di scorrimento (dopo: l'anteprima)
    float nameEnd = 0;               // fine del testo del nome (prima della colonna successiva)
    float thumbPx = 0;               // il riquadro della miniatura in Icone
    // Elenco e Icone: etichette di ordinamento nell'intestazione, sortN, con la loro colonna (sortC)
    // e il loro inizio (sortX; sortX[sortN] è la fine dell'ultima)
    float sortX[COL_COUNT + 1] = {};
    int sortC[COL_COUNT] = {}, sortN = 0;
};

// Il confronto della data che watchCheck chiede all'osservatore di una lista (watch.cpp): la data della
// lettura. La scrive il thread UI e la legge il thread dell'osservatore, con Interlocked. Uno per
// osservatore (ogni riquadro ha il suo, e muore con lui), e il thread ne tiene una copia del shared_ptr
struct WatchCheck { volatile LONG64 since = 0; };

// L'osservatore della cartella mostrata dall'anteprima, uno per Preview (watch.cpp). gen viene da
// workGen, unica nel processo, perché WM_APP_PVCHANGED dica di quale riquadro è
struct PvWatch {
    HANDLE stop = nullptr;
    uint64_t gen = 0;
    std::wstring path;
    bool changePending = false; // una rilettura aspetta il timer 17: le notifiche intanto si sommano
    bool off = false;           // l'osservatore si è perso: F5 riprova, come per la lista (watching)
};

// La navigazione di una lista: cronologia, caricamento, osservatore, voce attesa alla rilettura. Della
// lista principale (base di PaneState, quindi di App); un riquadro non attivo la tiene nel suo
// PaneState (Pane::st).
// Non è in ListPane perché il PaneScope dell'anteprima non deve scambiarla: chi gira nello scope
// (notice, hereNow, selMark…) guarda il caricamento della lista principale, e l'anteprima non naviga
struct ListNav {
    std::vector<HistStep> back, fwd;
    uint64_t gen = 0;
    // L'osservatore della lista (watch.cpp): uno per riquadro, sulla cartella della sua scheda attiva.
    // stop, thread e check sono dei thread di lavoro finché non si fermano; path è la cartella che
    // guarda (watchingPath); chk il confronto della data, condiviso con il thread (watchCheck)
    HANDLE watchStop = nullptr, watchThread = nullptr, watchCheckEv = nullptr;
    std::wstring watchPath;
    std::shared_ptr<WatchCheck> watchChk;
    bool loading = false;
    double loadStart = 0;
    std::wstring loadPath;       // cartella in caricamento (navigazione, non ricarica)
    bool loadAsk = false;        // …e la sua lettura chiede se è un file (ListRequest::ask): una scheda lasciata a metà se lo ricorda
    int pendingHistory = 0;      // 0 = nessuna, 1 = push su back, 2 = da back, 3 = da forward
    std::wstring pendingSelect;
    // Aggiornamento in tempo reale
    uint64_t watchGen = 0;
    bool watching = false, changePending = false, refreshInFlight = false, refreshAgain = false;
    bool watchChecked = false;   // l'osservatore ha già confrontato la data con una lettura (watchCheck)
    std::wstring movedTo;        // la cartella aperta spostata durante un caricamento: la si segue se si resta qui
    double changeAt = 0, refreshStart = 0, refreshLatency = 0;
    // Ultimo cambiamento: una notifica dell'osservatore (onDirChanged) o uno saputo senza notifica
    // (onDirMoved, listSelectNow durante un'apertura). onListing sa se è arrivato dopo l'inizio della lettura
    double changeLast = 0;
    int refreshCount = 0, notifyCount = 0, watchMissed = 0; // watchMissed: WATCH_MISSED (F12)
    std::wstring selectAfterRefresh; // dopo nuova cartella, Annulla, copia "nome (2)": dove mettere il cursore alla rilettura
    std::wstring selectAfterNote;    // copia "nome (2)": l'avviso se la voce c'è ma non si vede (listReload)…
    bool selectAfterQuiet = false;   // …e solo quello, senza cursore (selezione cambiata); conta solo con la nota
    bool renameAfterRefresh = false; // nuova cartella o nuovo file: rinomina appena compare
};

// Livelli di zoom della lista (Ctrl+rotellina): Dettagli 0%, Elenco 10%, poi Icone da 20% a 100%
// (lato delle miniature in ui::THUMB_PX). Le scorciatoie delle icone portano a 40, 70 e 100%.
enum { ZOOM_DETAILS = 0, ZOOM_LIST = 1, ZOOM_ICONS = 2, ZOOM_MAX = 10,
       ZOOM_SMALL = 4, ZOOM_MEDIUM = 7, ZOOM_LARGE = 10 };

// Dopo un aggiornamento, un'altra finestra da riaprire: la sua riga "finestra=" e le sue schede
// (riavvio-<pid>.txt, onStartTabs → restartOpenRest)
struct RestartRest { std::wstring place; std::vector<std::wstring> lines; };

// I riquadri di una finestra come si salvano (schede.txt, riavvio-<pid>.txt, profili.txt; formato in
// tabs.cpp, "riapertura delle schede"): l'albero delle divisioni, nello stesso ordine dei nodi di
// A.paneTree (una foglia, a < 0, è il riquadro con il suo numero d'ordine tra le foglie), e per ogni
// riquadro le schede e le righe della sua anteprima. Una finestra senza albero ha un riquadro solo
struct SavedTab { std::wstring path, select; };
struct SavedNode { int a = -1, b = -1; bool down = false; float frac = 0.5f; };
struct SavedPane { std::vector<SavedTab> tabs; int active = 0; std::vector<std::wstring> prev; };
struct SavedLayout {
    std::vector<SavedNode> tree; // vuoto con un riquadro solo
    std::vector<SavedPane> panes;
    int active = 0;              // il riquadro attivo
};
enum { PR_REPLACE, PR_ADD, PR_APPLY }; // panesRestore: finestra appena nata senza cartella, con una cartella già in arrivo, un profilo in una finestra che c'è

// Lo stato di un riquadro (DESIGN §7, "Riquadri") che vive nei campi di App quando il
// riquadro è attivo: la lista e la sua navigazione (le basi), le schede e l'anteprima (aperta,
// posizione, misure). Il resto del riquadro (CrumbBar, Preview, texture dell'anteprima) è in Pane
struct PaneState : ListPane, ListNav {
    // Schede: tabs[tab] è un guscio vuoto, lo stato vivo della scheda attiva è nelle basi ListPane e ListNav
    std::vector<TabState> tabs = std::vector<TabState>(1);
    int tab = 0;
    int tabOpenAfter = -1;            // ultima scheda aperta in background da quella attiva
    // Pannello di anteprima (preview.cpp), del riquadro: aperta, posizione e misure sue (DESIGN §7).
    // Quelle del riquadro attivo si leggono e si salvano in impostazioni.txt
    bool prevOpen = false;            // scelto dall'utente (Alt+P), in impostazioni.txt
    bool prevBottom = false;          // posizione scelta: sotto la lista invece che a destra (anteprima_posizione)
    float prevWidth = ui::PREVIEW_W;  // larghezza scelta a destra (px a scala 100%, in impostazioni.txt)
    float prevHeight = ui::PREVIEW_H; // altezza scelta in basso (px a scala 100%, anteprima_altezza)
    // Rettangolo mostrato, dall'intestazione al fondo del riquadro (layout). prevW è 0 se il
    // pannello è chiuso o non c'è spazio, in tutte e due le posizioni
    float prevX = 0, prevY = 0, prevW = 0, prevH = 0;
    // Geometria del riquadro (layout, panes.cpp). Il rettangolo dall'albero delle divisioni, a destra
    // della barra laterale; la sua fila di schede da rowX0 a rowX1 (nel riquadro in alto a sinistra
    // comincia al bordo della finestra, sopra la barra laterale) e la riga del percorso da paneX a rowX1.
    // Sotto le righe, da bodyY, intestazione, lista e anteprima
    float paneX = 0, paneY = 0, paneW = 0, paneH = 0, rowX0 = 0, rowX1 = 0;
    float tabY = 0, pathY = 0, bodyY = 0;
    // In alto (la sua fila di schede è barra del titolo: si trascina la finestra), in alto a sinistra
    // (▯, profili), in alto a destra (– □ ×)
    bool topRow = true, firstPane = true, lastPane = true;
    float tabStripX = 0, tabStripW = 0;    // schede del riquadro (titleLayout)
    float tabLineX = -1, tabLineW = 0;     // indicatore della scheda attiva che scorre
    float footY = 0;                       // fondo della barra di stato: il riquadro, o l'anteprima in basso
    float viewX = 0, viewW = 0;            // controllo della vista nella barra di stato (render lo misura)
    // L'avviso in basso (notice): del riquadro da cui viene, che lo mostra nella sua barra anche se
    // non è attivo (DESIGN §7, "Avvisi dei riquadri"). Non è in ListPane: scritto dentro il PaneScope
    // dell'anteprima, resta del riquadro
    Notice note;               // scade a note.until (panesNoticeTimer)
    bool noticeKeep = false;   // l'avviso resta all'arrivo della prossima cartella (cartella sparita)
    uint64_t noticeGen = 0;    // gen del caricamento in corso quando è arrivato l'avviso (0: nessuno)
    // Il ripiego sulla cartella utente (onListing) vale una volta per riquadro: con più riquadri
    // riaperti, ognuno con la sua cartella sparita, ognuno deve poter ripiegare
    bool fellBack = false;
};

// Un riquadro della finestra (panes.cpp). Quello attivo vive nei campi di App (la base PaneState),
// in *t_cb (crumbs.cpp), in *t_pv (preview.cpp) e nella texture dell'anteprima in G: qui ne resta
// un guscio vuoto, come per le schede. Gli altri vivono qui, e per consegnar loro un risultato (o
// disegnarli) li si rende attivi per un momento con un PaneOn. Con un riquadro solo c'è solo il
// guscio, e [z]f è com'era prima dei riquadri
struct CrumbBar;
struct Preview;
static volatile LONG g_paneIds = 0; // del processo, come g_tabIds
struct Pane {
    uint32_t id = (uint32_t)InterlockedIncrement(&g_paneIds);
    PaneState st;
    CrumbBar* cb = nullptr;           // di proprietà del riquadro quando non è attivo (panesFree)
    Preview* pv = nullptr;
    ID3D11Texture2D* prevTex = nullptr;
    ID3D11ShaderResourceView* prevSrv = nullptr;
};
// Un nodo dell'albero delle divisioni (panes.cpp). Una foglia (a < 0) è il riquadro con quell'id; una
// divisione ha due figli, a sinistra e a destra (down: sopra e sotto), e la frazione dello spazio che
// va al primo. x, y, w, h: il suo rettangolo all'ultimo layout (per i bordi da trascinare)
struct PaneNode {
    int a = -1, b = -1;
    uint32_t pane = 0;
    bool down = false;
    float frac = 0.5f;
    float x = 0, y = 0, w = 0, h = 0;
};

// Una scheda trascinata (tabdrag.cpp, DESIGN §7, "Barra del titolo"). La scheda si riconosce per il suo
// id (TabState::id) e il riquadro per il suo (Pane::id): gli indici cambierebbero. Partenza sempre nel
// riquadro attivo: il clic che l'ha afferrata l'ha già reso tale
enum TabDropKind { TDK_NONE, TDK_HOME, TDK_SLOT, TDK_SPLIT, TDK_WINDOW }; // fuori, dove già sta, tra due schede (o "sposta qui"), su una guida di lato
enum { TDG_LEFT, TDG_RIGHT, TDG_UP, TDG_DOWN, TDG_HERE, TDG_COUNT }; // le guide di un riquadro: i quattro lati (come TabDragState::side) e "sposta qui"
struct TabDragState {
    bool armed = false;      // premuta una scheda: oltre la soglia di Windows si trascina
    bool on = false;         // si trascina
    POINT down = {}, pt = {};
    uint32_t tabId = 0, pane = 0;
    std::wstring title;
    int kind = TDK_NONE;
    uint32_t dstPane = 0;    // il riquadro della destinazione (Pane::id)
    int slot = 0;            // TDK_SLOT: il posto tra le schede, 0 prima della prima… n dopo l'ultima
    int side = 0;            // TDK_SPLIT: il lato da cui nasce il riquadro nuovo: 0 sinistra, 1 destra, 2 sopra, 3 sotto
    int guide = -1;          // la guida sotto il mouse (TDG_*, in dstPane); -1 nessuna
    double guidesAt = 0;     // quando sono comparse le guide (panelEnter)
    HoverFade guideHover;    // il colore della guida scelta entra e quello della lasciata esce; chiave: indice del riquadro * TDG_COUNT + guida
    bool busy() const { return armed || on; } // col tasto sinistro in mano ai tasti del mouse, alla rotellina e ai tasti laterali non si risponde
};

// Una riga del confronto (compare.cpp, DESIGN §10, "Liste allineate"): un nome, con la sua voce nel primo
// riquadro (a) e nel secondo (b), CMP_NOENT dove non c'è, e lo stato che hanno in comune (CMP_DIFF, CMP_ONLY,
// CMP_SAME; le coppie che chiedono il disco partono CMP_BUSY e prendono CMP_SAME, CMP_DIFF, CMP_DIRDIFF o CMP_OVER
// dal secondo thread). 12 byte per nome
constexpr uint32_t CMP_NOENT = UINT32_MAX;
struct CmpRow { uint32_t a = CMP_NOENT, b = CMP_NOENT; uint8_t stato = 0; };
// Una riga in lettura, con l'anello nella colonna di mezzo (cmpRingsSet): row in cmpRows, a e b le voci dei due lati,
// from quando è comparso (almeno un giro), live se c'è nell'ultimo messaggio del lavoro o è la visita in corso (CmpVisit)
struct CmpRing { uint32_t row = 0, a = CMP_NOENT, b = CMP_NOENT; double from = 0; bool live = false; };
// La cartella che il lavoro lungo sta visitando, scritta dal suo thread e letta dal timer 28 sul thread UI: una
// visita ferma in una sola chiamata del disco non manda messaggi, e senza questo l'anello non nascerebbe mai
// (since: GetTickCount64 dell'inizio, 0 nessuna visita; row: la riga di cmpRows)
struct CmpVisit { volatile LONG64 since = 0; volatile LONG row = 0; };

// Una voce della copia del confronto (Copia → e Copia ←, compare.cpp → fileops.cpp, syncCopyStart): il percorso
// d'origine e lo stato che aveva (CMP_ONLY: solo qui; CMP_DIFF: diversa, sostituisce quella di fronte; CMP_SAME:
// una cartella che c'è dalle due parti; le altre non partono)
struct SyncItem { std::wstring src; uint8_t state = 0; };

// Due file uguali per il confronto (DESIGN §10, "Che cosa vuol dire diverso"). Un posto solo, per le due
// scelte: lo stato delle righe (cmpStateOf, compare.cpp), la visita delle cartelle (cmpTree, comparefs.cpp) e la
// copia che ricontrolla il disco (runSync, fileops.cpp). Il disco qui non si tocca: dice solo se basta ciò che
// si sa (dimensione e data) o se il contenuto deve decidere (CMF_READ, e lo legge un thread: cmpFilesEqual)
enum : uint8_t { CMF_DIFF = 0, CMF_SAME, CMF_READ };
// Dimensione o data (byContent false): la stessa dimensione e la data di modifica entro ui::CMP_MTIME_TOL.
// Per contenuto: la dimensione diversa è già "diverso", la stessa dimensione chiede la lettura; la data non conta
static inline uint8_t cmpSameFile(uint64_t size1, uint64_t mtime1, uint64_t size2, uint64_t mtime2, bool byContent) {
    if (size1 != size2) return CMF_DIFF;
    if (byContent) return CMF_READ;
    return (mtime1 > mtime2 ? mtime1 - mtime2 : mtime2 - mtime1) <= ui::CMP_MTIME_TOL ? CMF_SAME : CMF_DIFF;
}

// Le due scelte di Copia → e Copia ← del confronto (DESIGN §10, "Proposta"), in un posto solo per cambiarle
// (le leggono compare.cpp, per sapere quali cartelle saltare, e fileops.cpp, runSync):
// - true: una voce "diversa" sostituisce quella di fronte a copia riuscita, mettendo la vecchia nel Cestino
//   senza una finestra della shell, e la copia si annulla anche con le sostituzioni (la vecchia torna). Dove il
//   Cestino non c'è la vecchia, a copia riuscita, va via per sempre e l'avviso lo dice. false: la sostituzione la
//   chiede la shell come per ogni copia (Sostituisci, Salta, Mantieni entrambi) e non si annulla
// - true: una cartella che c'è dalle due parti si unisce (la shell chiede i conflitti file per file). false: si
//   salta, come una voce uguale: il suo contenuto lo guarderà il confronto delle cartelle con differenze
constexpr bool CMP_COPY_RECYCLES_OLD = true;
constexpr bool CMP_COPY_MERGES_DIRS = false;

// Il collegamento di due riquadri (pair.cpp, DESIGN §10): una coppia per finestra. I riquadri e le
// schede si riconoscono per id (Pane::id, TabState::id: gli indici cambierebbero), le radici sono le
// cartelle di quando si è collegato. Il collegamento riguarda la scheda attiva dei due riquadri
struct PairState {
    bool on = false;
    uint32_t pane[2] = {}, tab[2] = {};
    std::wstring root[2];
    // La radice è il percorso chiesto (la lista non era ancora arrivata): alla prima lista si prende la forma di
    // Listing::path, che può differire (maiuscole, \\?\, nome corto) e che pairNavigated confronta
    bool rootAsked[2] = {};
    // La lettura in corso di un riquadro l'ha chiesta il collegamento (non l'utente): una navigazione
    // dell'altro lato la sostituisce, una dell'utente no (pairNavigated)
    bool following[2] = {};
    // Il confronto (compare.cpp): acceso sopra il collegamento, che lo scioglie con sé. cmpGen: la richiesta
    // più recente al thread, quella che il risultato deve avere per valere; cmpMs/cmpSnapMs/cmpN: l'ultimo
    // calcolo (thread), la copia delle liste che lo precede (UI) e le voci dei due lati, per F12
    bool compare = false;
    uint64_t cmpGen = 0;
    double cmpMs = 0, cmpSnapMs = 0;
    uint32_t cmpN = 0;
    // Le righe unite per nome dell'ultimo risultato (cmpRows: dall'unione sul thread) e le liste a cui
    // appartengono (Listing::id, e cmpLen: quante voci avevano; 0: nessuna riga). Le prime cmpDirs righe
    // sono cartelle. Sul thread UI; vecchie appena una delle due liste cambia
    std::vector<CmpRow> cmpRows;
    uint32_t cmpLen[2] = {};
    uint64_t cmpId[2] = {};
    uint32_t cmpDirs = 0;
    // Il lato (0 o 1) che comanda lo scorrimento comune (ordine, gruppi e filtri sono della coppia): il riquadro
    // attivo se è uno dei due, altrimenti l'ultimo che lo è stato
    int lead = 0;
    double cmpViewMs = 0; // F12: l'ultima vista allineata (ordine, filtro, gruppi e i due riquadri)
    double cmpCarryMs = 0; // F12: l'ultima volta che una rilettura ha portato lo stato e le righe di prima (cmpCarry)
    double cmpColMs = 0, cmpColMax = 0; // F12: il disegno della colonna di mezzo (cmpColDraw), l'ultimo frame e il peggiore dall'ultimo azzeramento
    // Il lavoro lungo che segue (compare.cpp, cmpDeepRun): il contenuto dei file della stessa dimensione e le
    // cartelle con differenze. cmpLatest: l'ultima generazione, letta dal thread per smettere appena una nuova
    // la supera (navigazione, rilettura, confronto spento); cmpBusy: le righe ancora "in calcolo"; il resto, F12
    std::shared_ptr<volatile LONG64> cmpLatest;
    uint32_t cmpBusy = 0, cmpDeepFiles = 0, cmpDeepDirs = 0;
    uint64_t cmpDeepBytes = 0, cmpDeepEntries = 0;
    double cmpDeepMs = 0, cmpDeepPrepMs = 0; // il thread; e la preparazione dei lavori sul thread UI (cmpDeepStart)
    // L'avanzamento del lavoro lungo (DESIGN §7, "Confrontare"): quanto c'è da fare (i lavori dei file e delle cartelle,
    // non le righe decise subito), le coppie di file decise (cmpDeepDirs: le cartelle), quando è partito (0: nessuno) e le
    // righe in lettura, con l'anello nella colonna di mezzo
    uint32_t cmpProgFiles = 0, cmpProgDirs = 0;
    uint64_t cmpDeepPairs = 0;
    double cmpDeepFrom = 0;
    std::vector<CmpRing> cmpRings;
    std::shared_ptr<CmpVisit> cmpVisit; // la visita in corso del lavoro (nessuna se non c'è il lavoro)
    bool cmpTickShown = false;          // il timer 28 ha già fatto comparire l'avanzamento di questo lavoro
    bool cmpCursorDue = false; // il primo calcolo è finito: la regola della prima voce in vista si rifà con la vista (cmpViewWhenIdle)
};

// Un'eliminazione chiesta (delAsk, fileops.cpp): la lista che la chiede e il suo numero, per selMark
struct DelAsk {
    std::wstring key; // "" se la cartella non si vede
    uint32_t n = 0;
};

// Lo stato di una finestra. Lo stato dell'interfaccia (finestra, scala, tema, frame, GPU, F12, menu…)
// è nella base UiState (core/ui.h), che il motore legge con UI; il riquadro attivo (lista principale,
// navigazione, schede, anteprima) nella base PaneState; le colonne della finestra nella base TableWin
// (core/table-cols.cpp). Tutte si scrivono anche con A.
struct App : UiState, PaneState, TableWin {
    TabDragState tdrag;       // scheda trascinata (tabdrag.cpp)
    bool lnkTimer = false;    // timer 27 armato (links.cpp): riarmarlo a ogni lotto lo rimanderebbe di continuo
    PairState pair;           // i due riquadri collegati (pair.cpp)

    double groupMs = 0;               // F12: ultimo raggruppamento (in applyFilter)
    // Intestazione di un gruppo sotto il mouse (indice in groups) e premuta col tasto sinistro: il
    // clic vale al rilascio, se non è partito il rettangolo (groupToggle). La premuta si ricorda col
    // valore, la cartella e la colonna, non con l'indice e il Listing: una ricarica tra pressione e
    // rilascio (una cartella che cambia di continuo) rifà i gruppi e A.cur, ma il clic resta valido.
    // Della finestra (un mouse solo), non della lista: il PaneScope non li scambia, e la pressione,
    // scritta nello scope, e il rilascio, letto fuori, vedono gli stessi campi
    int groupHover = -1;
    bool groupPressed = false;
    TableValue groupPressV;
    std::wstring groupPressPath;
    int groupPressCol = -1;
    // Ora dell'ultimo clic su un'intestazione: chiudere un gruppo può far scorrere la lista (in fondo
    // il contenuto si accorcia), e il secondo clic di un doppio clic non deve aprire la voce finita sotto
    double groupClickAt = -1e9;
    double verbMs = 0;   // comando della shell senza menu (Shift+Canc, Proprietà): preparazione sul thread
    int verbItems = 0;

    double sortMs = 0;
    bool timesBar = false;        // barra dei tempi sopra la barra di stato (opzione, barra_tempi)
    double dropMs = 0, dropRegisterMs = 0; // trascinamento: ultimo rilascio (sul thread), registrazione OLE
    double dropUiMax = 0;         // trascinamento: chiamata più lenta sul thread dell'interfaccia
    // "Vai a" (F12): apertura, ricerca a ogni tasto, lettura delle sottocartelle sul thread
    double gotoOpenMs = 0, gotoSearchMs = 0, gotoSearchMax = 0, gotoReadMs = 0;
    int gotoCands = 0, gotoReadDirs = 0;

    HoverFade tabFade;
    HoverFade tabBtnFade;             // + e × delle schede (0 = +, i + 1 = × della scheda i)
    int wheelAcc = 0;                 // Ctrl+rotellina: rotelline ad alta risoluzione

    // Schede (le schede stesse sono del riquadro, in PaneState): quella sotto il mouse e i suoi pulsanti
    int tabHover = -1;
    bool tabCloseHover = false, tabPlusHover = false;

    // Riquadri (panes.cpp): panes[pane] è il guscio di quello che vive nei campi di App. Una
    // generazione nuova (workGen) è unica nel processo, quindi tra tutti i riquadri: lettura della
    // lista, osservatore, anteprima e menu del percorso ritrovano così il riquadro che l'ha chiesta
    std::vector<Pane> panes = std::vector<Pane>(1);
    int pane = 0;
    // L'albero delle divisioni (panes.cpp): vuoto con un riquadro solo; la radice è il nodo 0
    std::vector<PaneNode> paneTree;
    // Bordo tra due riquadri trascinato (il nodo della divisione, -1 nessuno): punto
    // di partenza e frazione di prima (Esc ci torna)
    int paneDrag = -1, paneDragAt0 = 0;
    float paneDragFrac0 = 0;

    // Barra laterale: aperta, larghezze, scorrimento e hover sono del motore (UI.sidebar, core/ui.h).
    // Gli indici di hover (UI.sidebar.hover) sono quelli di sideHit: favs, Questo PC, drives; -3 titolo
    // Preferiti, -2 freccia di Questo PC
    std::vector<SideItem> favs, drives;
    bool favOpen = true, drvOpen = true; // barra laterale aperta: preferiti, ramo delle unità sotto Questo PC
    // Preferiti col mouse (sidebar.cpp): premuto (al rilascio ci va; trascinato cambia posto),
    // punto di partenza, posizione d'inserimento durante il trascinamento (0…n, -1 se non si
    // trascina); cestino sotto il mouse. Il cestino già cliccato una volta è la conferma sul posto
    // del motore (UI.confirm, CONFIRM_FAV)
    int favPress = -1, favPressX = 0, favPressY = 0, favDropAt = -1;
    int favTrashHover = -1;
    // Posto del cestino deciso all'ingresso del mouse nel preferito (favTrashPinAt), per percorso: a
    // sinistra della colonna delle frecce se lì c'erano il glifo o l'anello. Due, come HoverFade:
    // la voce sotto il mouse e quella il cui cestino sta uscendo
    struct FavTrashPin { std::wstring path; bool left = false; } favTrashPins[2];
    int sideOffHover = -1; // glifo "non raggiungibile" sotto il mouse (sideOffAt)
    HoverFade sideGlyphFade; // fondo del glifo sotto il mouse: cestino della voce i (2i), "non raggiungibile" (2i + 1)
    uint64_t sideGen = 0;
    double sideLoadedAt = -1e9;
    double sideMs = 0, sideSlowMs = 0; // F12: lettura delle voci locali, ultimo giro di quelle lente (thread)
    int sideSlowN = 0;                 // F12: voci lente lette nell'ultimo giro
    // F12: ultimo "Ricollega…", dal clic all'arrivo dell'esito e l'esito stesso (UI), col codice di Windows
    double netReconnectMs = -1, netDoneMs = 0;
    DWORD netReconnectErr = 0;
    // F12: ultimo preferito-file aperto, sul thread dal clic all'esito (attributi e shell), e il codice
    double favOpenMs = -1;
    DWORD favOpenErr = 0;
    bool favsReady = false;          // preferiti letti dal file (o creati al primo avvio)
    bool sideFastDone = false;        // prima lettura veloce (file e lettere delle unità) arrivata
    // L'avviso degli errori dell'avvio (sidebar.cpp, startErrShow). unread: i file dei dati che ci sono e non si sono
    // letti ("viste", "recenti"), con l'avviso di quando è uno solo; startErrs: le altre frasi, finché non scade
    struct Unread { std::wstring what, alone; };
    std::vector<Unread> unread;
    std::vector<std::wstring> startErrs;
    std::wstring startNote;           // il testo dell'ultimo, per sapere se è ancora quello nella barra
    double startUntil = 0;
    bool startHold = false;           // nessun tasto né clic da quando è comparso: un'informazione non lo copre (notice)
    std::wstring favsUnread;          // preferiti.txt non letto: la sua frase (vuota: letto)
    std::wstring restartUnread;       // riavvio-<pid>.txt non letto, lo stesso: lo rilegge sideRun
    bool restartLeft = false;         // riavvio-<pid>.txt rimasto sul disco senza servire più: lo toglie sideRun
    bool sideStarted = false;         // il thread della barra parte solo dopo il primo frame

    // Le colonne della finestra (larghezze scelte, quelle da mostrare, bordi, imbuto) sono nella base
    // TableWin (core/table-cols.cpp; i valori della prima volta da kCols, winStateNew). colDrag può
    // essere anche EDGE_SIDE o EDGE_PREVIEW, i bordi dei pannelli (listmouse.cpp)
    bool showExt = true; // le estensioni nei nomi
    // Destinazione dei collegamenti (links.cpp): premuta col tasto sinistro (vale al rilascio, se non è
    // partito il rettangolo; della finestra come i gruppi premuti), con il Listing::id della lista
    // premuta (un Listing nuovo può riprendere l'indirizzo); ultimo clic (il doppio clic che segue non
    // apre la voce che intanto è arrivata sotto il mouse)
    int linkPress = -1;
    uint64_t linkPressFor = 0;
    double linkClickAt = -1e9;
    // Trascinamento di un bordo (TableWin): Destinazione cede lo spazio, la sua larghezza mostrata
    // alla pressione e il valore scelto prima (colSetWidth)
    float colDragLinkW0 = 0, colDragLinkSaved = 0;
    double mqMs = 0, mqMax = 0;       // selezione col rettangolo: aggiornamento a ogni movimento (F12)
    double crumbMs = 0, crumbMax = 0; // barra del percorso: segmenti e posizioni, a ogni frame (F12)

    // Pannello di anteprima (preview.cpp): aperto, posizione e misure sono del riquadro (PaneState);
    // la vista delle cartelle e l'anteprima formattata sono della finestra
    int prevZoom = 0;                // vista delle cartelle nell'anteprima, una per il pannello (anteprima_vista)
    bool prevFormat = true;           // anteprima formattata: JSON e XML con i colori e i nodi richiudibili, Markdown letto (anteprima_formattata)
    // F12: ultima anteprima (lettura e decodifica sul thread, texture sul thread UI), primo caricamento di WIC
    const wchar_t* prevKind = nullptr;
    double prevReadMs = 0, prevDecodeMs = 0, prevTexMs = 0;
    double prevLayoutMs = -1;               // impaginazione del Markdown letto (UI); -1: nessuna ancora
    double textCopyMs = -1;                 // ultima copia del testo dell'anteprima (UI, fino al thread degli appunti)
    int textCopyChars = 0;                  // …e i suoi caratteri
    double prevPaneMs = 0, prevPaneMax = 0; // F12: disegno della lista dell'anteprima (UI, per frame)
    // F12: aggiornamento automatico dell'anteprima di una cartella, come quello della lista
    int prevNotifyCount = 0, prevRefreshCount = 0;
    double prevChangeAt = 0, prevRefreshStart = 0, prevRefreshLatency = 0;

    // Vista (thumbs.cpp): un livello di zoom per cartella (viste.txt). 0 Dettagli, 1 Elenco, poi
    // Icone da 20% a 100% (ZOOM_* più sotto)
    struct FolderView { uint32_t use; int zoom; int group = -1; };
    std::unordered_map<std::wstring, FolderView> viewFolders; // cartelle non in Dettagli o raggruppate (minuscole) → ultimo uso, zoom, colonna dei gruppi
    uint32_t viewUse = 0;             // contatore dell'ultimo uso (si tengono le più recenti)
    bool viewsReady = false;          // viste.txt letto all'avvio
    // Righe "griglia" di viste.txt (prima della 1.0.0-beta.6): lo zoom che valgono, dalla vecchia
    // griglia_dimensione di impostazioni.txt (letta prima di viste.txt); senza, Icone medie
    int gridLegacyZoom = ZOOM_MEDIUM;
    bool viewHover = false;
    HoverFade viewFade;
    // F12: per fonte (0 cache di Windows, 1 WIC, 2 shell, 3 icone) tempo totale e numero sul thread;
    // texture sul thread UI (ultimo frame e peggiore); memoria; prima schermata completa
    struct ThumbStats {
        double ms[4] = {}; int n[4] = {}, miss = 0, failed = 0;
        double texMs = 0, texMax = 0, firstMs = 0, atlasMs = 0; // atlasMs: creazione di un atlante delle miniature, 64 o 16 MB (UI)
        double syncMs = 0, syncMax = 0, cellsMs = 0, cellsMax = 0; // thread UI: risultati e richieste (thumbsBeginFrame + thumbsFrame), disegno delle voci
        double beginMs = 0; // il pezzo di syncMs di thumbsBeginFrame (risultati, potature), una volta per frame
        int inRam = 0, onGpu = 0, threads = 0;
        double ramMB = 0, vramMB = 0;
    } th;

    // Operazioni sui file e annulla (fileops.cpp)
    bool undoPersist = false;         // la cronologia sopravvive al riavvio (annulla.txt), in impostazioni.txt
    bool undoUnread = false;          // annulla.txt c'è e non si è letto, o non si sa se l'opzione è accesa: non si riscrive
    bool shellMenu = false;           // tasto destro: menu completo della shell invece del nostro (Shift inverte)
    bool dirSizes = true;             // colonna Dimensione: totale delle cartelle contato in background (dirsize.cpp)
    bool cmpByContent = false;        // confronto: "diverso" dal contenuto e non da dimensione e data (compare.cpp), in impostazioni.txt
    bool dialogJump = true;           // dialoghi Apri e Salva nella cartella di [z]f (filedlg.cpp)
    double fdHookMs = 0;               // F12: notifica più lenta dei dialoghi (UI)
    double fileOpMs = 0;              // F12: ultima copia, spostamento o eliminazione (sul thread)
    double syncMs[4] = {};            // F12: l'ultima Copia → o ←: il ricontrollo del disco, la copia accanto, il Cestino della vecchia, la rinomina (thread)
    int syncReplaced = 0;             // …e quante sostituzioni
    uint32_t delAsks = 0;             // le eliminazioni chieste: il numero di ognuna (delAsk)
    // Per lista e cartella (DelAsk::key), il numero dell'ultima eliminazione avvenuta: selMark
    std::unordered_map<std::wstring, uint32_t> deletes;
    double copyNamesMs = 0;           // F12: nomi liberi dell'ultima copia nella stessa cartella (thread)…
    int copyNamesN = 0;               // …e quanti
    double undoRecMs = 0, undoMs = 0; // F12: registrazione nella cronologia (UI), ultimo annulla o ripeti (thread)
    double zipMs = 0;                 // F12: ultima estrazione da uno zip (thread, zipout.cpp)
    uint64_t zipBytes = 0;

    // Layout (pixel, aggiornato a ogni frame; quello di ogni riquadro è in PaneState, quello della
    // lista in ListPane; rowH, statusH, sbW e padX sono in UiState)
    float topH, headH;
    float timesH = 0;                 // barra dei tempi (0 se spenta)
    float footH = 0;                  // sotto la lista: barra dei tempi più barra di stato
    // (tabH e capW, la barra del titolo, e la barra laterale: in UiState, core/ui.h)
    float btnW, navW;                             // barra del titolo e riga del percorso
    float navMenuW = 0;                           // ˅ della posizione dell'anteprima, accanto a ◨
    float profW = 0, profNameW = 0;               // pulsante dei profili, dopo ▯ (o nella banda), e il nome che mostra (0: niente nome)
    // Schede chiuse col mouse sulla barra del titolo: la larghezza delle schede resta quella di prima
    // finché il mouse non esce dalla barra (titleHoldCheck), così la × della scheda dopo arriva sotto
    // il mouse invece di scivolare via. 0: niente da tenere
    float tabHoldW = 0;
    double tabClickAt = -1e18, tabClickPrev = -1e18; // gli ultimi due clic sulla barra delle schede: tabBarPress
    // Avvio, riapertura delle schede e riavvio dopo un aggiornamento (tabs.cpp, main.cpp)
    bool reopenTabs = false;   // riapri_schede: all'avvio si riaprono tutte le finestre con le loro schede (schede.txt)
    bool sessionOn = false;    // partita (device creato): salva in schede.txt (sessionTouch); la finestra del confronto no
    bool leaving = false;      // ha deciso di uscire senza aspettare lo scambio dell'exe (winsLeaveClaim, main.cpp), fino al suo WM_DESTROY
    // La finestra del confronto (DESIGN §7, "Confrontare"; compare.cpp): due riquadri collegati
    // con il confronto acceso, senza barra laterale, anteprima e schede, che non si salva né si riapre
    bool cmpWin = false;
    bool cmpLoaded = false;             // impostazioni.txt letto: da qui barra laterale e anteprima si tengono chiuse (cmpWinQuiet)…
    bool cmpPrevWas = false;            // …e com'era l'anteprima nel file, perché lì resti quella (appSettingsText): il confronto non la cambia alle altre finestre; la barra laterale la tiene il motore (UI.sidebar.savedVisible)
    float cmpSwX = 0, cmpSwY = 0, cmpSwW = 0, cmpSwH = 0; // l'interruttore «Per contenuto» nella barra in fondo (drawBarCmpSwitch): dove sta, per il clic e il tooltip
    bool cmpSwHover = false;
    bool cmpClosing = false;            // la finestra si sta chiudendo con un avviso (cmpWinClose): una volta sola
    HoverFade cmpSwHoverFade;
    float cmpSwAnim = -1;               // drawSwitch (sotto zero: niente animazione alla comparsa)
    TableWin cmpColWin;                 // l'intestazione della colonna di mezzo: l'imbuto sotto il mouse e la sua dissolvenza (cmpColDraw); sono della finestra, non del riquadro
    bool separateWindows = false; // finestre_separate: una cartella aperta da fuori apre una finestra nuova, non una scheda
    bool startDeferred = false; // avvio senza cartella: la prima aspetta di sapere se ci sono schede da riaprire
    std::wstring startDefault; // …e se non ce ne sono si va qui (la cartella utente)
    // Il percorso che la prossima navigazione apre senza sapere se è una cartella o un file di rete
    // (ListRequest::ask): lo mettono winRun (la finestra che parte), tabActivate (da
    // TabState::pendingAsk: una scheda da fuori o lasciata a metà), paneSplit e renameApply (la lettura che riparte
    // dopo una rinomina), lo consuma navigate. Con una cartella già nota la domanda non parte mai: la lettura riesce
    std::wstring askPath;
    bool startOptions = false; // aperta dal menu del launcher ("Opzioni…", --opzioni): dopo il primo frame il pannello delle opzioni
    std::wstring startNotice;  // …o con un avviso da dare dopo il primo frame (un file del menu del launcher che non si apre, --avviso=)
    std::vector<std::wstring> startLines; // …o già lette (le altre finestre di un riavvio o di un crash, restartOpenRest; un profilo, winOpenPlaced)
    std::vector<RestartRest> restartRest; // le altre finestre (aggiornamento, crash, profilo), da aprire dopo il primo frame (restartOpenRest)
    // Profili (profiles.cpp)
    std::wstring profile;      // profilo in uso: aperto o salvato da questa finestra ("" nessuno)
    std::wstring startProfile; // --profilo=<nome>: la finestra si apre con quel profilo
    bool profileNewWindow = false; // profili_apertura=finestra: un profilo si apre in una finestra nuova
    double shellObjMs = 0;     // ultimo oggetto per la selezione sul thread UI (Copia, Taglia, trascinamento)
};

// Lo stato della finestra di questo thread (base.h, ZF_WIN). I thread di lavoro ricevono la
// finestra nella richiesta (r->hwnd), non la leggono da qui
static thread_local App* t_app = nullptr;
#define A ZF_WIN(t_app, "A")

// Scambia la lista di App (la sua base ListPane) con p: O(1), vettori e stringhe si spostano, non si
// copiano. ListNav resta: la navigazione è della lista principale
static void paneSwap(ListPane& p) { std::swap(static_cast<ListPane&>(A), p); }

// Dentro un PaneScope App è l'anteprima: layout, navigazione, schede e disegno non devono girare
// (riguardano la lista principale). navigate, layout, tabActivate e onPreviewResult chiesti da lì
// vanno in g_paneAfter e si fanno all'uscita, con App di nuovo la lista principale; render rimanda
// il frame; requestRefresh e F5 rileggono invece l'anteprima (previewRefresh). nullptr: nessuno
// scambio, per gli scope condizionali.
static thread_local int g_inPane = 0;
static thread_local std::vector<std::function<void()>>* t_paneAfter = nullptr;
#define g_paneAfter ZF_WIN(t_paneAfter, "g_paneAfter") // della finestra (base.h; winStateNew)
struct PaneScope {
    ListPane* p;
    explicit PaneScope(ListPane* pane) : p(pane) { if (p) { paneSwap(*p); g_inPane++; } }
    ~PaneScope() {
        if (!p) return;
        paneSwap(*p);
        if (--g_inPane || g_paneAfter.empty()) return;
        std::vector<std::function<void()>> after;
        after.swap(g_paneAfter);
        for (auto& f : after) f();
    }
    PaneScope(const PaneScope&) = delete;
    PaneScope& operator=(const PaneScope&) = delete;
};

// Una navigazione chiesta dal collegamento (pair.cpp) o da un riquadro con la cartella che manca: la cartella
// che non c'è non è un errore ma un elenco vuoto "manca" (Listing::missing), e non conta come una
// navigazione dell'utente (PairState::following). Un contatore: gli scope si annidano
static thread_local int g_pairFollow = 0;
struct PairFollow {
    PairFollow() { g_pairFollow++; }
    ~PairFollow() { g_pairFollow--; }
    PairFollow(const PairFollow&) = delete;
    PairFollow& operator=(const PairFollow&) = delete;
};

// Una navigazione che non è dell'utente ma del disco (la cartella è sparita, folderGone): la finestra del confronto non
// la ferma, anche se porta fuori dalla cartella di partenza (se no il riquadro resterebbe su un elenco che non c'è più)
static thread_local bool g_navFromDisk = false;

// Dentro un PaneOn App è un riquadro non attivo, reso attivo per un momento (panes.cpp): la sua lista,
// le sue schede, *t_cb e *t_pv sono i suoi. Quello che è della finestra e segue il riquadro attivo
// non gira per lui: il layout si rimanda all'uscita (quello della finestra, col riquadro attivo); il
// titolo, del riquadro attivo, non cambia (solo schede.txt); le code delle dimensioni e dei
// collegamenti restano al riquadro attivo (come la finestra attiva se le prende). Gli osservatori
// (della lista e dell'anteprima) sono di ogni riquadro e girano dentro: le loro notifiche arrivano
// col PaneOn del riquadro (watchDeliver). La navigazione gira dentro: la sua generazione la riporta
// a questo riquadro.
// i < 0 o il riquadro attivo: nessuno scambio, per gli scope condizionali. Dentro un PaneScope non
// si entra (App è un'anteprima): chi consegna lo rimanda con g_paneAfter
static thread_local int g_paneOther = 0;
static thread_local int g_paneQueuesLater = 0; // finestra del confronto: una lista dell'altro riquadro è arrivata dentro un PaneOn e le code di sfondo (dimensioni, destinazioni) si rifanno all'uscita: bit 1 sì, bit 2 piena (non solo le mai contate)
static thread_local bool g_activateByMouse = false; // paneActivate chiamato da paneClickActivate: col mouse l'ancora non si sposta (cmpCursorFollow): il sinistro fa solo da attivazione; col destro l'ancora la fissa la selezione della voce, col centrale e i laterali non cambia
static thread_local bool g_paneLayout = false; // layout chiesto dentro un PaneOn: lo fa l'uscita
static thread_local uint32_t g_paneReal = 0; // l'id del riquadro attivo vero, mentre un PaneOn ne rende attivo un altro
struct PaneOn {
    uint32_t back = 0;                // il riquadro attivo, da rimettere all'uscita (0: nessuno scambio)
    explicit PaneOn(int i);
    ~PaneOn();
    PaneOn(const PaneOn&) = delete;
    PaneOn& operator=(const PaneOn&) = delete;
};
// L'id del riquadro attivo, anche dentro un PaneOn (dove A.pane è quello reso attivo per un momento)
static inline uint32_t paneActiveId() { return g_paneOther ? g_paneReal : A.panes[(size_t)A.pane].id; }
static int paneIndex(uint32_t id);        // panes.cpp: l'indice del riquadro con questo id (-1 se chiuso)
static int paneOfListGen(uint64_t gen);   // panes.cpp: il riquadro non attivo che aspetta questa lettura (-1 nessuno)
static int paneOfPreview(uint32_t owner); // panes.cpp: il riquadro della cui anteprima è owner (-1 nessuno; A.pane l'attivo)
static void watchDeliver(UINT msg, uint64_t gen, LPARAM lp); // panes.cpp: una notifica dell'osservatore (WM_APP_DIRCHANGED, DIRMOVED, PVCHANGED) al suo riquadro
static void panesWatchTimer(UINT id);     // panes.cpp: scatta il timer 3 (liste) o 17 (anteprime): i riquadri che aspettano una rilettura
static bool panesWatchPending(bool pv);   // panes.cpp: un riquadro aspetta una rilettura da una notifica (lista o anteprima)
static void panesWatchStop();             // panes.cpp: alla chiusura, gli osservatori dei riquadri non attivi
static PvWatch& pvWatchOf();              // preview.cpp: l'osservatore dell'anteprima del riquadro di App (PV.watch)
static void panesFree();                  // panes.cpp: alla chiusura, i riquadri non attivi e le cartelle lette di tutti
static void panesDeviceChanged();         // panes.cpp: le texture delle anteprime dei riquadri non attivi, sul device nuovo
static void panesLayout();                // panes.cpp: rettangoli dei riquadri e il layout di ognuno (da layout)
static void paneLayout();                 // app.cpp: il layout del riquadro di App, nel suo rettangolo
static void panesDraw(double dt, double now); // panes.cpp: i riquadri non attivi, poi quello attivo (render)
static void paneDraw(double dt, double now);  // render.cpp: il riquadro di App
static void panesDrawEdges();             // panes.cpp: i bordi tra i riquadri
static int paneAt(int x, int y);          // panes.cpp: il riquadro sotto il punto (-1 nessuno: barra laterale, bordi)
static bool paneOutside(int x, int y);    // panes.cpp: il punto è in un riquadro non attivo
static bool paneClickActivate(int x, int y); // panes.cpp: un clic in un riquadro non attivo lo rende attivo (true)
static float paneMinW(int n);             // panes.cpp: la larghezza minima del nodo n dell'albero
static void panesFit();                   // panes.cpp: la finestra si allarga ai minimi dei riquadri (e della barra laterale)
static void hoverClear();                 // input.cpp: niente più sotto il mouse
static bool renameCommitAll();            // rename.cpp: si fa altro, la casella del nome si chiude (false: il nome non era valido ed è perso)
static const wchar_t* const kRenameBad = L"Nome non applicato: non può contenere \\ / : * ? \" < > |"; // il suo avviso
static bool renameDroppedShowing();                // rename.cpp: quell'avviso è del gesto in corso ed è ancora nella barra
static bool renameSaid();                          // rename.cpp: il gesto in corso ha già il suo avviso sul nome, che resta
static bool renameBlocks(const std::wstring& p);   // rename.cpp: un gesto non apre p (rinominato o dentro) col nome di prima
static bool renameInFlight(const std::wstring& p); // rename.cpp: p, o una cartella sopra, si sta rinominando adesso
static bool undoRenames(const std::wstring& p);    // fileops.cpp: …da un Annulla o un Ripeti in corso
static bool sameNoCase(const std::wstring& a, const std::wstring& b); // app.cpp: uguali, maiuscole di ogni lingua a parte
static bool renameActive();                         // rename.cpp: una rinomina in corso, o il clic che l'ha confermata: renameBlocks può dire sì
static bool renameRefuses(bool blocked);           // shell.cpp: un gesto fermato da una rinomina lo dice (ritorna blocked)
static void renameCatchUp(Listing* old, const Listing* l); // rename.cpp: la lista di prima prende il nome nuovo
static void renameLostNotice();           // rename.cpp: la cartella è cambiata con la casella aperta, il nome è perso
// L'ultimo Incolla chiesto quando si è aperta l'ultima casella (del nome, di «Vai a», delle opzioni, di un profilo):
// quel testo non è suo, anche se la casella sta allo stesso indirizzo di quella che l'ha chiesto (input.cpp)
static thread_local uint64_t g_clipBoxGen = 0;
static bool renameNoKeys();               // input.cpp: una casella del nome nata da sola ora non avrebbe i tasti
static bool listHasKeys();                // input.cpp: i tasti sono della lista di App che si disegna (il cursore del suo campo e della sua casella)
static bool colDragEnd(bool keep);        // listmouse.cpp: fine del trascinamento di un bordo (keep: la misura resta)
static void dragDisarm();                 // drag.cpp: una pressione che poteva diventare trascinamento non vale più
static int dragDeferEntry(const Listing* l); // drag.cpp: la voce del clic rimandato in l (-1 se il clic premuto non è su quella lista)
static void dragDeferSet(int entry, uint64_t list); // drag.cpp: il clic rimandato è su questa voce della lista nuova, con il suo Listing::id (-1: non c'è più)
static int dragCurBeforeEntry(const Listing* l); // drag.cpp: la voce del cursore di prima della pressione, che Esc rimette, in l (-1 se non è di quella lista)
static void dragCurBeforeSet(int entry, uint64_t list); // drag.cpp: la stessa voce nella lista nuova, con il suo Listing::id (-1: non c'è più)
static void paneActivate(int i);          // panes.cpp
static void paneSplit(bool down);         // panes.cpp: Dividi a destra, in basso
static bool paneCloseLast();              // panes.cpp: l'ultima scheda del riquadro attivo si chiude: true se chiude il riquadro
static void paneNext(int dir);            // panes.cpp: F6, Maiusc+F6
static void panesOthers(void (*f)());     // panes.cpp: f in ogni riquadro non attivo (PaneOn)
static void panesLoadingTimer();          // panes.cpp: "caricamento…" di un riquadro che carica ancora (timer 2)
static void panesNoticeTimer();           // panes.cpp: gli avvisi scaduti di tutti i riquadri si tolgono, il timer 1 va al prossimo
static void panesDrivesChanged();           // panes.cpp: l'elenco delle unità è cambiato: "Questo PC" si rilegge in tutti i riquadri che lo mostrano
static void panesDriveArrived(DWORD units); // panes.cpp: unità arrivate (WM_DEVICECHANGE, maschera delle lettere): gli osservatori persi lì, in tutti i riquadri, ripartono
static int paneEdgeAt(int x, int y);      // panes.cpp: il bordo tra due riquadri sotto il punto (nodo, -1 nessuno)
static bool anyEdgeAt(int x, int y);      // panes.cpp: il punto è sulla fascia di un bordo (riquadri, barra laterale, anteprima)
static bool paneEdgeDown(int x, int y, bool dbl); // panes.cpp: pressione su un bordo tra riquadri
static bool paneDragMove(int x, int y);   // panes.cpp
static bool paneDragEnd(bool keep);       // panes.cpp: rilascio (keep) o Esc
static bool paneEdgeVertical(int n);      // panes.cpp: il bordo del nodo n si trascina in verticale
static bool paneSplitOk(uint32_t target, int side); // panes.cpp: il riquadro si divide da questo lato (misura minima)
static bool paneTreeCanSplit(uint32_t target); // panes.cpp: il riquadro sta nell'albero, si può dividere
static bool paneSplitWith(uint32_t target, int side, struct TabState& moved); // panes.cpp: lo divide, con la scheda nel riquadro nuovo, che diventa attivo
static bool paneClose(uint32_t id);       // panes.cpp: chiude un riquadro (anche non attivo) senza liberare le sue schede già spostate
static PaneState& paneSt(int k);          // panes.cpp: lo stato del riquadro k (quello attivo è nei campi di App)
static void pairNavigated(const std::wstring& select); // pair.cpp: il riquadro di App ha aperto una cartella (onListing): l'altro lo segue, o il collegamento si scioglie
static void pairNavStart();               // pair.cpp: il riquadro di App naviga per conto suo (navigate): la sua lettura non è più del collegamento
static void pairCheck();                  // pair.cpp: rete di sicurezza di pairNavigated (nella finestra del confronto non ci sono schede né riquadri che si chiudano): se i due riquadri o le schede non ci sono più, il collegamento si scioglie con un avviso
static void cmpWinClose(const wchar_t* why); // pair.cpp: la finestra del confronto si chiude, con un avviso a comparsa che dice perché
static void cmpWinFolderGone();           // pair.cpp: una cartella di partenza non c'è più: cmpWinClose con il testo corto
static bool cmpWinStays(const std::wstring& path); // pair.cpp: nella finestra del confronto, path è dentro la cartella di partenza del riquadro di App (o è lei)? Fuori da lì non si va
static void cmpWinSetup(const std::wstring& right); // compare.cpp: la finestra del confronto nasce divisa: la cartella di partenza a sinistra, right a destra, collegate e col confronto acceso (winRun)
static void cmpWinQuiet();                // compare.cpp: nella finestra del confronto barra laterale e anteprima restano chiuse (layout)
static void cmpWinOpen(const std::wstring& left, const std::wstring& right); // main.cpp: una finestra del confronto sulle due cartelle
static bool devDietro();                   // main.cpp: prove a messaggi (ZF_DIETRO, solo build di prova): le finestre non vanno davanti
static void cmpNewCommand();              // compare.cpp: M_CMP_NEW, "Confronta" con due cartelle selezionate
static void menuAimCheck();               // menu.cpp: il menu della lista si chiude se cambia ciò su cui agirebbe (ogni frame)
static void menuAimClose();               // menu.cpp: un menu che si chiude da sé perché sono cambiati i file
static bool menuAimSwallows(WPARAM vk, bool repeat); // menu.cpp: subito dopo, Invio e Canc non fanno niente
enum { CMPC_ITEM, CMPC_SAME, CMPC_BUSY, CMPC_HELD }; // cmpCopyKind: si copia; già uguale; non ancora noto; non si tocca
static int cmpCopyKind(const Listing* l, uint32_t ei); // compare.cpp: che cosa fa "Copia →" di una voce
static float drawBarCmpSwitch(float right, float left, float y0, double dt); // compare.cpp: l'interruttore «Per contenuto» nella barra in fondo; dà il bordo destro libero per le parti prima
static bool cmpSwitchAt(int x, int y);    // compare.cpp: il punto è sull'interruttore «Per contenuto»
static float drawBarCmpProgress(float right, float left, float y0); // compare.cpp: l'avanzamento del confronto a sinistra dell'interruttore; dà il bordo destro libero
enum { CMC_NONE, CMC_HEAD, CMC_ROW };        // dove cade un punto nella colonna di mezzo: fuori, intestazione, righe
static void cmpColDraw(double dt);        // compare.cpp: la colonna di mezzo della finestra del confronto (fondo, intestazione, glifi, i suoi due lati)
static int cmpColAt(int x, int y);        // compare.cpp: CMC_HEAD, CMC_ROW o CMC_NONE per il punto (x, y)
static bool cmpColHover(int x, int y);    // compare.cpp: l'imbuto dell'intestazione di mezzo sotto il mouse; true se è cambiato
static bool cmpColDown(int x, int y);     // compare.cpp: clic sull'intestazione di mezzo: ordina, o l'imbuto apre il filtro (true: era suo)
static bool cmpColMenu(int x, int y);     // compare.cpp: tasto destro sull'intestazione di mezzo: i gruppi (true: era suo)
static bool cmpColTip(int x, int y, int& kind, int& index); // compare.cpp: il tooltip della colonna di mezzo (true: il punto è suo)
static std::wstring cmpColTipTitle(int index, std::wstring* note); // compare.cpp: il titolo (e la riga sotto) del tooltip di un glifo
static bool cmpHere();                    // compare.cpp: il confronto è acceso per il riquadro di App (non per un'anteprima di cartella)
static uint64_t cmpGenNew();              // compare.cpp: gli esiti del confronto chiesti prima di adesso non valgono
static bool cmpHereSecond();              // compare.cpp: cmpHere, e il riquadro di App è quello di destra (lato 1)
static void cmpCarry(const Listing* old, Listing* l); // compare.cpp: una lista riletta porta lo stato di quella che sostituisce (listReload)
static void cmpListingArrived();        // compare.cpp: il riquadro di App ha una cartella nuova o riletta (onListing): il confronto si rifà
static void cmpProgressTick(HWND hwnd);   // compare.cpp: il timer 28, l'avanzamento e l'anello di una visita ferma
static void cmpNavStarted();              // compare.cpp: il riquadro di App comincia a leggere una cartella nuova (navigate): il lavoro lungo di prima si ferma
static bool cmpViewBuild();               // compare.cpp: da applyFilter, con il confronto: ordine, filtro e gruppi delle righe unite e la vista dei due riquadri (false: le righe non valgono, vista normale)
static void cmpLeadChanged();             // compare.cpp: il riquadro attivo è cambiato (paneActivate): lo scorrimento è ora il suo (ordine, gruppi e filtri sono della coppia, non cambiano)
static void cmpCursorFollow(int from);    // compare.cpp: dopo paneActivate, dal riquadro from all'altro dei due: il cursore va alla voce dello stesso posto
static PaneState* cmpScrollLead();        // compare.cpp: col confronto, in un riquadro che non comanda: lo stato di quello che comanda (lo scorrimento è suo); altrimenti nullptr
static bool cmpScrollFollow();            // compare.cpp: il riquadro di App prende lo scorrimento di chi comanda (true se lo ha preso)
static void cmpOtherCursorToView();       // compare.cpp: arrivate le destinazioni o le prime righe, il cursore mai mosso dell'altro lato (cursorToView)
static bool cmpMenuFilter(int c, float x, double t0); // compare.cpp: il menu del filtro di una colonna con i conteggi delle righe unite (menuOpenFilter); false: il menu di sempre
#ifdef ZF_DEV
static void cmpFrameCheck();              // compare.cpp (solo build di prova): il registro dice un fotogramma disegnato con le righe unite cadute (prove\confronto-prova.py rilettura)
#endif
static void cmpWithCommand(int id, int tab); // compare.cpp: M_CMP_WITH (tab: la scheda del menu, o quella attiva, A.tab, con Alt+C) e M_CMP_WITH_SEL: apre "Vai a" per scegliere la cartella da confrontare
static void cmpCopyCommand(bool right);   // compare.cpp: M_CMP_TO_RIGHT (true) e M_CMP_TO_LEFT (false), Ctrl+Alt+→ e ←
static bool syncCopyStart(std::vector<SyncItem> items, int same, int held, bool byContent, const std::wstring& dir, const std::wstring& destName, uint32_t pane, uint32_t destPane); // fileops.cpp: Copia → e Copia ←
static bool gestureBusy(bool wheel = false); // input.cpp: un gesto col mouse in corso (wheel: senza il rettangolo, che la rotellina non ferma)
static bool rowsHeld();                   // input.cpp: le righe non si devono muovere (gesto in corso, destro tenuto, file trascinato sopra la finestra, o il tempo di un doppio clic dall'ultima pressione del sinistro o del destro)
static void cmpViewWhenIdle(bool viewDone = false); // compare.cpp: la vista allineata si rifà per gli esiti arrivati, e a calcolo finito la prima voce in vista (cmpCursorDue), appena rowsHeld è falso (timer 26)
static void cmpOff();                     // compare.cpp: il confronto si spegne (anche perché il collegamento si scioglie)
static void onCompare(struct CmpRes* r);  // compare.cpp: lo stato delle voci calcolato dal thread (WM_APP_COMPARE)
static void onCmpDeep(struct CmpDeepRes* r, bool viewNow = true); // compare.cpp: gli esiti del lavoro lungo (contenuto, cartelle), a lotti (WM_APP_CMPDEEP)
static void cmpContentCommand();          // compare.cpp: l'interruttore «Per contenuto» della finestra del confronto, acceso o spento
static void cmpOptionChanged();           // compare.cpp: l'opzione è cambiata (anche in un'altra finestra, o con impostazioni.txt): il confronto acceso si rifà
static void panesCollapse();              // panes.cpp: chiude tutti i riquadri tranne l'attivo (un profilo si apre al posto di quelli di prima)
static void panesRestore(const SavedLayout& L, int how); // panes.cpp: i riquadri salvati (PR_REPLACE, PR_ADD, PR_APPLY)
static bool tabDragArm(int x, int y, int tab); // tabdrag.cpp: la scheda tab è stata premuta: oltre la soglia si trascina
static bool tabDragMove(int x, int y, WPARAM wp); // tabdrag.cpp: movimento col tasto premuto (true: è del trascinamento)
static bool tabDragUp();                  // tabdrag.cpp: tasto rilasciato (true: era un trascinamento, fatto)
static bool tabDragEnd(bool commit);      // tabdrag.cpp: fine (commit: si rilascia dove si è); Esc e perdita del mouse annullano
static void drawTabDrag(double dt);       // tabdrag.cpp: linea d'inserimento, guide, cartellino

static inline bool gridView() { return A.zoom >= ZOOM_ICONS; }
static inline bool listView() { return A.zoom == ZOOM_LIST; }
// Le linee della lista per il motore (core/table-rows.cpp), con l'asse della vista di adesso (Elenco
// scorre in orizzontale). La vista è della scheda (TabList::zoom) e cambia in molti posti: cambio di
// scheda, viste.txt, Ctrl+rotellina, l'anteprima di una cartella nel suo PaneScope; TableLines non
// passa da tabSwap. L'asse si legge dalla vista a ogni chiamata, le misure restano quelle di layoutItems
static inline TableLines& lines() { A.across = listView(); return A; }
// Bordo destro dello spazio delle voci: prima della barra di scorrimento verticale; in Elenco, che
// scorre in orizzontale con la barra in fondo, fino al bordo della lista
static inline float itemsRight() { return tableItemsRight(lines()); }

// Primo caricamento di WIC nel processo (la DLL e i suoi codec): lo misura preview.cpp, chiunque lo
// chieda per primo (anteprima o miniature della griglia), su quel thread; lo mostra F12
static volatile double g_wicFirstMs = 0;
// F12, del processo perché le scrivono i thread di lavoro (non conoscono la finestra), in µs:
// l'ultima rilettura e unione di profili.txt (thread di scrittura, profiles.cpp) e l'ultimo salto
// di un dialogo Apri o Salva (thread dei dialoghi, filedlg.cpp)
static volatile LONG64 g_profMergeUs = 0, g_fdJumpUs = 0;

// Proprietà delle finestre del processo principale (istanza unica): la mette main.cpp, la toglie
// input.cpp alla chiusura, e chi avvia [z]f cerca la più in alto per consegnarle la cartella
static const wchar_t* kInstanceProp = L"z-f.istanza";
// Mutex "Local\z-f-istanza" del processo principale: lo chiude l'ultima finestra del processo
// (input.cpp, WM_DESTROY, winsClosingState), non la fine del processo. Il processo che esce può metterci
// più di un secondo, e intanto chi avvia [z]f troverebbe il mutex senza la finestra e aspetterebbe
// FWD_WAIT per niente. Prima di chiuderlo si scrivono i file in coda: il processo principale nuovo
// li legge già aggiornati
static HANDLE g_instanceMutex = nullptr;
// "finestre_separate cambiata" tra i processi di [z]f (RegisterWindowMessage, wParam il valore
// nuovo): la usa il processo principale, ma l'interruttore può essere in un altro (--new-window);
// le finestre dello stesso processo la ricevono con le impostazioni (winsShare)
static UINT g_msgSeparate = 0;
// Messaggi registrati del launcher, tra l'icona (--icona), il menu e il processo principale (launcher.cpp):
// "apri il menu a (x, y)" a una finestra del processo principale (lParam: le coordinate dello
// schermo, MAKELPARAM) e "comando del menu" (wParam: LA_*). "Chiudi" dell'icona è del motore (trayQuit)
static UINT g_msgMenu = 0, g_msgLaunch = 0;
enum { LA_NEW = 1, LA_OPTIONS };  // wParam di g_msgLaunch: una finestra nuova, una finestra con le opzioni aperte

// Funzioni usate prima della loro definizione (l'ordine dei moduli è in z-f.cpp)
static int fmtDate(uint64_t ft64, wchar_t* buf);   // app.cpp
static const wchar_t* driveKind(UINT t);           // app.cpp: tipo di unità con le parole di Windows
static bool selectAfterApply(std::wstring& selectAfter, bool& renameAfter, std::wstring& noteIfHidden, bool quiet, bool exact = false); // app.cpp: la voce attesa nella lettura che la lista ha ora
static int viewIndexOfName(const std::wstring& name, bool exact = false); // app.cpp: la riga della lista con quel nome
static void cursorSet(int vi);  // app.cpp: il cursore va sulla voce, scelta dall'utente o chiesta per nome
static void cursorChoose();     // app.cpp: la voce dov'è il cursore conta come scelta
static const SideItem* driveInfo(const std::wstring& path); // tooltip.cpp: la voce della barra di un'unità
static void startWatch(const std::wstring& path, const struct Listing* from = nullptr); // watch.cpp
static void stopWatch(HANDLE* thread = nullptr);                                       // watch.cpp
static bool watchingPath(const std::wstring& path);                                    // watch.cpp
static void watchCheck(const struct Listing* l);                                       // watch.cpp
static bool insidePath(const std::wstring& child, const std::wstring& dir);            // fileops.cpp
static bool pathIsOrInside(const std::wstring& p, const std::wstring& of);             // fileops.cpp
static const wchar_t* leafOf(const std::wstring& p);                                   // fileops.cpp: l'ultimo nome del percorso
static std::wstring parentPath(const std::wstring& p);                                 // fileops.cpp: la cartella che contiene p
static std::wstring joinPath(const std::wstring& dir, const wchar_t* name);             // app.cpp
static void requestRefresh();                     // watch.cpp
static void watchTimerStop();                     // watch.cpp
static bool samePath(const std::wstring& a, const std::wstring& b); // sidebar.cpp
static void folderGone(std::wstring p);           // watch.cpp
static void beginRename(bool afterNew = false);   // rename.cpp
enum FsOp { FS_RENAME, FS_MKDIR, FS_MKFILE };     // fileops.cpp: operazioni dirette su un thread
static void fsStart(int op, const std::wstring& a, const std::wstring& b, const std::wstring& name, bool merge = false); // fileops.cpp
static void renameApply(const std::wstring& from, const std::wstring& to, bool ok); // fileops.cpp: il nome nuovo, subito
static void pasteFiles(const std::wstring& dest = L""); // fileops.cpp: incolla i file degli appunti (vuoto: cartella aperta)
static bool shellDropInto(HWND hwnd, IDataObject* data, const std::wstring& path, DWORD fx, POINTL pt, HRESULT& hr); // drag.cpp: rilascio alla shell, su un thread
static const wchar_t* errWhy(DWORD err);          // fileops.cpp: perché un elemento non si è potuto usare, per gli avvisi
static std::wstring dataWhy(DWORD err);           // fileops.cpp: lo stesso per i file dei dati, col codice se dice qualcosa
static const wchar_t kUserUnknown[] = L"Windows non dice chi sta usando il PC"; // dataWhy, e le opzioni del registro (integration.cpp)
static void deleteSelected(bool permanent);       // fileops.cpp: selezione nel Cestino (permanent: Shift+Canc, alla shell)
static void recyclePaths(std::vector<std::wstring> src); // fileops.cpp: questi percorsi nel Cestino
static DelAsk delAsk(const std::wstring& dir);    // fileops.cpp: un'eliminazione chiesta nella lista di A che mostra dir
static void delDone(const DelAsk& ask);           // fileops.cpp: avvenuta: per la copia in corso conta (selMark)
static bool closeDeferred();                      // fileops.cpp: WM_CLOSE con operazioni sui file in corso o lo scambio dell'exe in corso (l'ultima finestra)
static bool winsLeaveClaim();                     // main.cpp: questa finestra può uscire senza lasciare il processo senza finestre (una nascosta in attesa conta); prenota l'uscita, con un conto solo
static void winsLeft();                           // main.cpp: WM_DESTROY, dopo winsClosingState: la prenotazione di winsLeaveClaim finisce
static void closeIfIdle();                        // fileops.cpp: chiusura rimandata, se non resta niente in corso
static bool shellMenuBusy();                      // shell.cpp: un menu completo della shell, o un suo comando, in corso
static void undoLoaded(const std::vector<std::wstring>& lines, bool read); // fileops.cpp: annulla.txt letto all'avvio (read false: c'è e non si è letto)
static void dataUnread(const wchar_t* what, const std::wstring& alone = L""); // sidebar.cpp: un file dei dati che c'è e non si è letto, nell'avviso dell'avvio; alone: il testo se è il solo
static void startErr(const std::wstring& text);   // sidebar.cpp: un altro errore dell'avvio, nello stesso avviso
static void startErrDrop(std::wstring& text);     // sidebar.cpp: quello che non è più vero (il file si è letto) se ne va dall'avviso, e text si svuota
static void restartLate(DWORD err);               // sidebar.cpp: riavvio-<pid>.txt non letto: si rilegge tornando sulla finestra
static void profilesLoaded(const std::vector<std::wstring>& lines); // profiles.cpp: profili.txt letto
static bool profilesReadFile(std::vector<std::wstring>& lines);   // profiles.cpp: su un thread; false se non si legge
static bool profilesReadRetry(std::vector<std::wstring>& lines);  // profiles.cpp: lo stesso, riprovato SAVE_TRIES volte
static bool profileFind(const std::vector<std::wstring>& lines, const std::wstring& name, // profiles.cpp: un
                        std::vector<std::wstring>& tabs, std::vector<std::wstring>& prev); // profilo, su un thread
static void profSplitPrev(std::vector<std::wstring>& lines, std::vector<std::wstring>& prev); // profiles.cpp: l'anteprima della prima finestra, tolta dalle righe da riaprire
// profiles.cpp, la tendina dei profili: apertura, clic su una voce, mouse, tasti, caratteri, disegno
// di una voce (restituisce dove finisce l'etichetta; < 0 se ha disegnato tutta la riga)
static void profMenuOpen(bool fromKeyboard);
static void profMenuExec(int i);
static void profMenuMove(int x, int y);
static bool profMenuKey(WPARAM vk);
static void profMenuChar(wchar_t c);
static float profMenuItem(int i, float y, float k, float textEnd);
static void profMenuFade(double dt);
static void undoCounts(int& undo, int& redo);     // fileops.cpp: lunghezza della cronologia (F12)
static void shellOpenStart(const std::wstring& path); // shell.cpp
static uint64_t zipJobStart(int kind, std::vector<uint32_t> items); // zipout.cpp: estrae le voci (ZJ_OPEN, ZJ_COPY, ZJ_DRAG)
static void dirSizeQueueAfterOther(bool onlyNew); // dirsize.cpp: all'uscita di ~PaneOn, solo se l'altro lato ha cartelle da contare
static void dirSizeQueueCurrent(bool onlyNew = false, bool activated = false); // dirsize.cpp: colonna Dimensione (onlyNew: solo le mai contate; activated: dal WM_ACTIVATE)
static void dirSizeWantFull();                         // dirsize.cpp: la prossima coda conta anche le scadute
static void dirSizeForget(const std::wstring& path); // dirsize.cpp: totale non più valido (e quelli sopra)
static void dirSizeForgetAll();                   // dirsize.cpp: nessun totale vale più (operazioni su migliaia di voci)
static void dirSizeExpireSubs(const Listing* l);  // dirsize.cpp: F5, scaduti anche i totali delle sottocartelle dirette
static void dirSizeTotals(const Listing* l, std::vector<uint64_t>& out); // dirsize.cpp: totale già contato di ogni cartella (filtro per Dimensione)
static void linksQueueCurrent(bool onlyNew = false, bool activated = false); // links.cpp: destinazioni dei collegamenti della cartella aperta (onlyNew: dopo la notifica dell'altro lato; activated: come dirSizeQueueCurrent)
static std::vector<size_t> linksKnown(const Listing* l); // links.cpp: le destinazioni note, per sapere se una rilettura ne porta di nuove
static void linksResort();                // links.cpp: l'ordine per Destinazione, subito o, se le righe non si devono muovere, col timer 27
static void linksResortDue();             // links.cpp: l'ordine per Destinazione rimandato da un gesto, appena rowsHeld è falso (timer 27)
static void linksDrivesFill(bool arrived = false, const int* reread = nullptr); // links.cpp: Questo PC, \\server\condivisione delle unità di rete (arrived: lista appena arrivata o, con reread, riletta)
static void tabNew(const std::wstring& path, bool activate, const std::wstring& select = L"", bool ask = false); // tabs.cpp (ask: ListRequest::ask)
static bool openedElsewhere(const std::wstring& parent, const std::wstring& select); // tabs.cpp: la cartella di un file da fuori è già in un'altra scheda
static void updateTitle();                        // tabs.cpp
static LRESULT onCopyData(const COPYDATASTRUCT* cd); // main.cpp
static void drawTabs(double dt);                   // tabs.cpp
static void drawSidebar(double dt);                // sidebar.cpp
static bool sideNetResult(const std::wstring& p, DWORD err); // sidebar.cpp: esito della lettura di p per le voci di rete
static void drawTooltip();                        // core/tooltip.cpp (dopo i moduli che lo usano: Tooltip ha i campi di [z]f)
static void tipHide();                            // core/tooltip.cpp
static void drawOptions(double dt);               // options.cpp
static void drawDrop();                           // drag.cpp
static void dropRetarget();                       // drag.cpp: la lista sotto un trascinamento è cambiata, senza movimento del mouse
static void hoverFollowList();                    // input.cpp: hover ricalcolato dal mouse fermo, a ogni frame
static bool statsAt(int x, int y);                // input.cpp: punto nel pannello F12, che copre ciò che sta sotto
static bool listThumbEnd(bool keep);               // input.cpp: fine del trascinamento della barra di scorrimento (Esc: keep false)
static void drawMarquee(bool preview);            // listmouse.cpp: il rettangolo, se è di questa lista
static void mqReload(const Listing* o, const Listing* l); // listmouse.cpp: ricarica della cartella del rettangolo, che continua
static void mqFollow(bool viewChanged); // listmouse.cpp: vista o geometria rifatte, l'inizio del rettangolo segue la sua voce
static bool mqHeld();                    // listmouse.cpp: il rettangolo è premuto o in corso
static void drawChromeTitle(double dt);           // chrome.cpp
static void drawChromeBg(float x, float y, float w, float h, uint32_t col, float a); // chrome.cpp: fondo dei pulsanti della barra
static void drawChromeToolbar();                  // chrome.cpp
static void optionsOpen();                        // options.cpp
static bool optionsIsOpen();                         // options.cpp
static bool optionsTipTarget(int x, int y, int& index); // options.cpp: scorciatoia troncata o riga con scorciatoia sotto il mouse
static bool optionsTipBuild(int index);              // options.cpp: il suo tooltip (testo intero, o etichetta e tasti)
static void drawCrumbs(float x0, float x1, float y, float h, float textY, double dt); // crumbs.cpp
static void recentVisit(const std::wstring& path);   // goto.cpp: cartella aperta (cartelle recenti)
static void recentForget(const std::wstring& path);  // goto.cpp: cartella che non esiste più
static bool recentLoaded(const std::vector<std::wstring>& lines, bool read); // goto.cpp: recenti.txt letto all'avvio; false se non l'ha letto nessuna finestra, e non si salva
static void gotoOpen();                              // goto.cpp
static void gotoOpenHere();                          // goto.cpp: dalla cartella aperta (clic sul percorso, Ctrl+L, F4)
static void gotoOpenCompare(const std::wstring& from); // goto.cpp: "Vai a" per scegliere la cartella di destra del confronto con from (solo cartelle; la scelta apre la finestra del confronto)
static bool gotoIsOpen();                            // goto.cpp
static void gotoWaitTimer();                         // goto.cpp: timer 25, l'Invio che aspetta l'esito della verifica
static void drawGoto(double dt);                     // goto.cpp
static bool gotoTipTarget(int x, int y, int& index); // goto.cpp: voce sotto il mouse, per il tooltip
static bool gotoTipBuild(int index);                 // goto.cpp: contenuto del tooltip di una voce
static void previewSync();                           // preview.cpp: chiede l'anteprima se la voce è cambiata
static void drawPreview(double dt);                  // preview.cpp
static void previewRefresh();                        // preview.cpp: rilegge la cartella mostrata (operazioni, F5), tenendo la selezione
static bool previewHasKeys();                        // preview.cpp: la tastiera è dell'anteprima di una cartella
static ListPane* previewPaneFor(const std::wstring& folder); // preview.cpp: la lista dell'anteprima, se mostra questa cartella (per un PaneScope)
static ListPane* pvPane();                           // preview.cpp: la lista dell'anteprima di una cartella (per un PaneScope; nullptr se non c'è o si è già in uno scope)
static ListPane* pvPaneAt(int x, int y);             // preview.cpp: …se il punto è sopra le sue voci
static bool listsBusy();                             // preview.cpp: la lista o l'anteprima rinomina o ha la barra trascinata (dentro uno scope o fuori)
static void previewKeysToggle();                     // preview.cpp: Tab
static void previewKeysFor(bool preview);            // preview.cpp: la tastiera all'anteprima (true) o alla lista
static void filterBlur();                             // preview.cpp: la casella del filtro perde la tastiera (cambio di scheda o di riquadro)
static void filterFocusKeep();                        // preview.cpp: …se i tasti sono passati altrove o a una rinomina sua
static bool pvViewAt(int x, int y);                  // preview.cpp: il controllo della vista nella banda dell'anteprima
static int pvNodeHit(int x, int y);                  // preview.cpp: il nodo del JSON o dell'XML sotto il punto (quadratino o "… N voci"), -1 nessuno
static const void* previewNodeOwner();               // preview.cpp: di chi sono gli indici dei nodi (il contenuto mostrato)
static bool previewNodeTip(int k, const void* owner); // preview.cpp: titolo e righe del tooltip del nodo k
static void previewToggle();                         // preview.cpp: Alt+P, pulsante, menu
static const wchar_t* previewNoRoom();               // preview.cpp: perché l'anteprima aperta non si vede (finestra troppo stretta o bassa)
static void previewPlace(bool bottom);               // preview.cpp: a destra o in basso (menu di ˅, opzioni)
static void menuOpenPreview(float right, float top); // menu.cpp: menu della posizione dell'anteprima, sotto ˅
static void sideGroupMenuOpen(int group); // menu.cpp: il menu di un gruppo della barra laterale (SIDEGRP_*), dal glifo nella banda
static void viewZoom(int zoom);                      // thumbs.cpp: livello di zoom della cartella corrente
static void zoomStep(int delta);                     // thumbs.cpp: Ctrl+rotellina
static int viewZoomOf(const std::wstring& path, int* group = nullptr); // thumbs.cpp: vista ricordata della cartella (e colonna dei gruppi)
static void viewGroup(int col);                      // thumbs.cpp: raggruppa la cartella corrente per col (-1: nessun gruppo)
static int viewParse(const std::wstring& v);         // thumbs.cpp: "elenco", "icone 40" → zoom (-1 se non si capisce)
static std::string viewText(int zoom);               // thumbs.cpp: il contrario ("dettagli", "elenco", "icone 40")
static void viewsLoaded(const std::vector<std::wstring>& lines); // thumbs.cpp: viste.txt letto all'avvio
static void thumbsFrame(int first, int last, bool preview); // thumbs.cpp: voci visibili in griglia (e sincronizzazione), della lista o dell'anteprima
static void drawThumb(int vi, const Box& box, bool hidden, double now, bool preview); // thumbs.cpp: miniatura o icona nel riquadro
static void thumbsDeviceChanged();                   // thumbs.cpp: passaggio WARP → GPU
static void thumbsPreviewIdle();                     // thumbs.cpp: l'anteprima non mostra una cartella in questo frame
static void thumbsBeginFrame();                      // thumbs.cpp: una volta per frame, prima dei riquadri
static void thPaneClosed(uint32_t paneId);           // thumbs.cpp: un riquadro si chiude: i suoi client di miniature se ne vanno
static void winOpenNew(const std::wstring& path, const std::wstring& select = std::wstring(), const RECT* place = nullptr, bool thisPc = false, bool options = false); // main.cpp: un'altra finestra nello stesso processo (thisPc: path vuoto vuol dire Questo PC, non la cartella utente; options: col pannello delle opzioni aperto)
static int launcherMenuOnly(int x, int y, bool byKey); // launcher.cpp: il menu del launcher a (x, y) dello schermo nel processo partito solo per lui (--menu=), sul thread principale, fino alla scelta eseguita (byKey: aperto dalla tastiera); 0 se è vissuto, 1 se non è partito
static bool launcherPostMsg(UINT msg, WPARAM wp, LPARAM lp); // launcher.cpp: un messaggio registrato (g_msgMenu, g_msgLaunch) alla finestra del processo principale; false se non c'è o non risponde
static bool iconStart();                         // launcher.cpp: avvia il processo dell'icona (--icona, trayRun del motore) e aspetta che compaia (false se non parte); solo da un thread
static bool iconStop();                          // launcher.cpp: chiede al processo dell'icona di chiudersi (trayQuit), se c'è, e aspetta che la sua finestra sparisca e il mutex si liberi (non l'uscita del processo); false se la finestra c'è ancora (chi chiama lo dice con notice: il menu «Chiudi» in launcherAct, l'interruttore in onIconAutoDone); solo da un thread
static void launcherCommand(int action);            // launcher.cpp: un comando del menu del launcher arrivato a una finestra del processo principale (LA_*)
static void winOpenMenu(int x, int y, bool byKey);   // launcher.cpp: il menu del launcher (menu a comparsa del motore, su un thread suo) in questo processo, a (x, y) dello schermo (byKey: aperto dalla tastiera)
static void restartOpenRest();                       // main.cpp: dopo un aggiornamento, un crash o con un profilo, le altre finestre (A.restartRest)
static void winOpenPlaced(const std::wstring& place, std::vector<std::wstring> lines, HWND behind); // main.cpp: una finestra nuova al suo posto, con le schede da riaprire (un profilo), sotto behind
static void sessionTouch();                          // tabs.cpp: schede o posto cambiati, schede.txt poco dopo
static bool winsClosingState(bool wasHidden, bool& shownLast); // main.cpp: WM_DESTROY (wasHidden: A.closePending), true se è l'ultima finestra del processo; shownLast: nessuna finestra visibile resta (le altre sono nascoste in attesa). Un conto solo
static void winHidden(bool on);                      // main.cpp: questa finestra è chiusa in attesa di un'operazione sui file (o torna visibile)
