// [z]t — layout e disegno di un frame: barra del titolo, intestazione delle colonne, righe dei
// processi (o, in Prestazioni, la pagina dei grafici: prestazioni.cpp), barra in fondo (filtro, avvisi,
// contatori), F12. Le regole: docs/z-t/DESIGN.md §3, §4 e §7, e "La tabella" in docs/core/DESIGN.md.

// Le misure di tutto, dalla finestra e dal carattere: dopo un cambio di misura, DPI o carattere
static void layout() {
    UI.rowH = rowHeightNow();
    UI.statusH = UI.rowH;
    UI.sbW = px(ui::SCROLL_W);
    UI.padX = px(ui::PAD_X);
    UI.tabH = floorf(UI.rowH * ui::TAB_BAR);
    UI.capW = px(ui::CAPTION_W);
    float W = (float)G.w, H = (float)G.h;
    A.headY = UI.tabH;
    A.listR = detailPlace(W); // a destra il pannello di dettaglio, se c'è (DESIGN §3)
    // A sinistra la barra laterale, sotto la barra del titolo e fino in fondo (la barra in fondo sta alla
    // sua destra): larga quanto lascia la tabella con il pannello di dettaglio (sideKeep)
    sidebarLayout(UI.tabH, H, sideKeep(), true); // con ⚙ in fondo (il menu dell'aggiornamento)
    sidebarScrollClamp(sideContentH());
    A.listX = UI.sidebar.w;
    A.listTop = A.headY + UI.rowH;
    A.footY = H;
    A.listH = std::max(0.0f, H - UI.statusH - A.listTop);
    A.perLine = 1;
    A.cellX = A.listX;
    A.cellW = A.listR - UI.sbW - A.listX;
    A.cellH = UI.rowH;
    A.iconX = A.listX + UI.padX;
    A.nameX = A.iconX + (float)I.size + px(ui::GAP_M);
    // Colonne della parte che si vede: Nome prende quello che avanza, le altre a destra (core/table-cols.cpp)
    const TableCols& cols = partCols();
    colsSize();
    float right = A.listR - UI.sbW - UI.padX;
    A.nameRoom = right - A.listX - px(ui::NAME_MIN);
    tableColsPlace(cols, A, right, A.nameRoom, &A.colFilter);
    A.nameEnd = right;
    for (int i = 0; i < cols.n - 1; i++) {
        int c = cols.order[i];
        if (A.colWd[c] > 0) { A.nameEnd = A.colX[c] - UI.padX; break; }
    }
    tableFilterBarPlace(A, A);
    tableGroupsPlace(A, A); // l'altezza della riga è cambiata: dove comincia ogni gruppo
    tableClampScroll(A, A);
    if (A.part == PART_PERF) perfPlace(); // i grafici al posto della tabella: lo scorrimento resta nella pagina
}

// L'intestazione delle colonne, per le funzioni del motore
static TableHead headBox() {
    return TableHead{ A.listX, A.listR - UI.sbW, A.headY, UI.rowH, A.headY + floorf((UI.rowH - F.lineH) * 0.5f), A.nameX, A.nameEnd };
}

// Icona di un processo: quella dell'exe (icons.cpp del motore, per percorso, su un thread), o quella
// generica degli exe se il percorso non si legge (System, Registry…). Finché non arriva, il segnaposto
// del foglio; poi entra con la dissolvenza delle icone di [z]f, nello stesso spazio (DESIGN §8)
// (Anche le App di avvio, con l'exe del loro comando: drawExeIcon; net: l'exe è di un altro PC, sulla coda lenta)
// Un exe di cui la shell non dà l'icona (cancellato, un percorso che nessuna unità conosce) ha quella generica
static const IconEntry* exeIcon(const std::wstring& path, bool net) {
    const IconEntry* ie = path.empty() ? nullptr : iconReal(path, net);
    return path.empty() || (!ie && iconFailed(path)) ? iconExt(L"file.exe") : ie;
}
static void drawExeIcon(const std::wstring& path, bool gone, float x, float y, float k, double now, bool net) {
    float iconS = (float)I.size;
    const IconEntry* ie = exeIcon(path, net);
    float ia = ie ? iconFade(*ie, now) : 0.0f;
    if (ia < 1) rect(x + floorf(iconS * ui::PH_FILE_X), y, floorf(iconS * ui::PH_FILE_W), iconS, fadeA(C_FILE, (1 - ia) * k));
    if (ie) drawIcon(x, y, *ie, fadeA(gone ? C_ICON_HIDDEN : C_ICON, ia * k));
}
static void drawProcIcon(const Proc& p, float x, float y, float k, double now) { drawExeIcon(p.path, p.gone || A.listOld, x, y, k, now, p.net); }

// I totali di ogni gruppo visibile, nelle colonne dei numeri sulla riga della sua intestazione: la somma di
// tutte le sue righe, anche se il gruppo è chiuso (DESIGN §4). Non c'è un totale per PID, per i testi, per la
// priorità e per l'ora di avvio
static void drawGroupTotals(float oy) {
    if (A.groupSums.size() != A.groups.size()) return;
    float rh = UI.rowH, textOff = floorf((rh - F.lineH) * 0.5f), s1 = A.scrollY + tableViewLen(A);
    wchar_t buf[32];
    for (int i = tableGroupAtLen(A, A.scrollY); i < (int)A.groups.size() && A.groups[(size_t)i].at < s1; i++) {
        float y = A.listTop + A.groups[(size_t)i].at - oy;
        if (y + rh <= A.listTop || y >= A.listTop + A.listH) continue;
        const GroupSum& t = A.groupSums[(size_t)i];
        for (int c : kColOrder) {
            if (A.colWd[c] <= 0) continue;
            int n = groupSumText(t, c, buf);
            if (n) drawTextRight(tableColStart(kCols, A, c, UI.padX), tableColEnd(kCols, A, c, UI.padX), y + textOff, buf, n, A.listOld ? C_FAINT : C_DIM);
        }
    }
}

// Le righe visibili (virtualizzate), il cursore, la barra di scorrimento
static void drawRows(double dt, double now) {
    float rh = UI.rowH, textOff = floorf((rh - F.lineH) * 0.5f), iconS = (float)I.size;
    float itemsR = tableItemsRight(A);
    float bpX = A.listX + px(ui::GAP_S), bpW = itemsR - A.listX - px(ui::GAP_S) * 2; // sfondo delle righe
    hoverFadeUpdate(A.rowFade, A.hover, dt);
    float ox, oy;
    tableScrollOffset(A, A, ox, oy);
    int first, last;
    tableItemsInSpan(A, A, A.scrollY, A.scrollY + A.listH, first, last);
    wchar_t buf[32];
    bool procs = procsShown();
    for (int i = first; i < last; i++) {
        float y = A.listTop + tableItemAlong(A, A, i) - oy;
        // Una riga nuova entra con la dissolvenza leggera (DESIGN §4); una che sparisce va via di colpo
        double born = procs ? A.procs[A.view[i]].bornAt : A.part == PART_RUN ? A.runs[A.view[i]].bornAt : A.svcs[A.view[i]].bornAt;
        float k = 1;
        if (born > 0 && UI.animations) {
            k = easeOut((float)(now - born) / ui::DUR_ICON);
            if (k < 1) UI.animActive = true;
        }
        tableItemBgDraw(A, A, i, bpX, y, bpW, rh);
        if (A.part == PART_RUN) { drawRunRow(A.runs[A.view[i]], A.view[i], y, textOff, k, dt, now); continue; }
        if (!procs) { drawSvcRow(A.svcs[A.view[i]], A.view[i], y, textOff, k); continue; }
        const Proc& p = A.procs[A.view[i]];
        drawProcIcon(p, A.iconX, y + floorf((rh - iconS) * 0.5f), k, now);
        // "Chiudi" in corso (DESIGN §5): la domanda a destra del nome, che si accorcia per lasciarle posto
        float nEnd = A.nameEnd;
        if (p.act == ACT_CONFIRM) {
            nEnd = confirmDraw(nEnd, y + textOff, kConfirmText, k); // la domanda in C_ERR è del motore (DESIGN comune §7)
        } else if (p.act == ACT_CLOSING) {
            float w = (float)textWidth(kClosingText, (int)wcslen(kClosingText));
            uint32_t dimSel = tableIsSel(A, A.view[i]) ? C_DIM_SEL : C_DIM; // la riga in chiusura è quasi sempre selezionata
            drawText(nEnd - w, y + textOff, kClosingText, (int)wcslen(kClosingText), fadeA(dimSel, k));
            nEnd -= w + px(ui::GAP_M);
        }
        bool faint = p.gone || A.listOld; // finito, o nessuna lettura da un pezzo: non sono valori di adesso
        drawText(A.nameX, y + textOff, p.name, fadeA(faint ? C_FAINT : C_TEXT, k), nEnd);
        uint32_t dimC = faint ? C_FAINT : tableIsSel(A, A.view[i]) ? C_DIM_SEL : C_DIM; // sul blu della selezione C_DIM non si legge
        for (int c : kColOrder) {
            if (A.colWd[c] <= 0) continue;
            int n;
            const wchar_t* s = procText(p, c, buf, n);
            if (!n) continue;
            float x0 = tableColStart(kCols, A, c, UI.padX), x1 = tableColEnd(kCols, A, c, UI.padX);
            if (kCols[c].right) drawTextRight(x0, x1, y + textOff, s, n, fadeA(dimC, k));
            else drawText(x0, y + textOff, s, n, fadeA(dimC, k), x1); // il testo che non ci sta finisce in "…"
        }
    }
    if (!A.groups.empty()) {
        // Le intestazioni dei gruppi: il nome del motore (accorciato per lasciare posto ai totali) e i
        // totali nelle colonne dei numeri (DESIGN §4)
        tableGroupHeadsDraw(A, A, A.scrollY, ox, oy, A.groupHover, [](const Group& g) { return groupLabel(g); });
        if (procs) drawGroupTotals(oy);
    }
    bool cursorOn = A.sel >= 0 && A.sel < (int)A.view.size();
    tableCursorDraw(A, A, A.active, cursorOn ? Box{ bpX, tableItemAlong(A, A, A.sel), bpW, rh } : Box{}, &A, ox, oy, dt);
    tableScrollBarDraw(A, A);
    if (!procs) { // i servizi e le App di avvio: la lista vuota dice perché
        float ty = A.listTop + floorf(rh * 0.5f);
        bool loaded = A.part == PART_RUN ? A.runLoaded : A.svcLoaded;
        if (loaded && A.view.empty() && A.groups.empty() && (!A.filter.empty() || A.colFilter.any()))
            drawText(A.iconX, ty, L"Nessun risultato per il filtro", C_DIM);
        else if (A.part == PART_RUN && loaded && A.view.empty() && A.groups.empty())
            drawText(A.iconX, ty, runEmptyText(), A.runErr.empty() ? C_DIM : C_ERR);
        else if (A.part == PART_SVC && !A.svcLoaded && A.svcErr)
            drawText(A.iconX, ty, L"Servizi non letti", C_ERR);
        return;
    }
#ifdef ZF_DEV
    g_devText[0].clear();
#endif
    const float ty = A.listTop + floorf(rh * 0.5f);
    const bool empty = A.loaded && A.view.empty() && A.groups.empty();
    std::wstring t;
    bool err = false;
    if (A.holdState == HOLD_BUSY) { // chi tiene aperto il percorso del filtro: l'anello solo da quando il thread cerca (non nella pausa HOLD_DELAY)
        float d = floorf((float)F.lineH * ui::SPIN_SIZE);
        if (A.holdGen) drawSpinner(A.iconX + d * 0.5f, ty + (float)F.lineH * 0.5f, d, C_DIM);
        drawText(A.iconX + d + px(ui::GAP_M), ty, L"Cerco chi lo tiene aperto…", C_DIM);
        DEV_SAY(0, L"Cerco chi lo tiene aperto…");
    } else if (empty && A.holdState == HOLD_MISSING) t = L"Il percorso non esiste";
    else if (empty && A.holdState == HOLD_FAR) t = A.holdFar; // non si sa se esiste
    else if (empty && A.holdState == HOLD_FAILED) { t = L"Ricerca non partita"; err = true; }
    else if (empty && holdSaysEmpty()) t = holdEmptyText();
    else if (empty && (!A.filter.empty() || A.colFilter.any())) t = L"Nessun risultato per il filtro"; // il testo comune (DESIGN comune §7)
    else if (!A.loaded) { t = A.readErrText; err = true; } // l'avviso scade, la lista vuota no: l'errore resta scritto lì
    if (t.empty()) return;
    DEV_SAY(0, t);
    float y = ty;
    for (const std::wstring& l : detWrap(t, A.detX - UI.padX - A.iconX, ui::HOLD_TEXT_LINES)) { // a capo come nel pannello
        drawText(A.iconX, y, l, err ? C_ERR : C_DIM, A.detX - UI.padX);
        y += (float)F.lineH + px(ui::GAP_XS);
    }
}

// Il numero in fondo: le righe che si vedono, senza quelle finite che aspettano il riordino
static size_t footCount() {
    size_t n = 0;
    partRows([&](const auto& rows) { for (uint32_t r : A.view) n += !rows.gone(r); });
    return n;
}
static size_t footSelected() {
    size_t n = 0;
    partRows([&](const auto& rows) { tableSelEach(A, [&](uint32_t r) { n += !rows.gone(r); }); });
    return n;
}

// La barra in fondo (DESIGN §3): i contatori a destra, il filtro (del motore) a sinistra, e dopo il
// filtro l'avviso, troncato prima dei contatori (come in [z]f)
static void drawFoot(double dt) {
    // Dalla barra laterale al bordo destro, anche sotto il pannello di dettaglio (DESIGN comune §7)
    float y0 = A.footY - UI.statusH, W = (float)G.w, x0 = UI.sidebar.w;
    drawBarBand(x0, W, y0, UI.statusH);
    float ty = y0 + floorf((UI.statusH - F.lineH) * 0.5f);
    float right = W - UI.padX;
    // Lo scudo dei diritti all'estremo destro (DESIGN §5): C_DIM, C_ACCENT con i diritti già presi
    A.shW = UI.statusH;
    A.shX = right - A.shW;
    hoverFadeUpdate(A.shFade, A.shHover && !A.elevated ? 0 : -1, dt);
    float sa = hoverAlpha(A.shFade, 0);
    if (sa > 0) rrect(A.shX, y0 + px(ui::GAP_XS), A.shW, UI.statusH - px(ui::GAP_XS) * 2, px(ui::R_S), fadeA(C_HOVER, sa)); // come il pulsante della barra in fondo di [z]f (drawBarView)
    drawUiIcon(A.shX, y0, A.shW, UI.statusH, IC_SHIELD, A.elevated ? C_ACCENT : A.shHover ? C_TEXT : C_DIM);
    right = A.shX - px(ui::GAP_M);
    if (A.part == PART_PERF) { // niente righe da contare né da filtrare: solo l'avviso
        if (nowMs() < A.note.until) drawNotice(x0 + UI.padX, y0, UI.statusH, right - px(ui::GAP_L), A.note);
        return;
    }
    bool procs = procsShown(), run = A.part == PART_RUN;
    bool loaded = procs ? A.loaded : run ? A.runLoaded : A.svcLoaded;
    // La prima lettura della parte che non arriva: «caricamento…» dove andrà il conteggio, dopo LOADING_AFTER (DESIGN
    // comune §6). Se la lettura non è partita, o è fallita, non resta scritto
    bool busy = procs ? A.readErrText.empty() : run ? A.runBusy : A.svcReader && !A.svcErr;
    A.footLoading = false;
#ifdef ZF_DEV
    g_devText[2].clear();
#endif
    if (loaded || !busy) A.loadPart = -1;
    else {
        if (A.loadPart != A.part) { A.loadPart = A.part; A.loadFrom = nowMs(); }
        double left = ui::LOADING_AFTER - (nowMs() - A.loadFrom);
        // Il timer può scattare un po' prima: il frame che ne viene lo riarma per il resto
        if (left > 0) SetTimer(UI.hwnd, TIMER_LOADING, (UINT)ceil(left), nullptr);
        else {
            float w = (float)textWidth(L"caricamento\x2026", 12);
            drawText(right - w, ty, L"caricamento\x2026", 12, C_DIM);
            right -= w;
            A.footLoading = true;
        }
    }
    size_t shown = 0; // il conteggio che si vede, 0 se non si vede: il suggerimento del filtro dice lo stesso numero, o niente
    if (procs && loaded && A.listOld) { // un conteggio vecchio sembrerebbe di adesso (agesExpire)
        static const wchar_t kOld[] = L"Elenco non aggiornato";
        float w = (float)textWidth(kOld, (int)wcslen(kOld));
        drawText(right - w, ty, kOld, (int)wcslen(kOld), C_ERR);
        right -= w;
    } else if (loaded && !(procs && A.holdState != HOLD_NONE && A.view.empty() && A.groups.empty())) { // con un percorso nel filtro lo dice la lista: «0 processi» varrebbe per «nessuno»
        shown = footCount();
        std::wstring s = withThousands((uint64_t)shown) + (procs ? (shown == 1 ? L" processo" : L" processi")
                                                           : run ? L" app di avvio" // "app" non cambia al plurale
                                                                 : (shown == 1 ? L" servizio" : L" servizi"));
        size_t sel = footSelected();
        if (sel) s += L" \x00B7 " + withThousands((uint64_t)sel) + (run ? (sel == 1 ? L" selezionata" : L" selezionate") // "app" è femminile
                                                                         : (sel == 1 ? L" selezionato" : L" selezionati"));
        float w = (float)textWidth(s.c_str(), (int)s.size());
        drawText(right - w, ty, s, C_DIM);
        DEV_SAY(2, s);
        right -= w; // lo spazio prima del filtro lo mette tableFilterBarDraw, come con drawBarCount in [z]f
    }
    tableFilterBarDraw(A, A, A, shown, right, y0, dt, loaded, false);
#ifdef ZF_DEV
    g_devText[3].clear();
    wchar_t hint[96];
    if (loaded && A.filter.empty() && tableFilterHint(A, shown, false, hint, _countof(hint))) DEV_SAY(3, hint);
#endif
    if (nowMs() < A.note.until) drawNotice(A.fltX + A.fltW + px(ui::GAP_L), y0, UI.statusH, right - px(ui::GAP_L), A.note);
}

// Le animazioni prima del disegno: lo scorrimento con la rotellina, e l'hover che lo segue
static void appFrameBegin(double dt) {
    if (A.scrollY != A.scrollTarget) {
        A.scrollY = UI.animations ? approach(A.scrollY, A.scrollTarget, dt, ui::TAU_SCROLL, 0.5f) : A.scrollTarget;
        if (A.scrollY != A.scrollTarget) UI.animActive = true;
    }
    hoverFollow();
    detailTrack(); // il cursore è su un altro processo: il dettaglio si chiede quando si ferma
    if (A.part == PART_PERF) perfFrameBegin(dt);
}

static void appDrawWindow(double dt, double now) {
    float W = (float)G.w, H = (float)G.h;
    bool perf = A.part == PART_PERF;
    if (perf) perfDraw(); // i grafici al posto della tabella, senza intestazione (DESIGN §7)
    else drawRows(dt, now);
    double dt0 = nowMs();
    drawDetail(dt, now);
    // Il grafico sotto il mouse è sparito (pannello chiuso o troppo basso): un frame in più perché
    // hoverFollow tolga linea e tooltip, che drawDetail non può confrontare senza la sua casella
    if (A.mx >= 0 && !appBusy() && !UI.menu.open && A.detGraphHover >= 0 &&
        A.detGraphBox[A.detGraphHover].w <= 0)
        UI.animActive = true;
    if (A.detW > 0) {
        A.detDrawMs = nowMs() - dt0;
        A.detDrawMax = std::max(A.detDrawMax, A.detDrawMs);
    } else {
        A.detDrawMs = 0; // chiuso: niente da misurare, e non resta il valore di quando era aperto
    }
    // Il testo troncato sotto il mouse fermo è cambiato (un'altra lettura, il cursore altrove): il tooltip non lo dice più
    // Vale anche per i collegamenti, che per titolo hanno il testo intero quando sono troncati
    if (T.visible && (T.kind == TIP_DET_CUT || T.kind == TIP_DET_PATH || T.kind == TIP_DET_LINK)) {
        int c = detCutAt((int)A.mx, (int)A.my);
        if ((T.kind == TIP_DET_CUT && c != T.index) || (c >= 0 ? A.detCuts[(size_t)c].full : std::wstring()) != A.tipCut) tipHide();
    }
    // I collegamenti e il bordo sono cambiati sotto il mouse fermo (una freccia, il pannello che si apre o
    // si chiude): la sottolineatura e il cursore seguono quelli di questo frame. Windows rimanda
    // WM_SETCURSOR solo se il mouse si muove: si chiede da qui
    if (A.mx >= 0 && !appBusy() && !UI.menu.open) {
        int lk = detLinkAt((int)A.mx, (int)A.my);
        bool eh = detEdgeAt((int)A.mx, (int)A.my);
        bool se = !statsCovers((int)A.mx, (int)A.my) && sidebarEdgeAt((int)A.mx, (int)A.my); // Ctrl+B, Alt+P: la barra cambia sotto il mouse
        bool ph = svcPidAt(rowAt((int)A.mx, (int)A.my), (int)A.mx); // un servizio che si ferma perde il PID
        if (lk != A.detLinkHover || eh != A.detEdgeHover || se != A.sideEdgeHover || ph != A.svcPidHover) {
            A.svcPidHover = ph;
            A.detLinkHover = lk;
            A.detEdgeHover = eh;
            A.sideEdgeHover = se;
            UI.animActive = true; // un altro frame: UI.dirty qui si perderebbe, render lo azzera dopo
            PostMessageW(UI.hwnd, WM_SETCURSOR, (WPARAM)UI.hwnd, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        }
    }
    drawSidebar(dt);
    sidebarFootDraw(dt, updBadge()); // dopo le voci: ⚙ in fondo alla barra le copre; chiusa, la banda (pallino: versione nuova)
    // L'intestazione, dopo le righe: le copre quando scorrono
    if (!perf) {
        rect(A.listX, A.headY, A.listR - A.listX, UI.rowH, C_HEADER);
        rect(A.listX, A.headY + UI.rowH - 1, A.listR - A.listX, 1, C_LINE);
        tableHeadDraw(partCols(), A, A, A, headBox(), UI.padX, true, colFltMenu(), dt);
    }
    // La barra del titolo: il nome, i pulsanti di sistema (DESIGN §3)
    rect(0, 0, W, UI.tabH, C_TABBAR);
    drawText(UI.padX, floorf((UI.tabH - F.lineH) * 0.5f), ZF_NAME, C_DIM);
    chromeFrame(dt);
    drawChromeSys();
    drawFoot(dt);
    drawStats(W, UI.tabH, H - UI.statusH); // con F12 chiuso non disegna e azzera UI.statsW
    drawUpdPanel(dt);
    if (UI.menu.open) drawMenu(dt);
    else drawTooltip();
}
