// [z]t — i totali del sistema per la barra laterale (DESIGN §3): CPU, memoria, I/O dei dischi fisici e
// rete, letti dal thread della lettura dei processi a ogni giro e consegnati con la stessa ProcSnap. Il
// disegno è in barra.cpp. Cosa costano: docs/z-t/ARCHITETTURA.md, "Totali".

// Ciò che la finestra mostra. -1: non ancora (serve una seconda lettura, come per la CPU dei processi)
struct SysTotals {
    float cpu = -1;                     // % di tutti i processori: la somma dei processi
    uint64_t memUsed = 0, memTotal = 0; // byte (GlobalMemoryStatusEx)
    double ioBps = -1;                  // byte/s letti e scritti dai dischi fisici
    float ioActive = -1;                // 0..1: la parte del tempo in cui lavora il disco più occupato
    double netBps = -1;                 // byte/s ricevuti e inviati dalle schede fisiche collegate
    float netUse = -1;                  // 0..1: la parte della velocità del collegamento, la scheda più occupata
};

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

// Lo stato tra un giro e l'altro, sul thread: i contatori di prima per disco (per numero di
// \\.\PhysicalDriveN) e per scheda
struct SysReader {
    struct Disk { int64_t bytes, idle, query; bool prev; };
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

// Un giro: memoria sempre; I/O e rete come differenza con il giro di prima, se diff (lo stesso criterio
// della CPU dei processi: la lettura di prima non è troppo vecchia). el: ms dal giro di prima. In un giro
// troppo vicino (soon) i contatori di prima restano, come prev in procsRead: il giro dopo misura su tutto
// l'intervallo. Nella prima lettura (first), che il primo frame aspetta, solo la memoria: dischi e rete
// cominciano dalla seconda, a READ_SECOND, e danno i valori dalla terza. La CPU la somma procsRead
static void sysRead(SysReader& r, SysTotals& t, bool diff, bool soon, bool first, double el) {
    MEMORYSTATUSEX ms = { sizeof(ms) };
    if (GlobalMemoryStatusEx(&ms)) { t.memTotal = ms.ullTotalPhys; t.memUsed = ms.ullTotalPhys - ms.ullAvailPhys; }
    if (soon || first) return;
    double sec = el / 1000.0;
    // I dischi: byte letti e scritti, e la parte del tempo non inattiva (IdleTime e QueryTime in 100 ns).
    // Ogni disco si apre senza accesso (basta per i contatori, senza diritti), si legge e si chiude a ogni
    // giro: un handle tenuto aperto impedirebbe di espellere una chiavetta, e così un disco inserito dopo
    // conta dal giro dopo (0,025 ms a disco, ARCHITETTURA)
    double ioB = 0;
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
        int64_t bytes = p.bytesRead.QuadPart + p.bytesWritten.QuadPart;
        if (d.prev && diff && p.queryTime.QuadPart > d.query) {
            ioOk = true;
            ioB += (double)std::max<int64_t>(0, bytes - d.bytes);
            double q = (double)(p.queryTime.QuadPart - d.query), idle = (double)(p.idleTime.QuadPart - d.idle);
            act = std::max(act, (float)std::min(1.0, std::max(0.0, 1.0 - idle / q)));
        }
        d.bytes = bytes;
        d.idle = p.idleTime.QuadPart;
        d.query = p.queryTime.QuadPart;
        d.prev = true;
    }
    if (ioOk && sec > 0) { t.ioBps = ioB / sec; t.ioActive = act; }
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
        if (r.ifTable(&it) != NO_ERROR || !it) return;
        for (ULONG i = 0; i < it->n; i++)
            if ((it->rows[i].flags & 3) == 1 && it->rows[i].type != 24) r.ifs.push_back(it->rows[i]);
        r.freeMib(it);
    }
    {
        double netB = 0;
        float use = 0;
        bool netOk = false;
        int nets = 0;
        r.netsNext.clear();
        for (const NetIfRow& w : r.ifs) {
            if (w.operStatus != 1) continue;
            nets++;
            r.netsNext[w.luid] = SysReader::Net{ w.inOctets, w.outOctets };
            auto pv = r.nets.find(w.luid);
            if (!diff || pv == r.nets.end() || sec <= 0) continue;
            netOk = true;
            double in = (double)(w.inOctets >= pv->second.in ? w.inOctets - pv->second.in : 0);
            double out = (double)(w.outOctets >= pv->second.out ? w.outOctets - pv->second.out : 0);
            netB += in + out;
            // Ricezione e invio vanno insieme (full duplex): conta il verso più pieno
            if (w.rxSpeed) use = std::max(use, (float)(in * 8.0 / sec / (double)w.rxSpeed));
            if (w.txSpeed) use = std::max(use, (float)(out * 8.0 / sec / (double)w.txSpeed));
        }
        r.nets.swap(r.netsNext);
        if (netOk) { t.netBps = netB / sec; t.netUse = std::min(1.0f, use); }
        else if (diff && nets == 0) { t.netBps = 0; t.netUse = 0; } // nessuna scheda collegata: zero, non "non ancora"
    }
}
