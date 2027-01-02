// [z]t — il percorso degli handle di file degli altri processi (aperti.cpp), con un'attesa massima. La domanda
// del nome prende il lock dell'oggetto file: su un file aperto in modo sincrono con una lettura che non
// finisce (una cartella con ReadDirectoryChangesW sincrono) non torna finché non finisce la lettura, anche
// per ore. Quindi la fa un thread di servizio, a giri su tutti gli handle, e chi chiama lo sorveglia: se
// resta sullo stesso handle per OPEN_NAME_WAIT lo abbandona e ne fa partire un altro dal successivo. Nel
// caso normale è un thread solo per tutta la lettura, senza attese in più.
// L'abbandonato finisce da sé quando la lettura bloccante finisce (o quando [z]t si chiude: ExitProcess lo
// ferma) e chiude lui la sua copia dell'handle; fino ad allora il suo handle è nell'elenco dei fermi e non
// si richiede. Al più OPEN_STUCK_MAX fermi insieme: oltre, nessun nome si chiede più finché uno non torna.
// Chi chiama resta sul suo thread di lavoro: l'interfaccia non aspetta niente.

#ifdef ZF_DEV
// Le letture guastate da prove\zt-aperti-prova.py (devAsk 56): la finestra scrive, i thread leggono. NAME: i nomi che
// contengono «zqj-guasto»; SVC e TCP: le due letture del dettaglio; SLOW: il dettaglio di un exe «zqj-lento» ci mette
// 6 secondi; HOLD: la ricerca 4 in più; PATH: il percorso cercato non si apre
enum { DEVO_NAME = 1, DEVO_SVC = 2, DEVO_TCP = 4, DEVO_SLOW = 8, DEVO_HOLD = 16, DEVO_PATH = 32 };
static volatile LONG g_devOpen = 0, g_devHolds = 0; // g_devHolds: le ricerche in corso sui loro thread (devAsk 59)
static bool devOpen(LONG bit) { return (InterlockedCompareExchange(&g_devOpen, 0, 0) & bit) != 0; }
// I testi dell'ultimo frame (devAsk 57): la lista vuota, il pannello di dettaglio, il conteggio in fondo, il
// suggerimento del filtro
static std::wstring g_devText[4];
#define DEV_SAY(i, s) (g_devText[i] += (s), g_devText[i] += L'\n')
#else
#define DEV_SAY(i, s) ((void)0)
#endif

static bool pathNet(const std::wstring& p) { return p.size() > 2 && p[0] == L'\\' && p[1] == L'\\'; }

// Il percorso come lo scrive l'utente: senza "\\?\" davanti, e "\\?\UNC\server" come "\\server"
static std::wstring pathPlain(const wchar_t* p, size_t n) {
    if (n >= 8 && !_wcsnicmp(p, L"\\\\?\\UNC\\", 8)) return L"\\" + std::wstring(p + 7, n - 7);
    if (n >= 4 && !wcsncmp(p, L"\\\\?\\", 4)) return std::wstring(p + 4, n - 4);
    return std::wstring(p, n);
}
// Il contrario: oltre 260 caratteri Windows apre solo così
static std::wstring pathLong(const std::wstring& p) {
    return pathNet(p) ? L"\\\\?\\UNC" + p.substr(1) : L"\\\\?\\" + p;
}
// Il percorso di un handle nostro, di qualunque lunghezza, in forma DOS ("C:\…") o NT ("\Device\HarddiskVolume3\…");
// vuoto se Windows non lo dà (GetLastError)
static std::wstring finalPath(HANDLE h, DWORD form) {
    wchar_t p[ui::OPEN_PATH_MAX];
    DWORD n = GetFinalPathNameByHandleW(h, p, ui::OPEN_PATH_MAX, FILE_NAME_NORMALIZED | form);
    if (n < ui::OPEN_PATH_MAX) return n ? pathPlain(p, n) : std::wstring();
    std::vector<wchar_t> big((size_t)n + 1);
    DWORD m = GetFinalPathNameByHandleW(h, big.data(), n + 1, FILE_NAME_NORMALIZED | form);
    return m && m <= n ? pathPlain(big.data(), m) : std::wstring();
}
// p è il percorso base, o sta sotto di lui se è una cartella. Maiuscole come le confronta Windows, anche le accentate
static bool pathHit(const std::wstring& p, const std::wstring& base, bool folder) {
    const size_t n = base.size();
    if (!n || p.size() < n || (p.size() > n && !(folder && (p[n] == L'\\' || base.back() == L'\\')))) return false;
    return CompareStringOrdinal(p.c_str(), (int)n, base.c_str(), (int)n, TRUE) == CSTR_EQUAL;
}
// Lo stesso percorso su un server con un altro nome (l'indirizzo, il nome lungo): può essere lo stesso file
static bool pathAlias(const std::wstring& p, const std::wstring& base, bool folder) {
    if (!pathNet(p) || !pathNet(base)) return false;
    const size_t a = p.find(L'\\', 2), b = base.find(L'\\', 2);
    return a != std::wstring::npos && b != std::wstring::npos && pathHit(p.substr(a), base.substr(b), folder);
}

// Chi ha chiesto i nomi non li vuole più (holdStopRun): la lettura smette al prossimo handle
struct NameStopFlag { volatile LONG on = 0; };
typedef std::shared_ptr<NameStopFlag> NameStop;

struct NameItem { HANDLE proc; ULONG_PTR pid, value; }; // proc: aperto con PROCESS_DUP_HANDLE, resta di chi chiama

// Una lettura di nomi. La tengono in vita chi chiama e ogni thread di servizio (anche abbandonato), che dopo
// l'abbandono non tocca più niente: né i risultati né gli handle dei processi, che chi chiama chiude
struct NameJob {
    std::vector<NameItem> items;
    std::wstring match, matchNt; // vuoti: tutti i percorsi; se no solo chi ha il percorso (nelle due forme), o sotto di lui se folder
    bool folder = false;
    NameStop stop;       // può mancare: la lettura arriva in fondo
    HANDLE done = nullptr;
    SRWLOCK lock = SRWLOCK_INIT; // ciò che segue
    size_t next = 0;             // l'handle in lavorazione
    unsigned epoch = 0;          // cambia a ogni abbandono: il thread di prima lo vede e smette
    bool asking = false;         // il thread sta chiedendo il nome di items[next], fuori dal lock
    HANDLE dup = nullptr;        // la copia di [z]t su cui lo chiede
    bool skipped = false;        // qualche nome non si è saputo
    std::vector<std::wstring> paths;       // match vuoto
    bool alias = false;                    // match: qualcuno ha lo stesso percorso su un server con un altro nome
    std::unordered_set<ULONG_PTR> found;   // match: i PID che tengono aperto il percorso
    ~NameJob() { if (done) CloseHandle(done); }
    bool all() const { return match.empty() && matchNt.empty(); }
};

// Gli handle su cui un thread abbandonato è ancora fermo. Senza distruttori: un thread che torna mentre [z]t
// si chiude trova ancora l'elenco
static SRWLOCK g_stuckLock = SRWLOCK_INIT;
static struct { ULONG_PTR pid, value; HANDLE own; } g_stuck[ui::OPEN_STUCK_MAX]; // own: la copia di [z]t
static int g_stuckN = 0;
// Una lettura di nomi alla volta: due insieme (due ricerche, o una ricerca e il dettaglio) abbandonerebbero
// lo stesso handle due volte e passerebbero il tetto. Aspettano solo thread di lavoro
static SRWLOCK g_resolveLock = SRWLOCK_INIT;
struct NameTurn { // il turno di una lettura, preso prima di leggere l'elenco degli handle
    NameTurn() { AcquireSRWLockExclusive(&g_resolveLock); }
    ~NameTurn() { ReleaseSRWLockExclusive(&g_resolveLock); }
};

static bool nameStuckOrFull(ULONG_PTR pid, ULONG_PTR value) {
    AcquireSRWLockShared(&g_stuckLock);
    bool r = g_stuckN >= ui::OPEN_STUCK_MAX;
    const bool self = pid == GetCurrentProcessId(); // il dettaglio di [z]t vede anche le sue copie ferme
    for (int i = 0; i < g_stuckN && !r; i++)
        r = (g_stuck[i].pid == pid && g_stuck[i].value == value) || (self && (ULONG_PTR)g_stuck[i].own == value);
    ReleaseSRWLockShared(&g_stuckLock);
    return r;
}
static void nameStuckAdd(ULONG_PTR pid, ULONG_PTR value, HANDLE own) {
    AcquireSRWLockExclusive(&g_stuckLock);
    if (g_stuckN < (int)_countof(g_stuck)) g_stuck[g_stuckN++] = { pid, value, own };
    ReleaseSRWLockExclusive(&g_stuckLock);
}
static void nameStuckRemove(ULONG_PTR pid, ULONG_PTR value) {
    AcquireSRWLockExclusive(&g_stuckLock);
    for (int i = 0; i < g_stuckN; i++)
        if (g_stuck[i].pid == pid && g_stuck[i].value == value) { g_stuck[i] = g_stuck[--g_stuckN]; break; }
    ReleaseSRWLockExclusive(&g_stuckLock);
}

// Il percorso di un handle nostro, solo per i file su disco: su una pipe la domanda del nome può bloccarsi
// (GetFileType non la fa). Si chiama solo dal thread di servizio. NAME_NOT: non è un file di un disco (una pipe, il
// volume stesso: errore 1); NAME_UNKNOWN: lo è, o può esserlo, ma Windows non ne dà il nome
enum { NAME_OK, NAME_NOT, NAME_UNKNOWN };
static int nameAsk(HANDLE h, std::wstring& out) {
    SetLastError(0);
    const DWORD type = GetFileType(h), err = GetLastError();
    if (type != FILE_TYPE_DISK) return type == FILE_TYPE_UNKNOWN && err && err != ERROR_INVALID_HANDLE ? NAME_UNKNOWN : NAME_NOT;
    out = finalPath(h, VOLUME_NAME_DOS);
    if (!out.empty()) return NAME_OK;
    if (GetLastError() == ERROR_INVALID_FUNCTION) return NAME_NOT;
    out = finalPath(h, VOLUME_NAME_NT); // un disco senza lettera
    return out.empty() ? NAME_UNKNOWN : NAME_OK;
}

static void nameRun(std::unique_ptr<std::shared_ptr<NameJob>> own) {
    NameJob& j = **own;
    AcquireSRWLockExclusive(&j.lock);
    const unsigned epoch = j.epoch;
    std::wstring p;
    while (j.next < j.items.size()) {
        NameItem it = j.items[j.next];
        HANDLE dup;
        if (j.stop && j.stop->on) { j.next = j.items.size(); break; }
        if (j.found.count(it.pid)) { j.next++; continue; } // del processo si sa già
        if (nameStuckOrFull(it.pid, it.value)) { j.skipped = true; j.next++; continue; }
        if (!DuplicateHandle(it.proc, (HANDLE)it.value, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
            DWORD code = 0; // chiuso intanto (errore 6), o il processo è finito: niente da sapere
            if (GetLastError() != ERROR_INVALID_HANDLE && (!GetExitCodeProcess(it.proc, &code) || code == STILL_ACTIVE)) j.skipped = true;
            j.next++;
            continue;
        }
        j.asking = true;
        j.dup = dup;
        ReleaseSRWLockExclusive(&j.lock);
        int got = nameAsk(dup, p);
#ifdef ZF_DEV
        if (got == NAME_OK && devOpen(DEVO_NAME) && p.find(L"zqj-guasto") != std::wstring::npos) got = NAME_UNKNOWN;
#endif
        CloseHandle(dup); // prima di dire che ha finito: la chiusura dell'ultimo handle può aspettare lo stesso lock
        AcquireSRWLockExclusive(&j.lock);
        if (epoch != j.epoch) { // abbandonato: la lettura è di un altro thread
            ReleaseSRWLockExclusive(&j.lock);
            nameStuckRemove(it.pid, it.value);
            return;
        }
        j.asking = false;
        if (got == NAME_UNKNOWN) j.skipped = true;
        else if (got == NAME_OK) {
            if (j.all()) j.paths.push_back(p);
            else if (pathHit(p, j.match, j.folder) || pathHit(p, j.matchNt, j.folder)) j.found.insert(it.pid);
            else if (pathAlias(p, j.match, j.folder)) j.alias = true;
        }
        j.next++;
    }
    ReleaseSRWLockExclusive(&j.lock);
    SetEvent(j.done); // niente workPost: il risultato lo prende il thread che aspetta, non la finestra
}

static bool nameStart(const std::shared_ptr<NameJob>& j) {
    std::unique_ptr<std::shared_ptr<NameJob>> a(new std::shared_ptr<NameJob>(j));
    return workStart<nameRun>(a);
}

// Legge i nomi di j.items; al ritorno i risultati sono di chi chiama. Falso se un thread non parte (la
// lettura resta a metà; GetLastError dice perché). Aspetta: si chiama da un thread di lavoro, nel suo turno (NameTurn)
static bool nameResolve(const std::shared_ptr<NameJob>& j) {
    if (j->items.empty()) return true;
    j->done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!j->done) return false;
    for (;;) {
        if (!nameStart(j)) return false;
        for (size_t last = SIZE_MAX;;) {
            if (WaitForSingleObject(j->done, ui::OPEN_NAME_WAIT) == WAIT_OBJECT_0) return true;
            AcquireSRWLockExclusive(&j->lock);
            if (j->asking && j->next == last) { // fermo sullo stesso handle da un'attesa intera
                nameStuckAdd(j->items[last].pid, j->items[last].value, j->dup); // sotto il lock: il thread non può già toglierlo
                j->epoch++;
                j->asking = false;
                j->skipped = true;
                j->next++;
                ReleaseSRWLockExclusive(&j->lock);
                break; // un thread nuovo, dal successivo
            }
            // Solo un handle già in domanda: un thread non ancora partito non fa scattare l'attesa
            last = j->asking ? j->next : SIZE_MAX;
            ReleaseSRWLockExclusive(&j->lock);
        }
    }
}

// --- il percorso scritto -------------------------------------------------------------------------------------
// Il percorso che il filtro contiene, com'è da cercare; vuoto se non è un percorso: "C:\…" o "\\server…", anche tra
// virgolette ("Copia come percorso"), con "/" o con "\\?\" davanti. Non "\\.\" né le pipe: aperte per chiedere chi
// le usa prenderebbero il posto di un client vero
static std::wstring holdPathOf(const std::wstring& f) {
    size_t a = 0, b = f.size();
    auto skip = [](wchar_t c) { return c == L'"' || iswspace(c); };
    while (a < b && skip(f[a])) a++;
    while (b > a && skip(f[b - 1])) b--;
    std::wstring p = f.substr(a, b - a);
    std::replace(p.begin(), p.end(), L'/', L'\\');
    p = pathPlain(p.c_str(), p.size());
    if (p.size() >= 3 && iswalpha(p[0]) && p[1] == L':' && p[2] == L'\\') return p;
    if (!pathNet(p) || p[2] == L'\\' || p[2] == L'.' || p[2] == L'?') return std::wstring();
    size_t share = p.find(L'\\', 2);
    if (share != std::wstring::npos) {
        const std::wstring s = p.substr(share + 1, p.find(L'\\', share + 1) - share - 1);
        if (!_wcsicmp(s.c_str(), L"pipe") || !_wcsicmp(s.c_str(), L"mailslot")) return std::wstring();
    }
    return p;
}
