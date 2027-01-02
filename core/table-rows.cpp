// [z] — la tabella, le righe: selezione, cursore e scorrimento, gruppi nella geometria, passi da
// tastiera, fondo delle righe, cursore che scivola, intestazioni dei gruppi, barra del filtro. I dati
// (ordine, vista, filtri, gruppi) sono in core/table.h, le colonne in core/table-cols.cpp.
//
// Le righe della vista stanno su linee che scorrono lungo un asse (TableLines): una linea è una riga
// di perLine voci (in [z]t, e in Dettagli di [z]f, una voce sola) o, con across, una colonna di
// perLine voci, e la lista scorre in orizzontale (in [z]f Elenco). Una sola geometria per tutte le
// viste di [z]f, così l'app non ne ha due versioni.
//
// Con i gruppi (TableState::groups) ogni gruppo è un'intestazione e le sue linee: l'intestazione è
// una riga sopra le voci o, con across, la prima riga in alto (perLine ne tiene conto: lungo l'asse
// non prende spazio). Tra un gruppo e l'altro GROUP_GAP. Le coordinate "del contenuto" partono
// dall'inizio della lista, senza scorrimento.
//
// Con la mappa dei posti (TableState::slot, solo con una voce per linea e senza across: Dettagli) una
// riga può mancare: le linee sono i posti, non le voci, e un posto senza voce è una riga vuota. La
// geometria misura in posti (tableItemAlong, tableContentLen, tableGroupLines, tableItemsInSpan);
// tableSlotItem e tableSlotsInSpan servono a disegnare le righe vuote e al clic. Senza la mappa il
// posto di una voce è il suo indice e tutto resta com'era.

// La geometria di una lista a linee e quello che ci si disegna sopra. L'app la mette nella struttura
// della sua lista (in [z]f ListPane, che la eredita) e la rifà quando cambiano misure o vista (in [z]f
// layoutItems); across lo tiene giusto l'app a ogni chiamata, se la vista cambia prima delle misure
// (in [z]f lines())
struct TableLines {
    float listX = 0, listR = 0, listTop = 0, listH = 0; // la lista; listR con la barra di scorrimento
    int perLine = 1;                   // voci per linea
    float cellX = 0, cellW = 0, cellH = 0; // inizio delle voci in x, misura di una voce
    bool across = false;               // le linee sono colonne: la lista scorre in orizzontale
    float iconX = 0, nameX = 0;        // icona e nome nelle righe, dal disegno dell'app
    float nameEndInset = 0;            // con across: quanto prima della fine della colonna finisce il nome di una voce. L'app la
                                       // mette a ogni layout (in [z]f layoutItems) e la usa anche per il nome nella colonna (in [z]f
                                       // listParts): l'intestazione di un gruppo finisce dove finisce il nome, senza rifare il conto.
                                       // Non messa vale 0: l'intestazione arriva al bordo della colonna
    int hover = -1;                    // voce sotto il mouse (indice nella vista)
    HoverFade rowFade;
    float cursorX = 0, cursorY = 0;    // cursore che scivola tra le voci (coordinate del contenuto)
    const void* cursorFor = nullptr;   // la lista del cursore: con una lista nuova salta, non scivola
    // Il cursore della barra di scorrimento preso col mouse: dove lo si è preso (dal suo inizio, lungo
    // l'asse) e lo scorrimento di prima, per Esc (tableScrollBarDown)
    bool thumbDrag = false;
    float thumbGrab = 0, thumbFrom = 0;
};

// Il campo del filtro per testo nella barra in fondo alla lista: posizione, larghezza che ci sta,
// larghezza voluta (dal layout), × per vuotarlo con il suo hover; fltY e fltH, la barra all'ultimo
// disegno, per sapere cosa c'è sotto il mouse (un'app che smette di disegnarla mette fltW a 0 e toglie
// il fuoco, tableFilterBlur); fltTextX, dove comincia il testo all'ultimo disegno.
// La casella (fltField) ha la tastiera solo dopo un clic (fltFocus, DESIGN comune §7); il filtro applicato
// resta TableState::filter, che l'app legge, scrive e cambia con la scheda: la casella lo segue
// (tableFilterSync). fltDrag: si sta selezionando col mouse. fltPaste: un Ctrl+V chiesto da qui aspetta il
// testo, che vale solo se intanto la tastiera non è andata via e l'app non ha cambiato il filtro. fltOne e
// fltMany: la parola del conteggio, che l'app cambia se le sue voci non sono "elementi"
struct TableFilterBar {
    float fltX = 0, fltY = 0, fltH = 0, fltW = 0, fltWant = 0, fltClearW = 0, fltTextX = 0;
    bool fltClearHover = false, fltClearFits = false; // fits: il campo ha posto per la ×, anche col filtro vuoto
    HoverFade fltFade;
    TextField fltField;
    bool fltFocus = false, fltDrag = false, fltPaste = false;
    const wchar_t* fltOne = L"elemento";
    const wchar_t* fltMany = L"elementi";
};

// --- selezione ------------------------------------------------------------------------------------
// selFlags è per indice di riga: resiste a ordinamento, filtro e ricariche; sel e gli intervalli sono
// indici nella vista, anchor è una riga
static inline bool tableIsSel(const TableState& st, uint32_t row) { return row < st.selFlags.size() && st.selFlags[row]; }
static void tableSelReset(TableState& st, size_t rows) { st.selFlags.assign(rows, 0); st.anchor = -1; }
static void tableSelClear(TableState& st) { std::fill(st.selFlags.begin(), st.selFlags.end(), (uint8_t)0); }
// L'indice nella vista della riga row, -1 se non c'è
static int tableViewIndexOf(const TableState& st, int row) {
    if (row < 0) return -1;
    for (int i = 0; i < (int)st.view.size(); i++) if ((int)st.view[i] == row) return i;
    return -1;
}
static void tableSelOnly(TableState& st, int vi) {
    tableSelClear(st);
    if (vi >= 0 && vi < (int)st.view.size()) { st.selFlags[st.view[vi]] = 1; st.anchor = (int)st.view[vi]; }
}
// Seleziona le voci da a a b, indici nella vista, inclusi, in un verso o nell'altro
static void tableSelRange(TableState& st, int a, int b) {
    if (a > b) std::swap(a, b);
    a = std::max(a, 0);
    b = std::min(b, (int)st.view.size() - 1);
    for (int i = a; i <= b; i++) st.selFlags[st.view[i]] = 1;
}
// Le righe selezionate che si vedono, nell'ordine della vista: fn(riga) per ognuna, e quante sono
template <class Fn> static int tableSelEach(const TableState& st, Fn fn) {
    int n = 0;
    for (uint32_t row : st.view)
        if (st.selFlags[row]) { n++; fn(row); }
    return n;
}
static int tableSelCount(const TableState& st) { return tableSelEach(st, [](uint32_t) {}); }
// Toglie dalla selezione ciò che il filtro nasconde: le operazioni future agiscono solo su ciò che si vede
static void tableSelKeepVisible(TableState& st) {
    std::vector<uint8_t> vis(st.selFlags.size(), 0);
    for (uint32_t row : st.view) vis[row] = st.selFlags[row];
    st.selFlags.swap(vis);
}

// --- geometria a linee e gruppi -------------------------------------------------------------------
// Dove finiscono le voci: senza across a sinistra della barra di scorrimento verticale; con across la
// barra è in fondo, orizzontale
static float tableItemsRight(const TableLines& ln) { return ln.across ? ln.listR : ln.listR - UI.sbW; }
// Lunghezza di una linea e spazio visibile lungo l'asse
static float tableLineLen(const TableLines& ln) { return ln.across ? ln.cellW : ln.cellH; }
static float tableViewLen(const TableLines& ln) {
    return ln.across ? tableItemsRight(ln) - ln.listX - (ln.cellX - ln.listX) * 2 : ln.listH;
}
// L'intestazione di un gruppo lungo l'asse: una riga, o niente con across (sta in alto)
static float tableGroupHeadLen(const TableLines& ln) { return ln.across ? 0 : UI.rowH; }
// La mappa dei posti conta: c'è (slots > 0), la lista ha una voce per linea, senza across, ed è coerente
// con la vista (stessa lunghezza, l'ultima voce dentro i posti) e coi gruppi (il primo comincia a 0,
// l'ultimo finisce dove finiscono i posti; il resto lo garantisce chi la rifà: gruppi contigui, i chiusi
// senza posti, ogni voce nei posti del suo gruppo). Una mappa
// incoerente (la vista o i gruppi rifatti prima di lei: l'app la rifà insieme) o fuori da Dettagli
// (Elenco, Icone, [z]t, confronto spento) non si legge: i posti sono gli indici e la geometria è quella
// di sempre, per tutte le funzioni, anche quelle dei gruppi: una sola decisione, qui
static bool tableSlotted(const TableState& st, const TableLines& ln) {
    if (st.slots == 0 || ln.perLine != 1 || ln.across || st.slot.size() != st.view.size()) return false;
    if (!st.slot.empty() && st.slot.back() >= st.slots) return false; // l'ultima voce sta oltre i posti
    return st.groups.empty() || (st.groups.front().slot0 == 0 && st.groups.back().slot0 + st.groups.back().slots == st.slots);
}
// Il posto della voce vi (con la mappa coerente: vi sta nella vista; altrimenti, per non leggere fuori
// dal vettore, l'indice)
static int tableSlotOf(const TableState& st, int vi) { return (unsigned)vi < st.slot.size() ? (int)st.slot[vi] : vi; }
// Le linee di un gruppo: i suoi posti con la mappa (chiuso: nessuna, come senza), altrimenti le voci
static int tableGroupLines(const TableState& st, const TableLines& ln, const Group& g) {
    if (tableSlotted(st, ln)) return g.closed ? 0 : (int)g.slots;
    return (g.n + ln.perLine - 1) / ln.perLine;
}
// Lunghezza di un gruppo lungo l'asse: con across almeno una colonna, che porta l'intestazione
static float tableGroupLen(const TableState& st, const TableLines& ln, const Group& g) {
    int lines = tableGroupLines(st, ln, g);
    if (ln.across) lines = std::max(lines, 1);
    return tableGroupHeadLen(ln) + (float)lines * tableLineLen(ln);
}
// Dove comincia ogni gruppo (Group::at): dopo ogni cambio di geometria, di gruppi o della mappa dei posti
// (le linee di un gruppo sono i suoi posti)
static void tableGroupsPlace(TableState& st, const TableLines& ln) {
    float at = 0;
    for (size_t i = 0; i < st.groups.size(); i++) {
        if (i) at += px(ui::GROUP_GAP);
        st.groups[i].at = at;
        at += tableGroupLen(st, ln, st.groups[i]);
    }
}
// L'ultimo gruppo la cui chiave (key(gruppo)) non supera v, 0 se v è prima di tutti: la ricerca dei tre
// punti sotto. Le chiavi sono crescenti; i gruppi che non occupano niente (chiusi) hanno la chiave del
// gruppo dopo e stanno prima di lui
template <class K, class Key> static int tableGroupLast(const TableState& st, K v, Key key) {
    auto it = std::upper_bound(st.groups.begin(), st.groups.end(), v, [&key](K x, const Group& g) { return x < key(g); });
    return std::max(0, (int)(it - st.groups.begin()) - 1);
}
// Il gruppo della voce vi (che è nella vista, quindi in un gruppo aperto): l'ultimo che comincia prima
static int tableGroupOf(const TableState& st, int vi) { return tableGroupLast(st, vi, [](const Group& g) { return g.first; }); }
// L'ultimo gruppo che comincia prima della posizione a lungo l'asse (contenuto), o a a: nello spazio
// tra due gruppi quello prima; 0 se a è prima del primo. Solo con i gruppi
static int tableGroupAtLen(const TableState& st, float a) { return tableGroupLast(st, a, [](const Group& g) { return g.at; }); }
// Il gruppo che ha il posto slot (assoluto). Solo con la mappa e i gruppi
static int tableGroupOfSlot(const TableState& st, int slot) { return tableGroupLast(st, slot, [](const Group& g) { return (int)g.slot0; }); }
static float tableContentLen(const TableState& st, const TableLines& ln) {
    if (!st.groups.empty()) return st.groups.back().at + tableGroupLen(st, ln, st.groups.back());
    if (tableSlotted(st, ln)) return (float)st.slots * tableLineLen(ln);
    return (float)((st.view.size() + ln.perLine - 1) / ln.perLine) * tableLineLen(ln);
}
// Inizio lungo l'asse della linea della voce vi (contenuto): con la mappa le linee sono i posti, contati
// dall'inizio della lista o, nei gruppi, dal primo posto del gruppo (le righe vuote contano)
static float tableItemAlong(const TableState& st, const TableLines& ln, int vi) {
    bool slotted = tableSlotted(st, ln);
    if (st.groups.empty()) return (float)(slotted ? tableSlotOf(st, vi) : vi / ln.perLine) * tableLineLen(ln);
    const Group& g = st.groups[tableGroupOf(st, vi)];
    int line = slotted ? tableSlotOf(st, vi) - (int)g.slot0 : (vi - g.first) / ln.perLine;
    return g.at + tableGroupHeadLen(ln) + (float)line * tableLineLen(ln);
}
// La voce vi è nella prima linea del suo gruppo: scorrendo fin lì si mostra anche l'intestazione. Con la
// mappa la prima linea è il primo posto: una voce che ha righe vuote sopra si mostra da sé
static float tableItemAlongWithHead(const TableState& st, const TableLines& ln, int vi) {
    if (st.groups.empty()) return tableItemAlong(st, ln, vi);
    const Group& g = st.groups[tableGroupOf(st, vi)];
    bool first = tableSlotted(st, ln) ? tableSlotOf(st, vi) == (int)g.slot0 : vi - g.first < ln.perLine;
    return first ? g.at : tableItemAlong(st, ln, vi);
}
// Inizio lungo l'asse della riga del posto slot, vuota o no (contenuto): per disegnare le righe vuote.
// Senza mappa il posto è l'indice della voce
[[maybe_unused]] static float tableSlotAlong(const TableState& st, const TableLines& ln, int slot) {
    if (!tableSlotted(st, ln)) return tableItemAlong(st, ln, slot);
    if (st.groups.empty()) return (float)slot * tableLineLen(ln);
    const Group& g = st.groups[tableGroupOfSlot(st, slot)];
    return g.at + tableGroupHeadLen(ln) + (float)(slot - (int)g.slot0) * tableLineLen(ln);
}

// --- scorrimento e cursore ------------------------------------------------------------------------
static float tableMaxScroll(const TableState& st, const TableLines& ln) {
    return std::max(0.0f, tableContentLen(st, ln) - tableViewLen(ln));
}
static void tableClampScroll(TableState& st, const TableLines& ln) {
    float m = tableMaxScroll(st, ln);
    st.scrollTarget = std::min(std::max(st.scrollTarget, 0.0f), m);
    st.scrollY = std::min(std::max(st.scrollY, 0.0f), m);
}
// Di quanto lo scorrimento sposta le voci (pixel interi): in y, con across in x
static void tableScrollOffset(const TableState& st, const TableLines& ln, float& ox, float& oy) {
    float s = floorf(st.scrollY);
    ox = ln.across ? s : 0;
    oy = ln.across ? 0 : s;
}

// --- barra di scorrimento -------------------------------------------------------------------------
// Verticale a destra della lista, larga UI.sbW; con across orizzontale in fondo alla lista, sotto le
// voci (lì la barra a destra non c'è). La traccia va da tableTrackStart per tableTrackLen lungo l'asse
static float tableTrackStart(const TableLines& ln) { return ln.across ? ln.listX : ln.listTop; }
static float tableTrackLen(const TableLines& ln) { return ln.across ? tableItemsRight(ln) - ln.listX : ln.listH; }
// Il punto (x, y) è sulla barra, con o senza cursore
static bool tableScrollBarAt(const TableLines& ln, int x, int y) {
    if (ln.across) return y >= ln.listTop + ln.listH - UI.sbW && y < ln.listTop + ln.listH && x >= ln.listX && x < tableItemsRight(ln);
    return x >= ln.listR - UI.sbW && x < ln.listR && y >= ln.listTop && y < ln.listTop + ln.listH;
}
// Il cursore (panelThumb): inizio (nella finestra) e lunghezza lungo l'asse, almeno THUMB_MIN; false
// se non c'è niente da scorrere, o se la traccia non è più lunga del cursore (lista bassissima: il
// cursore non avrebbe dove muoversi)
static bool tableThumb(const TableState& st, const TableLines& ln, float& t0, float& tl) {
    float vl = tableViewLen(ln), track = tableTrackLen(ln);
    if (vl <= 0 || !panelThumb(track, st.scrollY, vl, tableContentLen(st, ln), t0, tl) || tl >= track) return false;
    t0 += tableTrackStart(ln);
    return true;
}
// Solo il cursore, a pillola, con GAP_XS di margine nella barra (DESIGN, "Barra di scorrimento")
static void tableScrollBarDraw(const TableState& st, const TableLines& ln) {
    float t0, tl;
    if (!tableThumb(st, ln, t0, tl)) return;
    float pad = px(ui::GAP_XS), th = UI.sbW - pad * 2;
    if (ln.across) rrect(t0, ln.listTop + ln.listH - UI.sbW + pad, tl, th, th * 0.5f, C_SCROLL);
    else rrect(tableItemsRight(ln) + pad, t0, th, tl, th * 0.5f, C_SCROLL);
}
// Il cursore segue il mouse da dove lo si è preso
static void tableScrollBarMove(TableState& st, TableLines& ln, int x, int y) {
    float t0, tl;
    if (!ln.thumbDrag || !tableThumb(st, ln, t0, tl)) return;
    float t = ((ln.across ? x : y) - tableTrackStart(ln) - ln.thumbGrab) / (tableTrackLen(ln) - tl);
    st.scrollY = st.scrollTarget = t * tableMaxScroll(st, ln);
    tableClampScroll(st, ln);
    UI.dirty = true;
}
// Pressione del tasto sinistro: true se è sulla barra (il clic è suo, anche senza niente da
// scorrere). Sul cursore lo prende; sulla traccia lo porta sotto il mouse, centrato, e lo prende:
// con un clic si arriva in un punto qualsiasi e si continua a trascinare. Il mouse resta della
// finestra (SetCapture) fino a tableScrollBarEnd
static bool tableScrollBarDown(TableState& st, TableLines& ln, int x, int y) {
    if (!tableScrollBarAt(ln, x, y)) return false;
    float t0, tl;
    if (!tableThumb(st, ln, t0, tl)) return true;
    float m = (float)(ln.across ? x : y);
    ln.thumbFrom = st.scrollY;
    if (m < t0 || m >= t0 + tl) { // sulla traccia: il cursore salta lì
        float t = (m - tableTrackStart(ln) - tl * 0.5f) / (tableTrackLen(ln) - tl);
        st.scrollY = st.scrollTarget = t * tableMaxScroll(st, ln);
        tableClampScroll(st, ln);
        tableThumb(st, ln, t0, tl);
    }
    ln.thumbDrag = true;
    ln.thumbGrab = m - t0;
    SetCapture(UI.hwnd);
    UI.dirty = true;
    return true;
}
// Fine del trascinamento: keep tiene lo scorrimento, altrimenti (Esc) torna a quello di prima della
// pressione. Anche quando un'altra finestra prende il mouse (WM_CAPTURECHANGED, Alt+Tab): senza, lo
// scorrimento seguirebbe il mouse col tasto già lasciato. true se c'era un trascinamento
static bool tableScrollBarEnd(TableState& st, TableLines& ln, bool keep) {
    if (!ln.thumbDrag) return false;
    ln.thumbDrag = false; // prima di ReleaseCapture, che manda WM_CAPTURECHANGED: l'app torna qui e non trova niente
    if (!keep) {
        st.scrollY = st.scrollTarget = ln.thumbFrom;
        tableClampScroll(st, ln);
    }
    if (GetCapture() == UI.hwnd) ReleaseCapture();
    UI.dirty = true;
    return true;
}
// Intestazione di gruppo sotto il punto (coordinate della finestra): l'indice in groups, -1 se nessuna
static int tableGroupHeadAt(const TableState& st, const TableLines& ln, int x, int y) {
    if (st.groups.empty() || y < ln.listTop || y >= ln.listTop + ln.listH || x < ln.listX || x >= tableItemsRight(ln)) return -1;
    float ox, oy;
    tableScrollOffset(st, ln, ox, oy);
    float cx = x + ox - ln.cellX, cy = y - ln.listTop + oy;
    if (ln.across) { // la riga in alto, larga quanto le colonne del gruppo
        // cy, come per le voci sotto: intestazioni e voci si prendono con le stesse coordinate (lo
        // spostamento dell'entrata di una lista nuova, per un istante, non lo conta nessuna delle due)
        if (cy < 0 || cy >= UI.rowH) return -1;
        int g = tableGroupAtLen(st, cx);
        return cx >= st.groups[g].at && cx < st.groups[g].at + tableGroupLen(st, ln, st.groups[g]) ? g : -1;
    }
    int g = tableGroupAtLen(st, cy);
    return cy >= st.groups[g].at && cy < st.groups[g].at + tableGroupHeadLen(ln) ? g : -1;
}
// I posti, anche vuoti, che stanno anche in parte tra a0 e a1 lungo l'asse (contenuto), da s0 a s1
// escluso (posti assoluti). Solo con la mappa (tableSlotted): i posti sono le linee, e le linee fuori
// da un gruppo (intestazione, spazio tra due gruppi) non ne hanno
static void tableSpanSlots(const TableState& st, const TableLines& ln, float a0, float a1, int& s0, int& s1) {
    float len = tableLineLen(ln);
    if (len <= 0) { s0 = s1 = 0; return; }
    if (st.groups.empty()) {
        s0 = std::min((int)st.slots, std::max(0, (int)(a0 / len)));
        s1 = std::min((int)st.slots, (int)(a1 / len) + 1);
    } else {
        // Il posto del gruppo g a lungo l'asse a (add: 0 il primo posto che sta in a, 1 quello dopo l'ultimo)
        float head = tableGroupHeadLen(ln);
        auto slotAt = [&](const Group& g, float a, int add) {
            int line = (int)floorf((a - g.at - head) / len) + add;
            return (int)g.slot0 + std::min(tableGroupLines(st, ln, g), std::max(0, line));
        };
        s0 = slotAt(st.groups[tableGroupAtLen(st, a0)], a0, 0);
        s1 = slotAt(st.groups[tableGroupAtLen(st, a1)], a1, 1);
    }
    s1 = std::max(s0, s1);
}
// L'indice nella vista della prima voce che ha il posto slot o uno dopo (la mappa è crescente)
static int tableSlotLower(const TableState& st, int slot) {
    return (int)(std::lower_bound(st.slot.begin(), st.slot.end(), (uint32_t)std::max(slot, 0)) - st.slot.begin());
}
// Le voci che stanno, anche in parte, tra a0 e a1 lungo l'asse (contenuto): da first a last escluso
static void tableItemsInSpan(const TableState& st, const TableLines& ln, float a0, float a1, int& first, int& last) {
    if (tableSlotted(st, ln)) { // le righe vuote non sono voci: restano le voci vere dei posti tra a0 e a1
        int s0, s1;
        tableSpanSlots(st, ln, a0, a1, s0, s1);
        first = tableSlotLower(st, s0);
        last = std::max(first, tableSlotLower(st, s1));
        return;
    }
    float len = tableLineLen(ln);
    int n = (int)st.view.size(), pl = ln.perLine;
    if (st.groups.empty() || len <= 0) {
        first = len > 0 ? std::min(n, std::max(0, (int)(a0 / len)) * pl) : 0;
        last = len > 0 ? std::min(n, ((int)(a1 / len) + 1) * pl) : 0;
        return;
    }
    // Le linee del gruppo g tra a0 e a1, contate dall'inizio delle sue voci
    float head = tableGroupHeadLen(ln);
    auto line = [&](const Group& g, float a) { return (int)floorf((a - g.at - head) / len); };
    const Group& g0 = st.groups[tableGroupAtLen(st, a0)];
    const Group& g1 = st.groups[tableGroupAtLen(st, a1)];
    first = g0.first + std::min(g0.n, std::max(0, line(g0, a0)) * pl);
    last = g1.first + std::min(g1.n, std::max(0, line(g1, a1) + 1) * pl);
    last = std::max(first, last);
}
// La voce vera del posto slot (assoluto, anche con i gruppi), -1 se il posto è una riga vuota o non c'è.
// Una ricerca binaria, per il clic e per ogni riga vuota che si disegna. Senza mappa (o con la lista che
// la ignora: tableSlotted) il posto è l'indice
[[maybe_unused]] static int tableSlotItem(const TableState& st, const TableLines& ln, int slot) {
    if (slot < 0) return -1;
    if (!tableSlotted(st, ln)) return slot < (int)st.view.size() ? slot : -1;
    int vi = tableSlotLower(st, slot);
    return vi < (int)st.slot.size() && (int)st.slot[vi] == slot ? vi : -1;
}
// La voce più vicina al posto slot, pieno o vuoto, -1 con la lista vuota: per portare il cursore da una
// lista all'altra allineata (in [z]f il confronto al cambio di riquadro). A pari distanza la successiva,
// tranne quando nel gruppo del posto sta solo la precedente (oltre l'intestazione è un'altra cosa). Senza
// mappa il posto è l'indice della voce, stretto tra la prima e l'ultima
[[maybe_unused]] static int tableSlotNearest(const TableState& st, const TableLines& ln, int slot) {
    const int n = (int)st.view.size();
    if (n == 0) return -1;
    if (!tableSlotted(st, ln)) return std::max(0, std::min(slot, n - 1));
    const int next = tableSlotLower(st, slot); // la prima voce con il posto slot o uno dopo
    const int prev = next - 1;
    if (next < n && (int)st.slot[next] == slot) return next;
    if (prev < 0) return next;
    if (next >= n) return prev;
    const int dn = (int)st.slot[next] - slot, dp = slot - (int)st.slot[prev];
    if (dn != dp) return dn < dp ? next : prev;
    if (st.groups.empty()) return next;
    // Il gruppo del posto: l'ultimo che comincia prima (quelli chiusi, senza posti, stanno prima di lui).
    // Fuori dai posti del gruppo (non dovrebbe capitare tra due voci) non c'è niente da preferire
    const Group& g = st.groups[tableGroupOfSlot(st, slot)];
    if (slot < (int)g.slot0 || slot >= (int)(g.slot0 + g.slots)) return next;
    auto here = [&](int v) { return v >= g.first && v < g.first + g.n; };
    return here(prev) && !here(next) ? prev : next;
}
// I posti, anche vuoti, che stanno anche in parte tra a0 e a1 lungo l'asse (contenuto): da first a last
// escluso, assoluti. Per disegnare le righe vuote e per il clic; con tableSlotItem si sa quali hanno una
// voce, con tableSlotAlong dove stanno. Senza mappa sono le voci di tableItemsInSpan
[[maybe_unused]] static void tableSlotsInSpan(const TableState& st, const TableLines& ln, float a0, float a1, int& first, int& last) {
    if (tableSlotted(st, ln)) tableSpanSlots(st, ln, a0, a1, first, last);
    else tableItemsInSpan(st, ln, a0, a1, first, last);
}
// Prima voce visibile (per tenerla in vista quando cambia la geometria)
static int tableFirstVisible(const TableState& st, const TableLines& ln) {
    int first, last;
    tableItemsInSpan(st, ln, st.scrollY, st.scrollY, first, last);
    return std::min(first, std::max(0, (int)st.view.size() - 1));
}
static void tableScrollToItem(TableState& st, const TableLines& ln, int vi) {
    st.scrollY = st.scrollTarget = vi >= 0 && vi < (int)st.view.size() ? tableItemAlongWithHead(st, ln, vi) : 0;
}
// Il cursore, con lo scorrimento s, si vede tutto (whole) o almeno in parte
static bool tableCursorInView(const TableState& st, const TableLines& ln, float s, bool whole) {
    if (st.sel < 0 || st.sel >= (int)st.view.size() || ln.perLine < 1) return false;
    float len = tableLineLen(ln), view = tableViewLen(ln), top = tableItemAlong(st, ln, st.sel);
    if (len <= 0 || view <= 0) return false;
    return whole ? top >= s && top + len <= s + view : top < s + view && top + len > s;
}
// Scorre quanto basta perché il cursore si veda: da tastiera, senza animazione (deve sembrare immediato)
static void tableEnsureVisible(TableState& st, const TableLines& ln) {
    if (st.view.empty()) return;
    float top = tableItemAlong(st, ln, st.sel), len = tableLineLen(ln), view = tableViewLen(ln);
    float s = st.scrollTarget;
    // Una voce più alta della lista che l'app vuole vedere dal fondo (in [z]f la rinomina in Icone
    // grandi in una lista bassa: la casella è sotto la miniatura) non si vede mai tutta: si mostra il
    // fondo, non la cima. Anche a ogni cambio di geometria, non solo quando comincia
    if (len > view && st.sel >= 0 && st.sel < (int)st.view.size() && appRowShowEnd(st.view[st.sel])) {
        st.scrollTarget = st.scrollY = top + len - view;
        tableClampScroll(st, ln);
        return;
    }
    // La prima voce della vista porta fino all'inizio e l'ultima fino alla fine del contenuto: con
    // Home e Fine si vedono anche le intestazioni dei gruppi chiusi in cima e in fondo, che nessuna
    // voce porterebbe in vista. Senza gruppi sono le stesse posizioni della voce
    bool first = st.sel == 0, last = st.sel == (int)st.view.size() - 1;
    float head = first ? 0 : tableItemAlongWithHead(st, ln, st.sel), end = last ? tableContentLen(st, ln) : top + len;
    if (top < s || (first && s > 0)) s = std::min(top, std::max(head, top + len - view)); // salendo, anche l'intestazione del gruppo se ci sta
    else if (end > s + view) s = std::max(top + len - view, std::min(top, end - view)); // la voce resta in vista
    st.scrollTarget = st.scrollY = s;
    tableClampScroll(st, ln);
}

// --- tastiera -------------------------------------------------------------------------------------
// La voce nella linea accanto a quella di vi (dir -1 prima, 1 dopo), nella stessa posizione o
// nell'ultima della linea se è più corta. Con i gruppi si passa al gruppo aperto accanto, saltando le
// intestazioni (DESIGN, "La tabella"). -1 se vi è nella prima o nell'ultima linea. Con la mappa dei posti
// conta voci vere (indici della vista), quindi le righe vuote si saltano da sole
static int tableLineStep(const TableState& st, const TableLines& ln, int vi, int dir) {
    int n = (int)st.view.size(), pl = ln.perLine;
    if (vi < 0 || vi >= n) return -1;
    int gi = -1, first = 0, cnt = n;
    if (!st.groups.empty()) {
        gi = tableGroupOf(st, vi);
        first = st.groups[gi].first;
        cnt = st.groups[gi].n;
    }
    int k = (vi - first) % pl, line = (vi - first) / pl + dir;
    if (line < 0 || line > (cnt - 1) / pl) { // fuori dal gruppo: il primo aperto in quella direzione
        if (gi < 0) return -1;
        do gi += dir; while (gi >= 0 && gi < (int)st.groups.size() && st.groups[gi].n == 0);
        if (gi < 0 || gi >= (int)st.groups.size()) return -1;
        first = st.groups[gi].first;
        cnt = st.groups[gi].n;
        line = dir > 0 ? 0 : (cnt - 1) / pl;
    }
    return first + std::min(line * pl + k, cnt - 1);
}
// PagSu, PagGiù (dir -1, 1): le linee che stanno in dist lungo l'asse, contando intestazioni e spazi
// tra i gruppi (almeno una); dalla prima o dall'ultima linea, la prima o l'ultima voce
static int tablePageStep(const TableState& st, const TableLines& ln, int vi, int dir, float dist) {
    if (st.view.empty()) return 0;
    float a0 = tableItemAlong(st, ln, vi);
    int t = vi;
    for (;;) {
        int u = tableLineStep(st, ln, t, dir);
        if (u < 0) return dir > 0 ? (int)st.view.size() - 1 : 0;
        if (t != vi && fabsf(tableItemAlong(st, ln, u) - a0) > dist + 0.5f) return t; // mezzo pixel: gli arrotondamenti dei prodotti
        t = u;
    }
}

// --- disegno --------------------------------------------------------------------------------------
// Fondo di una voce (finestra): selezione e hover arrotondati R_S, come le liste di Windows 11
static void tableItemBgDraw(const TableState& st, const TableLines& ln, int vi, float x, float y, float w, float h) {
    float ha = hoverAlpha(ln.rowFade, vi), r = px(ui::R_S);
    if (tableIsSel(st, st.view[vi])) {
        rrect(x, y, w, h, r, C_SEL);
        if (ha > 0) rrect(x, y, w, h, r, fadeA(C_SEL_HOVER, ha));
    } else if (ha > 0) {
        rrect(x, y, w, h, r, fadeA(C_HOVER, ha));
    }
}

// Il cursore da tastiera: una pillola a sinistra della voce, e il contorno se la voce non è
// selezionata (come l'indicatore di Windows 11). keys: la lista ha la tastiera (senza, il cursore non
// si vede, e quando torna compare dov'è senza scivolare). c: il fondo della voce del cursore (contenuto),
// list: la lista che si mostra. Scivola tra le voci; con una lista nuova o un salto lungo si sposta e basta
static void tableCursorDraw(const TableState& st, TableLines& ln, bool keys, Box c, const void* list, float ox, float oy, double dt) {
    if (!keys) { ln.cursorFor = nullptr; return; }
    if (st.sel < 0 || st.sel >= (int)st.view.size()) return;
    if (ln.cursorFor != list || fabsf(c.y - ln.cursorY) > ln.listH * ui::CURSOR_JUMP || fabsf(c.x - ln.cursorX) > (ln.listR - ln.listX) * ui::CURSOR_JUMP) {
        ln.cursorX = c.x;
        ln.cursorY = c.y;
        ln.cursorFor = list;
    } else {
        ln.cursorX = approach(ln.cursorX, c.x, dt, ui::TAU_CURSOR, 0.5f);
        ln.cursorY = approach(ln.cursorY, c.y, dt, ui::TAU_CURSOR, 0.5f);
    }
    float x = floorf(ln.cursorX - ox), y = floorf(ln.listTop + ln.cursorY - oy);
    const float t = 1.0f; // il contorno è di 1 px anche ad alta risoluzione (DESIGN §3); l'interruttore è l'eccezione
    float pw = px(ui::PILL_W), ph = floorf(c.h * 0.5f);
    rrect(x, y + floorf((c.h - ph) * 0.5f), pw, ph, pw * 0.5f, C_SEL_EDGE);
    if (!tableIsSel(st, st.view[st.sel])) rrect(x, y, c.w, c.h, px(ui::R_S), C_SEL_EDGE, t);
}

// Intestazioni dei gruppi visibili (s0: inizio dello scorrimento lungo l'asse; ox, oy: di quanto si
// spostano le voci). Come il titolo di una sezione di un pannello: freccia ˅ o › nella colonna delle
// icone, il valore nella colonna dei nomi (label(gruppo), dall'app), poi " · " e le voci del gruppo;
// quella sotto il mouse (hot, -1 nessuna) con nome in C_TEXT e freccia in C_DIM, senza fondo. Una
// riga sopra le voci; con across la prima riga in alto, larga quanto le colonne del gruppo
template <class L>
static void tableGroupHeadsDraw(const TableState& st, const TableLines& ln, float s0, float ox, float oy, int hot, L label) {
    if (st.groups.empty()) return;
    float rh = UI.rowH, textOff = floorf((rh - F.lineH) * 0.5f), iconS = (float)I.size, s1 = s0 + tableViewLen(ln);
    for (int i = tableGroupAtLen(st, s0); i < (int)st.groups.size() && st.groups[i].at < s1; i++) {
        const Group& g = st.groups[i];
        float dx = 0, y = ln.listTop + g.at - oy, end = tableItemsRight(ln) - UI.padX;
        if (ln.across) {
            dx = g.at - ox;
            y = ln.listTop - oy; // lungo y con across oy è solo l'entrata della lista: scende con le voci
            end = ln.cellX + g.at + tableGroupLen(st, ln, g) - ox - ln.nameEndInset; // come il nome in una colonna
        }
        if (y + rh <= ln.listTop || y >= ln.listTop + ln.listH) continue;
        bool on = i == hot;
        drawFoldArrow(ln.iconX + dx, y, iconS, rh, !g.closed, on);
        std::wstring name = label(g), count = L" \x00B7 " + withThousands((uint64_t)g.total);
        float x = drawFoldName(ln.nameX + dx, y + textOff, name.c_str(), (int)name.size(), on, end);
        drawText(x, y + textOff, count, C_DIM, end);
    }
}

// --- barra del filtro -----------------------------------------------------------------------------
// Il campo del filtro all'inizio della barra in fondo, allineato alla lista. Questa è la larghezza
// voluta: quella mostrata (fltW) la decide il disegno, che con la lista stretta la cede a contatori e vista
static void tableFilterBarPlace(TableFilterBar& b, const TableLines& ln) {
    b.fltX = ln.listX + px(ui::GAP_S);
    b.fltWant = floorf(std::min(px(ui::FILTER_W), (ln.listR - ln.listX) * ui::FILTER_MAX));
}
static bool tableFilterDragEnd(TableFilterBar& b);
// Il filtro è un altro anche se il testo è lo stesso e la casella ha ancora la tastiera (cambio di scheda,
// di riquadro, di parte o di cartella), o la casella l'ha persa: ciò che aspettava dagli appunti, un Ctrl+V
// o l'esito di un Ctrl+X, era per quello di prima. L'app lo chiama dove cambia il filtro di cui la casella
// è la voce (in [z]f onListing e il cambio di riquadro) al posto di scrivere fltPaste a mano; il testo
// diverso lo vede da sé tableFilterSync
[[maybe_unused]] static void tableFilterForget(TableFilterBar& b) {
    b.fltPaste = false;
    b.fltField.cutGen = 0;
}
// Toglie la tastiera alla casella, col filtro com'è
static void tableFilterBlur(TableFilterBar& b) {
    if (!b.fltFocus) return;
    b.fltFocus = false;
    tableFilterForget(b);
    tableFilterDragEnd(b);
    UI.dirty = true;
}
// Se l'app ha cambiato il filtro (scheda, navigazione, "incolla" nella lista) la casella lo segue, col
// cursore in fondo
static void tableFilterSync(TableFilterBar& b, const TableState& st) {
    if (b.fltField.text == st.filter) return;
    int n = (int)st.filter.size();
    b.fltField.set(st.filter, n, n);
    tableFilterForget(b); // il testo in arrivo e l'esito di un taglio erano per il filtro di prima
}

// Il suggerimento del campo vuoto, "Filtra N elementi…", in buf (cap caratteri, lo zero compreso); quanti caratteri, 0
// se niente da filtrare. count: le righe che il filtro può trovare; more: lette in parte, il numero è un minimo
static int tableFilterHint(const TableFilterBar& b, size_t count, bool more, wchar_t* buf, int cap) {
    if (!count) return 0;
    int n = _snwprintf(buf, cap - 1, L"Filtra %s%s %s\x2026", withThousands(count).c_str(), more ? L"+" : L"", count == 1 && !more ? b.fltOne : b.fltMany);
    buf[cap - 1] = 0;
    return n < 0 ? cap - 1 : n; // una parola lunga dell'app tronca il suggerimento, non lo sfonda
}

// Il campo del filtro nella barra in fondo, alta la barra in y0: sempre visibile (si scrive ovunque
// nella lista, qui si vede), largo quanto vuole il layout ma mai oltre right (i contatori, a GAP_L);
// troppo stretto per servire, non si disegna. Imbuto nella colonna delle icone della lista e testo in
// quella dei nomi: il campo, che comincia come lo sfondo delle righe, si legge allineato alla lista.
// Senza filtro dice quante voci si filtrano; con il fuoco è la casella. Con un filtro c'è la × che lo
// toglie, ma non se lascerebbe al testo meno di un'altezza di testo (il testo conta più di lei: Esc
// toglie il filtro). Col menu aperto, con la finestra senza tastiera (UI.keysAway), o se l'app dice che i
// tasti vanno altrove (appKeysElsewhere), niente cursore, né nella casella né dopo il testo: il resto,
// fuoco compreso, resta com'è. count: le righe del suggerimento (tableFilterHint), lo stesso numero dei conteggi in
// fondo: la vista può averne in più (in [z]t i processi finiti, finché l'ordine è fermo), quindi lo dà l'app.
// loaded: la lista ha delle righe da mostrare (in [z]f una cartella aperta); more: righe lette in parte
static void tableFilterBarDraw(TableFilterBar& b, const TableState& st, const TableLines& ln, size_t count, float right, float y0,
                               double dt, bool loaded, bool more) {
    wchar_t buf[96];
    float y = y0 + floorf((UI.rowH - F.lineH) * 0.5f);
    float fy = y0 + px(ui::GAP_XS), fh = UI.statusH - px(ui::GAP_XS) * 2, fx = b.fltX;
    b.fltY = y0;
    b.fltH = UI.statusH;
    b.fltW = std::min(b.fltWant, floorf(right - px(ui::GAP_L) - fx));
    if (b.fltW < fh * ui::FILTER_MIN) b.fltW = 0;
    if (b.fltW <= 0) tableFilterBlur(b); // non si disegna: la tastiera non va a ciò che non si vede
    bool filtering = !st.filter.empty();
    float tx = ln.nameX;
    // Il posto del testo si conta nella casella, che lo ferma FIELD_PAD prima della ×: la stessa soglia con
    // e senza tastiera, così la × non va e viene al clic
    b.fltClearFits = b.fltW > 0 && fx + b.fltW - fh - px(ui::FIELD_PAD) - tx >= (float)F.lineH;
    b.fltClearW = filtering && b.fltClearFits ? fh : 0;
    hoverFadeUpdate(b.fltFade, b.fltClearW > 0 && b.fltClearHover ? 0 : -1, dt); // × in dissolvenza come ogni hover
    if (b.fltW <= 0) return;
    bool caret = !UI.menu.open && !UI.keysAway && !appKeysElsewhere(b); // un solo cursore dice dove finisce ciò che si scrive
    float textR = fx + b.fltW - (b.fltClearW > 0 ? b.fltClearW : px(ui::GAP_S)); // il filtro scritto finisce qui
    rrect(fx, fy, b.fltW, fh, px(ui::R_S), C_INPUT);
    drawUiIcon(ln.iconX, fy, (float)I.size, fh, IC_FILTER, filtering ? C_ACCENT : C_FAINT);
    b.fltTextX = tx;
    const int n = !filtering && loaded ? tableFilterHint(b, count, more, buf, _countof(buf)) : 0; // il suggerimento, se c'è
    if (b.fltFocus) { // la casella vera: testo, selezione e cursore dopo l'imbuto, fino alla ×
        tableFilterSync(b, st);
        float l = tx - px(ui::FIELD_PAD);
        drawField(b.fltField, l, fy, fx + b.fltW - b.fltClearW - l, fh, nullptr, 1.0f, caret);
        // Il suggerimento GAP_S dopo il cursore, come in ogni casella, senza i puntini finali. Non quello di
        // drawField, che taglia a metà lettera: qui, come da non attivo, ciò che non ci sta finisce con "…"
        if (n) drawText(tx + px(ui::GAP_S), y, buf, n - 1, C_FAINT, fx + b.fltW - px(ui::GAP_S));
    } else if (filtering) {
        float ex = drawText(tx, y, st.filter, C_TEXT, textR);
        if (caret) rect(ex + 1, y, std::max(1.0f, floorf(UI.scale)), (float)F.lineH, C_ACCENT);
    } else if (n) {
        drawText(tx, y, buf, n, C_FAINT, fx + b.fltW - px(ui::GAP_S));
    }
    // La sottolineatura dopo la casella, che col suo fondo la coprirebbe ai due capi
    if (filtering || b.fltFocus) rect(fx + px(ui::R_S) * 0.5f, fy + fh - px(ui::EDGE), b.fltW - px(ui::R_S), px(ui::EDGE), C_ACCENT);
    if (b.fltClearW > 0) {
        float ha = hoverAlpha(b.fltFade, 0);
        if (ha > 0) rrect(fx + b.fltW - fh, fy, fh, fh, px(ui::R_S), fadeA(C_HOVER_STRONG, ha));
        drawUiIcon(fx + b.fltW - fh, fy, fh, fh, IC_CLOSE, b.fltClearHover ? C_TEXT : C_DIM);
    }
}
// Il punto (x, y) è sul campo del filtro, come si è disegnato l'ultima volta (non disegnato: no)
static bool tableFilterFieldAt(const TableFilterBar& b, int x, int y) {
    return b.fltW > 0 && y >= b.fltY && y < b.fltY + b.fltH && x >= b.fltX && x < b.fltX + b.fltW;
}
// …sulla × che lo vuota (c'è solo con un filtro scritto e posto per il testo)
static bool tableFilterClearAt(const TableFilterBar& b, int x, int y) {
    return b.fltClearW > 0 && tableFilterFieldAt(b, x, y) && x >= b.fltX + b.fltW - b.fltClearW;
}

// --- il campo del filtro come casella (DESIGN comune §7, "campo del filtro") ----------------------
// L'app chiama queste; senza, il campo si comporta come quando non c'è casella. Quelle che cambiano il
// testo dicono se il filtro è cambiato, così l'app rifà la vista
static void tableFilterFocus(TableFilterBar& b, const TableState& st) {
    if (b.fltFocus) { tableFilterSync(b, st); return; }
    b.fltFocus = true;
    int n = (int)st.filter.size();
    b.fltField.set(st.filter, n, n);
    b.fltField.ox = b.fltTextX; // per il clic che ha dato il fuoco: la casella non si è ancora disegnata
    UI.dirty = true;
}
static bool tableFilterApply(TableFilterBar& b, TableState& st) {
    if (st.filter == b.fltField.text) return false;
    st.filter = b.fltField.text;
    return true;
}
// Pressione del tasto sinistro (dbl: secondo clic di un doppio clic, la parola). true: il clic è della
// casella, che prende il fuoco, mette il cursore e (trascinando) seleziona; il mouse resta della finestra
// fino a tableFilterDragEnd. Fuori dal campo il fuoco si perde. La × è dell'app: non lo dà né lo toglie,
// nemmeno col secondo clic di un doppio clic, che a campo vuotato la × non la trova più
[[maybe_unused]] static bool tableFilterPress(TableFilterBar& b, const TableState& st, int x, int y, bool shift, bool dbl) {
    if (tableFilterClearAt(b, x, y)) return false;
    if (!tableFilterFieldAt(b, x, y)) { tableFilterBlur(b); return false; }
    bool had = b.fltFocus;
    if (dbl && !had) return true; // senza il fuoco il primo clic non era sul campo: non fa niente
    tableFilterFocus(b, st);
    b.fltField.press(x, shift && had, dbl);
    if (!dbl) {
        b.fltDrag = true;
        SetCapture(UI.hwnd);
    }
    UI.dirty = true;
    return true;
}
[[maybe_unused]] static bool tableFilterDrag(TableFilterBar& b, int x) {
    if (!b.fltDrag) return false;
    b.fltField.dragTo(x);
    UI.dirty = true;
    return true;
}
// Fine della selezione col mouse (rilascio, Esc, un'altra finestra che prende il mouse): quella fatta
// resta. true se c'era
static bool tableFilterDragEnd(TableFilterBar& b) {
    if (!b.fltDrag) return false;
    b.fltDrag = false; // prima di ReleaseCapture, che manda WM_CAPTURECHANGED
    if (GetCapture() == UI.hwnd) ReleaseCapture();
    UI.dirty = true;
    return true;
}
// Che cosa ne è di un tasto con il fuoco nella casella: PASS è della lista o dell'app (Su, Giù, PagSu,
// PagGiù, Invio, le scorciatoie); TAKEN è della casella (senza cambiare il filtro); CHANGED ha cambiato il filtro
enum FilterKey { FILTER_KEY_PASS, FILTER_KEY_TAKEN, FILTER_KEY_CHANGED };
// ctrl, shift, alt: i modificatori del tasto. Alla casella: ← → Home Fine, Canc, Backspace (anche con
// Ctrl e Maiusc), Ctrl+A/C/X/V; Esc vuota e torna alla lista; Ctrl+Z e Ctrl+Y non toccano i file (DESIGN
// §8). Un tasto che scrive arriva poi come carattere (tableFilterChar): è della casella anche lui, così la
// lista non lo prende per una scorciatoia. Con Alt (AltGr compreso) è dell'app, come dalla lista
[[maybe_unused]] static FilterKey tableFilterKey(TableFilterBar& b, TableState& st, HWND h, WPARAM vk, bool ctrl, bool shift, bool alt) {
    if (!b.fltFocus || alt) return FILTER_KEY_PASS;
    if (vk == VK_ESCAPE) {
        tableFilterBlur(b);
        if (st.filter.empty()) return FILTER_KEY_TAKEN;
        st.filter.clear();
        return FILTER_KEY_CHANGED;
    }
    if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_HOME || vk == VK_END || vk == VK_BACK || vk == VK_DELETE ||
        (ctrl && !shift && (vk == 'A' || vk == 'C' || vk == 'X' || vk == 'V'))) {
        tableFilterSync(b, st);
        if (ctrl && vk == 'V') b.fltPaste = true;
        b.fltField.key(h, vk, ctrl, shift);
        UI.dirty = true;
        return tableFilterApply(b, st) ? FILTER_KEY_CHANGED : FILTER_KEY_TAKEN;
    }
    if (ctrl) return vk == 'Z' || vk == 'Y' ? FILTER_KEY_TAKEN : FILTER_KEY_PASS;
    return MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_CHAR) >= 32 ? FILTER_KEY_TAKEN : FILTER_KEY_PASS;
}
// WM_CHAR con il fuoco nella casella: true se il filtro è cambiato. Senza fuoco il carattere non è suo
// (l'app lo aggiunge al filtro, come sempre)
[[maybe_unused]] static bool tableFilterChar(TableFilterBar& b, TableState& st, wchar_t c) {
    if (!b.fltFocus || c < 32 || c == 127) return false;
    tableFilterSync(b, st);
    b.fltField.insert(std::wstring(1, c));
    UI.dirty = true;
    return tableFilterApply(b, st);
}
// Il testo di Ctrl+V nella casella (WM_APP_CLIPTEXT con target &b.fltField, e gen ancora buona)
[[maybe_unused]] static bool tableFilterPaste(TableFilterBar& b, TableState& st, const void* target, const std::wstring& t) {
    if (target != &b.fltField || !b.fltFocus || t.empty()) return false;
    tableFilterSync(b, st);
    if (!b.fltPaste) return false; // chiesto prima di perdere la tastiera, o per un altro filtro
    b.fltPaste = false;
    b.fltField.insert(t);
    UI.dirty = true;
    return tableFilterApply(b, st);
}
// Ctrl+X nella casella: il testo è già tolto; se gli appunti non lo prendono (WM_APP_CLIPSET) torna, se la
// casella ha ancora il fuoco, il filtro è quello rimasto dopo il taglio e di quel taglio la casella non ha
// perso niente: il segno è l'ultimo Ctrl+X della casella (TextField::cutGen), che il fuoco perso, un testo
// diverso dal fuori (tableFilterSync) e tableFilterForget tolgono: il testo uguale e vuoto di un'altra
// scheda o cartella non lo riceve. L'avviso (clipSetNotice) è dell'app
[[maybe_unused]] static bool tableFilterClipRestore(TableFilterBar& b, TableState& st, const ClipSet& c) {
    if (c.skipped || c.ok || c.target != &b.fltField || !b.fltFocus || st.filter != c.after || c.at > (int)c.after.size()) return false;
    if (!c.gen || c.gen != b.fltField.cutGen) return false;
    tableFilterSync(b, st);
    b.fltField.restoreCut(c.at, c.text);
    UI.dirty = true;
    return tableFilterApply(b, st);
}
