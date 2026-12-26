// [z]f — menu contestuale nostro: voci essenziali, si apre in un frame. Qui le voci dei menu di [z]f
// e che cosa fanno; il menu stesso (misura, posto, tastiera, disegno) è del motore, core/menu.cpp.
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

// --- il menu della lista e ciò su cui agisce ----------------------------------------------------
// Le voci agiscono al clic sulla selezione, il cursore e la cartella di quel momento: se intanto cambiano
// (una rilettura, un filtro che ne nasconde una), il menu si chiude, e nessuna colpisce un file che
// all'apertura non c'era. Il resto della cartella può cambiare
// Il menu si è chiuso da sé col tasto Menu ancora giù: il suo rilascio non lo riapre (input.cpp)
static thread_local bool g_menuKeyClosed = false;
static bool selectedTwoFolders(std::wstring& first, std::wstring& second); // sotto

// La cartella (col confronto anche quella di fronte, dove va "Copia →") e l'impronta di selezione e cursore.
// Sullo sfondo le voci agiscono sulla cartella; di più lontano solo Annulla e Ripeti, se erano accese
static std::wstring menuAimNow() {
    std::wstring s = A.cur->path;
    if (cmpHere()) {
        int k = paneIndex(A.pair.pane[cmpHereSecond() ? 0 : 1]);
        if (k >= 0 && paneSt(k).cur) s += L'\n' + paneSt(k).cur->path;
    }
    if (!A.menu.background) {
        s += L'\n' + selPrint(true);
        // "Confronta" mette a sinistra la prima delle due cartelle nell'ordine della lista: anche quello conta
        if (std::wstring l, r; selectedTwoFolders(l, r)) s += L'\n' + l;
        return s;
    }
    int undo, redo;
    undoCounts(undo, redo);
    if (A.menu.aim.undo) s += L"\nA" + std::to_wstring(undo) + L'.' + std::to_wstring(UH.pushes);
    if (A.menu.aim.redo) s += L"\nR" + std::to_wstring(redo) + L'.' + std::to_wstring(UH.pushes);
    return s;
}
static void menuAimTake() {
    MenuAim& a = A.menu.aim;
    a = MenuAim();
    if (!A.cur) return;
    if (A.menu.background && !A.cur->isDrives) {
        int undo, redo;
        undoCounts(undo, redo);
        a.undo = undo > 0;
        a.redo = redo > 0;
    }
    a.what = menuAimNow();
}
// Ciò su cui il menu della lista agirebbe è cambiato da quando si è aperto. Fuori da ogni PaneScope
static bool menuAimMoved() {
    PopupMenu& m = A.menu;
    if (!m.open || m.kind != MENU_LIST) return false;
    ListPane* p = m.preview ? previewPaneFor(m.forPath) : nullptr;
    if (m.preview && !p) return true; // l'anteprima non mostra più quella cartella
    PaneScope ps(p);
    if (!A.cur) return true;
    const double t0 = nowMs();
    const bool moved = menuAimNow() != m.aim.what;
    const double ms = nowMs() - t0;
    if (ms > ui::LOG_FRAME) hitchLog("controllo del menu lento", (unsigned)A.view.size(), ms);
    return moved;
}
// Il menu chiuso da sé: quando, e il tasto ignorato che è ancora giù (le sue ripetizioni non agiscono nemmeno dopo)
static thread_local double g_aimClosedAt = -1e18;
static thread_local WPARAM g_aimHeld = 0;
static void menuAimClose() {
    menuClose();
    g_menuKeyClosed = GetKeyState(VK_APPS) < 0;
    g_aimClosedAt = nowMs();
    // Un Invio o un Canc già giù conta come premuto nell'attimo: la prima ripetizione arriva dopo il ritardo
    // della tastiera, che può superare l'attimo
    g_aimHeld = GetKeyState(VK_RETURN) < 0 ? VK_RETURN : GetKeyState(VK_DELETE) < 0 ? VK_DELETE : 0;
}
// Appena chiuso da sé, chi stava per scegliere una voce non colpisce un file che non aveva davanti: per
// ui::MENU_AIM_HOLD Invio e Canc non fanno niente (DESIGN §7, "Menu contestuale")
static bool menuAimSwallows(WPARAM vk, bool repeat) {
    if (vk != VK_RETURN && vk != VK_DELETE) return false;
    if (repeat && vk == g_aimHeld) return true;
    g_aimHeld = 0;
    if (nowMs() - g_aimClosedAt >= ui::MENU_AIM_HOLD) return false;
    g_aimHeld = vk;
    return true;
}
// A ogni frame: ogni cambio della lista ne chiede uno
static void menuAimCheck() {
    if (menuAimMoved()) menuAimClose();
}

// --- i richiami del menu del motore (core/menu.cpp) -------------------------------------------
// Il menu si apre (menuPlace): aperto nel PaneScope dell'anteprima (sue voci, suo sfondo, sua vista),
// lì si eseguirà; sotto il menu niente resta acceso
static void appMenuOpened() {
    PopupMenu& m = A.menu;
    m.preview = g_inPane > 0;
    m.forPath = m.preview && A.cur ? A.cur->path : L""; // il percorso: una rilettura della cartella cambia il Listing
    A.hover = A.groupHover = -1;
    if (m.kind == MENU_LIST) menuAimTake();
}
// Il testo della ricerca di un menu è cambiato: nessun menu di [z]f ha la casella di ricerca
static void appMenuQuery() {}
// La tendina dei profili ha una parte sua: i glifi della voce attiva, la casella del nome, i tasti
// (profiles.cpp)
static void appMenuFrame(double dt) { if (A.menu.kind == MENU_PROFILE) profMenuFade(dt); }
static float appMenuItemDraw(int i, float y, float k, float textEnd, bool over) {
    const PopupMenu& m = A.menu;
    if (m.kind != MENU_PROFILE) return textEnd;
    int id = m.items[i].id;
    // Prima del fondo la casella del nome al posto di "Crea profilo…", dopo i glifi sulla voce attiva
    if (over ? id == M_PROFILE : id == M_PROFILE_NEW) return profMenuItem(i, y, k, textEnd);
    return textEnd;
}
static bool appMenuKey(WPARAM vk) { return A.menu.kind == MENU_PROFILE && profMenuKey(vk); } // la casella del nome, Canc su un profilo

// Cartella selezionata (singola) come percorso completo, "" altrimenti
static std::wstring selectedFolder() {
    if (!A.cur) return L"";
    std::vector<uint32_t> sel = selectedEntries();
    if (sel.size() != 1 || !(A.cur->e[sel[0]].attr & FILE_ATTRIBUTE_DIRECTORY)) return L"";
    return joinPath(A.cur->path, A.cur->name(A.cur->e[sel[0]]));
}

// Una cartella che si può confrontare: non Questo PC ("") e non un archivio (il confronto legge il disco). Sul thread
// UI: zipPathLike guarda solo il nome (zipSplit toccherebbe il disco), e una cartella chiamata "x.zip" resta fuori
static bool cmpFolderOk(const std::wstring& path) {
    return !path.empty() && !zipPathLike(path);
}

// Le due cartelle selezionate, nell'ordine della lista (la prima va a sinistra nel confronto, DESIGN §10), come
// percorsi completi; false se la selezione non è di esattamente due cartelle da confrontare (cmpFolderOk), o la lista
// è Questo PC o uno zip
static bool selectedTwoFolders(std::wstring& first, std::wstring& second) {
    // Il conto prima delle voci: questa gira a ogni frame di un menu aperto, e il vettore di tutte le selezionate
    // costa. Senza selezione selectedEntries dà il cursore, una voce sola: mai due
    if (!A.cur || A.cur->isDrives || A.cur->zipLen || selCount(nullptr) != 2) return false;
    const std::vector<uint32_t> sel = selectedEntries();
    for (uint32_t ei : sel) if (!(A.cur->e[ei].attr & FILE_ATTRIBUTE_DIRECTORY)) return false;
    first = joinPath(A.cur->path, A.cur->name(A.cur->e[sel[0]]));
    second = joinPath(A.cur->path, A.cur->name(A.cur->e[sel[1]]));
    return cmpFolderOk(first) && cmpFolderOk(second);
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
// Clic sul glifo di una voce non raggiungibile (sideOffAt): ricollegarla o toglierla, sotto il glifo.
// gx: dove stava il glifo al clic (sideGlyphX): in un preferito armato il clic annulla la conferma, e
// il glifo torna a destra, al posto di "Togli?"; il menu si apre sotto il glifo che si è cliccato
static void menuOpenSideOff(int i, float gx) {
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
    menuPlace(gx, rowY + A.sidebar.itemH, false, t0);
    // Sotto non ci sta: sopra la riga, non sopra il glifo. Il secondo clic di un doppio clic cadrebbe
    // nel menu e al rilascio eseguirebbe la voce lì sotto ("Disconnetti", che Ctrl+Z non annulla)
    if (m.y < rowY + A.sidebar.itemH) m.y = std::max(px(ui::GAP_XS), floorf(rowY - m.h));
}

// Le voci di un gruppo della barra laterale (id = M_SIDEGRP_ITEM + indice in items, e in A.menu.groupItems)
enum { M_SIDEGRP_ITEM = 6000 };

// Il menu di un gruppo, dal suo glifo nella banda (barra chiusa): Preferiti, o Questo PC con le unità e
// i percorsi di rete. Si apre a destra della banda, con il bordo alto all'altezza del glifo (DESIGN §7).
// Le voci sono copie: alla scelta si ritrovano per percorso e tipo (sideFind), la barra può essere stata
// riletta nel frattempo
static void sideGroupMenuOpen(int group) {
    double t0 = nowMs();
    float x, y, w, h;
    if (!chromeRect(CH_GROUP_FAV + group, x, y, w, h)) return; // barra aperta o glifo nascosto: niente menu
    PopupMenu& m = A.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    m.groupItems.clear();
    m.kind = MENU_SIDEGROUP;
    m.target = group;
    m.hot = -1;
    // paths e groupItems restano allineati a items: un separatore o una nota hanno la loro voce vuota
    auto sync = [&] { m.paths.resize(m.items.size()); m.groupItems.resize(m.items.size()); };
    // Una voce: etichetta e icona della barra (cartella, file, unità; Questo PC quella della shell, perché
    // MenuItem non ha glifi); il percorso dà l'icona della shell (appItemIcon)
    auto add = [&](const SideItem& it) {
        m.labels.push_back(it.label);
        MenuItem mi{ m.labels.back().c_str(), L"", M_SIDEGRP_ITEM + (int)m.items.size(), true };
        mi.icon = it.path.empty() || it.drive ? MI_DRIVE : it.file ? MI_FILE : MI_FOLDER;
        mi.dim = sideHidden(it);
        m.items.push_back(mi);
        sync();
        m.paths.back() = it.path.empty() ? std::wstring(kThisPc) : it.path;
        m.groupItems.back() = it;
    };
    if (group == SIDEGRP_FAV) {
        for (const SideItem& f : A.favs) add(f);
        if (A.favs.empty()) { // come la nota della barra
            m.labels.push_back(sideFavNote());
            m.items.push_back(MenuItem{ m.labels.back().c_str(), L"", M_SIDEGRP_ITEM, false });
            sync();
        }
    } else {
        add(sidePc());
        if (!A.drives.empty()) {
            menuSep();
            sync();
            for (const SideItem& d : A.drives) add(d);
        }
    }
    menuPlace(x + w + px(ui::GAP_XS), y, false, t0);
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
    menuAdd(L"Confronta con…", M_CMP_WITH, cmpFolderOk(tabPath(i))); // la cartella della scheda a sinistra, "Vai a" per scegliere quella di destra (compare.cpp); spenta in Questo PC e negli archivi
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
        if (v.zoom == A.zoom) m.items.back().icon = MI_CHECK;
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
    if (!A.prevBottom) m.items.back().icon = MI_CHECK;
    menuAdd(L"In basso", M_PREVIEW_BOTTOM, true, A.prevBottom ? L"" : swap);
    if (A.prevBottom) m.items.back().icon = MI_CHECK;
    menuPlace(right, top, false, t0);
    if (m.x + m.w > right) m.x = std::max(px(ui::GAP_XS), floorf(right - m.w));
}

// Le colonne che questa vista mostra (bit per COL_*): nella lista le colonne di Dettagli o, in Elenco e
// Icone, le etichette per ordinare; nell'anteprima di una cartella le sue colonne di Dettagli (senza
// Destinazione, a destra solo Dimensione). Il menu delle colonne le confronta prima e dopo un clic:
// un clic che qui non cambia niente lo dice un avviso (DESIGN §7, Avvisi). Lo spazio non conta: per le
// colonne che non ci stanno non c'è avviso, lo dice già il menu («non ci sta»)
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

// I tre menu delle colonne di Dettagli sono del motore (core/table-cols.cpp); qui le voci di [z]f.
// Tasto destro sull'intestazione: le colonne con la spunta su quelle scelte. In Questo PC Tipo (il
// tipo di unità) c'è sempre (colWanted): lì è spuntato e spento; le altre valgono per le cartelle.
// L'anteprima di una cartella non ha gruppi: niente "Raggruppa per…". In Dettagli la voce di una colonna
// che non si vedrebbe per lo spazio dice «non ci sta» (DESIGN comune §7); in Elenco e Icone le colonne
// sono etichette per ordinare
static void menuOpenHeader(float cx, float cy) {
    double t0 = nowMs();
    uint32_t fixed = A.cur && A.cur->isDrives ? 1u << COL_TYPE : 0;
    // Nella finestra del confronto lo Stato non è una colonna dei riquadri (sta in mezzo, con i suoi menu): niente voce
    tableMenuCols(kCols, A, MENU_HEADER, M_COLUMN, fixed, !g_inPane && A.cur ? M_GROUP_MENU : 0, cx, cy, t0,
                  A.cmpWin ? 1u << COL_STATE : 0, A.zoom == ZOOM_DETAILS ? &A : nullptr);
    // Il conto del motore non sa quali colonne [z]f non mostra a nessuna larghezza (colApplies): lì niente
    // nota, e il menu si rimisura senza
    bool cleared = false;
    for (MenuItem& it : UI.menu.items) {
        if (it.id < M_COLUMN || it.id >= M_COLUMN_END) continue;
        if (*it.keys && !colApplies(it.id - M_COLUMN, false)) { it.keys = shortcutFor(it.id); cleared = true; }
        // Senza confronto lo Stato non c'è e non si sceglie: la voce c'è, spenta e senza spunta
        if (it.id == M_COLUMN + COL_STATE && !A.cmpWin) it.enabled = false;
    }
    if (cleared) menuPlace(cx, cy, false, t0);
}

// "Raggruppa per…": "Nessun gruppo" (M_GROUP + COL_NAME) e le colonne per cui si raggruppa
// (colGroupable), al posto del menu delle colonne (x, y: il suo angolo in alto a sinistra)
static void menuOpenGroup(float x, float y) {
    double t0 = nowMs();
    tableMenuGroups(kCols, A, FileRows(A.cur), MENU_GROUP, M_GROUP + COL_NAME, x, y, g_menuByKey, t0);
}

// Imbuto accanto al titolo della colonna c: il menu del filtro, sotto l'intestazione, allineato
// all'imbuto (x). Una sorgente per gli altri filtri e per i valori della colonna: con una data
// filtrata e l'altra contata, i periodi locali si calcolano una volta sola
static void menuOpenFilter(int c, float x) {
    double t0 = nowMs();
    if (!A.cur || !colFilterable(c)) return;
    if (cmpMenuFilter(c, x, t0)) return; // col confronto i valori si contano sulle righe unite
    FileRows rows(A.cur, A.colFilter.cols(c) | 1u << c);
    tableMenuFilter(kCols, A, A, rows, MENU_FILTER, M_COLFILTER, c, x, A.listTop, t0);
}

// Clic (o Invio) su una voce del menu del filtro: la lista cambia subito, il menu resta
static void menuFilterToggle(int i) {
    tableMenuFilterToggle(A, i);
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
        if (!A.cmpWin && !selectedFolder().empty()) menuAdd(L"Apri in nuova scheda", M_NEWTAB); // la finestra del confronto non ha schede
        if (std::wstring l, r; selectedTwoFolders(l, r)) menuAdd(L"Confronta", M_CMP_NEW); // due cartelle: la finestra del confronto (compare.cpp)
        else if (!A.cmpWin && !drives && !zip && cmpFolderOk(selectedFolder())) menuAdd(L"Confronta con…", M_CMP_WITH_SEL); // una cartella: "Vai a" per scegliere l'altra (compare.cpp)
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
        if (!drives && cmpHere()) { // col confronto: la selezione nell'altro riquadro collegato (compare.cpp, DESIGN §10), in una sezione sua (scelta di Zyruel, 21/12/2026); dentro uno zip resta, spenta come Taglia
            const bool right = !cmpHereSecond(); // dal riquadro di sinistra la copia va a destra
            menuAdd(right ? L"Copia \x2192 nell'altro riquadro" : L"Copia \x2190 nell'altro riquadro", right ? M_CMP_TO_RIGHT : M_CMP_TO_LEFT, !zip);
            menuSep();
        }
        // Le azioni che tolgono qualcosa vanno da sole, in fondo alle nostre e prima di Proprietà e
        // Altre opzioni…, così non si prendono per sbaglio al posto di quella accanto (DESIGN §7,
        // "Menu contestuale"; scelta di Zyruel). Dopo Proprietà viene solo il gruppo Nuova cartella /
        // Nuovo file, che riguarda la cartella e non la voce (in fondo a menuOpen)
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
        menuSep();
        menuAdd(favIndex(A.cur->path) >= 0 ? L"Togli dai preferiti" : L"Aggiungi ai preferiti", M_FAV_TOGGLE);
        menuAdd(L"Copia percorso", M_COPYPATH);
        if (!zip) menuAdd(L"Apri terminale qui", M_TERMINAL);
        menuSep();
    } else {
        menuAdd(L"Aggiorna", M_REFRESH);
        menuSep();
        menuAdd(L"Connetti unità di rete\x2026", M_NET_CONNECT, !g_netBusy);
        menuAdd(L"Aggiungi percorso di rete\x2026", M_NET_PLACE);
        menuSep();
    }
    // Nuova cartella e Nuovo file valgono per la cartella mostrata, non per la voce: stanno dopo
    // Proprietà e prima di Altre opzioni…, in un gruppo loro (DESIGN §7, "Menu contestuale"). Sullo
    // sfondo sono già nel suo elenco
    bool newGroup = !background && !drives;
    if (zip) { // la shell non vede dentro lo zip: niente Proprietà né menu di Windows
        if (newGroup) { // il separatore sta già dopo Sposta nel Cestino; il gruppo chiude il menu
            menuAdd(L"Nuova cartella", M_NEWFOLDER, false);
            menuAdd(L"Nuovo file", M_NEWFILE, false);
        } else if (!m.items.empty() && !m.items.back().id) m.items.pop_back(); // l'ultimo separatore
        menuPlace(cx, cy, fromKeyboard, t0);
        return;
    }
    if (!background || !drives) menuAdd(L"Proprietà", M_PROPS);
    if (newGroup) {
        menuSep();
        menuAdd(L"Nuova cartella", M_NEWFOLDER);
        menuAdd(L"Nuovo file", M_NEWFILE);
        menuSep();
    }
    menuAdd(L"Altre opzioni…", M_MORE, true, A.shellMenu ? L"" : nullptr); // con l'opzione Shift+F10 apre questo menu
    menuPlace(cx, cy, fromKeyboard, t0);
}

// (ProcStart, il processo da creare con l'avviso se non parte, è in shell.cpp: lo usa anche il terminale)

static void procStartRun(std::unique_ptr<ProcStart> w) {
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (CreateProcessW(w->exe.c_str(), &w->cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return;
    }
    DWORD e = GetLastError();
    HWND h = w->hwnd;
    workPost<WM_APP_STARTFAIL>(h, w.release(), e ? e : ERROR_GEN_FAILURE); // l'avviso dal thread UI (onStartFail)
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
    std::unique_ptr<ProcStart> w(new ProcStart{ A.hwnd, exe, L"\"" + exe + L"\" " + args, fail });
    if (!workStart<procStartRun>(w)) startFailed(fail, exe, GetLastError());
}

// Un comando, da una voce di menu o da un tasto di kShortcuts (onKey). Il contesto dice su cosa
// agisce: kind e target la voce della barra laterale o la scheda del menu, bg lo sfondo della
// lista, pt il punto del clic. Da tastiera: la selezione e la scheda attiva.
// shift: il comando viene da un tasto con Shift (Shift+Canc). Dal menu no, anche se Shift è ancora
// premuto quando si fa clic: "Sposta nel Cestino" deve andare sempre nel Cestino
struct CmdCtx { int kind = MENU_LIST, target = -1, dir = 0; bool bg = false, shift = false; POINT pt = { -1, -1 }; }; // dir: M_FONT_STEP, +1 o -1

// La colonna col non si mostra più (menu delle colonne, o un'altra finestra: appSettingsOther). Un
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

// I comandi che nella finestra del confronto non ci sono (DESIGN §10): niente schede, anteprima, barra laterale,
// profili né riquadri da dividere o collegare. Il confronto è sempre acceso: è la finestra
static bool cmpWinRefuses(int id) {
    switch (id) {
    case M_NEWTAB: case M_TAB_NEW: case M_TAB_NEXT: case M_TAB_PREV: case M_TAB_OTHERS:
    case M_PREVIEW: case M_PREVIEW_RIGHT: case M_PREVIEW_BOTTOM: case M_PREVIEW_SWAP: case M_PANE_KEYS:
    case M_SIDEBAR: case M_PROFILE_MENU:
    case M_SPLIT_RIGHT: case M_SPLIT_DOWN: case M_CMP_WITH: case M_CMP_WITH_SEL:
        return true;
    }
    return false;
}

static void menuRun(int id, const CmdCtx& c) {
    // Chiudere la scheda è chiudere il confronto: la finestra (Ctrl+W), come l'unica scheda di una finestra
    if (A.cmpWin && id == M_TAB_CLOSE) { PostMessageW(A.hwnd, WM_CLOSE, 0, 0); return; }
    if (A.cmpWin && cmpWinRefuses(id)) { notice(L"Questo comando non c'è nella finestra del confronto", true); return; }
    int kind = c.kind, target = c.target;
    bool bg = c.bg;
    POINT pt = c.pt;
    const SideItem* si = kind == MENU_SIDE ? sideItem(target) : nullptr;
    std::wstring sidePath = si ? si->path : L"";
    if (id >= M_COLUMN && id < M_COLUMN_END) { // menu delle colonne: mostra o nasconde, per tutte le cartelle
        int col = id - M_COLUMN;
        if (col == COL_STATE) return; // non si sceglie: c'è col confronto acceso (colWanted); la voce è spenta (menuOpenHeader)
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
    case M_TAB_NEXT: case M_TAB_PREV:
        if (A.tabs.size() > 1) {
            int n = (int)A.tabs.size();
            tabActivate((A.tab + (id == M_TAB_PREV ? n - 1 : 1)) % n);
        }
        break;
    case M_STATS:       statsToggle(); break; // azzera i peggiori, anche quelli di [z]f (appStatsReset, render.cpp)
    case M_FONT_STEP:   fontSizeStep(c.dir < 0 ? -1 : 1); break;
    case M_FONT_RESET:  fontSizeStep(0); break;
    case M_OPTIONS:     optionsOpen(); break;
    case M_GOTO:        gotoOpen(); break;
    case M_PROFILE_MENU: profMenuOpen(true); break; // da tastiera: la prima voce già attiva
    case M_PREVIEW:     previewToggle(); break;
    case M_SPLIT_RIGHT: paneSplit(false); break; // riquadri (panes.cpp)
    case M_SPLIT_DOWN:  paneSplit(true); break;
    case M_CMP_WITH: case M_CMP_WITH_SEL: cmpWithCommand(id, target); break; // "Confronta con…": "Vai a" per la cartella da confrontare (compare.cpp)
    case M_CMP_TO_RIGHT: cmpCopyCommand(true); break;  // Copia →, Copia ← sulle differenze (compare.cpp)
    case M_CMP_TO_LEFT:  cmpCopyCommand(false); break;
    case M_CMP_NEW:      cmpNewCommand(); break;  // "Confronta": due cartelle in una finestra sua (compare.cpp)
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

// La voce i, attiva, è stata scelta (menuExec del motore)
static void appMenuExec(int i) {
    PopupMenu& m = A.menu;
    if (m.kind == MENU_PROFILE) { profMenuExec(i); return; } // voce, glifi e casella del nome: profiles.cpp
    if (menuAimMoved()) { menuAimClose(); return; } // il clic è arrivato prima del frame che lo avrebbe chiuso
    if (m.items[i].keep) { // voce a spunta: cambia e il menu resta, con la voce attiva
        m.hot = i;
        if (m.kind == MENU_FILTER) menuFilterToggle(i);
        return;
    }
    int id = m.items[i].id;
    if (m.kind == MENU_SIDEGROUP) { // una voce del gruppo: si apre come dalla barra aperta (clic semplice)
        size_t k = (size_t)(id - M_SIDEGRP_ITEM);
        bool known = k < m.groupItems.size();
        SideItem it = known ? m.groupItems[k] : SideItem();
        menuClose();
        if (!known) return;
        if (sideFind(it) < 0) { notice(kSideGone, false); return; }
        sideOpen(it, false);
        return;
    }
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
    if (c.kind == MENU_SIDE && c.target < 0) { notice(kSideGone, false); return; }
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

// Tasto destro, tasto Menu o Shift+F10. pt in coordinate schermo; (-1,-1) = da tastiera.
// Con Shift si va dritti al menu completo della shell, come in Windows 11. Con l'opzione "Menu
// completo di Windows" è il contrario: il tasto destro apre quello della shell, Shift il nostro.
static void onContextMenu(POINT pt) {
    // Durante una rinomina niente menu, di nessuna delle due liste: PV.pane è l'altra anche dentro un PaneScope (il
    // tasto Menu con i tasti nell'anteprima), dove A è l'anteprima
    if (A.renaming || PV.pane.renaming) return;
    if (pt.x != -1 || pt.y != -1) { // schede e barra laterale hanno i loro menu
        POINT c = pt;
        ScreenToClient(A.hwnd, &c);
        if (A.menu.open && menuInside(c.x, c.y)) return;
        if (cmpColMenu(c.x, c.y)) return; // intestazione della colonna di mezzo del confronto: i gruppi
        // La fascia di un bordo (tra due riquadri, barra laterale, anteprima) si trascina: niente menu
        // (DESIGN §7, "Bordi"). Prima delle schede: quella del bordo orizzontale copre le prime righe
        // della fila di schede del riquadro sotto, come per il tasto sinistro
        if (anyEdgeAt(c.x, c.y)) return;
        bool closeHit, plusHit;
        int t = tabHit(c.x, c.y, &closeHit, &plusHit);
        if (t >= 0) { menuOpenTab((float)c.x, (float)c.y, t); return; }
        if (c.y >= A.tabY && c.y < A.pathY && c.x >= A.rowX0 && c.x < A.rowX1) return; // ▯, profili e "+": niente menu (lo spazio vuoto ha quello di sistema)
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
        if (!background) {
            ensureVisible();
            A.cursorMoved = true; // il menu è della voce del cursore: si è agito su di lei (tasto Menu, Maiusc+F10)
        }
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
        if (g_renameClicked) { // la pressione ha confermato un nome: il menu è della voce premuta, anche se si è spostata
            if (renameClicked(joinPath(g_renameHitDir, g_renameHitName.c_str()))) return; // è lei: il clic conferma il nome e basta
            r = renameHitRow();
            if (r < 0 && !g_renameHitName.empty()) return; // non c'è più
        }
        background = r < 0;
        if (!background) {
            if (!isSel(A.view[r])) moveCursorTo(r, false, false); // fuori dalla selezione: seleziona quella voce
            else { A.sel = r; A.cursorMoved = true; }
        }
    }
    if (shift != A.shellMenu && !A.cur->zipLen) { menuClose(); showContextMenu(pt, background); } // l'opzione inverte il ruolo di Shift; dentro uno zip c'è solo il nostro
    else menuOpen((float)c.x, (float)c.y, pt, background, keyboard);
}
