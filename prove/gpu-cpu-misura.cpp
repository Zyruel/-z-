// [z] — misura per Prestazioni di [z]t (prompt 101): che cosa si legge senza i diritti di amministratore
// della GPU e della CPU per processore, e quanto costa. Non cambia niente: legge e stampa.
//
// Uso: build.bat prova prove\gpu-cpu-misura.cpp gdi32.lib
//      build\gpu-cpu-misura.exe [giri]
// Sezioni, una dopo l'altra a ogni giro (uno al secondo, 5 di predefinito):
//   cpu   NtQuerySystemInformation(SystemProcessorPerformanceInformation): % per processore logico
//   kmt   D3DKMTQueryStatistics: % della GPU (il motore più occupato), memoria dedicata in uso,
//         e lo stesso per ogni processo (aperto con PROCESS_QUERY_LIMITED_INFORMATION)
//   pdh   i contatori "GPU Engine" e "GPU Adapter Memory" di PDH (pdh.dll caricata qui, per misurarla)
// Alla fine le mediane dei tempi di ogni lettura e i moduli che pdh.dll porta nel processo.
#define NOMINMAX
#include <windows.h>
#include <winternl.h>
#include <d3dkmthk.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <stdio.h>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

static double nowMs() {
    static LARGE_INTEGER f = {};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}
static double median(std::vector<double> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}
static int modulesNow() {
    HMODULE m[1024];
    DWORD got = 0;
    EnumProcessModules(GetCurrentProcess(), m, sizeof(m), &got);
    return (int)(got / sizeof(HMODULE));
}

// --- CPU per processore ----------------------------------------------------------------------------
struct SPPI { LARGE_INTEGER idle, kernel, user, dpc, irq; ULONG irqCount; };
static_assert(sizeof(SPPI) == 48, "SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION");
typedef NTSTATUS(NTAPI* PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);
static std::vector<SPPI> cpuPrev;
static std::vector<double> cpuTimes;
static void cpuRound(PFN_NtQSI q, int ncpu) {
    std::vector<SPPI> now((size_t)ncpu);
    double t0 = nowMs();
    ULONG got = 0;
    NTSTATUS st = q(8 /*SystemProcessorPerformanceInformation*/, now.data(), (ULONG)(now.size() * sizeof(SPPI)), &got);
    double t = nowMs() - t0;
    cpuTimes.push_back(t);
    if (st != 0) { printf("  cpu: errore 0x%08lx\n", (unsigned long)st); return; }
    int n = (int)(got / sizeof(SPPI));
    if (cpuPrev.size() == now.size()) {
        printf("  cpu %d processori in %.3f ms:", n, t);
        double sum = 0;
        for (int i = 0; i < n; i++) {
            double idle = (double)(now[i].idle.QuadPart - cpuPrev[i].idle.QuadPart);
            double all = (double)(now[i].kernel.QuadPart - cpuPrev[i].kernel.QuadPart + now[i].user.QuadPart - cpuPrev[i].user.QuadPart);
            double u = all > 0 ? 100.0 * (1.0 - idle / all) : 0;
            sum += u;
            printf(" %.0f", u);
        }
        printf("  (media %.1f%%)\n", n ? sum / n : 0);
    }
    cpuPrev = now;
}

// --- GPU con D3DKMT --------------------------------------------------------------------------------
struct KmtAdapter {
    LUID luid;
    ULONG nodes = 0, segments = 0;
    std::vector<int64_t> nodePrev;
    std::unordered_map<DWORD, std::vector<int64_t>> procPrev; // per PID: il tempo di ogni motore
    double prevAt = 0;
    uint64_t dedicatedLimit = 0;
};
static std::vector<KmtAdapter> kmt;
static std::vector<double> kmtTotTimes, kmtProcTimes, kmtMemTimes;

static bool kmtStats(D3DKMT_QUERYSTATISTICS& q) { return D3DKMTQueryStatistics(&q) == 0; }

static void kmtInit() {
    D3DKMT_ENUMADAPTERS2 e = {};
    if (D3DKMTEnumAdapters2(&e) != 0) { printf("D3DKMTEnumAdapters2: errore\n"); return; }
    std::vector<D3DKMT_ADAPTERINFO> ai(e.NumAdapters);
    e.pAdapters = ai.data();
    double t0 = nowMs();
    if (D3DKMTEnumAdapters2(&e) != 0) { printf("D3DKMTEnumAdapters2: errore\n"); return; }
    printf("D3DKMTEnumAdapters2: %lu schede in %.3f ms\n", e.NumAdapters, nowMs() - t0);
    for (ULONG i = 0; i < e.NumAdapters; i++) {
        KmtAdapter a;
        a.luid = ai[i].AdapterLuid;
        D3DKMT_QUERYSTATISTICS q = {};
        q.Type = D3DKMT_QUERYSTATISTICS_ADAPTER;
        q.AdapterLuid = a.luid;
        if (!kmtStats(q)) { printf("  scheda %lu: statistiche negate\n", i); continue; }
        a.nodes = q.QueryResult.AdapterInformation.NodeCount;
        a.segments = q.QueryResult.AdapterInformation.NbSegments;
        // Il nome della scheda dal registro del driver
        D3DKMT_ADAPTERREGISTRYINFO reg = {};
        D3DKMT_QUERYADAPTERINFO qa = {};
        qa.hAdapter = ai[i].hAdapter;
        qa.Type = KMTQAITYPE_ADAPTERREGISTRYINFO;
        qa.pPrivateDriverData = &reg;
        qa.PrivateDriverDataSize = sizeof(reg);
        bool named = D3DKMTQueryAdapterInfo(&qa) == 0;
        // La memoria dedicata: i segmenti che non sono apertura (Aperture 0)
        for (ULONG s = 0; s < a.segments; s++) {
            D3DKMT_QUERYSTATISTICS qs = {};
            qs.Type = D3DKMT_QUERYSTATISTICS_SEGMENT;
            qs.AdapterLuid = a.luid;
            qs.QuerySegment.SegmentId = s;
            if (kmtStats(qs) && !qs.QueryResult.SegmentInformation.Aperture)
                a.dedicatedLimit += qs.QueryResult.SegmentInformation.CommitLimit;
        }
        wprintf(L"  scheda %lu: %ls, %lu motori, %lu segmenti, dedicata %.1f GB\n", i,
                named ? reg.AdapterString : L"(nome non letto)", a.nodes, a.segments, (double)a.dedicatedLimit / 1073741824.0);
        kmt.push_back(a);
    }
    D3DKMT_CLOSEADAPTER c = {};
    for (ULONG i = 0; i < e.NumAdapters; i++) { c.hAdapter = ai[i].hAdapter; D3DKMTCloseAdapter(&c); }
}

static void kmtRound() {
    double now = nowMs();
    for (size_t ai = 0; ai < kmt.size(); ai++) {
        KmtAdapter& a = kmt[ai];
        if (!a.nodes) continue;
        // Totale: il tempo di ogni motore; la % è quella del motore più occupato (come Gestione attività)
        double t0 = nowMs();
        std::vector<int64_t> nodeNow(a.nodes, 0);
        for (ULONG n = 0; n < a.nodes; n++) {
            D3DKMT_QUERYSTATISTICS q = {};
            q.Type = D3DKMT_QUERYSTATISTICS_NODE;
            q.AdapterLuid = a.luid;
            q.QueryNode.NodeId = n;
            if (kmtStats(q)) nodeNow[n] = q.QueryResult.NodeInformation.GlobalInformation.RunningTime.QuadPart;
        }
        double tTot = nowMs() - t0;
        kmtTotTimes.push_back(tTot);
        // La memoria dedicata in uso: BytesResident dei segmenti non di apertura
        t0 = nowMs();
        uint64_t resident = 0;
        for (ULONG s = 0; s < a.segments; s++) {
            D3DKMT_QUERYSTATISTICS qs = {};
            qs.Type = D3DKMT_QUERYSTATISTICS_SEGMENT;
            qs.AdapterLuid = a.luid;
            qs.QuerySegment.SegmentId = s;
            if (kmtStats(qs) && !qs.QueryResult.SegmentInformation.Aperture) resident += qs.QueryResult.SegmentInformation.BytesResident;
        }
        double tMem = nowMs() - t0;
        kmtMemTimes.push_back(tMem);
        double el = now - a.prevAt;
        if (!a.nodePrev.empty() && el > 0) {
            double best = 0;
            int bestNode = -1;
            for (ULONG n = 0; n < a.nodes; n++) {
                double u = (double)(nodeNow[n] - a.nodePrev[n]) / (el * 10000.0) * 100.0; // RunningTime in 100 ns
                if (u > best) { best = u; bestNode = (int)n; }
            }
            printf("  gpu %zu: %.1f%% (motore %d), totale in %.3f ms; dedicata in uso %.2f GB in %.3f ms\n", ai,
                   std::min(best, 100.0), bestNode, tTot, (double)resident / 1073741824.0, tMem);
        }
        a.nodePrev = nodeNow;
        // Per processo: ogni processo che si apre, ogni motore
        t0 = nowMs();
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32W pe = { sizeof(pe) };
        int opened = 0, denied = 0, calls = 0;
        struct Top { double u; DWORD pid; std::wstring name; };
        std::vector<Top> tops;
        std::unordered_map<DWORD, std::vector<int64_t>> procNow;
        for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe)) {
            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (!h) { denied++; continue; }
            opened++;
            std::vector<int64_t> v(a.nodes, 0);
            bool any = false;
            for (ULONG n = 0; n < a.nodes; n++) {
                D3DKMT_QUERYSTATISTICS q = {};
                q.Type = D3DKMT_QUERYSTATISTICS_PROCESS_NODE;
                q.AdapterLuid = a.luid;
                q.hProcess = h;
                q.QueryProcessNode.NodeId = n;
                calls++;
                if (kmtStats(q)) { v[n] = q.QueryResult.ProcessNodeInformation.RunningTime.QuadPart; any = true; }
            }
            CloseHandle(h);
            if (!any) continue;
            auto pv = a.procPrev.find(pe.th32ProcessID);
            if (pv != a.procPrev.end() && el > 0) {
                double best = 0;
                for (ULONG n = 0; n < a.nodes; n++) best = std::max(best, (double)(v[n] - pv->second[n]) / (el * 10000.0) * 100.0);
                if (best >= 0.1) tops.push_back({ best, pe.th32ProcessID, pe.szExeFile });
            }
            procNow[pe.th32ProcessID] = std::move(v);
        }
        CloseHandle(snap);
        a.procPrev.swap(procNow);
        double tProc = nowMs() - t0;
        kmtProcTimes.push_back(tProc);
        std::sort(tops.begin(), tops.end(), [](const Top& x, const Top& y) { return x.u > y.u; });
        printf("  gpu %zu per processo: %d aperti, %d negati, %d chiamate in %.3f ms", ai, opened, denied, calls, tProc);
        for (size_t i = 0; i < tops.size() && i < 4; i++) wprintf(L"; %ls %.1f%%", tops[i].name.c_str(), tops[i].u);
        printf("\n");
        a.prevAt = now;
    }
}

// --- GPU con PDH -----------------------------------------------------------------------------------
typedef LONG PDH_STATUS;
typedef HANDLE PDH_HQUERY, PDH_HCOUNTER;
struct PdhFmtValue { DWORD status; DWORD pad; union { double d; LONGLONG l; }; };
struct PdhFmtItem { LPWSTR name; PdhFmtValue v; };
typedef PDH_STATUS(WINAPI* PFN_Open)(LPCWSTR, DWORD_PTR, PDH_HQUERY*);
typedef PDH_STATUS(WINAPI* PFN_Add)(PDH_HQUERY, LPCWSTR, DWORD_PTR, PDH_HCOUNTER*);
typedef PDH_STATUS(WINAPI* PFN_Collect)(PDH_HQUERY);
typedef PDH_STATUS(WINAPI* PFN_Array)(PDH_HCOUNTER, DWORD, LPDWORD, LPDWORD, PdhFmtItem*);
static const DWORD PDH_FMT_DOUBLE = 0x200, PDH_FMT_LARGE = 0x400, PDH_FMT_NOCAP100 = 0x8000;
static struct {
    PFN_Collect collect = nullptr;
    PFN_Array arr = nullptr;
    PDH_HQUERY q = nullptr;
    PDH_HCOUNTER eng = nullptr, mem = nullptr;
    int rounds = 0;
} pdh;
static std::vector<double> pdhTimes, pdhFmtTimes;
static double pdhLoadMs = 0, pdhOpenMs = 0;
static int pdhModulesBefore = 0, pdhModulesAfter = 0;

// I moduli del processo per nome, e la memoria privata: che cosa porta pdh.dll
static std::vector<std::wstring> moduleNames() {
    HMODULE m[1024];
    DWORD got = 0;
    EnumProcessModules(GetCurrentProcess(), m, sizeof(m), &got);
    std::vector<std::wstring> v;
    for (DWORD i = 0; i < got / sizeof(HMODULE); i++) {
        wchar_t n[MAX_PATH];
        if (GetModuleBaseNameW(GetCurrentProcess(), m[i], n, MAX_PATH)) v.push_back(n);
    }
    return v;
}
static double privateMb() {
    PROCESS_MEMORY_COUNTERS_EX c = { sizeof(c) };
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&c, sizeof(c));
    return (double)c.PrivateUsage / 1048576.0;
}

static void pdhInit() {
    std::vector<std::wstring> before = moduleNames();
    double memBefore = privateMb();
    pdhModulesBefore = modulesNow();
    double t0 = nowMs();
    HMODULE m = LoadLibraryExW(L"pdh.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    pdhLoadMs = nowMs() - t0;
    if (!m) { printf("pdh.dll non caricata\n"); return; }
    PFN_Open open = (PFN_Open)GetProcAddress(m, "PdhOpenQueryW");
    PFN_Add add = (PFN_Add)GetProcAddress(m, "PdhAddEnglishCounterW");
    pdh.collect = (PFN_Collect)GetProcAddress(m, "PdhCollectQueryData");
    pdh.arr = (PFN_Array)GetProcAddress(m, "PdhGetFormattedCounterArrayW");
    t0 = nowMs();
    PDH_STATUS s1 = open(nullptr, 0, &pdh.q);
    PDH_STATUS s2 = add(pdh.q, L"\\GPU Engine(*)\\Utilization Percentage", 0, &pdh.eng);
    PDH_STATUS s3 = add(pdh.q, L"\\GPU Adapter Memory(*)\\Dedicated Usage", 0, &pdh.mem);
    pdhOpenMs = nowMs() - t0;
    pdhModulesAfter = modulesNow();
    printf("pdh: memoria privata %.1f -> %.1f MB; moduli nuovi:", memBefore, privateMb());
    for (const std::wstring& n : moduleNames())
        if (std::find(before.begin(), before.end(), n) == before.end()) wprintf(L" %ls", n.c_str());
    printf("\n");
    printf("pdh: caricata in %.3f ms, query e contatori in %.3f ms (stato %lx %lx %lx), moduli %d -> %d\n", pdhLoadMs, pdhOpenMs,
           (unsigned long)s1, (unsigned long)s2, (unsigned long)s3, pdhModulesBefore, pdhModulesAfter);
}

static void pdhRound() {
    if (!pdh.q) return;
    double t0 = nowMs();
    PDH_STATUS s = pdh.collect(pdh.q);
    double t = nowMs() - t0;
    pdhTimes.push_back(t);
    if (s != 0) { printf("  pdh: raccolta 0x%lx in %.3f ms\n", (unsigned long)s, t); return; }
    if (++pdh.rounds < 2) { printf("  pdh: prima raccolta in %.3f ms\n", t); return; }
    t0 = nowMs();
    DWORD size = 0, n = 0;
    pdh.arr(pdh.eng, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &size, &n, nullptr);
    std::vector<BYTE> buf(size);
    double sumMax = 0;
    int instances = 0;
    std::unordered_map<std::wstring, double> byEngType; // somma per tipo di motore (come Gestione attività)
    if (pdh.arr(pdh.eng, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &size, &n, (PdhFmtItem*)buf.data()) == 0) {
        PdhFmtItem* it = (PdhFmtItem*)buf.data();
        instances = (int)n;
        for (DWORD i = 0; i < n; i++) {
            std::wstring name = it[i].name;
            size_t e = name.find(L"_engtype_");
            std::wstring type = e == std::wstring::npos ? L"?" : name.substr(e + 9);
            byEngType[type] += it[i].v.d;
        }
        for (auto& kv : byEngType) sumMax = std::max(sumMax, kv.second);
    }
    DWORD msize = 0, mn = 0;
    pdh.arr(pdh.mem, PDH_FMT_LARGE, &msize, &mn, nullptr);
    std::vector<BYTE> mbuf(msize);
    double ded = 0;
    if (msize && pdh.arr(pdh.mem, PDH_FMT_LARGE, &msize, &mn, (PdhFmtItem*)mbuf.data()) == 0) {
        PdhFmtItem* it = (PdhFmtItem*)mbuf.data();
        for (DWORD i = 0; i < mn; i++) ded = std::max(ded, (double)it[i].v.l);
    }
    double tf = nowMs() - t0;
    pdhFmtTimes.push_back(tf);
    printf("  pdh: %.1f%% (tipo di motore più occupato), dedicata %.2f GB; %d istanze; raccolta %.3f ms, lettura %.3f ms\n",
           sumMax, ded / 1073741824.0, instances, t, tf);
}

int main(int argc, char** argv) {
    int rounds = argc > 1 ? atoi(argv[1]) : 5;
    if (rounds < 2) rounds = 2;
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    int ncpu = (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    printf("processori logici: %d (gruppo 0: %lu)\n", ncpu, si.dwNumberOfProcessors);
    PFN_NtQSI q = (PFN_NtQSI)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
    kmtInit();
    pdhInit();
    for (int r = 0; r < rounds; r++) {
        printf("giro %d\n", r + 1);
        cpuRound(q, (int)si.dwNumberOfProcessors);
        kmtRound();
        pdhRound();
        if (r + 1 < rounds) Sleep(1000);
    }
    printf("\nmediane: cpu per processore %.3f ms; kmt totale %.3f ms, memoria %.3f ms, per processo %.3f ms; "
           "pdh raccolta %.3f ms, lettura %.3f ms (caricamento %.3f ms, apertura %.3f ms, %d moduli in più)\n",
           median(cpuTimes), median(kmtTotTimes), median(kmtMemTimes), median(kmtProcTimes), median(pdhTimes),
           median(pdhFmtTimes), pdhLoadMs, pdhOpenMs, pdhModulesAfter - pdhModulesBefore);
    return 0;
}
