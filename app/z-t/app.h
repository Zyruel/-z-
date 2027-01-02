// [z]t — lo stato della finestra e le dichiarazioni condivise tra i moduli.
//
// Una finestra sola (DESIGN §3). Il suo stato è App: la base UiState del motore (core/ui.h), la
// tabella dei processi (TableState, TableLines, TableFilterBar, TableLayout, TableWin del motore) e
// i campi di [z]t. Si legge con A, come in [z]f.

// --- i processi ----------------------------------------------------------------------------------
// Le letture lente per le colonne Descrizione, Utente e Riga di comando (dettaglio.cpp, extraRun): un
// bit per lettura in Proc::have e in App::exReady
enum { EX_USER = 1, EX_CMD = 2, EX_DESC = 4 };
// Le tabelle che il thread della lettura legge in più solo se servono (procs.cpp, g_procWant): i servizi
// (colonna Servizi, tipo), le connessioni TCP (colonna Connessioni), le finestre di primo livello (tipo)
enum { W_SVC = 1, W_TCP = 2, W_WIN = 4 };
// Il tipo di un processo (colonna e gruppo Tipo, DESIGN §4), nell'ordine in cui si mostrano; TY_UNREAD
// finché finestre e servizi non sono stati letti (A.typeSeen): non ha un nome, la cella è vuota
enum { TY_APP, TY_BACKGROUND, TY_SERVICE, TY_UNREAD };

// Un processo nella tabella. L'indice in A.procs è la riga della tabella del motore: resta lo stesso
// finché il processo c'è, così selezione e cursore seguono il processo e non la posizione (DESIGN §4).
// Un processo finito resta con gone finché l'ordine è fermo; al riordino, o a ogni lettura con un'altra
// parte che si vede o la finestra ridotta a icona (procsCompactHidden), le righe si compattano (partCompact) e gli indici cambiano
// tutti insieme
struct Proc {
    uint64_t key = 0;          // PID e ora di avvio: i PID si riusano (procKey)
    DWORD pid = 0;
    std::wstring name, lower;  // il nome dell'exe; minuscolo per il filtro e l'ordine
    std::wstring path;         // percorso dell'exe, vuoto se non si legge (System, Registry…)
    bool net = false;          // l'exe è su una rete o un disco ottico: l'icona passa dalla coda lenta
    bool late = false;         // nato a ordine fermo e non ancora entrato nella vista (procsFrozen)
    wchar_t pidText[12] = {};  // il PID scritto, per il filtro
    uint64_t ws = 0;           // working set privato (la colonna Memoria di Windows), byte
    uint64_t commit = 0;       // il commit (PagefileUsage), byte
    uint32_t threads = 0, handles = 0;
    float cpu = -1, io = -1;   // % di tutti i processori, byte/s; -1: non ancora (serve una seconda lettura)
    double bornAt = 0;         // comparso dopo la prima lettura: entra in dissolvenza da qui (0: c'era già)
    bool gone = false;         // finito mentre l'ordine era fermo: in C_FAINT fino al riordino
    bool seen = false;         // nell'ultima lettura (onProcs)
    DWORD ppid = 0;            // il padre; con l'ora di avvio (created) dice chi è figlio di chi (procIsChild)
    LONG basePrio = 8;         // la priorità di base del processo, come la dà Windows (8 = Normale)
    bool suspended = false;    // tutti i suoi thread sospesi (DESIGN §5)
    double susHold = 0;        // fino a quando (nowMs) la lettura non cambia suspended: una già in corso è di prima dell'azione
    uint8_t act = 0;           // ACT_*: l'azione "Chiudi" in corso (azioni.cpp)
    // Gli ultimi secondi di CPU (decimi di %) e Memoria (KB), un valore a lettura, in un anello
    // (DESIGN §6, il pannello di dettaglio); hn: quanti valori ci sono, hp: il prossimo da scrivere
    uint16_t cpuH[ui::HIST_N] = {};
    uint32_t memH[ui::HIST_N] = {};
    uint8_t hn = 0, hp = 0;
    // Per i gruppi App: il percorso dell'exe, o il nome se non si legge (System, Registry…): stesso exe,
    // stesso gruppo, anche se Windows lo scrive con altre maiuscole (App::appKeys)
    std::wstring appKey;
    // Le colonne che si leggono su un thread. Le tre lente (desc, user, cmd) una volta per processo, con
    // `have` che dice quali sono arrivate (vuoto dopo averle lette: non si legge); le altre a ogni giro,
    // se una colonna o un gruppo le vuole (W_*)
    std::wstring desc, user, cmd, svc;
    int tcp = 0;               // connessioni TCP
    uint8_t have = 0;          // EX_*: le letture lente fatte
    bool hasWin = false;       // ha una finestra di primo livello visibile (tipo "App con finestre")
    bool hostsSvc = false;     // ospita servizi (tipo "Servizi")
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

// ACT_ENDED: la riga era del gesto ed è finita; non aspetta niente, ma per il mouse è ancora del gesto (actHover)
enum { ACT_NONE, ACT_CLOSING, ACT_CONFIRM, ACT_ENDED };
// La conferma sul posto del motore (UI.confirm) ha un solo id: [z]t ne ha una sola, "le righe che aspettano
// il secondo gesto" (ACT_CONFIRM), come il resto dello stato che sta in Proc::act
enum { CONFIRM_PROC = 0 };

// I comandi di [z]t: l'id delle voci di menu e dei tasti della tabella delle scorciatoie. Le scelte di
// Priorità e Affinità sono in fila dopo il loro primo id (M_PRIO + livello, M_AFF + processore)
enum {
    CMD_SELECT_ALL = 1, CMD_FILTER_CLEAR, CMD_CLOSE, CMD_TREE, CMD_SUSPEND, CMD_RESUME, CMD_EFFICIENCY,
    CMD_OPEN_PATH, CMD_COPY, CMD_ELEVATE, CMD_DETAIL, CMD_PRIO_MENU, CMD_AFF_MENU, CMD_GROUP_MENU, CMD_SIDEBAR,
    CMD_SVC_START, CMD_SVC_STOP, CMD_SVC_RESTART, CMD_GOTO_PROC, // i Servizi (servizi.cpp)
    CMD_RUN_ON, CMD_RUN_OFF, CMD_RUN_TOGGLE, CMD_RUN_SETTINGS,  // le App di avvio (run.cpp): Accendi, Spegni, Spazio, le impostazioni di Windows
    CMD_FONT_UP, CMD_FONT_DOWN, CMD_FONT_RESET, CMD_STATS,      // la dimensione del testo e F12
    CMD_PERF_EACH,                                              // Prestazioni: "Per processore" (prestazioni.cpp)
    CMD_PART,                                                   // + PART_*: Ctrl+1…4 mostrano la parte (partShow), fino a M_PRIO
    M_PRIO = 100,   // + 0..4: Bassa, Sotto la norma, Normale, Sopra la norma, Alta
    M_AFF = 200,    // + processore (0..63)
    M_COLUMN = 300, // + COL_*: mostra o nasconde la colonna (menu delle colonne del motore)
    M_COLFILTER = M_COLUMN + TABLE_COLS, // una voce del menu del filtro di una colonna (PopupMenu::vals dice quale valore)
    M_GROUP = M_COLFILTER + 1,           // + 0: nessun gruppo, + 1..3: App, Utente, Tipo (kGroupCols)
};
enum { MENU_ROWS = 1, MENU_PRIO, MENU_AFF, MENU_HEADER, MENU_FILTER, MENU_GROUP, MENU_PERF };

// Le colonne, nell'ordine dei bit di TableWin::colOn. Tutte devono stare negli array della tabella del motore
// (TABLE_COLS); Tipo, il tipo del processo (TY_*), è una colonna come le altre e anche un gruppo
enum { COL_NAME, COL_PID, COL_CPU, COL_MEM, COL_IO, COL_DESC, COL_USER, COL_CMD, COL_PATH, COL_START,
       COL_THREADS, COL_HANDLES, COL_PRIO, COL_COMMIT, COL_CONN, COL_SVC, COL_TYPE, COL_COUNT };
static_assert(COL_COUNT <= TABLE_COLS, "le colonne di [z]t stanno negli array della tabella del motore");
// I gruppi che si scelgono ("Raggruppa per…"): App è la colonna Nome (stesso exe), Utente e Tipo le loro colonne.
// Il numero del gruppo è quello della colonna, -1 nessuno (TableState::groupCol)
static const int kGroupCols[3] = { COL_NAME, COL_USER, COL_TYPE };
static const wchar_t* const kGroupTitles[3] = { L"App", L"Utente", L"Tipo" };

// La priorità di base di Windows (LONG) e i cinque livelli che si scelgono; i nomi, le classi e le
// priorità di base stanno qui, in un posto solo, per il menu delle azioni, la colonna e il filtro
static const wchar_t* const kPrioName[5] = { L"Bassa", L"Sotto la norma", L"Normale", L"Sopra la norma", L"Alta" };
static const DWORD kPrioClass[5] = { IDLE_PRIORITY_CLASS, BELOW_NORMAL_PRIORITY_CLASS, NORMAL_PRIORITY_CLASS,
                                     ABOVE_NORMAL_PRIORITY_CLASS, HIGH_PRIORITY_CLASS };
// La priorità di base che Windows dà a ogni livello (la tabella è qui, in un posto solo), e da cui comincia Tempo reale
static const LONG kPrioBase[5] = { 4, 6, 8, 10, 13 };
static const LONG PRIO_REALTIME = 24;
static const LONG PRIO_NORMAL = kPrioBase[2], PRIO_EFFICIENT = kPrioBase[0]; // Normale; Bassa (la modalità efficienza)
// La priorità di base di Windows nel livello della scelta (0..4), -1 per Tempo reale. Una base tra due livelli (9 e
// 11: un processo che si è dato un'altra classe, o di Windows) è del più vicino sotto di lei. *Proposta*
static int prioLevel(LONG base) {
    if (base >= PRIO_REALTIME) return -1;
    int i = 4;
    while (i > 0 && base < kPrioBase[i]) i--;
    return i;
}

// I totali di un gruppo nelle colonne dei numeri (DESIGN §4): la somma di tutte le sue righe, anche
// quelle di un gruppo chiuso. Uno per gruppo di A.groups, nello stesso ordine
struct GroupSum {
    double cpu = 0, io = 0;
    uint64_t ws = 0, commit = 0, threads = 0, handles = 0, tcp = 0;
};

// Ciò che si sa di un processo oltre la lettura al secondo, letto su un thread quando la riga prende
// il cursore (dettaglio.cpp); i file aperti solo con la sezione aperta (aperti.cpp)
struct Detail {
    uint64_t key = 0;
    bool ready = false;
    std::wstring desc, company, cmd, user;
    std::vector<std::wstring> services;  // i servizi che il processo ospita
    int tcp = 0;                          // connessioni TCP del processo
    bool svcUnread = false, tcpUnread = false; // servizi e connessioni non si sono letti, o il processo è finito: "—", non nessuno
    bool cmdDenied = false;               // la riga di comando non si legge (processo protetto o di un altro utente)
    std::vector<std::wstring> files;      // i file su disco che tiene aperti, in ordine
    bool filesRead = false;               // letti (la sezione era aperta quando si è chiesto il dettaglio)
    bool filesDenied = false;             // il processo non si apre per copiare i suoi handle (accesso negato)
    bool filesUnread = false;             // gli handle del sistema non si leggono, o il processo è finito: "—"
    bool filesMissing = false;            // di qualche file il nome non è arrivato: "Qualche file non risponde"
    double at = 0;                        // quando è arrivato (nowMs): dopo DETAIL_REFRESH si rilegge, servizi e connessioni cambiano
};

// Un collegamento del pannello, dove è stato disegnato nell'ultimo frame (per il mouse)
enum { LINK_PATH, LINK_PROC, LINK_FILES };
struct DetLink { float x, y, w, h; int kind; uint64_t key; }; // LINK_PATH: Apri percorso; LINK_PROC: il cursore al processo key (non alla riga: le righe si compattano); LINK_FILES: apre o chiude la sezione dei file aperti
// Un testo del pannello che non ci sta (finisce in "…"): dove è stato disegnato e com'è per intero, per il tooltip
struct DetCut { float x, y, w, h; std::wstring full; };

// Chi tiene aperto il percorso scritto nel filtro (aperti.cpp): nessun percorso, ricerca in corso, fatta, il
// percorso non esiste, la ricerca non è partita o non si è fatta, non si sa se esiste (l'unità o il server non c'è)
enum { HOLD_NONE, HOLD_BUSY, HOLD_DONE, HOLD_MISSING, HOLD_FAILED, HOLD_FAR };
// Perché una ricerca che non trova nessuno non può dire «nessuno» (holdNobodyText): dei processi non si sono potuti
// leggere; di qualche file il nome non è arrivato; il percorso non si apre, e può avere un altro nome; qualcuno ha lo
// stesso percorso su un server con un altro nome; il file è in rete, e si guarda solo questo PC
enum { HD_PROCS = 1, HD_FILES = 2, HD_PATH = 4, HD_ALIAS = 8, HD_NET = 16 };
struct NameStopFlag; // nomi.cpp: una ricerca superata smette

// --- le parti (DESIGN §3, §7) ----------------------------------------------------------------------
// Le parti di [z]t, nell'ordine delle voci della barra laterale. Ognuna ha la sua tabella; quella che si
// vede sta nelle basi di App (il codice della tabella la usa com'è), le altre in App::parts (partShow).
// Prestazioni non ha una tabella (i grafici, prestazioni.cpp): la sua in App::parts resta vuota, così con
// Prestazioni a vista le basi di App sono una tabella senza righe, e le impostazioni delle tabelle si
// scrivono solo per le prime PART_TABLES parti
enum { PART_PROCS, PART_SVC, PART_RUN, PART_PERF, PART_COUNT };
// I comandi nuovi vanno prima di CMD_PART: dopo ci sono gli id delle parti
static_assert(CMD_PART == CMD_PERF_EACH + 1, "CMD_PART è l'ultimo comando: le parti occupano gli id dopo");
static_assert(CMD_PART + PART_COUNT <= M_PRIO,"gli id di Ctrl+1…4 (CMD_PART + parte) prima di quelli della Priorità");
static const int PART_TABLES = PART_PERF;
// La scelta della riga, di ogni tabella: un'azione non tocca mai una riga che chi usa [z]t non ha scelto (partSelRows)
struct PartPick {
    // L'utente ha mosso il cursore, scritto nel filtro, dato "Chiudi", o tolto, accorciato o cambiato un filtro
    // (filterChanged): da qui il cursore segue il suo processo; prima resta in cima
    bool cursorMoved = false;
    // La riga (indice in A.procs, A.svcs, A.runs) su cui l'utente ha messo il cursore: un clic, una freccia, o la
    // prima riga dopo aver scritto nel filtro; -1 nessuna. Il cursore che ne va via da solo non sceglie la riga dove arriva
    int pick = -1;
    bool wrote = false; // il filtro di adesso l'ha scritto (o trascinato) l'utente: il primo risultato è scelto
};
struct PartTable {
    TableState st;
    TableLayout lay;
    TableLines lines;
    TableFilterBar fb;
    TableWin win;
    PartPick pick;
};

// Un servizio di Windows (servizi.cpp). Come per i processi l'indice in A.svcs è la riga della tabella: resta
// lo stesso finché il servizio c'è (la chiave è il nome breve)
enum { SS_RUN, SS_STARTING, SS_STOPPING, SS_PAUSED, SS_STOP }; // lo stato, nell'ordine del filtro
enum { SV_AUTO, SV_DELAYED, SV_MANUAL, SV_DISABLED, SV_UNREAD };  // il tipo di avvio; SV_UNREAD finché la configurazione non c'è
enum { SVA_NONE, SVA_START, SVA_STOP, SVA_RESTART };             // l'azione in corso su un servizio (DESIGN §7)
struct Svc {
    std::wstring name, lower;  // il nome breve ("Spooler"); minuscolo per il filtro
    std::wstring disp, dispLower; // il nome leggibile ("Spooler di stampa")
    std::wstring desc, account, path; // dalla configurazione, riletta a turno (svcRead)
    DWORD pid = 0;             // il processo che lo ospita, 0 se fermo
    uint64_t pidGen = 0;       // la lettura che l'ha portato (workGen): una dei processi più vecchia può non averlo ancora
    wchar_t pidText[12] = {};
    uint8_t state = SS_STOP;
    uint8_t start = SV_UNREAD;
    double bornAt = 0;         // comparso dopo la prima lettura: entra in dissolvenza
    bool gone = false, seen = false;
    // Avvia, Ferma, Riavvia (servizi.cpp): la riga dice "Avvio…" o "Arresto…" da subito, finché una lettura
    // non dà lo stato nuovo. actBusy: il thread ci lavora; dopo, la lettura ha fino a actUntil per dirlo
    uint8_t act = SVA_NONE, actFrom = SS_STOP; // actFrom: lo stato di prima, se l'azione non riesce
    bool actBusy = false;
    bool actUp = false;        // Riavvia: il servizio si è fermato, adesso si avvia
    double actUntil = 0;
};

// Le colonne dei Servizi (DESIGN §7), nell'ordine dei bit di TableWin::colOn della loro tabella
enum { SC_NAME, SC_STATE, SC_START, SC_PID, SC_KEY, SC_DESC, SC_ACCOUNT, SC_PATH, SC_COUNT };

// Un'app di avvio (run.cpp, DESIGN §7): un valore di una chiave Run o un file di una cartella Esecuzione
// automatica, o l'attività di un'app in pacchetto. La chiave è la sorgente (RUN_SRC_*) con il nome della voce:
// l'indice in A.runs resta lo stesso finché la voce c'è. Dove: nell'ordine del filtro e dei gruppi
enum { RW_USER_REG, RW_ALL_REG, RW_USER_DIR, RW_ALL_DIR, RW_PKG, RW_COUNT };
// Lo stato di un'app in pacchetto (pacchetti.cpp): lo decide Windows, e dice anche chi l'ha deciso
enum { RP_NONE, RP_OFF, RP_OFF_USER, RP_ON, RP_OFF_POLICY, RP_ON_POLICY, RP_UNKNOWN }; // RP_NONE: una voce classica
struct RunItem {
    std::wstring id;           // la sorgente e la voce, in minuscolo: chi è tra una lettura e l'altra
    std::wstring name, lower;  // la descrizione dell'exe, o la voce se non ce l'ha
    std::wstring entry;        // il nome del valore (o del file): quello che StartupApproved ricorda; in pacchetto "famiglia\TaskId"
    std::wstring publisher, cmd, place; // editore; comando; la chiave o la cartella da cui viene, in pacchetto la famiglia
    std::wstring exe;          // l'exe del comando (o del collegamento, o dell'app in pacchetto), per l'icona; vuoto se non si trova
    std::wstring target;       // RunInfo::target, per cercarlo in rete
    bool net = false;          // per trovare l'exe serve la rete: lo cerca runNetRun
    std::wstring netCmd;       // il comando con cui l'ha cercato l'ultima volta
    uint8_t src = 0, where = RW_USER_REG;
    uint8_t pkg = RP_NONE;     // RP_*: di un'app in pacchetto, che [z]t non cambia
    bool on = true;            // accesa (StartupApproved non la spegne; in pacchetto lo dice pkg)
    bool busy = false;         // la scrittura è in corso: la riga mostra già lo stato chiesto
    uint64_t wroteGen = 0;     // workGen alla fine dell'ultima scrittura: una lettura partita prima non dice lo stato
    float knob = -1;           // l'interruttore che si muove verso on (-1: al suo posto, senza animazione)
    double bornAt = 0;
    bool gone = false, seen = false;
};

// Le colonne delle App di avvio (DESIGN §7)
enum { RC_NAME, RC_PUB, RC_WHERE, RC_STATE, RC_CMD, RC_COUNT };

// Prestazioni (prestazioni.cpp, DESIGN §7): la storia di ogni grafico (core/graph.cpp), un campione per
// lettura dei processi, e il costo delle letture che servono solo qui
struct PerfGpu { uint64_t luid = 0; GraphHist g; }; // una scheda video (GpuTotal::luid)
struct PerfBox { int id; Box b; }; // un grafico della pagina (PG_*), nelle coordinate della pagina non scorsa
struct Perf {
    GraphHist cpu, mem;          // % di tutti i processori; byte in uso
    float memTop = 0;            // la memoria del PC, la cima del suo grafico anche quando il totale è scaduto
    GraphHist io, net;           // due serie: lettura e scrittura, ricezione e invio (byte/s)
    std::vector<GraphHist> cpus; // un grafico per processore logico (dalla prima apertura)
    std::vector<PerfGpu> gpus;   // uno per scheda, nell'ordine di SysTotals::gpus (dalla prima apertura)
    bool wanted = false;         // la parte è stata aperta: il thread legge anche CPU per processore e GPU (perfWant)
    bool eachOn = false;         // "Per processore" aperto (impostazioni.txt: per_processore)
    // La pagina (prestazioni.cpp, perfPlace): dove sono i grafici e il titolo della CPU (si clicca), quanto è
    // alta, lo scorrimento con la rotellina; il grafico e il campione sotto il mouse (graphAgeAt), il titolo
    // della CPU sotto il mouse
    std::vector<PerfBox> boxes;
    Box cpuTitle = {};
    float top = 0, contentH = 0;
    float scrollY = 0, scrollTarget = 0;
    // Il cursore della barra di scorrimento preso col mouse (perfScrollBarDown): dove lo si è preso, dal suo
    // inizio, e lo scorrimento di prima, per Esc. Lo stesso gesto della barra delle tabelle (core/table-rows.cpp)
    bool thumbDrag = false;
    float thumbGrab = 0, thumbFrom = 0;
    int hoverId = -1, hoverAge = -1;
    bool titleHover = false;
    // Il grafico di un totale cliccato nella barra laterale (perfFocus): aspetta che lo scorrimento arrivi
    // (flashWait), poi il fondo C_HOVER si spegne come un hover che esce (flash.prev)
    int flashWait = -1;
    HoverFade flash;
    double eachMs = 0, eachMax = 0; // la CPU per processore sul thread
    double gpuMs = 0, gpuMax = 0;   // la GPU (PDH, e i nomi DXGI quando servono) sul thread
    double openMs = 0, loadMs = 0;  // pdh.dll caricata e la query aperta, una volta; di cui il caricamento di pdh.dll
    double drawMs = 0, drawMax = 0; // la pagina in un frame (perfDraw)
};

// Le misure che invecchiano, ognuna per conto suo (DESIGN §3, "Un valore che invecchia"; procs.cpp, agesExpire)
enum { AGE_LIST, AGE_TCP, AGE_SVC, AGE_CPU, AGE_MEM, AGE_IO, AGE_NET, AGE_GPU, AGE_COUNT };

// --- lo stato della finestra -----------------------------------------------------------------------
struct App : UiState, TableState, TableLayout, TableLines, TableFilterBar, TableWin, PartPick {
    // La parte che si vede, e le tabelle di quelle che non si vedono (il posto della corrente non vale)
    int part = PART_PROCS;
    PartTable parts[PART_COUNT];
    bool procsStale = false;   // la vista dei processi è cambiata mentre si vedeva un'altra parte: tornando si rifà

    // I servizi (servizi.cpp)
    std::vector<Svc> svcs;
    std::unordered_map<std::wstring, uint32_t> svcByName;
    std::unordered_map<DWORD, std::wstring> svcHosts; // PID → nome del processo, per il gruppo Processo (svcHostsUpdate)
    std::shared_ptr<WorkEvery> svcReader;
    uint64_t svcGen = 0;
    bool svcLoaded = false;    // la prima lettura è arrivata
    bool svcStale = false;     // letture arrivate con l'ordine fermo: al riordino si rifà tutto
    std::vector<uint32_t> svcPre; // la vista filtrata prima dei gruppi (partViewRebuild): un gruppo chiuso non rifiltra
    bool svcErr = false;       // l'ultima lettura non è riuscita (o il thread non è partito)
    bool svcErrSaid = false;   // l'avviso dell'errore è già stato dato (svcErrSay)
    DWORD svcErrCode = 0;      // il codice dell'errore, per l'avviso
    int svcLive = 0;           // i servizi avviati (la voce della barra laterale)
    double svcMs = 0, svcMax = 0;       // una lettura sul thread
    double svcCfgMs = 0, svcCfgMax = 0; // di cui la configurazione dei servizi di quel giro
    double svcMergeMs = 0, svcMergeMax = 0; // la stessa presa dal thread dell'interfaccia
    double svcActMs = 0, svcActMax = 0;     // Avvia, Ferma, Riavvia sul loro thread, fino allo stato chiesto
    int svcJobs = 0;           // le azioni sui servizi in corso: la finestra chiusa le aspetta (closeIfIdle)
    bool svcLate = false;      // oltre SVC_CLOSE_WAIT: non le aspetta più
    std::vector<std::pair<std::wstring, std::wstring>> svcFails; // nome ed esito di chi non è riuscito, finché l'azione non finisce

    // Le app di avvio (run.cpp): lette su un thread a ogni apertura della parte e dopo ogni scrittura
    std::vector<RunItem> runs;
    std::unordered_map<std::wstring, uint32_t> runById;
    uint64_t runGen = 0;       // l'ultima lettura chiesta: una più vecchia si scarta
    bool runBusy = false;      // una lettura è in corso
    bool runAgain = false;     // chiesta mentre l'altra lavorava: parte appena finisce
    bool runLoaded = false;
    bool runStale = false;
    std::vector<uint32_t> runPre; // come svcPre
    std::vector<int> partOf;      // il gruppo di ogni riga di svcPre o runPre, della parte che si vede (partGroupsCount)
    int runLive = 0;           // le accese (la voce della barra laterale)
    std::wstring runErr;       // le sorgenti non lette dall'ultima lettura, in parole (runErrSet); vuoto: tutte lette
    bool runErrSaid = false;   // l'avviso è già stato dato (runErrSay)
    bool runNetBusy = false;   // runNetRun cerca gli exe di un altro PC
    double runNetMs = 0, runNetMax = 0;     // la ricerca di quegli exe sul suo thread
    bool runSettings = false;  // aperte le impostazioni di avvio di Windows: ogni ritorno a [z]t rilegge
    double runUserMs = 0, runUserMax = 0;   // chi sta usando il PC e le sue variabili, parte della lettura
    double runPkgMs = 0, runPkgMax = 0;     // le app in pacchetto, parte della lettura sul thread
    double runMs = 0, runMax = 0;           // una lettura sul thread (registro, cartelle, versioni degli exe)
    double runMergeMs = 0, runMergeMax = 0; // la stessa presa dal thread dell'interfaccia
    double runSetMs = 0, runSetMax = 0;     // accendere o spegnere sul thread

    std::vector<Proc> procs;
    std::unordered_map<uint64_t, uint32_t> byKey; // chiave → riga
    std::unordered_map<std::wstring, std::wstring> appKeys; // il percorso (o il nome) in minuscolo → come si è visto la prima volta
    std::shared_ptr<WorkEvery> reader;            // il thread della lettura (procs.cpp)
    uint64_t gen = 0;          // l'ultima lettura presa: una più vecchia si scarta
    bool loaded = false;       // la prima lettura è arrivata
    bool cpuSeen = false;      // è arrivata una lettura con la CPU (la seconda)
    bool readErr = false;      // l'errore della lettura è già stato detto
    std::wstring readErrText;  // e il suo testo, scritto nella lista finché non c'è una lettura
    bool setLoaded = false;    // impostazioni.txt letto (o non letto)
    bool stale = false;        // letture arrivate con l'ordine fermo: al riordino si rifà tutto
    bool blind = false;        // dopo una sospensione la CPU non c'è per un giro: chi ordina o filtra per lei sta fermo (blindNow)
    bool blindSort = false;    // ordinati o filtrati lo stesso in quel giro (tornando a Processi): si rifà appena c'è
    bool listOld = false;      // nessuna lettura da più di READ_HOLD: le righe in C_FAINT, e la barra in fondo lo dice
    bool active = false;       // la finestra è in primo piano: il cursore si vede (DESIGN comune, "La tabella")
    bool sysMenu = false;      // il menu di sistema di Windows è aperto (WM_ENTERMENULOOP): i tasti sono suoi
    bool minimized = false;
    // Gruppi (colonne.cpp): i totali di ogni gruppo di groups, le righe che c'erano prima dei gruppi (la
    // vista dopo il filtro, anche quelle di un gruppo chiuso) col gruppo di ognuna (-1 nessuno), l'intestazione
    // sotto il mouse, e il gruppo che il tooltip mostra con quanto ne dice (se i gruppi si rifanno e lì ce n'è
    // un altro, il tooltip si chiude; se è lo stesso con altre righe, si rifà)
    std::vector<GroupSum> groupSums;
    std::vector<uint32_t> groupRows;
    std::vector<int> groupOf;
    int groupHover = -1;
    TableValue tipGroup;
    int tipGroupTotal = 0;
    bool tipGroupClosed = false;
    // Il tipo (finestre e servizi) è stato letto: prima ogni processo sarebbe "In background"; finché non c'è
    // i gruppi per Tipo non si fanno, la colonna Tipo ha le celle vuote e il suo imbuto non si apre
    bool typeSeen = false;

    // Le letture lente (dettaglio.cpp, extraRun): quali sono arrivate almeno una volta per tutti i
    // processi che c'erano, la descrizione già letta per percorso (un exe una volta), il lavoro in corso
    uint8_t exReady = 0;
    std::unordered_map<std::wstring, std::wstring> descByPath;
    bool exBusy = false;
    double exMs = 0, exMax = 0;       // l'ultimo lavoro intero sul suo thread (onExtra)
    double exUiMs = 0, exUiMax = 0;   // l'ultimo lotto preso dal thread dell'interfaccia (onExtra)
    double optMs = 0, optMax = 0;     // le tabelle in più di un giro (servizi, connessioni, finestre), sul thread della lettura

    // La barra laterale (barra.cpp; lo stato del motore è in UI.sidebar): i totali dell'ultima lettura
    // (totali.cpp), i processi che ci sono (la voce Processi), il bordo sotto il mouse
    SysTotals tot;
    double seenAt[AGE_COUNT] = {};     // quando la finestra ha preso l'ultima misura (agesExpire); 0: mai, o scaduta
    double histAt = 0;                 // l'istante dell'ultimo campione dei grafici (storia.cpp); 0: nessuno
    int procLive = 0;
    bool sideEdgeHover = false;        // il mouse sul bordo della barra (cursore ↔)
    double sysMs = 0, sysMax = 0;      // i totali sul thread della lettura
    Perf perf;                         // Prestazioni: la storia dei grafici (prestazioni.cpp)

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
    // Il pannellino di ⚙ con la riga della versione (barra.cpp)
    bool updOpen = false;
    double updAt = 0;          // quando si è aperto (l'ingresso)
    int updHot = UPD_HIT_NONE; // la parte della riga sotto il mouse
    HoverFade updFade;
    float updX = 0, updY = 0, updW = 0, updH = 0;
    UpdRow updRow = {};        // com'era nell'ultimo frame, per il mouse
    HoverFade shFade;
    double closeAt = 0;        // quando scade CLOSE_WAIT per i processi in ACT_CLOSING (0: nessuno)
    // La riga del cursore (Proc::key) quando "Chiudi" è partito (actCursorCheck); 0: nessun gesto, o già
    // arrivato in fondo o annullato
    uint64_t actCursor = 0;
    double actHold = 0;        // fino a quando "Chiudi" non agisce: domanda annullata perché non si vede (actCloseCmd)
    bool actNoteOn = false;    // l'avviso che si vede è quello di quante righe chiedono (actNote): non scade

    // Pannello di dettaglio (dettaglio.cpp)
    bool detOn = true;         // Alt+P (impostazioni.txt: dettaglio)
    float detWidth = ui::DETAIL_W; // larghezza scelta, px a scala 100% (dettaglio_larghezza)
    float detX = 0, detW = 0;  // dove sta il pannello (pixel, layout()): detW 0 se chiuso o la finestra è troppo stretta
    bool detEdgeHover = false;
    std::vector<DetLink> detLinks; int detLinkHover = -1;
    std::vector<DetCut> detCuts; std::wstring tipCut; // i testi troncati del pannello, e quello che il tooltip mostra
    int loadPart = -1; double loadFrom = 0; bool footLoading = false; // «caricamento…» della parte loadPart, da loadFrom; footLoading: si vede
    // I grafici CPU (0) e Memoria (1) del pannello: dove sono nell'ultimo frame (w 0: non si vedono), la storia del
    // processo del cursore rifatta lì (detHistFill), il grafico e il campione sotto il mouse
    Box detGraphBox[2] = {};
    GraphHist detHist[2];
    int detGraphHover = -1, detGraphAge = -1;
    uint64_t detTipKey = 0;    // il processo del tooltip di un grafico: un altro sotto il mouse fermo lo chiude
    bool svcPidHover = false;  // il mouse sul PID di un servizio, un collegamento (la mano)
    std::unordered_map<uint64_t, Detail> detCache; // per chiave; si svuota se cresce troppo
    struct DetFly { uint64_t key; double at; bool files; };
    std::vector<DetFly> detFly; // i dettagli che i thread stanno leggendo, da quando e se con i file aperti (di solito uno: detailRequest)
    uint64_t detQueued = 0;    // quello chiesto intanto: parte appena uno finisce, o tarda
    uint64_t detWant = 0;      // la chiave a cui il cursore si è fermato (TIMER_DETAIL)
    bool filesOn = false;      // la sezione dei file aperti è aperta (impostazioni.txt: file_aperti)

    // Chi tiene aperto il percorso del filtro (aperti.cpp): il filtro mostra solo i processi di holdKeys
    int holdState = HOLD_NONE;
    std::wstring holdPath;     // il percorso cercato (il filtro com'era)
    std::unordered_set<uint64_t> holdKeys;
    uint64_t holdGen = 0;      // la ricerca in corso: un risultato con un'altra generazione si scarta
    std::shared_ptr<NameStopFlag> holdStop; // per fermarla quando non serve più
    uint8_t holdDoubt = 0;     // HD_*: il testo della lista vuota
    std::wstring holdFar;      // HOLD_FAR: che cosa non si raggiunge
    double holdAt = 0;         // quando la ricerca è finita (nowMs)
    bool holdAgain = false;    // finiti tutti i trovati la ricerca può ripartire da sola, una volta (holdTick)
    double readAt = 0;         // l'istante dell'ultima lettura dei processi presa (onProcs)

    // Misure (F12, registro)
    double readMs = 0, readMax = 0;   // una lettura sul thread
    double ntMs = 0;                  // di cui NtQuerySystemInformation
    double mergeMs = 0, mergeMax = 0; // la stessa presa dal thread dell'interfaccia (onProcs)
    double actMs = 0, actMax = 0;     // l'ultima azione sui processi, sul thread dell'interfaccia (azioni.cpp)
    double susMs = 0, susMax = 0;     // l'ultimo sospendi/riprendi, sul suo thread (onSuspendDone)
    double detMs = 0, detMax = 0;    // l'ultima lettura del dettaglio sul thread (onDetail)
    double detDrawMs = 0, detDrawMax = 0; // il disegno del pannello in un frame (drawDetail)
    double holdMs = 0, holdMax = 0;   // chi tiene aperto un percorso, sul thread (onHold)
    double firstReadAt = 0;           // la prima lettura arrivata (dall'avvio)
    int reads = 0;
};
static thread_local App* t_app = nullptr;
#define A ZF_WIN(t_app, "A")

// --- le colonne ------------------------------------------------------------------------------------
// Per colonna: titolo, tooltip dell'ordine e dell'imbuto (nullptr: niente filtro), chiave in
// impostazioni.txt ("colonne" e "colonna_<chiave>"), numeri a destra, primo clic dal più grande o più
// recente, larghezza predefinita, mostrata la prima volta (DESIGN §4). Il filtro è su Utente, Priorità, Tipo, CPU e Memoria
static const TableColDef kColDefs[COL_COUNT] = {
    { L"Nome",            L"Ordina per nome",              nullptr,                nullptr,       false, false, 0,             false },
    { L"PID",             L"Ordina per PID",               nullptr,                "pid",         true,  false, ui::PID_W,     true },
    { L"CPU",             L"Ordina per CPU",               L"Filtra per CPU",      "cpu",         true,  true,  ui::CPU_W,     true },
    { L"Memoria",         L"Ordina per memoria",           L"Filtra per memoria",  "memoria",     true,  true,  ui::MEM_W,     true },
    { L"I/O",             L"Ordina per I/O",               nullptr,                "io",          true,  true,  ui::IO_W,      true },
    { L"Descrizione",     L"Ordina per descrizione",       nullptr,                "descrizione", false, false, ui::DESC_W,    false },
    { L"Utente",          L"Ordina per utente",            L"Filtra per utente",   "utente",      false, false, ui::USER_W,    false },
    { L"Riga di comando", L"Ordina per riga di comando",   nullptr,                "comando",     false, false, ui::CMD_W,     false },
    { L"Percorso",        L"Ordina per percorso",          nullptr,                "percorso",    false, false, ui::PATH_W,    false },
    { L"Avviato",         L"Ordina per ora di avvio",      nullptr,                "avviato",     false, true,  ui::START_W,   false },
    { L"Thread",          L"Ordina per numero di thread",  nullptr,                "thread",      true,  true,  ui::THREADS_W, false },
    { L"Handle",          L"Ordina per numero di handle",  nullptr,                "handle",      true,  true,  ui::HANDLES_W, false },
    { L"Priorità",        L"Ordina per priorità",          L"Filtra per priorità", "priorita",    false, true,  ui::PRIO_W,    false },
    { L"Commit",          L"Ordina per commit",            nullptr,                "commit",      true,  true,  ui::COMMIT_W,  false },
    { L"Connessioni",     L"Ordina per connessioni TCP",   nullptr,                "connessioni", true,  true,  ui::CONN_W,    false },
    { L"Servizi",         L"Ordina per servizi ospitati",  nullptr,                "servizi",     false, false, ui::SVC_W,     false },
    { L"Tipo",            L"Ordina per tipo",              L"Filtra per tipo",     "tipo",        false, false, ui::TYPE_W,    false },
};
// Da sinistra, dopo Nome: le colonne di testo corte prima dei numeri, le lunghe in fondo; con la
// finestra stretta cedono in quest'ordine (le lunghe per prime), CPU per ultima
static const int kColOrder[COL_COUNT - 1] = { COL_DESC, COL_USER, COL_TYPE, COL_PID, COL_CPU, COL_MEM, COL_COMMIT, COL_IO,
                                              COL_THREADS, COL_HANDLES, COL_CONN, COL_PRIO, COL_START, COL_SVC, COL_PATH, COL_CMD };
static const int kColYield[COL_COUNT - 1] = { COL_CMD, COL_PATH, COL_SVC, COL_DESC, COL_START, COL_USER, COL_TYPE, COL_PRIO, COL_CONN,
                                              COL_HANDLES, COL_THREADS, COL_COMMIT, COL_PID, COL_IO, COL_MEM, COL_CPU };
// true (hideUnfit, qui e nelle altre parti): quelle che non ci stanno al loro minimo (colsSize) si nascondono
static const TableCols kCols = { kColDefs, COL_COUNT, kColOrder, kColYield, true };

// Le colonne dei Servizi (DESIGN §7): Nome, Stato, Avvio e PID si vedono di predefinito (Deciso con Zyruel il
// 12/12/2026), le altre si scelgono. Le chiavi sono diverse da quelle dei processi: le larghezze stanno nello
// stesso impostazioni.txt (colonna_<chiave>)
static const TableColDef kSvcColDefs[SC_COUNT] = {
    { L"Nome",        L"Ordina per nome",        nullptr,              nullptr,                false, false, 0,               false },
    { L"Stato",       L"Ordina per stato",       L"Filtra per stato",  "servizio_stato",       false, false, ui::SVC_STATE_W, true },
    { L"Avvio",       L"Ordina per avvio",       L"Filtra per avvio",  "servizio_avvio",       false, false, ui::SVC_START_W, true },
    { L"PID",         L"Ordina per PID",         nullptr,              "servizio_pid",         true,  false, ui::PID_W,       true },
    { L"Nome breve",  L"Ordina per nome breve",  nullptr,              "servizio_breve",       false, false, ui::SVC_KEY_W,   false },
    { L"Descrizione", L"Ordina per descrizione", nullptr,              "servizio_descrizione", false, false, ui::DESC_W,      false },
    { L"Account",     L"Ordina per account",     nullptr,              "servizio_account",     false, false, ui::SVC_ACCOUNT_W, false },
    { L"Percorso",    L"Ordina per percorso",    nullptr,              "servizio_percorso",    false, false, ui::PATH_W,      false },
};
static const int kSvcColOrder[SC_COUNT - 1] = { SC_KEY, SC_STATE, SC_START, SC_PID, SC_ACCOUNT, SC_DESC, SC_PATH };
static const int kSvcColYield[SC_COUNT - 1] = { SC_PATH, SC_DESC, SC_ACCOUNT, SC_KEY, SC_PID, SC_START, SC_STATE };
static const TableCols kSvcCols = { kSvcColDefs, SC_COUNT, kSvcColOrder, kSvcColYield, true };
// I gruppi dei Servizi: Stato, Avvio e Processo (la colonna PID: i servizi ospitati dallo stesso processo)
static const int kSvcGroupCols[3] = { SC_STATE, SC_START, SC_PID };
static const wchar_t* const kSvcGroupTitles[3] = { L"Stato", L"Avvio", L"Processo" };

// Le colonne delle App di avvio (DESIGN §7): Nome, Editore, Dove e Stato si vedono di predefinito, Comando si
// sceglie. Il filtro su Editore, Dove e Stato
static const TableColDef kRunColDefs[RC_COUNT] = {
    { L"Nome",    L"Ordina per nome",    nullptr,               nullptr,          false, false, 0,               false },
    { L"Editore", L"Ordina per editore", L"Filtra per editore", "avvio_editore",  false, false, ui::RUN_PUB_W,   true },
    { L"Dove",    L"Ordina per dove",    L"Filtra per dove",    "avvio_dove",     false, false, ui::RUN_WHERE_W, true },
    { L"Stato",   L"Ordina per stato",   L"Filtra per stato",   "avvio_stato",    false, false, ui::RUN_STATE_W, true },
    { L"Comando", L"Ordina per comando", nullptr,               "avvio_comando",  false, false, ui::CMD_W,       false },
};
static const int kRunColOrder[RC_COUNT - 1] = { RC_PUB, RC_WHERE, RC_STATE, RC_CMD };
static const int kRunColYield[RC_COUNT - 1] = { RC_CMD, RC_PUB, RC_WHERE, RC_STATE };
static const TableCols kRunCols = { kRunColDefs, RC_COUNT, kRunColOrder, kRunColYield, true };
// I gruppi delle App di avvio: Dove, Stato, Editore
static const int kRunGroupCols[3] = { RC_WHERE, RC_STATE, RC_PUB };
static const wchar_t* const kRunGroupTitles[3] = { L"Dove", L"Stato", L"Editore" };

// I nomi delle serie dei grafici nel tooltip (graphTip), uguali in Prestazioni e nel pannello di dettaglio
static const wchar_t* const kSeriesUse[1] = { L"Uso" };
static const wchar_t* const kSeriesMem[1] = { L"In uso" };
static const wchar_t* const kSeriesIo[2] = { L"Lettura", L"Scrittura" };
static const wchar_t* const kSeriesNet[2] = { L"Ricezione", L"Invio" };

// Le colonne della parte che si vede; fuori da Servizi e App di avvio quelle dei processi (anche in Prestazioni,
// che non ha tabella né intestazione: lì non servono, come partRows e partGroupCols)
static const TableCols& partCols() { return t_app->part == PART_SVC ? kSvcCols : t_app->part == PART_RUN ? kRunCols : kCols; }

// La parte che si vede è Processi: il codice dei processi che legge A.view (azioni, dettaglio, tooltip
// della riga) vale solo lì
static bool procsShown() { return t_app->part == PART_PROCS; }

// --- dichiarazioni anticipate ----------------------------------------------------------------------
static void layout();
static void procsRebuild(bool force);               // procs.cpp
static void procsViewRebuild(int curRow, bool refilter);
static void svcRebuild(bool force);                 // servizi.cpp
static void svcViewRebuild(int curRow, bool refilter);
static void runRebuild(bool force);                 // run.cpp
static void runViewRebuild(int curRow, bool refilter);
static void runAsk();                               // run.cpp: una lettura delle App di avvio
template <class Fn> static void partRows(Fn&& fn);  // run.cpp: le righe della parte che si vede (ProcRows, SvcRows, RunRows)
static void drawExeIcon(const std::wstring& path, bool gone, float x, float y, float k, double now, bool net = false); // render.cpp
static void runErrSay();                            // run.cpp: l'avviso delle sorgenti non lette
static const wchar_t* runEmptyText();
static TableState& partSt(int p);                   // la tabella della parte p, che si veda o no
static TableWin& partWin(int p);
static void partShow(int p);
static void tableRebuild(bool force);
static bool frozen();
static void unfreezeCheck();
static void hoverFollow();
static int rowAt(int x, int y);                     // input.cpp
static int groupAt(int x, int y);
static void mouseAtCursor();                        // input.cpp: il mouse rimesso in pari senza un suo messaggio
static void rowClick(int vi, bool ctrl, bool shift);
static void cursorTo(int vi, bool shift);
static void detailToggle();                         // dettaglio.cpp
static void detVersion(const std::wstring& path, std::wstring& desc, std::wstring& company); // descrizione ed editore dell'exe (anche run.cpp)
static void detailTick();
static void detGraphTipFollow();                    // dettaglio.cpp: il tooltip di un grafico dopo una lettura
static void viewRebuild(int curRow, bool refilter = true); // procs.cpp (refilter false: i gruppi sulla vista di prima)
static void actCancel();                            // azioni.cpp
static bool actAny(uint8_t act);                     // una riga aspetta in quello stato
#ifdef ZF_DEV
static HANDLE actOpenId(DWORD pid, uint64_t created, DWORD access); // (serve a devguard.cpp, che viene prima)
#endif
static void actNote(bool first = false);
static void actCursorCheck();
static void actConfirmCheck();
static void actHover(int vi);
static void filterChanged(bool keep);               // input.cpp: un filtro è cambiato, la vista da capo (keep: il cursore resta)
static void procsWantUpdate();                      // procs.cpp: le tabelle in più che il thread deve leggere
static void extraTick();                            // dettaglio.cpp: le letture lente che mancano
static void holdCheck(bool now);                    // aperti.cpp: il filtro è un percorso? chi lo tiene aperto
static void holdTimer();
static std::wstring holdEmptyText();
static bool holdSaysEmpty();
static void holdTick();                             // aperti.cpp: finiti tutti i processi trovati, la ricerca riparte
static bool holdIsPath(const std::wstring& f);
static void perfPush(const SysTotals& t, int slots, bool covers); // prestazioni.cpp: i campioni nuovi, nella presa
static void perfCost(const SysCost& c, unsigned gpus);
static void perfWant();                             // prestazioni.cpp: la prima apertura, le letture in più
static void perfHoverAt(int x, int y);              // prestazioni.cpp: il grafico e il titolo sotto il mouse
static void perfMenu(int x, int y, bool fromKeyboard); // prestazioni.cpp: il menu del tasto destro sulla pagina
static void perfEachToggle();                       // prestazioni.cpp: apre o chiude "Per processore"
static void tipMouseMove(int x, int y);             // input.cpp

// I timer della finestra (WM_TIMER); i comandi stanno sopra, con i loro id
enum { TIMER_NOTICE = 1, TIMER_UNFREEZE, TIMER_CLOSE, TIMER_DETAIL, TIMER_HOLD, TIMER_LOADING, TIMER_SVCCLOSE,
       TIMER_STALE,      // nessuna lettura dei processi da READ_HOLD (procsLate)
       TIMER_DETLATE };  // il dettaglio in lettura tarda: parte quello in coda (detailRequest)
// Sulla finestra chiusa che aspetta la fine di un'azione sui servizi (closeWaitStart, servizi-azioni.cpp): la legge un altro [z]t
static const wchar_t kClosingProp[] = L"" ZF_ID L"-chiude";
// I tooltip di [z]t (quelli della tabella sono del motore, da TIP_TABLE)
// lo scudo dei diritti; una riga (index: la riga di A.procs); nel pannello di dettaglio il percorso, un collegamento a un
// altro processo, il bordo da trascinare e il titolo dei file aperti; un'intestazione di gruppo (index: il gruppo di A.groups);
// un totale della barra laterale (index: TOT_*, barra.cpp) e il suo bordo
// una riga dei servizi (index: la riga di A.svcs); una delle App di avvio (index: la riga di A.runs)
// un grafico di Prestazioni (index: il grafico e il campione, perfTipIndex) e il titolo della CPU che apre "Per processore"
// un grafico del pannello di dettaglio (index: 0 CPU o 1 Memoria << 8 | il campione)
enum { TIP_SHIELD = 1, TIP_PROC, TIP_DET_PATH, TIP_DET_LINK, TIP_DET_EDGE, TIP_GROUP, TIP_DET_FILES, TIP_TOTAL, TIP_SIDE_EDGE, TIP_SVC, TIP_RUN,
       TIP_PERF, TIP_PERF_TITLE, TIP_DET_GRAPH, TIP_DET_CUT };
