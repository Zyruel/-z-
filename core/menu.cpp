// Il menu della suite: disegnato come il resto dell'interfaccia, si apre in un frame (UI.menu,
// docs/core/DESIGN.md, "Menu"). Il motore lo misura, lo mette nella finestra, lo scorre, lo disegna e
// ne segue mouse e tastiera; le voci le mette l'app (menuAdd, menuSep, poi menuPlace) e la scelta la
// esegue l'app (appMenuExec). Le voci con una parte disegnata dall'app: appMenuItemDraw. A richiesta
// (UI.menu.search) ha in cima una casella di ricerca che restringe le voci mentre si scrive.
//
// Posizione e indice: le funzioni qui sotto parlano di posizioni, il posto di una voce tra quelle che
// si vedono (first, visible); l'app e hot parlano di indici in items. Senza casella sono lo stesso
// numero (menuAt); con la casella la posizione è un posto in UI.menu.shown.

static thread_local bool g_menuByKey = false; // la voce che si sta eseguendo è stata scelta da tastiera (menuKey)

// Nel menu a comparsa (UI.popupWin, core/popup.cpp) la scelta non va all'app: la ricorda la finestra
static void popupChosen(int i);

static void menuClose() {
    if (!UI.menu.open) return;
    UI.menu.open = false;
    UI.menu.pressed = false;
    UI.dirty = true;
    if (UI.menuWin) PostMessageW(UI.hwnd, WM_CLOSE, 0, 0); // una finestra che è solo un menu: chiuso il menu, chiude
}

// Le voci che il menu mostra: tutte, o con la casella quelle di shown
static int menuCount() { const PopupMenu& m = UI.menu; return m.searching ? (int)m.shown.size() : (int)m.items.size(); }
static int menuAt(int p) { const PopupMenu& m = UI.menu; return m.searching ? m.shown[p] : p; }
static int menuPos(int i) { // la posizione della voce i; -1 se la ricerca non la mostra
    const PopupMenu& m = UI.menu;
    if (!m.searching) return i;
    auto it = std::lower_bound(m.shown.begin(), m.shown.end(), i); // shown cresce: è in ordine di items
    return it != m.shown.end() && *it == i ? (int)(it - m.shown.begin()) : -1;
}
static bool menuPick(int p) { const MenuItem& it = UI.menu.items[menuAt(p)]; return it.id && it.enabled; } // la voce si sceglie

// Un menu che scorre mostra le voci che stanno nella sua altezza. I separatori sono più bassi delle
// voci, così quante voci si vedono dipende da dove si è scorso: si contano a ogni passo
static float menuItemH(int p) { const PopupMenu& m = UI.menu; return m.items[menuAt(p)].id ? m.ih : m.sepH; }
static int menuFitFrom(int first) { // quante voci da first stanno nel menu
    const PopupMenu& m = UI.menu;
    int n = menuCount();
    float room = m.h - m.top - m.vpad + 0.5f, h = 0;
    int i = first;
    for (; i < n && h + menuItemH(i) <= room; i++) h += menuItemH(i);
    return i > first ? i - first : std::min(1, n);
}
static int menuFirstFor(int last) { // la prima voce da cui si vede fino a last compresa
    const PopupMenu& m = UI.menu;
    float room = m.h - m.top - m.vpad + 0.5f, h = menuItemH(last);
    int first = last;
    while (first > 0 && h + menuItemH(first - 1) <= room) h += menuItemH(--first);
    return first;
}

// Un menu scorso non comincia con un separatore (una linea come prima riga): si va alla voce dopo,
// o, salendo (up), a quella prima, altrimenti la rotellina in su si fermerebbe sul separatore
static int menuTopAt(int first, bool up) {
    const PopupMenu& m = UI.menu;
    int n = menuCount();
    if (first <= 0 || first >= n || m.items[menuAt(first)].id) return first;
    return up ? first - 1 : std::min(first + 1, n - 1); // due separatori di fila non ci sono (menuSep)
}
static int menuMaxFirst() { int n = menuCount(); return n ? menuTopAt(menuFirstFor(n - 1), false) : 0; }

// Altezza in pixel delle voci da a (compresa) a b (esclusa)
static float menuSpanH(int a, int b) {
    float h = 0;
    for (int i = a; i < b; i++) h += menuItemH(i);
    return h;
}

// La barra di scorrimento (drawMenu) in pixel: le voci visibili cambiano scorrendo, perché i
// separatori sono più bassi, e contate in voci il cursore cambierebbe lunghezza. La parte visibile è
// quella dell'ultima posizione, così il cursore è lungo sempre uguale e in fondo arriva in fondo.
// Totale e ultima pagina li calcola menuPlace (menuScrollMeasure): non cambiano scorrendo
static void menuScrollMeasure() {
    PopupMenu& m = UI.menu;
    m.allH = menuSpanH(0, menuCount());
    m.lastPageH = m.allH - menuSpanH(0, menuMaxFirst());
}
static void menuScrollPx(float& first, float& visible, float& n) {
    const PopupMenu& m = UI.menu;
    n = m.allH;
    first = m.visible < menuCount() ? menuSpanH(0, m.first) : 0; // solo un menu che scorre
    visible = m.lastPageH;
}

// La voce sotto il cursore da tastiera resta nella parte visibile di un menu che scorre
static void menuEnsureVisible() {
    PopupMenu& m = UI.menu;
    if (m.items.empty()) return;
    if (!menuCount()) { m.first = 0; m.visible = 0; return; } // la ricerca non lascia niente
    int p = menuPos(m.hot);
    if (p >= 0 && p < m.first) m.first = p;
    else if (p >= m.first + m.visible) m.first = menuTopAt(menuFirstFor(p), false);
    m.first = std::max(0, std::min(m.first, menuMaxFirst()));
    m.visible = menuFitFrom(m.first);
}

// Rotellina sopra un menu che scorre
static void menuScroll(int lines) {
    PopupMenu& m = UI.menu;
    int maxFirst = menuMaxFirst();
    m.first = std::min(maxFirst, menuTopAt(std::max(0, std::min(maxFirst, m.first + lines)), lines < 0));
    m.visible = menuFitFrom(m.first);
    UI.dirty = true;
}

// La scorciatoia accanto alla voce viene dalla tabella delle scorciatoie dell'app (shortcutFor). note:
// testo al posto della scorciatoia, per uno stato ("attivo")
static void menuAdd(const wchar_t* label, int id, bool enabled = true, const wchar_t* note = nullptr) {
    UI.menu.items.push_back(MenuItem{ label, note ? note : shortcutFor(id), id, enabled });
}
static void menuSep() {
    if (!UI.menu.items.empty() && UI.menu.items.back().id != 0) UI.menu.items.push_back(MenuItem{ L"", L"", 0, false });
}

// --- la ricerca ---------------------------------------------------------------------------------
// La lettera senza maiuscole, una per unità UTF-16: le posizioni del testo cercato e di quello
// segnato coincidono. Le ASCII senza chiamate a Windows (un menu da 10 000 voci ne legge milioni)
static wchar_t menuFold(wchar_t c) {
    if (c < 128) return c >= L'A' && c <= L'Z' ? (wchar_t)(c + 32) : c;
    return (wchar_t)(ULONG_PTR)CharLowerW((LPWSTR)(ULONG_PTR)c);
}
// Dove q (già senza maiuscole, non vuoto) compare in s; -1 se non c'è
static int menuFind(const wchar_t* s, const std::wstring& q) {
    int n = (int)wcslen(s), k = (int)q.size();
    for (int i = 0; i + k <= n; i++) {
        if (menuFold(s[i]) != q[0]) continue;
        int j = 1;
        while (j < k && menuFold(s[i + j]) == q[j]) j++;
        if (j == k) return i;
    }
    return -1;
}
// Le voci che il testo lascia: senza testo tutte, i separatori compresi; col testo quelle (non i
// separatori) con la scritta nell'etichetta o a destra
static void menuFilter() {
    PopupMenu& m = UI.menu;
    m.query = m.field.text;
    for (wchar_t& c : m.query) c = menuFold(c);
    m.shown.clear();
    m.shown.reserve(m.items.size());
    for (int i = 0; i < (int)m.items.size(); i++) {
        const MenuItem& it = m.items[i];
        if (m.query.empty() || (it.id && (menuFind(it.label, m.query) >= 0 || menuFind(it.keys, m.query) >= 0)))
            m.shown.push_back(i);
    }
}
// Il testo della casella è cambiato: l'app può riordinare o aggiungere voci (appMenuQuery), poi
// restano quelle che lo contengono, dall'inizio, con la prima attiva in evidenza (Invio la sceglie)
static void menuQueryChanged() {
    PopupMenu& m = UI.menu;
    if (!UI.popupWin) appMenuQuery();
    menuFilter();
    m.first = 0;
    m.hot = -1;
    for (int p = 0; p < menuCount(); p++) if (menuPick(p)) { m.hot = menuAt(p); break; }
    hoverFadeMoved(m.fade, m.hot); // la prima riga è un'altra voce: non sfuma dalla voce di prima
    menuEnsureVisible();
    menuScrollMeasure();
    UI.dirty = true;
}
// Testo nella casella: un carattere scritto (menuChar) o gli appunti incollati (l'app lo chiama
// quando WM_APP_CLIPTEXT ha come target &UI.menu.field). false: il menu non ha la casella
static bool menuInsert(const std::wstring& s) {
    PopupMenu& m = UI.menu;
    if (!m.open || !m.searching) return false;
    if (s.empty()) return true; // appunti occupati o senza testo (Ctrl+V): insert toglierebbe la selezione senza mettere niente
    m.field.insert(s);
    menuQueryChanged();
    return true;
}
// WM_CHAR a menu aperto, dall'app. true: era per la casella. maybe_unused: un'app senza menu con
// ricerca non la chiama
[[maybe_unused]] static bool menuChar(wchar_t c) {
    if (c < 32 || c == 127) return false;
    return menuInsert(std::wstring(1, c));
}
// Ctrl+X nella casella del menu: il testo è già tolto; se gli appunti non lo prendono (WM_APP_CLIPSET)
// torna, e la ricerca con lui. c.target è &UI.menu.field solo per il Taglia di quella casella. true se
// l'ha rimesso; l'avviso dell'esito (clipSetNotice) è dell'app
[[maybe_unused]] static bool menuClipRestore(const ClipSet& c) {
    PopupMenu& m = UI.menu;
    // c.gen e cutGen: solo l'esito dell'ultimo Ctrl+X di questa casella (la riga vuota di un altro menu aperto nel
    // frattempo, con lo stesso testo di dopo, non lo riceve: set la azzera)
    if (c.skipped || c.ok || c.target != &m.field || !m.open || !m.searching || m.field.text != c.after ||
        c.at > (int)m.field.text.size() || !c.gen || c.gen != m.field.cutGen)
        return false;
    m.field.restoreCut(c.at, c.text);
    menuQueryChanged();
    return true;
}
// Clic sulla casella: il cursore va lì (shift: la selezione si allunga; dbl: la parola). true se il
// clic era suo, e il menu resta com'è
[[maybe_unused]] static bool menuFieldPress(int x, int y, bool shift, bool dbl) {
    PopupMenu& m = UI.menu;
    if (!m.open || !m.searching || !m.field.at(x, y)) return false;
    m.field.press(x, shift, dbl);
    UI.dirty = true;
    return true;
}

// Le voci sono pronte: il menu si misura e si apre in (cx, cy), nella finestra. fromKeyboard: la voce
// attiva è quella scelta da chi apre il menu, o la prima attiva. t0: quando è cominciata l'apertura (F12)
static void menuPlace(float cx, float cy, bool fromKeyboard, double t0) {
    PopupMenu& m = UI.menu;
    // search e maxRows sono una richiesta per questo menu: si leggono qui e si azzerano, così non restano
    // accesi nel menu dopo, chiuso o sostituito da una strada che non passa da menuClose
    m.searching = m.search;
    int maxRows = m.maxRows;
    m.search = false;
    m.maxRows = 0;
    m.ih = UI.rowH;
    m.sepH = px(ui::MENU_SEP);
    m.pad = px(ui::MENU_PAD_X);
    m.vpad = px(ui::MENU_PAD_Y);
    // Con la casella, in cima: alta una voce, con il margine attorno; le voci cominciano sotto
    m.top = m.vpad + (m.searching ? m.ih + m.vpad : 0);
    float lw = 0, kw = 0, body = 0;
    bool icons = false, seps = false;
    int rows = 0;
    // Misura tutte le voci, anche quelle che la ricerca nasconderà: la larghezza non cambia mentre si scrive
    for (const MenuItem& it : m.items) {
        if (!it.id) { body += m.sepH; seps = true; continue; }
        lw = std::max(lw, (float)textWidth(it.label));
        kw = std::max(kw, (float)textWidth(it.keys));
        if (it.icon) icons = true;
        body += m.ih;
        rows++;
    }
    m.iconW = icons ? (float)I.size + px(ui::GAP_M) : 0;
    float w = lw + kw + m.iconW + m.pad * 2 + (kw > 0 ? px(ui::MENU_KEYS_GAP) : 0);
    if (m.searching) w = std::max(px(ui::MENU_SEARCH_W_MIN), std::min(px(ui::MENU_SEARCH_W_MAX), w)); // la casella ha spazio; una scritta lunga si tronca
    m.w = floorf(std::min((float)G.w - px(ui::GAP_S), w));
    if (m.searching) { m.field.set(L"", 0, 0); menuFilter(); } // da capo a ogni apertura: tutte le voci
    // Troppe voci per la finestra (o per maxRows): si mostrano quelle che stanno e si scorre (voce per
    // voce). Senza separatori il menu è alto un numero intero di voci; con i separatori quante se ne
    // vedono cambia scorrendo (menuFitFrom) e il menu prende tutta l'altezza che ha. L'altezza è
    // quella di tutte le voci e non cambia scrivendo: il menu non si muove né salta
    float below = G.h - px(ui::GAP_S) - cy, above = cy - px(ui::GAP_S);
    float room = std::max(below, above) - m.top - m.vpad; // per le voci
    int cap = maxRows ? maxRows : m.searching ? ui::MENU_SEARCH_ROWS : 0;
    if (cap && rows > cap) room = std::min(room, cap * m.ih);
    float h = body;
    if (h > room) h = seps ? floorf(room) : std::max(1, (int)(room / m.ih)) * m.ih;
    m.h = m.top + h + m.vpad;
    m.first = 0;
    m.visible = menuFitFrom(0);
    menuScrollMeasure();
    // Dentro la finestra: se non c'è spazio sotto si apre verso l'alto, a destra verso sinistra
    float edge = px(ui::GAP_XS); // mai a filo del bordo della finestra
    m.x = cx + m.w > G.w - edge ? std::max(edge, cx - m.w) : cx;
    m.y = cy + m.h > G.h - edge ? std::max(edge, cy - m.h) : cy;
    m.x = floorf(m.x);
    m.y = floorf(m.y);
    // Da tastiera resta la voce scelta da chi apre il menu; m.hot = -1 per la prima attiva
    if (!fromKeyboard) m.hot = -1;
    if (fromKeyboard && m.hot < 0)
        for (int p = 0; p < menuCount(); p++) if (menuPick(p)) { m.hot = menuAt(p); break; }
    menuEnsureVisible();
    m.open = true;
    m.openedAt = nowMs();
    m.fade = HoverFade(); // le voci del menu di prima non sono queste
    m.pressed = false;
    if (!UI.popupWin) appMenuOpened();
    UI.dirty = true;
    UI.ourMenuMs = nowMs() - t0;
}

static bool menuInside(int x, int y) {
    const PopupMenu& m = UI.menu;
    return x >= m.x && x < m.x + m.w && y >= m.y && y < m.y + m.h;
}

// Indice della voce sotto il punto (solo voci attive), -1 altrimenti
static int menuHit(int x, int y) {
    const PopupMenu& m = UI.menu;
    if (!menuInside(x, y)) return -1;
    float yy = m.y + m.top;
    for (int p = m.first; p < m.first + m.visible && p < menuCount(); p++) {
        const MenuItem& it = m.items[menuAt(p)];
        float hh = it.id ? m.ih : m.sepH;
        if (y >= yy && y < yy + hh) return (it.id && it.enabled) ? menuAt(p) : -1;
        yy += hh;
    }
    return -1;
}

// La voce i è stata scelta (clic o Invio): se è una voce attiva, la esegue l'app
static void menuExec(int i) {
    const PopupMenu& m = UI.menu;
    if (i < 0 || i >= (int)m.items.size() || !m.items[i].id || !m.items[i].enabled) return;
    if (UI.popupWin) popupChosen(i);
    else appMenuExec(i);
}

static void menuKey(WPARAM vk) {
    // Un modificatore da solo non è una scelta: Shift premuto per "Sposta nel Cestino" al clic
    // chiudeva il menu, e il clic finiva nella lista come Shift+clic. Alt da solo arriva qui con Ctrl
    // (WM_KEYDOWN), o come WM_SYSKEYDOWN dal menu a comparsa (popupProc): non chiude nemmeno lui. Né il
    // tasto Windows: l'elenco è quello di «Vai a» (keyIsModifier, core/base.h), Win+Maiusc+S non chiude il menu
    if (keyIsModifier(vk)) return;
    PopupMenu& m = UI.menu;
    if (!UI.popupWin && appMenuKey(vk)) return; // un menu con una parte dell'app (in [z]f la casella del nome di un profilo)
    // Con la casella: frecce, Pag, Home, Fine e Invio sono delle voci, Esc chiude, ogni altro tasto
    // della casella (cursore, Canc, Ctrl+A/C/X/V) e le lettere non chiudono: arrivano scritte da menuChar
    if (m.searching && vk != VK_ESCAPE && vk != VK_UP && vk != VK_DOWN && vk != VK_PRIOR && vk != VK_NEXT &&
        vk != VK_HOME && vk != VK_END && vk != VK_RETURN) {
        std::wstring before = m.field.text;
        m.field.key(UI.hwnd, vk, GetKeyState(VK_CONTROL) < 0, GetKeyState(VK_SHIFT) < 0);
        if (m.field.text != before) menuQueryChanged();
        UI.dirty = true;
        return;
    }
    int n = menuCount();
    if (vk == VK_UP || vk == VK_DOWN) {
        int d = vk == VK_DOWN ? 1 : -1, p = menuPos(m.hot);
        if (p < 0) p = d > 0 ? -1 : 0; // nessuna voce attiva: la prima o l'ultima (prima Su andava alla penultima)
        for (int k = 0; k < n; k++) {
            p = (p + d + n) % n;
            if (menuPick(p)) { m.hot = menuAt(p); break; }
        }
        menuEnsureVisible();
        UI.dirty = true;
    } else if (vk == VK_PRIOR || vk == VK_NEXT || vk == VK_HOME || vk == VK_END) {
        int step = vk == VK_PRIOR ? -m.visible : vk == VK_NEXT ? m.visible : vk == VK_HOME ? -n : n;
        int p0 = menuPos(m.hot);
        int p = std::max(0, std::min(n - 1, (p0 < 0 ? 0 : p0) + step));
        // Su un separatore o una voce spenta: la prima voce attiva nella direzione del passo, se no
        // in quella opposta (all'estremo del menu). Senza, PagGiù lì non faceva niente
        int d = step > 0 ? 1 : -1, j = p;
        while (j >= 0 && j < n && !menuPick(j)) j += d;
        if (j < 0 || j >= n) for (j = p; j >= 0 && j < n && !menuPick(j); j -= d) {}
        if (j >= 0 && j < n) m.hot = menuAt(j);
        menuEnsureVisible();
        UI.dirty = true;
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        g_menuByKey = true;
        menuExec(m.hot);
        g_menuByKey = false;
    } else {
        menuClose(); // Esc o qualsiasi altro tasto che non sia un modificatore
    }
}

// Le lettere trovate di s (n caratteri) nel testo della casella, una per carattere come vuole
// drawTextMarked; nullptr se la ricerca non c'è o non la trova
static const uint8_t* menuMarked(std::vector<uint8_t>& v, const wchar_t* s, int n) {
    const PopupMenu& m = UI.menu;
    if (!m.searching || m.query.empty()) return nullptr;
    int at = menuFind(s, m.query);
    if (at < 0) return nullptr;
    v.assign((size_t)n + 1, 0);
    std::fill(v.begin() + at, v.begin() + std::min(n, at + (int)m.query.size()), (uint8_t)1);
    return v.data();
}

static void drawMenu(double dt) {
    PopupMenu& m = UI.menu;
    hoverFadeUpdate(m.fade, m.hot, dt);
    if (!UI.popupWin) appMenuFrame(dt);
    PanelEnter e = panelEnter(m.openedAt, ui::DUR_MENU);
    float k = e.k;
    float textOff = floorf((m.ih - F.lineH) * 0.5f);
    float my = m.y - e.dy;
    drawPanel(m.x, my, m.w, m.h, px(ui::R_M), k);
    if (m.searching) drawField(m.field, m.x + m.vpad, my + m.vpad, m.w - m.vpad * 2, m.ih, L"Cerca…", k);
    float y = my + m.top;
    int n = menuCount();
    if (m.searching && !n)
        drawText(m.x + m.pad, y + textOff, L"Nessun risultato", fadeA(C_FAINT, k), m.x + m.w - m.pad);
    static thread_local std::vector<uint8_t> markLabel, markKeys;
    uint32_t markCol = fadeA(C_ACCENT, k);
    int end = std::min(n, m.first + m.visible);
    for (int p = m.first; p < end; p++) {
        int i = menuAt(p);
        const MenuItem& it = m.items[i];
        if (!it.id) {
            rect(m.x + m.pad * 0.5f, y + floorf(m.sepH * 0.5f), m.w - m.pad, 1, fadeA(C_LINE, k));
            y += m.sepH;
            continue;
        }
        int kn = (int)wcslen(it.keys);
        float keysX = m.x + m.w - m.pad - (kn ? textWidth(it.keys, kn) : 0);
        float textEnd = kn ? keysX - px(ui::GAP_M) : m.x + m.w - m.pad;
        if (!UI.popupWin && appMenuItemDraw(i, y, k, textEnd, false) < 0) { y += m.ih; continue; } // la riga l'ha disegnata l'app
        float tx = drawPanelItem(m.x, m.w, y, m.ih, m.pad, hoverAlpha(m.fade, i), it.icon,
                                 i < (int)m.paths.size() ? &m.paths[i] : nullptr, it.dim, m.iconW, k);
        if (!UI.popupWin) textEnd = appMenuItemDraw(i, y, k, textEnd, true);
        uint32_t tc = !it.enabled ? C_FAINT : it.dim ? C_FAINT : C_TEXT;
        int ln = (int)wcslen(it.label);
        bool marks = it.enabled && !it.dim; // una voce spenta con lettere d'accento sembrerebbe attiva
        drawTextMarked(tx, y + textOff, it.label, ln, fadeA(tc, k), textEnd, marks ? menuMarked(markLabel, it.label, ln) : nullptr, markCol);
        if (kn) drawTextMarked(keysX, y + textOff, it.keys, kn, fadeA(!it.enabled ? C_FAINT : i == m.hot ? C_DIM_SEL : C_DIM, k),
                               1e9f, marks ? menuMarked(markKeys, it.keys, kn) : nullptr, markCol);
        y += m.ih;
    }
    float sFirst, sVisible, sN; // in pixel (menuScrollPx)
    menuScrollPx(sFirst, sVisible, sN);
    drawPanelScroll(m.x + m.w, my + m.top, m.h - m.top - m.vpad, (int)lroundf(sFirst), (int)lroundf(sVisible), (int)lroundf(sN), k);
}
