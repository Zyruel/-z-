// [z]t — la barra laterale (DESIGN §3), fatta con il componente del motore (core/sidebar.cpp): in alto le
// parti di [z]t come voci con il conteggio (per ora solo Processi, la corrente), in fondo i totali del
// sistema con la barra d'uso (letti in totali.cpp). Qui il contenuto, l'hit test e il disegno; lo stato,
// la superficie, il bordo e la rotellina sono del motore.

// Il bordo della barra nel gesto dei bordi del motore (ProcEdges, input.cpp): dopo tutte le colonne
static const int EDGE_SIDE = TABLE_COLS;
// I totali, dall'alto: l'indice è quello del tooltip (TIP_TOTAL)
enum { TOT_CPU, TOT_MEM, TOT_IO, TOT_NET, TOT_COUNT };
static const wchar_t* const kTotNames[TOT_COUNT] = { L"CPU", L"Memoria", L"I/O", L"Rete" };

// Lo spazio che la tabella vuole a destra della barra (sidebarMaxW): il suo minimo (tableMinW) e il
// pannello di dettaglio, già messo da detailPlace
static float sideKeep() { return tableMinW() + A.detW; }

// Dove comincia il blocco dei totali, dall'inizio del contenuto: in fondo alla barra, ma mai sopra le voci
// (con la finestra bassa vanno sotto, e la barra scorre). Le voci sono una: Processi
static float sideTotalsY() {
    const Sidebar& s = UI.sidebar;
    float items = s.itemH, block = s.itemH * TOT_COUNT;
    return std::max(items + px(ui::GAP_L), (s.bottom - s.top) - block - px(ui::GAP_M));
}
static float sideContentH() { return sideTotalsY() + UI.sidebar.itemH * TOT_COUNT + px(ui::GAP_M); }

// Il totale sotto il punto (TOT_*), -1 nessuno: solo per il tooltip, non si clicca finché Prestazioni (077)
// non c'è (Deciso con Zyruel il 12/12/2026)
static int sideTotalAt(int x, int y) {
    if (!sidebarIn(x, y) || statsCovers(x, y) || sidebarEdgeAt(x, y)) return -1;
    float y0 = sidebarContentY() + sideTotalsY();
    int i = (int)floorf(((float)y - y0) / UI.sidebar.itemH);
    return (float)y >= y0 && i >= 0 && i < TOT_COUNT ? i : -1;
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
    if (UI.sidebar.w <= 0) return;
    SidebarPen pen = sidebarDrawBegin(dt, A.colDrag == EDGE_SIDE);
    // Le voci di [z]t non hanno un'icona della shell: il nome comincia al margine (indent toglie lo spazio
    // dell'icona che il motore lascia)
    float noIcon = -((float)I.size + px(ui::GAP_M));
    SidebarRow r;
    r.indent = noIcon;
    r.current = true; // la parte che si vede: per ora l'unica
    if (A.loaded) r.rightText = withThousands((uint64_t)A.procLive);
    sidebarRow(pen, r, L"Processi");
    pen.y = sidebarContentY() + sideTotalsY();
    for (int i = 0; i < TOT_COUNT; i++) {
        SidebarRow t;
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
        tipRow(L"", L"Tutti i processori, la somma dei processi");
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
}
