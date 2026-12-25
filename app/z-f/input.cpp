// [z]f — tastiera, mouse e messaggi della finestra.

// Se la rinomina che ha chiesto gli appunti (Ctrl+V o Ctrl+X in onKey) è quella dell'anteprima. L'indirizzo non
// lo dice (nel PaneScope la sua casella sta nei campi di App) e le due possono essere aperte insieme (una rimasta
// aperta con un nome non valido, poi F2 nell'altra lista); il risultato arriva dopo, a tasti magari passati
// altrove. Uno per tasto: un Ctrl+V nell'altra casella non dirotta un Taglia ancora in attesa
static thread_local bool g_renamePastePreview = false, g_renameCutPreview = false;

// La casella a cui torna un risultato degli appunti, se è ancora aperta (cut: l'esito di un Taglia)
static TextField* clipField(void* target, bool cut = false) {
    if (target == &A.renameField) {
        if (!(cut ? g_renameCutPreview : g_renamePastePreview)) return A.renaming ? &A.renameField : nullptr;
        ListPane* p = pvPane();
        return p && p->renaming ? &p->renameField : nullptr;
    }
    if (target == &GT.field && gotoIsOpen()) return &GT.field;
    if (target == &OP.search && OP.open) return &OP.search;
    if (target == &PM.field && profNaming()) return &PM.field;
    return nullptr;
}

// La casella di testo sotto il mouse, tra quelle che si vedono: della tendina dei profili, di "Vai
// a", delle opzioni o della rinomina (nella lista o nell'anteprima). Un pannello aperto copre le
// caselle sotto
static TextField* fieldAt(int x, int y) {
    if (A.menu.open) return profNaming() && PM.field.at(x, y) ? &PM.field : nullptr;
    if (gotoIsOpen()) return GT.field.at(x, y) ? &GT.field : nullptr;
    if (OP.open) return OP.search.at(x, y) ? &OP.search : nullptr;
    // La rinomina solo dentro la sua lista: una riga a metà sotto l'intestazione è coperta lì
    bool inList = x >= A.listX && x < A.listR && y >= A.listTop && y < A.listTop + A.listH;
    if (A.renaming && inList && A.renameField.at(x, y)) return &A.renameField;
    if (ListPane* p = pvPane(); p && p->renaming && pvPaneAt(x, y) == p && p->renameField.at(x, y)) return &p->renameField;
    return nullptr;
}

// Casella in cui si sta selezionando col mouse premuto (fieldMouseDown), fino al rilascio
static thread_local TextField* g_fieldDrag = nullptr;

// Il destro premuto durante un gesto non ha fatto niente: neppure il suo rilascio, a gesto finito (senza
// questo DefWindowProc manda WM_CONTEXTMENU e si apre un menu su un clic mai elaborato). Si rimette a ogni
// pressione, così un rilascio perso non lo lascia acceso. Lo accende anche Esc che annulla un gesto del
// destro (pressCancel): annullato il gesto, il rilascio non apre il menu della voce
static thread_local bool g_rightIgnored = false;

// Un file premuto col destro (anche durante l'estrazione da uno zip, DD.zipWait): finché dura il
// sinistro non fa niente, né alla pressione né al rilascio né col doppio clic
static bool rightGesture() { return (DD.armed || DD.zipWait) && DD.armButton == MK_RBUTTON; }

// Esc con un file premuto, anche durante l'estrazione da uno zip: il gesto si annulla (DESIGN §8). Col
// destro anche il suo rilascio non fa niente, come col sinistro; col sinistro ancora premuto hover e
// tooltip restano fermi fino al rilascio, come dopo un rettangolo (vero se c'era un gesto da annullare)
static bool pressCancel() {
    bool right = rightGesture();
    if (zipDragCancel()) dragCursorRestore(); // dragPrepare ha spento DD.armed ma non curBefore
    else if (!dragCancelArmed()) return false;
    if (right) g_rightIgnored = true;
    else MQ.lost = GetKeyState(VK_LBUTTON) < 0;
    return true;
}

// Esc: la selezione in una casella finisce (quella fatta fin lì resta, non si annulla: come per il testo
// dell'anteprima, selezionare non cambia niente da rimettere a posto), il mouse torna libero
static bool fieldDragCancel() {
    if (!g_fieldDrag) return false;
    g_fieldDrag = nullptr;
    if (GetCapture() == A.hwnd) ReleaseCapture();
    return true;
}

// Dopo Esc su una selezione (casella, anteprima) col sinistro ancora premuto: hover e tooltip restano
// fermi fino al rilascio, come dopo un rettangolo (mqEnd), invece di tornare a metà del gesto
static bool dragHoldHover(bool cancelled) {
    if (cancelled) MQ.lost = GetKeyState(VK_LBUTTON) < 0;
    return cancelled;
}

// Pressione nella casella (dbl: secondo clic di un doppio clic, la parola): il cursore va lì e,
// trascinando, si seleziona. Le caselle dei pannelli scrivono già; quella di una rinomina, rimasta aperta con un
// nome non valido, ridà la tastiera alla sua lista (chi ci clicca vuole scriverci), come il campo del filtro
static bool fieldMouseDown(int x, int y, bool shift, bool dbl) {
    TextField* f = fieldAt(x, y);
    if (!f) return false;
    // Per la rinomina dell'anteprima il clic nella casella della lista è «altrove», e la conferma (DESIGN §8): senza i
    // tasti resterebbe aperta col nome scritto, che si perde quando l'anteprima cambia. Non il contrario: confermare
    // quella della lista porta il cursore sulla voce rinominata, e l'anteprima cambia sotto la casella cliccata
    if (f == &A.renameField) {
        if (ListPane* p = pvPane(); p && p->renaming) { PaneScope ps(p); endRename(true); }
        previewKeysFor(false);
    } else if (f == &PV.pane.renameField) previewKeysFor(true);
    f->press(x, shift, dbl);
    if (!dbl) {
        g_fieldDrag = f;
        SetCapture(A.hwnd);
    }
    A.dirty = true;
    return true;
}

// Il testo della casella è cambiato senza un tasto: "Vai a" e le opzioni rifanno la ricerca
static void clipFieldChanged(TextField* f) {
    if (f == &GT.field) gotoSearch(false);
    else if (f == &OP.search) OP.scroll = 0;
}

// La casella del campo del filtro (core/table-rows.cpp): la lista principale o quella dell'anteprima.
// Ognuna ha la sua, ma dentro un PaneScope le due hanno lo stesso indirizzo (&A.fltField): quella con la
// tastiera dice di chi è. La lista per il PaneScope (nullptr: la principale)
static ListPane* filterPane() {
    filterFocusKeep();
    ListPane* p = pvPane();
    return p && p->fltFocus ? p : nullptr;
}

// Un clic sul campo del filtro: la casella prende la tastiera, mette il cursore e (trascinando) seleziona.
// false: il punto non è su un campo, o è sulla sua ×, o sulla fascia di un bordo, che vince (con l'anteprima
// in basso copre gli ultimi pixel del campo)
static bool filterFieldPress(int x, int y, bool shift, bool dbl) {
    if (anyEdgeAt(x, y)) return false;
    ListPane* p = pvPane();
    const bool pv = p && tableFilterFieldAt(*p, x, y);
    if (!pv && !(A.cur && tableFilterFieldAt(A, x, y))) return false;
    PaneScope ps(pv ? p : nullptr);
    if (!tableFilterPress(A, A, x, y, shift, dbl)) return false;
    if (A.fltFocus) previewKeysFor(pv); // un doppio clic il cui primo clic non era sul campo non sposta i tasti
    return true;
}

// Fine della selezione col mouse nella casella (rilascio, Esc, un'altra finestra che prende il mouse)
static bool filterDragEnd() {
    const bool a = tableFilterDragEnd(A), b = tableFilterDragEnd(PV.pane);
    return a || b;
}

// Il punto è sul testo di un campo del filtro (non sulla ×): lì il cursore di Windows per scrivere
static bool filterTextAt(int x, int y) {
    const ListPane* p = pvPane();
    return (A.cur && tableFilterFieldAt(A, x, y) && !tableFilterClearAt(A, x, y)) ||
           (p && tableFilterFieldAt(*p, x, y) && !tableFilterClearAt(*p, x, y));
}

// Un tasto con la casella del filtro attiva: quelli del testo sono suoi, gli altri (Su, Giù, PagSu, PagGiù,
// Invio, le scorciatoie) proseguono come dalla lista
static bool filterKey(WPARAM vk, bool ctrl, bool shift, bool alt) {
    PaneScope ps(filterPane());
    if (A.fltFocus && ctrl && shift && !alt && vk == 'V') return true; // dalla casella non si incollano file
    const FilterKey k = tableFilterKey(A, A, A.hwnd, vk, ctrl, shift, alt);
    if (k == FILTER_KEY_CHANGED) rebuildView(true); // cancellato: il cursore resta sulla sua voce
    if (k != FILTER_KEY_PASS) A.dirty = true;
    return k != FILTER_KEY_PASS;
}

// Testo degli appunti arrivato dal thread (clipAskText): alla casella che l'ha chiesto, se è ancora
// aperta; nullptr: Ctrl+V nella lista. Arrivato a menu aperto si scarta (è ancora negli appunti): cambierebbe
// il filtro sotto le sue voci, o la cartella. Quello di un taglio non riuscito invece è solo qui e torna
// (onClipSet): se nasconde ciò su cui il menu agirebbe, il menu si chiude (menuAimCheck)
static void onClipText(void* target, const std::wstring& t) {
    if (A.menu.open && (!target || target == &A.fltField)) return; // la casella di un menu (il nome di un profilo) riceve
    if (!target) { smartPasteText(t); return; }
    if (t.empty()) return;
    if (target == &A.fltField) { // la casella del filtro
        PaneScope ps(filterPane());
        if (tableFilterPaste(A, A, target, t)) rebuildView(false);
        return;
    }
    if (TextField* f = clipField(target)) {
        f->insert(t);
        clipFieldChanged(f);
    }
}

// Esito della scrittura negli appunti (clipSetText). Se non è riuscita, un Taglia rimette il testo
// nella casella, selezionato, purché la casella sia ancora aperta e com'era dopo il taglio, anche se
// non è più l'ultima copia chiesta (l'avviso, del motore con clipSetNotice, in quel caso no)
static void onClipSet(ClipSet* c) {
    if (c->target == &A.fltField) { // la casella del filtro
        PaneScope ps(filterPane());
        if (tableFilterClipRestore(A, A, *c)) rebuildView(true);
    } else if (!c->skipped && !c->ok) { // skipped: una copia più recente l'ha sostituita prima di provarci
        TextField* f = clipField(c->target, true);
        if (f && f->text == c->after && c->at <= (int)f->text.size()) {
            f->restoreCut(c->at, c->text);
            clipFieldChanged(f);
        }
    }
    clipSetNotice(*c);
}

// Indietro, Avanti, Ricarica senza la tastiera normale: tasti laterali del mouse, tasti del
// browser delle tastiere multimediali, gesti del touchpad. Sotto le opzioni e "Vai a" non si naviga
static void historyCmd(int id) {
    if (OP.open || gotoIsOpen()) return;
    // Indietro e Avanti confermano le rinomine come il clic su ← →, o il nome scritto si perderebbe cambiando
    // cartella. Con un nome non valido la casella resta e non si naviga, ovunque siano i tasti (DESIGN §8)
    if (id == M_BACK || id == M_FWD) {
        renameCommitAll();
        if (A.renaming || PV.pane.renaming) return;
    }
    menuClose();
    CmdCtx c;
    c.target = A.tab;
    menuRun(id, c);
}

// Ciò che sta sotto il mouse nella lista e nell'anteprima di una cartella: voce, intestazione di
// gruppo, destinazione di un collegamento. true se è cambiato
static bool listHoverAt(int x, int y) {
    bool changed = false;
    int h = itemAt(x, y);
    if (h != A.hover) { A.hover = h; changed = true; }
    int gh = groupHeadAt(x, y);
    if (gh != A.groupHover) { A.groupHover = gh; changed = true; }
    if (ListPane* p = pvPane()) { // voce dell'anteprima sotto il mouse
        int ph = -1;
        if (ListPane* pp = pvPaneAt(x, y)) { PaneScope ps(pp); ph = itemAt(x, y); }
        if (ph != p->hover) { p->hover = ph; changed = true; }
    }
    int lh = linkHit(x, y);
    if (lh != A.linkHover) { A.linkHover = lh; changed = true; }
    if (changed) A.dirty = true;
    return changed;
}

// Ciò che sta sotto il mouse nell'intestazione delle colonne: bordo, colonna con l'imbuto del filtro
// (che si vede solo lì), imbuto stesso. true se è cambiato
static bool colHeadHoverAt(int x, int y) {
    bool changed = false;
    int cb = colBorderAt(x, y);
    if (cb != A.colHover) { A.colHover = cb; changed = true; }
    int fh = cb >= 0 ? -1 : colFilterHeadAt(x, y);
    if (fh != A.colFltHead) { A.colFltHead = fh; changed = true; }
    int fg = colGlyphAt(x, y); // dopo colFltHead: se l'imbuto si vede ne dipende (tableGlyphShown)
    if (fg != A.colFltGlyph) { A.colFltGlyph = fg; changed = true; }
    if (changed) A.dirty = true;
    return changed;
}

// Ciò che sta sotto il mouse nella barra laterale: la voce, il cestino di un preferito, il glifo di una
// voce non raggiungibile. Uscendo dalla voce la conferma del cestino si annulla (confirmHover).
// true se è cambiato
static bool sideHoverAt(int x, int y) {
    bool changed = false;
    int sh = sideHit(x, y);
    // Il posto del cestino si decide entrando nella voce, prima di favTrashAt e sideOffAt; solo al
    // cambio di voce: più movimenti prima di un frame (dissolvenza non ancora partita) perderebbero
    // il posto del cestino che esce
    if (sh != A.sidebar.hover) { A.sidebar.hover = sh; changed = true; favTrashPinAt(sh); }
    int ft = favTrashAt(x, y);
    if (ft != A.favTrashHover) { A.favTrashHover = ft; changed = true; }
    int so = sideOffAt(x, y);
    if (so != A.sideOffHover) { A.sideOffHover = so; changed = true; }
    confirmHover(favConfirmId(sh));
    if (changed) A.dirty = true;
    return changed;
}

// Un solo cursore, dove va ciò che si scrive (DESIGN comune §7, "campo del filtro"): vero se i tasti sono della lista
// che si disegna, non di un pannello, di un menu (nostro, a comparsa o di Windows), dell'altra lista o dell'altro
// riquadro. Lo chiedono il suo campo del filtro e la sua casella del nome. Qui si guarda e basta: nessuna casella
// perde la tastiera (per il filtro quella è filterFocusKeep). Quale lista si disegna lo dicono g_paneOther e
// g_inPane, non l'indirizzo dei suoi campi
static thread_local bool g_sysMenu = false; // il menu di sistema di Windows è aperto (WM_ENTERMENULOOP)
static bool listHasKeys() {
    if (g_paneOther || A.menu.open || OP.open || gotoIsOpen() || g_sysMenu || g_menusOutside) return false;
    return g_inPane ? PV.keys : !previewHasKeys(); // previewHasKeys è sempre false dentro lo scope
}
// Con la rinomina di questa lista i caratteri vanno alla casella del nome, non al filtro; quella dell'altra lista,
// rimasta aperta con un nome non valido, non li prende
static bool appKeysElsewhere(const TableFilterBar&) { return !listHasKeys() || A.renaming; }

// Il punto è nel pannello F12 (all'ultimo frame, drawStats in core/stats.cpp): come negli altri pannelli sovrapposti,
// a ciò che sta sotto non arrivano né hover, né manina, né clic, né rotellina (DESIGN comune §7, "Pannello F12").
// Menu, opzioni e "Vai a" stanno sopra di lui: con uno di loro aperto decidono loro
static bool statsAt(int x, int y) {
    return !A.menu.open && !OP.open && !gotoIsOpen() && statsCovers(x, y);
}

// Toglie l'hover da tutto ciò che lo segue: il mouse è uscito dalla finestra, o è entrato nel pannello F12
static void hoverClear() {
    tipHide();
    chromeSetHover(CH_NONE);
    sidebarOptionsHover(-1, -1);
    if (A.colHover >= 0) { A.colHover = -1; A.dirty = true; }
    if (A.colFltHead >= 0 || A.colFltGlyph >= 0) { A.colFltHead = A.colFltGlyph = -1; A.dirty = true; }
    if (A.cmpColWin.colFltHead >= 0 || A.cmpColWin.colFltGlyph >= 0) { A.cmpColWin.colFltHead = A.cmpColWin.colFltGlyph = -1; A.dirty = true; }
    if (A.favTrashHover >= 0) { A.favTrashHover = -1; A.dirty = true; }
    if (A.sideOffHover >= 0) { A.sideOffHover = -1; A.dirty = true; }
    if (A.groupHover >= 0) { A.groupHover = -1; A.dirty = true; }
    if (ListPane* p = pvPane(); p && p->hover >= 0) { p->hover = -1; A.dirty = true; }
    if (PV.viewHover) { PV.viewHover = false; A.dirty = true; }
    if (A.cmpSwHover) { A.cmpSwHover = false; A.dirty = true; }
    if (PV.nodeHover >= 0) { PV.nodeHover = -1; A.dirty = true; }
    if (PV.mdHot >= 0 && PV.barDrag < 0 && !PV.selDrag) { PV.mdHot = -1; A.dirty = true; }
    if (ListPane* p = pvPane(); p && p->fltClearHover) { p->fltClearHover = false; A.dirty = true; }
    confirmHover(-1); // fuori dalla finestra la conferma sul posto si annulla
    if (A.hover != -1 || A.linkHover != -1 || A.tabHover != -1 || A.tabPlusHover || A.sidebar.hover != -1 || CB.hover != -1 || A.fltClearHover || A.viewHover) {
        A.hover = A.linkHover = A.tabHover = A.sidebar.hover = CB.hover = -1;
        A.fltClearHover = A.viewHover = false;
        A.tabPlusHover = A.tabCloseHover = false;
        A.dirty = true;
    }
}

// A ogni frame, dopo scorrimento e layout: la lista può essersi spostata sotto il mouse fermo
// (rotellina, filtro, ricarica, un gruppo chiuso, la barra laterale nascosta). Senza, l'hover resta
// sulla voce di prima, che si allontana dal puntatore, finché il mouse non si muove. Lo stesso per la
// barra laterale (anche il cestino e il glifo di una voce), per il testo dell'anteprima (il
// quadratino di un nodo, la tabella del Markdown con la sua barra) e per le schede (una scheda nuova,
// la fine della tenuta, il testo o la scala le spostano). Non durante ciò che usa il mouse a
// modo suo (tasti premuti, trascinamenti, menu e pannelli), dove neanche WM_MOUSEMOVE lo aggiorna
static void hoverFollowList() {
    tipGroupFollow(); // anche col mouse fermo sulla stessa intestazione, il gruppo può essere cambiato
    if (!A.trackingMouse || A.menu.open || OP.open || gotoIsOpen() || DD.over || DD.own || GetCapture()) return;
    if (GetKeyState(VK_LBUTTON) < 0 || GetKeyState(VK_RBUTTON) < 0) return;
    POINT c;
    if (!GetCursorPos(&c) || !ScreenToClient(A.hwnd, &c)) return;
    if (statsAt(c.x, c.y)) { hoverClear(); return; } // nel pannello F12 (anche aperto col mouse fermo lì)
    // Anche l'intestazione delle colonne: dopo Esc dal menu del filtro, o con Ctrl+B e Alt+P che la
    // spostano, l'imbuto resterebbe acceso su una colonna che non è più sotto il mouse
    bool moved = colHeadHoverAt(c.x, c.y);
    moved |= cmpColHover(c.x, c.y);
    moved |= listHoverAt(c.x, c.y);
    moved |= sideHoverAt(c.x, c.y);
    // ⚙: il layout (sidebarLayout) rifà l'hover dall'ultimo punto dato, che qui torna quello vero del mouse. Serve
    // dopo un gesto o un menu, durante i quali WM_MOUSEMOVE non lo aggiornava: senza, resterebbe il punto di prima
    sidebarOptionsHover(c.x, c.y);
    // I pulsanti della cornice: dopo una scelta o Esc in un menu aperto da un glifo della banda il mouse è
    // rimasto fermo sul menu, e senza questo il glifo resterebbe acceso finché il mouse non si muove
    int chBefore = CH.hover;
    chromeSetHover(chromeHit(c.x, c.y));
    moved |= CH.hover != chBefore; // il glifo del tooltip aperto è sparito dal posto
    // L'interruttore «Per contenuto» del confronto: un menu aperto da tastiera e chiuso con Esc lascia il mouse
    // fermo sull'interruttore, e WM_MOUSEMOVE non lo aggiorna (come per i glifi di sopra)
    if (const bool sw = cmpSwitchAt(c.x, c.y); sw != A.cmpSwHover) { A.cmpSwHover = sw; A.dirty = true; }
    moved |= tabHoverAt(c.x, c.y);
    moved |= previewNodeHover(c.x, c.y);
    previewTableHover(c.x, c.y); // la barra non ha un tooltip
    if (moved || tipRowStale()) tipHide(); // il tooltip in arrivo o aperto era di ciò che c'era prima
}

// Un gesto in corso: una scheda in mano (anche solo premuta), il rettangolo di selezione, una colonna o
// il bordo di un pannello o di un riquadro, un preferito, un file (anche l'attesa dell'estrazione da uno
// zip), la barra di scorrimento, la selezione del testo nell'anteprima, la barra di una tabella Markdown o la
// selezione in una casella di testo. Finché dura tutto il resto è inibito (scelta di Zyruel del 9/12/2026,
// per gli ultimi tre del 18/12/2026):
// gli altri tasti del mouse e il loro doppio clic, la rotellina, i tasti laterali, i tasti e le
// scorciatoie, il menu. Solo Esc annulla il gesto (onKey). Un posto solo: un gesto nuovo si aggiunge qui,
// non nei punti che lo guardano. Eccezione scritta in DESIGN §7 ("Rettangolo", scelta del 10/12):
// rotellina e Ctrl+rotellina durante il rettangolo di selezione servono ad allungarlo oltre la parte
// visibile, quindi per loro (wheel) il rettangolo non conta
static bool gestureBusy(bool wheel) {
    return A.tdrag.busy() || (!wheel && (MQ.armed || MQ.active)) || A.paneDrag >= 0 || A.colDrag >= 0 ||
           A.favPress >= 0 || DD.armed || DD.zipWait || A.thumbDrag || PV.pane.thumbDrag || PV.selDrag || PV.barDrag >= 0 || g_fieldDrag ||
           A.fltDrag || PV.pane.fltDrag;
}

// Le righe di una lista non si devono muovere sotto il mouse (la vista del confronto rifatta dai lotti di esiti aspetta:
// cmpViewWhenIdle): un gesto in corso, un trascinamento di file, nostro o di un'altra app, sopra la finestra, o il tempo
// di un doppio clic dall'ultima pressione del sinistro o del destro (il secondo clic deve trovare la stessa voce). E col
// destro tenuto: il menu guarda al rilascio che cosa c'è sotto il mouse, e su una riga vuota o al secondo clic di un doppio
// clic la pressione non è un gesto
static thread_local double g_clickAt = -1e9; // l'ultima pressione: la segna appInput
static bool rowsHeld() { return gestureBusy() || DD.over || DD.own || mouseHeld(VK_RBUTTON) || nowMs() - g_clickAt < GetDoubleClickTime(); }

static void onKey(WPARAM vk, bool alt) {
    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
    profConfirmDrop(); // la tendina dei profili si è chiusa con la conferma accesa
    if (vk == VK_ESCAPE && (tabDragEnd(false) || mqCancel() || colDragEnd(false) || paneDragEnd(false) || favMouseUp(false, false) || listThumbEnd(false) || pressCancel() || dragHoldHover(pvDragCancel()) || dragHoldHover(fieldDragCancel()) || dragHoldHover(filterDragEnd()) || confirmCancel())) return; // scheda in mano, rettangolo (anche solo premuto), colonna, bordo, preferito trascinato, barra di scorrimento, file premuto (anche durante l'estrazione dallo zip): si torna a prima; selezione del testo, barra di una tabella Markdown e casella: finiscono lì; cestino o profilo: niente conferma. Esc tocca prima ciò che il mouse ha in mano
    if (gestureBusy()) return; // con una scheda in mano, anche solo premuta, agisce solo Esc: nessun pannello si apre e nessuna scheda si chiude sotto il gesto
    // Il cestino di un preferito non ha un tasto che conferma: ogni altro tasto annulla e prosegue,
    // uno tenuto premuto non conta (confirmKey). Nella tendina dei profili, dove Canc conferma, i
    // tasti li guarda prima profMenuKey; non i modificatori da soli, che menuKey non le passa
    bool profKeys = A.menu.open && A.menu.kind == MENU_PROFILE && !keyIsModifier(vk);
    // Canc con "Togli?" acceso toglie solo la domanda: chi lo preme per confermare, come nella tendina
    // dei profili, manderebbe nel Cestino i file selezionati nella lista (scelta di Zyruel); nemmeno
    // le sue ripetizioni ci arrivano (g_delHeld). Nella casella di rinomina che ha i tasti (quella
    // dell'anteprima se la tastiera è lì, come più sotto) Canc resta della casella; un menu aperto
    // sopra la domanda si chiude, come con ogni altro tasto (menuKey)
    bool renameKeys = previewHasKeys() ? PV.pane.renaming : A.renaming;
    if (vk == VK_DELETE && !profKeys && !renameKeys && favArmed() >= 0) {
        if (!g_keyRepeat) { confirmCancel(); g_delHeld = true; if (A.menu.open) menuClose(); }
        return;
    }
    if (!profKeys && confirmKey((UINT)vk, g_keyRepeat ? 1 << 30 : 0)) return;
    // AltGr (Ctrl e Alt destro) scrive un carattere, che arriva col WM_CHAR: non è una scorciatoia né un Ctrl
    // delle caselle. Senza, "]" ingrandiva il testo, "€" (AltGr+5) cambiava scheda, "ż" annullava l'ultima
    // operazione sui file e "ą" in una casella sostituiva tutto il testo
    if (ctrl && !alt && GetKeyState(VK_RMENU) < 0 && MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_CHAR) >= 32) return;
    if (A.menu.open) { menuKey(vk); return; }
    if (menuAimSwallows(vk, g_keyRepeat)) return; // il menu si è appena chiuso da sé
    if (gotoIsOpen() && alt) return; // Alt+frecce non navigano sotto il pannello
    if (gotoKey(vk, ctrl, shift)) return;
    if (optionsKey(vk, ctrl, shift)) return;
    if (previewTextKey(vk, ctrl, shift, alt)) return; // Ctrl+C, Ctrl+A, Esc nel testo dell'anteprima
    if (filterKey(vk, ctrl, shift, alt || GetKeyState(VK_MENU) < 0)) return; // la casella del filtro (AltGr compreso)
    // Con la tastiera nell'anteprima di una cartella i tasti della lista (frecce, Invio, Canc,
    // Ctrl+C/X/V, F2, la vista…) agiscono lì, nel suo PaneScope; quelli della finestra (schede,
    // cronologia, pannelli, Vai a, annulla, F12) restano della lista principale
    int mods = (ctrl ? KC : 0) | (shift ? KS : 0) | (alt ? KA : 0);
    // Il tastierino numerico fa lo stesso dei tasti della riga dei numeri (Ctrl +/−/0 nella tabella)
    const UINT tv = vk == VK_ADD ? VK_OEM_PLUS : vk == VK_SUBTRACT ? VK_OEM_MINUS : vk == VK_NUMPAD0 ? (UINT)'0' : (UINT)vk;
    // Con Maiusc i tre tasti del testo valgono come senza (DESIGN §8, "Tastiera"): dove il + vuole Maiusc,
    // Ctrl++ è Ctrl+Maiusc+=; − e 0 fanno lo stesso, perché i tre tasti della stessa cosa non si distinguano
    const int lookMods = (tv == VK_OEM_PLUS || tv == VK_OEM_MINUS || tv == '0') && mods == (KC | KS) ? KC : mods;
    int cmd = shortcutCmd(tv, lookMods);
    ListPane* kp = previewHasKeys() ? pvPane() : nullptr;
    const bool pvRenaming = PV.pane.renaming; // prima del PaneScope: dentro, PV.pane è la lista principale
    bool window = false;
    switch (cmd) {
    case M_BACK: case M_FWD: case M_UP: case M_EDIT_PATH: case M_GOTO: case M_PREVIEW: case M_PREVIEW_SWAP: case M_SIDEBAR: case M_OPTIONS:
    case M_NEW_WINDOW: case M_TAB_NEW: case M_TAB_CLOSE: case M_FAV_TOGGLE: case M_UNDO: case M_REDO: case M_PANE_KEYS:
    case M_PROFILE_MENU: case M_SPLIT_RIGHT: case M_SPLIT_DOWN: case M_CMP_WITH: case M_CMP_TO_RIGHT: case M_CMP_TO_LEFT: case M_PANE_NEXT: case M_PANE_PREV:
    case M_STATS: case M_TAB_NEXT: case M_TAB_PREV: case M_FONT_STEP: case M_FONT_RESET:
        window = true;
        break;
    case 0:
        window = ctrl && vk >= '1' && vk <= '9'; // Ctrl+1…9 a mano, più sotto
        break;
    }
    PaneScope ps(kp && (!window || kp->renaming) ? kp : nullptr); // mentre si rinomina, tutti i tasti alla casella
    if (A.renaming) {
        if (vk == VK_RETURN) endRename(true);
        else if (vk == VK_ESCAPE) endRename(false);
        else {
            if (ctrl && vk == 'V') g_renamePastePreview = g_inPane > 0; // il risultato torna a lei (clipField)
            if (ctrl && vk == 'X') g_renameCutPreview = g_inPane > 0;
            A.renameField.key(A.hwnd, vk, ctrl, shift);
        }
        A.dirty = true;
        return;
    }
    // La rinomina rimasta aperta nell'anteprima, coi tasti nella lista o nel suo filtro: i comandi della finestra sono
    // fermi come per quella della lista, e il nome non si perde per un tasto (DESIGN §8)
    if (window && pvRenaming) return;
    // I tasti che eseguono solo un comando vengono dalla tabella delle scorciatoie (kShortcuts), con
    // esattamente quei modificatori, ed eseguono lo stesso codice della voce di menu; qui sotto
    // restano quelli che dipendono dal contesto
    if (cmd) {
        // Copia → e ← del confronto: un tasto tenuto premuto non la ripete. Alla ripetizione le righe sono ancora
        // quelle di prima della copia (il confronto si rifà alla rilettura) e l'avviso dell'esito si coprirebbe con
        // «già uguale» o con un conflitto che la copia di un attimo prima ha già risolto
        if (g_keyRepeat && (cmd == M_CMP_TO_RIGHT || cmd == M_CMP_TO_LEFT)) return;
        CmdCtx c;
        c.target = A.tab; // Ctrl+W: la scheda attiva
        c.shift = shift;
        c.dir = tv == VK_OEM_MINUS ? -1 : 1; // solo M_FONT_STEP la legge
        menuRun(cmd, c);
        return;
    }
    if (alt) return;
    // Icone: ← → una voce, ↑ ↓ una riga. Elenco: ↑ ↓ una voce, ← → una colonna. Le linee passano
    // da un gruppo all'altro (lineStep); dalla prima o dall'ultima linea non si esce. Pagine di linee
    // intere, misurate in pixel per contare le intestazioni dei gruppi (in Dettagli una riga di contesto)
    float page = A.zoom == ZOOM_DETAILS ? std::max(1, (int)(A.listH / A.cellH) - 1) * A.cellH : std::max(1, (int)(viewLen() / lineLen())) * lineLen();
    bool lst = listView();
    auto lineMove = [](int dir) { if (int t = lineStep(A.sel, dir); t >= 0) moveSel(t - A.sel); };
    switch (vk) {
    case VK_UP:     if (lst) moveSel(-1); else lineMove(-1); break;
    case VK_DOWN:   if (lst) moveSel(1); else lineMove(1); break;
    case VK_LEFT:   if (lst) lineMove(-1); else if (gridView()) moveSel(-1); break;
    case VK_RIGHT:  if (lst) lineMove(1); else if (gridView()) moveSel(1); break;
    case VK_PRIOR:  if (!A.view.empty()) moveSel(pageStep(A.sel, -1, page) - A.sel); break;
    case VK_NEXT:   if (!A.view.empty()) moveSel(pageStep(A.sel, 1, page) - A.sel); break;
    case VK_HOME:   moveSel(-(int)A.view.size()); break;
    case VK_END:    moveSel((int)A.view.size()); break;
    case VK_BACK: // solo il filtro di chi ha la tastiera (anteprima: nel suo PaneScope); la cartella superiore è solo Alt+↑
        if (!A.filter.empty()) { // un'emoji (una coppia) va via intera
            A.filter.resize((size_t)textPrevPos(A.filter, (int)A.filter.size()));
            rebuildView(true);
            A.dirty = true;
        }
        break;
    case VK_ESCAPE: // prima toglie il filtro per nome, poi quelli delle colonne, poi la selezione (resta solo il cursore)
        if (!A.filter.empty()) { A.filter.clear(); rebuildView(true); }
        else if (A.colFilter.any()) { A.colFilter.clear(); rebuildView(true); }
        else if (g_inPane && selCount(nullptr) <= 1) PV.keys = false; // nell'anteprima, poi la tastiera torna alla lista
        else {
            const std::vector<uint8_t> was = A.selFlags;
            if (cursorActs()) selOnly(A.sel);
            else selClear(); // il cursore non scelto e fuori vista non diventa una selezione (DESIGN §7, colonna Destinazione)
            if (A.selFlags != was) A.selGestures++;
        }
        A.dirty = true;
        break;
    case VK_SPACE:
        if (ctrl && A.sel < (int)A.view.size()) { // Ctrl+Spazio: alterna la voce sotto il cursore
            uint32_t ei = A.view[A.sel];
            if (!cursorActs()) ensureVisible(); // la voce che si sta per selezionare si vede, come con F2
            A.selFlags[ei] = !A.selFlags[ei];
            A.anchor = (int)ei;
            A.cursorMoved = true; // si è agito sulla voce (DESIGN §7, colonna Destinazione)
            A.dirty = true;
        }
        break;
    case VK_APPS:
        onContextMenu(POINT{ -1, -1 });
        break;
    default:
        if (ctrl && vk >= '1' && vk <= '9') tabActivate(vk == '9' ? (int)A.tabs.size() - 1 : (int)(vk - '1'));
        else if (ctrl && vk == 'A') {
            if (selCount(nullptr) < (int)A.view.size()) A.selGestures++;
            for (uint32_t ei : A.view) A.selFlags[ei] = 1;
            A.dirty = true;
        }
        else if (ctrl && vk == 'V') smartPaste();
        break;
    }
}

// Modificatori di un tasto premuto con Alt (WM_SYSKEYDOWN, WM_SYSCHAR), come li vuole shortcutCmd
static int altMods() {
    return KA | (GetKeyState(VK_CONTROL) < 0 ? KC : 0) | (GetKeyState(VK_SHIFT) < 0 ? KS : 0);
}

static void onChar(wchar_t c) {
    if (c < 32 || c == 127 || gestureBusy()) return; // con la scheda in mano nessun carattere agisce (come onKey)
    if (A.menu.open) { profMenuChar(c); return; } // solo la casella del nome di un profilo prende caratteri
    if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) return; // scorciatoie Ctrl
    if (gotoChar(c)) return;
    if (optionsChar(c)) return;
    filterFocusKeep();
    PaneScope ps(previewHasKeys() ? pvPane() : nullptr); // con la tastiera nell'anteprima: la rinomina o il filtro lì
    if (A.renaming) A.renameField.insert(std::wstring(1, c));
    else if (A.fltFocus) { if (tableFilterChar(A, A, c)) rebuildView(false); } // al cursore della casella
    else if (A.cur) { A.filter += c; rebuildView(false); }
    A.dirty = true;
}

// --- i richiami dei messaggi del motore (core/loop.cpp, uiWndProc) ----------------------------
// Il DPI della finestra è cambiato (scala, carattere e misura delle icone della shell li ha già rifatti
// il motore; l'icona della finestra la rifà dopo)
static void appDpiChanged() {
    titleHoldRelease(); // larghezze tenute in pixel della scala di prima
    layout(); // in griglia il riquadro delle miniature cambia: si rifanno alla misura nuova
}

// La finestra ha una misura nuova (menu chiuso, swapchain già alla misura nuova; il frame viene dopo)
static void appResized() {
    titleHoldRelease(); // ingrandita o ridimensionata: le larghezze tenute non valgono più
    if (!A.inSizeMove) sessionTouch(); // ingrandita o ridotta (col bordo: WM_EXITSIZEMOVE)
}

// Il primo clic sinistro che ha solo attivato un riquadro (WM_LBUTTONDOWN): quando e quale voce c'era sotto il mouse
// (lista e voce). Se è il primo clic di un doppio clic, il secondo (WM_LBUTTONDBLCLK) apre quella voce, anche se
// nel frattempo la lista si è mossa (una rilettura, lo scorrimento comune del confronto)
struct ActClick { double at = -1e9; uint64_t listId = 0; uint32_t entry = UINT32_MAX; };
static thread_local ActClick g_actClick;

// ▯, il pulsante dei profili (in alto o nella banda) e i glifi dei gruppi (nella banda) sono della
// finestra, non di un riquadro: un clic lì, con qualsiasi tasto, non attiva il riquadro che sta sotto
// (DESIGN §7, "Riquadro attivo")
static bool windowButtonAt(int x, int y) {
    int ch = chromeHit(x, y);
    return ch == CH_SIDEBAR || ch == CH_PROFILE || ch == CH_GROUP_FAV || ch == CH_GROUP_PC || cmpSwitchAt(x, y); // anche l'interruttore «Per contenuto»: è della finestra
}

// Ciò che un clic o un tasto fa prima del suo messaggio: segna l'ora del clic, annulla il menu della shell che si
// sta costruendo (un modificatore tenuto premuto no), ridà la tastiera dalla casella del filtro alla lista e, sulla
// fila di schede di un riquadro non attivo, lo attiva
static void appInput(UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONDBLCLK) g_clickAt = nowMs();
    if (msg == WM_LBUTTONDOWN || msg == WM_MBUTTONDOWN || msg == WM_NCLBUTTONDOWN ||
        (msg == WM_KEYDOWN && !(lp & (1 << 30)) && !keyIsModifier(wp)))
        shellMenuCancel();
    // La casella del filtro: un clic fuori dal suo campo, sinistro, destro o centrale, ridà la tastiera alla lista
    // (anche sul pannello F12, che copre il campo; i tasti laterali sono comandi, come Alt+←). Non durante un gesto
    // né col menu aperto, che il clic chiude e basta; il destro fuori dal menu invece ne apre un altro su ciò che
    // tocca, quindi è un clic lì
    const bool right = msg == WM_RBUTTONDOWN || msg == WM_RBUTTONDBLCLK;
    if ((right || msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK || msg == WM_MBUTTONDOWN || msg == WM_MBUTTONDBLCLK) &&
        (!A.menu.open || (right && !menuInside(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)))) && !gestureBusy()) {
        const int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        const bool open = !statsAt(x, y) && !OP.open && !gotoIsOpen() && !anyEdgeAt(x, y); // il campo è scoperto
        if (!(open && tableFilterFieldAt(A, x, y))) tableFilterBlur(A);
        if (!(open && tableFilterFieldAt(PV.pane, x, y))) tableFilterBlur(PV.pane);
    }
    // Un clic sullo spazio vuoto della fila di schede di un riquadro non attivo lo attiva, e la
    // finestra si trascina lo stesso (HTCAPTION): DESIGN §7 dice "si attiva con un clic in qualunque
    // punto". Con una rinomina rimasta aperta no, con l'avviso del nome, come il clic sinistro
    // nell'altro riquadro (DESIGN §8). Fuori dai gesti e dai pannelli aperti, come il clic nella lista
    if (msg == WM_NCLBUTTONDOWN && wp == HTCAPTION && A.panes.size() > 1 && !A.menu.open && !OP.open && !gotoIsOpen() &&
        !gestureBusy()) {
        POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; // coordinate schermo
        ScreenToClient(A.hwnd, &c);
        if (!anyEdgeAt(c.x, c.y) && !paneRenameHolds(c.x, c.y)) paneClickActivate(c.x, c.y);
    }
}

// Fine del trascinamento della barra di scorrimento (core/table-rows.cpp), della lista o
// dell'anteprima di una cartella: keep tiene lo scorrimento, false (Esc) torna a quello di prima.
// true se ce n'era uno
static bool listThumbEnd(bool keep) {
    if (tableScrollBarEnd(A, lines(), keep)) return true;
    ListPane* p = pvPane();
    if (!p || !p->thumbDrag) return false;
    PaneScope ps(p);
    return tableScrollBarEnd(A, lines(), keep);
}

// Un clic altrove conferma la rinomina in corso, nella lista o nell'anteprima
static void renameCommitAll() {
    if (A.renaming) endRename(true);
    if (ListPane* p = pvPane(); p && p->renaming) { PaneScope ps(p); endRename(true); }
}

// Un clic che lascia la cartella, o apre e chiude una scheda, con la rinomina della lista aperta: la conferma,
// come ogni clic altrove; con un nome non valido la casella resta, con l'avviso, e il clic non fa niente
// (DESIGN §8). Quella dell'anteprima non ferma i clic. Fuori da un PaneScope: lì A è l'anteprima
static bool listRenameHolds() {
    if (A.renaming) endRename(true);
    return A.renaming;
}

// Un clic su un altro riquadro durante una rinomina la conferma; con un nome non valido la casella
// resta aperta (endRename, con l'avviso) e il riquadro resta quello: true, il clic non fa altro
static bool paneRenameHolds(int x, int y) {
    if (!paneOutside(x, y)) return false;
    renameCommitAll();
    return A.renaming || PV.pane.renaming;
}

// I tempi delle parti di WM_DESTROY, per WM_CLOSE che li scrive nel registro se la chiusura è lenta
struct DestroyParts { static const int N = 5; double ms[N] = {}; double total = 0; };
static thread_local DestroyParts t_destroy; // della finestra: una per thread (DESIGN §7)

// I messaggi della finestra di [z]f, dopo quelli comuni del motore (uiWindowProc, che misura anche
// il tempo di ognuno: core/loop.cpp)
static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_msgSeparate && msg) { A.separateWindows = wp != 0; A.dirty = true; return 0; } // l'interruttore in un altro processo
    if (msg == g_msgMenu && msg) { winOpenMenu((int)(short)LOWORD(lp), (int)(short)HIWORD(lp), wp == 1); return 0; } // il menu del launcher (l'icona, --menu; wp 1: dalla tastiera)
    if (msg == g_msgLaunch && msg) { launcherCommand((int)wp); return 0; } // una voce fissa del menu del launcher: Nuova finestra, Opzioni…
    switch (msg) {
    case WM_COPYDATA: // cartella aperta da una seconda istanza di [z]f
        return onCopyData((const COPYDATASTRUCT*)lp);
    case WM_SETCURSOR: // manina sulla versione e sulle destinazioni, ↔ sui bordi (la finestra figlia è trasparente al mouse)
        if (LOWORD(lp) == HTCLIENT) { // sopra una casella di testo il cursore di Windows per scrivere: si clicca
            POINT c;
            GetCursorPos(&c);
            ScreenToClient(hwnd, &c);
            if (!statsAt(c.x, c.y) && fieldAt(c.x, c.y)) { SetCursor(LoadCursorW(nullptr, IDC_IBEAM)); return TRUE; }
        }
        if (LOWORD(lp) == HTCLIENT && OP.open && OP.hover == OPT_VERSION) { // la versione porta alla sua Release
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        if (LOWORD(lp) == HTCLIENT && A.menu.open && A.menu.kind == MENU_PROFILE && PM.glyph != PG_NONE) { // salva, elimina:
            SetCursor(LoadCursorW(nullptr, IDC_HAND));                                                     // come il cestino
            return TRUE;                                                                                  // dei preferiti
        }
        if (LOWORD(lp) == HTCLIENT && !A.menu.open && !OP.open && !gotoIsOpen()) {
            POINT c;
            GetCursorPos(&c);
            ScreenToClient(hwnd, &c);
            // Nel pannello F12 la freccia: niente manina né ↔ di ciò che sta sotto (non durante un
            // gesto già cominciato, come un bordo trascinato)
            if (A.colDrag < 0 && !MQ.active && !DD.armed && statsAt(c.x, c.y)) { SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE; }
            // Bordo tra due riquadri: ↔, o ↕ tra uno sopra e uno sotto
            if (int pd = A.paneDrag >= 0 ? A.paneDrag : A.colDrag < 0 ? paneEdgeAt(c.x, c.y) : -1; pd >= 0) {
                SetCursor(LoadCursorW(nullptr, paneEdgeVertical(pd) ? IDC_SIZENS : IDC_SIZEWE));
                return TRUE;
            }
            // Un riquadro non attivo: la freccia (il clic lo rende attivo); non sul bordo della barra
            // laterale, che è della finestra e sporge nel riquadro
            if (A.colDrag < 0 && paneOutside(c.x, c.y) && panelEdgeAt(c.x, c.y) != EDGE_SIDE) {
                // Il bordo tra due colonne nell'intestazione del riquadro non attivo si prende al primo clic: ↔
                if (int k = paneAt(c.x, c.y); k >= 0) {
                    PaneOn on(k);
                    if (colBorderAt(c.x, c.y) >= 0) { SetCursor(LoadCursorW(nullptr, IDC_SIZEWE)); return TRUE; }
                }
                break;
            }
            int pe = A.colDrag >= 0 ? A.colDrag : panelEdgeAt(c.x, c.y);
            if (pe >= 0 || colBorderAt(c.x, c.y) >= 0) {
                SetCursor(LoadCursorW(nullptr, edgeVertical(pe) ? IDC_SIZENS : IDC_SIZEWE)); // ↕ per l'anteprima in basso
                return TRUE;
            }
            if (!gestureBusy() && filterTextAt(c.x, c.y)) { SetCursor(LoadCursorW(nullptr, IDC_IBEAM)); return TRUE; } // il campo del filtro
            // Destinazione di un collegamento: la manina dice che è un collegamento da seguire
            // (non durante il rettangolo o un trascinamento, quando conta il gesto in corso)
            // Lo stesso sui glifi della barra laterale che al clic fanno qualcosa: il cestino di un
            // preferito e il glifo di una voce non raggiungibile; e sul quadratino di un nodo
            // nell'anteprima formattata (o su "… N voci"), che non seleziona ma chiude e apre
            bool sideGlyph = (A.favPress < 0 && (favTrashAt(c.x, c.y) >= 0 || sideOffAt(c.x, c.y) >= 0)) ||
                             (!PV.selDrag && pvNodeHit(c.x, c.y) >= 0);
            if (!MQ.active && !DD.armed && (linkHit(c.x, c.y) >= 0 || sideGlyph)) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
        }
        break;
    case WM_CAPTURECHANGED: // un'altra finestra ha preso il mouse (Alt+Tab): rettangolo, colonna, bordo, scheda in mano e barra di scorrimento si fermano dove sono (la scheda torna dov'era)
        if ((HWND)lp != hwnd) {
            g_fieldDrag = nullptr; // la selezione nella casella resta com'è
            filterDragEnd();       // e quella nella casella del filtro
            mqEnd(); colDragEnd(true); paneDragEnd(true); favMouseUp(false, false); zipDragCancel();
            tabDragEnd(false); // la scheda trascinata torna dov'era
            listThumbEnd(true); // senza, lo scorrimento seguirebbe il mouse senza tasto premuto
            pvSelDragStop(); // la selezione del testo e la barra di una tabella restano com'è
            if (DD.armed) { DD.armed = false; DD.deferEntry = -1; } // il clic premuto su una voce: senza il mouse non è più un gesto
        }
        break;
    case WM_CONTEXTMENU: {
        POINT at = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        const bool keys = at.x == -1 && at.y == -1; // da tastiera: le due parole, MAKELPARAM su x64 non dà -1 esteso
        if (keys && g_menuKeyClosed) { g_menuKeyClosed = false; return 0; }
        if (OP.open || gotoIsOpen() || gestureBusy()) return 0;
        if (!keys) { // dal mouse: nel pannello F12 niente menu di ciò che copre
            POINT c = at;
            ScreenToClient(hwnd, &c);
            if (statsAt(c.x, c.y)) return 0;
        }
        onContextMenu(at);
        return 0;
    }
    case WM_APP_FSDONE:
        onFsDone((DWORD)wp, (FsJob*)lp);
        closeIfIdle(); // dopo il PaneOn dell'esito: la chiusura vede il riquadro attivo vero
        return 0;
    case WM_APP_LISTING:
        onListing((Listing*)lp);
        return 0;
    case WM_APP_COMPARE:
        onCompare((CmpRes*)lp);   // nullptr: il confronto si è spento (cmpOff)
        return 0;
    case WM_APP_CMPDEEP:
        onCmpDeep((CmpDeepRes*)lp);
        return 0;
    case WM_APP_CRUMB:
        onCrumbResult((CrumbRes*)lp);
        return 0;
    case WM_APP_INFO:
        onTipInfo((TipInfo*)lp);
        return 0;
    case WM_APP_SIDEBAR:
        onSideLoaded((SideLoad*)lp);
        return 0;
    case WM_APP_SIDESLOW:
        onSideSlow((SlowItem*)lp);
        return 0;
    case WM_APP_START:
        onStartTabs((StartTabs*)lp);
        return 0;
    case WM_APP_PROFILES:
        onProfilesRead((ProfRead*)lp);
        return 0;
    case WM_APP_PROFGATHER:
        onProfGather(wp, (std::shared_ptr<ProfGather>*)lp);
        return 0;
    case WM_APP_PROFAPPLY:
        onProfApply((ProfApply*)lp);
        return 0;
    case WM_APP_NET:
        onNetDone((NetJob*)lp);
        return 0;
    case WM_APP_OPENTAB: {
        std::wstring* p = (std::wstring*)lp;
        tabNew(*p, true);
        delete p;
        return 0;
    }
    case WM_APP_DIRSIZE:
        onDirSize();
        return 0;
    case WM_APP_CLIPTEXT: {
        ClipText* c = (ClipText*)lp;
        if (c->gen == g_clipGen) onClipText(c->target, c->text); // una richiesta più recente la sostituisce
        delete c;
        A.dirty = true;
        return 0;
    }
    case WM_APP_CLIPSET: {
        ClipSet* c = (ClipSet*)lp;
        onClipSet(c);
        delete c;
        A.dirty = true;
        return 0;
    }
    case WM_APP_SHELLMENU:
        onShellMenu((SmRes*)lp);
        return 0;
    case WM_APP_ZIP:
        onZipJob((ZipJob*)lp);
        return 0;
    case WM_APP_LINKS:
        onLinks();
        return 0;
    case WM_APP_STARTFAIL:
        onStartFail((DWORD)wp, (ProcStart*)lp);
        return 0;
    case WM_APP_DEFAULT:
        if (lp & 2) onDefaultDone(wp != 0, (lp & 1) != 0, (LONG)(lp >> 8)); // le altre finestre rileggono solo lo stato
        if (OP.open) OP.defaultState = defaultState();
        A.dirty = true;
        return 0;
    case WM_APP_ICONAUTO:
        if (lp & 2) onIconAutoDone(wp != 0, (lp & 1) != 0, (lp & 4) != 0, (lp & 8) != 0, (LONG)(lp >> 8));
        if constexpr (kIconAutoShown) if (OP.open) OP.iconAuto = iconAutoState();
        A.dirty = true;
        return 0;
    case WM_APP_DROPDONE:
        onShellDrop((ShellDrop*)lp);
        closeIfIdle(); // come WM_APP_FSDONE
        return 0;
    case WM_APP_FILEOP:
        onFileJob((FileJob*)lp);
        closeIfIdle(); // come WM_APP_FSDONE
        return 0;
    case WM_APP_FAVDROP:
        onFavDrop((FavDrop*)lp);
        return 0;
    case WM_APP_FAVOPEN:
        onFavOpen((FavOpen*)lp);
        return 0;
    case WM_APP_GOTO:
        onGotoDir((GoDirRes*)lp);
        return 0;
    case WM_APP_GORUN:
        onGotoRun((GoRun*)lp);
        return 0;
    case WM_APP_PREVIEW:
        onPreviewResult((PvRes*)lp);
        return 0;
    case WM_APP_THUMB:
        onThumbResults();
        return 0;
    case WM_DEVICECHANGE: // unità collegata o scollegata, disco inserito o tolto
        if (wp == DBT_DEVICEARRIVAL || wp == DBT_DEVICEREMOVECOMPLETE) {
            sideLoad(true);
            // Le lettere arrivate: ripartono solo gli osservatori persi su quelle unità
            if (wp == DBT_DEVICEARRIVAL && lp && ((const DEV_BROADCAST_HDR*)lp)->dbch_devicetype == DBT_DEVTYP_VOLUME)
                panesDriveArrived(((const DEV_BROADCAST_VOLUME*)lp)->dbcv_unitmask);
        }
        return TRUE;
    case WM_SETTINGCHANGE: // modalità chiaro/scuro delle app cambiata in Windows: con "Come Windows" la si segue
        if (lp && !wcscmp((const wchar_t*)lp, L"ImmersiveColorSet") && A.theme == THEME_SYSTEM) themeApply();
        break;
    case WM_TIMECHANGE: // ora di sistema cambiata: "Oggi", "Ieri"… dei filtri e dei gruppi per data
        onDayChange(true);
        return 0;
    case WM_POWERBROADCAST: // ritorno dalla sospensione: la mezzanotte può essere passata mentre il PC dormiva
        if (wp == PBT_APMRESUMEAUTOMATIC) onDayChange(false);
        break;
    case WM_ACTIVATE: // tra finestre dello stesso processo non arriva WM_ACTIVATEAPP
        if (LOWORD(wp) != WA_INACTIVE) {
            bgQueuesActivated();
            fdActivated(); // i dialoghi Apri e Salva guardano questa finestra
        }
        break;
    case WM_ACTIVATEAPP: // tornando su [z]f lo spazio libero può essere cambiato (al massimo ogni 5 s)
        if (wp && nowMs() - A.sideLoadedAt > ui::SIDE_RELOAD) sideLoad();
        if (!wp) { // un'altra app davanti (Alt+Tab): il mouse non tornerà a dirlo
            titleHoldRelease();
            tipHide(); // resterebbe disegnato sopra la finestra dietro fino al ritorno
            // Rinomina di una voce appena creata, rimasta aperta: altrove la voce può essere scritta
            // (un file salvato dal Blocco note), e unita alla creazione non si annullerebbe più
            A.renameMerge = false;
            if (ListPane* p = pvPane()) p->renameMerge = false;
        }
        break;
    case WM_EXITSIZEMOVE: // A.inSizeMove e il frame li ha già rimessi il motore (uiWndProc)
        sessionTouch(); // la finestra si riapre dove è adesso
        break;
    case WM_APP_DIRCHANGED:
        watchDeliver(WM_APP_DIRCHANGED, (uint64_t)wp, lp);
        return 0;
    case WM_APP_DIRMOVED:
        watchDeliver(WM_APP_DIRMOVED, (uint64_t)wp, lp);
        return 0;
    case WM_APP_PVCHANGED:
        watchDeliver(WM_APP_PVCHANGED, (uint64_t)wp, lp);
        return 0;
    case WM_MOVE: // anche spostata senza trascinarla (Win+Maiusc+freccia su un altro monitor)
        if (!A.inSizeMove) sessionTouch();
        break;
    // WM_SIZE, WM_PAINT, WM_ERASEBKGND, WM_DPICHANGED: del motore (uiWndProc, con appResized e appDpiChanged)
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = (MINMAXINFO*)lp;
        float pw, ph;
        panesMinSize(&pw, &ph);
        // I minimi dei riquadri sono dell'area interna: più i bordi della finestra (ridotta a icona i
        // due rettangoli non dicono i bordi: quelli dell'ultima volta)
        static thread_local LONG frameW = 0, frameH = 0;
        RECT wr, cr;
        if (!IsIconic(hwnd) && GetWindowRect(hwnd, &wr) && GetClientRect(hwnd, &cr)) {
            frameW = (wr.right - wr.left) - cr.right;
            frameH = (wr.bottom - wr.top) - cr.bottom;
        }
        if (pw > 0) { pw += (float)frameW; ph += (float)frameH; }
        // Non più dell'area di lavoro: riquadri salvati su uno schermo più grande non devono portare la
        // finestra fuori da questo; quello che manca lo stringe paneSplitLen
        MONITORINFO mi{ sizeof(mi) };
        if (pw > 0 && GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi)) {
            pw = std::min(pw, (float)(mi.rcWork.right - mi.rcWork.left));
            ph = std::min(ph, (float)(mi.rcWork.bottom - mi.rcWork.top));
        }
        mm->ptMinTrackSize.x = (LONG)std::max(ui::WINDOW_MIN_W * A.scale * minScaleK(), pw);
        mm->ptMinTrackSize.y = (LONG)std::max(ui::WINDOW_MIN_H * A.scale * minScaleK(), ph);
        return 0;
    }
    case WM_TIMER:
        if (wp == 7) { crumbOnTimer(); return 0; }
        if (wp == 8) { dragTick(); return 0; }
        if (wp == 10) { mqTick(); return 0; }
        if (wp == 20) { pvSelTick(); return 0; } // selezione del testo dell'anteprima trascinata oltre i bordi
        if (wp == 11 || wp == 12) { previewOnTimer(wp); return 0; }
        if (wp == 1) panesNoticeTimer(); // un avviso scaduto, in qualunque riquadro
        if (wp == 2) { KillTimer(hwnd, 2); panesLoadingTimer(); } // un altro riquadro che carica: anche il suo "caricamento…"
        if (wp == 9) KillTimer(hwnd, 9); // "Vai a": cartella lenta da leggere, si mostra "caricamento…"
        if (wp == 25) { gotoWaitTimer(); return 0; } // "Vai a": Invio aspetta l'esito della verifica (anello, poi il tetto)
        if (wp == 26) { cmpViewWhenIdle(); return 0; } // confronto: vista e prima voce in vista aspettano la fine di un gesto
        if (wp == 27) { linksResortDue(); return 0; }  // lo stesso per l'ordine per Destinazione (links.cpp)
        if (wp == 21) { KillTimer(hwnd, 21); favSpinTimer(); } // preferito-file che non si è ancora aperto: l'anello (favOpening), e il prossimo
        if (wp == 22) { KillTimer(hwnd, 22); profilesRetry(); return 0; } // profili.txt non ancora scritto
        if (wp == 23) { sessionOnTimer(); return 0; } // schede.txt dopo una serie di cambi
        if (wp == 24) { sessionReopenOver(); return 0; } // finestre riaperte dopo un crash: di nuovo "aperto="
        if (wp == 3) panesWatchTimer(3); // le liste che aspettano una rilettura, in ogni riquadro
        // dal 101 (TIMER_GPU, TIMER_TIP, TIMER_UPD…): del motore, li gestisce uiWndProc (core/base.h)
        if (wp == 18) { // totali di cartelle arrivati, col filtro o i gruppi per Dimensione
            if (A.cmpWin && rowsHeld()) return 0; // nel confronto rifare la vista applicherebbe anche gli stati tenuti fermi: il timer riprova
            KillTimer(hwnd, 18);
            g_sizeRefilter = false;
            if (viewUsesDirTotals()) refilterQuiet();
            return 0;
        }
        if (wp == 19) { onDayChange(false); return 0; } // mezzanotte: filtri e gruppi per data
        if (wp == 14) { zipOnTimer(); return 0; } // estrazione da uno zip che dura
        if (wp == 17) { panesWatchTimer(17); return 0; } // cartella dell'anteprima cambiata: al massimo una rilettura ogni WATCH_BATCH
        if (wp == 16) return 0; // --prova-avvio (main.cpp): sveglia solo il ciclo, finché la prova chiude la finestra; niente frame
        A.dirty = true;
        return 0;
    case WM_KEYDOWN:
        tipHide();
        // Tasti del browser e multimediali (li mandano anche i gesti del touchpad "Spostamento
        // indietro/avanti"): DefWindowProc li trasforma in WM_APPCOMMAND, qui sotto
        if (wp >= VK_BROWSER_BACK && wp <= VK_LAUNCH_APP2) break;
        // Le ripetizioni del tasto Menu tenuto non fanno niente: aprirebbero e chiuderebbero il menu a turno
        if (wp == VK_APPS && (lp & (1 << 30))) return 0;
        g_menuKeyClosed = false;
        g_keyRepeat = (lp & (1 << 30)) != 0; // la conferma sul posto (onKey, profiles.cpp): Canc tenuto premuto nella tendina
        if (!g_keyRepeat) g_delHeld = false;
        else if (wp == VK_DELETE && g_delHeld) return 0; // ha confermato o tolto una conferma: non manda la lista nel Cestino
        // Con Ctrl e Alt insieme Windows manda WM_KEYDOWN e non WM_SYSKEYDOWN (provato con i tasti veri, 19/12): senza
        // questo Ctrl+Alt+→ valeva Ctrl+→. Conta l'Alt sinistro: l'Alt destro è AltGr, che nelle tastiere italiane
        // e simili è Ctrl+Alt (e scrive caratteri), e non deve far partire le scorciatoie con Alt
        if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_LMENU) < 0) {
            gotoWaitKey(wp, true); // come WM_SYSKEYDOWN: un Invio di "Vai a" che aspetta l'esito lo annulla ogni altro tasto
            onKey(wp, true);
        } else {
            onKey(wp, false);
        }
        return 0;
    case WM_SYSKEYDOWN:
        // Un gesto in corso inibisce tutto tranne Esc (DESIGN §7): anche Alt+F4 e Alt+Spazio, che
        // altrimenti chiuderebbero la finestra o aprirebbero il suo menu a metà del gesto
        if (gestureBusy()) return 0;
        tipHide();
        g_menuKeyClosed = false; // Maiusc+F10 (WM_CONTEXTMENU qui sotto) è una richiesta nuova
        gotoWaitKey(wp, true); // un Invio di "Vai a" che aspetta l'esito: Alt+tasto lo annulla come ogni altro tasto
        // Alt+frecce, Alt+Invio, Alt+P (il riquadro di anteprima di Explorer)…: quelli della tabella.
        // Gli altri (Alt+F4, Alt+Spazio) restano a Windows.
        if (shortcutCmd((UINT)wp, altMods())) {
            g_keyRepeat = (lp & (1 << 30)) != 0; // per la conferma sul posto (onKey, confirmKey)
            onKey(wp, true);
            return 0;
        }
        // F10 non passa da DefWindowProc: al rilascio entrerebbe nella modalità menu (SC_KEYMENU) di una
        // barra dei menu che non c'è, invisibile, fino a Esc. Con il menu della shell aperto da
        // Maiusc+F10 quell'Esc chiudeva la modalità e il menu restava a schermo. Il menu lo apre [z]f,
        // alla pressione (non quando il tasto si ripete)
        if (wp == VK_F10) {
            if (GetKeyState(VK_SHIFT) < 0 && GetKeyState(VK_MENU) >= 0 && !(lp & (1 << 30)))
                SendMessageW(hwnd, WM_CONTEXTMENU, (WPARAM)hwnd, MAKELPARAM(-1, -1));
            return 0;
        }
        break;
    case WM_SYSKEYUP:
        // F10 (vedi WM_SYSKEYDOWN) e Alt rilasciato da solo: DefWindowProc entrerebbe nella stessa modalità
        // menu invisibile, e i tasti dopo non arriverebbero a [z]f fino a Esc. Il menu di sistema resta
        // con Alt+Spazio, che passa da WM_SYSCHAR
        if (wp == VK_F10 || wp == VK_MENU) return 0;
        break;
    case WM_SYSCHAR: // un tasto Alt della tabella: niente segnale acustico di Windows
        if (gestureBusy()) return 0; // Alt+Spazio arriva da qui: con un gesto in corso non apre il menu di sistema
        if (wp < 128 && shortcutCmd((UINT)towupper((wint_t)wp), altMods())) return 0;
        break;
    case WM_CHAR:
        onChar((wchar_t)wp);
        return 0;
    case WM_MOUSEWHEEL: {
        if (gestureBusy(true)) return 0; // un gesto in corso: né la lista né lo zoom si muovono sotto (tranne col rettangolo: serve ad allungarlo)
        tipHide();
        float lines = (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
        // Durante il rettangolo la rotellina è della sua lista, ovunque sia il mouse (DESIGN §7,
        // "Rettangolo"): uscito sopra la barra laterale, l'anteprima o un altro riquadro, scorrerebbe
        // quelli, e Ctrl+rotellina cambierebbe la vista dell'anteprima invece di quella del rettangolo
        if (MQ.active) {
            if (MQ.preview && !mqScope()) { mqEnd(); return 0; } // l'anteprima non mostra più una cartella
            if (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) {
                A.wheelAcc += GET_WHEEL_DELTA_WPARAM(wp);
                while (A.wheelAcc >= WHEEL_DELTA) { A.wheelAcc -= WHEEL_DELTA; MQ.preview ? previewZoom(A.prevZoom + 1) : zoomStep(1); }
                while (A.wheelAcc <= -WHEEL_DELTA) { A.wheelAcc += WHEEL_DELTA; MQ.preview ? previewZoom(A.prevZoom - 1) : zoomStep(-1); }
            } else {
                PaneScope ps(mqScope());
                listWheel(lines);
            }
            return 0;
        }
        if (A.menu.open) {
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            // Sopra il menu la rotellina è sua: scorre quello che scorre, sugli altri non fa niente
            // (chiuderlo e andare avanti agirebbe su ciò che il menu copre, senza che si veda)
            if (menuInside(c.x, c.y)) {
                if (A.menu.visible < (int)A.menu.items.size()) {
                    menuScroll(-wheelSteps(lines * ui::WHEEL_LINES));
                    // Nei profili anche il glifo e la conferma: un'altra voce sotto il mouse fermo è
                    // uscire dalla voce, e "Elimina?" non resta su una voce che non si vede
                    if (A.menu.kind == MENU_PROFILE) profMenuMove(c.x, c.y);
                    else A.menu.hot = menuHit(c.x, c.y);
                }
                return 0;
            }
        }
        menuClose();
        if (gotoIsOpen()) {
            POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            ScreenToClient(hwnd, &c);
            gotoWheel(c.x, c.y, wheelSteps(lines));
            return 0;
        }
        // Con le opzioni aperte la rotellina è loro; Ctrl+rotellina non fa niente (lo zoom
        // cambierebbe la lista nascosta sotto il pannello, senza che si veda)
        if (OP.open) { if (!(GET_KEYSTATE_WPARAM(wp) & MK_CONTROL)) optionsWheel(lines); return 0; }
        POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; // coordinate schermo
        ScreenToClient(hwnd, &c);
        if (statsAt(c.x, c.y)) return 0; // sopra il pannello F12 non scorre ciò che copre
        // Sopra un riquadro non attivo la rotellina scorre lui (lista o anteprima), che resta non attivo;
        // Ctrl+rotellina no: lo zoom cambierebbe la vista di un riquadro senza la tastiera
        if (paneOutside(c.x, c.y)) {
            if (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) return 0;
            PaneOn on(paneAt(c.x, c.y));
            if ((GET_KEYSTATE_WPARAM(wp) & MK_SHIFT) && previewHWheel(c.x, c.y, -lines)) return 0; // come sotto
            if (!previewWheel(c.x, c.y, lines)) listWheel(lines);
            return 0;
        }
        // Ctrl+rotellina, o la rotellina sul controllo della vista: zoom della lista (Dettagli,
        // Elenco, Icone da 20 a 100%), un livello per scatto intero. Il resto della finestra non cambia
        // Sopra l'anteprima di una cartella (o sulla sua vista) è la vista dell'anteprima
        if ((GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) || viewCtlAt(c.x, c.y) || pvViewAt(c.x, c.y)) {
            bool pv = pvViewAt(c.x, c.y) || (inPreview(c.x, c.y) && PV.paneShown);
            if (!pv && inPreview(c.x, c.y)) return 0; // sopra un testo o un'immagine: niente vista da cambiare (la lista non è sotto il mouse)
            A.wheelAcc += GET_WHEEL_DELTA_WPARAM(wp);
            while (A.wheelAcc >= WHEEL_DELTA) { A.wheelAcc -= WHEEL_DELTA; pv ? previewZoom(A.prevZoom + 1) : zoomStep(1); }
            while (A.wheelAcc <= -WHEEL_DELTA) { A.wheelAcc += WHEEL_DELTA; pv ? previewZoom(A.prevZoom - 1) : zoomStep(-1); }
            return 0;
        }
        // Maiusc+rotellina sopra una tabella del Markdown più larga del pannello: di lato (in giù verso
        // destra, come nei browser)
        if ((GET_KEYSTATE_WPARAM(wp) & MK_SHIFT) && previewHWheel(c.x, c.y, -lines)) return 0;
        if (previewWheel(c.x, c.y, lines)) return 0; // sopra l'anteprima: scorre quella
        if (sidebarWheel(c.x, c.y, lines, sideContentH())) { // sopra la barra laterale: scorre quella
            sideHoverAt(c.x, c.y);
            return 0;
        }
        if (c.x < A.sidebar.w && c.y >= A.sidebar.top) return 0; // la barra in fondo (⚙) e la banda sono della colonna: non scorrono la lista lontana
        listWheel(lines);
        return 0;
    }
    case WM_MOUSEHWHEEL: { // rotellina di lato (o il touchpad): per ora solo le tabelle del Markdown che scorrono
        tipHide();
        // Un gesto in corso, anche il rettangolo (anche solo premuto): niente scorre di lato sotto (del
        // rettangolo è solo la rotellina verticale, che scorre la sua lista)
        if (gestureBusy()) return 0;
        if (A.menu.open || OP.open || gotoIsOpen()) return 0;
        POINT c = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; // coordinate schermo
        ScreenToClient(hwnd, &c);
        if (statsAt(c.x, c.y)) return 0;
        PaneOn on(paneOutside(c.x, c.y) ? paneAt(c.x, c.y) : A.pane); // anche in un riquadro non attivo, come la rotellina
        previewHWheel(c.x, c.y, (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA); // positivo: verso destra
        return 0;
    }
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        titleHoldCheck(); // uscito dalla barra del titolo: le schede tornano alla loro larghezza
        if (g_fieldDrag) { // selezione col mouse in una casella: finché si vede e il tasto è premuto
            if ((wp & MK_LBUTTON) && g_fieldDrag->frame == g_frame) { g_fieldDrag->dragTo(x); A.dirty = true; return 0; }
            g_fieldDrag = nullptr;
            ReleaseCapture();
        }
        if (A.fltDrag || PV.pane.fltDrag) { // lo stesso nella casella del filtro, della lista o dell'anteprima
            if (wp & MK_LBUTTON) { tableFilterDrag(A, x); tableFilterDrag(PV.pane, x); return 0; }
            filterDragEnd();
        }
        // Anche con un menu aperto: uscendo una seconda volta dalla finestra la conferma sul posto
        // nella tendina dei profili deve togliersi (hoverClear, WM_MOUSELEAVE)
        if (!A.trackingMouse) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            A.trackingMouse = true;
        }
        if (A.menu.open) {
            if (A.menu.kind == MENU_PROFILE) { profMenuMove(x, y); return 0; } // voce e glifo, casella del nome
            int h = menuHit(x, y);
            if (h != A.menu.hot) { A.menu.hot = h; A.dirty = true; }
            return 0;
        }
        if (A.colDrag >= 0) { colDragMove(x, y); return 0; }
        if (tabDragMove(x, y, wp)) return 0; // scheda trascinata
        if (paneDragMove(x, y)) return 0; // bordo tra due riquadri
        if (previewTextMove(x, y, wp)) return 0; // selezione del testo dell'anteprima
        if (favMouseMove(x, y)) return 0;
        if (gotoMouseMove(x, y)) { tipMouseMove(x, y); return 0; }
        if (optionsMouseMove(x, y)) { tipMouseMove(x, y); return 0; }
        if (dragCheck(x, y, wp)) return 0;
        if (mqMouseMove(x, y, wp)) return 0;
        colHeadHoverAt(x, y);
        if (A.thumbDrag) { tableScrollBarMove(A, lines(), x, y); return 0; }
        if (ListPane* p = pvPane(); p && p->thumbDrag) { PaneScope ps(p); tableScrollBarMove(A, lines(), x, y); return 0; }
        if (statsAt(x, y)) { hoverClear(); return 0; } // nel pannello F12: niente hover su ciò che copre
        cmpColHover(x, y); // l'intestazione di mezzo del confronto: non durante un gesto (la barra di scorrimento) né sotto F12
        if (paneOutside(x, y)) { // un riquadro non attivo: hover e tooltip solo per ▯ e profili, della finestra
            int ch = chromeHit(x, y);
            const bool sw = cmpSwitchAt(x, y); // e per l'interruttore del confronto, che è della finestra
            // entrando su ▯: via l'hover di prima; restando su ▯ o sull'interruttore no, se no il tooltip già aperto si chiude a ogni pixel
            const bool same = ch != CH_NONE ? ch == CH.hover : (sw && A.cmpSwHover);
            if (!same) hoverClear();
            chromeSetHover(ch);
            if (sw != A.cmpSwHover) { A.cmpSwHover = sw; A.dirty = true; }
            if (ch != CH_NONE || sw) tipMouseMove(x, y); // tipTarget dà solo quelli; il tooltip già aperto resta
            return 0;
        }
        listHoverAt(x, y);
        previewNodeHover(x, y); // quadratino o "… N voci" di un nodo nel testo dell'anteprima
        previewTableHover(x, y); // una tabella del Markdown che scorre: la sua barra
        if (pvViewAt(x, y) != PV.viewHover) { PV.viewHover = !PV.viewHover; A.dirty = true; }
        tabHoverAt(x, y);
        sideHoverAt(x, y);
        sidebarOptionsHover(x, y);
        int ch = crumbHit(x, y);
        if (ch != CB.hover) { CB.hover = ch; A.dirty = true; }
        chromeSetHover(chromeHit(x, y));
        bool fc = tableFilterClearAt(A, x, y);
        if (fc != A.fltClearHover) { A.fltClearHover = fc; A.dirty = true; }
        if (ListPane* p = pvPane()) { // la × del filtro dell'anteprima (non disegnata: fltW 0, drawPreview)
            bool pfc = tableFilterClearAt(*p, x, y);
            if (pfc != p->fltClearHover) { p->fltClearHover = pfc; A.dirty = true; }
        }
        bool vc = viewCtlAt(x, y);
        if (vc != A.viewHover) { A.viewHover = vc; A.dirty = true; }
        bool sw = cmpSwitchAt(x, y);
        if (sw != A.cmpSwHover) { A.cmpSwHover = sw; A.dirty = true; }
        tipMouseMove(x, y);
        return 0;
    }
    case WM_MOUSELEAVE:
        A.trackingMouse = false;
        titleHoldCheck(); // fuori dalla finestra, o sullo spazio vuoto della barra (lì resta)
        hoverClear();
        return 0;
    case WM_LBUTTONDOWN: {
        if (rightGesture()) return 0; // il gesto del destro in corso: il sinistro non fa niente
        tipHide();
        MQ.lost = false; // una pressione nuova: il rettangolo chiuso prima non tiene più fermo il mouse
        g_actClick.at = -1e9; // vale solo per il doppio clic subito dopo l'attivazione: un clic nuovo lo chiude (la attiva più sotto, se serve)
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tabBarPress(y);
        if (statsAt(x, y)) { SetFocus(hwnd); return 0; } // nel pannello F12 il clic non va a ciò che copre
        if (fieldMouseDown(x, y, (wp & MK_SHIFT) != 0, false)) { SetFocus(hwnd); return 0; } // anche nella tendina dei profili
        if (A.menu.open) { // clic fuori: chiude e basta, come i menu di Windows
            if (menuInside(x, y)) { A.menu.pressed = true; A.menu.pressedDbl = false; return 0; }
            // eccezione: da un menu del percorso si passa direttamente a quello di un altro "›"
            int id = A.menu.kind == MENU_CRUMB ? crumbHit(x, y) : -1;
            bool other = (id == CRUMB_ELL || (id >= 0 && (id & 1))) && !(id & 1 && id / 2 == CB.menuFor);
            menuClose();
            g_menuClickAt = nowMs();
            if (other) crumbClick(x, y);
            return 0;
        }
        // Il glifo "non raggiungibile" di un preferito armato sta a sinistra di "Togli?": si cerca prima
        // che favConfirmPress annulli la conferma e lo rimetta al suo posto, via da sotto il mouse
        int sideOffHit = x < A.sidebar.w ? sideOffAt(x, y) : -1;
        float sideOffX = sideOffHit >= 0 ? sideGlyphX(sideOffHit) : 0;
        if (favConfirmPress(x, y)) return 0; // il secondo clic sul cestino o su "Togli?"; altrove la conferma si annulla
        SetFocus(hwnd);
        if (gotoMouseDown(x, y, false, (wp & MK_CONTROL) != 0)) return 0;
        if (optionsMouseDown(x, y)) return 0;
        renameCommitAll();
        if (paneRenameHolds(x, y)) return 0;
        // La rinomina della lista rimasta aperta (nome non valido, con l'avviso di renameCommitAll): ciò che qui sotto
        // lascerebbe la cartella, o aprirebbe e chiuderebbe una scheda, non fa niente (DESIGN §8)
        const bool held = A.renaming;
        if (cmpColDown(x, y)) return 0; // intestazione della colonna di mezzo del confronto: ordina, o l'imbuto apre il filtro
        if (paneEdgeDown(x, y, false)) return 0; // bordo tra due riquadri: le loro misure
        // Il primo clic sinistro in un riquadro non attivo lo rende attivo e basta, ovunque cada (voce, segno di
        // ordine o filtro, titolo di gruppo, intestazione, barra di scorrimento, schede, percorso): né selezione né
        // ordinamento né filtro (deciso il 20/12/2026: una regola sola). Anche la serie di clic
        // sulle schede riparte dalla sua fila. Il bordo della barra laterale, ▯ e il pulsante dei profili sono
        // della finestra: non ne attivano nessuno (e non rileggono la sua cartella)
        // L'interruttore «Per contenuto» della finestra del confronto è della finestra, come ▯: vale anche nel
        // riquadro non attivo (sta nella barra del riquadro di destra), senza attivarlo
        if (cmpSwitchAt(x, y)) { cmpContentCommand(); return 0; }
        int chId = chromeHit(x, y);
        ActClick ac; // la voce sotto il mouse prima: l'attivazione può riordinare le righe (col confronto)
        if (int pk = paneAt(x, y); pk >= 0 && pk != A.pane) {
            PaneOn on(pk);
            PaneScope ps(pvPaneAt(x, y)); // la voce di una cartella nell'anteprima del riquadro, se il clic cade lì
            if (int r = itemAt(x, y); r >= 0 && A.cur) { ac.listId = A.cur->id; ac.entry = A.view[(size_t)r]; }
        }
        if (!windowButtonAt(x, y) && panelEdgeAt(x, y) != EDGE_SIDE && paneClickActivate(x, y)) {
            tabBarRestart(y);
            // La presa del bordo dell'anteprima, o di una colonna nell'intestazione, del riquadro appena attivato
            // vale subito, come prima (il gesto è dell'utente, non un clic su un contenuto): più sotto parte il
            // trascinamento (deciso il 21/12/2026)
            if (panelEdgeAt(x, y) < 0 && colBorderAt(x, y) < 0) {
                g_actClick = ac;
                g_actClick.at = nowMs();
                // La tastiera va a ciò che si è toccato, come un clic (lista o anteprima): è per riquadro. Per la
                // lista vale tutta la sua colonna, intestazione e barra in fondo comprese, come il clic che segue
                if (pvPaneAt(x, y) || pvTextAt(x, y)) PV.keys = true;
                else if (!inPreview(x, y) && x >= A.listX && x < A.listR && y >= A.bodyY && y < A.footY) PV.keys = false;
                return 0;
            }
        }
        bool onPath = onPathBar(x, y);
        if (chId != CH_NONE) { // ▯, profili, ← → ↑, ☆, ◨, ˅
            if (!(held && chromeLeaves(chId))) chromeExec(chId);
            return 0;
        }
        if (sidebarOptionsAt(x, y)) { if (!held) optionsOpen(); return 0; } // ⚙ in fondo alla barra laterale o nella banda: prima del suo ramo (x < w)
        if (tableFilterClearAt(A, x, y)) {
            A.filter.clear(); // × del filtro
            rebuildView(true);
            PV.keys = false;
            A.dirty = true;
            return 0;
        }
        if (ListPane* p = pvPane(); p && inPreview(x, y)) { // × del filtro dell'anteprima
            PaneScope ps(p);
            if (tableFilterClearAt(A, x, y)) {
                A.filter.clear();
                rebuildView(true);
                PV.keys = true; // si scrive lì
                A.dirty = true;
                return 0;
            }
        }
        if (filterFieldPress(x, y, (wp & MK_SHIFT) != 0, false)) return 0; // il campo del filtro: la casella
        if (viewCtlAt(x, y)) { menuOpenView(A.viewX + A.viewW, barTop()); return 0; } // vista: menu sopra il controllo
        if (pvViewAt(x, y)) { PaneScope ps(pvPane()); menuOpenView(PV.viewX + PV.viewW, barTop()); return 0; } // vista dell'anteprima
        if (y >= A.tabY && y < A.pathY && x >= A.rowX0 && x < A.rowX1) { // fila delle schede
            if (held) return 0;
            bool closeHit, plusHit;
            int t = tabHit(x, y, &closeHit, &plusHit);
            if (plusHit) tabNew(A.cur ? A.cur->path : L"", true);
            else if (t >= 0 && closeHit) tabClickClose(t);
            else if (t >= 0) { tabActivate(t); tabDragArm(x, y, t); } // si attiva subito; oltre la soglia si trascina
            return 0;
        }
        if (onPath) { // segmento → ci va; "›" → sottocartelle; spazio vuoto → "Vai a" dalla cartella aperta
            if (!held && !crumbClick(x, y)) gotoOpenHere();
            return 0;
        }
        if (int pe = panelEdgeAt(x, y); pe >= 0) { colDragStart(pe, x, y); return 0; } // bordo di un pannello: larghezza (altezza)
        if (x < A.sidebar.w) { // voce non raggiungibile: il suo glifo chiede se ricollegare o togliere
            // Con la rinomina rimasta aperta no: "Ricollega…" poi apre la voce
            if (sideOffHit >= 0) { if (!held) { tipHide(); menuOpenSideOff(sideOffHit, sideOffX); } return 0; }
        }
        if (x < A.sidebar.w && favMouseDown(x, y)) return 0; // preferito: cestino, o clic che vale al rilascio (si può trascinare)
        if (x < A.sidebar.w) { // barra laterale
            int si = sideHit(x, y);
            if (si == -2 || si == -3) sideToggleSection(si);
            else if (const SideItem* it = sideItem(si); it && !held) sideOpen(SideItem(*it), (wp & MK_CONTROL) != 0); // unità, percorsi di rete, Questo PC
            return 0;
        }
        // Le voci dell'anteprima di una cartella si usano come quelle della lista: lo stesso codice qui
        // sotto, nel suo PaneScope. Il clic dà la tastiera alla lista o all'anteprima
        if (previewTextDown(x, y, (wp & MK_SHIFT) != 0)) return 0; // nel testo: la selezione, e la tastiera all'anteprima
        ListPane* pp = pvPaneAt(x, y);
        if (inPreview(x, y) && !pp) return 0; // nell'anteprima, fuori dalle voci di una cartella e dal testo, niente da cliccare
        previewKeysFor(pp != nullptr); // cambiando si ridisegna: il cursore dei campi del filtro va con la tastiera
        if (!pp && inListFoot(x, y)) return 0; // barra dei tempi e di stato: niente da cliccare oltre la × del filtro
        if (!pp && y < A.listTop) { // intestazione: bordo → larghezza della colonna; altrove → ordinamento
            int b = colBorderAt(x, y);
            if (b >= 0) { colDragStart(b, x, y); return 0; }
            if (int fc = colGlyphAt(x, y); fc >= 0) { menuOpenFilter(fc, colGlyphBox(fc).x); return 0; } // imbuto: il filtro della colonna
            int col = colAt(x);
            if (col < 0) return 0; // Elenco e Icone: fuori dalle etichette
            colSortClick(col);
            return 0;
        }
        PaneScope ps(pp);
        // Barra di scorrimento (verticale a destra, in Elenco in fondo): il cursore si prende, la traccia
        // lo fa saltare lì. A destra delle voci il clic non va oltre, anche fuori dalla barra
        if (tableScrollBarDown(A, lines(), x, y) || x >= itemsRight()) return 0;
        if (!A.cur || y >= A.listTop + A.listH) return 0;
        bool blank;
        int r = itemAt(x, y, &blank);
        bool shift = (wp & MK_SHIFT) != 0, ctrl = (wp & MK_CONTROL) != 0;
        // Da icona o nome di una voce già selezionata si trascinano i file (il clic
        // vale al rilascio, così si può trascinare tutta la selezione); da ogni altro punto, nome
        // di una voce non selezionata compreso, il clic vale subito e trascinando parte il rettangolo.
        if (r >= 0 && !shift && isSel(A.view[r]) && itemGrabHit(r, x, y)) {
            dragCursorTo(r);
            DD.deferEntry = (int)A.view[r];
            DD.deferList = A.cur->id;
            DD.deferToggle = ctrl;
            A.dirty = true;
            dragArm(x, y, MK_LBUTTON);
            return 0;
        }
        // Destinazione di un collegamento: il clic seleziona la riga come sempre e, se al rilascio non
        // è partito il rettangolo, apre la cartella della destinazione (WM_LBUTTONUP)
        A.linkPress = shift || ctrl || held ? -1 : linkHit(x, y);
        A.linkPressFor = A.cur ? A.cur->id : 0;
        // Intestazione di un gruppo: chiude o apre al rilascio, se non è partito il rettangolo
        // (che da lì parte come dallo spazio vuoto)
        int gp = r < 0 ? groupHeadAt(x, y) : -1;
        A.groupPressed = gp >= 0;
        if (gp >= 0) { A.groupPressV = A.groups[gp].v; A.groupPressPath = A.cur->path; A.groupPressCol = A.groupCol; }
        mqPress(x, y, r, shift, ctrl, blank);
        return 0;
    }
    case WM_MBUTTONDOWN: { // clic centrale: cartella in nuova scheda, scheda chiusa
        if (gestureBusy()) return 0; // la scheda in mano non si chiude da sotto
        tipHide();
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tabBarPress(y);
        // Un menu aperto: il clic serve a chiuderlo e basta, come col tasto sinistro e come "Vai a"
        // (DESIGN §7): non chiude la scheda sotto (con una sola, la finestra) né apre in una nuova
        // scheda la cartella che c'è sotto (scelta di Zyruel dell'1/12/2026)
        if (A.menu.open) { menuClose(); g_menuClickAt = nowMs(); return 0; }
        if (gotoMouseDown(x, y, true, false)) return 0;
        if (OP.open || statsAt(x, y)) return 0;
        if (fieldAt(x, y)) return 0; // la casella della rinomina copre la voce: niente scheda su un nome che sta cambiando
        if (paneRenameHolds(x, y)) return 0;
        if (anyEdgeAt(x, y)) return 0; // la presa di un bordo: col clic centrale non succede niente (DESIGN §7, "Bordi")
        if (windowButtonAt(x, y)) return 0; // pulsanti della finestra
        if (paneClickActivate(x, y)) tabBarRestart(y); // in un riquadro non attivo: la scheda nuova o chiusa è sua
        // Da qui il clic chiude o apre una scheda, o non fa niente: solo quando agisce conferma la rinomina della
        // lista, e con un nome non valido non agisce (listRenameHolds, sempre fuori da un PaneScope). Nel confronto,
        // senza schede, non conferma: tabNew dà solo il suo avviso
        const auto holds = [] { return !A.cmpWin && listRenameHolds(); };
        // Niente scheda su un percorso che una rinomina, della lista o dell'anteprima, sta cambiando: nascerebbe col
        // nome di prima, e il nome non si conferma (come sulla casella)
        const auto moving = [](const std::wstring& p) { return renameWouldMove(A, p) || renameWouldMove(PV.pane, p); };
        bool closeHit, plusHit;
        int t = tabHit(x, y, &closeHit, &plusHit);
        if (t >= 0) { if (!holds()) tabClickClose(t); return 0; }
        if (int seg = crumbSegAt(x, y); seg >= 0) { if (!holds()) tabNew(CB.segs[seg].path, false); return 0; }
        if (const SideItem* it = sideItem(sideHit(x, y))) {
            if (!moving(it->path) && !holds()) sideOpen(SideItem(*it), true);
            return 0;
        }
        if (int lh = linkHit(x, y); lh >= 0) { // destinazione di un collegamento
            const LinkTarget* to = linkOf(A.cur, A.view[(size_t)lh]);
            if (!(to && moving(to->path)) && !holds()) linkOpen(lh, true);
            return 0;
        }
        std::wstring folder; // una cartella, anche dell'anteprima: in una nuova scheda
        {
            PaneScope ps(pvPaneAt(x, y));
            int r = itemAt(x, y);
            if (r >= 0 && A.cur && (A.cur->e[A.view[r]].attr & FILE_ATTRIBUTE_DIRECTORY))
                folder = joinPath(A.cur->path, A.cur->name(A.cur->e[A.view[r]]));
        }
        if (!folder.empty() && !moving(folder) && !holds()) tabNew(folder, false);
        return 0;
    }
    case WM_MBUTTONDBLCLK: { // clic centrali in fretta sulle schede: chiude anche quella arrivata sotto il mouse
        if (gestureBusy()) return 0; // la scheda in mano non si chiude da sotto
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tabBarPress(y);
        // Se il primo clic ha chiuso "Vai a" o un menu, il secondo non chiude la scheda (come
        // gotoDblClk e g_menuClickAt col tasto sinistro); l'ultima scheda resta (tabClickClose)
        if (y >= A.tabY && y < A.tabY + A.tabH && A.tabHoldW > 0 && !A.menu.open && !OP.open) {
            bool closeHit, plusHit;
            int t = tabHit(x, y, &closeHit, &plusHit);
            double now = nowMs();
            if (t >= 0 && !gotoIsOpen() && now - GT.closedAt >= GetDoubleClickTime() &&
                now - g_menuClickAt >= GetDoubleClickTime() && !listRenameHolds())
                tabClickClose(t);
            return 0;
        }
        break; // altrove il secondo clic centrale non fa niente (DefWindowProc)
    }
    case WM_RBUTTONDBLCLK: // il secondo clic destro in fretta: non è gestito, ma conta come una pressione per il rilascio che segue
        g_rightIgnored = gestureBusy();
        break;
    case WM_RBUTTONDOWN:
        g_rightIgnored = gestureBusy();
        if (g_rightIgnored) return 0; // niente selezione né menu con una scheda in mano (WM_CONTEXTMENU sotto)
        tipHide();
        if (!(A.menu.open && menuInside(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) && anyEdgeAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) {
            menuClose(); // la fascia di un bordo: niente riquadro attivato, selezione né menu (onContextMenu)
            return 0;
        }
        if (A.menu.open && !menuInside(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) {
            menuClose(); // poi WM_CONTEXTMENU lo riapre qui, nel riquadro toccato
            if (!A.renaming && !PV.pane.renaming && !statsAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) && !windowButtonAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)))
                paneClickActivate(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        } else if (OP.open || gotoIsOpen() || statsAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) {} // sotto il pannello niente menu (WM_CONTEXTMENU) né tastiera che passa alla lista
        else {
            int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
            // Il menu che segue è del riquadro toccato; non su un menu aperto che sporge in un altro
            // riquadro (attivarlo lo chiuderebbe, e si aprirebbe quello di ciò che sta sotto), né sui
            // pulsanti della finestra, come il sinistro
            if (!A.renaming && !PV.pane.renaming && !A.menu.open && !windowButtonAt(x, y)) paneClickActivate(x, y);
            ListPane* pp = pvPaneAt(x, y);
            // Sopra un menu aperto la tastiera resta dov'è; durante una rinomina anche (il tasto destro lì
            // non apre menu, onContextMenu): Invio, Esc e Ctrl+A restano della casella
            if (A.menu.open || A.renaming || PV.pane.renaming) {}
            else if (pp || pvTextAt(x, y)) previewKeysFor(true); // come il clic: la tastiera a chi si è toccato (la selezione del testo resta)
            else if (x >= A.listX && x < A.listR && y >= A.listTop && y < A.listTop + A.listH) previewKeysFor(false);
            PaneScope ps(pp);
            dragPressRight(x, y);
        }
        return 0;
    case WM_RBUTTONUP: // senza trascinamento: DefWindowProc manda WM_CONTEXTMENU
        if (g_rightIgnored) { g_rightIgnored = false; return 0; } // premuto durante un gesto: ignorato, e il rilascio con lui
        // Il gesto è del sinistro (premuto e ancora armato): il destro non fa niente, nemmeno il menu
        if ((DD.armed || DD.zipWait) && DD.armButton != MK_RBUTTON) return 0; // anche l'estrazione da zip col sinistro premuto
        if (DD.armed) { DD.armed = false; ReleaseCapture(); }
        zipDragCancel();
        break;
    case WM_KILLFOCUS:
        tipHide();
        menuClose();
        break;
    // Il menu di sistema (Alt+Spazio, destro sul titolo) ha un ciclo suo, dove il nostro non gira: il frame, senza il
    // cursore del filtro e poi con lui, si disegna qui
    case WM_ENTERMENULOOP:
    case WM_EXITMENULOOP:
        g_sysMenu = msg == WM_ENTERMENULOOP;
        A.dirty = true;
        render();
        break;
    case WM_APP_MENUS: // un menu su un altro thread si è aperto o chiuso (menuOutside, shell.cpp)
        A.dirty = true;
        return 0;
    case WM_LBUTTONUP:
        if (rightGesture()) return 0; // il gesto del destro in corso: il sinistro non lo annulla
        MQ.lost = false; // rilasciato: hover e tooltip tornano
        if (g_fieldDrag) { g_fieldDrag = nullptr; ReleaseCapture(); return 0; } // la pressione era nella casella
        if (filterDragEnd()) return 0; // …o in quella del filtro
        if (tabDragUp()) return 0; // una scheda trascinata: rilasciata (un clic sulla scheda prosegue sotto)
        // Il cursore della barra rilasciato, anche se intanto si è aperto un menu (tasto destro):
        // senza, dopo il menu la lista seguirebbe il mouse senza tasto, ed Esc tornerebbe indietro
        listThumbEnd(true);
        if (A.menu.open) {
            if (A.menu.pressed) {
                g_menuClickAt = nowMs();
                // Profili: voce e glifo dal punto del clic, non dall'ultimo movimento (aperta da
                // tastiera, col mouse fermo su un glifo, il clic aprirebbe il profilo invece di salvarlo)
                if (A.menu.kind == MENU_PROFILE) profMenuMove(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                menuExec(menuHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
            }
            A.menu.pressed = false;
            return 0;
        }
        // Il + ha aperto una scheda e si è spostato: col tasto premuto hoverFollowList aspettava, e
        // dopo il rilascio un frame può non arrivare più. Non con un pannello aperto: lì neanche
        // WM_MOUSEMOVE e hoverFollowList toccano l'hover, e resterebbe acceso
        if (!OP.open && !gotoIsOpen()) tabHoverAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (previewTextUp(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) return 0;
        if (colDragEnd(true) || paneDragEnd(true) || favMouseUp(true, (wp & MK_CONTROL) != 0)) return 0;
        {
            // Clic sulla destinazione di un collegamento: premuto e rilasciato lì, senza rettangolo
            int pressed = A.linkPress;
            A.linkPress = -1;
            bool linkClick = pressed >= 0 && MQ.armed && A.cur && A.cur->id == A.linkPressFor &&
                             linkHit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) == pressed;
            // Clic sull'intestazione di un gruppo: premuto e rilasciato lì, senza rettangolo
            int head = A.groupPressed && MQ.armed && !MQ.preview ? groupHeadAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) : -1;
            bool headClick = head >= 0 && A.cur && A.groupCol == A.groupPressCol && tableValueSame(A.groups[head].v, A.groupPressV) &&
                             !_wcsicmp(A.cur->path.c_str(), A.groupPressPath.c_str());
            A.groupPressed = false;
            mqEnd(); // il clic è già stato applicato alla pressione
            zipDragCancel();
            dragRelease();
            if (linkClick) { A.linkClickAt = nowMs(); linkOpen(pressed, false); }
            if (headClick) { A.groupClickAt = nowMs(); groupToggle(head); }
        }
        return 0;
    case WM_LBUTTONDBLCLK: {
        if (rightGesture()) return 0;
        int y = GET_Y_LPARAM(lp), x = GET_X_LPARAM(lp);
        tabBarPress(y);
        if (statsAt(x, y)) return 0; // nel pannello F12, come il clic
        // Doppio clic nella casella: la parola. Non se il primo clic era su una voce di menu che l'ha
        // fatta comparire lì sotto ("Rinomina" sopra il nome, in Icone): il secondo non va a lei
        if (nowMs() - g_menuClickAt >= GetDoubleClickTime() && fieldMouseDown(x, y, false, true)) return 0;
        // "Confronta con…" apre "Vai a" dalla voce di menu: il secondo clic non sceglie la cartella che
        // l'elenco, appena comparso, ha sotto il mouse
        if (GT.open && nowMs() - g_menuClickAt < GetDoubleClickTime()) return 0;
        if (gotoDblClk(x, y, (wp & MK_CONTROL) != 0)) return 0;
        // Un menu rimasto aperto dopo il primo clic (voci a spunta): il secondo conta come un clic, al
        // rilascio. Senza, finirebbe alla voce della lista che il menu copre
        if (A.menu.open && menuInside(x, y)) { A.menu.pressed = A.menu.pressedDbl = true; return 0; }
        // Il primo clic era su una voce di menu: il secondo non va a ciò che c'è sotto, anche se la voce
        // ha aperto un altro menu più corto al suo posto ("Raggruppa per…") e il clic cade fuori
        if (nowMs() - g_menuClickAt < GetDoubleClickTime()) return 0;
        int chId = chromeHit(x, y);
        bool nav = chId >= CH_BACK && chId <= CH_UP;
        // ▯, profili, ☆ ˅ ◨ e ⚙ (in fondo alla barra o nella banda): il secondo clic non riapre né richiude.
        // Prima delle opzioni: su ⚙, appena aperte, sarebbe un clic fuori dal pannello e le richiuderebbe
        if ((chId != CH_NONE && !nav) || sidebarOptionsAt(x, y)) return 0;
        if (optionsMouseDown(x, y, true)) return 0; // nel pannello il secondo clic conta come un clic
        if (filterFieldPress(x, y, (wp & MK_SHIFT) != 0, true)) return 0; // casella del filtro: la parola
        if (nav) { if (!listRenameHolds()) chromeExec(chId); return 0; } // doppio clic rapido su ← → ↑: due passi
        if (cmpColAt(x, y) == CMC_HEAD) return 0; // intestazione di mezzo: il secondo clic non ordina di nuovo né riapre il filtro (come nelle altre colonne)
        if (paneEdgeDown(x, y, true)) return 0; // bordo tra due riquadri: i due lati uguali
        if (y >= A.tabY && y < A.tabY + A.tabH && A.tabHoldW > 0) { // × cliccate in fretta: sotto il mouse c'è già la × della scheda dopo
            bool closeHit, plusHit;
            int t = tabHit(x, y, &closeHit, &plusHit);
            if (t >= 0 && closeHit && !listRenameHolds()) tabClickClose(t); // l'ultima solo con un clic non in fretta
            return 0;
        }
        if (y >= A.tabY && y < A.pathY && x >= A.rowX0 && x < A.rowX1) return 0;
        if (x < A.sidebar.w && sideOffAt(x, y) >= 0) return 0; // il primo clic ha aperto il menu del glifo: il secondo non lo richiude
        if (int pe = panelEdgeAt(x, y); pe >= 0) { panelEdgeReset(pe); return 0; } // bordo di un pannello: larghezza (o altezza) predefinita
        int b = colBorderAt(x, y);
        if (b >= 0) { colFit(b); return 0; } // bordo tra due colonne: adatta al contenuto
        // Il primo clic ha aperto la destinazione di un collegamento: il secondo non apre la voce
        // che intanto è finita sotto il mouse (o il collegamento stesso, se la cartella è lenta)
        if (nowMs() - A.linkClickAt < GetDoubleClickTime()) { A.linkClickAt = -1e9; return 0; }
        // Intestazione di un gruppo: il primo clic l'ha già chiuso o aperto al rilascio, il secondo non
        // lo riapre né lo richiude (come ˅ della barra laterale: il doppio clic conta come un clic), né
        // apre la voce che intanto è finita sotto il mouse (chiudendo, in fondo la lista scorre)
        if (nowMs() - A.groupClickAt < GetDoubleClickTime()) { A.groupClickAt = -1e9; return 0; }
        if (groupHeadAt(x, y) >= 0) return 0;
        // Nell'anteprima: un file si apre; una cartella (o uno zip) in una nuova scheda in background
        // (navigate, dal PaneScope)
        if (previewTextDblClk(x, y)) return 0; // nel testo dell'anteprima: la parola
        const bool held = listRenameHolds(); // della lista, anche per le voci dell'anteprima
        PaneScope ps(pvPaneAt(x, y));
        int r = itemAt(x, y);
        // Il primo clic ha solo attivato il riquadro: apre la voce che ha cliccato, non quella che dopo uno spostamento
        // della lista sta ora sotto il mouse (anche se sotto non c'è più una voce); se non c'è più nella vista, niente
        const bool afterActivation = nowMs() - g_actClick.at < GetDoubleClickTime();
        g_actClick.at = -1e9;
        if (afterActivation) {
            if (wp & (MK_SHIFT | MK_CONTROL)) return 0;
            if (!A.cur || A.cur->id != g_actClick.listId || g_actClick.entry == UINT32_MAX) return 0;
            r = viewIndexOf((int)g_actClick.entry);
        }
        // Con la rinomina rimasta aperta una cartella non si apre; un file sì, la cartella resta quella
        if (r >= 0 && !(wp & (MK_SHIFT | MK_CONTROL)) && !(held && opensAsFolder(A.cur, A.cur->e[A.view[(size_t)r]]))) {
            // Il primo clic non l'ha selezionata (era solo attivazione): come un clic, la voce diventa la sola selezionata
            if (afterActivation || !isSel(A.view[(size_t)r])) moveCursorTo(r, false, false);
            A.sel = r;
            openSelected();
        }
        return 0;
    }
    case WM_XBUTTONDOWN:
        if (gestureBusy()) return TRUE; // Indietro e Avanti non cambiano cartella sotto la scheda in mano
        if (paneRenameHolds(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) return TRUE;
        if (!OP.open && !gotoIsOpen() && !A.menu.open && !statsAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) && !anyEdgeAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) && !windowButtonAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) paneClickActivate(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); // Indietro e Avanti del riquadro sotto il mouse
        historyCmd(GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? M_BACK : M_FWD);
        return TRUE;
    case WM_XBUTTONUP: // già eseguito alla pressione: niente WM_APPCOMMAND da DefWindowProc, si navigherebbe due volte
        return TRUE;
    case WM_APPCOMMAND: { // tasti del browser, gesti del touchpad, tasti laterali sopra la barra del titolo
        int c = GET_APPCOMMAND_LPARAM(lp);
        int id = c == APPCOMMAND_BROWSER_BACKWARD ? M_BACK : c == APPCOMMAND_BROWSER_FORWARD ? M_FWD
               : c == APPCOMMAND_BROWSER_REFRESH ? M_REFRESH : 0;
        if (!id) break; // volume, musica…: a Windows, anche con la scheda in mano
        if (gestureBusy()) return TRUE; // la cartella non cambia sotto la scheda in mano
        // Un tasto laterale sopra la barra del titolo arriva qui (DefWindowProc lo trasforma): come sulla
        // lista (WM_XBUTTONDOWN) vale per il riquadro sotto il mouse, non per quello attivo
        if (GET_DEVICE_LPARAM(lp) == FAPPCOMMAND_MOUSE && !OP.open && !gotoIsOpen() && !A.menu.open) {
            POINT c;
            GetCursorPos(&c);
            ScreenToClient(hwnd, &c);
            if (paneRenameHolds(c.x, c.y)) return TRUE; // sull'altro riquadro con la rinomina rimasta aperta: niente
            if (!statsAt(c.x, c.y) && !anyEdgeAt(c.x, c.y) && !windowButtonAt(c.x, c.y)) paneClickActivate(c.x, c.y);
        }
        PaneScope ps(id == M_REFRESH && previewHasKeys() ? pvPane() : nullptr); // Aggiorna come F5: con la tastiera nell'anteprima rilegge quella
        historyCmd(id);
        return TRUE;
    }
    case WM_CLOSE: {
        if (closeDeferred()) return 0; // operazioni sui file in corso: si chiude quando finiscono
        // Come DefWindowProc, ma misurata: la chiusura di una finestra costava 30–55 ms senza che
        // WM_DESTROY risultasse lento (da-sistemare, 3–4/12). Se lo è, il registro divide in parti
        // il totale, che uiWindowProc scrive già come "messaggio lento 0x0010"
        double t = nowMs();
        t_destroy = DestroyParts();
        DestroyWindow(hwnd);
        double all = nowMs() - t;
        if (all > ui::LOG_MSG) {
            const DestroyParts& p = t_destroy;
            hitchLog("chiusura: WM_DESTROY", 0, p.total);
            static const char* const kNames[] = { "chiusura: schede", "chiusura: appunti", "chiusura: dialoghi",
                                                  "chiusura: trascinamento", "chiusura: salvati e coda" };
            static_assert(sizeof(kNames) / sizeof(*kNames) == DestroyParts::N, "un nome per parte");
            for (int i = 0; i < DestroyParts::N; i++)
                if (p.ms[i] > ui::LOG_CLOSE_PART) hitchLog(kNames[i], 0, p.ms[i]);
            hitchLog("chiusura: resto di DestroyWindow", 0, all - p.total); // finestre figlie (swapchain), DWM
        }
        return 0;
    }
    case WM_ENDSESSION:
        // Windows si spegne o l'utente esce: dopo questo messaggio il processo può finire senza
        // WM_DESTROY. Le schede e i salvataggi in coda si scrivono adesso: nessuno sta aspettando
        if (wp) { InterlockedExchange(&WIN_LIVE->profClosing, 1); sessionEnd(); saveFlush(); logFlush(); }
        return 0;
    case WM_DESTROY: {
        DestroyParts& dp = t_destroy;
        double t0 = nowMs(), t = t0;
        auto part = [&](int i) { double n = nowMs(); dp.ms[i] = n - t; t = n; };
        // Per prima cosa: OleFlushClipboard, qui sotto, può servire i messaggi di altri processi, e
        // una cartella da fuori arrivata intanto finirebbe in una finestra che sparisce (findMainInstance)
        RemovePropW(hwnd, kInstanceProp);
#ifdef ZF_DEV
        devFrameStats(); // core/loop.cpp: i tempi dei frame di ogni finestra, anche l'ultima
#endif
        winsRemove(hwnd); // niente più messaggi dalle altre finestre; quelli già in coda li libera workDrain
        cmpWindowClosed(); // il conto delle finestre col confronto acceso (gli esiti ricordati)
        InterlockedExchange(&WIN_LIVE->profClosing, 1); // profili.txt: niente più messaggi a questa finestra
        InterlockedExchange(&WIN_LIVE->gone, 1);        // runSync: la rilettura del disco smette, nessuno aspetta l'esito
        // Le schede per il riavvio dopo un aggiornamento: il processo le scrive alla fine. Non quelle della finestra
        // del confronto: si chiude e non torna (DESIGN §10; una riga «finestra=» senza schede aprirebbe una finestra qualunque)
        if (!A.cmpWin) restartKeep();
        // Dopo un aggiornamento, chiusa prima di aver aperto le altre finestre: le apre adesso, o si
        // perderebbero (il file è già cancellato). Prima di winsClosingState: contano, il processo resta
        restartOpenRest();
        bool shownLast;
        bool last = winsClosingState(A.closePending, shownLast); // chiusa in attesa e ora finita: non conta più tra le nascoste, nello stesso conto
        winsLeft(); // dopo winsClosingState: la prenotazione di uscita (winsLeaveClaim) finisce con la chiusura
        if (A.closePending) sessionHidden(false); // A.closePending resta: lo guarda sessionLeave
        sessionLeave(last, shownLast); // schede.txt: lo scrive saveFlush (qui sotto l'ultima finestra, o a fine processo)
        part(0);
        // I dati messi negli appunti vivono in questo processo: prima di uscire vanno consegnati
        // a Windows, altrimenti un "Incolla" successivo riceve solo l'elenco dei file e perde
        // l'informazione copia/taglia.
        if (g_clipboardOwner) OleFlushClipboard();
        part(1);
        fdRelease();
        part(2);
        dropUnregister();
        if (KillTimer(hwnd, 22)) profilesTimerHandOff(); // tentativi di profili.txt: li continua un'altra finestra
        part(3);
        if (last && g_instanceMutex) { // l'ultima finestra del processo principale
            // Prima i file in coda (schede.txt, impostazioni…): liberato il mutex, un processo
            // principale nuovo può partire subito e leggerli, e senza questa scrittura troverebbe
            // quelli di prima. La finestra non c'è più e nessuno aspetta, come in saveFlush a fine
            // processo. Una volta per chiusura: il tempo va sempre nel registro.
            double ts = nowMs();
            saveFlush();
            hitchLog("chiusura: file salvati", 0, nowMs() - ts);
            CloseHandle(g_instanceMutex);
            g_instanceMutex = nullptr;
        }
        // I dati dei messaggi rimasti in coda (ZF_WORK): dopo saveFlush, che dura decine di ms, anche
        // quello arrivato intanto
        workDrain(hwnd, WM_APP_LISTING, WM_APP_LAST);
        PostQuitMessage(0);
        part(4);
        dp.total = t - t0;
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
