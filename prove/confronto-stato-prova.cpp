// Prova (prompt 145): lo stato di ogni voce del confronto tra due cartelle (compare.cpp, cmpMerge), con
// il codice vero di [z]f (addEntry, buildKeys, buildLower, sortListing, CmpSide). Verifica:
//   - i casi a mano: uguale, dimensione diversa, data entro e oltre 2 s, solo da una parte, cartella in
//     tutte e due, cartella e file con lo stesso nome, maiuscole diverse, accenti con la stessa chiave
//     ("Ê" e "é": il caso in cui lo spareggio di Listing::order e quello dei nomi minuscoli vanno in un
//     altro ordine), numeri (file2 prima di file10);
//   - che l'ordine per nome rifatto dal thread (cmpOrder) dia gli stessi stati di quello del riquadro;
//   - voci a caso (20.000 tentativi, circa 2.200 per lato: i nomi si ripetono) con maiuscole, accenti e numeri mescolati, contro un confronto per
//     tabella hash dei nomi minuscoli (la strada più semplice, senza l'ordine).
//   - (prompt 155) un gruppo di decine di migliaia di nomi con la stessa chiave (tempo di cmpMerge e stati contro
//     la tabella hash), gli esiti ricordati che si svuotano (cmpVerdictsClear) e, con /DZF_DEV, la verifica
//     dell'ordine copiato dal riquadro (cmpOrderOk).
// Esce con 0 se tutto torna.
//
// Compilare e eseguire (da Bash, nella cartella del progetto; da una cartella sua, perché il registro
// dei rallentamenti va accanto all'exe; /DZF_DEV in più per la prova di cmpOrderOk):
//   cmd //c '.\build.bat prova prove\confronto-stato-prova.cpp'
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

struct Fi { std::wstring name; bool dir; uint64_t size, mtime; uint32_t attr = 0; }; // attr: attributi in più (nascosto, di sola lettura…)

static void fill(Listing& l, const std::vector<Fi>& v) {
    for (const Fi& f : v)
        addEntry(&l, f.name.c_str(), (uint32_t)f.name.size(), (f.dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE) | f.attr, f.size, f.mtime, f.mtime);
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

// Le righe unite di un confronto, come le consegna il thread (cmpRun)
struct RowsOut {
    std::vector<CmpRow> rows;
    uint32_t dirs = 0;
    CmpSide side[2];
};

static void rowsCheck(const Listing& a, const Listing& b, const std::vector<uint8_t>& sa, const std::vector<uint8_t>& sb,
                      const RowsOut& o, const char* what); // più sotto

static void run(const std::vector<Fi>& va, const std::vector<Fi>& vb, bool ordered, Listing*& a, Listing*& b,
                std::vector<uint8_t>& sa, std::vector<uint8_t>& sb, RowsOut* ro = nullptr) {
    a = new Listing(); // mai distrutte apposta: l'uscita è ExitProcess, senza distruttori
    b = new Listing();
    fill(*a, va);
    fill(*b, vb);
    CmpSide x = side(*a, ordered), y = side(*b, ordered);
    if (!ordered) { cmpOrder(x); cmpOrder(y); }
    RowsOut local;
    RowsOut& o = ro ? *ro : local;
    cmpMerge(x, y, sa, sb, o.rows, false);
    o.dirs = cmpRowDirs(x.e, y.e, o.rows);
    o.side[0] = std::move(x);
    o.side[1] = std::move(y);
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
    RowsOut ro;
    run(va, vb, ordered, a, b, sa, sb, &ro);
    check(stOf(*a, sa, L"uguale.txt") == CMP_SAME && stOf(*b, sb, L"uguale.txt") == CMP_SAME, "uguale: uguale da tutte e due le parti");
    check(stOf(*a, sa, L"dimensione.txt") == CMP_DIFF && stOf(*b, sb, L"dimensione.txt") == CMP_DIFF, "dimensione diversa: diverso da tutte e due");
    check(stOf(*a, sa, L"data-1s.txt") == CMP_SAME, "data a 1 s: uguale (FAT)");
    check(stOf(*a, sa, L"data-3s.txt") == CMP_DIFF, "data a 3 s: diverso");
    check(stOf(*a, sa, L"solo-a.txt") == CMP_ONLY && stOf(*b, sb, L"solo-b.txt") == CMP_ONLY, "solo da una parte: solo qui, da ognuna");
    check(stOf(*a, sa, L"cartella") == CMP_BUSY && stOf(*b, sb, L"cartella") == CMP_BUSY, "cartella in tutte e due: in calcolo (la visita dice se ha differenze)");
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
    rowsCheck(*a, *b, sa, sb, ro, "casi a mano");
    // Le righe dei casi a mano: i nomi di due voci abbinate sono una riga, le altre una riga con un lato solo
    auto rowOfName = [&](const Listing& l, int s, const wchar_t* n) -> const CmpRow* {
        for (uint32_t k = 0; k < l.e.size(); k++)
            if (wcscmp(l.name(l.e[k]), n) == 0)
                for (const CmpRow& r : ro.rows) if ((s ? r.b : r.a) == k) return &r;
        return nullptr;
    };
    const CmpRow* w = rowOfName(*a, 0, L"uguale.txt");
    check(w && w->a != CMP_NOENT && w->b != CMP_NOENT && w->stato == CMP_SAME, "riga di uguale.txt: le due voci");
    w = rowOfName(*a, 0, L"solo-a.txt");
    check(w && w->a != CMP_NOENT && w->b == CMP_NOENT && w->stato == CMP_ONLY, "riga di solo-a.txt: manca nel secondo");
    w = rowOfName(*b, 1, L"solo-b.txt");
    check(w && w->a == CMP_NOENT && w->b != CMP_NOENT && w->stato == CMP_ONLY, "riga di solo-b.txt: manca nel primo");
    const CmpRow* wa = rowOfName(*a, 0, L"nome");
    const CmpRow* wb = rowOfName(*b, 1, L"nome");
    check(wa && wb && wa != wb && wa->b == CMP_NOENT && wb->a == CMP_NOENT, "cartella e file con lo stesso nome: due righe, ognuna con la sua riga vuota di fronte");
    wa = rowOfName(*a, 0, L"Report.TXT");
    wb = rowOfName(*b, 1, L"report.txt");
    check(wa && wa == wb, "maiuscole diverse: la stessa riga");
    wa = rowOfName(*a, 0, L"\x00e9");
    wb = rowOfName(*a, 0, L"\x00ca");
    check(wa && wb && wa != wb && wa->b != CMP_NOENT && wb->b == CMP_NOENT, "\"é\" e \"Ê\" (stessa chiave): due righe, solo la prima abbinata");
    size_t dirsN = 0;
    for (const Fi& f : va) if (f.dir) dirsN++;
    for (const Fi& f : vb) if (f.dir && f.name != L"cartella") dirsN++; // "cartella" è in tutte e due; "nome" è una cartella solo in A
    check(ro.dirs == dirsN, "le prime righe sono le cartelle");
}

// Le righe unite (prompt 146b): ogni voce di ogni lato in una riga sola, con il suo stato; le righe in ordine di
// chiave (cartelle prima); i due lati di una riga con lo stesso nome e la stessa natura
static void rowsCheck(const Listing& a, const Listing& b, const std::vector<uint8_t>& sa, const std::vector<uint8_t>& sb,
                      const RowsOut& o, const char* what) {
    size_t bad = 0, pairs = 0;
    const Listing* L[2] = { &a, &b };
    const std::vector<uint8_t>* S[2] = { &sa, &sb };
    std::vector<int> seen[2] = { std::vector<int>(a.e.size()), std::vector<int>(b.e.size()) };
    for (uint32_t i = 0; i < (uint32_t)o.rows.size(); i++) {
        const CmpRow& w = o.rows[i];
        const uint32_t e[2] = { w.a, w.b };
        if (e[0] == CMP_NOENT && e[1] == CMP_NOENT) { bad++; continue; }
        int rep = e[0] != CMP_NOENT ? 0 : 1;
        for (int s = 0; s < 2; s++) {
            if (e[s] == CMP_NOENT) continue;
            if (e[s] >= L[s]->e.size()) { bad++; continue; }
            seen[s][e[s]]++;
            if ((*S[s])[e[s]] != w.stato) bad++;
        }
        if (e[0] != CMP_NOENT && e[1] != CMP_NOENT) {
            pairs++;
            if (wcscmp(a.lowerName(a.e[e[0]]), b.lowerName(b.e[e[1]])) != 0) bad++;
            if (cmpIsDir(a.e[e[0]]) != cmpIsDir(b.e[e[1]])) bad++;
            if (w.stato == CMP_ONLY || w.stato == CMP_NONE) bad++;
        } else if (w.stato != CMP_ONLY) bad++;
        const Entry& re = L[rep]->e[e[rep]];
        if (cmpIsDir(re) != (i < o.dirs)) bad++; // le prime dirs righe sono cartelle, le altre no
        if (i > 0) {
            const CmpRow& p = o.rows[i - 1];
            int ps = p.a != CMP_NOENT ? 0 : 1;
            if (cmpKeyCmp(o.side[ps], o.side[ps].e[ps ? p.b : p.a], o.side[rep], o.side[rep].e[e[rep]]) > 0) bad++; // ordine di chiave
        }
    }
    for (int s = 0; s < 2; s++) for (int n : seen[s]) if (n != 1) bad++;
    if (o.rows.size() != a.e.size() + b.e.size() - pairs) bad++;
    char t[200];
    snprintf(t, sizeof t, "righe unite: %s (%zu righe, %zu coppie, %zu difetti)", what, o.rows.size(), pairs, bad);
    check(bad == 0, t);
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
        sa[k] = sb[it->second] = cmpStateOf(x, y, false);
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
    RowsOut ro;
    run(va, vb, ordered, a, b, sa, sb, &ro);
    hashStates(*a, *b, ha, hb);
    rowsCheck(*a, *b, sa, sb, ro, "voci a caso");
    size_t bad = 0, ns[8] = {};
    for (size_t k = 0; k < sa.size(); k++) { if (sa[k] != ha[k]) bad++; ns[sa[k]]++; }
    for (size_t k = 0; k < sb.size(); k++) if (sb[k] != hb[k]) bad++;
    printf("   %zu voci in A, %zu in B: diverse %zu, solo qui %zu, uguali %zu (lato A), %zu stati diversi dalla tabella hash\n",
           sa.size(), sb.size(), ns[CMP_DIFF], ns[CMP_ONLY], ns[CMP_SAME], bad);
    check(bad == 0, "gli stessi stati della tabella hash");
    check(ns[CMP_DIFF] > 100 && ns[CMP_ONLY] > 100 && ns[CMP_SAME] > 100, "i dati hanno un po' di tutto (altrimenti la prova non prova)");
}

// Un gruppo enorme (prompt 155): migliaia di nomi che differiscono solo per accenti e maiuscole hanno la stessa
// chiave, e cmpMerge li abbina dentro il gruppo. Ogni lato ha n nomi di sette lettere "e" con accenti diversi
// (minuscoli in A, maiuscoli in B, in un altro ordine), e metà dei nomi di A manca in B. Il tempo di cmpMerge
// (sul thread, ma allunga il confronto) e gli stati contro la tabella hash.
static void gruppoGrande() {
    printf("\n== un gruppo enorme: nomi che differiscono solo per accenti e maiuscole ==\n");
    static const wchar_t* const low[] = { L"e", L"\x00e8", L"\x00e9", L"\x00ea", L"\x00eb" };
    static const wchar_t* const up[] = { L"E", L"\x00c8", L"\x00c9", L"\x00ca", L"\x00cb" };
    const int N = 5, LEN = 7;
    auto lowerOf = [](std::wstring s) { CharLowerBuffW(&s[0], (DWORD)s.size()); return s; };
    for (int n : { 1000, 8000, 30000 }) {
        std::vector<Fi> va, vb;
        std::unordered_map<std::wstring, bool> seen;
        for (int i = 0; i < n * 3 && (int)va.size() < n; i++) {
            uint64_t h = mix((uint64_t)i * 31 + 5) % 78125; // 5^7
            std::wstring lo, hi;
            // Le maiuscole di A e di B sono scelte a caso e opposte: l'ordine per nome com'è scritto (lo spareggio
            // a parità di chiave) di una lista non somiglia a quello dell'altra, il caso peggiore per un abbinamento a scansione
            uint64_t m = mix(h + 99);
            for (int k = 0, v = (int)h; k < LEN; k++, v /= N) {
                bool upA = (m >> k) & 1;
                lo += (upA ? up : low)[v % N];
                hi += (upA ? low : up)[v % N];
            }
            std::wstring key = lowerOf(lo);
            if (seen.count(key)) continue;
            seen[key] = true;
            va.push_back({ lo, false, 1, kT0 });
            if ((h & 1) == 0) vb.push_back({ hi, false, (h & 2) ? 1u : 2u, kT0 }); // la metà di A manca in B; di quelle che ci sono, metà ha un'altra dimensione
        }
        std::reverse(vb.begin(), vb.end());
        Listing *a, *b;
        std::vector<uint8_t> sa, sb, ha, hb;
        RowsOut ro;
        a = new Listing();
        b = new Listing();
        fill(*a, va);
        fill(*b, vb);
        CmpSide x = side(*a, true), y = side(*b, true);
        double t0 = nowMs();
        cmpMerge(x, y, sa, sb, ro.rows, false);
        double ms = nowMs() - t0;
        ro.dirs = cmpRowDirs(x.e, y.e, ro.rows);
        ro.side[0] = std::move(x);
        ro.side[1] = std::move(y);
        hashStates(*a, *b, ha, hb);
        printf("   %zu nomi in A, %zu in B: cmpMerge %.2f ms\n", va.size(), vb.size(), ms);
        check(sa == ha && sb == hb, "gli stessi stati della tabella hash");
        rowsCheck(*a, *b, sa, sb, ro, "gruppo enorme");
    }
}

// Il caso di tutti i giorni (prompt 155, revisione): 200.000 nomi per lato, ognuno con la sua chiave, cioè gruppi
// di una voce per lato (il percorso senza vettori di cmpMerge). Il tempo, perché la correzione dei gruppi grandi non
// lo allunghi (ARCHITETTURA, «L'abbinamento dentro un gruppo»)
static void gruppiDiUna() {
    printf("\n== 200.000 nomi per lato, gruppi di una voce ==\n");
    std::vector<Fi> va, vb;
    for (int i = 0; i < 200000; i++) {
        wchar_t nm[32];
        swprintf(nm, 32, L"f%06d.txt", i);
        va.push_back({ nm, false, 1, kT0 });
        if (i % 3 != 0) vb.push_back({ nm, false, (i % 5) ? 1u : 2u, kT0 }); // un terzo manca in B, un quinto ha un'altra dimensione
    }
    Listing *a = new Listing(), *b = new Listing();
    fill(*a, va);
    fill(*b, vb);
    CmpSide x = side(*a, true), y = side(*b, true);
    std::vector<uint8_t> sa, sb, ha, hb;
    RowsOut ro;
    double best = 1e9;
    for (int r = 0; r < 5; r++) {
        sa.clear();
        sb.clear();
        double t0 = nowMs();
        cmpMerge(x, y, sa, sb, ro.rows, false);
        best = std::min(best, nowMs() - t0);
    }
    hashStates(*a, *b, ha, hb);
    printf("   %zu nomi in A, %zu in B: cmpMerge %.2f ms (il migliore di 5)\n", va.size(), vb.size(), best);
    check(sa == ha && sb == hb, "gli stessi stati della tabella hash");
}

// --- la vista allineata (prompt 146b): righe unite → viste dei due riquadri e mappa dei posti -------------------
// cmpSidesBuild (il codice vero) contro una forza bruta scritta in un altro modo: ordine per confronto diretto
// (non dall'ordine delle voci), filtro riga per riga, gruppi per valore, posti contati voce per voce. E la
// mappa vista dal motore: tableSlotted vero e tableSlotItem che rende, per ogni posto, la voce della riga

struct ViewCfg {
    const char* name;
    int sortCol;
    bool desc;
    int groupCol;           // -1 nessuno
    const wchar_t* text;    // filtro per testo (nome di uno dei due lati), o nullptr
    bool fltType;           // filtro per Tipo: solo cartelle
    bool fltState;          // filtro per Stato: diverse e solo qui
    bool closeFirst;        // chiude il gruppo "solo qui" (per Stato) o "Cartelle" (per Tipo)
};

struct Expect {
    std::vector<uint32_t> view[2], slot[2];
    std::vector<Group> groups[2];
    uint32_t slots[2] = {};
    std::vector<uint32_t> seq;   // la riga di ogni posto, in ordine
};

static bool groupSame(const Group& x, const Group& y) {
    return tableValueSame(x.v, y.v) && x.first == y.first && x.n == y.n && x.total == y.total && x.closed == y.closed &&
           x.slot0 == y.slot0 && x.slots == y.slots;
}

static bool viewCase(Listing* L[2], const std::vector<CmpRow>& rows, uint32_t dirs, const ViewCfg& c, const char* tag) {
    const uint32_t R = (uint32_t)rows.size();
    auto ent = [&](uint32_t r, int s) { return s ? rows[r].b : rows[r].a; };
    // lo stato della coppia, come lo farebbero ordinamento e filtri dell'utente (l'ordine delle righe lo fa cmpSidesBuild)
    TableState st;
    st.sortCol = c.sortCol;
    st.sortDesc = c.desc;
    st.groupCol = c.groupCol;
    if (c.text) st.filter = c.text;
    if (c.fltType) st.colFilter.keys[COL_TYPE].push_back(TK_DIR);
    if (c.fltState) { // «Diversi», «Solo a sinistra» e «Solo a destra»
        st.colFilter.keys[COL_STATE].push_back(CMP_DIFF);
        st.colFilter.keys[COL_STATE].push_back(CMP_ONLY);
        st.colFilter.keys[COL_STATE].push_back(CMP_GROUP_ONLY_2);
    }
    TableValue closedV;
    if (c.closeFirst) {
        closedV = c.groupCol == COL_STATE ? TableValue{ CMP_ONLY, L"" } : TableValue{ TK_DIR, L"" };
        st.groupClosed.push_back(closedV);
    }
    // il codice vero
    const uint32_t cols = 1u << COL_TYPE | 1u << COL_DATE | 1u << COL_CTIME | 1u << COL_SIZE;
    CmpRows src(rows, L[0], L[1], cols);
    CmpSideView sv[2];
    uint32_t slots[2];
    bool ok = cmpSidesBuild(src, st, dirs, sv, slots, nullptr);
    // la forza bruta: il valore di una riga preso a mano dalle voci dei due lati (la sinistra se c'è; il più recente o
    // il più grande per le date e la dimensione), l'ordine per confronto diretto, il filtro riga per riga, i gruppi per
    // valore, i posti contati voce per voce
    FileRows fr[2] = { FileRows(L[0], cols), FileRows(L[1], cols) };
    auto left = [&](uint32_t r) { return ent(r, 0) != CMP_NOENT ? 0 : 1; };
    auto isDirRow = [&](uint32_t r) { int s = left(r); return cmpIsDir(L[s]->e[ent(r, s)]); };
    auto numOf = [&](int col, uint32_t r) {
        uint64_t v = 0;
        for (int s = 0; s < 2; s++) {
            uint32_t e = ent(r, s);
            if (e == CMP_NOENT) continue;
            const Entry& x = L[s]->e[e];
            v = std::max(v, col == COL_DATE ? x.mtime : col == COL_CTIME ? x.ctime : x.size);
        }
        return v;
    };
    auto extOf = [&](uint32_t r) -> const wchar_t* {
        int s = left(r);
        const Entry& x = L[s]->e[ent(r, s)];
        return !cmpIsDir(x) && x.extOff ? L[s]->lowerName(x) + x.extOff : L"";
    };
    auto attrOf = [&](uint32_t r) { // l'unione degli attributi dei due lati, come la legge la colonna
        uint32_t a = 0;
        for (int s = 0; s < 2; s++) if (ent(r, s) != CMP_NOENT) a |= L[s]->e[ent(r, s)].attr & ~(uint32_t)FILE_ATTRIBUTE_DIRECTORY;
        wchar_t b[8];
        attrText(a, b);
        return std::wstring(b);
    };
    auto linkOf = [&](uint32_t r) -> const wchar_t* { // la destinazione della voce di sinistra (di destra se manca)
        int s = left(r);
        const Listing* l = L[s];
        for (size_t k = 0; k < l->lnk.size(); k++) if (l->lnk[k] == ent(r, s)) return l->lnkTo[k].path.empty() ? nullptr : l->lnkTo[k].path.c_str();
        return nullptr;
    };
    auto stRank = [](uint8_t s) { return s == CMP_DIFF || s == CMP_DIRDIFF ? 0 : s == CMP_ONLY ? 1 : s == CMP_OVER ? 2 : s == CMP_SAME ? 3 : 4; };
    std::vector<uint32_t> ord(R);
    for (uint32_t r = 0; r < R; r++) ord[r] = r;
    std::sort(ord.begin(), ord.end(), [&](uint32_t x, uint32_t y) {
        bool dx = isDirRow(x), dy = isDirRow(y);
        if (dx != dy) return dx;
        int cc = 0;
        if (c.sortCol == COL_STATE) { int rx = stRank(rows[x].stato), ry = stRank(rows[y].stato); cc = rx < ry ? -1 : rx > ry ? 1 : 0; }
        else if (c.sortCol == COL_TYPE) cc = wcscmp(extOf(x), extOf(y));
        else if (c.sortCol == COL_ATTR) { std::wstring p = attrOf(x), q = attrOf(y); cc = p < q ? -1 : p > q ? 1 : 0; }
        else if (c.sortCol == COL_LINK) { // le righe senza destinazione in fondo, in tutti e due i versi
            const wchar_t *p = linkOf(x), *q = linkOf(y);
            if (!p != !q) return p != nullptr;
            cc = p && q ? _wcsicmp(p, q) : 0;
        }
        else if (c.sortCol != COL_NAME) { uint64_t p = numOf(c.sortCol, x), q = numOf(c.sortCol, y); cc = p < q ? -1 : p > q ? 1 : 0; }
        if (!cc) cc = x < y ? -1 : (x > y ? 1 : 0);
        return c.desc ? cc > 0 : cc < 0;
    });
    std::wstring needle;
    if (c.text) { needle = c.text; CharLowerBuffW(&needle[0], (DWORD)needle.size()); }
    std::vector<uint32_t> pass;
    for (uint32_t r : ord) {
        if (c.text) {
            bool in = false;
            for (int s = 0; s < 2; s++) if (ent(r, s) != CMP_NOENT && wcsstr(L[s]->lowerName(L[s]->e[ent(r, s)]), needle.c_str())) in = true;
            if (!in) continue;
        }
        if (c.fltType && !isDirRow(r)) continue;
        if (c.fltState && rows[r].stato != CMP_DIFF && rows[r].stato != CMP_ONLY) continue;
        pass.push_back(r);
    }
    // gruppi: valore di ogni riga passata, in ordine di valore (rovesciato come tableGroupsBuild)
    Expect x;
    std::vector<TableValue> vals;
    std::vector<int> rowGroup(pass.size(), -1);
    if (c.groupCol >= 0) {
        for (size_t i = 0; i < pass.size(); i++) {
            uint32_t r = pass[i];
            TableValue v;
            if (c.groupCol == COL_STATE) { // «solo qui» si divide per il lato: il primo lato (a) è quello di sinistra
                uint32_t k = rows[r].stato == CMP_BUSY ? (uint32_t)CMP_NONE : rows[r].stato;
                if (rows[r].stato == CMP_ONLY && rows[r].a == CMP_NOENT) k = CMP_GROUP_ONLY_2;
                v = TableValue{ k, L"" };
            }
            else {
                int s = left(r);
                if (ent(r, 0) != CMP_NOENT && ent(r, 1) != CMP_NOENT) {
                    if (c.groupCol == COL_DATE || c.groupCol == COL_CTIME) s = numOf(c.groupCol, r) > (c.groupCol == COL_DATE ? L[0]->e[ent(r, 0)].mtime : L[0]->e[ent(r, 0)].ctime) ? 1 : 0;
                    else if (c.groupCol == COL_SIZE) s = fr[1].bucket(c.groupCol, ent(r, 1)).key > fr[0].bucket(c.groupCol, ent(r, 0)).key ? 1 : 0;
                }
                TableBucket b = fr[s].bucket(c.groupCol, ent(r, s));
                v = TableValue{ b.key, b.text ? b.text : L"" };
            }
            size_t g = 0;
            while (g < vals.size() && !tableValueSame(vals[g], v)) g++;
            if (g == vals.size()) vals.push_back(v);
            rowGroup[i] = (int)g;
        }
    }
    std::vector<int> gorder;
    if (c.groupCol >= 0) {
        for (int g = 0; g < (int)vals.size(); g++) gorder.push_back(g);
        bool rev = c.sortCol == c.groupCol && c.desc != fr[0].valueDesc(c.groupCol);
        std::stable_sort(gorder.begin(), gorder.end(), [&](int p, int q) {
            return rev ? fr[0].valueBefore(c.groupCol, vals[(size_t)q], vals[(size_t)p]) : fr[0].valueBefore(c.groupCol, vals[(size_t)p], vals[(size_t)q]);
        });
    } else {
        gorder.push_back(-1);
    }
    uint32_t pos = 0;
    for (int g : gorder) {
        Group gr[2];
        bool closed = false;
        if (g >= 0) {
            closed = c.closeFirst && tableValueSame(vals[(size_t)g], closedV);
            for (int s = 0; s < 2; s++) { gr[s].v = vals[(size_t)g]; gr[s].closed = closed; gr[s].first = (int)x.view[s].size(); gr[s].slot0 = pos; }
        }
        uint32_t nrows = 0;
        for (size_t i = 0; i < pass.size(); i++) {
            if (g >= 0 && rowGroup[i] != g) continue;
            nrows++;
            uint32_t r = pass[i];
            for (int s = 0; s < 2; s++) {
                uint32_t e = ent(r, s);
                if (e == CMP_NOENT) continue;
                gr[s].total++;
                if (!closed) { x.view[s].push_back(e); x.slot[s].push_back(pos); gr[s].n++; }
            }
            if (!closed) { x.seq.push_back(r); pos++; }
        }
        if (g >= 0) for (int s = 0; s < 2; s++) { gr[s].slots = closed ? 0 : nrows; x.groups[s].push_back(gr[s]); }
    }
    for (int s = 0; s < 2; s++) {
        if (x.view[s].size() == pos) { x.slot[s].clear(); for (Group& q : x.groups[s]) q.slot0 = q.slots = 0; }
        x.slots[s] = x.view[s].size() == pos ? 0 : pos;
    }
    // il confronto
    bool same = ok;
    for (int s = 0; s < 2 && same; s++) {
        same = sv[s].view == x.view[s] && sv[s].slot == x.slot[s] && slots[s] == x.slots[s] && sv[s].groups.size() == x.groups[s].size();
        for (size_t i = 0; same && i < x.groups[s].size(); i++) same = groupSame(sv[s].groups[i], x.groups[s][i]);
    }
    // la mappa vista dal motore: coerente, e ogni posto rende la voce della sua riga (o nessuna)
    bool engine = true;
    for (int s = 0; s < 2 && same; s++) {
        TableState es;
        es.view = sv[s].view;
        es.slot = sv[s].slot;
        es.slots = slots[s];
        es.groups = sv[s].groups;
        TableLines ln;
        if (slots[s] > 0) engine = engine && tableSlotted(es, ln);
        else engine = engine && !tableSlotted(es, ln);
        for (uint32_t p = 0; engine && p < pos; p++) {
            uint32_t e = ent(x.seq[p], s);
            int vi = tableSlotItem(es, ln, (int)p);
            if (slots[s] > 0) engine = e == CMP_NOENT ? vi == -1 : (vi >= 0 && es.view[(size_t)vi] == e);
            else engine = vi >= 0 && es.view[(size_t)vi] == e; // senza mappa il posto è l'indice, e nessuna riga è vuota
        }
    }
    char t[240];
    snprintf(t, sizeof t, "vista allineata %s: %zu voci / %zu voci, %u posti, %zu e %zu gruppi", tag,
             sv[0].view.size(), sv[1].view.size(), pos, sv[0].groups.size(), sv[1].groups.size());
    check(same && engine, t);
    return same && engine;
}

static void viewCases() {
    printf("\n== vista allineata contro la forza bruta ==\n");
    std::vector<Fi> va, vb;
    std::unordered_map<std::wstring, bool> seenA, seenB;
    auto lowerOf = [](std::wstring s) { CharLowerBuffW(&s[0], (DWORD)s.size()); return s; };
    for (int i = 0; i < 6000; i++) {
        uint64_t h = mix((uint64_t)i * 104729 + 7);
        Fi f{ randName(h % 1500) + (((h >> 12) % 3) ? L"." + std::wstring(((h >> 14) & 1) ? L"txt" : L"cpp") : L""), (h >> 20) % 8 == 0, (h >> 24) % 5, kT0 + ((h >> 30) % 6) * kSec,((h >> 3) & 1 ? (uint32_t)FILE_ATTRIBUTE_HIDDEN : 0u) | ((h >> 5) & 1 ? (uint32_t)FILE_ATTRIBUTE_READONLY : 0u) };
        std::wstring k = lowerOf(f.name);
        if ((h >> 40) % 4 != 0 && !seenA.count(k)) { seenA[k] = true; va.push_back(f); }
        Fi g = f;
        g.name = ((h >> 44) & 1) ? lowerOf(f.name) : f.name;
        if ((h >> 46) % 7 == 0) g.dir = !g.dir;
        if ((h >> 50) % 4 == 0) g.size++;
        g.mtime = kT0 + ((h >> 56) % 6) * kSec; // una data per lato: il valore della riga è la più recente delle due
        g.attr = ((h >> 7) & 1 ? (uint32_t)FILE_ATTRIBUTE_SYSTEM : 0u) | ((h >> 9) & 1 ? (uint32_t)FILE_ATTRIBUTE_HIDDEN : 0u); // attributi diversi per lato: l'unione
        k = lowerOf(g.name);
        if ((h >> 52) % 3 != 0 && !seenB.count(k)) { seenB[k] = true; vb.push_back(g); }
    }
    Listing *a, *b;
    std::vector<uint8_t> sa, sb;
    RowsOut ro;
    run(va, vb, true, a, b, sa, sb, &ro);
    a->cmp = sa; // lo stato per voce: FileRows::less per Stato (l'ordine delle voci) lo legge da qui
    b->cmp = sb;
    Listing* L[2] = { a, b };
    // Destinazioni: un quarto delle voci di ogni lato è un collegamento, alcune con la stessa destinazione dell'altro lato
    for (int s = 0; s < 2; s++)
        for (uint32_t k = 0; k < L[s]->e.size(); k++) {
            uint64_t h = mix((uint64_t)k * 31 + (uint64_t)s * 7 + 11);
            if (h % 4) continue;
            wchar_t to[32];
            swprintf(to, 32, L"%c:\\d%02u", (h >> 8) & 1 ? L'C' : L'e', (unsigned)((h >> 12) % 12));
            L[s]->lnk.push_back(k);
            L[s]->lnkTo.push_back(LinkTarget{ to, true, true });
        }
    // le configurazioni: ordini (Nome, Dimensione, Tipo, Stato, in tutti e due i versi), filtri, gruppi
    const std::vector<ViewCfg> cfgs = {
        { "Nome crescente", COL_NAME, false, -1, nullptr, false, false, false },
        { "Nome decrescente", COL_NAME, true, -1, nullptr, false, false, false },
        { "Dimensione crescente", COL_SIZE, false, -1, nullptr, false, false, false },
        { "Dimensione decrescente", COL_SIZE, true, -1, nullptr, false, false, false },
        { "Data modifica crescente", COL_DATE, false, -1, nullptr, false, false, false },
        { "Data modifica decrescente", COL_DATE, true, -1, nullptr, false, false, false },
        { "Data creazione crescente", COL_CTIME, false, -1, nullptr, false, false, false },
        { "Data creazione decrescente", COL_CTIME, true, -1, nullptr, false, false, false },
        { "Attributi crescente", COL_ATTR, false, -1, nullptr, false, false, false },
        { "Attributi decrescente", COL_ATTR, true, -1, nullptr, false, false, false },
        { "Destinazione crescente", COL_LINK, false, -1, nullptr, false, false, false },
        { "Destinazione decrescente", COL_LINK, true, -1, nullptr, false, false, false },
        { "gruppi per Dimensione", COL_SIZE, false, COL_SIZE, nullptr, false, false, false },
        { "gruppi per Data modifica, ordine per Data decrescente", COL_DATE, true, COL_DATE, nullptr, false, false, false },
        { "gruppi per Data creazione con filtro per testo", COL_NAME, false, COL_CTIME, L"a", false, false, false },
        { "Stato crescente", COL_STATE, false, -1, nullptr, false, false, false },
        { "Stato decrescente", COL_STATE, true, -1, nullptr, false, false, false },
        { "filtro per testo \"a\"", COL_NAME, false, -1, L"a", false, false, false },
        { "filtro per testo \"10\", Dimensione", COL_SIZE, true, -1, L"10", false, false, false },
        { "filtro Tipo: cartelle", COL_NAME, false, -1, nullptr, true, false, false },
        { "filtro Stato: diverse e solo qui", COL_NAME, false, -1, nullptr, false, true, false },
        { "filtro Tipo e Stato e testo", COL_TYPE, false, -1, L"e", true, true, false },
        { "gruppi per Stato", COL_NAME, false, COL_STATE, nullptr, false, false, false },
        { "gruppi per Stato, ordine per Stato decrescente", COL_STATE, true, COL_STATE, nullptr, false, false, false },
        { "gruppi per Stato, chiuso \"solo qui\"", COL_NAME, false, COL_STATE, nullptr, false, false, true },
        { "gruppi per Tipo", COL_NAME, false, COL_TYPE, nullptr, false, false, false },
        { "gruppi per Tipo, ordine per Tipo decrescente", COL_TYPE, true, COL_TYPE, nullptr, false, false, false },
        { "gruppi per Tipo, chiuso \"Cartelle\"", COL_NAME, true, COL_TYPE, nullptr, false, false, true },
        { "gruppi per Tipo con filtro per testo", COL_TYPE, false, COL_TYPE, L"1", false, false, false },
    };
    int fails = 0;
    for (const ViewCfg& c : cfgs)
        if (!viewCase(L, ro.rows, ro.dirs, c, c.name)) fails++;
    // senza righe vuote da nessuna parte: la mappa non serve, la geometria è quella di sempre
    std::vector<Fi> same = { { L"a.txt", false, 1, kT0 }, { L"b.txt", false, 2, kT0 }, { L"c", true, 0, kT0 } };
    Listing *a2, *b2;
    std::vector<uint8_t> s2a, s2b;
    RowsOut r2;
    run(same, same, true, a2, b2, s2a, s2b, &r2);
    a2->cmp = s2a;
    b2->cmp = s2b;
    Listing* L2[2] = { a2, b2 };
    ViewCfg plain = { "nessuna riga vuota", COL_NAME, false, -1, nullptr, false, false, false };
    viewCase(L2, r2.rows, r2.dirs, plain, "senza righe vuote");
    TableState st2;
    CmpRows src2(r2.rows, a2, b2, 0);
    CmpSideView sv2[2];
    uint32_t sl2[2];
    cmpSidesBuild(src2, st2, r2.dirs, sv2, sl2, nullptr);
    check(sl2[0] == 0 && sl2[1] == 0 && sv2[0].slot.empty() && sv2[1].slot.empty() && sv2[0].view.size() == 3,
          "due cartelle uguali: nessuna mappa dei posti");
    // due cartelle vuote, e una vuota con una piena
    run({}, {}, true, a2, b2, s2a, s2b, &r2);
    Listing* L3[2] = { a2, b2 };
    check(viewCase(L3, r2.rows, r2.dirs, plain, "due liste vuote"), "due liste vuote: nessuna riga");
    run({}, same, true, a2, b2, s2a, s2b, &r2);
    a2->cmp = s2a;
    b2->cmp = s2b;
    Listing* L4[2] = { a2, b2 };
    check(viewCase(L4, r2.rows, r2.dirs, plain, "A vuota, B piena"),
          "una cartella vuota e una piena: tutte righe vuote da una parte");
    printf("   %d configurazioni fallite\n", fails);
}

// Il criterio per contenuto (prompt 148): cmpSameFile e cmpStateOf, senza disco
static void contenuto() {
    printf("\n== il criterio per contenuto, senza disco ==\n");
    auto file = [](uint64_t size, uint64_t mtime) { Entry e; e.attr = FILE_ATTRIBUTE_ARCHIVE; e.size = size; e.mtime = mtime; return e; };
    auto dir = []() { Entry e; e.attr = FILE_ATTRIBUTE_DIRECTORY; return e; };
    check(cmpSameFile(10, kT0, 10, kT0, false) == CMF_SAME, "dimensione o data: stessa dimensione e data: uguali");
    check(cmpSameFile(10, kT0, 10, kT0 + 3 * kSec, false) == CMF_DIFF, "dimensione o data: data a 3 s: diversi");
    check(cmpSameFile(10, kT0, 11, kT0, false) == CMF_DIFF, "dimensione o data: dimensione diversa: diversi");
    check(cmpSameFile(10, kT0, 10, kT0, true) == CMF_READ, "per contenuto: stessa dimensione: lo decide la lettura");
    check(cmpSameFile(10, kT0, 10, kT0 + 999 * kSec, true) == CMF_READ, "per contenuto: la data non conta");
    check(cmpSameFile(10, kT0, 11, kT0, true) == CMF_DIFF, "per contenuto: dimensione diversa: diversi, senza leggere");
    check(cmpStateOf(file(10, kT0), file(10, kT0 + 3 * kSec), true) == CMP_BUSY, "stato per contenuto: stessa dimensione: in calcolo");
    check(cmpStateOf(file(10, kT0), file(10, kT0 + 3 * kSec), false) == CMP_DIFF, "stato per data: data a 3 s: diverso");
    check(cmpStateOf(file(10, kT0), file(11, kT0), true) == CMP_DIFF, "stato per contenuto: dimensione diversa: diverso subito");
    check(cmpStateOf(dir(), dir(), false) == CMP_BUSY && cmpStateOf(dir(), dir(), true) == CMP_BUSY, "una cartella in tutte e due: in calcolo, in tutti e due i modi");
    check(cmpGroupOf(CMP_DIRDIFF) == CMP_DIFF && cmpGroupOf(CMP_BUSY) == CMP_NONE && cmpGroupOf(CMP_OVER) == 4, "i gruppi: con differenze tra i diversi, in calcolo tra i non calcolati");
    check(cmpRank(CMP_DIRDIFF) == cmpRank(CMP_DIFF) && cmpRank(CMP_DIFF) < cmpRank(CMP_ONLY) && cmpRank(CMP_ONLY) < cmpRank(CMP_OVER) &&
          cmpRank(CMP_OVER) < cmpRank(CMP_SAME) && cmpRank(CMP_SAME) < cmpRank(CMP_BUSY), "l'ordine per Stato: differenze, solo qui, non verificate, uguali, in calcolo");
}

// Gli esiti ricordati si svuotano a confronto spento (prompt 155): pochi qui, tanti su un thread
static void esitiSvuota() {
    printf("\n== gli esiti dei file ricordati si svuotano (cmpVerdictsClear) ==\n");
    g_cmpOnWins = 1; // una finestra col confronto acceso: senza, cmpVerdictPut non ricorda gli esiti (dal 162)
    for (uint64_t k = 1; k <= 10; k++) cmpVerdictPut(k, CMR_SAME);
    uint8_t v = 0;
    check(cmpVerdictGet(5, v) && v == CMR_SAME, "un esito ricordato si ritrova");
    cmpVerdictsClear();
    check(!cmpVerdictGet(5, v) && g_cmpV.m.empty(), "svuotata (pochi esiti)");
    for (uint64_t k = 1; k <= 50000; k++) cmpVerdictPut(k, CMR_DIFF);
    check(g_cmpV.m.size() == 50000, "50.000 esiti ricordati");
    double t0 = nowMs();
    cmpVerdictsClear();
    double ms = nowMs() - t0;
    printf("   svuotare 50.000 esiti: %.2f ms (chi chiama)\n", ms);
    check(g_cmpV.m.empty() && !cmpVerdictGet(100, v), "svuotata (tanti esiti, la liberazione su un thread)");
    Sleep(200); // il thread finisce prima dell'uscita
    cmpVerdictPut(7, CMR_SAME);
    check(cmpVerdictGet(7, v) && v == CMR_SAME, "dopo lo svuotamento si ricorda di nuovo");
}

// La verifica dell'ordine copiato dal riquadro (prompt 155, solo con /DZF_DEV: come la build di prova)
#ifdef ZF_DEV
static void ordineVerifica() {
    printf("\n== cmpOrderOk: l'ordine del riquadro, solo build di prova ==\n");
    std::vector<Fi> v = { { L"b", false, 1, kT0 }, { L"a", false, 1, kT0 }, { L"c", false, 1, kT0 }, { L"dir", true, 0, kT0 } };
    Listing* l = new Listing();
    fill(*l, v);
    CmpSide s = side(*l, true);
    check(cmpOrderOk(s), "l'ordine di Listing::order per nome: passa");
    CmpSide t = s;
    std::swap(t.order[1], t.order[2]);
    check(!cmpOrderOk(t), "due voci scambiate: non passa");
    t = s;
    t.order[1] = t.order[2];
    check(!cmpOrderOk(t), "una voce due volte: non passa");
    t = s;
    t.order.pop_back();
    check(!cmpOrderOk(t), "una voce di meno: non passa");
    t = s;
    t.order[0] = 99;
    check(!cmpOrderOk(t), "un indice fuori dalla lista: non passa");
}
#endif

// (prompt 157) I gruppi per Stato e il menu del filtro seguono l'ordinamento per Stato (cmpRank), non la chiave del
// gruppo: Diversi, Solo a sinistra, Solo a destra, Non verificate, Uguali, In calcolo (21/12/2026: «Solo qui» diviso per
// lato, chiavi CMP_ONLY e CMP_GROUP_ONLY_2). Prima per chiave: In calcolo, Diversi, Solo qui, Uguali, Non verificate
static void gruppiStato() {
    std::vector<TableValue> v;
    for (uint32_t k = 0; k <= CMP_GROUP_ONLY_2; k++) v.push_back(TableValue{ k, L"" });
    std::sort(v.begin(), v.end(), [](const TableValue& a, const TableValue& b) { return colValueBefore(COL_STATE, a, b); });
    std::wstring ordine;
    for (const TableValue& x : v) ordine += (ordine.empty() ? L"" : L", ") + std::wstring(kCmpLabels[x.key]); // le etichette di colValueLabel (che qui, senza finestra, non si può chiamare: cmpHere guarda App)
    check(ordine == L"Diversi, Solo a sinistra, Solo a destra, Non verificate, Uguali, In calcolo", "gruppi per Stato: l'ordine dei valori è quello di cmpRank, la sinistra prima della destra");
    // ogni stato, nel suo gruppo, sta dove lo mette cmpRank: due stati di gruppi diversi hanno lo stesso ordine nei due modi
    const uint8_t st[] = { CMP_NONE, CMP_DIFF, CMP_ONLY, CMP_SAME, CMP_BUSY, CMP_DIRDIFF, CMP_OVER };
    bool ok = true;
    for (uint8_t a : st)
        for (uint8_t b : st) {
            TableValue va{ cmpGroupOf(a), L"" }, vb{ cmpGroupOf(b), L"" };
            if (va.key == vb.key) { ok &= !colValueBefore(COL_STATE, va, vb); continue; } // lo stesso gruppo: nessuno viene prima
            ok &= colValueBefore(COL_STATE, va, vb) == (cmpRank(a) < cmpRank(b));
        }
    check(ok, "gruppi per Stato: il gruppo di ogni stato segue cmpRank (anche «con differenze» e «in calcolo»)");
    // «Solo a destra» (chiave CMP_GROUP_ONLY_2) ha il rango di CMP_ONLY: dopo «Solo a sinistra», prima di «Non verificate»
    const TableValue sx{ CMP_ONLY, L"" }, dx{ CMP_GROUP_ONLY_2, L"" }, nv{ CMP_GROUP_OVER, L"" }, df{ CMP_DIFF, L"" };
    check(cmpStateOfGroup(CMP_GROUP_ONLY_2) == CMP_ONLY && cmpStateOfGroup(CMP_GROUP_OVER) == CMP_OVER && cmpStateOfGroup(CMP_DIFF) == CMP_DIFF, "cmpStateOfGroup: le chiavi di gruppo che non sono uno stato");
    check(colValueBefore(COL_STATE, sx, dx) && !colValueBefore(COL_STATE, dx, sx) && colValueBefore(COL_STATE, dx, nv) && colValueBefore(COL_STATE, df, dx),
          "gruppi per Stato: Solo a sinistra, Solo a destra, poi Non verificate; Diversi prima");
}

// (prompt 163) Il costo dell'ordine unico: cmpSidesBuild (ordine delle righe, filtro, gruppi e le due viste) con 100.000
// voci per lato, per ogni colonna. Il migliore di 3. Le voci hanno nomi con tre estensioni, dimensioni e date a caso,
// e un quinto da un lato solo
static void ordineMisura() {
    printf("\n== ordine unico delle righe, 100.000 voci per lato ==\n");
    std::vector<Fi> va, vb;
    for (int i = 0; i < 100000; i++) {
        uint64_t h = mix((uint64_t)i * 7919 + 3);
        wchar_t nm[40];
        swprintf(nm, 40, L"f%06d.%s", i, (h & 3) == 0 ? L"txt" : (h & 3) == 1 ? L"cpp" : (h & 3) == 2 ? L"md" : L"h");
        const bool dir = (h >> 8) % 20 == 0;
        Fi f{ nm, dir, (h >> 12) % 1000000, kT0 + ((h >> 40) % 100000) * kSec };
        if ((h >> 20) % 5 != 0) va.push_back(f);
        f.size = (h >> 24) % 1000000;
        f.mtime = kT0 + ((h >> 44) % 100000) * kSec;
        if ((h >> 28) % 5 != 0) vb.push_back(f);
    }
    Listing *a, *b;
    std::vector<uint8_t> sa, sb;
    RowsOut ro;
    run(va, vb, true, a, b, sa, sb, &ro);
    a->cmp = sa;
    b->cmp = sb;
    const struct { int col; bool desc; const char* name; } cs[] = {
        { COL_NAME, false, "Nome" }, { COL_NAME, true, "Nome decrescente" }, { COL_DATE, true, "Data modifica" },
        { COL_SIZE, true, "Dimensione" }, { COL_TYPE, false, "Tipo" }, { COL_ATTR, false, "Attributi" }, { COL_STATE, false, "Stato" } };
    for (const auto& c : cs) {
        TableState st;
        st.sortCol = c.col;
        st.sortDesc = c.desc;
        double best = 1e9;
        bool ok = true;
        for (int r = 0; r < 3; r++) {
            CmpRows src(ro.rows, a, b, 1u << COL_TYPE | 1u << COL_DATE | 1u << COL_SIZE);
            CmpSideView sv[2];
            uint32_t slots[2];
            double t0 = nowMs();
            ok &= cmpSidesBuild(src, st, ro.dirs, sv, slots, nullptr);
            best = std::min(best, nowMs() - t0);
        }
        printf("   %zu righe, ordine per %s: %.1f ms\n", ro.rows.size(), c.name, best);
        check(ok, c.name);
    }
    // Il menu del filtro di una colonna (cmpMenuFilter): il filtro sulle righe e il conteggio dei valori
    const struct { int col; const char* name; } mc[] = { { COL_DATE, "Data modifica" }, { COL_SIZE, "Dimensione" }, { COL_TYPE, "Tipo" }, { COL_ATTR, "Attributi" }, { COL_STATE, "Stato" } };
    for (const auto& c : mc) {
        double best = 1e9;
        size_t nv = 0;
        for (int r = 0; r < 3; r++) {
            double t0 = nowMs();
            CmpRows src(ro.rows, a, b, 1u << c.col);
            TableState rs;
            for (uint32_t i = 0; i < (uint32_t)ro.rows.size(); i++) rs.order.push_back(i);
            std::vector<uint32_t> vis;
            tableFilterInto(src, rs, vis, c.col);
            std::vector<TableCount> vals;
            tableValues(src, c.col, vis, rs.colFilter, vals);
            nv = vals.size();
            best = std::min(best, nowMs() - t0);
        }
        printf("   menu del filtro per %s: %.1f ms (%zu valori)\n", c.name, best, nv);
    }
}

// cmpCarryMatch: lo stato di una lista riletta, per nome. La ricerca in avanti guarda 32 voci nella lista di prima, e
// dopo più di 32 voci tolte di fila quelle senza compagna si cercano per nome.
// Lo stato di una voce «fileNNNN.txt» è 1 + NNNN % 4 (un valore qualunque, riconoscibile).
static Listing* carryList(const std::vector<int>& numeri, bool conStato) {
    Listing* l = new Listing(); // mai distrutta apposta (come sopra)
    std::vector<Fi> v;
    for (int n : numeri) {
        wchar_t b[24];
        swprintf(b, 24, L"file%04d.txt", n);
        v.push_back({ b, false, 1, kT0 });
    }
    fill(*l, v);
    l->cmp.assign(l->e.size(), (uint8_t)CMP_NONE);
    if (conStato) for (size_t i = 0; i < l->e.size(); i++) l->cmp[i] = (uint8_t)(1 + _wtoi(l->name(l->e[i]) + 4) % 4);
    return l;
}
static std::vector<int> carryRange(int from, int to, int skipFrom = 0, int skipTo = 0) {
    std::vector<int> v;
    for (int i = from; i < to; i++) if (i < skipFrom || i >= skipTo) v.push_back(i);
    return v;
}
static void carry() {
    struct Caso { const char* what; std::vector<int> nuova; };
    const std::vector<Caso> casi = {
        { "una voce tolta in mezzo", carryRange(0, 300, 150, 151) },
        { "32 voci tolte di fila (dentro la finestra)", carryRange(0, 300, 100, 132) },
        { "100 voci tolte di fila (oltre la finestra)", carryRange(0, 300, 100, 200) },
        { "200 voci tolte dall'inizio", carryRange(0, 300, 0, 200) },
        { "100 tolte di fila e sei nuove in fondo", [] { auto v = carryRange(0, 300, 100, 200); for (int i = 300; i < 306; i++) v.push_back(i); return v; }() },
        { "100 tolte di fila e una nuova in mezzo", [] { auto v = carryRange(0, 300, 100, 200); v.push_back(1000); std::sort(v.begin(), v.end()); return v; }() },
        { "nessuna voce in comune", carryRange(1000, 1100) },
    };
    for (const Caso& c : casi) {
        Listing* old = carryList(carryRange(0, 300), true);
        Listing* nu = carryList(c.nuova, false);
        std::vector<uint32_t> nm(old->e.size(), CMP_NOENT);
        const size_t matched = cmpCarryMatch(old, nu, &nm);
        size_t atteso = 0;
        bool statiOk = true, mappaOk = true;
        for (uint32_t i = 0; i < nu->e.size(); i++) {
            const int n = _wtoi(nu->name(nu->e[i]) + 4);
            const bool inComune = n < 300;
            if (inComune) atteso++;
            if (nu->cmp[i] != (inComune ? (uint8_t)(1 + n % 4) : (uint8_t)CMP_NONE)) statiOk = false;
        }
        for (uint32_t k = 0; k < old->e.size(); k++) {
            const int n = _wtoi(old->name(old->e[k]) + 4);
            const bool resta = std::find(c.nuova.begin(), c.nuova.end(), n) != c.nuova.end();
            if (resta ? (nm[k] >= nu->e.size() || wcscmp(nu->name(nu->e[nm[k]]), old->name(old->e[k])) != 0) : nm[k] != CMP_NOENT) mappaOk = false;
        }
        char t[160];
        snprintf(t, sizeof t, "cmpCarryMatch, %s: abbinate %zu di %zu", c.what, matched, atteso);
        check(matched == atteso && statiOk && mappaOk, t);
    }
    // La misura del ripiego per nome (ARCHITETTURA, «La rilettura»): 100000 voci, 50000 tolte di fila dopo le prime 100,
    // quindi quasi tutte le seguenti passano dalla tabella. Il numero è quello di una rilettura in cui la cartella si è svuotata a metà
    Listing* grande = carryList(carryRange(0, 100000), true);
    Listing* meta = carryList(carryRange(0, 100000, 100, 50100), false);
    std::vector<uint32_t> nm(grande->e.size(), CMP_NOENT);
    double best = 1e9;
    size_t matched = 0;
    for (int giro = 0; giro < 5; giro++) {
        meta->cmp.assign(meta->e.size(), (uint8_t)CMP_NONE);
        double t0 = nowMs();
        matched = cmpCarryMatch(grande, meta, &nm);
        best = std::min(best, nowMs() - t0);
    }
    printf("   cmpCarryMatch, 100000 voci con 50000 tolte di fila: %.1f ms (abbinate %zu)\n", best, matched);
    check(matched == meta->e.size(), "cmpCarryMatch, 100000 voci: le 50000 rimaste hanno tutte la compagna");
}

// cmpCarryRows: le righe unite che una lista riletta porta con sé finché non arriva il risultato nuovo sono le stesse
// che darebbe cmpMerge (le voci, gli stati e l'ordine), con la lista riletta a sinistra o a destra: una voce nuova sta
// al suo posto per nome e, se di là ce n'è una con lo stesso nome (Canc e Ctrl+Z, una copia dall'altro lato), nella
// sua riga. I nomi hanno chiavi tutte diverse, a parte le maiuscole: con chiavi uguali l'ordine tra loro non conta
static bool carryRowsCase(const std::vector<Fi>& prima, const std::vector<Fi>& dopo, const std::vector<Fi>& fisso, int s) {
    Listing *old, *b, *nu;
    std::vector<uint8_t> sa, sb;
    RowsOut o0, o1;
    run(s ? fisso : prima, s ? prima : fisso, true, old, b, sa, sb, &o0);
    if (s) std::swap(old, b); // old: la lista che si rilegge; b: quella dell'altro lato
    old->cmp = s ? sb : sa;
    b->cmp = s ? sa : sb;
    A.pair.cmpRows = o0.rows;
    nu = new Listing();
    fill(*nu, dopo);
    nu->cmp.assign(nu->e.size(), (uint8_t)CMP_NONE);
    std::vector<uint32_t> nm(old->e.size(), CMP_NOENT);
    cmpCarryMatch(old, nu, &nm);
    cmpCarryRows(nu, s, b, nm);
    Listing* L[2] = { s ? b : nu, s ? nu : b };
    CmpSide x = side(*L[0], true), y = side(*L[1], true);
    std::vector<uint8_t> ta, tb;
    cmpMerge(x, y, ta, tb, o1.rows, false);
    if (A.pair.cmpRows.size() != o1.rows.size() || A.pair.cmpDirs != cmpRowDirs(x.e, y.e, o1.rows)) return false;
    for (size_t i = 0; i < o1.rows.size(); i++) {
        const CmpRow& p = A.pair.cmpRows[i];
        const CmpRow& q = o1.rows[i];
        if (p.a != q.a || p.b != q.b || p.stato != q.stato) return false;
    }
    // lo stato delle voci nuove, che la colonna e la tinta leggono dalla lista
    for (uint32_t i = 0; i < nu->e.size(); i++) if (nu->cmp[i] != CMP_NONE && nu->cmp[i] != (s ? tb : ta)[i]) return false;
    return true;
}

static void carryRows() {
    printf("\n== righe portate a una lista riletta ==\n");
    const Fi sotto{ L"sotto", true, 0, kT0 }, f0{ L"f000.txt", false, 100, kT0 }, f1{ L"f001.txt", false, 101, kT0 },
             f2{ L"f002.txt", false, 102, kT0 }, f3{ L"f003.txt", false, 103, kT0 };
    const std::vector<Fi> fisso = { sotto, f0, f1, f2, { L"Report.TXT", false, 7, kT0 }, { L"tre", true, 0, kT0 } };
    struct Caso { const char* what; std::vector<Fi> prima, dopo; };
    const std::vector<Caso> casi = {
        { "un file tolto e rimesso", { sotto, f0, f2, f3 }, { sotto, f0, f1, f2, f3 } },
        { "un file rimesso con un'altra dimensione", { sotto, f0, f2 }, { sotto, f0, { L"f001.txt", false, 5, kT0 }, f2 } },
        { "un file nuovo solo di qua", { sotto, f0, f3 }, { sotto, f0, { L"f0015.txt", false, 1, kT0 }, f3 } },
        { "una cartella nuova e una che c'è di là", { sotto, f0 }, { sotto, { L"tre", true, 0, kT0 }, { L"zeta", true, 0, kT0 }, f0 } },
        { "altre maiuscole di là", { sotto, f0 }, { sotto, f0, { L"report.txt", false, 7, kT0 } } },
        { "un file col nome di una cartella di là", { sotto, f0 }, { sotto, f0, { L"tre", false, 1, kT0 } } },
        { "un file diventato cartella", { sotto, f0, f1, f2 }, { sotto, { L"f001.txt", true, 0, kT0 }, f0, f2 } },
        { "nuove in testa e in fondo", { sotto, f2 }, { { L"a.txt", false, 1, kT0 }, sotto, f0, f2, { L"z.txt", false, 1, kT0 } } },
    };
    for (const Caso& c : casi) {
        char t[160];
        snprintf(t, sizeof t, "righe portate, %s", c.what);
        check(carryRowsCase(c.prima, c.dopo, fisso, 0) && carryRowsCase(c.prima, c.dopo, fisso, 1), t);
    }
    // A caso: 200 giri di 40 nomi, ognuno presente o no nella lista di prima, in quella riletta e nell'altra
    int bad = 0;
    for (int giro = 0; giro < 200; giro++) {
        std::vector<Fi> prima, dopo, altro;
        for (int i = 0; i < 40; i++) {
            const uint64_t h = mix((uint64_t)(giro * 1000 + i));
            wchar_t b[24];
            swprintf(b, 24, L"file%04d.txt", i);
            const Fi f{ b, (i % 9) == 0, (h >> 8) % 3, kT0 };
            const bool era = h & 1, ora = (h >> 1) % 8 ? era : !era; // poche voci cambiate, o le righe cadrebbero
            if (era) prima.push_back(f);
            if (ora) dopo.push_back(f);
            if ((h >> 4) & 1) altro.push_back({ b, f.dir, (h >> 12) % 3, kT0 });
        }
        for (int s = 0; s < 2; s++) if (!carryRowsCase(prima, dopo, altro, s)) bad++;
    }
    check(!bad, "righe portate, 200 giri a caso per lato");

    // La misura delle righe portate con molte voci nuove (ARCHITETTURA, «Le voci nuove di una rilettura»): 100000 per
    // lato, poi la lista di sinistra riletta con 100000 in più mescolate alle altre, già per nome e (il caso peggiore)
    // a caso
    for (bool caso : { false, true }) {
        std::vector<Fi> prima, dopo;
        for (int i = 0; i < 200000; i++) {
            wchar_t b[24];
            swprintf(b, 24, L"file%d.txt", i);
            const Fi f{ b, false, 1, kT0 };
            dopo.push_back(f);
            if (!(i & 1)) prima.push_back(f);
        }
        if (caso) for (size_t i = dopo.size() - 1; i > 0; i--) std::swap(dopo[i], dopo[mix(i) % (i + 1)]);
        Listing *old, *b;
        std::vector<uint8_t> sa, sb;
        RowsOut o0;
        run(prima, prima, true, old, b, sa, sb, &o0);
        old->cmp = sa;
        Listing* nu = new Listing();
        fill(*nu, dopo);
        std::vector<uint32_t> nm(old->e.size(), CMP_NOENT);
        nu->cmp.assign(nu->e.size(), (uint8_t)CMP_NONE);
        cmpCarryMatch(old, nu, &nm);
        double best = 1e9;
        for (int giro = 0; giro < 5; giro++) {
            A.pair.cmpRows = o0.rows;
            b->cmp = sb;
            const double t0 = nowMs();
            cmpCarryRows(nu, 0, b, nm);
            best = std::min(best, nowMs() - t0);
        }
        printf("   cmpCarryRows, 100000 righe e 100000 voci nuove %s: %.1f ms\n", caso ? "in ordine a caso" : "per nome", best);
        check(A.pair.cmpRows.size() == 200000, "cmpCarryRows, 100000 voci nuove: una riga per nome");
    }
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    initPunctRank();
    winStateNew(); // lo stato di una finestra senza la finestra (come prove\tabella-misura.cpp): le colonne di data e Dimensione lo leggono
    A.dirSizes = false; // niente totali delle cartelle: la cache di dirsize.cpp non c'è, e le cartelle hanno la fascia «senza totale»
    for (bool ordered : { true, false }) { cases(ordered); casuali(ordered); }
    gruppoGrande();
    gruppiDiUna();
    esitiSvuota();
#ifdef ZF_DEV
    ordineVerifica();
#endif
    viewCases();
    ordineMisura();
    gruppiStato();
    contenuto();
    carry();
    carryRows();
    printf("\n%s\n", g_fail ? "ESITO: FALLITA" : "ESITO: tutto torna");
    ExitProcess(g_fail ? 1 : 0); // senza distruttori: i Listing e lo stato statico di [z]f non si distruggono in ordine
}
