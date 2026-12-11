// [z]t — i processi: la lettura su un thread (una al secondo, il lavoro periodico di core/work.h), la
// lettura presa dal thread dell'interfaccia (onProcs), i processi come righe della tabella del motore
// (ProcRows) e l'ordine fermo (DESIGN §4). Cosa si legge e quanto costa: docs/z-t/ARCHITETTURA.md.

// --- la lettura, sul thread ------------------------------------------------------------------------
// NtQuerySystemInformation e le sue strutture come le descrive phnt (winternl.h non le ha tutte, e
// base.h è l'unico che include file di sistema): prove\processi-prova.cpp, che le ha misurate
struct NtStr { USHORT len, max; wchar_t* buf; }; // UNICODE_STRING
struct NtProc {  // SYSTEM_PROCESS_INFORMATION
    ULONG NextEntryOffset, NumberOfThreads;
    LARGE_INTEGER WorkingSetPrivateSize;
    ULONG HardFaultCount, NumberOfThreadsHighWatermark;
    ULONGLONG CycleTime;
    LARGE_INTEGER CreateTime, UserTime, KernelTime;
    NtStr ImageName;
    LONG BasePriority;
    HANDLE UniqueProcessId, InheritedFromUniqueProcessId;
    ULONG HandleCount, SessionId;
    ULONG_PTR UniqueProcessKey;
    SIZE_T PeakVirtualSize, VirtualSize;
    ULONG PageFaultCount;
    SIZE_T PeakWorkingSetSize, WorkingSetSize, QuotaPeakPagedPoolUsage, QuotaPagedPoolUsage,
        QuotaPeakNonPagedPoolUsage, QuotaNonPagedPoolUsage, PagefileUsage, PeakPagefileUsage, PrivatePageCount;
    LARGE_INTEGER ReadOperationCount, WriteOperationCount, OtherOperationCount, ReadTransferCount,
        WriteTransferCount, OtherTransferCount;
};
// SYSTEM_THREAD_INFORMATION: dopo ogni processo ne seguono NumberOfThreads, di 80 byte. Serve solo a
// riconoscere un processo sospeso: tutti i thread in attesa (ThreadState 5) per "Suspended" (WaitReason 5)
struct NtThread {
    LARGE_INTEGER KernelTime, UserTime, CreateTime;
    ULONG WaitTime;
    PVOID StartAddress;
    HANDLE ProcessId, ThreadId;
    LONG Priority, BasePriority;
    ULONG ContextSwitches, ThreadState, WaitReason;
};
static_assert(sizeof(NtProc) == 0x100 && sizeof(NtThread) == 0x50, "NtProc o NtThread non sono come li dà Windows (x64)");
static const ULONG NT_WAITING = 5, NT_WAIT_SUSPENDED = 5;
struct NtProcId { HANDLE ProcessId; NtStr ImageName; }; // SYSTEM_PROCESS_ID_INFORMATION
static const ULONG NT_PROCESSES = 5, NT_PROCESS_ID = 88;
static const LONG NT_LENGTH_MISMATCH = (LONG)0xC0000004L;
typedef LONG(NTAPI* PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);

static uint64_t procKey(DWORD pid, uint64_t created) { return ((uint64_t)pid << 32) ^ created; }

// Un processo come lo manda il thread: nome e percorso solo la prima volta che il thread lo vede
// (fresh), il resto a ogni lettura
struct ProcInfo {
    uint64_t key;
    DWORD pid;
    uint64_t ws;
    float cpu, io;
    bool fresh;
    std::wstring name, path;
    DWORD ppid = 0;
    LONG basePrio = 8;
    bool suspended = false;
};
struct ProcSnap {
    uint64_t gen = 0;
    double readMs = 0;     // la lettura sul thread, differenze comprese
    double ntMs = 0;       // di cui NtQuerySystemInformation
    bool ok = false;       // NtQuerySystemInformation ha risposto
    LONG status = 0;       // altrimenti il suo errore, per l'avviso
    bool diff = false;     // CPU e I/O calcolati: senza, la finestra tiene i valori di prima
    std::vector<ProcInfo> rows;
};
ZF_WORK(WM_APP_PROCS, ProcSnap)

// Lo stato del thread tra un giro e l'altro (il contesto del lavoro periodico): la finestra non lo
// legge mai. prev: i tempi di CPU e i byte di I/O della lettura di prima, per chiave; è anche
// l'elenco dei processi già mandati (il nome e il percorso solo ai nuovi)
struct ProcReader {
    HWND hwnd = nullptr;
    PFN_NtQSI nt = nullptr;
    std::vector<BYTE> buf;
    struct Prev { uint64_t cpu, io; };
    std::unordered_map<uint64_t, Prev> prev, next;
    double prevAt = 0;
    int cpus = 1;
    std::vector<std::pair<std::wstring, std::wstring>> devs; // \Device\HarddiskVolumeN → C:
    bool devsFresh = false; // devs già riletta in questo giro
};

// \Device\HarddiskVolume3\… → C:\… (le unità lette alla prima chiamata, sul thread). Un percorso che
// nessuna unità conosce le fa rileggere, una volta per giro (devsFresh): una chiavetta inserita dopo
static void procDevsRead(ProcReader& r) {
    r.devs.clear();
    r.devsFresh = true;
    wchar_t drv[] = L"A:", dev[512];
    for (wchar_t c = L'A'; c <= L'Z'; c++) {
        drv[0] = c;
        if (QueryDosDeviceW(drv, dev, 512)) r.devs.push_back({ dev, drv });
    }
}
static bool procDevMatch(const ProcReader& r, const wchar_t* s, size_t n, std::wstring& out) {
    for (auto& d : r.devs) {
        size_t k = d.first.size();
        if (n > k && !_wcsnicmp(s, d.first.c_str(), k) && s[k] == L'\\') { out = d.second + std::wstring(s + k, n - k); return true; }
    }
    return false;
}
static std::wstring procDosPath(ProcReader& r, const wchar_t* s, size_t n) {
    std::wstring out;
    static const wchar_t kMup[] = L"\\Device\\Mup\\"; // una condivisione di rete: \\server\condivisione\…
    const size_t mup = sizeof(kMup) / sizeof(kMup[0]) - 1;
    if (n > mup && !_wcsnicmp(s, kMup, mup)) return L"\\\\" + std::wstring(s + mup, n - mup);
    if (r.devs.empty()) procDevsRead(r);
    if (procDevMatch(r, s, n, out)) return out;
    if (!r.devsFresh) {
        procDevsRead(r);
        if (procDevMatch(r, s, n, out)) return out;
    }
    return std::wstring(s, n);
}
// Il percorso dell'exe senza aprire il processo (SystemProcessIdInformation, 0,13 ms per 270)
static std::wstring procPath(ProcReader& r, DWORD pid) {
    wchar_t b[1024];
    NtProcId info = {};
    info.ProcessId = (HANDLE)(ULONG_PTR)pid;
    info.ImageName.buf = b;
    info.ImageName.max = (USHORT)sizeof(b);
    if (r.nt(NT_PROCESS_ID, &info, sizeof(info), nullptr) < 0 || !info.ImageName.len) return std::wstring();
    return procDosPath(r, b, info.ImageName.len / 2);
}

// Un giro: tutti i processi in una chiamata, nel buffer che cresce; CPU e I/O come differenza con la
// lettura di prima (per chiave, in prev), diviso il tempo trascorso; percorso solo per i nuovi
static void procsRead(ProcReader& r) {
    double t0 = nowMs();
    std::unique_ptr<ProcSnap> s(new ProcSnap);
    LONG st = -1;
    r.devsFresh = false;
    if (r.buf.empty()) r.buf.resize(1 << 20); // qui e non alla partenza: il thread dell'interfaccia non tocca 1 MB prima del primo frame
    for (int tries = 0; tries < 4; tries++) {
        ULONG need = 0;
        st = r.nt(NT_PROCESSES, r.buf.data(), (ULONG)r.buf.size(), &need);
        if (st != NT_LENGTH_MISMATCH) break;
        r.buf.resize(need + (64 << 10)); // i processi nati intanto
    }
    double at = nowMs();
    s->ntMs = at - t0;
    s->status = st;
    if (st >= 0) {
        s->ok = true;
        // La CPU della prima lettura, o con la precedente troppo vecchia (dopo la finestra ridotta a
        // icona), non c'è: sarebbe da quando il processo è nato, o la media della pausa. Con la
        // precedente troppo vicina (ripresa subito dopo un giro) neanche: i tempi di Windows vanno a
        // scatti di 15,6 ms e su pochi ms darebbero picchi finti; allora prev resta, e il giro dopo
        // misura su tutto l'intervallo
        double el = at - r.prevAt;
        bool soon = r.prevAt > 0 && el < ui::READ_SOON;
        bool diff = r.prevAt > 0 && !soon && el < ui::READ_STALE * ui::READ_PERIOD;
        s->diff = diff;
        s->rows.reserve(r.prev.size() + 16);
        r.next.clear();
        for (BYTE* p = r.buf.data();;) {
            const NtProc& e = *(const NtProc*)p;
            DWORD pid = (DWORD)(ULONG_PTR)e.UniqueProcessId;
            // Il processo inattivo (PID 0) non è un processo: la sua CPU è quella libera, e ordinando
            // per CPU starebbe sempre in cima
            if (pid) {
                uint64_t key = procKey(pid, (uint64_t)e.CreateTime.QuadPart);
                uint64_t cpu = (uint64_t)(e.UserTime.QuadPart + e.KernelTime.QuadPart);
                uint64_t io = (uint64_t)(e.ReadTransferCount.QuadPart + e.WriteTransferCount.QuadPart);
                auto it = r.prev.find(key);
                ProcInfo i{ key, pid, (uint64_t)e.WorkingSetPrivateSize.QuadPart, -1, -1, it == r.prev.end(), {}, {} };
                i.ppid = (DWORD)(ULONG_PTR)e.InheritedFromUniqueProcessId;
                i.basePrio = e.BasePriority;
                if (e.NumberOfThreads) { // sospeso: ogni thread aspetta perché sospeso (i thread seguono la struttura)
                    const NtThread* th = (const NtThread*)(p + sizeof(NtProc));
                    bool all = true;
                    for (ULONG t = 0; t < e.NumberOfThreads && all; t++)
                        all = th[t].ThreadState == NT_WAITING && th[t].WaitReason == NT_WAIT_SUSPENDED;
                    i.suspended = all;
                }
                if (diff && it != r.prev.end()) {
                    // tempi in unità di 100 ns; il 100% è tutti i processori per il tempo trascorso
                    i.cpu = (float)((double)(cpu - it->second.cpu) / 10000.0 / el / r.cpus * 100.0);
                    i.io = (float)((double)(io - it->second.io) * 1000.0 / el);
                }
                if (i.fresh) {
                    if (e.ImageName.buf) i.name.assign(e.ImageName.buf, e.ImageName.len / 2);
                    else i.name = pid == 4 ? L"System" : L"?";
                    i.path = procPath(r, pid);
                }
                // In un giro troppo vicino un processo noto tiene i tempi di prima; uno nuovo non entra
                // (prevAt resta quello vecchio: la sua differenza al giro dopo sarebbe divisa per troppo),
                // e al giro dopo è di nuovo nuovo per il thread, che rimanda nome e percorso
                if (!soon) r.next[key] = ProcReader::Prev{ cpu, io };
                else if (it != r.prev.end()) r.next[key] = it->second;
                s->rows.push_back(std::move(i));
            }
            if (!e.NextEntryOffset) break;
            p += e.NextEntryOffset;
        }
        r.prev.swap(r.next);
        if (!soon) r.prevAt = at;
    }
    s->readMs = nowMs() - t0;
    s->gen = workGen();
    workPost<WM_APP_PROCS>(r.hwnd, s.release());
}

// Il thread della lettura, alla nascita della finestra: la prima subito, la seconda a READ_SECOND
// (la prima stima della CPU, DESIGN §8), poi una al secondo
static bool procsStart() {
    std::unique_ptr<ProcReader> r(new ProcReader);
    r->hwnd = A.hwnd;
    r->nt = (PFN_NtQSI)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
    r->cpus = std::max(1, (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    if (!r->nt) return false;
    return workEveryStart<procsRead>(A.reader, r, ui::READ_SECOND, ui::READ_PERIOD);
}

// Ridotta a icona non si legge niente; al ripristino una lettura subito (DESIGN §2)
static void procsPause(bool pause) {
    if (A.reader) workEveryPause(*A.reader, pause);
}

// --- i processi come righe della tabella del motore (core/table.h) ---------------------------------
// Per ora niente filtri per colonna né gruppi: bucket e valori ci sono solo perché la tabella li chiede
struct ProcRows {
    const std::vector<Proc>& p;
    uint32_t count() const { return (uint32_t)p.size(); }
    // Il valore della colonna con cui si ordina; a parità il nome, poi il PID: un ordine stabile tra
    // una lettura e l'altra
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        const Proc &x = p[a], &y = p[b];
        double vx = 0, vy = 0;
        switch (col) {
        case COL_PID: vx = x.pid; vy = y.pid; break;
        case COL_CPU: vx = x.cpu; vy = y.cpu; break;
        case COL_MEM: vx = (double)x.ws; vy = (double)y.ws; break;
        case COL_IO: vx = x.io; vy = y.io; break;
        default: {
            int c = wcscmp(x.lower.c_str(), y.lower.c_str());
            if (c) return desc ? c > 0 : c < 0;
        }
        }
        if (vx != vy) return desc ? vx > vy : vx < vy;
        int c = wcscmp(x.lower.c_str(), y.lower.c_str());
        if (c) return c < 0;
        return x.pid < y.pid;
    }
    // Il filtro digitando: nel nome o nel PID (DESIGN §4); la descrizione e il percorso non si cercano
    bool textHas(uint32_t row, const wchar_t* lower) const { return wcsstr(p[row].lower.c_str(), lower) || wcsstr(p[row].pidText, lower); }
    TableBucket bucket(int, uint32_t) const { return TableBucket{ 0, nullptr }; }
    std::wstring label(int, const TableValue&) const { return std::wstring(); }
    bool valueBefore(int, const TableValue&, const TableValue&) const { return false; }
    bool valueDesc(int) const { return false; }
    bool flags(int) const { return false; }
    bool groupable(int) const { return false; }
    template <class Fn> void fitTexts(int c, const std::vector<uint32_t>& view, Fn&& fn) const;
};

// Le celle dei numeri (DESIGN §4): uno zero si scrive vuoto, così l'occhio va su chi consuma. Il
// numero di caratteri scritti in buf, 0 per una cella vuota
// Un numero con un decimale, il punto delle migliaia e la virgola (DESIGN comune §9): "1.234,5 MB"
static int procTenths(double v, const wchar_t* unit, wchar_t* buf) {
    uint64_t t = (uint64_t)llround(v * 10.0);
    return _snwprintf(buf, 31, L"%s,%u%s", withThousands(t / 10).c_str(), (unsigned)(t % 10), unit);
}
static int procCell(const Proc& q, int c, wchar_t* buf) {
    int n = 0;
    switch (c) {
    case COL_PID: n = _snwprintf(buf, 31, L"%lu", (unsigned long)q.pid); break;
    case COL_CPU: // un processo sospeso ha la CPU vuota e "Sospeso" al suo posto (DESIGN §5)
        if (q.suspended) n = _snwprintf(buf, 31, L"Sospeso");
        else if (q.cpu >= 0.05f) n = procTenths(q.cpu, L"", buf);
        break;
    case COL_MEM: if (q.ws >= 52429) n = procTenths((double)q.ws / 1048576.0, L" MB", buf); break; // 0,05 MB: sotto si scriverebbe 0,0
    case COL_IO:
        if (q.io >= 1048576.0f * 0.95f) n = procTenths(q.io / 1048576.0, L" MB/s", buf);
        else if (q.io >= 512.0f) n = _snwprintf(buf, 31, L"%.0f KB/s", q.io / 1024.0);
        break;
    }
    if (n < 0) n = 0;
    buf[n] = 0;
    return n;
}

// Doppio clic sul bordo (tableColFit): i testi delle righe della vista, con le cifre più larghe
template <class Fn> void ProcRows::fitTexts(int c, const std::vector<uint32_t>& view, Fn&& fn) const {
    wchar_t buf[32];
    for (uint32_t row : view)
        if (int n = procCell(p[row], c, buf)) fn(buf, n, true);
}

// --- l'ordine e la vista ---------------------------------------------------------------------------
// L'ordine è fermo (DESIGN §4): il mouse sulla tabella, un menu aperto, un bordo (di una colonna o del
// pannello) o la barra di scorrimento trascinati, o un tasto che ha mosso il cursore da meno di
// FREEZE_KEYS. Le righe restano al loro posto: i numeri cambiano, un processo nuovo va in fondo, uno
// finito resta in C_FAINT
static bool frozen() { return A.mouseIn || UI.menu.open || A.colDrag >= 0 || A.thumbDrag || A.detDrag || nowMs() < A.keysUntil; }

// Toglie le righe dei processi finiti: gli indici cambiano, e con loro la selezione (per riga), la
// riga da cui partono gli intervalli e la mappa per chiave. curRow: la riga del cursore, rimappata
// (-1 se il suo processo è finito)
static void procsCompact(int& curRow) {
    std::vector<int> to(A.procs.size(), -1);
    size_t n = 0;
    for (size_t i = 0; i < A.procs.size(); i++) {
        if (A.procs[i].gone) { A.byKey.erase(A.procs[i].key); continue; }
        to[i] = (int)n;
        if (n != i) {
            A.procs[n] = std::move(A.procs[i]);
            A.byKey[A.procs[n].key] = (uint32_t)n;
            A.selFlags[n] = A.selFlags[i];
        }
        n++;
    }
    if (n == A.procs.size()) return;
    A.procs.resize(n);
    A.selFlags.resize(n);
    if (A.anchor >= 0) A.anchor = to[(size_t)A.anchor];
    if (curRow >= 0) curRow = to[(size_t)curRow];
}

// La vista dall'ordine, con il filtro; il cursore resta sul suo processo (o, se non c'è più, nella
// stessa posizione). Finché l'utente non l'ha mosso resta sulla prima riga: alla prima lettura la CPU
// non c'è ancora, e il primo processo per nome non è quello che l'utente cerca
static void viewRebuild(int curRow) {
    int oldSel = A.sel;
    tableFilterInto(ProcRows{ A.procs }, A, A.view, -1);
    int vi = A.cursorMoved ? tableViewIndexOf(A, curRow) : 0;
    A.sel = vi >= 0 ? vi : std::max(0, std::min(oldSel, (int)A.view.size() - 1));
    tableClampScroll(A, A);
}

// Riordina e rifà la vista, se l'ordine non è fermo (force: un clic sull'intestazione lo fa lo stesso).
// Con l'ordine fermo le righe nuove vanno in fondo all'ordine di adesso, e il riordino aspetta
// (A.stale, unfreezeCheck)
static void tableRebuild(bool force) {
    int curRow = A.sel >= 0 && A.sel < (int)A.view.size() ? (int)A.view[A.sel] : -1;
    if (!force && frozen()) {
        std::vector<uint8_t> in(A.procs.size(), 0);
        for (uint32_t r : A.order) in[r] = 1;
        for (uint32_t r = 0; r < (uint32_t)A.procs.size(); r++) if (!in[r]) A.order.push_back(r);
        viewRebuild(curRow);
        A.stale = true;
        return;
    }
    procsCompact(curRow);
    tableSort(ProcRows{ A.procs }, A.order, A.sortCol, A.sortDesc);
    viewRebuild(curRow);
    A.stale = false;
    // Le righe si sono mosse: la riga sotto il mouse (lo stesso indice della vista) resta accesa, e
    // un fondo che sfumava non resta su quella che ora sta lì (DESIGN comune §5)
    hoverFadeMoved(A.rowFade, A.hover);
}

// L'ordine non è più fermo (il mouse è uscito, il tempo dopo i tasti è passato): si riordina, se nel
// frattempo è arrivata una lettura
static void unfreezeCheck() {
    if (A.stale && !frozen()) { tableRebuild(false); A.dirty = true; }
}

// --- la lettura presa dal thread dell'interfaccia --------------------------------------------------
static void onProcs(ProcSnap* raw) {
    std::unique_ptr<ProcSnap> s(raw);
    if (s->gen <= A.gen) return;
    if (!s->ok) { // una volta: lo stesso errore ogni secondo non dice niente di nuovo
        if (!A.readErr) {
            A.readErr = true;
            hitchLog("lettura dei processi: errore", (unsigned)s->status, s->readMs);
            wchar_t m[96];
            _snwprintf(m, 95, L"Processi non letti: errore di Windows (0x%08lX)", (unsigned long)s->status);
            m[95] = 0;
            A.readErrText = m;
            notice(m, false);
        }
        return;
    }
    A.readErr = false;
    double t0 = nowMs();
    A.gen = s->gen;
    bool first = !A.loaded;
    for (Proc& p : A.procs) p.seen = false;
    for (ProcInfo& i : s->rows) {
        auto it = A.byKey.find(i.key);
        uint32_t row;
        if (it == A.byKey.end()) { // un processo nuovo
            row = (uint32_t)A.procs.size();
            A.procs.emplace_back();
            Proc& p = A.procs.back();
            p.key = i.key;
            p.pid = i.pid;
            p.name = i.fresh ? std::move(i.name) : L"?";
            p.lower = p.name;
            if (!p.lower.empty()) CharLowerBuffW(&p.lower[0], (DWORD)p.lower.size());
            p.path = std::move(i.path);
            _snwprintf(p.pidText, 11, L"%lu", (unsigned long)i.pid);
            p.bornAt = first ? 0 : t0;
            A.byKey.emplace(i.key, row);
        } else {
            row = it->second;
        }
        Proc& p = A.procs[row];
        p.ws = i.ws;
        p.ppid = i.ppid;
        p.basePrio = i.basePrio;
        if (nowMs() >= p.susHold) p.suspended = i.suspended;
        if (s->diff) { // senza differenze restano i valori di prima: l'ordine per CPU non salta
            p.cpu = i.cpu;
            p.io = i.io;
            p.cpuH[p.hp] = (uint16_t)std::min(1000.0f, std::max(0.0f, i.cpu * 10.0f + 0.5f)); // la storia del pannello (DESIGN §6)
            p.memH[p.hp] = (uint32_t)std::min<uint64_t>(i.ws >> 10, 0xFFFFFFFFu);
            p.hp = (uint8_t)((p.hp + 1) % ui::HIST_N);
            if (p.hn < ui::HIST_N) p.hn++;
        }
        p.seen = true;
    }
    for (Proc& p : A.procs)
        if (!p.seen) { p.gone = true; p.act = ACT_NONE; } // con gli ultimi valori, in C_FAINT (render.cpp); niente più da confermare
    actConfirmCheck(); // era l'ultima riga che aspettava: la conferma del motore si spegne con lei
    A.selFlags.resize(A.procs.size(), 0);
    // La prima lettura con la CPU riordina anche con l'ordine fermo, se l'utente non ha ancora mosso
    // il cursore: prima l'ordine era solo per nome (CPU vuota), e la finestra può comparire sotto il mouse
    bool firstCpu = s->diff && !A.cpuSeen;
    if (s->diff) A.cpuSeen = true;
    tableRebuild(firstCpu && !A.cursorMoved);
    if (first) {
        A.loaded = true;
        A.firstReadAt = winAgeMs();
    }
    A.reads++;
    A.readMs = s->readMs;
    A.readMax = std::max(A.readMax, A.readMs);
    A.ntMs = s->ntMs;
    A.mergeMs = nowMs() - t0;
    A.mergeMax = std::max(A.mergeMax, A.mergeMs);
    detailTick(); // il dettaglio che si guarda, se è vecchio (servizi e connessioni cambiano)
    if (A.readMs > ui::LOG_READ) hitchLog("lettura processi lenta", (unsigned)s->rows.size(), A.readMs);
    if (A.mergeMs > ui::LOG_MERGE) hitchLog("processi presi lenti", (unsigned)s->rows.size(), A.mergeMs);
    A.dirty = true;
}
