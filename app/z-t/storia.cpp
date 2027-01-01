// [z]t — la storia dei grafici con i vuoti (DESIGN §3, "Un valore che invecchia"), per Prestazioni e per il
// pannello di dettaglio. Un campione vale un READ_PERIOD; il tempo che nessuna lettura ha misurato (il PC
// sospeso, Windows che non risponde) è un campione non finito (NAN), e lì il grafico si interrompe. Il grafico del
// motore (core/graph.cpp) non conosce i vuoti: qui si disegna un tratto continuo alla volta con le sue funzioni.

// Quanti campioni vale il tempo passato dall'ultimo, fino a at (l'istante della lettura); almeno uno. histAt va avanti
// di campioni interi e il resto passa al giro dopo: con letture ogni 1,4 s i "60 secondi" resterebbero 60 campioni, ma di 84 s
static int histSlots(double at) {
    double from = A.histAt > 0 ? A.histAt : at - ui::READ_PERIOD;
    int slots = (int)lround(std::min((double)ui::HIST_N, std::max(1.0, (at - from) / ui::READ_PERIOD)));
    A.histAt = from + slots * ui::READ_PERIOD;
    if (at - A.histAt > ui::READ_PERIOD) A.histAt = at; // più di HIST_N campioni: la storia è tutta di dopo
    // Un giro anticipato, o una lettura consegnata in ritardo, di prima dei vuoti già messi (procsLate)
    if (A.histAt - at > ui::READ_PERIOD) A.histAt = std::max(from, at);
    return slots;
}

// Gli slots campioni nuovi. have: la lettura ha il valore (se no sono tutti vuoti); covers: il valore vale per tutto
// il tempo passato (la media tra due letture), se no solo per l'ultimo campione. Un grafico che non ha
// ancora niente non comincia con dei vuoti
static void histPut(GraphHist& g, int slots, bool have, bool covers, float a, float b = 0) {
    if (!have && !g.count) return;
    if (!covers && !g.count) slots = 1;
    for (int i = slots - 1; i >= 0; i--) {
        bool v = have && (covers || !i);
        size_t at = (size_t)g.next;
        graphPush(g, a, b);
        if (!v) for (int s = 0; s < g.series; s++) g.s[s][at] = NAN; // dopo graphPush, che un NAN lo scrive 0
    }
}

// L'ultimo campione misurato della serie s, NAN se non ce n'è
static float histLast(const GraphHist& g, int s) {
    for (int a = 0; a < g.count; a++) if (std::isfinite(graphAt(g, s, a))) return graphAt(g, s, a);
    return NAN;
}

// Il testo sopra un grafico: il valore di adesso (now, NAN se non vale più) e il massimo; solo "—" se della storia
// non c'è niente di misurato. fmt: da float a std::wstring, "—" per un NAN
template <class Fmt> static std::wstring histHead(const GraphHist& g, float now, float most, Fmt fmt) {
    if (!std::isfinite(histLast(g, 0))) return L"—";
    return fmt(now) + L" \x00B7 max " + fmt(most);
}

// Come graphDraw, con i vuoti: senza vuoti è lui; se no il fondo e le righe sono i suoi, e ogni tratto continuo è una
// storia che finisce dove comincia il vuoto
static void histDraw(const GraphHist& g, float x, float y, float w, float h, float top, int hoverAge) {
    int n = 0;
    while (n < g.count && std::isfinite(graphAt(g, 0, n))) n++;
    if (n == g.count) { graphDraw(g, x, y, w, h, top, hoverAge); return; }
    static GraphHist part; // una sola, riusata: la copia non alloca
    part = g;
    part.count = 0;
    graphDraw(part, x, y, w, h, top, -1);
    GraphPlot p = graphPlot(g, x, y, w, h);
    if (graphPlotEmpty(p) || top <= 0) return;
    const float th = std::max(1.0f, px(ui::GRAPH_LINE));
    for (int a = 0; a < g.count;) {
        if (!std::isfinite(graphAt(g, 0, a))) { a++; continue; }
        int e = a;
        while (e < g.count && std::isfinite(graphAt(g, 0, e))) e++;
        part.next = (g.next - a + g.n) % g.n;
        part.count = e - a;
        GraphPlot q = p;
        q.w -= (float)a * p.step;
        graphSeries(part, q, 0, top, th, ui::GRAPH_AREA_ALPHA, C_ACCENT);
        if (g.series == 2) graphSeries(part, q, 1, top, th, 0, C_GRAPH_2);
        a = e;
    }
    if (hoverAge >= 0 && hoverAge < g.count) rect(std::min(floorf(p.x + p.w - (float)hoverAge * p.step), p.x + p.w - 1), p.y, 1, p.h, C_DIM);
}

// La storia di un processo (gli anelli compatti di Proc): gli stessi campioni di histPut, con CPU e memoria
// che possono mancare una senza l'altra. Un processo appena nato non ha ancora la CPU: niente campioni inventati
static const uint16_t CPU_GAP = 0xFFFF;
static const uint32_t MEM_GAP = 0xFFFFFFFF;
static void procHistPut(Proc& p, int slots, bool haveCpu, bool haveMem, bool covers) {
    if (!p.hn) {
        if (!haveCpu) return;
        slots = 1;
    }
    for (int i = slots - 1; i >= 0; i--) {
        bool now = covers || !i;
        p.cpuH[p.hp] = haveCpu && now ? (uint16_t)std::min(1000.0f, p.cpu * 10.0f + 0.5f) : CPU_GAP;
        p.memH[p.hp] = haveMem && now ? (uint32_t)std::min<uint64_t>(p.ws >> 10, MEM_GAP - 1) : MEM_GAP;
        p.hp = (uint8_t)((p.hp + 1) % ui::HIST_N);
        if (p.hn < ui::HIST_N) p.hn++;
    }
}
