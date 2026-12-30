// [z]f — il disco del confronto: il contenuto di due file e le differenze dentro due cartelle (DESIGN §10,
// "Che cosa vuol dire diverso" e §7, "Gli stati che arrivano dopo").
//
// Solo sui thread di lavoro (CLAUDE.md, principio 3): niente qui si chiama dal thread dell'interfaccia, salvo
// cmpVerdictsClear (un lock e uno swap, sotto) e cmpReadThreads (solo aritmetica). Lo usano il lavoro del confronto (compare.cpp, cmpDeepRun) e la
// copia del confronto (fileops.cpp, runSync) che ricontrolla il disco. Che cosa basta sapere per dire uguale o diverso lo decide cmpSameFile (app.h); qui si legge quando
// non basta.
//
// Il contenuto di due file si confronta leggendoli a blocchi e fermandosi al primo blocco diverso, non con un
// hash: servirebbe leggere tutti e due fino in fondo anche quando differiscono in cima, e due hash uguali non
// sono due file uguali (prove\confronto-contenuto-misura.cpp: l'hash costa quanto la lettura più la CPU, il
// confronto dei blocchi niente di più). Quello che l'hash avrebbe dato in più, ricordare un file già letto, lo dà
// la memoria degli esiti (cmpVerdictGet/Put): la stessa coppia, con le stesse date e dimensioni, non si rilegge
// quando una cartella si rilegge per una notifica.

// --- la memoria degli esiti -------------------------------------------------------------------------------

// Le finestre del processo col confronto acceso (cmpOn, cmpOff, cmpWinGone: compare.cpp). Gli esiti ricordati sono di
// tutte, e si liberano quando l'ultima lo spegne o viene chiusa; con nessuna finestra non si scrive più niente
// (cmpVerdictPut): un thread di lavoro che finisce dopo la chiusura non rimette gli esiti che cmpVerdictsClear ha tolto
static volatile LONG g_cmpOnWins = 0;

// Una per processo, di tutte le finestre e di tutti i thread: il lock è uno SRWLOCK (nessun init, nessuna chiusura)
using CmpVerdictMap = std::unordered_map<uint64_t, uint8_t>; // chiave: hash a 64 bit dei due percorsi, delle dimensioni e delle date
static struct CmpVerdicts {
    SRWLOCK lock = SRWLOCK_INIT;
    CmpVerdictMap m;
} g_cmpV;

static std::wstring cmpLower(const std::wstring& s) {
    std::wstring r = s;
    if (!r.empty()) CharLowerBuffW(&r[0], (DWORD)r.size());
    return r;
}

// I percorsi sono in minuscolo nella chiave: il lavoro lungo apre il nome dell'altro lato, la copia (runSync) quello
// della sorgente, e due nomi che differiscono per le maiuscole sono lo stesso file
static uint64_t cmpVerdictKeyLow(const std::wstring& a, uint64_t sa, uint64_t ma, const std::wstring& b, uint64_t sb, uint64_t mb) {
    if (b < a) return cmpVerdictKeyLow(b, sb, mb, a, sa, ma); // la coppia non ha un verso: Copia ← la chiede al contrario
    uint64_t h = dsHashAdd(kDsHashStart, a.data(), a.size());
    h = dsHashAdd(h, L"|", 1);
    h = dsHashAdd(h, b.data(), b.size());
    const uint64_t nums[4] = { sa, ma, sb, mb };
    h = dsHashAdd(h, (const wchar_t*)nums, 4 * sizeof(uint64_t) / sizeof(wchar_t)); // i 32 byte come 16 caratteri
    return dsHashEnd(h);
}
static uint64_t cmpVerdictKey(const std::wstring& a, uint64_t sa, uint64_t ma, const std::wstring& b, uint64_t sb, uint64_t mb) {
    return cmpVerdictKeyLow(cmpLower(a), sa, ma, cmpLower(b), sb, mb);
}
static bool cmpVerdictGet(uint64_t key, uint8_t& v) {
    AcquireSRWLockShared(&g_cmpV.lock);
    auto it = g_cmpV.m.find(key);
    bool ok = it != g_cmpV.m.end();
    if (ok) v = it->second;
    ReleaseSRWLockShared(&g_cmpV.lock);
    return ok;
}
// Dopo una copia che ha scritto file: la data si conserva, quindi la chiave di prima potrebbe essere ancora la
// stessa (stessa dimensione e data, contenuto diverso). Si tolgono solo le coppie copiate (cmpVerdictDrop): il
// resto del confronto non si rilegge
static void cmpVerdictDrop(const std::vector<uint64_t>& keys) {
    if (keys.empty()) return;
    std::vector<CmpVerdictMap::node_type> nodes; // i nodi si liberano dopo il lock: chi lo aspetta (il lavoro lungo, cmpVerdictsClear dal thread UI) non aspetta anche le liberazioni
    nodes.reserve(keys.size());
    AcquireSRWLockExclusive(&g_cmpV.lock);
    for (uint64_t k : keys) nodes.push_back(g_cmpV.m.extract(k)); // un nodo vuoto se la chiave non c'è
    ReleaseSRWLockExclusive(&g_cmpV.lock);
}
// Il confronto si è spento in tutte le finestre (cmpOff): gli esiti ricordati sono memoria tenuta per niente (un
// nodo di unordered_map, qualche decina di byte, fino a CMP_VERDICT_MAX). Il vuoto si prende sotto il lock e i
// nodi si liberano fuori, su un thread se sono tanti (decine di migliaia di piccole liberazioni). Si chiama dal
// thread dell'interfaccia (un lock e uno swap): in questo file lo fa anche cmpReadThreads, solo aritmetica
struct CmpVerdictTrash { CmpVerdictMap m; };
static void cmpVerdictTrashRun(std::unique_ptr<CmpVerdictTrash>) {} // i nodi si liberano quando il parametro esce
static void cmpVerdictsClear() {
    std::unique_ptr<CmpVerdictTrash> t(new CmpVerdictTrash());
    AcquireSRWLockExclusive(&g_cmpV.lock);
    t->m.swap(g_cmpV.m);
    ReleaseSRWLockExclusive(&g_cmpV.lock);
    if (t->m.size() > ui::CMP_VERDICT_TRASH_N) workStart<cmpVerdictTrashRun>(t); // se il thread non parte, i nodi si liberano qui
}
static void cmpVerdictPut(uint64_t key, uint8_t v) {
    std::unique_ptr<CmpVerdictMap> full; // i nodi si liberano dopo il lock: chi aspetta il lock (cmpVerdictsClear dal thread UI) non aspetta anche loro
    AcquireSRWLockExclusive(&g_cmpV.lock);
    if (g_cmpOnWins <= 0) { ReleaseSRWLockExclusive(&g_cmpV.lock); return; } // l'ultima finestra si è chiusa mentre si leggeva: nessuno li userebbe
    if (g_cmpV.m.size() >= ui::CMP_VERDICT_MAX) { // tanto vale ricominciare: una coppia riletta costa meno di una pulizia a pezzi
        full.reset(new CmpVerdictMap());
        g_cmpV.m.swap(*full);
    }
    g_cmpV.m[key] = v;
    ReleaseSRWLockExclusive(&g_cmpV.lock);
}

// --- due file ---------------------------------------------------------------------------------------------

// I blocchi di lettura di un thread: due, uno per file, presi alla prima lettura (un giro di soli attributi non ne
// ha bisogno) e riusati per ogni coppia
struct CmpIo {
    std::unique_ptr<uint8_t[]> buf;
    uint8_t* bytes() {
        if (!buf) buf.reset(new uint8_t[2 * ui::CMP_READ_BLOCK]); // senza azzerarli: le pagine che un file piccolo non tocca non costano memoria
        return buf.get();
    }
};
// Quanti file si leggono insieme (cmpParallel) e con che priorità vanno i thread che leggono. Il numero nell'app lo sceglie
// cmpDeepStart (cmpReadThreads), g_cmpThreads è il predefinito di CmpGroup; nei programmi di prove\ che definiscono
// ZF_MISURA sono due variabili, e la misura (confronto-contenuto-misura.cpp) le prova a una a una
// Il confronto lo ha chiesto l'utente e lo sta aspettando: CPU sotto il normale (l'interfaccia passa davanti) e I/O
// normale, non il modo di sfondo, che rallenta le letture da disco e da rete (ARCHITETTURA, «Letture insieme, misura»)
#ifdef ZF_MISURA
static size_t g_cmpThreads = ui::CMP_READ_THREADS;
static int g_cmpPrio = THREAD_PRIORITY_BELOW_NORMAL;
#else
static constexpr size_t g_cmpThreads = ui::CMP_READ_THREADS;
static constexpr int g_cmpPrio = THREAD_PRIORITY_BELOW_NORMAL;
#endif
static_assert(ui::CMP_READ_THREADS_SLOW <= ui::CMP_READ_THREADS_MAX && ui::CMP_READ_THREADS_MAX <= MAXIMUM_WAIT_OBJECTS, "i thread di lettura si aspettano tutti insieme");

// Quanti file si leggono insieme secondo il tipo delle unità dei due lati (GetDriveType, da pathDriveType): su un disco
// ottico uno alla volta, perché la testina salterebbe da un file all'altro (deduzione, non misurata: DESIGN §10); in
// rete tanti, ogni file costa un'attesa
static size_t cmpReadThreads(UINT a, UINT b) {
    if (a == DRIVE_CDROM || b == DRIVE_CDROM) return ui::CMP_READ_THREADS_OPTICAL;
    return a == DRIVE_REMOTE || b == DRIVE_REMOTE ? ui::CMP_READ_THREADS_SLOW : ui::CMP_READ_THREADS;
}

// Il gruppo di thread di lettura di un lavoro lungo (cmpDeepRun: una volta per lavoro, non per gruppo di file): nasce alla
// prima cmpParallel e vive fino alla fine del lavoro, con i suoi CmpIo (i 2 MB di lettura di ogni thread, presi una volta).
// Chi chiama non legge: dà il lavoro, aspetta e, se stop() lo dice, annulla le letture appese (CancelSynchronousIo: una
// condivisione che cade). Se la lettura fosse anche sua, quella non si annullerebbe e il lavoro durerebbe quanto il
// timeout della rete. Per i file di una condivisione di rete un file alla volta costa un giro di andata e ritorno per
// ogni apertura e lettura, e più richieste insieme li coprono (ARCHITETTURA, «Letture insieme, misura»). Solo per il
// lavoro lungo, su un thread: i thread hanno la priorità di chi li ha chiesti (g_cmpPrio)
struct CmpGroup {
    SRWLOCK lock = SRWLOCK_INIT;
    CONDITION_VARIABLE wake = CONDITION_VARIABLE_INIT, idle = CONDITION_VARIABLE_INIT; // ai thread: c'è un giro; a chi chiama: finito
    HANDLE th[ui::CMP_READ_THREADS_MAX] = {};
    size_t nth = 0, want = 0, busy = 0, n = 0; // thread partiti, quanti se ne vogliono, quelli che lavorano ancora, elementi del giro
    void (*run)(void*, size_t, CmpIo&) = nullptr;
    void* ctx = nullptr;
    volatile LONG64 next = 0;
    uint64_t round = 0;
    bool quit = false, started = false;
    explicit CmpGroup(size_t threads = g_cmpThreads) : want(std::min<size_t>(threads, ui::CMP_READ_THREADS_MAX)) {}
    CmpGroup(const CmpGroup&) = delete;
    CmpGroup& operator=(const CmpGroup&) = delete;
    ~CmpGroup() {
        if (!nth) return;
        AcquireSRWLockExclusive(&lock);
        quit = true;
        ReleaseSRWLockExclusive(&lock);
        WakeAllConditionVariable(&wake);
        WaitForMultipleObjects((DWORD)nth, th, TRUE, INFINITE); // sono ferme: ogni giro si aspetta fino all'ultimo thread
        for (size_t k = 0; k < nth; k++) CloseHandle(th[k]);
    }
};
static DWORD WINAPI cmpGroupProc(void* p) {
    CmpGroup* g = (CmpGroup*)p;
    SetThreadPriority(GetCurrentThread(), g_cmpPrio);
    CmpIo io;
    uint64_t seen = 0;
    for (;;) {
        AcquireSRWLockExclusive(&g->lock);
        while (!g->quit && g->round == seen) SleepConditionVariableSRW(&g->wake, &g->lock, INFINITE, 0);
        if (g->quit) { ReleaseSRWLockExclusive(&g->lock); return 0; }
        seen = g->round;
        void (*run)(void*, size_t, CmpIo&) = g->run;
        void* ctx = g->ctx;
        const size_t n = g->n;
        ReleaseSRWLockExclusive(&g->lock);
        for (;;) {
            size_t i = (size_t)InterlockedIncrement64(&g->next) - 1;
            if (i >= n) break;
            run(ctx, i, io);
        }
        AcquireSRWLockExclusive(&g->lock);
        if (--g->busy == 0) WakeConditionVariable(&g->idle);
        ReleaseSRWLockExclusive(&g->lock);
    }
}
// Chi guarda un lavoro lungo mentre va (l'avanzamento, compare.cpp): tick() sul thread del lavoro, mentre aspetta i lettori
// (a passi di CMP_WAIT_MS) o visita una cartella; pairDone() su un lettore a ogni coppia di file decisa, letta o già
// ricordata. Nessuno, per le misure di prove\: CmpNoWatch
struct CmpNoWatch {
    void tick() {}
    void pairDone() {}
};
template <class Tick> struct CmpWatch {
    volatile LONG64* pairs;
    Tick& onTick;
    void tick() { onTick(); }
    void pairDone() { InterlockedIncrement64(pairs); }
};

// Il lavoro su n elementi diviso tra i thread del gruppo: fn(i, io) per ogni i, ognuno col suo CmpIo
template <class Stop, class Fn, class Watch = CmpNoWatch>
static void cmpParallel(CmpGroup& g, size_t n, Stop&& stop, Fn&& fn, Watch&& watch = Watch()) {
    if (n == 0) return;
    if (!g.started) {
        g.started = true;
        for (size_t k = 0; k < g.want; k++) {
            HANDLE t = CreateThread(nullptr, 0, cmpGroupProc, &g, 0, nullptr);
            if (t) g.th[g.nth++] = t;
        }
    }
    if (!g.nth) { // nessun thread parte: legge chi chiama, senza poter annullare la lettura
        CmpIo io;
        for (size_t i = 0; i < n && !stop(); i++) { fn(i, io); watch.tick(); }
        return;
    }
    AcquireSRWLockExclusive(&g.lock);
    g.run = [](void* c, size_t i, CmpIo& io) { (*(std::remove_reference_t<Fn>*)c)(i, io); };
    g.ctx = (void*)&fn;
    g.n = n;
    g.next = 0;
    g.busy = g.nth;
    g.round++;
    ReleaseSRWLockExclusive(&g.lock);
    WakeAllConditionVariable(&g.wake);
    AcquireSRWLockExclusive(&g.lock);
    while (g.busy) {
        // L'attesa guarda stop(): superata la generazione, una lettura rimasta appesa si annulla
        if (!SleepConditionVariableSRW(&g.idle, &g.lock, ui::CMP_WAIT_MS, 0) && stop())
            for (size_t k = 0; k < g.nth; k++) CancelSynchronousIo(g.th[k]);
        if (!g.busy) break;
        ReleaseSRWLockExclusive(&g.lock); // il giro va avanti intanto: un lettore che finisce non aspetta chi guarda
        watch.tick();
        AcquireSRWLockExclusive(&g.lock);
    }
    ReleaseSRWLockExclusive(&g.lock);
}
enum : uint8_t { CMR_DIFF = 0, CMR_SAME, CMR_FAIL, CMR_STOP }; // esito della lettura di due file: diversi, uguali, illeggibili, interrotta

static HANDLE cmpOpen(const std::wstring& p) {
    return CreateFileW(longPath(p).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                       OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
}

// Legge fino a want byte, ripetendo la lettura finché il file non finisce: su una condivisione di rete o con un filtro
// una ReadFile può dare meno byte di quelli chiesti senza che il file sia finito, e due letture corte di misure diverse
// non sono due file diversi. got < want solo alla fine del file; false se la lettura fallisce
static bool cmpReadFull(HANDLE h, uint8_t* buf, DWORD want, DWORD& got) {
    got = 0;
    while (got < want) {
        DWORD n = 0;
        if (!ReadFile(h, buf + got, want - got, &n, nullptr)) return false;
        if (n == 0) break; // fine del file
        got += n;
    }
    return true;
}

// Due file della stessa dimensione (size): lo stesso contenuto? sa/ma e sb/mb sono dimensioni e date che chi chiama
// ha già letto (il tempo con cui si ricorda l'esito); stop() dice a ogni blocco se il lavoro è superato; read, se
// c'è, somma i byte letti. Dal file di sinistra e da quello di destra si legge un blocco per volta, in tutti e due
// i casi fino al primo blocco diverso
template <class Stop>
static uint8_t cmpFilesEqual(CmpIo& io, const std::wstring& a, uint64_t sa, uint64_t ma, const std::wstring& b, uint64_t sb, uint64_t mb,
                             Stop&& stop, uint64_t* read = nullptr) {
    if (sa != sb) return CMR_DIFF;
    const uint64_t key = cmpVerdictKey(a, sa, ma, b, sb, mb);
    uint8_t v = 0;
    if (cmpVerdictGet(key, v)) return v;
    if (sa == 0) return CMR_SAME; // vuoti
    HANDLE ha = cmpOpen(a);
    if (ha == INVALID_HANDLE_VALUE) return CMR_FAIL;
    HANDLE hb = cmpOpen(b);
    if (hb == INVALID_HANDLE_VALUE) { CloseHandle(ha); return CMR_FAIL; }
    uint8_t* pa = io.bytes();
    uint8_t* pb = pa + ui::CMP_READ_BLOCK;
    uint8_t res = CMR_SAME;
    for (uint64_t left = sa; left > 0;) {
        if (stop()) { res = CMR_STOP; break; }
        DWORD want = (DWORD)std::min<uint64_t>(left, ui::CMP_READ_BLOCK), ga = 0, gb = 0;
        if (!cmpReadFull(ha, pa, want, ga) || !cmpReadFull(hb, pb, want, gb)) { res = CMR_FAIL; break; }
        if (read) *read += ga;
        if (ga != gb) { res = CMR_DIFF; break; }           // uno dei due è cambiato mentre si leggeva
        if (ga == 0) { res = CMR_DIFF; break; }            // finito prima della dimensione che si sapeva: è cambiato
        if (memcmp(pa, pb, ga) != 0) { res = CMR_DIFF; break; }
        left -= ga;
    }
    CloseHandle(ha);
    CloseHandle(hb);
    if (res == CMR_SAME || res == CMR_DIFF) cmpVerdictPut(key, res);
    return res;
}

// --- due cartelle -----------------------------------------------------------------------------------------

struct CmpDirItem { std::wstring name; uint32_t attr = 0; uint64_t size = 0, mtime = 0; };

// Le voci di una cartella (senza . e ..); false se non si legge. Smette appena ne ha lette più di maxItems (chi
// chiama conta contro il tetto e dice «oltre»): una cartella da milioni di voci non occupa la memoria per intero
// prima di accorgersene
template <class Watch = CmpNoWatch>
static bool cmpDirRead(const std::wstring& path, std::vector<CmpDirItem>& out, size_t maxItems, Watch&& watch = Watch()) {
    out.clear();
    std::wstring pat = longPath(path);
    pat += pat.back() == L'\\' ? L"*" : L"\\*";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(pat.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return false;
    do {
        const wchar_t* nm = fd.cFileName;
        if (nm[0] == L'.' && (!nm[1] || (nm[1] == L'.' && !nm[2]))) continue;
        CmpDirItem it;
        it.name = nm;
        it.attr = fd.dwFileAttributes;
        it.size = ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        it.mtime = ((uint64_t)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime;
        out.push_back(std::move(it));
        if (out.size() > maxItems) { FindClose(h); return true; }
        if (out.size() % ui::CMP_DIR_TICK_N == 0) watch.tick(); // una cartella grande (in rete, secondi) non ferma l'avanzamento
    } while (FindNextFileW(h, &fd));
    DWORD err = GetLastError();
    FindClose(h);
    return err == ERROR_NO_MORE_FILES;
}

// Chiede gli attributi di una cartella: NTFS ne riporta allora l'orario nell'elenco di quella sopra, se è cambiata
// dall'ultima apertura (cmpDeepRun lo fa per tutte, prima di visitarle)
static void cmpDirTouch(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    GetFileAttributesExW(longPath(path).c_str(), GetFileExInfoStandard, &d);
}

enum : uint8_t { CMT_SAME = 0, CMT_DIFF, CMT_OVER, CMT_STOP }; // esito di una visita: niente di diverso, una differenza, oltre i tetti o illeggibile, interrotta

// Quanto lavoro ha fatto una visita (per F12 e per le misure)
struct CmpTreeStats { uint64_t entries = 0, bytes = 0; };

// Le cartelle a e b hanno qualcosa di diverso o che manca da una parte? Una visita che si ferma alla prima
// differenza: prima tutta la struttura (nomi, tipi, dimensioni e, senza contenuto, le date: niente di tutto questo
// costa una lettura di file), poi, solo se non si è trovato niente, il contenuto dei file che solo il contenuto
// distingue: prima quelli con la data diversa, dai più piccoli, poi gli altri. I collegamenti e le junction non si
// seguono (come i totali, dirsize.cpp): ci sono da tutte e due le parti, e basta. Oltre uno dei tetti
// (ui::CMP_DIR_MAX_ENTRIES, ui::CMP_DIR_MAX_READ) o con una cartella illeggibile: CMT_OVER, che non vuol dire uguale
template <class Stop, class Watch = CmpNoWatch>
static uint8_t cmpTree(CmpGroup& grp, const std::wstring& a, const std::wstring& b, bool byContent, Stop&& stop, CmpTreeStats& st,
                       Watch&& watch = Watch()) {
    struct Pair { std::wstring a, b; uint64_t size, ma, mb; };
    std::vector<Pair> reads;
    std::vector<std::wstring> todo{ std::wstring() }; // i percorsi relativi delle cartelle ancora da visitare
    std::vector<CmpDirItem> la, lb;
    std::unordered_map<std::wstring, uint32_t> byName;
    bool failed = false;
    while (!todo.empty()) {
        if (stop()) return CMT_STOP;
        watch.tick();
#ifdef ZF_DEV
        // Prove (confronto-messaggi-prova.py avanzamento): ZF_CARTELLA_LENTA=<ms> allunga la visita di ogni sottocartella
        testDelay(L"ZF_CARTELLA_LENTA");
#endif
        std::wstring rel = std::move(todo.back());
        todo.pop_back();
        std::wstring pa = rel.empty() ? a : joinPath(a, rel.c_str()), pb = rel.empty() ? b : joinPath(b, rel.c_str());
        const size_t room = (size_t)(ui::CMP_DIR_MAX_ENTRIES - std::min<uint64_t>(st.entries, ui::CMP_DIR_MAX_ENTRIES)); // quanto resta dei tetti
        if (!cmpDirRead(pa, la, room, watch) || !cmpDirRead(pb, lb, room, watch)) { failed = true; continue; }
        if (la.size() != lb.size()) return CMT_DIFF; // il numero di voci basta, prima di contarle contro i tetti
        st.entries += la.size() + lb.size();
        if (st.entries > ui::CMP_DIR_MAX_ENTRIES) return CMT_OVER;
        byName.clear();
        byName.reserve(lb.size());
        for (uint32_t i = 0; i < lb.size(); i++) byName.emplace(cmpLower(lb[i].name), i);
        if (byName.size() != lb.size()) { failed = true; continue; } // due nomi che differiscono solo per le maiuscole (cartella con maiuscole): non si decide
        for (const CmpDirItem& x : la) {
            auto it = byName.find(cmpLower(x.name));
            if (it == byName.end()) return CMT_DIFF;
            const CmpDirItem& y = lb[it->second];
            bool dx = (x.attr & FILE_ATTRIBUTE_DIRECTORY) != 0, dy = (y.attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
            if (dx != dy) return CMT_DIFF;
            if (dx) {
                bool rx = (x.attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0, ry = (y.attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
                if (rx != ry) return CMT_DIFF;
                if (onlineOnly(x.attr) || onlineOnly(y.attr)) { failed = true; continue; } // cartella solo online: elencarla la scaricherebbe
                if (!rx) todo.push_back(rel.empty() ? x.name : joinPath(rel, x.name.c_str()));
                continue;
            }
            uint8_t v = cmpSameFile(x.size, x.mtime, y.size, y.mtime, byContent);
            if (v == CMF_DIFF) return CMT_DIFF;
            if (v == CMF_READ && (onlineOnly(x.attr) || onlineOnly(y.attr))) { failed = true; continue; } // solo online: leggerlo lo scaricherebbe
            if (v == CMF_READ) reads.push_back(Pair{ joinPath(pa, x.name.c_str()), joinPath(pb, y.name.c_str()), x.size, x.mtime, y.mtime });
        }
    }
    std::sort(reads.begin(), reads.end(), [](const Pair& p, const Pair& q) { return p.size < q.size; });
    // Il tetto dei byte letti: solo i file più piccoli che ci stanno (la somma è nota prima di leggere, quindi
    // il risultato non dipende da quale thread arriva prima); gli altri restano non verificati
    uint64_t planned = 0;
    size_t take = 0;
    while (take < reads.size() && planned + reads[take].size <= ui::CMP_DIR_MAX_READ) planned += reads[take++].size;
    if (take < reads.size()) failed = true;
    // Tra quelli scelti, prima le coppie con la data diversa: sono le più probabili da trovare diverse, e la prima
    // differenza ferma la visita. Dentro i due gruppi resta l'ordine per dimensione
    std::stable_partition(reads.begin(), reads.begin() + take,
                          [](const Pair& p) { return cmpSameFile(p.size, p.ma, p.size, p.mb, false) == CMF_DIFF; });
    std::vector<uint8_t> res(take, CMR_STOP);
    std::vector<uint64_t> got(take, 0);
    volatile LONG found = 0; // una differenza trovata da un thread ferma gli altri
    auto halt = [&] { return found != 0 || stop(); };
    cmpParallel(grp, take, halt, [&](size_t i, CmpIo& w) {
        if (halt()) return;
#ifdef ZF_DEV
        // Prove (confronto-messaggi-prova.py ferma): ZF_CONFRONTO_FILE_LENTO=<ms> allunga la lettura di ogni coppia di una visita
        testDelay(L"ZF_CONFRONTO_FILE_LENTO");
#endif
        const Pair& p = reads[i];
        res[i] = cmpFilesEqual(w, p.a, p.size, p.ma, p.b, p.size, p.mb, halt, &got[i]);
        if (res[i] != CMR_STOP) watch.pairDone();
        if (res[i] == CMR_DIFF) InterlockedExchange(&found, 1);
    }, watch);
    for (size_t i = 0; i < take; i++) st.bytes += got[i];
    for (size_t i = 0; i < take; i++) if (res[i] == CMR_DIFF) return CMT_DIFF;
    if (stop()) return CMT_STOP;
    for (size_t i = 0; i < take; i++) if (res[i] == CMR_FAIL) failed = true;
    return failed ? CMT_OVER : CMT_SAME;
}
