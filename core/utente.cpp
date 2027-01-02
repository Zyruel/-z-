// [z] — chi sta usando il PC, e la porta dei suoi dati (DESIGN comune §7, «I dati sono di chi sta usando il PC»).
// Con i diritti presi dalla password di un altro account non è l'account del processo: HKEY_CURRENT_USER e %APPDATA%
// del processo sono dell'amministratore.
//
// Lo decide una funzione sola, userWho, e la fonte è la sessione di Windows in cui gira l'app: non chi ha aperto
// Explorer, che può mancare o essere stato riavviato da un altro account. Se Windows non lo dice, non si indovina.
//
// Dopo core/windows.cpp e prima di core/settings.cpp, che legge e scrive i file dei dati passando da qui (DataIo,
// dataOpen, dataDelete). Un programma senza diritti può cambiare quella cartella: mettere una giunzione al suo posto,
// un collegamento al posto di un file. Un processo con i diritti che la seguisse scriverebbe dove quel programma non
// può. Quindi con i diritti si tocca solo ciò che chi sta usando il PC potrebbe già toccare da sé.

#include <sddl.h> // ConvertSidToStringSidW, in advapi32

#define ZF_UTENTE_INCLUDED

// Windows non dice chi sta usando il PC. Il bit 29 è dei codici delle app: nessun errore di Windows è uguale
constexpr DWORD USER_UNKNOWN = 0xE0000001;
// Il percorso passa da un collegamento, o la cartella è stata spostata altrove (ERROR_UNTRUSTED_MOUNT_POINT, che non
// tutte le intestazioni hanno)
constexpr DWORD DATA_ELSEWHERE = 448;

// --- chi è ------------------------------------------------------------------------------------------------
// Per le prove (ZF_DEV, o un programma di prova che definisce ZF_USER_TEST): OTHER, l'account del processo vale come
// quello di un altro; NONE, Windows non risponde; NAME, g_devUserName al posto del nome della sessione; PLAIN, lo stesso
// account come se il processo avesse i diritti. g_devUserWait: Windows risponde dopo tanti millisecondi
#if defined(ZF_DEV) && !defined(ZF_USER_TEST)
#define ZF_USER_TEST
#endif
#ifdef ZF_USER_TEST
enum { DEVU_NO, DEVU_OTHER, DEVU_NONE, DEVU_NAME, DEVU_PLAIN };
static volatile LONG g_devUser = DEVU_NO;
static std::wstring g_devUserName; // si scrivono una volta all'inizio del main, prima dei thread
static DWORD g_devUserWait = 0;
#endif

// "DOMINIO\nome" di chi ha aperto la sessione del processo, vuoto se Windows non lo dice (err: perché, 0 se il nome è
// vuoto). wtsapi32 si carica qui, su un thread
static std::wstring userSession(DWORD& err) {
    err = 0;
    typedef BOOL(WINAPI * PFN_Query)(HANDLE, DWORD, int, LPWSTR*, DWORD*);
    typedef void(WINAPI * PFN_Free)(void*);
#ifdef ZF_USER_TEST
    Sleep(g_devUserWait);
    if (g_devUser == DEVU_NONE) return std::wstring();
    if (g_devUser == DEVU_NAME) return g_devUserName;
#endif
    static HMODULE lib = LoadLibraryExW(L"wtsapi32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    static PFN_Query query = lib ? (PFN_Query)(void*)GetProcAddress(lib, "WTSQuerySessionInformationW") : nullptr;
    static PFN_Free release = lib ? (PFN_Free)(void*)GetProcAddress(lib, "WTSFreeMemory") : nullptr;
    if (!query || !release) { err = ERROR_PROC_NOT_FOUND; return std::wstring(); }
    std::wstring out[2];
    const int what[2] = { 7, 5 }; // WTSDomainName, WTSUserName
    for (int i = 0; i < 2; i++) {
        LPWSTR p = nullptr;
        DWORD n = 0;
        if (!query(nullptr, (DWORD)-1, what[i], &p, &n)) { err = GetLastError(); return std::wstring(); } // -1: la sessione del processo
        if (!p) return std::wstring();
        out[i] = p;
        release(p);
    }
    return out[1].empty() ? std::wstring() : out[0].empty() ? out[1] : out[0] + L"\\" + out[1];
}

// "DOMINIO\nome" dell'account del processo, vuoto se non si sa. Windows lo ricorda dall'accesso: non chiede la rete
static std::wstring userMine() {
    typedef BOOLEAN(WINAPI * PFN_Name)(int, LPWSTR, ULONG*);
    static HMODULE lib = LoadLibraryExW(L"secur32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    static PFN_Name name = lib ? (PFN_Name)(void*)GetProcAddress(lib, "GetUserNameExW") : nullptr;
    wchar_t b[512];
    ULONG n = _countof(b);
    return name && name(2, b, &n) ? std::wstring(b) : std::wstring(); // 2: NameSamCompatible
}

// Perché non si sa chi è, nel registro: una volta, non a ogni domanda
static DWORD userUnknown(const char* why, DWORD err) {
    static void* volatile said = nullptr;
    if (InterlockedExchangePointer(&said, (void*)why) != why) hitchLog(why, err, 0);
    return USER_UNKNOWN;
}

// Chi sta usando il PC: se è l'account del processo (me), se no il suo SID. 0 o USER_UNKNOWN. Su un thread: il SID di
// un account di dominio può chiedere la rete. Con lo stesso nome non si chiede: lontano dal dominio non si troverebbe,
// e chi usa l'app senza i diritti non avrebbe i propri dati
static DWORD userWho(std::vector<BYTE>& sid, bool& me) {
    DWORD err;
    const std::wstring name = userSession(err);
    me = !name.empty() && !_wcsicmp(name.c_str(), userMine().c_str());
#ifdef ZF_USER_TEST
    if (g_devUser == DEVU_OTHER) me = false;
#endif
    if (me) return 0;
    if (name.empty()) return userUnknown("utente della sessione: nessun nome", err);
    sid.resize(SECURITY_MAX_SID_SIZE);
    wchar_t dom[256];
    DWORD n = (DWORD)sid.size(), dn = _countof(dom);
    SID_NAME_USE use;
    if (!LookupAccountNameW(nullptr, name.c_str(), sid.data(), &n, dom, &dn, &use))
        return userUnknown("utente della sessione: nome non risolto", GetLastError());
    HANDLE tok = nullptr;
    union { TOKEN_USER u; BYTE b[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]; } mine;
    bool got = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok) && GetTokenInformation(tok, TokenUser, &mine, sizeof(mine), &n);
    err = got ? 0 : GetLastError();
    if (tok) CloseHandle(tok);
    if (!got) return userUnknown("utente del processo non letto", err);
    me = EqualSid(mine.u.User.Sid, sid.data()) != 0;
#ifdef ZF_USER_TEST
    if (g_devUser == DEVU_OTHER) me = false;
#endif
    return 0;
}

// Le variabili del sistema soltanto: con un token nullo Windows non mette quelle di nessun utente
static std::wstring userExpandSystem(const std::wstring& s) {
    typedef BOOL(WINAPI * PFN_Expand)(HANDLE, LPCWSTR, LPWSTR, DWORD);
    static HMODULE lib = LoadLibraryExW(L"userenv.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    static PFN_Expand expand = lib ? (PFN_Expand)(void*)GetProcAddress(lib, "ExpandEnvironmentStringsForUserW") : nullptr;
    std::vector<wchar_t> b(32768); // il massimo di una variabile
    return expand && expand(nullptr, s.c_str(), b.data(), (DWORD)b.size()) ? std::wstring(b.data()) : s;
}

// --- dove sono i suoi dati ----------------------------------------------------------------------------------
// Una volta per processo (chi ha aperto la sessione non cambia): un utente non riconosciuto all'inizio resta tale, se
// no si scriverebbero i predefiniti su un file mai letto
struct DataUser {
    bool me = false;        // è l'account del processo: %APPDATA% e HKEY_CURRENT_USER sono i suoi
    DWORD err = 0;          // i suoi file non si leggono né si scrivono, e perché. Mai «non c'è»: un file assente è una risposta
    HANDLE plain = nullptr; // me, con i diritti: il token senza, con cui si toccano i file
    std::wstring sid;       // di un altro: la sua chiave in HKEY_USERS; vuoto se non si sa chi è
    std::wstring profile;   // di un altro: la cartella del suo profilo, il percorso vero. I dati: AppData\Roaming\<ZF_ID>
};

// Il percorso vero di un file o di una cartella aperti, senza "\\?\"; "" se Windows non lo dice
static std::wstring dataRealPath(HANDLE h) {
    std::wstring b(MAX_PATH, L'\0');
    for (int i = 0; i < 2; i++) {
        DWORD n = GetFinalPathNameByHandleW(h, &b[0], (DWORD)b.size(), FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
        if (!n) return std::wstring();
        if (n < b.size()) {
            b.resize(n);
            if (!b.compare(0, 8, L"\\\\?\\UNC\\")) return L"\\\\" + b.substr(8);
            return !b.compare(0, 4, L"\\\\?\\") ? b.substr(4) : b;
        }
        b.resize(n); // troppo corto: n conta anche lo zero
    }
    return std::wstring();
}
static bool dataSamePath(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), (int)a.size(), b.c_str(), (int)b.size(), TRUE) == CSTR_EQUAL;
}

// Ciò che si è aperto è proprio quel file, o quella cartella: non un collegamento, né un file che ha anche altri nomi
// (collegamenti fisici) e può essere di altri: letto con i diritti, le sue righe finirebbero in un file di chi usa il PC.
// Si apre sempre con FILE_FLAG_OPEN_REPARSE_POINT: seguirlo per poi rifiutarlo sarebbe già andare dove porta, anche in rete
static bool dataIsThat(HANDLE h, const std::wstring& path) {
    BY_HANDLE_FILE_INFORMATION bi;
    return GetFileInformationByHandle(h, &bi) && !(bi.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && bi.nNumberOfLinks == 1 &&
           dataSamePath(dataRealPath(h), path);
}

// Il token di questo processo senza i diritti: gli amministratori valgono solo per negare, niente privilegi, integrità
// media. Con lui un thread apre un file come lo aprirebbe un programma qualsiasi di chi usa il PC: un collegamento messo
// al posto della cartella porta solo dove quel programma può già scrivere. Quello che Windows tiene accanto
// (TokenLinkedToken) non va: senza il privilegio del sistema si può solo leggere
static DWORD dataPlainMake(HANDLE& out) {
    HANDLE tok = nullptr, cut = nullptr, imp = nullptr;
    PSID medium = nullptr;
    union { TOKEN_USER u; BYTE b[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]; } who;
    DWORD n = 0;
    bool ok = OpenProcessToken(GetCurrentProcess(), TOKEN_DUPLICATE | TOKEN_QUERY | TOKEN_ADJUST_DEFAULT | TOKEN_ASSIGN_PRIMARY, &tok) &&
              GetTokenInformation(tok, TokenUser, &who, sizeof(who), &n) &&
              CreateRestrictedToken(tok, DISABLE_MAX_PRIVILEGE | LUA_TOKEN, 0, nullptr, 0, nullptr, 0, nullptr, &cut) &&
              DuplicateTokenEx(cut, TOKEN_QUERY | TOKEN_IMPERSONATE | TOKEN_ADJUST_DEFAULT, nullptr, SecurityImpersonation, TokenImpersonation, &imp) &&
              ConvertStringSidToSidW(L"S-1-16-8192", &medium);
    if (ok) {
        TOKEN_OWNER own = { who.u.User.Sid }; // un file nuovo è suo, non degli amministratori
        TOKEN_MANDATORY_LABEL level = { { medium, SE_GROUP_INTEGRITY } };
        ok = SetTokenInformation(imp, TokenOwner, &own, sizeof(own)) &&
             SetTokenInformation(imp, TokenIntegrityLevel, &level, sizeof(level) + GetLengthSid(medium));
    }
    DWORD err = ok ? 0 : GetLastError();
    if (medium) LocalFree(medium);
    if (tok) CloseHandle(tok);
    if (cut) CloseHandle(cut);
    if (ok) out = imp;
    else if (imp) CloseHandle(imp);
    return ok || err ? err : ERROR_GEN_FAILURE;
}
// I diritti di questo processo sono stati chiesti a Windows (UAC)? Se l'utente li ha sempre, non c'è un programma senza
static bool dataElevated(DWORD& err) {
#ifdef ZF_USER_TEST
    if (g_devUser == DEVU_PLAIN) { err = 0; return true; }
#endif
    HANDLE tok = nullptr;
    TOKEN_ELEVATION_TYPE type = TokenElevationTypeDefault;
    DWORD n = 0;
    bool ok = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok) && GetTokenInformation(tok, TokenElevationType, &type, sizeof(type), &n);
    err = ok ? 0 : GetLastError();
    if (tok) CloseHandle(tok);
    return ok && type == TokenElevationTypeFull;
}

// La AppData di un altro account. Il profilo lo dice HKEY_LOCAL_MACHINE, che solo un amministratore cambia, e da lì in
// giù nessun collegamento (dataOpen): le sue variabili e il suo registro li cambia qualunque suo programma, e
// manderebbero un processo con i diritti a scrivere altrove. Se dicono che AppData è in un altro posto i suoi dati non
// sono qui, e non si leggono né si scrivono
static DWORD dataOtherProfile(const std::wstring& sid, std::wstring& out) {
    wchar_t b[1024];
    DWORD n = sizeof(b);
    DWORD e = (DWORD)RegGetValueW(HKEY_LOCAL_MACHINE, (L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\ProfileList\\" + sid).c_str(),
                                  L"ProfileImagePath", RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ | RRF_NOEXPAND, nullptr, b, &n);
    if (e) return e;
    std::wstring profile = b;
    if (profile.find(L'%') != std::wstring::npos) profile = userExpandSystem(profile);
    n = sizeof(b);
    if (!RegGetValueW(HKEY_USERS, (sid + L"\\Volatile Environment").c_str(), L"APPDATA", RRF_RT_REG_SZ, nullptr, b, &n) &&
        !dataSamePath(b, profile + L"\\AppData\\Roaming")) return DATA_ELSEWHERE;
    HANDLE h = CreateFileW(profile.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError();
    out = dataRealPath(h);
    e = out.empty() ? GetLastError() : 0;
    CloseHandle(h);
    return out.empty() && !e ? ERROR_GEN_FAILURE : e;
}

static void* volatile g_dataUser = nullptr; // const DataUser*, appena si sa
static const DataUser* dataUserMake() {
    const double t0 = nowMs();
    DataUser* u = new DataUser; // vive quanto il processo
    std::vector<BYTE> sid;
    u->err = userWho(sid, u->me);
    if (!u->err && u->me) {
        if (dataElevated(u->err)) u->err = dataPlainMake(u->plain);
        if (u->err) hitchLog("dati dell'utente: niente token senza diritti", u->err, 0);
    } else if (!u->err) {
        LPWSTR s = nullptr;
        if (ConvertSidToStringSidW(sid.data(), &s)) {
            u->sid = s;
            LocalFree(s);
            u->err = dataOtherProfile(u->sid, u->profile);
        } else u->err = GetLastError();
        hitchLog(u->err ? "dati dell'utente: di un altro account, non trovati" : "dati dell'utente: di un altro account", u->err, 0);
    }
    if (u->err == ERROR_FILE_NOT_FOUND || u->err == ERROR_PATH_NOT_FOUND) u->err = USER_UNKNOWN; // «non c'è» vale per un file
    if (double ms = nowMs() - t0; ms > ui::LOG_MSG) hitchLog("dati dell'utente: chi sta usando il PC", u->err, ms);
    InterlockedExchangePointer(&g_dataUser, u);
    return u;
}
// Di chi sono i dati. Su un thread: la prima volta chiede a Windows (circa 3 ms; con un dominio lontano anche secondi)
static const DataUser& dataUser() {
    static const DataUser* u = dataUserMake();
    return *u;
}
// Lo stesso senza aspettare, per il thread dell'interfaccia: nullptr finché non si sa
static const DataUser* dataUserNow() { return (const DataUser*)InterlockedCompareExchangePointer(&g_dataUser, nullptr, nullptr); }
// Lo si chiede subito, in parallelo con il resto dell'avvio (themeStart): aspettare la prima lettura lo metterebbe in
// fila. Le due DLL in più (wtsapi32, secur32) le carica questo thread: il primo frame misurato non cambia
static DWORD WINAPI dataUserThread(void*) { dataUser(); return 0; }
static void dataUserStart() {
    HANDLE h = CreateThread(nullptr, 0, dataUserThread, nullptr, 0, nullptr);
    if (h) CloseHandle(h); // se non parte, lo chiede il primo che legge un file
}
// Alla chiusura, sul thread dell'interfaccia: un dominio lontano non la tiene ferma oltre DATA_WHO_WAIT. false: non si sa
// ancora, e niente si può salvare
static bool dataUserExit() {
    if (dataUserNow()) return true;
    dataUserStart();
    static volatile LONGLONG until = 0; // una per processo: la finestra e il main possono chiederlo tutti e due
    InterlockedCompareExchange64(&until, (LONGLONG)GetTickCount64() + ui::DATA_WHO_WAIT, 0);
    while (!dataUserNow() && (LONGLONG)GetTickCount64() < InterlockedCompareExchange64(&until, 0, 0)) Sleep(ui::UPD_EXIT_POLL);
    return dataUserNow() != nullptr;
}

// %APPDATA%\<ZF_ID>\name di chi sta usando il PC (in [z]f z-f, o z-f-dev per la build di prova); "" se non si può usare,
// e allora dataUser().err dice perché (0: manca la variabile). Su un thread, come dataUser. Solo il nome: il file si apre
// dentro un DataIo
static std::wstring zfDataPath(const wchar_t* name) {
    const DataUser& u = dataUser();
    if (u.err) return L"";
    if (!u.me) return u.profile + L"\\AppData\\Roaming\\" ZF_ID L"\\" + name;
    wchar_t buf[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    if (!n || n >= MAX_PATH) return L"";
    return std::wstring(buf) + L"\\" ZF_ID L"\\" + name;
}

// --- la porta ------------------------------------------------------------------------------------------------
// Un file vuoto che sparisce da sé, aperto nella cartella: con dentro qualcosa che nessuno può togliere, Windows non la
// lascia diventare una giunzione. Tenerla aperta non basta: se è vuota lo diventa sul posto
static std::wstring dataGuardBase(const std::wstring& dir) { return dir + L"\\" ZF_ID L"-guardia"; } // poi .<pid>-<n>.tmp
static HANDLE dataDirGuard(const std::wstring& dir, DWORD& err) {
    static volatile LONG seq = 0;
    std::wstring p;
    HANDLE h = INVALID_HANDLE_VALUE;
    err = ERROR_FILE_EXISTS;
    // Se il PC si spegne adesso il file resta (lo toglie saveTmpSweep, core/settings.cpp): col suo nome già preso, il numero dopo
    for (int t = 0; t < ui::SAVE_TRIES && err == ERROR_FILE_EXISTS; t++) {
        p = dataGuardBase(dir) + L"." + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(InterlockedIncrement(&seq)) + L".tmp";
        h = CreateFileW(p.c_str(), GENERIC_WRITE | DELETE, 0, nullptr, CREATE_NEW,
                        FILE_ATTRIBUTE_TEMPORARY | FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        err = h == INVALID_HANDLE_VALUE ? GetLastError() : 0;
    }
    if (err || dataIsThat(h, p)) return h;
    CloseHandle(h);
    err = DATA_ELSEWHERE;
    return INVALID_HANDLE_VALUE;
}

// La cartella dei dati di un altro account, aperta e proprio quella: un passo alla volta dal profilo, ognuno aperto
// prima di passare al successivo, così nessun collegamento si segue. Finché resta aperta nessuno la sposta, né quelle
// sopra. make: si crea se manca
static HANDLE dataDirHold(const std::wstring& profile, bool make, DWORD& err) {
    std::wstring dir = profile;
    HANDLE h = INVALID_HANDLE_VALUE;
    auto open = [&dir](DWORD& e) {
        HANDLE d = CreateFileW(dir.c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                               FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        e = d == INVALID_HANDLE_VALUE ? GetLastError() : dataIsThat(d, dir) ? 0 : DATA_ELSEWHERE;
        return d;
    };
    for (const wchar_t* step : { L"\\AppData", L"\\Roaming", L"\\" ZF_ID }) {
        dir += step;
        HANDLE in = open(err);
        // Si crea solo se manca: la guardia scrive nella cartella sopra, e chi ha già la sua non deve dipendere da quella.
        // Serve perché quella sopra, vuota, potrebbe diventare una giunzione proprio adesso
        if (make && err == ERROR_FILE_NOT_FOUND && !wcscmp(step, L"\\" ZF_ID)) {
            HANDLE guard = dataDirGuard(dir.substr(0, dir.size() - wcslen(step)), err);
            if (!err && !CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) err = GetLastError();
            if (guard != INVALID_HANDLE_VALUE) CloseHandle(guard);
            if (!err) in = open(err);
        }
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        h = in;
        if (err) break;
    }
    if (err && h != INVALID_HANDLE_VALUE) { CloseHandle(h); h = INVALID_HANDLE_VALUE; }
    return h;
}

static thread_local int t_dataPlain = 0; // quanti DataIo aperti su questo thread ne hanno lasciato i diritti

// Chi tocca la cartella dei dati lo fa dentro uno di questi, su un thread e per il tempo di un file: con i diritti il
// thread li lascia (stesso account) o la cartella si controlla e si tiene ferma (un altro account). err: non si tocca
// niente, e perché. Lasciandolo GetLastError resta quello di prima
enum DataDo {
    DATA_READ,   // aprire per leggere: il file lo controlla dataOpen
    DATA_REMOVE, // anche cancellare
    DATA_WRITE   // anche scrivere e rinominare: la cartella si crea se manca
};
struct DataIo {
    DWORD err = 0;
    HANDLE hold = INVALID_HANDLE_VALUE, guard = INVALID_HANDLE_VALUE;
    bool plain = false;
    explicit DataIo(DataDo what) {
        const DataUser& u = dataUser();
        const std::wstring dir = zfDataPath(L"");
        if (dir.empty()) { err = u.err ? u.err : ERROR_PATH_NOT_FOUND; return; }
        if (u.plain) {
            if (!SetThreadToken(nullptr, u.plain)) { err = GetLastError(); return; }
            plain = true;
            t_dataPlain++;
        }
        if (u.me) {
            if (what == DATA_WRITE) CreateDirectoryW(dir.c_str(), nullptr); // se non riesce lo dice il file
            return;
        }
        hold = dataDirHold(u.profile, what == DATA_WRITE, err);
        if (!err && what != DATA_READ) guard = dataDirGuard(dir.substr(0, dir.size() - 1), err); // senza la barra finale
    }
    ~DataIo() {
        DWORD e = GetLastError();
        if (guard != INVALID_HANDLE_VALUE) CloseHandle(guard);
        if (hold != INVALID_HANDLE_VALUE) CloseHandle(hold);
        // Un thread che resta senza diritti fallirebbe altrove senza dirlo: non succede, ma non si va avanti così
        if (plain && !--t_dataPlain && !SetThreadToken(nullptr, nullptr)) TerminateProcess(GetCurrentProcess(), 1);
        SetLastError(e);
    }
    DataIo(const DataIo&) = delete;
    DataIo& operator=(const DataIo&) = delete;
};

// Apre un file della cartella dei dati, dentro un DataIo: OPEN_EXISTING, o CREATE_ALWAYS. Di un altro account dev'essere
// proprio quel file, senza passare da un collegamento (se no DATA_ELSEWHERE), e uno nuovo nasce nuovo: aprire e vuotare
// quello che c'è potrebbe vuotare il file a cui porta un collegamento
static HANDLE dataOpen(const std::wstring& path, DWORD access, DWORD share, DWORD how) {
    if (dataUser().me) return CreateFileW(path.c_str(), access, share, nullptr, how, FILE_ATTRIBUTE_NORMAL, nullptr);
    const bool fresh = how == CREATE_ALWAYS;
    if (fresh) DeleteFileW(path.c_str()); // di un collegamento toglie il collegamento
    HANDLE h = CreateFileW(path.c_str(), access, share, nullptr, fresh ? CREATE_NEW : how,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (h == INVALID_HANDLE_VALUE || dataIsThat(h, path)) return h;
    CloseHandle(h);
    if (fresh) DeleteFileW(path.c_str()); // vuoto, appena nato nel posto sbagliato
    SetLastError(DATA_ELSEWHERE);
    return INVALID_HANDLE_VALUE;
}

// Toglie un file della cartella dei dati, su un thread. false se non c'era o non si è tolto
[[maybe_unused]] static bool dataDelete(const wchar_t* name) {
    DataIo io(DATA_REMOVE);
    if (io.err) { SetLastError(io.err); return false; }
    return DeleteFileW(zfDataPath(name).c_str()) != 0;
}
