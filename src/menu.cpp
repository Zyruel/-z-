// [z]f — menu contestuale nostro: voci essenziali, si apre in un frame.
//
// "Altre opzioni…" (o Shift+clic destro, Shift+F10) apre il menu completo della shell,
// che costa 200–400 ms per via delle estensioni installate: per questo non è il predefinito
// (lo diventa con l'opzione "Menu completo di Windows", A.shellMenu).

// I comandi (MenuId) stanno in app.h, perché anche i tooltip ne mostrano le scorciatoie.

static thread_local int g_dropChoice = 0; // voce scelta nel menu del trascinamento col tasto destro (0: nessuna)
// Quando un clic ha eseguito una voce o chiuso il menu da fuori: il secondo clic di un doppio clic
// arriva a menu chiuso e non deve aprire la voce della lista che intanto è sotto il mouse (come
// GT.closedAt per "Vai a" e OP.closedAt per le opzioni)
static thread_local double g_menuClickAt = -1e18;

static void menuClose() {
    if (!A.menu.open) return;
    A.menu.open = false;
    A.menu.pressed = false;
    A.dirty = true;
    if (A.menuWin) PostMessageW(A.hwnd, WM_CLOSE, 0, 0); // il menu del launcher è la sua finestra: chiuso il menu, chiude
}

// Un menu che scorre mostra le voci che stanno nella sua altezza. I separatori sono più bassi delle
// voci, così quante voci si vedono dipende da dove si è scorso: si contano a ogni passo
static float menuItemH(int i) { const PopupMenu& m = A.menu; return m.items[i].id ? m.ih : m.sepH; }
static int menuFitFrom(int first) { // quante voci da first stanno nel menu
    const PopupMenu& m = A.menu;
    float room = m.h - m.vpad * 2 + 0.5f, h = 0;
    int i = first;
    for (; i < (int)m.items.size() && h + menuItemH(i) <= room; i++) h += menuItemH(i);
    return std::max(1, i - first);
}
static int menuFirstFor(int last) { // la prima voce da cui si vede fino a last compresa
    const PopupMenu& m = A.menu;
    float room = m.h - m.vpad * 2 + 0.5f, h = menuItemH(last);
    int first = last;
    while (first > 0 && h + menuItemH(first - 1) <= room) h += menuItemH(--first);
    return first;
}

// Un menu scorso non comincia con un separatore (una linea come prima riga): si va alla voce dopo,
// o, salendo (up), a quella prima, altrimenti la rotellina in su si fermerebbe sul separatore
static int menuTopAt(int first, bool up) {
    const PopupMenu& m = A.menu;
    int n = (int)m.items.size();
    if (first <= 0 || first >= n || m.items[first].id) return first;
    return up ? first - 1 : std::min(first + 1, n - 1); // due separatori di fila non ci sono (menuSep)
}
static int menuMaxFirst() { return menuTopAt(menuFirstFor((int)A.menu.items.size() - 1), false); }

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
    PopupMenu& m = A.menu;
    m.allH = menuSpanH(0, (int)m.items.size());
    m.lastPageH = m.allH - menuSpanH(0, menuMaxFirst());
}
static void menuScrollPx(float& first, float& visible, float& n) {
    const PopupMenu& m = A.menu;
    n = m.allH;
    first = m.visible < (int)m.items.size() ? menuSpanH(0, m.first) : 0; // solo un menu che scorre
    visible = m.lastPageH;
}

// La voce sotto il cursore da tastiera resta nella parte visibile di un menu che scorre
static void menuEnsureVisible() {
    PopupMenu& m = A.menu;
    if (m.items.empty()) return;
    if (m.hot >= 0 && m.hot < m.first) m.first = m.hot;
    else if (m.hot >= m.first + m.visible) m.first = menuTopAt(menuFirstFor(m.hot), false);
    m.first = std::max(0, std::min(m.first, menuMaxFirst()));
    m.visible = menuFitFrom(m.first);
}

// Rotellina sopra un menu che scorre
static void menuScroll(int lines) {
    PopupMenu& m = A.menu;
    int maxFirst = menuMaxFirst();
    m.first = std::min(maxFirst, menuTopAt(std::max(0, std::min(maxFirst, m.first + lines)), lines < 0));
    m.visible = menuFitFrom(m.first);
    A.dirty = true;
}

// La scorciatoia accanto alla voce viene da kShortcuts. note: testo al posto della scorciatoia,
// per uno stato ("attivo")
static void menuAdd(const wchar_t* label, int id, bool enabled = true, const wchar_t* note = nullptr) {
    A.menu.items.push_back(MenuItem{ label, note ? note : shortcutFor(id), id, enabled });
}
static void menuSep() {
    if (!A.menu.items.empty() && A.menu.items.back().id != 0) A.menu.items.push_back(MenuItem{ L"", L"", 0, false });
}

// Cartella selezionata (singola) come percorso completo, "" altrimenti
static std::wstring selectedFolder() {
    if (!A.cur) return L"";
    std::vector<uint32_t> sel = selectedEntries();
    if (sel.size() != 1 || !(A.cur->e[sel[0]].attr & FILE_ATTRIBUTE_DIRECTORY)) return L"";
    return joinPath(A.cur->path, A.cur->name(A.cur->e[sel[0]]));
}

// Ciò che va tra i preferiti dalla selezione (singola): una cartella o un file, "" altrimenti. Non un
// file dentro uno zip, che per aprirsi va estratto, né un'unità di Questo PC
static std::wstring selectedFav(bool& file) {
    file = false;
    std::wstring f = selectedFolder();
    if (!f.empty() || !A.cur || A.cur->zipLen || A.cur->isDrives) return f;
    std::vector<uint32_t> sel = selectedEntries();
    if (sel.size() != 1) return L"";
    file = true;
    return joinPath(A.cur->path, A.cur->name(A.cur->e[sel[0]]));
}

static void menuPlace(float cx, float cy, bool fromKeyboard, double t0);

// Menu di una voce della barra laterale (i = indice di sideHit) o di una scheda
static void menuOpenSide(float cx, float cy, int i) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_SIDE;
    m.target = i;
    const SideItem* it = sideItem(i);
    if (!it) return;
    m.side = *it;
    menuAdd(L"Apri", M_SIDE_OPEN);
    // Un preferito-file non va in una scheda: la sua cartella sì, come "Apri percorso file" di un
    // collegamento nella lista (scelta di Zyruel)
    if (favPlain(*it)) menuAdd(L"Apri percorso file", M_SIDE_REVEAL);
    else menuAdd(L"Apri in nuova scheda", M_NEWTAB);
    menuSep();
    std::wstring remote, local;
    if (sideOff(*it) && sideNetTarget(*it, remote, local)) menuAdd(L"Ricollega\x2026", M_NET_RECONNECT, !g_netBusy);
    if (it->path.empty()) { // Questo PC
        menuAdd(L"Connetti unità di rete\x2026", M_NET_CONNECT, !g_netBusy);
        menuAdd(L"Aggiungi percorso di rete\x2026", M_NET_PLACE); // le parole di Windows, come la voce sopra
        menuAdd(L"Proprietà", M_SIDE_PROPS);
    } else {
        bool fav = !it->drive && !it->place;
        if (fav) {
            menuAdd(L"Sposta su", M_SIDE_UP, i > 0);
            menuAdd(L"Sposta giù", M_SIDE_DOWN, i + 1 < (int)A.favs.size());
        }
        // Togli, Disconnetti, Elimina: da soli, prima di Proprietà come nel menu della lista
        SideRemove r = sideRemove(*it);
        if (r.label) { menuSep(); menuAdd(r.label, r.id, r.on); }
        if (!fav) { menuSep(); menuAdd(L"Proprietà", M_SIDE_PROPS); }
    }
    menuPlace(cx, cy, false, t0);
}
// Clic sul glifo di una voce non raggiungibile (sideOffAt): ricollegarla o toglierla, sotto il glifo
static void menuOpenSideOff(int i) {
    double t0 = nowMs();
    const SideItem* it = sideItem(i);
    if (!it) return;
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_SIDE;
    m.target = i;
    m.side = *it;
    std::wstring remote, local;
    if (sideNetTarget(*it, remote, local)) menuAdd(L"Ricollega\x2026", M_NET_RECONNECT, !g_netBusy); // non per una lettera che non c'è
    SideRemove r = sideRemove(*it);
    if (r.label) { menuSep(); menuAdd(r.label, r.id, r.on); }
    float rowY = sideItemY(i);
    menuPlace(sideGlyphX(i), rowY + A.sideItemH, false, t0);
    // Sotto non ci sta: sopra la riga, non sopra il glifo. Il secondo clic di un doppio clic cadrebbe
    // nel menu e al rilascio eseguirebbe la voce lì sotto ("Disconnetti", che Ctrl+Z non annulla)
    if (m.y < rowY + A.sideItemH) m.y = std::max(px(ui::GAP_XS), floorf(rowY - m.h));
}

static void menuOpenTab(float cx, float cy, int i) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_TAB;
    m.target = i;
    menuAdd(L"Nuova scheda", M_TAB_NEW);
    menuAdd(L"Nuova finestra", M_NEW_WINDOW);
    menuSep();
    menuAdd(L"Dividi a destra", M_SPLIT_RIGHT); // il riquadro attivo, sulla stessa cartella (DESIGN §7)
    menuAdd(L"Dividi in basso", M_SPLIT_DOWN);
    menuSep();
    menuAdd(L"Chiudi scheda", M_TAB_CLOSE);
    menuAdd(L"Chiudi le altre schede", M_TAB_OTHERS, A.tabs.size() > 1);
    menuPlace(cx, cy, false, t0);
}

// Menu del testo dell'anteprima (tasto destro sul testo, o tasto Menu con la tastiera lì): come
// in ogni testo di Windows, Copia (spenta senza selezione) e Seleziona tutto
static void menuOpenText(float cx, float cy, bool fromKeyboard) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_TEXT;
    m.target = -1;
    m.hot = -1; // quella del menu di prima: da tastiera menuPlace la terrebbe, anche oltre le due voci
    menuAdd(L"Copia", M_TEXT_COPY, pvTextHasSel());
    menuAdd(L"Seleziona tutto", M_TEXT_ALL);
    menuPlace(cx, cy, fromKeyboard, t0);
}

// Rilascio col tasto destro: cosa fare dei file. allowed: effetti che la sorgente permette;
// preferred: quello che farebbe un trascinamento normale, già evidenziato come la voce
// predefinita di Explorer.
static void menuOpenDrop(float cx, float cy, DWORD allowed, DWORD preferred) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_DROP;
    m.target = -1;
    menuAdd(L"Copia qui", M_DROP_COPY, (allowed & DROPEFFECT_COPY) != 0);
    menuAdd(L"Sposta qui", M_DROP_MOVE, (allowed & DROPEFFECT_MOVE) != 0);
    menuAdd(L"Crea collegamento qui", M_DROP_LINK, (allowed & DROPEFFECT_LINK) != 0);
    menuSep();
    menuAdd(L"Annulla", M_DROP_CANCEL);
    m.hot = preferred == DROPEFFECT_MOVE ? 1 : preferred == DROPEFFECT_LINK ? 2 : 0;
    if (!m.items[m.hot].enabled) m.hot = -1; // menuPlace sceglie la prima voce attiva
    menuPlace(cx, cy, true, t0);
}

// Dettagli ↔ Icone: la voce mostra la scorciatoia della vista in cui porta. Tutte le viste sono
// nel menu della vista, nella barra di stato (menuOpenView)
static void menuAddView() {
    if (A.zoom == ZOOM_DETAILS) menuAdd(L"Mostra come icone", M_ICONS_M);
    else menuAdd(L"Mostra come dettagli", M_VIEW_DETAILS);
}

// Menu della vista, dal suo controllo nella barra di stato: la vista attuale ha il segno di spunta
// (le icone solo se lo zoom è uno dei tre delle scorciatoie). Si apre sopra il controllo, allineato
// al suo bordo destro (cx): le voci vanno dalla più grande alla più piccola, così Dettagli, la più
// usata, è la più vicina al controllo
static const struct { const wchar_t* label; int id, zoom; } kViews[] = {
    { L"Icone grandi", M_ICONS_L, ZOOM_LARGE }, { L"Icone medie", M_ICONS_M, ZOOM_MEDIUM }, { L"Icone piccole", M_ICONS_S, ZOOM_SMALL },
    { L"Elenco", M_VIEW_LIST, ZOOM_LIST }, { L"Dettagli", M_VIEW_DETAILS, ZOOM_DETAILS },
};
static void menuOpenView(float cx, float cy) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_VIEW;
    m.target = -1;
    for (const auto& v : kViews) {
        menuAdd(v.label, v.id);
        if (v.zoom == A.zoom) m.items.back().icon = 3;
    }
    menuPlace(cx, cy, false, t0);
    if (m.x + m.w > cx) { m.x = std::max(px(ui::GAP_XS), floorf(cx - m.w)); } // allineato a destra anche se ci starebbe
    // Sopra anche se sotto ci sarebbe posto: con l'anteprima in basso la barra di stato non è in fondo
    if (m.y >= cy && cy - m.h >= px(ui::GAP_XS)) m.y = floorf(cy - m.h);
}

// ˅ accanto a ◨: dove sta l'anteprima, con la spunta sulla posizione attuale (come il menu della
// vista). Vale anche ad anteprima chiusa: la si ritrova lì quando si apre. Sotto il pulsante,
// allineato al suo bordo destro (right, top)
static void menuOpenPreview(float right, float top) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_PREVIEW_POS;
    m.target = -1;
    // Alt+Shift+P alterna le due posizioni: la scorciatoia sta sulla voce dove porterebbe
    const wchar_t* swap = shortcutFor(M_PREVIEW_SWAP);
    menuAdd(L"A destra", M_PREVIEW_RIGHT, true, A.prevBottom ? swap : L"");
    if (!A.prevBottom) m.items.back().icon = 3;
    menuAdd(L"In basso", M_PREVIEW_BOTTOM, true, A.prevBottom ? L"" : swap);
    if (A.prevBottom) m.items.back().icon = 3;
    menuPlace(right, top, false, t0);
    if (m.x + m.w > right) m.x = std::max(px(ui::GAP_XS), floorf(right - m.w));
}

// Le colonne che si vedono ora (bit per COL_*): nella lista le colonne di Dettagli o, in Elenco e
// Icone, le etichette per ordinare; nell'anteprima di una cartella le sue colonne di Dettagli (senza
// Destinazione, a destra solo Dimensione). Il menu delle colonne le confronta prima e dopo un clic:
// un clic che non cambia niente sullo schermo lo dice un avviso (DESIGN §7, Avvisi)
static uint32_t colShownNow() {
    uint32_t m = 0;
    for (int c : kColOrder)
        if (A.zoom == ZOOM_DETAILS ? colWanted(c, false) : colSortLabel(c)) m |= 1u << c;
    if (ListPane* p = A.prevOpen ? pvPane() : nullptr) {
        PaneScope ps(p);
        if (A.zoom == ZOOM_DETAILS)
            for (int c : kColOrder) if (c != COL_LINK && colWanted(c, !A.prevBottom)) m |= 1u << c;
    }
    return m;
}

// Tasto destro sull'intestazione: le colonne, nell'ordine dello schermo, con la spunta su quelle
// scelte. Nome non c'è: si vede sempre. In Questo PC Tipo (il tipo di unità) c'è sempre (colWanted):
// lì è spuntato e spento, perché toglierlo non cambierebbe niente; le altre valgono per le cartelle
static void menuOpenHeader(float cx, float cy) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_HEADER;
    m.target = -1;
    bool drives = A.cur && A.cur->isDrives;
    for (int c : kColOrder) {
        bool fixed = drives && c == COL_TYPE;
        menuAdd(kCols[c].title, M_COLUMN + c, !fixed);
        if (fixed || (A.colOn >> c & 1)) m.items.back().icon = 3;
    }
    if (!g_inPane && A.cur) { // l'anteprima di una cartella non ha gruppi
        menuSep();
        menuAdd(L"Raggruppa per…", M_GROUP_MENU);
    }
    menuPlace(cx, cy, false, t0);
}

// "Raggruppa per…": "Nessun gruppo" e le colonne per cui si raggruppa (colGroupable), con la spunta
// sulla scelta attuale; una scelta sola, quindi il clic chiude il menu. Si apre al posto del menu
// delle colonne (x, y: il suo angolo in alto a sinistra). Scelto da tastiera, con la prima voce attiva
static thread_local bool g_menuByKey = false; // la voce che si sta eseguendo è stata scelta da tastiera (menuKey)
static void menuOpenGroup(float x, float y) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_GROUP;
    m.target = -1;
    m.hot = -1; // quella del menu delle colonne non vale qui
    menuAdd(L"Nessun gruppo", M_GROUP + COL_NAME);
    if (!grouped()) m.items.back().icon = 3;
    for (int c : kColOrder) {
        if (!colGroupable(c, A.cur)) continue;
        menuAdd(kCols[c].title, M_GROUP + c);
        if (grouped() && A.groupCol == c) m.items.back().icon = 3;
    }
    menuPlace(x, y, g_menuByKey, t0);
}

// Menu del filtro di una colonna: le spunte vengono dal filtro (A.colFilter), "Tutti" quando la
// colonna non filtra. Si rifanno dopo ogni clic: il menu resta aperto (voci keep)
static void menuFilterChecks() {
    PopupMenu& m = A.menu;
    int c = m.target;
    for (size_t i = 0; i < m.items.size(); i++)
        m.items[i].icon = (i == 0 ? !A.colFilter.on(c) : colFilterHas(A.colFilter, c, m.vals[i])) ? 3 : 0;
}

// Imbuto accanto al titolo della colonna c: "Tutti", poi i valori presenti col numero di voci (al posto
// della scorciatoia), contate con gli altri filtri ma non con quello della colonna, così non cambiano
// mentre si spunta. Sotto l'intestazione, allineato all'imbuto (x)
static void menuOpenFilter(int c, float x) {
    double t0 = nowMs();
    if (!A.cur || !colFilterable(c)) return;
    PopupMenu& m = A.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    m.vals.clear();
    m.kind = MENU_FILTER;
    m.target = c;
    std::vector<uint32_t> vis;
    filterInto(vis, c);
    std::vector<ColCount> vals;
    colValues(c, A.cur, vis, A.colFilter, vals);
    auto add = [&](std::wstring label, int n, ColValue v) {
        m.labels.push_back(std::move(label));
        const wchar_t* l = m.labels.back().c_str();
        m.labels.push_back(withThousands((uint64_t)n));
        menuAdd(l, M_COLFILTER, true, m.labels.back().c_str());
        m.items.back().keep = true;
        m.vals.push_back(std::move(v));
    };
    add(L"Tutti", (int)vis.size(), ColValue{});
    for (ColCount& v : vals) {
        std::wstring label = colValueLabel(c, v.v); // prima: l'ordine degli argomenti non è garantito, e v.v si sposta
        add(std::move(label), v.n, std::move(v.v));
    }
    menuFilterChecks();
    menuPlace(x, A.listTop, false, t0);
    A.colFltMenuMs = nowMs() - t0;
    if (A.colFltMenuMs > ui::LOG_MSG) hitchLog("menu del filtro lento", (int)A.cur->e.size(), A.colFltMenuMs);
}

// Clic (o Invio) su una voce del menu del filtro: "Tutti" toglie il filtro della colonna, un valore
// si aggiunge o si toglie. La lista cambia subito, il menu resta
static void menuFilterToggle(int i) {
    PopupMenu& m = A.menu;
    int c = m.target;
    if (i == 0) A.colFilter.clear(c);
    else colFilterFlip(A.colFilter, c, m.vals[i]);
    menuFilterChecks();
    rebuildView(true);
    A.dirty = true;
}

// cx, cy: coordinate client; screenPt: per il menu della shell; fromKeyboard: evidenzia la prima voce
static void menuOpen(float cx, float cy, POINT screenPt, bool background, bool fromKeyboard) {
    double t0 = nowMs();
    PopupMenu& m = A.menu;
    m.items.clear();
    m.kind = MENU_LIST;
    m.target = -1;
    m.hot = -1; // quella del menu di prima: da tastiera si comincia dalla prima voce attiva
    m.background = background;
    m.screenPt = screenPt;
    bool drives = A.cur->isDrives;
    bool zip = A.cur->zipLen != 0; // dentro uno zip: si legge e si copia, niente si modifica, niente shell
    if (!background) {
        std::vector<uint32_t> sel = selectedEntries();
        bool single = sel.size() == 1;
        bool file = single && !(A.cur->e[sel[0]].attr & FILE_ATTRIBUTE_DIRECTORY);
        menuAdd(L"Apri", M_OPEN);
        if (file && !drives && !zip) menuAdd(L"Apri con…", M_OPENWITH);
        if (file && linkOf(A.cur, sel[0])) menuAdd(L"Apri percorso file", M_LINK_OPEN); // come Explorer
        if (!selectedFolder().empty()) menuAdd(L"Apri in nuova scheda", M_NEWTAB);
        bool favFile;
        std::wstring fav = selectedFav(favFile);
        if (!fav.empty()) menuAdd(favIndex(fav) >= 0 ? L"Togli dai preferiti" : L"Aggiungi ai preferiti", M_FAV_SEL);
        menuSep();
        if (!drives) {
            menuAdd(L"Taglia", M_CUT, !zip);
            menuAdd(L"Copia", M_COPY);
        }
        menuAdd(L"Copia percorso", M_COPYPATH);
        menuSep();
        if (!drives) { // valgono per la cartella mostrata, come sullo sfondo: non serve cercare uno spazio vuoto
            menuAdd(L"Nuova cartella", M_NEWFOLDER, !zip);
            menuAdd(L"Nuovo file", M_NEWFILE, !zip);
            menuSep();
        }
        // Le azioni che tolgono qualcosa vanno da sole, in fondo alle nostre e prima di Proprietà e
        // Altre opzioni…, così non si prendono per sbaglio al posto di quella accanto (DESIGN §7,
        // "Menu contestuale"; scelta di Zyruel)
        if (!drives) {
            menuAdd(L"Rinomina", M_RENAME, single && !zip);
            menuSep();
            menuAdd(L"Sposta nel Cestino", M_DELETE, !zip);
            menuSep();
        } else if (single) { // un'unità: il "togli" della sua voce nella barra ("Disconnetti" se è di rete)
            SideItem u;
            u.drive = true;
            u.driveType = (UINT)A.cur->e[sel[0]].size; // per le unità size è il tipo
            SideRemove r = sideRemove(u);
            if (r.label) { menuAdd(r.label, r.id, r.on); menuSep(); }
        }
    } else if (!drives) {
        menuAdd(L"Incolla", M_PASTE, !zip && clipHasFiles());
        menuAdd(undoLabel(false), M_UNDO, undoCan(false)); // dopo Incolla, come in Explorer
        if (undoCan(true)) menuAdd(undoLabel(true), M_REDO); // Ripeti solo quando c'è, come in Explorer
        menuAdd(L"Nuova cartella", M_NEWFOLDER, !zip);
        menuAdd(L"Nuovo file", M_NEWFILE, !zip);
        menuAdd(L"Aggiorna", M_REFRESH);
        menuAddView();
        menuSep();
        menuAdd(favIndex(A.cur->path) >= 0 ? L"Togli dai preferiti" : L"Aggiungi ai preferiti", M_FAV_TOGGLE);
        menuAdd(L"Copia percorso", M_COPYPATH);
        if (!zip) menuAdd(L"Apri terminale qui", M_TERMINAL);
        menuSep();
    } else {
        menuAdd(L"Aggiorna", M_REFRESH);
        menuAddView();
        menuSep();
        menuAdd(L"Connetti unità di rete\x2026", M_NET_CONNECT, !g_netBusy);
        menuAdd(L"Aggiungi percorso di rete\x2026", M_NET_PLACE);
        menuSep();
    }
    if (zip) { // la shell non vede dentro lo zip: niente Proprietà né menu di Windows
        if (!m.items.empty() && !m.items.back().id) m.items.pop_back(); // l'ultimo separatore
        menuPlace(cx, cy, fromKeyboard, t0);
        return;
    }
    if (!background || !drives) menuAdd(L"Proprietà", M_PROPS);
    menuAdd(L"Altre opzioni…", M_MORE, true, A.shellMenu ? L"" : nullptr); // con l'opzione Shift+F10 apre questo menu
    menuPlace(cx, cy, fromKeyboard, t0);
}

static void menuPlace(float cx, float cy, bool fromKeyboard, double t0) {
    PopupMenu& m = A.menu;
    // Aperto nel PaneScope dell'anteprima (sue voci, suo sfondo, sua vista): lì si eseguirà
    m.preview = g_inPane > 0;
    m.forPath = m.preview && A.cur ? A.cur->path : L""; // il percorso: una rilettura della cartella cambia il Listing
    m.ih = A.rowH;
    m.sepH = px(ui::MENU_SEP);
    m.pad = px(ui::MENU_PAD_X);
    m.vpad = px(ui::MENU_PAD_Y);
    float lw = 0, kw = 0, h = m.vpad * 2;
    bool icons = false, seps = false;
    for (const MenuItem& it : m.items) {
        if (!it.id) { h += m.sepH; seps = true; continue; }
        lw = std::max(lw, (float)textWidth(it.label, (int)wcslen(it.label)));
        kw = std::max(kw, (float)textWidth(it.keys, (int)wcslen(it.keys)));
        if (it.icon) icons = true;
        h += m.ih;
    }
    m.iconW = icons ? (float)I.size + px(ui::GAP_M) : 0;
    m.w = floorf(std::min((float)G.w - px(ui::GAP_S), lw + kw + m.iconW + m.pad * 2 + (kw > 0 ? px(ui::MENU_KEYS_GAP) : 0)));
    // Troppe voci per la finestra: si mostrano quelle che stanno e si scorre (voce per voce). Senza
    // separatori il menu è alto un numero intero di voci; con i separatori quante se ne vedono cambia
    // scorrendo (menuFitFrom) e il menu prende tutta l'altezza che ha
    m.first = 0;
    m.visible = (int)m.items.size();
    float below = G.h - px(ui::GAP_S) - cy, above = cy - px(ui::GAP_S), avail = std::max(below, above);
    if (h > avail) h = seps ? floorf(avail) : std::max(1, (int)((avail - m.vpad * 2) / m.ih)) * m.ih + m.vpad * 2;
    m.h = h;
    m.visible = menuFitFrom(0);
    menuScrollMeasure();
    // Dentro la finestra: se non c'è spazio sotto si apre verso l'alto, a destra verso sinistra
    float edge = px(ui::GAP_XS); // mai a filo del bordo della finestra
    m.x = cx + m.w > G.w - edge ? std::max(edge, cx - m.w) : cx;
    m.y = cy + m.h > G.h - edge ? std::max(edge, cy - m.h) : cy;
    m.x = floorf(m.x);
    m.y = floorf(m.y);
    // Da tastiera resta la voce scelta da chi apre il menu (Rilascio, briciole); m.hot = -1 per la prima attiva
    if (!fromKeyboard) m.hot = -1;
    if (fromKeyboard && m.hot < 0)
        for (int i = 0; i < (int)m.items.size(); i++) if (m.items[i].id && m.items[i].enabled) { m.hot = i; break; }
    menuEnsureVisible();
    m.open = true;
    m.openedAt = nowMs();
    m.fade = HoverFade(); // le voci del menu di prima non sono queste
    m.pressed = false;
    A.hover = A.groupHover = -1;
    A.dirty = true;
    A.ourMenuMs = nowMs() - t0;
}

static bool menuInside(int x, int y) {
    const PopupMenu& m = A.menu;
    return x >= m.x && x < m.x + m.w && y >= m.y && y < m.y + m.h;
}

// Indice della voce sotto il punto (solo voci attive), -1 altrimenti
static int menuHit(int x, int y) {
    const PopupMenu& m = A.menu;
    if (!menuInside(x, y)) return -1;
    float yy = m.y + m.vpad;
    for (int i = m.first; i < m.first + m.visible && i < (int)m.items.size(); i++) {
        float hh = m.items[i].id ? m.ih : m.sepH;
        if (y >= yy && y < yy + hh) return (m.items[i].id && m.items[i].enabled) ? i : -1;
        yy += hh;
    }
    return -1;
}

// Un processo da creare (procStart); fail è un testo fisso, l'avviso se non parte. Lo stesso per una
// finestra di [z]f che non parte (winRun): exe e cmd vuoti
struct ProcStart { HWND hwnd; std::wstring exe, cmd; const wchar_t* fail; };

static DWORD WINAPI procStartThread(void* p) {
    ProcStart* w = (ProcStart*)p;
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (CreateProcessW(w->exe.c_str(), &w->cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        delete w;
        return 0;
    }
    DWORD e = GetLastError();
    if (!PostMessageW(w->hwnd, WM_APP_STARTFAIL, e ? e : ERROR_GEN_FAILURE, (LPARAM)w)) delete w; // l'avviso dal thread UI (onStartFail)
    return 0;
}

// L'avviso di un processo nuovo o di una finestra di [z]f che non parte, dal thread UI: thread non
// creato, CreateProcessW o la finestra falliti. Il perché di errWhy parla di un file: si nomina
// l'eseguibile, se c'è. e 0: nessun codice di Windows, fail dice già il perché (Direct3D)
static void startFailed(const wchar_t* fail, const std::wstring& exe, DWORD e) {
    std::wstring t = fail;
    if (!exe.empty()) t += std::wstring(L", ") + leafOf(exe);
    if (e) t += std::wstring(L": ") + errWhy(e) + L" (codice " + std::to_wstring(e) + L")";
    notice(t, false);
}

static void onStartFail(DWORD e, ProcStart* w) {
    startFailed(w->fail, w->exe, e);
    delete w;
}

// Un processo nuovo, su un thread: crearlo (con l'antivirus che lo esamina) può costare decine di
// ms. exe il programma (Esplora file per uno zip), args dopo il suo percorso, e fail il testo
// dell'avviso se non parte il thread o il processo. Le finestre di [z]f non passano da qui: sono
// nello stesso processo (winOpenNew)
static void procStart(const std::wstring& args, const std::wstring& exe, const wchar_t* fail) {
    ProcStart* w = new ProcStart{ A.hwnd, exe, L"\"" + exe + L"\" " + args, fail };
    HANDLE h = CreateThread(nullptr, 0, procStartThread, w, 0, nullptr);
    DWORD e = GetLastError();
    if (h) { CloseHandle(h); return; }
    delete w;
    startFailed(fail, exe, e);
}

// Un comando, da una voce di menu o da un tasto di kShortcuts (onKey). Il contesto dice su cosa
// agisce: kind e target la voce della barra laterale o la scheda del menu, bg lo sfondo della
// lista, pt il punto del clic. Da tastiera: la selezione e la scheda attiva.
// shift: il comando viene da un tasto con Shift (Shift+Canc). Dal menu no, anche se Shift è ancora
// premuto quando si fa clic: "Sposta nel Cestino" deve andare sempre nel Cestino
struct CmdCtx { int kind = MENU_LIST, target = -1; bool bg = false, shift = false; POINT pt = { -1, -1 }; };

// La colonna col non si mostra più (menu delle colonne, o un'altra finestra: settingsFromOther). Un
// filtro che non si vede non resta: nemmeno nelle altre schede. Nemmeno l'ordine per quella colonna:
// la freccia andrebbe su Nome (colArrow) con le voci ancora in un altro ordine. Si torna per nome
// dalla A, in ogni scheda
static void colHidden(int col) {
    for (int i = 0; i < (int)A.tabs.size(); i++) {
        if (i == A.tab) continue; // il guscio della scheda attiva è vuoto: il suo stato è in App
        TabState& t = A.tabs[i];
        t.colFilter.clear(col); // (si rileggono tornando attive)
        if (t.sortCol == col) { t.sortCol = COL_NAME; t.sortDesc = false; t.resort = true; }
    }
    bool refilter = A.colFilter.on(col);
    if (refilter) A.colFilter.clear(col);
    if (A.sortCol == col) { A.sortCol = COL_NAME; A.sortDesc = false; resort(); } // rifà anche la vista
    else if (refilter) rebuildView(true);
}

static void menuRun(int id, const CmdCtx& c) {
    int kind = c.kind, target = c.target;
    bool bg = c.bg;
    POINT pt = c.pt;
    const SideItem* si = kind == MENU_SIDE ? sideItem(target) : nullptr;
    std::wstring sidePath = si ? si->path : L"";
    if (id >= M_COLUMN && id < M_COLUMN_END) { // menu delle colonne: mostra o nasconde, per tutte le cartelle
        int col = id - M_COLUMN;
        uint32_t shown = colShownNow();
        A.colOn ^= 1u << col;
        if (!(A.colOn >> col & 1)) colHidden(col);
        if (!((shown ^ colShownNow()) >> col & 1)) { // qui non si vede: si dice dove vale la scelta
            bool on = A.colOn >> col & 1;
            notice(std::wstring(L"Colonna ") + kCols[col].title + (on ? L" mostrata " : L" nascosta ") +
                   (col == COL_LINK ? L"in Dettagli, nelle cartelle con collegamenti" : L"nelle cartelle"), true);
        }
        layout();
        settingsSave();
        A.dirty = true;
        return;
    }
    if (id >= M_GROUP && id < M_GROUP_END) { // menu dei gruppi: per la cartella (viste.txt)
        viewGroup(id == M_GROUP + COL_NAME ? -1 : id - M_GROUP);
        A.dirty = true;
        return;
    }
    switch (id) {
    case M_GROUP_MENU: menuOpenGroup(A.menu.x, A.menu.y); break; // il menu delle colonne si è appena chiuso: al suo posto
    case M_NEWTAB: {
        // Dalla barra come il clic centrale (sideOpen): se la voce, riletta a menu aperto, si è
        // scoperta un file, va in una nuova scheda la sua cartella; "" è Questo PC
        if (kind == MENU_SIDE) { if (si) sideOpen(SideItem(*si), true); }
        else if (std::wstring f = selectedFolder(); !f.empty()) tabNew(f, false);
        break;
    }
    case M_NET_CONNECT: netStart(NET_CONNECT, L""); break;
    case M_NET_PLACE: netStart(NET_PLACE, L""); break;
    case M_NET_DISCONNECT: {
        std::wstring d = sidePath;
        if (kind != MENU_SIDE) {
            std::vector<uint32_t> sel = selectedEntries();
            d = sel.size() == 1 ? std::wstring(A.cur->name(A.cur->e[sel[0]])) : L"";
        }
        netStart(NET_DISCONNECT, d);
        break;
    }
    case M_FAV_TOGGLE: if (A.cur) favToggle(A.cur->path); break;
    case M_FAV_SEL: {
        bool file;
        std::wstring p = selectedFav(file);
        favToggle(p, file);
        break;
    }
    case M_SIDE_OPEN:   if (si) sideOpen(*si, false); break;
    case M_SIDE_REVEAL: if (si) linkReveal(sidePath, false); break;
    case M_SIDE_UP:     favMove(target, -1); break;
    case M_SIDE_DOWN:   favMove(target, 1); break;
    case M_SIDE_REMOVE: if (si && !si->drive) favToggle(sidePath); break;
    case M_NET_RECONNECT: if (si) sideReconnect(*si); break;
    case M_NET_PLACE_DEL: // la sua cartella in Network Shortcuts, nel Cestino: si annulla con Ctrl+Z
        if (si && si->place) {
            std::wstring d = netPlacesDir();
            if (!d.empty()) recyclePaths({ d + si->label });
        }
        break;
    case M_SIDE_PROPS:
        if (si && sidePath.empty()) thisPcProperties();
        else if (si) shellVerbPath("properties", sidePath, si->label); // unità o percorso di rete
        break;
    case M_TAB_NEW:     tabNew(A.cur ? A.cur->path : L"", true); break;
    case M_TAB_CLOSE:   tabClose(target); break;
    case M_OPTIONS:     optionsOpen(); break;
    case M_GOTO:        gotoOpen(); break;
    case M_PROFILE_MENU: profMenuOpen(true); break; // da tastiera: la prima voce già attiva
    case M_PREVIEW:     previewToggle(); break;
    case M_SPLIT_RIGHT: paneSplit(false); break; // riquadri (panes.cpp)
    case M_SPLIT_DOWN:  paneSplit(true); break;
    case M_PANE_NEXT:   paneNext(1); break;
    case M_PANE_PREV:   paneNext(-1); break;
    case M_PREVIEW_RIGHT:  previewPlace(false); break;
    case M_PREVIEW_BOTTOM: previewPlace(true); break;
    case M_PREVIEW_SWAP: // dal tasto: ad anteprima chiusa non si vedrebbe niente, quindi lo si dice
        previewPlace(!A.prevBottom);
        if (!A.prevOpen) notice(A.prevBottom ? L"Anteprima spostata in basso: si aprirà lì" : L"Anteprima spostata a destra: si aprirà lì", true);
        break;
    case M_ICONS_S:      viewZoom(ZOOM_SMALL); break;
    case M_ICONS_M:       viewZoom(ZOOM_MEDIUM); break;
    case M_ICONS_L:       viewZoom(ZOOM_LARGE); break;
    case M_VIEW_LIST:    viewZoom(ZOOM_LIST); break;
    case M_VIEW_DETAILS: viewZoom(ZOOM_DETAILS); break;
    case M_NEW_WINDOW: // un'altra finestra di [z]f sulla stessa cartella, nello stesso processo (Questo PC: la cartella utente)
        winOpenNew(A.cur ? A.cur->path : std::wstring());
        break;
    case M_TAB_OTHERS:
        tabActivate(target);
        for (int k = (int)A.tabs.size() - 1; k >= 0; k--) if (k != A.tab) tabClose(k);
        break;
    case M_OPEN:      openSelected(); break;
    case M_OPENWITH:  openWith(); break;
    case M_LINK_OPEN: {
        std::vector<uint32_t> sel = selectedEntries();
        if (const LinkTarget* t = sel.size() == 1 ? linkOf(A.cur, sel[0]) : nullptr) linkReveal(t->path, false);
        break;
    }
    case M_CUT:       shellVerb("cut"); break;
    case M_COPY:      shellVerb("copy"); break;
    case M_TEXT_COPY: previewTextCopy(); break;
    case M_TEXT_ALL:  previewTextAll(); break;
    case M_PASTE:     pasteFiles(); break;
    case M_UNDO:      undoRun(false); break;
    case M_REDO:      undoRun(true); break;
    case M_COPYPATH:  copyPaths(bg); break;
    case M_RENAME:    beginRename(); break;
    case M_DELETE:    deleteSelected(c.shift); break;
    case M_PROPS:     showProperties(bg); break;
    case M_MORE:      showContextMenu(pt, bg); break;
    case M_NEWFOLDER: newItem(false); break;
    case M_NEWFILE:   newItem(true); break;
    case M_REFRESH:   refreshNow(); break;
    case M_TERMINAL:  openTerminal(); break;
    // Comandi senza voce di menu: solo da tastiera (e dai pulsanti, che chiamano le stesse funzioni)
    case M_BACK:      goBack(); break;
    case M_FWD:       goForward(); break;
    case M_UP:        goUp(); break;
    case M_EDIT_PATH: gotoOpenHere(); break;
    case M_SIDEBAR:   sidebarToggle(); break;
    case M_PANE_KEYS: previewKeysToggle(); break;
    }
    A.dirty = true;
}

static void menuExec(int i) {
    PopupMenu& m = A.menu;
    if (i < 0 || i >= (int)m.items.size() || !m.items[i].id || !m.items[i].enabled) return;
    if (m.kind == MENU_PROFILE) { profMenuExec(i); return; } // voce, glifi e casella del nome: profiles.cpp
    if (m.kind == MENU_LAUNCHER) { launcherExec(i); return; } // la scelta si esegue a finestra chiusa: launcher.cpp
    if (m.items[i].keep) { // voce a spunta: cambia e il menu resta, con la voce attiva
        m.hot = i;
        if (m.kind == MENU_FILTER) menuFilterToggle(i);
        return;
    }
    int id = m.items[i].id;
    CmdCtx c;
    c.bg = m.background;
    c.pt = m.screenPt;
    c.target = m.target;
    c.kind = m.kind;
    // La barra laterale può essere stata riletta a menu aperto: la voce si ritrova per percorso e
    // tipo, non per indice, così "Disconnetti" non va all'unità che ha preso il suo posto
    if (c.kind == MENU_SIDE) c.target = sideFind(m.side);
    std::wstring itemPath = (c.kind == MENU_CRUMB && i < (int)m.paths.size()) ? m.paths[i] : L"";
    menuClose();
    if (c.kind == MENU_SIDE && c.target < 0) { notice(L"La voce non è più nella barra laterale", false); return; }
    if (c.kind == MENU_CRUMB) { if (!itemPath.empty()) navigate(itemPath, 1, L""); return; }
    if (c.kind == MENU_DROP) { g_dropChoice = id; return; } // lo esegue chi ha aperto il menu (drag.cpp)
    if (m.preview) { // dell'anteprima: nel suo PaneScope, se mostra ancora quella cartella
        ListPane* p = previewPaneFor(m.forPath);
        if (!p && c.kind == MENU_VIEW) { // la vista è del pannello, non della cartella: vale anche se è cambiata
            for (const auto& v : kViews) if (v.id == id) previewZoom(v.zoom);
            return;
        }
        if (!p) { notice(L"L'anteprima non mostra più quella cartella", false); return; }
        PaneScope ps(p);
        menuRun(id, c);
        return;
    }
    menuRun(id, c);
}

static void menuKey(WPARAM vk) {
    // Un modificatore da solo non è una scelta: Shift premuto per "Sposta nel Cestino" al clic
    // chiudeva il menu, e il clic finiva nella lista come Shift+clic. Alt da solo arriva qui solo
    // con Ctrl (WM_KEYDOWN); senza, è WM_SYSKEYDOWN e non passa da onKey
    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU) return;
    PopupMenu& m = A.menu;
    if (m.kind == MENU_PROFILE && profMenuKey(vk)) return; // la casella del nome, Canc su un profilo
    int n = (int)m.items.size();
    if (vk == VK_UP || vk == VK_DOWN) {
        int d = vk == VK_DOWN ? 1 : -1, i = m.hot;
        for (int k = 0; k < n; k++) {
            i = (i + d + n) % n;
            if (m.items[i].id && m.items[i].enabled) { m.hot = i; break; }
        }
        menuEnsureVisible();
        A.dirty = true;
    } else if (vk == VK_PRIOR || vk == VK_NEXT || vk == VK_HOME || vk == VK_END) {
        int step = vk == VK_PRIOR ? -m.visible : vk == VK_NEXT ? m.visible : vk == VK_HOME ? -n : n;
        int i = std::max(0, std::min(n - 1, (m.hot < 0 ? 0 : m.hot) + step));
        // Su un separatore o una voce spenta: la prima voce attiva nella direzione del passo, se no
        // in quella opposta (all'estremo del menu). Senza, PagGiù lì non faceva niente
        int d = step > 0 ? 1 : -1, j = i;
        while (j >= 0 && j < n && !(m.items[j].id && m.items[j].enabled)) j += d;
        if (j < 0 || j >= n) for (j = i; j >= 0 && j < n && !(m.items[j].id && m.items[j].enabled); j -= d) {}
        if (j >= 0 && j < n) m.hot = j;
        menuEnsureVisible();
        A.dirty = true;
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        g_menuByKey = true;
        menuExec(m.hot);
        g_menuByKey = false;
    } else {
        menuClose(); // Esc o qualsiasi altro tasto che non sia un modificatore
    }
}

// Tasto destro, tasto Menu o Shift+F10. pt in coordinate schermo; (-1,-1) = da tastiera.
// Con Shift si va dritti al menu completo della shell, come in Windows 11. Con l'opzione "Menu
// completo di Windows" è il contrario: il tasto destro apre quello della shell, Shift il nostro.
static void onContextMenu(POINT pt) {
    if (A.renaming) return;
    if (ListPane* p = pvPane(); p && p->renaming) return; // come nella lista: durante la rinomina niente menu
    if (pt.x != -1 || pt.y != -1) { // schede e barra laterale hanno i loro menu
        POINT c = pt;
        ScreenToClient(A.hwnd, &c);
        if (A.menu.open && menuInside(c.x, c.y)) return;
        // La fascia di un bordo (tra due riquadri, barra laterale, anteprima) si trascina: niente menu
        // (DESIGN §7, "Bordi"). Prima delle schede: quella del bordo orizzontale copre le prime righe
        // della fila di schede del riquadro sotto, come per il tasto sinistro
        if (anyEdgeAt(c.x, c.y)) return;
        bool closeHit, plusHit;
        int t = tabHit(c.x, c.y, &closeHit, &plusHit);
        if (t >= 0) { menuOpenTab((float)c.x, (float)c.y, t); return; }
        if (c.y >= A.tabY && c.y < A.pathY && c.x >= A.rowX0 && c.x < A.rowX1) return; // ⚙, profili e "+": niente menu (lo spazio vuoto ha quello di sistema)
        if (pvTextAt(c.x, c.y)) { menuOpenText((float)c.x, (float)c.y, false); return; } // anche con Shift: la shell qui non ha niente
        int si = sideHit(c.x, c.y);
        if (si == -2) si = (int)A.favs.size(); // la freccia è sulla riga di Questo PC: il suo menu
        if (si >= 0) { menuOpenSide((float)c.x, (float)c.y, si); return; }
        if (c.y >= A.bodyY && c.y < A.listTop && c.x >= A.listX && c.x < A.listR) { // intestazione della lista
            if (A.colDrag < 0) menuOpenHeader((float)c.x, (float)c.y);
            return;
        }
    } else if (previewTextHasKeys()) { // tasto Menu con la tastiera nel testo: sotto la prima riga
        PvGeom g = pvGeom();
        menuOpenText(g.x0 + px(ui::MENU_KEYBOARD_X), g.bodyTop + pvLineH(), true);
        return;
    }
    if (!A.cur) return;
    bool keyboard = pt.x == -1 && pt.y == -1;
    // L'anteprima di una cartella (sotto il mouse, o con la tastiera): lo stesso menu, nel suo PaneScope
    ListPane* pp = nullptr;
    if (keyboard) pp = previewHasKeys() ? pvPane() : nullptr;
    else { POINT c = pt; ScreenToClient(A.hwnd, &c); pp = pvPaneAt(c.x, c.y); }
    PaneScope ps(pp);
    bool shift = GetKeyState(VK_SHIFT) < 0;
    POINT c;
    bool background;
    if (keyboard) {
        background = A.view.empty();
        if (!background) ensureVisible();
        Box b = background ? Box{ A.listX, 0, 0, A.rowH } : itemRect(A.sel);
        float ox, oy;
        scrollOffset(ox, oy);
        if (background) ox = oy = 0;
        // Dettagli ed Elenco: poco dentro la riga (in Elenco, la sua colonna); Icone: a metà della voce
        c.x = background || A.zoom == ZOOM_DETAILS ? (LONG)(A.listX + px(ui::MENU_KEYBOARD_X))
            : listView() ? (LONG)(b.x - ox + px(ui::MENU_KEYBOARD_X)) : (LONG)(b.x + b.w * 0.5f);
        c.y = (LONG)(A.listTop + b.y + b.h - oy);
        pt = c;
        ClientToScreen(A.hwnd, &pt);
    } else {
        c = pt;
        ScreenToClient(A.hwnd, &c);
        if (A.menu.open && menuInside(c.x, c.y)) return;
        if (c.y < A.listTop || c.y >= A.listTop + A.listH || c.x < A.listX || c.x >= itemsRight()) return;
        int r = itemAt(c.x, c.y);
        background = r < 0;
        if (!background) {
            if (!isSel(A.view[r])) moveCursorTo(r, false, false); // fuori dalla selezione: seleziona quella voce
            else A.sel = r;
        }
    }
    if (shift != A.shellMenu && !A.cur->zipLen) { menuClose(); showContextMenu(pt, background); } // l'opzione inverte il ruolo di Shift; dentro uno zip c'è solo il nostro
    else menuOpen((float)c.x, (float)c.y, pt, background, keyboard);
}
