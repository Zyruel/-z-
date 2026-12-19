// [z]f — il disco del confronto: il contenuto di due file e le differenze dentro due cartelle (DESIGN §10,
// "Che cosa vuol dire diverso" e "Cartelle con differenze").
//
// Solo sui thread di lavoro (CLAUDE.md, principio 3): niente qui si chiama dal thread dell'interfaccia, salvo
// cmpVerdictsClear (un lock e uno swap, sotto). Lo usano
// il lavoro del confronto (compare.cpp, cmpDeepRun) e la copia del confronto (fileops.cpp, runSync) che ricontrolla
// il disco. Che cosa basta sapere per dire uguale o diverso lo decide cmpSameFile (app.h); qui si legge quando
// non basta.
//
// Il contenuto di due file si confronta leggendoli a blocchi e fermandosi al primo blocco diverso, non con un
// hash: servirebbe leggere tutti e due fino in fondo anche quando differiscono in cima, e due hash uguali non
// sono due file uguali (prove\confronto-contenuto-misura.cpp: l'hash costa quanto la lettura più la CPU, il
// confronto dei blocchi niente di più). Quello che l'hash avrebbe dato in più, ricordare un file già letto, lo dà
// la memoria degli esiti (cmpVerdictGet/Put): la stessa coppia, con le stesse date e dimensioni, non si rilegge
// quando una cartella si rilegge per una notifica.

// --- la memoria degli esiti -------------------------------------------------------------------------------

// Una per processo, di tutte le finestre e di tutti i thread: il lock è uno SRWLOCK (nessun init, nessuna chiusura)
static struct CmpVerdicts {
    SRWLOCK lock = SRWLOCK_INIT;
    std::unordered_map<uint64_t, uint8_t> m; // chiave: hash a 64 bit dei due percorsi, delle dimensioni e delle date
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
    AcquireSRWLockExclusive(&g_cmpV.lock);
    for (uint64_t k : keys) g_cmpV.m.erase(k);
    ReleaseSRWLockExclusive(&g_cmpV.lock);
}
// Il confronto si è spento in tutte le finestre (cmpOff): gli esiti ricordati sono memoria tenuta per niente (un
// nodo di unordered_map, qualche decina di byte, fino a CMP_VERDICT_MAX). Il vuoto si prende sotto il lock e i
// nodi si liberano fuori, su un thread se sono tanti (decine di migliaia di piccole liberazioni). Si chiama dal
// thread dell'interfaccia: è l'unica funzione di questo file che lo fa (un lock e uno swap)
using CmpVerdictMap = std::unordered_map<uint64_t, uint8_t>;
struct CmpVerdictTrash { CmpVerdictMap m; };
static void cmpVerdictTrashRun(std::unique_ptr<CmpVerdictTrash>) {} // i nodi si liberano quando il parametro esce
static void cmpVerdictsClear() {
    std::unique_ptr<CmpVerdictTrash> t(new CmpVerdictTrash());
    AcquireSRWLockExclusive(&g_cmpV.lock);
    t->m.swap(g_cmpV.m);
    ReleaseSRWLockExclusive(&g_cmpV.lock);
    if (t->m.size() > 4096) workStart<cmpVerdictTrashRun>(t); // se il thread non parte, i nodi si liberano qui
}
static void cmpVerdictPut(uint64_t key, uint8_t v) {
    std::unique_ptr<CmpVerdictMap> full; // i nodi si liberano dopo il lock: chi aspetta il lock (cmpVerdictsClear dal thread UI) non aspetta anche loro
    AcquireSRWLockExclusive(&g_cmpV.lock);
    if (g_cmpV.m.size() >= ui::CMP_VERDICT_MAX) { // tanto vale ricominciare: una coppia riletta costa meno di una pulizia a pezzi
        full.reset(new CmpVerdictMap());
        g_cmpV.m.swap(*full);
    }
    g_cmpV.m[key] = v;
    ReleaseSRWLockExclusive(&g_cmpV.lock);
}

// --- due file ---------------------------------------------------------------------------------------------

// I blocchi di lettura di un thread: due, uno per file, allocati una volta e riusati per ogni coppia
struct CmpIo {
    std::unique_ptr<uint8_t[]> buf; // senza azzerarli: le pagine che un file piccolo non tocca non costano memoria
    CmpIo() : buf(new uint8_t[2 * ui::CMP_READ_BLOCK]) {}
};
// Quanti file si leggono insieme (cmpParallel): la costante. Solo il programma di misura
// (prove\confronto-contenuto-misura.cpp, che definisce ZF_MISURA) li prova a uno a uno, con una variabile
#ifdef ZF_MISURA
static size_t g_cmpThreads = ui::CMP_READ_THREADS;
#else
static constexpr size_t g_cmpThreads = ui::CMP_READ_THREADS;
#endif

// Il lavoro su n elementi diviso tra più thread: fn(i, io) per ogni i, ognuno col suo CmpIo; quello che chiama
// lavora anche lui e aspetta gli altri. Per i file di una condivisione di rete un file alla volta costa un giro
// di andata e ritorno per ogni apertura e lettura (10.000 file da 4 KB: 48 s di seguito, prove\
// confronto-contenuto-misura.cpp); più richieste insieme le coprono. Solo per il lavoro di sfondo: i thread
// nuovi passano in modo di sfondo, come quello che li ha chiesti (cmpDeepRun)
template <class Fn> struct CmpPool { Fn* fn; size_t n; volatile LONG64 next; };
template <class Fn> static DWORD WINAPI cmpPoolProc(void* p) {
    CmpPool<Fn>* c = (CmpPool<Fn>*)p;
    SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
    CmpIo io;
    for (;;) {
        size_t i = (size_t)InterlockedIncrement64(&c->next) - 1;
        if (i >= c->n) break;
        (*c->fn)(i, io);
    }
    return 0;
}
template <class Stop, class Fn> static void cmpParallel(size_t n, CmpIo& mine, Stop&& stop, Fn&& fn) {
    if (n == 0) return;
    CmpPool<std::remove_reference_t<Fn>> c{ &fn, n, 0 };
    HANDLE h[ui::CMP_READ_THREADS_MAX];
    size_t started = 0, want = std::min<size_t>(std::min<size_t>(g_cmpThreads, n), ui::CMP_READ_THREADS_MAX);
    for (size_t k = 1; k < want; k++) {
        HANDLE t = CreateThread(nullptr, 0, cmpPoolProc<std::remove_reference_t<Fn>>, &c, 0, nullptr);
        if (t) h[started++] = t; // non parte: lavorano gli altri e chi chiama
    }
    for (;;) {
        size_t i = (size_t)InterlockedIncrement64(&c.next) - 1;
        if (i >= n) break;
        fn(i, mine);
    }
    if (started) {
        // L'attesa guarda stop(): superata la generazione, una lettura rimasta appesa (una condivisione che cade) dei
        // thread nostri si annulla (CancelSynchronousIo). La lettura di chi chiama, se è lei ad appendersi, no: dura
        // quanto il timeout della rete, come prima
        while (WaitForMultipleObjects((DWORD)started, h, TRUE, ui::CMP_WAIT_MS) == WAIT_TIMEOUT)
            if (stop()) for (size_t k = 0; k < started; k++) CancelSynchronousIo(h[k]);
        for (size_t k = 0; k < started; k++) CloseHandle(h[k]);
    }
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
    uint8_t* pa = io.buf.get();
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
static bool cmpDirRead(const std::wstring& path, std::vector<CmpDirItem>& out, size_t maxItems) {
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
    } while (FindNextFileW(h, &fd));
    DWORD err = GetLastError();
    FindClose(h);
    return err == ERROR_NO_MORE_FILES;
}

enum : uint8_t { CMT_SAME = 0, CMT_DIFF, CMT_OVER, CMT_STOP }; // esito di una visita: niente di diverso, una differenza, oltre i tetti o illeggibile, interrotta

// Quanto lavoro ha fatto una visita (per F12 e per le misure)
struct CmpTreeStats { uint64_t entries = 0, bytes = 0; };

// Le cartelle a e b hanno qualcosa di diverso o che manca da una parte? Una visita che si ferma alla prima
// differenza: prima tutta la struttura (nomi, tipi, dimensioni e, senza contenuto, le date: niente di tutto questo
// costa una lettura di file), poi, solo se non si è trovato niente, il contenuto dei file che solo il contenuto
// distingue, dai più piccoli. I collegamenti e le junction non si seguono (come i totali, dirsize.cpp): ci sono da
// tutte e due le parti, e basta. Oltre uno dei tetti (ui::CMP_DIR_MAX_ENTRIES, ui::CMP_DIR_MAX_READ) o con una
// cartella illeggibile: CMT_OVER, che non vuol dire uguale
template <class Stop>
static uint8_t cmpTree(CmpIo& io, const std::wstring& a, const std::wstring& b, bool byContent, Stop&& stop, CmpTreeStats& st) {
    struct Pair { std::wstring a, b; uint64_t size, ma, mb; };
    std::vector<Pair> reads;
    std::vector<std::wstring> todo{ std::wstring() }; // i percorsi relativi delle cartelle ancora da visitare
    std::vector<CmpDirItem> la, lb;
    std::unordered_map<std::wstring, uint32_t> byName;
    bool failed = false;
    while (!todo.empty()) {
        if (stop()) return CMT_STOP;
        std::wstring rel = std::move(todo.back());
        todo.pop_back();
        std::wstring pa = rel.empty() ? a : joinPath(a, rel.c_str()), pb = rel.empty() ? b : joinPath(b, rel.c_str());
        const size_t room = (size_t)(ui::CMP_DIR_MAX_ENTRIES - std::min<uint64_t>(st.entries, ui::CMP_DIR_MAX_ENTRIES)); // quanto resta dei tetti
        if (!cmpDirRead(pa, la, room) || !cmpDirRead(pb, lb, room)) { failed = true; continue; }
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
    std::vector<uint8_t> res(take, CMR_STOP);
    std::vector<uint64_t> got(take, 0);
    volatile LONG found = 0; // una differenza trovata da un thread ferma gli altri
    auto halt = [&] { return found != 0 || stop(); };
    cmpParallel(take, io, halt, [&](size_t i, CmpIo& w) {
        if (halt()) return;
        const Pair& p = reads[i];
        res[i] = cmpFilesEqual(w, p.a, p.size, p.ma, p.b, p.size, p.mb, halt, &got[i]);
        if (res[i] == CMR_DIFF) InterlockedExchange(&found, 1);
    });
    for (size_t i = 0; i < take; i++) st.bytes += got[i];
    for (size_t i = 0; i < take; i++) if (res[i] == CMR_DIFF) return CMT_DIFF;
    if (stop()) return CMT_STOP;
    for (size_t i = 0; i < take; i++) if (res[i] == CMR_FAIL) failed = true;
    return failed ? CMT_OVER : CMT_SAME;
}
