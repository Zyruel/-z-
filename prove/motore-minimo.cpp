// Il programma minimo del motore (prompt 081): include solo i file di core/, definisce i richiami
// (core/app-richiami.h) vuoti o minimi e apre una finestra con un pannello, un menu, un tooltip, un
// avviso e un'icona della shell. È la prova che il motore sta in piedi da solo: se un file di core/
// usa qualcosa di [z]f, qui non compila.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\motore-minimo.cpp /Ibuild /link /SUBSYSTEM:WINDOWS'
// (/Ibuild: gli shader precompilati da build.bat z-f; senza, si compilano all'avvio)
// Con zig, le opzioni di build_zig.bat più -Wno-unused-function: il programma non usa tutte le
// funzioni static del motore (workDrain, fontLineH…), e zig avvisa per ognuna; MSVC no.
// Uso: build\motore-minimo.exe
//   - il pannello al centro; il mouse fermo sopra: il tooltip
//   - clic sul pannello, tasto destro o Ctrl+M (dalla tabella delle scorciatoie): il menu
//   - le voci del menu: un avviso informativo, un avviso d'errore, chiudere la finestra
//   - F12: il pannello delle statistiche del motore
// Non scrive impostazioni: niente nella cartella dei dati (%APPDATA%\z-motore-minimo).

// --- chi è l'app (come l'id.h di un'app) -----------------------------------------------------------
#define ZF_VERSION L"0.0.0"
#define ZF_NAME L"[z] motore minimo"
#define ZF_FILE L"z-motore-minimo"
#define ZF_REPO L"Zyruel/-z-"
#define ZF_TAG L"z-motore-minimo-v"
#define ZF_TAG_OLD L"z-motore-minimo-v"
#define ZF_TAG_RELEASE ZF_TAG
#define ZF_ID L"z-motore-minimo"
#define ZF_LOG_NAME L"z-motore-minimo-log.txt"
#define ZF_ICON 1 // nessuna risorsa: Windows lascia la sua icona generica

#include "../core/base.h"
struct WinLiveExtra {};
#include "../core/work.h"
#include "../core/theme.h"
#include "../core/gfx.cpp"
#include "../core/text.cpp"
#include "../core/table.h"
struct MenuExtra {};
#include "../core/ui.h"
#include "../core/anim.h"
#include "../core/app-richiami.h"
#include "../core/icons.cpp"
#include "../core/shortcuts.cpp"
#include "../core/draw.cpp"
#include "../core/menu.cpp"
#include "../core/table-cols.cpp"
#include "../core/table-rows.cpp"
#include "../core/notice.h"
#include "../core/stats.cpp"
#include "../core/chrome.cpp"
struct WinStartExtra {};
#include "../core/windows.cpp"
#include "../core/settings.cpp"
#include "../core/update.cpp"
#include "../core/hybrid.cpp"
#include "../core/loop.cpp"
struct TooltipExtra {};
#include "../core/tooltip.cpp"
#include "../core/stato.cpp"

// --- lo stato della finestra ----------------------------------------------------------------------
enum { CMD_MENU = 1, CMD_INFO, CMD_ERROR, CMD_CLOSE }; // i comandi: voci del menu e tasti
enum { TIMER_NOTICE = 1 };                             // l'avviso scade: si ridisegna
enum { TIP_PANEL = 1 };                                // il tooltip del pannello

struct Mini : UiState {
    Notice note;
    float px0 = 0, py0 = 0, pw = 0, ph = 0; // il pannello, all'ultimo frame
    double panelAt = 0;                      // per la dissolvenza d'ingresso
};
static thread_local Mini* t_mini = nullptr;
#define M ZF_WIN(t_mini, "M")

static Shortcut kKeys[] = {
    { { K(CMD_MENU, KC, 'M') }, L"Apre il menu" },
    { { { L"F12", 0 } }, L"Mostra statistiche e tempi" },
};
static const ShortcutGroup kGroups[] = { { L"Prova", kKeys, (int)(sizeof(kKeys) / sizeof(kKeys[0])) } };
#undef K // la macro serve solo alla tabella: un K( scritto altrove non si espande in silenzio

static void layout() {
    UI.rowH = rowHeightNow();
    UI.statusH = UI.rowH;
    UI.sbW = px(ui::SCROLL_W);
    UI.padX = px(ui::PAD_X);
    UI.tabH = floorf(UI.rowH * ui::TAB_BAR);
    UI.capW = px(ui::CAPTION_W);
}

// Il pannello, fuori dalla parte coperta da F12 (a ciò che sta sotto F12 non arriva niente, DESIGN §7)
static bool inPanel(int x, int y) {
    if (UI.statsW > 0 && x >= UI.statsX && x < UI.statsX + UI.statsW && y >= UI.statsY && y < UI.statsY + UI.statsH) return false;
    return x >= M.px0 && x < M.px0 + M.pw && y >= M.py0 && y < M.py0 + M.ph;
}

static void menuOpenAt(float x, float y, bool key) {
    double t0 = nowMs();
    tipHide();
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    menuAdd(L"Mostra avviso informativo", CMD_INFO);
    menuAdd(L"Mostra avviso d'errore", CMD_ERROR);
    menuSep();
    menuAdd(L"Apri menu", CMD_MENU, false); // la scorciatoia accanto viene dalla tabella (shortcutFor)
    menuSep();
    menuAdd(L"Chiudi finestra", CMD_CLOSE);
    menuPlace(x, y, key, t0);
}

// --- i richiami del motore ------------------------------------------------------------------------
static void appDrawWindow(double dt, double) {
    float W = (float)G.w, H = (float)G.h;
    rect(0, 0, W, UI.tabH, C_TABBAR);
    drawText(UI.padX, floorf((UI.tabH - F.lineH) * 0.5f), ZF_NAME, C_DIM);
    chromeFrame(dt);
    drawChromeSys();

    // Il pannello, con una voce e un'icona della shell (quella dei .txt, chiesta su un thread)
    PanelEnter e = panelEnter(M.panelAt, ui::DUR_MENU);
    M.pw = floorf(W * 0.5f);
    M.ph = UI.rowH * 4;
    M.px0 = floorf((W - M.pw) * 0.5f);
    M.py0 = floorf((H - M.ph) * 0.5f) + e.dy;
    drawPanel(M.px0, M.py0, M.pw, M.ph, px(ui::R_M), e.k);
    float tx = M.px0 + UI.padX, ty = M.py0 + floorf((UI.rowH - F.lineH) * 0.5f);
    if (const IconEntry* ie = iconForKey(L".txt", L"file.txt", FILE_ATTRIBUTE_NORMAL, true, false))
        drawIcon(tx, M.py0 + floorf((UI.rowH - I.size) * 0.5f), *ie, fadeA(C_ICON, e.k));
    drawText(tx + I.size + px(ui::GAP_M), ty, L"Un pannello del motore (drawPanel)", fadeA(C_TEXT, e.k));
    drawText(tx, ty + UI.rowH, L"Clic, tasto destro o " + std::wstring(shortcutFor(CMD_MENU)) + L": il menu", fadeA(C_DIM, e.k));
    drawText(tx, ty + UI.rowH * 2, L"Mouse fermo qui: il tooltip", fadeA(C_DIM, e.k));
    drawText(tx, ty + UI.rowH * 3, L"F12: le statistiche", fadeA(C_DIM, e.k));

    // L'avviso, in basso
    if (!M.note.text.empty() && nowMs() < M.note.until)
        drawText(UI.padX, H - UI.statusH + floorf((UI.statusH - F.lineH) * 0.5f), M.note.text, M.note.info ? C_ACCENT : C_ERR);

    if (UI.showStats) drawStats(W, UI.tabH, H - UI.statusH);
    else UI.statsW = 0;
    if (UI.menu.open) drawMenu(dt);
    else drawTooltip();
}
static bool appAnimating() { return false; }
static void appAnimEnd() {}
static bool appFrameHold() { return false; }
static void appFrameBegin(double) {}

static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (UI.menu.open) {
            int h = menuInside(x, y) ? menuHit(x, y) : -1;
            if (h != UI.menu.hot) { UI.menu.hot = h; UI.dirty = true; }
            return 0;
        }
        if (!inPanel(x, y)) { if (T.kind) tipHide(); return 0; }
        if (GetForegroundWindow() != hwnd) { if (T.kind) tipHide(); return 0; } // il tooltip solo a finestra attiva (DESIGN §8)
        if (T.kind != TIP_PANEL) { // il mouse entra: il tooltip dopo TIP_DELAY fermo
            T.kind = TIP_PANEL;
            T.mx = x;
            T.my = y;
            SetTimer(hwnd, TIMER_TIP, ui::TIP_DELAY, nullptr);
        } else if (!T.visible) {
            T.mx = x;
            T.my = y;
            SetTimer(hwnd, TIMER_TIP, ui::TIP_DELAY, nullptr); // ancora in movimento: si riparte
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        tipHide(); // il tooltip sparisce a ogni clic, tasto o rotellina (DESIGN §8)
        if (UI.menu.open) {
            if (menuInside(x, y)) menuExec(menuHit(x, y));
            else menuClose();
            return 0;
        }
        if (inPanel(x, y)) menuOpenAt((float)x, (float)y, false);
        return 0;
    }
    case WM_RBUTTONDOWN:
    case WM_MOUSEWHEEL:
        tipHide();
        return 0;
    case WM_RBUTTONUP: { // il menu del pannello, come col clic; fuori niente
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (!UI.menu.open && inPanel(x, y)) menuOpenAt((float)x, (float)y, false);
        return 0;
    }
    case WM_KEYDOWN: {
        tipHide();
        if (UI.menu.open) { menuKey(wp); return 0; }
        if (wp == VK_F12) { UI.showStats = !UI.showStats; UI.statsOpenedAt = nowMs(); UI.dirty = true; return 0; }
        int mods = (GetKeyState(VK_CONTROL) < 0 ? KC : 0) | (GetKeyState(VK_SHIFT) < 0 ? KS : 0) | (GetKeyState(VK_MENU) < 0 ? KA : 0);
        if (shortcutCmd((UINT)wp, mods) == CMD_MENU) menuOpenAt(M.px0 + UI.padX, M.py0 + M.ph, true);
        return 0;
    }
    case WM_TIMER:
        if (wp == TIMER_NOTICE) { // il timer di Windows può arrivare qualche ms prima della scadenza: si riprova
            KillTimer(hwnd, TIMER_NOTICE);
            double left = M.note.until - nowMs();
            if (left > 0) SetTimer(hwnd, TIMER_NOTICE, (UINT)left + 1, nullptr);
            UI.dirty = true;
        }
        return 0;
    case WM_KILLFOCUS: // un'altra app davanti: tooltip e menu si chiudono, come in [z]f
        tipHide();
        menuClose();
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
static void appInput(UINT, WPARAM, LPARAM) {}
static void appResized() { layout(); }
static void appDpiChanged() { layout(); }
static void appStatsRows(StatsRows& s, int part) {
    if (part == STATS_TOP) s.head(L"Motore minimo");
}
static bool appTitleHit(int, int) { return false; }
static void appTitleNcMouse() {}
static bool appBusy() { return false; }
static void appDeviceChanged(Gfx&, bool) {}
static void appSettingsText(std::string&, std::string*) {}
static void appSettingsApply(const std::wstring&, const std::wstring&) {}
static void appSettingsSaving() {}
static void appSettingsOtherBefore() {}
static void appSettingsOther(bool font) { if (font) layout(); }
static void appFontSize(int px) { F.px = px; fontCreate(UI.scale); layout(); }
static bool appSlowPath(const std::wstring&) { return false; } // qui nessun aggiornamento lo chiede
static std::string appRestartSave() { return std::string(); }
static std::wstring appRestartArgs() { return std::wstring(); }
static void appItemIcon(int, const std::wstring*, bool, float, float, float, float) {}
static bool appRowShowEnd(uint32_t) { return false; } // qui nessuna tabella
static void appMenuExec(int i) {
    int id = UI.menu.items[i].id;
    menuClose();
    if (id == CMD_INFO) notice(L"Avviso informativo mostrato (noticeSet)", true);
    else if (id == CMD_ERROR) notice(L"Avviso d'errore mostrato (noticeSet)", false);
    else if (id == CMD_CLOSE) PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
}
static void appMenuOpened() {}
static void appMenuFrame(double) {}
static float appMenuItemDraw(int, float, float, float textEnd, bool) { return textEnd; }
static bool appMenuKey(WPARAM) { return false; }
static const ShortcutGroup* appShortcuts(int& n) { n = (int)(sizeof(kGroups) / sizeof(kGroups[0])); return kGroups; }
static bool appTipWait() { return false; }
static bool appTipBuild() {
    if (T.kind != TIP_PANEL) return false;
    T.rows.clear(); // tipShow non le svuota: ogni volta si rifanno
    T.title = L"Il tooltip del motore";
    tipRow(L"Da", L"core/tooltip.cpp (tipRow)");
    tipRow(L"Menu", shortcutsOf(CMD_MENU));
    return true;
}
static void appTipHide() {}
static void notice(const std::wstring& text, bool info) {
    noticeSet(M.note, text, info);
    SetTimer(UI.hwnd, TIMER_NOTICE, info ? ui::NOTICE_INFO : ui::NOTICE_ERROR, nullptr);
    UI.dirty = true;
}

// --- avvio ----------------------------------------------------------------------------------------
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    typedef BOOL(WINAPI * PFN_Ctx)(HANDLE);
    if (PFN_Ctx setCtx = (PFN_Ctx)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext"))
        setCtx((HANDLE)(LONG_PTR)-4); // PER_MONITOR_AWARE_V2
    themeStart();
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = uiWindowProc; // i messaggi comuni del motore, poi appWndProc
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = themeBrush();
    wc.lpszClassName = ZF_ID;
    RegisterClassExW(&wc);
    viewRegister(inst, wc.hbrBackground);
    saveInit();
    winsInit();

    // Lo stato della finestra: quello dell'app (con dentro UiState), poi quello del motore
    t_mini = new Mini();
    t_ui = t_mini;
    coreStateNew();
    UI.inst = inst;
    UI.stMain = winAgeMs();

    HDC sdc = GetDC(nullptr);
    float sys = GetDeviceCaps(sdc, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, sdc);
    UI.hwnd = CreateWindowExW(0, ZF_ID, ZF_NAME, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                              (int)(ui::WINDOW_W * sys), (int)(ui::WINDOW_H * sys), nullptr, nullptr, inst, nullptr);
    if (!UI.hwnd) return 1;
    SetWindowPos(UI.hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    UI.themeLight = g_themeLight != 0;
    themeWindow(UI.hwnd);
    UI.viewWnd = createView(UI.hwnd);
    InterlockedExchangePointer(&g_mainHwnd, UI.hwnd); // l'avvio ibrido: WARP, poi la GPU
    UI.scale = GetDpiForWindow(UI.hwnd) / 96.0f;
    ShowWindow(UI.hwnd, SW_SHOWDEFAULT);
    UpdateWindow(UI.hwnd);
    UI.stWindow = winAgeMs();
    if (!winGfxStart(true)) { MessageBoxW(UI.hwnd, L"Direct3D 11 non parte.", ZF_NAME, MB_ICONERROR); return 1; }
    UI.stGfx = winAgeMs();
    fontCreate(UI.scale);
    UI.stFont = UI.stWait = winAgeMs(); // nessuna prima lettura da aspettare
    iconInit();
    iconSetScaled();
    layout();
    RECT rc;
    GetClientRect(UI.hwnd, &rc);
    gfxResize(rc.right, rc.bottom);
    M.panelAt = nowMs();
    UI.dirty = true;
    bool first = true;
    for (bool drew = false; loopStep(&drew);)
        if (drew && first) { first = false; UI.stFirst = winAgeMs(); winIconSet(); }
    coreStateFree();
    stateDelete(t_mini);
    t_ui = nullptr;
    logFlush();
    return 0;
}
