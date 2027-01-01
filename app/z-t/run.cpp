// [z]t — le App di avvio (DESIGN §7): la lettura su un thread a ogni apertura della parte (chiavi Run e
// cartelle Esecuzione automatica, con StartupApproved che dice chi è spenta), le voci come righe della
// tabella del motore (RunRows), il disegno con l'interruttore, accendere e spegnere su un thread.
//
// Accendere e spegnere scrive solo StartupApproved, come Windows: non si aggiungono né si tolgono voci
// (DESIGN §7). I valori, come li scrive Windows: 12 byte, il primo
// 02 (accesa, il resto zeri) o 03 seguito da 3 zeri e dal FILETIME di quando è stata spenta; Windows
// scrive anche 06 (SecurityHealth, accesa): spenta vuol dire il bit 0 acceso. Senza valore, accesa.

// --- dove stanno --------------------------------------------------------------------------------------
// Le sorgenti, nell'ordine in cui si leggono: la chiave Run (nullptr: la cartella) e quella di StartupApproved
// che la accompagna. Le voci a 32 bit di tutti (WOW6432Node) hanno la loro, Run32; HKCU non ne ha
enum { RUN_SRC_USER, RUN_SRC_ALL, RUN_SRC_ALL32, RUN_SRC_USER_DIR, RUN_SRC_ALL_DIR, RUN_SRC_COUNT };
#define RUN_CV L"Software\\Microsoft\\Windows\\CurrentVersion"
#define RUN_OK RUN_CV L"\\Explorer\\StartupApproved\\"
struct RunSrc { uint8_t where; bool machine; const wchar_t* run; const wchar_t* approved; };
static const RunSrc kRunSrc[RUN_SRC_COUNT] = {
    { RW_USER_REG, false, RUN_CV L"\\Run", RUN_OK L"Run" },
    { RW_ALL_REG, true, RUN_CV L"\\Run", RUN_OK L"Run" },
    { RW_ALL_REG, true, L"Software\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Run", RUN_OK L"Run32" },
    { RW_USER_DIR, false, nullptr, RUN_OK L"StartupFolder" },
    { RW_ALL_DIR, true, nullptr, RUN_OK L"StartupFolder" },
};
#undef RUN_OK
#undef RUN_CV
static const wchar_t* const kRunWhereNames[4] = { L"Registro dell'utente", L"Registro di tutti", L"Cartella dell'utente", L"Cartella di tutti" };
static const wchar_t* const kRunStateNames[2] = { L"Accesa", L"Spenta" };

// La build di prova non tocca il registro vero (CLAUDE.md, "Rispetto per Zyruel"): con
// --avvio-prova=<chiave> ogni chiave sta sotto HKCU\Software\z-t-prova\<chiave>\HKCU\… o …\HKLM\…, e le due
// cartelle sono i valori cartella_utente e cartella_tutti di HKCU\Software\z-t-prova\<chiave>. La prova
// crea le chiavi e le toglie. Si scrive una volta in wWinMain, prima dei thread: poi si legge soltanto
#ifdef ZF_DEV
static std::wstring g_runTest;
#endif
struct RunKey { HKEY root; std::wstring path; };
static RunKey runKeyOf(const RunSrc& s, const wchar_t* sub) {
#ifdef ZF_DEV
    if (!g_runTest.empty()) return RunKey{ HKEY_CURRENT_USER, L"Software\\z-t-prova\\" + g_runTest + (s.machine ? L"\\HKLM\\" : L"\\HKCU\\") + sub };
#endif
    return RunKey{ s.machine ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER, sub };
}
// Come si scrive la chiave da cui viene la voce (il tooltip): "HKLM\Software\…\Run" (la cartella la mette
// runReadFolder)
static std::wstring runPlaceText(const RunKey& k) {
    return (k.root == HKEY_LOCAL_MACHINE ? L"HKLM\\" : L"HKCU\\") + k.path;
}

// La cartella Esecuzione automatica (dell'utente o di tutti), vuota se non c'è
static std::wstring runFolder(bool all) {
    std::wstring out;
#ifdef ZF_DEV
    if (!g_runTest.empty()) {
        HKEY h;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, (L"Software\\z-t-prova\\" + g_runTest).c_str(), 0, KEY_QUERY_VALUE, &h) == ERROR_SUCCESS) {
            wchar_t b[MAX_PATH];
            DWORD n = sizeof(b), type = 0;
            if (RegQueryValueExW(h, all ? L"cartella_tutti" : L"cartella_utente", nullptr, &type, (BYTE*)b, &n) == ERROR_SUCCESS && type == REG_SZ)
                out.assign(b, wcsnlen(b, n / sizeof(wchar_t)));
            RegCloseKey(h);
        }
        return out;
    }
#endif
    PWSTR p = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(all ? FOLDERID_CommonStartup : FOLDERID_Startup, 0, nullptr, &p)) && p) out = p;
    CoTaskMemFree(p);
    return out;
}

// --- la lettura, sul thread ---------------------------------------------------------------------------
struct RunInfo {
    std::wstring entry, name, publisher, cmd, exe, place;
    uint8_t src = 0, where = 0;
    bool on = true;
};
struct RunSnap {
    std::vector<RunInfo> rows;
    double ms = 0;
    uint64_t gen = 0;
};
ZF_WORK(WM_APP_RUNS, RunSnap)

static std::wstring runLower(std::wstring s) {
    if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}

// StartupApproved di una sorgente: il nome della voce (minuscolo: i nomi dei valori non distinguono le
// maiuscole) e se la spegne
static std::unordered_map<std::wstring, bool> runApproved(const RunSrc& s) {
    std::unordered_map<std::wstring, bool> off;
    RunKey k = runKeyOf(s, s.approved);
    HKEY h;
    if (RegOpenKeyExW(k.root, k.path.c_str(), 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &h) != ERROR_SUCCESS) return off;
    wchar_t name[16384];
    BYTE data[64];
    for (DWORD i = 0;; i++) {
        DWORD nl = 16384, dl = sizeof(data), type = 0;
        LONG e = RegEnumValueW(h, i, name, &nl, nullptr, &type, data, &dl);
        if (e == ERROR_MORE_DATA) continue; // un valore più lungo di data non è di Windows
        if (e != ERROR_SUCCESS) break;      // finiti, o la chiave eliminata intanto: darebbe lo stesso errore a ogni indice
        if (type != REG_BINARY || dl < 1) continue;
        off[runLower(std::wstring(name, nl))] = (data[0] & 1) != 0;
    }
    RegCloseKey(h);
    return off;
}

// L'exe del comando: tra virgolette, o fino a ".exe" (i percorsi con gli spazi senza virgolette, che Windows
// accetta), o la prima parola; senza cartella, dove Windows lo cercherebbe (System32, PATH)
static std::wstring runExeOf(const std::wstring& cmd) {
    wchar_t ex[MAX_PATH * 2];
    DWORD n = ExpandEnvironmentStringsW(cmd.c_str(), ex, MAX_PATH * 2);
    std::wstring c = n && n <= MAX_PATH * 2 ? std::wstring(ex) : cmd;
    size_t a = c.find_first_not_of(L" \t");
    if (a == std::wstring::npos) return std::wstring();
    std::wstring exe;
    if (c[a] == L'"') {
        size_t e = c.find(L'"', a + 1);
        exe = c.substr(a + 1, e == std::wstring::npos ? std::wstring::npos : e - a - 1);
    } else {
        std::wstring low = runLower(c);
        size_t e = low.find(L".exe", a);
        if (e != std::wstring::npos) exe = c.substr(a, e + 4 - a);
        else exe = c.substr(a, c.find_first_of(L" \t", a) - a);
    }
    if (exe.empty()) return exe;
    if (exe.find(L'\\') == std::wstring::npos) {
        wchar_t found[MAX_PATH];
        DWORD m = SearchPathW(nullptr, exe.c_str(), L".exe", MAX_PATH, found, nullptr);
        if (m && m < MAX_PATH) exe = found;
        else return std::wstring();
    }
    return GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES ? std::wstring() : exe;
}

// Nome ed editore dalla versione dell'exe (detVersion, dettaglio.cpp); senza descrizione il nome della voce
static void runNames(RunInfo& r, const std::wstring& fallback) {
    std::wstring desc;
    if (!r.exe.empty()) detVersion(r.exe, desc, r.publisher);
    r.name = desc.empty() ? fallback : desc;
}

static void runReadKey(int si, std::vector<RunInfo>& out) {
    const RunSrc& s = kRunSrc[si];
    RunKey k = runKeyOf(s, s.run);
    HKEY h;
    if (RegOpenKeyExW(k.root, k.path.c_str(), 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &h) != ERROR_SUCCESS) return;
    std::unordered_map<std::wstring, bool> off = runApproved(s);
    std::wstring place = runPlaceText(k);
    wchar_t name[16384];
    std::vector<BYTE> data(4096);
    for (DWORD i = 0;; i++) {
        DWORD nl = 16384, dl = (DWORD)data.size(), type = 0;
        LONG e = RegEnumValueW(h, i, name, &nl, nullptr, &type, data.data(), &dl);
        if (e == ERROR_MORE_DATA) { data.resize(dl + 2); i--; continue; } // lo stesso valore con più posto
        if (e != ERROR_SUCCESS) break; // finiti, o la chiave eliminata intanto (come in runApproved)
        if (!nl || (type != REG_SZ && type != REG_EXPAND_SZ)) continue; // il valore predefinito non è una voce
        RunInfo r;
        r.src = (uint8_t)si;
        r.where = s.where;
        r.entry.assign(name, nl);
        r.cmd.assign((const wchar_t*)data.data(), wcsnlen((const wchar_t*)data.data(), dl / sizeof(wchar_t)));
        if (r.cmd.find_first_not_of(L" \t\"") == std::wstring::npos) continue; // vuoto o "": non avvia niente
        r.place = place;
        auto it = off.find(runLower(r.entry));
        r.on = it == off.end() || !it->second;
        r.exe = runExeOf(r.cmd);
        runNames(r, r.entry);
        out.push_back(std::move(r));
    }
    RegCloseKey(h);
}

// Un collegamento: l'exe a cui porta e i suoi argomenti (IShellLink, COM inizializzato dal thread)
static bool runLink(const std::wstring& path, std::wstring& target, std::wstring& args) {
    IShellLinkW* sl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl))) return false;
    IPersistFile* pf = nullptr;
    bool ok = false;
    if (SUCCEEDED(sl->QueryInterface(IID_IPersistFile, (void**)&pf))) {
        if (SUCCEEDED(pf->Load(path.c_str(), STGM_READ))) {
            wchar_t b[MAX_PATH * 2] = {};
            if (SUCCEEDED(sl->GetPath(b, MAX_PATH * 2, nullptr, 0)) && b[0]) { target = b; ok = true; }
            b[0] = 0;
            if (SUCCEEDED(sl->GetArguments(b, MAX_PATH * 2)) && b[0]) args = b;
        }
        pf->Release();
    }
    sl->Release();
    return ok;
}

static void runReadFolder(int si, std::vector<RunInfo>& out) {
    const RunSrc& s = kRunSrc[si];
    std::wstring dir = runFolder(s.where == RW_ALL_DIR);
    if (dir.empty()) return;
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
    if (f == INVALID_HANDLE_VALUE) return;
    std::unordered_map<std::wstring, bool> off = runApproved(s);
    do {
        // desktop.ini (nascosto e di sistema) non è una voce: Windows non lo avvia
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) continue;
        RunInfo r;
        r.src = (uint8_t)si;
        r.where = s.where;
        r.entry = fd.cFileName;
        r.place = dir;
        std::wstring path = dir + L"\\" + r.entry;
        auto it = off.find(runLower(r.entry));
        r.on = it == off.end() || !it->second;
        std::wstring base = r.entry;
        size_t dot = base.rfind(L'.');
        std::wstring ext = dot == std::wstring::npos ? std::wstring() : runLower(base.substr(dot));
        if (dot != std::wstring::npos && ext == L".lnk") base.resize(dot); // "Telegram.lnk" si chiama Telegram
        std::wstring target, args;
        if (ext == L".lnk" && runLink(path, target, args)) {
            r.cmd = L"\"" + target + L"\"" + (args.empty() ? L"" : L" " + args);
            r.exe = runExeOf(r.cmd);
        } else {
            r.cmd = path;
            r.exe = path; // un .bat, un documento: l'icona è la sua (la versione non c'è, il nome resta quello del file)
        }
        runNames(r, base);
        out.push_back(std::move(r));
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}

struct RunReq { HWND hwnd; uint64_t gen; };
static void runRead(std::unique_ptr<RunReq> q) {
#ifdef ZF_DEV
    static volatile LONG slowed = 0; // solo la prima lettura
    if (!InterlockedExchange(&slowed, 1)) devSlowRead();
#endif
    double t0 = nowMs();
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // i collegamenti
    std::unique_ptr<RunSnap> s(new RunSnap);
    for (int si = 0; si < RUN_SRC_COUNT; si++) {
        if (kRunSrc[si].run) runReadKey(si, s->rows);
        else runReadFolder(si, s->rows);
    }
    if (SUCCEEDED(co)) CoUninitialize();
    s->ms = nowMs() - t0;
    s->gen = q->gen;
    workPost<WM_APP_RUNS>(q->hwnd, s.release());
}

// Una lettura; se una è già in corso, parte dopo di lei (le letture sono poche: all'apertura della parte e
// dopo una scrittura)
static void runAsk() {
    if (A.runBusy) { A.runAgain = true; return; }
    std::unique_ptr<RunReq> q(new RunReq{ A.hwnd, workGen() });
    if (!workStart<runRead>(q)) { workStartFailed(L"App di avvio non lette"); return; }
    A.runBusy = true;
    UI.dirty = true; // «caricamento…» si conta dal frame che vede la lettura partita
}

// --- le righe della tabella del motore -----------------------------------------------------------------
static const std::wstring* runString(const RunItem& v, int c) {
    switch (c) {
    case RC_PUB: return &v.publisher;
    case RC_CMD: return &v.cmd;
    }
    return nullptr;
}
// Il testo della cella (come svcText): Stato è l'interruttore, il testo serve a Copia
static const wchar_t* runText(const RunItem& v, int c, int& n) {
    n = 0;
    if (const std::wstring* t = runString(v, c)) { n = (int)std::min<size_t>(t->size(), (size_t)ui::CELL_MAX); return t->c_str(); }
    const wchar_t* w = L"";
    switch (c) {
    case RC_NAME: n = (int)std::min<size_t>(v.name.size(), (size_t)ui::CELL_MAX); return v.name.c_str();
    case RC_WHERE: w = kRunWhereNames[v.where]; break;
    case RC_STATE: w = kRunStateNames[v.on ? 0 : 1]; break;
    }
    n = (int)wcslen(w);
    return w;
}

struct RunRows {
    const std::vector<RunItem>& r;
    uint32_t count() const { return (uint32_t)r.size(); }
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        const RunItem &x = r[a], &y = r[b];
        int c = 0;
        switch (col) {
        case RC_NAME: c = wcscmp(x.lower.c_str(), y.lower.c_str()); break;
        case RC_WHERE: c = procCmp(x.where, y.where); break;
        case RC_STATE: c = procCmp(!x.on, !y.on); break;
        default: {
            const std::wstring *sx = runString(x, col), *sy = runString(y, col);
            if (sx && sy) {
                if (sx->empty() != sy->empty()) return sy->empty();
                c = _wcsicmp(sx->c_str(), sy->c_str());
            }
        }
        }
        if (c) return desc ? c > 0 : c < 0;
        c = wcscmp(x.lower.c_str(), y.lower.c_str());
        if (c) return c < 0;
        return x.id < y.id;
    }
    // Digitare filtra per nome e per nome della voce (l'id finisce con la voce in minuscolo)
    bool textHas(uint32_t row, const wchar_t* lower) const {
        const RunItem& v = r[row];
        return wcsstr(v.lower.c_str(), lower) || wcsstr(v.id.c_str() + v.id.find(L'|') + 1, lower);
    }
    TableBucket bucket(int col, uint32_t row) const {
        const RunItem& v = r[row];
        switch (col) {
        case RC_PUB: return v.publisher.empty() ? TableBucket{ 0, nullptr } : TableBucket{ 1, v.publisher.c_str() };
        case RC_WHERE: return TableBucket{ v.where, nullptr };
        case RC_STATE: return TableBucket{ v.on ? 0u : 1u, nullptr };
        }
        return TableBucket{ 0, nullptr };
    }
    std::wstring label(int col, const TableValue& v) const {
        switch (col) {
        case RC_PUB: return v.text.empty() ? std::wstring(L"Nessun editore") : v.text;
        case RC_WHERE: return kRunWhereNames[std::min<uint32_t>(v.key, RW_ALL_DIR)];
        case RC_STATE: return kRunStateNames[v.key ? 1 : 0];
        }
        return std::wstring();
    }
    bool valueBefore(int col, const TableValue& a, const TableValue& b) const {
        if (col == RC_PUB) {
            if (a.text.empty() != b.text.empty()) return b.text.empty();
            return _wcsicmp(a.text.c_str(), b.text.c_str()) < 0;
        }
        return a.key < b.key;
    }
    bool valueDesc(int) const { return false; }
    bool flags(int) const { return false; }
    bool groupable(int c) const { return c == RC_WHERE || c == RC_STATE || c == RC_PUB; }
    // Stato è l'interruttore: niente testo, la colonna resta larga quanto il titolo
    template <class Fn> void fitTexts(int c, const std::vector<uint32_t>& view, Fn&& fn) const {
        if (c == RC_STATE) return;
        for (uint32_t row : view) {
            int n;
            const wchar_t* t = runText(r[row], c, n);
            if (n) fn(t, n, false);
        }
    }
};

// Le righe della parte che si vede, per il codice comune alle tabelle (menu del filtro, gruppi, tooltip,
// adattamento delle colonne): fn riceve ProcRows, SvcRows o RunRows
template <class Fn> static void partRows(Fn&& fn) {
    if (A.part == PART_SVC) fn(SvcRows{ A.svcs });
    else if (A.part == PART_RUN) fn(RunRows{ A.runs });
    else fn(ProcRows{ A.procs });
}

// --- la vista ------------------------------------------------------------------------------------------
static void runViewRebuild(int curRow, bool refilter) { partViewRebuild(RunRows{ A.runs }, curRow, refilter, A.runPre); }

// Come i servizi (partRebuild, servizi.cpp)
static void runRebuild(bool force) {
    partRebuild(A.runs, A.runById, &RunItem::id, RunRows{ A.runs }, A.colFilter.on(RC_STATE), A.runStale, force,
                [](int curRow) { runViewRebuild(curRow, true); });
}

static void runLiveCount() {
    int n = 0;
    for (const RunItem& v : A.runs) n += v.on && !v.gone;
    A.runLive = n;
}

// --- la lettura presa dal thread dell'interfaccia ---------------------------------------------------------
static void onRuns(RunSnap* raw) {
    std::unique_ptr<RunSnap> s(raw);
    A.runBusy = false;
    if (A.runAgain) { A.runAgain = false; runAsk(); }
    if (s->gen <= A.runGen) return;
    A.runGen = s->gen;
    double t0 = nowMs();
    bool first = !A.runLoaded;
    for (RunItem& v : A.runs) v.seen = false;
    for (RunInfo& i : s->rows) {
        std::wstring id = std::to_wstring(i.src) + L"|" + runLower(i.entry);
        auto it = A.runById.find(id);
        uint32_t row;
        if (it == A.runById.end()) {
            row = (uint32_t)A.runs.size();
            A.runs.emplace_back();
            A.runs.back().id = id;
            A.runs.back().bornAt = first ? 0 : t0;
            A.runById.emplace(std::move(id), row);
        } else {
            row = it->second;
        }
        RunItem& v = A.runs[row];
        if (v.name != i.name) { v.name = std::move(i.name); v.lower = runLower(v.name); }
        v.entry = std::move(i.entry);
        v.publisher = std::move(i.publisher);
        v.cmd = std::move(i.cmd);
        v.exe = std::move(i.exe);
        v.place = std::move(i.place);
        v.src = i.src;
        v.where = i.where;
        // Una scrittura in corso, o finita dopo che questa lettura è partita: la riga mostra già lo stato chiesto,
        // la lettura può essere di prima
        if (!v.busy && s->gen > v.wroteGen) v.on = i.on;
        v.gone = false;
        v.seen = true;
    }
    for (RunItem& v : A.runs) if (!v.seen) v.gone = true;
    runLiveCount();
    A.runLoaded = true;
    A.runMs = s->ms;
    A.runMax = std::max(A.runMax, A.runMs);
    partSt(PART_RUN).selFlags.resize(A.runs.size(), 0);
    if (A.part == PART_RUN) runRebuild(first);
    else A.runStale = true;
    A.runMergeMs = nowMs() - t0;
    A.runMergeMax = std::max(A.runMergeMax, A.runMergeMs);
    if (A.runMs > ui::LOG_RUN) hitchLog("lettura app di avvio lenta", (unsigned)s->rows.size(), A.runMs);
    if (A.runMergeMs > ui::LOG_MERGE) hitchLog("app di avvio prese lente", (unsigned)s->rows.size(), A.runMergeMs);
    UI.dirty = true;
}

// --- il disegno di una riga ------------------------------------------------------------------------------
static void drawRunRow(RunItem& v, uint32_t row, float y, float textOff, float k, double dt, double now) {
    bool sel = tableIsSel(A, row);
    uint32_t dimC = v.gone ? C_FAINT : sel ? C_DIM_SEL : C_DIM;
    float iconS = (float)I.size;
    drawExeIcon(v.exe, v.gone, A.iconX, y + floorf((UI.rowH - iconS) * 0.5f), k, now);
    drawText(A.nameX, y + textOff, v.name, fadeA(v.gone ? C_FAINT : C_TEXT, k), A.nameEnd);
    for (int c : kRunColOrder) {
        if (A.colWd[c] <= 0) continue;
        float x0 = tableColStart(kRunCols, A, c, UI.padX), x1 = tableColEnd(kRunCols, A, c, UI.padX);
        // l'interruttore del motore (DESIGN §7), un'animazione per riga (knob)
        if (c == RC_STATE) { drawSwitch(x0, y, UI.rowH, v.on, v.knob, dt, k, dimC, v.gone ? C_FAINT : C_ACCENT); continue; }
        int n;
        const wchar_t* s = runText(v, c, n);
        if (n) drawText(x0, y + textOff, s, n, fadeA(dimC, k), x1);
    }
}

// L'interruttore della riga vi della vista è sotto il punto? (Il clic lo cambia: DESIGN §7)
static bool runSwitchAt(int vi, int x) {
    if (A.part != PART_RUN || vi < 0 || A.colWd[RC_STATE] <= 0) return false;
    float x0 = tableColStart(kRunCols, A, RC_STATE, UI.padX);
    return (float)x >= x0 - px(ui::GAP_XS) && (float)x < x0 + px(ui::SWITCH_W) + px(ui::GAP_XS);
}

// Il tooltip di una riga: il nome intero, la voce, l'editore, il comando, dove sta
static bool runTip(int row) {
    if (row < 0 || row >= (int)A.runs.size()) return false;
    const RunItem& v = A.runs[(size_t)row];
    T.rows.clear();
    T.title = v.name;
    tipRow(L"Voce", v.entry);
    if (!v.publisher.empty()) tipRow(L"Editore", v.publisher);
    tipRow(L"Stato", kRunStateNames[v.on ? 0 : 1]);
    if (!v.cmd.empty()) tipRow(L"Comando", v.cmd.size() > ui::TIP_CMD_MAX ? v.cmd.substr(0, ui::TIP_CMD_MAX) + L"…" : v.cmd);
    tipRow(v.where == RW_USER_REG || v.where == RW_ALL_REG ? L"Chiave" : L"Cartella", v.place);
    if ((v.where == RW_ALL_REG || v.where == RW_ALL_DIR) && !A.elevated) tipRow(L"", L"Per cambiarla servono i diritti di amministratore");
    return true;
}

// --- accendere e spegnere -----------------------------------------------------------------------------------
// Su un thread (il registro è un disco): il thread riceve sorgente, voce e stato (mai A.runs) e dà l'esito
struct RunSetOne { std::wstring id, entry; uint8_t src; bool on; };
struct RunSet { HWND hwnd; std::vector<RunSetOne> items; };
struct RunDone {
    std::vector<RunSetOne> items;
    std::vector<DWORD> errs; // per voce, 0: riuscita
    double ms = 0;
};
ZF_WORK(WM_APP_RUNDONE, RunDone)

static void runSetRun(std::unique_ptr<RunSet> r) {
    std::unique_ptr<RunDone> d(new RunDone);
    double t0 = nowMs();
    for (RunSetOne& it : r->items) {
        const RunSrc& s = kRunSrc[it.src];
        RunKey k = runKeyOf(s, s.approved);
        // Come Windows: accesa 02 e zeri; spenta 03, tre zeri e l'ora (FILETIME) in cui è stata spenta
        BYTE v[12] = {};
        v[0] = it.on ? 2 : 3;
        if (!it.on) {
            FILETIME ft;
            GetSystemTimeAsFileTime(&ft);
            memcpy(v + 4, &ft, sizeof(ft));
        }
#ifdef ZF_DEV
        // Anche sul thread, subito prima di scrivere: la chiave è di prova (runSet ha già rifiutato)
        if (!devRunKeyOk(k.root, k.path)) { d->errs.push_back(ERROR_ACCESS_DENIED); continue; }
#endif
        HKEY h;
        DWORD e = (DWORD)RegCreateKeyExW(k.root, k.path.c_str(), 0, nullptr, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &h, nullptr);
        if (!e) {
            e = (DWORD)RegSetValueExW(h, it.entry.c_str(), 0, REG_BINARY, v, sizeof(v));
            RegCloseKey(h);
        }
        d->errs.push_back(e);
    }
    d->items = std::move(r->items);
    d->ms = nowMs() - t0;
    HWND h = r->hwnd;
    workPost<WM_APP_RUNDONE>(h, d.release());
}

static std::vector<uint32_t> runRows(bool alive) { return partSelRows(A.runs, alive); }

static bool runAllUsers(const RunItem& v) { return v.where == RW_ALL_REG || v.where == RW_ALL_DIR; }

// Stato di qualche riga cambiato: il conto, la vista se filtra o raggruppa per Stato (con l'ordine fermo resta dov'è)
static void runShowChange() {
    runLiveCount();
    if (A.colFilter.on(RC_STATE) || A.groupCol == RC_STATE) runRebuild(false);
    UI.dirty = true;
}

// Accende (on) o spegne le righe: la riga cambia subito, la scrittura va sul thread e se non riesce la riga
// torna com'era. Le voci di tutti gli utenti senza diritti restano come sono, con l'avviso dei diritti
static void runSet(const std::vector<uint32_t>& rows, bool on) {
    std::unique_ptr<RunSet> r(new RunSet{ A.hwnd, {} });
    int denied = 0;
    bool later = false;
    for (uint32_t row : rows) {
        RunItem& v = A.runs[row];
        if (v.gone || v.on == on) continue;
        // La scrittura di prima non è finita: la riga cambia subito e onRunDone scrive l'ultima richiesta
        if (v.busy) { v.on = on; later = true; continue; }
        if (runAllUsers(v) && !A.elevated) { denied++; continue; }
        r->items.push_back(RunSetOne{ v.id, v.entry, v.src, on });
    }
    if (later) runShowChange();
#ifdef ZF_DEV
    // Senza --avvio-prova le chiavi sono quelle vere: la riga resta com'è
    for (const RunSetOne& it : r->items) {
        RunKey k = runKeyOf(kRunSrc[it.src], kRunSrc[it.src].approved);
        if (!devRunKeyOk(k.root, k.path)) { devRefuse(kDevRefusedRun); return; }
    }
#endif
    // Lo scudo come icona dell'avviso (drawNotice), come per i Servizi: il 🛡 nel font del testo è un quadratino
    if (denied) notice(L"App di avvio di tutti gli utenti: servono i diritti di amministratore", false, IC_SHIELD);
    if (r->items.empty()) return;
    std::vector<std::wstring> ids;
    for (const RunSetOne& it : r->items) ids.push_back(it.id);
    if (!workStart<runSetRun>(r)) { workStartFailed(L"Impossibile cambiare le app di avvio"); return; }
    for (const std::wstring& id : ids) {
        auto it = A.runById.find(id);
        if (it == A.runById.end()) continue;
        RunItem& v = A.runs[it->second];
        v.on = on;
        v.busy = true;
    }
    runShowChange();
}

// Spazio: lo stato opposto a quello della riga del
// cursore, per tutte le righe scelte, così finiscono tutte uguali
static void runToggle() {
    if (A.part != PART_RUN || A.sel < 0 || A.sel >= (int)A.view.size()) return;
    runSet(runRows(true), !A.runs[A.view[(size_t)A.sel]].on);
}

static void onRunDone(RunDone* raw) {
    std::unique_ptr<RunDone> d(raw);
    int fail = 0;
    std::wstring failText;
    std::unique_ptr<RunSet> again(new RunSet{ A.hwnd, {} }); // cambiate di nuovo mentre si scriveva
    for (size_t i = 0; i < d->items.size(); i++) {
        auto it = A.runById.find(d->items[i].id);
        RunItem* v = it != A.runById.end() ? &A.runs[it->second] : nullptr;
        // Una lettura partita prima di questo momento può avere lo stato di prima: onRuns non lo prende
        if (v) { v->busy = false; v->wroteGen = workGen(); }
        DWORD e = d->errs[i];
        if (!e) {
            if (v && v->on != d->items[i].on) again->items.push_back(RunSetOne{ v->id, v->entry, v->src, v->on });
            continue;
        }
        if (v) v->on = !d->items[i].on; // non è cambiata: torna com'era
        if (!fail++) {
            const std::wstring& who = v ? v->name : d->items[i].entry;
            failText = e == ERROR_ACCESS_DENIED ? L"Accesso negato a " + who : who + L" non cambiata (errore " + std::to_wstring(e) + L")";
        }
    }
    for (const RunSetOne& it : again->items) A.runs[A.runById[it.id]].busy = true;
    if (!again->items.empty()) {
        std::vector<RunSetOne> items = again->items;
        if (!workStart<runSetRun>(again)) {
            workStartFailed(L"Impossibile cambiare le app di avvio");
            for (const RunSetOne& it : items) { RunItem& v = A.runs[A.runById[it.id]]; v.on = !it.on; v.busy = false; } // resta com'è scritta
        }
    }
    A.runSetMs = d->ms;
    A.runSetMax = std::max(A.runSetMax, d->ms);
    if (d->ms > ui::LOG_RUN_SET) hitchLog("app di avvio: scrittura lenta (thread)", (unsigned)d->items.size(), d->ms);
    if (fail) notice(fail == 1 ? failText : std::to_wstring(fail) + L" app di avvio non cambiate (" + failText + L")", false);
    runLiveCount();
    // Filtro e gruppi nelle basi di A sono della parte che si vede: fuori dalle App di avvio la vista la rifà
    // partShow al ritorno
    if (fail && A.part == PART_RUN && (A.colFilter.on(RC_STATE) || A.groupCol == RC_STATE)) runRebuild(false);
    runAsk(); // la lettura dice com'è adesso il registro
    UI.dirty = true;
}

// --- copia -------------------------------------------------------------------------------------------------
// Stato in parole (runText), come nel filtro
static void runCopy() {
    partCopy(runRows(false), kRunColOrder, [&](uint32_t r, int c, std::wstring& s) {
        const RunItem& v = A.runs[r];
        if (c < 0) { s += v.name; return; }
        if (const std::wstring* t = runString(v, c)) { s += *t; return; }
        int len;
        const wchar_t* x = runText(v, c, len);
        s.append(x, (size_t)len);
    });
}
