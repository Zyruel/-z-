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
};

enum { COL_NAME, COL_PID, COL_CPU, COL_MEM, COL_IO, COL_COUNT };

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
    int sbDrag = -1;           // trascinamento del cursore della barra di scorrimento: y del mouse nel cursore, -1 nessuno
    float sbFrom = 0;          // lo scorrimento quando il trascinamento è cominciato, per Esc
    int mx = -1, my = -1;      // il mouse, per l'hover che segue le righe (hoverFollow); -1 fuori

    Notice note;

    // Misure (F12, registro)
    double readMs = 0, readMax = 0;   // una lettura sul thread
    double ntMs = 0;                  // di cui NtQuerySystemInformation
    double mergeMs = 0, mergeMax = 0; // la stessa presa dal thread dell'interfaccia (onProcs)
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
