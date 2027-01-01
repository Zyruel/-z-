// [z]t — Prestazioni (DESIGN §7): i grafici degli ultimi 60 secondi di CPU (anche per processore),
// memoria, I/O dei dischi, rete e GPU, con il grafico del motore (core/graph.cpp). Le letture sono in
// totali.cpp, sul thread della lettura dei processi; qui la storia di ogni grafico, riempita nella presa
// (onProcs) con un campione al secondo, il costo delle letture per F12 e il registro, e la pagina: la
// griglia dei grafici al posto della tabella, lo scorrimento, "Per processore", i tooltip e il menu.

// I campioni nuovi di ogni grafico (slots, histSlots), dai totali t di una lettura. Un valore che la lettura non ha
// è un vuoto (histPut): il grafico non inventa valori (DESIGN comune §7). covers: i valori valgono per tutto il tempo
// passato, se no solo per l'ultimo campione
static void perfPush(const SysTotals& t, int slots, bool covers) {
    Perf& f = A.perf;
    if (!f.cpu.n) {
        graphInit(f.cpu, ui::HIST_N, 1);
        graphInit(f.mem, ui::HIST_N, 1);
        graphInit(f.io, ui::HIST_N, 2);  // lettura (area) e scrittura (linea)
        graphInit(f.net, ui::HIST_N, 2); // ricezione (area) e invio (linea)
    }
    if (t.memTotal) f.memTop = (float)t.memTotal;
    histPut(f.cpu, slots, t.cpu >= 0, covers, t.cpu);
    histPut(f.mem, slots, t.memTotal != 0, covers, (float)t.memUsed);
    histPut(f.io, slots, t.ioRead >= 0, covers, (float)t.ioRead, (float)t.ioWrite);
    histPut(f.net, slots, t.netIn >= 0, covers, (float)t.netIn, (float)t.netOut);
    // I processori non cambiano mentre [z]t gira (quasi mai: un processore aggiunto a caldo); se il
    // numero cambia, i grafici ricominciano
    bool each = !t.cpuEach.empty();
    if (each && f.cpus.size() != t.cpuEach.size()) {
        f.cpus.assign(t.cpuEach.size(), GraphHist());
        for (GraphHist& g : f.cpus) graphInit(g, ui::HIST_N, 1);
    }
    for (size_t i = 0; i < f.cpus.size(); i++) histPut(f.cpus[i], slots, each && t.cpuEach[i] >= 0, covers, each ? t.cpuEach[i] : 0);
    if (!t.gpuRead) for (PerfGpu& g : f.gpus) histPut(g.g, slots, false, false, 0);
    if (t.gpuRead) {
        // Un grafico per scheda, nell'ordine dei totali: una scheda nuova parte vuota, una che non c'è
        // più perde il suo
        std::vector<PerfGpu> next;
        next.reserve(t.gpus.size());
        for (const GpuTotal& g : t.gpus) {
            auto it = std::find_if(f.gpus.begin(), f.gpus.end(), [&](const PerfGpu& p) { return p.luid == g.luid; });
            if (it != f.gpus.end()) next.push_back(std::move(*it));
            else {
                next.emplace_back();
                next.back().luid = g.luid;
                graphInit(next.back().g, ui::HIST_N, 1);
            }
            histPut(next.back().g, slots, true, covers, g.use);
        }
        f.gpus.swap(next);
    }
    // Il grafico si è spostato sotto il mouse fermo (DESIGN comune §7): mentre cresce da destra un campione
    // può arrivare dove prima non c'era niente, e il tooltip che si vede ha un altro valore (non durante un
    // gesto o col menu aperto, come WM_MOUSEMOVE)
    if (A.part != PART_PERF) return;
    if (A.mx >= 0 && !appBusy() && !UI.menu.open) { perfHoverAt(A.mx, A.my); tipMouseMove(A.mx, A.my); }
    if (T.visible && T.kind == TIP_PERF) tipShow();
}

// La prima apertura della parte: da qui il thread legge anche CPU per processore e GPU (pdh.dll si carica al
// prossimo giro, sul thread), e continua anche uscendo dalla parte, così tornando i grafici sono pieni
static void perfWant() {
    if (A.perf.wanted) return;
    A.perf.wanted = true;
    InterlockedExchange(&g_sysPerf, 1);
}

// --- la pagina (DESIGN §7) --------------------------------------------------------------------------------
// I grafici, nell'ordine della pagina: CPU, Memoria, I/O, Rete, poi uno per scheda video (PG_GPU + scheda) e,
// sotto la riga della CPU, i grafici per processore (PG_EACH + processore). Il tooltip ha il grafico e il
// campione in un numero solo (perfTipIndex)
enum { PG_CPU, PG_MEM, PG_IO, PG_NET, PG_GPU, PG_EACH = 128 };
static_assert(PG_CPU == TOT_CPU && PG_MEM == TOT_MEM && PG_IO == TOT_IO && PG_NET == TOT_NET && PG_GPU == TOT_COUNT,
              "i primi grafici sono i totali della barra laterale, nello stesso ordine: i nomi (kTotNames) e perfFocus");
// I nomi delle serie nel tooltip
static const wchar_t* const* perfSeries(int id) {
    switch (id) {
    case PG_MEM: return kSeriesMem;
    case PG_IO: return kSeriesIo;
    case PG_NET: return kSeriesNet;
    }
    return kSeriesUse; // CPU, processori, GPU
}
static int perfTipIndex(int id, int age) { return id << 8 | age; } // age < HIST_N < 256

// La storia del grafico id; nullptr se non c'è (una scheda sparita, i processori prima della prima lettura)
static const GraphHist* perfHist(int id) {
    const Perf& f = A.perf;
    switch (id) {
    case PG_CPU: return &f.cpu;
    case PG_MEM: return &f.mem;
    case PG_IO: return &f.io;
    case PG_NET: return &f.net;
    }
    if (id >= PG_EACH) return id - PG_EACH < (int)f.cpus.size() ? &f.cpus[(size_t)(id - PG_EACH)] : nullptr;
    return id - PG_GPU < (int)f.gpus.size() ? &f.gpus[(size_t)(id - PG_GPU)].g : nullptr;
}

// Il nome sopra il grafico (e il titolo del tooltip): con più schede video "GPU 1", "GPU 2"
static std::wstring perfName(int id) {
    if (id >= PG_EACH) return L"Processore " + std::to_wstring(id - PG_EACH);
    if (id < PG_GPU) return kTotNames[id];
    return A.perf.gpus.size() > 1 ? L"GPU " + std::to_wstring(id - PG_GPU + 1) : std::wstring(L"GPU");
}

// I valori come si scrivono: percentuale con un decimale, GB con un decimale, byte al secondo nell'unità
// che serve (una scala tonda senza decimale, "su 5 MB/s"), bit al secondo per il collegamento
static std::wstring perfPct(double v) { wchar_t b[32]; procTenths(v, L"%", b); return b; }
static std::wstring perfGb(double bytes) { wchar_t b[32]; procTenths(bytes / 1073741824.0, L" GB", b); return b; }
// Una parte su un tutto, corta come nella barra laterale: "33,3/64,0 GB"
static std::wstring perfOf(double part, double all) {
    wchar_t a[32];
    procTenths(part / 1073741824.0, L"", a);
    return std::wstring(a) + L"/" + perfGb(all);
}
static std::wstring perfRate(double v) {
    static const wchar_t* const u[] = { L"B/s", L"KB/s", L"MB/s", L"GB/s" };
    int i = 0;
    while (v >= 1024 && i < 3) { v /= 1024; i++; }
    if (i == 0 || v == floor(v)) { wchar_t b[32]; _snwprintf(b, 31, L"%.0f %s", v, u[i]); b[31] = 0; return b; }
    wchar_t b[32];
    procTenths(v, L"", b);
    return std::wstring(b) + L" " + u[i];
}
static std::wstring perfLink(uint64_t bits) {
    double v = (double)bits;
    const wchar_t* u = L"bit/s";
    if (v >= 1e9) { v /= 1e9; u = L"Gbit/s"; }
    else if (v >= 1e6) { v /= 1e6; u = L"Mbit/s"; }
    else if (v >= 1e3) { v /= 1e3; u = L"kbit/s"; }
    wchar_t b[32];
    if (v == floor(v)) {
        _snwprintf(b, 31, L"%.0f ", v);
        b[31] = 0;
    } else {
        procTenths(v, L" ", b);
    }
    return std::wstring(b) + u;
}
// Il tempo dall'avvio di Windows: "3 g 4 h", "4 h 12 min", "12 min"
static std::wstring perfUptime() {
    uint64_t m = GetTickCount64() / 60000, d = m / 1440, h = m / 60 % 24, mm = m % 60;
    wchar_t b[48];
    if (d) _snwprintf(b, 47, L"%llu g %llu h", (unsigned long long)d, (unsigned long long)h);
    else if (m >= 60) _snwprintf(b, 47, L"%llu h %llu min", (unsigned long long)(m / 60), (unsigned long long)mm);
    else _snwprintf(b, 47, L"%llu min", (unsigned long long)m);
    b[47] = 0;
    return b;
}
static std::wstring perfValue(int id, float v) {
    if (!std::isfinite(v)) return L"—"; // un vuoto, nel tooltip
    if (id == PG_MEM) return perfGb(v);
    if (id == PG_IO || id == PG_NET) return perfRate(v);
    return perfPct(v);
}

// Il valore attuale e il più alto dei 60 s; I/O e rete con le due serie sommate (lo stesso numero dei totali
// della barra laterale). Quello attuale è l'ultimo misurato finché il totale vale, poi non c'è (NAN)
static float perfNow(int id, const GraphHist& g) {
    const SysTotals& t = A.tot;
    bool on = id == PG_CPU ? t.cpu >= 0 : id == PG_MEM ? t.memTotal != 0 : id == PG_IO ? t.ioBps >= 0 : id == PG_NET ? t.netBps >= 0 : !t.gpus.empty();
    return on ? histLast(g, 0) + (g.series == 2 ? histLast(g, 1) : 0) : NAN;
}
static float perfMax(const GraphHist& g) {
    if (g.series == 1) return graphMax(g);
    float m = 0;
    for (int a = 0; a < g.count; a++) m = std::max(m, graphAt(g, 0, a) + graphAt(g, 1, a));
    return m;
}

// La cima della scala (graphTop): CPU e GPU sul 100%, la memoria sul totale, I/O e rete sul massimo a vista in
// byte al secondo, mai sotto 1 KB/s (DESIGN comune §7). Per I/O e rete il massimo è quello della somma delle
// due serie, il numero scritto sopra: "max 104 KB/s · su 200 KB/s", mai un massimo più alto della scala. La
// somma passa da una storia di una serie sola (sum, tenuta tra un frame e l'altro), così l'arrotondamento
// resta quello del motore
static float perfTop(int id, const GraphHist& g) {
    if (id == PG_MEM) return A.perf.memTop > 0 ? A.perf.memTop : 1.0f;
    if (id != PG_IO && id != PG_NET) return 100;
    static GraphHist sum;
    if (sum.n != g.n) graphInit(sum, g.n, 1);
    sum.count = sum.next = 0;
    for (int a = g.count - 1; a >= 0; a--) graphPush(sum, graphAt(g, 0, a) + graphAt(g, 1, a));
    return graphTop(sum, 0, 1024, 1024);
}

// La riga sotto il grafico: poche letture utili, in C_DIM (DESIGN §7)
static std::wstring perfReadings(int id) {
    const SysTotals& t = A.tot;
    const wchar_t* dot = L" \x00B7 ";
    switch (id) {
    case PG_CPU:
        if (!t.procs) return L"Attivo da " + perfUptime(); // l'elenco non è aggiornato (agesExpire)
        return L"Processi " + withThousands((uint64_t)t.procs) + dot + L"Thread " + withThousands(t.threads) + dot + L"Attivo da " + perfUptime();
    case PG_MEM:
        if (!t.memTotal) return std::wstring();
        return L"In uso " + perfGb((double)t.memUsed) + dot + L"Disponibile " + perfGb((double)t.memAvail) + dot + L"Impegnata " +
               perfOf((double)t.commit, (double)t.commitLimit);
    case PG_IO:
        if (t.ioRead < 0) return std::wstring();
        return L"Lettura " + perfRate(t.ioRead) + dot + L"Scrittura " + perfRate(t.ioWrite) + dot + L"Tempo attivo " +
               perfPct(std::max(0.0f, t.ioActive) * 100.0);
    case PG_NET: {
        if (t.netIn < 0) return std::wstring();
        std::wstring s = L"Ricezione " + perfRate(t.netIn) + dot + L"Invio " + perfRate(t.netOut);
        if (t.netLink) s += dot + std::wstring(L"Collegamento ") + perfLink(t.netLink);
        return s;
    }
    }
    size_t i = (size_t)(id - PG_GPU);
    if (i >= t.gpus.size()) return std::wstring();
    const GpuTotal& g = t.gpus[i];
    std::wstring s = g.name;
    if (g.dedTotal) s += dot + std::wstring(L"Memoria dedicata ") + perfOf((double)g.dedUsed, (double)g.dedTotal);
    return s;
}

// Il valore e il massimo, sopra il grafico
static std::wstring perfHead(int id, const GraphHist& g) {
    return histHead(g, perfNow(id, g), perfMax(g), [id](float v) { return perfValue(id, v); });
}

// L'altezza di un grafico con il nome sopra e le letture sotto
static float perfCardH() { return UI.rowH * 2 + px(ui::PERF_GRAPH_H); }
// La pagina a vista: sotto la barra del titolo, sopra la barra in fondo, a destra della barra laterale
static bool perfIn(int x, int y) {
    return A.part == PART_PERF && !statsCovers(x, y) && !sidebarEdgeAt(x, y) && x >= A.listX && x < A.listR && y >= UI.tabH &&
           y < A.footY - UI.statusH;
}
static float perfViewH() { return std::max(0.0f, A.footY - UI.statusH - UI.tabH); }
// La pagina intera, con il margine sopra e sotto, e fin dove scorre
static float perfPageH() { return A.perf.contentH + px(ui::GAP_L) * 2; }
static float perfMaxScroll() { return std::max(0.0f, perfPageH() - perfViewH()); }
static void perfScrollClamp() {
    Perf& f = A.perf;
    float most = perfMaxScroll();
    f.scrollTarget = std::min(std::max(f.scrollTarget, 0.0f), most);
    f.scrollY = std::min(std::max(f.scrollY, 0.0f), most);
}

// Dove stanno i grafici (coordinate della pagina non scorsa, da f.top): due colonne, una se ognuna sarebbe più
// stretta di PERF_COL_MIN; dopo la riga della CPU, se "Per processore" è aperto, la griglia dei processori
// larga quanto la pagina: le righe che servono con le colonne che ci stanno, poi le colonne che bastano per
// quelle righe (24 processori e 9 colonne: 3 righe da 8, non 2 da 9 e una da 6). Si rifà a ogni frame e a
// ogni layout: le schede e i processori arrivano con le letture
static void perfPlace() {
    Perf& f = A.perf;
    f.boxes.clear();
    // A destra la barra di scorrimento (UI.sbW), che c'è sempre come in una tabella: il suo posto non cambia
    // quando la pagina comincia a scorrere e i grafici non si spostano
    float m = px(ui::GAP_L), gap = px(ui::GAP_XL), x0 = A.listX + m, w = A.listR - UI.sbW - m - x0;
    f.top = UI.tabH + m;
    f.contentH = 0;
    f.cpuTitle = {};
    if (w <= 0) return;
    int cols = (w - gap) * 0.5f >= px(ui::PERF_COL_MIN) ? 2 : 1;
    float cw = cols == 2 ? floorf((w - gap) * 0.5f) : w, ch = perfCardH(), gh = px(ui::PERF_GRAPH_H);
    int n = PG_GPU + (int)f.gpus.size();
    float y = 0;
    for (int k = 0; k < n; k++) {
        int col = k % cols;
        if (k && !col) {
            y += ch + gap;
            if (k == cols && f.eachOn) { // la griglia dei processori, sotto la riga della CPU
                int cpus = (int)f.cpus.size();
                if (!cpus) cpus = std::max(1, (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)); // lo spazio c'è già prima della prima lettura
                float eg = px(ui::GAP_M), eh = px(ui::PERF_EACH_H);
                int most = std::max(1, (int)((w + eg) / (px(ui::PERF_EACH_MIN) + eg)));
                int rows = (cpus + most - 1) / most, ec = (cpus + rows - 1) / rows;
                float ew = floorf((w - eg * (float)(ec - 1)) / (float)ec);
                for (int i = 0; i < cpus; i++)
                    f.boxes.push_back(PerfBox{ PG_EACH + i, { x0 + (float)(i % ec) * (ew + eg), y + (float)(i / ec) * (eh + eg), ew, eh } });
                y += (float)rows * eh + (float)(rows - 1) * eg + gap;
            }
        }
        f.boxes.push_back(PerfBox{ k, { x0 + (float)col * (cw + gap), y + UI.rowH, cw, gh } });
        if (k == PG_CPU) { // il titolo che si clicca: la freccia e il nome, qui e non nel disegno, così dopo un layout l'hover lo ritrova subito
            const wchar_t* name = kTotNames[PG_CPU];
            f.cpuTitle = { x0, y, (float)I.size + px(ui::GAP_M) + (float)textWidth(name, (int)wcslen(name)), UI.rowH };
        }
    }
    f.contentH = y + ch;
    perfScrollClamp();
}

// Una y della pagina non scorsa sullo schermo
static float perfScreenY(float y) { return A.perf.top + y - A.perf.scrollY; }

// --- la barra di scorrimento (DESIGN comune §7): come quella delle tabelle (core/table-rows.cpp), ma su una
// pagina in pixel e non su righe di una vista: la traccia è la colonna di UI.sbW a destra della pagina a vista,
// cursore, misure e gesto sono gli stessi
// Il punto (x, y) è sulla barra, con o senza cursore
static bool perfScrollBarAt(int x, int y) {
    return A.part == PART_PERF && x >= A.listR - UI.sbW && x < A.listR && y >= UI.tabH && y < UI.tabH + perfViewH();
}
// Il cursore (panelThumb): inizio (nella finestra) e lunghezza; false se la pagina ci sta, o se la traccia non è
// più lunga del cursore (finestra bassissima: non avrebbe dove muoversi)
static bool perfThumb(float& t0, float& tl) {
    float track = perfViewH();
    if (track <= 0 || !panelThumb(track, A.perf.scrollY, track, perfPageH(), t0, tl) || tl >= track) return false;
    t0 += UI.tabH;
    return true;
}
// Solo il cursore, a pillola, con GAP_XS di margine nella barra
static void perfScrollBarDraw() {
    float t0, tl;
    if (!perfThumb(t0, tl)) return;
    float pad = px(ui::GAP_XS), th = UI.sbW - pad * 2;
    rrect(A.listR - UI.sbW + pad, t0, th, tl, th * 0.5f, C_SCROLL);
}
// Lo scorrimento che corrisponde al cursore che comincia a t (nella finestra, lungo la barra)
static void perfScrollBarSet(float t, float tl) {
    A.perf.scrollY = A.perf.scrollTarget = (t - UI.tabH) / (perfViewH() - tl) * perfMaxScroll();
    perfScrollClamp();
    A.perf.flashWait = -1; // lo scorrimento verso un totale cliccato è finito qui (come perfScrollBy)
    UI.dirty = true;
}
// Il cursore segue il mouse da dove lo si è preso
static void perfScrollBarMove(int y) {
    float t0, tl;
    if (!A.perf.thumbDrag || !perfThumb(t0, tl)) return;
    perfScrollBarSet((float)y - A.perf.thumbGrab, tl);
}
// Pressione del tasto sinistro: true se è sulla barra (il clic è suo, anche senza niente da scorrere). Sul
// cursore lo prende; sulla traccia lo porta sotto il mouse, centrato, e lo prende: con un clic si arriva in un
// punto qualsiasi e si continua a trascinare. Il mouse resta della finestra (SetCapture) fino a perfScrollBarEnd
static bool perfScrollBarDown(int x, int y) {
    if (!perfScrollBarAt(x, y)) return false;
    float t0, tl;
    if (!perfThumb(t0, tl)) return true;
    Perf& f = A.perf;
    float m = (float)y;
    // Preso a metà di uno scorrimento animato (un totale cliccato, la rotellina): si ferma dov'è. Senza, la
    // pagina scivolerebbe via da sotto il cursore e Esc accenderebbe il lampeggio di un grafico che non si vede
    f.scrollTarget = f.scrollY;
    f.flashWait = -1;
    f.thumbFrom = f.scrollY;
    if (m < t0 || m >= t0 + tl) { // sulla traccia: il cursore salta lì
        perfScrollBarSet(m - tl * 0.5f, tl);
        perfThumb(t0, tl);
    }
    f.thumbDrag = true;
    f.thumbGrab = m - t0;
    SetCapture(UI.hwnd);
    UI.dirty = true;
    return true;
}
// Fine del trascinamento: keep tiene lo scorrimento, altrimenti (Esc) torna a quello di prima della pressione.
// Anche quando un'altra finestra prende il mouse (Alt+Tab): senza, lo scorrimento seguirebbe il mouse col tasto
// già lasciato. true se c'era un trascinamento
static bool perfScrollBarEnd(bool keep) {
    Perf& f = A.perf;
    if (!f.thumbDrag) return false;
    f.thumbDrag = false; // prima di ReleaseCapture, che manda WM_CAPTURECHANGED: l'app torna qui e non trova niente
    if (!keep) {
        f.scrollY = f.scrollTarget = f.thumbFrom;
        perfScrollClamp();
    }
    if (GetCapture() == UI.hwnd) ReleaseCapture();
    UI.dirty = true;
    return true;
}

static void perfDraw() {
    double t0 = nowMs();
    Perf& f = A.perf;
    perfPlace();
    float rh = UI.rowH, textOff = floorf((rh - F.lineH) * 0.5f), y0 = UI.tabH, y1 = A.footY - UI.statusH;
    static const GraphHist empty; // i processori prima della prima lettura: solo il fondo
    for (const PerfBox& pb : f.boxes) {
        const Box& b = pb.b;
        float gy = perfScreenY(b.y);
        bool each = pb.id >= PG_EACH;
        float above = each ? 0 : rh, below = each ? 0 : rh;
        if (gy + b.h + below <= y0 || gy - above >= y1) continue; // fuori dalla pagina a vista
        const GraphHist* g = perfHist(pb.id);
        if (!g) g = &empty;
        float top = perfTop(pb.id, *g); // una volta per grafico: per I/O e rete somma le due serie
        if (float fa = hoverAlpha(f.flash, pb.id); fa > 0) { // il grafico di un totale cliccato (perfFocus): nome, grafico e letture
            float pad = px(ui::GAP_S);
            rrect(b.x - pad, gy - above, b.w + pad * 2, above + b.h + below, px(ui::R_S), fadeA(C_HOVER, fa));
        }
        histDraw(*g, b.x, gy, b.w, b.h, top, f.hoverId == pb.id ? f.hoverAge : -1);
        if (each) continue;
        // Sopra: il nome in C_DIM (la CPU con la freccia, come un gruppo: si clicca), a destra il valore, il
        // massimo dei 60 s e per I/O e rete la scala
        float ty = gy - rh + textOff, nx = b.x, end = b.x + b.w;
        std::wstring name = perfName(pb.id);
        if (pb.id == PG_CPU) { // la freccia nella colonna delle icone, non larga una riga come in drawFold
            float iconS = (float)I.size;
            drawFoldArrow(b.x, gy - rh, iconS, rh, f.eachOn, f.titleHover);
            nx = b.x + iconS + px(ui::GAP_M);
        }
        float ne = drawFoldName(nx, ty, name.c_str(), (int)name.size(), pb.id == PG_CPU && f.titleHover, end);
        if (g->count) {
            float vr = end;
            if (pb.id == PG_IO || pb.id == PG_NET) {
                std::wstring sc = L" \x00B7 su " + perfRate(top);
                drawTextRight(ne, end, ty, sc.c_str(), (int)sc.size(), C_DIM);
                vr = end - (float)textWidth(sc.c_str(), (int)sc.size());
            }
            std::wstring v = perfHead(pb.id, *g);
            drawTextRight(ne + px(ui::GAP_M), vr, ty, v.c_str(), (int)v.size(), C_TEXT);
        }
        // Sotto: le letture
        std::wstring r = perfReadings(pb.id);
        if (!r.empty()) drawText(b.x, gy + b.h + textOff, r, C_DIM, end);
    }
    perfScrollBarDraw();
    f.drawMs = nowMs() - t0;
    f.drawMax = std::max(f.drawMax, f.drawMs);
}

// Il grafico e il campione sotto il mouse, e il titolo della CPU (x -1: il mouse è uscito); dai posti
// dell'ultimo perfPlace, con lo scorrimento di adesso
static void perfHoverAt(int x, int y) {
    Perf& f = A.perf;
    int id = -1, age = -1;
    bool th = false;
    if (x >= 0 && perfIn(x, y)) {
        float cy = (float)y - f.top + f.scrollY; // y nella pagina non scorsa
        for (const PerfBox& pb : f.boxes) {
            const GraphHist* g = perfHist(pb.id);
            int a = g ? graphAgeAt(*g, pb.b.x, pb.b.y, pb.b.w, pb.b.h, (float)x, cy) : -1;
            if (a >= 0) { id = pb.id; age = a; break; }
        }
        const Box& t = f.cpuTitle;
        th = t.w > 0 && (float)x >= t.x && (float)x < t.x + t.w && cy >= t.y && cy < t.y + t.h;
    }
    if (id != f.hoverId || age != f.hoverAge || th != f.titleHover) {
        f.hoverId = id;
        f.hoverAge = age;
        f.titleHover = th;
        UI.dirty = true;
    }
}

// Il tooltip sotto il mouse: il campione di un grafico, il titolo della CPU. false: niente di Prestazioni
static bool perfTipAt(int& kind, int& index) {
    const Perf& f = A.perf;
    if (f.hoverId >= 0) { kind = TIP_PERF; index = perfTipIndex(f.hoverId, f.hoverAge); return true; }
    if (f.titleHover) { kind = TIP_PERF_TITLE; index = 0; return true; }
    return false;
}
static bool perfTip() {
    if (T.kind == TIP_PERF_TITLE) {
        T.rows.clear();
        T.title = L"Per processore";
        tipRow(L"", A.perf.eachOn ? L"Clic: nascondi i grafici dei processori" : L"Clic: mostra un grafico per processore");
        return true;
    }
    int id = T.index >> 8, age = T.index & 0xFF;
    const GraphHist* g = perfHist(id);
    if (!g || A.part != PART_PERF) return false;
    std::wstring title = perfName(id);
    return graphTip(title.c_str(), *g, age, perfSeries(id), ui::READ_PERIOD, [id](float v) { return perfValue(id >= PG_EACH ? PG_CPU : id, v); });
}

// La rotellina e i tasti scorrono la pagina: di WHEEL_LINES righe a scatto, di una pagina con PagSu e PagGiù
// Oltre una schermata e mezza niente animazione: ci si sposta e basta (DESIGN comune §5, salti lunghi)
static bool perfJumps() { return !UI.animations || fabsf(A.perf.scrollTarget - A.perf.scrollY) > perfViewH() * ui::CURSOR_JUMP; }
// ends: Home e Fine, che possono essere un salto lungo; la rotellina e le pagine scivolano sempre
static void perfScrollBy(float dy, bool ends = false) {
    A.perf.flashWait = -1; // lo scorrimento verso un totale cliccato è finito qui: il grafico che arriva non è quello
    A.perf.scrollTarget += dy;
    perfScrollClamp();
    if (!UI.animations || (ends && perfJumps())) { // arrivata subito: perfFrameBegin non vede movimento, il grafico sotto il mouse fermo si cerca qui
        A.perf.scrollY = A.perf.scrollTarget;
        if (A.mx >= 0 && !appBusy() && !UI.menu.open) perfHoverAt(A.mx, A.my);
    }
    UI.dirty = true;
}
static void perfKey(UINT vk) {
    float page = std::max(UI.rowH, perfViewH() - UI.rowH);
    switch (vk) {
    case VK_UP: perfScrollBy(-UI.rowH * ui::WHEEL_LINES); break;
    case VK_DOWN: perfScrollBy(UI.rowH * ui::WHEEL_LINES); break;
    case VK_PRIOR: perfScrollBy(-page); break;
    case VK_NEXT: perfScrollBy(page); break;
    case VK_HOME: perfScrollBy(-A.perf.contentH - page, true); break;
    case VK_END: perfScrollBy(A.perf.contentH + page, true); break;
    }
}
// A ogni frame: lo scorrimento insegue il suo obiettivo, e il grafico sotto il mouse fermo cambia con lui
static void perfFrameBegin(double dt) {
    Perf& f = A.perf;
    if (f.flash.prev >= 0) hoverFadeUpdate(f.flash, -1, dt);
    if (f.scrollY == f.scrollTarget) {
        if (f.flashWait >= 0) { // arrivato: il grafico si accende e si spegne (con le animazioni spente niente)
            f.flash.prev = UI.animations ? f.flashWait : -1;
            f.flash.pa = 1;
            f.flashWait = -1;
            UI.animActive = true;
        }
        return;
    }
    f.scrollY = UI.animations ? approach(f.scrollY, f.scrollTarget, dt, ui::TAU_SCROLL, 0.5f) : f.scrollTarget;
    if (f.scrollY != f.scrollTarget) UI.animActive = true;
    if (A.mx >= 0 && !appBusy() && !UI.menu.open) perfHoverAt(A.mx, A.my);
}

// "Per processore": la griglia dei processori sotto la CPU si apre o si chiude, ricordata in impostazioni.txt
static void perfEachToggle() {
    A.perf.eachOn = !A.perf.eachOn;
    tipHide();
    perfPlace();
    if (A.mx >= 0) perfHoverAt(A.mx, A.my);
    settingsSave();
    UI.dirty = true;
}

// Il clic su un totale della barra laterale (id: PG_CPU, PG_MEM, PG_IO o PG_NET, nell'ordine dei totali): apre
// Prestazioni e scorre fino al grafico, con il nome in cima alla pagina, che si accende quando ci arriva (DESIGN §3)
static void perfFocus(int id) {
    partShow(PART_PERF);
    Perf& f = A.perf;
    perfPlace();
    for (const PerfBox& pb : f.boxes) {
        if (pb.id != id) continue;
        f.scrollTarget = pb.b.y - UI.rowH;
        perfScrollClamp();
        if (perfJumps()) f.scrollY = f.scrollTarget;
        f.flashWait = id;
        break;
    }
    UI.dirty = true;
}

// Il menu del tasto destro sulla pagina (o del tasto Menu): "Per processore", con la spunta se è aperto
static void perfMenu(int x, int y, bool fromKeyboard) {
    double t0 = nowMs();
    tipHide();
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.kind = MENU_PERF;
    m.hot = -1;
    menuAdd(L"Per processore", CMD_PERF_EACH);
    if (A.perf.eachOn) m.items.back().icon = 3;
    if (fromKeyboard) { x = (int)(A.listX + px(ui::GAP_L) * 2); y = (int)(UI.tabH + UI.rowH); }
    menuPlace((float)x, (float)y, fromKeyboard, t0);
}

// Il costo delle letture di Prestazioni in questo giro (F12; nel registro oltre le soglie)
static void perfCost(const SysCost& c, unsigned gpus) {
    Perf& f = A.perf;
    f.eachMs = c.each;
    f.eachMax = std::max(f.eachMax, c.each);
    if (!f.wanted) return;
    f.gpuMs = c.gpu;
    f.gpuMax = std::max(f.gpuMax, c.gpu);
    if (c.open > 0) {
        f.openMs = c.open;
        f.loadMs = c.load;
        if (c.open > ui::LOG_GPU_OPEN) hitchLog("GPU: apertura di PDH lenta", gpus, c.open);
    }
    if (c.gpu > ui::LOG_GPU) hitchLog("GPU: lettura lenta", gpus, c.gpu);
}
