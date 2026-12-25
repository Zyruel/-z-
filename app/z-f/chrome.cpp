// [z]f — i pulsanti di [z]f nella cornice: le schede stanno nella barra del titolo.
//
//   [▯][▤ profilo]│[scheda][scheda][+]   ·····trascina·····   [–][□][×]
//    [←][→][↑]  Questo PC › Disco locale (C:) › Users               [☆][˅][◨]
//
// (la ˅ dei profili sta sull'angolo dell'icona ▤: drawUiIconMenu)
//
// Barra laterale chiusa: la banda del motore a sinistra, ▯ in alto e i profili (solo l'icona) all'altezza
// della riga del percorso; le schede e i riquadri cominciano dopo la banda.
//
// ⚙ non è qui: sta in fondo alla barra laterale e nella banda (`sidebarFootDraw`, del motore).
//
// La barra del titolo è della finestra (barra laterale, profili, schede, pulsanti di sistema); la
// riga del percorso di quello che si guarda (navigazione, preferito, anteprima). ◨ apre
// e chiude l'anteprima dove sta; ˅ accanto, come la metà di un pulsante doppio, apre il menu della
// posizione (a destra o in basso).
//
// La cornice (area non client, pulsanti di sistema – □ ×, menu di sistema, icona della finestra) è
// del motore: core/chrome.cpp. Qui i pulsanti di [z]f e ciò che dice al motore quali punti della
// barra del titolo sono suoi (appTitleHit).

// La vista (Dettagli, Elenco, Icone) non è qui: sta nella barra di stato, accanto ai contatori
enum ChromeId { CH_SIDEBAR = CH_APP,                                    // barra del titolo, a sinistra: la barra laterale (CH_MIN, CH_MAX, CH_CLOSE: del motore)
               CH_BACK, CH_FWD, CH_UP,                                  // riga del percorso, a sinistra
               CH_STAR, CH_PREVIEW_POS, CH_PREVIEW,                     // a destra
               CH_PROFILE,                                              // dopo ▯ nella barra del titolo; con la barra chiusa nella banda: i profili
               CH_GROUP_FAV, CH_GROUP_PC };                             // solo a barra chiusa, nella banda sotto i profili: ☆ Preferiti, il monitor Questo PC

// Rettangoli dei pulsanti (coordinate client). Quelli della barra del titolo (▯, profili, – □ ×)
// sono della finestra: in alto a sinistra e in alto a destra, in qualunque riquadro. Quelli della
// riga del percorso sono del riquadro di App (DESIGN §7)
static bool chromeRect(int id, float& x, float& y, float& w, float& h) {
    float X1 = A.rowX1;
    // La finestra del confronto (DESIGN §10) non ha barra laterale, profili, banda né anteprima: non ci sono i
    // pulsanti che le riguardano, e nemmeno ☆ (le cartelle del confronto non si aggiungono ai preferiti)
    if (A.cmpWin && (id == CH_SIDEBAR || id == CH_PROFILE || id == CH_GROUP_FAV || id == CH_GROUP_PC || id == CH_STAR || id == CH_PREVIEW_POS || id == CH_PREVIEW)) return false;
    switch (id) {
    case CH_SIDEBAR: x = 0; y = 0; w = A.btnW; h = A.tabH; return true;
    case CH_PROFILE:
        if (A.sidebar.visible) { x = A.btnW; y = 0; w = A.profW; h = A.tabH; return true; } // dopo ▯
        x = 0; y = A.tabH; w = A.profW; h = A.topH; return true; // nella banda, all'altezza della riga del percorso
    case CH_GROUP_FAV: case CH_GROUP_PC: // un glifo per gruppo, uno sotto l'altro sotto i profili: larghi come loro
        if (A.sidebar.visible) return false; // a barra aperta i gruppi sono i titoli della barra
        x = 0; y = A.tabH + A.topH * (float)(1 + id - CH_GROUP_FAV); w = A.profW; h = A.topH;
        { // carattere grande e finestra bassa: il glifo non copre ⚙, che sta in fondo alla banda (e ha la precedenza)
            float ox, oy, ow, oh;
            if (sidebarOptionsRect(ox, oy, ow, oh) && y + h > oy) return false;
        }
        return true;
    case CH_BACK: case CH_FWD: case CH_UP: // a sinistra: ← → ↑
        x = A.paneX + px(ui::GAP_S) + (id - CH_BACK) * A.navW; y = A.pathY + floorf((A.topH - A.rowH) * 0.5f);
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
    return chromeSysRect(id, x, y, w, h); // – □ ×
}

static int chromeHit(int px_, int py) {
    for (int id = CH_MIN; id <= CH_GROUP_PC; id++) {
        float x, y, w, h;
        if (chromeRect(id, x, y, w, h) && px_ >= x && px_ < x + w && py >= y && py < y + h) return id;
    }
    return CH_NONE;
}

static bool chromeEnabled(int id) {
    switch (id) {
    case CH_BACK: return !A.back.empty();
    case CH_FWD:  return !A.fwd.empty();
    case CH_UP: {
        if (!A.cur || A.cur->path.empty() || uncShareRoot(A.cur->path)) return false;
        if (A.cmpWin) { // alle cartelle di partenza del confronto ↑ è spento: goUp non farebbe niente
            std::wstring parent, child;
            return parentOf(A.cur->path, parent, child) && cmpWinStays(parent);
        }
        return true;
    }
    case CH_STAR: return A.cur && !A.cur->path.empty();
    }
    return true;
}

static int favIndex(const std::wstring& path); // sidebar.cpp

// ▯, Ctrl+B, opzioni: mostra o nasconde la barra laterale (la lista si sposta: niente hover vecchio)
static void sidebarToggle() {
    if (A.cmpWin) { notice(L"La finestra del confronto non ha la barra laterale", true); return; }
    A.hover = -1;
    // sidebarShow salva e toglie l'hover della barra; una finestra stretta non ha posto per la barra e
    // per la fila di schede: si allarga
    sidebarShow(!A.sidebar.visible);
    if (A.sidebar.visible && !g_inPane && !g_paneOther) panesFit();
}

// I pulsanti che portano in un'altra cartella: ← → ↑, i profili e, a barra chiusa, i gruppi (le voci della barra)
static bool chromeLeaves(int id) {
    return id == CH_BACK || id == CH_FWD || id == CH_UP || id == CH_PROFILE || id == CH_GROUP_FAV || id == CH_GROUP_PC;
}

static void chromeExec(int id) {
    if (!chromeEnabled(id)) return;
    switch (id) {
    case CH_PROFILE: profMenuOpen(false); break;
    case CH_GROUP_FAV: case CH_GROUP_PC: sideGroupMenuOpen(id - CH_GROUP_FAV); break; // col clic, come ogni menu della suite
    case CH_SIDEBAR: sidebarToggle(); break;
    case CH_MIN: case CH_MAX: case CH_CLOSE: chromeSysExec(id); break;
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

// --- i richiami della cornice del motore (core/chrome.cpp) -----------------------------------
// Un punto della barra del titolo che è di [z]f (il resto è spazio vuoto, per trascinare la finestra):
// i suoi pulsanti; nelle file in alto di tutti i riquadri, le schede di quello sotto il punto, anche
// non attivo (le guarda nel suo PaneOn), e il bordo tra due riquadri, che si trascina
static bool appTitleHit(int x, int y) {
    if (chromeHit(x, y) != CH_NONE) return true;
    if (paneEdgeAt(x, y) >= 0) return true;
    int k = paneAt(x, y);
    bool closeHit, plusHit;
    PaneOn on(k);
    return tabHit(x, y, &closeHit, &plusHit) >= 0 || plusHit;
}

// Il mouse si muove nella barra del titolo fuori dall'area client, o ne esce: le schede tornano alla
// loro larghezza quando il mouse lascia la barra (dai pulsanti di sistema al bordo destro nessuna uscita in mezzo)
static void appTitleNcMouse() { titleHoldCheck(); }

// --- disegno ---------------------------------------------------------------------------
// Il fondo di un pulsante della barra sotto il mouse (a, dissolvenza): arrotondato e rientrato di
// GAP_XS; ▯, profili, "+" delle schede, i pulsanti della barra degli strumenti e i glifi della
// tendina dei profili. Quelli di sistema sono a filo (drawChromeSys)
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
    if (CH.pressed == id && en && live) a = 1;
    if (id == CH_PREVIEW_POS && live && A.menu.open && A.menu.kind == MENU_PREVIEW_POS) a = 1; // col suo menu aperto, come "›" nel percorso
    if ((id == CH_GROUP_FAV || id == CH_GROUP_PC) && A.menu.open && A.menu.kind == MENU_SIDEGROUP && A.menu.target == id - CH_GROUP_FAV) a = 1; // acceso finché il suo menu è aperto, come ˅ di ◨ e i profili
    if (a > 0) drawChromeBg(x, y, w, h, toolbar ? C_HOVER : C_HOVER_STRONG, a);
    uint32_t col = !en ? C_FAINT : (toolbar ? C_DIM : C_TEXT);
    uint32_t cp = 0;
    switch (id) {
    case CH_SIDEBAR: cp = IC_SIDEBAR; col = A.sidebar.visible ? C_TEXT : C_DIM; break; // aperta: come ◨ con l'anteprima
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
    // Gli stessi glifi dei titoli della barra aperta, in C_DIM come ▯ a barra chiusa
    case CH_GROUP_FAV: cp = IC_STAR; col = C_DIM; break;
    case CH_GROUP_PC:  cp = IC_THIS_PC; col = C_DIM; break;
    }
    drawUiIcon(x, y, w, h, cp, col);
}

// Profili: [icona nome], con la ˅ sull'angolo dell'icona (drawUiIconMenu: il pulsante apre solo la
// tendina) e il fondo dei pulsanti sotto il mouse e a tendina aperta. L'icona è C_ACCENT con un
// profilo in uso, la scelta attiva (DESIGN comune §7); il nome resta C_TEXT. Senza profilo in uso (o
// senza spazio per il nome) solo l'icona; nella banda (barra chiusa, larga un pulsante) al centro.
// Sotto c'è C_TABBAR, nella barra del titolo e nella banda: il ritaglio dietro la ˅ lo rifà
static void drawChromeProfile() {
    float x, y, w, h;
    chromeRect(CH_PROFILE, x, y, w, h);
    float a = hoverAlpha(CH.fade, CH_PROFILE);
    if (A.menu.open && A.menu.kind == MENU_PROFILE) a = 1;
    if (a > 0) drawChromeBg(x, y, w, h, C_HOVER_STRONG, a);
    uint32_t col = A.profile.empty() ? C_TEXT : C_ACCENT, over = a > 0 ? fadeA(C_HOVER_STRONG, a) : 0;
    if (!A.sidebar.visible || A.profNameW <= 0) { // senza nome al centro del pulsante, quadrato come ▯ (titleLayout)
        drawUiIconMenu(x, y, w, h, IC_PROFILE, col, C_TABBAR, over);
        return;
    }
    float iw = uiIconMenuW(IC_PROFILE), cx = x + px(ui::GAP_S); // icona e ˅, come in titleLayout
    drawUiIconMenu(cx, y, iw, h, IC_PROFILE, col, C_TABBAR, over);
    cx += iw + px(ui::GAP_S); // il nome: la larghezza la decide titleLayout, con lo spazio della barra laterale
    drawText(cx, y + floorf((h - F.lineH) * 0.5f), A.profile.c_str(), (int)A.profile.size(), C_TEXT, cx + A.profNameW);
}

static void drawChromeTitle(double dt) {
    chromeFrame(dt); // la dissolvenza dell'hover, di tutti i pulsanti della cornice
    if (!A.cmpWin) { // quella del confronto non ha né ▯, né profili, né la banda
        drawChromeButton(CH_SIDEBAR, false);
        drawChromeProfile();
        drawChromeButton(CH_GROUP_FAV, false); // solo a barra chiusa (chromeRect)
        drawChromeButton(CH_GROUP_PC, false);
    }
    drawChromeSys(); // – □ ×
}

static void drawChromeToolbar() {
    drawChromeButton(CH_BACK, true);
    drawChromeButton(CH_FWD, true);
    drawChromeButton(CH_UP, true);
    drawChromeButton(CH_STAR, true);
    drawChromeButton(CH_PREVIEW_POS, true);
    drawChromeButton(CH_PREVIEW, true);
}
