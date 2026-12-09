// [z]f — impostazioni e salvataggio dei file di [z]f in %APPDATA%\z-f.
//
// impostazioni.txt: righe "chiave=valore" (UTF-8), modificabili a mano.
//   dimensione=13          dimensione del testo in pixel a scala 100% (Ctrl +/−, Ctrl+0)
//   carattere=Segoe UI     famiglia del testo (se non è installata si torna a Segoe UI)
//   barra_laterale=1       Ctrl+B
//   barra_laterale_larghezza=210  in pixel a scala 100% (trascinando il bordo; doppio clic: predefinita)
//   barra_tempi=0          1: sopra la barra di stato, i tempi misurati (lettura, ordinamento, frame…)
//   tema=sistema           sistema (chiaro o scuro come le app di Windows), scuro, chiaro
//   animazioni=1           0: niente animazioni (tutto cambia di colpo)
//   preferiti_aperti=1     0: la sezione Preferiti della barra laterale è chiusa (clic sul titolo)
//   unita_aperte=1         0: il ramo delle unità sotto Questo PC è chiuso (clic sulla freccia)
//   colonne=destinazione,tipo,data,dimensione  colonne mostrate dopo Nome (tasto destro sull'intestazione):
//                          anche creazione e attributi; vuota, solo Nome
//   colonna_data=150       larghezza delle colonne in pixel a scala 100% (trascinando il bordo
//   colonna_dimensione=100 nell'intestazione; doppio clic: adatta al contenuto). Anche colonna_tipo,
//   colonna_destinazione=300  colonna_creazione, colonna_attributi (columns.cpp, kCols)
//   estensioni=1           0: i nomi dei file nella lista senza l'estensione
//   anteprima=0            pannello di anteprima (Alt+P)
//   anteprima_larghezza=360  in pixel a scala 100% (trascinando il bordo; doppio clic: predefinita)
//   anteprima_posizione=destra  dove sta l'anteprima: destra o basso (˅ accanto a ◨, opzioni)
//   anteprima_altezza=280  in basso, in pixel a scala 100% (trascinando il bordo; doppio clic: predefinita)
//   anteprima_vista=dettagli  vista delle cartelle nell'anteprima: dettagli, elenco, icone 40 (come viste.txt)
//   anteprima_formattata=1  0: JSON, XML e Markdown nell'anteprima come testo semplice, senza colori né nodi
//   carattere_anteprima=Cascadia Mono  testo nell'anteprima (se non è installato: Cascadia Mono, Consolas)
//   annulla_dopo_riavvio=0 1: la cronologia di Ctrl+Z si salva in annulla.txt e si ritrova al riavvio
//   menu_completo=0        1: il tasto destro apre il menu completo della shell (Shift quello di [z]f)
//   dimensione_cartelle=1  0: la colonna Dimensione non conta le cartelle (il tooltip sì)
//   dialoghi=1             0: i dialoghi Apri e Salva degli altri programmi non saltano alla cartella di [z]f
//   griglia_dimensione=1   (fino alla 1.0.0-beta.5) misura della griglia: si legge solo per le righe
//                          "griglia" di viste.txt, che diventano Icone piccole, medie o grandi
//   riapri_schede=0        1: all'avvio si riaprono tutte le finestre con le schede che avevano alla chiusura (schede.txt)
//   finestre_separate=0    1: una cartella aperta da fuori (doppio clic, altri programmi) apre una finestra nuova, non una scheda
//   profili_apertura=schede  un profilo scelto prende il posto delle finestre aperte; finestra: le sue finestre si aprono nuove
//   aggiornamenti=1        0: niente controllo automatico degli aggiornamenti (il clic sulla versione nelle opzioni controlla lo stesso)
//   aggiornamenti_beta=1   anche le beta; senza la riga: sì se la versione in uso è una beta
//   aggiornamenti_ultimo=0 ultimo controllo degli aggiornamenti (secondi dal 1970): uno al giorno
// Si leggono all'avvio sul thread veloce della barra laterale (il thread UI non tocca il disco)
// e si salvano su un thread a parte, scrivendo un file temporaneo e rinominandolo.

// %APPDATA%\z-f, o %APPDATA%\z-f-dev per la build di prova (ZF_ID)
static std::wstring zfDataPath(const wchar_t* name) {
    wchar_t buf[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    if (!n || n >= MAX_PATH) return L"";
    return std::wstring(buf) + L"\\" ZF_ID L"\\" + name;
}

static std::string toUtf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    if (n) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

static std::wstring fromUtf8(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

// Transizione dal vecchio nome: %APPDATA%\zx (fino alla 0.15) diventa %APPDATA%\z-f.
// Si chiama dal thread d'avvio, prima di leggere preferiti e impostazioni.
static void migrateLegacyData() {
#ifndef ZF_DEV // la cartella vecchia è di chi usa [z]f, non della build di prova
    std::wstring nw = zfDataPath(L"");
    if (nw.size() < 4) return;
    nw.pop_back();                                      // ...\z-f
    std::wstring old = nw.substr(0, nw.size() - 3) + L"zx"; // ...\zx
    if (GetFileAttributesW(nw.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW(old.c_str()) != INVALID_FILE_ATTRIBUTES)
        MoveFileW(old.c_str(), nw.c_str());
#endif
}

// Righe di un file UTF-8 piccolo di %APPDATA%\z-f (senza fine riga e spazi finali). false se non esiste.
// FILE_SHARE_DELETE: un'altra finestra (un altro processo) che intanto salva lo stesso file lo
// sostituisce con MoveFileEx; se la rinomina fallisce lo stesso, saveThread la riprova
// (profili.txt si rilegge a ogni apertura della tendina)
// whole, se dato: falso se il file c'è ma non si è letto tutto (lettura fermata, oltre 1 MB). Chi
// riscrive il file da quello che legge (profili.txt) non deve prendere un pezzo per il tutto
static bool readDataLines(const wchar_t* name, std::vector<std::wstring>& out, bool* whole = nullptr) {
    std::wstring fp = zfDataPath(name);
    if (fp.empty()) return false;
    HANDLE h = CreateFileW(fp.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    std::string data;
    LARGE_INTEGER sz;
    bool all = GetFileSizeEx(h, &sz) && sz.QuadPart < (1 << 20);
    if (all && sz.QuadPart > 0) {
        data.resize((size_t)sz.QuadPart);
        DWORD got = 0;
        if (!ReadFile(h, &data[0], (DWORD)data.size(), &got, nullptr)) got = 0;
        all = got == data.size();
        data.resize(got);
    }
    if (whole) *whole = all;
    CloseHandle(h);
    size_t i = (data.size() >= 3 && (unsigned char)data[0] == 0xEF) ? 3 : 0; // BOM
    while (i < data.size()) {
        size_t e = data.find('\n', i);
        if (e == std::string::npos) e = data.size();
        size_t len = e - i;
        while (len && (data[i + len - 1] == '\r' || data[i + len - 1] == ' ')) len--;
        if (len) {
            int n = MultiByteToWideChar(CP_UTF8, 0, data.data() + i, (int)len, nullptr, 0);
            std::wstring w(n, 0);
            MultiByteToWideChar(CP_UTF8, 0, data.data() + i, (int)len, &w[0], n);
            out.push_back(std::move(w));
        }
        i = e + 1;
    }
    return true;
}

// --- salvataggio asincrono: per ogni file vale l'ultima versione richiesta ----------------------
// Due lock: g_saveLock protegge solo la coda (il thread UI lo tiene per uno scambio di puntatori),
// g_writeLock tiene in ordine le scritture (mai due insieme). Con un lock solo, tenuto durante
// CreateFile/WriteFile/MoveFile, un disco lento o l'antivirus bloccavano il thread UI al salvataggio successivo.
static CRITICAL_SECTION g_saveLock, g_writeLock;
// merge: il testo lo prepara il thread di scrittura, con g_writeLock, appena prima di scrivere (al
// posto di data): per un file che scrivono anche le altre finestre, che sono altri processi, da
// rileggere per non cancellare le loro modifiche (profili.txt). make mette write a false se non c'è
// niente da scrivere (e allora done non si chiama); altrimenti done dice se il file è stato scritto,
// così chi ha preparato il testo tiene le sue modifiche per la prossima volta se non lo è
struct MergeWrite { std::string (*make)(bool& write); void (*done)(bool ok); };
struct PendingWrite { std::wstring name; std::string data; const MergeWrite* merge = nullptr; };
static std::vector<PendingWrite> g_pendingWrites;

// Temporanei di un file lasciati da un processo finito a metà scrittura (<file>.<pid>.tmp): li toglie
// la prima scrittura di quel file in questo processo, sul thread di scrittura (all'avvio sarebbe una
// lettura in più della cartella; saveFlush, sul thread UI, la salta). Quello di un processo vivo, un'altra finestra che sta scrivendo,
// resta; anche quello di un PID riusato da un altro programma, che resta piccolo e innocuo
static void saveTmpSweep(const std::wstring& fp) {
    static std::vector<std::wstring> swept; // con g_writeLock
    for (const std::wstring& s : swept) if (s == fp) return;
    swept.push_back(fp);
    size_t slash = fp.find_last_of(L'\\');
    std::wstring dir = fp.substr(0, slash + 1), name = fp.substr(slash + 1) + L".";
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileExW((fp + L".*.tmp").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (_wcsnicmp(fd.cFileName, name.c_str(), name.size())) continue; // un nome breve 8.3 che corrisponde per caso
        wchar_t* end = nullptr;
        DWORD pid = wcstoul(fd.cFileName + name.size(), &end, 10);
        if (!pid || _wcsicmp(end, L".tmp") || pid == GetCurrentProcessId()) continue;
        if (HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) { CloseHandle(p); continue; }
        if (GetLastError() == ERROR_INVALID_PARAMETER) DeleteFileW((dir + fd.cFileName).c_str()); // nessun processo con quel PID
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}

// flush (non nullo): saveFlush, sul thread UI all'uscita: lì niente pulizia dei temporanei, una
// lettura della cartella in più (ARCHITETTURA, "Regole comuni del codice"); la fa la prossima scrittura, in un altro processo
static DWORD WINAPI saveThread(void* flush) {
    EnterCriticalSection(&g_writeLock);
    std::vector<PendingWrite> todo;
    EnterCriticalSection(&g_saveLock);
    todo.swap(g_pendingWrites);
    LeaveCriticalSection(&g_saveLock);
    for (const PendingWrite& w : todo) {
        std::wstring fp = zfDataPath(w.name.c_str());
        if (fp.empty()) continue;
        bool write = true;
        std::string merged = w.merge ? w.merge->make(write) : std::string();
        if (!write) continue;
        const std::string& data = w.merge ? merged : w.data;
        CreateDirectoryW(fp.substr(0, fp.find_last_of(L'\\')).c_str(), nullptr);
        // Il temporaneo è di questo processo: due finestre che salvano insieme lo stesso file
        // (profili.txt) non si contendono lo stesso .tmp
        std::wstring tmp = fp + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        DWORD n = 0;
        bool ok = h != INVALID_HANDLE_VALUE && WriteFile(h, data.data(), (DWORD)data.size(), &n, nullptr) && n == data.size();
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        // Mai un file a metà. Se un'altra finestra lo sta leggendo proprio adesso la rinomina può
        // fallire: si riprova (è un thread, l'attesa non tocca l'interfaccia)
        for (int t = 0; ok && !MoveFileExW(tmp.c_str(), fp.c_str(), MOVEFILE_REPLACE_EXISTING); t++) {
            DWORD e = GetLastError();
            if (t + 1 >= ui::SAVE_TRIES || (e != ERROR_ACCESS_DENIED && e != ERROR_SHARING_VIOLATION)) ok = false;
            else Sleep(ui::SAVE_RETRY);
        }
        if (!ok) DeleteFileW(tmp.c_str());
        if (w.merge) w.merge->done(ok);
        if (!flush) saveTmpSweep(fp);
    }
    LeaveCriticalSection(&g_writeLock);
    return 0;
}

// All'uscita, dopo il ciclo dei messaggi (la finestra non c'è più, nessuno aspetta): il ritorno da
// wWinMain chiuderebbe il processo con i thread di salvataggio appena partiti, e l'ultima modifica
// (un'operazione sui file finita mentre la finestra si chiudeva) andrebbe persa.
static void saveFlush() {
    saveThread((void*)1); // g_writeLock aspetta la scrittura in corso; poi scrive quello che resta
}

static void saveDataAsync(const wchar_t* name, std::string data, const MergeWrite* merge = nullptr) {
    EnterCriticalSection(&g_saveLock);
    bool found = false;
    for (PendingWrite& w : g_pendingWrites)
        if (w.name == name) { w.data.swap(data); w.merge = merge; found = true; break; }
    if (!found) g_pendingWrites.push_back(PendingWrite{ name, std::move(data), merge });
    LeaveCriticalSection(&g_saveLock);
    HANDLE h = CreateThread(nullptr, 0, saveThread, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// --- tema -----------------------------------------------------------------------------------
// I colori dei due temi sono in theme.h (ZF_COLORS); qui si sceglie quale vale. "Come Windows"
// segue l'impostazione delle app (Personalizzazione → Colori → "Scegli la modalità app
// predefinita"), che Windows tiene nel registro e annuncia con WM_SETTINGCHANGE "ImmersiveColorSet".
static const wchar_t* const kThemeKeys[THEME_COUNT] = { L"sistema", L"scuro", L"chiaro" };    // impostazioni.txt
static const wchar_t* const kThemeNames[THEME_COUNT] = { L"Come Windows", L"Scuro", L"Chiaro" }; // opzioni

// Le app di Windows in chiaro? Il registro di HKCU è in memoria: è una lettura di qualche
// microsecondo, non un accesso al disco, e si fa sul thread UI all'avvio e al cambio di tema.
// Senza il valore (Windows 10 prima della 1809) resta lo scuro, il tema di sempre di [z]f.
static bool themeSystemLight() {
    DWORD v = 0, size = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &size) != ERROR_SUCCESS) return false;
    return v != 0;
}

static bool themeWanted() {
    return A.theme == THEME_LIGHT || (A.theme == THEME_SYSTEM && themeSystemLight());
}

// Cornice di Windows (bordo, ombra, colori della finestra mentre non è attiva) come il tema
static void themeWindow(HWND hwnd) {
    static HMODULE dwm = LoadLibraryW(L"dwmapi.dll"); // resta caricata: serve anche a DwmFlush
    if (!dwm) return;
    typedef HRESULT(WINAPI * PFN)(HWND, DWORD, LPCVOID, DWORD);
    static PFN set = (PFN)GetProcAddress(dwm, "DwmSetWindowAttribute");
    BOOL dark = !g_themeLight;
    if (set) set(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
}

// Fondo che GDI disegna prima che D3D sia pronto (e in un ridimensionamento prima del frame).
// Uno per tema, creato al primo uso e mai cancellato: un'altra finestra del processo può avere
// appena letto dalla classe quello di prima per disegnare il suo fondo
static HBRUSH g_bgBrush[2];
static HBRUSH themeBrush() {
    HBRUSH& b = g_bgBrush[g_themeLight ? 1 : 0];
    if (!b) b = CreateSolidBrush((COLORREF)(C_BG & 0xFFFFFF));
    return b;
}

// Prima della prima finestra (wWinMain, senza lo stato di una finestra): "Come Windows", il tema
// predefinito; un tema scelto a mano arriva con impostazioni.txt. Il tempo va in F12 (winRun)
static double g_themeStartMs = -1;
static void themeStart() {
    double t0 = nowMs();
    themeColors(themeSystemLight());
    g_themeStartMs = nowMs() - t0;
}

// Mette in uso il tema voluto, se non lo è già: colori, cornice, fondo delle due classi di finestra.
// Il tempo va in F12, anche quando il tema resta (con "Come Windows" è la lettura del registro).
// Colori e fondo delle classi sono del processo, la cornice di Windows è della finestra: con più
// finestre la prima che cambia tema cambia i colori, le altre (A.themeLight) solo la loro cornice.
// "Come Windows" avvisa tutte le finestre insieme: il lock fa cambiare i colori a una sola. Chi
// disegna intanto in un'altra finestra può avere un frame con i colori mescolati, poi ridisegna
// con il suo themeApply
static SRWLOCK g_themeLock = SRWLOCK_INIT;
static void themeApply() {
    double t0 = nowMs();
    bool light = themeWanted();
    AcquireSRWLockExclusive(&g_themeLock);
    bool change = light != (g_themeLight != 0);
    if (change) themeColors(light);
    if (change && A.hwnd) {
        LONG_PTR b = (LONG_PTR)themeBrush();
        SetClassLongPtrW(A.hwnd, GCLP_HBRBACKGROUND, b);
        if (A.viewWnd) SetClassLongPtrW(A.viewWnd, GCLP_HBRBACKGROUND, b);
    }
    ReleaseSRWLockExclusive(&g_themeLock);
    if (A.hwnd && A.themeLight != (int)light) { // A.themeLight lo mette winRun con la prima cornice
        themeWindow(A.hwnd);
        A.themeLight = light;
        A.dirty = true;
    }
    A.themeMs = nowMs() - t0;
    A.themeChanged = change;
}

// --- impostazioni -------------------------------------------------------------------------
// impostazioni.txt arriva dal thread veloce della barra laterale, e l'attesa all'avvio (main.cpp)
// dura al massimo 100 ms: con il disco lento (antivirus, avvio a freddo) l'utente può cambiare
// un'impostazione prima (Ctrl +/−, ▯, un bordo). Salvare allora riscriverebbe il file con i
// valori predefiniti. Così si ricordano solo le chiavi cambiate rispetto all'avvio; arrivato il file,
// i loro valori si rimettono sopra quelli letti e si salva (settingsLoaded).
// Lo stesso vale per gli altri file letti all'avvio: preferiti (favAdopt), viste (viewsLoaded),
// recenti (recentLoaded), annulla (undoLoaded) non si salvano prima della lettura, e dopo si uniscono.
// I due elenchi sono della finestra (A.setStart, A.setEarly): ogni finestra legge il file al suo avvio.
// Un'impostazione arrivata da un'altra finestra prima del file (settingsFromOther) conta come cambiata
// qui: il file letto dopo può essere più vecchio.

// L'anteprima di un riquadro (aperta, posizione, misure): quattro chiavi di impostazioni.txt, che
// con i riquadri tornano anche nel blocco di ognuno in schede.txt e nei profili (tabsSerialize). Un
// posto solo per il testo e per la lettura, così il file delle impostazioni e le schede salvate
// restano d'accordo. Con loro viaggiano le cinque chiavi della finestra (winPrevText: barra laterale,
// Preferiti e Unità, vista dell'anteprima), scritte nel blocco del riquadro attivo: panePrevLine le
// riconosce tutte, così profili, schede.txt e riavvio le portano senza altri elenchi
static bool panePrevLine(const std::wstring& l) {
    size_t eq = l.find(L'=');
    if (eq == std::wstring::npos) return false;
    static const wchar_t* const keys[] = { L"anteprima", L"anteprima_posizione", L"anteprima_larghezza", L"anteprima_altezza",
        L"barra_laterale", L"barra_laterale_larghezza", L"preferiti_aperti", L"unita_aperte", L"anteprima_vista" };
    for (const wchar_t* k : keys) if (!l.compare(0, eq, k)) return true;
    return false;
}
static std::string panePrevText(const PaneState& s) {
    return std::string("anteprima=") + (s.prevOpen ? "1" : "0") + "\r\n"
         + "anteprima_larghezza=" + std::to_string(lroundf(s.prevWidth)) + "\r\n"
         + "anteprima_posizione=" + (s.prevBottom ? "basso" : "destra") + "\r\n"
         + "anteprima_altezza=" + std::to_string(lroundf(s.prevHeight)) + "\r\n";
}
// Le cinque chiavi della finestra (non del riquadro) di impostazioni.txt, nel testo di un profilo o di
// schede.txt
static std::string winPrevText() {
    return std::string("barra_laterale=") + (A.sideVisible ? "1" : "0") + "\r\n"
         + "barra_laterale_larghezza=" + std::to_string(lroundf(A.sideWidth)) + "\r\n"
         + "preferiti_aperti=" + (A.favOpen ? "1" : "0") + "\r\n"
         + "unita_aperte=" + (A.drvOpen ? "1" : "0") + "\r\n"
         + "anteprima_vista=" + viewText(A.prevZoom) + "\r\n";
}
// Una chiave letta (k, v): true se era una delle cinque della finestra, applicata a A
static bool winPrevKey(const std::wstring& k, const std::wstring& v) {
    if (k == L"barra_laterale") A.sideVisible = v != L"0";
    else if (k == L"barra_laterale_larghezza") {
        int n = _wtoi(v.c_str()); // il massimo lo decide la finestra (layout)
        if (n >= (int)ui::SIDE_MIN && n <= 8000) A.sideWidth = (float)n;
    }
    else if (k == L"preferiti_aperti") A.favOpen = v != L"0";
    else if (k == L"unita_aperte") A.drvOpen = v != L"0";
    else if (k == L"anteprima_vista") {
        int z = viewParse(v);
        if (z >= 0) A.prevZoom = z;
    }
    else return false;
    return true;
}
// Una chiave letta (k, v): true se era una delle quattro, applicata a s
static bool panePrevKey(PaneState& s, const std::wstring& k, const std::wstring& v) {
    if (k == L"anteprima") s.prevOpen = v != L"0";
    else if (k == L"anteprima_posizione") s.prevBottom = v == L"basso";
    else if (k == L"anteprima_larghezza") {
        int n = _wtoi(v.c_str()); // il massimo lo decide la finestra (layout)
        if (n >= (int)ui::PREVIEW_MIN && n <= 8000) s.prevWidth = (float)n;
    }
    else if (k == L"anteprima_altezza") {
        int n = _wtoi(v.c_str());
        if (n >= (int)ui::PREVIEW_HMIN && n <= 8000) s.prevHeight = (float)n;
    }
    else return false;
    return true;
}
// Le righe dell'anteprima di lines applicate a s, le altre saltate (un riquadro nuovo, senza i
// ritocchi di previewToggle e previewPlace)
static void panePrevApply(PaneState& s, const std::vector<std::wstring>& lines) {
    for (const std::wstring& l : lines) {
        size_t eq = l.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = l.substr(0, eq), v = l.substr(eq + 1);
        // quelle della finestra solo per il riquadro che è nei campi di App: gli altri non le hanno
        if (!panePrevKey(s, k, v) && &s == static_cast<PaneState*>(&A)) winPrevKey(k, v);
    }
}

// Le righe di impostazioni.txt. Con shared, a parte anche quelle di [z]f: con più finestre nel
// processo (DESIGN §10) barra laterale e anteprima (aperte, misure, posizione, sezioni della barra,
// vista delle cartelle nell'anteprima) sono di ogni finestra (win: lo dice la riga stessa, così una
// chiave nuova non si dimentica altrove) e vanno anche nel suo profilo e in schede.txt (winPrevText);
// le altre sono di [z]f e arrivano a tutte (settingsShare). impostazioni.txt le tiene tutte, come le ha salvate
// l'ultima finestra
static std::string settingsText(std::string* shared = nullptr) {
    std::string d;
    auto put = [&](const std::string& k, const std::string& v, bool win = false) {
        std::string l = k + "=" + v + "\r\n";
        d += l;
        if (shared && !win) *shared += l;
    };
    auto b = [](bool v) { return std::string(v ? "1" : "0"); };
    put("dimensione", std::to_string(F.px));
    put("carattere", toUtf8(F.face));
    put("barra_laterale", b(A.sideVisible), true);
    put("barra_laterale_larghezza", std::to_string(lroundf(A.sideWidth)), true);
    put("barra_tempi", b(A.timesBar));
    put("tema", toUtf8(kThemeKeys[A.theme]));
    put("animazioni", b(A.animations));
    put("preferiti_aperti", b(A.favOpen), true);
    put("unita_aperte", b(A.drvOpen), true);
    std::string cols;
    for (int c : kColOrder)
        if (A.colOn >> c & 1) cols += std::string(cols.empty() ? "" : ",") + kCols[c].key;
    put("colonne", cols);
    for (int c = 1; c < COL_COUNT; c++) put(std::string("colonna_") + kCols[c].key, std::to_string(lroundf(A.colW[c])));
    put("estensioni", b(A.showExt));
    d += panePrevText(A); // della finestra, non di [z]f: non va a `shared`
    put("anteprima_vista", viewText(A.prevZoom), true);
    put("anteprima_formattata", b(A.prevFormat));
    put("carattere_anteprima", toUtf8(FM.face));
    put("annulla_dopo_riavvio", b(A.undoPersist));
    put("menu_completo", b(A.shellMenu));
    put("dimensione_cartelle", b(A.dirSizes));
    put("dialoghi", b(A.dialogJump));
    put("riapri_schede", b(A.reopenTabs));
    put("finestre_separate", b(A.separateWindows));
    put("profili_apertura", A.profileNewWindow ? "finestra" : "schede");
    put("aggiornamenti", b(A.updAuto));
    if (A.updBeta >= 0) put("aggiornamenti_beta", b(A.updBeta != 0));
    put("aggiornamenti_ultimo", std::to_string(A.updLast));
    return d;
}

// Prima di avviare il thread veloce: i valori predefiniti, per riconoscere poi quelli cambiati
static void settingsMarkStart() {
    A.setStart = "\r\n" + settingsText();
}

// Mette le righe di lines in into, al posto di quelle con la stessa chiave
static void settingsMerge(std::string& into, const std::string& lines) {
    for (size_t i = 0, e; (e = lines.find("\r\n", i)) != std::string::npos; i = e + 2) {
        size_t eq = lines.find('=', i);
        if (eq == std::string::npos || eq > e) continue;
        std::string key = "\r\n" + lines.substr(i, eq + 1 - i);
        size_t at = ("\r\n" + into).find(key); // in into la riga comincia proprio a at
        if (at != std::string::npos) into.erase(at, into.find("\r\n", at) + 2 - at);
        into.append(lines, i, e + 2 - i);
    }
}

// Un'impostazione di [z]f cambiata qui va alle altre finestre del processo (WM_APP_SETTINGS,
// settingsFromOther, winsShare): solo le righe cambiate, così due cambi che si incrociano in due
// finestre arrivano tutti e due a tutte. Un messaggio invece di un lock sulle impostazioni: il thread
// di ogni finestra legge le sue impostazioni a ogni frame, e lì un lock costerebbe sempre; il
// messaggio solo quando cambiano. Prima di impostazioni.txt (A.sideFastDone falso) no: le altre hanno
// già il file, e questa manderebbe i valori predefiniti; le chiavi cambiate intanto partono con
// settingsLoaded
static void settingsShare(const std::string& shared) {
    std::string old = "\r\n" + A.setShared, changed;
    for (size_t i = 0, e; (e = shared.find("\r\n", i)) != std::string::npos; i = e + 2)
        if (old.find("\r\n" + shared.substr(i, e + 2 - i)) == std::string::npos) changed.append(shared, i, e + 2 - i);
    A.setShared = shared;
    if (changed.empty()) return; // cambiata un'impostazione della finestra, o niente
    uint64_t seq = winsShare(changed);
    for (size_t i = 0, e; (e = changed.find("\r\n", i)) != std::string::npos; i = e + 2)
        A.setSeq[changed.substr(i, changed.find('=', i) - i)] = seq;
}

static void settingsSave() {
    sessionTouch(); // l'anteprima di ogni riquadro torna con le sue schede (tabsSerialize): schede.txt solo se è cambiato
    std::string shared, d = settingsText(&shared);
    if (A.sideFastDone) { settingsShare(shared); saveDataAsync(L"impostazioni.txt", std::move(d)); return; }
    for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) {
        std::string line = d.substr(i, e - i);
        if (A.setStart.find("\r\n" + line + "\r\n") != std::string::npos) continue; // come all'avvio
        std::string key = line.substr(0, line.find('='));
        if (std::find(A.setEarly.begin(), A.setEarly.end(), key) == A.setEarly.end()) A.setEarly.push_back(key);
    }
}

// Applica le righe lette all'avvio. true se il carattere è cambiato (va ricreato)
static bool settingsApply(const std::vector<std::wstring>& lines) {
    int px = F.px;
    std::wstring face = F.face;
    for (const std::wstring& l : lines) {
        size_t eq = l.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = l.substr(0, eq), v = l.substr(eq + 1);
        if (k == L"dimensione") { int n = _wtoi(v.c_str()); if (n >= ui::FONT_MIN && n <= ui::FONT_MAX) px = n; }
        else if (k == L"carattere" && !v.empty() && v.size() < LF_FACESIZE) face = v;
        else if (winPrevKey(k, v)) {}
        else if (k == L"barra_tempi") A.timesBar = v == L"1";
        else if (k == L"tema") {
            for (int t = 0; t < THEME_COUNT; t++) if (v == kThemeKeys[t]) A.theme = t;
        }
        else if (k == L"animazioni") A.animations = v != L"0";
        else if (k == L"colonne") {
            A.colOn = 0;
            for (size_t i = 0; i <= v.size();) {
                size_t e = v.find(L',', i);
                if (e == std::wstring::npos) e = v.size();
                size_t a = i, b = e; // scritta a mano, "tipo, data": senza gli spazi ai capi Data sparirebbe
                while (a < b && (v[a] == L' ' || v[a] == L'\t')) a++;
                while (b > a && (v[b - 1] == L' ' || v[b - 1] == L'\t')) b--;
                int c = colByKey(v.substr(a, b - a));
                if (c > 0) A.colOn |= 1u << c;
                i = e + 1;
            }
        }
        else if (k.compare(0, 8, L"colonna_") == 0 && colByKey(k.substr(8)) > 0) {
            int n = _wtoi(v.c_str()); // il massimo lo decide la finestra (layout), qui solo i valori assurdi
            if (n >= (int)ui::COL_MIN && n <= 4000) A.colW[colByKey(k.substr(8))] = (float)n;
        }
        else if (k == L"estensioni") A.showExt = v != L"0";
        else if (panePrevKey(A, k, v)) {}
        else if (k == L"anteprima_formattata") A.prevFormat = v != L"0";
        else if (k == L"annulla_dopo_riavvio") A.undoPersist = v == L"1";
        else if (k == L"menu_completo") A.shellMenu = v == L"1";
        else if (k == L"dimensione_cartelle") A.dirSizes = v != L"0";
        else if (k == L"dialoghi") A.dialogJump = v != L"0";
        else if (k == L"griglia_dimensione") { // fino alla 1.0.0-beta.5: non si riscrive, decide solo le righe "griglia" di viste.txt
            static const int kOld[] = { ZOOM_SMALL, ZOOM_MEDIUM, ZOOM_LARGE };
            int n = _wtoi(v.c_str());
            if (n >= 0 && n <= 2) A.gridLegacyZoom = kOld[n];
        }
        else if (k == L"riapri_schede") A.reopenTabs = v == L"1";
        else if (k == L"finestre_separate") A.separateWindows = v == L"1";
        else if (k == L"profili_apertura") A.profileNewWindow = v == L"finestra";
        else if (k == L"aggiornamenti") A.updAuto = v != L"0";
        else if (k == L"aggiornamenti_beta") A.updBeta = v == L"1" ? 1 : v == L"0" ? 0 : -1;
        else if (k == L"aggiornamenti_ultimo") A.updLast = _wtoi64(v.c_str());
        else if (k == L"carattere_anteprima" && !v.empty() && v.size() < LF_FACESIZE && v != FM.face) { FM.face = v; monoReset(); }
    }
    bool changed = px != F.px || face != F.face;
    F.px = px;
    F.face = face;
    return changed;
}

// impostazioni.txt letto (onSideLoaded, con A.sideFastDone già vero): i valori del file, con sopra
// quelli cambiati dall'utente prima del suo arrivo. true se il carattere è cambiato (va ricreato)
static bool settingsLoaded(const std::vector<std::wstring>& lines) {
    std::vector<std::wstring> early; // prima di settingsApply, che li sovrascrive
    if (!A.setEarly.empty()) {
        std::string d = settingsText();
        for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) {
            std::string line = d.substr(i, e - i);
            if (std::find(A.setEarly.begin(), A.setEarly.end(), line.substr(0, line.find('='))) != A.setEarly.end())
                early.push_back(fromUtf8(line));
        }
    }
    bool font = settingsApply(lines);
    A.setShared.clear();
    settingsText(&A.setShared); // come le altre finestre: dal file (le chiavi cambiate prima, sotto, partono)
    if (!early.empty()) {
        font = settingsApply(early) || font;
        settingsSave();
    }
    A.setEarly.clear();
    std::string().swap(A.setStart);
    return font;
}

// Ctrl +/−: dimensione del testo; delta 0 = predefinita (Ctrl+rotellina è lo zoom della lista)
static void fontSizeStep(int delta) {
    int px = delta ? std::min(ui::FONT_MAX, std::max(ui::FONT_MIN, F.px + delta)) : ui::FONT_PX;
    if (px == F.px) return;
    int first = firstVisibleItem(); // resta in vista la stessa voce
    F.px = px;
    fontCreate(A.scale);
    titleHoldRelease(); // larghezze tenute misurate col testo di prima
    layout();
    scrollToItem(first);
    clampScroll();
    wchar_t b[48];
    _snwprintf(b, 47, L"Testo %d px%s", px, px == ui::FONT_PX ? L" (predefinito)" : L"");
    b[47] = 0;
    notice(b, true);
    settingsSave();
    A.dirty = true;
}
