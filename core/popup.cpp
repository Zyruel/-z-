// Il menu a comparsa: una finestra senza cornice, in un punto dello schermo, che mostra solo un menu
// (stesso pannello e stesse voci del menu della suite, core/menu.cpp), prende la tastiera e si chiude
// con un clic fuori, con Esc o quando un'altra finestra passa davanti. È la finestra del launcher di [z]f
// (app/z-f/launcher.cpp, menuWinRun) portata nel motore, così un'app fuori dalla suite che ha un'icona
// nell'area di notifica non la rifà da sé (docs/core/DESIGN.md §7, "Menu a comparsa").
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
// (coreStateNew) e core/loop.cpp (loopStep).

// Una voce del menu a comparsa
struct PopupItem {
    std::wstring label, keys; // la scritta, e il testo a destra (una scorciatoia, uno stato)
    int id = 0;               // > 0: una voce, che popupMenuRun dà alla scelta; 0: un separatore
    bool enabled = true;
    int icon = 0;             // come MenuItem::icon: 0 nessuna, 1 cartella, 2 unità, 3 spunta, 4 file (le icone 2 e 4 vogliono path)
    bool dim = false;         // elemento nascosto (icona attenuata)
    std::wstring path;        // il percorso per le icone 2 e 4
    bool slow = false;        // il percorso è su un'unità di rete o ottica (in [z]f slowPath): la sua icona va sulla coda lenta
};

// Cosa aprire e cosa è stato scelto. Si riempie prima e si passa a popupMenuRun, che dà l'esito in chosen
struct PopupMenuReq {
    std::vector<PopupItem> items;
    int x = 0, y = 0;         // il punto dello schermo (il clic sull'icona): il menu si apre a destra e sotto se ci sta, se no dall'altra parte
    bool search = false;      // la casella di ricerca in cima (PopupMenu::search)
    int maxRows = 0;          // voci visibili prima che scorra (PopupMenu::maxRows); 0: quante ne stanno nello schermo
    int fontPx = 0;           // il corpo del testo (impostazione "dimensione"); 0: quello di sempre
    std::wstring face;        // il carattere; vuoto: quello di sempre
    double t0 = 0;            // nowMs() di quando l'app ha ricevuto la richiesta, per «primo frame» nel registro; 0: dalla creazione del processo (un processo che parte solo per il menu)
    bool animations = true;   // l'impostazione "animazioni" dell'app: spenta, le dissolvenze della voce attiva arrivano subito
    int chosen = 0;           // l'esito: l'id della voce scelta, 0 se il menu si è chiuso senza una scelta
};

// Lo stato del thread della finestra: solo quello del motore (UiState), nessun campo dell'app
struct PopupState : UiState {};

static const wchar_t kPopupClass[] = ZF_ID L"-popup";
static thread_local PopupMenuReq* t_popupReq = nullptr; // la richiesta in corso su questo thread
static thread_local std::vector<std::wstring> t_popupSlow; // i percorsi lenti della richiesta (PopupItem::slow): il disegno non ha la voce, solo il percorso
static thread_local bool t_popupFieldDrag = false;      // il tasto è premuto nella casella: il mouse allarga la selezione

// La voce i è stata scelta (clic, Invio, Spazio): si ricorda e il menu si chiude (menuExec)
static void popupChosen(int i) {
    if (t_popupReq) t_popupReq->chosen = UI.menu.items[i].id;
    menuClose();
}

// Le icone di una voce: la cartella, l'unità o il file della shell, come nella lista. Le regole sono
// più semplici di quelle di [z]f (che guarda anche gli attributi del file): un file con l'icona sua
// (.exe, .lnk…) la prende dal file, gli altri dal tipo; un percorso lento (PopupItem::slow) va sulla
// coda lenta, per non fermare le icone delle finestre dell'app. Un'icona 2 o 4 senza percorso è la cartella
static void popupItemIcon(int icon, const std::wstring* path, bool dim, float x, float y, float ih, float k) {
    const IconEntry* ie = nullptr;
    bool slow = path && std::find(t_popupSlow.begin(), t_popupSlow.end(), *path) != t_popupSlow.end();
    if (icon == 4 && path && !path->empty()) {
        const wchar_t* name = path->c_str() + (path->find_last_of(L'\\') + 1); // senza barra: npos + 1 = 0
        const wchar_t* dot = wcsrchr(name, L'.');
        ie = dot && iconPerFile(dot) ? iconReal(*path, slow) : iconExt(name);
    } else if (icon == 2 && path && !path->empty()) {
        ie = iconForKey(*path, *path, 0, false, false, slow);
    } else {
        ie = iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
    }
    if (ie) drawIcon(x, y + floorf((ih - I.size) * 0.5f), *ie, fadeA(dim ? C_ICON_HIDDEN : C_ICON, k));
}

// Angoli arrotondati e niente bordo di Windows 11 (il contorno è quello del pannello, drawPanel); le
// altre versioni di Windows ignorano gli attributi. dwmapi.dll è già caricata da themeWindow
static void popupFrame(HWND hwnd) {
    HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
    typedef HRESULT(WINAPI * PFN)(HWND, DWORD, LPCVOID, DWORD);
    PFN set = dwm ? (PFN)GetProcAddress(dwm, "DwmSetWindowAttribute") : nullptr;
    if (!set) return;
    DWORD round = 2;           // DWMWA_WINDOW_CORNER_PREFERENCE = DWMWCP_ROUND
    set(hwnd, 33, &round, sizeof(round));
    DWORD none = 0xFFFFFFFE;   // DWMWA_BORDER_COLOR = DWMWA_COLOR_NONE
    set(hwnd, 34, &none, sizeof(none));
}

// La scala del monitor dove sta la finestra (creata nel punto del clic: lo schermo giusto)
static float popupScale(HWND hwnd) {
    typedef UINT(WINAPI * PFN)(HWND);
    static PFN get = (PFN)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
    if (get) return get(hwnd) / 96.0f;
    HDC dc = GetDC(nullptr);
    float s = GetDeviceCaps(dc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, dc);
    return s;
}

// Il device: quello del processo se c'è; se no, o se non va per questa finestra, un WARP suo, senza
// pubblicarlo: l'ultimo riferimento è della finestra e lo libera gfxRelease. Niente passaggio da WARP alla
// GPU (la finestra dura pochi secondi) né ripristino se la GPU si perde: la finestra si chiude
static bool popupGfx() {
    UI.switched = true;
    GDev* d = devCurrent();
    bool ok = d && gfxAttach(G, d) && gfxCreateSwapchain(G, UI.viewWnd, UI.hwnd);
    if (!ok) {
        gfxRelease(G);
        d = gdevCreate(true);
        ok = d && gfxAttach(G, d) && gfxCreateSwapchain(G, UI.viewWnd, UI.hwnd);
    }
    return ok;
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
        if (!it.id) { menuSep(); m.paths.resize(m.items.size()); continue; }
        m.labels.push_back(it.label);
        const wchar_t* label = m.labels.back().c_str();
        m.labels.push_back(it.keys);
        const wchar_t* keys = m.labels.back().c_str();
        m.items.push_back(MenuItem{ label, keys, it.id, it.enabled, it.icon, it.dim });
        m.paths.resize(m.items.size());
        m.paths.back() = it.path;
        if (it.slow && !it.path.empty()) t_popupSlow.push_back(it.path);
    }
    if (!m.items.empty() && !m.items.back().id) { m.items.pop_back(); m.paths.resize(m.items.size()); } // un separatore in fondo non serve
    m.search = req.search;
    m.maxRows = req.maxRows;
}

// Mouse, tastiera e messaggi del menu a comparsa. Il mouse è catturato (WM_LBUTTONDOWN fuori dal menu lo
// chiude, come i menu di Windows), la tastiera è del menu finché ha il fuoco. Del motore arrivano solo i
// risultati delle icone e quelli degli appunti (la casella di ricerca): il resto di uiWndProc non serve qui
static LRESULT CALLBACK popupProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    PopupMenu& m = UI.menu;
    switch (msg) {
    case WM_NCCALCSIZE:
        if (wp) return 0; // tutto client: il pannello riempie la finestra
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
        if (!menuInside(x, y)) { menuClose(); return 0; } // fuori: chiude e basta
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
            // Le frazioni di scatto dei touchpad si sommano: una per una l'arrotondamento le perderebbe
            static thread_local float acc = 0;
            acc += (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * ui::WHEEL_LINES;
            int steps = (int)acc; // verso lo zero: il resto resta per il messaggio dopo
            acc -= (float)steps;
            menuScroll(-steps);
            int h = menuHit(c.x, c.y); // sotto il mouse fermo c'è un'altra voce
            if (!(m.searching && h < 0)) m.hot = h;
        }
        return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: // Alt+lettera e F10 arrivano come tasti di sistema: non devono lasciare il menu aperto né suonare
        if (m.open) menuKey(wp);
        return 0;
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
    case WM_APP_CLIPTEXT: { // Ctrl+V nella casella: il testo arriva da un thread; l'unica casella qui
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

// La classe della finestra e quella della sua figlia (la swapchain), una volta per processo. La figlia di
// solito c'è già (winClassRegister dell'app): una seconda registrazione non fa danno e non cambia la prima
static INIT_ONCE g_popupOnce = INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK popupRegister(PINIT_ONCE, PVOID, PVOID*) {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS | CS_DROPSHADOW; // l'ombra di Windows intorno al pannello
    wc.lpfnWndProc = popupProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kPopupClass;
    RegisterClassExW(&wc);
    viewRegister(inst, themeBrush());
    return TRUE;
}

// La finestra, dalla creazione alla chiusura. 0 se è vissuta, 1 se non è partita (il registro dice perché)
static int popupLive(PopupMenuReq& req) {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    UI.inst = inst;
    UI.hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, kPopupClass, ZF_NAME, WS_POPUP | WS_CLIPCHILDREN,
                              req.x, req.y, 1, 1, nullptr, nullptr, inst, nullptr); // dove si clicca: lo schermo giusto, e la sua scala
    if (!UI.hwnd) { hitchLog("menu a comparsa: non parte (finestra)", GetLastError(), 0); return 1; }
    UI.themeLight = g_themeLight != 0;
    themeWindow(UI.hwnd);
    popupFrame(UI.hwnd);
    UI.viewWnd = createView(UI.hwnd);
    UI.scale = popupScale(UI.hwnd);
    UI.animations = req.animations;
    if (req.fontPx > 0) F.px = req.fontPx;
    if (!req.face.empty()) F.face = req.face;
    if (!popupGfx()) {
        hitchLog("menu a comparsa: non parte (Direct3D)", 0, 0);
        DestroyWindow(UI.hwnd);
        return 1;
    }
    fontCreate(UI.scale);
    iconSetScaled();
    UI.rowH = rowHeightNow(); // senza layout(): menuPlace vuole l'altezza di una voce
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
    menuPlace(0, 0, false, nowMs());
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
    SetWindowPos(UI.hwnd, HWND_TOPMOST, left, top, w, h, SWP_NOACTIVATE);
    m.open = true;
    UI.dirty = true;
    render(); // il primo frame prima di mostrarla: niente lampo del fondo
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
