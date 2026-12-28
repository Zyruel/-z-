// La barra laterale (docs/core/DESIGN.md §7, "Barra laterale"): la colonna a sinistra della finestra,
// dalle righe in alto fino in fondo, con titoli di sezione e voci. Il motore ha lo stato (UI.sidebar:
// aperta, larghezza scelta, scorrimento, elemento sotto il mouse con la dissolvenza), la superficie
// col bordo, il titolo con la freccia, la voce (fondo della corrente e dell'hover, pillola, icona,
// testo a destra, barra d'uso, nome), il bordo per il gesto dei bordi del motore e, se l'app ha le
// opzioni, la barra in fondo con ⚙ e la banda che resta a barra nascosta.
// Il contenuto è dell'app: quali sezioni e voci, in che ordine, gli indici di hover, l'hit test (con
// sidebarContentY, sidebarSectionH e UI.sidebar.itemH) e ciò che una voce ha in più, disegnato tra la
// voce e il nome (in [z]f il cestino dei preferiti, "Togli?", il glifo "non raggiungibile").
// Dopo core/table-cols.cpp (tableEdgeSet). [[maybe_unused]]: un'app può non usarle tutte (in [z]t niente
// nota né freccia di una voce), e zig avviserebbe.
// Includerla dice a core/settings.cpp che l'app ha la barra laterale: solo allora impostazioni.txt
// ha barra_laterale e barra_laterale_larghezza. Per questo va prima di settings.cpp.
#ifdef ZF_SETTINGS_INCLUDED
#error "core/sidebar.cpp va incluso prima di core/settings.cpp: le chiavi della barra laterale in impostazioni.txt dipendono da ZF_SIDEBAR"
#endif
#define ZF_SIDEBAR

// Le due chiavi della barra laterale di una finestra in un testo "chiave=valore" (impostazioni.txt;
// in [z]f anche il blocco di una sessione salvata o di un profilo): il
// testo e la lettura con i loro limiti in un posto solo, così il file delle impostazioni e le sessioni
// restano d'accordo. La lettura dice se la chiave era sua. La larghezza fuori da SIDE_MIN…COL_MAX
// (un numero scritto a mano sbagliato) si scarta; il massimo vero lo decide la finestra (sidebarLayout)
[[maybe_unused]] static std::string sidebarSettingsText() {
    const bool shown = UI.sidebar.savedVisible < 0 ? UI.sidebar.visible : UI.sidebar.savedVisible != 0; // ui.h
    return std::string("barra_laterale=") + (shown ? "1" : "0") + "\r\n"
         + "barra_laterale_larghezza=" + std::to_string(lroundf(UI.sidebar.width)) + "\r\n";
}
[[maybe_unused]] static bool sidebarSettingsKey(const std::wstring& k, const std::wstring& v) {
    if (k == L"barra_laterale") UI.sidebar.visible = v != L"0";
    else if (k == L"barra_laterale_larghezza") {
        int n = _wtoi(v.c_str());
        if (n >= (int)ui::SIDE_MIN && n <= (int)ui::COL_MAX) UI.sidebar.width = (float)n;
    }
    else return false;
    return true;
}

// La larghezza massima: una parte della finestra e quello che lascia keep (lo spazio che serve
// all'app a destra; in [z]f il minimo dei riquadri), mai sotto SIDE_MIN. Si ferma lei, non l'app
[[maybe_unused]] static float sidebarMaxW(float keep) {
    return std::max(px(ui::SIDE_MIN), std::min(floorf(G.w * ui::SIDE_MAX), (float)G.w - keep));
}

// La larghezza della banda (la barra nascosta): quella di un pulsante della barra del titolo, così ⚙
// resta dov'era e i pulsanti che l'app ci disegna in alto stanno sulla stessa colonna
[[maybe_unused]] static float sidebarBandW() { return UI.tabH; }

static void sidebarOptionsHover(int x, int y); // più sotto, con ⚙; sidebarLayout ne rifà l'hover

// A ogni layout: la barra da top a bottom, le voci alte una riga; keep come in sidebarMaxW. opts: l'app
// ha le opzioni, e la barra ha in fondo la sua barra alta come quelle delle app (UI.statusH) con ⚙;
// nascosta, resta la banda (sidebarBandW) fino in fondo. Senza opzioni niente di tutto questo: nascosta
// w è 0. Con la banda w non è 0 a barra nascosta: l'app disegna le voci e cerca il bordo solo se
// UI.sidebar.visible (sidebarIn e sidebarEdgeAt lo fanno già). Il layout può spostare ⚙ sotto un mouse
// fermo (finestra più alta, banda che torna barra): l'hover di ⚙ si rifà dall'ultimo punto dato a
// sidebarOptionsHover, senza aspettare il movimento successivo (se l'app non la chiama mentre il mouse
// si muove, per esempio con un menu aperto, il punto può essere vecchio: ⚙ si spegne al movimento dopo)
[[maybe_unused]] static void sidebarLayout(float top, float bottom, float keep, bool opts = false) {
    Sidebar& s = UI.sidebar;
    s.top = top;
    s.bottom = bottom;
    s.opts = opts;
    s.listBottom = opts && s.visible ? std::max(top, bottom - UI.statusH) : bottom;
    s.itemH = UI.rowH;
    s.maxW = sidebarMaxW(keep);
    s.w = s.visible ? std::min(px(s.width), s.maxW) : (opts ? sidebarBandW() : 0);
    sidebarOptionsHover(s.optsX, s.optsY);
}

// Aprire o nascondere (in [z]f ▯ e la sua scorciatoia): l'app rifà poi il suo layout
[[maybe_unused]] static void sidebarShow(bool on) {
    Sidebar& s = UI.sidebar;
    if (s.visible == on) return;
    s.visible = on;
    s.hover = -1;
    hoverFadeMoved(s.fade, -1);
    // ⚙ non si muove (barra o banda), e s.w e s.opts cambiano solo nel layout che l'app rifà subito:
    // l'hover di ⚙ lo rifà sidebarLayout
    settingsSave();
    UI.dirty = true;
}

[[maybe_unused]] static float sidebarSectionH() { return floorf(UI.sidebar.itemH * ui::SIDE_SECTION_H); }
// Dove comincia il contenuto, con lo scorrimento: la prima sezione dell'app sta qui
[[maybe_unused]] static float sidebarContentY() { return UI.sidebar.top - floorf(UI.sidebar.scroll); }
// La colonna delle frecce dei titoli, a destra: anche quella di una voce che apre un ramo (in [z]f
// "Questo PC") e degli elementi che l'app mette in fondo alla voce
[[maybe_unused]] static float sidebarChevronX() { return UI.sidebar.w - 1 - px(ui::SIDE_PAD) - F.lineH; }

// Il punto è sulle voci della barra (sotto le righe in alto e sopra la barra in fondo; a barra nascosta,
// banda compresa, mai). Il piede con ⚙ non è «dentro la barra» per scelta: ⚙ ha il suo test
// (sidebarOptionsAt) e un'app che prova solo x < UI.sidebar.w lo deve fare prima, come [z]f (DESIGN §7)
[[maybe_unused]] static bool sidebarIn(int x, int y) {
    const Sidebar& s = UI.sidebar;
    return s.visible && x >= 0 && x < s.w && y >= s.top && y < s.listBottom;
}

// --- scorrimento: contentH è l'altezza di tutto il contenuto, che conosce l'app ---------------------
[[maybe_unused]] static float sidebarScrollMax(float contentH) {
    return std::max(0.0f, contentH - (UI.sidebar.listBottom - UI.sidebar.top));
}
// Il contenuto è cambiato (una sezione chiusa, voci tolte): lo scorrimento resta dentro
[[maybe_unused]] static void sidebarScrollClamp(float contentH) {
    Sidebar& s = UI.sidebar;
    s.scroll = std::max(0.0f, std::min(s.scroll, sidebarScrollMax(contentH)));
}
// La rotellina (lines scatti, in su positivi) sopra la barra la scorre: true se era sopra. L'hover
// della voce ora sotto il mouse lo rifà l'app
[[maybe_unused]] static bool sidebarWheel(int x, int y, float lines, float contentH) {
    if (!sidebarIn(x, y)) return false;
    Sidebar& s = UI.sidebar;
    s.scroll = std::min(sidebarScrollMax(contentH), std::max(0.0f, s.scroll - lines * s.itemH * ui::WHEEL_LINES));
    UI.dirty = true;
    return true;
}

// L'elemento sotto il mouse (l'indice dell'app, -1 nessuno)
[[maybe_unused]] static void sidebarHoverSet(int h) {
    if (h == UI.sidebar.hover) return;
    UI.sidebar.hover = h;
    UI.dirty = true;
}

// --- il bordo: si trascina con il gesto dei bordi del motore (tableDragStart/Move/End) -------------
// L'E dell'app, per il suo indice del bordo della barra, dà chosen = sidebarChosen(), shown =
// sidebarShown(), before = true (il bordo sta a destra di ciò che comanda), set = sidebarWidthSet e
// poi il suo layout. Per tutta l'altezza della barra, COL_GRIP per lato; la banda non ha bordo da trascinare
[[maybe_unused]] static bool sidebarEdgeAt(int x, int y) {
    const Sidebar& s = UI.sidebar;
    float grip = px(ui::COL_GRIP);
    return s.visible && s.w > 0 && y >= s.top && y < s.bottom && x >= s.w - grip && x < s.w + grip;
}
[[maybe_unused]] static float& sidebarChosen() { return UI.sidebar.width; }
[[maybe_unused]] static float sidebarShown() { return UI.sidebar.w; }
[[maybe_unused]] static void sidebarWidthSet(float w) {
    UI.sidebar.w = tableEdgeSet(UI.sidebar.width, w, px(ui::SIDE_MIN), UI.sidebar.maxW);
}
// Doppio clic sul bordo: la larghezza predefinita
[[maybe_unused]] static void sidebarEdgeReset() {
    UI.sidebar.width = ui::SIDE_W;
    settingsSave();
    UI.dirty = true;
}

// --- disegno ---------------------------------------------------------------------------------------
// La penna scende lungo la barra: ogni sezione, voce o nota la sposta in basso della sua altezza;
// lo spazio tra due gruppi l'app lo aggiunge a y (in [z]f GAP_L prima di "Questo PC")
struct SidebarPen { float y, w, pad; };

// La superficie fino in fondo, il bordo a destra (C_SEL_EDGE mentre si trascina: edgeHot) e la
// dissolvenza dell'hover. Prima di tutto il resto della barra
[[maybe_unused]] static SidebarPen sidebarDrawBegin(double dt, bool edgeHot) {
    Sidebar& s = UI.sidebar;
    float h = s.bottom - s.top;
    rect(0, s.top, s.w, h, C_TABBAR);
    rect(s.w - 1, s.top, 1, h, edgeHot ? C_SEL_EDGE : C_LINE);
    hoverFadeUpdate(s.fade, s.hover, dt);
    return SidebarPen{ sidebarContentY(), s.w - 1, px(ui::SIDE_PAD) };
}

[[maybe_unused]] static bool sidebarSeen(float y, float h) { return y + h > UI.sidebar.top && y < UI.sidebar.listBottom; }

// La freccia ˅ (aperto) o › (chiuso) nella colonna delle frecce, alta h da y: C_FAINT, C_DIM sotto il mouse
[[maybe_unused]] static void sidebarChevron(float y, float h, bool open, bool hot) {
    drawFoldArrow(sidebarChevronX(), y, (float)F.lineH, h, open, hot);
}

// Il titolo di una sezione: il nome in C_DIM (C_TEXT sotto il mouse) e la freccia; il clic lo
// gestisce l'app (apre o chiude, e lo ricorda). glyph (un codice IC_*, 0 = nessuno): il glifo prima del
// nome, nella colonna delle icone delle voci (larga I.size) e del colore del nome: così il nome parte
// dove parte quello di una voce senza rientro, e di tanto si accorcia
[[maybe_unused]] static void sidebarSection(SidebarPen& p, const wchar_t* t, bool hot, bool open, uint32_t glyph = 0) {
    float sh = sidebarSectionH();
    if (sidebarSeen(p.y, sh)) {
        float off = floorf((sh - F.lineH) * 0.5f) + px(ui::GAP_XS);
        float nx = p.pad;
        if (glyph) {
            float gw = (float)I.size;
            drawUiIcon(p.pad, p.y + px(ui::GAP_XS), gw, sh, glyph, hot ? C_TEXT : C_DIM);
            nx += gw + px(ui::GAP_M);
        }
        drawFoldName(nx, p.y + off, t, (int)wcslen(t), hot, p.w - p.pad - UI.rowH);
        sidebarChevron(p.y + px(ui::GAP_XS), sh, open, hot);
    }
    p.y += sh;
}

// Una riga di sola nota in C_DIM (in [z]f i preferiti vuoti: la scorciatoia che li aggiunge)
[[maybe_unused]] static void sidebarNote(SidebarPen& p, const std::wstring& t, float indent = 0) {
    Sidebar& s = UI.sidebar;
    if (sidebarSeen(p.y, s.itemH)) drawText(p.pad + indent, p.y + floorf((s.itemH - F.lineH) * 0.5f), t, C_DIM, p.w - p.pad);
    p.y += s.itemH;
}

// Una voce. id è l'indice dell'app (hover e dissolvenza); right, dove finisce lo spazio del testo (0:
// fino al margine; in [z]f "Questo PC" lo ferma prima della sua freccia). La corrente ha il fondo
// C_SEL e la pillola; parent (la voce contiene la corrente: in [z]f l'unità della cartella aperta)
// solo la pillola, attenuata. rightText in C_DIM a destra (in [z]f lo spazio libero), used da 0 a 1:
// la barra d'uso sotto il nome (C_ERR oltre USE_FULL; < 0 nessuna). keepTail: le lettere finali del nome
// che restano anche quando non ci sta (drawTextKeepTail; in [z]f " (C:)"). glyph (un codice IC_*, 0 =
// nessuno) sta al posto dell'icona della shell, nello stesso riquadro e rientro, del colore del nome
struct SidebarRow {
    int id = -1;
    const IconEntry* icon = nullptr;
    uint32_t glyph = 0;
    uint32_t iconCol = 0;       // 0: C_ICON
    float indent = 0, right = 0;
    bool current = false, parent = false;
    std::wstring rightText;
    float used = -1;
    int keepTail = 0;
};
// Dove l'app disegna ciò che la voce ha in più: y della voce, il testo da textOff, il nome finisce
// a right (l'app lo sposta a sinistra di ciò che mette in fondo)
struct SidebarRowAt { float y, textOff, right; };

// extra(SidebarRowAt&) disegna ciò che è dell'app, dopo la voce e prima del nome (non chiamato per
// una voce fuori vista)
template <class Extra> static void sidebarRow(SidebarPen& p, const SidebarRow& r, const std::wstring& label, Extra&& extra) {
    Sidebar& s = UI.sidebar;
    float ih = s.itemH;
    if (!sidebarSeen(p.y, ih)) { p.y += ih; return; }
    float y = p.y, textOff = floorf((ih - F.lineH) * 0.5f);
    float bx = px(ui::GAP_S), bw = p.w - px(ui::GAP_M), br = px(ui::R_S);
    float ha = hoverAlpha(s.fade, r.id);
    if (r.current) rrect(bx, y, bw, ih, br, C_SEL);
    else if (ha > 0) rrect(bx, y, bw, ih, br, fadeA(C_HOVER, ha));
    if (r.current || r.parent) { // la pillola, come la navigazione di Windows 11
        float pw = px(ui::PILL_W), ph = floorf(ih * 0.5f);
        rrect(bx, y + floorf((ih - ph) * 0.5f), pw, ph, pw * 0.5f, r.current ? C_SEL_EDGE : C_SEL_EDGE_PARENT);
    }
    float iconS = (float)I.size;
    if (r.glyph) drawUiIcon(p.pad + r.indent, y, iconS, ih, r.glyph, r.current ? C_TEXT : C_DIM);
    else if (r.icon) drawIcon(p.pad + r.indent, y + floorf((ih - iconS) * 0.5f), *r.icon, r.iconCol ? r.iconCol : C_ICON);
    float tx = p.pad + r.indent + iconS + px(ui::GAP_M);
    SidebarRowAt at{ y, textOff, r.right > 0 ? r.right : p.w - p.pad };
    bool bar = r.used >= 0;
    float lift = bar ? px(ui::GAP_XS) : 0; // il testo sale per lasciare posto alla barra d'uso
    if (!r.rightText.empty()) {
        float fw = (float)textWidth(r.rightText);
        drawText(at.right - fw, y + textOff - lift, r.rightText, r.current ? C_DIM_SEL : C_DIM);
        at.right -= fw + px(ui::GAP_M);
    }
    if (bar) { // dal nome al margine, estremità arrotondate
        float bw2 = p.w - p.pad - tx, bh = std::max(1.0f, px(ui::EDGE)), by = y + ih - bh - px(ui::GAP_XS);
        float used = std::min(1.0f, r.used);
        rrect(tx, by, bw2, bh, bh * 0.5f, C_LINE);
        rrect(tx, by, std::max(bh, floorf(bw2 * used)), bh, bh * 0.5f, used > ui::USE_FULL ? C_ERR : C_SCROLL);
    }
    extra(at);
    drawTextKeepTail(tx, y + textOff - lift, label, r.keepTail, r.current ? C_TEXT : C_DIM, at.right);
    p.y += ih;
}
[[maybe_unused]] static void sidebarRow(SidebarPen& p, const SidebarRow& r, const std::wstring& label) {
    sidebarRow(p, r, label, [](SidebarRowAt&) {});
}

// --- le opzioni: ⚙ in fondo a sinistra (DESIGN §7, "Barra laterale") ----------------------------------
// Con sidebarLayout(…, opts = true) la barra ha in fondo la sua barra, alta UI.statusH, e a barra nascosta
// resta la banda; ⚙ sta nello stesso punto nell'una e nell'altra. Il clic lo gestisce l'app (come quello
// delle voci): sidebarOptionsAt dice se è su ⚙ e l'app apre le sue opzioni

// Dove sta ⚙: a sinistra, largo quanto la banda (senza il suo bordo), alto come le barre in fondo. false
// se l'app non ha le opzioni
[[maybe_unused]] static bool sidebarOptionsRect(float& x, float& y, float& w, float& h) {
    const Sidebar& s = UI.sidebar;
    if (!s.opts || s.w <= 0) return false;
    x = 0;
    w = sidebarBandW() - 1;
    h = UI.statusH;
    y = s.bottom - h;
    return true;
}

[[maybe_unused]] static bool sidebarOptionsAt(int x, int y) {
    float bx, by, bw, bh;
    return sidebarOptionsRect(bx, by, bw, bh) && x >= bx && x < bx + bw && y >= by && y < by + bh;
}

// Il mouse in (x, y) (x < 0: è uscito): l'hover di ⚙
[[maybe_unused]] static void sidebarOptionsHover(int x, int y) {
    UI.sidebar.optsX = x;
    UI.sidebar.optsY = y;
    bool on = x >= 0 && sidebarOptionsAt(x, y);
    if (on != UI.sidebar.optsHot) { UI.sidebar.optsHot = on; UI.dirty = true; }
}

// La barra in fondo (con la linea C_LINE sopra, come le barre in fondo delle app: continua con la loro) e
// ⚙; a barra nascosta la banda intera. Dopo le voci: la barra in fondo copre ciò che scorre sotto. badge: c'è una
// versione nuova (updBadge, del motore: la passa l'app, che sa se ha l'aggiornamento), un pallino su ⚙
[[maybe_unused]] static void sidebarFootDraw(double dt, bool badge) {
    Sidebar& s = UI.sidebar;
    hoverFadeUpdate(s.optsFade, s.optsHot ? 0 : -1, dt);
    float bx, by, bw, bh;
    if (!sidebarOptionsRect(bx, by, bw, bh)) return;
    if (s.visible) {
        rect(0, by, s.w - 1, bh, C_TABBAR);
        rect(0, by, s.w - 1, 1, C_LINE);
    } else {
        rect(0, s.top, s.w, s.bottom - s.top, C_TABBAR);
        rect(s.w - 1, s.top, 1, s.bottom - s.top, C_LINE);
    }
    float a = hoverAlpha(s.optsFade, 0);
    if (a > 0) {
        float g = px(ui::GAP_XS);
        rrect(bx + g, by + g, bw - g * 2, bh - g * 2, px(ui::R_S), fadeA(C_HOVER_STRONG, a));
    }
    drawUiIcon(bx, by, bw, bh, IC_SETTINGS, C_TEXT);
    if (badge) {
        float b = px(ui::BADGE), in = px(ui::BADGE_INSET);
        rrect(floorf(bx + bw - in - b * 0.5f), floorf(by + in - b * 0.5f), b, b, b * 0.5f, C_ACCENT);
    }
}
