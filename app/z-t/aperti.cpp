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
    CloseHandle(proc);
    std::sort(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
    out.erase(std::unique(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return !_wcsicmp(a.c_str(), b.c_str()); }), out.end());
}

// --- chi tiene aperto un percorso, sul thread ----------------------------------------------------------------
// Tre strade, misurate (ARCHITETTURA): il Restart Manager per un file (40–55 ms, vede anche i processi
// degli altri utenti); per una cartella, che il Restart Manager non prende (errore 5), gli handle che
// cominciano con il suo percorso; per le DLL di sistema, dove il Restart Manager risponde con l'errore 6, i
// moduli dei processi. Le ultime due vedono solo i processi che si aprono: senza diritti quelli dell'utente
struct HoldReq { HWND hwnd; uint64_t gen; std::wstring path; DWORD minMs; }; // minMs: l'anello fa almeno un giro
struct HoldRes {
    uint64_t gen = 0;
    std::vector<uint64_t> keys;  // PID e ora di avvio (procKey): un PID riusato durante la ricerca non entra
    bool missing = false, folder = false;
    bool partial = false;        // dei processi non si sono potuti aprire: ce ne possono essere altri
    bool failed = false;         // l'elenco degli handle non si è letto: la ricerca non è fatta
    bool unnamed = false;        // di qualche file il nome non è arrivato (nomi.cpp): ce ne possono essere altri
    DWORD startErr = 0;          // la domanda dei nomi non è partita (thread o evento non creati)
    double ms = 0;
};
ZF_WORK(WM_APP_HOLD, HoldRes)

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

// Gli handle di file che sono il percorso, o stanno sotto di lui se è una cartella
static void holdHandles(const std::wstring& path, bool folder, HoldRes& res) {
    std::vector<BYTE> buf;
    USHORT fileType;
    const NtHandles* hs = openHandles(buf, fileType);
    if (!hs) { res.failed = true; return; }
    std::unordered_map<ULONG_PTR, HANDLE> procs;
    auto j = std::make_shared<NameJob>();
    j->match = path;
    j->folder = folder;
    DWORD me = GetCurrentProcessId();
    for (ULONG_PTR i = 0; i < hs->count; i++) {
        const NtHandle& h = hs->h[i];
        if (h.type != fileType || h.pid == me) continue;
        auto it = procs.find(h.pid);
        if (it == procs.end()) {
            HANDLE ph = OpenProcess(PROCESS_DUP_HANDLE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)h.pid);
            if (!ph) res.partial = true;
            it = procs.emplace(h.pid, ph).first;
        }
        if (it->second) j->items.push_back({ it->second, h.pid, h.value });
    }
    if (!nameResolve(j)) { res.failed = true; res.startErr = GetLastError(); }
    else {
        res.unnamed = j->skipped;
        uint64_t key;
        for (ULONG_PTR pid : j->found)
            if (holdKeyOf(procs[pid], (DWORD)pid, key)) res.keys.push_back(key);
    }
    for (auto& q : procs)
        if (q.second) CloseHandle(q.second);
}

// I processi che hanno caricato il modulo (un exe o una DLL): la lista dei moduli di ognuno, per percorso.
// Fino a 430 ms se il modulo non c'è (tutti i moduli di tutti i processi): solo se il Restart Manager non risponde
// path com'è scritto e fin normalizzato (holdPathFinal): un modulo ha il nome con cui è stato caricato, che
// può essere l'uno ("Z:\…", "PROGRA~1") o l'altro
static void holdModules(const std::wstring& path, const std::wstring& fin, std::vector<uint64_t>& keys, bool& partial) {
    std::vector<DWORD> all(1024);
    DWORD got = 0;
    for (;;) { // l'elenco pieno può essere tagliato: si riprova più grande
        if (!K32EnumProcesses(all.data(), (DWORD)(all.size() * sizeof(DWORD)), &got)) { partial = true; return; }
        if (got < all.size() * sizeof(DWORD)) break;
        all.resize(all.size() * 2);
    }
    all.resize(got / sizeof(DWORD));
    std::vector<HMODULE> mods(1024);
    wchar_t p[ui::OPEN_PATH_MAX];
    for (DWORD pid : all) {
        HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
        if (!h) { if (pid > 4) partial = true; continue; } // 0 e 4: il sistema, senza moduli
        DWORD need = 0;
        bool ok = K32EnumProcessModulesEx(h, mods.data(), (DWORD)(mods.size() * sizeof(HMODULE)), &need, LIST_MODULES_ALL) != 0;
        if (ok && need > mods.size() * sizeof(HMODULE)) { // più moduli del posto: una volta più grande
            mods.resize(need / sizeof(HMODULE) + 64);
            ok = K32EnumProcessModulesEx(h, mods.data(), (DWORD)(mods.size() * sizeof(HMODULE)), &need, LIST_MODULES_ALL) != 0;
        }
        if (ok) {
            DWORD n = std::min<DWORD>(need / sizeof(HMODULE), (DWORD)mods.size());
            if (need > mods.size() * sizeof(HMODULE)) partial = true;
            uint64_t key;
            for (DWORD i = 0; i < n; i++)
                if (K32GetModuleFileNameExW(h, mods[i], p, ui::OPEN_PATH_MAX) && (!_wcsicmp(p, path.c_str()) || !_wcsicmp(p, fin.c_str()))) {
                    if (holdKeyOf(h, pid, key)) keys.push_back(key);
                    break;
                }
        } else if (pid > 4) partial = true;
        CloseHandle(h);
    }
}

// Il percorso come lo dà Windows dagli handle: un'unità di rete mappata ("Z:\" → "\\server\…"), un'unità
// di subst o un nome corto ("PROGRA~1") scritti dall'utente non coinciderebbero. Aprire con l'accesso 0
// riesce anche su un file aperto da un altro senza condivisione; se non riesce resta com'è
static std::wstring holdPathFinal(const std::wstring& path) {
    HANDLE f = CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS, nullptr); // BACKUP_SEMANTICS: anche una cartella
    if (f == INVALID_HANDLE_VALUE) return path;
    wchar_t p[ui::OPEN_PATH_MAX];
    DWORD n = GetFinalPathNameByHandleW(f, p, ui::OPEN_PATH_MAX, FILE_NAME_NORMALIZED);
    CloseHandle(f);
    return n && n < ui::OPEN_PATH_MAX ? pathPlain(p, n) : path;
}

static void holdRun(std::unique_ptr<HoldReq> r) {
    double t0 = nowMs();
    std::unique_ptr<HoldRes> res(new HoldRes);
    res->gen = r->gen;
    std::wstring path = r->path;
    while (path.size() > 3 && path.back() == L'\\') path.pop_back(); // "C:\cartella\" come "C:\cartella"; "C:\" resta
    DWORD at = GetFileAttributesW(path.c_str()), err = at == INVALID_FILE_ATTRIBUTES ? GetLastError() : 0;
    // Non esiste solo con questi errori: un file in uso dal sistema (pagefile.sys: violazione di condivisione)
    // o di un altro utente (accesso negato) c'è, e si cerca come un file
    if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND || err == ERROR_BAD_NETPATH || err == ERROR_INVALID_NAME) {
        res->missing = true;
    } else if (at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_DIRECTORY)) {
        res->folder = true;
        holdHandles(holdPathFinal(path), true, *res);
    } else if (!holdRestartManager(path, res->keys)) {
        std::wstring fin = holdPathFinal(path);
        holdModules(path, fin, res->keys, res->partial);
        holdHandles(fin, false, *res);
    }
    res->ms = nowMs() - t0;
    // L'anello gira almeno un giro (DESIGN comune §5): un file col Restart Manager arriva in 40–70 ms e sarebbe
    // un lampo. Si aspetta qui, sul thread, così la finestra non ha uno stato "arrivato ma non ancora"
    if (res->ms < r->minMs) Sleep((DWORD)(r->minMs - res->ms));
    HWND hw = r->hwnd;
    workPost<WM_APP_HOLD>(hw, res.release());
}

// La frase della lista vuota dopo una ricerca riuscita. Con dei processi non letti non si sa se nessuno lo tiene
// aperto (DESIGN §6): si dice solo di quelli letti
static const wchar_t* holdEmptyText() {
    if (A.holdPartial) return L"Nessuno tra i processi che Windows lascia leggere";
    return A.holdFolder ? L"Nessun processo tiene aperto qualcosa in questa cartella" : L"Nessun processo tiene aperto il file";
}

// --- chiederlo, sul thread dell'interfaccia -------------------------------------------------------------------
// Il filtro è un percorso se comincia come un percorso: "C:\" o "\\server". Non "\\.\" né "\\?\": una pipe o un
// disco fisico aperti per chiedere chi li usa prenderebbero il posto di un client vero
static bool holdIsPath(const std::wstring& f) {
    if (f.size() >= 3 && iswalpha(f[0]) && f[1] == L':' && f[2] == L'\\') return true;
    return f.size() >= 3 && f[0] == L'\\' && f[1] == L'\\' && f[2] != L'.' && f[2] != L'?';
}

// Il filtro è cambiato: se è un percorso nuovo la ricerca parte dopo HOLD_DELAY (scrivendolo, non a ogni
// lettera); now: subito (un file trascinato). Se non è più un percorso, il filtro torna quello per testo
static void holdCheck(bool now) {
    if (!holdIsPath(A.filter)) {
        if (A.holdState != HOLD_NONE) { A.holdState = HOLD_NONE; A.holdPath.clear(); A.holdKeys.clear(); A.holdGen = 0; KillTimer(UI.hwnd, TIMER_HOLD); }
        return;
    }
    if (A.filter == A.holdPath && !now) return;
    A.holdPath = A.filter;
    A.holdKeys.clear();
    A.holdState = HOLD_BUSY;
    A.holdGen = 0; // un risultato già in viaggio è di un altro percorso
    if (now) holdTimer();
    else SetTimer(UI.hwnd, TIMER_HOLD, ui::HOLD_DELAY, nullptr);
}
static void holdTimer() {
    KillTimer(UI.hwnd, TIMER_HOLD);
    if (A.holdState != HOLD_BUSY) return;
    uint64_t gen = workGen();
    std::unique_ptr<HoldReq> r(new HoldReq{ A.hwnd, gen, A.holdPath, UI.animations ? (DWORD)ui::SPIN_PERIOD : 0 });
    UI.dirty = true; // l'anello compare da qui: WM_TIMER non ridisegna da solo
    if (workStart<holdRun>(r)) A.holdGen = gen;
    else { A.holdState = HOLD_FAILED; workStartFailed(L"Impossibile cercare chi tiene aperto il percorso"); }
}

static void onHold(HoldRes* raw) {
    std::unique_ptr<HoldRes> r(raw);
    A.holdMs = r->ms;
    A.holdMax = std::max(A.holdMax, r->ms);
    if (r->ms > ui::LOG_HOLD) hitchLog("chi tiene aperto un file", (unsigned)r->keys.size(), r->ms);
    if (r->gen != A.holdGen || A.holdState != HOLD_BUSY) return; // un percorso di prima
    A.holdState = r->missing ? HOLD_MISSING : r->failed ? HOLD_FAILED : HOLD_DONE;
    // Se intanto si è passati a un'altra parte, la vista dei processi si rifà tornando (partShow)
    if (r->failed) {
        if (r->startErr) { SetLastError(r->startErr); workStartFailed(L"Impossibile cercare chi tiene aperto il percorso"); }
        else notice(L"Impossibile leggere gli handle del sistema", false);
        if (procsShown()) filterChanged(false); else A.procsStale = true;
        return;
    }
    A.holdFolder = r->folder;
    A.holdPartial = r->partial || r->unnamed; // di un file senza nome non si sa chi lo ha
    for (uint64_t k : r->keys) A.holdKeys.insert(k); // un processo non ancora nella lettura entra alla prossima
    const bool rights = r->partial && !A.elevated; // lo scudo li chiede: resta anche se un file non risponde
    if (rights && r->unnamed) notice(L"Senza diritti si cerca solo tra i processi dell'utente; qualche file non risponde", true, IC_SHIELD);
    else if (rights) notice(L"Senza diritti si cerca solo tra i processi dell'utente", true, IC_SHIELD);
    else if (r->unnamed) notice(L"Qualche file non risponde: ci possono essere altri processi", true);
    if (procsShown()) filterChanged(false); // la vista con i processi trovati
    else A.procsStale = true;
}
