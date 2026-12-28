// [z]f — il launcher: il menu dei preferiti dell'icona nell'area di notifica, nel menu a comparsa del
// motore (core/popup.cpp, DESIGN §7, "Launcher"). La finestra, il pannello C_MENU, la tastiera, la
// chiusura e il posto sullo schermo sono del motore: qui ci sono le voci (i preferiti, le fisse) e la
// scelta. Il menu gira su un thread senza lo stato di una finestra di [z]f (popupMenuRun): legge da sé
// preferiti.txt (e impostazioni.txt nel processo di solo menu), e la scelta si esegue a finestra chiusa,
// sullo stesso thread. Si apre in due modi: in un [z]f acceso con un messaggio registrato (g_msgMenu,
// che l'icona manda alla finestra del processo principale: un thread nuovo, winOpenMenu), o in un
// processo nuovo che parte solo per il menu (--menu=x,y, senza altre finestre: wWinMain, sul thread
// principale). Cartelle, nuova finestra e opzioni vanno a una finestra di un [z]f acceso, o a un [z]f
// normale avviato qui (il processo del menu non diventa il principale: il principale ha l'avvio grafico
// ibrido). Questo file sta dopo main.cpp: usa le sue finestre. In fondo, i richiami dell'icona nell'area
// di notifica (--icona, trayRun del motore, core/tray.cpp), che apre il menu in uno di questi due modi.

// Cosa si è scelto, da eseguire a finestra chiusa (launcherAct)
enum { LCH_NONE, LCH_FOLDER, LCH_FILE, LCH_NEW, LCH_OPTIONS, LCH_QUIT };
struct LaunchChoice { int kind = LCH_NONE; std::wstring path; };

// Gli id delle voci del menu a comparsa (PopupItem::id, che popupMenuRun dà alla scelta): le fisse, e un
// preferito è LID_FAV più il suo posto in LauncherMenu::favs
enum { LID_NEW = 1, LID_OPTIONS, LID_QUIT, LID_FAV = 100 };

// --- le voci -----------------------------------------------------------------------------------

// Il carattere e le animazioni del menu (il menu non ha lo stato di una finestra dove applicarli). In un
// [z]f acceso (have) sono quelli della finestra che l'ha chiesto, già in memoria: rileggere qui
// impostazioni.txt farebbe aspettare il disco al menu (con %APPDATA% in rete lenta). Nel processo di solo
// menu (have nullptr) li dice impostazioni.txt (settingsLookRead, core/settings.cpp), e con loro il tema:
// in un [z]f acceso i colori del processo sono già quelli delle sue finestre
static void launcherLook(PopupMenuReq& req, const SettingsLook* have) {
    SettingsLook look = { req.fontPx, req.face, req.animations, THEME_SYSTEM };
    if (have) look = *have;
    else settingsLookRead(look);
    req.fontPx = look.px;
    req.face = look.face;
    req.animations = look.animations;
    if (!have) themeColors(look.theme == THEME_LIGHT || (look.theme == THEME_SYSTEM && themeSystemLight()));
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
    req.items.push_back(launcherItem(L"Nuova finestra", LID_NEW, MI_NONE, L"", false));
    req.items.push_back(launcherItem(L"Opzioni\x2026", LID_OPTIONS, MI_NONE, L"", false));
    req.items.push_back(PopupItem()); // un separatore
    req.items.push_back(launcherItem(L"Chiudi", LID_QUIT, MI_NONE, L"", false));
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
        r->late->items.push_back(launcherItem(f.label, LID_FAV + (int)i, f.file ? MI_FILE : MI_FOLDER, f.path,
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
// portarsi in primo piano (l'ultimo input è stato qui). false se non c'è (o la coda non accetta il
// messaggio): chi chiama ripiega su un processo suo. Una finestra ferma lo accetta lo stesso, e lo
// esegue quando torna a rispondere: il messaggio non va perso, ma arriva in ritardo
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

// Il thread del menu, finita la scelta, resta finché il motore ha un avviso a comparsa da mostrare: nel
// processo di solo menu il ritorno di launcherMenuOnly lo farebbe uscire, e in un [z]f acceso questo thread
// conta in g_winCount, quindi le finestre chiuse intanto non portano via il processo. Non aspetta se il processo
// si riavvia dopo un aggiornamento: le finestre non tornerebbero finché l'avviso non se ne va
static void launcherNoticeWait() {
    while (!InterlockedCompareExchange(&g_restartAll, 0, 0)) {
        {
            NoticeLock lock;
            if (!g_noticeRunning) return;
        }
        Sleep(ui::POPNOTICE_POLL);
    }
}

// La scelta, dopo la chiusura della finestra e sullo stesso thread (che non ha più niente da disegnare:
// può aspettare una rete lenta o la finestra che risponde)
static void launcherAct(LaunchChoice c, const PopupMenuReq& look) {
    if (c.kind == LCH_NONE) return;
    if (c.kind == LCH_QUIT) { // toglie l'icona (fino al prossimo accesso); senza il processo dell'icona non c'è niente da togliere
        // L'avviso a comparsa del motore, senza aprire né portare davanti una finestra, con l'aspetto del menu appena
        // chiuso. Vive quanto il processo: chi l'ha chiesto aspetta launcherNoticeWait
        if (!iconStop()) popupError(L"Icona non tolta: c'è ancora (accesa con più diritti?)", look.fontPx, look.face, look.animations);
        return;
    }
    if (c.kind == LCH_NEW) { if (!launcherPost(LA_NEW)) launcherSpawn(std::wstring()); return; }
    if (c.kind == LCH_OPTIONS) { if (!launcherPost(LA_OPTIONS)) launcherSpawn(L"--opzioni"); return; }
    if (c.kind == LCH_FILE) { // come la barra laterale (favFileOpen): un'occhiata al file, poi la shell
        FavFileResult r = favFileOpen(c.path, nullptr);
        // Se la shell non lo apre lo dice Windows da sé (e "annullato", un UAC rifiutato, non è un errore):
        // come favOpenRun, solo nel registro
        if (r.shellErr) hitchLog("menu del launcher: la shell non apre il file", r.shellErr, 0);
        if (r.err) {
            wchar_t buf[512];
            _snwprintf(buf, 511, L"%s: %s (codice %lu)", errText(r.err, true), c.path.c_str(), (unsigned long)r.err);
            buf[511] = 0;
            launcherNotice(buf);
            return;
        }
        if (!r.dir) return;
        c.kind = LCH_FOLDER; // intanto è diventato una cartella: si apre come tale
    }
    HWND w = findMainInstance(); // LCH_FOLDER
    if (w && copyDataSend(w, c.path, std::wstring()) == 1) return;
    launcherSpawn(quoteArg(c.path));
}

// --- il menu ------------------------------------------------------------------------------------

// Il menu dalla richiesta alla scelta, su un thread senza lo stato di una finestra (popupMenuRun: il
// motore ne fa la finestra e lo tiene fino alla chiusura); poi la scelta, sullo stesso thread, che non ha
// più niente da disegnare e può aspettare la shell o la finestra che risponde. t0: nowMs() della
// richiesta, 0 se è la partenza del processo (il primo frame si conta da lì). have: carattere e animazioni
// della finestra che l'ha chiesto (launcherLook); nullptr se il processo è partito solo per il menu
// (--menu=), che non ha finestre che abbiano già messo il tema. Un secondo menu mentre uno è aperto
// non si apre (popupMenuRun torna 1, senza scrivere niente): l'icona premuta due volte non ne fa due. 0 se il menu è vissuto, 1 se non è partito (finestra e Direct3D lo dicono nel
// registro; un altro menu già aperto no). I preferiti si leggono su un altro thread mentre la finestra si
// prepara (il motore li aspetta al massimo ui::POPUP_LATE_WAIT: con un disco lento il menu si apre con le
// sole voci fisse); se il thread non parte si leggono qui
static int launcherMenuRun(int x, int y, double t0, const SettingsLook* have, bool byKey) {
    PopupMenuReq req;
    req.x = x;
    req.y = y;
    req.t0 = t0;
    req.byKey = byKey; // Invio, Spazio o il tasto Menu sull'icona: la prima voce evidenziata (DESIGN comune §7)
    req.late = std::make_shared<PopupLate>();
    std::shared_ptr<std::vector<SideItem>> favs = std::make_shared<std::vector<SideItem>>();
    std::unique_ptr<LauncherFavs> job(new LauncherFavs{ req.late, favs });
    if (!workStart<launcherFavsRead>(job)) launcherFavsRead(std::move(job));
    launcherLook(req, have);
    launcherFixed(req);
    menuOutside(true); // le finestre di questo processo tolgono il cursore del filtro
    int failed = 0;
#ifdef ZF_DEV
    // Per la prova (prove\icona-prova.py resta): «Chiudi» senza aprire il menu, che senza un clic vero non riceve il
    // primo piano e si chiude da sé
    if (GetEnvironmentVariableW(L"ZF_PROVA_MENU_CHIUDI", nullptr, 0)) req.chosen = LID_QUIT;
    else
#endif
    failed = popupMenuRun(req);
    menuOutside(false);
    if (failed) return 1;
    launcherAct(launcherChoice(req.chosen, *favs), req);
    return 0;
}

// Il menu a (x, y) dello schermo nel processo solo menu, sul thread principale (wWinMain): 0 se è
// vissuto, 1 se non è partito
static int launcherMenuOnly(int x, int y, bool byKey) {
    const int rc = launcherMenuRun(x, y, 0, nullptr, byKey);
    launcherNoticeWait();
    return rc;
}

// Dove aprire il menu in questo processo, da quando si conta il primo frame, l'aspetto della finestra
// che l'ha chiesto (F e UI sono del suo thread: il thread del menu non li ha) e se il gesto è della tastiera
struct LauncherAt { int x, y; double t0; SettingsLook look; bool byKey; };
// Un thread di menu per volta: finché il menu o la sua scelta sono in corso (la lettura, il menu, la scelta che
// aspetta la shell; non l'attesa di un avviso a comparsa) un altro clic sull'icona non ne fa partire un secondo,
// che leggerebbe i file per niente
static volatile LONG g_menuBusy = 0;
static void launcherAtRun(std::unique_ptr<LauncherAt> r) {
    launcherMenuRun(r->x, r->y, r->t0, &r->look, r->byKey);
    InterlockedExchange(&g_menuBusy, 0); // prima dell'attesa: con l'avviso a schermo un altro clic apre il menu
    launcherNoticeWait();
    winEnded();
}

// Il menu in questo processo, chiesto da una finestra che ha ricevuto g_msgMenu: un thread nuovo, che
// conta in g_winCount (il processo non finisce finché il menu non ha eseguito la scelta) ma non tra le
// finestre di schede.txt
static void winOpenMenu(int x, int y, bool byKey) {
    if (InterlockedCompareExchange(&g_menuBusy, 1, 0)) return; // ce n'è già uno
    renameCommitAll(); // un menu è «fare altro»
    std::unique_ptr<LauncherAt> r(new LauncherAt{ x, y, nowMs(), { F.px, F.face, UI.animations, UI.theme }, byKey });
    InterlockedIncrement(&g_winCount);
    if (workStart<launcherAtRun>(r)) return;
    InterlockedExchange(&g_menuBusy, 0);
    hitchLog("menu del launcher: non parte (thread)", GetLastError(), 0);
    winEnded();
}

// --- l'icona -----------------------------------------------------------------------------------

// Il processo che tiene l'icona nell'area di notifica (--icona, DESIGN §7, "Launcher") è trayRun del
// motore (core/tray.cpp, da wWinMain). Qui restano i tre richiami (l'icona, il tooltip, il clic) e
// l'opzione che lo accende e lo spegne. Sta acceso tutto il giorno senza lo stato di una finestra
// (A, G…): chi lo usa è il menu, che è in un altro processo
static HANDLE g_iconMenuProc = nullptr; // il processo di solo menu partito da qui, finché è vivo (thread dell'icona)

// Dall'opzione "Icona di [z]f all'avvio di Windows" (integration.cpp, su un thread): accesa avvia l'icona
// subito, spenta la toglie. Entrambe aspettano che sia fatto (la finestra dell'icona comparsa; sparita, e il
// mutex libero, al massimo ui::TRAY_WAIT_MS: non l'uscita del processo): l'opzione si libera solo dopo, così
// un secondo clic non trova l'icona a metà (una finestra non ancora creata che "Chiudi" non vede, il mutex
// ancora tenuto da quella che se ne va)
static bool iconStart() {
    if (trayFind()) return true; // già accesa
    if (!launcherSpawn(L"--icona")) return false;
    // A tempo, non a giri (come forwardToRunning, main.cpp): Sleep(10) a passi di 15,6 ms aspetterebbe 4,7 s
    ULONGLONG until = GetTickCount64() + ui::TRAY_WAIT_MS;
    do {
        if (trayFind()) return true;
        Sleep(ui::FWD_POLL); // lo stesso passo di forwardToRunning
    } while (GetTickCount64() < until);
    return trayFind(); // un'ultima occhiata alla scadenza; se non c'è intanto può ancora comparire, chi chiama lo dice
}

// Aspetta che la finestra dell'icona sparisca e il suo mutex si liberi, non l'uscita del processo. false se la
// finestra c'è ancora: trayQuit torna false quando rifiuta il messaggio (UIPI: un'icona accesa da un processo
// elevato di una versione senza il filtro) e true anche se allo scadere dell'attesa c'è ancora; chi chiama lo dice
static bool iconStop() {
#ifdef ZF_DEV
    // Per la prova (prove\icona-prova.py, «Chiudi» che non toglie l'icona): con la variabile nell'ambiente non si
    // manda il messaggio, come se la finestra lo rifiutasse. Il caso vero, con un processo elevato, si prova
    // a mano (prove\solo-zyruel.md)
    if (GetEnvironmentVariableW(L"ZF_PROVA_ICONA_RESTA", nullptr, 0)) return !trayFind();
#endif
    trayQuit();
    return !trayFind();
}

// L'icona piccola dell'exe (app\z-f\z-f.rc) alla misura che dice il motore; nuova a ogni chiamata, il
// motore la distrugge. Il modulo dell'exe, non g_inst: wWinMain non l'ha ancora messo (trayRun è prima)
static HICON appTrayIcon(int size) {
    return (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(ZF_ICON), IMAGE_ICON, size, size, 0);
}

static const wchar_t* appTrayTip() { return ZF_NAME; }

// Il clic sull'icona, in (x, y) dello schermo: il menu. Un [z]f acceso lo apre lui, in una finestra in
// più (g_msgMenu, come --menu=x,y); spento, parte un processo di solo menu. Finché quel processo è vivo
// un altro clic (il doppio clic, Invio ripetuto) non ne fa partire un secondo. byKey (il gesto è della
// tastiera: su Windows 11 Invio e Spazio sull'icona mandano NIN_SELECT come il clic, e il motore li
// riconosce dal cursore lontano; il tasto Menu arriva come WM_CONTEXTMENU e il motore lo distingue dal
// destro allo stesso modo: dedotto, non provato con la tastiera vera, core/tray.cpp) arriva al menu come wParam 1 del messaggio o come ",1" in fondo a --menu=
static void iconMenu(int x, int y, bool byKey) {
    // L'ultimo input è stato qui: la finestra del menu può prendere il fuoco. Se la finestra intanto
    // si chiude il clic non va perso: parte il processo di solo menu. Con una finestra ferma il menu
    // compare quando torna a rispondere (PostMessageW riesce lo stesso)
    if (launcherPostMsg(g_msgMenu, byKey ? 1 : 0, MAKELPARAM((WORD)x, (WORD)y))) return;
    if (g_iconMenuProc) {
        if (WaitForSingleObject(g_iconMenuProc, 0) == WAIT_TIMEOUT) return;
        CloseHandle(g_iconMenuProc);
        g_iconMenuProc = nullptr;
    }
    wchar_t arg[48];
    _snwprintf(arg, 47, byKey ? L"--menu=%d,%d,1" : L"--menu=%d,%d", x, y);
    arg[47] = 0;
    launcherSpawn(arg, &g_iconMenuProc);
}

// Il clic (sinistro, destro o tastiera) arriva dal motore sul thread dell'icona, che non aspetta il menu:
// con [z]f acceso parte in un thread di quel processo (un messaggio), spento in un processo nuovo, che
// CreateProcessW crea da qui, sul thread dell'icona (pochi millisecondi). Sinistro e destro aprono lo
// stesso menu; Invio, Spazio o il tasto Menu sull'icona (g_trayByKey del motore, vero solo durante questa
// chiamata, con `right` falso) con la prima voce evidenziata
static void appTrayClick(int x, int y, bool right) { iconMenu(x, y, !right && g_trayByKey); }
