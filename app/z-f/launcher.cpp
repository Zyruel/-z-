// [z]f — il launcher: il menu dei preferiti dell'icona nell'area di notifica, nel menu a comparsa del
// motore (core/popup.cpp, DESIGN §7, "Launcher"). La finestra, il pannello C_MENU, la tastiera, la
// chiusura e il posto sullo schermo sono del motore: qui ci sono le voci (i preferiti, le fisse) e la
// scelta. Il menu gira su un thread senza lo stato di una finestra di [z]f (popupMenuRun): legge da sé
// preferiti.txt e impostazioni.txt, e la scelta si esegue a finestra chiusa, sullo stesso thread. Si apre
// in due modi: in un [z]f acceso con un messaggio registrato (g_msgMenu, che l'icona manda alla finestra
// del processo principale: un thread nuovo, winOpenMenu), o in un processo nuovo che parte solo per il
// menu (--menu=x,y, senza altre finestre: wWinMain, sul thread principale). Cartelle, nuova finestra e
// opzioni vanno a una finestra di un [z]f acceso, o a un [z]f normale avviato qui (il processo del menu
// non diventa il principale: il principale ha l'avvio grafico ibrido). Questo file sta dopo main.cpp: usa
// le sue finestre. In fondo, il processo dell'icona nell'area di notifica (--icona, iconRun), che apre il
// menu in uno di questi due modi.

static const wchar_t kIconClass[] = ZF_ID L"-icona"; // la finestra del processo dell'icona (--icona)

// Cosa si è scelto, da eseguire a finestra chiusa (launcherAct)
enum { LCH_NONE, LCH_FOLDER, LCH_FILE, LCH_NEW, LCH_OPTIONS, LCH_QUIT };
struct LaunchChoice { int kind = LCH_NONE; std::wstring path; };

// Gli id delle voci del menu a comparsa (PopupItem::id, che popupMenuRun dà alla scelta): le fisse, e un
// preferito è LID_FAV più il suo posto in LauncherMenu::favs
enum { LID_NEW = 1, LID_OPTIONS, LID_QUIT, LID_FAV = 100 };
// I codici di PopupItem::icon che servono qui (i nomi del motore non ci sono: come MenuItem::icon)
enum { LICON_FOLDER = 1, LICON_FILE = 4 };

// --- le voci -----------------------------------------------------------------------------------

// Il carattere, le animazioni e il tema come li dice impostazioni.txt (settingsLookRead, core/settings.cpp:
// il menu non ha lo stato di una finestra dove applicarli). Il tema lo mette solo il processo di solo
// menu (theme): in un [z]f acceso i colori del processo sono già quelli delle sue finestre
static void launcherLook(PopupMenuReq& req, bool theme) {
    SettingsLook look = { req.fontPx, req.face, req.animations, THEME_SYSTEM };
    settingsLookRead(look);
    req.fontPx = look.px;
    req.face = look.face;
    req.animations = look.animations;
    if (theme) themeColors(look.theme == THEME_LIGHT || (look.theme == THEME_SYSTEM && themeSystemLight()));
}

// I preferiti nell'ordine della barra laterale, con l'icona e il nome che hanno lì (un file con la sua
// icona, una cartella la cartella), poi le voci fisse. La scorciatoia non si mostra: qui non vale. Un
// preferito-file su un'unità di rete o ottica va sulla coda lenta delle icone (PopupItem::slow, che
// il motore guarda solo per le icone con un percorso: la cartella ha quella generica)
static PopupItem launcherItem(const std::wstring& label, int id, int icon, const std::wstring& path, bool slow) {
    PopupItem it;
    it.label = label;
    it.id = id;
    it.icon = icon;
    it.path = path;
    it.slow = slow;
    return it;
}

// Le voci fisse, che il menu ha subito; i preferiti li legge un altro thread (launcherFavsRead) mentre la
// finestra si prepara
static void launcherFixed(PopupMenuReq& req) {
    req.items.push_back(launcherItem(L"Nuova finestra", LID_NEW, 0, L"", false));
    req.items.push_back(launcherItem(L"Opzioni\x2026", LID_OPTIONS, 0, L"", false));
    req.items.push_back(PopupItem()); // un separatore
    req.items.push_back(launcherItem(L"Chiudi", LID_QUIT, 0, L"", false));
}

// Il lavoro del thread dei preferiti: legge preferiti.txt e i tipi delle unità e riempie le voci in arrivo
// (PopupLate, il motore le mette prima delle fisse), col separatore se ce n'è. favs è anche di launcherChoice
struct LauncherFavs {
    std::shared_ptr<PopupLate> late;
    std::shared_ptr<std::vector<SideItem>> favs;
};
static void launcherFavsRead(std::unique_ptr<LauncherFavs> r) {
    std::vector<SideItem> drives;
    drivesList(drives); // solo i tipi delle unità, senza leggere i volumi
    std::vector<SideItem>& favs = *r->favs;
    readFavFile(favs);
    for (size_t i = 0; i < favs.size(); i++) {
        const SideItem& f = favs[i];
        r->late->items.push_back(launcherItem(f.label, LID_FAV + (int)i, f.file ? LICON_FILE : LICON_FOLDER, f.path,
                                              f.file && slowDriveType(pathDriveType(f.path, drives))));
    }
    if (!favs.empty()) r->late->items.push_back(PopupItem());
    SetEvent(r->late->ready); // da qui il menu può leggere late->items e favs
}

// L'id della voce scelta, come cosa fare. Un file con la sua app; uno zip, come la barra laterale
// (favPlain), si apre come una cartella
static LaunchChoice launcherChoice(int id, const std::vector<SideItem>& favs) { // favs: letti, se id è un preferito
    LaunchChoice c;
    if (id == LID_NEW) c.kind = LCH_NEW;
    else if (id == LID_OPTIONS) c.kind = LCH_OPTIONS;
    else if (id == LID_QUIT) c.kind = LCH_QUIT;
    else if (id >= LID_FAV && id - LID_FAV < (int)favs.size()) {
        const SideItem& f = favs[(size_t)(id - LID_FAV)];
        c.path = f.path;
        c.kind = f.file && !zipNameEnd(f.path, f.path.size()) ? LCH_FILE : LCH_FOLDER;
    }
    return c;
}

// --- la scelta ---------------------------------------------------------------------------------

static std::wstring quoteArg(const std::wstring& p) { // i backslash finali si raddoppiano: D:\ non chiude le virgolette
    size_t n = 0;
    while (n < p.size() && p[p.size() - 1 - n] == L'\\') n++;
    return L"\"" + p + std::wstring(n, L'\\') + L"\"";
}

// Un [z]f normale in un processo nuovo (args: la riga di comando dopo l'exe, già con le virgolette): per
// quando nessun [z]f è acceso. Parte come un avvio qualunque, quindi con l'avvio grafico ibrido e il
// suo mutex; il processo del menu intanto finisce. Con keep (l'icona, che ha appena ricevuto il clic)
// il nuovo processo può portarsi in primo piano e il suo handle resta a chi chiama, che lo chiude
static bool launcherSpawn(const std::wstring& args, HANDLE* keep = nullptr) {
    std::wstring exe = exePath();
    if (exe.empty()) { hitchLog("menu del launcher: percorso dell'exe non letto", GetLastError(), 0); return false; }
    std::wstring cmd = quoteArg(exe) + (args.empty() ? std::wstring() : L" " + args);
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        hitchLog("menu del launcher: [z]f non parte", GetLastError(), 0);
        return false;
    }
    CloseHandle(pi.hThread);
    if (keep) { AllowSetForegroundWindow(pi.dwProcessId); *keep = pi.hProcess; }
    else CloseHandle(pi.hProcess);
    return true;
}

// Un messaggio registrato del launcher a una finestra del processo principale; il suo processo può
// portarsi in primo piano (l'ultimo input è stato qui). false se non c'è o non risponde: chi chiama
// ripiega su un processo suo
static bool launcherPostMsg(UINT msg, WPARAM wp, LPARAM lp) {
    HWND w = findMainInstance();
    if (!w) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    AllowSetForegroundWindow(pid);
    return PostMessageW(w, msg, wp, lp) != 0;
}

// Un comando senza percorso (LA_*)
static bool launcherPost(int action) { return launcherPostMsg(g_msgLaunch, (WPARAM)action, 0); }

// Un comando arrivato a una finestra del processo principale (appWndProc): una finestra in più nel suo
// processo, come Ctrl+N; le opzioni la vogliono col pannello aperto
static void launcherCommand(int action) {
    if (action == LA_NEW) winOpenNew(std::wstring());
    else if (action == LA_OPTIONS) winOpenNew(std::wstring(), std::wstring(), nullptr, false, true);
}

// Un avviso (un file che non si apre) nella finestra più in alto di un [z]f acceso, o in quella del
// [z]f che parte per questo: mai un dialogo
static void launcherNotice(const std::wstring& text) {
    HWND w = findMainInstance();
    if (w && copyDataSendKind(w, ZF_COPYDATA_NOTICE, text) == 1) return; // la finestra si porta davanti da sé
    launcherSpawn(quoteArg(L"--avviso=" + text));
}

// La scelta, dopo la chiusura della finestra e sullo stesso thread (che non ha più niente da disegnare:
// può aspettare una rete lenta o la finestra che risponde)
static void launcherAct(LaunchChoice c) {
    if (c.kind == LCH_NONE) return;
    if (c.kind == LCH_QUIT) { iconStop(); return; } // toglie l'icona (fino al prossimo accesso); senza il processo dell'icona non c'è niente da togliere
    if (c.kind == LCH_NEW) { if (!launcherPost(LA_NEW)) launcherSpawn(std::wstring()); return; }
    if (c.kind == LCH_OPTIONS) { if (!launcherPost(LA_OPTIONS)) launcherSpawn(L"--opzioni"); return; }
    if (c.kind == LCH_FILE) { // come favOpenRun: un'occhiata al file, poi la shell
        sideNoDiskBox();
        DWORD a = GetFileAttributesW(longPath(c.path).c_str()), err = 0;
        if (a == INVALID_FILE_ATTRIBUTES) err = GetLastError();
        else if (!(a & FILE_ATTRIBUTE_DIRECTORY)) {
            // Se la shell non lo apre lo dice Windows da sé (e "annullato", un UAC rifiutato, non è un
            // errore): come favOpenRun, solo nel registro
            DWORD shellErr = shellOpenNow(c.path.c_str());
            if (shellErr) hitchLog("menu del launcher: la shell non apre il file", shellErr, 0);
        } else c.kind = LCH_FOLDER; // intanto è diventato una cartella: si apre come tale
        if (err) {
            wchar_t buf[512];
            _snwprintf(buf, 511, L"%s: %s (codice %lu)", errText(err, true), c.path.c_str(), (unsigned long)err);
            buf[511] = 0;
            launcherNotice(buf);
            return;
        }
        if (c.kind == LCH_FILE) return;
    }
    HWND w = findMainInstance(); // LCH_FOLDER
    if (w && copyDataSend(w, c.path, std::wstring()) == 1) return;
    launcherSpawn(quoteArg(c.path));
}

// --- il menu ------------------------------------------------------------------------------------

// Il menu dalla richiesta alla scelta, su un thread senza lo stato di una finestra (popupMenuRun: il
// motore ne fa la finestra e lo tiene fino alla chiusura); poi la scelta, sullo stesso thread, che non ha
// più niente da disegnare e può aspettare la shell o la finestra che risponde. t0: nowMs() della
// richiesta, 0 se è la partenza del processo (il primo frame si conta da lì). only: il processo è
// partito solo per il menu (--menu=), che non ha finestre che abbiano già messo il tema. Un secondo menu
// mentre uno è aperto non si apre (popupMenuRun torna 1, senza scrivere niente): l'icona premuta due
// volte non ne fa due. 0 se il menu è vissuto, 1 se non è partito (finestra e Direct3D lo dicono nel
// registro; un altro menu già aperto no). I preferiti si leggono su un altro thread mentre la finestra si
// prepara (il motore li aspetta al massimo ui::POPUP_LATE_WAIT: con un disco lento il menu si apre con le
// sole voci fisse); se il thread non parte si leggono qui
static int launcherMenuRun(int x, int y, double t0, bool only) {
    PopupMenuReq req;
    req.x = x;
    req.y = y;
    req.t0 = t0;
    req.late = std::make_shared<PopupLate>();
    std::shared_ptr<std::vector<SideItem>> favs = std::make_shared<std::vector<SideItem>>();
    std::unique_ptr<LauncherFavs> job(new LauncherFavs{ req.late, favs });
    if (!workStart<launcherFavsRead>(job)) launcherFavsRead(std::move(job));
    launcherLook(req, only);
    launcherFixed(req);
    if (popupMenuRun(req)) return 1;
    launcherAct(launcherChoice(req.chosen, *favs));
    return 0;
}

// Il menu a (x, y) dello schermo nel processo solo menu, sul thread principale (wWinMain): 0 se è
// vissuto, 1 se non è partito
static int launcherMenuOnly(int x, int y) { return launcherMenuRun(x, y, 0, true); }

// Dove aprire il menu in questo processo, e da quando si conta il primo frame
struct LauncherAt { int x, y; double t0; };
// Un thread di menu per volta: finché uno vive (la lettura, il menu, la scelta che aspetta la shell) un
// altro clic sull'icona non ne fa partire un secondo, che leggerebbe i file per niente
static volatile LONG g_menuBusy = 0;
static void launcherAtRun(std::unique_ptr<LauncherAt> r) {
    launcherMenuRun(r->x, r->y, r->t0, false);
    InterlockedExchange(&g_menuBusy, 0);
    winEnded();
}

// Il menu in questo processo, chiesto da una finestra che ha ricevuto g_msgMenu: un thread nuovo, che
// conta in g_winCount (il processo non finisce finché il menu non ha eseguito la scelta) ma non tra le
// finestre di schede.txt
static void winOpenMenu(int x, int y) {
    if (InterlockedCompareExchange(&g_menuBusy, 1, 0)) return; // ce n'è già uno
    std::unique_ptr<LauncherAt> r(new LauncherAt{ x, y, nowMs() });
    InterlockedIncrement(&g_winCount);
    if (workStart<launcherAtRun>(r)) return;
    InterlockedExchange(&g_menuBusy, 0);
    hitchLog("menu del launcher: non parte (thread)", GetLastError(), 0);
    winEnded();
}

// --- l'icona -----------------------------------------------------------------------------------

// Il processo che tiene l'icona nell'area di notifica (--icona, DESIGN §7, "Launcher"): una finestra nascosta e
// Shell_NotifyIcon, nient'altro. Niente tema, niente Direct3D, niente thread di lavoro, niente cache:
// sta acceso tutto il giorno. Non usa lo stato di una finestra (A, G…): chi lo usa è il menu, che è in
// un altro processo. Ce n'è uno solo (mutex Local\z-f-icona); la finestra è di primo livello (mai
// mostrata) e non "solo messaggi": FindWindow di "Chiudi" e il TaskbarCreated di Explorer non
// arrivano a una finestra solo messaggi
enum { ICON_CALLBACK = WM_APP + 1, ICON_ID = 1 };
static NOTIFYICONDATAW g_iconNid;
static UINT g_msgTaskbar = 0;        // "TaskbarCreated": Explorer si è riavviato e l'area di notifica è nuova
static HANDLE g_iconMenuProc = nullptr; // il processo di solo menu partito da qui, finché è vivo
static int g_iconTries = 0;          // tentativi di aggiungere l'icona non riusciti di fila (ICON_RETRY_MS)
enum { ICON_RETRY_TIMER = 1 };

// Dall'opzione "Icona di [z]f all'avvio di Windows" (integration.cpp, su un thread): accesa avvia l'icona
// subito, spenta la toglie. Entrambe aspettano che sia fatto (finestra comparsa, processo finito, al
// massimo ICON_WAIT_MS): l'opzione si libera solo dopo, così un secondo clic non trova il processo a
// metà (una finestra non ancora creata che "Chiudi" non vede, il mutex ancora tenuto da quello che esce)
static bool iconStart() {
    if (FindWindowW(kIconClass, nullptr)) return true; // già accesa
    if (!launcherSpawn(L"--icona")) return false;
    for (int t = 0; t < ui::ICON_WAIT_MS; t += 10) {
        if (FindWindowW(kIconClass, nullptr)) return true;
        Sleep(10);
    }
    return false; // intanto può ancora comparire; chi chiama lo dice
}

static void iconStop() {
    HWND ic = FindWindowW(kIconClass, nullptr);
    if (!ic) return;
    DWORD pid = 0;
    GetWindowThreadProcessId(ic, &pid);
    HANDLE p = pid ? OpenProcess(SYNCHRONIZE, FALSE, pid) : nullptr;
    PostMessageW(ic, g_msgIconQuit, 0, 0);
    if (p) { WaitForSingleObject(p, ui::ICON_WAIT_MS); CloseHandle(p); } // il mutex lo libera l'uscita del processo
}

// L'icona nell'area di notifica (e ancora, dopo un riavvio di Explorer). L'icona piccola dell'exe
// (app\z-f\z-f.rc) alla misura dello schermo; la versione 4 dà la posizione del clic sullo schermo. false se
// Windows non la prende (all'accesso l'area di notifica può non essere ancora pronta)
static bool iconAdd(HWND hwnd) {
    NOTIFYICONDATAW& n = g_iconNid;
    if (n.hIcon) DestroyIcon(n.hIcon);
    n = {};
    n.cbSize = sizeof(n);
    n.hWnd = hwnd;
    n.uID = ICON_ID;
    n.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP;
    n.uCallbackMessage = ICON_CALLBACK;
    n.hIcon = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(ZF_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                GetSystemMetrics(SM_CYSMICON), 0);
    if (!n.hIcon) n.hIcon = LoadIconW(nullptr, IDI_APPLICATION); // condivisa: DestroyIcon non la tocca; meglio un'icona qualunque che un clic su uno spazio vuoto
    wcscpy(n.szTip, L"[z]f");
    // Un NIM_ADD andato in timeout può aver aggiunto l'icona lo stesso: NIM_MODIFY riesce solo se c'è
    if (!Shell_NotifyIconW(NIM_ADD, &n) && !Shell_NotifyIconW(NIM_MODIFY, &n)) {
        hitchLog("icona del launcher: non si aggiunge", GetLastError(), 0);
        return false;
    }
    n.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &n);
    return true;
}

// iconAdd con il suo nuovo tentativo: se non riesce, un timer ci riprova (ICON_RETRY_MAX volte, poi il
// processo esce: senza icona non serve a niente, e la voce Run lo riavvia al prossimo accesso)
static void iconAddRetry(HWND hwnd) {
    if (iconAdd(hwnd)) { KillTimer(hwnd, ICON_RETRY_TIMER); g_iconTries = 0; return; }
    if (++g_iconTries > ui::ICON_RETRY_MAX) { DestroyWindow(hwnd); return; }
    SetTimer(hwnd, ICON_RETRY_TIMER, ui::ICON_RETRY_MS, nullptr);
}

// Il clic sull'icona, in (x, y) dello schermo: il menu. Un [z]f acceso lo apre lui, in una finestra in
// più (g_msgMenu, come --menu=x,y); spento, parte un processo di solo menu. Finché quel processo è vivo
// un altro clic (il doppio clic, Invio che manda due messaggi) non ne fa partire un secondo
static void iconMenu(int x, int y) {
    // L'ultimo input è stato qui: la finestra del menu può prendere il fuoco. Se la finestra intanto
    // si chiude (o non risponde) il clic non va perso: parte il processo di solo menu
    if (launcherPostMsg(g_msgMenu, 0, MAKELPARAM((WORD)x, (WORD)y))) return;
    if (g_iconMenuProc) {
        if (WaitForSingleObject(g_iconMenuProc, 0) == WAIT_TIMEOUT) return;
        CloseHandle(g_iconMenuProc);
        g_iconMenuProc = nullptr;
    }
    wchar_t arg[48];
    _snwprintf(arg, 47, L"--menu=%d,%d", x, y);
    arg[47] = 0;
    launcherSpawn(arg, &g_iconMenuProc);
}

static LRESULT CALLBACK iconWinProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == ICON_CALLBACK) {
        // Versione 4: il clic sinistro è NIN_SELECT, il destro WM_CONTEXTMENU, la tastiera NIN_KEYSELECT; gli
        // altri messaggi del mouse (anche i WM_*BUTTONUP) arrivano ancora e non contano
        switch (LOWORD(lp)) {
        case NIN_SELECT: case NIN_KEYSELECT: case WM_CONTEXTMENU:
            iconMenu(GET_X_LPARAM(wp), GET_Y_LPARAM(wp));
            break;
        }
        return 0;
    }
    if (msg == g_msgTaskbar && msg) { g_iconTries = 0; iconAddRetry(hwnd); return 0; }
    if (msg == WM_TIMER && wp == ICON_RETRY_TIMER) { iconAddRetry(hwnd); return 0; }
    if (msg == g_msgIconQuit && msg) { DestroyWindow(hwnd); return 0; } // "Chiudi" del menu
    if (msg == WM_DESTROY) {
        Shell_NotifyIconW(NIM_DELETE, &g_iconNid);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// Il processo dell'icona, da wWinMain (--icona): 0 se ha vissuto e ha finito ("Chiudi", o
// iconAddRetry che ha rinunciato), 1 se non è partito
static int iconRun(HINSTANCE inst) {
    // Una sola icona: un secondo avvio (l'opzione, Windows all'accesso) esce subito
    HANDLE mx = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-icona");
    if (!mx) { hitchLog("icona del launcher: non parte (mutex)", GetLastError(), 0); logFlush(); return 1; }
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    enableDpiAwareness(); // senza, l'icona piccola è quella a 96 dpi, ingrandita da Explorer
    g_inst = inst;
    g_msgTaskbar = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = iconWinProc;
    wc.hInstance = inst;
    wc.lpszClassName = kIconClass;
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, kIconClass, L"[z]f", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    if (!hwnd) { hitchLog("icona del launcher: non parte (finestra)", GetLastError(), 0); logFlush(); return 1; } // il processo finisce: il thread del registro non farebbe in tempo
    iconAddRetry(hwnd);
#ifdef ZF_DEV
    hitchLog("icona del launcher: pronta", 0, processAgeMs()); // dalla creazione del processo; solo in prova, a ogni avvio
#endif
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    logFlush(); // l'ultima riga ("non si aggiunge", se ha rinunciato) prima che il processo finisca
    return 0;
}
