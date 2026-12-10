// [z]f — tema: colori, misure e tempi dell'interfaccia. Le regole d'uso sono in DESIGN.md.
//
// Ogni valore visivo ha un nome qui. Il codice nuovo usa questi nomi, mai numeri sparsi;
// i valori sparsi rimasti nel codice più vecchio si migrano quando si tocca quel codice.
// Le misure sono pixel a scala 100%: nel codice si usano con px() (moltiplica per la scala DPI
// e arrotonda per difetto, così i bordi cadono su pixel interi).

// --- colori -----------------------------------------------------------------------------
// Due temi, scuro e chiaro: ogni colore ha il suo valore in tutti e due, sulla stessa riga, così
// un colore nuovo (anche quelli della sintassi dell'anteprima) nasce già con la coppia e non si
// dimentica un tema. Il codice usa i nomi C_* come sempre: sono variabili che themeColors (qui
// sotto) riempie con la colonna del tema in uso, chiamata da themeApply (settings.cpp, sezione
// "tema") sul thread UI.
// I commenti stanno tra /* */ perché un // si mangerebbe la riga dopo (continua con \).
// I contrasti scritti sono del tema scuro; nel chiaro si sono tenuti gli stessi rapporti.
//
// Superfici, nello scuro dalla più scura: barre di contorno → sfondo → barre → menu. Nel chiaro lo
// sfondo è il più chiaro e le barre sono un po' più scure. Gli stati del mouse nel chiaro sono
// nero trasparente: si vedono uguali su sfondo, barre e barra laterale, che lì sono più vicini.
//   nome               scuro                              chiaro
#define ZF_COLORS(X) \
    X(C_INPUT,          rgba(0x14, 0x15, 0x17),            rgba(0xe8, 0xe8, 0xe8))         /* fondo delle caselle di testo (nei due temi più scuro di ciò che lo circonda: bianco su C_MENU non si vedeva) */ \
    X(C_TABBAR,         rgba(0x17, 0x18, 0x1a),            rgba(0xeb, 0xeb, 0xeb))         /* barra schede e barra laterale */ \
    X(C_BG,             rgba(0x1b, 0x1c, 0x1e),            rgba(0xff, 0xff, 0xff))         /* sfondo della lista */ \
    X(C_HEADER,         rgba(0x20, 0x21, 0x24),            rgba(0xfa, 0xfa, 0xfa))         /* intestazione delle colonne */ \
    X(C_BAR,            rgba(0x23, 0x24, 0x27),            rgba(0xf5, 0xf5, 0xf5))         /* barra del percorso, di stato, scheda attiva */ \
    X(C_MENU,           rgba(0x27, 0x28, 0x2c),            rgba(0xf5, 0xf5, 0xf5))         /* menu, tooltip, pannelli sovrapposti */ \
    X(C_LINE,           rgba(0x30, 0x32, 0x36),            rgba(0xdc, 0xdc, 0xdc))         /* separatori e bordi (1 px) */ \
    X(C_SHADOW,         rgba(0, 0, 0, 90),                 rgba(0, 0, 0, 40))              /* ombra dei pannelli sovrapposti */ \
    /* Stati */ \
    X(C_HOVER,          rgba(0x29, 0x2b, 0x2f),            rgba(0, 0, 0, 18))              /* sotto il mouse */ \
    X(C_HOVER_STRONG,   rgba(0x3a, 0x3d, 0x42),            rgba(0, 0, 0, 38))              /* sotto il mouse, su un controllo piccolo (×) */ \
    X(C_HOVER_PANEL,    rgba(0x33, 0x35, 0x39),            rgba(0, 0, 0, 20))              /* sotto il mouse nei pannelli sovrapposti: su C_MENU si vede quanto C_HOVER su C_BG (1,2:1) */ \
    X(C_SEL,            rgba(0x1c, 0x3d, 0x5a),            rgba(0xcc, 0xe4, 0xf7))         /* selezionato / corrente */ \
    X(C_SEL_HOVER,      rgba(0x23, 0x4a, 0x6b),            rgba(0xbb, 0xdb, 0xf4))         /* selezionato e sotto il mouse */ \
    X(C_SEL_EDGE,       rgba(0x3a, 0x8e, 0xd0),            rgba(0x00, 0x78, 0xd4))         /* cursore da tastiera */ \
    X(C_SEL_TEXT,       rgba(0x2a, 0x5f, 0x93),            rgba(0x99, 0xc9, 0xef))         /* selezione dentro una casella di testo, e nel testo dell'anteprima che ha la tastiera */ \
    X(C_MARQUEE,        rgba(0x3a, 0x8e, 0xd0, 48),        rgba(0x00, 0x78, 0xd4, 40))     /* fondo del rettangolo di selezione (C_SEL_EDGE trasparente) */ \
    X(C_SCROLL,         rgba(0x4a, 0x4d, 0x52),            rgba(0xb4, 0xb4, 0xb4))         /* barra di scorrimento, barra d'uso */ \
    /* Testo: la gerarchia si fa con il colore, non con dimensione o grassetto */ \
    X(C_TEXT,           rgba(0xdc, 0xdc, 0xdc),            rgba(0x1b, 0x1b, 0x1b))         /* primario */ \
    X(C_DIM,            rgba(0x8c, 0x8f, 0x94),            rgba(0x5f, 0x62, 0x66))         /* secondario (date, etichette, scorciatoie) */ \
    X(C_DIM_SEL,        rgba(0xb0, 0xb3, 0xb8),            rgba(0x45, 0x48, 0x4c))         /* secondario su una voce selezionata: C_DIM lì è 3,5:1 (2,9 sotto il mouse), questo 5,4 e 4,4 */ \
    X(C_FAINT,          rgba(0x62, 0x65, 0x6a),            rgba(0x9a, 0x9d, 0xa1))         /* terziario, disattivato, file nascosti */ \
    X(C_ACCENT,         rgba(0x4a, 0xa3, 0xff),            rgba(0x00, 0x5f, 0xb8))         /* attivo, informazione, filtro */ \
    X(C_ERR,            rgba(0xff, 0x6b, 0x6b),            rgba(0xc4, 0x2b, 0x1c))         /* errore, spazio quasi esaurito */ \
    /* Segnaposto delle icone (prima che arrivi l'icona vera) */ \
    X(C_FOLDER,         rgba(0xe8, 0xb8, 0x4a),            rgba(0xe0, 0xa8, 0x30)) \
    X(C_FILE,           rgba(0x8a, 0x90, 0x98),            rgba(0xa8, 0xad, 0xb4)) \
    /* Icone e immagini (texture): il colore le moltiplica, quindi il bianco le disegna come sono. */ \
    /* I file nascosti hanno l'icona al 43% di opacità. Uguali nei due temi */ \
    X(C_ICON,           rgba(0xff, 0xff, 0xff),            rgba(0xff, 0xff, 0xff)) \
    X(C_ICON_HIDDEN,    rgba(0xff, 0xff, 0xff, 110),       rgba(0xff, 0xff, 0xff, 110)) \
    /* Elementi singoli */ \
    X(C_CLOSE,          rgba(0xc4, 0x2b, 0x1c),            rgba(0xc4, 0x2b, 0x1c))         /* pulsante chiudi della finestra sotto il mouse (il rosso di Windows) */ \
    X(C_ON_CLOSE,       rgba(0xff, 0xff, 0xff),            rgba(0xff, 0xff, 0xff))         /* il suo simbolo */ \
    X(C_KNOB_ON,        rgba(0x10, 0x10, 0x10),            rgba(0xff, 0xff, 0xff))         /* pallino di un interruttore acceso, sul fondo C_ACCENT */ \
    X(C_SEL_EDGE_PARENT, rgba(0x3a, 0x8e, 0xd0, 153),      rgba(0x00, 0x78, 0xd4, 153))    /* pillola dell'unità che contiene la cartella aperta (C_SEL_EDGE al 60%) */ \
    X(C_ACCENT_60,      rgba(0x4a, 0xa3, 0xff, 153),       rgba(0x00, 0x5f, 0xb8, 153))    /* guida scelta di una scheda trascinata (C_ACCENT al 60%) */ \
    /* Sintassi nell'anteprima formattata (JSON, e XML con gli stessi: SYN_TAG, SYN_ATTR, SYN_ENTITY in */ \
    /* preview.cpp): punteggiatura e commenti in C_DIM, il resto C_TEXT. */ \
    /* Contrasti su C_BG: scuro 11,4 6,5 10 5,8; chiaro 7,7 7,8 4,6 8,6 */ \
    X(C_SYN_KEY,        rgba(0x9c, 0xdc, 0xfe),            rgba(0x04, 0x51, 0xa5))         /* chiave di un oggetto */ \
    X(C_SYN_STRING,     rgba(0xce, 0x91, 0x78),            rgba(0xa3, 0x15, 0x15))         /* stringa */ \
    X(C_SYN_NUMBER,     rgba(0xb5, 0xce, 0xa8),            rgba(0x09, 0x86, 0x58))         /* numero */ \
    X(C_SYN_LITERAL,    rgba(0x56, 0x9c, 0xd6),            rgba(0x00, 0x00, 0xff))         /* true, false, null */ \
    X(C_CODE,           rgba(0x23, 0x24, 0x27),            rgba(0xee, 0xee, 0xee))         /* fondo del codice nel Markdown letto (scuro come C_BAR; chiaro più scuro di F5F5F5, che sul bianco non si vedeva) */

#define X(name, dark, light) static uint32_t name = dark;
ZF_COLORS(X)
#undef X

// Tema scelto nelle opzioni (il campo theme dello stato dell'app): come Windows (predefinito), scuro, chiaro
enum { THEME_SYSTEM, THEME_DARK, THEME_LIGHT, THEME_COUNT };

// Tema in uso: false scuro, true chiaro. Lo legge anche il thread del menu completo della shell
// (enableDarkMenus), per questo è atomico
static volatile LONG g_themeLight = 0;

// Riempie i colori con la colonna del tema. Prima delle finestre (themeStart) o dal thread di una
// finestra con g_themeLock (themeApply): i colori sono del processo
static void themeColors(bool light) {
#define X(name, dark, lt) name = light ? lt : dark;
    ZF_COLORS(X)
#undef X
    InterlockedExchange(&g_themeLight, light ? 1 : 0);
}

namespace ui {
// --- misure (px a scala 100%) -----------------------------------------------------------
constexpr float GAP_XS = 2, GAP_S = 4, GAP_M = 8, GAP_L = 12, GAP_XL = 16; // spaziature
constexpr float EDGE = 2;          // barre d'accento: cursore, scheda attiva, barra d'uso
// Angoli arrotondati come in Windows 11 (Fluent): 8 px per i contenitori sovrapposti (menu,
// pannelli, schede), 4 px per gli elementi nella pagina (righe, pulsanti, campi) e per i tooltip
constexpr float R_S = 4, R_M = 8;
constexpr float PILL_W = 3;        // indicatore del cursore: pillola verticale come in Windows 11
// Altezza riga = altezza del testo + ROW_EXTRA. Eccezione voluta a px(): si arrotonda al più vicino
// (layout, app.cpp), che dà comunque pixel interi; per difetto le righe sarebbero 1 px più basse a
// 150%, 175% e 250%, rispetto a come [z]f è sempre stato
constexpr float ROW_EXTRA = 9;
constexpr float PATH_BAR = 1.45f;  // altezza della riga del percorso, in righe
constexpr float TAB_BAR = 1.35f;   // altezza della barra del titolo (schede), in righe
constexpr float TAB_TOP = 5;       // spazio sopra le schede, nella barra del titolo
constexpr float CAPTION_W = 46;    // pulsanti riduci/ingrandisci/chiudi (come in Windows)
constexpr float NAV_W = 1.25f;     // pulsanti della riga del percorso (← → ↑ ☆ ◨), in righe
constexpr float NAV_MENU_W = 0.75f; // ˅ accanto a ◨ (posizione dell'anteprima), in righe: metà pulsante doppio
constexpr float DRAG_MIN = 48;     // spazio minimo per trascinare la finestra nella barra del titolo
constexpr float PROFILE_NAME_MAX = 160; // pulsante dei profili: il nome del profilo in uso, al massimo (poi "…")
constexpr float PROFILE_MENU_W = 220;   // tendina dei profili, larghezza minima: la casella del nome ci sta
constexpr float PAD_X = 12;        // margine orizzontale dei contenuti
constexpr float SCROLL_W = 10, THUMB_MIN = 24;
// Barra laterale: larghezza predefinita e minima (impostazioni.txt la cambia), massima in frazione della finestra
constexpr float SIDE_W = 210, SIDE_MIN = 150, SIDE_MAX = 0.35f;
// Riquadri (DESIGN §7): la misura sotto cui un riquadro non scende, larghezza e altezza.
// Ci stanno una scheda col suo +, ← → ↑ con qualche segmento del percorso e ☆ ˅ ◨, l'intestazione,
// qualche riga e la barra in fondo; sotto, "Dividi" non divide e un avviso lo dice
constexpr float PANE_MIN_W = 340, PANE_MIN_H = 240;
constexpr float SIDE_PAD = 10;     // barra laterale: margine orizzontale delle voci
constexpr float SIDE_SECTION_H = 1.25f; // barra laterale: titolo di sezione ("Preferiti"), in righe
constexpr float SIDE_INDENT = 16;  // barra laterale: rientro dei preferiti sotto il titolo e delle unità sotto "Questo PC" (un livello dell'albero)
constexpr float DATE_W = 150, SIZE_W = 100;     // colonne: larghezze predefinite (impostazioni.txt le cambia); DATE_W anche Data creazione
constexpr float TYPE_W = 110, ATTR_W = 80;      // colonne Tipo (ci sta "Percorso di rete" di Questo PC) e Attributi
constexpr float LINK_W = 300;      // colonna Destinazione (cartelle con collegamenti): larghezza predefinita
constexpr float LINK_MAX = 0.5f;   // colonna Destinazione: al massimo questa frazione dello spazio tra l'inizio della lista e la colonna dopo (mai più larga di Nome)
constexpr float COL_MIN = 48;      // colonne dopo Nome: larghezza minima
constexpr float COL_NAME_MIN = 160; // spazio minimo della colonna Nome, dall'inizio della lista
constexpr float COL_GRIP = 4;      // bordo tra due colonne: fascia per afferrarlo, per lato
constexpr float GROUP_GAP = 8;     // gruppi della lista: spazio prima di ogni gruppo tranne il primo, lungo l'asse dello scorrimento
constexpr float TAB_MIN = 70, TAB_MAX = 220;    // larghezza di una scheda
constexpr float TAB_TEXT_X = 10;   // titolo della scheda: margine a sinistra
constexpr float TAB_SEP_INSET = 6; // separatore tra due schede: staccato di tanto da sopra e da sotto
constexpr float TAB_PLUS_W = 1.2f, TAB_CLOSE_W = 0.9f; // pulsanti + e × delle schede, in righe
constexpr float TAB_CLOSE_INSET_Y = 3; // fondo della × sotto il mouse: rientro in alto e in basso
constexpr float MENU_PAD_X = 14, MENU_PAD_Y = 5, MENU_SEP = 9, MENU_KEYS_GAP = 40;
constexpr float TIP_PAD = 10, TIP_MAX_W = 520, TIP_COL_GAP = 14, TIP_OFFSET_X = 12, TIP_OFFSET_Y = 22;
constexpr float TIP_ROWS_GAP = 6, TIP_OFFSET_ABOVE = 10; // tooltip: tra titolo e righe; sopra il mouse se sotto non c'è posto
constexpr float STATS_W = 440;     // pannello F12
// Pannello delle opzioni: misura massima, spazio dal bordo della finestra, distanza minima dall'alto
constexpr float OPT_W = 640, OPT_H = 720, OPT_MARGIN = 48, OPT_TOP_MIN = 24;
constexpr float OPT_VALUE_W = 56, OPT_FACE_W = 170, OPT_SEARCH_W = 240; // "13 px", nome del carattere, ricerca
constexpr float SWITCH_W = 32, SWITCH_H = 16, SWITCH_KNOB_INSET = 3; // interruttore (come Windows 11)
constexpr float FIELD_PAD = 6;     // margine interno delle caselle di testo
constexpr float GOTO_W = 600;      // pannello "Vai a": larghezza massima
constexpr int GOTO_ROWS = 12;      // pannello "Vai a": voci visibili prima di scorrere
constexpr float GOTO_NAME_MAX = 0.6f; // pannello "Vai a": spazio massimo del nome, il resto al percorso
constexpr float SHADOW_X = 2, SHADOW_Y = 3;     // ombra dei pannelli sovrapposti
constexpr float ENTER_DY = 4;      // pannelli che compaiono: partono qualche pixel più in alto/basso
// Cartella nuova che entra: parte LIST_ENTER_DY più in basso e al 25% di opacità (lo sfondo la copre
// al 75%); cambiando scheda la dissolvenza parte da LIST_FADE_TAB (55% di opacità)
constexpr float LIST_ENTER_DY = 6, LIST_ENTER_COVER = 0.75f, LIST_FADE_TAB = 0.4f;
constexpr float FILTER_W = 300, FILTER_MAX = 0.4f; // campo del filtro: larghezza, massimo in frazione della barra di stato
constexpr float FILTER_MIN = 2;   // sotto questa larghezza, in altezze del campo, il filtro non si disegna (lista stretta)
constexpr float MENU_KEYBOARD_X = 48; // menu aperto da tastiera sullo sfondo o in elenco: distanza dall'inizio della lista
constexpr float WINDOW_W = 1000, WINDOW_H = 680;   // finestra nuova
constexpr float WINDOW_MIN_W = 420, WINDOW_MIN_H = 240;
constexpr float ICON_FONT = 1.15f; // font delle icone (⚙, ←, ×…): un po' più grande del testo, come nelle app di Windows
constexpr float LINE_GAP = 3;      // interlinea del testo su più righe (tooltip, testo nell'anteprima)
constexpr float LIST_ICON = 16;    // icone della shell in lista, barra laterale e menu (arrotondate alla scala DPI)
// Segnaposto delle icone in lista (prima che arrivi l'icona vera), in frazioni del lato dell'icona:
// cartella = linguetta (da PH_TAB_Y, larga PH_TAB_W, alta PH_TAB_H) più corpo (da PH_BODY_Y, largo
// tutto il lato, alto il lato meno PH_BODY_CUT); file = foglio (da PH_FILE_X, largo PH_FILE_W, alto tutto)
constexpr float PH_TAB_Y = 0.12f, PH_TAB_W = 0.45f, PH_TAB_H = 0.2f;
constexpr float PH_BODY_Y = 0.25f, PH_BODY_CUT = 0.3f;
constexpr float PH_FILE_X = 0.15f, PH_FILE_W = 0.7f;
// Pannello di anteprima: larghezza (a destra) e altezza (in basso) predefinite e minime
// (impostazioni.txt le cambia), massime in frazione della finestra; in basso la lista sopra tiene
// almeno PREVIEW_LIST_ROWS righe; icona grande per i file senza anteprima
constexpr float PREVIEW_W = 360, PREVIEW_MIN = 220, PREVIEW_MAX = 0.5f;
constexpr float PREVIEW_H = 280, PREVIEW_HMIN = 140;
constexpr int PREVIEW_LIST_ROWS = 4;
constexpr float PREVIEW_ICON = 96;
constexpr int PREVIEW_TAB = 4; // tabulazione nel testo dell'anteprima, in spazi (monoAdv)
// Nodi richiudibili nell'anteprima formattata: quadratino con + o − in una colonna a sinistra del
// testo, larga NODE_BOX + GAP_M; segno a GAP_XS dal bordo del quadratino
constexpr float NODE_BOX = 9;
// Nodo XML chiuso con un tag che chiude troppo largo: la parte dello spazio che il tag che chiude ha
// almeno, il resto al testo prima (tutti e due tagliati con "…")
constexpr float XML_CLOSE_SHARE = 0.5f;
// Markdown letto nell'anteprima (DESIGN.md §7): titoli di livello 1 e 2 in multipli del testo; rientro
// di un livello di elenco o di citazione, che è anche la colonna del segno di una voce
constexpr float MD_H1 = 1.5f, MD_H2 = 1.25f;
constexpr float MD_INDENT = 24;
// Vista a icone: lato del riquadro delle miniature per ogni livello di zoom, da 20% a 100% (Ctrl+rotellina;
// Ctrl+Shift+4/5/6 portano a 40, 70 e 100%: ZOOM_SMALL, ZOOM_MEDIUM, ZOOM_LARGE in app.h); icona
// dei file senza miniatura in frazione del riquadro; righe del nome sotto la miniatura
constexpr float THUMB_PX[9] = { 64, 80, 96, 112, 128, 160, 192, 224, 256 };
constexpr float THUMB_ICON = 0.5f;
constexpr int GRID_NAME_LINES = 2;
constexpr float LIST_COL_W = 300;  // vista Elenco (zoom 10%): larghezza di una colonna di voci
// Anello di punti di un lavoro in corso (controllo dell'aggiornamento): punti fermi, ne gira solo
// la luminosità, come l'anello di avanzamento di Windows. Diametro in frazione dell'icona
constexpr int SPIN_DOTS = 8;
constexpr float SPIN_DOT = 3, SPIN_SIZE = 1.0f, SPIN_MIN_ALPHA = 0.2f;
// Pallino su ⚙ quando c'è una versione nuova pronta: diametro, distanza dall'angolo in alto a destra
constexpr float BADGE = 6, BADGE_INSET = 8;

// --- testo ------------------------------------------------------------------------------
constexpr int FONT_PX = 13, FONT_MIN = 10, FONT_MAX = 24; // una sola dimensione in tutta l'interfaccia

// --- movimento (ms) ---------------------------------------------------------------------
// Costanti di tempo per gli avvicinamenti esponenziali (al 95% in circa 3×)
constexpr float TAU_HOVER_IN = 20, TAU_HOVER_OUT = 50; // evidenziazione al passaggio del mouse
constexpr float TAU_CURSOR = 24;   // cursore che scivola tra le righe
constexpr float TAU_LIST_IN = 35;  // cartella nuova che entra
constexpr float TAU_TAB_LINE = 30; // indicatore della scheda attiva
constexpr float TAU_SCROLL = 45;   // scorrimento con la rotellina
constexpr int WHEEL_LINES = 3;     // righe per scatto della rotellina (lista, menu, pannelli; non Icone ed Elenco, che scorrono di una riga o colonna di voci)
// Durate fisse (ease-out)
constexpr float DUR_MENU = 90, DUR_TIP = 80, DUR_ICON = 110;
// Unica animazione continua (DESIGN.md §5): un giro dell'anello di punti, mentre un lavoro è in
// corso e almeno per un giro (un lavoro breve non è un lampo)
constexpr float SPIN_PERIOD = 900;
// Tooltip e avvisi
constexpr int TIP_DELAY = 500, TIP_DELAY_NEAR = 60, TIP_INFO_WAIT = 150, TIP_NEAR_WINDOW = 400;
constexpr int NOTICE_INFO = 2500, NOTICE_ERROR = 4000;
constexpr int NOTICE_RENEW = NOTICE_INFO / 2; // un avviso che vale finché dura un lavoro ("Estrazione…") si rinnova prima di scadere
constexpr int LOADING_AFTER = 150; // "caricamento…" solo se la lettura supera questo tempo
// Anteprima: una lettura che dura più di così (rete) non trattiene la successiva, che parte su
// un altro thread. Il contenuto di una cartella si legge al massimo per PREVIEW_DIR_READ (sul
// thread; poi "+" dopo i numeri, come oltre le 5000 voci)
constexpr int PREVIEW_SLOW = 300, PREVIEW_DIR_READ = 300;
// Trascinamento dei file
constexpr int DRAG_SPRING = 500;   // fermi su una scheda: si apre
constexpr int DRAG_TICK = 16;      // passo del timer durante il trascinamento (scorrimento, disegno)
constexpr float DRAG_SCROLL = 0.35f; // scorrimento automatico vicino ai bordi, in righe per passo
constexpr float DRAG_GAP = 0.25f;  // tra i preferiti: fascia in alto e in basso di una voce che inserisce
constexpr float TAB_WINDOW_GRAB = 0.125f; // scheda lasciata fuori dalla finestra: la finestra nuova nasce con il mouse a questa frazione della sua larghezza dal bordo sinistro
constexpr float GUIDE_SIDE = 40, GUIDE_GAP = 6; // scheda trascinata: lato di un riquadretto di guida e distanza tra due riquadretti della croce
// Selezione col rettangolo: scorre come il trascinamento (DRAG_SCROLL), più veloce quanto più il
// mouse va oltre il bordo, fino a questo multiplo
constexpr float MARQUEE_SCROLL_MAX = 6;
// Lavoro in background
constexpr int NET_WATCH_WAIT = 5000; // ms: quanto la disconnessione di un'unità di rete aspetta che gli osservatori chiudano le cartelle (in tutto, non per riquadro)
constexpr int WATCH_BATCH = 50;    // notifiche della cartella aperta raggruppate: al massimo una ricarica ogni tanto
constexpr int SIDE_RELOAD = 5000;  // tornando a [z]f, unità e preferiti si rileggono se più vecchi di così
constexpr int SESSION_SAVE_DELAY = 1000; // schede.txt dopo un cambio di schede o di posto: una scrittura per una serie di cambi (sessionTouch)
constexpr int SESSION_END_GRACE = 5000;    // dopo un WM_ENDSESSION: un salvataggio più tardi vuol dire che il processo è rimasto vivo (sessionOnTimer)
constexpr int SESSION_REOPEN_GRACE = 10000; // finestre riaperte dopo un crash: per questo tempo un altro crash non le riapre (sessionStartLines)
constexpr int SAVE_RETRY = 20, SAVE_TRIES = 5; // file di [z]f: un'altra finestra lo sta leggendo, la rinomina si riprova (ms, volte); anche la lettura di profili.txt che non si apre
constexpr int PROFILE_LOCK_WAIT = 1000; // profili.txt: attesa massima del mutex delle altre finestre (rilettura e rinomina), poi si scrive lo stesso
constexpr int PROFILE_RETRY = 5000;     // profili.txt non scritto (non si apre, antivirus): il tentativo dopo…
constexpr int PROFILE_RETRY_MAX = 12;   // …e quanti di fila (un minuto), poi un avviso e il tentativo all'uscita
constexpr int ZIP_TEMP_KEEP = 3 * 24 * 3600 * 1000; // file estratti da uno zip (%TEMP%\z-f): tolti all'estrazione dopo questo tempo
// Copia nella stessa cartella ("nome (2)", fileops.cpp): da tante copie in su si leggono i nomi della
// cartella una volta (5.000 nomi in locale: 5,1 ms invece di 153); sotto, due richieste per copia
// costano meno che elencare una cartella enorme in rete per una copia sola (scelta di Zyruel, 30/11/2026)
constexpr int COPY_NAMES_DIR_READ = 8;
// Dimensione delle cartelle (dirsize.cpp): un totale vale DS_FRESH, poi una richiesta lo riconta;
// il tooltip vede il parziale ogni DS_PROGRESS; la cache oltre il suo limite si pulisce
// al massimo ogni DS_TRIM_EVERY
constexpr int DS_FRESH = 60000, DS_PROGRESS = 100, DS_TRIM_EVERY = 15000;
// Filtro o gruppi per Dimensione: la vista si rifà coi totali arrivati al più ogni DS_REFILTER.
// Più lungo di WATCH_BATCH perché in una cartella enorme un rifiltro costa qualche ms (WinSxS, filtro
// e gruppi per Dimensione: circa 6,4) e i totali arrivano per tutto il conto: così è circa il 3% del thread
constexpr int DS_REFILTER = 250;
// Salto dei dialoghi Apri e Salva (filedlg.cpp, sul suo thread): ogni FD_POLL si guarda se il
// dialogo è pronto, per al massimo FD_WAIT_MAX; poi FD_SETTLE di margine (prima, il comando fa
// cadere il programma del dialogo). Attesa massima di una risposta del dialogo: FD_MSG_WAIT per il
// campo del nome, FD_OK_WAIT per Apri/Salva (che entra nella cartella)
constexpr int FD_POLL = 25, FD_WAIT_MAX = 3000, FD_SETTLE = 150;
constexpr int FD_MSG_WAIT = 500, FD_OK_WAIT = 2000;
// Appunti aperti da un altro programma (rdpclip, un gestore degli appunti): i thread che scrivono e
// leggono il testo (text.cpp) riprovano ogni CLIP_RETRY, per al massimo CLIP_WAIT_MAX, come fanno
// Windows Forms e WPF (10 volte, 100 ms)
constexpr int CLIP_RETRY = 50, CLIP_WAIT_MAX = 1000;
// Avvio con la finestra principale non ancora creata (due avvii quasi insieme, main.cpp): chi arriva
// secondo la cerca ogni FWD_POLL, per al massimo FWD_WAIT, poi diventa lui la principale
constexpr int FWD_POLL = 10, FWD_WAIT = 3000;
// Il menu del launcher (launcher.cpp) aspetta i preferiti letti dal thread veloce al massimo così, come la
// prima finestra (main.cpp): con il disco lento si apre senza, e le voci fisse bastano a chiuderlo
constexpr int MENU_FAV_WAIT = 100;
// L'icona nell'area di notifica (--icona, launcher.cpp) partita all'accesso a Windows può trovare l'area non
// ancora pronta: se non si aggiunge, riprova ogni ICON_RETRY_MS, al massimo ICON_RETRY_MAX volte (poi esce)
constexpr int ICON_RETRY_MS = 3000;
constexpr int ICON_RETRY_MAX = 20;
// L'opzione "Icona di [z]f all'avvio di Windows" (integration.cpp) aspetta così al massimo che il processo
// dell'icona compaia o finisca, prima di liberarsi per un nuovo clic (launcher.cpp, iconStart/iconStop)
constexpr int ICON_WAIT_MS = 3000;
// L'attesa di una risposta a WM_COPYDATA da un'altra finestra di [z]f (cartella o avviso consegnati, main.cpp)
constexpr int COPYDATA_WAIT = 3000;
// GPU persa e né GPU né WARP ripartono (hybrid.cpp): nuovo tentativo dopo GPU_RETRY; se la swapchain
// non si crea nemmeno su un WARP suo, dopo GPU_RETRY_SLOW (ogni tentativo crea e butta un WARP); una
// finestra che è rimasta sul suo WARP riprova la GPU ogni GPU_REGAIN, per al massimo GPU_REGAIN_TRIES
// tentativi falliti (un device nuovo ricomincia il conto)
constexpr int GPU_RETRY = 1000, GPU_RETRY_SLOW = 10000, GPU_REGAIN = 5000, GPU_REGAIN_TRIES = 6;
// Passaggio da WARP alla GPU (onGpuReady): si aspetta un momento tranquillo, cioè così tanto
// dall'ultimo input, ritentando ogni GPU_SWITCH_TICK, al massimo per GPU_SWITCH_WAIT
constexpr int GPU_SWITCH_IDLE = 150, GPU_SWITCH_WAIT = 2000, GPU_SWITCH_TICK = 50;
// --prova-avvio (main.cpp): quanto si aspettano le prime icone, e la GPU o i frame della serie di
// misura, prima di chiudere lo stesso (ms)
constexpr int PROBE_ICON_WAIT = 2000, PROBE_FRAME_WAIT = 5000;
// Aggiornamento (update.cpp): primo controllo così tanto dopo il primo frame, poi al massimo uno
// ogni UPD_EVERY secondi (anche a [z]f aperto: la condizione si guarda ogni UPD_TICK ms)
constexpr int UPD_DELAY = 30000, UPD_TICK = 3600 * 1000;
constexpr int UPD_DELAY_TEST = 2000; // con --aggiorna-da (server di prova)
constexpr int UPD_OLD_WAIT = 10000;  // dopo "Aggiorna": attesa massima che la versione di prima esca (sul thread)
constexpr long long UPD_EVERY = 24 * 3600;
constexpr int UPD_TIMEOUT = 10000, UPD_TIMEOUT_READ = 30000; // rete: risoluzione, connessione, invio · lettura
constexpr int UPD_JSON_MAX = 2 << 20, UPD_EXE_MAX = 64 << 20; // risposte più grandi si scartano

// --- registro dei rallentamenti (z-f-log.txt, ms) -----------------------------------------
// Oltre queste soglie un tempo si scrive con l'ora. Il riferimento è un frame a 60 Hz.
constexpr double LOG_FRAME = 16;   // frame (CPU), Present, atlante delle miniature
constexpr double LOG_VSYNC = 34;   // attesa del vsync: due frame persi
constexpr double LOG_MSG = 25;     // un messaggio, la shell sul thread UI, un passo del trascinamento
constexpr double LOG_MSG_F12 = 8;  // messaggio contato come lento in F12 (non scritto nel registro)
constexpr double LOG_CLOSE_PART = 8; // una parte di WM_DESTROY, scritta solo se la chiusura supera LOG_MSG
constexpr double LOG_MENU = 50;    // menu completo della shell e suoi comandi, sul loro thread (costano sempre: si segna solo se esagera)
constexpr double LOG_GOTO = 8;     // ricerca di "Vai a"
constexpr double LOG_ZIP = 100;   // zip: lettura della directory centrale, estrazione (sul loro thread)
} // namespace ui
