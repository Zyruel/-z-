// [z]f — riquadri della finestra (DESIGN §10, "Riquadri affiancati").
//
// Un riquadro è una lista con la sua navigazione e le sue schede, la sua riga del percorso e la sua
// anteprima. Quello attivo vive dove tutto viveva prima dei riquadri (la base PaneState di App, *t_cb,
// *t_pv, la texture dell'anteprima in G), così il codice resta scritto con A., CB e PV; gli altri
// nella loro Pane (app.h). Un PaneOn rende attivo per un momento un altro riquadro, come PaneScope
// fa con la lista dell'anteprima, per consegnargli un risultato. Con un riquadro solo A.panes ha
// solo il guscio di quello attivo, e nessuno scambio avviene.

// Il riquadro p e quello nei campi di App si scambiano tutto: stato, riga del percorso, anteprima e
// la sua texture. Con un guscio vuoto App si svuota; con un riquadro, App lo prende
static void paneExchange(Pane& p) {
    std::swap(static_cast<PaneState&>(A), p.st);
    std::swap(t_cb, p.cb);
    std::swap(t_pv, p.pv);
    std::swap(G.prevTex, p.prevTex);
    std::swap(G.prevSrv, p.prevSrv);
}

// App passa al riquadro i: quello di prima torna nella sua Pane, i lascia la sua vuota
static void paneEnter(int i) {
    paneExchange(A.panes[(size_t)A.pane]);
    A.pane = i;
    paneExchange(A.panes[(size_t)i]);
}

static int paneIndex(uint32_t id) {
    for (int k = 0; k < (int)A.panes.size(); k++)
        if (A.panes[(size_t)k].id == id) return k;
    return -1;
}

PaneOn::PaneOn(int i) {
    if (i < 0 || i == A.pane || i >= (int)A.panes.size() || g_inPane) return;
    back = A.panes[(size_t)A.pane].id;
    paneEnter(i);
    g_paneOther++;
}

PaneOn::~PaneOn() {
    if (!back) return;
    int i = paneIndex(back);
    paneEnter(i >= 0 ? i : 0); // il riquadro attivo non si chiude da dentro uno scope; per prudenza, il primo
    if (--g_paneOther || !g_paneLayout) return;
    g_paneLayout = false;
    layout(); // chiesto dal riquadro non attivo: si rifà quello della finestra, col riquadro attivo
    A.dirty = true;
}

// Una lettura che aspetta un riquadro non attivo: la generazione è unica nella finestra (genNew)
static int paneOfListGen(uint64_t gen) {
    for (int k = 0; k < (int)A.panes.size(); k++)
        if (k != A.pane && A.panes[(size_t)k].st.gen == gen) return k;
    return -1;
}

// Il riquadro dell'anteprima owner (Preview::id), quello attivo compreso
static int paneOfPreview(uint32_t owner) {
    if (PV.id == owner) return A.pane;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const Pane& p = A.panes[(size_t)k];
        if (k != A.pane && p.pv && p.pv->id == owner) return k;
    }
    return -1;
}

// La finestra chiude (winStateFree, prima del device): i riquadri non attivi lasciano texture, riga
// del percorso e anteprima, come quello attivo fa con winDelete
static void panesFree() {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == A.pane) continue;
        Pane& p = A.panes[(size_t)k];
        safeRelease(p.prevSrv);
        safeRelease(p.prevTex);
        delete p.cb;
        delete p.pv;
        p.cb = nullptr;
        p.pv = nullptr;
    }
}

// Device nuovo (WARP → GPU, GPU persa e ricreata): anche le anteprime dei riquadri non attivi rifanno
// la texture dalla copia in RAM (previewUpload lascia quella del device di prima)
static void panesDeviceChanged() {
    if (g_inPane) { g_paneAfter.push_back(panesDeviceChanged); return; } // PaneOn non scambierebbe: all'uscita
    for (int k = 0; k < (int)A.panes.size(); k++) {
        if (k == A.pane || !A.panes[(size_t)k].pv) continue;
        PaneOn on(k);
        previewUpload();
    }
}
