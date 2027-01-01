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

// Il percorso come lo scrive l'utente: senza "\\?\" davanti, e "\\?\UNC\server" come "\\server"
static std::wstring pathPlain(const wchar_t* p, size_t n) {
    if (n >= 8 && !_wcsnicmp(p, L"\\\\?\\UNC\\", 8)) return L"\\" + std::wstring(p + 7, n - 7);
    if (n >= 4 && !wcsncmp(p, L"\\\\?\\", 4)) return std::wstring(p + 4, n - 4);
    return std::wstring(p, n);
}

struct NameItem { HANDLE proc; ULONG_PTR pid, value; }; // proc: aperto con PROCESS_DUP_HANDLE, resta di chi chiama

// Una lettura di nomi. La tengono in vita chi chiama e ogni thread di servizio (anche abbandonato), che dopo
// l'abbandono non tocca più niente: né i risultati né gli handle dei processi, che chi chiama chiude
struct NameJob {
    std::vector<NameItem> items;
    std::wstring match;  // vuoto: tutti i percorsi; se no solo chi ha il percorso, o sotto di lui se folder
    bool folder = false;
    HANDLE done = nullptr;
    SRWLOCK lock = SRWLOCK_INIT; // ciò che segue
    size_t next = 0;             // l'handle in lavorazione
    unsigned epoch = 0;          // cambia a ogni abbandono: il thread di prima lo vede e smette
    bool asking = false;         // il thread sta chiedendo il nome di items[next], fuori dal lock
    HANDLE dup = nullptr;        // la copia di [z]t su cui lo chiede
    bool skipped = false;        // qualche nome non si è saputo
    std::vector<std::wstring> paths;       // match vuoto
    std::unordered_set<ULONG_PTR> found;   // match: i PID che tengono aperto il percorso
    ~NameJob() { if (done) CloseHandle(done); }
};

// Gli handle su cui un thread abbandonato è ancora fermo. Senza distruttori: un thread che torna mentre [z]t
// si chiude trova ancora l'elenco
static SRWLOCK g_stuckLock = SRWLOCK_INIT;
static struct { ULONG_PTR pid, value; HANDLE own; } g_stuck[ui::OPEN_STUCK_MAX]; // own: la copia di [z]t
static int g_stuckN = 0;
// Una lettura di nomi alla volta: due insieme (due ricerche, o una ricerca e il dettaglio) abbandonerebbero
// lo stesso handle due volte e passerebbero il tetto. Aspettano solo thread di lavoro
static SRWLOCK g_resolveLock = SRWLOCK_INIT;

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
// (GetFileType non la fa). Si chiama solo dal thread di servizio
static bool nameAsk(HANDLE h, std::wstring& out) {
    if (GetFileType(h) != FILE_TYPE_DISK) return false;
    wchar_t p[ui::OPEN_PATH_MAX];
    DWORD n = GetFinalPathNameByHandleW(h, p, ui::OPEN_PATH_MAX, FILE_NAME_NORMALIZED);
    if (!n) return false;
    if (n >= ui::OPEN_PATH_MAX) { // più lungo del posto: si richiede con la misura data, o il file mancherebbe senza dirlo
        std::vector<wchar_t> big((size_t)n + 1);
        DWORD m = GetFinalPathNameByHandleW(h, big.data(), n + 1, FILE_NAME_NORMALIZED);
        if (!m || m > n) return false;
        out = pathPlain(big.data(), m);
        return true;
    }
    out = pathPlain(p, n);
    return true;
}

static void nameRun(std::unique_ptr<std::shared_ptr<NameJob>> own) {
    NameJob& j = **own;
    AcquireSRWLockExclusive(&j.lock);
    const unsigned epoch = j.epoch;
    std::wstring p;
    while (j.next < j.items.size()) {
        NameItem it = j.items[j.next];
        HANDLE dup;
        if (!j.match.empty() && j.found.count(it.pid)) { j.next++; continue; } // del processo si sa già
        if (nameStuckOrFull(it.pid, it.value)) { j.skipped = true; j.next++; continue; }
        if (!DuplicateHandle(it.proc, (HANDLE)it.value, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS)) { j.next++; continue; }
        j.asking = true;
        j.dup = dup;
        ReleaseSRWLockExclusive(&j.lock);
        bool got = nameAsk(dup, p);
        CloseHandle(dup); // prima di dire che ha finito: la chiusura dell'ultimo handle può aspettare lo stesso lock
        AcquireSRWLockExclusive(&j.lock);
        if (epoch != j.epoch) { // abbandonato: la lettura è di un altro thread
            ReleaseSRWLockExclusive(&j.lock);
            nameStuckRemove(it.pid, it.value);
            return;
        }
        j.asking = false;
        if (got) {
            if (j.match.empty()) j.paths.push_back(p);
            else {
                size_t n = j.match.size();
                if (p.size() >= n && !_wcsnicmp(p.c_str(), j.match.c_str(), n) && (p.size() == n || (j.folder && (p[n] == L'\\' || j.match.back() == L'\\'))))
                    j.found.insert(it.pid);
            }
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

static bool nameResolveLocked(const std::shared_ptr<NameJob>& j) {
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

// Legge i nomi di j.items; al ritorno i risultati sono di chi chiama. Falso se un thread non parte (la
// lettura resta a metà; GetLastError dice perché). Aspetta: si chiama da un thread di lavoro
static bool nameResolve(const std::shared_ptr<NameJob>& j) {
    if (j->items.empty()) return true;
    AcquireSRWLockExclusive(&g_resolveLock);
    bool ok = nameResolveLocked(j);
    DWORD err = ok ? 0 : GetLastError();
    ReleaseSRWLockExclusive(&g_resolveLock);
    SetLastError(err);
    return ok;
}
