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

// Le righe unite di un confronto, come le consegna il thread (cmpRun)
struct RowsOut {
    std::vector<CmpRow> rows;
    std::vector<uint32_t> rowOf[2];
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
    cmpRowIndex(x, y, o.rows, o.rowOf, o.dirs);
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
        for (uint32_t k = 0; k < l.e.size(); k++) if (wcscmp(l.name(l.e[k]), n) == 0) return &ro.rows[ro.rowOf[s][k]];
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
            if (o.rowOf[s][e[s]] != i) bad++;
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
        cmpRowIndex(x, y, ro.rows, ro.rowOf, ro.dirs);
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

static bool viewCase(Listing* L[2], const std::vector<CmpRow>& rows, const std::vector<uint32_t> rowOf[2], uint32_t dirs,
                     int lead, const ViewCfg& c, const char* tag) {
    const uint32_t R = (uint32_t)rows.size();
    auto ent = [&](uint32_t r, int s) { return s ? rows[r].b : rows[r].a; };
    Listing* own = L[lead];
    // lo stato del riquadro che comanda, come lo farebbero ordinamento e filtri dell'utente
    TableState st;
    sortListing(own, st.order, c.sortCol, c.desc);
    st.sortCol = c.sortCol;
    st.sortDesc = c.desc;
    st.groupCol = c.groupCol;
    if (c.text) st.filter = c.text;
    if (c.fltType) st.colFilter.keys[COL_TYPE].push_back(TK_DIR);
    if (c.fltState) { st.colFilter.keys[COL_STATE].push_back(CMP_DIFF); st.colFilter.keys[COL_STATE].push_back(CMP_ONLY); }
    TableValue closedV;
    if (c.closeFirst) {
        closedV = c.groupCol == COL_STATE ? TableValue{ CMP_ONLY, L"" } : TableValue{ TK_DIR, L"" };
        st.groupClosed.push_back(closedV);
    }
    // il codice vero
    CmpRows src(rows, lead, own, L[1 - lead], 1u << COL_TYPE);
    CmpSideView sv[2];
    uint32_t slots[2];
    bool ok = cmpSidesBuild(src, st, rowOf[lead], dirs, sv, slots, nullptr);
    // la forza bruta
    FileRows fr(own, 1u << COL_TYPE);
    auto stRank = [](uint8_t s) { return s == CMP_DIFF || s == CMP_DIRDIFF ? 0 : s == CMP_ONLY ? 1 : s == CMP_OVER ? 2 : s == CMP_SAME ? 3 : 4; };
    std::vector<uint32_t> present, missing, ord;
    for (uint32_t r = 0; r < R; r++) (ent(r, lead) != CMP_NOENT ? present : missing).push_back(r);
    if (c.sortCol == COL_STATE) {
        ord.resize(R);
        for (uint32_t r = 0; r < R; r++) ord[r] = r;
        auto isDir = [&](uint32_t r) { return cmpIsDir(rows[r].a != CMP_NOENT ? L[0]->e[rows[r].a] : L[1]->e[rows[r].b]); };
        std::sort(ord.begin(), ord.end(), [&](uint32_t x, uint32_t y) {
            bool dx = isDir(x), dy = isDir(y);
            if (dx != dy) return dx;
            int rx = stRank(rows[x].stato), ry = stRank(rows[y].stato);
            if (rx != ry) return c.desc ? rx > ry : rx < ry;
            return c.desc ? x > y : x < y;
        });
    } else {
        std::sort(present.begin(), present.end(), [&](uint32_t x, uint32_t y) { return fr.less(c.sortCol, ent(x, lead), ent(y, lead), c.desc); });
        ord = present;
        for (uint32_t r : missing) ord.push_back(r);
    }
    std::wstring needle;
    if (c.text) { needle = c.text; CharLowerBuffW(&needle[0], (DWORD)needle.size()); }
    std::vector<uint32_t> pass;
    for (uint32_t r : ord) {
        uint32_t e = ent(r, lead), o = ent(r, 1 - lead);
        if (c.text) {
            bool in = (e != CMP_NOENT && wcsstr(own->lowerName(own->e[e]), needle.c_str())) ||
                      (o != CMP_NOENT && wcsstr(L[1 - lead]->lowerName(L[1 - lead]->e[o]), needle.c_str()));
            if (!in) continue;
        }
        if (c.fltType && !(e != CMP_NOENT && cmpIsDir(own->e[e]))) continue;
        if (c.fltState && rows[r].stato != CMP_DIFF && rows[r].stato != CMP_ONLY) continue;
        pass.push_back(r);
    }
    // gruppi: valore di ogni riga passata, in ordine di valore (rovesciato come tableGroupsBuild), "manca" in fondo
    Expect x;
    std::vector<TableValue> vals;
    std::vector<int> rowGroup(pass.size(), -1);
    if (c.groupCol >= 0) {
        for (size_t i = 0; i < pass.size(); i++) {
            uint32_t r = pass[i], e = ent(r, lead);
            TableValue v;
            if (c.groupCol == COL_STATE) v = TableValue{ rows[r].stato == CMP_BUSY ? (uint32_t)CMP_NONE : rows[r].stato, L"" };
            else if (e == CMP_NOENT) v = TableValue{ CMP_MISS_KEY, L"" };
            else { TableBucket b = fr.bucket(c.groupCol, e); v = TableValue{ b.key, b.text ? b.text : L"" }; }
            size_t g = 0;
            while (g < vals.size() && !tableValueSame(vals[g], v)) g++;
            if (g == vals.size()) vals.push_back(v);
            rowGroup[i] = (int)g;
        }
    }
    std::vector<int> gorder;
    if (c.groupCol >= 0) {
        for (int g = 0; g < (int)vals.size(); g++) gorder.push_back(g);
        bool rev = c.sortCol == c.groupCol && c.desc != fr.valueDesc(c.groupCol);
        std::stable_sort(gorder.begin(), gorder.end(), [&](int p, int q) {
            bool pm = cmpMissValue(vals[(size_t)p]), qm = cmpMissValue(vals[(size_t)q]);
            if (pm != qm) return qm;                 // "manca" dopo tutti
            if (pm) return false;
            return rev ? fr.valueBefore(c.groupCol, vals[(size_t)q], vals[(size_t)p]) : fr.valueBefore(c.groupCol, vals[(size_t)p], vals[(size_t)q]);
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
    snprintf(t, sizeof t, "vista allineata %s, comanda %c: %zu voci / %zu voci, %u posti, %zu e %zu gruppi", tag, lead ? 'B' : 'A',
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
        Fi f{ randName(h % 1500) + (((h >> 12) % 3) ? L"." + std::wstring(((h >> 14) & 1) ? L"txt" : L"cpp") : L""), (h >> 20) % 8 == 0, (h >> 24) % 5, kT0 + ((h >> 30) % 6) * kSec };
        std::wstring k = lowerOf(f.name);
        if ((h >> 40) % 4 != 0 && !seenA.count(k)) { seenA[k] = true; va.push_back(f); }
        Fi g = f;
        g.name = ((h >> 44) & 1) ? lowerOf(f.name) : f.name;
        if ((h >> 46) % 7 == 0) g.dir = !g.dir;
        if ((h >> 50) % 4 == 0) g.size++;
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
    const std::vector<uint32_t>* rowOf = ro.rowOf;
    // le configurazioni: ordini (Nome, Dimensione, Tipo, Stato, in tutti e due i versi), filtri, gruppi
    const std::vector<ViewCfg> cfgs = {
        { "Nome crescente", COL_NAME, false, -1, nullptr, false, false, false },
        { "Nome decrescente", COL_NAME, true, -1, nullptr, false, false, false },
        { "Dimensione crescente", COL_SIZE, false, -1, nullptr, false, false, false },
        { "Dimensione decrescente", COL_SIZE, true, -1, nullptr, false, false, false },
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
    for (int lead = 0; lead < 2; lead++)
        for (const ViewCfg& c : cfgs)
            if (!viewCase(L, ro.rows, rowOf, ro.dirs, lead, c, c.name)) fails++;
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
    viewCase(L2, r2.rows, r2.rowOf, r2.dirs, 0, plain, "senza righe vuote");
    TableState st2;
    sortListing(a2, st2.order, COL_NAME, false);
    CmpRows src2(r2.rows, 0, a2, b2, 0);
    CmpSideView sv2[2];
    uint32_t sl2[2];
    cmpSidesBuild(src2, st2, r2.rowOf[0], r2.dirs, sv2, sl2, nullptr);
    check(sl2[0] == 0 && sl2[1] == 0 && sv2[0].slot.empty() && sv2[1].slot.empty() && sv2[0].view.size() == 3,
          "due cartelle uguali: nessuna mappa dei posti");
    // due cartelle vuote, e una vuota con una piena
    run({}, {}, true, a2, b2, s2a, s2b, &r2);
    Listing* L3[2] = { a2, b2 };
    check(viewCase(L3, r2.rows, r2.rowOf, r2.dirs, 0, plain, "due liste vuote"), "due liste vuote: nessuna riga");
    run({}, same, true, a2, b2, s2a, s2b, &r2);
    a2->cmp = s2a;
    b2->cmp = s2b;
    Listing* L4[2] = { a2, b2 };
    check(viewCase(L4, r2.rows, r2.rowOf, r2.dirs, 0, plain, "A vuota, B piena") && viewCase(L4, r2.rows, r2.rowOf, r2.dirs, 1, plain, "B comanda"),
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
// gruppo: Diversi, Solo qui, Non verificate, Uguali, In calcolo. Prima per chiave: In calcolo, Diversi, Solo qui,
// Uguali, Non verificate
static void gruppiStato() {
    std::vector<TableValue> v;
    for (uint32_t k = 0; k <= CMP_GROUP_OVER; k++) v.push_back(TableValue{ k, L"" });
    std::sort(v.begin(), v.end(), [](const TableValue& a, const TableValue& b) { return colValueBefore(COL_STATE, a, b); });
    std::wstring ordine;
    for (const TableValue& x : v) ordine += (ordine.empty() ? L"" : L", ") + std::wstring(kCmpLabels[x.key]); // le etichette di colValueLabel (che qui, senza finestra, non si può chiamare: cmpHere guarda App)
    check(ordine == L"Diversi, Solo qui, Non verificate, Uguali, In calcolo", "gruppi per Stato: l'ordine dei valori è quello di cmpRank");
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
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    initPunctRank();
    for (bool ordered : { true, false }) { cases(ordered); casuali(ordered); }
    gruppoGrande();
    gruppiDiUna();
    esitiSvuota();
#ifdef ZF_DEV
    ordineVerifica();
#endif
    viewCases();
    gruppiStato();
    contenuto();
    printf("\n%s\n", g_fail ? "ESITO: FALLITA" : "ESITO: tutto torna");
    ExitProcess(g_fail ? 1 : 0); // senza distruttori: i Listing e lo stato statico di [z]f non si distruggono in ordine
}
