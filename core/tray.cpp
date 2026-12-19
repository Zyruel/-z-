// L'icona nell'area di notifica: una finestra nascosta di primo livello che riceve i messaggi di
// Shell_NotifyIcon, l'icona che si rimette quando la barra delle applicazioni si ricrea (Explorer
// riavviato) e il clic e il tasto destro dati all'app con il punto dello schermo (docs/core/DESIGN.md §7,
// "Icona nell'area di notifica"). L'app dà l'icona, il tooltip e che cosa fanno i clic con i richiami
// di core/app-richiami.h (appTrayIcon, appTrayTip, appTrayClick); di solito il clic apre il menu a
// comparsa del motore (core/popup.cpp, popupMenuRun), ma qui non si sa.
//
// Il modulo è facoltativo: nient'altro del motore lo chiama, e un'app che non lo include non definisce
// i suoi richiami. Si usa in uno di due modi per app; se si usassero tutti e due, o in due processi, il
// secondo che arriva non fa niente (il mutex di sessione, o trayFind per chi è nato prima: D-030), un'icona sola:
//  - un processo che tiene solo l'icona (il launcher di un'app, con --icona): trayRun, sul thread principale.
//    Non usa lo stato di una finestra (UI, G, F): niente tema, niente Direct3D, niente thread di lavoro,
//    e resta acceso tutto il giorno. Il mutex (kTrayMutex) fa sì che ce ne sia uno solo; gli altri processi lo
//    trovano con trayFind e lo chiudono con trayQuit;
//  - un processo che ha già le sue finestre: trayStart, da qualunque thread. Shell_NotifyIcon aspetta
//    Explorer, che può essere lento: finestra, icona e messaggi stanno su un thread nuovo, mai su quello
//    dell'interfaccia, e trayStop lo chiude. Nasce quando serve e costa un thread.
// I richiami girano sul thread della finestra dell'icona, che non deve aspettare niente: un'app con
// le finestre passa il gesto al suo thread dell'interfaccia con un messaggio. Un'icona per app e per
// sessione (D-030): in tutti e due i modi, chi arriva e ne trova già una non ne fa una seconda.
//
// Dopo core/base.h, core/theme.h (ui::TRAY_*), core/app-richiami.h (appTray*) e l'id.h dell'app (ZF_ID,
// ZF_NAME); trayRun vuole anche core/avvio.cpp (enableDpiAwareness).
// Carica shell32 e altri moduli della shell (Shell_NotifyIcon): non prima del primo frame di una finestra.

static const wchar_t kTrayClass[] = ZF_ID L"-icona"; // il nome che aveva nel launcher, rimasto: un processo acceso da prima di un aggiornamento si trova e si chiude lo stesso
static const wchar_t kTrayMutex[] = L"Local\\" ZF_ID L"-icona"; // «l'icona di questa app è di qualcuno», per sessione (D-030)
enum { TRAY_CALLBACK = WM_APP + 1, TRAY_ID = 1 };
enum { TRAY_RETRY_TIMER = 1 };

// Tutto questo è del thread della finestra dell'icona (il principale con trayRun, il suo con trayStart),
// tranne dove è scritto. g_trayMsgQuit è l'eccezione: trayQuit lo registra da qualunque thread (è lo stesso
// numero in ogni registrazione), e trayWindowCreate lo registra comunque prima della finestra, che lo legge in trayProc
static NOTIFYICONDATAW g_trayNid;
static HWND g_trayHwnd = nullptr;
static UINT g_trayMsgTaskbar = 0;     // "TaskbarCreated": Explorer si è riavviato e l'area di notifica è nuova
static UINT g_trayMsgQuit = 0;        // il messaggio con cui un altro processo chiede di chiudere (trayQuit)
static int g_trayTries = 0;           // tentativi di aggiungere l'icona non riusciti di fila (ui::TRAY_RETRY_MS)
static bool g_trayFailed = false;     // almeno un tentativo non è riuscito dall'ultima aggiunta: quando riesce lo dice il registro
static bool g_trayIconOwned = false;  // n.hIcon l'ha dato l'app (appTrayIcon) e il motore la distrugge; quella generica di Windows è condivisa e non si distrugge
constexpr double TRAY_ADDED_PER_MS = 10.0; // g_trayAddedAt è in decimi di ms
static volatile LONG g_trayAddedAt = 0; // processAgeMs() di quando l'icona è stata aggiunta la prima volta, in decimi di ms (0: non ancora, e per questo mai meno di 1; al massimo MAXLONG, circa 59 ore): per le misure di avvio, lette anche da altri thread. In ms con trayAddedMs()
static HANDLE g_trayThread = nullptr; // trayStart: il thread; di chi chiama trayStart e trayStop
static DWORD g_trayThreadId = 0;
static bool g_trayStopSent = false;   // trayStop ha chiesto la chiusura e il thread non è ancora finito: trayStart non lo dà per acceso
// Il gesto che appTrayClick sta ricevendo viene dalla tastiera (Invio, Spazio o il tasto Menu sull'icona: trayKeyGesture): l'app
// lo legge durante il richiamo e lo passa al menu (PopupMenuReq::byKey: la prima voce evidenziata, DESIGN §7);
// fuori dal richiamo è falso. Come g_menuByKey (core/menu.cpp): un'app che non lo legge resta com'era
static bool g_trayByKey = false;

// Come è andata la partenza di un'icona: chi la prova prima di creare la finestra (trayOnlyTake)
enum TrayOnly { TRAYONLY_OURS, TRAYONLY_TAKEN, TRAYONLY_FAIL };
static TrayOnly g_trayThreadState = TRAYONLY_FAIL; // il thread di trayStart lo scrive prima di SetEvent(ready), trayStart lo legge dopo l'attesa

// Il messaggio di chiusura, registrato una volta (lo stesso nome in ogni processo della stessa app)
static UINT trayMsgQuit() {
    if (!g_trayMsgQuit) g_trayMsgQuit = RegisterWindowMessageW(ZF_ID L".icona-chiudi");
    return g_trayMsgQuit;
}

// La finestra dell'icona di un processo qualunque della stessa app, 0 se non c'è
[[maybe_unused]] static HWND trayFind() { return FindWindowW(kTrayClass, nullptr); }

// L'icona nell'area di notifica (e ancora, dopo un riavvio di Explorer): quella che dà l'app, alla
// misura dell'icona piccola dello schermo; la versione 4 dà la posizione del clic sullo schermo. false se
// Windows non la prende (all'accesso l'area di notifica può non essere ancora pronta)
static bool trayAdd(HWND hwnd) {
    NOTIFYICONDATAW& n = g_trayNid;
    if (n.hIcon && g_trayIconOwned) DestroyIcon(n.hIcon);
    n = {};
    n.cbSize = sizeof(n);
    n.hWnd = hwnd;
    n.uID = TRAY_ID;
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP;
    n.uCallbackMessage = TRAY_CALLBACK;
    n.hIcon = appTrayIcon(GetSystemMetrics(SM_CXSMICON));
    g_trayIconOwned = n.hIcon != nullptr;
    if (!n.hIcon) n.hIcon = LoadIconW(nullptr, IDI_APPLICATION); // meglio un'icona qualunque che un clic su uno spazio vuoto
    const wchar_t* tip = appTrayTip();
    if (tip) { wcsncpy(n.szTip, tip, ARRAYSIZE(n.szTip) - 1); n.szTip[ARRAYSIZE(n.szTip) - 1] = 0; }
#ifdef ZF_DEV
    // Prove: ZF_ICONA_FALLISCI=<n> fa fallire i primi n tentativi, come un'area di notifica che non è
    // pronta, senza aspettare un accesso a Windows lento (letta una volta sola)
    static int failLeft = [] { wchar_t v[16]; return GetEnvironmentVariableW(L"ZF_ICONA_FALLISCI", v, 16) - 1u < 15u ? _wtoi(v) : 0; }();
    if (failLeft > 0) {
        failLeft--;
        hitchLog("icona nell'area di notifica: non si aggiunge (prova)", ERROR_NOT_READY, 0);
        return false;
    }
#endif
    // Un NIM_ADD andato in timeout può aver aggiunto l'icona lo stesso: NIM_MODIFY riesce solo se c'è.
    // Shell_NotifyIcon non imposta GetLastError: il codice nel registro sarebbe quello di un'altra chiamata
    if (!Shell_NotifyIconW(NIM_ADD, &n) && !Shell_NotifyIconW(NIM_MODIFY, &n)) {
        hitchLog("icona nell'area di notifica: non si aggiunge", 0, 0);
        return false;
    }
    // Senza la versione 4 i clic arrivano come WM_LBUTTONUP e WM_RBUTTONUP, che trayProc ignora: l'icona c'è e
    // non risponde. Non si toglie (un tentativo nuovo la rimetterebbe uguale): si scrive
    n.uVersion = NOTIFYICON_VERSION_4;
    if (!Shell_NotifyIconW(NIM_SETVERSION, &n)) hitchLog("icona nell'area di notifica: versione 4 non accettata, i clic non arrivano", 0, 0);
    if (!g_trayAddedAt) g_trayAddedAt = (LONG)std::max(1.0, std::min(processAgeMs() * TRAY_ADDED_PER_MS, (double)MAXLONG));
    return true;
}

// Quando l'icona è stata aggiunta, in ms dalla creazione del processo (0: non ancora)
[[maybe_unused]] static double trayAddedMs() { return g_trayAddedAt / TRAY_ADDED_PER_MS; }

// trayAdd con il suo nuovo tentativo: se non riesce, un timer ci riprova (ui::TRAY_RETRY_MAX volte). Poi la
// finestra resta, senza timer e senza CPU, e aspetta solo TaskbarCreated (trayProc): un Explorer lento comunque
// la fa ricomparire, senza aspettare il prossimo accesso a Windows
static void trayAddRetry(HWND hwnd) {
    if (trayAdd(hwnd)) {
        if (g_trayFailed) hitchLog("icona nell'area di notifica: aggiunta dopo i tentativi falliti", 0, 0);
        g_trayFailed = false;
        KillTimer(hwnd, TRAY_RETRY_TIMER);
        g_trayTries = 0;
        return;
    }
    g_trayFailed = true;
    if (++g_trayTries > ui::TRAY_RETRY_MAX) {
        KillTimer(hwnd, TRAY_RETRY_TIMER);
        hitchLogCount("icona nell'area di notifica: finiti i tentativi, aspetto Explorer", (unsigned)(g_trayTries - 1), 0);
        return;
    }
    SetTimer(hwnd, TRAY_RETRY_TIMER, ui::TRAY_RETRY_MS, nullptr);
}

// Il gesto sull'icona (NIN_SELECT, NIN_KEYSELECT o WM_CONTEXTMENU nel punto x, y) viene dalla tastiera? Invio e
// Spazio sull'icona (Win+B, le frecce) non mandano NIN_KEYSELECT, al contrario di quel che dice la
// documentazione, ma gli stessi messaggi del clic (WM_LBUTTONDOWN, WM_LBUTTONUP, NIN_SELECT), con il punto
// dell'icona: provato con la tastiera vera su Windows 11 (prove\motore-minimo.cpp, --icona, le righe
// «icona: …» del registro). Il tasto Menu (e Maiusc+F10) manda WM_CONTEXTMENU, come il destro: si distingue
// allo stesso modo (dedotto da Invio, non provato con la tastiera vera: prove\solo-zyruel.md). Col mouse
// il cursore è lì; dalla tastiera è dove l'utente l'ha lasciato. Il cursore fermo sull'icona fa un gesto
// del mouse: il menu si apre lo stesso, senza la prima voce evidenziata; così anche senza cursore (desktop
// protetto, GetCursorPos fallisce). Il contrario, un clic del mouse col cursore spostato oltre la tolleranza
// prima che il messaggio arrivi, vale come tastiera (anche il destro): nient'altro che la prima voce
// evidenziata, e non si distingue in altro modo. Il punto e il cursore
// sono entrambi in pixel fisici solo con la scala per schermo (enableDpiAwareness): col ripiego per i
// Windows prima del 10 1703 un clic su uno schermo a un'altra scala può sembrare della tastiera, e il menu
// si apre con la prima voce evidenziata, nient'altro
static bool trayKeyGesture(UINT ev, int x, int y) {
    if (ev == NIN_KEYSELECT) return true; // dove Windows lo manda
    POINT c;
    if (!GetCursorPos(&c)) return false;
    int tol = GetSystemMetrics(SM_CXSMICON); // il lato dell'icona: il cursore che si sposta un poco dopo il clic resta mouse
    return abs(c.x - x) > tol || abs(c.y - y) > tol;
}

static LRESULT CALLBACK trayProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == TRAY_CALLBACK) {
        // Versione 4: il clic sinistro è NIN_SELECT, il destro WM_CONTEXTMENU; gli altri messaggi del mouse
        // (anche i WM_*BUTTONUP) arrivano ancora e non contano. Durante la chiamata g_trayByKey dice se il
        // gesto è della tastiera (trayKeyGesture); right è solo il tasto destro del mouse: il tasto Menu
        // arriva come WM_CONTEXTMENU ma è un gesto della tastiera (right falso, g_trayByKey vero)
        UINT ev = LOWORD(lp);
        if (ev == NIN_SELECT || ev == NIN_KEYSELECT || ev == WM_CONTEXTMENU) {
            int x = GET_X_LPARAM(wp), y = GET_Y_LPARAM(wp);
            g_trayByKey = trayKeyGesture(ev, x, y);
            appTrayClick(x, y, ev == WM_CONTEXTMENU && !g_trayByKey);
            g_trayByKey = false;
        }
        return 0;
    }
    if (msg == g_trayMsgTaskbar && msg) { g_trayTries = 0; trayAddRetry(hwnd); return 0; }
    if (msg == WM_TIMER && wp == TRAY_RETRY_TIMER) { trayAddRetry(hwnd); return 0; }
    if (msg == g_trayMsgQuit && msg) { DestroyWindow(hwnd); return 0; } // trayQuit, di un altro processo (o di questo)
    if (msg == WM_DESTROY) {
        Shell_NotifyIconW(NIM_DELETE, &g_trayNid);
        if (g_trayNid.hIcon && g_trayIconOwned) DestroyIcon(g_trayNid.hIcon);
        g_trayNid = {};
        g_trayIconOwned = false;
        g_trayHwnd = nullptr;
        g_trayAddedAt = 0;
        g_trayFailed = false;
        PostQuitMessage(0); // il ciclo di questo thread è nostro (trayRun o il thread di trayStart)
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// Il mutex di sessione che dice «l'icona di questa app è di qualcuno» (D-030), preso prima della finestra:
// trayFind da solo non vede chi sta ancora nascendo (un trayRun che ha il mutex e non ha ancora la finestra).
// Con TRAYONLY_OURS *mx è dell'icona, che lo chiude quando la finestra non c'è più (trayRun dopo il ciclo
// dei messaggi, il thread di trayStart alla fine); con gli altri esiti *mx è nullptr
static TrayOnly trayOnlyTake(HANDLE* mx) {
    *mx = CreateMutexW(nullptr, FALSE, kTrayMutex);
    if (!*mx) {
        if (GetLastError() == ERROR_ACCESS_DENIED) return TRAYONLY_TAKEN; // il mutex è di un processo elevato che ha l'icona: a noi non è concesso, ma c'è
        hitchLog("icona nell'area di notifica: non parte (mutex)", GetLastError(), 0);
        return TRAYONLY_FAIL;
    }
    if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(*mx); *mx = nullptr; return TRAYONLY_TAKEN; }
    return TRAYONLY_OURS;
}

// La finestra, sul thread che chiama, senza ancora l'icona. È di primo livello e mai mostrata, non "solo
// messaggi": FindWindow di trayQuit e il TaskbarCreated di Explorer non arrivano a una finestra solo
// messaggi. Nasce senza aspettare la shell (a differenza di trayAdd). false se non nasce
static bool trayWindowCreate() {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    g_trayMsgTaskbar = RegisterWindowMessageW(L"TaskbarCreated");
    trayMsgQuit();
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = trayProc;
    wc.hInstance = inst;
    wc.lpszClassName = kTrayClass;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) { // già registrata: trayStart dopo trayStop
        hitchLog("icona nell'area di notifica: non parte (classe)", GetLastError(), 0);
        return false;
    }
    g_trayHwnd = CreateWindowExW(WS_EX_TOOLWINDOW, kTrayClass, ZF_NAME, WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    if (!g_trayHwnd) { hitchLog("icona nell'area di notifica: non parte (finestra)", GetLastError(), 0); return false; }
    // Un processo elevato (amministratore) non riceve i messaggi di un processo a integrità più bassa (UIPI):
    // senza questo, Explorer riavviato (TaskbarCreated) e un trayQuit dell'app avviata dopo lo trovano sordo.
    // Senza diritti elevati la chiamata riesce e non serve; se fallisce l'icona funziona com'era: si scrive
    const UINT allowed[] = { g_trayMsgTaskbar, g_trayMsgQuit };
    for (UINT m : allowed)
        if (m && !ChangeWindowMessageFilterEx(g_trayHwnd, m, MSGFLT_ALLOW, nullptr))
            hitchLog("icona nell'area di notifica: messaggio non ammesso da un processo meno protetto (UIPI)", GetLastError(), 0);
    return true;
}

// La finestra e la prima aggiunta dell'icona (per trayRun, che non aspetta nessuno)
static bool trayCreate() {
    if (!trayWindowCreate()) return false;
    g_trayTries = 0;
    trayAddRetry(g_trayHwnd);
    return true;
}

// Il thread di trayStart: il mutex, la finestra, poi l'icona e il ciclo dei messaggi. trayStart aspetta solo
// fino alla finestra (SetEvent): l'aggiunta dell'icona, che aspetta Explorer, viene dopo. Finisce con la
// finestra (trayQuit) o con WM_QUIT di trayStop, e il mutex con lui: un'icona che non c'è più non tiene fuori
// un altro processo. Se l'icona non si aggiunge il thread resta, fermo, ad aspettare TaskbarCreated (trayAddRetry)
static DWORD WINAPI trayThread(void* ready) {
    MSG m;
    PeekMessageW(&m, nullptr, WM_USER, WM_USER, PM_NOREMOVE); // la coda del thread nasce qui: trayStop può mandarle WM_QUIT
    HANDLE mx = nullptr;
    TrayOnly state = trayOnlyTake(&mx); // la copia del thread: g_trayThreadState è di trayStart, che lo riscrive a ogni chiamata
    if (state == TRAYONLY_OURS && !trayWindowCreate()) state = TRAYONLY_FAIL;
    g_trayThreadState = state;
    SetEvent((HANDLE)ready); // da qui trayStart può tornare, e chiudere l'evento: non si tocca più
    if (state == TRAYONLY_OURS) {
        g_trayTries = 0;
        trayAddRetry(g_trayHwnd);
        while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (g_trayHwnd) DestroyWindow(g_trayHwnd); // WM_QUIT di trayStop: la finestra c'è ancora, e toglie l'icona
    }
    if (mx) CloseHandle(mx);
    return 0;
}

// L'icona in un processo che ha già le sue finestre: parte un thread, e torna quando la finestra c'è (circa
// un millisecondo, la prima finestra di quel thread: non aspetta la shell; l'icona compare quando Windows la
// prende, e se non la prende ci riprova da sé ogni ui::TRAY_RETRY_MS e poi aspetta TaskbarCreated). È un'attesa, anche se breve: da un
// thread che può aspettare, non dal thread dell'interfaccia. true se l'icona c'è, sta nascendo o aspetta
// Explorer (finiti i tentativi: ne resta uno solo, TaskbarCreated; per ritentare prima si fa trayStop): di questo
// processo, o già di un altro (trayRun, il launcher: D-030, non se ne fa una seconda, e trayStop qui non ha
// niente da togliere). false se thread, mutex o finestra non nascono (l'esito va nel registro), o se un
// trayStop che non ha finito in tempo lo sta ancora chiudendo (si riprova dopo). Già accesa: non fa niente.
// trayStart e trayStop vanno chiamati da un thread per volta
[[maybe_unused]] static bool trayStart() {
    if (g_trayThread) {
        if (WaitForSingleObject(g_trayThread, 0) == WAIT_TIMEOUT) return !g_trayStopSent;
        CloseHandle(g_trayThread); // il thread è finito (la finestra si è chiusa, o trayStop): se ne fa uno nuovo
        g_trayThread = nullptr;
        g_trayStopSent = false;
    }
    if (trayFind()) return true; // l'icona c'è già, di un altro processo: non se ne fa una seconda
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ready) { hitchLog("icona nell'area di notifica: non parte (evento)", GetLastError(), 0); return false; }
    g_trayThreadState = TRAYONLY_FAIL;
    g_trayThread = CreateThread(nullptr, 0, trayThread, ready, 0, &g_trayThreadId);
    if (!g_trayThread) hitchLog("icona nell'area di notifica: non parte (thread)", GetLastError(), 0);
    else WaitForSingleObject(ready, INFINITE); // il thread crea una finestra e non tocca la shell: un tetto lascerebbe un SetEvent su un handle chiuso
    CloseHandle(ready);
    if (!g_trayThread) return false;
    // Un trayRun che sta nascendo: il thread non ha più niente da fare, e finisce da sé. Limite noto: se quel
    // trayRun non crea la finestra (classe o finestra che falliscono, già scritto nel registro dal suo processo) e
    // chiude il mutex, qui l'icona non c'è e l'app non lo sa fino alla chiamata dopo (trayFind e il mutex sono
    // liberi: ne parte una sua). Un nuovo tentativo qui vorrebbe un thread che aspetta per ogni trayStart,
    // contro una finestra di millisecondi che non nasce quasi mai
    if (g_trayThreadState == TRAYONLY_TAKEN) {
        CloseHandle(g_trayThread);
        g_trayThread = nullptr;
        return true;
    }
    if (g_trayThreadState != TRAYONLY_OURS) { // la finestra non è nata: il thread chiude il mutex e finisce; se ne aspetta la fine, o un nuovo tentativo vedrebbe il mutex ancora preso
        WaitForSingleObject(g_trayThread, INFINITE);
        CloseHandle(g_trayThread);
        g_trayThread = nullptr;
        return false;
    }
    return true;
}

// Toglie l'icona e chiude il thread, da qualunque thread. Aspetta al massimo waitMs che la shell abbia
// tolto l'icona (NIM_DELETE: di solito un millisecondo): a fine processo, non durante l'uso. false se il
// thread non ha finito in tempo (resta suo, e un altro trayStop lo ritenta)
[[maybe_unused]] static bool trayStop(int waitMs = ui::TRAY_WAIT_MS) {
    if (!g_trayThread) return true;
    g_trayStopSent = true;
    PostThreadMessageW(g_trayThreadId, WM_QUIT, 0, 0); // se il thread è già finito non fa niente
    if (WaitForSingleObject(g_trayThread, (DWORD)waitMs) != WAIT_OBJECT_0) return false;
    CloseHandle(g_trayThread);
    g_trayThread = nullptr;
    g_trayStopSent = false;
    return true;
}

// Il mutex di sessione esiste ancora (qualcuno tiene l'icona, o sta per lasciarla)? Aperto e subito chiuso:
// non lo tiene in vita. Non si apre (processo elevato che lo tiene: ACCESS_DENIED): non si sa, e non si aspetta
static bool trayMutexLive() {
    HANDLE m = OpenMutexW(SYNCHRONIZE, FALSE, kTrayMutex);
    if (m) CloseHandle(m);
    return m != nullptr;
}

// Chiede a chi tiene l'icona, in questo processo o in un altro, di toglierla; aspetta al massimo waitMs che la
// sua finestra sparisca e che il mutex sia libero, così un secondo avvio non lo trova a metà. Non aspetta il
// processo: uno con le finestre (trayStart) non esce, e l'attesa sarebbe sempre tutta; uno con la sola icona
// (trayRun) lascia il mutex un istante prima di uscire, e a chi viene dopo basta. Aspetta: mai dal thread
// dell'interfaccia (da un thread, come fa il launcher di un'app). false se non c'è nessuna icona, o se la sua
// finestra rifiuta il messaggio (UIPI). true anche se allo scadere dell'attesa la finestra o il mutex ci sono
// ancora: chi deve saperlo guarda trayFind
[[maybe_unused]] static bool trayQuit(int waitMs = ui::TRAY_WAIT_MS) {
    HWND w = trayFind();
    if (!w) return false;
    // Una finestra di un processo elevato che non ammette il messaggio (un'icona accesa da una versione senza il
    // filtro UIPI) lo rifiuta: nessuna attesa che non finirebbe, e false, perché l'icona resta
    if (!PostMessageW(w, trayMsgQuit(), 0, 0)) return false;
    ULONGLONG until = GetTickCount64() + (ULONGLONG)waitMs;
    while ((IsWindow(w) || trayMutexLive()) && GetTickCount64() < until) Sleep(ui::FWD_POLL); // a tempo, non a giri: Sleep(10) a passi di 15,6 ms
    return true;
}

// Il processo che tiene solo l'icona (da wWinMain, prima di tema, Direct3D, thread di lavoro e cache):
// 0 se ha vissuto e ha finito (trayQuit), 1 se non è partito. Un secondo
// avvio esce subito (0): ce n'è uno solo
[[maybe_unused]] static int trayRun() {
    HANDLE mx; // lo chiude trayRun quando la finestra non c'è più; se esce subito (0) lo libera l'uscita del processo
    TrayOnly only = trayOnlyTake(&mx);
    if (only == TRAYONLY_FAIL) { logFlush(); return 1; }
    if (only == TRAYONLY_TAKEN || trayFind()) return 0; // l'icona c'è già (un altro trayRun, o un'app con le finestre: trayStart) o sta nascendo, o è di un processo acceso prima del mutex
    enableDpiAwareness(); // senza, l'icona piccola è quella a 96 dpi, ingrandita da Explorer
    if (!trayCreate()) { CloseHandle(mx); logFlush(); return 1; } // il processo finisce: il thread del registro non farebbe in tempo
#ifdef ZF_DEV
    if (g_trayAddedAt) hitchLog("icona nell'area di notifica: pronta", 0, trayAddedMs()); // dalla creazione del processo, quando Windows ha preso l'icona; solo in prova, a ogni avvio
#endif
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    CloseHandle(mx); // senza finestra non c'è più un'icona: un trayStart di un altro processo non deve credere che stia nascendo
    logFlush(); // l'ultima riga prima che il processo finisca
    return 0;
}
