// [z]t — i totali del sistema per la barra laterale (DESIGN §3) e per Prestazioni (§7): CPU (anche per
// processore), memoria, I/O dei dischi fisici, rete e GPU, letti dal thread della lettura dei processi a
// ogni giro e consegnati con la stessa ProcSnap. Il disegno è in barra.cpp e prestazioni.cpp. Cosa
// costano: docs/z-t/ARCHITETTURA.md, "Totali".

// Una scheda video (Prestazioni, un grafico per scheda): l'uso dal motore più occupato (la somma dei suoi
// processi), come Gestione attività; la memoria dedicata in uso (PDH) e quella che ha (DXGI)
struct GpuTotal {
    uint64_t luid = 0;      // la scheda: LUID di Windows, alto e basso in un numero
    std::wstring name;      // la descrizione di DXGI ("NVIDIA GeForce RTX 5070 Ti")
    float use = 0;          // % (0..100)
    uint64_t dedUsed = 0, dedTotal = 0; // byte
};

// Ciò che la finestra mostra. -1: non ancora (serve una seconda lettura, come per la CPU dei processi)
struct SysTotals {
    float cpu = -1;                     // % di tutti i processori, dal loro tempo inattivo (sysCpuRead)
    uint64_t memUsed = 0, memTotal = 0; // byte (GlobalMemoryStatusEx)
    uint64_t memAvail = 0;              // byte disponibili (la memoria libera e quella in standby)
    uint64_t commit = 0, commitLimit = 0; // la memoria impegnata e il suo limite (memoria e file di paging), byte
    double ioBps = -1;                  // byte/s letti e scritti dai dischi fisici
    double ioRead = -1, ioWrite = -1;   // le due parti di ioBps (le due serie del grafico I/O)
    float ioActive = -1;                // 0..1: la parte del tempo in cui lavora il disco più occupato
    double netBps = -1;                 // byte/s ricevuti e inviati dalle schede fisiche collegate
    double netIn = -1, netOut = -1;     // le due parti di netBps
    float netUse = -1;                  // 0..1: la parte della velocità del collegamento, la scheda più occupata
    uint64_t netLink = 0;               // bit/s: la velocità di quella scheda (la più veloce se nessuna lavora)
    int procs = 0;                      // i processi e i loro thread (procsRead)
    uint64_t threads = 0;
    // Solo dopo la prima apertura di Prestazioni (g_sysPerf): vuoti prima
    std::vector<float> cpuEach;         // % di ogni processore logico; vuoto senza la differenza
    std::vector<GpuTotal> gpus;         // nell'ordine di DXGI (la scheda principale prima)
    bool gpuRead = false;               // gpus è di questo giro (vuoto: nessuna scheda con il grafico)
};

// Quanto sono costati in un giro la CPU e le letture di Prestazioni (F12, registro), ms sul thread
struct SysCost {
    double each = 0;   // i tempi dei processori: la CPU totale e, per Prestazioni, quella di ognuno
    double gpu = 0;    // PDH (raccolta e lettura), con i nomi DXGI quando servono
    double open = 0;   // il caricamento di pdh.dll e l'apertura della query: una volta, 0 negli altri giri
    double load = 0;   // di open, il solo caricamento di pdh.dll
};

// Le letture che servono solo a Prestazioni (CPU per processore, GPU) partono alla prima apertura della
// parte: chi non la apre non paga pdh.dll (250–305 ms e 6,6 MB una volta, ARCHITETTURA "Prestazioni"). La
// finestra lo scrive (perfWant), il thread lo legge a ogni giro, come g_procWant
static volatile LONG g_sysPerf = 0;

// IOCTL_DISK_PERFORMANCE e DISK_PERFORMANCE come li dà winioctl.h (base.h è l'unico che include file di
// sistema): misurati con l'SDK il 12/12/2026, 88 byte, IdleTime a 32, QueryTime a 56
static const DWORD IOCTL_DISK_PERF = 0x70020;
struct DiskPerf {
    LARGE_INTEGER bytesRead, bytesWritten, readTime, writeTime, idleTime;
    DWORD readCount, writeCount, queueDepth, splitCount;
    LARGE_INTEGER queryTime;
    DWORD deviceNumber;
    WCHAR manager[8];
};
static_assert(sizeof(DiskPerf) == 88 && offsetof(DiskPerf, idleTime) == 32 && offsetof(DiskPerf, queryTime) == 56,
              "DiskPerf non è DISK_PERFORMANCE di Windows (x64)");

// MIB_IF_ROW2 e MIB_IF_TABLE2 di netioapi.h, solo i campi letti: misurati con l'SDK il 12/12/2026, 1352 byte
struct NetIfRow {
    uint64_t luid;
    ULONG index;
    BYTE pad0[1128 - 12];
    ULONG type;             // IF_TYPE_SOFTWARE_LOOPBACK = 24
    BYTE pad1[1152 - 1132];
    BYTE flags;             // InterfaceAndOperStatusFlags: il bit 0 è HardwareInterface
    BYTE pad2[3];
    ULONG operStatus;       // IfOperStatusUp = 1
    BYTE pad3[1192 - 1160];
    uint64_t txSpeed, rxSpeed; // bit/s
    uint64_t inOctets;
    BYTE pad4[1280 - 1216];
    uint64_t outOctets;
    BYTE pad5[1352 - 1288];
};
static_assert(sizeof(NetIfRow) == 1352 && offsetof(NetIfRow, type) == 1128 && offsetof(NetIfRow, flags) == 1152 &&
              offsetof(NetIfRow, operStatus) == 1156 && offsetof(NetIfRow, txSpeed) == 1192 &&
              offsetof(NetIfRow, inOctets) == 1208 && offsetof(NetIfRow, outOctets) == 1280,
              "NetIfRow non è MIB_IF_ROW2 di Windows (x64)");
struct NetIfTable { ULONG n; ULONG pad; NetIfRow rows[1]; };
typedef DWORD(WINAPI* PFN_IfTable)(NetIfTable**);
typedef DWORD(WINAPI* PFN_IfEntry)(NetIfRow*); // GetIfEntry2: rilegge la riga della scheda di luid
typedef void(WINAPI* PFN_FreeMib)(PVOID);

// NtQuerySystemInformation (ntdll, anche per i processi in procs.cpp) e la sua classe 8,
// SystemProcessorPerformanceInformation: 48 byte per processore logico, misurati con prove\gpu-cpu-misura.cpp.
// Tempi in 100 ns; KernelTime comprende IdleTime. Dà un gruppo di processori (fino a 64): quello del thread, o con la
// versione Ex quello che le si chiede
#ifdef ZF_DEV
// Le letture guastate da una prova (devAsk 20, prove\zt-letture-prova.py): la finestra scrive, il thread legge. NAP e
// SLEEP valgono un giro solo: l'orologio della lettura salta avanti di 4 e di 60 secondi, come se il PC avesse dormito
enum { DEV_IO = 1, DEV_CPU = 2, DEV_MEM = 4, DEV_GPU = 8, DEV_DXGI = 16, DEV_LIST = 32, DEV_BACK = 64, DEV_NAP = 128, DEV_SLOW = 256, DEV_SLEEP = 512 };
static volatile LONG g_devRead = 0;
static bool devBroken(LONG bit) { return (InterlockedCompareExchange(&g_devRead, 0, 0) & bit) != 0; }
#endif
typedef LONG(NTAPI* PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);
typedef LONG(NTAPI* PFN_NtQSIEx)(ULONG, PVOID, ULONG, PVOID, ULONG, PULONG); // il gruppo di processori, USHORT, per primo
static const ULONG NT_PROCESSOR_PERF = 8;
struct NtCpuTimes { LARGE_INTEGER idle, kernel, user, dpc, irq; ULONG irqCount; };
static_assert(sizeof(NtCpuTimes) == 48, "NtCpuTimes non è SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION (x64)");

// PDH come lo dà pdh.h (base.h è l'unico che include file di sistema): solo quello che serve. pdh.dll si
// carica con LoadLibraryEx alla prima apertura di Prestazioni (g_sysPerf)
typedef LONG PdhStatus;
struct PdhValue { DWORD status; DWORD pad; union { double d; LONGLONG l; }; }; // PDH_FMT_COUNTERVALUE
struct PdhItem { LPWSTR name; PdhValue v; };                                  // PDH_FMT_COUNTERVALUE_ITEM_W
static_assert(sizeof(PdhItem) == 24, "PdhItem non è PDH_FMT_COUNTERVALUE_ITEM_W (x64)");
typedef PdhStatus(WINAPI* PFN_PdhOpen)(LPCWSTR, DWORD_PTR, HANDLE*);
typedef PdhStatus(WINAPI* PFN_PdhAdd)(HANDLE, LPCWSTR, DWORD_PTR, HANDLE*);
typedef PdhStatus(WINAPI* PFN_PdhCollect)(HANDLE);
typedef PdhStatus(WINAPI* PFN_PdhArray)(HANDLE, DWORD, LPDWORD, LPDWORD, PdhItem*);
static const DWORD PDH_DOUBLE = 0x200, PDH_LARGE = 0x400, PDH_NOCAP100 = 0x8000;
static const PdhStatus PDH_MORE = (PdhStatus)0x800007D2L; // PDH_MORE_DATA: il buffer non basta (le istanze sono cresciute)

// Lo stato tra un giro e l'altro, sul thread: i contatori di prima per disco (per numero di
// \\.\PhysicalDriveN) e per scheda, i tempi dei processori, la query PDH delle schede video
struct SysReader {
    PFN_NtQSI nt = nullptr;  // procsStart
    PFN_NtQSIEx ntEx = nullptr;
    std::vector<NtCpuTimes> cpuNow, cpuPrev; // di tutti i gruppi, uno dopo l'altro; cpuPrev vuoto: niente da confrontare
    // PDH: la query con l'uso dei motori ("GPU Engine") e la memoria dedicata ("GPU Adapter Memory");
    // tried: caricata (o provata e non riuscita: non si riprova). rounds: le raccolte fatte, l'uso c'è
    // dalla seconda (è una differenza)
    struct {
        PFN_PdhCollect collect = nullptr;
        PFN_PdhArray array = nullptr;
        HANDLE q = nullptr, eng = nullptr, mem = nullptr;
        bool tried = false;
        int rounds = 0;
        std::vector<BYTE> buf;
    } pdh;
    // I nomi delle schede da DXGI, per LUID; si rileggono quando PDH dà una scheda mai vista. Quelle che
    // DXGI non conosce (lo schermo remoto) restano in gpuMissing: non fanno rileggere a ogni giro
    struct Gpu { uint64_t luid; std::wstring name; uint64_t dedTotal; };
    std::vector<Gpu> gpuNames;      // nell'ordine di DXGI, senza le schede software
    std::vector<uint64_t> gpuMissing;
    int gpuAge = 0, gpuTries = 0;   // giri dall'ultima richiesta per quelle, e quante se ne sono fatte (GPU_AGAIN)
    bool gpuNamesRead = false;
    // C'è stato un giro con le differenze (la prima stima della CPU): PDH si apre solo dopo, così con [z]t
    // aperto su Prestazioni i suoi 250–380 ms non ritardano il giro a READ_SECOND
    bool diffSeen = false;
    // Le somme di un giro, per scheda: l'uso di ogni motore (il numero di "eng_N" nel nome dell'istanza)
    struct GpuAcc { uint64_t luid; float eng[ui::GPU_ENGINES]; uint64_t ded; bool seen; };
    std::vector<GpuAcc> gpuAcc;
    struct Disk { int64_t read, write, idle, query; bool prev; };
    Disk disks[ui::DISK_MAX] = {};
    struct Net { uint64_t in, out; };
    std::unordered_map<uint64_t, Net> nets, netsNext; // per LUID della scheda
    PFN_IfTable ifTable = nullptr;
    PFN_IfEntry ifEntry = nullptr;
    PFN_FreeMib freeMib = nullptr;
    bool netLoaded = false;
    std::vector<NetIfRow> ifs; // le schede fisiche (non il loopback né i filtri), dall'ultimo GetIfTable2
    int ifAge = -1;            // giri da quell'elenco (-1: mai fatto)
};

// GetIfTable2 e GetIfEntry2 sono di iphlpapi.dll, che carica anche tcpTableFn (procs.cpp) per le
// connessioni: qui si prendono dalla stessa DLL, solo da System32
static void sysNetLoad(SysReader& r) {
    r.netLoaded = true;
    HMODULE v = LoadLibraryExW(L"iphlpapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!v) return;
    r.ifTable = (PFN_IfTable)GetProcAddress(v, "GetIfTable2");
    r.ifEntry = (PFN_IfEntry)GetProcAddress(v, "GetIfEntry2");
    r.freeMib = (PFN_FreeMib)GetProcAddress(v, "FreeMibTable");
    if (!r.freeMib || !r.ifEntry) r.ifTable = nullptr;
}

// I tempi di tutti i processori logici in r.cpuNow, un gruppo di processori alla volta; false se Windows non li dà
static bool sysCpuTimes(SysReader& r) {
    r.cpuNow.clear();
#ifdef ZF_DEV
    if (devBroken(DEV_CPU)) return false;
#endif
    WORD groups = r.ntEx ? GetActiveProcessorGroupCount() : 1;
    for (USHORT g = 0; g < groups; g++) {
        size_t at = r.cpuNow.size(), n = (size_t)GetActiveProcessorCount(g);
        r.cpuNow.resize(at + n);
        ULONG got = 0, size = (ULONG)(n * sizeof(NtCpuTimes));
        LONG st = r.ntEx ? r.ntEx(NT_PROCESSOR_PERF, &g, sizeof(g), r.cpuNow.data() + at, size, &got)
                         : r.nt(NT_PROCESSOR_PERF, r.cpuNow.data() + at, size, &got);
        if (st != 0) return false;
        r.cpuNow.resize(at + std::min(n, got / sizeof(NtCpuTimes)));
    }
    return !r.cpuNow.empty();
}

// La CPU totale e, con each, quella di ogni processore logico: 1 − tempo inattivo sul tempo di kernel e utente
// del giro (0,07–0,21 ms, nessuna DLL). Una fonte sola per la barra laterale e per i grafici: la somma dei processi
// perderebbe quelli nati e finiti tra due letture. Senza diff, o se il numero dei processori cambia, solo i
// tempi per il giro dopo; se i tempi non vanno avanti non c'è una misura, e il valore resta vuoto
static void sysCpuRead(SysReader& r, SysTotals& t, bool diff, bool each) {
    if (!sysCpuTimes(r)) { r.cpuPrev.clear(); return; }
#ifdef ZF_DEV
    if (devBroken(DEV_BACK)) for (NtCpuTimes& c : r.cpuPrev) c.idle.QuadPart = c.kernel.QuadPart += 1000000000000ll;
#endif
    if (diff && r.cpuPrev.size() == r.cpuNow.size()) {
        double idleSum = 0, allSum = 0;
        if (each) t.cpuEach.resize(r.cpuNow.size());
        for (size_t i = 0; i < r.cpuNow.size(); i++) {
            const NtCpuTimes &a = r.cpuNow[i], &b = r.cpuPrev[i];
            double idle = (double)(a.idle.QuadPart - b.idle.QuadPart);
            double all = (double)(a.kernel.QuadPart - b.kernel.QuadPart + a.user.QuadPart - b.user.QuadPart);
            idleSum += idle;
            allSum += all;
            if (each) t.cpuEach[i] = all > 0 ? (float)std::min(100.0, std::max(0.0, 100.0 * (1.0 - idle / all))) : -1; // -1: i suoi tempi non vanno avanti, niente misura
        }
        if (allSum > 0 && idleSum >= 0) t.cpu = (float)std::max(0.0, 100.0 * (1.0 - idleSum / allSum));
        else t.cpuEach.clear();
    }
    r.cpuPrev.swap(r.cpuNow);
}

// Se i contatori non si aprono il registro lo dice, col codice (PDH o di Windows): il grafico manca come senza
// scheda, o, se non si apre solo quello della memoria, la memoria dedicata in uso resta a 0
static void sysGpuFail(unsigned code) { hitchLog("GPU: contatori non aperti", code, 0); }

// pdh.dll e la query dei due contatori, una volta (la prima apertura di Prestazioni): se qualcosa non
// riesce niente GPU, e non si riprova. I nomi inglesi dei contatori valgono in ogni lingua di Windows
// load: quanto è costato il caricamento di pdh.dll, a parte dall'apertura della query (il lock del loader
// di Windows si tiene durante il caricamento: il thread dell'interfaccia che carica una DLL aspetterebbe)
static void sysGpuOpen(SysReader& r, double& load) {
    r.pdh.tried = true;
    double t0 = nowMs();
    HMODULE m = LoadLibraryExW(L"pdh.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    load = nowMs() - t0;
#ifdef ZF_DEV
    // La prova (zt-blocco-prova.py): come se pdh.dll non ci fosse
    if (GetEnvironmentVariableW(L"ZF_PDH_GUASTO", nullptr, 0)) { sysGpuFail(ERROR_MOD_NOT_FOUND); return; }
#endif
    if (!m) { sysGpuFail(GetLastError()); return; }
    PFN_PdhOpen open = (PFN_PdhOpen)GetProcAddress(m, "PdhOpenQueryW");
    PFN_PdhAdd add = (PFN_PdhAdd)GetProcAddress(m, "PdhAddEnglishCounterW");
    r.pdh.collect = (PFN_PdhCollect)GetProcAddress(m, "PdhCollectQueryData");
    r.pdh.array = (PFN_PdhArray)GetProcAddress(m, "PdhGetFormattedCounterArrayW");
    if (!open || !add || !r.pdh.collect || !r.pdh.array) { sysGpuFail(ERROR_PROC_NOT_FOUND); return; }
    PdhStatus s = open(nullptr, 0, &r.pdh.q);
    if (s != 0) { r.pdh.q = nullptr; sysGpuFail((unsigned)s); return; }
    if ((s = add(r.pdh.q, L"\\GPU Engine(*)\\Utilization Percentage", 0, &r.pdh.eng)) != 0) { r.pdh.eng = nullptr; sysGpuFail((unsigned)s); }
    if ((s = add(r.pdh.q, L"\\GPU Adapter Memory(*)\\Dedicated Usage", 0, &r.pdh.mem)) != 0) { r.pdh.mem = nullptr; sysGpuFail((unsigned)s); }
}

// Le schede da DXGI: nome e memoria dedicata, per LUID. dxgi.dll è già nel processo per Direct3D; le schede
// software (Microsoft Basic Render Driver) non hanno il grafico
typedef HRESULT(WINAPI* PFN_DxgiFactory)(REFIID, void**);
// false se DXGI non risponde: i nomi si riprovano al giro dopo, e nessuna scheda passa tra quelle senza nome
static bool sysGpuNames(SysReader& r) {
    HMODULE m = GetModuleHandleW(L"dxgi.dll");
    if (!m) m = LoadLibraryExW(L"dxgi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    PFN_DxgiFactory create = m ? (PFN_DxgiFactory)GetProcAddress(m, "CreateDXGIFactory1") : nullptr;
    IDXGIFactory1* f = nullptr;
    if (!create || FAILED(create(__uuidof(IDXGIFactory1), (void**)&f)) || !f) return false;
    r.gpuNamesRead = true;
    r.gpuNames.clear();
    IDXGIAdapter1* a = nullptr;
    for (UINT i = 0; f->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; i++) {
        DXGI_ADAPTER_DESC1 d;
        if (a && SUCCEEDED(a->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
            d.Description[127] = 0;
            uint64_t luid = (uint64_t)(uint32_t)d.AdapterLuid.HighPart << 32 | d.AdapterLuid.LowPart;
            // Una scheda una volta sola: due voci con lo stesso LUID darebbero due grafici con la stessa storia
            bool twice = std::any_of(r.gpuNames.begin(), r.gpuNames.end(), [&](const SysReader::Gpu& g) { return g.luid == luid; });
            if (!twice) r.gpuNames.push_back(SysReader::Gpu{ luid, d.Description, (uint64_t)d.DedicatedVideoMemory });
        }
        if (a) a->Release();
        a = nullptr;
    }
    f->Release();
#ifdef ZF_DEV
    if (devBroken(DEV_DXGI)) r.gpuNames.clear(); // DXGI non conosce ancora nessuna scheda
#endif
    return true;
}

// Il LUID dentro il nome di un'istanza di PDH: "…luid_0x00000000_0x0000D1E3_…" (alto e basso in esadecimale)
static bool sysLuidOf(const wchar_t* s, uint64_t& luid) {
    const wchar_t* p = wcsstr(s, L"luid_0x");
    if (!p) return false;
    wchar_t* e = nullptr;
    unsigned long hi = wcstoul(p + 7, &e, 16);
    if (!e || wcsncmp(e, L"_0x", 3)) return false;
    unsigned long lo = wcstoul(e + 3, nullptr, 16);
    luid = (uint64_t)hi << 32 | (uint32_t)lo;
    return true;
}

// Tutte le istanze di un contatore in r.pdh.buf (fmt: PDH_DOUBLE o PDH_LARGE); n quante, false se non si leggono
static bool sysPdhArray(SysReader& r, HANDLE c, DWORD fmt, DWORD& n) {
    for (int k = 0; k < 2; k++) { // la seconda volta se le istanze sono cresciute tra la misura e la lettura
        DWORD size = (DWORD)r.pdh.buf.size();
        n = 0;
        PdhStatus s = r.pdh.array(c, fmt, &size, &n, size ? (PdhItem*)r.pdh.buf.data() : nullptr);
        if (s == 0) return true;
        if (s != PDH_MORE) return false;
        r.pdh.buf.resize(size);
    }
    return false;
}

// Il numero del motore nel nome di un'istanza di PDH: "…_eng_3_engtype_3D" dà 3; -1 se non c'è. Non distingue
// phys_N: in una scheda fatta di più schede fisiche (SLI, rarissima) i motori con lo stesso numero si sommano
static int sysEngOf(const wchar_t* s) {
    const wchar_t* p = wcsstr(s, L"_eng_");
    if (!p) return -1;
    wchar_t* e = nullptr;
    unsigned long v = wcstoul(p + 5, &e, 10);
    return e && e != p + 5 && v < (unsigned long)ui::GPU_ENGINES ? (int)v : -1;
}

// La GPU di un giro: per ogni scheda l'uso di ogni motore è la somma delle sue istanze (una per processo),
// e l'uso della scheda è il motore più occupato, come Gestione attività; la memoria dedicata in uso è la
// somma delle istanze della scheda. Solo le schede che DXGI conosce, e con memoria dedicata (Proposta:
// senza nome e senza memoria niente grafico). 0,56 ms misurati (500 istanze)
static void sysGpuRead(SysReader& r, SysTotals& t, bool diff) {
#ifdef ZF_DEV
    if (devBroken(DEV_GPU)) { r.pdh.rounds = 0; return; }
    if (devBroken(DEV_DXGI) && !r.gpuNames.empty()) { r.gpuNames.clear(); r.gpuMissing.clear(); r.gpuNamesRead = false; } // anche se i nomi c'erano già
#endif
    if (!r.pdh.q) return;
    if (r.pdh.collect(r.pdh.q) != 0) { r.pdh.rounds = 0; return; }
    // L'uso è una differenza tra due raccolte: dalla seconda. Senza diff (dopo una sospensione) questa è la prima
    r.pdh.rounds = diff ? r.pdh.rounds + 1 : 1;
    if (r.pdh.rounds < 2) return;
    for (SysReader::GpuAcc& g : r.gpuAcc) { std::fill(g.eng, g.eng + ui::GPU_ENGINES, 0.0f); g.ded = 0; g.seen = false; }
    auto acc = [&](uint64_t luid) -> SysReader::GpuAcc& {
        for (SysReader::GpuAcc& g : r.gpuAcc) if (g.luid == luid) { g.seen = true; return g; }
        r.gpuAcc.push_back(SysReader::GpuAcc{ luid, {}, 0, true });
        return r.gpuAcc.back();
    };
    DWORD n = 0;
    uint64_t luid = 0;
    // Senza l'uso dei motori il giro non dice niente (gpuRead resta falso): un vuoto nei grafici
    if (!r.pdh.eng || !sysPdhArray(r, r.pdh.eng, PDH_DOUBLE | PDH_NOCAP100, n)) return;
    t.gpuRead = true;
    {
        const PdhItem* it = (const PdhItem*)r.pdh.buf.data();
        for (DWORD i = 0; i < n; i++) {
            if (!it[i].name || it[i].v.status > 1 || !sysLuidOf(it[i].name, luid)) continue; // 0 e 1: PDH_CSTATUS_VALID_DATA, NEW_DATA
            int e = sysEngOf(it[i].name);
            if (e >= 0) acc(luid).eng[e] += (float)it[i].v.d;
        }
    }
    if (r.pdh.mem && sysPdhArray(r, r.pdh.mem, PDH_LARGE, n)) {
        const PdhItem* it = (const PdhItem*)r.pdh.buf.data();
        for (DWORD i = 0; i < n; i++)
            if (it[i].name && it[i].v.status <= 1 && sysLuidOf(it[i].name, luid)) acc(luid).ded += (uint64_t)std::max<LONGLONG>(0, it[i].v.l);
    }
    r.gpuAcc.erase(std::remove_if(r.gpuAcc.begin(), r.gpuAcc.end(), [](const SysReader::GpuAcc& g) { return !g.seen; }), r.gpuAcc.end());
    // Una scheda mai vista fa rileggere i nomi (una scheda arrivata dopo); se DXGI non la conosce resta in
    // gpuMissing, e li fa rileggere ancora qualche volta (PDH può darla prima di DXGI), poi mai più
    bool again = !r.gpuMissing.empty() && r.gpuTries < ui::GPU_AGAIN_MAX && ++r.gpuAge >= ui::GPU_AGAIN;
    if (again) {
        r.gpuMissing.clear();
        r.gpuAge = 0;
        r.gpuTries++;
    }
    auto known = [&](uint64_t l) {
        return std::any_of(r.gpuNames.begin(), r.gpuNames.end(), [&](const SysReader::Gpu& d) { return d.luid == l; }) ||
               std::find(r.gpuMissing.begin(), r.gpuMissing.end(), l) != r.gpuMissing.end();
    };
    bool unseen = !r.gpuNamesRead;
    for (const SysReader::GpuAcc& g : r.gpuAcc) unseen = unseen || !known(g.luid);
    if (unseen && !again) r.gpuTries = r.gpuAge = 0; // una scheda nuova ha i suoi tentativi
    if (unseen && sysGpuNames(r)) {
        for (const SysReader::GpuAcc& g : r.gpuAcc) if (!known(g.luid)) r.gpuMissing.push_back(g.luid);
    }
    for (const SysReader::Gpu& d : r.gpuNames)
        for (const SysReader::GpuAcc& g : r.gpuAcc) {
            if (g.luid != d.luid || (!d.dedTotal && !g.ded)) continue;
            GpuTotal o;
            o.luid = d.luid;
            o.name = d.name;
            o.use = std::min(100.0f, *std::max_element(g.eng, g.eng + ui::GPU_ENGINES));
            o.dedUsed = g.ded;
            o.dedTotal = d.dedTotal;
            t.gpus.push_back(std::move(o));
        }
}

// Un giro: memoria sempre; I/O e rete come differenza con il giro di prima, se diff (lo stesso criterio
// della CPU dei processi: la lettura di prima non è troppo vecchia). el: ms dal giro di prima. In un giro
// troppo vicino (soon) i contatori di prima restano, come prev in procsRead: il giro dopo misura su tutto
// l'intervallo. Nella prima lettura (first), che il primo frame aspetta, solo la memoria: dischi e rete
// cominciano dalla seconda, a READ_SECOND, e danno i valori dalla terza.
static void sysReadBase(SysReader& r, SysTotals& t, bool diff, bool soon, bool first, double el) {
    MEMORYSTATUSEX ms = { sizeof(ms) };
    bool mem = GlobalMemoryStatusEx(&ms) != 0;
#ifdef ZF_DEV
    mem = mem && !devBroken(DEV_MEM);
#endif
    if (mem) {
        t.memTotal = ms.ullTotalPhys;
        t.memAvail = ms.ullAvailPhys;
        t.memUsed = ms.ullTotalPhys - ms.ullAvailPhys;
        // "TotalPageFile" è il limite della memoria impegnata (memoria più file di paging), e "AvailPageFile"
        // quanto ne resta: la loro differenza è quella impegnata, come Gestione attività
        t.commitLimit = ms.ullTotalPageFile;
        t.commit = ms.ullTotalPageFile - std::min(ms.ullTotalPageFile, ms.ullAvailPageFile);
    }
    if (soon || first) return;
#ifdef ZF_DEV
    if (devBroken(DEV_IO)) { // come le vere letture che non riescono: niente contatori di prima
        for (SysReader::Disk& d : r.disks) d.prev = false;
        r.nets.clear();
        return;
    }
#endif
    double sec = el / 1000.0;
    // I dischi: byte letti e scritti, e la parte del tempo non inattiva (IdleTime e QueryTime in 100 ns).
    // Ogni disco si apre senza accesso (basta per i contatori, senza diritti), si legge e si chiude a ogni
    // giro: un handle tenuto aperto impedirebbe di espellere una chiavetta, e così un disco inserito dopo
    // conta dal giro dopo (0,025 ms a disco, ARCHITETTURA)
    double rd = 0, wr = 0;
    float act = 0;
    bool ioOk = false;
    wchar_t name[32];
    for (int i = 0; i < ui::DISK_MAX; i++) {
        SysReader::Disk& d = r.disks[i];
        _snwprintf(name, 31, L"\\\\.\\PhysicalDrive%d", i);
        name[31] = 0;
        HANDLE h = CreateFileW(name, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        // I contatori sono del disco, non dell'handle: un handle nuovo a ogni giro dà le stesse somme (I/O
        // misurato così il 12/12, ARCHITETTURA "Totali")
        DiskPerf p = {};
        DWORD got = 0;
        BOOL ok = h != INVALID_HANDLE_VALUE && DeviceIoControl(h, IOCTL_DISK_PERF, nullptr, 0, &p, sizeof(p), &got, nullptr);
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        if (!ok) { d.prev = false; continue; }
        if (d.prev && diff && p.queryTime.QuadPart > d.query) {
            ioOk = true;
            rd += (double)std::max<int64_t>(0, p.bytesRead.QuadPart - d.read);
            wr += (double)std::max<int64_t>(0, p.bytesWritten.QuadPart - d.write);
            double q = (double)(p.queryTime.QuadPart - d.query), idle = (double)(p.idleTime.QuadPart - d.idle);
            act = std::max(act, (float)std::min(1.0, std::max(0.0, 1.0 - idle / q)));
        }
        d.read = p.bytesRead.QuadPart;
        d.write = p.bytesWritten.QuadPart;
        d.idle = p.idleTime.QuadPart;
        d.query = p.queryTime.QuadPart;
        d.prev = true;
    }
    if (ioOk && sec > 0) {
        t.ioRead = rd / sec;
        t.ioWrite = wr / sec;
        t.ioBps = t.ioRead + t.ioWrite;
        t.ioActive = act;
    }
    // La rete: le schede fisiche collegate (come Gestione attività), non le virtuali, il loopback né le
    // interfacce filtro di una scheda (WFP, QoS: anche loro HardwareInterface, con gli stessi byte), che
    // conterebbero due volte gli stessi byte. flags: bit 0 HardwareInterface, bit 1 FilterInterface
    if (!r.netLoaded) sysNetLoad(r);
    if (!r.ifTable) return;
    // L'elenco delle schede fisiche (GetIfTable2, 1 ms: tutte le schede, anche le virtuali) solo ogni
    // NET_RESCAN giri (anche se è vuoto) o se una non risponde; a ogni giro GetIfEntry2 per quelle
    // (ARCHITETTURA, "Totali")
    bool fresh = true;
    for (NetIfRow& w : r.ifs) if (r.ifEntry(&w) != NO_ERROR) { fresh = false; break; }
    if (!fresh || r.ifAge < 0 || ++r.ifAge >= ui::NET_RESCAN) {
        r.ifAge = 0;
        r.ifs.clear();
        NetIfTable* it = nullptr;
        // Si riprova al prossimo giro: l'elenco vuoto varrebbe "nessuna scheda", cioè Rete 0. I contatori di prima si
        // buttano, o il primo giro riuscito conterebbe tutti i giri persi divisi per l'intervallo di uno solo
        if (r.ifTable(&it) != NO_ERROR || !it) { r.ifAge = -1; r.nets.clear(); return; }
        for (ULONG i = 0; i < it->n; i++)
            if ((it->rows[i].flags & 3) == 1 && it->rows[i].type != 24) r.ifs.push_back(it->rows[i]);
        r.freeMib(it);
    }
    {
        double netIn = 0, netOut = 0;
        float use = 0;
        uint64_t link = 0, fastest = 0; // la velocità della scheda più occupata; la più veloce, se nessuna lavora
        bool netOk = false;
        int nets = 0;
        r.netsNext.clear();
        for (const NetIfRow& w : r.ifs) {
            if (w.operStatus != 1) continue;
            nets++;
            fastest = std::max(fastest, std::max(w.rxSpeed, w.txSpeed));
            r.netsNext[w.luid] = SysReader::Net{ w.inOctets, w.outOctets };
            auto pv = r.nets.find(w.luid);
            if (!diff || pv == r.nets.end() || sec <= 0) continue;
            netOk = true;
            double in = (double)(w.inOctets >= pv->second.in ? w.inOctets - pv->second.in : 0);
            double out = (double)(w.outOctets >= pv->second.out ? w.outOctets - pv->second.out : 0);
            netIn += in;
            netOut += out;
            // Ricezione e invio vanno insieme (full duplex): conta il verso più pieno
            float u = 0;
            if (w.rxSpeed) u = std::max(u, (float)(in * 8.0 / sec / (double)w.rxSpeed));
            if (w.txSpeed) u = std::max(u, (float)(out * 8.0 / sec / (double)w.txSpeed));
            if (u > use) { use = u; link = std::max(w.rxSpeed, w.txSpeed); }
        }
        r.nets.swap(r.netsNext);
        t.netLink = link ? link : fastest; // onProcs la prende con netBps: un giro senza la rete non la azzera
        if (netOk) {
            t.netIn = netIn / sec;
            t.netOut = netOut / sec;
            t.netBps = t.netIn + t.netOut;
            t.netUse = std::min(1.0f, use);
        } else if (diff && nets == 0) { t.netBps = t.netIn = t.netOut = 0; t.netUse = 0; } // nessuna scheda collegata: zero, non "non ancora"
    }
}

// La CPU dal primo giro (il secondo, a READ_SECOND, ne dà già la differenza). perf: Prestazioni è stata aperta
// (g_sysPerf), si leggono anche la CPU di ogni processore e la GPU, con il loro costo in cost. La GPU dopo
// dischi e rete: l'apertura di PDH (250–300 ms, una volta) fra la lettura dei processi e la loro gonfierebbe
// I/O e rete di quel giro, divisi per el, e abbasserebbe quelli del giro dopo. PDH si apre dopo il primo giro con
// le differenze (diffSeen), non in quello a READ_SECOND, che ritarderebbe il primo campione
static void sysRead(SysReader& r, SysTotals& t, bool diff, bool soon, bool first, double el, bool perf, SysCost& cost) {
    double c0 = nowMs();
    if (!soon) sysCpuRead(r, t, diff, perf);
    cost.each = nowMs() - c0;
    sysReadBase(r, t, diff, soon, first, el);
    if (soon || first) return;
    if (perf) {
        c0 = nowMs();
        if (!r.pdh.tried && r.diffSeen) { sysGpuOpen(r, cost.load); cost.open = nowMs() - c0; c0 = nowMs(); }
        sysGpuRead(r, t, diff);
        cost.gpu = nowMs() - c0;
    }
    if (diff) r.diffSeen = true;
}
