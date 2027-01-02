// [z]t — le App di avvio (DESIGN §7): la lettura su un thread a ogni apertura della parte (chiavi Run e
// cartelle Esecuzione automatica, con StartupApproved che dice chi è spenta; le app in pacchetto le legge
// pacchetti.cpp), le voci come righe della tabella del motore (RunRows), il disegno con l'interruttore, accendere
// e spegnere su un thread.
//
// Accendere e spegnere scrive solo StartupApproved, come Windows: non si aggiungono né si tolgono voci
// (DESIGN §7), e le app in pacchetto si cambiano dalle Impostazioni di Windows. I valori, come li scrive
// Windows: 12 byte, il primo 02 (accesa, il resto zeri) o 03 seguito da 3 zeri e dal FILETIME di quando è stata spenta; Windows
// scrive anche 06 (SecurityHealth, accesa): spenta vuol dire il bit 0 acceso. Senza valore, accesa.

// --- dove stanno --------------------------------------------------------------------------------------
// Le sorgenti, nell'ordine in cui si leggono: la chiave Run (nullptr: la cartella) e quella di StartupApproved
// che la accompagna. Le voci a 32 bit di tutti (WOW6432Node) hanno la loro, Run32; HKCU non ne ha
// Dopo quelle di kRunSrc, dove [z]t può scrivere, la sorgente delle app in pacchetto, che si legge soltanto
enum { RUN_SRC_USER, RUN_SRC_ALL, RUN_SRC_ALL32, RUN_SRC_USER_DIR, RUN_SRC_ALL_DIR, RUN_SRC_COUNT, RUN_SRC_PKG = RUN_SRC_COUNT, RUN_SRC_TOT };
#define RUN_CV L"Software\\Microsoft\\Windows\\CurrentVersion"
#define RUN_OK RUN_CV L"\\Explorer\\StartupApproved\\"
struct RunSrc { uint8_t where; bool machine; const wchar_t* run; const wchar_t* approved; };
static const RunSrc kRunSrc[RUN_SRC_COUNT] = {
    { RW_USER_REG, false, RUN_CV L"\\Run", RUN_OK L"Run" },
    { RW_ALL_REG, true, RUN_CV L"\\Run", RUN_OK L"Run" },
    { RW_ALL_REG, true, L"Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Run", RUN_OK L"Run32" },
    { RW_USER_DIR, false, nullptr, RUN_OK L"StartupFolder" },
    { RW_ALL_DIR, true, nullptr, RUN_OK L"StartupFolder" },
};
#undef RUN_OK
#undef RUN_CV
static const wchar_t* const kRunWhereNames[RW_COUNT] = { L"Registro dell'utente", L"Registro di tutti", L"Cartella dell'utente", L"Cartella di tutti", L"App in pacchetto" };
enum { RS_ON, RS_OFF, RS_UNREAD, RS_COUNT };
static const wchar_t* const kRunStateNames[RS_COUNT] = { L"Accesa", L"Spenta", L"Non letta" };

// La build di prova non tocca il registro vero (CLAUDE.md, "Rispetto per Zyruel"): con
// --avvio-prova=<chiave> ogni chiave sta sotto HKCU\Software\z-t-prova\<chiave>\HKCU\… o …\HKLM\…, e le
// cartelle sono i valori cartella_utente, cartella_tutti e cartella_pacchetti (i manifesti finti) di
// HKCU\Software\z-t-prova\<chiave>. La prova crea le chiavi e le toglie. g_runTest (utente.cpp) si scrive una volta in
// wWinMain, prima dei thread: poi si legge soltanto

// La chiave sub di una sorgente; hive: la radice del registro di chi sta usando il PC (DeskUser, utente.cpp)
static RunKey runKeyOf(HKEY hive, const RunSrc& s, const wchar_t* sub) {
#ifdef ZF_DEV
    if (!g_runTest.empty()) return RunKey{ s.machine ? g_devRoot : hive, L"Software\\z-t-prova\\" + g_runTest + (s.machine ? L"\\HKLM\\" : L"\\HKCU\\") + sub };
#endif
    return RunKey{ s.machine ? HKEY_LOCAL_MACHINE : hive, sub };
}
// Come si scrive la chiave da cui viene la voce (il tooltip): "HKLM\Software\…\Run" (la cartella la mette
// runReadFolder). Di un altro account HKU\<SID>: nel suo HKCU chi ha i diritti non la troverebbe
static std::wstring runPlaceText(const DeskUser& u, const RunKey& k) {
    return (k.root == HKEY_LOCAL_MACHINE ? L"HKLM" : u.root) + L"\\" + k.path;
}

#ifdef ZF_DEV
// Una cartella della prova: un valore della sua chiave
static std::wstring runTestDir(const wchar_t* name) {
    wchar_t b[MAX_PATH];
    DWORD n = sizeof(b);
    return RegGetValueW(g_devRoot, (L"Software\\z-t-prova\\" + g_runTest).c_str(), name, RRF_RT_REG_SZ, nullptr, b, &n) ? std::wstring() : std::wstring(b);
}
#endif
// La cartella Esecuzione automatica (dell'utente o di tutti) in out, vuota se non c'è; 0, o l'errore se non si sa
// qual è. Non si guarda se esiste (KF_FLAG_DONT_VERIFY): può essere su un server spento
static DWORD runFolder(const DeskUser& u, bool all, std::wstring& out) {
#ifdef ZF_DEV
    if (!g_runTest.empty()) { out = runTestDir(all ? L"cartella_tutti" : L"cartella_utente"); return 0; }
#endif
    if (!all && !u.me) { // di un altro account: dal suo registro, dove Windows la tiene
        static const wchar_t kShell[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\User Shell Folders";
        std::wstring raw = L"%APPDATA%\\Microsoft\\Windows\\Start Menu\\Programs\\Startup"; // se non è scritta
        DWORD e = runEachValue(RunKey{ u.hive, kShell }, [&](const std::wstring& name, DWORD type, const BYTE* data, DWORD n) {
            if (!_wcsicmp(name.c_str(), L"Startup") && (type == REG_SZ || type == REG_EXPAND_SZ)) raw = runValueText(data, n);
        });
        if (e) return e;
        out = userExpand(u, raw);
        return out.find(L'%') == std::wstring::npos ? 0 : ERROR_ENVVAR_NOT_FOUND;
    }
    PWSTR p = nullptr;
    HRESULT hr = SHGetKnownFolderPath(all ? FOLDERID_CommonStartup : FOLDERID_Startup, KF_FLAG_DONT_VERIFY, nullptr, &p);
    if (SUCCEEDED(hr) && p) out = p;
    CoTaskMemFree(p);
    DWORD e = SUCCEEDED(hr) ? 0 : HRESULT_FACILITY(hr) == FACILITY_WIN32 ? (DWORD)HRESULT_CODE(hr) : (DWORD)hr;
    return runMissing(e) ? 0 : e;
}

// --- la lettura, sul thread ---------------------------------------------------------------------------
// Ogni sorgente dice se è stata letta: una che non si legge (accesso negato, un errore del registro) non vale
// «non c'è niente», e onRuns tiene le righe di prima. Una chiave o una cartella che non esiste è letta: è vuota.
//
// Prima le voci, poi ciò che chiede la rete: un server spento fa aspettare decine di secondi. runRead legge le
// voci e cerca gli exe su questo PC; quelli di un altro PC li cerca runNetRun, uno alla volta
struct RunInfo {
    std::wstring entry, name, publisher, cmd, exe, place;
    uint8_t src = 0, where = 0, pkg = RP_NONE;
    bool on = true;
    std::wstring target; // il file da cui vengono nome e icona, quando si sa già: quello della cartella (un .bat, un
                         // documento) o il bersaglio di un collegamento, anche una cartella; se no lo dice cmd
    bool known = false; // exe, nome ed editore cercati; se no name è quello della voce
};
struct RunSnap {
    std::vector<RunInfo> rows;
    bool asked[RUN_SRC_TOT] = {}; // le sorgenti di cui questa consegna dice qualcosa
    DWORD errs[RUN_SRC_TOT] = {}; // di quelle, 0: letta
    std::vector<std::wstring> pkgUnread; // delle app in pacchetto, quelle che non si sono lette (pkgRead)
    bool last = false;            // la lettura è finita; prima può arrivarne una parte (RUN_PART)
    double ms = 0, pkgMs = 0, userMs = 0; // tutta la lettura; di cui le app in pacchetto, e chi sta usando il PC
    uint64_t gen = 0;
};
ZF_WORK(WM_APP_RUNS, RunSnap)

// StartupApproved di una sorgente: il nome della voce (minuscolo: i nomi dei valori non distinguono le
// maiuscole) e se la spegne
typedef std::unordered_map<std::wstring, bool> RunOff;
static DWORD runApproved(const DeskUser& u, const RunSrc& s, RunOff& off) {
    return runEachValue(runKeyOf(u.hive, s, s.approved), [&](const std::wstring& name, DWORD type, const BYTE* data, DWORD n) {
        if (type == REG_BINARY && n) off[textLower(name)] = (data[0] & 1) != 0;
    });
}
static bool runIsOn(const RunOff& off, const std::wstring& entry) {
    auto it = off.find(textLower(entry));
    return it == off.end() || !it->second;
}

// --- l'exe di un comando ---
// Il percorso è di un altro PC (\\server\… o un'unità di rete)? Chiederlo non tocca la rete
static bool runRemote(const std::wstring& p) {
    if (!p.compare(0, 4, L"\\\\?\\")) return !_wcsnicmp(p.c_str() + 4, L"UNC\\", 4);
    if (!p.compare(0, 2, L"\\\\")) return true;
    return p.size() > 2 && p[1] == L':' && GetDriveTypeW((p.substr(0, 2) + L"\\").c_str()) == DRIVE_REMOTE;
}

// Una domanda a un altro PC fatta a t0 e finita con l'errore e: il server non risponde? Lo dicono certi codici
// (netErrorCode, core/base.h) o l'attesa: spento può dare anche «percorso non trovato», e acceso ne dà altri subito
// (una condivisione che non c'è), che non fermano la ricerca
static bool runDead(DWORD e, double t0) { return netErrorCode(e) || nowMs() - t0 > ui::UPD_NET_SLOW_MS; }

// Non c'è; trovato; per saperlo serve la rete; il server non risponde (inutile provare altri nomi lì)
enum { RX_NONE, RX_FOUND, RX_NET, RX_DEAD };
// Il programma p di un comando: senza cartella sta in System32 o nel PATH (che può avere cartelle di rete), senza
// estensione prende ".exe". net: si può aspettare la rete. Il PATH è di chi sta usando il PC
static int runProgram(const DeskUser& u, const std::wstring& p, bool net, std::wstring& out) {
    size_t cut = p.find_last_of(L"\\/");
    if (p.empty()) return RX_NONE; // "" e poi altro
    if (cut == std::wstring::npos) {
        wchar_t sys[MAX_PATH], found[1024];
        UINT n = GetSystemDirectoryW(sys, MAX_PATH);
        DWORD m = n && n < MAX_PATH ? SearchPathW(sys, p.c_str(), L".exe", _countof(found), found, nullptr) : 0;
        if (!m && !net) return RX_NET;
        if (!m) m = SearchPathW(u.me ? nullptr : u.path.c_str(), p.c_str(), L".exe", _countof(found), found, nullptr);
        if (!m || m >= _countof(found)) return RX_NONE;
        out = found;
        return RX_FOUND;
    }
    if (p.size() < 3 || (p[1] != L':' && p.compare(0, 2, L"\\\\"))) return RX_NONE; // un percorso a metà dipende da chi lo avvia
    bool remote = runRemote(p);
    if (remote && !net) return RX_NET;
    bool bare = p.find(L'.', cut) == std::wstring::npos;
    for (int i = 0; i < (bare ? 2 : 1); i++) {
        std::wstring f = i ? p + L".exe" : p;
        double t = nowMs();
        DWORD a = GetFileAttributesW(f.c_str());
        if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) { out = std::move(f); return RX_FOUND; }
        if (remote && a == INVALID_FILE_ATTRIBUTES && runDead(GetLastError(), t)) return RX_DEAD;
    }
    return RX_NONE;
}

// L'exe che un comando avvia, come lo cerca Windows (CreateProcess): tra virgolette quello; senza, il primo che
// esiste tra il testo fino a ogni spazio, perché un percorso con gli spazi si può scrivere anche così
static int runExeOf(const DeskUser& u, const std::wstring& cmd, bool net, std::wstring& out) {
    std::wstring c = userExpand(u, cmd);
    size_t a = c.find_first_not_of(L" \t");
    if (a == std::wstring::npos) return RX_NONE;
    if (c[a] == L'"') return runProgram(u, c.substr(a + 1, c.find(L'"', a + 1) - a - 1), net, out); // senza la seconda, fino in fondo
    for (size_t e = a;;) {
        e = c.find_first_of(L" \t", e);
        int r = runProgram(u, c.substr(a, e == std::wstring::npos ? e : e - a), net, out);
        if (r != RX_NONE || e == std::wstring::npos) return r;
        e++;
    }
}

// Un comando delle voci a 32 bit: per un programma a 32 bit %ProgramFiles% è "Program Files (x86)"
static std::wstring runCmd32(std::wstring c) {
    std::wstring low = textLower(c);
    for (const wchar_t* v : { L"%programfiles%", L"%commonprogramfiles%" })
        for (size_t at, n = wcslen(v) - 1; (at = low.find(v)) != std::wstring::npos;) {
            c.insert(at + n, L"(x86)");
            low.insert(at + n, L"(x86)");
        }
    return c;
}

// Exe, nome ed editore di una voce: la descrizione e la società dalla versione dell'exe (detVersion,
// dettaglio.cpp); senza descrizione il nome resta quello della voce. Falso: per saperlo serve la rete, e net dice di no
static bool runDetails(const DeskUser& u, RunInfo& r, bool net) {
    if (!r.target.empty()) {
        if (runRemote(r.target) && !net) return false;
        if (GetFileAttributesW(r.target.c_str()) != INVALID_FILE_ATTRIBUTES) r.exe = r.target;
    } else {
        int x = RX_NONE;
        if (r.src == RUN_SRC_ALL32) x = runExeOf(u, runCmd32(r.cmd), net, r.exe);
        if (x == RX_NONE) x = runExeOf(u, r.cmd, net, r.exe);
        if (x == RX_NET) return false;
    }
    std::wstring desc;
    if (!r.exe.empty()) detVersion(r.exe, desc, r.publisher);
    if (!desc.empty()) r.name = desc;
    r.known = true;
    return true;
}

// --- le sorgenti ---
// Aggiunge a out le voci della sorgente si e dà 0, o l'errore senza aggiungere niente. Anche StartupApproved deve
// leggersi: senza, una voce spenta apparirebbe accesa
static DWORD runReadKey(const DeskUser& u, int si, std::vector<RunInfo>& out) {
    const RunSrc& s = kRunSrc[si];
    if (u.err && !s.machine) return u.err;
    RunOff off;
    DWORD e = runApproved(u, s, off);
    if (e) return e;
    RunKey k = runKeyOf(u.hive, s, s.run);
    std::wstring place = runPlaceText(u, k);
    size_t from = out.size();
    e = runEachValue(k, [&](const std::wstring& name, DWORD type, const BYTE* data, DWORD n) {
        if (name.empty() || (type != REG_SZ && type != REG_EXPAND_SZ)) return; // il valore predefinito non è una voce
        RunInfo r;
        r.src = (uint8_t)si;
        r.where = s.where;
        r.entry = r.name = name;
        r.cmd = runValueText(data, n);
        if (r.cmd.find_first_not_of(L" \t\"") == std::wstring::npos) return; // vuoto o "": non avvia niente
        r.place = place;
        r.on = runIsOn(off, name);
        out.push_back(std::move(r));
    });
    if (e) out.resize(from);
    return e;
}

// Il percorso scritto per intero in un collegamento ([MS-SHLLINK], LinkInfo), vuoto se non c'è o se il file non torna:
// lo scrive un altro utente, quindi niente è dato per buono
static std::wstring runLinkInfo(const std::wstring& file) {
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return std::wstring();
    std::vector<BYTE> b(1 << 20); // un collegamento è di pochi KB
    DWORD n = 0;
    if (!ReadFile(h, b.data(), (DWORD)b.size(), &n, nullptr)) n = 0;
    CloseHandle(h);
    b.resize(n);
    bool ok = true;
    auto num = [&](size_t at, size_t size) { // un numero di size byte; oltre la fine il file non torna
        uint32_t v = 0;
        if (at > b.size() || b.size() - at < size) { ok = false; return v; }
        memcpy(&v, b.data() + at, size);
        return v;
    };
    const uint32_t flags = num(0x14, 4);
    if (num(0, 4) != 0x4C || !(flags & 2)) return std::wstring(); // non un collegamento, o senza LinkInfo
    const size_t at = 0x4C + (flags & 1 ? 2 + (size_t)num(0x4C, 2) : 0); // dopo l'elenco degli ID
    const size_t size = num(at, 4), head = num(at + 4, 4);
    if (!ok || size > b.size() - at || !(num(at + 8, 4) & 1)) return std::wstring(); // 1: c'è un percorso di questo PC
    // Un testo di LinkInfo, da un campo con la sua posizione; finisce con lo zero, dentro size
    auto text = [&](size_t field, bool wide) {
        const size_t from = num(at + field, 4);
        std::wstring s;
        if (!ok || from < head || from >= size) { ok = false; return s; }
        const BYTE* p = b.data() + at + from;
        const size_t left = size - from;
        if (wide) { s.resize(left / 2); memcpy(&s[0], p, s.size() * 2); s.resize(wcsnlen(s.c_str(), s.size())); return s; }
        const int len = (int)strnlen((const char*)p, left);
        s.resize((size_t)len); // mai più caratteri che byte
        s.resize((size_t)(len ? MultiByteToWideChar(CP_ACP, 0, (const char*)p, len, &s[0], len) : 0));
        return s;
    };
    const bool wide = head >= 0x24;
    std::wstring path = text(wide ? 0x1C : 0x10, wide);
    path += text(wide ? 0x20 : 0x18, wide);
    return ok ? path : std::wstring();
}

// La destinazione di un collegamento come la vede chi sta usando il PC. IShellLink la dà riferita al profilo di [z]t
// quando sta dentro il profilo di chi l'ha creato: per un altro account vale ciò che è scritto nel file, prima con le
// sue variabili e poi per intero. Falso: non si sa dove porta
static bool runLinkOther(const DeskUser& u, IShellLinkW* sl, const std::wstring& path, std::wstring& target) {
    std::wstring t;
    IShellLinkDataList* data = nullptr;
    EXP_SZ_LINK* exp = nullptr;
    if (SUCCEEDED(sl->QueryInterface(IID_IShellLinkDataList, (void**)&data))) {
        if (SUCCEEDED(data->CopyDataBlock(EXP_SZ_LINK_SIG, (void**)&exp)) && exp) {
            // Quanto è grande il blocco lo dice il file: uno più corto non ha il testo
            if (exp->cbSize >= sizeof(EXP_SZ_LINK)) t = userExpand(u, std::wstring(exp->swzTarget, wcsnlen(exp->swzTarget, MAX_PATH)));
            LocalFree(exp);
        }
        data->Release();
    }
    if (t.empty() || t.find(L'%') != std::wstring::npos) t = runLinkInfo(path);
    if (!t.empty()) { target = t; return true; }
    wchar_t mine[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableW(L"USERPROFILE", mine, MAX_PATH);
    if (target.empty() || !n || n >= MAX_PATH) return false;
    return _wcsnicmp(target.c_str(), mine, n) || (target.size() > n && target[n] != L'\\'); // fuori dal profilo di [z]t è uguale per tutti
}

// Un collegamento: l'exe a cui porta e i suoi argomenti (IShellLink, COM inizializzato dal thread). Legge solo il
// collegamento, non il file a cui porta
static bool runLink(const DeskUser& u, const std::wstring& path, std::wstring& target, std::wstring& args) {
    IShellLinkW* sl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl))) return false;
    IPersistFile* pf = nullptr;
    bool ok = false;
    if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void**)&pf))) {
        if (SUCCEEDED(pf->Load(path.c_str(), STGM_READ))) {
            wchar_t b[MAX_PATH * 2] = {};
            if (SUCCEEDED(sl->GetPath(b, MAX_PATH * 2, nullptr, 0)) && b[0]) { target = b; ok = true; }
            if (!u.me && !(ok = runLinkOther(u, sl, path, target))) target.clear();
            b[0] = 0;
            if (SUCCEEDED(sl->GetArguments(b, MAX_PATH * 2)) && b[0]) args = b;
        }
        pf->Release();
    }
    sl->Release();
    return ok;
}

// Un'unità che [z]t non vede: collegata da un altro account, o senza diritti e [z]t li ha. Non vale «non c'è»
static bool runNoDrive(const std::wstring& dir) {
    return dir.size() > 2 && dir[1] == L':' && GetDriveTypeW((dir.substr(0, 2) + L"\\").c_str()) == DRIVE_NO_ROOT_DIR;
}

static DWORD runReadFolder(const DeskUser& u, int si, const std::wstring& dir, std::vector<RunInfo>& out) {
    const RunSrc& s = kRunSrc[si];
    RunOff off;
    DWORD e = runApproved(u, s, off);
    if (e) return e;
    WIN32_FIND_DATAW fd;
    double t0 = nowMs();
    HANDLE f = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
    if (f == INVALID_HANDLE_VALUE) {
        e = GetLastError();
        return runMissing(e) && !(runRemote(dir) && runDead(e, t0)) && !runNoDrive(dir) ? 0 : e;
    }
    size_t from = out.size();
    do {
        // desktop.ini (nascosto e di sistema) non è una voce: Windows non lo avvia
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) continue;
        RunInfo r;
        r.src = (uint8_t)si;
        r.where = s.where;
        r.entry = r.name = fd.cFileName;
        r.place = dir;
        r.on = runIsOn(off, r.entry);
        size_t dot = r.entry.rfind(L'.');
        bool link = dot != std::wstring::npos && textLower(r.entry.substr(dot)) == L".lnk";
        if (link) r.name.resize(dot); // "Telegram.lnk" si chiama Telegram
        std::wstring path = dir + L"\\" + r.entry, args;
        if (link && runLink(u, path, r.target, args)) r.cmd = L"\"" + r.target + L"\"" + (args.empty() ? L"" : L" " + args);
        else r.cmd = r.target = path; // un .bat, un documento: la versione non c'è, il nome resta quello del file
        out.push_back(std::move(r));
    } while (FindNextFileW(f, &fd));
    e = GetLastError();
    FindClose(f);
    if (e == ERROR_NO_MORE_FILES) return 0;
    out.resize(from);
    return e;
}

// Le app in pacchetto: 0 o l'errore, con quelle che si sono lette; unread e step come in pkgRead
template <class Step>
static DWORD runReadPkgs(const DeskUser& u, std::vector<RunInfo>& out, std::vector<std::wstring>& unread, Step&& step) {
    if (u.err) { unread.push_back(std::wstring()); return u.err; }
    std::wstring path = PKG_MODEL, test;
#ifdef ZF_DEV
    if (!g_runTest.empty()) {
        path = L"Software\\z-t-prova\\" + g_runTest + L"\\HKCU\\" + path;
        test = runTestDir(L"cartella_pacchetti");
        if (test.empty()) return 0; // senza i manifesti finti si chiederebbero a Windows i pacchetti veri
    }
#endif
    std::vector<PkgTask> tasks;
    DWORD e = pkgRead(u, path, test, tasks, unread, step);
    for (PkgTask& t : tasks) {
        RunInfo r;
        r.src = RUN_SRC_PKG;
        r.where = RW_PKG;
        r.pkg = t.state;
        r.on = t.state == RP_ON || t.state == RP_ON_POLICY;
        r.entry = t.family + L"\\" + t.task; // mai la versione: aggiornata, è la stessa voce
        r.name = std::move(t.name);
        r.publisher = std::move(t.publisher);
        r.cmd = std::move(t.cmd);
        r.exe = std::move(t.exe);
        r.place = std::move(t.family);
        r.known = true;
        out.push_back(std::move(r));
    }
    return e;
}

struct RunReq { HWND hwnd; uint64_t gen; };
static void runRead(std::unique_ptr<RunReq> q) {
#ifdef ZF_DEV
    static volatile LONG slowed = 0; // solo la prima lettura
    if (!InterlockedExchange(&slowed, 1)) devSlowRead();
#endif
    double t0 = nowMs();
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // i collegamenti
    DeskUser user;
    double tu = nowMs(); // dopo COM, che alla prima lettura si carica
    userAsk(user);
    RunSnap s;
    s.gen = q->gen;
    s.userMs = nowMs() - tu;
    bool part = false; // una parte è già partita
    auto post = [&](bool last) {
        s.last = last;
        s.ms = nowMs() - t0;
        part = true;
        workPost<WM_APP_RUNS>(q->hwnd, new RunSnap(s));
    };
    // Le voci arrivano insieme ai nomi, che di solito costano pochi ms: consegnarle prima farebbe vedere per un
    // frame i nomi delle voci. Se gli exe tardano (il disco a freddo) partono da sole, tra un exe e l'altro
    size_t at = 0;
    auto late = [&] { if (!part && nowMs() - t0 > ui::RUN_PART) post(false); };
    auto details = [&] {
        for (; at < s.rows.size(); at++) {
            if (s.rows[at].known) continue; // in pacchetto: letta intera
            late();
            runDetails(user, s.rows[at], false);
        }
    };
    std::wstring remoteDir[RUN_SRC_COUNT]; // le cartelle in rete (il profilo su un server): dopo tutto il resto
    for (int si = 0; si < RUN_SRC_COUNT; si++) {
        DWORD e = 0;
        if (kRunSrc[si].run) {
            e = runReadKey(user, si, s.rows);
        } else if (user.err && !kRunSrc[si].machine) {
            e = user.err;
        } else {
            std::wstring dir;
            e = runFolder(user, kRunSrc[si].where == RW_ALL_DIR, dir);
            if (!e && runRemote(dir)) { remoteDir[si] = dir; continue; }
            if (!e && !dir.empty()) e = runReadFolder(user, si, dir, s.rows);
        }
        s.asked[si] = true;
        s.errs[si] = e;
    }
    details();
    double tp = nowMs();
    s.errs[RUN_SRC_PKG] = runReadPkgs(user, s.rows, s.pkgUnread, late); // a freddo anche i manifesti tardano
    s.asked[RUN_SRC_PKG] = true;
    s.pkgMs = nowMs() - tp;
    for (int si = 0; si < RUN_SRC_COUNT; si++) {
        if (remoteDir[si].empty()) continue;
        post(false);
        s.errs[si] = runReadFolder(user, si, remoteDir[si], s.rows);
        s.asked[si] = true;
        details();
    }
    if (SUCCEEDED(co)) CoUninitialize();
    post(true);
}

// Una lettura; se una è già in corso, parte dopo di lei (le letture sono poche: all'apertura della parte e
// dopo una scrittura)
static void runAsk() {
    if (A.runBusy) { A.runAgain = true; return; }
    std::unique_ptr<RunReq> q(new RunReq{ A.hwnd, workGen() });
    if (!workStart<runRead>(q)) { workStartFailed(L"App di avvio non lette"); return; }
    A.runBusy = true;
    UI.dirty = true; // «caricamento…» si conta dal frame che vede la lettura partita
}

// --- gli exe di un altro PC ---
// Un thread solo per tutti, così un server spento che si chiede a ogni apertura non ne accumula; intanto
// l'elenco si rilegge e si cambia
struct RunNetReq { HWND hwnd; std::vector<RunInfo> rows; };
struct RunNetDone { RunInfo r; bool last; double ms; };
ZF_WORK(WM_APP_RUNNET, RunNetDone)
static void runNetRun(std::unique_ptr<RunNetReq> q) {
    double t0 = nowMs();
    DeskUser user;
    userAsk(user);
    for (size_t i = 0; i < q->rows.size(); i++) {
        runDetails(user, q->rows[i], true);
        workPost<WM_APP_RUNNET>(q->hwnd, new RunNetDone{ std::move(q->rows[i]), i + 1 == q->rows.size(), nowMs() - t0 });
    }
}
// Cerca quelli mai cercati con questo comando; again (dopo una lettura): anche quelli non trovati, perché il
// server può essere tornato
static void runNetAsk(bool again) {
    if (A.runNetBusy) return;
    std::unique_ptr<RunNetReq> q(new RunNetReq{ A.hwnd, {} });
    for (RunItem& v : A.runs) {
        if (!v.net || v.gone || (v.netCmd == v.cmd && !(again && v.exe.empty()))) continue;
        RunInfo r;
        r.src = v.src;
        r.entry = v.entry;
        r.name = v.name;
        r.cmd = v.cmd;
        r.target = v.target;
        v.netCmd = v.cmd;
        q->rows.push_back(std::move(r));
    }
    if (q->rows.empty()) return;
    if (!workStart<runNetRun>(q)) { hitchLog("app di avvio: ricerca in rete non partita", GetLastError(), 0); return; } // nessuno l'ha chiesta: niente avviso
    A.runNetBusy = true;
}

// --- le righe della tabella del motore -----------------------------------------------------------------
static const std::wstring* runString(const RunItem& v, int c) {
    switch (c) {
    case RC_PUB: return &v.publisher;
    case RC_CMD: return &v.cmd;
    }
    return nullptr;
}
static int runState(const RunItem& v) { return v.pkg == RP_UNKNOWN ? RS_UNREAD : v.on ? RS_ON : RS_OFF; }
// Il testo della cella (come svcText): Stato è l'interruttore, il testo serve a Copia
static const wchar_t* runText(const RunItem& v, int c, int& n) {
    n = 0;
    if (const std::wstring* t = runString(v, c)) { n = (int)std::min<size_t>(t->size(), (size_t)ui::CELL_MAX); return t->c_str(); }
    const wchar_t* w = L"";
    switch (c) {
    case RC_NAME: n = (int)std::min<size_t>(v.name.size(), (size_t)ui::CELL_MAX); return v.name.c_str();
    case RC_WHERE: w = kRunWhereNames[v.where]; break;
    case RC_STATE: w = kRunStateNames[runState(v)]; break;
    }
    n = (int)wcslen(w);
    return w;
}

struct RunRows {
    const std::vector<RunItem>& r;
    uint32_t count() const { return (uint32_t)r.size(); }
    bool gone(uint32_t i) const { return r[i].gone; } // in grigio fino al riordino: non si conta
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        const RunItem &x = r[a], &y = r[b];
        int c = 0;
        switch (col) {
        case RC_NAME: c = wcscmp(x.lower.c_str(), y.lower.c_str()); break;
        case RC_WHERE: c = procCmp(x.where, y.where); break;
        case RC_STATE: c = procCmp(runState(x), runState(y)); break;
        default: {
            const std::wstring *sx = runString(x, col), *sy = runString(y, col);
            if (sx && sy) {
                if (sx->empty() != sy->empty()) return sy->empty();
                c = _wcsicmp(sx->c_str(), sy->c_str());
            }
        }
        }
        if (c) return desc ? c > 0 : c < 0;
        c = wcscmp(x.lower.c_str(), y.lower.c_str());
        if (c) return c < 0;
        return x.id < y.id;
    }
    // Digitare filtra per nome e per nome della voce (l'id finisce con la voce in minuscolo). Di un'app in pacchetto
    // solo l'attività: la famiglia ha un codice che farebbe trovare righe senza che si veda perché
    bool textHas(uint32_t row, const wchar_t* lower) const {
        const RunItem& v = r[row];
        return wcsstr(v.lower.c_str(), lower) || wcsstr(v.id.c_str() + v.id.find(v.pkg ? L'\\' : L'|') + 1, lower);
    }
    TableBucket bucket(int col, uint32_t row) const {
        const RunItem& v = r[row];
        switch (col) {
        case RC_PUB: return v.publisher.empty() ? TableBucket{ 0, nullptr } : TableBucket{ 1, v.publisher.c_str() };
        case RC_WHERE: return TableBucket{ v.where, nullptr };
        case RC_STATE: return TableBucket{ (uint32_t)runState(v), nullptr };
        }
        return TableBucket{ 0, nullptr };
    }
    std::wstring label(int col, const TableValue& v) const {
        switch (col) {
        case RC_PUB: return v.text.empty() ? std::wstring(L"Nessun editore") : v.text;
        case RC_WHERE: return kRunWhereNames[std::min<uint32_t>(v.key, RW_COUNT - 1)];
        case RC_STATE: return kRunStateNames[std::min<uint32_t>(v.key, RS_COUNT - 1)];
        }
        return std::wstring();
    }
    bool valueBefore(int col, const TableValue& a, const TableValue& b) const {
        if (col == RC_PUB) {
            if (a.text.empty() != b.text.empty()) return b.text.empty();
            return _wcsicmp(a.text.c_str(), b.text.c_str()) < 0;
        }
        return a.key < b.key;
    }
    bool valueDesc(int) const { return false; }
    bool flags(int) const { return false; }
    bool groupable(int c) const { return c == RC_WHERE || c == RC_STATE || c == RC_PUB; }
    // Stato è l'interruttore: niente testo, la colonna resta larga quanto il titolo
    template <class Fn> void fitTexts(int c, const std::vector<uint32_t>& view, Fn&& fn) const {
        if (c == RC_STATE) return;
        for (uint32_t row : view) {
            int n;
            const wchar_t* t = runText(r[row], c, n);
            if (n) fn(t, n, false);
        }
    }
};

// Le righe della parte che si vede, per il codice comune alle tabelle (menu del filtro, gruppi, tooltip,
// adattamento delle colonne): fn riceve ProcRows, SvcRows o RunRows
template <class Fn> static void partRows(Fn&& fn) {
    if (A.part == PART_SVC) fn(SvcRows{ A.svcs });
    else if (A.part == PART_RUN) fn(RunRows{ A.runs });
    else fn(ProcRows{ A.procs });
}

// --- la vista ------------------------------------------------------------------------------------------
static void runViewRebuild(int curRow, bool refilter) { partViewRebuild(RunRows{ A.runs }, curRow, refilter, A.runPre); }

// Come i servizi (partRebuild, servizi.cpp)
static void runRebuild(bool force) {
    bool dynamic = A.colFilter.on(RC_STATE) || A.colFilter.on(RC_PUB); // l'editore può arrivare dopo la riga (onRunNet)
    partRebuild(A.runs, A.runById, &RunItem::id, RunRows{ A.runs }, A.runPre, dynamic, A.runStale, force,
                [](int curRow) { runViewRebuild(curRow, true); });
}

static void runLiveCount() {
    int n = 0;
    for (const RunItem& v : A.runs) n += v.on && !v.gone;
    A.runLive = n;
}

// --- la lettura presa dal thread dell'interfaccia ---------------------------------------------------------
static std::wstring runIdOf(const RunInfo& i) { return std::to_wstring(i.src) + L"|" + textLower(i.entry); }

// L'exe cercato di una voce, e ciò che si legge da lui
static void runTake(RunItem& v, RunInfo& i) {
    if (v.name != i.name) { v.name = std::move(i.name); v.lower = textLower(v.name); }
    v.publisher = std::move(i.publisher);
    v.exe = std::move(i.exe);
}

// La lista vuota dopo una lettura: l'avviso scade, la lista no
static const wchar_t* runEmptyText() { return A.runErr.empty() ? L"Nessuna app di avvio" : L"App di avvio non lette"; }

// L'avviso delle sorgenti non lette, una volta per errore e solo con la parte che si vede (come svcErrSay)
static void runErrSay() {
    if (A.runErr.empty() || A.runErrSaid || A.part != PART_RUN) return;
    A.runErrSaid = true;
    notice(L"App di avvio non lette: " + A.runErr, false);
}
// Le sorgenti non lette, in parole: "Registro di tutti, Cartella dell'utente (errore 5)"; il codice è del primo. Se non
// si sa chi sta usando il PC mancano tutte le sue, e al posto dei nomi c'è il motivo
static void runErrSet(const RunSnap& s) {
    std::wstring t;
    DWORD code = 0;
    bool noUser = false;
    for (int si = 0; si < RUN_SRC_TOT; si++) {
        if (!s.errs[si]) continue;
        if (s.errs[si] == USER_UNKNOWN) { noUser = true; continue; }
        const wchar_t* who = kRunWhereNames[si == RUN_SRC_PKG ? (int)RW_PKG : kRunSrc[si].where];
        if (t.find(who) == std::wstring::npos) t += (t.empty() ? L"" : L", ") + std::wstring(who); // Run e Run a 32 bit sono uno solo
        if (!code) code = s.errs[si];
    }
    if (code) t += L" (errore " + std::to_wstring(code) + L")";
    if (noUser) {
        t = L"quelle dell'utente, perché " + std::wstring(kUserUnknownText) + (t.empty() ? L"" : L"; ") + t;
        if (!code) code = USER_UNKNOWN;
    }
    if (t != A.runErr) { // un errore nuovo si dice, e uno finito che torna si dice di nuovo
        if (code) hitchLog("app di avvio: sorgente non letta", code, s.ms);
        A.runErr = std::move(t);
        A.runErrSaid = false;
    }
    runErrSay();
}

static void onRuns(RunSnap* raw) {
    std::unique_ptr<RunSnap> s(raw);
    if (s->last) {
        A.runBusy = false;
        if (A.runAgain) { A.runAgain = false; runAsk(); }
    }
    if (s->gen < A.runGen) return; // le parti di una lettura hanno lo stesso numero
    A.runGen = s->gen;
    double t0 = nowMs();
    bool first = A.runs.empty(); // non !runLoaded: dopo una parte le righe si vedono già, e l'ordine può essere fermo
    // Una sorgente non letta, o non ancora, non dice niente: le sue righe restano come sono. Le app in pacchetto hanno
    // una chiave ognuna: restano solo quelle che non si sono lette
    for (RunItem& v : A.runs) {
        v.seen = !s->asked[v.src] || (s->errs[v.src] && !v.pkg);
        if (v.pkg) for (const std::wstring& u : s->pkgUnread) v.seen = v.seen || !v.entry.compare(0, u.size(), u);
    }
    for (RunInfo& i : s->rows) {
        std::wstring id = runIdOf(i);
        auto it = A.runById.find(id);
        uint32_t row;
        if (it == A.runById.end()) {
            row = (uint32_t)A.runs.size();
            A.runs.emplace_back();
            A.runs.back().id = id;
            A.runs.back().bornAt = first ? 0 : t0;
            A.runById.emplace(std::move(id), row);
        } else {
            row = it->second;
        }
        RunItem& v = A.runs[row];
        // Exe non ancora cercato: con lo stesso comando resta quello di prima
        if (i.known || v.entry.empty() || v.cmd != i.cmd) runTake(v, i);
        if (s->last || i.known) v.net = !i.known;
        v.target = std::move(i.target);
        v.entry = std::move(i.entry);
        v.cmd = std::move(i.cmd);
        v.place = std::move(i.place);
        v.src = i.src;
        v.where = i.where;
        v.pkg = i.pkg;
        // Una scrittura in corso, o finita dopo che questa lettura è partita: la riga mostra già lo stato chiesto,
        // la lettura può essere di prima
        if (!v.busy && s->gen > v.wroteGen) v.on = i.on;
        v.gone = false;
        v.seen = true;
    }
    for (RunItem& v : A.runs) if (!v.seen) v.gone = true;
    runLiveCount();
    if (s->last) {
        A.runLoaded = true;
        A.runMs = s->ms;
        A.runMax = std::max(A.runMax, A.runMs);
        A.runUserMs = s->userMs;
        A.runUserMax = std::max(A.runUserMax, A.runUserMs);
        A.runPkgMs = s->pkgMs;
        A.runPkgMax = std::max(A.runPkgMax, A.runPkgMs);
        if (A.runMs > ui::LOG_RUN) hitchLog("lettura app di avvio lenta", (unsigned)s->rows.size(), A.runMs);
        runErrSet(*s);
    }
    partSt(PART_RUN).selFlags.resize(A.runs.size(), 0);
    if (A.part == PART_RUN) runRebuild(first);
    else A.runStale = true;
    A.runMergeMs = nowMs() - t0;
    A.runMergeMax = std::max(A.runMergeMax, A.runMergeMs);
    if (A.runMergeMs > ui::LOG_MERGE) hitchLog("app di avvio prese lente", (unsigned)s->rows.size(), A.runMergeMs);
    if (s->last) runNetAsk(true);
    UI.dirty = true;
}

// Un exe di un altro PC, cercato: la riga può aver cambiato comando intanto, e allora non vale
static void onRunNet(RunNetDone* raw) {
    std::unique_ptr<RunNetDone> d(raw);
    auto it = A.runById.find(runIdOf(d->r));
    if (it != A.runById.end() && A.runs[it->second].cmd == d->r.cmd) {
        runTake(A.runs[it->second], d->r);
        if (A.part == PART_RUN) runRebuild(false);
        else A.runStale = true;
        UI.dirty = true;
    }
    if (!d->last) return;
    A.runNetBusy = false;
    A.runNetMs = d->ms;
    A.runNetMax = std::max(A.runNetMax, d->ms);
    runNetAsk(false); // le voci in rete comparse intanto
}

// --- il disegno di una riga ------------------------------------------------------------------------------
static void drawRunRow(RunItem& v, uint32_t row, float y, float textOff, float k, double dt, double now) {
    bool sel = tableIsSel(A, row);
    uint32_t dimC = v.gone ? C_FAINT : sel ? C_DIM_SEL : C_DIM;
    float iconS = (float)I.size;
    drawExeIcon(v.exe, v.gone, A.iconX, y + floorf((UI.rowH - iconS) * 0.5f), k, now, v.net);
    drawText(A.nameX, y + textOff, v.name, fadeA(v.gone ? C_FAINT : C_TEXT, k), A.nameEnd);
    for (int c : kRunColOrder) {
        if (A.colWd[c] <= 0) continue;
        float x0 = tableColStart(kRunCols, A, c, UI.padX), x1 = tableColEnd(kRunCols, A, c, UI.padX);
        // l'interruttore del motore (DESIGN §7), un'animazione per riga (knob); attenuato dove [z]t non lo cambia, e
        // nessuno dove non si sa com'è
        if (c == RC_STATE) {
            if (runState(v) != RS_UNREAD) drawSwitch(x0, y, UI.rowH, v.on, v.knob, dt, k, v.pkg ? C_FAINT : dimC, v.gone ? C_FAINT : v.pkg ? dimC : C_ACCENT);
            continue;
        }
        int n;
        const wchar_t* s = runText(v, c, n);
        if (n) drawText(x0, y + textOff, s, n, fadeA(dimC, k), x1);
    }
}

// L'interruttore della riga vi della vista è sotto il punto? (Il clic lo cambia: DESIGN §7)
static bool runSwitchAt(int vi, int x) {
    if (A.part != PART_RUN || vi < 0 || A.colWd[RC_STATE] <= 0 || runState(A.runs[A.view[(size_t)vi]]) == RS_UNREAD) return false;
    float x0 = tableColStart(kRunCols, A, RC_STATE, UI.padX);
    return (float)x >= x0 - px(ui::GAP_XS) && (float)x < x0 + px(ui::SWITCH_W) + px(ui::GAP_XS);
}

// Lo decide un criterio (di chi amministra il PC): non si cambia nemmeno dalle Impostazioni
static bool runPolicy(const RunItem& v) { return v.pkg == RP_OFF_POLICY || v.pkg == RP_ON_POLICY; }

// Lo stato nel tooltip: di un'app in pacchetto anche chi l'ha deciso
static const wchar_t* runStateText(const RunItem& v) {
    switch (v.pkg) {
    case RP_OFF_USER: return L"Spenta dall'utente";
    case RP_OFF_POLICY: return L"Spenta, decisa da un criterio";
    case RP_ON_POLICY: return L"Accesa, decisa da un criterio";
    }
    return kRunStateNames[runState(v)];
}

// Il tooltip di una riga: il nome intero, la voce, l'editore, il comando, dove sta
static bool runTip(int row) {
    if (row < 0 || row >= (int)A.runs.size()) return false;
    const RunItem& v = A.runs[(size_t)row];
    T.rows.clear();
    T.title = v.name;
    if (v.pkg) tipRow(L"Attività", v.entry.substr(v.entry.find(L'\\') + 1));
    else tipRow(L"Voce", v.entry);
    if (!v.publisher.empty()) tipRow(L"Editore", v.publisher);
    tipRow(L"Stato", runStateText(v));
    if (!v.cmd.empty()) tipRow(L"Comando", v.cmd.size() > ui::TIP_CMD_MAX ? v.cmd.substr(0, ui::TIP_CMD_MAX) + L"…" : v.cmd);
    tipRow(v.pkg ? L"Pacchetto" : v.where == RW_USER_REG || v.where == RW_ALL_REG ? L"Chiave" : L"Cartella", v.place);
    if (v.pkg && !runPolicy(v)) tipRow(L"", L"Si cambia dalle Impostazioni di Windows");
    if ((v.where == RW_ALL_REG || v.where == RW_ALL_DIR) && !A.elevated) tipRow(L"", L"Per cambiarla servono i diritti di amministratore");
    return true;
}

// --- accendere e spegnere -----------------------------------------------------------------------------------
// Su un thread (il registro è un disco): il thread riceve sorgente, voce e stato (mai A.runs) e dà l'esito
struct RunSetOne { std::wstring id, entry; uint8_t src; bool on; };
struct RunSet { HWND hwnd; std::vector<RunSetOne> items; };
struct RunDone {
    std::vector<RunSetOne> items;
    std::vector<DWORD> errs; // per voce, 0: riuscita
    double ms = 0;
};
ZF_WORK(WM_APP_RUNDONE, RunDone)

static void runSetRun(std::unique_ptr<RunSet> r) {
    std::unique_ptr<RunDone> d(new RunDone);
    double t0 = nowMs();
    DeskUser user;
    userAsk(user);
    for (RunSetOne& it : r->items) {
        const RunSrc& s = kRunSrc[it.src];
        if (user.err && !s.machine) { d->errs.push_back(user.err); continue; }
        RunKey k = runKeyOf(user.hive, s, s.approved);
        // Come Windows: accesa 02 e zeri; spenta 03, tre zeri e l'ora (FILETIME) in cui è stata spenta
        BYTE v[12] = {};
        v[0] = it.on ? 2 : 3;
        if (!it.on) {
            FILETIME ft;
            GetSystemTimeAsFileTime(&ft);
            memcpy(v + 4, &ft, sizeof(ft));
        }
#ifdef ZF_DEV
        // Anche sul thread, subito prima di scrivere: la chiave è di prova (runSet ha già rifiutato)
        if (!devRunKeyOk(k.root, k.path)) { d->errs.push_back(ERROR_ACCESS_DENIED); continue; }
#endif
        HKEY h;
        DWORD e = (DWORD)RegCreateKeyExW(k.root, k.path.c_str(), 0, nullptr, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &h, nullptr);
        if (!e) {
            e = (DWORD)RegSetValueExW(h, it.entry.c_str(), 0, REG_BINARY, v, sizeof(v));
            RegCloseKey(h);
        }
        d->errs.push_back(e);
    }
    d->items = std::move(r->items);
    d->ms = nowMs() - t0;
    HWND h = r->hwnd;
    workPost<WM_APP_RUNDONE>(h, d.release());
}

static std::vector<uint32_t> runRows(bool alive) { return partSelRows(A.runs, alive); }

static bool runAllUsers(const RunItem& v) { return v.where == RW_ALL_REG || v.where == RW_ALL_DIR; }
// Si può cambiare adesso?
static bool runCanSet(const RunItem& v) { return !v.gone && !v.pkg && (A.elevated || !runAllUsers(v)); }

// Stato di qualche riga cambiato: il conto, la vista se filtra o raggruppa per Stato (con l'ordine fermo resta dov'è)
static void runShowChange() {
    runLiveCount();
    if (A.colFilter.on(RC_STATE) || A.groupCol == RC_STATE) runRebuild(false);
    UI.dirty = true;
}

// Accende (on) o spegne le righe: la riga cambia subito, la scrittura va sul thread e se non riesce la riga
// torna com'era. Le voci di tutti gli utenti senza diritti e le app in pacchetto restano come sono, con un avviso solo:
// quello dei diritti se ci sono tutte e due, perché lì [z]t può farlo
static void runSet(const std::vector<uint32_t>& rows, bool on) {
    std::unique_ptr<RunSet> r(new RunSet{ A.hwnd, {} });
    int denied = 0;
    bool later = false, pkgs = false, policy = false;
    for (uint32_t row : rows) {
        RunItem& v = A.runs[row];
        if (v.gone || v.on == on) continue;
        if (v.pkg) { (runPolicy(v) ? policy : pkgs) = true; continue; }
        // La scrittura di prima non è finita: la riga cambia subito e onRunDone scrive l'ultima richiesta
        if (v.busy) { v.on = on; later = true; continue; }
        if (runAllUsers(v) && !A.elevated) { denied++; continue; }
        r->items.push_back(RunSetOne{ v.id, v.entry, v.src, on });
    }
    if (later) runShowChange();
#ifdef ZF_DEV
    // Senza --avvio-prova le chiavi sono quelle vere: la riga resta com'è
    for (const RunSetOne& it : r->items) {
        RunKey k = runKeyOf(HKEY_CURRENT_USER, kRunSrc[it.src], kRunSrc[it.src].approved);
        if (!devRunKeyOk(k.root, k.path)) { devRefuse(kDevRefusedRun); return; }
    }
#endif
    // Lo scudo come icona dell'avviso (drawNotice), come per i Servizi: il 🛡 nel font del testo è un quadratino
    if (denied) notice(L"App di avvio di tutti gli utenti: servono i diritti di amministratore", false, IC_SHIELD);
    else if (pkgs) notice(L"Le app in pacchetto si cambiano dalle Impostazioni di Windows", false);
    else if (policy) notice(L"Lo stato lo decide un criterio di Windows: non si cambia", false);
    if (r->items.empty()) return;
    std::vector<std::wstring> ids;
    for (const RunSetOne& it : r->items) ids.push_back(it.id);
    if (!workStart<runSetRun>(r)) { workStartFailed(L"Impossibile cambiare le app di avvio"); return; }
    for (const std::wstring& id : ids) {
        auto it = A.runById.find(id);
        if (it == A.runById.end()) continue;
        RunItem& v = A.runs[it->second];
        v.on = on;
        v.busy = true;
    }
    runShowChange();
}

// Spazio: lo stato opposto a quello della riga del cursore, per tutte le righe scelte, così finiscono tutte uguali.
// Il verso lo dà una riga che si può cambiare: se quella del cursore non lo è (di tutti gli utenti, senza diritti; in
// pacchetto) resterebbe com'è, e ogni Spazio chiederebbe lo stesso. Allora è la prima delle scelte
static void runToggle() {
    if (A.part != PART_RUN) return;
    std::vector<uint32_t> rows = runRows(true);
    if (rows.empty()) { partNoRows(); return; }
    uint32_t from = partRef(rows);
    if (!runCanSet(A.runs[from]))
        for (uint32_t r : rows) if (runCanSet(A.runs[r])) { from = r; break; }
    runSet(rows, !A.runs[from].on);
}

static void onRunDone(RunDone* raw) {
    std::unique_ptr<RunDone> d(raw);
    int fail = 0;
    std::wstring failText;
    std::unique_ptr<RunSet> again(new RunSet{ A.hwnd, {} }); // cambiate di nuovo mentre si scriveva
    for (size_t i = 0; i < d->items.size(); i++) {
        auto it = A.runById.find(d->items[i].id);
        RunItem* v = it != A.runById.end() ? &A.runs[it->second] : nullptr;
        // Una lettura partita prima di questo momento può avere lo stato di prima: onRuns non lo prende
        if (v) { v->busy = false; v->wroteGen = workGen(); }
        DWORD e = d->errs[i];
        if (!e) {
            if (v && v->on != d->items[i].on) again->items.push_back(RunSetOne{ v->id, v->entry, v->src, v->on });
            continue;
        }
        if (v) v->on = !d->items[i].on; // non è cambiata: torna com'era
        if (!fail++) {
            const std::wstring& who = v ? v->name : d->items[i].entry;
            failText = e == ERROR_ACCESS_DENIED ? L"Accesso negato a " + who : e == USER_UNKNOWN ? who + L" non cambiata: " + kUserUnknownText : who + L" non cambiata (errore " + std::to_wstring(e) + L")";
        }
    }
    for (const RunSetOne& it : again->items) A.runs[A.runById[it.id]].busy = true;
    if (!again->items.empty()) {
        std::vector<RunSetOne> items = again->items;
        if (!workStart<runSetRun>(again)) {
            workStartFailed(L"Impossibile cambiare le app di avvio");
            for (const RunSetOne& it : items) { RunItem& v = A.runs[A.runById[it.id]]; v.on = !it.on; v.busy = false; } // resta com'è scritta
        }
    }
    A.runSetMs = d->ms;
    A.runSetMax = std::max(A.runSetMax, d->ms);
    if (d->ms > ui::LOG_RUN_SET) hitchLog("app di avvio: scrittura lenta (thread)", (unsigned)d->items.size(), d->ms);
    if (fail) notice(fail == 1 ? failText : std::to_wstring(fail) + L" app di avvio non cambiate (" + failText + L")", false);
    runLiveCount();
    // Filtro e gruppi nelle basi di A sono della parte che si vede: fuori dalle App di avvio la vista la rifà
    // partShow al ritorno
    if (fail && A.part == PART_RUN && (A.colFilter.on(RC_STATE) || A.groupCol == RC_STATE)) runRebuild(false);
    runAsk(); // la lettura dice com'è adesso il registro
    UI.dirty = true;
}

// --- copia -------------------------------------------------------------------------------------------------
// Stato in parole (runText), come nel filtro
static void runCopy() {
    partCopy(runRows(false), kRunColOrder, [&](uint32_t r, int c, std::wstring& s) {
        const RunItem& v = A.runs[r];
        if (c < 0) { s += v.name; return; }
        if (const std::wstring* t = runString(v, c)) { s += *t; return; }
        int len;
        const wchar_t* x = runText(v, c, len);
        s.append(x, (size_t)len);
    });
}
