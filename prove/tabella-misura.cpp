// Misura e verifica di ordine, filtri, valori e gruppi della lista di [z]f su 100.000 voci, con il
// codice vero (prompt 069: la tabella in core/). Compila la unity build intera di [z]f, senza
// wWinMain (ZF_NO_MAIN), crea lo stato di una finestra senza la finestra e un Listing finto con le
// funzioni di lettura (addEntry, buildKeys, buildLower): nomi con numeri ed estensioni, date e
// dimensioni a caso, seme fisso. Le date stanno tra l'una e le 23 di un giorno, contando i giorni
// dalla mezzanotte di oggi: i valori del filtro ("Oggi", "Questa settimana"…) non cambiano con l'ora
// a cui si esegue, se non a cavallo della mezzanotte.
//
// Senza argomenti misura: ogni riga è la mediana di 20 giri (ms); due esecuzioni dello stesso exe
// danno il rumore. Le misure in Dettagli con una cartella vera restano a /prova (F12).
// Con "verifica" scrive un'impronta di ogni risultato (ordine, vista, valori con i conteggi, gruppi,
// testo del filtro): l'exe di prima e quello di dopo un cambio devono scrivere le stesse righe.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\tabella-misura.cpp /Ibuild'
// Eseguire da una cartella sua, perché il registro dei rallentamenti va accanto all'exe e non deve
// finire in build\z-f-log.txt:
//   mkdir -p build/misura && cp build/tabella-misura.exe build/misura/ && build/misura/tabella-misura.exe [verifica]
// Prima e dopo un cambio, misure e verifica insieme: bash prove/confronto.sh prove/tabella-misura.cpp [ref]
//
// Le misure sono in docs/z-f/ARCHITETTURA.md, "La tabella".

#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>

static const int kN = 100000, kRuns = 20;
static Listing g_l, g_drives;

static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
static uint64_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return g_rng; }

// Nomi come in una cartella vera e grande: parole, numeri (l'ordine naturale lavora), estensioni
// ripetute e qualcuna rara; una voce su venti è una cartella, qualcuna un collegamento
static void fakeListing() {
    static const wchar_t* const words[] = { L"Documento", L"IMG_", L"report-v", L"Fattura ", L"backup_", L"note",
                                            L"progetto ", L"Foto ", L"scan", L"lettera ", L"dati_", L"video " };
    static const wchar_t* const exts[] = { L"txt", L"jpg", L"pdf", L"png", L"docx", L"xlsx", L"mp4", L"zip",
                                           L"cpp", L"h", L"json", L"log", L"dll", L"exe", L"md", L"lnk" };
    SYSTEMTIME now;
    GetLocalTime(&now);
    const uint64_t mid = localMidnight(now), day = 864000000000ull, hour = day / 24;
    auto when = [&](uint64_t days) { return mid - days * day + hour + rnd() % (22 * hour); };
    g_l.path = L"C:\\finta";
    for (int i = 0; i < kN; i++) {
        bool dir = rnd() % 20 == 0;
        wchar_t name[64];
        int len;
        const wchar_t* w = words[rnd() % 12];
        unsigned num = (unsigned)(rnd() % 50000);
        if (dir) len = swprintf(name, 64, L"%ls%u", w, num);
        else if (rnd() % 50 == 0) len = swprintf(name, 64, L"%ls%u.x%u", w, num, (unsigned)(rnd() % 200)); // estensioni rare
        else len = swprintf(name, 64, L"%ls%u.%ls", w, num, exts[rnd() % 16]);
        // Date: metà negli ultimi 60 giorni (Oggi, Ieri, questa settimana…), qualcuna domani, il
        // resto in 15 anni; senza data di creazione una su cento
        uint64_t r = rnd() % 100;
        uint64_t mtime = r < 2 ? mid + day + hour : when(r < 50 ? rnd() % 60 : rnd() % (15 * 365));
        uint64_t ctime = rnd() % 100 == 0 ? 0 : mtime - (rnd() % 30) * day;
        uint64_t size = dir ? 0 : rnd() % (1ull << (rnd() % 34)); // da pochi byte a 16 GB, fasce tutte piene
        uint32_t attr = dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
        if (rnd() % 10 == 0) attr |= FILE_ATTRIBUTE_READONLY;
        if (rnd() % 30 == 0) attr |= FILE_ATTRIBUTE_HIDDEN;
        if (rnd() % 40 == 0) attr &= ~(uint32_t)FILE_ATTRIBUTE_ARCHIVE; // qualcuna senza attributi
        addEntry(&g_l, name, (uint32_t)len, attr, size, mtime, ctime);
    }
    buildKeys(&g_l);
    buildLower(&g_l);
    // Collegamenti: le voci .lnk, metà con una destinazione (la colonna Destinazione)
    for (uint32_t i = 0; i < (uint32_t)g_l.e.size(); i++) {
        const Entry& e = g_l.e[i];
        if (!e.extOff || wcscmp(g_l.lowerName(e) + e.extOff, L"lnk")) continue;
        g_l.lnk.push_back(i);
        LinkTarget t;
        t.known = true;
        if (rnd() % 2) t.path = L"C:\\dest\\" + std::to_wstring(rnd() % 5000);
        g_l.lnkTo.push_back(t);
    }
    // Questo PC: unità e percorsi di rete (tipo di unità in size; DRIVE_NETPLACE oltre 64)
    g_drives.isDrives = true;
    static const UINT kinds[] = { DRIVE_FIXED, DRIVE_REMOVABLE, DRIVE_REMOTE, DRIVE_CDROM, DRIVE_NETPLACE, DRIVE_FIXED };
    for (int i = 0; i < 12; i++) {
        wchar_t name[16];
        int len = swprintf(name, 16, L"%c:\\", L'C' + i);
        addEntry(&g_drives, name, (uint32_t)len, FILE_ATTRIBUTE_DIRECTORY, kinds[i % 6], 0);
    }
    buildKeys(&g_drives);
    buildLower(&g_drives);
}

template <class Fn> static double median(Fn fn) {
    double t[kRuns];
    for (int i = 0; i < kRuns; i++) { double t0 = nowMs(); fn(); t[i] = nowMs() - t0; }
    std::sort(t, t + kRuns);
    return (t[kRuns / 2 - 1] + t[kRuns / 2]) / 2;
}
static void line(const char* what, double ms) { printf("%-32s %8.3f ms   (vista %zu, gruppi %zu)\n", what, ms, A.view.size(), A.groups.size()); }

// Le chiamate che cambiano con la tabella del motore. Il ramo #else è il codice di prima (ColFilter,
// colValues): serve a compilare questo file in un checkout precedente a core/table.h, per avere
// l'exe "di prima" da confrontare (misure e verifica) con lo stesso programma
#if __has_include("../core/table.h")
static void filterSet(int c, uint32_t key, const wchar_t* text) { tableFilterFlip(A.colFilter, c, TableValue{ key, text ? text : L"" }); }
static std::wstring valuesOf(int c, size_t* n = nullptr) {
    std::vector<uint32_t> vis;
    std::vector<TableCount> vals;
    FileRows rows(A.cur, A.colFilter.cols(c) | 1u << c);
    tableFilterInto(rows, A, vis, c);
    tableValues(rows, c, vis, A.colFilter, vals);
    if (n) *n = vals.size();
    std::wstring s = std::to_wstring(vis.size()) + L":";
    for (auto& v : vals) s += colValueLabel(c, v.v) + L"=" + std::to_wstring(v.n) + L";";
    return s;
}
static std::wstring filterText(int c) { return tableFilterText(FileRows(A.cur), A.colFilter, c); }
#else
static void filterSet(int c, uint32_t key, const wchar_t* text) { colFilterFlip(A.colFilter, c, ColValue{ key, text ? text : L"" }); }
static std::wstring valuesOf(int c, size_t* n = nullptr) {
    std::vector<uint32_t> vis;
    std::vector<ColCount> vals;
    filterInto(vis, c);
    colValues(c, A.cur, vis, A.colFilter, vals);
    if (n) *n = vals.size();
    std::wstring s = std::to_wstring(vis.size()) + L":";
    for (auto& v : vals) s += colValueLabel(c, v.v) + L"=" + std::to_wstring(v.n) + L";";
    return s;
}
static std::wstring filterText(int c) { return colFilterText(A.colFilter, c); }
#endif

// --- verifica: un'impronta per ogni risultato -----------------------------------------------------
static uint64_t fnv(const void* p, size_t n, uint64_t h = 1469598103934665603ull) {
    const unsigned char* b = (const unsigned char*)p;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ull; }
    return h;
}
static uint64_t fnvV(const std::vector<uint32_t>& v) { return fnv(v.data(), v.size() * sizeof(uint32_t)); }
static uint64_t fnvS(const std::wstring& s) { return fnv(s.data(), s.size() * sizeof(wchar_t)); }
static void out(const char* what, size_t n, uint64_t h) { printf("%-44s %7zu  %016llx\n", what, n, (unsigned long long)h); }
static std::wstring groupsText() {
    std::wstring s;
    for (const Group& g : A.groups)
        s += colValueLabel(A.groupCol, g.v) + L"/" + std::to_wstring(g.first) + L"/" + std::to_wstring(g.n) + L"/" +
             std::to_wstring(g.total) + (g.closed ? L"x;" : L";");
    return s;
}
static void viewOut(const char* what) { out(what, A.view.size(), fnvV(A.view)); }

static void verify() {
    char buf[96];
    static const char* const names[] = { "Nome", "Data", "Dimensione", "Destinazione", "Tipo", "Creazione", "Attributi" };
    for (int c = 0; c < COL_COUNT; c++)
        for (int d = 0; d < 2; d++) {
            A.sortCol = c;
            A.sortDesc = d != 0;
            resort();
            snprintf(buf, sizeof buf, "ordine %s%s", names[c], d ? " desc" : "");
            out(buf, A.order.size(), fnvV(A.order));
        }
    A.sortCol = COL_NAME;
    A.sortDesc = false;
    resort();

    static const wchar_t* const needles[] = { L"12", L"IMG", L"zz", L".JPG" };
    for (const wchar_t* n : needles) {
        A.filter = n;
        rebuildView(true);
        snprintf(buf, sizeof buf, "filtro per nome \"%ls\"", n);
        viewOut(buf);
    }
    A.filter.clear();

    struct Pick { int c; uint32_t key; const wchar_t* text; }; // non F: è lo stato dei font (ZF_WIN)
    struct Case { const char* name; Pick f[3]; int n; const wchar_t* needle; };
    static const Case cases[] = {
        { "Tipo jpg + cartelle", { { COL_TYPE, TK_EXT, L"jpg" }, { COL_TYPE, TK_DIR, nullptr } }, 2, nullptr },
        { "Tipo rara x17 + che non c'è", { { COL_TYPE, TK_EXT, L"x17" }, { COL_TYPE, TK_EXT, L"nonc'e" } }, 2, nullptr },
        { "Data settimana + anno", { { COL_DATE, DK_WEEK, nullptr }, { COL_DATE, DK_YEAR, nullptr } }, 2, nullptr },
        { "Data 2015 + domani", { { COL_DATE, 2015, nullptr }, { COL_DATE, DK_FUTURE, nullptr } }, 2, nullptr },
        { "Creazione oggi + senza data", { { COL_CTIME, DK_TODAY, nullptr }, { COL_CTIME, DK_NONE, nullptr } }, 2, nullptr },
        { "Dimensione 16K + oltre 4G", { { COL_SIZE, SK_16K, nullptr }, { COL_SIZE, SK_MORE, nullptr } }, 2, nullptr },
        { "Attributi R + nessuno", { { COL_ATTR, 1u, nullptr }, { COL_ATTR, AK_NONE, nullptr } }, 2, nullptr },
        { "Tipo jpg, Data anno, Attr. H, nome 1", { { COL_TYPE, TK_EXT, L"jpg" }, { COL_DATE, DK_YEAR, nullptr }, { COL_ATTR, 2u, nullptr } }, 3, L"1" },
    };
    for (const Case& k : cases) {
        A.colFilter.clear();
        for (int i = 0; i < k.n; i++) filterSet(k.f[i].c, k.f[i].key, k.f[i].text);
        A.filter = k.needle ? k.needle : L"";
        rebuildView(true);
        snprintf(buf, sizeof buf, "filtro %s", k.name);
        viewOut(buf);
        for (int c = 0; c < COL_COUNT; c++) {
            if (!colFilterable(c)) continue;
            std::wstring v = valuesOf(c);
            snprintf(buf, sizeof buf, "  valori %s", names[c]);
            out(buf, v.size(), fnvS(v));
            if (A.colFilter.on(c)) { std::wstring t = filterText(c); snprintf(buf, sizeof buf, "  testo del filtro %s", names[c]); out(buf, t.size(), fnvS(t)); }
        }
    }
    A.colFilter.clear();
    A.filter.clear();
    rebuildView(true);

    static const int gcols[] = { COL_TYPE, COL_DATE, COL_CTIME, COL_SIZE, COL_ATTR };
    for (int c : gcols)
        for (int s = 0; s < 3; s++) {
            A.groupCol = c;
            A.sortCol = s == 0 ? COL_NAME : c;
            A.sortDesc = s == 2;
            A.groupClosed.clear();
            resort();
            std::wstring g = groupsText();
            snprintf(buf, sizeof buf, "gruppi %s, ordine %s%s", names[c], names[A.sortCol], A.sortDesc ? " desc" : "");
            out(buf, A.groups.size(), fnvS(g) ^ fnvV(A.view));
            if (A.groups.size() > 3) {
                A.groupClosed.push_back(A.groups[1].v);
                A.groupClosed.push_back(A.groups[3].v);
                applyFilter();
                g = groupsText();
                snprintf(buf, sizeof buf, "  chiusi il 2 e il 4");
                out(buf, A.view.size(), fnvS(g) ^ fnvV(A.view));
            }
        }
    A.groupCol = -1;
    A.groupClosed.clear();

    // Questo PC: ordine, valori e gruppi per tipo di unità
    A.cur = &g_drives; // come onListing: vista, ordine e cursore della cartella di prima non valgono più
    A.selFlags.assign(g_drives.e.size(), 0);
    A.order.clear();
    A.view.clear();
    A.sel = 0;
    A.anchor = -1;
    A.colFilter.clear();
    for (int d = 0; d < 2; d++) {
        A.sortCol = COL_TYPE;
        A.sortDesc = d != 0;
        A.groupCol = COL_TYPE;
        resort();
        std::wstring g = groupsText(), v = valuesOf(COL_TYPE);
        out(d ? "Questo PC, Tipo desc" : "Questo PC, Tipo", A.groups.size(), fnvS(g) ^ fnvS(v) ^ fnvV(A.view));
    }
    filterSet(COL_TYPE, TK_DRIVE + DRIVE_NETPLACE, nullptr);
    A.groupCol = -1;
    rebuildView(true);
    viewOut("Questo PC, filtro percorsi di rete");
    A.colFilter.clear();
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); // un crash non perde le righe già scritte
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    double t0 = nowMs();
    fakeListing();
    winStateNew();
    A.zoom = ZOOM_DETAILS;
    A.cur = &g_l;
    A.selFlags.assign(g_l.e.size(), 0);
    // L'uscita senza distruttori: i Listing statici e lo stato della finestra, distrutti dal runtime
    // in un ordine che [z]f non prevede (lo stato è del thread della finestra), fermano il programma
    if (argc > 1 && !strcmp(argv[1], "verifica")) { verify(); ExitProcess(0); }
    printf("Listing finto: %d voci in %.1f ms\n", kN, nowMs() - t0);

    static const struct { const char* name; int col; } sorts[] = {
        { "resort Nome", COL_NAME }, { "resort Data", COL_DATE }, { "resort Dimensione", COL_SIZE }, { "resort Tipo", COL_TYPE } };
    for (auto& s : sorts) {
        A.sortCol = s.col;
        A.sortDesc = false;
        line(s.name, median([] { resort(); }));
    }
    A.sortCol = COL_NAME;
    resort();

    A.filter = L"12";
    line("filtro per nome \"12\"", median([] { rebuildView(true); }));
    A.filter.clear();

    filterSet(COL_TYPE, TK_EXT, L"jpg");
    filterSet(COL_TYPE, TK_DIR, nullptr);
    line("filtro Tipo (jpg, cartelle)", median([] { rebuildView(true); }));
    A.colFilter.clear();
    filterSet(COL_DATE, DK_YEAR, nullptr);
    filterSet(COL_DATE, DK_WEEK, nullptr);
    line("filtro Data (settimana, anno)", median([] { rebuildView(true); }));
    A.colFilter.clear();
    rebuildView(true);

    size_t n = 0;
    line("valori Tipo", median([&] { valuesOf(COL_TYPE, &n); }));
    printf("%-32s %zu valori\n", "", n);
    line("valori Data", median([&] { valuesOf(COL_DATE, &n); }));
    printf("%-32s %zu valori\n", "", n);

    static const struct { const char* name; int col; } groups[] = {
        { "gruppi Tipo", COL_TYPE }, { "gruppi Data", COL_DATE }, { "gruppi Dimensione", COL_SIZE } };
    for (auto& g : groups) {
        A.groupCol = g.col;
        line(g.name, median([] { applyFilter(); }));
    }
    A.groupCol = -1;
    ExitProcess(0);
}
