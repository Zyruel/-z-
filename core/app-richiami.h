// I richiami: ciò che il motore chiede all'app, con un nome fisso. Ogni app li definisce nella sua
// unity build; la chiamata è diretta, senza puntatori a funzione sul percorso del frame. Un'app che
// non ne definisce uno non compila. Accanto a ognuno: chi lo chiama nel motore.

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
