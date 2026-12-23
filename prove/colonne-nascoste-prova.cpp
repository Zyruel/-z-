// Le colonne di Dettagli nascoste per spazio (prompt 188), con il codice vero di [z]f e senza finestra:
// a tante larghezze, scale, scelte del menu, filtri e tipi di lista (cartella con e senza collegamenti,
// Questo PC, anteprima a destra) controlla
//   - che senza filtri restino le colonne di prima: cedono in ordine di kColYield, ognuna al minimo;
//   - che una colonna con un filtro ceda solo quando non ce ne sono altre da nascondere;
//   - che il menu delle colonne dica «non ci sta» sulle sole voci che, spuntate, non si vedrebbero per lo
//     spazio (non su quelle che [z]f non mostra a nessuna larghezza) e che il menu sia largo giusto.
// L'atteso è calcolato qui, non dal codice che si prova (wanted, expected); il programma chiama solo
// nomi che c'erano anche prima, per confrontare le due versioni.
// Scrive i casi contati, i primi falliti e esce con 1 se qualcuno non passa.
//
// Compilare ed eseguire (da Bash, nella cartella del progetto; il registro va accanto all'exe):
//   cmd //c '.\build.bat prova prove\colonne-nascoste-prova.cpp'
//   mkdir -p build/misura && cp build/colonne-nascoste-prova.exe build/misura/ && build/misura/colonne-nascoste-prova.exe

#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>

static Listing g_lnk, g_plain, g_drivesLnk, g_drives;

static void fakeListings() {
    for (Listing* l : { &g_lnk, &g_plain, &g_drivesLnk, &g_drives }) {
        l->isDrives = l == &g_drivesLnk || l == &g_drives;
        const wchar_t* name = l->isDrives ? L"C:\\" : L"nota.lnk";
        addEntry(l, name, (uint32_t)wcslen(name), l->isDrives ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE,
                 l->isDrives ? DRIVE_FIXED : 10, 0);
        buildKeys(l);
        buildLower(l);
        if (l == &g_lnk || l == &g_drivesLnk) {
            l->lnk.push_back(0);
            LinkTarget t;
            t.known = true;
            l->lnkTo.push_back(t);
        }
    }
}

// Il testo si misura senza GPU (come in tabella-misura.cpp): le larghezze dei caratteri nella cache dei
// glifi da GDI, così textWidth non rasterizza
static void textReady() {
    F.dc = CreateCompatibleDC(nullptr);
    F.font = CreateFontW(-(int)lroundf(F.px * UI.scale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    SelectObject(F.dc, F.font);
    fontMetrics(F.lineH, F.ascent, F.xh);
    for (uint32_t cp = 0x20; cp < 0x3000; cp++) {
        wchar_t s = (wchar_t)cp;
        SIZE sz = {};
        GetTextExtentPoint32W(F.dc, &s, 1, &sz);
        Glyph g = {};
        g.adv = (int16_t)sz.cx;
        if (cp < 128) { F.ascii[cp] = g; F.has[cp] = true; }
        else F.map[cp] = g;
    }
}

// La geometria di una lista larga w (dalla x 200), come la fa paneLayout
static void layoutAt(float w, bool noDate) {
    A.rowH = rowHeightNow();
    A.headH = A.rowH;
    A.sbW = px(ui::SCROLL_W);
    A.padX = px(ui::PAD_X);
    A.bodyY = 100;
    A.listX = A.paneX = 200;
    A.listR = 200 + w;
    A.paneW = w;
    A.listTop = A.bodyY + A.headH;
    A.listH = 800;
    layoutItems(noDate, LayoutKeep{ false, A.perLine, 0, 0 });
}
static uint32_t shownMask() {
    uint32_t m = 0;
    for (int c = 1; c < COL_COUNT; c++) if (A.colWd[c] > 0) m |= 1u << c;
    return m;
}
// La colonna c che [z]f mostrerebbe con lo spazio che vuole, spuntate quelle di on (DESIGN §7): Questo PC
// ha Tipo sempre e Destinazione con un percorso di rete; lo Stato non è mai una colonna della lista;
// l'anteprima a destra ha solo Dimensione; Destinazione c'è con almeno un collegamento
static bool wanted(int c, bool noDate, uint32_t on) {
    bool picked = (on >> c & 1) != 0, links = !A.cur->lnk.empty();
    if (A.cur->isDrives) return c == COL_TYPE || (c == COL_LINK && picked && links);
    if (c == COL_STATE || !picked) return false;
    if (noDate) return c == COL_SIZE;
    return c != COL_LINK || links;
}
// Le colonne che si devono vedere: quelle volute, meno quelle che non stanno al minimo, nell'ordine di
// kColYield, prima quelle senza filtro
static uint32_t expected(bool noDate, uint32_t filtered) {
    uint32_t m = 0;
    int n = 0;
    if (A.zoom == ZOOM_DETAILS)
        for (int c = 1; c < COL_COUNT; c++) if (wanted(c, noDate, A.colOn)) { m |= 1u << c; n++; }
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < COL_COUNT - 1 && n * px(ui::COL_MIN) > colRoom(); i++) {
            int c = kColYield[i];
            if ((m >> c & 1) && (pass || !(filtered >> c & 1))) { m &= ~(1u << c); n--; }
        }
    return m;
}
static std::string names(uint32_t m) {
    static const char* const s[COL_COUNT] = { "nome", "data", "dim", "dest", "tipo", "creaz", "attr", "stato" };
    std::string r;
    for (int c = 1; c < COL_COUNT; c++) if (m >> c & 1) r += std::string(r.empty() ? "" : "+") + s[c];
    return r.empty() ? "-" : r;
}

static int g_cases, g_fails, g_noFltFails, g_menus, g_menuFails;

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    fakeListings();
    winStateNew();
    textReady();
    G.w = 2560;
    G.h = 1400;
    A.zoom = ZOOM_DETAILS;

    const uint32_t all = (1u << COL_COUNT) - 2, def = A.colOn;
    const uint32_t ons[] = { all, def, 1u << COL_DATE | 1u << COL_SIZE | 1u << COL_TYPE, 1u << COL_LINK | 1u << COL_ATTR };
    const uint32_t flts[] = { 0, 1u << COL_ATTR, 1u << COL_CTIME, 1u << COL_TYPE, 1u << COL_DATE, 1u << COL_SIZE,
                              1u << COL_ATTR | 1u << COL_DATE, 1u << COL_TYPE | 1u << COL_CTIME | 1u << COL_SIZE,
                              1u << COL_DATE | 1u << COL_SIZE | 1u << COL_TYPE | 1u << COL_CTIME | 1u << COL_ATTR };
    Listing* const lists[] = { &g_lnk, &g_plain, &g_drivesLnk, &g_drives };
    static const char* const listName[] = { "cartella con collegamenti", "cartella", "Questo PC con un percorso di rete", "Questo PC" };

    for (float sc : { 1.0f, 1.75f })
        for (int li = 0; li < 4; li++)
            for (int nd = 0; nd < 2; nd++)       // 1: anteprima a destra
                for (uint32_t on : ons)
                    for (uint32_t flt : flts) {
                        A.scale = sc;
                        A.cur = lists[li];
                        A.colOn = on;
                        A.colFilter.clear();
                        // Un filtro sta solo su una colonna che si può vedere: spuntata (nasconderla dal menu
                        // lo toglie) o, in Questo PC, Tipo, che c'è anche non spuntato
                        uint32_t fon = flt & (on | (A.cur->isDrives ? 1u << COL_TYPE : 0));
                        for (int c = 1; c < COL_COUNT; c++)
                            if (fon >> c & 1) tableFilterFlip(A.colFilter, c, TableValue{ 1, L"" });
                        for (float w = 160; w <= 1400; w += 4) {
                            layoutAt(w * sc, nd != 0);
                            uint32_t want = expected(nd != 0, fon), got = shownMask();
                            g_cases++;
                            if (got != want && !fon) g_noFltFails++;
                            if (got != want && g_fails++ < 8)
                                printf("  colonne: %s%s, scala %.2f, larga %.0f, filtri %s: attese %s, si vedono %s\n",
                                       listName[li], nd ? ", anteprima" : "", sc, w, names(fon).c_str(), names(want).c_str(), names(got).c_str());
                            // Il menu, a meno larghezze e solo sulla lista: l'anteprima non ha un'intestazione
                            if (nd || (int)w % 40) continue;
                            // Che cosa direbbe il menu: la voce c, spuntata (o da spuntare), non si vede per lo spazio
                            uint32_t note = 0;
                            for (int c = 1; c < COL_COUNT; c++) {
                                A.colOn = on | 1u << c;
                                if (wanted(c, false, A.colOn) && !(expected(false, fon) >> c & 1)) note |= 1u << c;
                                A.colOn = on;
                            }
                            menuOpenHeader(400, 120); // sulla disposizione fatta qui sopra
                            uint32_t said = 0;
                            bool stateOn = false;
                            for (const MenuItem& it : A.menu.items) {
                                if (it.id < M_COLUMN || it.id >= M_COLUMN_END) continue;
                                int c = it.id - M_COLUMN;
                                if (it.keys && *it.keys) said |= 1u << c;
                                if (c == COL_STATE) stateOn = it.enabled;
                            }
                            float w0 = A.menu.w;
                            menuPlace(400, 120, false, 0);
                            g_menus++;
                            if ((said != note || w0 != A.menu.w || stateOn) && g_menuFails++ < 8)
                                printf("  menu: %s, scala %.2f, largo %.0f, filtri %s: «non ci sta» atteso %s, detto %s, largo %.0f (giusto %.0f)\n",
                                       listName[li], sc, w, names(fon).c_str(), names(note).c_str(), names(said).c_str(), w0, A.menu.w);
                            A.menu.open = false;
                        }
                    }

    // In Elenco e Icone le colonne sono etichette per ordinare: nessuna voce dice «non ci sta»
    A.scale = 1;
    A.cur = &g_lnk;
    A.colOn = all;
    A.colFilter.clear();
    for (int z : { ZOOM_LIST, ZOOM_ICONS }) {
        A.zoom = z;
        layoutAt(200, false);
        menuOpenHeader(400, 120);
        uint32_t said = 0;
        for (const MenuItem& it : A.menu.items)
            if (it.id >= M_COLUMN && it.id < M_COLUMN_END && it.keys && *it.keys) said |= 1u << (it.id - M_COLUMN);
        g_menus++;
        if (said && g_menuFails++ < 8) printf("  menu fuori da Dettagli (vista %d): «non ci sta» su %s\n", z, names(said).c_str());
        A.menu.open = false;
    }

    printf("colonne: %d casi, %d falliti (%d senza filtri); menu: %d aperture, %d fallite\n", g_cases, g_fails, g_noFltFails, g_menus, g_menuFails);
    ExitProcess(g_fails || g_menuFails ? 1 : 0); // senza distruttori (come tabella-misura.cpp)
}
