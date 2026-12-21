// Misura (prompt 148): il confronto per contenuto e le cartelle con differenze (comparefs.cpp), con il codice vero
// di [z]f (cmpFilesEqual, cmpTree). Risponde a tre domande, con numeri:
//   1. un hash serve? la velocità di un hash non crittografico a 64 bit contro memcmp, in memoria, e la
//      lettura di un file con hash contro la lettura di due file con confronto dei blocchi;
//   2. quanto costano 10.000 file piccoli per lato: la visita senza contenuto (data e dimensione) e con il
//      contenuto, uguali e con una differenza, e la visita ripetuta (la memoria degli esiti);
//   3. un file grande: MB/s del confronto, e l'effetto della dimensione del blocco di lettura.
// La cartella dei dati: il primo argomento (predefinito build\misura\contenuto-dati); con \\localhost\C$\... la
// stessa prova passa da una condivisione (SMB sulla stessa macchina: la "rete finta").
// Esce con 0 se i controlli di correttezza (uguali, diverso al primo e all'ultimo file, cartelle) tornano.
//
// Compilare e eseguire (da Bash, nella cartella del progetto; da una cartella sua, perché il registro
// dei rallentamenti va accanto all'exe):
//   cmd //c '.\build.bat prova prove\confronto-contenuto-misura.cpp /Ibuild'
//   mkdir -p build/misura && cp build/confronto-contenuto-misura.exe build/misura/ && build/misura/confronto-contenuto-misura.exe [cartella-dati] [MB-file-grande]

#define ZF_NO_MAIN
#define ZF_MISURA // g_cmpThreads è una variabile solo qui (comparefs.cpp): la misura li prova a uno a uno
#include "../app/z-f/z-f.cpp"
#include <cstdio>

static int g_fail = 0;
static void check(bool ok, const char* what) {
    printf("%s  %s\n", ok ? "ok    " : "FALLITA", what);
    if (!ok) g_fail++;
}

static bool mkdirs(const std::wstring& p) {
    if (CreateDirectoryW(longPath(p).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS) return true;
    size_t k = p.find_last_of(L'\\');
    if (k == std::wstring::npos || !mkdirs(p.substr(0, k))) return false;
    return CreateDirectoryW(longPath(p).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
}

// Un file di n byte con il disegno `seed` (i byte dipendono solo da seed e dalla posizione), data t
static bool writeFile(const std::wstring& p, uint64_t n, uint64_t seed, uint64_t t) {
    HANDLE h = CreateFileW(longPath(p).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    std::vector<uint64_t> blk(1 << 17); // 1 MB
    uint64_t pos = 0;
    while (pos < n) {
        size_t w = (size_t)std::min<uint64_t>(n - pos, blk.size() * 8);
        for (size_t i = 0; i < (w + 7) / 8; i++) {
            uint64_t x = (pos / 8 + i + seed) * 0x9E3779B97F4A7C15ull;
            blk[i] = x ^ (x >> 29);
        }
        DWORD wr = 0;
        if (!WriteFile(h, blk.data(), (DWORD)w, &wr, nullptr) || wr != w) { CloseHandle(h); return false; }
        pos += w;
    }
    FILETIME ft;
    ft.dwLowDateTime = (DWORD)t;
    ft.dwHighDateTime = (DWORD)(t >> 32);
    SetFileTime(h, &ft, &ft, &ft);
    CloseHandle(h);
    return true;
}

// Un hash a 64 bit non crittografico: quattro corsie, moltiplicazioni (il genere di xxHash64), 8 byte per giro
static uint64_t hash64(const uint8_t* p, size_t n) {
    const uint64_t P1 = 0x9E3779B185EBCA87ull, P2 = 0xC2B2AE3D27D4EB4Full;
    uint64_t a = 1, b = 2, c = 3, d = 4;
    size_t i = 0;
    for (; i + 32 <= n; i += 32) {
        uint64_t w[4];
        memcpy(w, p + i, 32);
        a = (a ^ (w[0] * P2)) * P1; a = (a << 31) | (a >> 33);
        b = (b ^ (w[1] * P2)) * P1; b = (b << 31) | (b >> 33);
        c = (c ^ (w[2] * P2)) * P1; c = (c << 31) | (c >> 33);
        d = (d ^ (w[3] * P2)) * P1; d = (d << 31) | (d >> 33);
    }
    uint64_t h = a ^ ((b << 7) | (b >> 57)) ^ ((c << 12) | (c >> 52)) ^ ((d << 18) | (d >> 46));
    for (; i < n; i++) h = (h ^ p[i]) * P1;
    return h ^ (h >> 32);
}

static void memoria() {
    printf("\n== 1. hash o confronto, in memoria (64 MB, 20 giri) ==\n");
    const size_t N = 64u << 20;
    std::vector<uint8_t> x(N), y(N);
    for (size_t i = 0; i < N; i++) x[i] = y[i] = (uint8_t)(i * 2654435761u >> 24);
    double t0 = nowMs();
    volatile uint64_t sink = 0;
    for (int k = 0; k < 20; k++) sink = sink + hash64(x.data(), N);
    double th = nowMs() - t0;
    t0 = nowMs();
    int eq = 0;
    for (int k = 0; k < 20; k++) eq += memcmp(x.data(), y.data(), N) == 0;
    double tc = nowMs() - t0;
    double gb = 20.0 * N / (1 << 30);
    printf("hash 64 bit:  %.0f ms  %.2f GB/s\n", th, gb / (th / 1000));
    printf("memcmp:       %.0f ms  %.2f GB/s  (%d uguali)\n", tc, gb / (tc / 1000), eq);
}

// Una cartella con n file piccoli (size byte) in 20 sottocartelle, uguali tra le due radici ma con le date diverse
// (quella di b è spostata di un giorno: per contenuto la data non conta, per data sì)
static void crea(const std::wstring& ra, const std::wstring& rb, int n, int size) {
    const uint64_t kT = 132000000000000000ull, kDay = 864000000000ull;
    for (int i = 0; i < n; i++) {
        std::wstring sub = L"d" + std::to_wstring(i % 20), name = L"f" + std::to_wstring(i) + L".dat";
        if (i < 20) { mkdirs(ra + L"\\" + sub); mkdirs(rb + L"\\" + sub); }
        writeFile(ra + L"\\" + sub + L"\\" + name, (uint64_t)size, (uint64_t)i, kT);
        writeFile(rb + L"\\" + sub + L"\\" + name, (uint64_t)size, (uint64_t)i, kT + kDay);
    }
}

static const char* tn(uint8_t t) { return t == CMT_SAME ? "uguali" : t == CMT_DIFF ? "diverse" : t == CMT_OVER ? "non verificate" : "interrotta"; }

static void piccoli(const std::wstring& base, int n, int size) {
    printf("\n== 2. %d file da %d byte per lato, in 20 sottocartelle ==\n", n, size);
    std::wstring ra = base + L"\\piccoli-a", rb = base + L"\\piccoli-b";
    double t0 = nowMs();
    crea(ra, rb, n, size);
    printf("creati in %.0f ms\n", nowMs() - t0);
    std::unique_ptr<CmpGroup> grp(new CmpGroup());
    auto stop = [] { return false; };
    CmpTreeStats st;
    // per data: con le date diverse di un giorno, "diverso" subito (la prima differenza), senza leggere niente
    t0 = nowMs();
    uint8_t r = cmpTree(*grp, ra, rb, false, stop, st);
    printf("per data, date diverse:  %-14s %.1f ms  (%llu voci viste)\n", tn(r), nowMs() - t0, (unsigned long long)st.entries);
    check(r == CMT_DIFF, "per data, con le date diverse di un giorno: con differenze");
    // per contenuto: la data non conta, sono uguali; la prima volta si legge tutto. Con 1, 2, 4, 8 e 16 file insieme
    for (size_t th : { 1, 2, 4, 8, 16 }) {
        g_cmpThreads = th;
        grp.reset(new CmpGroup(th)); // il gruppo nasce con il numero di thread
        g_cmpV.m.clear();
        st = CmpTreeStats();
        t0 = nowMs();
        r = cmpTree(*grp, ra, rb, true, stop, st);
        double t = nowMs() - t0;
        printf("per contenuto, %2zu insieme: %-14s %.1f ms  %.0f file/s\n", th, tn(r), t, n / (t / 1000));
    }
    g_cmpThreads = ui::CMP_READ_THREADS;
    grp.reset(new CmpGroup());
    g_cmpV.m.clear();
    st = CmpTreeStats();
    t0 = nowMs();
    r = cmpTree(*grp, ra, rb, true, stop, st);
    double t1 = nowMs() - t0;
    printf("per contenuto, uguali:   %-14s %.1f ms  (%llu voci, %.1f MB letti)  %.0f file/s\n", tn(r), t1,
           (unsigned long long)st.entries, st.bytes / 1048576.0, n / (t1 / 1000));
    check(r == CMT_SAME, "per contenuto, date diverse e contenuto uguale: uguali");
    // di nuovo: la memoria degli esiti
    st = CmpTreeStats();
    t0 = nowMs();
    r = cmpTree(*grp, ra, rb, true, stop, st);
    printf("per contenuto, di nuovo: %-14s %.1f ms  (memoria degli esiti)\n", tn(r), nowMs() - t0);
    check(r == CMT_SAME, "di nuovo: uguali");
    // un file diverso, l'ultimo letto: stessa dimensione, un byte cambiato
    std::wstring last = rb + L"\\d" + std::to_wstring((n - 1) % 20) + L"\\f" + std::to_wstring(n - 1) + L".dat";
    writeFile(last, (uint64_t)size, 999999, 132000000000000000ull);
    g_cmpV.m.clear();
    st = CmpTreeStats();
    t0 = nowMs();
    r = cmpTree(*grp, ra, rb, true, stop, st);
    printf("per contenuto, uno diverso: %-11s %.1f ms  (%.1f MB letti)\n", tn(r), nowMs() - t0, st.bytes / 1048576.0);
    check(r == CMT_DIFF, "un file diverso tra 10.000: con differenze");
    // un file in meno: il numero di voci basta
    DeleteFileW(longPath(last).c_str());
    st = CmpTreeStats();
    t0 = nowMs();
    r = cmpTree(*grp, ra, rb, true, stop, st);
    printf("un file manca: %-26s %.1f ms\n", tn(r), nowMs() - t0);
    check(r == CMT_DIFF, "un file manca da una parte: con differenze");
    // il tetto delle voci
    st = CmpTreeStats();
    writeFile(last, (uint64_t)size, (uint64_t)(n - 1), 132000000000000000ull + 864000000000ull);
    t0 = nowMs();
    r = cmpTree(*grp, ra, rb, true, stop, st);
    printf("rimesso uguale: %-25s %.1f ms\n", tn(r), nowMs() - t0);
    check(r == CMT_SAME, "rimesso uguale: uguali");
}

// La visita senza contenuto: n file vuoti per lato con le stesse date, in 20 sottocartelle. Quanto costa una
// cartella uguale da girare tutta (nessuna differenza che fermi la visita), per tarare il tetto delle voci
static void visita(const std::wstring& base, int n) {
    printf("\n== 2b. visita di %d voci per lato, senza contenuto (stesse date) ==\n", n);
    std::wstring ra = base + L"\\visita-a", rb = base + L"\\visita-b";
    const uint64_t kT = 132000000000000000ull;
    double t0 = nowMs();
    for (int i = 0; i < n; i++) {
        std::wstring sub = L"d" + std::to_wstring(i % 20), name = L"f" + std::to_wstring(i) + L".dat";
        if (i < 20) { mkdirs(ra + L"\\" + sub); mkdirs(rb + L"\\" + sub); }
        writeFile(ra + L"\\" + sub + L"\\" + name, 0, 0, kT);
        writeFile(rb + L"\\" + sub + L"\\" + name, 0, 0, kT);
    }
    printf("creati in %.0f ms\n", nowMs() - t0);
    CmpGroup grp;
    auto stop = [] { return false; };
    for (int giro = 0; giro < 3; giro++) {
        CmpTreeStats st;
        t0 = nowMs();
        uint8_t r = cmpTree(grp, ra, rb, false, stop, st);
        double t = nowMs() - t0;
        printf("giro %d: %-8s %.1f ms  %llu voci  %.0f voci/s\n", giro + 1, tn(r), t, (unsigned long long)st.entries, st.entries / (t / 1000));
        if (giro == 0) check(r == CMT_SAME, "visita di cartelle uguali: uguali");
    }
}

static void grande(const std::wstring& base, int mb) {
    printf("\n== 3. un file da %d MB per lato ==\n", mb);
    std::wstring pa = base + L"\\grande-a.bin", pb = base + L"\\grande-b.bin";
    double t0 = nowMs();
    writeFile(pa, (uint64_t)mb << 20, 7, 132000000000000000ull);
    writeFile(pb, (uint64_t)mb << 20, 7, 132000000000000000ull);
    printf("creati in %.0f ms\n", nowMs() - t0);
    CmpIo io;
    auto stop = [] { return false; };
    uint64_t sz = (uint64_t)mb << 20, rd = 0;
    g_cmpV.m.clear();
    t0 = nowMs();
    uint8_t r = cmpFilesEqual(io, pa, sz, 1, pb, sz, 1, stop, &rd);
    double t1 = nowMs() - t0;
    printf("confronto a blocchi (%u KB): %s  %.0f ms  %.0f MB/s per lato\n", (unsigned)(ui::CMP_READ_BLOCK >> 10), r == CMR_SAME ? "uguali" : "DIVERSI", t1, mb / (t1 / 1000));
    check(r == CMR_SAME, "file grande uguale: uguali");
    // lo stesso con un hash per file: si legge a blocchi tutto A e tutto B, e si confrontano le due impronte
    t0 = nowMs();
    uint64_t h[2] = {};
    for (int k = 0; k < 2; k++) {
        HANDLE f = cmpOpen(k ? pb : pa);
        uint64_t hh = 0;
        DWORD g = 0;
        while (ReadFile(f, io.buf.get(), (DWORD)ui::CMP_READ_BLOCK, &g, nullptr) && g) hh = hh * 31 + hash64(io.buf.get(), g);
        CloseHandle(f);
        h[k] = hh;
    }
    double t2 = nowMs() - t0;
    printf("hash dei due file:       %s  %.0f ms  %.0f MB/s per lato\n", h[0] == h[1] ? "uguali" : "DIVERSI", t2, mb / (t2 / 1000));
    // differenza al primo blocco: il confronto si ferma, l'hash no
    writeFile(pb, sz, 8, 132000000000000000ull);
    g_cmpV.m.clear();
    rd = 0;
    t0 = nowMs();
    r = cmpFilesEqual(io, pa, sz, 1, pb, sz, 2, stop, &rd);
    printf("diversi al primo blocco: %s  %.1f ms  (%.1f MB letti per lato; l'hash li leggerebbe tutti)\n", r == CMR_DIFF ? "diversi" : "??", nowMs() - t0, rd / 1048576.0);
    check(r == CMR_DIFF && rd <= 2 * ui::CMP_READ_BLOCK, "file grande diverso al primo blocco: si ferma subito");
    DeleteFileW(longPath(pa).c_str());
    DeleteFileW(longPath(pb).c_str());
}

int wmain(int argc, wchar_t** argv) {
    LARGE_INTEGER qf;
    QueryPerformanceFrequency(&qf);
    g_qpcFreq = (double)qf.QuadPart;
    g_cmpOnWins = 1; // una finestra col confronto acceso: senza, cmpVerdictPut non ricorda gli esiti
    if (getenv("SFONDO")) SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN); // come cmpDeepRun: anche il thread che chiama in sfondo
    std::wstring base = argc > 1 ? argv[1] : L"";
    if (base.empty()) {
        wchar_t cwd[MAX_PATH];
        GetCurrentDirectoryW(MAX_PATH, cwd);
        base = std::wstring(cwd) + L"\\contenuto-dati";
    }
    int mb = argc > 2 ? _wtoi(argv[2]) : 512;
    mkdirs(base);
    printf("dati in %ls\n", base.c_str());
    memoria();
    piccoli(base, 10000, 4096);
    visita(base, 20000);
    grande(base, mb);
    printf("\n%s (%d controlli falliti)\n", g_fail ? "FALLITA" : "TUTTO OK", g_fail);
    return g_fail ? 1 : 0;
}
