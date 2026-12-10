// Il tooltip della suite: un titolo e righe etichetta / valore vicino al mouse (docs/core/DESIGN.md,
// "Tooltip"). Il motore lo tiene, lo chiude e lo disegna; che cosa c'è sotto il mouse, quando
// mostrarlo e il suo contenuto li decide l'app (appTipBuild, con tipRow). Prima di questo file l'app
// definisce TooltipExtra: i campi suoi (vuota se non ne ha).

// Coppie etichetta / valore (etichetta vuota: nota). In [z]f le stesse righe nel tooltip e nell'anteprima.
typedef std::vector<std::pair<std::wstring, std::wstring>> InfoRows;
static void infoRow(InfoRows& rows, const wchar_t* label, const std::wstring& value) {
    if (!value.empty()) rows.push_back({ label, value });
}

struct Tooltip : TooltipExtra {
    int kind = 0, index = -1;    // che cosa mostra, dell'app (0: niente) e quale
    bool visible = false, waiting = false; // waiting: aspetta le informazioni lette su un thread (TIMER_TIP_INFO)
    double shownAt = 0, hiddenAt = -1e9;
    int mx = 0, my = 0;          // il mouse, nella finestra
    std::wstring title;
    InfoRows rows;
};
static thread_local Tooltip* t_tip = nullptr; // della finestra (base.h, ZF_WIN; l'app lo crea con la finestra)
#define T ZF_WIN(t_tip, "T")

static void tipRow(const wchar_t* label, const std::wstring& value) { infoRow(T.rows, label, value); }

static void tipHide() {
    appTipHide();
    KillTimer(UI.hwnd, TIMER_TIP);
    KillTimer(UI.hwnd, TIMER_TIP_INFO);
    if (T.visible) { T.hiddenAt = nowMs(); UI.dirty = true; }
    T.visible = T.waiting = false;
    T.kind = 0;
    T.index = -1;
}

// Il tooltip si mostra, con il contenuto che l'app gli dà; mai sopra un menu aperto
static void tipShow() {
    KillTimer(UI.hwnd, TIMER_TIP_INFO);
    T.waiting = false;
    if (UI.menu.open || !appTipBuild()) { tipHide(); return; }
    if (!T.visible) T.shownAt = nowMs();
    T.visible = true;
    UI.dirty = true;
}

// TIMER_TIP (uiWndProc): il mouse è fermo da abbastanza. L'app può prima chiedere informazioni su un
// thread (appTipWait): se tardano, dopo TIP_INFO_WAIT si mostra quello che c'è (TIMER_TIP_INFO)
static void tipOnTimer() {
    KillTimer(UI.hwnd, TIMER_TIP);
    if (!T.kind) return;
    if (appTipWait()) {
        T.waiting = true;
        SetTimer(UI.hwnd, TIMER_TIP_INFO, ui::TIP_INFO_WAIT, nullptr);
        return;
    }
    tipShow();
}

// TIMER_TIP_INFO (uiWndProc): le informazioni tardano
static void tipOnInfoTimer() {
    if (T.waiting) tipShow();
    KillTimer(UI.hwnd, TIMER_TIP_INFO);
}

static void drawTooltip() {
    if (!T.visible) return;
    float pad = px(ui::TIP_PAD), lh = (float)F.lineH + px(ui::LINE_GAP), gap = px(ui::TIP_COL_GAP);
    float maxW = px(ui::TIP_MAX_W);
    PanelEnter e = panelEnter(T.shownAt, ui::DUR_TIP);
    float k = e.k;
    // Titolo su più righe se lungo (nomi di file lunghi: il punto del tooltip è leggerli interi), a
    // capo dopo l'ultimo spazio che ci sta, come le spiegazioni delle opzioni (DESIGN §4)
    std::vector<std::pair<int, int>> tl;
    {
        const wchar_t* s = T.title.c_str();
        int n = (int)T.title.size();
        for (int start = 0; start < n;) {
            int end = textLineEnd(s, n, start, maxW - pad * 2), e = end;
            while (e > start && s[e - 1] == L' ') e--; // lo spazio a fine riga non conta nella larghezza
            tl.push_back({ start, e - start });
            for (start = end; start < n && s[start] == L' '; start++) {}
        }
    }
    float labW = 0, valW = 0, titleW = 0;
    for (auto& l : tl) titleW = std::max(titleW, (float)textWidth(T.title.c_str() + l.first, l.second));
    for (auto& r : T.rows) {
        labW = std::max(labW, (float)textWidth(r.first.c_str(), (int)r.first.size()));
        valW = std::max(valW, (float)textWidth(r.second.c_str(), (int)r.second.size()));
    }
    float rowsW = labW > 0 ? labW + gap + valW : valW;
    float w = std::min(maxW, std::max(titleW, rowsW) + pad * 2);
    float h = pad * 2 + tl.size() * lh + (T.rows.empty() ? 0 : px(ui::TIP_ROWS_GAP) + T.rows.size() * lh) - px(ui::LINE_GAP);
    float x = T.mx + px(ui::TIP_OFFSET_X), y = T.my + px(ui::TIP_OFFSET_Y);
    float edge = px(ui::GAP_S); // mai a filo del bordo della finestra
    if (x + w > G.w - edge) x = std::max(edge, G.w - edge - w);
    if (y + h > G.h - edge) y = std::max(edge, T.my - h - px(ui::TIP_OFFSET_ABOVE));
    x = floorf(x); y = floorf(y) - e.dy;
    drawPanel(x, y, w, h, px(ui::R_S), k); // tooltip: 4 px, come in Windows 11 (sono piccoli)
    float ty = y + pad;
    for (auto& l : tl) { drawText(x + pad, ty, T.title.c_str() + l.first, l.second, fadeA(C_TEXT, k), x + w - pad); ty += lh; }
    if (!T.rows.empty()) ty += px(ui::TIP_ROWS_GAP);
    for (auto& r : T.rows) {
        float vx = x + pad + (labW > 0 && !r.first.empty() ? labW + gap : 0);
        if (!r.first.empty()) drawText(x + pad, ty, r.first, fadeA(C_DIM, k));
        drawText(r.first.empty() ? x + pad : vx, ty, r.second, fadeA(r.first.empty() ? C_DIM : C_TEXT, k), x + w - pad);
        ty += lh;
    }
}
