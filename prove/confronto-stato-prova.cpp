// Prova (prompt 145): lo stato di ogni voce del confronto tra due cartelle (compare.cpp, cmpMerge), con
// il codice vero di [z]f (addEntry, buildKeys, buildLower, sortListing, CmpSide). Verifica:
//   - i casi a mano: uguale, dimensione diversa, data entro e oltre 2 s, solo da una parte, cartella in
//     tutte e due, cartella e file con lo stesso nome, maiuscole diverse, accenti con la stessa chiave
//     ("Ê" e "é": il caso in cui lo spareggio di Listing::order e quello dei nomi minuscoli vanno in un
//     altro ordine), numeri (file2 prima di file10);
//   - che l'ordine per nome rifatto dal thread (cmpOrder) dia gli stessi stati di quello del riquadro;
//   - voci a caso (20.000 tentativi, circa 2.200 per lato: i nomi si ripetono) con maiuscole, accenti e numeri mescolati, contro un confronto per
//     tabella hash dei nomi minuscoli (la strada più semplice, senza l'ordine).
// Esce con 0 se tutto torna.
//
// Compilare e eseguire (da Bash, nella cartella del progetto; da una cartella sua, perché il registro
// dei rallentamenti va accanto all'exe):
//   cmd //c '.\build.bat prova prove\confronto-stato-prova.cpp /Ibuild'
//   mkdir -p build/misura && cp build/confronto-stato-prova.exe build/misura/ && build/misura/confronto-stato-prova.exe

#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>
#include <string_view>
#include <unordered_map>

static int g_fail = 0;
static void check(bool ok, const char* what) {
    printf("%s  %s\n", ok ? "ok    " : "FALLITA", what);
    if (!ok) g_fail++;
}

static const uint64_t kSec = 10000000ull;
static const uint64_t kT0 = 132000000000000000ull;

struct Fi { std::wstring name; bool dir; uint64_t size, mtime; };

static void fill(Listing& l, const std::vector<Fi>& v) {
    for (const Fi& f : v)
        addEntry(&l, f.name.c_str(), (uint32_t)f.name.size(), f.dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE, f.size, f.mtime, f.mtime);
    buildKeys(&l);
    buildLower(&l);
    sortListing(&l, l.order, COL_NAME, false);
}

static CmpSide side(const Listing& l, bool ordered) {
    CmpSide s;
    s.id = l.id;
    s.e = l.e;
    s.keys = l.keys;
    s.lower = l.lower;
    s.ordered = ordered;
    if (ordered) s.order = l.order;
    return s;
}

// Lo stato della voce di nome n (come è scritto) nella lista l, 0 se non c'è
static uint8_t stOf(const Listing& l, const std::vector<uint8_t>& st, const wchar_t* n) {
    for (uint32_t i = 0; i < l.e.size(); i++) if (wcscmp(l.name(l.e[i]), n) == 0) return st[i];
    return 0;
}

static void run(const std::vector<Fi>& va, const std::vector<Fi>& vb, bool ordered, Listing*& a, Listing*& b,
                std::vector<uint8_t>& sa, std::vector<uint8_t>& sb) {
    a = new Listing(); // mai distrutte apposta: l'uscita è ExitProcess, senza distruttori
    b = new Listing();
    fill(*a, va);
    fill(*b, vb);
    CmpSide x = side(*a, ordered), y = side(*b, ordered);
    if (!ordered) { cmpOrder(x); cmpOrder(y); }
    cmpMerge(x, y, sa, sb);
}

static void cases(bool ordered) {
    printf("\n== casi a mano, ordine %s ==\n", ordered ? "del riquadro" : "rifatto dal thread");
    std::vector<Fi> va = {
        { L"uguale.txt", false, 10, kT0 },
        { L"dimensione.txt", false, 10, kT0 },
        { L"data-1s.txt", false, 10, kT0 },
        { L"data-3s.txt", false, 10, kT0 },
        { L"solo-a.txt", false, 5, kT0 },
        { L"cartella", true, 0, kT0 },
        { L"solo-a-cartella", true, 0, kT0 },
        { L"nome", true, 0, kT0 },                   // cartella qui, file là
        { L"Report.TXT", false, 7, kT0 },            // maiuscole diverse
        { L"\x00ca", false, 1, kT0 },                // "Ê": stessa chiave di "é", ordine dei nomi diverso da quello dei minuscoli
        { L"\x00e9", false, 1, kT0 },                // "é"
        { L"file2.txt", false, 1, kT0 },
        { L"file10.txt", false, 1, kT0 },
    };
    std::vector<Fi> vb = {
        { L"uguale.txt", false, 10, kT0 },
        { L"dimensione.txt", false, 11, kT0 },
        { L"data-1s.txt", false, 10, kT0 + 1 * kSec },
        { L"data-3s.txt", false, 10, kT0 + 3 * kSec },
        { L"solo-b.txt", false, 5, kT0 },
        { L"cartella", true, 0, kT0 + 99 * kSec },   // la data di una cartella non conta
        { L"nome", false, 3, kT0 },
        { L"report.txt", false, 7, kT0 },
        { L"\x00e9", false, 1, kT0 },
        { L"file2.txt", false, 1, kT0 },
        { L"file10.txt", false, 1, kT0 },
    };
    Listing *a, *b;
    std::vector<uint8_t> sa, sb;
    run(va, vb, ordered, a, b, sa, sb);
    check(stOf(*a, sa, L"uguale.txt") == CMP_SAME && stOf(*b, sb, L"uguale.txt") == CMP_SAME, "uguale: uguale da tutte e due le parti");
    check(stOf(*a, sa, L"dimensione.txt") == CMP_DIFF && stOf(*b, sb, L"dimensione.txt") == CMP_DIFF, "dimensione diversa: diverso da tutte e due");
    check(stOf(*a, sa, L"data-1s.txt") == CMP_SAME, "data a 1 s: uguale (FAT)");
    check(stOf(*a, sa, L"data-3s.txt") == CMP_DIFF, "data a 3 s: diverso");
    check(stOf(*a, sa, L"solo-a.txt") == CMP_ONLY && stOf(*b, sb, L"solo-b.txt") == CMP_ONLY, "solo da una parte: solo qui, da ognuna");
    check(stOf(*a, sa, L"cartella") == CMP_SAME && stOf(*b, sb, L"cartella") == CMP_SAME, "cartella in tutte e due: uguale per nome");
    check(stOf(*a, sa, L"solo-a-cartella") == CMP_ONLY, "cartella solo da una parte: solo qui");
    check(stOf(*a, sa, L"nome") == CMP_ONLY && stOf(*b, sb, L"nome") == CMP_ONLY, "cartella da una parte e file dall'altra: due righe solo qui");
    check(stOf(*a, sa, L"Report.TXT") == CMP_SAME && stOf(*b, sb, L"report.txt") == CMP_SAME, "maiuscole diverse: lo stesso nome");
    check(stOf(*a, sa, L"\x00e9") == CMP_SAME && stOf(*b, sb, L"\x00e9") == CMP_SAME, "\"é\" abbinata anche con \"Ê\" prima nell'ordine");
    check(stOf(*a, sa, L"\x00ca") == CMP_ONLY, "\"Ê\" senza corrispondente: solo qui");
    check(stOf(*a, sa, L"file2.txt") == CMP_SAME && stOf(*a, sa, L"file10.txt") == CMP_SAME, "file2 e file10 abbinati (ordine naturale)");
    bool none = false;
    for (uint8_t s : sa) if (s == CMP_NONE) none = true;
    for (uint8_t s : sb) if (s == CMP_NONE) none = true;
    check(!none, "nessuna voce senza stato");
}

// Il confronto per tabella hash dei nomi minuscoli: la strada più semplice, per le 20.000 voci a caso
static void hashStates(const Listing& a, const Listing& b, std::vector<uint8_t>& sa, std::vector<uint8_t>& sb) {
    std::unordered_map<std::wstring_view, uint32_t> mb;
    for (uint32_t k = 0; k < b.e.size(); k++) mb.emplace(std::wstring_view(b.lowerName(b.e[k]), b.e[k].nameLen), k);
    sa.assign(a.e.size(), CMP_ONLY);
    sb.assign(b.e.size(), CMP_ONLY);
    for (uint32_t k = 0; k < a.e.size(); k++) {
        auto it = mb.find(std::wstring_view(a.lowerName(a.e[k]), a.e[k].nameLen));
        if (it == mb.end()) continue;
        const Entry &x = a.e[k], &y = b.e[it->second];
        if (cmpIsDir(x) != cmpIsDir(y)) continue; // cartella e file con lo stesso nome: due righe, solo qui
        sa[k] = sb[it->second] = cmpStateOf(x, y);
    }
}

static uint64_t mix(uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

// Un nome da pochi pezzi, con maiuscole, accenti e numeri: tanti nomi con la stessa chiave o quasi
static std::wstring randName(uint64_t h) {
    static const wchar_t* const parts[] = { L"e", L"E", L"\x00e8", L"\x00c8", L"\x00e9", L"\x00ca", L"a", L"A", L"1", L"01", L"10", L"2", L"-", L"_" };
    std::wstring n;
    int len = 1 + (int)(h % 5);
    for (int i = 0; i < len; i++) n += parts[mix(h + 1 + (uint64_t)i) % 14];
    return n;
}

static void casuali(bool ordered) {
    printf("\n== voci a caso contro la tabella hash, ordine %s ==\n", ordered ? "del riquadro" : "rifatto dal thread");
    std::vector<Fi> va, vb;
    std::unordered_map<std::wstring, bool> seenA, seenB; // un nome una sola volta per lista, senza badare alle maiuscole
    auto lowerOf = [](std::wstring s) { CharLowerBuffW(&s[0], (DWORD)s.size()); return s; };
    for (int i = 0; i < 20000; i++) {
        uint64_t h = mix((uint64_t)i * 7919 + 13);
        Fi f{ randName(h % 4000), (h >> 20) % 8 == 0, (h >> 24) % 3, kT0 + ((h >> 30) % 6) * kSec };
        std::wstring k = lowerOf(f.name);
        if ((h >> 40) % 4 != 0 && !seenA.count(k)) { seenA[k] = true; va.push_back(f); }
        Fi g = f;
        g.name = ((h >> 44) & 1) ? lowerOf(f.name) : f.name;
        if ((h >> 46) % 5 == 0) g.dir = !g.dir;
        if ((h >> 50) % 4 == 0) g.size++;
        k = lowerOf(g.name);
        if ((h >> 52) % 4 != 0 && !seenB.count(k)) { seenB[k] = true; vb.push_back(g); }
    }
    Listing *a, *b;
    std::vector<uint8_t> sa, sb, ha, hb;
    run(va, vb, ordered, a, b, sa, sb);
    hashStates(*a, *b, ha, hb);
    size_t bad = 0, ns[4] = {};
    for (size_t k = 0; k < sa.size(); k++) { if (sa[k] != ha[k]) bad++; ns[sa[k]]++; }
    for (size_t k = 0; k < sb.size(); k++) if (sb[k] != hb[k]) bad++;
    printf("   %zu voci in A, %zu in B: diverse %zu, solo qui %zu, uguali %zu (lato A), %zu stati diversi dalla tabella hash\n",
           sa.size(), sb.size(), ns[CMP_DIFF], ns[CMP_ONLY], ns[CMP_SAME], bad);
    check(bad == 0, "gli stessi stati della tabella hash");
    check(ns[CMP_DIFF] > 100 && ns[CMP_ONLY] > 100 && ns[CMP_SAME] > 100, "i dati hanno un po' di tutto (altrimenti la prova non prova)");
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    initPunctRank();
    for (bool ordered : { true, false }) { cases(ordered); casuali(ordered); }
    printf("\n%s\n", g_fail ? "ESITO: FALLITA" : "ESITO: tutto torna");
    ExitProcess(g_fail ? 1 : 0); // senza distruttori: i Listing e lo stato statico di [z]f non si distruggono in ordine
}
