// [z]t — tastiera, mouse e messaggi della finestra; i richiami del motore che riguardano l'input,
// le impostazioni, il menu e il tooltip (core/app-richiami.h).

// I timer e i comandi (CMD_*, gli id del menu) sono in app.h. Tasti del menu e della tastiera: i comandi
// con K(…) li esegue shortcutCmd → runCmd (azioni.cpp), lo stesso codice della voce di menu
static Shortcut kKeys[] = {
    { { { L"↑ · ↓ · PagSu · PagGiù", 0 }, { L"Home · Fine", 0 } }, L"Sposta il cursore (con Shift: seleziona)" },
    { { K(CMD_SELECT_ALL, KC, 'A') }, L"Seleziona tutti i processi che si vedono" },
    { { K(CMD_CLOSE, 0, VK_DELETE) }, L"Chiude i processi scelti; di nuovo, se non si chiudono: li termina" },
    { { K(CMD_TREE, KS, VK_DELETE) }, L"Chiude i processi scelti e quelli nati da loro" },
    { { K(CMD_COPY, KC, 'C') }, L"Copia le righe scelte" },
    { { K(CMD_OPEN_PATH, KC, VK_RETURN) }, L"Apre la cartella del processo" },
    { { K(CMD_DETAIL, KA, 'P') }, L"Mostra o nasconde il pannello di dettaglio" },
    { { K(CMD_SIDEBAR, KC, 'B') }, L"Mostra o nasconde la barra laterale" },
    { { K(CMD_PART + PART_PROCS, KC, '1'), K(CMD_PART + PART_SVC, KC, '2') }, L"Mostra Processi, Servizi" },
    { { K(CMD_PART + PART_RUN, KC, '3'), K(CMD_PART + PART_PERF, KC, '4') }, L"Mostra App di avvio, Prestazioni" },
    { { { L"Spazio", CMD_RUN_TOGGLE } }, L"Accende o spegne le app di avvio scelte" }, // a mano: con un filtro scritto è uno spazio
    { { { L"Digitare", 0 } }, L"Filtra per nome o PID; un percorso (C:\\…): chi lo tiene aperto" },
    { { { L"Clic sul campo del filtro", 0 } }, L"Modifica il testo del filtro: frecce, selezione e appunti; Su e Giù restano alla lista" },
    { { { L"Trascinare un file", 0 } }, L"Mostra chi lo tiene aperto" },
    { { { L"Esc", CMD_FILTER_CLEAR } }, L"Svuota il filtro; di nuovo, quelli delle colonne" }, // a mano (dipende dal contesto), con l'id per shortcutsOf
    { { { L"Ctrl++", CMD_FONT_UP, VK_OEM_PLUS, KC }, { L"Ctrl+−", CMD_FONT_DOWN, VK_OEM_MINUS, KC } }, L"Cambia la dimensione del testo" },
    { { K(CMD_FONT_RESET, KC, '0') }, L"Riporta il testo alla dimensione predefinita" },
    { { K(CMD_STATS, 0, VK_F12) }, L"Mostra statistiche e tempi" },
};
static const ShortcutGroup kGroups[] = { { L"Processi", kKeys, (int)(sizeof(kKeys) / sizeof(kKeys[0])) } };
#undef K // la macro serve solo alla tabella: un K( scritto altrove non si espande in silenzio

// --- dove sta il mouse ------------------------------------------------------------------------------
// Fuori dalla parte coperta da F12 (statsCovers: a ciò che sta sotto F12 non arriva niente, DESIGN comune §7)
// La fascia del bordo della barra laterale entra di COL_GRIP nella tabella: lì il clic la trascina, e
// tooltip, hover e tasto destro non sono della tabella
// Prestazioni non ha una tabella: né intestazione né righe (i grafici, perfIn)
static bool inHead(int x, int y) { return A.part != PART_PERF && !statsCovers(x, y) && y >= A.headY && y < A.listTop && x >= A.listX && x < A.listR - UI.sbW && !sidebarEdgeAt(x, y); }
static bool inList(int x, int y) { return A.part != PART_PERF && !statsCovers(x, y) && y >= A.listTop && y < A.listTop + A.listH && x >= A.listX && x < A.listR && !sidebarEdgeAt(x, y); }
// La tabella, per l'ordine fermo: intestazione, righe e barra di scorrimento
static bool inTable(int x, int y) { return inHead(x, y) || inList(x, y); }
// Il punto è sulla domanda "Terminare?" di una riga (DESIGN §5: anche un clic la conferma)
static bool procAskAt(int x, int y) {
    int vi = procsShown() ? rowAt(x, y) : -1;
    return vi >= 0 && A.procs[A.view[(size_t)vi]].act == ACT_CONFIRM && confirmAt((float)x, A.nameEnd, kConfirmText);
}
// Lo scudo dei diritti nella barra in fondo, com'era nell'ultimo frame
static bool shieldAt(int x, int y) {
    return !statsCovers(x, y) && A.shW > 0 && x >= A.shX && x < A.shX + A.shW && y >= A.footY - UI.statusH && y < A.footY;
}
// La riga sotto il punto (indice nella vista), -1 se nessuna. Con i gruppi la riga è nel suo gruppo, dopo
// la sua intestazione (la geometria è del motore: tableGroupAtLen, tableGroupHeadLen)
static int rowAt(int x, int y) {
    if (!inList(x, y) || x >= tableItemsRight(A)) return -1;
    float ox, oy;
    tableScrollOffset(A, A, ox, oy);
    float a = y - A.listTop + oy;
    if (A.groups.empty()) {
        int i = (int)floorf(a / UI.rowH);
        return i >= 0 && i < (int)A.view.size() ? i : -1;
    }
    const Group& g = A.groups[(size_t)tableGroupAtLen(A, a)];
    float off = a - g.at - tableGroupHeadLen(A);
    if (off < 0) return -1; // l'intestazione del gruppo
    int i = (int)floorf(off / UI.rowH);
    return i < g.n ? g.first + i : -1; // oltre le sue righe: lo spazio tra due gruppi
}
// L'intestazione di gruppo sotto il punto (indice in A.groups), -1 se nessuna
static int groupAt(int x, int y) { return inList(x, y) ? tableGroupHeadAt(A, A, x, y) : -1; }
// Il campo del filtro nella barra in fondo è scoperto: non sotto F12 né sulla fascia del bordo della barra
// laterale, che vincono
static bool filterFieldAt(int x, int y) { return !statsCovers(x, y) && !sidebarEdgeAt(x, y) && tableFilterFieldAt(A, x, y); }

// I bordi per il trascinamento del motore (core/table-cols.cpp): le colonne e il bordo della barra
// laterale (EDGE_SIDE, a destra di ciò che comanda: cresce verso destra)
struct ProcEdges {
    bool fit = false; // il doppio clic che adatta (tableColFit)
    float& chosen(int b) { return b == EDGE_SIDE ? sidebarChosen() : b == EDGE_DETAIL ? A.detWidth : A.colW[b]; }
    float shown(int b) { return b == EDGE_SIDE ? sidebarShown() : b == EDGE_DETAIL ? A.detW : A.colWd[b]; }
    bool vertical(int) { return false; }
    bool before(int b) { return b == EDGE_SIDE; } // il pannello di dettaglio cresce verso sinistra
    void set(int b, float w) {
        if (b == EDGE_SIDE) sidebarWidthSet(w);
        else if (b == EDGE_DETAIL) tableEdgeSet(A.detWidth, w, px(ui::DETAIL_MIN), detailMaxW((float)G.w)); // i limiti di detailPlace
        else {
            // Adattata, una colonna di numeri non scende sotto ciò che le serve sempre: i valori cambiano ogni
            // secondo, e i totali dei gruppi sono più lunghi delle righe. Trascinata, torna fino alla larghezza di
            // partenza anche se intanto, stringendola, ne è ricomparsa un'altra (che si nasconde di nuovo)
            float need = fit ? colNeed(b) : 0, from = A.colDrag == b ? A.colDragW0 : 0, def = partCols()[b].w;
            // Se basta la predefinita è lei, che segue il carattere (colsSize)
            if (need > 0 && w <= std::max(px(def), need)) { A.colW[b] = def; UI.dirty = true; }
            else tableColSetWidth(A, b, std::max(w, need), std::max({ tableColMax(partCols(), A, b, A.nameRoom), need, from }));
            // Trascinata proprio sulla predefinita è una scelta come le altre, ma colsSize la allargherebbe: un decimo in
            // più, o in meno, la distingue, anche nel file, e si vede uguale (sotto, al più un pixel più stretta)
            if (!fit && A.colW[b] == def && colNeed(b) > px(def)) A.colW[b] = px(def + 0.1f) == px(def) ? def + 0.1f : def - 0.1f;
        }
        layout();
    }
    void aside(int) {}
    void back(int) { layout(); }
    bool moved(int) { return false; }
};

// --- la tabella ------------------------------------------------------------------------------------
// I tasti fermano l'ordine per FREEZE_KEYS (DESIGN §4)
static void keysFreeze() {
    A.keysUntil = nowMs() + ui::FREEZE_KEYS;
    SetTimer(UI.hwnd, TIMER_UNFREEZE, (UINT)ui::FREEZE_KEYS + 1, nullptr);
}
// Il filtro è cambiato: la vista da capo. keep (il filtro si è accorciato o svuotato, è tornato il testo di un
// taglio non riuscito, o è cambiato quello di una colonna): il cursore resta sulla sua riga, o va alla prima se
// il filtro la nasconde, come in [z]f; scrivendo va alla prima, in cima. Scritto dall'utente (A.wrote), la prima
// riga è scelta e l'ordine si ferma: un'azione dopo la scrittura va a ciò che si vede, e non a un altro arrivato lì.
// Come in [z]f la selezione di una sola riga passa con il cursore al primo risultato; di più righe resta
static void filterChanged(bool keep) {
    actCancel();
    const int before = tableSelCount(A);
    layout(); // una colonna con un filtro cede per ultima: messo o tolto, possono cambiare quelle che ci stanno (per il testo non serve, e costa 1 µs)
    if (procsShown()) holdCheck(false); // un percorso: chi lo tiene aperto (la vista resta vuota finché non lo si sa)
    int cur = keep && A.sel >= 0 && A.sel < (int)A.view.size() ? (int)A.view[(size_t)A.sel] : -1;
    if (!keep) {
        A.sel = 0;
        A.scrollY = A.scrollTarget = 0;
    }
    bool moved = A.cursorMoved, hidden = false;
    if (cur >= 0 && procsShown()) A.cursorMoved = true; // anche mai mosso: da qui segue il suo processo, non torna in cima
    if (cur >= 0 || frozen()) viewRebuild(cur, true); // l'ordine resta quello di adesso
    if (cur >= 0) hidden = tableViewIndexOf(A, cur) < 0; // prima di tableRebuild, che togliendo le righe finite cambia gli indici
    if (!frozen()) tableRebuild(false);
    if (hidden) { A.cursorMoved = moved; A.pick = -1; } // nessuno ha scelto la riga di adesso
    if (!keep || hidden) A.sel = 0;
    if (keep) tableEnsureVisible(A, A); // scrivendo lo scorrimento è già in cima
    tableSelKeepVisible(A);
    // Anche dopo aver cancellato una lettera se prima non c'era nessuna riga (un refuso)
    if (A.wrote && (!keep || cur < 0) && !A.filter.empty()) {
        // Con l'ordine fermo in cima può restare la riga grigia di una voce finita: si sceglie la prima viva
        auto gone = [](uint32_t r) { return A.part == PART_SVC ? A.svcs[r].gone : A.part == PART_RUN ? A.runs[r].gone : A.procs[r].gone; };
        for (int i = A.sel; i < (int)A.view.size(); i++) {
            if (gone(A.view[(size_t)i])) continue;
            A.sel = i;
            tableEnsureVisible(A, A);
            break;
        }
        A.pick = A.view.empty() ? -1 : (int)A.view[(size_t)A.sel];
        if (A.pick >= 0) {
            if (before <= 1) tableSelOnly(A, A.sel);
            A.cursorMoved = true;
            keysFreeze();
        }
    }
    colsChanged(); // un filtro per Utente vuole gli utenti letti
    UI.dirty = true;
}

// Clic sul titolo di una colonna: la ordina, di nuovo inverte; il primo clic dal più grande nelle
// colonne dei numeri (kColDefs). Riordina anche con l'ordine fermo (DESIGN §4)
static void sortBy(int c) {
    actCancel();
    if (A.sortCol == c) A.sortDesc = !A.sortDesc;
    else { A.sortCol = c; A.sortDesc = partCols()[c].desc; }
    tableRebuild(true);
    tableEnsureVisible(A, A);
    settingsSave();
    UI.dirty = true;
}

// Il cursore va alla riga vi (della vista); con Shift seleziona da anchor, altrimenti solo lei. I
// tasti fermano l'ordine (keysFreeze: con la tastiera la riga non scappa da sotto)
static void cursorTo(int vi, bool shift) {
    if (A.view.empty()) return;
    actCancel(); // la conferma sta sulla riga: uscirne la annulla (DESIGN §5)
    A.cursorMoved = true;
    vi = std::max(0, std::min(vi, (int)A.view.size() - 1));
    if (shift) {
        int from = tableViewIndexOf(A, A.anchor);
        if (from < 0) { from = A.sel; A.anchor = (int)A.view[(size_t)A.sel]; }
        int keep = A.anchor;
        tableSelClear(A);
        tableSelRange(A, from, vi);
        A.anchor = keep;
    } else {
        tableSelOnly(A, vi);
    }
    A.sel = vi;
    A.pick = (int)A.view[(size_t)vi];
    tableEnsureVisible(A, A);
    UI.dirty = true;
}

// Clic su una riga: solo lei; Ctrl la aggiunge o la toglie; Shift l'intervallo dall'ancora
static void rowClick(int vi, bool ctrl, bool shift) {
    if (shift) { cursorTo(vi, true); return; }
    if (ctrl) {
        actCancel();
        A.cursorMoved = true;
        uint32_t row = A.view[(size_t)vi];
        A.selFlags[row] = !A.selFlags[row];
        A.anchor = (int)row;
        A.sel = vi;
        A.pick = A.selFlags[row] ? (int)row : -1;
        UI.dirty = true;
        return;
    }
    cursorTo(vi, false);
}

static void mouseUpdate(int x, int y);
// Il mouse rimesso in pari con dov'è adesso, senza un WM_MOUSEMOVE (un gesto finito, un menu chiuso, un'altra
// parte mostrata): conta solo se sotto c'è la finestra di [z]t. Sotto un'altra finestra non è sulla tabella, e
// preso per buono terrebbe l'ordine fermo senza un WM_MOUSELEAVE che lo liberi (le righe finite restavano in grigio)
static void mouseAtCursor() {
    POINT c;
    if (GetCursorPos(&c) && WindowFromPoint(c) == UI.hwnd && ScreenToClient(UI.hwnd, &c)) mouseUpdate(c.x, c.y);
    else mouseUpdate(-1, -1);
}

// Fine del gesto in corso (bordo di una colonna, barra di scorrimento o selezione nella casella del
// filtro, che resta com'è): keep tiene il risultato, altrimenti (Esc) torna com'era. Anche quando un'altra
// finestra prende il mouse: senza, il gesto resterebbe aperto con il tasto già lasciato e l'ordine fermo
// per sempre
static bool gestureEnd(bool keep) {
    ProcEdges e;
    bool was = tableDragEnd(A, e, keep);
    if (was) layout();
    was = tableScrollBarEnd(A, A, keep) || was;
    was = perfScrollBarEnd(keep) || was;
    was = tableFilterDragEnd(A) || was;
    if (was) {
        // Durante il gesto il mouse non aggiornava niente: dov'è adesso (fuori dalla finestra, dopo
        // Alt+Tab o un trascinamento uscito), così l'ordine fermo per il mouse non resta acceso
        mouseAtCursor();
        unfreezeCheck();
    }
    return was;
}

// Il mouse si è mosso (o la tabella è cambiata sotto di lui): hover, bordi, ordine fermo
static void mouseUpdate(int x, int y) {
    updPanelMove(x, y);
    if (x >= 0 && updPanelIn(x, y)) x = y = -1; // il pannellino di ⚙ copre ciò che sta sotto
    A.mx = x;
    A.my = y;
    bool in = x >= 0 && inTable(x, y);
    if (in != A.mouseIn) {
        A.mouseIn = in;
        if (!in) unfreezeCheck(); // il mouse esce dalla tabella: si riordina (DESIGN §4)
    }
    int h = x >= 0 ? rowAt(x, y) : -1;
    int gh = x >= 0 ? groupAt(x, y) : -1;
    const TableCols& cols = partCols();
    int b = x >= 0 && inHead(x, y) ? tableColBorderAt(cols, A, x, UI.padX) : -1;
    // L'imbuto del filtro compare sulla colonna sotto il mouse (colFltHead), e l'imbuto stesso sotto il
    // mouse dipende da quello: prima l'uno, poi l'altro (core/table-cols.cpp, tableGlyphShown)
    int fh = x >= 0 && b < 0 && inHead(x, y) ? tableFilterHeadAt(cols, A, A, headBox(), x, y, UI.padX) : -1;
    bool fhChanged = fh != A.colFltHead;
    A.colFltHead = fh;
    int fg = x >= 0 && inHead(x, y) ? tableGlyphAt(cols, A, A, A, headBox(), x, y, UI.padX, colFltMenu()) : -1;
    sidebarHoverSet(x >= 0 ? sideHoverAt(x, y) : -1); // le voci delle parti e i totali
    sidebarOptionsHover(x, y);                        // ⚙ in fondo
    if (A.part == PART_PERF) perfHoverAt(x, y);       // il grafico e il titolo della CPU sotto il mouse
    bool fc = x >= 0 && tableFilterClearAt(A, x, y);
    bool sh = x >= 0 && shieldAt(x, y);
    bool eh = x >= 0 && detEdgeAt(x, y);
    bool se = x >= 0 && !statsCovers(x, y) && sidebarEdgeAt(x, y);
    int lk = x >= 0 ? detLinkAt(x, y) : -1;
    bool ph = x >= 0 && svcPidAt(h, x);
    int ga = -1, gm = x >= 0 ? detGraphAt(x, y, ga) : -1; // la linea sul campione dei grafici del pannello
    if (fhChanged || h != A.hover || gh != A.groupHover || b != A.colHover || fg != A.colFltGlyph || fc != A.fltClearHover || sh != A.shHover ||
        eh != A.detEdgeHover || lk != A.detLinkHover || se != A.sideEdgeHover || ph != A.svcPidHover || gm != A.detGraphHover || ga != A.detGraphAge) {
        A.detGraphHover = gm;
        A.detGraphAge = ga;
        A.svcPidHover = ph;
        A.sideEdgeHover = se;
        A.hover = h;
        A.groupHover = gh;
        A.colHover = b;
        A.colFltGlyph = fg;
        A.fltClearHover = fc;
        A.shHover = sh;
        A.detEdgeHover = eh;
        A.detLinkHover = lk;
        UI.dirty = true;
    }
}

// Un tooltip di gruppo è legato all'indice del gruppo, e i gruppi si rifanno anche col mouse fermo (un altro
// raggruppamento, i gruppi che nascono quando l'ordine si libera): se lì c'è un altro gruppo si chiude; se è
// lo stesso con altre righe o chiuso, il testo si rifà. Solo se si vede
static void tipGroupFollow() {
    if (T.kind != TIP_GROUP || !T.visible) return;
    if (T.index < 0 || T.index >= (int)A.groups.size() || !tableValueSame(A.groups[(size_t)T.index].v, A.tipGroup)) { tipHide(); return; }
    const Group& g = A.groups[(size_t)T.index];
    if (g.total != A.tipGroupTotal || g.closed != A.tipGroupClosed) { tipShow(); UI.dirty = true; }
}

// A ogni frame: le righe si sono spostate sotto il mouse fermo (rotellina, barra, filtro). L'hover va
// alla riga che ora sta lì, accesa com'era, e non resta su quella che se ne va (DESIGN comune §5, §6)
static void hoverFollow() {
    if (A.mx < 0 || appBusy() || UI.menu.open) return;
    int gh = groupAt((int)A.mx, (int)A.my);
    if (gh != A.groupHover) { A.groupHover = gh; UI.dirty = true; } // le intestazioni dei gruppi si sono mosse sotto il mouse fermo
    tipGroupFollow();
    detGraphFollow(); // i grafici del pannello: spostati da una riga del pannello, cresciuti da destra
    int h = rowAt(A.mx, A.my);
    if (h == A.hover) return;
    hoverFadeMoved(A.rowFade, h);
    A.hover = h;
    actHover(h); // la rotellina porta un'altra riga sotto il mouse fermo: anche questo è uscire dalla riga
    UI.dirty = true;
}

// Il tooltip dell'elemento sotto il mouse: il titolo di una colonna, il campo del filtro, lo scudo, il
// bordo, i collegamenti e i grafici CPU e Memoria del pannello di dettaglio, un'intestazione di gruppo, una riga
// (solo con il pannello nascosto: DESIGN §4), un totale e il bordo della barra laterale; in Prestazioni il campione
// di un grafico e il titolo della CPU. Anche col mouse fermo, quando ciò che c'è sotto si sposta (perfPush)
static void tipMouseMove(int x, int y) {
    if (!tipAllowed()) return;
    if (updPanelIn(x, y)) { tipHide(); return; } // il pannellino di ⚙ non ha tooltip, e copre quelli sotto
    int kind = 0, index = -1;
    // Il bordo della barra per primo: la sua fascia entra nell'intestazione, dove il clic trascina il bordo
    if (!statsCovers(x, y) && sidebarEdgeAt(x, y)) kind = TIP_SIDE_EDGE;
    else if (sidebarOptionsAt(x, y)) kind = TIP_SIDE_OPTIONS;
    else if (A.part == PART_PERF) { // un grafico, il titolo della CPU (perfHoverAt), lo scudo, un totale
        if (!perfTipAt(kind, index)) {
            if (shieldAt(x, y)) kind = TIP_SHIELD;
            else if (int ti = sideTotalAt(x, y); ti >= 0) { kind = TIP_TOTAL; index = ti; }
        }
    }
    else if (!statsCovers(x, y) && !tableTipHeadAt(partCols(), A, A, A, headBox(), x, y, UI.padX, colFltMenu(), kind, index)) {
        if (tableFilterFieldAt(A, x, y)) kind = TIP_TABLE_FILTER;
        else if (shieldAt(x, y)) kind = TIP_SHIELD;
        else if (detEdgeAt(x, y)) kind = TIP_DET_EDGE;
        else if (int li = detLinkAt(x, y); li >= 0) {
            int lk = A.detLinks[(size_t)li].kind;
            kind = lk == LINK_PATH ? TIP_DET_PATH : lk == LINK_FILES ? TIP_DET_FILES : TIP_DET_LINK;
            index = kind == TIP_DET_LINK ? li : 0;
        }
        else if (int ga = -1, gm = detGraphAt(x, y, ga); gm >= 0) { kind = TIP_DET_GRAPH; index = gm << 8 | ga; } // il campione di CPU o Memoria
        else if (int c = detCutAt(x, y); c >= 0) { kind = TIP_DET_CUT; index = c; } // un testo troncato del pannello: per intero
        else if (int gh = groupAt(x, y); gh >= 0) { kind = TIP_GROUP; index = gh; } // chiude o apre il gruppo
        else if (int ti = sideTotalAt(x, y); ti >= 0) { kind = TIP_TOTAL; index = ti; } // che cosa conta e su che cosa si misura la barra
        else if (A.detW <= 0) { // con il pannello che si vede dice già tutto
            int vi = rowAt(x, y);
            if (vi >= 0) { kind = procsShown() ? TIP_PROC : A.part == PART_RUN ? TIP_RUN : TIP_SVC; index = (int)A.view[(size_t)vi]; } // la riga di A.procs (A.svcs, A.runs): l'indice della vista cambia con l'ordine
        }
    }
    tipTrack(x, y, kind, index, nullptr);
}

// --- i messaggi -------------------------------------------------------------------------------------
struct SetLoad;
static void onSetLoad(SetLoad* L); // main.cpp

static double g_menuClickAt = -1e18; // l'ultimo clic su un menu (dopo, il doppio clic non conta)
static bool g_menuKeepOpen = false;  // quel clic era su una voce a spunta e il menu è rimasto aperto: il secondo clic conta
static UINT g_menuKeyHeld = 0;       // il tasto che ha appena chiuso il menu: le sue ripetizioni e il suo WM_CHAR (Spazio) non agiscono
static bool g_runSpace = false;      // lo Spazio ha cambiato le App di avvio: il suo WM_CHAR non va nel filtro
static bool g_menuKeyClosed = false; // il tasto Menu ha chiuso il menu: il suo WM_CONTEXTMENU al rilascio non lo riapre

// Con il menu aperto il mouse non aggiorna hover e ordine fermo (WM_MOUSEMOVE esce prima): chiuso il menu si
// rimettono in pari col mouse dov'è adesso, senza aspettare che si muova, e l'ordine si libera se il mouse è fuori
static void menuAfter() {
    if (UI.menu.open) return;
    mouseAtCursor();
    unfreezeCheck();
}

// Il pannellino di ⚙ chiuso da un clic o da un tasto: ciò che copriva torna sotto il mouse, fermo
static void updPanelDismiss() {
    if (!A.updOpen) return;
    updPanelClose();
    mouseAtCursor();
    unfreezeCheck();
}

// Il cursore del mouse nel punto, nullptr se è la freccia di Windows. Si guarda il punto e non l'hover, che è
// ancora quello del movimento prima: WM_SETCURSOR arriva prima del WM_MOUSEMOVE
static LPCWSTR cursorFor(POINT c) {
    if (UI.menu.open) return nullptr;
    if (!appBusy() && filterFieldAt(c.x, c.y) && !tableFilterClearAt(A, c.x, c.y)) return IDC_IBEAM; // non sulla ×
    if (A.colDrag >= 0 || detEdgeAt(c.x, c.y) || (!statsCovers(c.x, c.y) && sidebarEdgeAt(c.x, c.y)) ||
        (inHead(c.x, c.y) && tableColBorderAt(partCols(), A, c.x, UI.padX) >= 0)) return IDC_SIZEWE;
    // un collegamento del pannello, il PID di un servizio, un totale (porta a Prestazioni); le voci delle parti no
    if (detLinkAt(c.x, c.y) >= 0 || svcPidAt(rowAt(c.x, c.y), c.x) || sideTotalAt(c.x, c.y) >= 0) return IDC_HAND;
    return nullptr;
}

#ifdef ZF_DEV
// Il testo più largo che la colonna c può scrivere, con le funzioni vere (procText): numeri grandi quanto si può
// pensare, una data e un processo sospeso. Non legge le forme di procColForm né chi ne
// dipende (colDigits): la prova controlla quelle
static float devColLongest(int c) {
    wchar_t buf[32];
    int n;
    if (A.part == PART_SVC) {
        Svc v;
        v.pid = 99999999;
        wcscpy_s(v.pidText, L"99999999");
        const wchar_t* s = svcText(v, c, buf, n);
        return digitsWidth(s, n);
    }
    if (!procsShown()) return 0;
    Proc q;
    q.pid = 99999999;
    q.key = 133000000000000000ULL ^ ((uint64_t)q.pid << 32); // un giorno del 2022: la data e l'ora
    q.ws = q.commit = (uint64_t)(999999.9 * 1048576.0);
    q.io = 99999.9f * 1048576.0f;
    q.cpu = 100;
    q.threads = (uint32_t)(q.tcp = 9999999);
    q.handles = 99999999;
    float w = 0;
    for (bool sus : { false, true }) {
        q.suspended = sus;
        const wchar_t* s = procText(q, c, buf, n);
        w = std::max(w, digitsWidth(s, n));
    }
    return w;
}
// Il testo più largo che si vede davvero nella colonna c: le righe della vista e i totali dei gruppi
static float devColShown(int c) {
    wchar_t buf[32];
    int n;
    float w = 0;
    for (uint32_t v : A.view) {
        if (A.part == PART_RUN) break; // le App di avvio non hanno numeri
        const wchar_t* s = A.part == PART_SVC ? svcText(A.svcs[v], c, buf, n) : procText(A.procs[v], c, buf, n);
        w = std::max(w, (float)textWidth(s, n));
    }
    if (procsShown()) for (const GroupSum& t : A.groupSums) { n = groupSumText(t, c, buf); w = std::max(w, (float)textWidth(buf, n)); }
    return w;
}
// Le domande di prove\zt-colonne-prova.py, sulla colonna lp della parte che si vede (0: una colonna che non c'è)
static LRESULT devAskCols(WPARAM wp, LPARAM lp) {
    const TableCols& cols = partCols();
    const int c = (int)lp;
    if (wp == 45) { // lo stato, + 100000
        int v = c == 0 ? (int)A.nameRoom : c == 2 ? tableColArrow(cols, A, A.sortCol) : c == 3 ? A.sortCol : c == 4 ? (int)UI.sidebar.visible
              : c == 5 ? (int)(A.detW > 0) : c == 6 ? (int)A.groups.size() : 0;
        if (c == 1) for (int i = 1; i < cols.n; i++) v += (int)A.colWd[i];
        return v + 100000;
    }
    if (c < 0 || c >= cols.n) return 0;
    if (wp == 44) // il punto sul bordo della colonna; 0: quello sull'intestazione del Nome
        return c && A.colWd[c] <= 0 ? 0 : MAKELPARAM((int)(c ? tableColBorderX(cols, A, c, UI.padX) : A.nameX + 4), (int)(A.headY + UI.rowH / 2));
    if (!c) return 0;
    if (wp == 40) return A.colWd[c] > 0 ? 1 + (LRESULT)(tableColEnd(cols, A, c, UI.padX) - tableColStart(cols, A, c, UI.padX)) : 0; // lo spazio per il testo + 1, 0 nascosta
    if (wp == 41) return 1 + (LRESULT)devColLongest(c);
    if (wp == 42) return 1 + (LRESULT)devColShown(c);
    if (wp == 43 && UI.menu.open && UI.menu.kind == MENU_HEADER) // la voce nel menu delle colonne: 2 «non ci sta», 1 senza nota, 0 il menu non c'è
        for (const MenuItem& m : UI.menu.items) if (m.id == M_COLUMN + c) return m.keys && !wcscmp(m.keys, L"non ci sta") ? 2 : 1;
    return 0;
}
// Le domande di prove\zt-letture-prova.py: che cosa dicono adesso i totali, i grafici e l'elenco
static LRESULT devAskRead(WPARAM wp, LPARAM lp) {
    auto row = [&]() -> const Proc* { for (const Proc& p : A.procs) if (p.pid == (DWORD)lp) return &p; return nullptr; };
    if (wp == 62) { // un totale: 1 vuoto, se no 2 + il valore; lp 0 CPU in decimi, 1 MB in uso, 2 KB/s di I/O, 3 di rete, 4 schede video, 5 processori
        double v = lp == 0 ? (A.tot.cpu < 0 ? -1 : A.tot.cpu * 10.0) : lp == 1 ? (A.tot.memTotal ? (double)(A.tot.memUsed >> 20) : -1)
                 : lp == 2 ? A.tot.ioBps / 1024 : lp == 3 ? A.tot.netBps / 1024 : lp == 4 ? (A.tot.gpus.empty() ? -1 : (double)A.tot.gpus.size())
                 : (A.tot.cpuEach.empty() ? -1 : (double)A.tot.cpuEach.size());
        return v < 0 ? 1 : 2 + (LRESULT)v;
    }
    if (wp == 63) { // il grafico lp di Prestazioni (PG_*; 1000 e 1001: CPU e memoria del pannello): i campioni + 1, + 256 per ogni vuoto, + 65536 se l'ultimo è vuoto
        const Proc* p = lp >= 1000 ? menuProc() : nullptr;
        if (p) detHistFill(lp == 1001, *p);
        const GraphHist* g = lp >= 1000 ? (p ? &A.detHist[lp - 1000] : nullptr) : perfHist((int)lp);
        if (!g || !g->n) return 0;
        int gaps = 0;
        for (int a = 0; a < g->count; a++) gaps += !std::isfinite(graphAt(*g, 0, a));
        return 1 + g->count + 256 * gaps + (g->count && !std::isfinite(graphAt(*g, 0, 0)) ? 65536 : 0);
    }
    if (wp == 64) { const Proc* p = row(); return !p ? 0 : p->cpu < 0 ? 1 : 2 + (LRESULT)std::min(1e6f, p->cpu * 10); } // la CPU del PID lp: 0 non c'è, 1 vuota, se no 2 + decimi
    if (wp == 65) { // la y a schermo della riga del PID lp + 100000, 0 se non è nella vista
        if (procsShown()) for (size_t i = 0; i < A.view.size(); i++)
            if (A.procs[A.view[i]].pid == (DWORD)lp) return 100000 + (LRESULT)(A.listTop + tableItemAlong(A, A, (int)i) - A.scrollY);
        return 0;
    }
    if (wp == 66) return 1 + (LRESULT)footCount(); // il numero in fondo + 1
    if (wp == 67) { int n = 0; for (const Group& g : A.groups) n += g.total; return 1 + n; } // la somma dei conteggi dei gruppi + 1
    if (wp == 68) { int n = 0; for (const Proc& p : A.procs) n += p.gone; return 1 + n; } // le righe finite ancora in tabella + 1
    if (wp == 69) { const Proc* p = row(); return p ? 1 + procType(*p) : 0; } // il tipo del PID lp + 1
    if (wp == 70) { // lp 1: i colori del tema opposto a quello voluto, come se Windows fosse cambiato; 2 se i colori sono quelli voluti
        if (lp) { themeColors(!themeWanted()); UI.themeLight = g_themeLight; }
        return 1 + (themeWanted() == (g_themeLight != 0));
    }
    if (wp == 71) return 1 + A.listOld; // 2 se l'elenco è detto non aggiornato
    if (wp == 73) { for (Proc& p : A.procs) if (p.pid == (DWORD)lp) { p.path = L"\\Device\\zqj\\processo-prova.exe"; UI.dirty = true; return 1; } return 0; } // il percorso del PID lp non ha un'unità
    if (wp == 74) { const Proc* p = row(); if (!p) return 0; const IconEntry* ie = exeIcon(p->path, false); return ie && ie->state == 2 ? 2 : 1; } // 2 se l'icona del PID lp si vede
    if (wp == 75) return iswdigit(prioText((LONG)lp)[0]) ? 1 : 2; // 1 se la priorità di base lp si scrive come numero
    if (wp == 76) { // 2 se sopra il grafico lp di Prestazioni c'è un massimo, 1 se c'è solo "—"
        const GraphHist* g = perfHist((int)lp);
        return !g ? 0 : 1 + (perfHead((int)lp, *g).find(L"max") != std::wstring::npos);
    }
    if (wp == 77) { // le righe + 1 del tooltip della Memoria, nella barra laterale; 0 se non si vede; lp 1: lo apre
        if (lp) {
            T.mx = (int)(UI.sidebar.w / 2);
            T.my = (int)(sidebarContentY() + sideTotalsY() + UI.sidebar.itemH * (TOT_MEM + 0.5f));
            T.kind = TIP_TOTAL;
            T.index = TOT_MEM;
            tipShow();
        }
        return T.visible && T.kind == TIP_TOTAL ? 1 + (LRESULT)T.rows.size() : 0;
    }
    if (wp == 78) return 1 + (LRESULT)footSelected(); // i selezionati nella barra in fondo + 1
    if (wp == 79) { // le righe che il menu del filtro della colonna lp conta + 1
        menuOpenFilter((int)lp, 300);
        int n = 0;
        if (UI.menu.open && UI.menu.kind == MENU_FILTER) for (const wchar_t* k = UI.menu.items[0].keys; *k; k++) if (iswdigit(*k)) n = n * 10 + (*k - L'0');
        menuClose();
        return 1 + n;
    }
    if (wp == 80) { partShow((int)lp); return 1; } // si vede la parte lp (PART_*)
    if (wp == 81) { LRESULT us = (LRESULT)(A.mergeMax * 1000); if (lp) A.mergeMax = 0; return 1 + us; } // la presa più lunga, in µs + 1; lp 1: si ricomincia
    mouseUpdate(lp ? GET_X_LPARAM(lp) : -1, lp ? GET_Y_LPARAM(lp) : -1); // 72: come il mouse in quel punto (0: fuori)
    return 1 + (A.mouseIn ? 1 : 0);
}
// Le domande di prove\zt-blocco-prova.py, dalla 28 alla 37 di prove\zt-diritti-*.py e dalla 40 alla 45 di
// prove\zt-colonne-prova.py (messaggio registrato "z-t-dev.prova-chiede"): prima di un gesto lo script
// controlla su quali processi agirebbe e quale voce del menu è accesa, e dopo che nessuna riga aspetta. Non toccano
// niente fuori da z-t-dev: 4 e 5 danno il rifiuto vero (avviso e registro), 8 rende chi giudica più severo
static bool devAsk(UINT msg, WPARAM wp, LPARAM lp, LRESULT& r) {
    static const UINT ask = RegisterWindowMessageW(ZF_ID L".prova-chiede");
    if (msg != ask) return false;
    r = 0;
    if (wp == 0) { // il PID + 1 della riga lp di quelle su cui agirebbe un gesto, 0 oltre l'ultima
        if (!procsShown()) return true;
        std::vector<uint32_t> t = actRows(true);
        if ((size_t)lp < t.size()) r = (LRESULT)A.procs[t[(size_t)lp]].pid + 1;
    } else if (wp == 1) { // le righe in "Terminare?" o "Chiusura…", + 1
        r = 1;
        for (const Proc& p : A.procs) r += p.act == ACT_CONFIRM || p.act == ACT_CLOSING;
    } else if (wp == 11) { // come il mouse sulla riga del PID lp (0: su nessuna) per la conferma; poi le righe che chiedono, + 1; 0 se la riga non si vede
        int vi = -1;
        if (lp) {
            for (size_t i = 0; i < A.view.size() && vi < 0; i++) if (procsShown() && A.procs[A.view[i]].pid == (DWORD)lp) vi = (int)i;
            if (vi < 0) return true;
        }
        actHover(vi);
        r = 1;
        for (const Proc& p : A.procs) r += p.act == ACT_CONFIRM;
    } else if (wp == 12) { // l'avviso di "Terminare?" che si vede: 2 quanti chiedono, 3 la domanda annullata, 1 nessuno dei due
        bool on = A.note.until > nowMs();
        r = on && A.note.text.find(L"da terminare") != std::wstring::npos ? 2 : on && A.note.text.find(L"nella lista") != std::wstring::npos ? 3 : 1;
    } else if (wp == 38) { // l'avviso che si vede: 2 «Accesso negato a …» con lo scudo, 3 senza, 1 un altro o nessuno
        r = A.note.until > nowMs() && !A.note.text.compare(0, 16, L"Accesso negato a") ? (A.note.icon ? 2 : 3) : 1;
    } else if (wp == 39) { // la lista vuota dopo una ricerca: 3 «…che Windows lascia leggere», 2 che nessuno lo tiene
                           // aperto, 1 la lista non è vuota o la ricerca non è finita
        if (procsShown() && A.loaded && holdSaysEmpty() && A.view.empty() && A.groups.empty())
            r = holdEmptyText().find(L"Windows lascia leggere") != std::wstring::npos ? 3 : 2;
        else r = 1;
    } else if (wp == 2) { // il comando della voce accesa del menu aperto, + 1
        if (UI.menu.open && UI.menu.hot >= 0) r = UI.menu.items[(size_t)UI.menu.hot].id + 1;
    } else if (wp == 9) { // le righe in grigio (finite) della vista dei processi, + 1; 0 se la parte è un'altra
        if (!procsShown()) return true; // «nessuna riga in grigio» da un'altra parte farebbe passare la prova a vuoto
        r = 1;
        for (uint32_t v : A.view) r += A.procs[v].gone;
    } else if (wp == 3) { // 2 se si vede l'avviso del blocco, se no 1
        r = A.note.until > nowMs() && (lp == 1 || !A.note.text.compare(0, 14, L"Build di prova")) ? 2 : 1; // lp 1: un avviso qualsiasi
    } else if (wp == 4) { // servizi: solo la funzione che giudica, su tutti quelli veri (mai ControlService o StartService):
        // 2 se li rifiuta tutti (avviso e registro), 1 se ne passa uno, 0 se non sono ancora letti
        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        int seen = 0, passed = 0;
        for (const Svc& v : A.svcs) {
            if (!scm || v.gone || devServiceName(v.name)) continue;
            SC_HANDLE h = OpenServiceW(scm, v.name.c_str(), SERVICE_QUERY_CONFIG);
            if (!h) continue;
            seen++;
            passed += devServiceOk(h, v.name);
            CloseServiceHandle(h);
        }
        if (scm) CloseServiceHandle(scm);
        if (seen) r = passed ? 1 : 2;
        if (r == 2) devRefuse(kDevRefusedSvc);
    } else if (wp == 5) { // App di avvio: la chiave in cui scriverebbe la sorgente lp, senza scriverci: 1 sì, 2 no
        if (lp >= 0 && lp < RUN_SRC_COUNT) {
            RunKey k = runKeyOf(HKEY_CURRENT_USER, kRunSrc[lp], kRunSrc[lp].approved);
            r = 1;
            if (!devRunKeyOk(k.root, k.path)) { devRefuse(kDevRefusedRun); r = 2; }
        }
    } else if (wp == 8) { // lp 1: chi giudica le app di avvio rifiuta anche le chiavi finte (devguard.cpp); 0: come prima
        g_devRunRefuse = lp != 0;
        r = 1;
    } else if (wp == 10) { // il PID lp passa per un processo critico di Windows (0: nessuno); dice se se ne vede l'avviso, 2 sì, 1 no
        g_devCritical = (DWORD)lp;
        r = A.note.until > nowMs() && A.note.text.find(L"indispensabil") != std::wstring::npos ? 2 : 1;
    } else if (wp == 13) { // il cursore che si vedrebbe nel punto lp: 1 freccia, 2 mano, 3 bordo, 4 testo
        LPCWSTR cur = cursorFor(POINT{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) });
        r = cur == IDC_HAND ? 2 : cur == IDC_SIZEWE ? 3 : cur == IDC_IBEAM ? 4 : 1;
    } else if (wp == 14) { // lp 0: il centro dell'interruttore della prima riga; lp 1: del totale CPU; lp 2: della voce Processi; lp 3: dell'imbuto della colonna Tipo; 0 se non c'è
        if (lp == 0 && A.part == PART_RUN && !A.view.empty()) {
            float oy, ox;
            tableScrollOffset(A, A, ox, oy);
            int x = (int)(tableColStart(kRunCols, A, RC_STATE, UI.padX) + px(ui::SWITCH_W) / 2);
            r = MAKELPARAM(x, (int)(A.listTop + tableItemAlong(A, A, 0) - oy + UI.rowH / 2));
        } else if (lp == 3 && procsShown() && A.typeSeen && A.colWd[COL_TYPE] > 0) {
            Box b = tableGlyphBox(partCols(), A, A, headBox(), COL_TYPE, UI.padX);
            r = MAKELPARAM((int)(b.x + b.w / 2), (int)(b.y + b.h / 2));
        } else if (lp == 1 || lp == 2) {
            for (int y = 0; y < 900 && !r; y++)
                if (lp == 1 ? sideTotalAt(20, y) == TOT_CPU : sidePartAt(20, y) == PART_PROCS) r = MAKELPARAM(20, y + (int)UI.sidebar.itemH / 2);
        }
    } else if (wp == 7) { // il PID + 1 della riga del cursore (il menu delle righe legge da lei); 0 se è finito
        if (procsShown() && A.sel >= 0 && A.sel < (int)A.view.size() && !A.procs[A.view[(size_t)A.sel]].gone)
            r = (LRESULT)A.procs[A.view[(size_t)A.sel]].pid + 1;
    } else if (wp == 15) { // il tooltip della riga del PID lp: 2 dice «Accesso negato», 1 no, 0 se il dettaglio non c'è ancora
        int row = -1;
        for (size_t i = 0; i < A.procs.size() && row < 0; i++) if (A.procs[i].pid == (DWORD)lp && !A.procs[i].gone) row = (int)i;
        if (row < 0) return true;
        detailRequest(A.procs[(size_t)row].key);
        if (!detailOf(A.procs[(size_t)row].key)) return true;
        T.kind = TIP_PROC; T.index = row;
        r = 1;
        if (appTipBuild()) for (auto& l : T.rows) if (!wcsncmp(l.second.c_str(), L"Accesso negato", 14)) r = 2;
        tipHide();
    } else if (wp == 16) { // lp 0: il punto sul bordo del pannello (0: non si vede); lp 1: la larghezza che si vede, in pixel
        if (lp == 1) r = (LRESULT)A.detW;
        else if (A.detW > 0) r = MAKELPARAM((int)A.detX + 2, 300);
    } else if (wp == 17) { // lp 0: quanti testi troncati ha il pannello; lp i + 1: il punto nel mezzo dell'i-esimo
        if (!lp) r = (LRESULT)A.detCuts.size();
        else if ((size_t)lp <= A.detCuts.size()) {
            const DetCut& c = A.detCuts[(size_t)lp - 1];
            r = MAKELPARAM((int)(c.x + c.w / 2), (int)(c.y + std::min(c.h, (float)UI.rowH) / 2));
        }
    } else if (wp == 18) { // la lunghezza del titolo del tooltip nel punto lp, se è quello di un testo troncato
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp), c = detCutAt(x, y);
        if (c < 0) return true;
        T.kind = TIP_DET_CUT; T.index = c; T.mx = x; T.my = y;
        if (appTipBuild()) r = (LRESULT)T.title.size();
        tipHide();
    } else if (wp == 20) { // le letture guastate da adesso (DEV_*, totali.cpp); 0: come prima
        InterlockedExchange(&g_devRead, (LONG)lp);
        r = 1;
    } else if (wp >= 62 && wp <= 81) {
        r = devAskRead(wp, lp);
    } else if (wp == 21) { // 1, + 1 se il totale I/O ha un valore, + 2 se ce l'ha la rete
        r = 1 + (A.tot.ioBps >= 0 ? 1 : 0) + (A.tot.netBps >= 0 ? 2 : 0);
    } else if (wp == 22) { // chi tiene aperto il percorso del filtro: lo stato (HOLD_*), + 10 se la ricerca è partita
        r = A.holdState + (A.holdGen ? 10 : 0);
    } else if (wp == 23) { // 1, + 1 se il grafico di I/O ha l'ultimo campione, + 2 se ce l'ha quello della rete
        auto last = [](const GraphHist& g) { return g.count > 0 && std::isfinite(graphAt(g, 0, 0)); };
        r = 1 + (last(A.perf.io) ? 1 : 0) + (last(A.perf.net) ? 2 : 0);
    } else if (wp == 24) { // quanto è durata l'ultima ricerca di chi tiene aperto, senza l'attesa dell'anello: ms + 1
        r = (LRESULT)A.holdMs + 1;
    } else if (wp == 25) { // i file aperti del dettaglio della riga del cursore: 0 non ancora letti; se no 1, + 2 se di qualche file manca il nome, + 4 per ogni file
        if (procsShown() && A.sel >= 0 && A.sel < (int)A.view.size()) {
            const Detail* d = detailOf(A.procs[A.view[(size_t)A.sel]].key);
            if (d && d->filesRead) r = 1 + (d->filesMissing ? 2 : 0) + 4 * (LRESULT)d->files.size();
        }
    } else if (wp == 26) { // chi tiene aperto il percorso del filtro: i processi trovati + 1, + 1000 se l'avviso dice che un file non risponde
        r = (LRESULT)A.holdKeys.size() + 1 + (A.note.until > nowMs() && A.note.text.find(L"non risponde") != std::wstring::npos ? 1000 : 0);
    } else if (wp == 27) { // gli handle su cui un thread abbandonato è fermo (nomi.cpp) + 1
        AcquireSRWLockShared(&g_stuckLock);
        r = g_stuckN + 1;
        ReleaseSRWLockShared(&g_stuckLock);
    } else if (wp == 56) { // i file aperti e il dettaglio guastati da adesso (DEVO_*, nomi.cpp); 0: come prima
        InterlockedExchange(&g_devOpen, (LONG)lp);
        r = 1;
    } else if (wp == 57) { // il carattere LOWORD(lp) del testo HIWORD(lp) dell'ultimo frame: 0 la lista vuota, 1 il pannello, 2 il conteggio in fondo, 3 il suggerimento del filtro
        if (HIWORD(lp) < _countof(g_devText) && LOWORD(lp) < g_devText[HIWORD(lp)].size()) r = g_devText[HIWORD(lp)][LOWORD(lp)];
    } else if (wp == 58) { // 2 se il processo lp è tra quelli che la ricerca ha trovato, e vivo; se no 1
        r = 1;
        for (const Proc& p : A.procs) if (p.pid == (DWORD)lp && !p.gone && A.holdKeys.count(p.key)) r = 2;
    } else if (wp == 59) { // le ricerche in corso sui loro thread, + 1; lp 1: i confronti dei nomi che non tornano, + 100
        if (lp == 1) r = holdSelfTest() + 100;
        else r = (LRESULT)InterlockedCompareExchange(&g_devHolds, 0, 0) + 1;
    } else if (wp == 19) { // 2 se si vede «caricamento…», se no 1
        r = A.footLoading ? 2 : 1;
    } else if (wp == 28) { // il carattere lp dell'avviso che si vede (0: finito, o nessun avviso)
        if (A.note.until > nowMs() && (size_t)lp < A.note.text.size()) r = A.note.text[(size_t)lp];
    } else if (wp == 29) { // Servizi: il carattere LOWORD(lp) della cella HIWORD(lp) (SC_*) della riga del cursore
        if (A.part == PART_SVC && A.sel >= 0 && A.sel < (int)A.view.size() && HIWORD(lp) < SC_COUNT) {
            wchar_t buf[32];
            int n;
            const wchar_t* s = svcText(A.svcs[A.view[(size_t)A.sel]], HIWORD(lp), buf, n);
            if (LOWORD(lp) < n) r = s[LOWORD(lp)];
        }
    } else if (wp == 30) { // le righe della vista + 1
        r = (LRESULT)A.view.size() + 1;
    } else if (wp == 31) { // il centro della cella SC_PID (lp 0) o del bordo sinistro della stessa (lp 1) della riga del cursore dei Servizi
        if (A.part == PART_SVC && A.sel >= 0 && A.sel < (int)A.view.size() && A.colWd[SC_PID] > 0) {
            float ox, oy;
            tableScrollOffset(A, A, ox, oy);
            const float x0 = tableColStart(kSvcCols, A, SC_PID, UI.padX), x1 = tableColEnd(kSvcCols, A, SC_PID, UI.padX);
            const Svc& v = A.svcs[A.view[(size_t)A.sel]];
            const float w = (float)textWidth(v.pidText, (int)wcslen(v.pidText));
            r = MAKELPARAM((int)(lp ? std::max(x0, x1 - w) - 4 : x1 - std::max(w, 1.0f) / 2),
                           (int)(A.listTop + tableItemAlong(A, A, A.sel) - oy + UI.rowH / 2));
        }
    } else if (wp == 32) { // il punto nell'intestazione del gruppo lp, 0 se non si vede
        for (int y = (int)A.listTop; y < (int)A.footY && !r; y++)
            if (groupAt((int)A.nameX + 8, y) == (int)lp) r = MAKELPARAM((int)A.nameX + 8, y + 4);
    } else if (wp == 33) { // il centro dell'imbuto del filtro della colonna lp
        if (lp > 0 && lp < partCols().n) {
            const Box b = tableGlyphBox(partCols(), A, A, headBox(), (int)lp, UI.padX);
            r = MAKELPARAM((int)(b.x + b.w / 2), (int)(b.y + b.h / 2));
        }
    } else if (wp == 34) { // il carattere lp del nome della voce accesa del menu aperto
        if (UI.menu.open && UI.menu.hot >= 0 && (size_t)lp < wcslen(UI.menu.items[(size_t)UI.menu.hot].label))
            r = UI.menu.items[(size_t)UI.menu.hot].label[(size_t)lp];
    } else if (wp == 35) { // 2 se il processo lp è tra le righe della vista, se no 1
        r = 1;
        if (procsShown()) for (uint32_t v : A.view) if (A.procs[v].pid == (DWORD)lp && !A.procs[v].gone) r = 2;
    } else if (wp == 36) { // il centro dello scudo in fondo, 0 se non c'è
        if (A.shW > 0) r = MAKELPARAM((int)(A.shX + A.shW / 2), (int)(A.footY - UI.statusH / 2));
    } else if (wp == 37) { // il carattere lp del filtro di adesso
        if ((size_t)lp < A.filter.size()) r = A.filter[(size_t)lp];
    } else if (wp >= 40 && wp <= 45) {
        r = devAskCols(wp, lp);
    } else if (wp == 46) { // App di avvio: il carattere LOWORD(lp) della riga lp >> 24 della vista; il campo lp >> 16 & 255:
                           // una colonna (RC_*), RC_COUNT l'exe trovato, RC_COUNT + 1 la voce
        const size_t vi = (size_t)(lp >> 24), i = LOWORD(lp);
        const int c = (int)(lp >> 16 & 255);
        if (A.part == PART_RUN && vi < A.view.size()) {
            const RunItem& v = A.runs[A.view[vi]];
            int n = (int)(c == RC_COUNT ? v.exe : v.entry).size();
            const wchar_t* s = c < RC_COUNT ? runText(v, c, n) : c == RC_COUNT ? v.exe.c_str() : v.entry.c_str();
            if (i < (size_t)n) r = s[i];
        }
    } else if (wp == 47) { // App di avvio: lp 0: 2 se la prima lettura è arrivata, se no 1; lp 1: 2 se la lista vuota dice che non si è letta;
                           // lp 2: 2 se si cercano ancora gli exe di un altro PC; lp 3: le accese + 1
        if (lp == 3) r = A.runLive + 1;
        else r = (lp == 2 ? A.runNetBusy : lp ? wcsstr(runEmptyText(), L"non lette") != nullptr : A.runLoaded) ? 2 : 1;
    } else if (wp == 48) { // App di avvio: il carattere LOWORD(lp) del tooltip della riga lp >> 24 della vista
        if (A.part == PART_RUN && (size_t)(lp >> 24) < A.view.size()) {
            T.kind = TIP_RUN; T.index = (int)A.view[(size_t)(lp >> 24)];
            std::wstring s;
            if (appTipBuild()) for (auto& l : T.rows) s += l.first + L": " + l.second + L"\n";
            if (LOWORD(lp) < s.size()) r = s[LOWORD(lp)];
            tipHide();
        }
    } else if (wp == 49) { // il carattere LOWORD(lp) della voce HIWORD(lp) del menu aperto
        if (UI.menu.open && HIWORD(lp) < UI.menu.items.size()) {
            const wchar_t* s = UI.menu.items[HIWORD(lp)].label;
            if (s && LOWORD(lp) < wcslen(s)) r = s[LOWORD(lp)];
        }
    } else if (wp == 50) { // il PID + 1 della riga lp della vista dei processi, 0 oltre l'ultima
        if (procsShown() && (size_t)lp < A.view.size()) r = (LRESULT)A.procs[A.view[(size_t)lp]].pid + 1;
    } else if (wp == 51) { // lp 1: i gesti non saltano i processi finiti (come in z-t.exe, dove il blocco non c'è)
        g_devKeepGone = lp != 0;
        r = 1;
    } else if (wp == 52) { // lp 1: le letture dei processi non si prendono più, la tabella resta com'è (un processo
                           // finito non è ancora sparito); 2: quelle dei servizi; 0: come prima
        g_devFreeze = lp;
        r = 1;
    } else if (wp == 60) { // i servizi finti si rileggono dal loro file (devservizi.cpp)
        if (!g_fakeFile.empty()) { fakeLoad(); r = 1; }
    } else if (wp == 61) { // lo scorrimento della tabella che si vede, in pixel, + 1
        r = (LRESULT)A.scrollY + 1;
    } else if (wp == 54) { // il centro del lp-esimo collegamento a un processo del pannello (-1: del titolo «File aperti»), 0 se non c'è
        int n = 0;
        for (const DetLink& l : A.detLinks)
            if (lp == -1 ? l.kind == LINK_FILES : l.kind == LINK_PROC && n++ == (int)lp) r = MAKELPARAM((int)(l.x + l.w / 2), (int)(l.y + l.h / 2));
    } else if (wp == 55) { // il cursore alla riga lp e, senza un frame in mezzo, il clic sul percorso del pannello:
                           // il PID + 1 di chi si aprirebbe (non si apre niente), 0 se il collegamento non c'è
        for (const DetLink& l : A.detLinks) {
            if (l.kind != LINK_PATH) continue;
            const int x = (int)(l.x + l.w / 2), y = (int)(l.y + l.h / 2);
            cursorTo((int)lp, false);
            g_devNoOpen = true;
            g_devOpened = 0;
            detLinkClick(x, y, false);
            g_devNoOpen = false;
            if (g_devOpened) r = (LRESULT)g_devOpened + 1;
            break;
        }
    } else if (wp == 82) { // «Riavvia come amministratore» senza la richiesta di Windows (g_devElevate): lp 1 parte
                           // un altro z-t-dev, 2 un programma che finisce subito, 3 la richiesta resta aperta 4 s e
                           // poi si annulla, 0 come prima
        g_devElevate = (int)lp;
        r = 1;
    } else if (wp == 84) { // l'avviso di una versione nuova, con lo stato lp (UP_*): il testo del motore col posto di [z]t
        UpdJob j;
        j.st = (int)lp;
        j.version = L"9.9.9";
        j.err = L"questa è una build di prova";
        notice(updNewText(j), true);
        r = 1;
    } else if (wp == 83) { // chi sta usando il PC, da adesso (DEVU_*, core/utente.cpp): per le App di avvio, non per i dati
        InterlockedExchange(&g_devUser, (LONG)lp);
        r = 1;
    } else if (wp == 53) { // quante righe avrebbe un'azione, nella parte che si vede, + 1
        r = 1 + (LRESULT)(A.part == PART_SVC ? svcRows(true).size() : A.part == PART_RUN ? runRows(true).size() : actRows(true).size());
    } else if (wp == 6) { // 2 se lo Spazio cambierebbe la sola voce finta delle chiavi di prova, se no 1
        r = 1;
        if (!g_runTest.empty() && A.part == PART_RUN && A.sel >= 0 && A.sel < (int)A.view.size()) {
            std::vector<uint32_t> t = runRows(true);
            if (t.size() == 1 && A.runs[t[0]].entry == L"zqj-finta") r = 2;
        }
    }
    return true;
}
#endif

static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
#ifdef ZF_DEV
    if (LRESULT r; devAsk(msg, wp, lp, r)) return r;
#endif
    switch (msg) {
    case WM_APP_PROCS: onProcs((ProcSnap*)lp); return 0;
    case WM_APP_SETLOAD: onSetLoad((SetLoad*)lp); return 0;
    case WM_APP_DETAIL: onDetail((DetailRes*)lp); return 0;
    case WM_APP_EXTRA: onExtra((ExtraRes*)lp); return 0;
    case WM_APP_ACTDONE: onActDone((ActDone*)lp); return 0;
    case WM_APP_HOLD: onHold((HoldRes*)lp); return 0;
    case WM_APP_SVCS: onSvcs((SvcSnap*)lp); return 0;
    case WM_APP_SVCDONE: onSvcDone((SvcDone*)lp); return 0;
    case WM_APP_RUNS: onRuns((RunSnap*)lp); return 0;
    case WM_APP_RUNDONE: onRunDone((RunDone*)lp); return 0;
    case WM_APP_RUNNET: onRunNet((RunNetDone*)lp); return 0;
    case WM_DROPFILES: { // un file trascinato (anche da [z]f): il suo percorso nel filtro, e chi lo tiene aperto subito
        // DragQueryFileW è di shell32, a caricamento ritardato: il primo file trascinato la carica qui, sul
        // thread dell'interfaccia (inevitabile: l'HDROP è di questo messaggio); il registro dei messaggi lenti lo misura
        HDROP drop = (HDROP)wp;
        if (appBusy() || UI.menu.open) { DragFinish(drop); return 0; } // un gesto in corso: niente altro
        UINT len = DragQueryFileW(drop, 0, nullptr, 0), count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
        std::wstring p;
        if (len && len < ui::PATH_MAX_W) {
            p.resize(len + 1);
            p.resize(DragQueryFileW(drop, 0, &p[0], len + 1));
        }
        DragFinish(drop);
        if (p.empty()) { if (len) notice(L"Percorso troppo lungo da cercare", false); return 0; } // 0: niente di trascinato
        // Si trascina un file per arrivare ai processi che lo tengono aperto: la tastiera torna alla lista, così
        // Canc va a loro e non al testo del filtro (DESIGN [z]t §6). Anche un Ctrl+V in ritardo resta fuori
        tableFilterBlur(A);
        // Dopo il rilascio Windows lascia davanti la finestra da cui si è trascinato: Canc andrebbe a lei, ed eliminerebbe
        // il file. Windows può negare il primo piano: non c'è altro da fare, ma il registro lo dice
#ifdef ZF_DEV
        if (!GetEnvironmentVariableW(L"ZF_DIETRO", nullptr, 0)) // le prove a messaggi restano dietro, come in [z]f
#endif
        {
            SetForegroundWindow(hwnd);
            if (GetForegroundWindow() != hwnd) hitchLog("file trascinato: primo piano negato", 0, 0);
        }
        partShow(PART_PROCS); // chi tiene aperto un file sono processi
        A.filter = p;
        A.wrote = true; // trascinato è come scritto: il primo processo trovato è scelto
        holdCheck(true);
        filterChanged(false);
        if (count > 1 && A.holdState != HOLD_FAILED) notice(L"Più file trascinati: cercato solo il primo", true); // l'errore resta
        return 0;
    }
    // Il filtro non cambia sotto un menu aperto: le sue voci agiscono sulle righe scelte, o su quella del cursore,
    // e con un altro filtro sarebbero altri processi. Un testo da incollare arrivato tardi si scarta (è ancora negli
    // appunti); quello di un taglio non riuscito è solo qui: torna, e il menu si chiude
    case WM_APP_CLIPSET: { // il testo è negli appunti, o no: l'avviso del motore, solo per l'ultima copia chiesta
        std::unique_ptr<ClipSet> c((ClipSet*)lp);
        if (tableFilterClipRestore(A, A, *c)) { // Ctrl+X nella casella: se gli appunti non lo prendono, il testo torna
            const bool menu = UI.menu.open;
            if (menu) menuClose();
            if (menu && GetKeyState(VK_APPS) < 0) g_menuKeyClosed = true; // il tasto Menu è ancora giù: al rilascio non lo riapre
            filterChanged(true);
            if (menu) menuAfter();
        }
        clipSetNotice(*c);
        return 0;
    }
    case WM_APP_CLIPTEXT: { // Ctrl+V nella casella del filtro: il testo degli appunti, letto su un thread
        std::unique_ptr<ClipText> c((ClipText*)lp);
        clipTextNotice(*c); // gli appunti che non si aprono: un avviso, anche se il menu o un gesto in corso scarta il testo
        if (!UI.menu.open && !appBusy() && c->gen == g_clipGen && tableFilterPaste(A, A, c->target, c->text)) { A.wrote = true; filterChanged(false); } // una richiesta più recente la sostituisce
        return 0;
    }
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (!UI.trackingMouse) {
            TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 };
            UI.trackingMouse = TrackMouseEvent(&t) != 0;
        }
        if (UI.menu.open) { // la voce sotto il mouse; il resto sta fermo finché il menu è aperto
            int h = menuHit(x, y);
            if (h != UI.menu.hot) { UI.menu.hot = h; UI.dirty = true; }
            return 0;
        }
        if (A.colDrag >= 0) { ProcEdges e; tableDragMove(A, e, x, y); return 0; }
        if (A.thumbDrag) { tableScrollBarMove(A, A, x, y); return 0; }
        if (A.perf.thumbDrag) { perfScrollBarMove(y); return 0; }
        if (A.fltDrag) { // selezione nella casella del filtro; il tasto già lasciato la chiude
            if (wp & MK_LBUTTON) { tableFilterDrag(A, x); return 0; }
            gestureEnd(true);
        }
        bool moved = x != A.mx || y != A.my; // Windows manda un movimento anche a mouse fermo, quando una finestra si chiude
        mouseUpdate(x, y);
        if (moved) actHover(rowAt(x, y)); // uscendo dalla riga che chiede "Terminare?" la conferma si annulla (DESIGN §5)
        tipMouseMove(x, y);
        return 0;
    }
    case WM_MOUSELEAVE: // fuori dalla finestra (o nella barra del titolo): niente hover né tooltip
        UI.trackingMouse = false;
        if (appBusy()) return 0; // il gesto ha il mouse catturato: lo segue anche fuori
        mouseUpdate(-1, -1);
        actHover(-1); // fuori dalla finestra la conferma sul posto si annulla
        tipHide();
        return 0;
    case WM_SETCURSOR:
        if (POINT c; LOWORD(lp) == HTCLIENT && A.updOpen && GetCursorPos(&c) && ScreenToClient(hwnd, &c) && updPanelIn(c.x, c.y)) {
            // La versione porta alla sua Release; il punto di adesso, perché A.updHot è del movimento prima
            SetCursor(LoadCursorW(nullptr, updRowAt(A.updRow, c.x, c.y) == UPD_HIT_VERSION ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        // Trascinando il cursore resta, perché col mouse preso WM_SETCURSOR non arriva
        if (POINT c; LOWORD(lp) == HTCLIENT && GetCursorPos(&c) && ScreenToClient(hwnd, &c))
            if (LPCWSTR cur = cursorFor(c)) {
                SetCursor(LoadCursorW(nullptr, cur));
                return TRUE;
            }
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tipHide(); // il tooltip sparisce a ogni clic, tasto o rotellina (DESIGN comune §8)
        bool dbl = msg == WM_LBUTTONDBLCLK;
        // Il secondo clic di un doppio clic su una voce di menu non è una scelta: né della voce del menu
        // che prende il posto del primo (Priorità…), né di ciò che sta sotto il menu chiuso
        // (le voci a spunta, che lasciano il menu aperto, contano due volte: DESIGN comune §7)
        if (dbl && nowMs() - g_menuClickAt < GetDoubleClickTime() && !(g_menuKeepOpen && UI.menu.open && menuInside(x, y))) return 0;
        if (UI.menu.open) {
            g_menuClickAt = nowMs();
            int h = menuInside(x, y) ? menuHit(x, y) : -1;
            bool keep = h >= 0 && UI.menu.items[(size_t)h].keep;
            if (menuInside(x, y)) menuExec(h);
            else menuClose();
            g_menuKeepOpen = keep && UI.menu.open;
            menuAfter();
            return 0;
        }
        // Il pannellino di ⚙ aperto: dentro agisce la riga (il secondo clic di un doppio clic no), fuori si
        // chiude e basta (⚙ compreso: lo richiude). Il secondo clic di un doppio clic non richiude ciò che il
        // primo ha aperto e non arriva a ciò che stava sotto (come per il menu)
        if (A.updOpen) {
            if (updPanelIn(x, y)) { if (!dbl) updPanelClick(x, y); }
            else if (!dbl) {
                g_menuClickAt = nowMs();
                g_menuKeepOpen = false;
                updPanelDismiss();
            }
            return 0;
        }
        // Il clic sulla domanda "Terminare?" è il secondo gesto; ogni altro clic annulla la conferma sul
        // posto (DESIGN §5), anche l'attesa di "Chiusura…". Il secondo clic di un doppio clic non
        // conferma e non annulla: il primo ha già deciso (confirmPress, DESIGN comune §7)
        if (confirmPress(CONFIRM_PROC, !statsCovers(x, y) && procAskAt(x, y), dbl)) { actTerminate(); return 0; }
        if (!dbl) actCancel();
        if (!statsCovers(x, y)) {
            if (shieldAt(x, y)) { if (!dbl) actElevate(); return 0; }
            if (sidebarOptionsAt(x, y)) { if (!dbl) updPanelToggle(); return 0; } // ⚙ in fondo alla barra o nella banda
            if (sidebarEdgeAt(x, y)) { // il bordo della barra laterale: il gesto dei bordi; doppio clic, la larghezza predefinita
                ProcEdges e;
                if (dbl) { sidebarEdgeReset(); layout(); }
                else tableDragStart(A, e, EDGE_SIDE, x, y);
                return 0;
            }
            if (detEdgeAt(x, y)) { // il bordo del pannello di dettaglio: lo stesso gesto, stesso doppio clic
                ProcEdges e;
                if (dbl) detailEdgeReset();
                else tableDragStart(A, e, EDGE_DETAIL, x, y);
                return 0;
            }
            if (detLinkClick(x, y, dbl)) return 0;
            if (int pa = sidePartAt(x, y); pa >= 0) { if (!dbl) partShow(pa); return 0; } // una parte: la sua tabella
            if (int ti = sideTotalAt(x, y); ti >= 0) { if (!dbl) perfFocus(ti); return 0; } // un totale: il suo grafico in Prestazioni
        }
        // Il campo del filtro: il clic gli dà la tastiera (casella), mette il cursore e trascinando seleziona;
        // il secondo clic di un doppio clic prende la parola. La × prosegue sotto
        if (filterFieldAt(x, y) && tableFilterPress(A, A, x, y, (wp & MK_SHIFT) != 0, dbl)) return 0;
        // Prestazioni: il titolo della CPU apre e chiude "Per processore", come un gruppo (il secondo clic di un
        // doppio clic non lo rimette com'era); il resto della pagina non si clicca. La barra di scorrimento prende
        // anche il secondo clic di un doppio clic (come quella delle tabelle: il cursore si riprende e basta)
        if (A.part == PART_PERF) {
            if (!statsCovers(x, y) && perfScrollBarDown(x, y)) return 0;
            perfHoverAt(x, y);
            if (!dbl && A.perf.titleHover) perfEachToggle();
            return 0;
        }
        if (inHead(x, y)) {
            const TableCols& cols = partCols();
            int b = tableColBorderAt(cols, A, x, UI.padX);
            if (b > 0) {
                ProcEdges e;
                e.fit = dbl;
                if (dbl) partRows([&](const auto& rows) { tableColFit(cols, A, A, A, rows, e, b, UI.padX); });
                else tableDragStart(A, e, b, x, y);
                return 0;
            }
            if (dbl) return 0; // il secondo clic non rimette l'ordine di prima né riapre il menu
            if (int fg = tableGlyphAt(cols, A, A, A, headBox(), x, y, UI.padX, colFltMenu()); fg >= 0) { // l'imbuto: il filtro della colonna
                menuOpenFilter(fg, tableGlyphBox(cols, A, A, headBox(), fg, UI.padX).x);
                g_menuClickAt = nowMs(); // il secondo clic di un doppio clic non chiude il menu appena aperto
                g_menuKeepOpen = false;
                return 0;
            }
            sortBy(tableColAt(cols, A, x, UI.padX));
            return 0;
        }
        if (!statsCovers(x, y) && tableScrollBarDown(A, A, x, y)) return 0; // sulla traccia il cursore salta lì e si prende
        int vi = rowAt(x, y);
        bool ctrl = (wp & MK_CONTROL) != 0;
        if (vi >= 0) {
            if (!(dbl && ctrl)) rowClick(vi, ctrl, (wp & MK_SHIFT) != 0); // Ctrl: il secondo clic non la ritoglie
            // Il PID di un servizio porta al suo processo (DESIGN §7): il doppio clic sulla cella
            if (dbl && !ctrl && A.part == PART_SVC && tableColAt(kSvcCols, A, x, UI.padX) == SC_PID) svcGotoProc();
            // L'interruttore di un'app di avvio (DESIGN §7): ogni clic lo cambia, solo sulla sua riga (anche il
            // secondo di un doppio clic: torna com'era, come un interruttore di Windows)
            if (!ctrl && !(wp & MK_SHIFT) && runSwitchAt(vi, x)) runSet({ A.view[(size_t)vi] }, !A.runs[A.view[(size_t)vi]].on);
        }
        else if (int gh = groupAt(x, y); gh >= 0) { if (!dbl) groupToggle(gh); } // il secondo clic non lo rimette com'era
        else if (tableFilterClearAt(A, x, y)) { A.filter.clear(); filterChanged(true); }
        return 0;
    }
    case WM_LBUTTONUP:
        // Finito un gesto ci ha già pensato mouseAtCursor: il rilascio arriva qui anche da sopra un'altra finestra
        // (il mouse era preso), e il punto del messaggio non è sulla tabella
        if (!gestureEnd(true)) mouseUpdate(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        unfreezeCheck();
        return 0;
    case WM_CAPTURECHANGED: // un'altra finestra ha preso il mouse (Alt+Tab, una finestra di Windows)
        if ((HWND)lp != hwnd) gestureEnd(true);
        return 0;
    case WM_MBUTTONDOWN: // ogni altra pressione annulla la conferma sul posto (DESIGN comune §7)
    case WM_XBUTTONDOWN:
        if (!UI.menu.open) actCancel();
        break;
    case WM_RBUTTONDOWN:
        tipHide();
        if (!updPanelIn(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) updPanelDismiss(); // sul pannellino il destro non fa niente
        if (!UI.menu.open) actCancel(); // anche un clic destro annulla la conferma (DESIGN §5); il menu delle righe lo farebbe comunque
        if (UI.menu.open && !menuInside(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) { menuClose(); menuAfter(); } // clic fuori: chiude; se è su una riga, WM_CONTEXTMENU ne apre uno nuovo lì
        return 0;
    case WM_CONTEXTMENU: { // tasto destro (lp: schermo) o tasto Menu e Maiusc+F10 (lp -1)
        if (appBusy()) return 0;
        if (GET_X_LPARAM(lp) == -1 && GET_Y_LPARAM(lp) == -1) { // (MAKELPARAM su x64 non dà -1 esteso: si guardano le due parole) al rilascio del tasto Menu che ha appena chiuso il menu non si riapre
            if (g_menuKeyClosed) g_menuKeyClosed = false;
            else if (!UI.menu.open) menuOpenRows(0, 0, true);
            return 0;
        }
        POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &c);
        if (UI.menu.open || updPanelIn(c.x, c.y)) return 0;
        if (perfIn(c.x, c.y)) { perfMenu(c.x, c.y, false); return 0; } // Prestazioni: "Per processore" (prestazioni.cpp)
        if (inHead(c.x, c.y)) { menuOpenHeader((float)c.x, (float)c.y); return 0; } // le colonne e il raggruppamento
        if (inList(c.x, c.y) && !statsCovers(c.x, c.y)) menuOpenRows(c.x, c.y, false); // quello della parte che si vede (menuRows)
        return 0;
    }
    case WM_MOUSEWHEEL: {
        tipHide();
        if (UI.menu.open) { // sopra il menu la rotellina è sua; altrove non fa niente
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            if (menuInside(c.x, c.y) && UI.menu.visible < (int)UI.menu.items.size()) {
                menuScroll(-wheelSteps(((float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA) * ui::WHEEL_LINES)); // le frazioni di un touchpad si sommano
                UI.menu.hot = menuHit(c.x, c.y);
            }
            return 0;
        }
        if (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) return 0; // lo zoom della lista non c'è
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        if (updPanelIn(pt.x, pt.y)) return 0; // sul pannellino di ⚙ non scorre ciò che sta sotto
        float lines = (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
        // Sopra la barra laterale scorre quella, se il contenuto non ci sta (finestra bassa)
        // La voce che arriva sotto il mouse fermo prende l'hover (DESIGN comune §7): il motore lo lascia all'app
        if (!appBusy() && !statsCovers(pt.x, pt.y) && sidebarWheel(pt.x, pt.y, lines, sideContentH())) {
            sidebarHoverSet(sideHoverAt(pt.x, pt.y));
            return 0;
        }
        // La metà della fascia del bordo che entra nel contenuto (che inTable e perfIn escludono) scorre il contenuto
        bool onEdge = !statsCovers(pt.x, pt.y) && sidebarEdgeAt(pt.x, pt.y) && pt.x >= UI.sidebar.w;
        if (A.part == PART_PERF) { // la pagina dei grafici, se è più alta della finestra
            if (!appBusy() && (perfIn(pt.x, pt.y) || onEdge)) perfScrollBy(-lines * ui::WHEEL_LINES * UI.rowH);
            return 0;
        }
        bool onTable = inTable(pt.x, pt.y) || (onEdge && pt.y >= A.headY && pt.y < A.listTop + A.listH);
        if (appBusy() || !onTable) return 0; // scorre ciò che sta sotto il mouse, F12 escluso (inTable)
        A.scrollTarget -= lines * ui::WHEEL_LINES * UI.rowH;
        tableClampScroll(A, A);
        actHover(rowAt(pt.x, pt.y)); // con il mouse su una riga ci pensa hoverFollow; fuori dalle righe (barra di scorrimento) la riga armata scorrerebbe via in silenzio
        UI.dirty = true;
        return 0;
    }
    case WM_KEYDOWN: {
        tipHide();
        // Esc chiude il pannellino di ⚙ e basta; ogni altro tasto (non un modificatore) lo chiude e prosegue
        // (le ripetizioni di Esc tenuto premuto non arrivano al filtro, come dopo un menu)
        if (A.updOpen && wp == VK_ESCAPE) { updPanelDismiss(); g_menuKeyHeld = VK_ESCAPE; return 0; }
        if (!keyIsModifier(wp)) updPanelDismiss();
        // Le ripetizioni automatiche (bit 30) di un tasto che ha chiuso il menu, o del tasto Menu, non fanno
        // niente: né annullano la conferma appena partita, né riaprono e richiudono il menu, né scrivono nel filtro
        bool repeat = (lp & (1 << 30)) != 0;
        if (!repeat) g_menuKeyHeld = 0;
        else if (wp == g_menuKeyHeld || wp == VK_APPS) return 0;
        if (UI.menu.open) {
            // Invio o Spazio tenuti premuti non scelgono la voce che il menu successivo ha già acceso
            if (repeat && (wp == VK_RETURN || wp == VK_SPACE)) return 0;
            g_menuKeyClosed = wp == VK_APPS;       // il tasto Menu che chiude il menu: al rilascio non lo riapre
            menuKey(wp);
            if (!UI.menu.open) {
                g_menuKeyHeld = (UINT)wp; // lo Spazio che sceglie una voce non è un carattere del filtro
                if (GetKeyState(VK_APPS) < 0) g_menuKeyClosed = true; // chiuso con Esc mentre Menu è tenuto: il suo rilascio non lo riapre
            }
            menuAfter();
            return 0;
        }
        g_menuKeyClosed = false;
        UINT vk = (UINT)wp;
        if (appBusy()) { if (vk == VK_ESCAPE) gestureEnd(false); return 0; } // un gesto in corso: solo Esc, che lo annulla
        bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
        int mods = (ctrl ? KC : 0) | (shift ? KS : 0) | (GetKeyState(VK_MENU) < 0 ? KA : 0);
        bool asking = actAny(ACT_CONFIRM) || actAny(ACT_CLOSING);
        // La casella del filtro (DESIGN comune §7) prima delle scorciatoie: i tasti del testo sono suoi, anche
        // tenuti premuti, e Canc lì cancella lettere, mai processi; lo Spazio non tocca le App di avvio. Ciò che
        // non è suo (Su, Giù, PagSu, PagGiù, Invio, le scorciatoie, AltGr) prosegue come dalla lista. Esc annulla
        // prima una conferma in corso
        if (A.fltFocus && !(vk == VK_ESCAPE && asking)) {
            FilterKey k = tableFilterKey(A, A, hwnd, vk, ctrl, shift, (mods & KA) != 0);
            if (k != FILTER_KEY_PASS) {
                actCancel(); // anche questo è "un altro tasto"
                if (k == FILTER_KEY_CHANGED) filterChanged(true); // cancellato: il cursore resta sulla sua riga
                return 0;
            }
        }
        // Esc annulla la conferma di "Chiudi" prima di svuotare il filtro; qualsiasi altro tasto che non
        // sia il Canc che la conferma, o un modificatore, la annulla (DESIGN §5)
        // I tasti del tastierino valgono come quelli della tabella (Ctrl+ + e −, Ctrl+0), come in [z]f
        int cmd = shortcutCmd(vk == VK_ADD ? (UINT)VK_OEM_PLUS : vk == VK_SUBTRACT ? (UINT)VK_OEM_MINUS : vk == VK_NUMPAD0 ? (UINT)'0' : vk, mods);
        // Canc tenuto premuto non deve fare i due gesti da solo, né F12 aprirsi e chiudersi di continuo: la
        // ripetizione automatica (bit 30) non conta per i comandi che cambiano stato; la dimensione del testo,
        // le frecce e gli altri tasti ripetono come sempre
        if (repeat && cmd != 0 && cmd != CMD_SELECT_ALL && cmd != CMD_FONT_UP && cmd != CMD_FONT_DOWN) return 0;
        if (vk == VK_ESCAPE && asking) { actCancel(); return 0; }
        // Un modificatore da solo, tasto Windows compreso, non annulla (la conferma di Maiusc+Canc comincia da
        // Maiusc), come nel motore (confirmKey): qui vale anche per "Chiusura…". Gli altri tasti annullano e proseguono
        if (!keyIsModifier(vk) && cmd != CMD_CLOSE && cmd != CMD_TREE) {
            if (confirmKey(vk, lp)) return 0; // Esc l'ha già tolta sopra; qui il tasto tenuto premuto, che non toglie né conferma
            actCancel();
        }
        if (cmd == CMD_SELECT_ALL) {
            for (uint32_t r : A.view) A.selFlags[r] = 1;
            UI.dirty = true;
            return 0;
        }
        if (cmd) { runCmd(cmd); return 0; }
        // Spazio accende o spegne le App di avvio scelte (DESIGN §7); con un filtro scritto è uno spazio del
        // filtro ("google chrome"). Tenuto premuto non le cambia di continuo
        if (vk == VK_SPACE && A.part == PART_RUN && !mods && A.filter.empty()) {
            if (!repeat) runToggle();
            g_runSpace = true;
            return 0;
        }
        if (vk == VK_APPS) { menuOpenRows(0, 0, true); return 0; } // (Maiusc+F10 è un tasto di sistema: WM_SYSKEYDOWN)
        // Prestazioni: frecce, pagine, Home e Fine scorrono i grafici; non c'è un filtro da svuotare
        if (A.part == PART_PERF) { perfKey(vk); return 0; }
        // Le frecce e le pagine con la geometria della tabella del motore (con i gruppi saltano le intestazioni)
        int to = -2;
        switch (vk) {
        case VK_UP: case VK_DOWN: {
            int n = tableLineStep(A, A, A.sel, vk == VK_DOWN ? 1 : -1);
            to = n >= 0 ? n : A.sel;
            break;
        }
        case VK_PRIOR: case VK_NEXT:
            to = tablePageStep(A, A, A.sel, vk == VK_NEXT ? 1 : -1, std::max(1, (int)(A.listH / UI.rowH) - 1) * UI.rowH);
            break;
        case VK_HOME: to = 0; break;
        case VK_END: to = (int)A.view.size() - 1; break;
        }
        if (to > -2) { keysFreeze(); cursorTo(to, shift); return 0; }
        if (vk == VK_ESCAPE) { // prima il filtro scritto, poi quelli delle colonne
            if (!A.filter.empty()) { A.filter.clear(); filterChanged(true); }
            else if (A.colFilter.any()) { A.colFilter.clear(); filterChanged(true); }
            return 0;
        }
        if (vk == VK_BACK && !A.filter.empty()) { // un'emoji (una coppia) va via intera
            A.filter.resize((size_t)textPrevPos(A.filter, (int)A.filter.size()));
            filterChanged(true);
            return 0;
        }
        return 0;
    }
    case WM_CHAR: { // digitare filtra (DESIGN §4)
        wchar_t c = (wchar_t)wp;
        if (g_menuKeyHeld == VK_SPACE && c == L' ') return 0; // lo Spazio che ha scelto una voce del menu
        if (g_runSpace) { g_runSpace = false; if (c == L' ') return 0; } // lo Spazio dell'interruttore
        if (g_menuKeyHeld && (lp & (1 << 30))) return 0;      // le ripetizioni di un tasto che ha chiuso il menu (WM_CHAR ha il bit 30 come WM_KEYDOWN)
        if (appBusy() || UI.menu.open || c < 32 || c == 127 || A.part == PART_PERF) return 0; // Prestazioni non ha un filtro
        if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) return 0; // Ctrl sì, AltGr (Ctrl+Alt) no: scrive @, #, €
        if (A.fltFocus) { // la casella: il carattere va al suo cursore
            if (tableFilterChar(A, A, c)) { A.wrote = true; filterChanged(false); }
            return 0;
        }
        A.filter += c;
        A.wrote = true;
        filterChanged(false);
        return 0;
    }
    case WM_SYSKEYDOWN:
    case WM_SYSCHAR: { // un gesto in corso: niente menu di sistema né Alt+F4 (Esc lo annulla)
        if (appBusy()) return 0;
        // I tasti con Alt della tabella (Alt+P: il pannello di dettaglio) arrivano qui, non in WM_KEYDOWN
        int mods = (GetKeyState(VK_CONTROL) < 0 ? KC : 0) | (GetKeyState(VK_SHIFT) < 0 ? KS : 0) | KA;
        bool repeat = (lp & (1 << 30)) != 0;
        // Anche F10 e Alt+lettera sono "un altro tasto" (DESIGN comune §7 e §8): il tooltip sparisce, il menu si
        // chiude e basta, il pannellino di ⚙ e la conferma si annullano. Un modificatore da solo no
        if (msg == WM_SYSKEYDOWN && !repeat && !keyIsModifier(wp)) {
            tipHide();
            if (UI.menu.open) {
                menuClose();
                menuAfter();
                if (wp != VK_F4 && wp != VK_SPACE) return 0; // Alt+F4 e Alt+Spazio sono di Windows: proseguono
            }
            updPanelDismiss();
            actCancel();
        }
        if (msg == WM_SYSKEYDOWN && !UI.menu.open && shortcutCmd((UINT)wp, mods) == CMD_DETAIL) {
            if (!repeat) runCmd(CMD_DETAIL); // tenuto premuto non lo apre e chiude di continuo
            return 0;
        }
        if (msg == WM_SYSCHAR && (wp == 'p' || wp == 'P') && mods == KA) return 0; // senza, Windows suona
        // F10 non passa da DefWindowProc: al rilascio entrerebbe nella modalità menu (SC_KEYMENU) di una barra
        // che non c'è, invisibile, fino a Esc. Il menu delle righe lo apre [z]t con Maiusc+F10, alla pressione
        // (non quando il tasto si ripete), come [z]f
        if (msg == WM_SYSKEYDOWN && wp == VK_F10) {
            if (GetKeyState(VK_SHIFT) < 0 && GetKeyState(VK_MENU) >= 0 && !repeat && !UI.menu.open)
                SendMessageW(hwnd, WM_CONTEXTMENU, (WPARAM)hwnd, MAKELPARAM(-1, -1));
            return 0;
        }
        break;
    }
    case WM_KEYUP:
        if (wp == g_menuKeyHeld) g_menuKeyHeld = 0;
        break;
    case WM_SYSKEYUP: // F10 e Alt rilasciato da solo: niente modalità menu invisibile (vedi WM_SYSKEYDOWN)
        if (wp == VK_F10 || wp == VK_MENU) return 0;
        break;
    case WM_TIMER:
        if (wp == TIMER_NOTICE) { // il timer di Windows può arrivare qualche ms prima della scadenza: si riprova
            KillTimer(hwnd, TIMER_NOTICE);
            double left = A.note.until - nowMs();
            if (left > 0 && !A.actNoteOn) SetTimer(hwnd, TIMER_NOTICE, (UINT)left + 1, nullptr);
            UI.dirty = true;
        } else if (wp == TIMER_CLOSE) {
            actCloseTimer();
        } else if (wp == TIMER_SVCCLOSE) {
            svcCloseExpired();
        } else if (wp == TIMER_STALE) {
            procsLate();
        } else if (wp == TIMER_DETAIL) {
            detailTimer();
        } else if (wp == TIMER_DETLATE) { // la lettura in corso tarda: parte quella in coda
            KillTimer(hwnd, TIMER_DETLATE);
            detailQueued();
        } else if (wp == TIMER_HOLD) {
            holdTimer();
        } else if (wp == TIMER_LOADING) { // un frame: la barra in fondo scrive «caricamento…» se la lettura non c'è ancora
            KillTimer(hwnd, TIMER_LOADING);
            UI.dirty = true;
        } else if (wp == TIMER_UNFREEZE) {
            KillTimer(hwnd, TIMER_UNFREEZE);
            double left = A.keysUntil - nowMs();
            if (left > 0) SetTimer(hwnd, TIMER_UNFREEZE, (UINT)left + 1, nullptr);
            else unfreezeCheck();
        }
        return 0;
    case WM_SETTINGCHANGE: // chiaro o scuro cambiato in Windows: con "Come Windows" lo si segue, come in [z]f
        if (lp && !wcscmp((const wchar_t*)lp, L"ImmersiveColorSet") && UI.theme == THEME_SYSTEM) themeApply();
        break;
    case WM_POWERBROADCAST: // il PC si è svegliato: una lettura subito, i valori a schermo sono di prima
        if (wp == PBT_APMRESUMEAUTOMATIC && A.reader) SetEvent(A.reader->wake);
        break;
    case WM_ACTIVATE:
        A.active = LOWORD(wp) != WA_INACTIVE;
        // Di ritorno dalle impostazioni di avvio (runSettingsOpen), anche con un'altra parte: la barra laterale conta le accese
        if (A.active && A.runSettings) runAsk();
        UI.dirty = true;
        break;
    case WM_KILLFOCUS: // un'altra app davanti: tooltip e menu si chiudono, come in [z]f
        tipHide();
        updPanelClose();
        g_menuKeyHeld = 0; // il rilascio del tasto andrà all'altra finestra
        menuClose();
        menuAfter();
        break;
    // Il menu di sistema (Alt+Spazio, destro sul titolo) ha un ciclo suo, dove il nostro non gira: il frame senza il
    // cursore del filtro (appKeysElsewhere) si disegna qui. All'uscita ci pensa il nostro ciclo
    case WM_ENTERMENULOOP:
        A.sysMenu = true;
        updPanelClose();
        UI.dirty = true;
        render(); // può aspettare il vsync, al massimo VSYNC_WAIT, una volta a menu
        break;
    case WM_EXITMENULOOP:
        A.sysMenu = false;
        UI.dirty = true;
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* m = (MINMAXINFO*)lp;
        float s = g_dpiTo > 0 ? g_dpiTo : UI.scale; // durante un cambio di DPI la scala d'arrivo (core/loop.cpp)
        m->ptMinTrackSize.x = (LONG)(ui::WINDOW_MIN_W * s);
        m->ptMinTrackSize.y = (LONG)(ui::WINDOW_MIN_H * s);
        return 0;
    }
    // Uscire durante lo scambio dell'exe (il consenso di Windows aperto) lascerebbe l'exe rinominato e il nuovo
    // non arrivato: la finestra sparisce e il processo esce quando lo scambio è finito (appUpdateSwapEnded). Lo
    // stesso con un'azione sui servizi in corso (servizi-azioni.cpp)
    case WM_CLOSE:
        if (UI.closePending) return 0; // sta già aspettando
        g_elevating = 0; // se lo chiude il [z]t con i diritti, è partito: la sua fine non dice più «si è chiuso prima»
        if (updSwapRunning() || A.svcJobs) { closeWaitStart(); return 0; }
        break;
    case WM_SHOWWINDOW:
        if (wp) closeWaitUndo();
        break;
    case WM_DESTROY:
#ifdef ZF_DEV
        devFrameStats(); // core/loop.cpp: i tempi dei frame, riassunti nel registro
#endif
        winsRemove(hwnd); // niente più messaggi dal motore; quelli in coda li libera workDrain
        restartKeep();    // dopo un aggiornamento: dove era la finestra e gli argomenti del processo nuovo
        if (A.reader) workEveryStop(*A.reader);
        if (A.svcReader) workEveryStop(*A.svcReader);
        workDrain(hwnd, WM_APP, WM_APP_LAST); // i risultati ancora in coda, liberati senza eseguirli
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// --- i richiami del motore (core/app-richiami.h) ---------------------------------------------------
static bool appAnimating() { return false; }
static void appAnimEnd() {}
static bool appFrameHold() { return false; }
// La casella del filtro: un clic fuori dal suo campo, sinistro, destro o centrale, ridà la tastiera alla
// lista (anche sul pannello F12; i tasti laterali no: in [z]t non fanno niente). Non durante un gesto né col
// menu aperto, che il clic chiude e basta, e nemmeno al secondo clic di un doppio clic su di lui, che
// appWndProc non conta; il destro fuori dal menu invece ne apre un altro su ciò che tocca, quindi è un clic lì
static void appInput(UINT msg, WPARAM, LPARAM lp) {
    if (msg == WM_NCLBUTTONDOWN) updPanelClose(); // anche un clic nella barra del titolo è un clic fuori
    const bool right = msg == WM_RBUTTONDOWN || msg == WM_RBUTTONDBLCLK;
    if (!right && msg != WM_LBUTTONDOWN && msg != WM_LBUTTONDBLCLK && msg != WM_MBUTTONDOWN && msg != WM_MBUTTONDBLCLK) return;
    const int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
    if (UI.menu.open && !(right && !menuInside(x, y))) return;
    if (A.updOpen && (!right || updPanelIn(x, y))) return; // come col menu: il clic chiude, o agisce sul pannellino, e basta
    if (msg == WM_LBUTTONDBLCLK && nowMs() - g_menuClickAt < GetDoubleClickTime()) return;
    if (!appBusy() && !filterFieldAt(x, y)) tableFilterBlur(A);
}
// Ridotta a icona non si anima (windowSeen, core/loop.cpp), ma i processi si leggono
// con il ritmo di sempre: i grafici di Prestazioni e del pannello non hanno buchi quando la finestra torna
// (DESIGN §2). Della lettura si tengono solo totali e grafici: la tabella, il dettaglio e le letture lente si
// rifanno al ripristino (onProcs). I servizi invece si fermano: servono solo al numero della barra laterale e
// alla loro parte, e al ripristino si leggono subito
static void appResized() {
    bool mini = IsIconic(UI.hwnd) != 0;
    if (mini != A.minimized) {
        A.minimized = mini;
        if (A.svcReader) workEveryPause(*A.svcReader, mini);
        if (!mini) {
            if (procsShown() && A.procsStale) { A.procsStale = false; procsRebuild(true); }
            holdTick();
            detailTick();
            extraTick();
        }
    }
    layout();
    actCursorCheck(); // al ripristino la vista può non rifarsi: "Terminare?" può essere comparso da ridotta a icona
}
static void appDpiChanged() { layout(); }
// Lo scambio dell'exe è finito, riuscito o no: una finestra chiusa che aspettava per uscire esce adesso
static void appUpdateSwapEnded() { closeIfIdle(); }
static void appStatsRows(StatsRows& s, int part) {
    if (part == STATS_TOP) {
        s.head(L"Processi");
        s.rowf(L"processi", L"%d · letture %d", (int)A.procs.size(), A.reads);
        s.row2(L"lettura (thread)", A.readMs, A.readMax);
        s.row(L"di cui Windows", L"%.2f ms%s", A.ntMs, L" (NtQuerySystemInformation)");
        s.row2(L"tabelle in più (thread)", A.optMs, A.optMax); // servizi, connessioni, finestre: solo se una colonna o il tipo le vuole
        s.row2(L"totali (thread)", A.sysMs, A.sysMax);         // memoria, dischi e rete della barra laterale
        s.row2(L"di cui CPU", A.perf.eachMs, A.perf.eachMax);  // i tempi dei processori
        if (A.perf.wanted) { // le letture di Prestazioni, dalla sua prima apertura (prestazioni.cpp)
            s.rowf(L"di cui GPU", L"%.2f ms · peggiore %.2f · schede %d", A.perf.gpuMs, A.perf.gpuMax, (int)A.tot.gpus.size());
            if (A.perf.openMs > 0) s.rowf(L"apertura GPU", L"%.0f ms · di cui pdh.dll %.1f ms (una volta)", A.perf.openMs, A.perf.loadMs); // prima del giro che la apre non c'è
            s.row2(L"Prestazioni (disegno)", A.perf.drawMs, A.perf.drawMax); // la pagina dei grafici in un frame
        }
        s.row2(L"presa (interfaccia)", A.mergeMs, A.mergeMax);
        s.rowf(L"ordine", frozen() ? L"fermo" : L"libero");
        s.row2(L"azione (interfaccia)", A.actMs, A.actMax);
        s.row2(L"sospendi (thread)", A.susMs, A.susMax);
        s.row2(L"dettaglio (thread)", A.detMs, A.detMax);
        s.row2(L"dettaglio (disegno)", A.detDrawMs, A.detDrawMax);
        s.row2(L"chi tiene aperto (thread)", A.holdMs, A.holdMax);   // il percorso del filtro
        s.row2(L"colonne lente (thread)", A.exMs, A.exMax);          // descrizione, utente, riga di comando: una volta per processo
        s.row2(L"colonne lente (interfaccia)", A.exUiMs, A.exUiMax); // un lotto preso dal thread dell'interfaccia
        s.row(L"filtro (menu)", L"%.2f ms%s", A.colFltMenuMs, L"");
        s.head(L"Servizi");
        s.rowf(L"servizi", L"%d · avviati %d", (int)A.svcs.size(), A.svcLive);
        s.row2(L"lettura (thread)", A.svcMs, A.svcMax);
        s.row2(L"configurazione (thread)", A.svcCfgMs, A.svcCfgMax); // dei servizi di quel giro, con la parte che si vede
        s.row2(L"presa (interfaccia)", A.svcMergeMs, A.svcMergeMax);
        s.row2(L"azione (thread)", A.svcActMs, A.svcActMax); // Avvia, Ferma, Riavvia, fino allo stato chiesto
        s.head(L"App di avvio");
        s.rowf(L"app di avvio", L"%d · accese %d", (int)A.runs.size(), A.runLive);
        s.row2(L"lettura (thread)", A.runMs, A.runMax); // registro, cartelle, la versione di ogni exe
        s.row2(L"di cui l'utente", A.runUserMs, A.runUserMax); // chi sta usando il PC: un dominio lontano fa aspettare
        s.row2(L"di cui in pacchetto", A.runPkgMs, A.runPkgMax); // registro e manifesti
        s.row2(L"exe in rete (thread)", A.runNetMs, A.runNetMax); // un server spento fa aspettare: le righe ci sono già
        s.row2(L"presa (interfaccia)", A.runMergeMs, A.runMergeMax);
        s.row2(L"accendi, spegni (thread)", A.runSetMs, A.runSetMax);
    } else if (part == STATS_STARTUP) {
        s.row(L"prima lettura", L"%.1f ms%s", A.firstReadAt, L"");
    }
}
static void appStatsReset() { A.readMax = A.mergeMax = A.actMax = A.susMax = A.detMax = A.detDrawMax = A.optMax = A.exMax = A.exUiMax = A.holdMax = A.sysMax = A.svcMax = A.svcCfgMax = A.svcMergeMax = A.svcActMax = A.runMax = A.runUserMax = A.runPkgMax = A.runNetMax = A.runMergeMax = A.runSetMax = A.perf.eachMax = A.perf.gpuMax = A.perf.drawMax = 0; } // F12 si apre o si chiude: i peggiori da capo
static void appMenuQuery() {} // [z]t non accende la ricerca dei menu del motore
static bool appTitleHit(int, int) { return false; }
// Nella barra del titolo il tooltip della tabella non resta; col mouse già sceso nell'area client
// (A.mx valido: WM_NCMOUSELEAVE arriva dopo il suo primo movimento) non si tocca quello appena partito
static void appTitleNcMouse() { if (A.mx < 0) tipHide(); }
static bool appBusy() { return A.colDrag >= 0 || A.thumbDrag || A.perf.thumbDrag || A.fltDrag; }
static void appDeviceChanged(Gfx&, bool) {}
static void appSettingsSaving() {}
static void appSettingsOtherBefore() {}
static void appSettingsOther(bool font) { if (font) layout(); }
static void appFontSize(int px) { F.px = px; fontCreate(UI.scale); layout(); tableEnsureVisible(A, A); }
// L'exe su una rete o un disco ottico: lì niente scambio. GetDriveTypeW legge la tabella dei volumi, non il disco
static bool appSlowPath(const std::wstring& p) {
    if (p.size() >= 2 && p[0] == L'\\' && p[1] == L'\\') return true;
    if (p.size() < 2 || p[1] != L':') return false;
    wchar_t root[4] = { p[0], L':', L'\\', 0 };
    UINT t = GetDriveTypeW(root);
    return t == DRIVE_REMOTE || t == DRIVE_CDROM;
}
static std::string appRestartSave() { return std::string(); } // la parte e il filtro passano negli argomenti
static std::wstring appRestartArgs() { return restartViewArgs(A.part, A.filter); }
// La riga della versione sta nel pannellino di ⚙ (barra.cpp). Il segno e non «dall'ingranaggio», perché l'avviso si
// tronca in fondo: più è corto, più spesso si legge dove andare. Se manca nel carattere, lo mette Windows
static const wchar_t* appUpdatePlace() { return L"da \x2699 in basso a sinistra"; }
static void appItemIcon(int, const std::wstring*, bool, float, float, float, float) {}
static bool appRowShowEnd(uint32_t) { return false; } // le righe sono alte una riga
// Il cursore del filtro si disegna solo dove va ciò che si scrive (DESIGN comune §7, "campo del filtro"). In [z]t
// ciò che si scrive va altrove solo con un menu: quello del motore lo sa da sé, resta quello di sistema di Windows.
// Non ci sono pannelli che prendono i tasti, rinomine, menu a comparsa né una seconda lista in vista
static bool appKeysElsewhere(const TableFilterBar&) { return A.sysMenu; }
static void appMenuOpened() { updPanelClose(); }      // un menu e il pannellino di ⚙ non stanno insieme (appMenuExec è in azioni.cpp)
static void appMenuFrame(double) {}
static float appMenuItemDraw(int, float, float, float textEnd, bool) { return textEnd; }
static bool appMenuKey(WPARAM) { return false; }
static const ShortcutGroup* appShortcuts(int& n) { n = (int)(sizeof(kGroups) / sizeof(kGroups[0])); return kGroups; }
// Il tooltip di una riga ha descrizione, comando e utente dal dettaglio (thread): se non ci sono ancora
// si chiedono e il tooltip aspetta al più TIP_INFO_WAIT; onDetail lo mostra appena arrivano
static bool appTipWait() {
    if (T.kind != TIP_PROC || T.index < 0 || T.index >= (int)A.procs.size() || detailOf(A.procs[(size_t)T.index].key)) return false;
    uint64_t key = A.procs[(size_t)T.index].key;
    detailRequest(key);
    return detailFlying(key) || A.detQueued == key;
}
// I tooltip della tabella del motore, e quello dello scudo
static bool appTipBuild() {
    switch (T.kind) {
    case TIP_SIDE_OPTIONS: // ⚙: il tooltip è del motore (la versione nuova, se c'è il pallino). [z]t non ha opzioni: dice il pannellino
        sidebarTipOptions(std::wstring(), updBadge() ? updMenuLabel() : std::wstring(), L"Versione e aggiornamenti");
        return true;
    case TIP_SHIELD:
        T.rows.clear(); // tipRow aggiunge: le righe del tooltip di prima non si svuotano da sole
        T.title = L"Diritti di amministratore";
        // Righe corte: il tooltip non va a capo e si ferma a TIP_MAX_W
        if (A.elevated) {
            tipRow(L"", L"[z]t li ha già: vede e chiude più processi di sistema");
            tipRow(L"", L"I processi protetti da Windows restano negati");
        } else {
            tipRow(L"", L"Riapre [z]t con i diritti, dopo la conferma di Windows");
            tipRow(L"", L"Il filtro resta; [z]t di prima si chiude");
        }
        return true;
    case TIP_PROC: { // percorso, descrizione, riga di comando, utente, avvio, padre (DESIGN §4); ciò che il dettaglio non ha ancora letto manca
        if (T.index < 0 || T.index >= (int)A.procs.size()) return false;
        const Proc& p = A.procs[(size_t)T.index];
        const Detail* d = detailOf(p.key);
        T.rows.clear();
        T.title = p.name;
        if (d && !d->desc.empty()) tipRow(L"Descrizione", d->desc);
        if (!p.path.empty()) tipRow(L"Percorso", p.path);
        // Un processo che non si apre: perché mancano Comando e Utente (DESIGN §4), come nel pannello
        if (d && d->cmd.empty() && d->cmdDenied) tipRow(L"", A.elevated ? L"Accesso negato" : L"Accesso negato \x00B7 i diritti dallo scudo in basso");
        if (d && !d->cmd.empty()) tipRow(L"Comando", d->cmd.size() > ui::TIP_CMD_MAX ? d->cmd.substr(0, ui::TIP_CMD_MAX) + L"…" : d->cmd);
        if (d && !d->user.empty()) tipRow(L"Utente", d->user);
        std::wstring st = detStarted(p);
        if (!st.empty()) tipRow(L"Avviato", st);
        int par = procParentRow((uint32_t)T.index);
        if (par >= 0) tipRow(L"Padre", A.procs[(size_t)par].name + L" (" + std::to_wstring(p.ppid) + L")");
        return true;
    }
    case TIP_DET_PATH:
    case TIP_DET_LINK: {
        // Un collegamento troncato: per titolo il testo intero (il nome del comando è nella riga sotto)
        int cut = detCutAt(T.mx, T.my);
        A.tipCut = cut >= 0 ? A.detCuts[(size_t)cut].full : std::wstring();
        T.rows.clear();
        if (T.kind == TIP_DET_PATH) {
            T.title = cut >= 0 ? detCutText(cut) : L"Apri percorso";
            tipRow(L"", L"Apre la cartella del programma con il file selezionato");
            tipRow(L"Scorciatoia", shortcutsOf(CMD_OPEN_PATH));
        } else {
            T.title = cut >= 0 ? detCutText(cut) : L"Vai al processo";
            tipRow(L"", L"Porta il cursore sulla sua riga");
        }
        return true;
    }
    case TIP_DET_CUT:
        if (T.index < 0 || T.index >= (int)A.detCuts.size() || detCutAt(T.mx, T.my) != T.index) return false;
        T.rows.clear();
        T.title = detCutText(T.index);
        A.tipCut = A.detCuts[(size_t)T.index].full; // ciò che mostra: se cambia sotto il mouse fermo si chiude
        return true;
    case TIP_DET_FILES:
        T.rows.clear();
        T.title = A.filesOn ? L"Nascondi i file aperti" : L"Mostra i file aperti";
        tipRow(L"", L"I file su disco che il processo tiene aperti");
        if (!A.elevated) tipRow(L"", L"Senza diritti solo quelli dei processi dell'utente");
        return true;
    case TIP_DET_EDGE:
        T.rows.clear();
        T.title = L"Larghezza del pannello";
        tipRow(L"", L"Trascina per cambiarla; doppio clic: quella predefinita");
        tipRow(L"Nascondi", shortcutsOf(CMD_DETAIL)); // Alt+P non è in nessun menu: qui si scopre
        return true;
    case TIP_GROUP: { // l'intestazione di un gruppo: chi è, quanti processi, e che il clic lo chiude o lo apre
        // Il gruppo sotto il mouse adesso: dopo il ritardo del tooltip i gruppi possono essersi rifatti (un
        // filtro scritto con l'ordine fermo) e l'indice di quando il mouse si è fermato essere di un altro
        if (T.index < 0 || T.index >= (int)A.groups.size() || groupAt(T.mx, T.my) != T.index) return false;
        const Group& g = A.groups[(size_t)T.index];
        T.rows.clear();
        partRows([&](const auto& rows) { T.title = rows.label(A.groupCol, g.v); });
        if (procsShown() && A.groupCol == COL_NAME && g.v.text.find(L'\\') != std::wstring::npos) tipRow(L"Percorso", g.v.text); // il gruppo App è un exe: dove sta
        tipRow(procsShown() ? L"Processi" : A.part == PART_RUN ? L"App di avvio" : L"Servizi", withThousands((uint64_t)g.total));
        tipRow(L"", g.closed ? L"Clic: apri il gruppo" : L"Clic: chiudi il gruppo");
        A.tipGroup = g.v; // ciò che mostra, per tipGroupFollow
        A.tipGroupTotal = g.total;
        A.tipGroupClosed = g.closed;
        return true;
    }
    case TIP_TOTAL: // ancora quel totale sotto il mouse: rifatto a ogni lettura, la finestra può essere cambiata intanto
        if (T.index < 0 || T.index >= TOT_COUNT || sideTotalAt(T.mx, T.my) != T.index) return false;
        sideTotalTip(T.index);
        return true;
    case TIP_SVC: return A.part == PART_SVC && svcTip(T.index);
    case TIP_RUN: return A.part == PART_RUN && runTip(T.index);
    case TIP_SIDE_EDGE: sideEdgeTip(); return true;
    case TIP_PERF:
    case TIP_PERF_TITLE: return perfTip();
    case TIP_DET_GRAPH: return detGraphTip(T.index);
    case TIP_TABLE_SORT: return tableTipSort(partCols(), A, T.index, TIP_MENU_GROUPS);
    case TIP_TABLE_COLFILTER: {
        bool ok = false;
        partRows([&](const auto& rows) { ok = tableTipColFilter(partCols(), A, rows, T.index, shortcutsOf(CMD_FILTER_CLEAR)); });
        return ok;
    }
    case TIP_TABLE_FILTER: {
        tableTipFilter(A, procsShown() ? L"Scrivi in qualsiasi punto per filtrare per nome o PID; un percorso, o un file trascinato, mostra chi lo tiene aperto"
                                       : A.part == PART_RUN ? L"Scrivi in qualsiasi punto per filtrare per nome"
                                                            : L"Scrivi in qualsiasi punto per filtrare per nome o PID", shortcutsOf(CMD_FILTER_CLEAR),
                       nullptr, A.fltClearFits); // il campo strettissimo non disegna la ×: il tooltip non la nomina
        return true;
    }
    }
    return false;
}
static void appTipHide() {}
static void notice(const std::wstring& text, bool info, uint32_t icon) {
    A.actNoteOn = false; // l'avviso di "Terminare?" (actNote) lascia il posto a chi arriva dopo
    noticeSet(A.note, text, info, icon);
    SetTimer(UI.hwnd, TIMER_NOTICE, info ? ui::NOTICE_INFO : ui::NOTICE_ERROR, nullptr);
    UI.dirty = true;
}

// --- le chiavi di [z]t in impostazioni.txt (il file e il suo salvataggio sono del motore) -----------
//   dettaglio=1            il pannello di dettaglio si vede
//   dettaglio_larghezza=320   la sua larghezza, a scala 100% (edgeText: riapre con gli stessi pixel)
//   file_aperti=1          la sezione dei file aperti del pannello è aperta
//   per_processore=1       Prestazioni: la griglia dei grafici per processore è aperta (di predefinito no)
//   ordine, colonne, gruppo di ogni parte (servizi_ordine…): colonne.cpp
// Le larghezze delle colonne (colonna_cpu=56…) le scrive e le legge il motore (core/table-cols.cpp)
static void appSettingsText(std::string& d, std::string* shared) {
    settingsPut(d, shared, "dettaglio", A.detOn ? "1" : "0");
    settingsPut(d, shared, "dettaglio_larghezza", edgeText(A.detWidth));
    settingsPut(d, shared, "file_aperti", A.filesOn ? "1" : "0");
    settingsPut(d, shared, "per_processore", A.perf.eachOn ? "1" : "0");
    colsSettingsText(d, shared);
}
static void appSettingsApply(const std::wstring& k, const std::wstring& v) {
    if (k == L"dettaglio") A.detOn = v != L"0";
    else if (k == L"file_aperti") A.filesOn = v == L"1";
    else if (k == L"per_processore") A.perf.eachOn = v == L"1";
    else if (k == L"dettaglio_larghezza") edgeRead(v, ui::DETAIL_MIN, ui::DETAIL_W_FILE_MAX, A.detWidth);
    else colsSettingsApply(k, v);
}
