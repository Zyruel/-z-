// [z]t — tastiera, mouse e messaggi della finestra; i richiami del motore che riguardano l'input,
// le impostazioni, il menu e il tooltip (core/app-richiami.h).

enum { TIMER_NOTICE = 1, TIMER_UNFREEZE }; // l'avviso scade; l'ordine fermo dopo i tasti finisce
enum { CMD_SELECT_ALL = 1 };               // i comandi della tabella delle scorciatoie

static Shortcut kKeys[] = {
    { { { L"↑ · ↓ · PagSu · PagGiù", 0 }, { L"Home · Fine", 0 } }, L"Sposta il cursore (con Shift: seleziona)" },
    { { K(CMD_SELECT_ALL, KC, 'A') }, L"Seleziona tutti i processi che si vedono" },
    { { { L"Digitare", 0 } }, L"Filtra per nome o PID" },
    { { { L"Esc", 0 } }, L"Svuota il filtro" },
    { { { L"Ctrl+/−", 0 } }, L"Cambia la dimensione del testo" },
    { { { L"Ctrl+0", 0 } }, L"Riporta il testo alla dimensione predefinita" },
    { { { L"F12", 0 } }, L"Mostra statistiche e tempi" },
};
static const ShortcutGroup kGroups[] = { { L"Processi", kKeys, (int)(sizeof(kKeys) / sizeof(kKeys[0])) } };
#undef K // la macro serve solo alla tabella: un K( scritto altrove non si espande in silenzio

// --- dove sta il mouse ------------------------------------------------------------------------------
// Fuori dalla parte coperta da F12 (a ciò che sta sotto F12 non arriva niente, DESIGN comune §7)
static bool underStats(int x, int y) {
    return UI.statsW > 0 && x >= UI.statsX && x < UI.statsX + UI.statsW && y >= UI.statsY && y < UI.statsY + UI.statsH;
}
static bool inHead(int x, int y) { return !underStats(x, y) && y >= A.headY && y < A.listTop && x >= A.listX && x < A.listR - UI.sbW; }
static bool inList(int x, int y) { return !underStats(x, y) && y >= A.listTop && y < A.listTop + A.listH && x >= A.listX && x < A.listR; }
static bool inScrollBar(int x, int y) { return inList(x, y) && x >= tableItemsRight(A); }
// La tabella, per l'ordine fermo: intestazione, righe e barra di scorrimento
static bool inTable(int x, int y) { return inHead(x, y) || inList(x, y); }
// La riga sotto il punto (indice nella vista), -1 se nessuna
static int rowAt(int x, int y) {
    if (!inList(x, y) || x >= tableItemsRight(A)) return -1;
    float ox, oy;
    tableScrollOffset(A, A, ox, oy);
    int i = (int)floorf((y - A.listTop + oy) / UI.rowH);
    return i >= 0 && i < (int)A.view.size() ? i : -1;
}
static bool inFoot(int y) { return y >= A.footY - UI.statusH && y < A.footY; }
static bool fltClearAt(int x, int y) { return A.fltClearW > 0 && inFoot(y) && x >= A.fltX + A.fltW - A.fltClearW && x < A.fltX + A.fltW; }

// Le colonne per il trascinamento dei bordi del motore (core/table-cols.cpp): solo colonne
struct ProcEdges {
    float& chosen(int b) { return A.colW[b]; }
    float shown(int b) { return A.colWd[b]; }
    bool vertical(int) { return false; }
    bool before(int) { return false; }
    void set(int b, float w) { tableColSetWidth(A, b, w, tableColMax(kCols, A, b, A.nameRoom)); layout(); }
    void aside(int) {}
    void back(int) { layout(); }
    bool moved(int) { return false; }
};

// --- la tabella ------------------------------------------------------------------------------------
// Il filtro è cambiato: la vista da capo, il cursore sul primo, in cima
static void filterChanged() {
    int none = -1;
    A.sel = 0;
    A.scrollY = A.scrollTarget = 0;
    if (frozen()) viewRebuild(none); // l'ordine resta quello di adesso
    else tableRebuild(false);
    A.sel = 0;
    tableSelKeepVisible(A);
    UI.dirty = true;
}

// Clic sul titolo di una colonna: la ordina, di nuovo inverte; il primo clic dal più grande nelle
// colonne dei numeri (kColDefs). Riordina anche con l'ordine fermo (DESIGN §4)
static void sortBy(int c) {
    if (A.sortCol == c) A.sortDesc = !A.sortDesc;
    else { A.sortCol = c; A.sortDesc = kCols[c].desc; }
    tableRebuild(true);
    tableEnsureVisible(A, A);
    settingsSave();
    UI.dirty = true;
}

// Il cursore va alla riga vi (della vista); con Shift seleziona da anchor, altrimenti solo lei. I
// tasti fermano l'ordine per FREEZE_KEYS (DESIGN §4: con la tastiera la riga non scappa da sotto)
static void cursorTo(int vi, bool shift) {
    if (A.view.empty()) return;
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
    tableEnsureVisible(A, A);
    UI.dirty = true;
}
static void keysFreeze() {
    A.keysUntil = nowMs() + ui::FREEZE_KEYS;
    SetTimer(UI.hwnd, TIMER_UNFREEZE, (UINT)ui::FREEZE_KEYS + 1, nullptr);
}

// Clic su una riga: solo lei; Ctrl la aggiunge o la toglie; Shift l'intervallo dall'ancora
static void rowClick(int vi, bool ctrl, bool shift) {
    if (shift) { cursorTo(vi, true); return; }
    if (ctrl) {
        A.cursorMoved = true;
        uint32_t row = A.view[(size_t)vi];
        A.selFlags[row] = !A.selFlags[row];
        A.anchor = (int)row;
        A.sel = vi;
        UI.dirty = true;
        return;
    }
    cursorTo(vi, false);
}

// La barra di scorrimento: il cursore segue il mouse (grab: dove lo si è preso, dall'inizio del
// cursore); fuori dal cursore il clic sposta di una pagina, come in Windows
static void thumbDrag(int y) {
    float t0, tl, len = tableContentLen(A, A);
    if (!panelThumb(A.listH, A.scrollY, A.listH, len, t0, tl)) return;
    float k = (float)(y - A.sbDrag) - A.listTop;
    A.scrollY = A.scrollTarget = (len - A.listH) * k / std::max(1.0f, A.listH - tl);
    tableClampScroll(A, A);
    UI.dirty = true;
}
static void scrollBarDown(int y) {
    float t0, tl;
    if (!panelThumb(A.listH, A.scrollY, A.listH, tableContentLen(A, A), t0, tl)) return;
    float top = A.listTop + t0;
    if (y >= top && y < top + tl) {
        A.sbDrag = (int)(y - top);
        A.sbFrom = A.scrollY;
        SetCapture(UI.hwnd);
        return;
    }
    A.scrollTarget += y < top ? -A.listH : A.listH;
    tableClampScroll(A, A);
    UI.dirty = true;
}

// Fine del gesto in corso (bordo di una colonna o barra di scorrimento): keep tiene il risultato,
// altrimenti (Esc) torna com'era. Anche quando un'altra finestra prende il mouse: senza, il gesto
// resterebbe aperto con il tasto già lasciato e l'ordine fermo per sempre
static void mouseUpdate(int x, int y);
static bool gestureEnd(bool keep) {
    ProcEdges e;
    bool was = tableDragEnd(A, e, keep);
    if (was) layout();
    if (A.sbDrag >= 0) {
        A.sbDrag = -1; // prima di ReleaseCapture, che manda WM_CAPTURECHANGED e torna qui
        if (!keep) { A.scrollY = A.scrollTarget = A.sbFrom; tableClampScroll(A, A); }
        if (GetCapture() == UI.hwnd) ReleaseCapture();
        UI.dirty = was = true;
    }
    if (was) {
        // Durante il gesto il mouse non aggiornava niente: dov'è adesso (fuori dalla finestra, dopo
        // Alt+Tab o un trascinamento uscito), così l'ordine fermo per il mouse non resta acceso
        POINT c;
        if (GetCursorPos(&c) && WindowFromPoint(c) == UI.hwnd && ScreenToClient(UI.hwnd, &c)) mouseUpdate(c.x, c.y);
        else mouseUpdate(-1, -1);
        unfreezeCheck();
    }
    return was;
}

// Il mouse si è mosso (o la tabella è cambiata sotto di lui): hover, bordi, ordine fermo
static void mouseUpdate(int x, int y) {
    A.mx = x;
    A.my = y;
    bool in = x >= 0 && inTable(x, y);
    if (in != A.mouseIn) {
        A.mouseIn = in;
        if (!in) unfreezeCheck(); // il mouse esce dalla tabella: si riordina (DESIGN §4)
    }
    int h = x >= 0 ? rowAt(x, y) : -1;
    int b = x >= 0 && inHead(x, y) ? tableColBorderAt(kCols, A, x, UI.padX) : -1;
    bool fc = x >= 0 && fltClearAt(x, y);
    if (h != A.hover || b != A.colHover || fc != A.fltClearHover) {
        A.hover = h;
        A.colHover = b;
        A.fltClearHover = fc;
        UI.dirty = true;
    }
}

// A ogni frame: le righe si sono spostate sotto il mouse fermo (rotellina, barra, filtro). L'hover va
// alla riga che ora sta lì, accesa com'era, e non resta su quella che se ne va (DESIGN comune §5, §6)
static void hoverFollow() {
    if (A.mx < 0 || appBusy() || UI.menu.open) return;
    int h = rowAt(A.mx, A.my);
    if (h == A.hover) return;
    hoverFadeMoved(A.rowFade, h);
    A.hover = h;
    UI.dirty = true;
}

// --- i messaggi -------------------------------------------------------------------------------------
struct SetLoad;
static void onSetLoad(SetLoad* L); // main.cpp

static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_APP_PROCS: onProcs((ProcSnap*)lp); return 0;
    case WM_APP_SETLOAD: onSetLoad((SetLoad*)lp); return 0;
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (!UI.trackingMouse) {
            TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 };
            UI.trackingMouse = TrackMouseEvent(&t) != 0;
        }
        if (A.colDrag >= 0) { ProcEdges e; tableDragMove(A, e, x, y); return 0; }
        if (A.sbDrag >= 0) { thumbDrag(y); return 0; }
        mouseUpdate(x, y);
        return 0;
    }
    case WM_MOUSELEAVE:
        UI.trackingMouse = false;
        if (A.colDrag < 0 && A.sbDrag < 0) mouseUpdate(-1, -1);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && (A.colHover >= 0 || A.colDrag >= 0)) { SetCursor(LoadCursorW(nullptr, IDC_SIZEWE)); return TRUE; }
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tipHide(); // il tooltip sparisce a ogni clic, tasto o rotellina (DESIGN comune §8)
        if (UI.menu.open) {
            if (menuInside(x, y)) menuExec(menuHit(x, y));
            else menuClose();
            return 0;
        }
        bool dbl = msg == WM_LBUTTONDBLCLK;
        if (inHead(x, y)) {
            int b = tableColBorderAt(kCols, A, x, UI.padX);
            if (b > 0) {
                ProcEdges e;
                if (dbl) tableColFit(kCols, A, A, A, ProcRows{ A.procs }, e, b, UI.padX);
                else tableDragStart(A, e, b, x, y);
                return 0;
            }
            if (!dbl) sortBy(tableColAt(kCols, A, x, UI.padX)); // il secondo clic non rimette l'ordine di prima
            return 0;
        }
        if (inScrollBar(x, y)) { scrollBarDown(y); return 0; }
        int vi = rowAt(x, y);
        bool ctrl = (wp & MK_CONTROL) != 0;
        if (vi >= 0) { if (!(dbl && ctrl)) rowClick(vi, ctrl, (wp & MK_SHIFT) != 0); } // Ctrl: il secondo clic non la ritoglie
        else if (fltClearAt(x, y)) { A.filter.clear(); filterChanged(); }
        return 0;
    }
    case WM_LBUTTONUP:
        gestureEnd(true);
        mouseUpdate(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        unfreezeCheck();
        return 0;
    case WM_CAPTURECHANGED: // un'altra finestra ha preso il mouse (Alt+Tab, una finestra di Windows)
        if ((HWND)lp != hwnd) gestureEnd(true);
        return 0;
    case WM_RBUTTONDOWN:
        tipHide();
        return 0;
    case WM_MOUSEWHEEL: {
        tipHide();
        if (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) return 0; // lo zoom della lista non c'è
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        if (appBusy() || !inTable(pt.x, pt.y)) return 0; // scorre ciò che sta sotto il mouse, F12 escluso (inTable)
        float lines = (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
        A.scrollTarget -= lines * ui::WHEEL_LINES * UI.rowH;
        tableClampScroll(A, A);
        UI.dirty = true;
        return 0;
    }
    case WM_KEYDOWN: {
        tipHide();
        if (UI.menu.open) { menuKey(wp); return 0; }
        UINT vk = (UINT)wp;
        if (appBusy()) { if (vk == VK_ESCAPE) gestureEnd(false); return 0; } // un gesto in corso: solo Esc, che lo annulla
        bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
        int mods = (ctrl ? KC : 0) | (shift ? KS : 0) | (GetKeyState(VK_MENU) < 0 ? KA : 0);
        if (vk == VK_F12) { UI.showStats = !UI.showStats; UI.statsOpenedAt = nowMs(); UI.dirty = true; return 0; }
        if (shortcutCmd(vk, mods) == CMD_SELECT_ALL) {
            for (uint32_t r : A.view) A.selFlags[r] = 1;
            UI.dirty = true;
            return 0;
        }
        // Solo Ctrl: con AltGr (Ctrl+Alt) quei tasti scrivono un carattere
        if (mods == KC && (vk == VK_OEM_PLUS || vk == VK_ADD)) { fontSizeStep(1); return 0; }
        if (mods == KC && (vk == VK_OEM_MINUS || vk == VK_SUBTRACT)) { fontSizeStep(-1); return 0; }
        if (mods == KC && (vk == '0' || vk == VK_NUMPAD0)) { fontSizeStep(0); return 0; }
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
        if (vk == VK_ESCAPE) {
            if (!A.filter.empty()) { A.filter.clear(); filterChanged(); }
            return 0;
        }
        if (vk == VK_BACK && !A.filter.empty()) { A.filter.pop_back(); filterChanged(); return 0; }
        return 0;
    }
    case WM_CHAR: { // digitare filtra (DESIGN §4)
        wchar_t c = (wchar_t)wp;
        if (appBusy() || c < 32 || c == 127) return 0;
        if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) return 0; // Ctrl sì, AltGr (Ctrl+Alt) no: scrive @, #, €
        A.filter += c;
        filterChanged();
        return 0;
    }
    case WM_SYSKEYDOWN:
    case WM_SYSCHAR: // un gesto in corso: niente menu di sistema né Alt+F4 (Esc lo annulla)
        if (appBusy()) return 0;
        break;
    case WM_TIMER:
        if (wp == TIMER_NOTICE) { // il timer di Windows può arrivare qualche ms prima della scadenza: si riprova
            KillTimer(hwnd, TIMER_NOTICE);
            double left = A.note.until - nowMs();
            if (left > 0) SetTimer(hwnd, TIMER_NOTICE, (UINT)left + 1, nullptr);
            UI.dirty = true;
        } else if (wp == TIMER_UNFREEZE) {
            KillTimer(hwnd, TIMER_UNFREEZE);
            double left = A.keysUntil - nowMs();
            if (left > 0) SetTimer(hwnd, TIMER_UNFREEZE, (UINT)left + 1, nullptr);
            else unfreezeCheck();
        }
        return 0;
    case WM_ACTIVATE:
        A.active = LOWORD(wp) != WA_INACTIVE;
        UI.dirty = true;
        break;
    case WM_KILLFOCUS: // un'altra app davanti: tooltip e menu si chiudono, come in [z]f
        tipHide();
        menuClose();
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* m = (MINMAXINFO*)lp;
        float s = g_dpiTo > 0 ? g_dpiTo : UI.scale; // durante un cambio di DPI la scala d'arrivo (core/loop.cpp)
        m->ptMinTrackSize.x = (LONG)(ui::WINDOW_MIN_W * s);
        m->ptMinTrackSize.y = (LONG)(ui::WINDOW_MIN_H * s);
        return 0;
    }
    case WM_DESTROY:
#ifdef ZF_DEV
        devFrameStats(); // core/loop.cpp: i tempi dei frame, riassunti nel registro
#endif
        if (A.reader) workEveryStop(*A.reader);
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
static void appInput(UINT, WPARAM, LPARAM) {}
// Ridotta a icona non si legge niente; al ripristino una lettura subito (DESIGN §2)
static void appResized() {
    bool mini = IsIconic(UI.hwnd) != 0;
    if (mini != A.minimized) { A.minimized = mini; procsPause(mini); }
    layout();
}
static void appDpiChanged() { layout(); }
static void appStatsRows(StatsRows& s, int part) {
    if (part == STATS_TOP) {
        s.head(L"Processi");
        s.rowf(L"processi", L"%d · letture %d", (int)A.procs.size(), A.reads);
        s.row2(L"lettura (thread)", A.readMs, A.readMax);
        s.row(L"di cui Windows", L"%.2f ms%s", A.ntMs, L" (NtQuerySystemInformation)");
        s.row2(L"presa (interfaccia)", A.mergeMs, A.mergeMax);
        s.rowf(L"ordine", frozen() ? L"fermo" : L"libero");
    } else if (part == STATS_STARTUP) {
        s.row(L"prima lettura", L"%.1f ms%s", A.firstReadAt, L"");
    }
}
static bool appTitleHit(int, int) { return false; }
static void appTitleNcMouse() {}
static bool appBusy() { return A.colDrag >= 0 || A.sbDrag >= 0; }
static void appDeviceChanged(Gfx&, bool) {}
static void appSettingsSaving() {}
static void appSettingsOtherBefore() {}
static void appSettingsOther(bool font) { if (font) layout(); }
static void appFontSize(int px) { F.px = px; fontCreate(UI.scale); layout(); tableEnsureVisible(A, A); }
static bool appSlowPath(const std::wstring&) { return false; }
static std::string appRestartSave() { return std::string(); }
static std::wstring appRestartArgs() { return std::wstring(); }
static void appItemIcon(int, const std::wstring*, bool, float, float, float, float) {}
static bool appRowShowEnd(uint32_t) { return false; } // le righe sono alte una riga
static void appMenuExec(int) { menuClose(); }         // in questa fase nessun menu (073)
static void appMenuOpened() {}
static void appMenuFrame(double) {}
static float appMenuItemDraw(int, float, float, float textEnd, bool) { return textEnd; }
static bool appMenuKey(WPARAM) { return false; }
static const ShortcutGroup* appShortcuts(int& n) { n = (int)(sizeof(kGroups) / sizeof(kGroups[0])); return kGroups; }
static bool appTipWait() { return false; }
static bool appTipBuild() { return false; } // il tooltip delle righe arriva con il dettaglio (073)
static void appTipHide() {}
static void notice(const std::wstring& text, bool info) {
    noticeSet(A.note, text, info);
    SetTimer(UI.hwnd, TIMER_NOTICE, info ? ui::NOTICE_INFO : ui::NOTICE_ERROR, nullptr);
    UI.dirty = true;
}

// --- le chiavi di [z]t in impostazioni.txt (il file e il suo salvataggio sono del motore) -----------
//   ordine=cpu             la colonna dell'ordinamento (nome, pid, cpu, memoria, io)
//   ordine_decrescente=1   dal più grande
//   colonna_cpu=56         larghezza delle colonne in pixel a scala 100% (trascinando il bordo)
static void appSettingsText(std::string& d, std::string* shared) {
    settingsPut(d, shared, "ordine", A.sortCol == COL_NAME ? "nome" : kCols[A.sortCol].key);
    settingsPut(d, shared, "ordine_decrescente", A.sortDesc ? "1" : "0");
    for (int c = 1; c < COL_COUNT; c++) settingsPut(d, shared, std::string("colonna_") + kCols[c].key, std::to_string(lroundf(A.colW[c])));
}
static void appSettingsApply(const std::wstring& k, const std::wstring& v) {
    if (k == L"ordine") { int c = tableColByKey(kCols, v); A.sortCol = c > 0 ? c : COL_NAME; }
    else if (k == L"ordine_decrescente") A.sortDesc = v == L"1";
    else if (k.compare(0, 8, L"colonna_") == 0) {
        int c = tableColByKey(kCols, k.substr(8)), w = _wtoi(v.c_str());
        if (c > 0 && w >= ui::COL_MIN && w <= 2000) A.colW[c] = (float)w;
    }
}
