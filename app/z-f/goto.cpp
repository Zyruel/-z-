// [z]f — "Vai a" (Ctrl+P · Ctrl+G): ricerca fuzzy istantanea sulle cartelle.
//
// Da dove vengono le voci:
//  - cartelle recenti: ogni cartella aperta (non le ricariche), da qualsiasi scheda, con il numero
//    di visite e l'ultima visita. Stanno in %APPDATA%\z-f\recenti.txt, una riga per cartella:
//    percorso, tab, visite, tab, ultima visita (FILETIME). Il file si legge all'avvio sul thread
//    veloce della barra laterale e si scrive con saveDataAsync;
//  - preferiti, unità, cartelle aperte nelle schede: già in memoria;
//  - sottocartelle delle cartelle aperte nelle schede: già lette (Listing), nessun disco;
//  - sottocartelle dei preferiti e delle cartelle recenti più usate: all'apertura del pannello le
//    legge un thread, che le consegna una cartella alla volta (prima le unità locali, poi la rete).
//    Restano in memoria: all'apertura successiva ci sono già e si rileggono se vecchie.
// Il thread dell'interfaccia cerca solo in memoria, a ogni tasto.
//
// Ricerca: le lettere scritte devono comparire in ordine nel nome, anche non vicine (o nel
// percorso, se nel nome non ci sono). Punti per l'inizio di una parola, le lettere consecutive, il
// prefisso e il nome uguale; poi pesano la fonte (preferito, scheda, recente) e quanto la cartella
// è usata. Un percorso scritto (C:\…, \\server\…, %VARIABILE%) mostra le sottocartelle di quel
// livello, filtrate da quello che segue l'ultima "\": Tab completa la voce e scende di un livello.
//
// Un file o un comando scritto (con i parametri) si esegue, come in Esegui di Windows: se il testo lo è,
// in cima compare la riga "Esegui" (verificata da un thread: "eseguire un file o un comando").

namespace gotolim {
constexpr int RECENT_MAX = 300;       // cartelle recenti ricordate
constexpr int READ_RECENTS = 20;      // sottocartelle lette per le recenti più usate
constexpr int DIR_MAX = 3000;         // sottocartelle per cartella, al massimo
constexpr int RESULTS = 50;           // risultati di una ricerca
constexpr int CACHE_MAX = 300;        // cartelle con le sottocartelle in memoria
}                                     // i tempi sono ui::GOTO_STALE e ui::GOTO_ASK_AGAIN, la soglia del registro ui::LOG_GOTO (theme.h)

// --- cartelle recenti -------------------------------------------------------------------------
struct Recent { std::wstring path; uint32_t visits; uint64_t last; }; // last: FILETIME
// Le recenti sono del processo, non della finestra: ogni finestra ha il suo thread dell'interfaccia, e
// recentVisit in una gira insieme a gotoBuild in un'altra. Il lock le protegge; chi legge ne prende una
// copia (recentSnapshot) e lavora su quella, con gli indici suoi (GoItem::recent): un'altra finestra
// che toglie o aggiunge una voce non li sposta. Le funzioni recent* senza "Snapshot" prendono il lock
// da sole, tranne quelle con "Locked", che lo vogliono già preso
struct Recents { std::vector<Recent> v; bool loaded = false; SRWLOCK lock = SRWLOCK_INIT; } RC;
struct RcLock {
    RcLock() { AcquireSRWLockExclusive(&RC.lock); }
    ~RcLock() { ReleaseSRWLockExclusive(&RC.lock); }
};

static uint64_t fileTimeNow() {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    return (uint64_t)ft.dwHighDateTime << 32 | ft.dwLowDateTime;
}

// Quanto una cartella è "di casa": visite (logaritmo, così poche visite recenti contano) più un
// bonus per quanto è recente l'ultima
static float recentRank(const Recent& r, uint64_t now) {
    double h = (now > r.last ? (double)(now - r.last) : 0.0) / 36e9; // FILETIME: 100 ns
    float b = h < 1 ? 4.0f : h < 24 ? 3.0f : h < 24 * 7 ? 2.0f : h < 24 * 30 ? 1.0f : 0.0f;
    return logf(1.0f + (float)r.visits) + b;
}

static int recentFindLocked(const std::wstring& path, size_t limit = (size_t)-1) {
    for (size_t i = 0; i < RC.v.size() && i < limit; i++) if (samePath(RC.v[i].path, path)) return (int)i;
    return -1;
}

static void recentSaveLocked() { // saveDataAsync mette in coda: non scrive dal thread dell'interfaccia
    if (!RC.loaded) return; // prima che arrivi il file si salverebbe un elenco parziale
    uint64_t now = fileTimeNow();
    std::vector<const Recent*> o;
    for (const Recent& r : RC.v) o.push_back(&r);
    std::sort(o.begin(), o.end(), [&](const Recent* a, const Recent* b) { return recentRank(*a, now) > recentRank(*b, now); });
    std::string d;
    for (const Recent* r : o)
        d += toUtf8(r->path) + "\t" + std::to_string(r->visits) + "\t" + std::to_string(r->last) + "\r\n";
    saveDataAsync(L"recenti.txt", std::move(d));
}

static void recentTrimLocked() {
    uint64_t now = fileTimeNow();
    while ((int)RC.v.size() > gotolim::RECENT_MAX) {
        size_t worst = 0;
        for (size_t i = 1; i < RC.v.size(); i++)
            if (recentRank(RC.v[i], now) < recentRank(RC.v[worst], now)) worst = i;
        RC.v.erase(RC.v.begin() + worst);
    }
}

static void recentVisit(const std::wstring& path) {
    if (path.empty()) return; // Questo PC
    RcLock lk;
    int i = recentFindLocked(path);
    if (i >= 0) { RC.v[i].visits++; RC.v[i].last = fileTimeNow(); RC.v[i].path = path; }
    else RC.v.push_back(Recent{ path, 1, fileTimeNow() });
    recentTrimLocked();
    recentSaveLocked();
}

static void recentForget(const std::wstring& path) {
    RcLock lk;
    int i = recentFindLocked(path);
    if (i < 0) return;
    RC.v.erase(RC.v.begin() + i);
    recentSaveLocked();
}

// Una copia delle recenti, per un pannello: non cambia più mentre lo si usa
static void recentSnapshot(std::vector<Recent>& out) {
    RcLock lk;
    out = RC.v;
}

// recenti.txt letto all'avvio. Le cartelle aperte prima del suo arrivo (la cartella iniziale) si
// sommano a quelle del file. Una volta sola nel processo: ogni finestra nuova rilegge il file, ma la
// memoria ha già tutto (e anche le visite di dopo): sommarlo di nuovo raddoppierebbe le visite.
// read false: il file non si è letto (bloccato, o il thread non è partito): non si segna come letto, così nessun
// salvataggio lo riscrive con un elenco parziale (recentSaveLocked) e la finestra dopo lo legge davvero.
// false se non l'ha letto nessuna finestra
static bool recentLoaded(const std::vector<std::wstring>& lines, bool read) {
    RcLock lk;
    if (RC.loaded || !read) return RC.loaded;
    size_t before = RC.v.size();
    for (const std::wstring& l : lines) {
        size_t a = l.find(L'\t'), b = a == std::wstring::npos ? a : l.find(L'\t', a + 1);
        Recent r{ l.substr(0, a), 1, 0 };
        if (r.path.empty()) continue;
        if (a != std::wstring::npos) r.visits = (uint32_t)std::max(1, _wtoi(l.c_str() + a + 1));
        if (b != std::wstring::npos) r.last = _wcstoui64(l.c_str() + b + 1, nullptr, 10);
        int i = recentFindLocked(r.path, before); // solo tra le poche già in memoria
        if (i >= 0) { RC.v[i].visits += r.visits; RC.v[i].last = std::max(RC.v[i].last, r.last); }
        else RC.v.push_back(std::move(r));
    }
    RC.loaded = true;
    recentTrimLocked();
    if (before) recentSaveLocked();
    return true;
}

// --- stato del pannello -----------------------------------------------------------------------
struct GoDir {                    // cartella di cui si conoscono le sottocartelle
    std::wstring path, fold;      // fold: piegato (minuscolo, senza accenti)
    std::vector<std::wstring> names, folds;
    std::vector<uint8_t> hidden;
    double at = -1e18;            // quando sono state lette (nowMs)
    double askedAt = 0;           // lettura chiesta e non ancora arrivata (0: nessuna)
    bool ok = false;
    const Listing* from = nullptr;// riempita da una cartella aperta in una scheda (niente disco)
    uint64_t fromGen = 0;
};
struct GoItem {                   // voce in memoria: recente, preferito, unità, scheda
    std::wstring path, label, name; // name: ultimo elemento del percorso
    std::wstring labelFold, pathFold;
    int recent = -1;              // indice in GT.recents (la copia del pannello: recentSnapshot)
    bool drive = false;
    int bonus = 0;
};
struct GoRes { int dir, idx, score; uint8_t where; }; // dir: -1 voce, -2 percorso scritto, -3 "Esegui"; where 1: trovata nel percorso
struct GoActive { int dir, bonus; };

// Il testo scritto come file o comando da eseguire (vedi "eseguire un file o un comando"). Una verifica
// alla volta: una rete lenta può far aspettare il thread, e le altre non si accumulano
struct GoExec {
    std::wstring asked, askedCwd; // il testo da verificare (l'ultimo scritto) e la cartella aperta di allora
    std::wstring started;         // il testo per cui è partita l'ultima verifica
    bool busy = false;            // una verifica è in corso
    bool have = false;            // l'esito per forText: un file o un comando (altrimenti è una cartella, o niente)
    bool zip = false;             // …ed è uno zip senza parametri: non si esegue, si apre come cartella (da ogni via)
    std::wstring forText, prog, params, cwd; // l'esito: file da lanciare, parametri, cartella di lavoro
    bool settled = false;         // l'esito per asked è arrivato (o non può partire): Invio non ha niente da aspettare
    std::wstring shownParams;     // i parametri della riga "Esegui": quelli dell'esito, o (riga rimasta dal testo di prima) quelli scritti ora
    // Invio, Ctrl+Invio o un clic mentre la verifica del testo di adesso è in corso: si ricorda la scelta e si
    // esegue all'arrivo dell'esito (onGotoRun), o allo scadere di GOTO_RUN_WAIT_MAX (gotoWaitTimer)
    bool wait = false;
    bool waitTab = false;         // in una scheda nuova
    bool waitFirst = false;       // la scelta era la prima voce: se l'esito dice "Esegui", quella diventa la riga
    bool waitHasPath = false;     // la voce scelta ha un percorso (non la riga della verifica, non lista vuota)
    std::wstring waitPath;
    double waitAt = 0;
};

struct GotoPanel {
    GoExec ex;
    bool execRow = false;         // il primo risultato viene dalla verifica: "Esegui", o il percorso di uno zip
    // "Confronta con…" (gotoOpenCompare): la cartella di partenza, a sinistra. Non vuota = "Vai a" sceglie la cartella di
    // destra del confronto: solo cartelle vere (non Questo PC, non archivi, non file), niente riga "Esegui", niente scheda
    // nuova, e la scelta apre la finestra del confronto invece di navigare. Vuota al chiudersi
    std::wstring cmpFrom;
    bool open = false;
    double openedAt = 0, closedAt = -1e18;
    TextField field;
    std::vector<Recent> recents;  // copia delle recenti del processo, presa a ogni gotoBuild: GoItem::recent la indicia
    std::vector<GoItem> items;
    std::vector<GoDir> dirs;
    std::unordered_map<std::wstring, int> dirIdx; // percorso in minuscolo → dirs
    std::vector<GoActive> active; // cartelle le cui sottocartelle entrano nella ricerca
    std::vector<GoRes> res;
    std::wstring q;               // ricerca piegata (per evidenziare le lettere)
    bool pathQuery = false;       // la ricerca contiene "\": si confronta il percorso
    std::wstring typed;           // percorso scritto
    int absDir = -1;              // percorso scritto: la cartella di cui si mostrano le sottocartelle
    int hot = 0, first = 0, visible = 0;
    HoverFade fade;               // la voce attiva entra in dissolvenza (DESIGN §5); da capo a ogni apertura
    float x = 0, y = 0, w = 0, h = 0, fieldY = 0, listY = 0, ih = 0; // geometria
};
static thread_local GotoPanel* t_gt = nullptr; // della finestra (base.h, ZF_WIN; winStateNew)
#define GT ZF_WIN(t_gt, "GT")

static bool gotoIsOpen() { return GT.open; }

// Minuscolo e senza accenti, carattere per carattere: stessa lunghezza dell'originale, così le
// posizioni trovate valgono anche per il testo da disegnare. "/" diventa "\".
static void foldText(const wchar_t* s, size_t n, std::wstring& out) {
    out.resize(n);
    for (size_t i = 0; i < n; i++) {
        wchar_t c = s[i];
        if (c < 0x80) {
            if (c >= L'A' && c <= L'Z') c += 32;
            else if (c == L'/') c = L'\\';
        } else {
            wchar_t b[4];
            if (FoldStringW(MAP_COMPOSITE, &c, 1, b, 4) > 0) c = b[0]; // è → e + accento: resta la e
            CharLowerBuffW(&c, 1);
        }
        out[i] = c;
    }
}
static void foldText(const std::wstring& s, std::wstring& out) { foldText(s.c_str(), s.size(), out); }

static int gotoDir(const std::wstring& path) {
    std::wstring k = dirKey(path);
    auto it = GT.dirIdx.find(k);
    if (it != GT.dirIdx.end()) return it->second;
    GoDir d;
    d.path = path;
    foldText(path, d.fold);
    GT.dirs.push_back(std::move(d));
    GT.dirIdx[k] = (int)GT.dirs.size() - 1;
    return (int)GT.dirs.size() - 1;
}

// Sottocartelle di una cartella aperta in una scheda: già in memoria
static int gotoDirFromListing(const Listing* l) {
    int di = gotoDir(l->path);
    GoDir& d = GT.dirs[di];
    if (d.from == l && d.fromGen == l->gen && d.ok) return di;
    d.names.clear(); d.folds.clear(); d.hidden.clear();
    for (const Entry& e : l->e) {
        if (!(e.attr & FILE_ATTRIBUTE_DIRECTORY)) continue;
        d.names.emplace_back(l->name(e), e.nameLen);
        d.folds.emplace_back();
        foldText(d.names.back(), d.folds.back());
        d.hidden.push_back((e.attr & FILE_ATTRIBUTE_HIDDEN) != 0);
        if ((int)d.names.size() >= gotolim::DIR_MAX) break;
    }
    d.ok = true;
    d.at = nowMs();
    d.from = l;
    d.fromGen = l->gen;
    return di;
}

// --- lettura delle sottocartelle (thread) -------------------------------------------------------
struct GoReq { HWND hwnd; std::vector<std::wstring> dirs; };
struct GoDirRes {
    std::wstring path;
    std::vector<std::wstring> names, folds;
    std::vector<uint8_t> hidden;
    bool ok = false;
    double ms = 0;                // dall'inizio della lettura
    int n = 0;                    // cartelle lette finora
};
ZF_WORK(WM_APP_GOTO, GoDirRes)

static void gotoReadRun(std::unique_ptr<GoReq> r) {
    SetThreadErrorMode(SEM_FAILCRITICALERRORS, nullptr); // niente "inserire un disco"
    double t0 = nowMs();
    int n = 0;
    for (const std::wstring& d : r->dirs) {
        GoDirRes* res = new GoDirRes;
        res->path = d;
        res->ok = readSubfolders(d, res->names, res->hidden);
        if ((int)res->names.size() > gotolim::DIR_MAX) {
            res->names.resize(gotolim::DIR_MAX);
            res->hidden.resize(gotolim::DIR_MAX);
        }
        res->folds.resize(res->names.size());
        for (size_t i = 0; i < res->names.size(); i++) foldText(res->names[i], res->folds[i]);
        res->ms = nowMs() - t0;
        res->n = ++n;
        workPost<WM_APP_GOTO>(r->hwnd, res);
    }
}

static void gotoRead(const std::vector<int>& which) {
    if (which.empty()) return;
    std::unique_ptr<GoReq> r(new GoReq{ A.hwnd, {} });
    double now = nowMs();
    for (int di : which) { r->dirs.push_back(GT.dirs[di].path); GT.dirs[di].askedAt = now; }
    // Prima le unità locali: una cartella di rete lenta non deve far aspettare le altre
    std::stable_partition(r->dirs.begin(), r->dirs.end(), [](const std::wstring& d) { return !slowPath(d); });
    if (!workStart<gotoReadRun>(r))
        for (int di : which) GT.dirs[di].askedAt = 0;
}

static bool gotoNeedsRead(const GoDir& d) {
    double now = nowMs();
    if (d.from) return false; // la tiene aggiornata la scheda
    if (d.askedAt > 0 && now - d.askedAt < ui::GOTO_ASK_AGAIN) return false;
    return now - d.at > ui::GOTO_STALE;
}

static void gotoSearch(bool keepHot);

static void onGotoDir(GoDirRes* r) {
    A.gotoReadMs = r->ms;
    A.gotoReadDirs = r->n;
    int di = gotoDir(r->path);
    GoDir& d = GT.dirs[di];
    if (!d.from) { // una scheda può averla riempita nel frattempo, con dati più freschi
        d.names.swap(r->names);
        d.folds.swap(r->folds);
        d.hidden.swap(r->hidden);
        d.ok = r->ok;
        d.at = nowMs();
    }
    d.askedAt = 0;
    delete r;
    if (GT.open) { gotoSearch(true); A.dirty = true; }
}

// --- eseguire un file o un comando ---------------------------------------------------------------
// Come Esegui di Windows: il testo scritto può essere un file (con i parametri) o un comando
// (`notepad`, `cmd /k dir`). Capire se lo è tocca il disco e il registro, quindi lo fa un thread
// (una verifica alla volta, la più recente); il thread UI mostra la riga "Esegui" quando l'esito
// arriva, e Invio la lancia (su un altro thread, con ShellExecuteExW). Una cartella resta una
// navigazione, e uno zip senza parametri si apre come lei. Un nome senza percorso si cerca nella cartella
// aperta, poi nel PATH e in App Paths.
struct GoRun {
    HWND hwnd = nullptr;
    bool launch = false;          // il lancio, non la verifica
    std::wstring text, cwd;       // verifica: il testo scritto, la cartella aperta (vuota: nessuna, es. in uno zip)
    bool slow = false;            // verifica: testo o cartella su un'unità lenta (slowPath: si chiede qui, sul thread UI)
    std::wstring prog, params;    // l'esito della verifica, o ciò che si lancia
    bool found = false;
    DWORD err = 0;                // lancio fallito
    double ms = 0;
};
ZF_WORK(WM_APP_GORUN, GoRun)

// La cartella di lavoro del lancio: quella aperta; senza (Questo PC, uno zip) come Esegui il profilo
// dell'utente, non quella con cui è partito [z]f. "" se non si legge. La dice anche il tooltip
static std::wstring goRunDir(const std::wstring& cwd) {
    return !cwd.empty() ? cwd : userHome();
}

static void goRunJob(std::unique_ptr<GoRun> r) {
    SetThreadErrorMode(SEM_FAILCRITICALERRORS, nullptr); // niente "inserire un disco"
    double t0 = nowMs();
    if (r->launch) {
        HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        SHELLEXECUTEINFOW sei = { sizeof sei };
        sei.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI; // l'esito lo dice un avviso nostro
        sei.lpFile = r->prog.c_str();
        sei.lpParameters = r->params.empty() ? nullptr : r->params.c_str();
        std::wstring dir = goRunDir(r->cwd);
        sei.lpDirectory = dir.empty() ? nullptr : dir.c_str();
        sei.nShow = SW_SHOWNORMAL;
        if (!ShellExecuteExW(&sei)) { r->err = GetLastError(); if (!r->err) r->err = ERROR_GEN_FAILURE; }
        if (SUCCEEDED(co)) CoUninitialize();
    } else {
#ifdef ZF_DEV
        testDelay(L"ZF_VERIFICA_LENTA"); // prove: ZF_VERIFICA_LENTA=<ms>, una verifica lenta come su una rete
#endif
        r->found = runAnalyze(r->text, r->cwd, r->prog, r->params, r->slow);
    }
    r->ms = nowMs() - t0;
    HWND h = r->hwnd;
    workPost<WM_APP_GORUN>(h, r.release());
}

// Parte la verifica del testo chiesto, se non ce n'è una in corso e non è già stata fatta
static void gotoRunKick() {
    GoExec& X = GT.ex;
    if (X.asked.empty()) return;
    // Lo stesso testo di una verifica già fatta (si è svuotato il campo e riscritto): l'esito c'è già, e senza
    // questa riga Invio aspetterebbe per niente (`settled` era stato azzerato dal cambio di testo)
    if (X.started == X.asked) { if (!X.busy) X.settled = true; return; }
    if (X.busy) return;
    std::unique_ptr<GoRun> r(new GoRun);
    r->hwnd = A.hwnd;
    r->text = X.asked;
    r->cwd = X.askedCwd;
    // Il testo come lo vede runAnalyze (con le variabili espanse: leggono solo l'ambiente): un percorso
    // assoluto conta per sé, la cartella aperta solo per un nome o un percorso relativo
    std::wstring t = expandEnvVars(X.asked);
    r->slow = t.size() > 2 && t[1] == L':' ? slowPath(t) : !r->cwd.empty() && slowPath(r->cwd);
    if (!workStart<goRunJob>(r)) { X.settled = true; return; } // senza thread niente esito: Invio non aspetta invano
    X.busy = true;
    X.started = X.asked;
}

// La verifica del testo di adesso non è ancora arrivata: lo stesso Invio non dà ancora il risultato
// definitivo, quindi aspetta (gotoWaitStart)
static bool gotoRunPending() { return !GT.ex.asked.empty() && !GT.ex.settled; }

// La cartella di lavoro di "Esegui": quella aperta, se è una vera cartella (non Questo PC, non uno zip)
static std::wstring gotoRunCwd() { return A.cur && !A.cur->isDrives && !A.cur->zipLen ? A.cur->path : L""; }

// Il testo scritto (senza spazi ai bordi) cambia: va verificato
static void gotoRunAsk(const std::wstring& t) {
    GoExec& X = GT.ex;
    if (t == X.asked) return;
    X.asked = t;
    X.askedCwd = gotoRunCwd();
    X.settled = false;
    if (X.wait) { X.wait = false; KillTimer(A.hwnd, 25); } // un Invio in attesa era per il testo di prima
    gotoRunKick();
}

// La cartella aperta non è più quella della verifica (rinominata con "Vai a" aperto): si rifà, o "Esegui" partirebbe
// nella cartella di prima e la riga di uno zip aprirebbe il percorso di prima. Vero se c'è un esito da aspettare
static bool gotoRunReask() {
    GoExec& X = GT.ex;
    const std::wstring cwd = gotoRunCwd();
    if (X.asked.empty() || cwd == X.askedCwd) return false;
    X.askedCwd = cwd;
    X.started.clear();
    X.settled = false;
    gotoRunKick();
    return gotoRunPending();
}

// La riga "Esegui" di prima resta mentre si scrivono i parametri, se il programma è lo stesso: il testo di
// adesso comincia con quello del programma di prima (con un confine: "notepad" non tiene "notepad2") e il
// resto sono i parametri scritti. Senza, la riga sparirebbe e tornerebbe a ogni tasto. Vera finché
// l'esito per il testo di adesso non arriva
static bool gotoExecKeeps(const std::wstring& t, std::wstring& params) {
    const GoExec& X = GT.ex;
    if (X.settled || !X.have || X.zip || X.forText.empty() || X.forText == t) return false; // con i parametri uno zip si esegue: decide l'esito
    size_t n = X.forText.size() >= X.params.size() && X.forText.compare(X.forText.size() - X.params.size(), std::wstring::npos, X.params) == 0
                   ? X.forText.size() - X.params.size() : X.forText.size();
    while (n > 0 && X.forText[n - 1] == L' ') n--;
    if (!n || t.size() < n || _wcsnicmp(t.c_str(), X.forText.c_str(), n) != 0) return false;
    if (t.size() > n && t[n] != L' ' && X.forText[n - 1] != L'"') return false; // il nome del programma continua
    size_t a = t.find_first_not_of(L' ', n);
    params = a == std::wstring::npos ? L"" : t.substr(a);
    return !params.empty() || !zipNameEnd(X.prog, X.prog.size()); // tolti i parametri, uno zip non si esegue più
}

// Il lancio non è riuscito: il nome del file e il perché (annullato, cioè UAC rifiutato, non è un errore)
static void gotoRunFail(const std::wstring& prog, DWORD err) {
    if (err == ERROR_CANCELLED) return;
    size_t k = prog.find_last_of(L'\\');
    notice(L"Impossibile eseguire " + (k == std::wstring::npos ? prog : prog.substr(k + 1)) + L": " + errWhy(err) +
           L" (codice " + std::to_wstring(err) + L")", false);
}

// false: non è partito e "Vai a" resta aperto col testo, per riprovare
static bool gotoRunLaunch() {
    const GoExec& X = GT.ex;
    if (renameRefuses(renameBlocks(X.cwd) || renameBlocks(X.prog))) return false; // partirebbe col nome di prima
    std::unique_ptr<GoRun> r(new GoRun);
    r->hwnd = A.hwnd;
    r->launch = true;
    r->prog = X.prog;
    r->params = X.params;
    r->cwd = X.cwd;
    if (!workStart<goRunJob>(r)) gotoRunFail(X.prog, GetLastError());
    return true;
}

static void gotoWaitDone(bool timedOut);

static void onGotoRun(GoRun* r) {
    GoExec& X = GT.ex;
    if (r->launch) {
        if (r->err) gotoRunFail(r->prog, r->err);
        delete r;
        A.dirty = true;
        return;
    }
    X.busy = false;
    if (r->ms > ui::LOG_RUN) hitchLog("vai a: verifica del comando lenta", r->found ? 1 : 0, r->ms);
    // Vale solo per il testo e la cartella aperta di quando è stata chiesta: se si è scritto altro, o si è
    // riaperto "Vai a" da un'altra cartella, l'esito si scarta (e il testo di adesso si verifica da capo)
    if (GT.open && r->text == X.asked && r->cwd == X.askedCwd) {
        X.have = r->found;
        X.forText = r->text;
        X.prog = r->prog;
        X.params = r->params;
        X.shownParams = r->params;
        X.cwd = r->cwd;
        X.zip = r->found && r->params.empty() && zipNameEnd(r->prog, r->prog.size());
        X.settled = true;
        X.started = X.asked; // riaperto "Vai a" con lo stesso testo mentre la verifica era in corso: basta questa
        // La riga compare (o sparisce) e diventa la voce attiva, a meno che si sia già scelta un'altra voce. Se
        // c'era già (rimasta dal testo di prima) cambiano solo i suoi dati, che si leggono al disegno; la riga di uno
        // zip è un'altra, e si rifà l'elenco
        if (GT.execRow != X.have || X.zip) gotoSearch(GT.hot != 0);
        if (X.wait) gotoWaitDone(false); // Invio premuto prima dell'esito
    } else {
        X.started.clear();
    }
    delete r;
    if (GT.open) gotoRunKick(); // un testo scritto mentre la verifica era in corso
    A.dirty = true;
}

// --- voci in memoria ---------------------------------------------------------------------------
// Il percorso può essere una scelta di questo "Vai a"? Sempre, tranne per "Confronta con…": lì solo una cartella
// vera (non Questo PC, non un archivio)
static bool gotoScopeOk(const std::wstring& path) { return GT.cmpFrom.empty() || cmpFolderOk(path); }

static void gotoAddItem(std::unordered_map<std::wstring, int>& seen, const std::wstring& path,
                        const std::wstring& label, int bonus, int recent, bool drive) {
    if (!gotoScopeOk(path)) return;
    std::wstring k = dirKey(path);
    auto it = seen.find(k);
    if (it != seen.end()) { // la stessa cartella da più fonti: i bonus si sommano
        GoItem& g = GT.items[it->second];
        g.bonus += bonus;
        if (recent >= 0) g.recent = recent;
        return;
    }
    GoItem g;
    g.path = path;
    g.label = label;
    g.name = folderTitle(path);
    g.recent = recent;
    g.drive = drive;
    g.bonus = bonus;
    foldText(g.label, g.labelFold);
    foldText(g.path, g.pathFold);
    seen[k] = (int)GT.items.size();
    GT.items.push_back(std::move(g));
}

// Bonus delle fonti, sommati al punteggio della corrispondenza (una lettera trovata vale 16)
enum { GB_FAV = 12, GB_TAB = 8, GB_DRIVE = 4, GB_RECENT = 4, GB_RECENT_RANK = 2, GB_CUR_CHILD = 3, GB_TAB_CHILD = 1,
       GB_HIDDEN = -6, GB_IN_PATH = -30 };

static std::wstring gotoTitleFor(const std::wstring& path) {
    int f = favIndex(path);
    if (f >= 0) return A.favs[f].label;
    for (const SideItem& d : A.drives) if (samePath(d.path, path)) return d.label;
    return folderTitle(path);
}

static void gotoBuild() {
    GT.items.clear();
    GT.active.clear();
    if ((int)GT.dirs.size() > gotolim::CACHE_MAX) { GT.dirs.clear(); GT.dirIdx.clear(); }
    std::unordered_map<std::wstring, int> seen;
    uint64_t now = fileTimeNow();
    for (const SideItem& f : A.favs) // "Vai a" va nelle cartelle: un preferito-file no (uno zip sì)
        if (!favPlain(f)) gotoAddItem(seen, f.path, f.label, GB_FAV, -1, false);
    for (const SideItem& d : A.drives) gotoAddItem(seen, d.path, d.label, GB_DRIVE, -1, d.drive); // percorsi di rete: icona di cartella
    // Schede: la cartella aperta (o in arrivo) di ognuna
    for (int i = 0; i < (int)A.tabs.size(); i++) {
        const Listing* l = i == A.tab ? A.cur : A.tabs[i].cur;
        std::wstring p = i == A.tab ? (A.loading ? A.loadPath : (l ? l->path : L""))
                                    : (A.tabs[i].pending ? A.tabs[i].pendingPath : (l ? l->path : L""));
        if (!p.empty()) gotoAddItem(seen, p, gotoTitleFor(p), GB_TAB, -1, false);
    }
    std::vector<std::pair<float, int>> ranked;
    recentSnapshot(GT.recents);
    for (int i = 0; i < (int)GT.recents.size(); i++) {
        float r = recentRank(GT.recents[i], now);
        ranked.push_back({ r, i });
        gotoAddItem(seen, GT.recents[i].path, gotoTitleFor(GT.recents[i].path), GB_RECENT + (int)(GB_RECENT_RANK * r), i, false);
    }
    gotoAddItem(seen, L"", L"Questo PC", 0, -1, false);
    A.gotoCands = (int)GT.items.size();

    // Una cartella riempita da una scheda che ora mostra altro (o è stata chiusa) torna a leggersi dal
    // disco: altrimenti le sue sottocartelle resterebbero quelle di allora. Il percorso conta oltre al
    // puntatore, perché una Listing nuova può nascere allo stesso indirizzo di una liberata.
    for (GoDir& d : GT.dirs) {
        if (!d.from) continue;
        bool live = false;
        for (int i = 0; i < (int)A.tabs.size() && !live; i++) {
            const Listing* l = i == A.tab ? A.cur : A.tabs[i].cur;
            live = l == d.from && samePath(l->path, d.path);
        }
        if (!live) d.from = nullptr;
    }

    // Sottocartelle: delle schede (in memoria), dei preferiti e delle recenti più usate (thread)
    std::vector<int> toRead;
    auto activate = [&](int di, int bonus) {
        for (const GoActive& a : GT.active) if (a.dir == di) return;
        GT.active.push_back({ di, bonus });
        if (gotoNeedsRead(GT.dirs[di])) toRead.push_back(di);
    };
    for (int i = 0; i < (int)A.tabs.size(); i++) {
        const Listing* l = i == A.tab ? A.cur : A.tabs[i].cur;
        if (l && !l->path.empty() && !l->isDrives && gotoScopeOk(l->path)) activate(gotoDirFromListing(l), i == A.tab ? GB_CUR_CHILD : GB_TAB_CHILD);
    }
    for (const SideItem& f : A.favs) if (!favPlain(f) && gotoScopeOk(f.path)) activate(gotoDir(f.path), 0);
    std::sort(ranked.begin(), ranked.end(), [](const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; });
    for (int i = 0; i < (int)ranked.size() && i < gotolim::READ_RECENTS; i++)
        if (gotoScopeOk(GT.recents[ranked[i].second].path)) activate(gotoDir(GT.recents[ranked[i].second].path), 0);
    for (const GoActive& a : GT.active) A.gotoCands += (int)GT.dirs[a.dir].names.size();
    gotoRead(toRead);
}

// --- ricerca -----------------------------------------------------------------------------------
static inline bool gotoWordSep(wchar_t c) {
    return c == L' ' || c == L'\\' || c == L'-' || c == L'_' || c == L'.' || c == L'(' || c == L'[';
}

// Punteggio di q in t (entrambi piegati, lunghi m e n); o: testo originale per le maiuscole
// interne (può mancare). -1 se le lettere non ci sono in ordine. marks: posizioni trovate.
// Come fzf (v1): la prima corrispondenza completa da sinistra, poi la finestra più corta che
// finisce lì, cercando all'indietro; dentro la finestra le lettere si prendono da sinistra.
static int fuzzyScore(const wchar_t* t, int n, const wchar_t* o, const wchar_t* q, int m, uint8_t* marks) {
    if (m == 0) return 0;
    if (m > n) return -1;
    int j = 0, end = -1;
    for (int i = 0; i < n; i++) if (t[i] == q[j] && ++j == m) { end = i; break; }
    if (end < 0) return -1;
    int start = end;
    j = m - 1;
    for (int i = end; i >= 0; i--) if (t[i] == q[j] && --j < 0) { start = i; break; }
    int score = 0, prev = -2;
    j = 0;
    for (int i = start; i <= end && j < m; i++) {
        if (t[i] != q[j]) continue;
        int s = 16;
        if (i == 0) s += 10;                                  // inizio del testo
        else if (gotoWordSep(t[i - 1])) s += 8;               // inizio di una parola
        else if (o && o[i] >= L'A' && o[i] <= L'Z' && o[i - 1] >= L'a' && o[i - 1] <= L'z') s += 7; // maiuscola interna
        if (prev == i - 1) s += 8;                            // consecutiva alla precedente
        else if (j > 0) s -= std::min(i - prev - 1, 10) + 2;  // buco
        if (marks) marks[i] = 1;
        score += s;
        prev = i;
        j++;
    }
    score -= std::min(start, 15) / 3;                        // comincia lontano dall'inizio
    if (start == 0 && end == m - 1) score += n == m ? 40 : 20; // uguale, o prefisso
    score -= std::min(n - m, 40) / 4;                         // a parità, il nome più corto
    return score;
}

// Le lettere di q a partire da j ci sono ancora, in ordine, in t?
static bool fuzzyRest(const std::wstring& t, const std::wstring& q, int j) {
    for (size_t i = 0; i < t.size() && j < (int)q.size(); i++) if (t[i] == q[j]) j++;
    return j == (int)q.size();
}

static std::wstring gotoResPath(const GoRes& r) {
    if (r.dir == -3) return GT.ex.prog;
    if (r.dir == -2) return GT.typed;
    if (r.dir == -1) return GT.items[r.idx].path;
    return joinPath(GT.dirs[r.dir].path, GT.dirs[r.dir].names[r.idx].c_str());
}

// Percorso completo piegato di una sottocartella, in buf
static void gotoChildPath(const GoDir& d, int c, std::wstring& buf) {
    buf = d.fold;
    if (!buf.empty() && buf.back() != L'\\') buf += L'\\';
    buf += d.folds[c];
}

// I migliori `keep` risultati, senza la stessa cartella due volte
static void gotoTop(size_t keep) {
    std::vector<GoRes>& R = GT.res;
    auto better = [](const GoRes& a, const GoRes& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.dir != b.dir ? a.dir < b.dir : a.idx < b.idx; // ordine stabile tra un tasto e l'altro
    };
    size_t k = std::min(R.size(), keep * 2);
    std::partial_sort(R.begin(), R.begin() + k, R.end(), better);
    R.resize(k);
    std::vector<GoRes> out;
    std::vector<std::wstring> seen;
    for (const GoRes& r : R) {
        std::wstring p = gotoResPath(r);
        bool dup = false;
        for (const std::wstring& s : seen) if (samePath(s, p)) { dup = true; break; }
        if (dup) continue;
        seen.push_back(std::move(p));
        out.push_back(r);
        if (out.size() >= keep) break;
    }
    R.swap(out);
}

// Campo vuoto: le cartelle recenti, dalla più "di casa", esclusa quella aperta
static void gotoSearchEmpty() {
    uint64_t now = fileTimeNow();
    std::wstring cur = !GT.cmpFrom.empty() ? GT.cmpFrom : A.cur ? A.cur->path : L"\x1"; // la cartella che si confronta, non quella aperta, per "Confronta con…"
    for (int i = 0; i < (int)GT.items.size(); i++) {
        const GoItem& g = GT.items[i];
        if (g.recent < 0 || samePath(g.path, cur)) continue;
        GT.res.push_back({ -1, i, (int)(recentRank(GT.recents[g.recent], now) * 1000), 0 });
    }
    if (GT.res.empty()) // prima volta: preferiti e unità, nel loro ordine
        for (int i = 0; i < (int)GT.items.size(); i++)
            if (!GT.items[i].path.empty() && !samePath(GT.items[i].path, cur)) GT.res.push_back({ -1, i, -i, 0 });
    gotoTop(gotolim::RESULTS);
}

static void gotoSearchFuzzy(const std::wstring& text) {
    foldText(text, GT.q);
    GT.pathQuery = GT.q.find(L'\\') != std::wstring::npos;
    const wchar_t* q = GT.q.c_str();
    int m = (int)GT.q.size();
    for (int i = 0; i < (int)GT.items.size(); i++) {
        const GoItem& g = GT.items[i];
        int s = GT.pathQuery ? -1 : fuzzyScore(g.labelFold.c_str(), (int)g.labelFold.size(), g.label.c_str(), q, m, nullptr);
        uint8_t where = 0;
        if (s < 0) {
            s = fuzzyScore(g.pathFold.c_str(), (int)g.pathFold.size(), g.path.c_str(), q, m, nullptr);
            where = 1;
            if (s >= 0 && !GT.pathQuery) s += GB_IN_PATH;
        }
        if (s >= 0) GT.res.push_back({ -1, i, s + g.bonus, where });
    }
    std::wstring buf;
    for (const GoActive& a : GT.active) {
        const GoDir& d = GT.dirs[a.dir];
        // Per il ripiego sul percorso: quante lettere trova già il percorso della cartella
        int jd = 0;
        for (size_t i = 0; i < d.fold.size() && jd < m; i++) if (d.fold[i] == q[jd]) jd++;
        if (jd < m && q[jd] == L'\\' && !d.fold.empty() && d.fold.back() != L'\\') jd++;
        for (int c = 0; c < (int)d.names.size(); c++) {
            const std::wstring& f = d.folds[c];
            int s = GT.pathQuery ? -1 : fuzzyScore(f.c_str(), (int)f.size(), d.names[c].c_str(), q, m, nullptr);
            uint8_t where = 0;
            if (s < 0) {
                if (!fuzzyRest(f, GT.q, jd)) continue;
                gotoChildPath(d, c, buf);
                s = fuzzyScore(buf.c_str(), (int)buf.size(), nullptr, q, m, nullptr);
                if (s < 0) continue;
                where = 1;
                if (!GT.pathQuery) s += GB_IN_PATH;
            }
            GT.res.push_back({ a.dir, c, s + a.bonus + (d.hidden[c] ? GB_HIDDEN : 0), where });
        }
    }
    gotoTop(gotolim::RESULTS);
}

// Percorso scritto: le sottocartelle del livello scritto, filtrate da quello che segue l'ultima "\"
static void gotoSearchPath(const std::wstring& text) {
    bool endsSep = text.back() == L'\\' || text.back() == L'/';
    std::wstring p = normalizePath(text), dir, rest;
    if (endsSep || (p.size() == 3 && p[1] == L':')) dir = p;
    else {
        size_t k = p.find_last_of(L'\\');
        if (k != std::wstring::npos) {
            dir = p.substr(0, k);
            if (dir.size() == 2 && dir[1] == L':') dir += L'\\';
            rest = p.substr(k + 1);
        }
    }
    GT.typed = rest.empty() && !dir.empty() ? dir : p;
    // "\\server" da solo non si può elencare
    bool canList = dir.size() >= 3 && !(dir[0] == L'\\' && dir.find(L'\\', 2) == std::wstring::npos);
    // Il percorso scritto come voce: non sapendo se è una cartella (un file, un nome che non c'è) "Confronta con…" non
    // lo offre. Solo quello di cui la lettura ha detto che si elenca (known)
    auto typedRow = [&](bool known) { if (GT.cmpFrom.empty() || known) GT.res.push_back({ -2, 0, 0, 0 }); };
    if (!canList) { typedRow(false); return; }
    if (!gotoScopeOk(dir)) return; // dentro un archivio: niente da scegliere
    if (A.cur && samePath(A.cur->path, dir) && !A.cur->isDrives) GT.absDir = gotoDirFromListing(A.cur);
    else GT.absDir = gotoDir(dir);
    GoDir& d = GT.dirs[GT.absDir];
    if (gotoNeedsRead(d)) {
        gotoRead({ GT.absDir });
        SetTimer(A.hwnd, 9, ui::LOADING_AFTER, nullptr); // per mostrare "caricamento…" se è lenta
    }
    foldText(rest, GT.q);
    int m = (int)GT.q.size();
    if (!m) { // la cartella stessa, poi tutte le sottocartelle nell'ordine della lista
        typedRow(d.ok);
        for (int c = 0; c < (int)d.names.size(); c++) GT.res.push_back({ GT.absDir, c, -c, 0 });
        return;
    }
    for (int c = 0; c < (int)d.names.size(); c++) {
        int s = fuzzyScore(d.folds[c].c_str(), (int)d.folds[c].size(), d.names[c].c_str(), GT.q.c_str(), m, nullptr);
        if (s >= 0) GT.res.push_back({ GT.absDir, c, s + (d.hidden[c] ? GB_HIDDEN : 0), 0 });
    }
    gotoTop(gotolim::RESULTS);
    if (GT.res.empty()) typedRow(false); // niente: si può comunque provare ad aprirlo (non per il confronto: una cartella che non c'è non si confronta)
}

static bool gotoIsPathText(const std::wstring& t) {
    if (t.size() >= 2 && t[1] == L':' && ((t[0] | 32) >= L'a' && (t[0] | 32) <= L'z')) return true;
    return (t.size() >= 2 && t[0] == L'\\' && t[1] == L'\\') || (!t.empty() && t[0] == L'%');
}

static const wchar_t* gotoNote(); // riga senza voci: "Nessuna cartella", "caricamento…"

static void gotoLayout() {
    float W = (float)G.w, H = (float)G.h, gap = px(ui::GAP_M);
    GT.ih = A.rowH;
    GT.w = floorf(std::min(px(ui::GOTO_W), W - px(ui::GAP_XL) * 2));
    GT.x = floorf((W - GT.w) * 0.5f);
    // Con più riquadri sotto la riga del percorso del riquadro attivo, al suo centro: è lì che va
    if (A.panes.size() > 1) GT.x = floorf(std::max(0.0f, std::min(W - GT.w, A.paneX + (A.paneW - GT.w) * 0.5f)));
    GT.y = A.pathY + A.topH + px(ui::GAP_S);
    GT.fieldY = GT.y + gap;
    GT.listY = GT.fieldY + A.rowH + gap;
    int n = (int)GT.res.size();
    int note = gotoNote() ? 1 : 0;
    int fit = (int)((H - px(ui::GAP_S) - px(ui::MENU_PAD_Y) - GT.listY) / GT.ih);
    int rows = std::max(1, std::min(ui::GOTO_ROWS, fit));
    GT.visible = std::max(0, std::min(n, rows - note));
    GT.h = GT.listY - GT.y + (GT.visible + note) * GT.ih + px(ui::MENU_PAD_Y);
    GT.first = std::max(0, std::min(GT.first, n - GT.visible));
}

static void gotoEnsureVisible() {
    gotoLayout();
    if (GT.hot < GT.first) GT.first = GT.hot;
    if (GT.hot >= GT.first + GT.visible) GT.first = GT.hot - GT.visible + 1;
    GT.first = std::max(0, GT.first);
}

// keepHot: stessa ricerca con voci nuove (sottocartelle arrivate dal thread): resta attiva la
// stessa voce, se c'è ancora. Altrimenti si riparte dalla prima.
static void gotoSearch(bool keepHot) {
    double t0 = nowMs();
    std::wstring hotPath;
    bool hadHot = keepHot && GT.hot >= 0 && GT.hot < (int)GT.res.size();
    if (hadHot) hotPath = gotoResPath(GT.res[GT.hot]);
    GT.res.clear();
    GT.q.clear();
    GT.pathQuery = false;
    GT.typed.clear();
    GT.absDir = -1;
    GT.execRow = false;
    std::wstring t = GT.field.text;
    while (!t.empty() && t.back() == L' ') t.pop_back();
    size_t a = t.find_first_not_of(L' ');
    t = a == std::wstring::npos ? L"" : t.substr(a);
    if (t.empty()) gotoSearchEmpty();
    else if (gotoIsPathText(t)) gotoSearchPath(t);
    else gotoSearchFuzzy(t);
    const bool run = GT.cmpFrom.empty(); // "Confronta con…" sceglie una cartella: un file o un comando non c'entrano
    if (run) gotoRunAsk(t); // un file o un comando? l'esito arriva da un thread (onGotoRun)
    std::wstring keptParams;
    bool kept = run && !t.empty() && gotoExecKeeps(t, keptParams); // la riga di prima, in attesa dell'esito per questo testo
    if (run && !t.empty() && GT.ex.have && GT.ex.forText == t && GT.ex.zip) {
        // Uno zip da solo (percorso, anche tra virgolette o con %variabili%, o nome nella cartella aperta): in
        // cima il suo percorso intero come voce, che si apre come cartella; una volta sola nell'elenco
        GT.typed = GT.ex.prog;
        GT.res.erase(std::remove_if(GT.res.begin(), GT.res.end(), [](const GoRes& r) { return samePath(gotoResPath(r), GT.ex.prog); }),
                     GT.res.end());
        GT.res.insert(GT.res.begin(), GoRes{ -2, 0, 0, 0 });
        GT.execRow = true;
    } else if (run && !t.empty() && ((GT.ex.have && GT.ex.forText == t) || kept)) { // in cima, e voce attiva (hot = 0 qui sotto)
        GT.ex.shownParams = kept ? keptParams : GT.ex.params;
        GT.res.insert(GT.res.begin(), GoRes{ -3, 0, 0, 0 });
        GT.execRow = true;
        // La voce "percorso scritto" ripeterebbe il comando con l'icona di una cartella: con "Esegui" non si
        // mostra. Senza "Esegui" resta com'è
        GT.res.erase(std::remove_if(GT.res.begin() + 1, GT.res.end(), [](const GoRes& r) { return r.dir == -2; }),
                     GT.res.end());
    }
    int first = GT.first;
    GT.hot = 0;
    GT.first = 0;
    if (hadHot) {
        for (int i = 0; i < (int)GT.res.size(); i++)
            if (samePath(gotoResPath(GT.res[i]), hotPath)) { GT.hot = i; GT.first = first; break; }
    }
    hoverFadeMoved(GT.fade, GT.res.empty() ? -1 : GT.hot);
    gotoEnsureVisible();
    A.gotoSearchMs = nowMs() - t0;
    if (A.gotoSearchMs > A.gotoSearchMax) A.gotoSearchMax = A.gotoSearchMs;
    if (A.gotoSearchMs > ui::LOG_GOTO) hitchLog("vai a: ricerca lenta", (unsigned)GT.res.size(), A.gotoSearchMs);
    A.dirty = true;
}

static const wchar_t* gotoNote() {
    // Con "Esegui" (o col percorso di uno zip, che accende lo stesso execRow) la lista ha una voce vera: le note sono
    // per l'elenco senza voci, e la cartella dei parametri (`app.exe C:\x\a.txt`) non è quella che si cerca
    if (GT.execRow) return nullptr;
    if (GT.absDir >= 0) {
        const GoDir& d = GT.dirs[GT.absDir];
        if (!d.ok && d.askedAt > 0) return nowMs() - d.askedAt > ui::LOADING_AFTER ? L"caricamento\x2026" : nullptr;
        if (!d.ok && d.at > 0 && GT.res.size() <= 1) return L"Impossibile leggere la cartella";
    }
    return GT.res.empty() ? L"Nessuna cartella" : nullptr;
}

// --- apertura, chiusura, comandi -----------------------------------------------------------------
// Annulla l'Invio in attesa dell'esito (Esc, un tasto, il testo che cambia, il pannello che si chiude)
static void gotoWaitCancel() {
    if (!GT.ex.wait) return;
    GT.ex.wait = false;
    KillTimer(A.hwnd, 25);
    A.dirty = true;
}

static void gotoClose() {
    if (!GT.open) return;
    gotoWaitCancel();
    GT.open = false;
    GT.cmpFrom.clear();
    GT.closedAt = nowMs();
    tipHide();
    A.dirty = true;
}

// Apre il pannello con questo testo, tutto selezionato: si scrive sopra o si incolla. Se è già
// aperto cambia solo il testo.
static void gotoStart(const std::wstring& text) {
    double t0 = nowMs();
    if (!GT.open) {
        menuClose();
        optionsClose();
        tipHide();
        renameCommitAll();
        GT.open = true;
        GT.openedAt = nowMs();
        GT.fade = HoverFade();
        GT.ex.asked.clear(); // ogni apertura riparte: la cartella aperta può essere un'altra
        GT.ex.started.clear();
        GT.ex.have = false;
        GT.ex.settled = false;
        gotoWaitCancel();
        gotoBuild();
    }
    GT.field.set(text, 0, (int)text.size());
    g_clipBoxGen = g_clipGen;
    GT.first = 0;
    gotoSearch(false);
    A.gotoOpenMs = nowMs() - t0;
    A.gotoSearchMax = A.gotoSearchMs;
    A.hover = -1;
    A.dirty = true;
}

static void gotoOpen() {
    if (GT.open) { gotoClose(); return; } // la stessa scorciatoia lo richiude
    gotoStart(L"");
}

// Dalla cartella aperta (clic sul percorso, Ctrl+L, F4): il suo percorso con "\" in fondo, così si
// vedono subito le sue sottocartelle, prese dalla lista senza toccare il disco. Questo PC: campo vuoto.
static void gotoOpenHere() {
    std::wstring p = A.cur && !A.cur->isDrives ? A.cur->path : L"";
    if (!p.empty() && p.back() != L'\\') p += L'\\';
    gotoStart(p);
}

// "Confronta con…" (M_CMP_WITH, Alt+C): "Vai a" per scegliere la cartella da confrontare con from (la sua, a sinistra).
// Se "Vai a" era già aperto, si riparte: le voci e lo scopo cambiano
static void gotoOpenCompare(const std::wstring& from) {
    if (GT.open) gotoClose();
    GT.cmpFrom = from;
    gotoStart(L"");
}

static void gotoGo(const std::wstring& p, bool newTab) {
    // La cartella di partenza scritta per intero: un confronto con se stessa dice "uguale" per ogni voce. "Vai a" resta aperto
    if (!GT.cmpFrom.empty() && samePath(GT.cmpFrom, p)) { notice(L"Scegli un'altra cartella", true); return; }
    // Una sottocartella chiamata «x.zip» arriva dall'elenco senza passare da gotoScopeOk (che guarda solo il padre):
    // il limite è lo stesso di cmpFolderOk, scritto in DESIGN §7
    if (!GT.cmpFrom.empty() && !cmpFolderOk(p)) { notice(L"Una cartella chiamata .zip non si confronta", true); return; }
    const std::wstring from = GT.cmpFrom; // gotoClose lo azzera
    gotoClose();
    if (!from.empty()) { cmpWinOpen(from, p); return; } // la scelta è la cartella di destra; Ctrl+Invio e clic centrale come Invio
    if (newTab) tabNew(p, false);
    else navigate(p, 1, L"");
}

// La voce i viene dalla verifica ("Esegui", o il percorso di uno zip): è in cima, e finché se ne aspetta una nuova
// il suo percorso non vale
static bool gotoRunRow(int i) { return GT.execRow && i == 0; }

// La verifica del testo di adesso è ancora in corso: si ricorda la scelta (la voce per percorso, perché l'elenco
// cambia quando l'esito arriva) e si aspetta. Un secondo Invio o clic cambia la scelta, non l'inizio dell'attesa
static void gotoWaitStart(int i, bool newTab) {
    GoExec& X = GT.ex;
    bool valid = i >= 0 && i < (int)GT.res.size() && !gotoRunRow(i);
    if (i >= 0 && i < (int)GT.res.size()) GT.hot = i; // l'anello sta sulla voce attiva: un clic su un'altra riga la sceglie
    X.waitTab = newTab;
    X.waitFirst = i <= 0;
    X.waitHasPath = valid;
    X.waitPath = valid ? gotoResPath(GT.res[i]) : std::wstring();
    if (X.wait) return;
    X.wait = true;
    X.waitAt = nowMs();
    SetTimer(A.hwnd, 25, ui::LOADING_AFTER, nullptr); // l'anello dopo LOADING_AFTER, poi il tetto
    A.dirty = true;
}

static void gotoWaitTimer();

// L'esito è arrivato (o è scaduto il tetto): si fa quello che Invio avrebbe fatto con l'esito in mano. Se la scelta
// era la prima voce, "Esegui" (uno zip da solo invece si apre); altrimenti la voce scelta, o la prima dell'elenco
// se la scelta era la riga di prima. Allo scadere, la voce senza la riga della verifica
static void gotoWaitDone(bool timedOut) {
    GoExec& X = GT.ex;
    double ms = nowMs() - X.waitAt;
    bool tab = X.waitTab, first = X.waitFirst, has = X.waitHasPath;
    std::wstring p = X.waitPath;
    gotoWaitCancel();
    if (timedOut) hitchLog("vai a: Invio senza esito della verifica, si apre la voce scelta", 0, ms);
    else if (ms > ui::LOG_RUN_WAIT) hitchLog("vai a: Invio ha aspettato la verifica del comando", X.have ? 1 : 0, ms);
    // Anche dopo un'attesa: la cartella aperta può essere cambiata mentre si aspettava (una rinomina finita)
    if (!timedOut && first && gotoRunReask()) { // la stessa attesa: l'anello resta e il tetto non riparte
        const double at = X.waitAt;
        gotoWaitStart(-1, tab);
        X.waitAt = at;
        gotoWaitTimer(); // il timer sul tempo che resta, non di nuovo da capo
        return;
    }
    if (!timedOut && X.have && X.forText == X.asked && first) {
        if (X.zip) { gotoGo(std::wstring(X.prog), tab); return; } // uno zip da solo si apre come cartella
        if (gotoRunLaunch()) gotoClose();
        return;
    }
    if (!has) { // la scelta era la riga della verifica di prima, o l'elenco era vuoto: la prima voce che c'è
        const size_t k = GT.execRow ? 1 : 0;
        if (k < GT.res.size()) { p = gotoResPath(GT.res[k]); has = true; }
    }
    if (has) gotoGo(p, tab);
    else if (timedOut) notice(L"La verifica del comando non ha risposto", false); // niente voce da aprire: Invio non resta muto
}

// Il tetto dell'attesa (timer 25): prima compare l'anello (dopo LOADING_AFTER), poi allo scadere si apre la voce
static void gotoWaitTimer() {
    KillTimer(A.hwnd, 25);
    GoExec& X = GT.ex;
    if (!GT.open || !X.wait) return;
    double el = nowMs() - X.waitAt, left = ui::GOTO_RUN_WAIT_MAX - el;
    A.dirty = true;
    if (left <= 0) { gotoWaitDone(true); return; }
    // Un timer può scattare un tick prima: se l'anello non è ancora dovuto si riarma per lui, poi per il tetto
    double next = el < ui::LOADING_AFTER ? ui::LOADING_AFTER - el : left;
    SetTimer(A.hwnd, 25, (UINT)std::max(1.0, ceil(next)), nullptr);
}

static void gotoExec(int i, bool newTab) {
    if (gotoRunPending()) { gotoWaitStart(i, newTab); return; } // l'esito di adesso non c'è ancora
    if (i < 0 || i >= (int)GT.res.size()) {
        // "Confronta con…": la riga del percorso scritto compare solo a lettura finita (typedRow), e un Invio prima
        // non trovava niente da aprire e non diceva niente
        if (!GT.cmpFrom.empty() && !GT.field.text.empty()) {
            const bool reading = GT.absDir >= 0 && !GT.dirs[GT.absDir].ok && GT.dirs[GT.absDir].askedAt > 0;
            notice(reading ? L"La cartella si sta ancora leggendo" : L"Non è una cartella da confrontare", true);
        }
        return;
    }
    // La riga "Esegui" o quella di uno zip vengono dalla verifica nella cartella aperta di allora: rinominata intanto,
    // si rifà e si aspetta l'esito (gotoWaitDone), o si aprirebbe il percorso di prima
    if (gotoRunRow(i) && gotoRunReask()) { gotoWaitStart(i, newTab); return; }
    if (GT.res[i].dir == -3) { // "Esegui": Ctrl+Invio e clic centrale fanno lo stesso
        if (gotoRunLaunch()) gotoClose();
        return;
    }
    gotoGo(gotoResPath(GT.res[i]), newTab);
}

// Tab: la voce diventa il testo, con "\" in fondo: si vedono le sue sottocartelle
static void gotoComplete() {
    if (GT.hot < 0 || GT.hot >= (int)GT.res.size() || GT.res[GT.hot].dir == -3) return; // "Esegui" non è una cartella
    // La riga di uno zip con la cartella rinominata ha il percorso di prima (gotoExec): la verifica si rifà e questo
    // Tab non fa altro; il successivo, a esito arrivato, completa la riga nuova
    if (gotoRunRow(GT.hot) && (gotoRunReask() || gotoRunPending())) return;
    std::wstring p = gotoResPath(GT.res[GT.hot]);
    if (p.empty()) return; // Questo PC
    if (p.back() != L'\\') p += L'\\';
    if (p == GT.field.text) return;
    GT.field.set(p, (int)p.size(), (int)p.size());
    gotoSearch(false);
}

// --- input: true se l'evento è del pannello ----------------------------------------------------
// Un Invio aspetta l'esito: un altro tasto lo annulla (DESIGN §7), anche con Alt (alt: da WM_SYSKEYDOWN,
// prima delle scorciatoie, dopo il controllo dei gesti: Alt+lettera, Alt+F4 e F10 non arrivano a
// gotoKey). Non i modificatori da soli, né F12 (il pannello dei tempi resta raggiungibile), né Invio
// senza Alt, che è quello in attesa
static void gotoWaitKey(WPARAM vk, bool alt) {
    if (!GT.open || !GT.ex.wait) return;
    if ((alt || vk != VK_RETURN) && vk != VK_F12 && !keyIsModifier(vk)) gotoWaitCancel();
}

static bool gotoKey(WPARAM vk, bool ctrl, bool shift) {
    if (!GT.open) return false;
    if (GT.ex.wait && vk == VK_ESCAPE) { gotoWaitCancel(); return true; } // Esc annulla l'attesa, e basta
    gotoWaitKey(vk, false);
    int n = (int)GT.res.size();
    switch (vk) {
    case VK_F12: return false; // il pannello dei tempi resta raggiungibile
    case VK_ESCAPE: // prima svuota la ricerca, poi chiude
        if (!GT.field.text.empty()) { GT.field.set(L"", 0, 0); gotoSearch(false); }
        else gotoClose();
        break;
    case VK_RETURN: gotoExec(GT.hot, ctrl); break;
    case VK_TAB: gotoComplete(); break;
    case VK_UP: case VK_DOWN:
        if (n) { GT.hot = (GT.hot + (vk == VK_DOWN ? 1 : -1) + n) % n; gotoEnsureVisible(); }
        break;
    case VK_PRIOR: case VK_NEXT:
        if (n) {
            int step = std::max(1, GT.visible - 1);
            GT.hot = std::max(0, std::min(n - 1, GT.hot + (vk == VK_NEXT ? step : -step)));
            gotoEnsureVisible();
        }
        break;
    default:
        // Le scorciatoie di "Vai a" (dalla tabella): la sua lo richiude, quella del percorso riparte
        // dalla cartella aperta
        if (int cmd = shortcutCmd((UINT)vk, (ctrl ? KC : 0) | (shift ? KS : 0)); cmd == M_GOTO || cmd == M_EDIT_PATH) {
            if (cmd == M_GOTO) gotoClose();
            else gotoOpenHere();
            break;
        }
        {
            std::wstring before = GT.field.text;
            GT.field.key(A.hwnd, vk, ctrl, shift);
            if (GT.field.text != before) gotoSearch(false);
        }
        break;
    }
    A.dirty = true;
    return true;
}

static bool gotoChar(wchar_t c) {
    if (!GT.open) return false;
    gotoWaitCancel();
    GT.field.insert(std::wstring(1, c));
    gotoSearch(false);
    return true;
}

static bool gotoInside(int x, int y) { return x >= GT.x && x < GT.x + GT.w && y >= GT.y && y < GT.y + GT.h; }

static int gotoRowAt(int x, int y) {
    if (!GT.open || x < GT.x || x >= GT.x + GT.w || y < GT.listY) return -1;
    int i = (int)((y - GT.listY) / GT.ih);
    if (i >= GT.visible) return -1;
    i += GT.first;
    return i < (int)GT.res.size() ? i : -1;
}

static bool gotoMouseMove(int x, int y) {
    if (!GT.open) return false;
    if (GT.ex.wait) return true; // la voce attiva è quella che aspetta l'esito (e porta l'anello): il mouse non la sposta
    int r = gotoRowAt(x, y);
    if (r >= 0 && r != GT.hot) { GT.hot = r; A.dirty = true; }
    return true;
}

// Clic (middle: clic centrale). Fuori dal pannello chiude e basta, come i menu.
static bool gotoMouseDown(int x, int y, bool middle, bool ctrl) {
    if (!GT.open) return false;
    if (!gotoInside(x, y)) { gotoClose(); return true; }
    int r = gotoRowAt(x, y);
    if (r >= 0) gotoExec(r, middle || ctrl);
    return true;
}

// Il secondo clic di un doppio clic arriva quando il pannello si è già chiuso: non deve aprire
// la voce che nella lista, sotto, si trova in quel punto. Un doppio clic sul percorso vuoto l'ha
// appena aperto con il primo clic: il secondo non lo richiude.
static bool gotoDblClk(int x, int y, bool ctrl) {
    if (GT.open && onPathBar(x, y) && nowMs() - GT.openedAt < GetDoubleClickTime()) return true;
    if (GT.open) return gotoMouseDown(x, y, false, ctrl);
    return nowMs() - GT.closedAt < GetDoubleClickTime();
}

static bool gotoWheel(int x, int y, int lines) {
    if (!GT.open) return false;
    if (gotoInside(x, y)) {
        int n = (int)GT.res.size();
        GT.first = std::max(0, std::min(n - GT.visible, GT.first - lines * ui::WHEEL_LINES));
        int r = gotoRowAt(x, y);
        if (r >= 0 && !GT.ex.wait) GT.hot = r; // come il mouse che si muove: durante l'attesa la voce attiva non cambia
        A.dirty = true;
    }
    return true;
}

// --- disegno -----------------------------------------------------------------------------------
struct GoRow {
    std::wstring label, sub;      // nome e percorso (in C_DIM)
    std::vector<uint8_t> markL, markS;
    int icon = MI_FOLDER;         // un MenuIcon (drawPanelItem)
    const std::wstring* iconPath = nullptr;
    std::wstring zip;             // il percorso di uno zip, per la sua icona (gotoZipIcon)
    bool dim = false;
};

// Uno zip si apre come una cartella ma ha la sua icona, come nella lista e nella barra laterale (dall'estensione, senza
// disco: una cartella vera che si chiama "x.zip" prende la stessa, come tra i preferiti)
static void gotoZipIcon(GoRow& o, const std::wstring& path) {
    size_t n = path.size();
    while (n && path[n - 1] == L'\\') n--;
    if (!zipNameEnd(path, n)) return;
    o.zip.assign(path, 0, n);
    o.icon = MI_FILE;
    o.iconPath = &o.zip;
}

// Testo di una voce e lettere trovate. Le posizioni trovate nel percorso completo (where 1) si
// riportano sul nome e sul percorso mostrati.
static void gotoRow(const GoRes& r, GoRow& o) {
    int m = (int)GT.q.size();
    const wchar_t* q = GT.q.c_str();
    std::wstring full, fullFold;
    size_t nameStart = 0, subLen = 0;
    bool subIsFull = false, labelIsName = true;
    const std::wstring* labelFold = nullptr;
    if (r.dir == -3) { // "Esegui: " e il comando intero, con l'icona del file
        o.label = L"Esegui:";
        o.sub = GT.ex.prog + (GT.ex.shownParams.empty() ? L"" : L" " + GT.ex.shownParams);
        o.icon = MI_FILE;
        o.iconPath = &GT.ex.prog;
        o.markL.assign(o.label.size() + 1, 0);
        o.markS.assign(o.sub.size() + 1, 0);
        return;
    }
    if (r.dir == -2) {
        o.label = GT.typed;
        o.markL.assign(o.label.size() + 1, 0);
        gotoZipIcon(o, GT.typed);
        return;
    }
    if (r.dir == -1) {
        const GoItem& g = GT.items[r.idx];
        o.label = g.label;
        o.icon = g.drive ? MI_DRIVE : MI_FOLDER;
        o.iconPath = &g.path;
        if (!g.drive) gotoZipIcon(o, g.path); // preferiti e recenti
        labelFold = &g.labelFold;
        labelIsName = g.label == g.name;
        full = g.path;
        fullFold = g.pathFold;
        nameStart = full.size() >= g.name.size() ? full.size() - g.name.size() : 0;
        if (labelIsName && !full.empty()) {
            subLen = nameStart; // la cartella che la contiene, senza "\" finale (tranne "C:\")
            if (subLen > 3 && full[subLen - 1] == L'\\') subLen--;
            o.sub = full.substr(0, subLen);
        } else {
            o.sub = full; // il nome mostrato non è quello della cartella: percorso intero
            subIsFull = true;
        }
    } else {
        const GoDir& d = GT.dirs[r.dir];
        o.label = d.names[r.idx];
        o.dim = d.hidden[r.idx] != 0;
        labelFold = &d.folds[r.idx];
        o.sub = d.path;
        subLen = d.path.size();
        if (r.where == 1) {
            gotoChildPath(d, r.idx, fullFold);
            nameStart = fullFold.size() - o.label.size();
        }
    }
    o.markL.assign(o.label.size() + 1, 0);
    o.markS.assign(o.sub.size() + 1, 0);
    if (!m) return;
    if (r.where == 0) {
        fuzzyScore(labelFold->c_str(), (int)labelFold->size(), o.label.c_str(), q, m, o.markL.data());
        return;
    }
    std::vector<uint8_t> mk(fullFold.size() + 1, 0);
    fuzzyScore(fullFold.c_str(), (int)fullFold.size(), nullptr, q, m, mk.data());
    for (size_t p = 0; p < fullFold.size(); p++) {
        if (!mk[p]) continue;
        if (subIsFull) { if (p < o.sub.size()) o.markS[p] = 1; }
        else if (p < subLen) o.markS[p] = 1;
        else if (p >= nameStart && labelIsName && p - nameStart < o.label.size()) o.markL[p - nameStart] = 1;
    }
}

static void drawGoto(double dt) {
    if (!GT.open) return;
    gotoLayout();
    hoverFadeUpdate(GT.fade, GT.hot, dt);
    PanelEnter e = panelEnter(GT.openedAt, ui::DUR_MENU);
    float k = e.k, dy = e.dy, gap = px(ui::GAP_M), pad = px(ui::MENU_PAD_X);
    drawPanel(GT.x, GT.y - dy, GT.w, GT.h, px(ui::R_M), k);
    // Casella di testo
    float fx = GT.x + gap, fw = GT.w - gap * 2, fh = A.rowH, fy = GT.fieldY - dy;
    drawField(GT.field, fx, fy, fw, fh, GT.cmpFrom.empty() ? L"Vai a una cartella\x2026" : L"Confronta con quale cartella?\x2026", k); // lo scopo, dove si scrive (DESIGN §7)
    // Voci
    int n = (int)GT.res.size();
    float ih = GT.ih, textOff = floorf((ih - F.lineH) * 0.5f);
    float iconW = (float)I.size + px(ui::GAP_M);
    bool scroll = GT.visible < n;
    float right = GT.x + GT.w - pad - (scroll ? px(ui::GAP_S) : 0);
    float y = GT.listY - dy;
    GoRow row;
    for (int i = GT.first; i < GT.first + GT.visible && i < n; i++, y += ih) {
        row = GoRow();
        gotoRow(GT.res[i], row);
        float tx = drawPanelItem(GT.x, GT.w, y, ih, pad, hoverAlpha(GT.fade, i), row.icon, row.iconPath, row.dim, iconW, k);
        // Invio sta aspettando l'esito della verifica (da più di LOADING_AFTER): l'anello a destra della voce attiva
        bool spin = GT.ex.wait && i == GT.hot && nowMs() - GT.ex.waitAt >= ui::LOADING_AFTER;
        float spinD = floorf(FI.lineH * ui::SPIN_SIZE), rowRight = spin ? right - spinD - gap : right; // misura degli altri anelli
        if (spin) drawSpinner(right - spinD * 0.5f, y + ih * 0.5f, spinD, fadeA(C_DIM_SEL, k)); // la voce attiva è sul fondo C_SEL
        // Il nome prende quello che gli serve, fino a GOTO_NAME_MAX dello spazio se c'è il percorso
        float nameMax = row.sub.empty() ? rowRight : tx + floorf((rowRight - tx) * ui::GOTO_NAME_MAX);
        uint32_t lc = row.dim ? C_FAINT : C_TEXT, sc = row.dim ? C_FAINT : i == GT.hot ? C_DIM_SEL : C_DIM;
        float ex = drawTextMarked(tx, y + textOff, row.label.c_str(), (int)row.label.size(), fadeA(lc, k), nameMax,
                                  row.markL.data(), fadeA(C_ACCENT, k));
        if (!row.sub.empty() && ex + gap < rowRight)
            drawTextMarked(ex + gap, y + textOff, row.sub.c_str(), (int)row.sub.size(), fadeA(sc, k), rowRight,
                           row.markS.data(), fadeA(C_ACCENT, k));
    }
    if (const wchar_t* note = gotoNote())
        drawText(GT.x + pad, y + textOff, note, (int)wcslen(note), fadeA(C_DIM, k), right);
    drawPanelScroll(GT.x + GT.w, GT.listY - dy, GT.visible * ih, GT.first, GT.visible, n, k);
}

// --- tooltip -------------------------------------------------------------------------------------
static bool gotoTipTarget(int x, int y, int& index) {
    index = gotoRowAt(x, y);
    return index >= 0;
}

static bool gotoTipBuild(int index) {
    if (!GT.open || index < 0 || index >= (int)GT.res.size()) return false;
    const GoRes& r = GT.res[index];
    if (r.dir == -3) {
        T.title = L"Esegui";
        tipRow(L"Programma", GT.ex.prog);
        if (!GT.ex.shownParams.empty()) tipRow(L"Parametri", GT.ex.shownParams);
        std::wstring dir = goRunDir(GT.ex.cwd); // quella del lancio, anche in Questo PC e negli zip
        if (!dir.empty()) tipRow(L"Cartella di lavoro", dir);
        tipRow(L"Esegui", shortcutFor(M_OPEN)); // solo Invio: in "Vai a" un clic apre, il "doppio clic" della tabella non c'entra
        return true;
    }
    std::wstring p = gotoResPath(r);
    GoRow row;
    gotoRow(r, row);
    T.title = r.dir == -2 ? p : row.label;
    tipRow(L"Percorso", p.empty() ? L"Questo PC" : p);
    if (r.dir == -1 && GT.items[r.idx].recent >= 0) {
        const Recent& rc = GT.recents[GT.items[r.idx].recent];
        tipRow(L"Aperta", (rc.visits == 1 ? std::wstring(L"una volta") : std::to_wstring(rc.visits) + L" volte") +
                          L", l'ultima " + dateLine(rc.last));
    }
    if (favIndex(p) >= 0) tipRow(L"", L"Tra i preferiti");
    // I tasti da kShortcuts; solo Invio, perché qui un clic apre (shortcutsOf aggiungerebbe "doppio clic"). Per il
    // confronto la scelta lo apre, e non c'è una scheda nuova
    if (!GT.cmpFrom.empty()) tipRow(L"Con", GT.cmpFrom); // con Alt+C o da una scheda non attiva a sinistra non c'è altro modo di vedere quale
    tipRow(GT.cmpFrom.empty() ? L"Apri" : L"Confronta", shortcutFor(M_OPEN));
    if (GT.cmpFrom.empty()) tipRow(L"Nuova scheda", shortcutsOf(M_GOTO_NEWTAB));
    tipRow(L"Sottocartelle", shortcutsOf(M_GOTO_ENTER));
    return true;
}
