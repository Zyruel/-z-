// [z]t — avvio: una finestra sola, impostazioni.txt e la prima lettura in parallelo con Direct3D, il
// ciclo dei messaggi; --prova-avvio per le misure (DESIGN §8).

// impostazioni.txt letto su un thread all'avvio (il thread dell'interfaccia non tocca il disco)
struct SetLoad { HWND hwnd; std::vector<std::wstring> lines; DWORD restartPid; bool read = false; };
ZF_WORK(WM_APP_SETLOAD, SetLoad)
static void setLoadRun(std::unique_ptr<SetLoad> L) {
    L->read = settingsRead(L->lines);
    // Il file che il processo di prima ha scritto per il riavvio (restartQueue): [z]t non ne legge niente
    if (L->restartPid) dataDelete((L"riavvio-" + std::to_wstring(L->restartPid) + L".txt").c_str());
    HWND h = L->hwnd;
    workPost<WM_APP_SETLOAD>(h, L.release());
}
static void onSetLoad(SetLoad* raw) {
    std::unique_ptr<SetLoad> L(raw);
    A.setLoaded = true;
    if (settingsLoaded(L->lines, L->read)) fontCreate(UI.scale);
    themeApply(); // tema scelto a mano in impostazioni.txt
    // Un ordine per una colonna che non si vede (le colonne si leggono dopo, o il file è scritto a mano): Nome
    for (int p = 0; p < PART_TABLES; p++) {
        TableState& st = partSt(p);
        if (st.sortCol > 0 && !(partWin(p).colOn >> st.sortCol & 1)) { st.sortCol = 0; st.sortDesc = false; }
    }
    layout();
    colsChanged(); // le letture in più che le colonne e il gruppo scelti vogliono
    if (A.loaded) tableRebuild(true); // l'ordine scelto, se la prima lettura è arrivata prima
    UI.dirty = true;
}

// --- una finestra sola (DESIGN §3) -------------------------------------------------------------------
// Il mutex dice "[z]t è aperto". Aprendolo di nuovo, questo processo porta davanti la finestra che
// c'è ed esce, prima di creare finestre o Direct3D: chi avvia un programma può portare una finestra
// in primo piano. Due avvii quasi insieme: il secondo aspetta che la finestra del primo esista
static HANDLE g_instance = nullptr;
static void instanceTake() { g_instance = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-istanza"); }
// La finestra di un [z]t che non è il processo skip (0: di uno qualsiasi), o nullptr
static HWND otherWindow(DWORD skip) {
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, ZF_ID, nullptr)) != nullptr;) {
        DWORD p = 0;
        GetWindowThreadProcessId(w, &p);
        if (p != skip) return w;
    }
    return nullptr;
}
// skip: il [z]t che ha chiesto i diritti e tarda a chiudersi (takeOver). Ha ancora il mutex e la finestra, ma non per
// molto: non vale «già aperto», e un altro [z]t, se c'è, ha già la sua
static bool otherInstance(DWORD skip) {
    instanceTake();
    // Il [z]t con i diritti ha creato il mutex con la sicurezza di chi è elevato: uno senza diritti non
    // lo apre (accesso negato), e questo vuol dire che c'è (DESIGN §5, "Diritti"). Gli manda la richiesta
    // di venire avanti, ma Windows (UIPI) non lascia passare i messaggi dal livello basso all'alto: la
    // finestra può restare dov'è
    if (!g_instance ? GetLastError() != ERROR_ACCESS_DENIED : GetLastError() != ERROR_ALREADY_EXISTS) return false;
    HWND w = nullptr;
    ULONGLONG until = GetTickCount64() + ui::FWD_WAIT;
    while (!(w = otherWindow(skip)) && !skip && GetTickCount64() < until) Sleep(ui::FWD_POLL);
    if (!w) return false; // il primo non ha fatto la finestra: questo va avanti da solo
    // Chiuso, ma aspetta la fine di un'azione sui servizi: si fa tornare. Se non torna (è appena uscito, o ha i
    // diritti e Windows non lascia passare la richiesta) questo va avanti da solo
    if (GetPropW(w, kClosingProp)) {
        if (!ShowWindowAsync(w, SW_SHOW)) return false;
        while (IsWindow(w) && !IsWindowVisible(w) && GetTickCount64() < until) Sleep(ui::FWD_POLL);
        if (!IsWindowVisible(w)) return false;
    }
    if (IsIconic(w)) ShowWindowAsync(w, SW_RESTORE); // senza aspettare: il primo [z]t può essere fermo
    SetForegroundWindow(w);
    return true;
}

// --- i diritti (DESIGN §5) ---------------------------------------------------------------------------
// [z]t ha i diritti di amministratore? (il token di questo processo, una chiamata). Con i diritti accende il
// privilegio di debug, che nel token c'è spento: si aprono anche i processi di sistema, come in Gestione attività, e
// quelli di un altro account. I programmi avviati da qui lo ereditano acceso
// err: perché non si è acceso, da scrivere dopo «--- avvio»
static bool elevatedStart(DWORD& err) {
    HANDLE tok = nullptr;
    // Il diritto di cambiare i privilegi serve solo dopo: se Windows lo nega, l'elevazione si legge lo stesso
    bool adjust = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES, &tok) != 0;
    if (!adjust && !OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return false;
    TOKEN_ELEVATION el = {};
    DWORD n = 0;
    const bool elevated = GetTokenInformation(tok, TokenElevation, &el, sizeof(el), &n) && el.TokenIsElevated;
    if (elevated) {
        TOKEN_PRIVILEGES tp = { 1, { { {}, SE_PRIVILEGE_ENABLED } } };
        err = ERROR_ACCESS_DENIED;
        if (adjust) { // AdjustTokenPrivileges riesce anche senza assegnare niente: lo dice GetLastError
            BOOL done = LookupPrivilegeValueW(nullptr, SE_DEBUG_NAME, &tp.Privileges[0].Luid) &&
                        AdjustTokenPrivileges(tok, FALSE, &tp, 0, nullptr, nullptr);
            err = GetLastError(); // riuscito del tutto: ERROR_SUCCESS
            if (!done && !err) err = ERROR_GEN_FAILURE;
        }
    }
    CloseHandle(tok);
    return elevated;
}

// --dopo=<pid>: il [z]t che ha chiesto i diritti è ancora aperto. Lo si chiude, adesso che questo è partito, e si aspetta
// che finisca (e abbia scritto impostazioni.txt, e lasciato il mutex), al più ELEVATE_WAIT; anche senza la finestra,
// perché può averla chiusa da poco chi usa il PC. Falso: il tempo è passato e la finestra c'era ancora
static bool takeOver(DWORD pid) {
    HWND w = nullptr;
    for (DWORD p = 0; (w = FindWindowExW(nullptr, w, ZF_ID, nullptr)) != nullptr;) {
        GetWindowThreadProcessId(w, &p);
        if (p == pid) break;
    }
    HANDLE prev = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (w && !PostMessageW(w, WM_CLOSE, 0, 0)) {
        if (IsWindow(w)) { if (prev) CloseHandle(prev); return true; } // resta aperto: lo trova otherInstance
        w = nullptr; // chiusa proprio adesso
    }
    if (prev) {
        const bool done = WaitForSingleObject(prev, ui::ELEVATE_WAIT) == WAIT_OBJECT_0;
        CloseHandle(prev);
        return done || !w;
    }
    // Di un altro account, e senza il privilegio di debug (un criterio può toglierlo) non si apre: finché Windows nega
    // l'accesso il processo c'è
    for (ULONGLONG until = GetTickCount64() + ui::ELEVATE_WAIT; GetTickCount64() < until; Sleep(ui::FWD_POLL)) {
        prev = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if (prev) { CloseHandle(prev); return true; } // il numero è già di un altro processo
        if (GetLastError() != ERROR_ACCESS_DENIED) return true;
    }
    return !w;
}

// --prova-avvio: dopo il primo frame, le letture e i frame di seguito con tutti i processi, poi le
// mediane nel registro (probeQuantile, core/avvio.cpp) e la chiusura (come prove\avvio.bat per [z]f)
struct Probe {
    bool on = false, partFull = false;
    double from = 0;
    std::vector<double> reads, nts, merges, frames;
};

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    Probe probe;
    std::wstring startFilter;
    int startPart = PART_PROCS;
    WinStart place; // dove riaprire la finestra dopo un aggiornamento (--finestra=)
    DWORD restartPid = 0, prevPid = 0;
    for (int i = 1; i < __argc; i++) {
        if (!__wargv) break;
        if (!wcscmp(__wargv[i], L"--prova-avvio")) probe.on = true;
        else if (!wcsncmp(__wargv[i], L"--filtro=", 9)) startFilter = __wargv[i] + 9;
        else if (!wcscmp(__wargv[i], L"--parte=servizi")) startPart = PART_SVC; // la parte di chi ha chiesto i diritti
        else if (!wcscmp(__wargv[i], L"--parte=avvio")) startPart = PART_RUN;
        else if (!wcscmp(__wargv[i], L"--parte=prestazioni")) startPart = PART_PERF;
        else if (!wcsncmp(__wargv[i], L"--riavvio=", 10)) restartPid = (DWORD)wcstoul(__wargv[i] + 10, nullptr, 10);
        else if (!wcsncmp(__wargv[i], L"--finestra=", 11)) placeParse(__wargv[i] + 11, place);
        else if (!wcsncmp(__wargv[i], L"--aggiorna-da=", 14)) U.base = __wargv[i] + 14; // prova: un server locale o una cartella invece di GitHub
#ifdef ZF_DEV
        // Le App di avvio su chiavi di prova (run.cpp): solo lettere, cifre, - e _, così la chiave resta sotto z-t-prova
        else if (!wcsncmp(__wargv[i], L"--avvio-prova=", 14)) {
            std::wstring k = __wargv[i] + 14;
            bool ok = !k.empty();
            for (wchar_t c : k) ok = ok && (iswalnum(c) || c == L'-' || c == L'_');
            if (ok) g_runTest = k;
        }
        else if (!wcsncmp(__wargv[i], L"--utente-prova=", 15)) devUserSet(__wargv[i] + 15); // chi sta usando il PC (utente.cpp)
        // I servizi da un file, in memoria (devservizi.cpp)
        else if (!wcsncmp(__wargv[i], L"--servizi-finti=", 16)) { g_fakeFile = __wargv[i] + 16; fakeLoad(); }
        // Il blocco della build di prova (devguard.cpp), tolto per i processi: solo a mano, mai in uno script
        else if (!wcscmp(__wargv[i], L"--processi-veri")) g_devRealProcs = true;
#endif
        else if (!wcsncmp(__wargv[i], L"--dopo=", 7)) prevPid = wcstoul(__wargv[i] + 7, nullptr, 10); // takeOver
    }
    DWORD debugErr = 0;
    const bool elevated = elevatedStart(debugErr);
    if (otherInstance(prevPid && !takeOver(prevPid) ? prevPid : 0)) return 0;
    d3dPreloadStart();
    hitchLog("--- avvio", GetCurrentProcessId(), 0);
    if (debugErr) hitchLog("privilegio di debug non acceso", debugErr, 0); // resta il rifiuto di chi non si apre
    enableDpiAwareness();
    themeStart(); // il fondo che compare subito è già quello del tema. Da qui di chi sono i dati è deciso (--utente-prova è già letto)
    winClassRegister(inst);
    saveInit();
    winsInit();

    // Lo stato della finestra: quello di [z]t (con dentro UiState), poi quello del motore
    t_app = new App();
    tableWinInit(kCols, *t_app); // larghezze della prima volta; impostazioni.txt le cambia dopo
    tableWinInit(kSvcCols, t_app->parts[PART_SVC].win); // i Servizi: per Nome, dalla A (lo stato predefinito)
    tableWinInit(kRunCols, t_app->parts[PART_RUN].win); // le App di avvio, anche loro per Nome
    t_app->sortCol = COL_CPU;    // ordine predefinito: CPU dal più alto (DESIGN §4)
    t_app->sortDesc = true;
    if (startPart == PART_PROCS) t_app->filter = startFilter; // il filtro di chi ha chiesto i diritti (di un'altra parte: sotto)
    t_app->elevated = elevated;
    t_ui = t_app;
    coreStateNew();
    UI.inst = inst;
    UI.stMain = winAgeMs();
    UI.mainInstance = true; // una finestra sola: controlla lei gli aggiornamenti
    UI.restartPid = restartPid;

    float sys = scaleSystem(); // la scala forzata con --scala, altrimenti il DPI del sistema
    // WS_EX_ACCEPTFILES: un file trascinato arriva con WM_DROPFILES (chi lo tiene aperto, DESIGN §6) senza chiamare
    // shell32 all'avvio, come farebbe DragAcceptFiles
    UI.hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, ZF_ID, ZF_NAME, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                              (int)(ui::WINDOW_W * sys), (int)(ui::WINDOW_H * sys), nullptr, nullptr, inst, nullptr);
    if (!UI.hwnd) return 1;
    // Nell'elenco delle finestre del motore: la raggiunge la fine dello scambio dell'exe (updSwapEnded)
    EnterCriticalSection(&g_winsLock);
    g_wins.push_back(WinEntry{ UI.hwnd, WIN_LIVE });
    LeaveCriticalSection(&g_winsLock);
    if (place.placeState >= 0) { // si riapre dov'era (la posizione "normale"; ingrandita o ridotta si mostra dopo)
        WINDOWPLACEMENT wp = { sizeof(wp) };
        wp.showCmd = SW_HIDE;
        wp.rcNormalPosition = place.place;
        SetWindowPlacement(UI.hwnd, &wp);
    }
    // Con i diritti di amministratore Windows non lascia arrivare il trascinamento da un'app senza: questi due
    // messaggi sì (WM_COPYGLOBALDATA, 0x0049, porta i dati del trascinamento). Nient'altro: ogni messaggio
    // aperto qui lo può mandare chiunque senza diritti
    ChangeWindowMessageFilterEx(UI.hwnd, WM_DROPFILES, MSGFLT_ALLOW, nullptr);
    ChangeWindowMessageFilterEx(UI.hwnd, 0x0049, MSGFLT_ALLOW, nullptr);
    SetWindowPos(UI.hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    UI.themeLight = g_themeLight != 0;
    themeWindow(UI.hwnd);
    UI.viewWnd = createView(UI.hwnd);
    InterlockedExchangePointer(&g_mainHwnd, UI.hwnd); // l'avvio ibrido: WARP, poi la GPU
    UI.scale = scaleInitial(UI.hwnd);

    // impostazioni.txt e la prima lettura dei processi, in parallelo con Direct3D
    settingsMarkStart();
    std::unique_ptr<SetLoad> L(new SetLoad{ UI.hwnd, {}, restartPid });
    if (!workStart<setLoadRun>(L)) { settingsLoaded(std::vector<std::wstring>(), false); A.setLoaded = true; } // non letto: non si riscrive
    if (!procsStart()) {
        DWORD e = GetLastError();
        hitchLog("lettura dei processi: non parte", e, 0);
        wchar_t m[96];
        _snwprintf(m, 95, L"Processi non letti: il thread della lettura non parte (errore %lu)", (unsigned long)e);
        m[95] = 0;
        A.readErrText = m;
        notice(m, false);
    }

    int show = startShow();
    if (place.placeState >= 0) // dopo un aggiornamento com'era, e in primo piano solo se lo era
        show = place.placeState == 1 ? (place.placeActive ? SW_SHOWMAXIMIZED : SW_MAXIMIZE) : place.placeState == 2 ? SW_SHOWMINNOACTIVE
             : place.placeActive ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE;
    winShowFirst(UI.hwnd, show); // compare senza attivarsi; loopStep la attiva dopo il primo frame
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
    firstWait([] { return A.loaded && A.setLoaded; }, { WM_APP_SETLOAD, WM_APP_PROCS });
    // Riaperto con i diritti dai Servizi: si torna lì (DESIGN §5). Dopo le impostazioni, che riempiono le
    // tabelle di tutte le parti; i servizi arrivano dopo il primo frame (svcStart)
    if (startPart != PART_PROCS) {
        partShow(startPart);
        A.filter = startFilter; // il filtro è di questa parte; la vista si fa alla prima lettura dei servizi
    }

    bool started = false;
    int probeReads = 0, mutexReads = 0;
    for (;;) {
        bool drew = false;
        if (!loopStep(&drew)) break;
        // Il [z]t di prima, di un altro account, tardava (takeOver): finché non finisce il suo mutex è negato. Si
        // riprova a ogni lettura, se no un altro avvio non saprebbe di questo
        if (!g_instance && A.reads != mutexReads) { mutexReads = A.reads; instanceTake(); }
        if (!started && UI.firstFrameDone) {
            started = true;
            winIconSet();
            hitchLog("avvio: contenuto", (unsigned)A.view.size(), UI.startupMs); // codice: i processi del primo frame
            // I servizi dopo il primo frame: la loro prima lettura dà solo il numero della barra laterale
            if (!svcStart()) { // la parte dice "Servizi non letti" invece di restare vuota
                hitchLog("lettura dei servizi: non parte", A.svcErrCode, 0);
                A.svcErr = true;
                svcErrSay(); // riaperto sui Servizi (--parte=servizi)
            }
            // E le App di avvio, per il numero delle accese (anche riaperto lì: partShow non le chiede prima del
            // primo frame, perché la lettura carica shell32)
            runAsk();
            updStartup(); // aggiornamento: pulizia della versione precedente, primo controllo più tardi
            if (probe.on) {
                probeFirstFrameLog(); // «primo frame»: dall'inizio del main, senza il caricamento prima (core/avvio.cpp)
                hitchLog("prova avvio: prima lettura", (unsigned)A.procs.size(), A.firstReadAt);
                probe.from = nowMs();
                probeReads = A.reads;
            }
        }
        // Riaperto su un'altra parte il primo frame è senza righe (le letture partono dopo): quando si riempie
        // (Prestazioni non ha righe: è piena col primo campione dei grafici)
        bool full = A.part == PART_PERF ? A.perf.cpu.count > 0 : !A.view.empty();
        if (probe.on && started && !probe.partFull && A.part != PART_PROCS && full) {
            probe.partFull = true;
            hitchLog("prova avvio: parte piena", (unsigned)A.view.size(), winAgeMs());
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
                hitchLog("prova avvio: lettura", (unsigned)probe.reads.size(), probeQuantile(probe.reads, 50));
                hitchLog("prova avvio: di cui NtQSI", (unsigned)probe.nts.size(), probeQuantile(probe.nts, 50));
                hitchLog("prova avvio: presa", (unsigned)probe.merges.size(), probeQuantile(probe.merges, 50));
                hitchLog("prova avvio: frame", (unsigned)A.view.size(), probeQuantile(probe.frames, 50));
                if (!probe.frames.empty()) hitchLog("prova avvio: frame 90%", (unsigned)probe.frames.size(), probeQuantile(probe.frames, 90));
                probe.from = 0;
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            } else {
                UI.dirty = true; // un frame dopo l'altro, al ritmo del vsync
            }
        }
    }
    // L'avviso di un'azione sui servizi non riuscita a finestra chiusa (svcCloseTell) vive con il processo:
    // si aspetta che sparisca, anche se [z]t sta per riaprirsi (in [z]f no: lì l'avviso non dice di un servizio fermo)
    if (g_instance && popupNoticeBusy()) { CloseHandle(g_instance); g_instance = nullptr; } // intanto un altro [z]t può partire
    while (popupNoticeBusy()) Sleep(ui::POPNOTICE_POLL);
    coreStateFree();
    stateDelete(t_app);
    t_ui = nullptr;
    bool restart = restartQueue(); // dopo un aggiornamento: l'app si riapre
    saveFlush();
    logFlush();
    if (g_instance) CloseHandle(g_instance); // prima del riavvio: il processo nuovo deve trovare libero il mutex
    if (restart) restartLaunch();
    return 0;
}
