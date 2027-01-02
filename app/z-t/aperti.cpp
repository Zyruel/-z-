// [z]t — i file aperti (DESIGN §6): chi tiene aperto un file o una cartella (un percorso nel filtro, o un
// file trascinato sulla finestra, che lo scrive lì) e quali file tiene aperti un processo (la sezione del
// pannello di dettaglio, letta con il dettaglio). Tutte le letture stanno su un thread: le misure sono in
// ARCHITETTURA, "File aperti".

#include <restartmanager.h> // solo tipi: rstrtmgr.dll si carica sul thread, alla prima ricerca (holdRestartManager)

// --- gli handle del sistema, sul thread ------------------------------------------------------------------
// SYSTEM_HANDLE_INFORMATION_EX e le sue voci, come le descrive phnt (winternl.h non le ha)
struct NtHandle { PVOID obj; ULONG_PTR pid, value; ULONG access; USHORT backTrace, type; ULONG attrs, reserved; };
struct NtHandles { ULONG_PTR count, reserved; NtHandle h[1]; };
static const ULONG NT_HANDLES_EX = 64;

// Tutti gli handle del sistema (130.000, 8 MB: 6–8 ms) e il numero del tipo File, che cambia tra le versioni
// di Windows: lo dice un handle di file nostro, aperto mentre si legge l'elenco. Falso se Windows non risponde
static const NtHandles* openHandles(std::vector<BYTE>& buf, USHORT& fileType) {
    PFN_NtQSI nt = (PFN_NtQSI)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
    wchar_t self[MAX_PATH];
    DWORD sl = GetModuleFileNameW(nullptr, self, MAX_PATH);
    if (!nt || !sl || sl >= MAX_PATH) return nullptr;
    HANDLE mine = CreateFileW(self, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (mine == INVALID_HANDLE_VALUE) return nullptr;
    buf.resize(ui::OPEN_HANDLES_BUF);
    LONG st;
    ULONG need = 0;
    while ((st = nt(NT_HANDLES_EX, buf.data(), (ULONG)buf.size(), &need)) == NT_LENGTH_MISMATCH && buf.size() < ui::OPEN_HANDLES_MAX)
        buf.resize(std::max<size_t>((size_t)need + (1u << 20), buf.size() * 2)); // tra le due letture ne nascono altri
    const NtHandles* hs = st >= 0 ? (const NtHandles*)buf.data() : nullptr;
    fileType = 0xFFFF;
    DWORD me = GetCurrentProcessId();
    for (ULONG_PTR i = 0; hs && i < hs->count; i++)
        if (hs->h[i].pid == me && hs->h[i].value == (ULONG_PTR)mine) { fileType = hs->h[i].type; break; }
    CloseHandle(mine);
    return fileType != 0xFFFF ? hs : nullptr;
}

// I file su disco che il processo tiene aperti, in ordine e una volta sola (i nomi da nomi.cpp). denied: il
// processo non si apre per copiare i suoi handle (di un altro utente, o protetto: senza diritti la maggior
// parte di quelli di sistema); unread: non si sa (il processo è finito, o Windows non dà l'elenco degli
// handle); missing: di qualche file il nome non è arrivato (nomi.cpp)
static void openFilesOf(DWORD pid, uint64_t created, std::vector<std::wstring>& out, bool& denied, bool& unread, bool& missing) {
    HANDLE proc = actOpenId(pid, created, PROCESS_DUP_HANDLE);
    if (!proc) {
        denied = GetLastError() == ERROR_ACCESS_DENIED;
        unread = !denied;
        return;
    }
    NameTurn turn;
    std::vector<BYTE> buf;
    USHORT fileType;
    if (const NtHandles* hs = openHandles(buf, fileType)) {
        auto j = std::make_shared<NameJob>();
        for (ULONG_PTR i = 0; i < hs->count; i++) {
            const NtHandle& h = hs->h[i];
            if (h.pid == pid && h.type == fileType) j->items.push_back({ proc, h.pid, h.value });
        }
        if (nameResolve(j)) { out = std::move(j->paths); missing = j->skipped; }
        else unread = true;
    } else {
        unread = true;
    }
    DWORD code = STILL_ACTIVE;
    if (GetExitCodeProcess(proc, &code) && code != STILL_ACTIVE) { out.clear(); missing = false; unread = true; } // finito mentre si leggeva: l'elenco è a metà
    CloseHandle(proc);
    std::sort(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
    out.erase(std::unique(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return !_wcsicmp(a.c_str(), b.c_str()); }), out.end());
}

// --- chi tiene aperto un percorso, sul thread ----------------------------------------------------------------
// Tre strade, misurate (ARCHITETTURA): il Restart Manager per un file (40–100 ms, vede anche i processi
// degli altri utenti); per una cartella (errore 5), un percorso oltre 260 caratteri (errore 29) e le DLL di
// sistema (errore 6), dove non risponde, l'exe e i moduli dei processi e gli handle di file. L'exe si sa di tutti;
// moduli e handle solo dei processi che si aprono: senza diritti quelli dell'utente. In rete si fanno tutte e tre
struct HoldReq { HWND hwnd; uint64_t gen; std::wstring path; DWORD minMs; NameStop stop; }; // minMs: l'anello fa almeno un giro
struct HoldRes {
    uint64_t gen = 0;
    std::vector<uint64_t> keys;  // PID e ora di avvio (procKey): un PID riusato durante la ricerca non entra
    int state = HOLD_DONE;       // HOLD_DONE, HOLD_MISSING, HOLD_FAR o HOLD_FAILED (gli elenchi di Windows non si leggono)
    uint8_t doubt = 0;           // HD_*: perché, senza trovare nessuno, non si può dire «nessuno»
    std::wstring unreached;      // HOLD_FAR: che cosa non si raggiunge
    DWORD startErr = 0;          // la domanda dei nomi non è partita (thread o evento non creati)
    double at = 0;               // quando è finita (nowMs): una lettura dei processi di dopo li ha tutti
    double ms = 0;
};
ZF_WORK(WM_APP_HOLD, HoldRes)

// Che cosa si cerca: il percorso scritto, intero, e come Windows chiama quel file negli handle (dos) e nei moduli (nt)
struct HoldTarget {
    std::wstring path, dos, nt;
    bool folder = false; // vale anche ciò che sta sotto
    bool sure = true;    // dos e nt li ha dati Windows; se no un altro nome dello stesso file può sfuggire
    bool net() const { return pathNet(dos.empty() ? path : dos); }
};
static bool holdHit(const HoldTarget& t, const std::wstring& p) {
    return pathHit(p, t.dos, t.folder) || pathHit(p, t.nt, t.folder) || pathHit(p, t.path, t.folder);
}

// La frase di quando non si trova nessuno. Senza riserve solo se si è guardato tutto; se no dice che cosa manca
static std::wstring holdNobodyText(uint8_t doubt) {
    const bool net = (doubt & HD_NET) != 0;
    std::wstring s = doubt & HD_PROCS ? (net ? L"Nessuno su questo PC tra i processi che Windows lascia leggere" : L"Nessuno tra i processi che Windows lascia leggere")
                   : doubt & ~HD_NET  ? (net ? L"Nessuno trovato su questo PC" : L"Nessuno trovato")
                                      : (net ? L"Nessun processo di questo PC lo tiene aperto" : L"Nessun processo lo tiene aperto");
    if (doubt & HD_FILES) s += L", ma qualche file non risponde";
    else if (doubt & HD_PATH) s += L", ma Windows non apre il percorso";
    else if (doubt & HD_ALIAS) s += L", ma qualcuno usa un altro nome del server";
    return s;
}

// Il Restart Manager, caricato qui al primo uso (come version.dll per il dettaglio): niente DLL all'avvio.
// Falso se non risponde (allora si cerca nei moduli e negli handle)
static bool holdRestartManager(const std::wstring& path, std::vector<uint64_t>& keys) {
    typedef DWORD(WINAPI * PFN_Start)(DWORD*, DWORD, WCHAR*);
    typedef DWORD(WINAPI * PFN_Reg)(DWORD, UINT, LPCWSTR*, UINT, RM_UNIQUE_PROCESS*, UINT, LPCWSTR*);
    typedef DWORD(WINAPI * PFN_List)(DWORD, UINT*, UINT*, RM_PROCESS_INFO*, DWORD*);
    typedef DWORD(WINAPI * PFN_End)(DWORD);
    static HMODULE rm = LoadLibraryExW(L"rstrtmgr.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!rm) return false;
    PFN_Start start = (PFN_Start)GetProcAddress(rm, "RmStartSession");
    PFN_Reg reg = (PFN_Reg)GetProcAddress(rm, "RmRegisterResources");
    PFN_List list = (PFN_List)GetProcAddress(rm, "RmGetList");
    PFN_End end = (PFN_End)GetProcAddress(rm, "RmEndSession");
    if (!start || !reg || !list || !end) return false;
    DWORD sess;
    WCHAR skey[CCH_RM_SESSION_KEY + 1] = {};
    if (start(&sess, 0, skey) != ERROR_SUCCESS) return false;
    LPCWSTR files[] = { path.c_str() };
    DWORD e = reg(sess, 1, files, 0, nullptr, 0, nullptr);
    std::vector<RM_PROCESS_INFO> info;
    UINT need = 0, have = 0;
    DWORD reasons = 0;
    if (e == ERROR_SUCCESS) {
        e = list(sess, &need, &have, nullptr, &reasons);
        for (int tries = 0; e == ERROR_MORE_DATA && tries < 3; tries++) { // tra le due domande ne possono arrivare altri
            info.resize(need);
            have = need;
            e = list(sess, &need, &have, info.data(), &reasons);
        }
    }
    end(sess);
    if (e != ERROR_SUCCESS) return false;
    for (UINT i = 0; i < have && i < info.size(); i++) {
        const FILETIME& c = info[i].Process.ProcessStartTime;
        keys.push_back(procKey(info[i].Process.dwProcessId, ((uint64_t)c.dwHighDateTime << 32) | c.dwLowDateTime));
    }
    return true;
}

// La chiave di un processo aperto (PID e ora di avvio), come quella della lettura al secondo
static bool holdKeyOf(HANDLE h, DWORD pid, uint64_t& key) {
    FILETIME c, e, k, u;
    if (!GetProcessTimes(h, &c, &e, &k, &u)) return false;
    key = procKey(pid, ((uint64_t)c.dwHighDateTime << 32) | c.dwLowDateTime);
    return true;
}

// Gli handle di file che sono il percorso, o stanno sotto di lui se è una cartella. known: i processi già trovati
static void holdHandles(const HoldTarget& t, const std::unordered_set<ULONG_PTR>& known, const NameStop& stop, HoldRes& res) {
    NameTurn turn; // l'elenco si legge nel proprio turno: aspettandolo invecchierebbe
    if (stop->on) return;
    std::vector<BYTE> buf;
    USHORT fileType;
    const NtHandles* hs = openHandles(buf, fileType);
    if (!hs) { res.state = HOLD_FAILED; return; }
    std::unordered_map<ULONG_PTR, HANDLE> procs;
    auto j = std::make_shared<NameJob>();
    j->match = t.dos;
    j->matchNt = t.nt;
    j->folder = t.folder;
    j->stop = stop;
    for (ULONG_PTR i = 0; i < hs->count; i++) {
        const NtHandle& h = hs->h[i];
        if (h.type != fileType || known.count(h.pid)) continue;
        auto it = procs.find(h.pid);
        if (it == procs.end()) {
            HANDLE ph = OpenProcess(PROCESS_DUP_HANDLE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)h.pid);
            if (!ph && GetLastError() != ERROR_INVALID_PARAMETER) res.doubt |= HD_PROCS; // quell'errore: è finito
            it = procs.emplace(h.pid, ph).first;
        }
        if (it->second) j->items.push_back({ it->second, h.pid, h.value });
    }
    if (!nameResolve(j)) { res.state = HOLD_FAILED; res.startErr = GetLastError(); }
    else {
        if (j->skipped) res.doubt |= HD_FILES;
        if (j->alias) res.doubt |= HD_ALIAS;
        uint64_t key;
        for (ULONG_PTR pid : j->found)
            if (holdKeyOf(procs[pid], (DWORD)pid, key)) res.keys.push_back(key);
    }
    for (auto& q : procs)
        if (q.second) CloseHandle(q.second);
}

// Un exe o una DLL caricati con un nome corto ("PROGRA~1") hanno quello anche qui: il nome intero lo dà il file
static const std::wstring& holdLongNt(const std::wstring& p, std::unordered_map<std::wstring, std::wstring>& seen) {
    if (p.find(L'~') == std::wstring::npos || pathNet(p)) return p;
    auto it = seen.find(p);
    if (it != seen.end()) return it->second;
    std::wstring full;
    HANDLE f = CreateFileW((L"\\\\?\\GLOBALROOT" + p).c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) { full = finalPath(f, VOLUME_NAME_NT); CloseHandle(f); }
    return seen.emplace(p, full.empty() ? p : full).first->second;
}

// Il percorso di un modulo: quello del file caricato, come lo dà il sistema (una sola domanda per modulo, 4 µs, e
// uguale per subst e giunzioni); se non lo dà, il nome con cui è stato caricato
static std::wstring holdModuleName(HANDLE h, HMODULE m) {
    wchar_t p[ui::OPEN_PATH_MAX];
    DWORD n = K32GetMappedFileNameW(h, m, p, ui::OPEN_PATH_MAX);
    if (n && n < ui::OPEN_PATH_MAX - 1) return pathOfNt(std::wstring(p, n));
    std::vector<wchar_t> big(ui::PATH_MAX_W);
    n = K32GetModuleFileNameExW(h, m, big.data(), (DWORD)big.size());
    return pathPlain(big.data(), n);
}

// I processi che hanno l'exe o un modulo nel percorso. L'exe si sa di ogni processo, senza aprirlo; i moduli solo di
// quelli che si aprono
static void holdModules(const HoldTarget& t, std::unordered_set<ULONG_PTR>& known, const NameStop& stop, HoldRes& res) {
    std::vector<BYTE> buf;
    PFN_NtQSI nt = nullptr;
    if (!ntProcsRead(buf, nt)) { res.state = HOLD_FAILED; return; }
    std::unordered_map<std::wstring, std::wstring> longs;
    std::vector<HMODULE> mods(1024);
    ntProcsEach(buf, [&](const NtProc& e) {
        const DWORD pid = (DWORD)(ULONG_PTR)e.UniqueProcessId;
        if (stop->on || pid <= 4) return; // 0 e 4: il sistema, senza moduli
        std::wstring exe;
        bool hit = false, told = ntExePath(nt, pid, exe);
        if (told && exe.empty()) return; // Registry, MemCompression: niente exe né moduli
        hit = told && holdHit(t, holdLongNt(pathOfNt(exe), longs));
        if (!hit) {
            HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
            if (!h) { if (GetLastError() != ERROR_INVALID_PARAMETER) res.doubt |= HD_PROCS; return; } // quell'errore: è finito
            DWORD need = 0;
            bool ok = false;
            for (int tries = 0; tries < 3; tries++) { // più moduli del posto, o caricati tra le due domande
                ok = K32EnumProcessModulesEx(h, mods.data(), (DWORD)(mods.size() * sizeof(HMODULE)), &need, LIST_MODULES_ALL) != 0;
                if (!ok || need <= mods.size() * sizeof(HMODULE)) break;
                mods.resize(need / sizeof(HMODULE) + 64);
                ok = false;
            }
            const DWORD count = ok ? need / sizeof(HMODULE) : 0;
            for (DWORD i = 0; !hit && i < count; i++) {
                const std::wstring m = holdModuleName(h, mods[i]);
                if (m.empty()) ok = false; // un nome che non arriva: può essere quello cercato
                else hit = holdHit(t, holdLongNt(m, longs));
            }
            DWORD code = STILL_ACTIVE;
            if (!hit && !ok && (!GetExitCodeProcess(h, &code) || code == STILL_ACTIVE)) res.doubt |= HD_PROCS;
            CloseHandle(h);
        }
        if (!hit) return;
        known.insert(pid);
        res.keys.push_back(procKey(pid, (uint64_t)e.CreateTime.QuadPart));
    });
}

static std::wstring holdParent(const std::wstring& p) { // vuoto: p è già una radice ("C:\", "\\server\condivisione")
    size_t root = 3;
    if (pathNet(p)) {
        root = p.find(L'\\', 2);
        if (root != std::wstring::npos) root = p.find(L'\\', root + 1);
        if (root == std::wstring::npos) return std::wstring();
    }
    if (p.size() <= root) return std::wstring();
    size_t cut = p.find_last_of(L'\\');
    return p.substr(0, std::max(cut, pathNet(p) ? root : (size_t)3));
}

// Aprire con l'accesso 0 riesce anche su un file aperto da un altro senza condivisione
static HANDLE holdOpen(const std::wstring& p) {
#ifdef ZF_DEV
    if (devOpen(DEVO_PATH)) { SetLastError(ERROR_ACCESS_DENIED); return INVALID_HANDLE_VALUE; }
#endif
    return CreateFileW(pathLong(p).c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                       FILE_FLAG_BACKUP_SEMANTICS, nullptr); // BACKUP_SEMANTICS: anche una cartella
}

// Gli errori di un percorso che non c'è; l'unità o il server irraggiungibili danno gli stessi (3), o altri
static bool holdErrMissing(DWORD e) { return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND || e == ERROR_INVALID_NAME || e == ERROR_DIRECTORY; }
// Gli errori di qualcosa che c'è ma non si lascia leggere (pagefile.sys, la cartella di un altro utente)
static bool holdErrThere(DWORD e) { return e == ERROR_ACCESS_DENIED || e == ERROR_SHARING_VIOLATION || e == ERROR_LOCK_VIOLATION || e == ERROR_CANT_ACCESS_FILE; }

// Il percorso c'è, non c'è, o non si sa perché l'unità, il server o la destinazione di un collegamento non si raggiunge
// (HOLD_DONE, HOLD_MISSING, HOLD_FAR). Il percorso come lo dà Windows dagli handle: un'unità di rete mappata ("Z:\" →
// "\\server\…"), una di subst, una giunzione o un nome corto scritti dall'utente non coinciderebbero
static int holdFind(const std::wstring& written, HoldTarget& t, std::wstring& unreached) {
    DWORD n = GetFullPathNameW(written.c_str(), 0, nullptr, nullptr);
    std::vector<wchar_t> b((size_t)n + 1);
    n = GetFullPathNameW(written.c_str(), n + 1, b.data(), nullptr);
    t.path = holdPathOf(std::wstring(b.data(), n < b.size() ? n : 0));
    if (t.path.empty()) return HOLD_MISSING; // "C:\NUL" e gli altri nomi che Windows tiene per sé
    while (t.path.size() > 3 && t.path.back() == L'\\') t.path.pop_back(); // "C:\cartella\" come "C:\cartella"; "C:\" resta
    const bool net = pathNet(t.path);
    unreached = net ? L"Il percorso di rete non si raggiunge" : L"Il percorso non si raggiunge";
    if (net && t.path.find(L'\\', 2) == std::wstring::npos) return HOLD_FAR; // solo il server: niente da aprire
    // Non si sa se c'è: se non risponde nemmeno la radice manca l'unità (staccata, un lettore vuoto, bloccata)
    auto lost = [&] {
        if (!net && GetFileAttributesW(pathLong(t.path.substr(0, 3)).c_str()) == INVALID_FILE_ATTRIBUTES && !holdErrThere(GetLastError()))
            unreached = L"L'unità " + t.path.substr(0, 2) + L" non si raggiunge";
        return HOLD_FAR;
    };

    DWORD at = GetFileAttributesW(pathLong(t.path).c_str()), err = at == INVALID_FILE_ATTRIBUTES ? GetLastError() : 0;
    if (holdErrMissing(err)) {
        // Manca solo se si arriva alla cartella che dovrebbe averlo: con l'unità assente l'errore è lo stesso
        for (std::wstring p = t.path; err != ERROR_FILE_NOT_FOUND;) {
            p = holdParent(p);
            if (p.empty()) return lost();
            at = GetFileAttributesW(pathLong(p).c_str());
            if (at != INVALID_FILE_ATTRIBUTES) {
                if (!(at & FILE_ATTRIBUTE_REPARSE_POINT)) break;
                HANDLE f = holdOpen(p);
                if (f == INVALID_HANDLE_VALUE && !holdErrThere(GetLastError())) return HOLD_FAR; // una giunzione verso ciò che non c'è
                if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
                break;
            }
            err = GetLastError();
            if (holdErrThere(err)) break;
            if (!holdErrMissing(err)) return lost();
        }
        return HOLD_MISSING;
    }
    if (err && !holdErrThere(err)) return lost();
    if (err) { // c'è: se è una cartella lo dice l'elenco di chi la contiene; se non si sa si cerca anche ciò che sta sotto
        WIN32_FIND_DATAW fd;
        HANDLE f = FindFirstFileW(pathLong(t.path).c_str(), &fd);
        at = f == INVALID_HANDLE_VALUE ? FILE_ATTRIBUTE_DIRECTORY : fd.dwFileAttributes;
        if (f != INVALID_HANDLE_VALUE) FindClose(f);
    }
    t.folder = (at & FILE_ATTRIBUTE_DIRECTORY) != 0;

    std::wstring rest; // ciò che sta dopo il più vicino che si apre
    for (std::wstring p = t.path;;) {
        HANDLE f = holdOpen(p);
        if (f != INVALID_HANDLE_VALUE) {
            t.dos = finalPath(f, VOLUME_NAME_DOS);
            t.nt = finalPath(f, VOLUME_NAME_NT);
            CloseHandle(f);
            auto join = [&rest](std::wstring& s) { if (!s.empty() && !rest.empty()) s += s.back() == L'\\' ? rest.substr(1) : rest; };
            join(t.dos);
            join(t.nt);
            if (t.dos.empty()) { t.dos = t.path; t.sure = t.sure && !t.nt.empty(); }
            return HOLD_DONE;
        }
        // Un collegamento verso ciò che non c'è: gli attributi sono i suoi, aprirlo va alla destinazione
        if (rest.empty() && (at & FILE_ATTRIBUTE_REPARSE_POINT) && !holdErrThere(GetLastError())) return HOLD_FAR;
        WIN32_FIND_DATAW fd;
        HANDLE d = FindFirstFileW(pathLong(p).c_str(), &fd);
        const std::wstring up = holdParent(p);
        if (d != INVALID_HANDLE_VALUE) FindClose(d);
        if (d == INVALID_HANDLE_VALUE || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) t.sure = false;
        if (up.empty()) { t.dos = t.path; t.sure = false; return HOLD_DONE; } // non si apre niente: resta com'è scritto
        rest = L"\\" + (d != INVALID_HANDLE_VALUE ? std::wstring(fd.cFileName) : p.substr(p.find_last_of(L'\\') + 1)) + rest;
        p = up;
    }
}

static void holdRun(std::unique_ptr<HoldReq> r) {
    double t0 = nowMs();
#ifdef ZF_DEV
    struct Count { Count() { InterlockedIncrement(&g_devHolds); } ~Count() { InterlockedDecrement(&g_devHolds); } } count;
    for (int i = 0; devOpen(DEVO_HOLD) && i < 80 && !r->stop->on; i++) Sleep(50);
#endif
    std::unique_ptr<HoldRes> res(new HoldRes);
    res->gen = r->gen;
    HoldTarget t;
    res->state = r->stop->on ? HOLD_DONE : holdFind(r->path, t, res->unreached);
    if (res->state == HOLD_DONE && !r->stop->on) {
        const bool net = t.net();
        bool told = !t.folder && holdRestartManager(t.sure ? t.dos : t.path, res->keys);
        if (net) res->doubt |= HD_NET;
        // Di un file in rete il Restart Manager risponde senza dire se ha guardato: si cerca anche da qui
        if (!told || net) {
            std::unordered_set<ULONG_PTR> known;
            if (!r->stop->on) holdModules(t, known, r->stop, *res);
            if (!r->stop->on && res->state == HOLD_DONE) holdHandles(t, known, r->stop, *res);
            if (!t.sure) res->doubt |= HD_PATH;
        }
    }
    if (r->stop->on) return; // un altro percorso, o la stessa ricerca da capo: nessuno aspetta questa
    res->at = nowMs();
    res->ms = res->at - t0;
    // L'anello gira almeno un giro (DESIGN comune §5): un file col Restart Manager arriva subito, e sarebbe
    // un lampo. Si aspetta qui, sul thread, così la finestra non ha uno stato "arrivato ma non ancora"
    if (res->ms < r->minMs) Sleep((DWORD)(r->minMs - res->ms));
    HWND hw = r->hwnd;
    workPost<WM_APP_HOLD>(hw, res.release());
}

#ifdef ZF_DEV
// I confronti dei nomi che una prova non può fare con file veri (rete, pipe): quanti non tornano (devAsk 59, lp 1)
static int holdSelfTest() {
    int bad = 0;
    auto is = [&bad](bool v) { bad += !v; };
    is(holdPathOf(L"  \"C:/a/b\" ") == L"C:\\a\\b");
    is(holdPathOf(L"\"c:\\a") == L"c:\\a" && holdPathOf(L"C:\\") == L"C:\\");
    is(holdPathOf(L"\\\\?\\C:\\a") == L"C:\\a" && holdPathOf(L"\\\\?\\UNC\\srv\\d") == L"\\\\srv\\d");
    for (const wchar_t* s : { L"", L"\"", L"C:", L"C:a", L"chrome", L"1:\\a", L"\\\\", L"\\\\\\a", L"\\\\.\\C:\\a", L"\\\\.\\pipe\\x", L"\\\\?\\Volume{1}\\a",
                              L"\\\\srv\\pipe\\x", L"\\\\srv\\PIPE", L"\\\\?\\UNC\\srv\\mailslot\\x" }) is(holdPathOf(s).empty());
    is(!holdPathOf(L"\\\\srv\\pipeline\\x").empty());
    is(pathHit(L"C:\\Dir", L"c:\\dir", false) && !pathHit(L"C:\\dir\\x", L"C:\\dir", false));
    is(pathHit(L"C:\\dir\\x", L"C:\\dir", true) && !pathHit(L"C:\\dir2", L"C:\\dir", true) && !pathHit(L"C:\\di", L"C:\\dir", true));
    is(pathHit(L"C:\\x", L"C:\\", true) && pathHit(L"C:\\CITT\u00C0\\x", L"C:\\citt\u00E0", true) && !pathHit(L"C:\\x", L"", true));
    is(pathAlias(L"\\\\10.0.0.1\\Dati\\x", L"\\\\srv\\dati", true) && !pathAlias(L"\\\\srv\\altro\\x", L"\\\\srv\\dati", true));
    is(!pathAlias(L"C:\\dati\\x", L"\\\\srv\\dati", true) && !pathAlias(L"\\\\a\\dati\\x", L"C:\\dati", true));
    is(pathOfNt(L"\\Device\\Mup\\srv\\dati\\x") == L"\\\\srv\\dati\\x");
    is(pathOfNt(L"\\Device\\LanmanRedirector\\;Z:000000000001\\srv\\dati") == L"\\\\srv\\dati");
    is(pathOfNt(L"\\Device\\Mup\\;LanmanRedirector\\;Z:01\\srv\\dati") == L"\\\\srv\\dati");
    is(pathOfNt(L"\\Device\\HarddiskVolume3\\x") == L"\\Device\\HarddiskVolume3\\x");
    is(holdParent(L"C:\\a\\b") == L"C:\\a" && holdParent(L"C:\\a") == L"C:\\" && holdParent(L"C:\\").empty());
    is(holdParent(L"\\\\srv\\d\\a") == L"\\\\srv\\d" && holdParent(L"\\\\srv\\d").empty() && holdParent(L"\\\\srv").empty());
    for (int d = 0; d < 32; d++) // «Nessun processo…» senza riserve solo se non ce ne sono
        is((holdNobodyText((uint8_t)d).find(L"lo tiene aperto") != std::wstring::npos) == !(d & ~HD_NET));
    return bad;
}
#endif

// --- chiederlo, sul thread dell'interfaccia -------------------------------------------------------------------
// Uno dei processi trovati è vivo, per l'ultima lettura
static bool holdAlive() {
    for (uint64_t k : A.holdKeys) {
        auto it = A.byKey.find(k);
        if (it != A.byKey.end() && !A.procs[it->second].gone) return true;
    }
    return false;
}
// La lista vuota dopo una ricerca riuscita (DESIGN §6): nessuno trovato; qualcuno che la lettura dei processi non ha
// ancora dato; o qualcuno che intanto è finito
static std::wstring holdEmptyText() {
    if (A.holdKeys.empty()) return holdNobodyText(A.holdDoubt);
    // Vivo ma non in vista: con l'ordine fermo una riga nuova può aspettare (procsFrozen)
    return A.readAt < A.holdAt || holdAlive() ? L"Trovato, entra nell'elenco alla prossima lettura" : L"I processi trovati sono finiti";
}
// Un filtro di colonna può nascondere chi è stato trovato, ma non c'entra se non c'è nessuno
static bool holdSaysEmpty() { return A.holdState == HOLD_DONE && (A.holdKeys.empty() || !A.colFilter.any()); }

static bool holdIsPath(const std::wstring& f) { return !holdPathOf(f).empty(); }

// La ricerca in corso non serve più: smette da sé
static void holdStopRun() {
    if (A.holdStop) InterlockedExchange(&A.holdStop->on, 1);
    A.holdStop.reset();
    A.holdGen = 0; // un risultato già in viaggio è di un altro percorso
}
static void holdBusy() {
    holdStopRun();
    A.holdKeys.clear();
    A.holdState = HOLD_BUSY;
}

// Il filtro è cambiato: se è un percorso nuovo la ricerca parte dopo HOLD_DELAY (scrivendolo, non a ogni
// lettera); now: subito (un file trascinato). Se non è più un percorso, il filtro torna quello per testo
static void holdCheck(bool now) {
    if (!holdIsPath(A.filter)) {
        if (A.holdState != HOLD_NONE) { holdBusy(); A.holdState = HOLD_NONE; A.holdPath.clear(); KillTimer(UI.hwnd, TIMER_HOLD); }
        return;
    }
    if (A.filter == A.holdPath && !now) return;
    A.holdPath = A.filter;
    A.holdAgain = true;
    holdBusy();
    if (now) holdTimer();
    else SetTimer(UI.hwnd, TIMER_HOLD, ui::HOLD_DELAY, nullptr);
}
static void holdTimer() {
    KillTimer(UI.hwnd, TIMER_HOLD);
    if (A.holdState != HOLD_BUSY) return;
    holdStopRun();
    uint64_t gen = workGen();
    NameStop stop = std::make_shared<NameStopFlag>();
    std::unique_ptr<HoldReq> r(new HoldReq{ A.hwnd, gen, holdPathOf(A.holdPath), UI.animations ? (DWORD)ui::SPIN_PERIOD : 0, stop });
    UI.dirty = true; // l'anello compare da qui: WM_TIMER non ridisegna da solo
    if (workStart<holdRun>(r)) { A.holdGen = gen; A.holdStop = stop; }
    else { A.holdState = HOLD_FAILED; workStartFailed(L"Impossibile cercare chi tiene aperto il percorso"); }
}

// Finiti tutti i processi trovati, la ricerca riparte da sola, una volta: chi li ha chiusi vuole sapere se ora il file è
// libero (DESIGN §6). Un «Chiudi» la riarma (actCloseCmd). Dopo ogni lettura dei processi, e tornando alla tabella;
// una lettura cominciata prima della fine della ricerca può non avere ancora chi è stato trovato
static void holdTick() {
    if (A.holdState != HOLD_DONE || !A.holdAgain || A.holdKeys.empty() || A.readAt < A.holdAt || !procsShown() || A.minimized) return;
    if (UI.menu.open || appBusy()) return; // la tabella non si rifà sotto un menu o un gesto: alla prossima lettura
    // «Chiudi l'albero»: il padre trovato è finito, i figli aspettano ancora, e filterChanged annullerebbe il gesto
    if (A.closeAt || actAny(ACT_CLOSING) || actAny(ACT_CONFIRM)) return;
    if (holdAlive()) return;
    A.holdAgain = false;
    A.wrote = false; // nessuno ha scritto adesso: chi compare non è scelto (un Canc di troppo andrebbe a lui)
    A.pick = -1;
    holdBusy();
    holdTimer();
    filterChanged(false);
}

static void onHold(HoldRes* raw) {
    std::unique_ptr<HoldRes> r(raw);
    A.holdMs = r->ms;
    A.holdMax = std::max(A.holdMax, r->ms);
    if (r->ms > ui::LOG_HOLD) hitchLog("chi tiene aperto un file", (unsigned)r->keys.size(), r->ms);
    if (r->gen != A.holdGen || A.holdState != HOLD_BUSY) return; // un percorso di prima
    A.holdStop.reset();
    A.holdState = r->state;
    A.holdAt = r->at;
    A.holdDoubt = r->doubt;
    A.holdFar = std::move(r->unreached);
    // Se intanto si è passati a un'altra parte, la vista dei processi si rifà tornando (partShow)
    if (r->state == HOLD_FAILED) {
        if (r->startErr) { SetLastError(r->startErr); workStartFailed(L"Impossibile cercare chi tiene aperto il percorso"); }
        else notice(L"Impossibile leggere processi e handle del sistema", false);
    } else if (r->state == HOLD_FAR && A.elevated) {
        notice(L"Con i diritti di amministratore Windows può non vedere le unità di rete e di subst", true);
    } else if (r->state == HOLD_DONE) {
        for (uint64_t k : r->keys) A.holdKeys.insert(k); // un processo non ancora nella lettura entra alla prossima
        const bool rights = (r->doubt & HD_PROCS) && !A.elevated, net = (r->doubt & HD_NET) != 0; // lo scudo chiede i diritti
        std::wstring m;
        if (rights) m = std::wstring(L"Senza diritti si cerca solo tra i processi dell'utente") + (net ? L" su questo PC" : L"");
        else if (net) m = L"Cercato solo su questo PC";
        if (r->doubt & HD_FILES) m = m.empty() ? L"Qualche file non risponde: ci possono essere altri processi" : m + L"; qualche file non risponde";
        else if (r->doubt & HD_ALIAS) m = m.empty() ? L"Qualcuno usa un altro nome del server" : m + L"; qualcuno usa un altro nome del server";
        // Ripartita da sola (holdTick): le riserve le ha già dette la prima ricerca, e coprirebbero l'esito di un'azione
        if (!m.empty() && A.holdAgain) notice(m, true, rights ? IC_SHIELD : 0);
    }
    if (procsShown()) filterChanged(false); // la vista con i processi trovati
    else A.procsStale = true;
}
