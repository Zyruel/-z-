// Misura (prompt 045): il confronto di due Listing già ordinate per nome, con il codice vero di [z]f
// (addEntry, buildKeys, buildLower, sortListing; crossCmp riscrive keyCmp tra due Listing). Due strade:
//   - unione: un passaggio sui due `order` (cartelle prima, poi la chiave naturale del nome), come
//     serve a una vista con le liste allineate (righe "manca");
//   - hash: nome minuscolo -> voce dell'altro lato, come serve a due liste indipendenti con lo
//     scorrimento agganciato per nome.
// Lo stato di ogni voce: uguale, diversa (dimensione, o data oltre 2 s: FAT), solo qui, solo là.
// Due serie di nomi: "vari" (12 parole, 16 estensioni) e "IMG_" (un prefisso comune lungo).
// Il 10% delle voci di A manca in B, il 10% ha un'altra dimensione, il 10% un'altra data (la metà
// di questi entro 2 s), e B ha il 10% di voci in più. Ogni riga è la mediana di 20 giri (ms); le due
// strade danno gli stessi conteggi (la riga "CONCORDANO"), salvo per un file e una cartella con lo
// stesso nome: l'hash li abbina (ST_KIND, non contato), l'unione li mette su due righe, "solo qui" e
// "solo là". I dati finti non ne hanno, quindi "CONCORDANO" non prova quel caso.
// L'unione si misura due volte: con il vettore delle righe già cresciuto (come l'hash riusa i suoi
// vettori) e con un vettore nuovo a ogni giro, che è l'uso vero (il risultato nasce a ogni ricalcolo).
//
// Compilare e eseguire (da Bash, nella cartella del progetto; da una cartella sua, perché il registro
// dei rallentamenti va accanto all'exe):
//   cmd //c '.\build.bat prova prove\confronto-cartelle-misura.cpp /Ibuild'
//   mkdir -p build/misura && cp build/confronto-cartelle-misura.exe build/misura/ && build/misura/confronto-cartelle-misura.exe

#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>
#include <string_view>
#include <unordered_map>

static const int kRuns = 20;
static volatile float g_sink; // il risultato dei giri: il compilatore non li toglie
static const uint64_t kTol = 20000000ull; // 2 s in intervalli da 100 ns

static uint64_t mix(uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

struct Fi { wchar_t name[64]; uint32_t len; bool dir; uint64_t size, mtime; };

static Fi makeFi(uint32_t id, bool common) {
    static const wchar_t* const words[] = { L"Documento", L"IMG_", L"report-v", L"Fattura ", L"backup_", L"note",
                                            L"progetto ", L"Foto ", L"scan", L"lettera ", L"dati_", L"video " };
    static const wchar_t* const exts[] = { L"txt", L"jpg", L"pdf", L"png", L"docx", L"xlsx", L"mp4", L"zip",
                                           L"cpp", L"h", L"json", L"log", L"dll", L"exe", L"md", L"lnk" };
    uint64_t h = mix(id);
    Fi f;
    f.dir = h % 20 == 0;
    if (common) f.len = f.dir ? swprintf(f.name, 64, L"Cartella%u", id) : swprintf(f.name, 64, L"IMG_%06u.jpg", id);
    else {
        const wchar_t* w = words[(h >> 8) % 12];
        f.len = f.dir ? swprintf(f.name, 64, L"%ls%u", w, id) : swprintf(f.name, 64, L"%ls%u.%ls", w, id, exts[(h >> 16) % 16]);
    }
    f.size = f.dir ? 0 : mix(h) % (1ull << 30);
    f.mtime = 132000000000000000ull + mix(h + 1) % (3000ull * 864000000000ull);
    return f;
}

struct Pair { Listing a, b; int onlyA = 0, onlyB = 0, diff = 0, same = 0; };

static void fill(Listing& l, const std::vector<Fi>& v) {
    std::vector<uint32_t> ord(v.size());
    for (uint32_t i = 0; i < ord.size(); i++) ord[i] = i;
    std::sort(ord.begin(), ord.end(), [](uint32_t x, uint32_t y) { return mix(x ^ 0x5555) < mix(y ^ 0x5555); }); // alla rinfusa
    for (uint32_t i : ord) {
        const Fi& f = v[i];
        addEntry(&l, f.name, f.len, f.dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE, f.size, f.mtime, f.mtime);
    }
    buildKeys(&l);
    buildLower(&l);
    sortListing(&l, l.order, COL_NAME, false);
}

static double g_sortMs;
static void makePair(Pair& p, int n, bool common) {
    std::vector<Fi> va, vb;
    for (int i = 0; i < n; i++) {
        Fi f = makeFi(i, common);
        va.push_back(f);
        uint64_t r = mix(i ^ 0xABCDEFull) % 100;
        if (r < 10) { p.onlyA++; continue; }
        Fi g = f;
        bool isDiff = false;
        if (r < 20 && !g.dir) { g.size += 1; isDiff = true; }
        else if (r < 30 && !g.dir) {
            bool over2s = r < 25;
            g.mtime += over2s ? 5 * 10000000ull : 1 * 10000000ull; // 5 s o 1 s
            isDiff = over2s;
        }
        vb.push_back(g);
        (isDiff ? p.diff : p.same)++;
    }
    for (int j = 0; j < n / 10; j++) { vb.push_back(makeFi(n + j, common)); p.onlyB++; }
    p.a.path = L"C:\\A";
    p.b.path = L"C:\\B";
    double t0 = nowMs();
    fill(p.a, va);
    fill(p.b, vb);
    g_sortMs = nowMs() - t0;
}

enum { ST_SAME, ST_DIFF, ST_ONLY_A, ST_ONLY_B, ST_KIND };
struct Row { uint32_t a, b; uint8_t st; }; // l'indice di Entry da ogni lato, -1 = manca

static inline bool isDir(const Entry& e) { return (e.attr & FILE_ATTRIBUTE_DIRECTORY) != 0; }
static inline uint8_t stateOf(const Entry& x, const Entry& y) {
    if (isDir(x) != isDir(y)) return ST_KIND;
    if (isDir(x)) return ST_SAME;
    if (x.size != y.size) return ST_DIFF;
    uint64_t d = x.mtime > y.mtime ? x.mtime - y.mtime : y.mtime - x.mtime;
    return d > kTol ? ST_DIFF : ST_SAME;
}

// Come keyCmp, ma tra due Listing: cartelle prima, poi la chiave, poi il nome minuscolo. Limite: a
// chiave uguale `order` ordina per il nome com'è (maiuscole e accenti contano), qui si spareggia
// col minuscolo: nomi che differiscono solo così possono stare in un altro ordine nei due lati e
// sfuggire all'unione. I dati finti non ne hanno: da provare con nomi veri (prompt 146)
static inline int crossCmp(const Listing& A_, const Entry& x, const Listing& B_, const Entry& y) {
    bool dx = isDir(x), dy = isDir(y);
    if (dx != dy) return dx ? -1 : 1;
    uint32_t n = std::min(x.keyLen, y.keyLen);
    int c = memcmp(A_.keys.data() + x.keyOff, B_.keys.data() + y.keyOff, n * sizeof(uint16_t));
    if (c) return c;
    if (x.keyLen != y.keyLen) return x.keyLen < y.keyLen ? -1 : 1;
    return wcscmp(A_.lowerName(x), B_.lowerName(y));
}

static void mergeRun(const Pair& p, std::vector<Row>& out, int* cnt) {
    out.clear();
    const Listing &A_ = p.a, &B_ = p.b;
    size_t i = 0, j = 0, na = A_.order.size(), nb = B_.order.size();
    while (i < na && j < nb) {
        const Entry& x = A_.e[A_.order[i]];
        const Entry& y = B_.e[B_.order[j]];
        int c = crossCmp(A_, x, B_, y);
        if (c < 0) { out.push_back({ A_.order[i++], (uint32_t)-1, ST_ONLY_A }); cnt[ST_ONLY_A]++; }
        else if (c > 0) { out.push_back({ (uint32_t)-1, B_.order[j++], ST_ONLY_B }); cnt[ST_ONLY_B]++; }
        else { uint8_t s = stateOf(x, y); out.push_back({ A_.order[i++], B_.order[j++], s }); cnt[s]++; }
    }
    for (; i < na; i++) { out.push_back({ A_.order[i], (uint32_t)-1, ST_ONLY_A }); cnt[ST_ONLY_A]++; }
    for (; j < nb; j++) { out.push_back({ (uint32_t)-1, B_.order[j], ST_ONLY_B }); cnt[ST_ONLY_B]++; }
}

// Senza righe allineate: lo stato di ogni voce di A e di B, cercando il nome minuscolo nell'altro lato
static void hashRun(const Pair& p, std::vector<uint8_t>& stA, std::vector<uint8_t>& stB, int* cnt) {
    const Listing &A_ = p.a, &B_ = p.b;
    std::unordered_map<std::wstring_view, uint32_t> mb;
    mb.reserve(B_.e.size() * 2);
    for (uint32_t k = 0; k < B_.e.size(); k++) mb.emplace(std::wstring_view(B_.lowerName(B_.e[k]), B_.e[k].nameLen), k);
    stA.assign(A_.e.size(), ST_ONLY_A);
    stB.assign(B_.e.size(), ST_ONLY_B);
    for (uint32_t k = 0; k < A_.e.size(); k++) {
        const Entry& x = A_.e[k];
        auto it = mb.find(std::wstring_view(A_.lowerName(x), x.nameLen));
        if (it == mb.end()) { cnt[ST_ONLY_A]++; continue; }
        uint8_t s = stateOf(x, B_.e[it->second]);
        stA[k] = s;
        stB[it->second] = s;
        cnt[s]++;
    }
    for (uint8_t s : stB) if (s == ST_ONLY_B) cnt[ST_ONLY_B]++;
}

// Il filtro "solo differenze" sulle righe già unite: un passaggio
static size_t onlyDiffs(const std::vector<Row>& rows, std::vector<uint32_t>& view) {
    view.clear();
    for (uint32_t k = 0; k < rows.size(); k++) if (rows[k].st != ST_SAME) view.push_back(k);
    return view.size();
}

template <class Fn> static void median(Fn fn, double& med, double& mn) {
    double t[kRuns];
    for (int i = 0; i < kRuns; i++) { double t0 = nowMs(); fn(); t[i] = nowMs() - t0; }
    std::sort(t, t + kRuns);
    med = (t[kRuns / 2 - 1] + t[kRuns / 2]) / 2;
    mn = t[0];
}

static void one(int n, bool common) {
    Pair* p = new Pair(); // mai distrutta apposta: l'uscita è ExitProcess, senza distruttori
    makePair(*p, n, common);
    printf("\n== %d voci in A, %zu in B, nomi %s (ordinare le due liste: %.1f ms) ==\n", n, p->b.e.size(), common ? "IMG_" : "vari", g_sortMs);
    std::vector<Row> rows;
    std::vector<uint8_t> sa, sb;
    std::vector<uint32_t> view;
    int cm[5] = {}, ch[5] = {};
    mergeRun(*p, rows, cm);
    hashRun(*p, sa, sb, ch);
    int exp[5] = { p->same, p->diff, p->onlyA, p->onlyB, 0 };
    bool ok = true;
    for (int s = 0; s < 4; s++) if (cm[s] != exp[s] || ch[s] != exp[s]) ok = false;
    printf("stati attesi/unione/hash: uguali %d/%d/%d  diverse %d/%d/%d  solo A %d/%d/%d  solo B %d/%d/%d  -> %s\n",
           exp[0], cm[0], ch[0], exp[1], cm[1], ch[1], exp[2], cm[2], ch[2], exp[3], cm[3], ch[3], ok ? "CONCORDANO" : "NON CONCORDANO");
    printf("righe unite %zu (%zu byte)\n", rows.size(), rows.size() * sizeof(Row));
    double med, mn;
    median([&] { int c[5] = {}; mergeRun(*p, rows, c); g_sink = (float)c[0]; }, med, mn);
    printf("%-34s mediana %8.3f ms   minimo %8.3f ms\n", "unione per nome (un passaggio)", med, mn);
    median([&] { std::vector<Row> fresh; int c[5] = {}; mergeRun(*p, fresh, c); g_sink = (float)fresh.size(); }, med, mn);
    printf("%-34s mediana %8.3f ms   minimo %8.3f ms\n", "unione, vettore nuovo a ogni giro", med, mn);
    median([&] { int c[5] = {}; hashRun(*p, sa, sb, c); g_sink = (float)c[0]; }, med, mn);
    printf("%-34s mediana %8.3f ms   minimo %8.3f ms\n", "hash dei nomi minuscoli", med, mn);
    median([&] { g_sink = (float)onlyDiffs(rows, view); }, med, mn);
    printf("%-34s mediana %8.3f ms   minimo %8.3f ms\n", "filtro solo differenze (righe unite)", med, mn);
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    initPunctRank();
    for (int n : { 10000, 100000 })
        for (bool common : { false, true }) one(n, common);
    ExitProcess(0); // senza distruttori: i Listing e lo stato statico di [z]f non si distruggono in ordine
}
