// [z]t — avvio: una finestra sola, impostazioni.txt e la prima lettura in parallelo con Direct3D, il
// ciclo dei messaggi; --prova-avvio per le misure (DESIGN §8).

// impostazioni.txt letto su un thread all'avvio (il thread dell'interfaccia non tocca il disco)
struct SetLoad { HWND hwnd; std::vector<std::wstring> lines; };
ZF_WORK(WM_APP_SETLOAD, SetLoad)
static void setLoadRun(std::unique_ptr<SetLoad> L) {
    readDataLines(L"impostazioni.txt", L->lines);
    HWND h = L->hwnd;
    workPost<WM_APP_SETLOAD>(h, L.release());
}
static void onSetLoad(SetLoad* raw) {
    std::unique_ptr<SetLoad> L(raw);
    A.setLoaded = true;
    if (settingsLoaded(L->lines)) fontCreate(UI.scale);
    themeApply(); // tema scelto a mano in impostazioni.txt
    layout();
    if (A.loaded) tableRebuild(true); // l'ordine scelto, se la prima lettura è arrivata prima
    UI.dirty = true;
}

// --- una finestra sola (DESIGN §3) -------------------------------------------------------------------
// Il mutex dice "[z]t è aperto". Aprendolo di nuovo, questo processo porta davanti la finestra che
// c'è ed esce, prima di creare finestre o Direct3D: chi avvia un programma può portare una finestra
// in primo piano. Due avvii quasi insieme: il secondo aspetta che la finestra del primo esista
static HANDLE g_instance = nullptr;
static bool otherInstance() {
    g_instance = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-istanza");
    if (!g_instance || GetLastError() != ERROR_ALREADY_EXISTS) return false;
    HWND w = nullptr;
    ULONGLONG until = GetTickCount64() + ui::FWD_WAIT;
    while (!(w = FindWindowW(ZF_ID, nullptr)) && GetTickCount64() < until) Sleep(ui::FWD_POLL);
    if (!w) return false; // il primo non ha fatto la finestra: questo va avanti da solo
    if (IsIconic(w)) ShowWindowAsync(w, SW_RESTORE); // senza aspettare: il primo [z]t può essere fermo
    SetForegroundWindow(w);
    return true;
}

static DWORD WINAPI d3dPreload(void*) {
    LoadLibraryExW(L"d3d11.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return 0;
}

// --prova-avvio: dopo il primo frame, le letture e i frame di seguito con tutti i processi, poi le
// mediane nel registro e la chiusura (come prove\avvio.bat per [z]f)
struct Probe {
    bool on = false;
    double from = 0;
    std::vector<double> reads, nts, merges, frames;
};
static double median(std::vector<double>& v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    Probe probe;
    for (int i = 1; i < __argc; i++)
        if (__wargv && !wcscmp(__wargv[i], L"--prova-avvio")) probe.on = true;
    if (otherInstance()) return 0;
    HANDLE d3dTh = CreateThread(nullptr, 0, d3dPreload, nullptr, 0, nullptr); // d3d11.dll è a caricamento ritardato (build.bat)
    if (d3dTh) CloseHandle(d3dTh);
    hitchLog("--- avvio", GetCurrentProcessId(), 0);
    typedef BOOL(WINAPI * PFN_Ctx)(HANDLE);
    if (PFN_Ctx setCtx = (PFN_Ctx)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext"))
        setCtx((HANDLE)(LONG_PTR)-4); // PER_MONITOR_AWARE_V2

    themeStart(); // il fondo che compare subito è già quello del tema
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = uiWindowProc; // i messaggi comuni del motore, poi appWndProc (input.cpp)
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION); // la nostra arriva dopo il primo frame (winIconSet)
    wc.hbrBackground = themeBrush();
    wc.lpszClassName = ZF_ID;
    RegisterClassExW(&wc);
    viewRegister(inst, wc.hbrBackground);
    saveInit();
    winsInit();

    // Lo stato della finestra: quello di [z]t (con dentro UiState), poi quello del motore
    t_app = new App();
    tableWinInit(kCols, *t_app); // larghezze della prima volta; impostazioni.txt le cambia dopo
    t_app->sortCol = COL_CPU;    // ordine predefinito: CPU dal più alto (DESIGN §4)
    t_app->sortDesc = true;
    t_ui = t_app;
    coreStateNew();
    UI.inst = inst;
    UI.stMain = winAgeMs();

    HDC sdc = GetDC(nullptr);
    float sys = GetDeviceCaps(sdc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, sdc);
    UI.hwnd = CreateWindowExW(0, ZF_ID, ZF_NAME, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                              (int)(ui::WINDOW_W * sys), (int)(ui::WINDOW_H * sys), nullptr, nullptr, inst, nullptr);
    if (!UI.hwnd) return 1;
    SetWindowPos(UI.hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    UI.themeLight = g_themeLight != 0;
    themeWindow(UI.hwnd);
    UI.viewWnd = createView(UI.hwnd);
    InterlockedExchangePointer(&g_mainHwnd, UI.hwnd); // l'avvio ibrido: WARP, poi la GPU
    UI.scale = GetDpiForWindow(UI.hwnd) / 96.0f;

    // impostazioni.txt e la prima lettura dei processi, in parallelo con Direct3D
    settingsMarkStart();
    std::unique_ptr<SetLoad> L(new SetLoad{ UI.hwnd, {} });
    if (!workStart<setLoadRun>(L)) { settingsLoaded(std::vector<std::wstring>()); A.setLoaded = true; }
    if (!procsStart()) {
        DWORD e = GetLastError();
        hitchLog("lettura dei processi: non parte", e, 0);
        wchar_t m[96];
        _snwprintf(m, 95, L"Processi non letti: il thread della lettura non parte (errore %lu)", (unsigned long)e);
        m[95] = 0;
        A.readErrText = m;
        notice(m, false);
    }

    // Compare senza attivarsi e si attiva dopo il primo frame, come [z]f: la prima attivazione costa
    // a Windows 15–80 ms per il Text Input Framework (prove\ime-avvio.cpp)
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    GetStartupInfoW(&si);
    int show = (si.dwFlags & STARTF_USESHOWWINDOW) ? si.wShowWindow : SW_SHOWDEFAULT;
    bool activateLater = show == SW_SHOWNORMAL || show == SW_SHOW || show == SW_SHOWDEFAULT;
    ShowWindow(UI.hwnd, activateLater ? SW_SHOWNOACTIVATE : show);
    UpdateWindow(UI.hwnd);
    UI.stWindow = winAgeMs();
    if (!winGfxStart(true)) { MessageBoxW(UI.hwnd, L"Direct3D 11 non parte.", ZF_NAME, MB_ICONERROR); return 1; }
    UI.stGfx = winAgeMs();
    fontCreate(UI.scale);
    iconInit();
    iconSetScaled();
    UI.stFont = winAgeMs();
    RECT rc;
    GetClientRect(UI.hwnd, &rc);
    gfxResize(rc.right, rc.bottom);
    layout();

    // Breve attesa della prima lettura e delle impostazioni, così il primo frame mostra già l'elenco
    // pieno (DESIGN §8)
    {
        double t0 = nowMs();
        MSG m;
        while ((!A.loaded || !A.setLoaded) && nowMs() - t0 < ui::FIRST_WAIT) {
            if (PeekMessageW(&m, nullptr, WM_APP_SETLOAD, WM_APP_SETLOAD, PM_REMOVE)) DispatchMessageW(&m);
            else if (PeekMessageW(&m, nullptr, WM_APP_PROCS, WM_APP_PROCS, PM_REMOVE)) DispatchMessageW(&m);
            else Sleep(0);
        }
    }
    UI.stWait = winAgeMs();
    UI.dirty = true;

    bool started = false;
    int probeReads = 0;
    for (;;) {
        bool drew = false;
        if (!loopStep(&drew)) break;
        if (!started && UI.firstFrameDone) {
            started = true;
            if (activateLater) { // primo piano, se Windows lo permette ancora (nessun clic altrove nel frattempo)
                double ta = nowMs();
                SetForegroundWindow(UI.hwnd);
                UI.stActivate = nowMs() - ta;
            }
            winIconSet();
            hitchLog("avvio: contenuto", (unsigned)A.view.size(), UI.startupMs); // codice: i processi del primo frame
            if (probe.on) {
                hitchLog("prova avvio: prima lettura", (unsigned)A.procs.size(), A.firstReadAt);
                probe.from = nowMs();
                probeReads = A.reads;
            }
        }
        if (probe.on && probe.from > 0) {
            if (A.reads != probeReads) { // una lettura nuova
                probeReads = A.reads;
                probe.reads.push_back(A.readMs);
                probe.nts.push_back(A.ntMs);
                probe.merges.push_back(A.mergeMs);
            }
            if (drew && UI.switched) probe.frames.push_back(UI.frameMs);
            if ((probe.reads.size() >= ui::PROBE_READS && probe.frames.size() >= ui::PROBE_FRAMES) || nowMs() - probe.from > ui::PROBE_READ_WAIT) {
                hitchLog("prova avvio: lettura", (unsigned)probe.reads.size(), median(probe.reads));
                hitchLog("prova avvio: di cui NtQSI", (unsigned)probe.nts.size(), median(probe.nts));
                hitchLog("prova avvio: presa", (unsigned)probe.merges.size(), median(probe.merges));
                hitchLog("prova avvio: frame", (unsigned)A.view.size(), median(probe.frames));
                if (!probe.frames.empty()) hitchLog("prova avvio: frame 90%", (unsigned)probe.frames.size(), probe.frames[probe.frames.size() * 9 / 10]);
                probe.from = 0;
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            } else {
                UI.dirty = true; // un frame dopo l'altro, al ritmo del vsync
            }
        }
    }
    coreStateFree();
    stateDelete(t_app);
    t_ui = nullptr;
    saveFlush();
    logFlush();
    if (g_instance) CloseHandle(g_instance);
    return 0;
}
