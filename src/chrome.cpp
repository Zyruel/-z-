// [z]f — cornice della finestra disegnata da [z]f: le schede stanno nella barra del titolo.
//
//   [⚙][▤ profilo ˅][▯]│[scheda][scheda][+]   ·····trascina·····   [–][□][×]
//    [←][→][↑]  Questo PC › Disco locale (C:) › Users               [☆][˅][◨]
//
// La barra del titolo è della finestra (opzioni, profili, barra laterale, schede, pulsanti di
// sistema); la riga del percorso di quello che si guarda (navigazione, preferito, anteprima). ◨ apre
// e chiude l'anteprima dove sta; ˅ accanto, come la metà di un pulsante doppio, apre il menu della
// posizione (a destra o in basso).
//
// L'area client arriva fino al bordo superiore (WM_NCCALCSIZE); WM_NCHITTEST dice a Windows cos'è
// ogni punto: bordo superiore per ridimensionare, spazio vuoto per trascinare (doppio clic:
// ingrandisci; tasto destro: menu di sistema), i tre pulsanti come pulsanti di sistema (su
// Windows 11 il pulsante ingrandisci mostra gli snap layout). I clic sui pulsanti arrivano come
// messaggi non client e li gestisce [z]f.

// La vista (Dettagli, Elenco, Icone) non è qui: sta nella barra di stato, accanto ai contatori
enum ChromeId { CH_NONE = -1, CH_OPTIONS = 1, CH_MIN, CH_MAX, CH_CLOSE, // barra del titolo
               CH_SIDEBAR,                                              // barra del titolo, dopo i profili: la barra laterale
               CH_BACK, CH_FWD, CH_UP,                                  // riga del percorso, a sinistra
               CH_STAR, CH_PREVIEW_POS, CH_PREVIEW,                     // a destra
               CH_PROFILE };                                            // barra del titolo, dopo ⚙: i profili

typedef int(WINAPI* PFN_GetSystemMetricsForDpi)(int, UINT);
static PFN_GetSystemMetricsForDpi pGetSystemMetricsForDpi;

static int sysMetric(int m) {
    if (!pGetSystemMetricsForDpi)
        pGetSystemMetricsForDpi = (PFN_GetSystemMetricsForDpi)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetSystemMetricsForDpi");
    UINT dpi = (UINT)lroundf(A.scale * 96);
    return pGetSystemMetricsForDpi ? pGetSystemMetricsForDpi(m, dpi) : GetSystemMetrics(m);
}

// Spessore del bordo di ridimensionamento (come quello delle finestre di Windows)
static int frameY() { return sysMetric(SM_CYFRAME) + sysMetric(SM_CXPADDEDBORDER); }

// Icona della finestra (src\z-f.rc, disegnata da strumenti\icona.py) alla misura dello schermo su
// cui sta, grande e piccola (quale mostrare dove lo decide Windows). Si carica dopo il primo frame
// e a ogni cambio di DPI: prima della finestra le due LoadImageW costavano 1,3–2,7 ms (misurato)
// che ritardavano il contenuto; fino ad allora Windows mostra la sua icona generica. Il tempo è in
// F12; oltre LOG_MSG va nel registro, perché la chiamata dopo il primo frame (main.cpp) non è
// dentro un messaggio e non si conterebbe (quella di onDpi sì).
static thread_local HICON t_iconBig, t_iconSmall; // di questa finestra (un thread per finestra)
static void appIconRelease() { // la finestra è già distrutta (winStateFree): niente la usa più
    if (t_iconBig) DestroyIcon(t_iconBig);
    if (t_iconSmall) DestroyIcon(t_iconSmall);
    t_iconBig = t_iconSmall = nullptr;
}
static void appIconSet() {
    double t0 = nowMs();
    HINSTANCE inst = GetModuleHandleW(nullptr);
    HICON b = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(ZF_ICON), IMAGE_ICON, sysMetric(SM_CXICON), sysMetric(SM_CYICON), 0);
    HICON s = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(ZF_ICON), IMAGE_ICON, sysMetric(SM_CXSMICON), sysMetric(SM_CYSMICON), 0);
    SendMessageW(A.hwnd, WM_SETICON, ICON_BIG, (LPARAM)b);
    SendMessageW(A.hwnd, WM_SETICON, ICON_SMALL, (LPARAM)s);
    if (t_iconBig) DestroyIcon(t_iconBig); // quelle di prima, non più usate dalla finestra
    if (t_iconSmall) DestroyIcon(t_iconSmall);
    t_iconBig = b;
    t_iconSmall = s;
    A.iconMs = nowMs() - t0;
    if (A.iconMs > ui::LOG_MSG) hitchLog("icona della finestra lenta", sysMetric(SM_CXICON), A.iconMs);
}

struct Chrome {
    int hover = CH_NONE;     // pulsante sotto il mouse (anche nell'area non client)
    int pressed = CH_NONE;   // pulsante di sistema premuto
    HoverFade fade;
    bool ncTracking = false;
};
static thread_local Chrome CH; // della finestra: thread_local diretto, solo inizializzazioni costanti (base.h, ZF_WIN)

// Rettangoli dei pulsanti (coordinate client). Quelli della barra del titolo (⚙, profili, ▯, – □ ×)
// sono della finestra: in alto a sinistra e in alto a destra, in qualunque riquadro. Quelli della
// riga del percorso sono del riquadro di App (DESIGN §10)
static bool chromeRect(int id, float& x, float& y, float& w, float& h) {
    float W = (float)G.w, X1 = A.rowX1;
    switch (id) {
    case CH_OPTIONS: x = 0;                y = 0; w = A.btnW; h = A.tabH; return true;
    case CH_PROFILE: x = A.btnW;           y = 0; w = A.profW; h = A.tabH; return true;
    case CH_MIN:     x = W - A.capW * 3;   y = 0; w = A.capW; h = A.tabH; return true;
    case CH_MAX:     x = W - A.capW * 2;   y = 0; w = A.capW; h = A.tabH; return true;
    case CH_CLOSE:   x = W - A.capW;       y = 0; w = A.capW; h = A.tabH; return true;
    case CH_SIDEBAR: x = A.btnW + A.profW; y = 0; w = A.btnW; h = A.tabH; return true; // dopo i profili
    case CH_BACK: case CH_FWD: case CH_UP: // a sinistra: ← → ↑
        x = A.rowX0 + px(ui::GAP_S) + (id - CH_BACK) * A.navW; y = A.pathY + floorf((A.topH - A.rowH) * 0.5f);
        w = A.navW; h = A.rowH; return true;
    case CH_STAR: case CH_PREVIEW_POS: case CH_PREVIEW: // a destra: ☆ ˅ ◨ (˅ più stretto)
        y = A.pathY + floorf((A.topH - A.rowH) * 0.5f);
        h = A.rowH;
        w = id == CH_PREVIEW_POS ? A.navMenuW : A.navW;
        x = X1 - px(ui::GAP_S) - A.navW;
        if (id != CH_PREVIEW) x -= A.navMenuW;
        if (id == CH_STAR) x -= A.navW;
        return true;
    }
    return false;
}

static int chromeHit(int px_, int py) {
    for (int id = CH_OPTIONS; id <= CH_PROFILE; id++) {
        float x, y, w, h;
        if (chromeRect(id, x, y, w, h) && px_ >= x && px_ < x + w && py >= y && py < y + h) return id;
    }
    return CH_NONE;
}

static bool chromeEnabled(int id) {
    switch (id) {
    case CH_BACK: return !A.back.empty();
    case CH_FWD:  return !A.fwd.empty();
    case CH_UP:   return A.cur && !A.cur->path.empty() && !uncShareRoot(A.cur->path);
    case CH_STAR: return A.cur && !A.cur->path.empty();
    }
    return true;
}

static int favIndex(const std::wstring& path); // sidebar.cpp

// ▯, Ctrl+B, opzioni: mostra o nasconde la barra laterale (la lista si sposta: niente hover vecchio)
static void sidebarToggle() {
    A.sideVisible = !A.sideVisible;
    A.sideHover = -1;
    A.hover = -1;
    if (A.sideVisible && !g_inPane && !g_paneOther) panesFit(); // una finestra stretta non ha posto per la barra e per la fila di schede: si allarga
    settingsSave();
    A.dirty = true;
}

static void chromeExec(int id) {
    if (!chromeEnabled(id)) return;
    switch (id) {
    case CH_OPTIONS: optionsOpen(); break;
    case CH_PROFILE: profMenuOpen(false); break;
    case CH_SIDEBAR: sidebarToggle(); break;
    case CH_MIN:     ShowWindow(A.hwnd, SW_MINIMIZE); break;
    case CH_MAX:     ShowWindow(A.hwnd, IsZoomed(A.hwnd) ? SW_RESTORE : SW_MAXIMIZE); break;
    case CH_CLOSE:   PostMessageW(A.hwnd, WM_CLOSE, 0, 0); break;
    case CH_BACK:    goBack(); break;
    case CH_FWD:     goForward(); break;
    case CH_UP:      goUp(); break;
    case CH_STAR:    favToggle(A.cur->path); break;
    case CH_PREVIEW: previewToggle(); break;
    case CH_PREVIEW_POS: { // sotto il pulsante, allineato al suo bordo destro
        float x, y, w, h;
        chromeRect(id, x, y, w, h);
        menuOpenPreview(x + w, y + h);
        break;
    }
    }
    A.dirty = true;
}

// --- area non client ---------------------------------------------------------------------
static LRESULT chromeNcCalcSize(HWND hwnd, WPARAM wp, LPARAM lp) {
    NCCALCSIZE_PARAMS* p = (NCCALCSIZE_PARAMS*)lp;
    int top = p->rgrc[0].top;
    LRESULT r = DefWindowProcW(hwnd, WM_NCCALCSIZE, wp, lp); // bordi laterali e inferiore come sempre
    p->rgrc[0].top = top;                                     // niente barra del titolo di Windows
    if (IsZoomed(hwnd)) p->rgrc[0].top += frameY();           // ingrandita: la finestra sborda dallo schermo
    return r;
}

static LRESULT chromeNcHitTest(HWND hwnd, WPARAM wp, LPARAM lp) {
    LRESULT hit = DefWindowProcW(hwnd, WM_NCHITTEST, wp, lp);
    if (hit != HTCLIENT) return hit; // bordi laterali e inferiore
    POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
    ScreenToClient(hwnd, &pt);
    if (!IsZoomed(hwnd) && pt.y < frameY()) { // bordo superiore: ridimensiona
        int corner = frameY() * 2;
        return pt.x < corner ? HTTOPLEFT : (pt.x >= G.w - corner ? HTTOPRIGHT : HTTOP);
    }
    if (pt.y >= A.tabH) return HTCLIENT;
    int id = chromeHit(pt.x, pt.y);
    if (id == CH_MIN) return HTMINBUTTON;
    if (id == CH_MAX) return HTMAXBUTTON; // Windows 11: snap layout al passaggio del mouse
    if (id == CH_CLOSE) return HTCLOSE;
    if (id != CH_NONE) return HTCLIENT;
    // Le file in alto di tutti i riquadri sono la barra del titolo: le schede di quello sotto il punto,
    // anche non attivo (le guarda nel suo PaneOn); il bordo tra due riquadri si trascina
    if (paneEdgeAt(pt.x, pt.y) >= 0) return HTCLIENT;
    int k = paneAt(pt.x, pt.y);
    bool closeHit, plusHit;
    PaneOn on(k);
    if (tabHit(pt.x, pt.y, &closeHit, &plusHit) >= 0 || plusHit) return HTCLIENT;
    return HTCAPTION; // spazio vuoto: trascina la finestra
}

static int ncToChrome(WPARAM ht) {
    return ht == HTMINBUTTON ? CH_MIN : ht == HTMAXBUTTON ? CH_MAX : ht == HTCLOSE ? CH_CLOSE : CH_NONE;
}

static void chromeSetHover(int id) {
    if (id != CH.hover) { CH.hover = id; A.dirty = true; }
}

// true se il messaggio è stato gestito (va restituito 0)
// Tasto destro sullo spazio vuoto della barra del titolo: il menu di sistema. DefWindowProc non lo
// mostra, perché per lui lì è area client (WM_NCCALCSIZE): lo si apre qui, con le voci abilitate
// come le abilita Windows, e il comando scelto torna a DefWindowProc come WM_SYSCOMMAND.
static void chromeSysMenu(HWND hwnd, int x, int y) {
    HMENU m = GetSystemMenu(hwnd, FALSE);
    if (!m) return;
    bool max = IsZoomed(hwnd);
    EnableMenuItem(m, SC_RESTORE, max ? MF_ENABLED : MF_GRAYED);
    EnableMenuItem(m, SC_MOVE, max ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(m, SC_SIZE, max ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(m, SC_MAXIMIZE, max ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(m, SC_MINIMIZE, MF_ENABLED);
    EnableMenuItem(m, SC_CLOSE, MF_ENABLED);
    // Il ciclo modale del menu manda WM_ENTERMENULOOP: wndProc lo esclude dal registro
    int cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, hwnd, nullptr);
    if (cmd) PostMessageW(hwnd, WM_SYSCOMMAND, (WPARAM)cmd, 0);
}

static bool chromeNcMouse(HWND hwnd, UINT msg, WPARAM wp) {
    int id = ncToChrome(wp);
    switch (msg) {
    case WM_NCMOUSEMOVE:
        titleHoldCheck(); // dai pulsanti di sistema al bordo destro: nessuna uscita in mezzo
        chromeSetHover(id);
        if (!CH.ncTracking) {
            TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE | TME_NONCLIENT, hwnd, 0 };
            TrackMouseEvent(&t);
            CH.ncTracking = true;
        }
        return false; // il resto (snap layout) lo fa Windows
    case WM_NCMOUSELEAVE:
        CH.ncTracking = false;
        titleHoldCheck(); // dallo spazio vuoto o dai pulsanti di sistema verso fuori o verso la lista
        chromeSetHover(CH_NONE);
        CH.pressed = CH_NONE;
        return false;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        if (id == CH_NONE) return false;
        CH.pressed = id; // niente DefWindowProc: disegnerebbe i pulsanti classici
        A.dirty = true;
        return true;
    case WM_NCLBUTTONUP:
        if (id == CH_NONE) { CH.pressed = CH_NONE; return false; }
        if (CH.pressed == id) chromeExec(id);
        CH.pressed = CH_NONE;
        return true;
    }
    return false;
}

// --- disegno ---------------------------------------------------------------------------
// Il fondo di un pulsante della barra sotto il mouse (a, dissolvenza): arrotondato e rientrato di
// GAP_XS; ⚙, profili, "+" delle schede, i pulsanti della barra degli strumenti e i glifi della
// tendina dei profili. Quelli di sistema sono a filo
static void drawChromeBg(float x, float y, float w, float h, uint32_t col, float a) {
    float g = px(ui::GAP_XS);
    rrect(x + g, y + g, w - g * 2, h - g * 2, px(ui::R_S), fadeA(col, a));
}

static void drawChromeButton(int id, bool toolbar) {
    float x, y, w, h;
    if (!chromeRect(id, x, y, w, h)) return;
    bool en = chromeEnabled(id);
    // Nella riga del percorso di un riquadro non attivo niente hover né menu: sono del riquadro attivo
    bool live = !toolbar || !g_paneOther;
    float a = en && live ? hoverAlpha(CH.fade, id) : 0;
    bool closeBtn = id == CH_CLOSE;
    if (CH.pressed == id && en && live) a = 1;
    if (id == CH_PREVIEW_POS && live && A.menu.open && A.menu.kind == MENU_PREVIEW_POS) a = 1; // col suo menu aperto, come "›" nel percorso
    if (a > 0) {
        bool caption = id == CH_MIN || id == CH_MAX || id == CH_CLOSE; // pulsanti di sistema: squadrati e a filo, come in Windows
        uint32_t hc = closeBtn ? C_CLOSE : (toolbar ? C_HOVER : C_HOVER_STRONG);
        if (caption) rect(x, y, w, h, fadeA(hc, a));
        else drawChromeBg(x, y, w, h, hc, a);
    }
    uint32_t col = !en ? C_FAINT : (closeBtn && a > 0.5f) ? C_ON_CLOSE : (toolbar ? C_DIM : C_TEXT);
    uint32_t cp = 0;
    switch (id) {
    case CH_OPTIONS: cp = IC_SETTINGS; break;
    case CH_SIDEBAR: cp = IC_SIDEBAR; col = A.sideVisible ? C_TEXT : C_DIM; break; // aperta: come ◨ con l'anteprima
    case CH_MIN:     cp = IC_MIN; break;
    case CH_MAX:     cp = IsZoomed(A.hwnd) ? IC_RESTORE : IC_MAX; break;
    case CH_CLOSE:   cp = IC_WCLOSE; break;
    case CH_BACK:    cp = IC_BACK; break;
    case CH_FWD:     cp = IC_FORWARD; break;
    case CH_UP:      cp = IC_UP; break;
    case CH_STAR: {
        bool fav = A.cur && favIndex(A.cur->path) >= 0;
        cp = fav ? IC_STAR_FILL : IC_STAR;
        if (fav) col = C_ACCENT;
        break;
    }
    case CH_PREVIEW: // il lato dove sta; aperta: come ▯ con la barra laterale (nella barra del titolo)
        cp = A.prevBottom ? IC_PREVIEW_BOTTOM : IC_PREVIEW;
        if (A.prevOpen) col = C_TEXT;
        break;
    case CH_PREVIEW_POS: cp = IC_CHEVRON_DOWN; break;
    }
    drawUiIcon(x, y, w, h, cp, col);
    if (id == CH_OPTIONS && updBadge()) { // versione nuova pronta: un pallino su ⚙, le opzioni dicono "Aggiorna"
        float b = px(ui::BADGE), in = px(ui::BADGE_INSET);
        rrect(floorf(x + w - in - b * 0.5f), floorf(y + in - b * 0.5f), b, b, b * 0.5f, C_ACCENT);
    }
}

// Profili: [icona nome ˅], con il fondo dei pulsanti sotto il mouse e a tendina aperta (come ˅
// accanto a ◨). Senza profilo in uso (o senza spazio per il nome), solo icona e ˅
static void drawChromeProfile() {
    float x, y, w, h;
    chromeRect(CH_PROFILE, x, y, w, h);
    float a = hoverAlpha(CH.fade, CH_PROFILE);
    if (A.menu.open && A.menu.kind == MENU_PROFILE) a = 1;
    if (a > 0) drawChromeBg(x, y, w, h, C_HOVER_STRONG, a);
    float iw = (float)F.lineH, cx = x + px(ui::GAP_S);
    drawUiIcon(cx, y, iw, h, IC_PROFILE, C_TEXT);
    cx += iw;
    if (A.profNameW > 0) { // la larghezza la decide titleLayout, con lo spazio della barra laterale (e le schede aperte, se è nascosta)
        cx += px(ui::GAP_S);
        drawText(cx, y + floorf((h - F.lineH) * 0.5f), A.profile.c_str(), (int)A.profile.size(), C_TEXT, cx + A.profNameW);
        cx += A.profNameW;
    }
    drawUiIcon(cx + px(ui::GAP_XS), y, iw, h, IC_CHEVRON_DOWN, C_DIM);
}

static void drawChromeTitle(double dt) {
    hoverFadeUpdate(CH.fade, CH.hover, dt);
    drawChromeButton(CH_OPTIONS, false);
    drawChromeProfile();
    drawChromeButton(CH_SIDEBAR, false);
    drawChromeButton(CH_MIN, false);
    drawChromeButton(CH_MAX, false);
    drawChromeButton(CH_CLOSE, false);
}

static void drawChromeToolbar() {
    drawChromeButton(CH_BACK, true);
    drawChromeButton(CH_FWD, true);
    drawChromeButton(CH_UP, true);
    drawChromeButton(CH_STAR, true);
    drawChromeButton(CH_PREVIEW_POS, true);
    drawChromeButton(CH_PREVIEW, true);
}
