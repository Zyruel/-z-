// [z] — l'avvio di una finestra, uguale in ogni app: DPI, Direct3D caricato in parallelo, la classe
// della finestra, la comparsa senza attivarsi, la breve attesa delle prime letture, le misure della
// prova d'avvio. Dopo core/loop.cpp (uiWindowProc); l'ordine delle chiamate resta all'app, che sa
// cosa leggere e quando (in [z]f winRun, in [z]t wWinMain).

// Per monitor (V2), così testo e icone sono nitidi a ogni scala. Senza (Windows prima del 10 1703) il
// DPI del sistema: la finestra resta nitida sul monitor principale invece di essere ingrandita
static void enableDpiAwareness() {
    typedef BOOL(WINAPI * PFN_Ctx)(HANDLE);
    PFN_Ctx setCtx = (PFN_Ctx)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (setCtx && setCtx((HANDLE)(LONG_PTR)-4)) return; // PER_MONITOR_AWARE_V2
    SetProcessDPIAware();
}

// --scala=<n> (prompt 135): forza la scala dell'interfaccia, da SCALE_FORCED_MIN a SCALE_FORCED_MAX, anche col
// DPI di sistema a 96. Serve alle prove: WM_DPICHANGED porta in lp un puntatore a RECT, che da un altro
// processo non si può mandare, e senza questa opzione l'aspetto a 175% si vede solo sul monitor di
// Zyruel. Vale in ogni build del motore; se un'app la limita alle build di prova lo decide lei. La riga
// di comando si legge una volta sola (la statica locale è thread-safe: la chiamano anche i thread dei
// popup); fuori dai limiti, o non un numero, si ignora e si scrive una riga nel registro. 0 = nessuna
// (dichiarata in ui.h: la usano anche loop.cpp e stats.cpp, che vengono prima)
static float scaleFromCmdLine() {
    constexpr wchar_t kOpt[] = L"--scala=";
    constexpr size_t kLen = ARRAYSIZE(kOpt) - 1;
    for (int i = 1; __wargv && i < __argc; i++) {
        if (wcsncmp(__wargv[i], kOpt, kLen) != 0) continue;
        std::wstring v = __wargv[i] + kLen;
        for (wchar_t& c : v)
            if (c == L',') c = L'.'; // "1,75" come lo scrive chi parla italiano
        wchar_t* end = nullptr;
        double d = v.empty() ? 0 : wcstod(v.c_str(), &end);
        if (!v.empty() && end && !*end && d >= ui::SCALE_FORCED_MIN && d <= ui::SCALE_FORCED_MAX) return (float)d;
        hitchLog("--scala ignorata", 0, 0);
    }
    return 0;
}
static float scaleForced() {
    static const float s = scaleFromCmdLine();
    return s;
}

// La scala della finestra appena creata: quella forzata, altrimenti il DPI del monitor dove sta
[[maybe_unused]] static float scaleInitial(HWND hwnd) { // le app la chiamano alla creazione della finestra: finché non l'hanno adottata, zig avvisa
    float f = scaleForced();
    return f > 0 ? f : GetDpiForWindow(hwnd) / 96.0f;
}

// La scala del sistema, per misurare la finestra prima che esista: quella forzata, altrimenti il DPI
// del sistema (96 = 100%)
[[maybe_unused]] static float scaleSystem() {
    float f = scaleForced();
    if (f > 0) return f;
    HDC dc = GetDC(nullptr);
    float s = GetDeviceCaps(dc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, dc);
    return s;
}

// d3d11.dll è a caricamento ritardato (build.bat): un processo che non apre finestre (in [z]f l'icona
// nell'area di notifica, o chi consegna una cartella e esce) non la carica. Chi apre una finestra la
// carica qui, su un thread, in parallelo con tema e finestra, come faceva Windows con le importazioni
// normali (alla prima chiamata finirebbe sul thread della GPU, in concorrenza con i driver)
static DWORD WINAPI d3dPreload(void*) {
    LoadLibraryExW(L"d3d11.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return 0;
}
static void d3dPreloadStart() {
    HANDLE h = CreateThread(nullptr, 0, d3dPreload, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// La classe della finestra (ZF_ID) e quella della finestra figlia della swapchain (core/hybrid.cpp).
// Dopo themeStart: il fondo che compare prima di Direct3D è già quello del tema
static void winClassRegister(HINSTANCE inst) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = uiWindowProc; // i messaggi comuni del motore, poi appWndProc
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION); // quella dell'app arriva dopo il primo frame (winIconSet)
    wc.hbrBackground = themeBrush(); // finché Direct3D non è pronto
    wc.lpszClassName = ZF_ID;
    RegisterClassExW(&wc);
    viewRegister(inst, wc.hbrBackground);
}

// Come chi avvia l'app chiede di mostrarla (un collegamento "Ridotta a icona", "Ingrandita")
static int startShow() {
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    GetStartupInfoW(&si);
    return (si.dwFlags & STARTF_USESHOWWINDOW) ? si.wShowWindow : SW_SHOWDEFAULT;
}

// La finestra compare senza attivarsi e si attiva dopo il primo frame (loopStep, UI.activateLater):
// la prima attivazione di una finestra costa a Windows 15 ms, a volte fino a 80, per avviare il Text
// Input Framework del thread (prove\ime-avvio.cpp), e qui ritarderebbe il contenuto. Ridotta a icona,
// ingrandita o già dietro un'altra (show) si mostra come chiesto. Un'app che la mette sotto un'altra
// (in [z]f winPutBehind) legge prima la finestra in primo piano, che ShowWindow può cambiare; dopo,
// UpdateWindow
static void winShowFirst(HWND h, int show) {
    UI.activateLater = show == SW_SHOWNORMAL || show == SW_SHOW || show == SW_SHOWDEFAULT;
    ShowWindow(h, UI.activateLater ? SW_SHOWNOACTIVATE : show);
}

// Breve attesa delle prime letture, così il primo frame mostra già il contenuto (in [z]f la cartella e
// la barra laterale, in [z]t i processi e impostazioni.txt): si eseguono solo i messaggi ids, finché
// done() o per FIRST_WAIT. Il resto della coda aspetta il ciclo dei messaggi
template <class D> static void firstWait(D done, std::initializer_list<UINT> ids) {
    double t0 = nowMs();
    MSG m;
    while (!done() && nowMs() - t0 < ui::FIRST_WAIT) {
        bool got = false;
        for (UINT id : ids)
            if (PeekMessageW(&m, nullptr, id, id, PM_REMOVE)) { DispatchMessageW(&m); got = true; break; }
        if (!got) Sleep(0);
    }
    UI.stWait = winAgeMs();
    UI.dirty = true;
}

// --prova-avvio: il valore sotto cui sta pct per cento delle misure (50: la mediana; 90 per i frame
// lenti). Ordina v; vuoto: 0
static double probeQuantile(std::vector<double>& v, int pct) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[std::min(v.size() - 1, v.size() * (size_t)pct / 100)];
}

// --prova-avvio: la riga «prova avvio: primo frame», il tempo dall'inizio del main al primo frame disegnato
// (UI.stMain → UI.startupMs, che `render` scrive a quel frame). «contenuto» dell'app conta dalla creazione del
// processo e comprende il caricamento prima del main, che il programma non governa: questo no. Si chiama una
// volta, dopo il primo frame; prima non scrive niente. Il codice della riga è 0 (gli script tolgono « 0x…»)
[[maybe_unused]] static void probeFirstFrameLog() { // le app lo chiamano più tardi: senza, zig avvisa
    if (UI.startupMs > UI.stMain) hitchLog("prova avvio: primo frame", 0, UI.startupMs - UI.stMain);
}
