// [z]f — scheda trascinata (DESIGN §7, "Barra del titolo", "scheda trascinata"): cambia posto nella
// sua fila, passa alla fila di un altro riquadro o, sul bordo di un riquadro, lo divide.
//
// Si afferra con la pressione sulla scheda (che si attiva subito, come sempre) e si trascina oltre la
// soglia di Windows, col mouse catturato. Dove si rilascerebbe lo decide tabDragTarget a ogni movimento,
// dalla geometria dell'ultimo frame dei riquadri (rettangoli e file di schede), senza toccare disco né
// stato: solo al rilascio la scheda si sposta (tabTake, tabPut, tabMove, paneSplitWith). La scheda si
// riconosce per il suo id e i riquadri per il loro: gli indici cambiano. Il riquadro da cui parte è
// sempre l'attivo, perché il clic che l'ha afferrata l'ha reso tale.

// L'indice della scheda trascinata d nel riquadro di App; -1 se non c'è più. Il rilascio lavora su una
// copia (tabDragEnd azzera A.tdrag prima): lo stato da guardare si passa, non si legge da A
static int tabDragIndex(const TabDragState& d) {
    for (int i = 0; i < (int)A.tabs.size(); i++)
        if (A.tabs[(size_t)i].id == d.tabId) return i;
    return -1;
}

// La scheda i del riquadro di App esce dalla sua fila e la si ha in mano, con tutto lo stato (cartella,
// selezione, scorrimento, cronologia, caricamento che aspetta). Quella attiva lascia il posto a una
// vicina; l'unica del riquadro lascia il riquadro senza schede vive (lo chiude chi chiama,
// paneClose), il suo stato è tutto in quella che esce. La cartella (Listing) passa con la scheda: chi
// chiama la mette da qualche parte, o si perde
static TabState tabTake(int i) {
    TabState out;
    if (A.tabs.size() > 1) {
        if (i == A.tab) tabActivate(i + 1 < (int)A.tabs.size() ? i + 1 : i - 1); // il suo stato torna nel suo guscio
        out = std::move(A.tabs[(size_t)i]);
        A.tabs.erase(A.tabs.begin() + i);
        if (A.tab > i) A.tab--;
    } else {
        TabState& sh = A.tabs[0];
        if (A.loading) { // lasciata a metà caricamento: riprende dove la si mette (come tabActivate)
            sh.pending = true;
            sh.pendingPath = A.loadPath;
            sh.pendingSelect = A.pendingSelect;
            sh.pendingHistory = A.pendingHistory;
            sh.pendingMoved.swap(A.movedTo);
        }
        tabSwap(sh); // lo stato vivo nel guscio…
        out = std::move(sh);
        sh = TabState(); // …che esce, e il riquadro resta con un guscio vuoto
        A.loading = false;
        A.gen = genNew(); // la lettura in corso della scheda uscita non è più di questo riquadro
    }
    A.tabOpenAfter = -1;
    A.tabHover = -1;
    A.tabCloseHover = A.tabPlusHover = false;
    titleLayout();
    sessionTouch();
    A.dirty = true;
    return out;
}

// La scheda t entra nella fila del riquadro di App prima di quella che ha ora l'indice slot (n: in
// fondo) e diventa la scheda attiva, come una scheda che si apre (tabActivate)
static void tabPut(TabState&& t, int slot) {
    slot = std::max(0, std::min(slot, (int)A.tabs.size()));
    A.tabs.insert(A.tabs.begin() + slot, std::move(t));
    if (A.tab >= slot) A.tab++;
    A.tabOpenAfter = -1;
    titleLayout();
    tabActivate(slot);
    sessionTouch();
    A.dirty = true;
}

// La scheda from cambia posto nella sua fila: finisce prima di quella che ha ora l'indice slot. Il guscio
// vuoto della scheda attiva (il suo stato vive nei campi di App) si sposta con lei: A.tab la segue
static void tabMove(int from, int slot) {
    int to = slot > from ? slot - 1 : slot;
    if (from == to || from < 0 || to < 0 || from >= (int)A.tabs.size() || to >= (int)A.tabs.size()) return;
    if (from < to) std::rotate(A.tabs.begin() + from, A.tabs.begin() + from + 1, A.tabs.begin() + to + 1);
    else std::rotate(A.tabs.begin() + to, A.tabs.begin() + from, A.tabs.begin() + from + 1);
    if (A.tab == from) A.tab = to;
    else if (from < A.tab && A.tab <= to) A.tab--;
    else if (to <= A.tab && A.tab < from) A.tab++;
    A.tabOpenAfter = -1;
    sessionTouch();
    A.dirty = true;
}

// --- dove si rilascerebbe -------------------------------------------------------------------------

static void tabDragTarget(int x, int y) {
    TabDragState& d = A.tdrag;
    d.kind = TDK_NONE;
    d.dstPane = 0;
    RECT rc;
    GetClientRect(A.hwnd, &rc);
    if (x < rc.left || y < rc.top || x >= rc.right || y >= rc.bottom) { // fuori dalla finestra (il mouse è catturato): una finestra nuova
        if (A.panes.size() > 1 || A.tabs.size() > 1) d.kind = TDK_WINDOW; // l'unica scheda della finestra non ha da dove staccarsi
        return;
    }
    if (OP.open || gotoIsOpen() || A.menu.open || statsAt(x, y)) return;
    int home = tabDragIndex(d);
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const PaneState& s = paneSt(k);
        uint32_t id = A.panes[(size_t)k].id;
        if (y >= s.tabY && y < s.tabY + A.tabH && x >= s.rowX0 && x < s.rowX1) { // la fila di schede: tra due schede
            int slot;
            {
                PaneOn on(k); // la sua larghezza delle schede e il suo inizio
                slot = std::max(0, std::min((int)floorf((x - A.tabStripX) / tabWidth() + 0.5f), (int)A.tabs.size()));
            }
            d.dstPane = id;
            d.slot = slot;
            d.kind = id == d.pane && (slot == home || slot == home + 1) ? TDK_HOME : TDK_SLOT; // lì sta già
            return;
        }
        if (x >= s.paneX && x < s.paneX + s.paneW && y >= s.bodyY && y < s.paneY + s.paneH) { // il corpo: i bordi dividono
            float W = s.paneW, H = s.paneY + s.paneH - s.bodyY;
            float dx = (float)x - s.paneX, dy = (float)y - s.bodyY;
            float m[4] = { dx, W - dx, dy, H - dy }; // la distanza in pixel dai lati (negli angoli vince il più vicino), a pari merito il primo
            int side = -1; // tra i lati la cui fascia contiene il punto (e che si dividono) vince il più vicino in pixel
            for (int i = 0; i < 4; i++) {
                if (m[i] > (i >= 2 ? H : W) * ui::PANE_DROP_EDGE || !paneSplitOk(id, i)) continue; // la fascia è una frazione del lato che si divide
                if (side < 0 || m[i] < m[side]) side = i;
            }
            if (side < 0) return; // al centro non succede niente
            if (id == d.pane && A.tabs.size() == 1) return; // l'unica scheda del riquadro lo dividerebbe da sola
            bool down = side >= 2, before = side == 0 || side == 2;
            float len = (down ? s.paneH : s.paneW) - 1, la = floorf(len * 0.5f), L = before ? la : len - la;
            d.kind = TDK_SPLIT;
            d.dstPane = id;
            d.side = side;
            d.ax = s.paneX; d.ay = s.paneY; d.aw = s.paneW; d.ah = s.paneH;
            if (side == 0) d.aw = L;
            else if (side == 1) { d.ax = s.paneX + s.paneW - L; d.aw = L; }
            else if (side == 2) d.ah = L;
            else { d.ay = s.paneY + s.paneH - L; d.ah = L; }
            return;
        }
    }
}

// --- gesto ----------------------------------------------------------------------------------------

// La scheda tab del riquadro attivo è stata premuta (e già resa attiva): oltre la soglia di Windows,
// col tasto ancora premuto, si trascina
static bool tabDragArm(int x, int y, int tab) {
    TabDragState& d = A.tdrag;
    d = TabDragState();
    if (tab < 0 || tab >= (int)A.tabs.size()) return false;
    d.armed = true;
    d.down = { x, y };
    d.pt = d.down;
    d.tabId = A.tabs[(size_t)tab].id;
    d.pane = A.panes[(size_t)A.pane].id;
    SetCapture(A.hwnd);
    return true;
}

static bool tabDragMove(int x, int y, WPARAM wp) {
    TabDragState& d = A.tdrag;
    if (!d.armed && !d.on) return false;
    if (!(wp & MK_LBUTTON)) { tabDragEnd(false); return false; } // rilasciato fuori dai nostri messaggi
    d.pt = { x, y };
    if (!d.on) {
        if (abs(x - d.down.x) <= GetSystemMetrics(SM_CXDRAG) && abs(y - d.down.y) <= GetSystemMetrics(SM_CYDRAG)) return false;
        int i = tabDragIndex(d);
        if (i < 0) { tabDragEnd(false); return false; }
        d.on = true;
        d.title = tabTitle(i);
        tipHide();
        hoverClear();
    }
    double t0 = nowMs();
    tabDragTarget(x, y);
    double ms = nowMs() - t0;
    if (ms > ui::LOG_MSG) hitchLog("scheda trascinata: bersaglio lento", (unsigned)d.kind, ms);
    SetCursor(LoadCursorW(nullptr, d.kind == TDK_NONE ? IDC_NO : IDC_ARROW)); // col mouse catturato WM_SETCURSOR non arriva
    A.dirty = true;
    return true;
}

// Il rilascio: la scheda sta dove diceva l'ultimo movimento
static void tabDragCommit(const TabDragState& d) {
    if ((d.kind != TDK_SLOT && d.kind != TDK_SPLIT && d.kind != TDK_WINDOW) || g_inPane || g_paneOther) return;
    int ti = tabDragIndex(d), dk = paneIndex(d.dstPane);
    // Un pannello aperto sotto il punto di rilascio lo tiene lui (tabDragTarget lo sa già, ma qualcosa può
    // essersi aperto dopo l'ultimo movimento): la scheda non cade sotto di lui
    if (d.kind != TDK_WINDOW && (OP.open || gotoIsOpen() || A.menu.open || statsAt(d.pt.x, d.pt.y))) return;
    if (d.kind == TDK_WINDOW) { // fuori dalla finestra: la sua cartella si apre in una finestra nuova, dove si è lasciata
        if (paneIndex(d.pane) != A.pane || ti < 0 || (A.panes.size() == 1 && A.tabs.size() == 1)) return;
        bool alone = A.tabs.size() == 1; // l'unica scheda del riquadro: il riquadro si chiude
        TabState t = tabTake(ti);
        std::wstring path = tabPathOf(t);
        bool pc = path.empty() && (t.pending || t.cur); // Questo PC ha il percorso vuoto; una scheda mai letta non ha niente
        delete t.cur; // la cartella si rilegge nella finestra nuova
        WINDOWPLACEMENT wp = { sizeof(wp) };
        GetWindowPlacement(A.hwnd, &wp);
        POINT p = d.pt;
        ClientToScreen(A.hwnd, &p);
        int w = wp.rcNormalPosition.right - wp.rcNormalPosition.left, h = wp.rcNormalPosition.bottom - wp.rcNormalPosition.top;
        // SetWindowPlacement vuole le coordinate dell'area di lavoro (l'origine è l'angolo dell'area di
        // lavoro dello schermo principale), il mouse è in coordinate dello schermo: con la barra delle
        // applicazioni in alto o a sinistra la finestra nascerebbe spostata
        MONITORINFO mi = { sizeof(mi) };
        POINT origin = {};
        if (GetMonitorInfoW(MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &mi)) origin = { mi.rcWork.left - mi.rcMonitor.left, mi.rcWork.top - mi.rcMonitor.top };
        int gx = p.x - origin.x - (int)(w * ui::TAB_WINDOW_GRAB), gy = p.y - origin.y - (int)A.tabH / 2;
        RECT place = { gx, gy, gx + w, gy + h }; // il mouse resta sulla sua fila di schede
        if (alone) paneClose(d.pane);
        winOpenNew(path, std::wstring(), &place, pc);
        return;
    }
    if (paneIndex(d.pane) != A.pane || ti < 0 || dk < 0) return; // il riquadro di partenza non è più l'attivo: non dovrebbe
    if (d.kind == TDK_SLOT && d.dstPane == d.pane) { tabMove(ti, d.slot); return; }
    bool last = A.tabs.size() == 1; // l'unica scheda: il suo riquadro si chiude dopo
    if (d.kind == TDK_SPLIT && (!paneSplitOk(d.dstPane, d.side) || (last && d.dstPane == d.pane))) return;
    if (d.kind == TDK_SPLIT && !paneTreeCanSplit(d.dstPane)) return; // prima di tabTake: la scheda non resta senza posto
    TabState t = tabTake(ti);
    if (d.kind == TDK_SLOT) {
        { PaneOn on(dk); tabPut(std::move(t), d.slot); }
        paneActivate(paneIndex(d.dstPane)); // lavora lì: la scheda è attiva nel riquadro nuovo
    } else {
        if (!paneSplitWith(d.dstPane, d.side, t)) { // dopo i controlli sopra non dovrebbe: la scheda non si perde
            tabPut(std::move(t), ti);
            if (last) { // era l'unica: tabTake ha lasciato il guscio vuoto, ora dopo di lei (come paneSplitWith)
                A.tabs.erase(A.tabs.begin() + 1);
                A.tab = 0;
                titleLayout(); // tabPut l'ha calcolata con due schede
            }
            return;
        }
    }
    if (last) paneClose(d.pane);
}

static bool tabDragEnd(bool commit) {
    if (!A.tdrag.armed && !A.tdrag.on) return false;
    TabDragState d = A.tdrag;
    A.tdrag = TabDragState(); // prima del rilascio del mouse: WM_CAPTURECHANGED non ci rientra
    if (GetCapture() == A.hwnd) ReleaseCapture();
    A.dirty = true;
    if (d.on && commit) {
        double t0 = nowMs();
        tabDragCommit(d);
        double ms = nowMs() - t0;
        if (ms > ui::LOG_MSG) hitchLog("scheda trascinata: rilascio lento", (unsigned)d.kind, ms);
    }
    // Il rilascio senza trascinamento è un clic sulla scheda (prosegue); Esc invece annulla anche la
    // scheda solo premuta, e non deve continuare nella catena (selezione, filtro)
    return commit ? d.on : true;
}

static bool tabDragUp() { return tabDragEnd(true); }

// --- disegno --------------------------------------------------------------------------------------

// Sopra tutto, come la destinazione di un file (drawDrop): la linea d'inserimento tra due schede (la
// pillola dei preferiti in verticale), l'area del riquadro nuovo (fondo e contorno del rettangolo di
// selezione) e il cartellino col titolo vicino al mouse
static void drawTabDrag() {
    const TabDragState& d = A.tdrag;
    if (!d.on) return;
    if (d.kind == TDK_SLOT) {
        int k = paneIndex(d.dstPane);
        if (k >= 0) {
            PaneOn on(k);
            float tw = tabWidth(), t0 = px(ui::TAB_TOP), eh = std::max(1.0f, px(ui::EDGE));
            float x = floorf(A.tabStripX + d.slot * tw - eh * 0.5f);
            rrect(std::max(x, A.rowX0), A.tabY + t0 + px(ui::GAP_XS), eh, A.tabH - t0 - px(ui::GAP_S), eh * 0.5f, C_SEL_EDGE);
        }
    } else if (d.kind == TDK_SPLIT) {
        float x = floorf(d.ax), y = floorf(d.ay), w = floorf(d.aw), h = floorf(d.ah);
        drawMarqueeRect(x, y, w, h);
    }
    drawCursorLabel(d.pt, d.title, px(ui::TIP_MAX_W));
}
