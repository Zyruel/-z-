// Il menu a comparsa: una finestra senza cornice, in un punto dello schermo, che mostra solo un menu
// (stesso pannello e stesse voci del menu della suite, core/menu.cpp), prende la tastiera e si chiude
// con un clic fuori, con Esc o quando un'altra finestra passa davanti. È la finestra del launcher di [z]f
// (app/z-f/launcher.cpp), così un'app fuori dalla suite che ha un'icona nell'area di notifica non la
// rifà da sé (docs/core/DESIGN.md §7, "Menu a comparsa"). Qui sta anche
// l'avviso a comparsa (in fondo: popupNoticeShow), l'altra finestra del motore fuori da quelle dell'app,
// che non prende mai il fuoco ("Avviso a comparsa").
//
// Vive su un thread, quello che chiama popupMenuRun (un'app lo avvia con workStart): ha il suo stato,
// il suo ciclo (loopStep) e la sua grafica, e non tocca niente dell'app. Il thread non ha lo stato
// dell'app (i suoi puntatori thread_local sono vuoti), quindi il motore, dove il menu e il frame
// chiamerebbero un richiamo (core/app-richiami.h), guarda UI.popupWin e lo salta: nessun richiamo serve.
// La scelta è l'id della voce, nella richiesta, a finestra chiusa e sullo stesso thread: chi l'ha chiesta
// la esegue lì, e può aspettare la rete o una finestra che risponde, perché non ha più niente da disegnare.
//
// Prima, nel processo: themeStart (o themeColors) per i colori, enableDpiAwareness, winsInit, saveInit
// (per il registro: ZF_LOG_NAME) e, per l'avvio rapido, d3dPreloadStart. Il device è quello del processo se
// c'è (un'app con le sue finestre), altrimenti un WARP creato per questa finestra e liberato con lei:
// niente driver da caricare, il primo frame in poche decine di millisecondi. Dopo core/stato.cpp
// (coreStateNew), core/loop.cpp (loopStep, wheelSteps), core/avvio.cpp (scaleInitial) e core/settings.cpp
// (dwmLib, themeWindow).

// Una voce del menu a comparsa
struct PopupItem {
    std::wstring label, keys; // la scritta, e il testo a destra (una scorciatoia, uno stato)
    int id = 0;               // > 0: una voce, che popupMenuRun dà alla scelta; 0: un separatore
    bool enabled = true;
    int icon = MI_NONE;       // come MenuItem::icon (MI_DRIVE e MI_FILE vogliono path)
    bool dim = false;         // elemento nascosto (icona attenuata)
    std::wstring path;        // il percorso per le icone MI_DRIVE e MI_FILE
    bool slow = false;        // il percorso è su un'unità di rete o ottica (in [z]f slowPath): la sua icona va sulla coda lenta
};

// Voci che l'app legge su un altro thread mentre la finestra si prepara (il disco, un file di preferiti):
// il thread riempie items e fa SetEvent(ready); il menu le aspetta, dopo la finestra e la grafica, al
// massimo ui::POPUP_LATE_WAIT, e se arrivano le mette prima di quelle di PopupMenuReq::items. Scaduta
// l'attesa il menu si apre senza, e il thread può finire quando vuole (il dato è condiviso, nessuno lo
// libera da sotto). L'app lo crea con std::make_shared e non tocca items dopo SetEvent
struct PopupLate {
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::vector<PopupItem> items;
    ~PopupLate() { if (ready) CloseHandle(ready); }
};

// Cosa aprire e cosa è stato scelto. Si riempie prima e si passa a popupMenuRun, che dà l'esito in chosen
struct PopupMenuReq {
    std::vector<PopupItem> items;
    std::shared_ptr<PopupLate> late; // facoltativo: voci in arrivo da un altro thread, prima di items
    int x = 0, y = 0;         // il punto dello schermo (il clic sull'icona): il menu si apre a destra e sotto se ci sta, se no dall'altra parte
    bool search = false;      // la casella di ricerca in cima (PopupMenu::search)
    int maxRows = 0;          // voci visibili prima che scorra (PopupMenu::maxRows); 0: quante ne stanno nello schermo
    int fontPx = 0;           // il corpo del testo (impostazione "dimensione"); 0: quello di sempre
    std::wstring face;        // il carattere; vuoto: quello di sempre
    double t0 = 0;            // nowMs() di quando l'app ha ricevuto la richiesta, per «primo frame» nel registro; 0: dalla creazione del processo (un processo che parte solo per il menu)
    bool animations = true;   // l'impostazione "animazioni" dell'app: spenta, le dissolvenze della voce attiva arrivano subito
    bool byKey = false;       // aperto dalla tastiera (Invio, Spazio o il tasto Menu sull'icona: g_trayByKey, core/tray.cpp): la prima voce attiva è evidenziata (DESIGN §7)
    int chosen = 0;           // l'esito: l'id della voce scelta, 0 se il menu si è chiuso senza una scelta
};

// Lo stato del thread della finestra: solo quello del motore (UiState), nessun campo dell'app
struct PopupState : UiState {};

static const wchar_t kPopupClass[] = ZF_ID L"-popup";
static thread_local PopupMenuReq* t_popupReq = nullptr; // la richiesta in corso su questo thread
static thread_local std::vector<bool> t_popupSlow; // PopupItem::slow di ogni voce, stesso indice di PopupMenu::paths: il disegno non ha la voce, solo il suo percorso
static thread_local bool t_popupFieldDrag = false;      // il tasto è premuto nella casella: il mouse allarga la selezione
static thread_local POINT t_popupMouse = {};            // l'ultimo punto dello schermo del mouse: un WM_MOUSEMOVE nello stesso punto non è un movimento

// La voce i è stata scelta (clic, Invio, Spazio): si ricorda e il menu si chiude (menuExec)
static void popupChosen(int i) {
    if (t_popupReq) t_popupReq->chosen = UI.menu.items[i].id;
    menuClose();
}

// Le icone di una voce: la cartella, l'unità o il file della shell, come nella lista. Le regole sono
// più semplici di quelle di [z]f (che guarda anche gli attributi del file): un file con l'icona sua
// (.exe, .lnk…) la prende dal file, e se il file non la dà (non c'è più) si ripiega su quella del tipo,
// come nella barra laterale; gli altri dal tipo; un percorso lento (PopupItem::slow) va sulla
// coda lenta, per non fermare le icone delle finestre dell'app. Un'icona MI_DRIVE o MI_FILE senza percorso è la cartella
static void popupItemIcon(int icon, const std::wstring* path, bool dim, float x, float y, float ih, float k) {
    const IconEntry* ie = nullptr;
    // path è &UI.menu.paths[i] (drawMenu): il suo indice dice se è lento, senza cercarlo a ogni frame
    const std::vector<std::wstring>& paths = UI.menu.paths;
    size_t at = path && !paths.empty() && path >= paths.data() && path < paths.data() + paths.size() ? (size_t)(path - paths.data()) : SIZE_MAX;
    bool slow = at < t_popupSlow.size() && t_popupSlow[at];
    if (icon == MI_FILE && path && !path->empty()) {
        const wchar_t* name = path->c_str() + (path->find_last_of(L'\\') + 1); // senza barra: npos + 1 = 0
        const wchar_t* dot = wcsrchr(name, L'.');
        bool own = dot && iconPerFile(dot);
        if (own) ie = iconReal(*path, slow);
        // Finché la sua è in arrivo non si disegna niente: quella del tipo prima di quella vera sarebbe un cambio a vista
        if (!own || (!ie && iconFailed(*path))) ie = iconExt(name);
    } else if (icon == MI_DRIVE && path && !path->empty()) {
        ie = iconForKey(*path, *path, 0, false, false, slow);
    } else {
        ie = iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
    }
    if (ie) drawIcon(x, y + floorf((ih - I.size) * 0.5f), *ie, fadeA(dim ? C_ICON_HIDDEN : C_ICON, k));
}

// Solo per la finestra opaca, il ripiego (popupWindow): angoli arrotondati e niente bordo di Windows 11
// (il contorno è quello del pannello, drawPanel); con gli angoli Windows 11 mette anche la sua ombra. Le
// altre versioni di Windows ignorano gli attributi e il ripiego lì non ha ombra. dwmapi.dll è quella di
// themeWindow (dwmLib)
static void popupFrame(HWND hwnd) {
    HMODULE dwm = dwmLib();
    if (!dwm) return;
    typedef HRESULT(WINAPI * PFN)(HWND, DWORD, LPCVOID, DWORD);
    static PFN set = (PFN)GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (!set) return;
    DWORD round = 2;           // DWMWA_WINDOW_CORNER_PREFERENCE = DWMWCP_ROUND
    set(hwnd, 33, &round, sizeof(round));
    DWORD none = 0xFFFFFFFE;   // DWMWA_BORDER_COLOR = DWMWA_COLOR_NONE
    set(hwnd, 34, &none, sizeof(none));
}

// Il device: quello del processo se c'è; se no, o se non va per questa finestra, un WARP suo, senza
// pubblicarlo: l'ultimo riferimento è della finestra e lo libera gfxRelease. Niente passaggio da WARP alla
// GPU (la finestra dura pochi secondi) né ripristino se la GPU si perde: la finestra si chiude
static bool popupGfx() {
    UI.switched = true;
    GDev* d = devCurrent();
    HWND view = UI.alphaWin ? UI.hwnd : UI.viewWnd;
    bool ok = d && gfxAttach(G, d) && gfxCreateSwapchain(G, view, UI.hwnd, UI.alphaWin);
    if (!ok) {
        gfxRelease(G);
        d = gdevCreate(true);
        ok = d && gfxAttach(G, d) && gfxCreateSwapchain(G, view, UI.hwnd, UI.alphaWin);
    }
    return ok;
}

// La finestra di un menu o di un avviso a comparsa, con la sua grafica. L'ombra è quella di drawPanel,
// quindi la finestra è trasparente e più grande del pannello di shadowW × shadowH (si misurano qui, con
// la scala del suo schermo); senza angoli arrotondati di Windows, che ne metterebbe una sua. Se
// DirectComposition non va, una finestra opaca grande quanto il pannello, con gli angoli e l'ombra che
// Windows 11 dà loro. false se non parte (il registro dice perché)
static bool popupWindow(const wchar_t* cls, const char* noWindow, const char* noGfx, DWORD exStyle, int x, int y) {
    for (bool alpha : { true, false }) {
        UI.alphaWin = alpha;
        UI.hwnd = CreateWindowExW(exStyle | (alpha ? WS_EX_NOREDIRECTIONBITMAP : 0), cls, ZF_NAME,
                                  WS_POPUP | (alpha ? 0 : WS_CLIPCHILDREN), x, y, 1, 1, nullptr, nullptr, UI.inst, nullptr);
        if (!UI.hwnd) { hitchLog(noWindow, GetLastError(), 0); return false; }
        UI.themeLight = g_themeLight != 0;
        themeWindow(UI.hwnd);
        UI.viewWnd = nullptr;
        if (!alpha) {
            popupFrame(UI.hwnd);
            UI.viewWnd = createView(UI.hwnd);
            // La classe della figlia è quella di winClassRegister, col fondo del tema di quel momento: un tema
            // messo dopo (un processo solo menu) darebbe un lampo del colore sbagliato prima del primo frame
            SetClassLongPtrW(UI.viewWnd, GCLP_HBRBACKGROUND, (LONG_PTR)themeBrush());
        }
        UI.scale = scaleInitial(UI.hwnd); // creata nel punto del clic (o nell'angolo dell'avviso): la scala di quello schermo, o --scala
        if (popupGfx()) {
            UI.shadowW = alpha ? (int)px(ui::SHADOW_X) : 0;
            UI.shadowH = alpha ? (int)px(ui::SHADOW_Y) : 0;
            return true;
        }
        gfxRelease(G);
        if (alpha) hitchLog("finestra a comparsa: senza trasparenza", 0, 0);
        DestroyWindow(UI.hwnd); // WM_DESTROY manda un WM_QUIT: popupWindow lo toglie, il ciclo del tentativo dopo non lo deve vedere
        MSG q;
        while (PeekMessageW(&q, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) {}
        UI.hwnd = nullptr;
    }
    hitchLog(noGfx, 0, 0);
    return false;
}

// Le voci della richiesta nel menu: le scritte vivono in PopupMenu::labels (deque: indirizzi stabili), il
// percorso di ogni voce in PopupMenu::paths (stesso indice, i separatori hanno il posto vuoto)
static void popupFill(const PopupMenuReq& req) {
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    t_popupSlow.clear();
    m.vals.clear();
    m.target = -1;
    m.hot = -1;
    m.background = false;
    m.screenPt = POINT{};
    for (const PopupItem& it : req.items) {
        if (!it.id) { menuSep(); m.paths.resize(m.items.size()); t_popupSlow.resize(m.items.size()); continue; }
        m.labels.push_back(it.label);
        const wchar_t* label = m.labels.back().c_str();
        m.labels.push_back(it.keys);
        const wchar_t* keys = m.labels.back().c_str();
        m.items.push_back(MenuItem{ label, keys, it.id, it.enabled, it.icon, it.dim });
        m.paths.resize(m.items.size());
        m.paths.back() = it.path;
        t_popupSlow.resize(m.items.size());
        t_popupSlow.back() = it.slow && !it.path.empty();
    }
    if (!m.items.empty() && !m.items.back().id) { m.items.pop_back(); m.paths.resize(m.items.size()); t_popupSlow.resize(m.items.size()); } // un separatore in fondo non serve
    m.search = req.search;
    m.maxRows = req.maxRows;
}

// Un tasto del tastierino premuto con Alt: una cifra di un codice Alt. Con BlocNum spento le cifre arrivano
// come frecce, Home, Fine, Ins…, ma senza il bit "esteso" (24) di lParam, che i tasti fuori dal tastierino hanno
static bool popupAltCode(WPARAM vk, LPARAM lp) {
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return true;
    switch (vk) {
    case VK_INSERT: case VK_END: case VK_DOWN: case VK_NEXT: case VK_LEFT: case VK_CLEAR: case VK_RIGHT: case VK_HOME: case VK_UP: case VK_PRIOR:
        return !(lp & (1 << 24));
    }
    return false;
}

// Mouse, tastiera e messaggi del menu a comparsa. Il mouse è catturato (WM_LBUTTONDOWN fuori dal menu lo
// chiude, come i menu di Windows), la tastiera è del menu finché ha il fuoco. Del motore arrivano solo i
// risultati delle icone e quelli degli appunti (la casella di ricerca): il resto di uiWndProc non serve qui
static LRESULT CALLBACK popupProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    PopupMenu& m = UI.menu;
    switch (msg) {
    case WM_NCCALCSIZE:
        if (wp) return 0; // tutto client: niente cornice
        break;
    case WM_NCHITTEST:
        return HTCLIENT;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        UI.dirty = true;
        return 0;
    }
    case WM_SETCURSOR: { // sopra la casella di ricerca il cursore di Windows per scrivere
        POINT c;
        GetCursorPos(&c);
        ScreenToClient(hwnd, &c);
        SetCursor(LoadCursorW(nullptr, m.open && m.searching && m.field.at(c.x, c.y) ? IDC_IBEAM : IDC_ARROW));
        return TRUE;
    }
    case WM_SIZE:
        if (UI.viewWnd) MoveWindow(UI.viewWnd, 0, 0, LOWORD(lp), HIWORD(lp), FALSE);
        gfxResize(LOWORD(lp), HIWORD(lp));
        UI.dirty = true;
        return 0;
    case WM_MOUSEMOVE: {
        if (!m.open) return 0;
        // Il mouse è catturato: ogni movimento sullo schermo arriva qui, e toglie la voce attiva. Windows ne
        // manda uno anche col mouse fermo (dopo SetCapture o una finestra che compare): non conta, se no la
        // prima voce evidenziata di un menu aperto dalla tastiera sparirebbe da sola
        POINT sp = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ClientToScreen(hwnd, &sp);
        if (sp.x == t_popupMouse.x && sp.y == t_popupMouse.y) return 0;
        t_popupMouse = sp;
        if (t_popupFieldDrag) { // selezione col mouse nella casella, finché il tasto è premuto
            if (wp & MK_LBUTTON) { m.field.dragTo(GET_X_LPARAM(lp)); UI.dirty = true; return 0; }
            t_popupFieldDrag = false;
        }
        int h = menuHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        // Con la casella il mouse sulla casella, su una voce spenta o fuori dal menu non toglie la voce
        // attiva che Invio sceglie (come nel menu con ricerca delle finestre)
        if (m.searching && h < 0) return 0;
        if (h != m.hot) { m.hot = h; UI.dirty = true; }
        return 0;
    }
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN: {
        if (!m.open) return 0;
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (!menuInside(x, y)) { menuClose(); return 0; } // fuori, anche nel margine dell'ombra: chiude e basta
        bool left = msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK;
        if (left && menuFieldPress(x, y, GetKeyState(VK_SHIFT) < 0, msg == WM_LBUTTONDBLCLK)) { // la casella prende il cursore, il menu resta
            t_popupFieldDrag = msg == WM_LBUTTONDOWN;
            return 0;
        }
        if (left) m.pressed = true;
        return 0;
    }
    // Gli altri tasti rilasciati e il menu di scelta rapida: a DefWindowProc, che con la finestra
    // catturata libera il mouse e manda WM_CONTEXTMENU; un clic fuori non chiuderebbe più il menu
    case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP: case WM_CONTEXTMENU:
        return 0;
    case WM_LBUTTONUP:
        t_popupFieldDrag = false;
        if (m.open && m.pressed) {
            m.pressed = false;
            menuExec(menuHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (m.open && m.visible < menuCount()) { // scorre solo se le voci non stanno
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            menuScroll(-wheelSteps((float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * ui::WHEEL_LINES));
            // Sotto il mouse fermo c'è un'altra voce. Il mouse fuori dal menu non tocca la voce attiva:
            // nemmeno la prima di un menu aperto dalla tastiera (il mouse fermo non la toglie, DESIGN §7)
            int h = menuHit(c.x, c.y);
            if (menuInside(c.x, c.y) && !(m.searching && h < 0)) m.hot = h; // il margine dell'ombra è fuori dal menu
        }
        return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: // Alt+lettera e F10 arrivano come tasti di sistema: non devono lasciare il menu aperto né suonare
        if (!m.open) return 0;
        // La ripetizione di Invio (o di Spazio, senza la casella dove è una lettera) non sceglie: l'Invio
        // tenuto che ha aperto il menu dalla tastiera sceglierebbe da solo la prima voce, già attiva. Con la
        // casella lo Spazio tenuto scrive spazi, come in ogni casella, anche quando è lo Spazio che ha aperto
        // il menu (da una voce di un altro menu): il carattere lo dà TranslateMessage, non questo tasto
        if ((wp == VK_RETURN || (wp == VK_SPACE && !m.searching)) && (lp & (1 << 30))) return 0;
        if (msg == WM_SYSKEYDOWN && !keyIsModifier(wp)) {
            // Un codice Alt (Alt+0200 per È) si scrive nella casella: il carattere arriva come WM_CHAR al
            // rilascio di Alt, e i suoi tasti non fanno altro
            if (m.searching && popupAltCode(wp, lp)) return 0;
            // Ogni altro Alt+tasto, F10 e Alt+F4 chiudono, con la casella o senza, come ogni altro tasto del
            // menu a comparsa (DESIGN §7): con la casella menuKey li darebbe a lei, che non ne fa niente. Un
            // modificatore da solo no (Alt+Maiusc cambia la lingua della tastiera); AltGr+lettera, che
            // scrive, arriva come WM_KEYDOWN (c'è Ctrl)
            menuClose();
            return 0;
        }
        menuKey(wp);
        return 0;
    case WM_SYSKEYUP: // Alt rilasciato, a DefWindowProc, metterebbe la finestra nel modo menu (SC_KEYMENU), che si prende i tasti dopo; il carattere di un codice Alt lo dà TranslateMessage, prima di qui
    case WM_SYSCHAR:
        return 0;
    case WM_CHAR: // le lettere sono della casella di ricerca, se c'è
        if (m.open) menuChar((wchar_t)wp);
        return 0;
    case WM_ACTIVATE: // un'altra finestra davanti (Alt+Tab, un clic dove il mouse non è catturato)
        if (LOWORD(wp) == WA_INACTIVE) menuClose();
        return 0;
    case WM_KILLFOCUS:
        menuClose();
        return 0;
    case WM_APP_ICON:
        onIconResults();
        return 0;
    case WM_APP_CLIPTEXT: { // Ctrl+V nella casella: il testo arriva da un thread; l'unica casella qui. Appunti occupati: solo il registro del thread (clipTextNotice qui non ha dove avvisare)
        std::unique_ptr<ClipText> c((ClipText*)lp);
        if (c->gen == g_clipGen && c->target == &m.field) menuInsert(c->text);
        return 0;
    }
    case WM_APP_CLIPSET: { // Ctrl+C o Ctrl+X nella casella: nessun avviso (qui non c'è dove mostrarlo), ma il testo tagliato che gli appunti non hanno preso torna
        std::unique_ptr<ClipSet> c((ClipSet*)lp);
        menuClipRestore(*c);
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        workDrain(hwnd, WM_APP, WM_APP_LAST); // i risultati rimasti in coda (device di un WARP, icone) si liberano
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// --- l'avviso a comparsa ------------------------------------------------------------------------
// Una finestra fuori da quelle dell'app che dà un avviso (come notice(), stessi colori e durata) senza
// prendere il fuoco né la tastiera: chi scrive altrove continua a scrivere. Sta in basso a destra
// dell'area di lavoro dello schermo principale e cresce verso l'alto con più avvisi; ogni avviso scade
// da solo (ui::NOTICE_INFO, ui::NOTICE_ERROR), resta finché il mouse è sopra la finestra, e un clic
// lo toglie. Chi lo chiede (popupNoticeShow) è un thread qualsiasi, anche quello dell'interfaccia: non
// aspetta niente. La finestra ha un thread suo, che nasce col primo avviso e finisce quando non ce
// ne sono più; il contenuto lo disegna il motore (un avviso è solo testo e un'icona: la finestra non
// ha lo stato dell'app, UI.popupWin). Dopo core/notice.h (Notice, noticeSet, drawNotice)

// Cosa mostrare. Il carattere, la dimensione e le animazioni sono quelli dell'app: la finestra usa
// quelli della prima richiesta con cui nasce
struct PopupNoticeReq {
    std::wstring text;
    bool info = true;         // un'informazione (C_ACCENT), non un errore (C_ERR): come Notice::info
    uint32_t icon = 0;        // 0, o un'icona (IC_*) prima del testo: come Notice::icon
    int fontPx = 0;           // come PopupMenuReq::fontPx
    std::wstring face;        // come PopupMenuReq::face
    bool animations = true;   // come PopupMenuReq::animations (la dissolvenza della riga sotto il mouse)
    double t0 = 0;            // nowMs() di quando è stato chiesto (lo mette popupNoticeShow): per «primo frame» nel registro
};

// Lo stato del thread della finestra: quello del motore e gli avvisi che mostra
struct PopupNoticeState : UiState {
    std::vector<Notice> notices; // dal più vecchio (in alto) al più nuovo (in basso, vicino all'angolo)
    PopupNoticeReq look;         // la richiesta che l'ha aperta (carattere, dimensione, animazioni) e il t0 del primo frame
    HoverFade fade;              // la riga sotto il mouse
    int hot = -1;                // la riga sotto il mouse, -1 nessuna
    bool hover = false;          // il mouse è sulla finestra: gli avvisi non scadono
    bool closing = false;        // WM_CLOSE è già partito
    double last = 0;             // nowMs() dell'ultimo giro (popupNoticeTick): il tempo che il mouse sopra ha fermato
    int placedX = 0, placedY = 0, placedW = 0, placedH = 0; // dove l'ho messa l'ultima volta (SetWindowPos solo se cambia)
    bool relayout = true;        // gli avvisi sono cambiati: misure e posto da rifare (non a ogni movimento del mouse)
    double lastClick = -1e9;     // nowMs() dell'ultimo clic che ha tolto un avviso...
    POINT lastClickPt = {};      // ...e il suo punto dello schermo (la finestra si sposta quando un avviso se ne va): il secondo clic di un doppio clic sullo stesso punto non ne toglie un altro
};
static PopupNoticeState& noticeState() { return *static_cast<PopupNoticeState*>(t_ui); }

static const wchar_t kNoticeClass[] = ZF_ID L"-popup-avviso";
// Il timer della finestra: l'id 1 sta nell'intervallo dell'app (base.h) ma qui non c'è conflitto, perché la
// finestra ha la procedura sua e non passa da uiWndProc, che è dove i timer del motore (da 101) e dell'app si distinguono
static const UINT_PTR kNoticeTimer = 1;

// Gli avvisi chiesti e non ancora presi dalla finestra, la finestra e se c'è un thread: di tutti i thread,
// sotto un SRWLOCK che si tiene solo il tempo di spostare un vettore
static SRWLOCK g_noticeLock = SRWLOCK_INIT;
static std::vector<PopupNoticeReq> g_noticePending;
static HWND g_noticeHwnd = nullptr;
static bool g_noticeRunning = false;
struct NoticeLock {
    NoticeLock() { AcquireSRWLockExclusive(&g_noticeLock); }
    ~NoticeLock() { ReleaseSRWLockExclusive(&g_noticeLock); }
};

// Altezza di una riga: il testo con ui::POPNOTICE_ROW_PAD sopra e sotto (insieme); la finestra ha ui::GAP_S sopra e sotto
static float popupNoticeRowH() { return (float)F.lineH + px(ui::POPNOTICE_ROW_PAD); }

// Gli avvisi arrivati dagli altri thread entrano nella finestra, e il più vecchio esce se sono troppi
static void popupNoticeTake() {
    PopupNoticeState& s = noticeState();
    if (s.closing) return; // sta chiudendo: gli avvisi restano in coda, e il thread apre un'altra finestra (popupNoticeThread)
    std::vector<PopupNoticeReq> got;
    {
        NoticeLock lock;
        got.swap(g_noticePending);
    }
    for (PopupNoticeReq& r : got) {
        if (s.notices.empty() && s.look.text.empty()) s.look = r; // il primo: il suo carattere e il suo t0
        s.notices.emplace_back();
        noticeSet(s.notices.back(), r.text, r.info, r.icon);
    }
    while ((int)s.notices.size() > ui::POPNOTICE_ROWS) s.notices.erase(s.notices.begin());
    s.relayout = true;
    UI.dirty = true;
}

// Dove sta e quanto è grande: larga quanto l'avviso più largo (fra POPNOTICE_W_MIN e POPNOTICE_W_MAX),
// alta quanto le sue righe, con l'angolo in basso a destra a ui::POPNOTICE_MARGIN dall'area di lavoro
// dello schermo principale. Cresce verso l'alto: il bordo in basso non si muove
static bool popupNoticePlace() {
    PopupNoticeState& s = noticeState();
    if (!s.relayout) return false;
    s.relayout = false;
    float tw = 0;
    for (const Notice& n : s.notices) {
        float w = textWidth(n.text) + (n.icon ? (float)F.lineH + px(ui::GAP_S) : 0);
        tw = std::max(tw, w);
    }
    int w = (int)ceilf(std::max(px(ui::POPNOTICE_W_MIN), std::min(px(ui::POPNOTICE_W_MAX), tw + px(ui::PAD_X) * 2)));
    int h = (int)ceilf((float)s.notices.size() * popupNoticeRowH() + px(ui::GAP_S) * 2);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &mi);
    int m = (int)ceilf(px(ui::POPNOTICE_MARGIN));
    int x = mi.rcWork.right - m - w, y = mi.rcWork.bottom - m - h;
    if (x == s.placedX && y == s.placedY && w == s.placedW && h == s.placedH) return false;
    s.placedX = x; s.placedY = y; s.placedW = w; s.placedH = h;
    SetWindowPos(UI.hwnd, HWND_TOPMOST, x, y, w + UI.shadowW, h + UI.shadowH, SWP_NOACTIVATE); // l'ombra sporge a destra e sotto
    UI.dirty = true;
    return true;
}

// Un giro: il mouse è sopra o no, scadono gli avvisi (se il mouse è sopra, nessuno: il tempo passato sopra
// si aggiunge a tutti), la finestra si adatta o, senza più avvisi, si chiude; e il timer dopo: alla
// scadenza del primo avviso, o ogni 100 ms finché il mouse è sopra (per vederlo uscire)
static void popupNoticeTick() {
    PopupNoticeState& s = noticeState();
    if (!UI.hwnd || s.closing) return;
    double now = nowMs();
    if (s.hover) {
        double d = now - s.last;
        for (Notice& n : s.notices) n.until += d;
    }
    s.last = now;
    POINT c = { INT_MIN, INT_MIN }; // se GetCursorPos fallisce (desktop bloccato, richiesta UAC): fuori da ogni finestra, gli avvisi scadono
    GetCursorPos(&c);
    // Il punto è dentro la finestra: non WindowFromPoint, che a quanto si deduce (non misurato) chiede
    // (WM_NCHITTEST) alle finestre sotto il mouse, anche di altri processi, e qui non c'è niente da aspettare.
    // La finestra è sempre sopra, quindi sotto il mouse c'è lei; solo un'altra finestra "sempre sopra"
    // potrebbe coprirla, e allora gli avvisi restano finché il mouse è in quell'angolo: il lato sicuro,
    // nessun avviso non letto sparisce
    auto inside = [&]() { RECT wr; GetWindowRect(UI.hwnd, &wr); wr.right -= UI.shadowW; wr.bottom -= UI.shadowH; return PtInRect(&wr, c) != 0; };
    s.hover = inside();
    if (!s.hover) {
        size_t before = s.notices.size();
        s.notices.erase(std::remove_if(s.notices.begin(), s.notices.end(), [now](const Notice& n) { return n.until <= now; }), s.notices.end());
        if (s.notices.size() != before) { s.fade = HoverFade(); s.relayout = true; UI.dirty = true; }
    }
    if (s.notices.empty()) {
        s.closing = true;
        KillTimer(UI.hwnd, kNoticeTimer);
        PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
        return;
    }
    // Se la finestra si è accorciata o spostata, il mouse può non essere più sopra: lo si decide qui, non al giro
    // dopo, che altrimenti sommerebbe fino a POPNOTICE_POLL di tempo «sopra» a tutti gli avvisi
    if (popupNoticePlace()) s.hover = inside();
    int hot = -1;
    if (s.hover) {
        ScreenToClient(UI.hwnd, &c);
        float y = (float)c.y - px(ui::GAP_S);
        if (y >= 0) hot = (int)(y / popupNoticeRowH());
        if (hot >= (int)s.notices.size()) hot = -1;
    }
    if (hot != s.hot) { s.hot = hot; UI.dirty = true; }
    double wait = ui::POPNOTICE_POLL;
    if (!s.hover) {
        double next = s.notices.front().until;
        for (const Notice& n : s.notices) next = std::min(next, n.until);
        wait = std::max((double)ui::POPNOTICE_MIN_WAIT, next - now);
    }
    SetTimer(UI.hwnd, kNoticeTimer, (UINT)wait, nullptr);
}

// Il frame: il pannello e una riga per avviso, uguale a quella della barra di stato (drawNotice); sotto il
// mouse la riga si accende come quella di un menu (un clic la toglie)
static void popupNoticeDraw(double dt) {
    PopupNoticeState& s = noticeState();
    hoverFadeUpdate(s.fade, s.hot, dt);
    float W = (float)(G.w - UI.shadowW), H = (float)(G.h - UI.shadowH); // il pannello, senza il margine dell'ombra
    drawPanel(0, 0, W, H, px(ui::R_M), 1);
    float rh = popupNoticeRowH(), y = px(ui::GAP_S), padX = px(ui::PAD_X);
    for (int i = 0; i < (int)s.notices.size(); i++, y += rh) {
        drawPanelItem(0, W, y, rh, padX, hoverAlpha(s.fade, i), MI_NONE, nullptr, false, 0, 1); // il fondo della riga accesa, come una voce di menu
        drawNotice(padX, y, rh, W - padX, s.notices[i]);
    }
}

// I messaggi dell'avviso. Mai attiva (MA_NOACTIVATE, e WS_EX_NOACTIVATE): né fuoco né tastiera, il clic su di
// lei non toglie niente a chi scrive altrove; il mouse non è catturato
static LRESULT CALLBACK popupNoticeProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCCALCSIZE:
        if (wp) return 0; // tutto client: niente cornice
        break;
    case WM_NCHITTEST:
        return HTCLIENT;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        UI.dirty = true;
        return 0;
    }
    case WM_SIZE:
        if (UI.viewWnd) MoveWindow(UI.viewWnd, 0, 0, LOWORD(lp), HIWORD(lp), FALSE);
        gfxResize(LOWORD(lp), HIWORD(lp));
        UI.dirty = true;
        if (G.swap && LOWORD(lp) > 0) render(); // cresce o si accorcia a finestra visibile: il frame col posto nuovo subito, senza un fondo vuoto (come uiWndProc)
        return 0;
    case WM_MOUSEMOVE: { // il mouse è entrato o si muove: la riga sotto e il tempo fermo
        if (!UI.trackingMouse) { // l'uscita arriva come WM_MOUSELEAVE, subito: il tempo passato sopra si conta fino a lì, non fino al giro dopo
            TRACKMOUSEEVENT te = { sizeof(te), TME_LEAVE, hwnd, 0 };
            UI.trackingMouse = TrackMouseEvent(&te) != 0;
        }
        popupNoticeTick();
        return 0;
    }
    case WM_MOUSELEAVE:
        UI.trackingMouse = false;
        popupNoticeTick();
        return 0;
    case WM_LBUTTONDOWN: { // un clic toglie l'avviso sotto il mouse
        if (GET_X_LPARAM(lp) >= (int)G.w - UI.shadowW) return 0; // il margine dell'ombra non è di nessun avviso (sotto, il conto delle righe)
        PopupNoticeState& s = noticeState();
        double now = nowMs();
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ClientToScreen(hwnd, &pt); // prima di togliere: la finestra si sposta
        // Il secondo clic di un doppio clic (la classe non ha CS_DBLCLKS) sulla stessa riga non deve togliere
        // l'avviso che è sceso sotto il mouse: uno non letto. Per questo la tolleranza in verticale è mezza
        // riga e non il rettangolo del doppio clic (qualche pixel): un mouse che si sposta di poco resta sulla
        // stessa riga. Un'altra riga è un altro clic, e toglie quella che c'è lì: uno per clic. Il clic
        // scartato chiude il doppio clic: un terzo, anche veloce, è un clic nuovo e toglie l'avviso sotto
        if (clickRepeats(s.lastClick, s.lastClickPt, pt, GetSystemMetrics(SM_CXDOUBLECLK) / 2, (int)(popupNoticeRowH() * 0.5f) - 1)) {
            s.lastClick = -1e9;
            return 0;
        }
        int i = (int)(((float)GET_Y_LPARAM(lp) - px(ui::GAP_S)) / popupNoticeRowH());
        if (GET_Y_LPARAM(lp) >= px(ui::GAP_S) && i >= 0 && i < (int)s.notices.size()) {
            s.notices.erase(s.notices.begin() + i);
            s.lastClick = now;
            s.lastClickPt = pt;
            s.fade = HoverFade();
            s.hot = -1;
            s.relayout = true;
            UI.dirty = true;
            popupNoticeTick();
        }
        return 0;
    }
    // Gli altri pulsanti e il menu di scelta rapida non fanno niente: a DefWindowProc, WM_XBUTTONUP diventerebbe
    // un WM_APPCOMMAND (Indietro) per la shell
    case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP: case WM_CONTEXTMENU:
        return 0;
    case WM_TIMER:
        if (wp == kNoticeTimer) popupNoticeTick();
        return 0;
    case WM_APP_NOTICE:
        popupNoticeTake();
        popupNoticeTick();
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, kNoticeTimer);
        {
            NoticeLock lock;
            g_noticeHwnd = nullptr; // da qui chi chiede un avviso lo lascia in g_noticePending: il thread, finito il giro, ne apre un'altra
        }
        workDrain(hwnd, WM_APP, WM_APP_LAST); // i risultati rimasti in coda (device di un WARP) si liberano
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// Le classi delle finestre a comparsa e quella della figlia (la swapchain), una volta per processo. La figlia
// di solito c'è già (winClassRegister dell'app): una seconda registrazione non fa danno e non cambia la prima
static INIT_ONCE g_popupOnce = INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK popupRegister(PINIT_ONCE, PVOID, PVOID*) {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = popupProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kPopupClass;
    RegisterClassExW(&wc);
    wc.style = 0; // l'avviso non ha il doppio clic
    wc.lpfnWndProc = popupNoticeProc;
    wc.lpszClassName = kNoticeClass;
    RegisterClassExW(&wc);
    viewRegister(inst, themeBrush());
    return TRUE;
}

// La finestra, dalla creazione alla chiusura. 0 se è vissuta, 1 se non è partita (il registro dice perché)
static int popupLive(PopupMenuReq& req) {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    UI.inst = inst;
    UI.animations = req.animations;
    if (req.fontPx > 0) F.px = req.fontPx;
    if (!req.face.empty()) F.face = req.face;
    // Creata dove si clicca: lo schermo giusto, e la sua scala
    if (!popupWindow(kPopupClass, "menu a comparsa: non parte (finestra)", "menu a comparsa: non parte (Direct3D)",
                     WS_EX_TOOLWINDOW | WS_EX_TOPMOST, req.x, req.y))
        return 1;
    fontCreate(UI.scale);
    iconSetScaled();
    UI.rowH = rowHeightNow(); // senza layout(): menuPlace vuole l'altezza di una voce
    if (req.late) {
        double w0 = nowMs();
        if (WaitForSingleObject(req.late->ready, ui::POPUP_LATE_WAIT) == WAIT_OBJECT_0)
            req.items.insert(req.items.begin(), req.late->items.begin(), req.late->items.end());
        else
            hitchLog("menu a comparsa: voci in ritardo", 0, nowMs() - w0);
    }
    popupFill(req);

    // Dentro l'area di lavoro dello schermo del clic: a destra e sotto se ci sta, se no dall'altra parte
    // del punto; le voci che non ci stanno scorrono (menuPlace, con le misure dello schermo)
    PopupMenu& m = UI.menu;
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromPoint(POINT{ req.x, req.y }, MONITOR_DEFAULTTONEAREST), &mi);
    const RECT& work = mi.rcWork;
    int gw = G.w, gh = G.h;
    G.w = work.right - work.left;
    G.h = work.bottom - work.top;
    menuPlace(0, 0, req.byKey, nowMs()); // da tastiera la prima voce attiva: popupFill ha tolto hot
    G.w = gw;
    G.h = gh;
    int w = (int)ceilf(m.w), h = (int)ceilf(m.h);
    m.w = (float)w;
    m.h = (float)h;
    m.x = m.y = 0;
    m.openedAt = -1e9; // senza l'entrata del pannello: è la finestra a comparire
    int left = req.x + w > work.right ? req.x - w : req.x;
    int top = req.y + h > work.bottom ? req.y - h : req.y;
    left = std::max((int)work.left, std::min(left, (int)work.right - w));
    top = std::max((int)work.top, std::min(top, (int)work.bottom - h));
    SetWindowPos(UI.hwnd, HWND_TOPMOST, left, top, w + UI.shadowW, h + UI.shadowH, SWP_NOACTIVATE);
    m.open = true;
    UI.dirty = true;
    render(); // il primo frame prima di mostrarla: niente lampo del fondo
    t_popupMouse = POINT{ INT_MIN, INT_MIN };
    GetCursorPos(&t_popupMouse); // dov'è il mouse: il WM_MOUSEMOVE che Windows manda lì non è un movimento
    ShowWindow(UI.hwnd, SW_SHOWNOACTIVATE);
    SetForegroundWindow(UI.hwnd); // dopo il clic sull'icona: l'ultimo input è stato del processo, o l'icona ha passato il diritto (AllowSetForegroundWindow)
    if (GetForegroundWindow() != UI.hwnd) {
        // Windows ha negato il primo piano: senza, la tastiera va a un'altra finestra e nessun
        // WM_ACTIVATE chiuderebbe il menu, che resterebbe sopra le altre. Si chiude, e si scrive nel registro
        hitchLog("menu a comparsa: primo piano negato", 0, 0);
        menuClose();
    }
    SetCapture(UI.hwnd);
    // Il tempo dalla richiesta (code 1), o dalla creazione del processo se la richiesta è la sua partenza (code 0)
    hitchLog("menu a comparsa: primo frame", req.t0 > 0 ? 1 : 0, req.t0 > 0 ? nowMs() - req.t0 : processAgeMs());
    UI.dirty = true;
    // La GPU persa non si recupera (la finestra dura poco): si chiude, e la scelta non c'è
    while (loopStep(nullptr)) { if (UI.gpuLost) menuClose(); }
    return 0;
}

// Il menu a comparsa sul thread che chiama, con il suo stato e fino alla chiusura; poi la scelta è in
// req.chosen. 0 se la finestra è vissuta, 1 se non è partita (richiesta vuota, finestra o Direct3D). Il
// thread è dell'app (workStart): la scelta si esegue lì, a finestra chiusa. Un thread senza finestre sue
// (t_ui nullo) e un menu per volta nel processo (con un altro già aperto torna 1, senza aprire niente:
// il secondo si prenderebbe la cattura del mouse e chiuderebbe il primo). Ogni app include popup.cpp,
// anche prima di usarlo
static volatile LONG g_popupOpen = 0;
[[maybe_unused]] static int popupMenuRun(PopupMenuReq& req) {
    req.chosen = 0;
    if (req.items.empty() || t_ui) return 1;
    if (InterlockedCompareExchange(&g_popupOpen, 1, 0)) return 1;
    t_popupFieldDrag = false;
    InitOnceExecuteOnce(&g_popupOnce, popupRegister, nullptr, nullptr);
    iconInit(); // prima di coreStateFree, che usa il lock delle icone anche se la finestra non parte; una volta per processo
    t_winBorn = processAgeMs();
    std::unique_ptr<PopupState> st(new PopupState());
    t_ui = st.get();
    coreStateNew();
    UI.menuWin = UI.popupWin = true;
    t_popupReq = &req;
    int rc = popupLive(req);
    t_popupReq = nullptr;
    coreStateFree();
    t_ui = nullptr;
    InterlockedExchange(&g_popupOpen, 0);
    MSG q;
    while (PeekMessageW(&q, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) {} // un WM_QUIT rimasto non deve fermare il ciclo di chi ci ha chiamato
    return rc;
}

// La finestra dell'avviso, dalla creazione alla chiusura (senza più avvisi, o la GPU persa). 0 se è
// vissuta, 1 se non è partita (il registro dice perché). Prende gli avvisi già chiesti, così nasce
// con quello che deve mostrare e il primo frame è quello giusto
static int popupNoticeLive() {
    PopupNoticeState& s = noticeState();
    popupNoticeTake();
    if (s.notices.empty()) return 1;
    HINSTANCE inst = GetModuleHandleW(nullptr);
    UI.inst = inst;
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &mi);
    UI.animations = s.look.animations;
    if (s.look.fontPx > 0) F.px = s.look.fontPx;
    if (!s.look.face.empty()) F.face = s.look.face;
    // Creata dentro l'area di lavoro dello schermo principale: la sua scala è quella di dove sta
    if (!popupWindow(kNoticeClass, "avviso a comparsa: non parte (finestra)", "avviso a comparsa: non parte (Direct3D)",
                     WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, mi.rcWork.right - 1, mi.rcWork.bottom - 1))
        return 1;
    fontCreate(UI.scale); // niente icone della shell né UI.rowH: un avviso è testo e un'icona del font (drawNotice)
    popupNoticePlace();
    UI.dirty = true;
    render(); // il primo frame prima di mostrarla: niente lampo del fondo
    {
        NoticeLock lock;
        g_noticeHwnd = UI.hwnd;
    }
    ShowWindow(UI.hwnd, SW_SHOWNOACTIVATE); // mai SetForegroundWindow: il fuoco resta a chi ce l'ha
    hitchLog("avviso a comparsa: primo frame", 1, nowMs() - s.look.t0);
    // La durata conta da quando si vede, non da quando la richiesta è stata presa: nascere (il device, anche un
    // WARP) ha richiesto decine di millisecondi
    for (Notice& n : s.notices) n.until = nowMs() + (n.info ? ui::NOTICE_INFO : ui::NOTICE_ERROR);
    s.last = nowMs();
    popupNoticeTick();
    PostMessageW(UI.hwnd, WM_APP_NOTICE, 0, 0); // quelli arrivati mentre la finestra nasceva (g_noticeHwnd era ancora vuoto)
    // La GPU persa non si recupera (la finestra dura poco): si chiude, e gli avvisi non ancora visti si perdono
    while (loopStep(nullptr)) { if (UI.gpuLost && !s.closing) { s.closing = true; PostMessageW(UI.hwnd, WM_CLOSE, 0, 0); } }
    return 0;
}

// Il thread dell'avviso: una finestra dopo l'altra finché ci sono avvisi in coda. Un avviso arrivato
// mentre la finestra si chiude resta in g_noticePending (WM_DESTROY ha già tolto g_noticeHwnd): qui si
// guarda sotto lo stesso lock con cui popupNoticeShow decide se serve un thread, quindi o lo vede questo
// giro, o lo vede chi chiede e ne avvia uno nuovo. Non passa da workStart: vive quanto la finestra e non
// consegna un risultato a nessuno (come winThread), e a processo che esce con un avviso a schermo il
// thread lo ferma il sistema (la finestra sparisce con lui)
static DWORD WINAPI popupNoticeThread(void*) {
    InitOnceExecuteOnce(&g_popupOnce, popupRegister, nullptr, nullptr);
    iconInit(); // prima di coreStateFree, che usa il lock delle icone anche se la finestra non parte
    for (;;) {
        t_winBorn = processAgeMs();
        std::unique_ptr<PopupNoticeState> st(new PopupNoticeState());
        t_ui = st.get();
        coreStateNew();
        UI.popupWin = UI.noticeWin = true;
        int rc = popupNoticeLive();
        coreStateFree();
        t_ui = nullptr;
        MSG q;
        while (PeekMessageW(&q, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) {} // un WM_QUIT rimasto non deve fermare il ciclo
        NoticeLock lock;
        if (rc) g_noticePending.clear(); // la finestra non parte: niente da riprovare in cerchio
        if (g_noticePending.empty()) {
            g_noticeHwnd = nullptr;
            g_noticeRunning = false;
            return 0;
        }
    }
}

// true finché un avviso a comparsa è a schermo o sta per comparire (il thread della sua finestra è vivo), da un
// thread qualsiasi: chi sta per finire, e con lui il processo, aspetta che sia false (la finestra sparisce con
// il processo), ricontrollando ogni ui::POPNOTICE_POLL. Ogni app include popup.cpp, anche prima di usarlo
[[maybe_unused]] static bool popupNoticeBusy() {
    NoticeLock lock;
    return g_noticeRunning;
}

// Un avviso a comparsa, da un thread qualsiasi (anche quello dell'interfaccia): non aspetta niente, mette
// la richiesta in coda e sveglia la finestra, o avvia il thread se non c'è. false se il thread non parte.
// Ogni app include popup.cpp, anche prima di usarlo
[[maybe_unused]] static bool popupNoticeShow(PopupNoticeReq req) {
    if (req.text.empty()) return false;
    req.t0 = nowMs();
    bool start;
    HWND h;
    size_t mine; // il posto della mia richiesta in coda
    {
        NoticeLock lock;
        mine = g_noticePending.size();
        start = !g_noticeRunning;
        // Un thread che parte ora prende anche le richieste rimaste in coda da un tentativo fallito: il loro t0 è
        // vecchio e «primo frame» nel registro darebbe una falsa lentezza
        if (start) for (PopupNoticeReq& r : g_noticePending) r.t0 = req.t0;
        g_noticePending.push_back(std::move(req));
        h = g_noticeHwnd;
        g_noticeRunning = true;
    }
    if (start) {
        HANDLE t = CreateThread(nullptr, 0, popupNoticeThread, nullptr, 0, nullptr);
        if (!t) {
            DWORD err = GetLastError();
            bool others;
            {
                // Senza thread nessuno toglie dalla coda: il mio posto è ancora quello. Le richieste che gli
                // altri thread hanno messo dopo la mia (g_noticeRunning era già vero) restano: chi le ha chieste
                // si è sentito rispondere true. Se ce ne sono, g_noticeRunning resta vero e un secondo tentativo
                // fa partire il thread per loro; se fallisce anche quello restano in coda per il prossimo avviso
                NoticeLock lock;
                if (mine < g_noticePending.size()) g_noticePending.erase(g_noticePending.begin() + mine);
                others = !g_noticePending.empty();
                if (!others) g_noticeRunning = false;
            }
            hitchLog("avviso a comparsa: non parte (thread)", err, 0); // fuori dal lock: la riga può avviare il thread del registro
            if (others) {
                HANDLE t2 = CreateThread(nullptr, 0, popupNoticeThread, nullptr, 0, nullptr);
                if (t2) {
                    CloseHandle(t2);
                } else {
                    NoticeLock lock;
                    g_noticeRunning = false;
                }
            }
            return false;
        }
        CloseHandle(t);
    } else if (h) {
        PostMessageW(h, WM_APP_NOTICE, 0, 0);
    }
    return true;
}
