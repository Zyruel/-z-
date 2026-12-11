// [z]t — lo stato della finestra e le dichiarazioni condivise tra i moduli.
//
// Una finestra sola (DESIGN §3). Il suo stato è App: la base UiState del motore (core/ui.h), la
// tabella dei processi (TableState, TableLines, TableFilterBar, TableLayout, TableWin del motore) e
// i campi di [z]t. Si legge con A, come in [z]f.

// --- i processi ----------------------------------------------------------------------------------
// Un processo nella tabella. L'indice in A.procs è la riga della tabella del motore: resta lo stesso
// finché il processo c'è, così selezione e cursore seguono il processo e non la posizione (DESIGN §4).
// Un processo finito resta con gone finché l'ordine è fermo; al riordino le righe si compattano
// (procsCompact) e gli indici cambiano tutti insieme
struct Proc {
    uint64_t key = 0;          // PID e ora di avvio: i PID si riusano (procKey)
    DWORD pid = 0;
    std::wstring name, lower;  // il nome dell'exe; minuscolo per il filtro e l'ordine
    std::wstring path;         // percorso dell'exe, vuoto se non si legge (System, Registry…)
    wchar_t pidText[12] = {};  // il PID scritto, per il filtro
    uint64_t ws = 0;           // working set privato (la colonna Memoria di Windows), byte
    float cpu = -1, io = -1;   // % di tutti i processori, byte/s; -1: non ancora (serve una seconda lettura)
    double bornAt = 0;         // comparso dopo la prima lettura: entra in dissolvenza da qui (0: c'era già)
    bool gone = false;         // finito mentre l'ordine era fermo: in C_FAINT fino al riordino
    bool seen = false;         // nell'ultima lettura (onProcs)
    DWORD ppid = 0;            // il padre; con l'ora di avvio (created) dice chi è figlio di chi (procIsChild)
    LONG basePrio = 8;         // la priorità di base del processo, come la dà Windows (8 = Normale)
    bool suspended = false;    // tutti i suoi thread sospesi (DESIGN §5)
    double susHold = 0;        // fino a quando (nowMs) la lettura non cambia suspended: una già in corso è di prima dell'azione
    uint8_t act = 0;           // ACT_NONE / ACT_CLOSING / ACT_CONFIRM: l'azione "Chiudi" in corso (azioni.cpp)
    // Gli ultimi secondi di CPU (decimi di %) e Memoria (KB), un valore a lettura, in un anello
    // (DESIGN §6, il pannello di dettaglio); hn: quanti valori ci sono, hp: il prossimo da scrivere
    uint16_t cpuH[ui::HIST_N] = {};
    uint32_t memH[ui::HIST_N] = {};
    uint8_t hn = 0, hp = 0;
};

// L'ora di avvio, da cui la chiave è fatta (procKey): serve a riaprire lo stesso processo e non
// quello che ha preso il suo PID
static uint64_t procCreated(const Proc& p) { return p.key ^ ((uint64_t)p.pid << 32); }

// La dissolvenza d'ingresso di un'icona della shell, da quando è pronta (riga e pannello di dettaglio):
// finché si muove il frame va avanti
static float iconFade(const IconEntry& ie, double now) {
    if (!UI.animations) return 1.0f;
    float a = easeOut((float)(now - ie.readyAt) / ui::DUR_ICON);
    if (a < 1) UI.animActive = true;
    return a;
}

enum { ACT_NONE, ACT_CLOSING, ACT_CONFIRM };
// La conferma sul posto del motore (UI.confirm) ha un solo id: [z]t ne ha una sola, "le righe che aspettano
// il secondo gesto" (ACT_CONFIRM), come il resto dello stato che sta in Proc::act
enum { CONFIRM_PROC = 0 };

// I comandi di [z]t: l'id delle voci di menu e dei tasti della tabella delle scorciatoie. Le scelte di
// Priorità e Affinità sono in fila dopo il loro primo id (M_PRIO + livello, M_AFF + processore)
enum {
    CMD_SELECT_ALL = 1, CMD_FILTER_CLEAR, CMD_CLOSE, CMD_TREE, CMD_SUSPEND, CMD_RESUME, CMD_EFFICIENCY,
    CMD_OPEN_PATH, CMD_COPY, CMD_ELEVATE, CMD_DETAIL, CMD_PRIO_MENU, CMD_AFF_MENU,
    M_PRIO = 100,   // + 0..4: Bassa, Sotto la norma, Normale, Sopra la norma, Alta
    M_AFF = 200,    // + processore (0..63)
};
enum { MENU_ROWS = 1, MENU_PRIO, MENU_AFF };

enum { COL_NAME, COL_PID, COL_CPU, COL_MEM, COL_IO, COL_COUNT };

// Ciò che si sa di un processo oltre la lettura al secondo, letto su un thread quando la riga prende
// il cursore (dettaglio.cpp): i file aperti non ci sono ancora
struct Detail {
    uint64_t key = 0;
    bool ready = false;
    std::wstring desc, company, cmd, user;
    std::vector<std::wstring> services;  // i servizi che il processo ospita
    int tcp = 0;                          // connessioni TCP del processo
    bool cmdDenied = false;               // la riga di comando non si legge (processo protetto o di un altro utente)
    double at = 0;                        // quando è arrivato (nowMs): dopo DETAIL_REFRESH si rilegge, servizi e connessioni cambiano
};

// Un collegamento del pannello, dove è stato disegnato nell'ultimo frame (per il mouse)
struct DetLink { float x, y, w, h; int kind; uint64_t key; }; // kind 0: Apri percorso; 1: il cursore al processo key (non alla riga: le righe si compattano)

// --- lo stato della finestra -----------------------------------------------------------------------
struct App : UiState, TableState, TableLayout, TableLines, TableFilterBar, TableWin {
    std::vector<Proc> procs;
    std::unordered_map<uint64_t, uint32_t> byKey; // chiave → riga
    std::shared_ptr<WorkEvery> reader;            // il thread della lettura (procs.cpp)
    uint64_t gen = 0;          // l'ultima lettura presa: una più vecchia si scarta
    bool loaded = false;       // la prima lettura è arrivata
    bool cpuSeen = false;      // è arrivata una lettura con la CPU (la seconda)
    bool readErr = false;      // l'errore della lettura è già stato detto
    std::wstring readErrText;  // e il suo testo, scritto nella lista finché non c'è una lettura
    bool setLoaded = false;    // impostazioni.txt letto (o non letto)
    bool stale = false;        // letture arrivate con l'ordine fermo: al riordino si rifà tutto
    bool active = false;       // la finestra è in primo piano: il cursore si vede (DESIGN comune, "La tabella")
    bool minimized = false;
    bool cursorMoved = false;  // l'utente ha mosso il cursore: da qui segue il suo processo; prima resta in cima

    // Ordine fermo (DESIGN §4): il mouse sulla tabella, o un tasto che muove il cursore da poco
    bool mouseIn = false;
    double keysUntil = 0;

    // Layout (pixel, layout())
    float headY = 0, nameEnd = 0, footY = 0;
    float nameRoom = 0;        // lo spazio che le altre colonne possono prendere a Nome (NAME_MIN resta)
    int mx = -1, my = -1;      // il mouse, per l'hover che segue le righe (hoverFollow); -1 fuori

    Notice note;

    // Azioni e diritti (azioni.cpp)
    bool elevated = false;     // [z]t gira con i diritti di amministratore
    float shX = 0, shW = 0;    // lo scudo nella barra in fondo, com'era nell'ultimo frame (per il mouse)
    bool shHover = false;
    HoverFade shFade;
    double closeAt = 0;        // quando scade CLOSE_WAIT per i processi in ACT_CLOSING (0: nessuno)

    // Pannello di dettaglio (dettaglio.cpp)
    bool detOn = true;         // Alt+P (impostazioni.txt: dettaglio)
    float detWidth = ui::DETAIL_W; // larghezza scelta, px a scala 100% (dettaglio_larghezza)
    float detX = 0, detW = 0;  // dove sta il pannello (pixel, layout()): detW 0 se chiuso o la finestra è troppo stretta
    bool detEdgeHover = false, detDrag = false;
    float detDragW0 = 0;       // la larghezza di prima del trascinamento (Esc la rimette)
    std::vector<DetLink> detLinks; int detLinkHover = -1;
    std::unordered_map<uint64_t, Detail> detCache; // per chiave; si svuota se cresce troppo
    uint64_t detAsked = 0;     // la chiave di cui il thread sta leggendo il dettaglio
    uint64_t detQueued = 0;    // quella chiesta mentre il thread lavorava: parte appena finisce
    uint64_t detWant = 0;      // la chiave a cui il cursore si è fermato (TIMER_DETAIL)

    // Misure (F12, registro)
    double readMs = 0, readMax = 0;   // una lettura sul thread
    double ntMs = 0;                  // di cui NtQuerySystemInformation
    double mergeMs = 0, mergeMax = 0; // la stessa presa dal thread dell'interfaccia (onProcs)
    double actMs = 0, actMax = 0;     // l'ultima azione sui processi, sul thread dell'interfaccia (azioni.cpp)
    double susMs = 0, susMax = 0;     // l'ultimo sospendi/riprendi, sul suo thread (onSuspendDone)
    double detMs = 0, detMax = 0;    // l'ultima lettura del dettaglio sul thread (onDetail)
    double detDrawMs = 0, detDrawMax = 0; // il disegno del pannello in un frame (drawDetail)
    double firstReadAt = 0;           // la prima lettura arrivata (dall'avvio)
    int reads = 0;
};
static thread_local App* t_app = nullptr;
#define A ZF_WIN(t_app, "A")

// --- le colonne ------------------------------------------------------------------------------------
static const TableColDef kColDefs[COL_COUNT] = {
    { L"Nome",    L"Ordina per nome",    nullptr, nullptr,   false, false, 0,         false },
    { L"PID",     L"Ordina per PID",     nullptr, "pid",     true,  false, ui::PID_W, true },
    { L"CPU",     L"Ordina per CPU",     nullptr, "cpu",     true,  true,  ui::CPU_W, true },
    { L"Memoria", L"Ordina per memoria", nullptr, "memoria", true,  true,  ui::MEM_W, true },
    { L"I/O",     L"Ordina per I/O",     nullptr, "io",      true,  true,  ui::IO_W,  true },
};
// Da sinistra, dopo Nome; con la finestra stretta cedono in quest'ordine, CPU per ultima
static const int kColOrder[COL_COUNT - 1] = { COL_PID, COL_CPU, COL_MEM, COL_IO };
static const int kColYield[COL_COUNT - 1] = { COL_PID, COL_IO, COL_MEM, COL_CPU };
static const TableCols kCols = { kColDefs, COL_COUNT, kColOrder, kColYield };

// --- dichiarazioni anticipate ----------------------------------------------------------------------
static void layout();
static void tableRebuild(bool force);
static bool frozen();
static void unfreezeCheck();
static void hoverFollow();
static int rowAt(int x, int y);                     // input.cpp
static void rowClick(int vi, bool ctrl, bool shift);
static void cursorTo(int vi, bool shift);
static void detailToggle();                         // dettaglio.cpp
static void detailTick();
static void viewRebuild(int curRow);                // procs.cpp
static void actCancel();                            // azioni.cpp
static void actConfirmCheck();
static void actHover(int vi);

// I timer della finestra (WM_TIMER); i comandi stanno sopra, con i loro id
enum { TIMER_NOTICE = 1, TIMER_UNFREEZE, TIMER_CLOSE, TIMER_DETAIL };
// I tooltip di [z]t (quelli della tabella sono del motore, da TIP_TABLE)
// lo scudo dei diritti; una riga (index: la riga di A.procs); nel pannello di dettaglio il percorso, un collegamento a un
// altro processo e il bordo da trascinare
enum { TIP_SHIELD = 1, TIP_PROC, TIP_DET_PATH, TIP_DET_LINK, TIP_DET_EDGE };
