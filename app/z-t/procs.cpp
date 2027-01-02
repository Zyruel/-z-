// [z]t — i processi: la lettura su un thread (una al secondo, il lavoro periodico di core/work.h), la
// lettura presa dal thread dell'interfaccia (onProcs), la vista e l'ordine fermo (DESIGN §4). Le righe
// della tabella del motore (ProcRows) e i gruppi sono in colonne.cpp. Cosa si legge e quanto costa:
// docs/z-t/ARCHITETTURA.md.

// --- la lettura, sul thread ------------------------------------------------------------------------
// NtQuerySystemInformation e le sue strutture come le descrive phnt (winternl.h non le ha tutte, e
// base.h è l'unico che include file di sistema, tranne restartmanager.h in aperti.cpp): prove\processi-prova.cpp, che le ha misurate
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

static uint64_t procKey(DWORD pid, uint64_t created) { return ((uint64_t)pid << 32) ^ created; }

// Sospeso: ogni thread aspetta perché sospeso (i thread seguono la struttura del processo)
static bool ntAllSuspended(const NtProc& e) {
    const NtThread* th = (const NtThread*)((const BYTE*)&e + sizeof(NtProc));
    for (ULONG t = 0; t < e.NumberOfThreads; t++)
        if (th[t].ThreadState != NT_WAITING || th[t].WaitReason != NT_WAIT_SUSPENDED) return false;
    return e.NumberOfThreads > 0;
}

// Tutti i processi di adesso (SystemProcessInformation) in buf, e fn(voce) per ognuno. Su un thread: è la chiamata che
// legge tutti i processi. Falso se Windows non risponde
static bool ntProcsRead(std::vector<BYTE>& buf, PFN_NtQSI& nt) {
    nt = (PFN_NtQSI)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
    if (!nt) return false;
    buf.resize(1 << 20);
    LONG st = NT_LENGTH_MISMATCH;
    for (int tries = 0; tries < 4 && st == NT_LENGTH_MISMATCH; tries++) {
        ULONG need = 0;
        st = nt(NT_PROCESSES, buf.data(), (ULONG)buf.size(), &need);
        if (st == NT_LENGTH_MISMATCH) buf.resize(need + (64 << 10));
    }
    return st >= 0;
}
template <class Fn> static void ntProcsEach(const std::vector<BYTE>& buf, Fn fn) {
    for (const BYTE* p = buf.data();;) {
        const NtProc& e = *(const NtProc*)p;
        fn(e);
        if (!e.NextEntryOffset) break;
        p += e.NextEntryOffset;
    }
}
// Il percorso NT dell'exe senza aprire il processo (SystemProcessIdInformation, 0,13 ms per 270). Vero con out vuoto:
// Registry e MemCompression, di cui Windows dà un nome e non un file (aperto varrebbe nella nostra cartella)
static bool ntExePath(PFN_NtQSI nt, DWORD pid, std::wstring& out) {
    wchar_t b[1024];
    std::vector<wchar_t> big;
    NtProcId info = {};
    info.ProcessId = (HANDLE)(ULONG_PTR)pid;
    info.ImageName.buf = b;
    info.ImageName.max = (USHORT)sizeof(b);
    LONG st = nt(NT_PROCESS_ID, &info, sizeof(info), nullptr);
    if (st == NT_LENGTH_MISMATCH) { // un percorso più lungo: il più lungo che Windows può dare
        big.resize(ui::PATH_MAX_W);
        info.ImageName = { 0, (USHORT)(big.size() * sizeof(wchar_t)), big.data() };
        st = nt(NT_PROCESS_ID, &info, sizeof(info), nullptr);
    }
    if (st < 0) return false;
    const size_t n = info.ImageName.len / 2;
    if (n && wmemchr(info.ImageName.buf, L'\\', n)) out.assign(info.ImageName.buf, n);
    return true;
}

// I PID sospesi adesso, per dire dopo "Riprendi" chi lo è ancora (sospeso più volte, Windows ne toglie una). Vuoto
// anche se Windows non risponde
static std::vector<DWORD> procsSuspendedNow() {
    std::vector<DWORD> out;
    std::vector<BYTE> buf;
    PFN_NtQSI nt = nullptr;
    if (!ntProcsRead(buf, nt)) return out;
    ntProcsEach(buf, [&](const NtProc& e) { if (ntAllSuspended(e)) out.push_back((DWORD)(ULONG_PTR)e.UniqueProcessId); });
    return out;
}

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
    uint64_t commit = 0;
    uint32_t threads = 0, handles = 0;
    // Le tabelle in più (ProcSnap::haveSvc, haveTcp, haveWin): solo se una colonna o un gruppo le vuole
    std::wstring svc;      // i servizi che ospita, separati da ", "
    int tcp = 0;
    bool hasWin = false;
    bool net = false;      // solo con fresh, come il percorso
};
struct ProcSnap {
    uint64_t gen = 0;
    double at = 0;         // l'istante della lettura (nowMs): i campioni dei grafici si contano da qui
    double readMs = 0;     // la lettura sul thread, differenze comprese
    double ntMs = 0;       // di cui NtQuerySystemInformation
    double optMs = 0;      // di cui le tabelle in più (servizi, connessioni, finestre)
    bool ok = false;       // NtQuerySystemInformation ha risposto
    LONG status = 0;       // altrimenti il suo errore, per l'avviso
    bool diff = false;     // CPU e I/O calcolati: senza, la finestra tiene i valori di prima
    bool lost = false;     // non si calcolano perché la lettura di prima è troppo lontana, o il PC ha dormito: quei valori non valgono più
    bool sample = false;   // la lettura vale un campione dei grafici: non la prima, né una troppo vicina
    bool haveSvc = false, haveTcp = false, haveWin = false; // quali tabelle in più sono state lette in questo giro
    std::vector<ProcInfo> rows;
    SysTotals tot;         // i totali della barra laterale e di Prestazioni (totali.cpp)
    double sysMs = 0;      // di cui i totali (memoria, dischi, rete; CPU per processore e GPU con Prestazioni)
    SysCost sysCost;       // e di questi le letture di Prestazioni
};
ZF_WORK(WM_APP_PROCS, ProcSnap)

// Cosa il thread deve leggere in più di ogni giro (W_*): lo decide la finestra (procsWantUpdate), il thread
// lo legge a ogni giro. Una variabile del processo e non del contesto: la finestra è una sola
static volatile LONG g_procWant = 0;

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
    double asleep = 0;     // quanto il PC ha dormito dall'avvio di Windows alla lettura di prima (procAsleep), ms
#ifdef ZF_DEV
    double devShift = 0;   // quanto l'orologio della lettura è stato spostato avanti (DEV_NAP, DEV_SLEEP)
    bool devSlept = false;
#endif
    int cpus = 1;
    std::vector<std::pair<std::wstring, std::wstring>> devs; // \Device\HarddiskVolumeN → C:
    bool devsFresh = false; // devs già riletta in questo giro
    signed char slow[26];   // le unità di rete e ottiche, per lettera (procSlow): -1 non ancora chiesto in questo giro
    // Le tabelle in più di un giro, per PID (solo se servono, g_procWant); i vettori restano tra un giro
    // e l'altro per non riallocare
    std::unordered_map<DWORD, std::wstring> svc;
    std::unordered_map<DWORD, int> tcp;
    std::vector<DWORD> wins; // i PID con almeno una finestra di primo livello visibile, ordinati
    SysReader sys;           // i totali: dischi aperti e contatori di prima (totali.cpp)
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
// Un file in rete in forma NT ("\Device\Mup\server\…", con in mezzo il provider e l'unità: ";Z:0…") come "\\server\…";
// ogni altro percorso com'è
static std::wstring pathOfNt(const std::wstring& p) {
    for (const wchar_t* dev : { L"\\Device\\Mup\\", L"\\Device\\LanmanRedirector\\" }) {
        size_t n = wcslen(dev);
        if (p.size() <= n || _wcsnicmp(p.c_str(), dev, n)) continue;
        while (n < p.size() && p[n] == L';') {
            size_t cut = p.find(L'\\', n);
            if (cut == std::wstring::npos) return p;
            n = cut + 1;
        }
        return L"\\\\" + p.substr(n);
    }
    return p;
}
static std::wstring procDosPath(ProcReader& r, const wchar_t* s, size_t n) {
    std::wstring out = pathOfNt(std::wstring(s, n));
    if (!out.compare(0, 2, L"\\\\")) return out; // una condivisione di rete
    if (r.devs.empty()) procDevsRead(r);
    if (procDevMatch(r, s, n, out)) return out;
    if (!r.devsFresh) {
        procDevsRead(r);
        if (procDevMatch(r, s, n, out)) return out;
    }
    return std::wstring(s, n);
}
static std::wstring procPath(ProcReader& r, DWORD pid) {
    std::wstring nt;
    return ntExePath(r.nt, pid, nt) && !nt.empty() ? procDosPath(r, nt.c_str(), nt.size()) : std::wstring();
}
// L'exe è su una rete o su un disco ottico (appSlowPath), chiesto a Windows una volta per unità e per giro: alla prima
// lettura i processi nuovi sono tutti
static bool procSlow(ProcReader& r, const std::wstring& p) {
    wchar_t c = p.size() > 1 && p[1] == L':' ? (wchar_t)(p[0] & ~0x20) : 0;
    if (c < L'A' || c > L'Z') return appSlowPath(p);
    signed char& s = r.slow[c - L'A'];
    if (s < 0) s = appSlowPath(p);
    return s > 0;
}
// Un processo lanciato con il nome corto (C:\PROGRA~1\…) è lo stesso exe: il percorso intero, se il disco è di questo PC
static void procLongPath(std::wstring& p) {
    wchar_t b[1024];
    if (p.find(L'~') == std::wstring::npos) return;
    DWORD n = GetLongPathNameW(p.c_str(), b, 1024);
    if (n && n < 1024) p.assign(b, n);
}
// Quanto il PC ha dormito dall'avvio di Windows, ms: la differenza tra l'orologio che conta la sospensione e quello
// che si ferma
static double procAsleep() {
    ULONGLONG awake = 0;
    QueryUnbiasedInterruptTime(&awake);
    return (double)GetTickCount64() - (double)awake / 10000.0;
}

// --- le tabelle in più: servizi, connessioni, finestre --------------------------------------------------
// Si leggono con una chiamata per tutti i processi (non una per processo), solo se una colonna o un
// gruppo le vuole. Le usano anche il pannello di dettaglio (un processo solo) e la colonna Servizi.

// fn(PID, nome) per ogni servizio avviato (EnumServicesStatusEx, 1,3 ms per 131 servizi: ARCHITETTURA).
// false: Windows non li ha dati, che non è "nessun servizio" (chi chiama tiene i valori di prima)
template <class Fn> static bool svcEach(Fn fn) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
    if (!scm) return false;
    bool read = false;
    DWORD need = 0, count = 0, resume = 0;
    std::vector<BYTE> b(64 << 10);
    for (int tries = 0; tries < 4; tries++) {
        BOOL ok = EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_ACTIVE, b.data(), (DWORD)b.size(), &need, &count, &resume, nullptr);
        if (ok) {
            const ENUM_SERVICE_STATUS_PROCESSW* e = (const ENUM_SERVICE_STATUS_PROCESSW*)b.data();
            for (DWORD i = 0; i < count; i++) fn(e[i].ServiceStatusProcess.dwProcessId, e[i].lpDisplayName);
            read = true;
            break;
        }
        if (GetLastError() != ERROR_MORE_DATA) break;
        resume = 0; // troppi per il buffer: si riparte più largo (la lista di una sola volta)
        b.resize(std::max<size_t>(b.size() * 2, (size_t)need + (8 << 10)));
    }
    CloseServiceHandle(scm);
    return read;
}

// fn(PID) per ogni connessione TCP, IPv4 e IPv6 (GetExtendedTcpTable, 0,5 ms per 100: ARCHITETTURA).
// iphlpapi.dll si carica qui, al primo uso, solo da System32: mai prima del primo frame
typedef DWORD(WINAPI * PFN_Tcp)(PVOID, PDWORD, BOOL, ULONG, int, ULONG);
static PFN_Tcp tcpTableFn() { // una funzione sola (non il template): la DLL si carica una volta
    static PFN_Tcp get = [] {
        HMODULE v = LoadLibraryExW(L"iphlpapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return v ? (PFN_Tcp)GetProcAddress(v, "GetExtendedTcpTable") : nullptr;
    }();
    return get;
}
// false: una delle due tabelle non si legge, e il conto sarebbe a metà (senza IPv6 la sua non c'è, e va bene così)
template <class Fn> static bool tcpEach(Fn fn) {
    PFN_Tcp get = tcpTableFn();
    if (!get) return false;
    const ULONG kInet = 2, kInet6 = 23; // AF_INET e AF_INET6: senza includere winsock per due numeri
    for (ULONG af : { kInet, kInet6 }) {
        std::vector<BYTE> b(32 << 10);
        DWORD n = (DWORD)b.size();
        DWORD r = get(b.data(), &n, FALSE, af, 5 /*TCP_TABLE_OWNER_PID_ALL*/, 0);
        for (int tries = 0; r == ERROR_INSUFFICIENT_BUFFER && tries < 3; tries++) {
            b.resize(n + (8 << 10));
            n = (DWORD)b.size();
            r = get(b.data(), &n, FALSE, af, 5, 0);
        }
        // Senza IPv6: il codice non è documentato, e con questi argomenti «parametro errato» può dire solo la famiglia
        if (af == kInet6 && (r == ERROR_NOT_SUPPORTED || r == ERROR_INVALID_PARAMETER)) continue;
        if (r != NO_ERROR) return false;
        DWORD rows = *(DWORD*)b.data();
        if (af == kInet) { // MIB_TCPROW_OWNER_PID: stato, locale, porta, remoto, porta, pid
            const DWORD* t = (const DWORD*)(b.data() + 4);
            for (DWORD i = 0; i < rows; i++) fn(t[i * 6 + 5]);
        } else { // MIB_TCP6ROW_OWNER_PID: locale (16), scope, porta, remoto (16), scope, porta, stato, pid = 56 byte
            const BYTE* t = b.data() + 4;
            for (DWORD i = 0; i < rows; i++) fn(*(const DWORD*)(t + i * 56 + 52));
        }
    }
    return true;
}

// Una finestra di strumenti, che la barra delle applicazioni non mostra: per esempio, in explorer.exe, la
// barra stessa e il desktop
static bool winIsTool(HWND w) {
    LONG ex = GetWindowLongW(w, GWL_EXSTYLE);
    return (ex & WS_EX_TOOLWINDOW) && !(ex & WS_EX_APPWINDOW);
}

// Il processo di cui è, per chi usa il PC, una finestra di primo livello; 0: nessuno (non si vede, o è di strumenti).
// La usano il tipo e la chiusura gentile (closeEnum). Un'app di Windows (Impostazioni, Calcolatrice) sta dentro
// una cornice di ApplicationFrameHost.exe: la finestra è dell'app che contiene, non di chi disegna la cornice; la
// cornice vuota che resta di un'app sospesa o chiusa non è di nessuno. Solo letture, senza messaggi alla finestra
static DWORD winOwner(HWND w) {
    if (!IsWindowVisible(w) || winIsTool(w)) return 0;
    wchar_t cls[32];
    if (GetClassNameW(w, cls, 32) && !wcscmp(cls, L"ApplicationFrameWindow") &&
        !(w = FindWindowExW(w, nullptr, L"Windows.UI.Core.CoreWindow", nullptr))) return 0;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    return pid;
}

// I PID che hanno una finestra (winOwner) senza proprietario: il tipo "App con finestre" (DESIGN §4), come quelle
// della barra delle applicazioni. Una chiamata a EnumWindows
static BOOL CALLBACK winsEnum(HWND w, LPARAM lp) {
    if (GetWindow(w, GW_OWNER)) return TRUE;
    if (DWORD pid = winOwner(w)) ((std::vector<DWORD>*)lp)->push_back(pid);
    return TRUE;
}

// Un giro: tutti i processi in una chiamata, nel buffer che cresce; CPU e I/O come differenza con la
// lettura di prima (per chiave, in prev), diviso il tempo trascorso; percorso solo per i nuovi
static void procsRead(ProcReader& r) {
#ifdef ZF_DEV
    if (devBroken(DEV_SLOW)) Sleep(3000);
#endif
    double t0 = nowMs();
    std::unique_ptr<ProcSnap> s(new ProcSnap);
    LONG st = -1;
    r.devsFresh = false;
    std::fill(r.slow, r.slow + 26, (signed char)-1);
    if (r.buf.empty()) r.buf.resize(1 << 20); // qui e non alla partenza: il thread dell'interfaccia non tocca 1 MB prima del primo frame
    for (int tries = 0; tries < 4; tries++) {
        ULONG need = 0;
        st = r.nt(NT_PROCESSES, r.buf.data(), (ULONG)r.buf.size(), &need);
        if (st != NT_LENGTH_MISMATCH) break;
        r.buf.resize(need + (64 << 10)); // i processi nati intanto
    }
    double at = nowMs();
    s->ntMs = at - t0;
#ifdef ZF_DEV
    if (devBroken(DEV_LIST)) st = (LONG)0xC0000001L;
    if (devBroken(DEV_NAP)) { InterlockedAnd(&g_devRead, ~(LONG)DEV_NAP); r.devShift += 4000; r.devSlept = true; }
    if (devBroken(DEV_SLEEP)) { InterlockedAnd(&g_devRead, ~(LONG)DEV_SLEEP); r.devShift += 60000; r.devSlept = true; }
    at += r.devShift;
    if (devBroken(DEV_BACK)) for (auto& p : r.prev) { p.second.cpu += 1000000000000ull; p.second.io += 1000000000000ull; }
#endif
    s->status = st;
    s->at = at;
    if (st >= 0) {
        s->ok = true;
        // Le tabelle in più, solo se una colonna o un gruppo le vuole (DESIGN §8: il costo del giro con
        // tutte le colonne è nei numeri di ARCHITETTURA); dopo NtQuerySystemInformation, che fissa l'istante
        // della CPU
        LONG want = InterlockedCompareExchange(&g_procWant, 0, 0);
        double o0 = nowMs();
        if (want & W_SVC) {
            r.svc.clear();
            s->haveSvc = svcEach([&](DWORD pid, const wchar_t* name) {
                std::wstring& v = r.svc[pid];
                if (!v.empty()) v += L", ";
                v += name;
            });
        }
        if (want & W_TCP) {
            r.tcp.clear();
            s->haveTcp = tcpEach([&](DWORD pid) { r.tcp[pid]++; });
        }
        if (want & W_WIN) {
            r.wins.clear();
            EnumWindows(winsEnum, (LPARAM)&r.wins);
            std::sort(r.wins.begin(), r.wins.end());
            r.wins.erase(std::unique(r.wins.begin(), r.wins.end()), r.wins.end());
            s->haveWin = true;
        }
        s->optMs = nowMs() - o0;
        // La CPU della prima lettura non c'è: sarebbe da quando il processo è nato. Dopo, la differenza è la media
        // del tempo passato, anche più di un periodo (un PC sovraccarico fa leggere tardi); ma non oltre READ_HOLD, né
        // se in mezzo il PC ha dormito (lost). Con la precedente troppo vicina (ripresa subito dopo un giro)
        // neanche: i tempi di Windows vanno a scatti di 15,6 ms e su pochi ms darebbero picchi finti; allora prev
        // resta, e il giro dopo misura su tutto l'intervallo
        double el = at - r.prevAt, asleep = procAsleep();
        bool first = r.prevAt == 0, soon = !first && el < ui::READ_SOON, slept = asleep - r.asleep > ui::SLEEP_MIN;
#ifdef ZF_DEV
        slept = slept || r.devSlept;
        r.devSlept = false;
#endif
        bool diff = !first && !soon && !slept && el <= ui::READ_HOLD;
        s->diff = diff;
        s->lost = !first && !soon && !diff;
        s->sample = !first && !soon;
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
                i.commit = (uint64_t)e.PagefileUsage;
                i.threads = e.NumberOfThreads;
                i.handles = e.HandleCount;
                if (s->haveSvc) { auto sv = r.svc.find(pid); if (sv != r.svc.end()) i.svc = sv->second; }
                if (s->haveTcp) { auto tc = r.tcp.find(pid); if (tc != r.tcp.end()) i.tcp = tc->second; }
                if (s->haveWin) i.hasWin = std::binary_search(r.wins.begin(), r.wins.end(), pid);
                i.suspended = ntAllSuspended(e);
                if (diff && it != r.prev.end()) {
                    // tempi in unità di 100 ns; il 100% è tutti i processori per il tempo trascorso. Un contatore che
                    // torna indietro vale 0: senza segno la differenza sarebbe enorme
                    i.cpu = (float)((double)(cpu - std::min(cpu, it->second.cpu)) / 10000.0 / el / r.cpus * 100.0);
                    i.io = (float)((double)(io - std::min(io, it->second.io)) * 1000.0 / el);
                }
                if (i.fresh) {
                    if (e.ImageName.buf) i.name.assign(e.ImageName.buf, e.ImageName.len / 2);
                    else i.name = pid == 4 ? L"System" : L"?";
                    i.path = procPath(r, pid);
                    i.net = procSlow(r, i.path);
                    if (!i.net) procLongPath(i.path);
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
        double s0 = nowMs(); // i totali della barra laterale e di Prestazioni (totali.cpp)
        s->tot.procs = (int)s->rows.size(); // la riga sotto il grafico CPU di Prestazioni
        for (const ProcInfo& i : s->rows) s->tot.threads += i.threads;
        sysRead(r.sys, s->tot, diff, soon, first, el, InterlockedCompareExchange(&g_sysPerf, 0, 0) != 0, s->sysCost);
        s->sysMs = nowMs() - s0;
        if (!soon) { r.prevAt = at; r.asleep = asleep; }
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
    r->cpus = std::max(1, (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS));
    r->nt = (PFN_NtQSI)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
    r->sys.nt = r->nt; // la CPU totale e per processore (totali.cpp)
    r->sys.ntEx = (PFN_NtQSIEx)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformationEx");
    // l'errore (di GetProcAddress o di workEveryStart) letto subito e rimesso dopo aver liberato r:
    // main.cpp lo legge con GetLastError
    if (r->nt && workEveryStart<procsRead>(A.reader, r, ui::READ_SECOND, ui::READ_PERIOD)) return true;
    DWORD e = GetLastError();
    r.reset();
    SetLastError(e);
    return false;
}

// Le tabelle in più che il thread legge a ogni giro seguono ciò che si vede: i servizi per la colonna
// Servizi e per il tipo, le connessioni per la colonna Connessioni, le finestre per il tipo. Quando se
// ne aggiunge una il thread fa un giro subito: la colonna non resta vuota fino al secondo dopo. Non
// prima della prima stima della CPU: quel giro anticipato prenderebbe il posto di quello a READ_SECOND
// (il thread aspetta 250 ms una volta sola), e le impostazioni arrivano proprio lì; il giro a 250 ms
// legge già le tabelle che servono
static void procsWantUpdate() {
    LONG w = 0;
    uint32_t on = partWin(PART_PROCS).colOn; // le colonne dei processi, anche con un'altra parte che si vede
    if ((on >> COL_SVC & 1) || typeWanted()) w |= W_SVC;
    if (on >> COL_CONN & 1) w |= W_TCP;
    if (typeWanted()) w |= W_WIN;
    LONG old = InterlockedExchange(&g_procWant, w);
    if ((w & ~old) && A.reader && A.cpuSeen) SetEvent(A.reader->wake);
}

// --- l'ordine e la vista ---------------------------------------------------------------------------
// L'ordine è fermo (DESIGN §4): il mouse sulla tabella, un menu aperto, un bordo (di una colonna, del
// pannello o della barra laterale) o la barra di scorrimento trascinati, o un tasto che ha mosso il cursore da meno di
// FREEZE_KEYS. Anche il giro senza CPU dopo una sospensione (blindNow), se si ordina o si filtra per lei. Le righe
// restano al loro posto: i numeri cambiano, un processo nuovo entra senza muovere la riga che si guarda
// (procsFrozen), uno finito resta in C_FAINT
static bool blindNow() { return A.blind && procsShown() && (A.sortCol == COL_CPU || A.sortCol == COL_IO || A.colFilter.on(COL_CPU)); }
static bool frozen() { return A.mouseIn || blindNow() || UI.menu.open || A.colDrag >= 0 || A.thumbDrag || nowMs() < A.keysUntil; }

// Toglie le righe dei processi finiti: gli indici cambiano, e con loro la selezione (per riga), la
// riga da cui partono gli intervalli, quella scelta dall'utente e la mappa per chiave. curRow: la riga del cursore,
// rimappata (-1 se il suo processo è finito). Per tutte le parti: rows e by, la mappa con la chiave id di ogni riga
// (processi, servizi, App di avvio); st e pick, la tabella della parte e la sua scelta, quella che si vede o quella
// salvata (procsCompactHidden); drop(riga): si toglie. Dà la mappa dai vecchi indici ai nuovi, vuota se non è sparito niente
template <class Row, class Map, class Key, class Drop>
static std::vector<int> partCompact(std::vector<Row>& rows, Map& by, Key Row::*id, int& curRow, TableState& st, int& pick, Drop drop) {
    std::vector<int> to(rows.size(), -1);
    size_t n = 0;
    for (size_t i = 0; i < rows.size(); i++) {
        if (drop(i)) { by.erase(rows[i].*id); continue; }
        to[i] = (int)n;
        if (n != i) {
            rows[n] = std::move(rows[i]);
            by[rows[n].*id] = (uint32_t)n;
            st.selFlags[n] = st.selFlags[i];
        }
        n++;
    }
    if (n == rows.size()) return std::vector<int>();
    rows.resize(n);
    st.selFlags.resize(n);
    if (st.anchor >= 0) st.anchor = to[(size_t)st.anchor];
    if (curRow >= 0) curRow = to[(size_t)curRow];
    if (pick >= 0) pick = to[(size_t)pick];
    return to;
}
template <class Row, class Map, class Key>
static std::vector<int> partCompact(std::vector<Row>& rows, Map& by, Key Row::*id, int& curRow, TableState& st, int& pick) {
    return partCompact(rows, by, id, curRow, st, pick, [&rows](size_t i) { return rows[i].gone; });
}
static std::vector<int> procsCompact(int& curRow, TableState& st, int& pick) { return partCompact(A.procs, A.byKey, &Proc::key, curRow, st, pick); }
// Una lista di righe con gli indici nuovi, senza quelle sparite
static void rowsRemap(std::vector<uint32_t>& v, const std::vector<int>& to) {
    size_t k = 0;
    for (uint32_t r : v) if (r < to.size() && to[r] >= 0) v[k++] = (uint32_t)to[r];
    v.resize(k);
}

// Con un'altra parte che si vede, o ridotta a icona, la vista dei processi non si rifà, ma i finiti si tolgono lo stesso: lasciato
// per ore sui Servizi (una compilazione: migliaia di processi brevi) A.procs crescerebbe senza fine, e ogni
// lettura lo scorre tutto. La tabella salvata segue i nuovi indici: la vista rimappata con il cursore sul suo
// processo, l'ordine e i gruppi rifatti tornando (procsStale, partShow)
static void procsCompactHidden() {
    TableState& st = partSt(PART_PROCS);
    int curRow = st.sel >= 0 && st.sel < (int)st.view.size() ? (int)st.view[(size_t)st.sel] : -1;
    std::vector<int> to = procsCompact(curRow, st, A.part == PART_PROCS ? A.pick : A.parts[PART_PROCS].pick.pick);
    if (to.empty()) return;
    rowsRemap(st.view, to);
    st.order.clear();
    st.groups.clear();
    A.groupRows.clear(); // indici di prima: tornando la vista si rifiltra
    int vi = tableViewIndexOf(st, curRow);
    st.sel = vi >= 0 ? vi : std::max(0, std::min(st.sel, (int)st.view.size() - 1));
}

// La vista dall'ordine, con il filtro; il cursore resta sul suo processo (o, se non c'è più, nella
// stessa posizione). Finché niente l'ha legato a un processo (cursorMoved) resta sulla prima riga: alla prima
// lettura la CPU non c'è ancora, e il primo processo per nome non è quello che l'utente cerca. refilter false: i gruppi
// si rifanno sulla vista di prima (A.groupRows) senza rivalutare il filtro, che con valori che cambiano
// (una fascia di CPU) farebbe entrare o uscire righe: un clic su un gruppo chiude o apre quello e basta
static void procsViewRebuild(int curRow, bool refilter) {
    int oldSel = A.sel;
    if (refilter && blindNow()) A.blindSort = true; // filtrata senza la CPU: si rifà appena c'è
    if (refilter || A.groupRows.empty()) tableFilterInto(ProcRows{ A.procs }, A, A.view, -1);
    else A.view = A.groupRows;
    groupsBuild(); // con i gruppi la vista si riordina per gruppo, e quelli chiusi non hanno righe
    int vi = A.cursorMoved ? tableViewIndexOf(A, curRow) : 0;
    A.sel = vi >= 0 ? vi : std::max(0, std::min(oldSel, (int)A.view.size() - 1));
    tableClampScroll(A, A);
    actCursorCheck(); // il cursore può aver cambiato riga da solo con "Terminare?" in corso
}

// --- l'ordine fermo: chi entra e chi esce senza muovere ciò che si guarda ----------------------------------
// Ciò che a ordine fermo resta dov'è sullo schermo: la riga sotto il mouse, o l'intestazione di gruppo; senza, la riga
// del cursore se si vede; senza, la prima riga che si vede
struct ViewPin { int row = -1; bool head = false; TableValue group; float y = 0; };
static ViewPin viewPin(int curRow) {
    ViewPin p;
    bool mouse = A.mouseIn && A.mx >= 0;
    int vi = mouse ? rowAt(A.mx, A.my) : -1, g = mouse && vi < 0 ? groupAt(A.mx, A.my) : -1;
    if (g >= 0) {
        p.head = true;
        p.group = A.groups[(size_t)g].v;
        p.y = A.groups[(size_t)g].at - A.scrollY;
        return p;
    }
    if (vi < 0 && (vi = tableViewIndexOf(A, curRow)) >= 0) {
        float y = tableItemAlong(A, A, vi) - A.scrollY;
        if (y <= -UI.rowH || y >= A.listH) vi = -1;
    }
    if (vi < 0) {
        int first, last;
        tableItemsInSpan(A, A, A.scrollY, A.scrollY + A.listH, first, last);
        if (first >= last) return p;
        vi = first;
    }
    p.row = (int)A.view[(size_t)vi];
    p.y = tableItemAlong(A, A, vi) - A.scrollY;
    return p;
}
// Scorre di quanto serve perché p torni dov'era. false: non si può (una lista che sta tutta nella finestra)
static bool viewPinHold(const ViewPin& p) {
    float at = 0;
    if (p.head) {
        auto g = std::find_if(A.groups.begin(), A.groups.end(), [&](const Group& x) { return tableValueSame(x.v, p.group); });
        if (g == A.groups.end()) { tableClampScroll(A, A); return false; }
        at = g->at;
    } else {
        int vi = tableViewIndexOf(A, p.row);
        if (vi < 0) { tableClampScroll(A, A); return p.row < 0; }
        at = tableItemAlong(A, A, vi);
    }
    float d = at - A.scrollY - p.y, want = A.scrollY + d;
    A.scrollY = want;
    A.scrollTarget += d;
    tableClampScroll(A, A);
    return fabsf(A.scrollY - want) < 0.5f;
}
// Le righe della vista prima dei gruppi, anche quelle dei gruppi chiusi
static const std::vector<uint32_t>& viewBase() { return A.groups.empty() ? A.view : A.groupRows; }

// Le righe add entrano nella vista: in fondo, o nel loro gruppo. Se spostano ciò che si guarda la vista torna
// com'era, e dà false; in below quelle che stanno sotto, che da sole non lo spostano
static bool procsEnter(const std::vector<uint32_t>& add, const ViewPin& pin, std::vector<uint32_t>* below = nullptr) {
    std::vector<uint32_t> view = A.view, rows = A.groupRows;
    std::vector<Group> groups = A.groups;
    std::vector<int> of = A.groupOf;
    float y = A.scrollY, target = A.scrollTarget;
    std::vector<uint32_t> base = viewBase();
    base.insert(base.end(), add.begin(), add.end());
    A.view.swap(base);
    groupsBuild();
    if (viewPinHold(pin)) return true;
    if (below) { // una riga nuova va in fondo al suo gruppo: sposta solo i gruppi dopo
        int at = -1;
        for (size_t i = 0; i < A.groupOf.size(); i++)
            if (A.groupOf[i] >= 0 && (pin.head ? tableValueSame(A.groups[(size_t)A.groupOf[i]].v, pin.group) : (int)A.groupRows[i] == pin.row)) { at = A.groupOf[i]; break; }
        for (size_t i = A.groupOf.size() - std::min(add.size(), A.groupOf.size()); at >= 0 && i < A.groupOf.size(); i++)
            if (A.groupOf[i] >= at) below->push_back(A.groupRows[i]);
    }
    A.view.swap(view);
    A.groupRows.swap(rows);
    A.groups.swap(groups);
    A.groupOf.swap(of);
    A.scrollY = y;
    A.scrollTarget = target;
    groupSumsUpdate();
    return false;
}

// Il mouse lasciato sulla tabella (una compilazione: migliaia di processi brevi): oltre GONE_MAX righe finite se ne
// vanno quelle che non si vedono e che nessuno ha scelto
static void procsTrimGone(int& curRow) {
    if (std::count_if(A.procs.begin(), A.procs.end(), [](const Proc& p) { return p.gone; }) <= ui::GONE_MAX) return;
    std::vector<uint8_t> keep(A.procs.size(), 0);
    int first, last;
    float s0 = std::min(A.scrollY, A.scrollTarget), s1 = std::max(A.scrollY, A.scrollTarget) + A.listH;
    tableItemsInSpan(A, A, s0, s1, first, last);
    for (int i = first; i < last; i++) keep[A.view[(size_t)i]] = 1;
    // Un'intestazione a vista resta anche se i suoi processi sono tutti finiti: toglierla muoverebbe le righe dopo
    groupSumsUpdate();
    for (size_t i = 0; i < A.groupOf.size(); i++) {
        if (A.groupOf[i] < 0) continue;
        const Group& g = A.groups[(size_t)A.groupOf[i]];
        if (!g.total && g.at + UI.rowH > s0 && g.at < s1) keep[A.groupRows[i]] = 1;
    }
    for (int r : { curRow, A.pick, A.anchor }) if (r >= 0) keep[(size_t)r] = 1;
    ViewPin pin = viewPin(curRow);
    std::vector<uint32_t> base = viewBase();
    std::vector<int> to = partCompact(A.procs, A.byKey, &Proc::key, curRow, A, A.pick, [&](size_t i) {
        return A.procs[i].gone && !keep[i] && !A.selFlags[i] && A.procs[i].act == ACT_NONE;
    });
    if (to.empty()) return;
    rowsRemap(A.order, to);
    rowsRemap(base, to);
    A.view.swap(base);
    groupsBuild();
    if (pin.row >= 0) pin.row = to[(size_t)pin.row];
    viewPinHold(pin);
    if (T.kind == TIP_PROC && T.index >= 0 && T.index < (int)to.size() && (T.index = to[(size_t)T.index]) < 0) tipHide();
}

// Una lettura a ordine fermo: il riordino aspetta (A.stale, unfreezeCheck), le righe di prima restano dove sono e il
// filtro non si rivaluta per loro. I processi nati intanto entrano se passano il filtro, in fondo o nel loro
// gruppo, e la vista scorre di quanto serve perché ciò che si guarda non si muova; dove non può scorrere
// aspettano il riordino. Chi non passa ancora (il tipo e l'utente arrivano dopo, la CPU dalla seconda lettura) si
// riprova a ogni lettura. Durante un gesto (un menu, la barra di scorrimento) non entra nessuno
static void procsFrozen(int curRow) {
    A.stale = true;
    if (UI.menu.open || A.thumbDrag) { groupSumsUpdate(); return; }
    procsTrimGone(curRow);
    std::vector<uint8_t> in(A.procs.size(), 0);
    for (uint32_t r : A.order) in[r] = 1;
    for (uint32_t r = 0; r < (uint32_t)A.procs.size(); r++) if (!in[r]) { A.order.push_back(r); A.procs[r].late = true; }
    std::fill(in.begin(), in.end(), (uint8_t)0);
    for (uint32_t r : viewBase()) in[r] = 1;
    ProcRows rows{ A.procs };
    TableTest t;
    bool test = tableTestInit(t, rows, A, -1);
    std::vector<uint32_t> add;
    for (uint32_t r = 0; r < (uint32_t)A.procs.size(); r++) {
        Proc& p = A.procs[r];
        if (!p.late) continue;
        if (p.gone || in[r]) { p.late = false; continue; }
        if (A.colFilter.on(COL_CPU) && p.cpu < 0) continue; // senza la sua CPU passerebbe per "Inattivo"
        if ((A.groupCol == COL_USER || A.colFilter.on(COL_USER)) && !(p.have & EX_USER)) continue; // o resterebbe tra i "Non letto"
        if (!test || tableTestPass(t, rows, r)) add.push_back(r);
    }
    groupSumsUpdate();
    if (!add.empty()) {
        // Tutti insieme; se così ciò che si guarda si muoverebbe, solo chi sta sotto: al più due volte, quanti che siano
        ViewPin pin = viewPin(curRow);
        std::vector<uint32_t> below;
        if (!procsEnter(add, pin, &below) && !below.empty() && below.size() < add.size()) procsEnter(below, pin);
    }
    int vi = tableViewIndexOf(A, curRow);
    A.sel = vi >= 0 ? vi : std::max(0, std::min(A.sel, (int)A.view.size() - 1));
    if (T.kind == TIP_GROUP) { // il gruppo del tooltip può avere un altro indice (tipGroupFollow lo chiuderebbe)
        auto g = std::find_if(A.groups.begin(), A.groups.end(), [](const Group& x) { return tableValueSame(x.v, A.tipGroup); });
        if (g != A.groups.end()) T.index = (int)(g - A.groups.begin());
    }
    // La riga sotto il mouse è la stessa con un altro indice: l'hover la segue qui, o hoverFollow la prenderebbe per
    // un'altra e annullerebbe la domanda (actHover)
    if (A.mx >= 0) {
        int h = rowAt(A.mx, A.my);
        if (h != A.hover) { hoverFadeMoved(A.rowFade, h); A.hover = h; }
    }
    actCursorCheck();
}

// Riordina e rifà la vista, se l'ordine non è fermo (force: un clic sull'intestazione lo fa lo stesso)
static void procsRebuild(bool force) {
    int curRow = A.sel >= 0 && A.sel < (int)A.view.size() ? (int)A.view[A.sel] : -1;
    if (!force && frozen()) { procsFrozen(curRow); return; }
    if (!frozen()) for (Proc& p : A.procs) p.late = false;
    A.blindSort = blindNow();
    procsCompact(curRow, A, A.pick);
    tableSort(ProcRows{ A.procs }, A.order, A.sortCol, A.sortDesc);
    procsViewRebuild(curRow, true);
    A.stale = false;
    // Le righe si sono mosse: la riga sotto il mouse (lo stesso indice della vista) resta accesa, e
    // un fondo che sfumava non resta su quella che ora sta lì (DESIGN comune §5)
    hoverFadeMoved(A.rowFade, A.hover);
}

// La tabella della parte che si vede (un filtro, un ordine, un gruppo cambiati): quella dei processi, dei
// servizi (servizi.cpp) o delle App di avvio (run.cpp). Prestazioni non ha una tabella: le basi di A sono la
// sua tabella vuota, e quella dei processi non ci va
static void tableRebuild(bool force) {
    if (A.part == PART_PERF) return;
    if (A.part == PART_SVC) svcRebuild(force);
    else if (A.part == PART_RUN) runRebuild(force);
    else procsRebuild(force);
}
static void viewRebuild(int curRow, bool refilter) {
    if (A.part == PART_PERF) return;
    if (A.part == PART_SVC) svcViewRebuild(curRow, refilter);
    else if (A.part == PART_RUN) runViewRebuild(curRow, refilter);
    else procsViewRebuild(curRow, refilter);
}

// L'ordine non è più fermo (il mouse è uscito, il tempo dopo i tasti è passato): si riordina, se nel
// frattempo è arrivata una lettura della parte che si vede
static void unfreezeCheck() {
    if (frozen() || A.part == PART_PERF) return;
    if (A.part == PART_SVC ? A.svcStale : A.part == PART_RUN ? A.runStale : A.stale) { tableRebuild(false); A.dirty = true; }
}

// --- la lettura presa dal thread dell'interfaccia --------------------------------------------------
#ifdef ZF_DEV
// Una prova di prove\zt-blocco-prova.py tiene ferma la tabella: un processo finito non è ancora sparito (devAsk)
static LPARAM g_devFreeze = 0; // 1: la tabella dei processi; 2: quella dei servizi (onSvcs)
#endif
// Le misure troppo vecchie (READ_HOLD) tornano vuote, ognuna per conto suo (DESIGN §3, "Un valore che invecchia").
// L'orologio è della finestra: vale anche se il thread si è piantato e non arriva più niente. Dell'elenco restano le
// righe, in C_FAINT, e la barra in fondo lo dice (listOld)
static void agesExpire(double now) {
    auto old = [now](int a) {
        if (A.seenAt[a] <= 0 || now - A.seenAt[a] <= ui::READ_HOLD) return false;
        A.seenAt[a] = 0;
        return true;
    };
    SysTotals& t = A.tot;
    if (old(AGE_CPU)) { t.cpu = -1; t.cpuEach.clear(); }
    if (old(AGE_MEM)) t.memTotal = 0;
    if (old(AGE_IO)) { t.ioBps = t.ioRead = t.ioWrite = -1; t.ioActive = -1; }
    if (old(AGE_NET)) { t.netBps = t.netIn = t.netOut = -1; t.netUse = -1; t.netLink = 0; }
    if (old(AGE_GPU)) t.gpus.clear();
    // Le connessioni e i servizi di un processo: a zero, cioè vuoti nella tabella
    if (old(AGE_TCP)) for (Proc& p : A.procs) p.tcp = 0;
    if (old(AGE_SVC)) for (Proc& p : A.procs) p.svc.clear();
    if (old(AGE_LIST)) { A.listOld = true; t.procs = 0; t.threads = 0; }
}

// Una lettura non riuscita, o che non è arrivata: il tempo fino ad at è un vuoto in ogni grafico
static void readMissed(double at) {
    if (A.loaded) {
        int slots = histSlots(at);
        perfPush(SysTotals(), slots, false);
        for (Proc& p : A.procs) if (!p.gone) procHistPut(p, slots, false, false, false);
        detGraphTipFollow();
    }
    agesExpire(nowMs());
    if (T.visible && T.kind == TIP_TOTAL) tipShow(); // come in onProcs: un totale scaduto non resta scritto lì
    A.dirty = true;
}

// TIMER_STALE, riarmato a ogni lettura che arriva: il thread tace da più di READ_HOLD. Da qui un giro al secondo,
// finché non torna, perché i grafici vadano avanti con il vuoto
static void procsLate() {
    SetTimer(A.hwnd, TIMER_STALE, ui::READ_PERIOD, nullptr);
    readMissed(nowMs());
}

static void onProcs(ProcSnap* raw) {
    std::unique_ptr<ProcSnap> s(raw);
#ifdef ZF_DEV
    if (g_devFreeze == 1) return;
#endif
    if (s->gen <= A.gen) return;
    SetTimer(A.hwnd, TIMER_STALE, ui::READ_HOLD + ui::STALE_LATE, nullptr);
    if (!s->ok) { // una volta: lo stesso errore ogni secondo non dice niente di nuovo
        readMissed(s->at);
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
    A.readAt = s->at;
    bool first = !A.loaded;
    int slots = s->sample ? histSlots(s->at) : 0; // i campioni nuovi dei grafici, dei processi e di Prestazioni
    A.seenAt[AGE_LIST] = t0;
    if (s->haveTcp) A.seenAt[AGE_TCP] = t0;
    if (s->haveSvc) A.seenAt[AGE_SVC] = t0;
    A.listOld = false;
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
            p.lower = textLower(p.name);
            p.path = std::move(i.path);
            p.net = i.net;
            { // il gruppo App: lo stesso exe, la stessa chiave
                const std::wstring& app = p.path.empty() ? p.name : p.path;
                p.appKey = A.appKeys.emplace(textLower(app), app).first->second;
            }
            if (!p.path.empty()) { // la descrizione di quell'exe è già stata letta: niente lavoro per il thread
                auto d = A.descByPath.find(p.path);
                if (d != A.descByPath.end()) { p.desc = d->second; p.have |= EX_DESC; }
            }
            _snwprintf(p.pidText, 11, L"%lu", (unsigned long)i.pid);
            p.bornAt = first ? 0 : t0;
            A.byKey.emplace(i.key, row);
        } else {
            row = it->second;
        }
        Proc& p = A.procs[row];
        p.ws = i.ws;
        p.commit = i.commit;
        p.threads = i.threads;
        p.handles = i.handles;
        p.ppid = i.ppid;
        p.basePrio = i.basePrio;
        if (s->haveSvc) { p.hostsSvc = !i.svc.empty(); p.svc = std::move(i.svc); } // le tabelle in più, solo se questo giro le ha lette
        if (s->haveTcp) p.tcp = i.tcp;
        if (s->haveWin) p.hasWin = i.hasWin;
        if (nowMs() >= p.susHold) p.suspended = i.suspended;
        if (s->diff || s->lost) { p.cpu = i.cpu; p.io = i.io; } // una lettura troppo vicina tiene i valori di prima: l'ordine per CPU non salta
        if (slots) procHistPut(p, slots, i.cpu >= 0, true, s->diff); // la storia del pannello (DESIGN §6)
        p.seen = true;
    }
    for (Proc& p : A.procs)
        if (!p.seen) { p.gone = true; if (p.act) p.act = ACT_ENDED; } // con gli ultimi valori, in C_FAINT (render.cpp); niente più da confermare
    actConfirmCheck(); // era l'ultima riga che aspettava: la conferma del motore si spegne con lei
    partSt(PART_PROCS).selFlags.resize(A.procs.size(), 0); // anche quella salvata, se si vede un'altra parte
    // La prima lettura con la CPU riordina anche con l'ordine fermo, se l'utente non ha ancora mosso
    // il cursore: prima l'ordine era solo per nome (CPU vuota), e la finestra può comparire sotto il mouse
    bool firstCpu = s->diff && !A.cpuSeen;
    if (s->diff) A.cpuSeen = true;
    // Dopo una sospensione la CPU e l'I/O dei processi mancano per un giro: ordinati adesso sarebbero a caso
    if (s->diff || s->lost)
        A.blind = s->lost;
    // Il tipo (finestre e servizi) è arrivato: se si raggruppa, si ordina o si filtra per Tipo la vista cambia ora,
    // anche con l'ordine fermo (la scelta è di un secondo fa)
    bool typeNow = typeWanted() && !A.typeSeen && s->haveSvc && s->haveWin;
    if (typeNow) A.typeSeen = true;
    A.optMs = s->optMs;
    A.optMax = std::max(A.optMax, A.optMs);
    // I totali della barra laterale e di Prestazioni. Un valore che questo giro non ha (Windows non risponde, la prima
    // raccolta di PDH) lascia quello di prima, invece di svuotare il totale per un secondo; se non torna, dopo
    // READ_HOLD lo svuota agesExpire
    SysTotals &to = A.tot, &from = s->tot;
    if (slots) perfPush(from, slots, s->diff); // la storia dei grafici, solo di ciò che questo giro ha misurato
    to.procs = from.procs;
    to.threads = from.threads;
    if (from.memTotal) {
        A.seenAt[AGE_MEM] = t0;
        to.memUsed = from.memUsed;
        to.memTotal = from.memTotal;
        to.memAvail = from.memAvail;
        to.commit = from.commit;
        to.commitLimit = from.commitLimit;
    }
    if (from.cpu >= 0) {
        A.seenAt[AGE_CPU] = t0;
        to.cpu = from.cpu;
        to.cpuEach.swap(from.cpuEach); // la stessa misura, vuota prima di Prestazioni
    }
    if (from.ioBps >= 0) {
        A.seenAt[AGE_IO] = t0;
        to.ioBps = from.ioBps;
        to.ioRead = from.ioRead;
        to.ioWrite = from.ioWrite;
        to.ioActive = from.ioActive;
    }
    if (from.netBps >= 0) {
        A.seenAt[AGE_NET] = t0;
        to.netBps = from.netBps;
        to.netIn = from.netIn;
        to.netOut = from.netOut;
        to.netUse = from.netUse;
        to.netLink = from.netLink; // anche 0, senza schede collegate: non resta la velocità di prima
    }
    if (A.appKeys.size() > ui::DESC_CACHE + A.procs.size()) { // una sessione lunga (exe in cartelle sempre nuove): restano quelli in tabella
        A.appKeys.clear();
        for (const Proc& p : A.procs) A.appKeys.emplace(textLower(p.appKey), p.appKey);
    }
    if (from.gpuRead) { A.seenAt[AGE_GPU] = t0; to.gpus.swap(from.gpus); }
    agesExpire(t0);
    A.procLive = (int)s->rows.size();
    A.sysMs = s->sysMs;
    A.sysMax = std::max(A.sysMax, A.sysMs);
    perfCost(s->sysCost, (unsigned)A.tot.gpus.size());
    if (T.visible && T.kind == TIP_TOTAL) tipShow(); // il tooltip di un totale sotto il mouse dice i valori nuovi (DESIGN comune §8)
    const TableState& pst = partSt(PART_PROCS);
    bool typeUsed = pst.groupCol == COL_TYPE || pst.sortCol == COL_TYPE || pst.colFilter.on(COL_TYPE);
    // Con un'altra parte che si vede la tabella dei processi non si tocca: si rifà tornando (partShow). Ridotta a
    // icona nessuno la guarda: si rifà al ripristino (appResized), con le letture lente e il dettaglio. In tutti e
    // due i casi i finiti si tolgono lo stesso (procsCompactHidden: partSt è A quando Processi si vede)
    if (!procsShown() || A.minimized) { procsCompactHidden(); A.procsStale = true; }
    else procsRebuild((firstCpu && !A.cursorMoved) || (typeNow && typeUsed) || (s->diff && A.blindSort));
    detGraphTipFollow(); // dopo la vista: il cursore può essere passato a un altro processo
    if (first) {
        A.loaded = true;
        A.firstReadAt = winAgeMs();
        // Il filtro arrivato con i diritti (--filtro) è un percorso: chi lo tiene aperto si cerca anche qui
        if (procsShown() && holdIsPath(A.filter)) { holdCheck(true); filterChanged(false); }
    }
    holdTick(); // chi teneva aperto il percorso è finito: la ricerca riparte
    A.reads++;
    A.readMs = s->readMs;
    A.readMax = std::max(A.readMax, A.readMs);
    A.ntMs = s->ntMs;
    A.mergeMs = nowMs() - t0;
    A.mergeMax = std::max(A.mergeMax, A.mergeMs);
    if (!A.minimized) { // ridotta a icona nessuno li guarda: al ripristino (appResized)
        detailTick(); // il dettaglio che si guarda, se è vecchio (servizi e connessioni cambiano)
        extraTick();  // le letture lente dei processi nuovi (descrizione, utente, riga di comando)
    }
    if (s->optMs > ui::LOG_OPT) hitchLog("tabelle in più lente", (unsigned)s->rows.size(), s->optMs);
    if (A.readMs > ui::LOG_READ) hitchLog("lettura processi lenta", (unsigned)s->rows.size(), A.readMs);
    if (A.mergeMs > ui::LOG_MERGE) hitchLog("processi presi lenti", (unsigned)s->rows.size(), A.mergeMs);
    A.dirty = true;
}
