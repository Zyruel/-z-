// Prova e misura della mappa dei posti della tabella (core/table.h, core/table-rows.cpp; prompt 146a): la
// geometria misura in posti quando TableState::slot c'è (Dettagli: una voce per linea, senza across), e
// senza la mappa è quella di sempre. Senza finestra e senza GPU: stato e misure della lista sono scritti
// qui, il codice è quello vero del motore.
//   1. mappa identità (nessuna riga vuota) contro nessuna mappa: ogni funzione dà lo stesso risultato,
//      con e senza gruppi (uno chiuso);
//   2. la mappa ignorata: con perLine > 1 o con across la geometria è quella senza mappa;
//   3. righe vuote e gruppi, con i valori attesi scritti a mano (anche un gruppo senza voci e uno chiuso);
//   4. proprietà su stati a caso (seme fisso): le voci e i posti di un tratto contro il conto voce per
//      voce, tableSlotItem contro la mappa, tableSlotNearest contro la ricerca voce per voce, il cursore che
//      dopo tableEnsureVisible si vede tutto;
//   5. misura (principio 2, §1.2): tableItemAlong, tableItemsInSpan e tablePageStep su 100.000 voci senza
//      mappa, che non devono peggiorare rispetto al codice di prima del prompt (-DPROVA_PRIMA, con il core/
//      di prima: vedi sotto), e con la mappa: tableItemAlong, tableSlotItem, tableSlotsInSpan, tableSlotNearest.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\tabella-posti-prova.cpp user32.lib'
// Il prima, per le misure: core/ del commit precedente in una cartella a parte, con la prova accanto e
// -DPROVA_PRIMA (niente mappa nel codice: la prova salta i punti 1-4 e misura solo ciò che c'era):
//   mkdir -p build/prima && git archive <commit> core | tar -x -C build/prima && mkdir -p build/prima/prove
//   cp prove/tabella-posti-prova.cpp build/prima/prove/ && (cd build/prima && cl /nologo /std:c++17 /utf-8
//     /EHsc /W3 /O2 /MT /DUNICODE /D_UNICODE /DPROVA_PRIMA /Fo:. /Fe:. prove\tabella-posti-prova.cpp user32.lib)
// Uso: build\tabella-posti-prova.exe [misura]   (senza argomenti solo le prove, in un attimo; "misura" anche i tempi)
// Esce con 0 se tutte le prove passano, 1 altrimenti.
#define ZF_VERSION L"0.0.0"
#define ZF_NAME L"[z] prova della mappa dei posti"
#define ZF_FILE L"z-tabella-posti-prova"
#define ZF_REPO L"Zyruel/-z-"
#define ZF_TAG L"z-tabella-posti-prova-v"
#define ZF_TAG_OLD ZF_TAG
#define ZF_TAG_RELEASE ZF_TAG
#define ZF_ID L"z-tabella-posti-prova"
#define ZF_LOG_NAME L"z-tabella-posti-prova-log.txt"
#define ZF_ICON 1

#include "../core/base.h"
struct WinLiveExtra {};
#include "../core/work.h"
#include "../core/theme.h"
#include "../core/gfx.cpp"
#include "../core/text.cpp"
#include "../core/table.h"
struct MenuExtra {};
#include "../core/ui.h"
#include "../core/anim.h"
#include "../core/app-richiami.h"
#include "../core/icons.cpp"
#include "../core/draw.cpp"
#include "../core/table-rows.cpp"
#include "../core/notice.h"

// I richiami del motore che questa prova non usa
static void appItemIcon(int, const std::wstring*, bool, float, float, float, float) {}
static void popupItemIcon(int, const std::wstring*, bool, float, float, float, float) {} // di core/popup.cpp, che qui non c'è
static bool appRowShowEnd(uint32_t) { return false; }
static bool appKeysElsewhere(const TableFilterBar&) { return false; }
static void notice(const std::wstring&, bool, uint32_t) {}

#include <cstdio>

#ifdef PROVA_PRIMA
#define SENZA_MAPPA 1
#else
#define SENZA_MAPPA 0
#endif

static int g_fail = 0, g_checks = 0;
#define CHECK(cond, ...) do { g_checks++; if (!(cond)) { g_fail++; if (g_fail <= 40) { printf("NO  %s:%d  %s  ", __FILE__, __LINE__, #cond); printf(__VA_ARGS__); printf("\n"); } } } while (0)

static uint32_t g_rng = 12345;
static uint32_t rnd(uint32_t n) { g_rng = g_rng * 1664525u + 1013904223u; return (g_rng >> 8) % n; }

// Una lista di prova: righe alte 24, voce alta 24, intestazione di un gruppo alta una riga, GROUP_GAP 8
// (scala 1), alta listH
static TableLines makeLines(int perLine = 1, bool across = false, float listH = 240) {
    TableLines ln;
    ln.listX = 0;
    ln.listR = 600;
    ln.listTop = 0;
    ln.listH = listH;
    ln.perLine = perLine;
    ln.cellX = 4;
    ln.cellW = 160;
    ln.cellH = 24;
    ln.across = across;
    return ln;
}

// Un gruppo di prova: voci n (di indici first.. nella vista), total, chiuso o no; i posti li mette il chiamante
static Group makeGroup(int first, int n, int total, bool closed) {
    Group g;
    g.first = first;
    g.n = n;
    g.total = total;
    g.closed = closed;
    return g;
}

// La vista di n voci (indici di riga uguali agli indici), i gruppi dati e la mappa: slot (uno per voce) e slots
static void makeState(TableState& st, int n, const std::vector<Group>& groups) {
    st = TableState();
    st.view.resize(n);
    for (int i = 0; i < n; i++) st.view[i] = (uint32_t)i;
    st.groups = groups;
    st.selFlags.assign(n, 0);
}
#if !SENZA_MAPPA
static void setSlots(TableState& st, const std::vector<uint32_t>& slot, uint32_t slots) {
    st.slot = slot;
    st.slots = slots;
}
// La mappa identità: ogni voce al posto del suo indice, e nei gruppi i posti dei gruppi sono le loro voci
static void setIdentity(TableState& st) {
    st.slot.resize(st.view.size());
    for (size_t i = 0; i < st.slot.size(); i++) st.slot[i] = (uint32_t)i;
    st.slots = (uint32_t)st.view.size();
    for (Group& g : st.groups) { g.slot0 = (uint32_t)g.first; g.slots = (uint32_t)g.n; }
}
#endif

// Tutte le funzioni della geometria dà lo stesso risultato su a e b (stesse misure della lista ln), per
// ogni voce, ogni gruppo e un'ampia scansione di tratti (a0, a1)
static void compareGeometry(const char* what, TableState a, TableState b, const TableLines& ln) {
    tableGroupsPlace(a, ln);
    tableGroupsPlace(b, ln);
    CHECK(a.groups.size() == b.groups.size(), "%s", what);
    for (size_t i = 0; i < a.groups.size(); i++) {
        CHECK(a.groups[i].at == b.groups[i].at, "%s: at del gruppo %zu: %g contro %g", what, i, a.groups[i].at, b.groups[i].at);
        CHECK(tableGroupLines(a, ln, a.groups[i]) == tableGroupLines(b, ln, b.groups[i]), "%s: linee del gruppo %zu", what, i);
        CHECK(tableGroupLen(a, ln, a.groups[i]) == tableGroupLen(b, ln, b.groups[i]), "%s: lunghezza del gruppo %zu", what, i);
    }
    float len = tableContentLen(a, ln);
    CHECK(len == tableContentLen(b, ln), "%s: contenuto %g contro %g", what, len, tableContentLen(b, ln));
    CHECK(tableMaxScroll(a, ln) == tableMaxScroll(b, ln), "%s: scorrimento massimo", what);
    int n = (int)a.view.size();
    for (int vi = 0; vi < n; vi++) {
        CHECK(tableItemAlong(a, ln, vi) == tableItemAlong(b, ln, vi), "%s: voce %d: %g contro %g", what, vi, tableItemAlong(a, ln, vi), tableItemAlong(b, ln, vi));
        CHECK(tableItemAlongWithHead(a, ln, vi) == tableItemAlongWithHead(b, ln, vi), "%s: voce %d con l'intestazione", what, vi);
        for (int dir = -1; dir <= 1; dir += 2) {
            CHECK(tableLineStep(a, ln, vi, dir) == tableLineStep(b, ln, vi, dir), "%s: tableLineStep(%d, %d)", what, vi, dir);
            for (float dist : { 30.0f, 100.0f, 240.0f })
                CHECK(tablePageStep(a, ln, vi, dir, dist) == tablePageStep(b, ln, vi, dir, dist), "%s: tablePageStep(%d, %d, %g)", what, vi, dir, dist);
        }
        TableState a2 = a, b2 = b;
        a2.sel = b2.sel = vi;
        for (float s0 : { 0.0f, 50.0f, 400.0f }) {
            a2.scrollTarget = a2.scrollY = b2.scrollTarget = b2.scrollY = s0;
            tableEnsureVisible(a2, ln);
            tableEnsureVisible(b2, ln);
            CHECK(a2.scrollTarget == b2.scrollTarget, "%s: tableEnsureVisible(%d) da %g: %g contro %g", what, vi, s0, a2.scrollTarget, b2.scrollTarget);
        }
        CHECK(tableCursorInView(a2, ln, 60, true) == tableCursorInView(b2, ln, 60, true), "%s: cursore %d in vista", what, vi);
        tableScrollToItem(a2, ln, vi);
        tableScrollToItem(b2, ln, vi);
        CHECK(a2.scrollY == b2.scrollY, "%s: tableScrollToItem(%d)", what, vi);
    }
    for (float a0 = -30; a0 < len + 60; a0 += 7)
        for (float w : { 0.0f, 5.0f, 24.0f, 100.0f, 400.0f }) {
            int f1, l1, f2, l2;
            tableItemsInSpan(a, ln, a0, a0 + w, f1, l1);
            tableItemsInSpan(b, ln, a0, a0 + w, f2, l2);
            CHECK(f1 == f2 && l1 == l2, "%s: tableItemsInSpan(%g, %g): [%d,%d) contro [%d,%d)", what, a0, a0 + w, f1, l1, f2, l2);
        }
    float t01, tl1, t02, tl2;
    CHECK(tableThumb(a, ln, t01, tl1) == tableThumb(b, ln, t02, tl2) && t01 == t02 && tl1 == tl2, "%s: cursore della barra", what);
    CHECK(tableFirstVisible(a, ln) == tableFirstVisible(b, ln), "%s: tableFirstVisible", what);
}

#if !SENZA_MAPPA
// Con la mappa identità i posti sono gli indici: tableSlotItem, tableSlotAlong e tableSlotsInSpan lo dicono
static void compareIdentitySlots(const char* what, TableState st, const TableLines& ln) {
    tableGroupsPlace(st, ln);
    int n = (int)st.view.size();
    for (int s = -2; s < n + 3; s++) CHECK(tableSlotItem(st, ln, s) == (s >= 0 && s < n ? s : -1), "%s: tableSlotItem(%d)", what, s);
    for (int vi = 0; vi < n; vi++) CHECK(tableSlotAlong(st, ln, vi) == tableItemAlong(st, ln, vi), "%s: tableSlotAlong(%d)", what, vi);
    for (float a0 = -30; a0 < tableContentLen(st, ln) + 60; a0 += 11) {
        int f1, l1, f2, l2;
        tableItemsInSpan(st, ln, a0, a0 + 90, f1, l1);
        tableSlotsInSpan(st, ln, a0, a0 + 90, f2, l2);
        CHECK(f1 == f2 && l1 == l2, "%s: tableSlotsInSpan(%g)", what, a0);
    }
}

// --- 1. identità contro nessuna mappa ----------------------------------------------------------------
static void testIdentity() {
    TableLines ln = makeLines();
    for (int n : { 0, 1, 7, 40, 100 }) {
        TableState plain, ident;
        makeState(plain, n, {});
        ident = plain;
        setIdentity(ident);
        compareGeometry("senza gruppi", plain, ident, ln);
        compareIdentitySlots("senza gruppi", ident, ln);
    }
    // Con i gruppi: uno aperto di 12 voci, uno chiuso (5 voci non in vista), uno aperto di 20, uno aperto di 1
    {
        std::vector<Group> gr = { makeGroup(0, 12, 12, false), makeGroup(12, 0, 5, true), makeGroup(12, 20, 20, false), makeGroup(32, 1, 1, false) };
        TableState plain, ident;
        makeState(plain, 33, gr);
        ident = plain;
        setIdentity(ident);
        compareGeometry("con gruppi", plain, ident, ln);
        compareIdentitySlots("con gruppi", ident, ln);
        // Una lista più alta o più bassa: lo scorrimento cambia, non l'accordo
        TableLines low = makeLines(1, false, 60), high = makeLines(1, false, 2000);
        compareGeometry("gruppi, lista bassa", plain, ident, low);
        compareGeometry("gruppi, lista alta", plain, ident, high);
    }
}

// --- 2. la mappa ignorata ----------------------------------------------------------------------------
// Le tre funzioni dei posti con la mappa che non si legge: il posto è l'indice della voce, come senza mappa
static void slotFunctionsPlain(const char* what, TableState plain, TableState mapped, const TableLines& ln) {
    int n = (int)plain.view.size();
    tableGroupsPlace(plain, ln);
    tableGroupsPlace(mapped, ln);
    for (int s = -1; s < n + 3; s++) CHECK(tableSlotItem(mapped, ln, s) == (s >= 0 && s < n ? s : -1), "%s: tableSlotItem(%d)", what, s);
    for (int vi = 0; vi < n; vi++) CHECK(tableSlotAlong(mapped, ln, vi) == tableItemAlong(plain, ln, vi), "%s: tableSlotAlong(%d)", what, vi);
    for (float a0 = -20; a0 < 700; a0 += 13) {
        int f1, l1, f2, l2;
        tableItemsInSpan(plain, ln, a0, a0 + 80, f1, l1);
        tableSlotsInSpan(mapped, ln, a0, a0 + 80, f2, l2);
        CHECK(f1 == f2 && l1 == l2, "%s: tableSlotsInSpan(%g)", what, a0);
    }
}
// Con perLine > 1 o con across la mappa (con righe vuote e gruppi) non conta: la stessa geometria di
// una tabella senza mappa
static void testIgnored() {
    for (int mode = 0; mode < 3; mode++) {
        int perLine = mode == 0 ? 3 : mode == 1 ? 1 : 4;
        bool across = mode != 0;
        TableLines ln = makeLines(perLine, across);
        ln.cellW = 120; // con across la linea è la larghezza di una colonna
        for (int groups = 0; groups < 2; groups++) {
            TableState plain, mapped;
            std::vector<Group> gr;
            if (groups) gr = { makeGroup(0, 5, 5, false), makeGroup(5, 0, 3, true), makeGroup(5, 9, 9, false) };
            makeState(plain, 14, gr);
            mapped = plain;
            // Una mappa con righe vuote: posti 0,2,3,7,8,9,12,13,14,15,20,21,22,30
            setSlots(mapped, { 0, 2, 3, 7, 8, 9, 12, 13, 14, 15, 20, 21, 22, 30 }, 31);
            if (groups) {
                mapped.groups[0].slot0 = 0; mapped.groups[0].slots = 10;
                mapped.groups[1].slot0 = 10; mapped.groups[1].slots = 0;
                mapped.groups[2].slot0 = 10; mapped.groups[2].slots = 21;
            }
            char what[64];
            snprintf(what, sizeof what, "mappa ignorata, perLine %d across %d gruppi %d", perLine, across, groups);
            compareGeometry(what, plain, mapped, ln);
            slotFunctionsPlain(what, plain, mapped, ln);
        }
    }
}

// --- 2b. la mappa che non è coerente non si legge ----------------------------------------------------
// Una vista o dei gruppi rifatti prima della mappa: la geometria è quella senza mappa, per tutte le
// funzioni (anche quelle dei gruppi), e senza leggere fuori dai vettori
static void testIncoherent() {
    TableLines ln = makeLines();
    std::vector<Group> gr = { makeGroup(0, 5, 5, false), makeGroup(5, 0, 3, true), makeGroup(5, 9, 9, false) };
    TableState plain;
    makeState(plain, 14, gr);
    const std::vector<uint32_t> full = { 0, 2, 3, 7, 8, 9, 12, 13, 14, 15, 20, 21, 22, 30 };
    auto groupsSlots = [](TableState& st) {
        st.groups[0].slot0 = 0; st.groups[0].slots = 10;
        st.groups[1].slot0 = 10; st.groups[1].slots = 0;
        st.groups[2].slot0 = 10; st.groups[2].slots = 21;
    };
    { // la mappa è più corta della vista (la vista ha 14 voci, la mappa 3)
        TableState st = plain;
        setSlots(st, { 0, 1, 4 }, 31);
        groupsSlots(st);
        compareGeometry("mappa più corta della vista", plain, st, ln);
        slotFunctionsPlain("mappa più corta della vista", plain, st, ln);
    }
    { // i gruppi sono stati rifatti (slot0 e slots a zero) e la mappa è quella di prima
        TableState st = plain;
        setSlots(st, full, 31);
        compareGeometry("gruppi rifatti, mappa vecchia", plain, st, ln);
        slotFunctionsPlain("gruppi rifatti, mappa vecchia", plain, st, ln);
    }
    { // la mappa è stata tolta (slots 0) ma i gruppi hanno ancora i loro posti
        TableState st = plain;
        groupsSlots(st);
        compareGeometry("mappa tolta, gruppi coi posti", plain, st, ln);
        slotFunctionsPlain("mappa tolta, gruppi coi posti", plain, st, ln);
    }
    { // l'ultima voce sta oltre i posti (slots non aggiornato)
        TableState st = plain;
        setSlots(st, full, 20);
        groupsSlots(st);
        st.groups[2].slots = 10;
        compareGeometry("voci oltre i posti", plain, st, ln);
        slotFunctionsPlain("voci oltre i posti", plain, st, ln);
    }
    { // i gruppi non cominciano da 0 (rifatti con un altro ordine)
        TableState st = plain;
        setSlots(st, full, 31);
        groupsSlots(st);
        st.groups[0].slot0 = 3;
        compareGeometry("gruppi che non cominciano da 0", plain, st, ln);
        slotFunctionsPlain("gruppi che non cominciano da 0", plain, st, ln);
    }
    { // un gruppo chiuso con dei posti viola il patto "chiuso = nessun posto": le sue linee sono 0 e non si
      // garantisce altro (chi rifà la mappa deve metterli a 0)
        TableState st = plain;
        setSlots(st, full, 31);
        groupsSlots(st);
        st.groups[1].slots = 4;
        st.groups[2].slot0 = 14;
        st.groups[2].slots = 17;
        tableGroupsPlace(st, ln);
        CHECK(tableGroupLines(st, ln, st.groups[1]) == 0 && tableGroupLines(st, ln, st.groups[2]) == 17, "gruppo chiuso con posti");
    }
}

// --- 3. righe vuote, valori attesi scritti a mano ----------------------------------------------------
static void testHandMade() {
    TableLines ln = makeLines(1, false, 100);
    // Senza gruppi: sei voci ai posti 0, 1, 4, 5, 7, 8 su dieci (vuoti: 2, 3, 6, 9)
    {
        TableState st;
        makeState(st, 6, {});
        setSlots(st, { 0, 1, 4, 5, 7, 8 }, 10);
        CHECK(tableContentLen(st, ln) == 240, "contenuto %g", tableContentLen(st, ln));
        CHECK(tableMaxScroll(st, ln) == 140, "scorrimento massimo %g", tableMaxScroll(st, ln));
        const float along[6] = { 0, 24, 96, 120, 168, 192 };
        for (int i = 0; i < 6; i++) CHECK(tableItemAlong(st, ln, i) == along[i], "voce %d: %g", i, tableItemAlong(st, ln, i));
        const int items[12] = { 0, 1, -1, -1, 2, 3, -1, 4, 5, -1, -1, -1 };
        for (int s = 0; s < 12; s++) CHECK(tableSlotItem(st, ln, s) == items[s], "tableSlotItem(%d) = %d", s, tableSlotItem(st, ln, s));
        CHECK(tableSlotItem(st, ln, -1) == -1, "posto -1");
        CHECK(tableSlotAlong(st, ln, 9) == 216, "tableSlotAlong(9) = %g", tableSlotAlong(st, ln, 9));
        int f, l;
        tableItemsInSpan(st, ln, 40, 130, f, l); // posti da 1 a 5: le voci ai posti 1, 4, 5
        CHECK(f == 1 && l == 4, "voci [%d,%d) invece di [1,4)", f, l);
        tableSlotsInSpan(st, ln, 40, 130, f, l);
        CHECK(f == 1 && l == 6, "posti [%d,%d) invece di [1,6)", f, l);
        tableSlotsInSpan(st, ln, 50, 70, f, l); // il posto 2, la riga vuota
        CHECK(f == 2 && l == 3, "posti [%d,%d) invece di [2,3)", f, l);
        tableItemsInSpan(st, ln, 50, 70, f, l);
        CHECK(f == l, "nessuna voce nel posto vuoto: [%d,%d)", f, l);
        tableSlotsInSpan(st, ln, 0, 5000, f, l);
        CHECK(f == 0 && l == 10, "tutti i posti [%d,%d)", f, l);
        tableSlotsInSpan(st, ln, -50, -1, f, l);
        CHECK(f == 0 && l == 1, "sopra la lista: il primo posto [%d,%d)", f, l); // come tableItemsInSpan, la linea dopo l'inizio
        // La tastiera conta voci vere: la riga vuota si salta
        CHECK(tableLineStep(st, ln, 1, 1) == 2 && tableLineStep(st, ln, 1, -1) == 0, "tableLineStep");
        CHECK(tableLineStep(st, ln, 0, -1) == -1 && tableLineStep(st, ln, 5, 1) == -1, "tableLineStep ai bordi");
        // Pag↓ da 0 per 100 px: le voci a 24 e 96 ci stanno, quella a 120 no; senza la mappa sarebbero 4 voci
        CHECK(tablePageStep(st, ln, 0, 1, 100) == 2, "tablePageStep da 0: %d", tablePageStep(st, ln, 0, 1, 100));
        // …e da 5 (a 192) all'indietro: le voci a 168, 120 e 96 ci stanno, quella a 24 no
        CHECK(tablePageStep(st, ln, 5, -1, 100) == 2, "tablePageStep da 5: %d", tablePageStep(st, ln, 5, -1, 100));
        // L'ultima voce porta fino alla fine del contenuto (le righe vuote in fondo, qui nessuna), la lista è alta 100
        st.sel = 5;
        st.scrollTarget = st.scrollY = 0;
        tableEnsureVisible(st, ln);
        CHECK(st.scrollTarget == 140, "scorrimento sull'ultima voce: %g", st.scrollTarget);
        st.sel = 2; // la voce al posto 4 (a 96): da 140 sale perché si veda
        tableEnsureVisible(st, ln);
        CHECK(st.scrollTarget == 96, "scorrimento sulla voce 2: %g", st.scrollTarget);
        // Un indice fuori dalla vista non legge fuori dalla mappa: vale come indice (nessuna voce lo chiede,
        // ma tableItemAlong non deve sbagliare l'accesso)
        CHECK(tableItemAlong(st, ln, -1) == -24 && tableItemAlong(st, ln, 6) == 144, "voce fuori dalla vista: %g, %g", tableItemAlong(st, ln, -1), tableItemAlong(st, ln, 6));
        // La barra di scorrimento segue il contenuto: 100 di 240
        float t0, tl;
        CHECK(tableThumb(st, ln, t0, tl), "cursore della barra");
    }
    // Ultimi posti vuoti, e una vista vuota con dei posti: tutte righe vuote
    {
        TableState st;
        makeState(st, 2, {});
        setSlots(st, { 0, 1 }, 5); // tre righe vuote in fondo
        CHECK(tableContentLen(st, ln) == 120, "contenuto con righe vuote in fondo %g", tableContentLen(st, ln));
        st.sel = 1;
        st.scrollTarget = st.scrollY = 0;
        tableEnsureVisible(st, ln); // l'ultima voce porta alla fine del contenuto, che è oltre le righe vuote
        CHECK(st.scrollTarget == 20, "scorrimento %g", st.scrollTarget);
        TableState nada;
        makeState(nada, 0, {});
        setSlots(nada, {}, 3);
        CHECK(tableContentLen(nada, ln) == 72, "tutte righe vuote: contenuto %g", tableContentLen(nada, ln));
        int f, l;
        tableSlotsInSpan(nada, ln, 0, 100, f, l);
        CHECK(f == 0 && l == 3, "posti [%d,%d)", f, l);
        tableItemsInSpan(nada, ln, 0, 100, f, l);
        CHECK(f == 0 && l == 0, "voci [%d,%d)", f, l);
        CHECK(tableSlotItem(nada, ln, 0) == -1 && tableSlotItem(nada, ln, 2) == -1, "tableSlotItem");
        CHECK(tableFirstVisible(nada, ln) == 0, "tableFirstVisible");
        // …con un gruppo aperto che qui non ha voci: l'intestazione e i suoi tre posti vuoti
        TableState nadaG;
        makeState(nadaG, 0, { makeGroup(0, 0, 3, false) });
        setSlots(nadaG, {}, 3);
        nadaG.groups[0].slot0 = 0;
        nadaG.groups[0].slots = 3;
        tableGroupsPlace(nadaG, ln);
        CHECK(tableContentLen(nadaG, ln) == UI.rowH + 3 * 24, "gruppo senza voci: contenuto %g", tableContentLen(nadaG, ln));
        tableSlotsInSpan(nadaG, ln, 0, 500, f, l);
        CHECK(f == 0 && l == 3, "gruppo senza voci: posti [%d,%d)", f, l);
        tableItemsInSpan(nadaG, ln, 0, 500, f, l);
        CHECK(f == l, "gruppo senza voci: voci [%d,%d)", f, l);
        CHECK(tableSlotAlong(nadaG, ln, 2) == UI.rowH + 2 * 24, "gruppo senza voci: tableSlotAlong(2) = %g", tableSlotAlong(nadaG, ln, 2));
    }
    // Con i gruppi: G0 aperto (posti 0..4, voci ai posti 0, 2, 4), G1 chiuso, G2 aperto (posti 5..8, voci
    // ai posti 5 e 8), G3 aperto senza voci qui (posti 9 e 10)
    {
        const float gap = px(ui::GROUP_GAP), H = UI.rowH, L = 24;
        std::vector<Group> gr = { makeGroup(0, 3, 3, false), makeGroup(3, 0, 4, true), makeGroup(3, 2, 2, false), makeGroup(5, 0, 2, false) };
        TableState st;
        makeState(st, 5, gr);
        setSlots(st, { 0, 2, 4, 5, 8 }, 11);
        st.groups[0].slot0 = 0; st.groups[0].slots = 5;
        st.groups[1].slot0 = 5; st.groups[1].slots = 0;
        st.groups[2].slot0 = 5; st.groups[2].slots = 4;
        st.groups[3].slot0 = 9; st.groups[3].slots = 2;
        tableGroupsPlace(st, ln);
        CHECK(tableGroupLines(st, ln, st.groups[0]) == 5 && tableGroupLines(st, ln, st.groups[1]) == 0 && tableGroupLines(st, ln, st.groups[2]) == 4 && tableGroupLines(st, ln, st.groups[3]) == 2, "linee dei gruppi");
        const float at0 = 0, at1 = at0 + H + 5 * L + gap, at2 = at1 + H + gap, at3 = at2 + H + 4 * L + gap;
        CHECK(st.groups[0].at == at0 && st.groups[1].at == at1 && st.groups[2].at == at2 && st.groups[3].at == at3,
              "inizio dei gruppi %g %g %g %g (attesi %g %g %g %g)", st.groups[0].at, st.groups[1].at, st.groups[2].at, st.groups[3].at, at0, at1, at2, at3);
        CHECK(tableContentLen(st, ln) == at3 + H + 2 * L, "contenuto %g, atteso %g", tableContentLen(st, ln), at3 + H + 2 * L);
        const float along[5] = { at0 + H, at0 + H + 2 * L, at0 + H + 4 * L, at2 + H, at2 + H + 3 * L };
        for (int i = 0; i < 5; i++) CHECK(tableItemAlong(st, ln, i) == along[i], "voce %d: %g invece di %g", i, tableItemAlong(st, ln, i), along[i]);
        CHECK(tableItemAlongWithHead(st, ln, 0) == at0 && tableItemAlongWithHead(st, ln, 1) == along[1] &&
              tableItemAlongWithHead(st, ln, 3) == at2 && tableItemAlongWithHead(st, ln, 4) == along[4], "con l'intestazione");
        for (int s : { 0, 4, 5, 8, 9, 10 }) {
            float want = s <= 4 ? at0 + H + s * L : s <= 8 ? at2 + H + (s - 5) * L : at3 + H + (s - 9) * L;
            CHECK(tableSlotAlong(st, ln, s) == want, "tableSlotAlong(%d) = %g invece di %g", s, tableSlotAlong(st, ln, s), want);
        }
        const int items[12] = { 0, -1, 1, -1, 2, 3, -1, -1, 4, -1, -1, -1 };
        for (int s = 0; s < 12; s++) CHECK(tableSlotItem(st, ln, s) == items[s], "tableSlotItem(%d) = %d", s, tableSlotItem(st, ln, s));
        // Un tratto dalla seconda linea di G0 alla prima di G2: i posti da 1 a 5, le voci ai posti 2, 4, 5
        int f, l;
        tableSlotsInSpan(st, ln, at0 + H + L + 5, at2 + H + 5, f, l);
        CHECK(f == 1 && l == 6, "posti [%d,%d) invece di [1,6)", f, l);
        tableItemsInSpan(st, ln, at0 + H + L + 5, at2 + H + 5, f, l);
        CHECK(f == 1 && l == 4, "voci [%d,%d) invece di [1,4)", f, l);
        // Nello spazio tra G0 e il gruppo chiuso: nessun posto
        tableSlotsInSpan(st, ln, at0 + H + 5 * L + gap / 2, at0 + H + 5 * L + gap / 2, f, l);
        CHECK(f == l, "nessun posto tra i gruppi: [%d,%d)", f, l);
        // Il gruppo senza voci: i suoi due posti sono righe vuote, nessuna voce
        tableSlotsInSpan(st, ln, at3 + H, at3 + H + 2 * L, f, l);
        CHECK(f == 9 && l == 11, "posti del gruppo vuoto [%d,%d)", f, l);
        tableItemsInSpan(st, ln, at3 + H, at3 + H + 2 * L, f, l);
        CHECK(f == l, "voci del gruppo vuoto [%d,%d)", f, l);
        // L'intestazione del gruppo si trova dove si disegna (tableGroupHeadAt non guarda i posti)
        st.scrollY = st.scrollTarget = at2 - 20; // G2 comincia 20 px sotto la cima della lista
        CHECK(tableGroupHeadAt(st, ln, 10, 23) == 2 && tableGroupHeadAt(st, ln, 10, 60) == -1, "intestazione di G2");
        st.scrollY = st.scrollTarget = 0;
        // La tastiera: da G0 si passa a G2 saltando il gruppo chiuso, e si torna
        CHECK(tableLineStep(st, ln, 2, 1) == 3 && tableLineStep(st, ln, 3, -1) == 2, "tableLineStep tra i gruppi");
        // Le righe vuote tra le voci: da 0 a 1 (posto 0 → 2): una linea di mezzo, ma la voce è la successiva
        CHECK(tableLineStep(st, ln, 0, 1) == 1, "tableLineStep nel gruppo");
        // Pag↓ da 0 per 100 px: le voci a H+48 e H+96 (a 48 e 96 dalla prima) ci stanno solo se ≤ 100.5 dalla prima
        CHECK(tablePageStep(st, ln, 0, 1, 100) == 2, "tablePageStep: %d", tablePageStep(st, ln, 0, 1, 100));
        // Il cursore su una voce si vede tutto con lo scorrimento giusto
        st.sel = 4;
        st.scrollTarget = st.scrollY = 0;
        tableEnsureVisible(st, ln);
        CHECK(tableCursorInView(st, ln, st.scrollTarget, true), "voce 4 in vista con scorrimento %g", st.scrollTarget);
        // Vista: la prima voce visibile con lo scorrimento a metà di G2
        st.scrollY = at2 + H + 2 * L;
        CHECK(tableFirstVisible(st, ln) == 4, "tableFirstVisible = %d", tableFirstVisible(st, ln));
    }
}

// --- 4. proprietà su stati a caso --------------------------------------------------------------------
// Uno stato con gruppi (o senza) e righe vuote: ogni gruppo ha k posti e ogni posto una voce con probabilità
// 60%; un gruppo chiuso ha 0 posti e 0 voci, uno senza voci è aperto
static void randomState(TableState& st, bool groups, int maxGroups) {
    std::vector<Group> gr;
    std::vector<uint32_t> slot;
    uint32_t pos = 0;
    int items = 0;
    int ng = groups ? 1 + (int)rnd((uint32_t)maxGroups) : 1;
    for (int g = 0; g < ng; g++) {
        bool closed = groups && rnd(4) == 0;
        uint32_t k = closed ? 0 : 1 + rnd(9);
        Group gp = makeGroup(items, 0, closed ? 1 + (int)rnd(5) : 0, closed);
        gp.slot0 = pos;
        gp.slots = k;
        for (uint32_t s = 0; s < k; s++)
            if (rnd(10) < 6) { slot.push_back(pos + s); gp.n++; items++; }
        if (!closed) gp.total = gp.n;
        pos += k;
        gr.push_back(gp);
    }
    makeState(st, items, groups ? gr : std::vector<Group>());
    setSlots(st, slot, pos);
}

static void testRandom() {
    for (int round = 0; round < 400; round++) {
        bool groups = round % 2 == 1;
        TableState st;
        randomState(st, groups, 5);
        if (st.slots == 0) continue;
        TableLines ln = makeLines(1, false, (float)(30 + rnd(300)));
        tableGroupsPlace(st, ln);
        float len = tableContentLen(st, ln), cell = ln.cellH;
        // tableSlotItem contro la mappa; i posti vuoti non hanno voce
        std::vector<int> itemAt(st.slots, -1);
        for (size_t vi = 0; vi < st.slot.size(); vi++) itemAt[st.slot[vi]] = (int)vi;
        for (uint32_t s = 0; s < st.slots; s++) CHECK(tableSlotItem(st, ln, (int)s) == itemAt[s], "round %d: tableSlotItem(%u)", round, s);
        CHECK(tableSlotItem(st, ln, (int)st.slots) == -1 && tableSlotItem(st, ln, -1) == -1, "round %d: fuori dai posti", round);
        // La voce più vicina a un posto contro il conto voce per voce (prompt 214): la distanza minima, e a pari
        // distanza la successiva, tranne quando nel gruppo del posto c'è solo la precedente
        for (int s = -2; s < (int)st.slots + 3; s++) {
            int want = -1, dist = 0;
            for (int vi = 0; vi < (int)st.slot.size(); vi++) {
                int d = std::abs((int)st.slot[vi] - s);
                if (want < 0 || d < dist) { want = vi; dist = d; }
                else if (d == dist) { // la seconda a pari distanza è la successiva
                    bool precedente = false;
                    for (const Group& g : st.groups)
                        if (s >= (int)g.slot0 && s < (int)(g.slot0 + g.slots))
                            precedente = want >= g.first && want < g.first + g.n && !(vi >= g.first && vi < g.first + g.n);
                    if (!precedente) want = vi;
                }
            }
            CHECK(tableSlotNearest(st, ln, s) == want, "round %d: tableSlotNearest(%d) = %d invece di %d", round, s,
                  tableSlotNearest(st, ln, s), want);
        }
        // La posizione di un posto è quella della sua voce
        for (size_t vi = 0; vi < st.slot.size(); vi++)
            CHECK(tableSlotAlong(st, ln, (int)st.slot[vi]) == tableItemAlong(st, ln, (int)vi), "round %d: tableSlotAlong del posto %u", round, st.slot[vi]);
        // I posti stanno uno dopo l'altro (anche le righe vuote), e dentro la lunghezza del contenuto
        for (uint32_t s = 0; s < st.slots; s++) {
            float a = tableSlotAlong(st, ln, (int)s);
            CHECK(a >= 0 && a + cell <= len + 0.01f, "round %d: il posto %u sta a %g, contenuto %g", round, s, a, len);
            if (s) CHECK(a >= tableSlotAlong(st, ln, (int)s - 1) + cell, "round %d: il posto %u si sovrappone", round, s);
        }
        // Un tratto: le voci e i posti stanno dove dice il conto voce per voce
        for (int k = 0; k < 40; k++) {
            // a1 non negativo: la linea di a1 è (int)(a1 / len), che sotto zero tronca verso 0 (come prima della mappa)
            float a0 = (float)((int)rnd((uint32_t)len + 80) - 40), a1 = std::max(0.0f, a0 + (float)rnd(200));
            int sf, sl, f, l;
            tableSlotsInSpan(st, ln, a0, a1, sf, sl);
            tableItemsInSpan(st, ln, a0, a1, f, l);
            int wantSf = (int)st.slots, wantSl = 0, wantF = (int)st.view.size(), wantL = 0;
            for (uint32_t s = 0; s < st.slots; s++) {
                float a = tableSlotAlong(st, ln, (int)s);
                if (a + cell > a0 && a <= a1) { wantSf = std::min(wantSf, (int)s); wantSl = std::max(wantSl, (int)s + 1); }
            }
            for (size_t vi = 0; vi < st.view.size(); vi++) {
                float a = tableItemAlong(st, ln, (int)vi);
                if (a + cell > a0 && a <= a1) { wantF = std::min(wantF, (int)vi); wantL = std::max(wantL, (int)vi + 1); }
            }
            if (wantSl == 0) { // nessun posto nel tratto: l'intervallo è vuoto, dove sta non conta
                CHECK(sf == sl, "round %d: tratto (%g, %g): posti [%d,%d) invece di nessuno", round, a0, a1, sf, sl);
            } else {
                CHECK(sf == wantSf && sl == wantSl, "round %d: tratto (%g, %g): posti [%d,%d) invece di [%d,%d)", round, a0, a1, sf, sl, wantSf, wantSl);
            }
            if (wantL == 0) {
                CHECK(f == l, "round %d: tratto (%g, %g): voci [%d,%d) invece di nessuna", round, a0, a1, f, l);
            } else {
                CHECK(f == wantF && l == wantL, "round %d: tratto (%g, %g): voci [%d,%d) invece di [%d,%d)", round, a0, a1, f, l, wantF, wantL);
            }
        }
        // Il cursore dopo tableEnsureVisible si vede tutto (la lista è più alta di una riga), a ogni scorrimento di prima
        for (int vi = 0; vi < (int)st.view.size(); vi++) {
            st.sel = vi;
            st.scrollTarget = st.scrollY = (float)rnd((uint32_t)len + 100);
            tableClampScroll(st, ln);
            tableEnsureVisible(st, ln);
            CHECK(tableCursorInView(st, ln, st.scrollTarget, true), "round %d: voce %d non si vede con scorrimento %g (voce a %g, lista %g)", round, vi,
                  st.scrollTarget, tableItemAlong(st, ln, vi), ln.listH);
            CHECK(st.scrollTarget >= 0 && st.scrollTarget <= tableMaxScroll(st, ln), "round %d: scorrimento fuori dai limiti", round);
        }
        // La tastiera conta voci vere: da ogni voce si arriva a un'altra voce, mai a una riga vuota (è un indice della vista)
        for (int vi = 0; vi < (int)st.view.size(); vi++)
            for (int dir = -1; dir <= 1; dir += 2) {
                int u = tableLineStep(st, ln, vi, dir);
                CHECK(u == -1 || (u >= 0 && u < (int)st.view.size() && (dir > 0 ? u > vi : u < vi)), "round %d: tableLineStep(%d, %d) = %d", round, vi, dir, u);
            }
    }
}
#endif // !SENZA_MAPPA

// --- 5. misura ---------------------------------------------------------------------------------------
static double nowUs() {
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1e6 / (double)f.QuadPart;
}
// La mediana di 20 giri (µs) di fn
template <class F2> static double median(F2 fn) {
    double v[20];
    for (int i = 0; i < 20; i++) { double t = nowUs(); fn(); v[i] = nowUs() - t; }
    std::sort(v, v + 20);
    return (v[9] + v[10]) / 2;
}
static volatile float g_sink;

static void measure() {
    const int N = 100000;
    TableLines ln = makeLines(1, false, 1000);
    TableState plain, grouped;
    makeState(plain, N, {});
    // 2000 gruppi da 50 voci
    std::vector<Group> gr;
    for (int g = 0; g < 2000; g++) gr.push_back(makeGroup(g * 50, 50, 50, false));
    makeState(grouped, N, gr);
    tableGroupsPlace(grouped, ln);
    printf("misura su %d voci, mediana di 20 giri (ns per chiamata):\n", N);
    auto along = [&](const TableState& st) {
        float sum = 0;
        for (int vi = 0; vi < N; vi++) sum += tableItemAlong(st, ln, vi);
        g_sink = sum;
    };
    auto span = [&](const TableState& st) {
        int f, l, sum = 0;
        for (int k = 0; k < N; k++) { tableItemsInSpan(st, ln, (float)(k % 24000), (float)(k % 24000) + 1000, f, l); sum += f + l; }
        g_sink = (float)sum;
    };
    auto page = [&](const TableState& st) {
        int sum = 0;
        for (int vi = 0; vi < N; vi += 10) sum += tablePageStep(st, ln, vi, 1, 1000);
        g_sink = (float)sum;
    };
    printf("  senza mappa, senza gruppi:  tableItemAlong %6.2f   tableItemsInSpan %6.2f   tablePageStep %6.1f\n",
           median([&] { along(plain); }) * 1000 / N, median([&] { span(plain); }) * 1000 / N, median([&] { page(plain); }) * 1000 / (N / 10));
    printf("  senza mappa, 2000 gruppi:   tableItemAlong %6.2f   tableItemsInSpan %6.2f   tablePageStep %6.1f\n",
           median([&] { along(grouped); }) * 1000 / N, median([&] { span(grouped); }) * 1000 / N, median([&] { page(grouped); }) * 1000 / (N / 10));
#if !SENZA_MAPPA
    // La stessa vista con una mappa a righe vuote: un posto ogni quattro vuoto
    auto withGaps = [&](TableState st) {
        uint32_t pos = 0;
        for (int vi = 0; vi < N; vi++) {
            if (vi % 4 == 0) pos++;
            st.slot.push_back(pos++);
        }
        st.slots = pos;
        return st;
    };
    TableState gp = withGaps(plain), gg = grouped;
    {
        uint32_t pos = 0;
        for (int g = 0; g < 2000; g++) {
            gg.groups[g].slot0 = pos;
            for (int k = 0; k < 50; k++) { if (k % 4 == 0) pos++; gg.slot.push_back(pos++); }
            gg.groups[g].slots = pos - gg.groups[g].slot0;
        }
        gg.slots = pos;
        tableGroupsPlace(gg, ln);
    }
    // Una prova di coerenza della mappa che si misura
    CHECK(tableSlotItem(gp, ln, (int)gp.slot[777]) == 777 && tableSlotItem(gg, ln, (int)gg.slot[77777]) == 77777, "mappa di misura");
    auto slotItem = [&](const TableState& st) {
        int sum = 0;
        for (uint32_t s = 0; s < st.slots; s++) sum += tableSlotItem(st, ln, (int)s);
        g_sink = (float)sum;
    };
    auto slotSpan = [&](const TableState& st) {
        int f, l, sum = 0;
        for (int k = 0; k < N; k++) { tableSlotsInSpan(st, ln, (float)(k % 24000), (float)(k % 24000) + 1000, f, l); sum += f + l; }
        g_sink = (float)sum;
    };
    auto slotAlong = [&](const TableState& st) {
        float sum = 0;
        for (uint32_t s = 0; s < st.slots; s++) sum += tableSlotAlong(st, ln, (int)s);
        g_sink = sum;
    };
    printf("  con mappa, senza gruppi:    tableItemAlong %6.2f   tableItemsInSpan %6.2f   tablePageStep %6.1f\n",
           median([&] { along(gp); }) * 1000 / N, median([&] { span(gp); }) * 1000 / N, median([&] { page(gp); }) * 1000 / (N / 10));
    printf("  con mappa, 2000 gruppi:     tableItemAlong %6.2f   tableItemsInSpan %6.2f   tablePageStep %6.1f\n",
           median([&] { along(gg); }) * 1000 / N, median([&] { span(gg); }) * 1000 / N, median([&] { page(gg); }) * 1000 / (N / 10));
    printf("  tableSlotItem (per posto):  senza gruppi %6.2f   2000 gruppi %6.2f\n", median([&] { slotItem(gp); }) * 1000 / gp.slots, median([&] { slotItem(gg); }) * 1000 / gg.slots);
    printf("  tableSlotsInSpan:           senza gruppi %6.2f   2000 gruppi %6.2f\n", median([&] { slotSpan(gp); }) * 1000 / N, median([&] { slotSpan(gg); }) * 1000 / N);
    printf("  tableSlotAlong (per posto): senza gruppi %6.2f   2000 gruppi %6.2f\n", median([&] { slotAlong(gp); }) * 1000 / gp.slots, median([&] { slotAlong(gg); }) * 1000 / gg.slots);
    auto slotNearest = [&](const TableState& st) {
        int sum = 0;
        for (uint32_t s = 0; s < st.slots; s++) sum += tableSlotNearest(st, ln, (int)s);
        g_sink = (float)sum;
    };
    printf("  tableSlotNearest (per posto): senza gruppi %6.2f   2000 gruppi %6.2f\n", median([&] { slotNearest(gp); }) * 1000 / gp.slots, median([&] { slotNearest(gg); }) * 1000 / gg.slots);
#endif
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    t_ui = new UiState();
    UI.scale = 1.0f;
    UI.rowH = 24;
    UI.sbW = 10;
    bool misura = argc > 1 && !strcmp(argv[1], "misura");
#if !SENZA_MAPPA
    testIdentity();
    testIgnored();
    testIncoherent();
    testHandMade();
    testRandom();
    printf("%d controlli, %d non passati\n", g_checks, g_fail);
#else
    printf("(PROVA_PRIMA: senza mappa nel codice, solo la misura)\n");
    misura = true;
#endif
    if (misura) measure();
    printf(g_fail ? "FALLITA\n" : "ok\n");
    return g_fail ? 1 : 0;
}
