// [z]t — la barra laterale (DESIGN §3), fatta con il componente del motore (core/sidebar.cpp): in alto le
// parti di [z]t come voci con il conteggio, in fondo i totali del sistema con la barra d'uso (letti in
// totali.cpp), che con un clic portano al loro grafico in Prestazioni. Qui il contenuto, l'hit test e il disegno; lo stato,
// la superficie, il bordo e la rotellina sono del motore.

// Il bordo della barra nel gesto dei bordi del motore (ProcEdges, input.cpp): dopo tutte le colonne
static const int EDGE_SIDE = TABLE_COLS;
// I totali, dall'alto: l'indice è quello del tooltip (TIP_TOTAL), e lo stesso ordine dei grafici di Prestazioni
// (PG_CPU…PG_NET, perfFocus)
enum { TOT_CPU, TOT_MEM, TOT_IO, TOT_NET, TOT_COUNT };
static const wchar_t* const kTotNames[TOT_COUNT] = { L"CPU", L"Memoria", L"I/O", L"Rete" };

// Lo spazio che la tabella vuole a destra della barra (sidebarMaxW): il suo minimo (tableMinW) e il
// pannello di dettaglio, già messo da detailPlace
static float sideKeep() { return tableMinW() + A.detW; }

// Le voci delle parti, dall'alto (DESIGN §3): una per parte, nell'ordine di PART_*
static const wchar_t* const kPartNames[PART_COUNT] = { L"Processi", L"Servizi", L"App di avvio", L"Prestazioni" };

// Dove comincia il blocco dei totali, dall'inizio del contenuto: in fondo alla barra, ma mai sopra le voci
// (con la finestra bassa vanno sotto, e la barra scorre)
static float sideTotalsY() {
    const Sidebar& s = UI.sidebar;
    float items = s.itemH * PART_COUNT, block = s.itemH * TOT_COUNT;
    return std::max(items + px(ui::GAP_L), (s.listBottom - s.top) - block - px(ui::GAP_M)); // sopra la barra di ⚙
}
static float sideContentH() { return sideTotalsY() + UI.sidebar.itemH * TOT_COUNT + px(ui::GAP_M); }

// La voce della parte sotto il punto (PART_*), -1 nessuna: un clic la mostra (partShow)
static int sidePartAt(int x, int y) {
    if (!sidebarIn(x, y) || statsCovers(x, y) || sidebarEdgeAt(x, y)) return -1;
    float y0 = sidebarContentY();
    int i = (int)floorf(((float)y - y0) / UI.sidebar.itemH);
    return (float)y >= y0 && i >= 0 && i < PART_COUNT ? i : -1;
}

// Il totale sotto il punto (TOT_*), -1 nessuno: il tooltip, e un clic porta al suo grafico in Prestazioni
// (perfFocus, DESIGN §3)
static int sideTotalAt(int x, int y) {
    if (!sidebarIn(x, y) || statsCovers(x, y) || sidebarEdgeAt(x, y)) return -1;
    float y0 = sidebarContentY() + sideTotalsY();
    int i = (int)floorf(((float)y - y0) / UI.sidebar.itemH);
    return (float)y >= y0 && i >= 0 && i < TOT_COUNT ? i : -1;
}

// La voce sotto il punto per l'hover: le parti con il loro indice, i totali dopo (PART_COUNT + TOT_*)
static int sideHoverAt(int x, int y) {
    if (int p = sidePartAt(x, y); p >= 0) return p;
    int t = sideTotalAt(x, y);
    return t >= 0 ? PART_COUNT + t : -1;
}

// I testi a destra dei totali, come nella tabella (fmtIo); vuoti finché non c'è una seconda lettura
static std::wstring sideTotalText(int i) {
    const SysTotals& t = A.tot;
    wchar_t buf[48];
    int n = 0;
    switch (i) {
    case TOT_CPU:
        if (t.cpu >= 0) n = _snwprintf(buf, 47, L"%.0f%%", t.cpu);
        break;
    case TOT_MEM:
        if (t.memTotal) {
            double u = (double)t.memUsed / 1073741824.0, tot = (double)t.memTotal / 1073741824.0;
            if (tot >= ui::MEM_GB_DEC) { n = _snwprintf(buf, 47, L"%.0f/%.0f GB", u, tot); break; }
            wchar_t a[32], b[32]; // poca memoria: con un decimale (con la virgola, procTenths)
            procTenths(u, L"", a);
            procTenths(tot, L" GB", b);
            return std::wstring(a) + L"/" + b;
        }
        break;
    case TOT_IO:
    case TOT_NET: {
        double v = i == TOT_IO ? t.ioBps : t.netBps;
        if (v >= 0) { n = fmtIo(v, buf); if (!n) n = _snwprintf(buf, 47, L"0 KB/s"); }
        break;
    }
    }
    return n > 0 ? std::wstring(buf, (size_t)n) : std::wstring();
}
// La barra d'uso: CPU sul 100%, memoria sul totale, I/O sul tempo attivo del disco, rete sulla velocità
// del collegamento (Deciso con Zyruel il 12/12/2026); 0 finché non c'è il valore
static float sideTotalUse(int i) {
    const SysTotals& t = A.tot;
    switch (i) {
    case TOT_CPU: return t.cpu >= 0 ? t.cpu / 100.0f : 0;
    case TOT_MEM: return t.memTotal ? (float)((double)t.memUsed / (double)t.memTotal) : 0;
    case TOT_IO: return std::max(0.0f, t.ioActive);
    case TOT_NET: return std::max(0.0f, t.netUse);
    }
    return 0;
}

static void drawSidebar(double dt) {
    if (!UI.sidebar.visible) return; // chiusa: resta la banda, che disegna sidebarFootDraw (render.cpp)
    SidebarPen pen = sidebarDrawBegin(dt, A.colDrag == EDGE_SIDE);
    // Le voci di [z]t non hanno un'icona della shell: il nome comincia al margine (indent toglie lo spazio
    // dell'icona che il motore lascia)
    float noIcon = -((float)I.size + px(ui::GAP_M));
    for (int p = 0; p < PART_COUNT; p++) {
        SidebarRow r;
        r.id = p; // l'hover (sidebarHoverSet, input.cpp)
        r.indent = noIcon;
        r.current = p == A.part;
        // Il conteggio: i processi che ci sono, i servizi avviati, le app di avvio accese
        if (p == PART_PROCS && A.loaded && !A.listOld) r.rightText = withThousands((uint64_t)A.procLive);
        if (p == PART_SVC && A.svcLoaded) r.rightText = withThousands((uint64_t)A.svcLive);
        if (p == PART_RUN && A.runLoaded) r.rightText = withThousands((uint64_t)A.runLive);
        sidebarRow(pen, r, kPartNames[p]);
    }
    pen.y = sidebarContentY() + sideTotalsY();
    for (int i = 0; i < TOT_COUNT; i++) {
        SidebarRow t;
        t.id = PART_COUNT + i; // l'hover, dopo le parti (sideHoverAt)
        t.indent = noIcon;
        t.rightText = sideTotalText(i);
        t.used = sideTotalUse(i);
        sidebarRow(pen, t, kTotNames[i]);
    }
}

// Il tooltip del bordo: come quello del pannello di dettaglio, con la scorciatoia che nasconde la barra
// ([z]t non ha un pulsante per farlo: qui si scopre)
static void sideEdgeTip() {
    T.rows.clear();
    T.title = L"Larghezza della barra laterale";
    tipRow(L"", L"Trascina per cambiarla; doppio clic: quella predefinita");
    tipRow(L"Nascondi", shortcutsOf(CMD_SIDEBAR));
}

// Il tooltip di un totale: che cosa conta e su che cosa si misura la barra
static void sideTotalTip(int i) {
    const SysTotals& t = A.tot;
    wchar_t b[64], c[32];
    T.rows.clear();
    T.title = kTotNames[i];
    switch (i) {
    case TOT_CPU:
        tipRow(L"", L"Tutti i processori, con i processi già finiti");
        break;
    case TOT_MEM:
        if (t.memTotal) {
            procTenths((double)t.memUsed / 1073741824.0, L" GB di ", b);
            procTenths((double)t.memTotal / 1073741824.0, L" GB", c);
            tipRow(L"In uso", std::wstring(b) + c);
        }
        break;
    case TOT_IO:
        tipRow(L"", L"Letture e scritture dei dischi fisici");
        if (t.ioActive >= 0) {
            _snwprintf(b, 63, L"%.0f%% (il disco più occupato)", t.ioActive * 100.0f);
            b[63] = 0;
            tipRow(L"Tempo attivo", b);
        }
        break;
    case TOT_NET:
        tipRow(L"", L"Ricevuti e inviati dalle schede collegate");
        if (t.netUse >= 0) {
            procTenths(t.netUse * 100.0, L"%", b);
            tipRow(L"Uso del collegamento", b);
        }
        break;
    }
    tipRow(L"", L"Clic: Prestazioni");
}

// --- il pannellino di ⚙ (DESIGN §3): la riga della versione del motore (core/update.cpp) sopra ⚙ -----
// ⚙ lo apre e lo richiude; si chiude con Esc, un clic fuori (che non fa altro) o perdendo il fuoco
static void updPanelClose() {
    if (!A.updOpen) return;
    A.updOpen = false;
    A.updHot = UPD_HIT_NONE;
    UI.dirty = true;
}
static void updPanelToggle() {
    if (A.updOpen) { updPanelClose(); return; }
    actCancel();
    tipHide();
    A.updOpen = true;
    A.updAt = nowMs();
    A.updHot = UPD_HIT_NONE;
    A.updFade = HoverFade();
    UI.dirty = true;
}
static bool updPanelIn(int x, int y) { return A.updOpen && x >= A.updX && x < A.updX + A.updW && y >= A.updY && y < A.updY + A.updH; }
static void updPanelMove(int x, int y) {
    int hot = updPanelIn(x, y) ? updRowAt(A.updRow, x, y) : UPD_HIT_NONE;
    if (hot != A.updHot) { A.updHot = hot; UI.dirty = true; }
}
static void updPanelClick(int x, int y) {
    int at = updRowAt(A.updRow, x, y);
    if (at == UPD_HIT_VERSION) updOpenRelease();
    else if (at == UPD_HIT_ACTION) updClick();
}
static void drawUpdPanel(double dt) {
    if (!A.updOpen) return;
    hoverFadeUpdate(A.updFade, A.updHot == UPD_HIT_NONE ? -1 : A.updHot, dt);
    PanelEnter e = panelEnter(A.updAt, ui::DUR_MENU);
    float pad = px(ui::GAP_M), rowH = UI.rowH;
    float ox = 0, oy = 0, ow = 0, oh = 0;
    sidebarOptionsRect(ox, oy, ow, oh);
    float x = px(ui::GAP_XS), h = rowH + px(ui::GAP_XS) * 2, y = oy - h - px(ui::GAP_XS) - e.dy;
    // La riga senza limite di testo: il pannello è largo quanto lei
    UpdRow r = updRowLayout(x + pad, y + px(ui::GAP_XS), rowH, (float)G.w);
    float w = r.ix + r.iw + pad - x;
    drawPanel(x, y, w, h, px(ui::R_M), e.k);
    auto hov = [&](float hx, float hw, int id) {
        float a = hoverAlpha(A.updFade, id);
        if (a > 0 && hw > 0) rrect(hx, r.iy, hw, rowH, px(ui::R_S), fadeA(C_HOVER_PANEL, a * e.k));
    };
    hov(r.thx, r.thw, UPD_HIT_VERSION);
    hov(r.ihx, r.ihw, UPD_HIT_ACTION);
    updRowDraw(r, e.k);
    A.updRow = r;
    A.updX = x;
    A.updY = y;
    A.updW = w;
    A.updH = h;
}
