// I richiami: ciò che il motore chiede all'app, con un nome fisso. Ogni app li definisce nella sua
// unity build; la chiamata è diretta, senza puntatori a funzione sul percorso del frame. Un'app che
// non ne definisce uno non compila. Accanto a ognuno: chi lo chiama nel motore.

// Frame (core/loop.cpp)
static void appDrawWindow(double dt, double now); // render: il contenuto della finestra, dal fondo già pulito e dai quad già mappati
static bool appAnimating();                     // animating: un'animazione dell'app vuole un altro frame (oltre a UI.animActive)
static void appAnimEnd();                       // render, GPU persa: le animazioni dell'app arrivano subito alla fine (nessun frame le porta avanti)
static bool appFrameHold();                     // render: true se l'app non può disegnare adesso (si disegna dopo, con UI.dirty)
static void appFrameBegin(double dt);           // render: prima del disegno, le animazioni e il layout dell'app

// Messaggi della finestra (core/loop.cpp, uiWindowProc)
static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // i messaggi che il motore non ha gestito (uiWndProc false)
static void appInput(UINT msg, WPARAM wp, LPARAM lp); // un messaggio di mouse o tastiera, o un clic nella barra del titolo, prima di tutto il resto
static void appResized();                       // WM_SIZE: misura nuova (menu chiuso, swapchain già alla misura), prima del frame
static void appDpiChanged();                    // WM_DPICHANGED: scala e carattere già nuovi; l'app rifà le sue misure, prima dell'icona della finestra

// Pannello F12 (core/stats.cpp)
struct StatsRows;
static void appStatsRows(StatsRows& s, int part); // drawStats: le righe dell'app nel punto part (StatsPart)

// Cornice (core/chrome.cpp)
static bool appTitleHit(int x, int y);          // chromeNcHitTest: il punto della barra del titolo è dell'app (un suo pulsante, una scheda); false: spazio vuoto, trascina la finestra
static void appTitleNcMouse();                  // chromeNcMouse: il mouse si muove nella barra fuori dall'area client, o ne esce

// GPU (core/hybrid.cpp)
static bool appBusy();                          // onGpuReady: l'utente sta usando la finestra (in [z]f un trascinamento): il passaggio alla GPU aspetta
static void appDeviceChanged(Gfx& old, bool kept); // onGpuReady, gpuAdopt: la finestra è passata a un device nuovo (G): l'app rifà le sue risorse; kept: old è ancora valido e si può copiare

// Finestre del processo (core/windows.cpp)
static void settingsMerge(std::string& into, const std::string& lines); // winsShare: le righe cambiate sopra le altre (finché le impostazioni sono dell'app, 081)

// Disegno (core/draw.cpp)
static void appItemIcon(int icon, const std::wstring* path, bool dim, float x, float y, float ih, float k); // drawPanelItem: le icone 1, 2, 4 (cartella, unità, file) di una voce, alte ih da y
static int appIconSize();                       // drawPanelItem, menuPlace: il lato delle icone delle voci in pixel (fino a quando le icone sono dell'app)

// Menu (core/menu.cpp)
static void appMenuExec(int i);                 // menuExec: la voce i, attiva, è stata scelta
static void appMenuOpened();                    // menuPlace: il menu si apre (l'app toglie i suoi hover, si segna da dove)
static void appMenuFrame(double dt);            // drawMenu: una volta per frame, prima delle voci
static float appMenuItemDraw(int i, float y, float k, float textEnd, bool over); // drawMenu: la voce i; over false prima del fondo (< 0: l'app ha disegnato la riga), true dopo il fondo; restituisce dove finisce l'etichetta
static bool appMenuKey(WPARAM vk);              // menuKey: un tasto a menu aperto, prima del motore (true: preso)
static const wchar_t* shortcutFor(int menuId);  // menuAdd: la scorciatoia della voce (finché la tabella delle scorciatoie è dell'app)

// Tooltip (core/tooltip.cpp)
static bool appTipBuild();                      // tipShow: titolo e righe del tooltip di T.kind (false: niente da mostrare)
static void appTipHide();                       // tipHide: il tooltip si chiude (l'app lascia i lavori che servivano solo a lui)

// Avvisi (core/notice.h)
static void notice(const std::wstring& text, bool info); // l'avviso nella barra di stato: l'app sa dove si mostra (noticeSet)
