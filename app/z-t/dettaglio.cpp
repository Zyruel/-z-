// [z]t — il pannello di dettaglio a destra (DESIGN §6): del processo che ha il cursore, ciò che la
// lettura al secondo non dà (descrizione, riga di comando, utente, servizi, connessioni), letto su un
// thread quando il cursore si ferma, e ciò che già c'è (percorso, avvio, padre e figli, priorità, gli
// ultimi 60 secondi di CPU e Memoria), e in fondo i file aperti, letti con il resto solo se la loro
// sezione è aperta (la lettura è in aperti.cpp).

// --- la lettura, sul thread --------------------------------------------------------------------------
struct DetailReq { HWND hwnd; uint64_t key; DWORD pid; uint64_t created; std::wstring path; bool files; };
struct DetailRes { Detail d; bool over = false; double ms = 0; }; // over: il processo era già finito, o è finito intanto
ZF_WORK(WM_APP_DETAIL, DetailRes)

// Descrizione ed editore dalla versione dell'exe. version.dll si carica qui, sul thread, al primo uso
// (come in [z]f per le informazioni di un file): niente DLL in più all'avvio
static void detVersion(const std::wstring& path, std::wstring& desc, std::wstring& company) {
    typedef DWORD(WINAPI * PFN_Size)(LPCWSTR, LPDWORD);
    typedef BOOL(WINAPI * PFN_Info)(LPCWSTR, DWORD, DWORD, LPVOID);
    typedef BOOL(WINAPI * PFN_Query)(LPCVOID, LPCWSTR, LPVOID*, PUINT);
    static HMODULE v = LoadLibraryExW(L"version.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); // solo da System32, una volta
    if (!v || path.empty()) return;
    PFN_Size size = (PFN_Size)GetProcAddress(v, "GetFileVersionInfoSizeW");
    PFN_Info info = (PFN_Info)GetProcAddress(v, "GetFileVersionInfoW");
    PFN_Query query = (PFN_Query)GetProcAddress(v, "VerQueryValueW");
    if (!size || !info || !query) return;
    DWORD z = 0, n = size(path.c_str(), &z);
    if (!n) return;
    std::vector<BYTE> b(n);
    if (!info(path.c_str(), 0, n, b.data())) return;
    // La lingua dell'exe; senza, inglese americano
    DWORD lang = 0x040904B0;
    void* t = nullptr;
    UINT tl = 0;
    if (query(b.data(), L"\\VarFileInfo\\Translation", &t, &tl) && tl >= 4) lang = ((DWORD)((WORD*)t)[0] << 16) | ((WORD*)t)[1];
    auto get = [&](const wchar_t* what, std::wstring& out) {
        wchar_t sub[64];
        _snwprintf(sub, 63, L"\\StringFileInfo\\%04X%04X\\%s", (unsigned)(lang >> 16), (unsigned)(lang & 0xFFFF), what);
        sub[63] = 0;
        void* p = nullptr;
        UINT pl = 0;
        if (query(b.data(), sub, &p, &pl) && pl > 1) out.assign((const wchar_t*)p, wcsnlen((const wchar_t*)p, pl));
    };
    get(L"FileDescription", desc);
    get(L"CompanyName", company);
}

// Il nome dell'utente del processo (senza il dominio: "SYSTEM", "utente")
static std::wstring detUser(HANDLE h) {
    std::wstring out;
    HANDLE tok = nullptr;
    if (!OpenProcessToken(h, TOKEN_QUERY, &tok)) return out;
    DWORD n = 0;
    GetTokenInformation(tok, TokenUser, nullptr, 0, &n);
    if (n) {
        std::vector<BYTE> b(n);
        if (GetTokenInformation(tok, TokenUser, b.data(), n, &n)) {
            wchar_t name[256], dom[256];
            DWORD nl = 256, dl = 256;
            SID_NAME_USE use;
            if (LookupAccountSidW(nullptr, ((TOKEN_USER*)b.data())->User.Sid, name, &nl, dom, &dl, &use)) out = name;
        }
    }
    CloseHandle(tok);
    return out;
}

// La riga di comando (ProcessCommandLineInformation, 60): non serve leggere la memoria del processo
typedef LONG(NTAPI* PFN_NtQIP)(HANDLE, ULONG, PVOID, ULONG, PULONG);
static bool detCommandLine(HANDLE h, std::wstring& out, bool& denied) {
    PFN_NtQIP fn = (PFN_NtQIP)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess");
    if (!fn) return false;
    std::vector<BYTE> b(2048);
    ULONG need = 0;
    LONG st = fn(h, 60, b.data(), (ULONG)b.size(), &need);
    if ((st == NT_LENGTH_MISMATCH || st == (LONG)0xC0000023L) && need > b.size() && need < (1u << 20)) { // STATUS_BUFFER_TOO_SMALL
        b.resize(need);
        st = fn(h, 60, b.data(), (ULONG)b.size(), &need);
    }
    if (st < 0) { denied = st == (LONG)0xC0000022L; return false; } // STATUS_ACCESS_DENIED
    const NtStr* s = (const NtStr*)b.data();
    if (s->buf && s->len) out.assign(s->buf, s->len / 2);
    return true;
}

// I servizi che il processo ospita (nomi da mostrare); la lettura è quella di procs.cpp (svcEach); false: non si sanno
static bool detServices(DWORD pid, std::vector<std::wstring>& out) {
    return svcEach([&](DWORD p, const wchar_t* name) { if (p == pid) out.push_back(name); });
}

// Le connessioni TCP del processo; la lettura è quella di procs.cpp (tcpEach); false: non si sanno
static bool detTcp(DWORD pid, int& total) {
    return tcpEach([&](DWORD p) { if (p == pid) total++; });
}

static void detailRun(std::unique_ptr<DetailReq> r) {
    double t0 = nowMs();
    std::unique_ptr<DetailRes> res(new DetailRes);
    Detail& d = res->d;
    d.key = r->key;
    detVersion(r->path, d.desc, d.company);
    HANDLE h = actOpenId(r->pid, r->created, 0); // il processo della riga, non uno che ne ha preso il PID
    bool over = false; // finito, o un PID riusato: "—", non "Accesso negato" né i servizi di un altro
    if (h) {
        d.user = detUser(h);
        detCommandLine(h, d.cmd, d.cmdDenied);
    } else {
        d.cmdDenied = GetLastError() == ERROR_ACCESS_DENIED;
        over = !d.cmdDenied;
    }
#ifdef ZF_DEV
    if (devOpen(DEVO_SLOW) && r->path.find(L"zqj-lento") != std::wstring::npos) Sleep(6000);
    d.svcUnread = devOpen(DEVO_SVC);
    d.tcpUnread = devOpen(DEVO_TCP);
#endif
    d.svcUnread = d.svcUnread || !detServices(r->pid, d.services);
    d.tcpUnread = d.tcpUnread || !detTcp(r->pid, d.tcp);
    if (r->files) { openFilesOf(r->pid, r->created, d.files, d.filesDenied, d.filesUnread, d.filesMissing); d.filesRead = true; } // solo con la sezione aperta
    // L'handle resta aperto fino a qui: il PID non passa a un altro tra una lettura e l'altra
    DWORD code = STILL_ACTIVE;
    if (h && GetExitCodeProcess(h, &code)) over = code != STILL_ACTIVE;
    if (over) { d.svcUnread = d.tcpUnread = true; d.services.clear(); d.tcp = 0; d.cmdDenied = false; }
    res->over = over;
    if (h) CloseHandle(h);
    d.ready = true;
    res->ms = nowMs() - t0;
    HWND hw = r->hwnd;
    workPost<WM_APP_DETAIL>(hw, res.release());
}

// --- chiederlo ---------------------------------------------------------------------------------------
static const App::DetFly* detailFlying(uint64_t key) {
    for (const App::DetFly& f : A.detFly) if (f.key == key) return &f;
    return nullptr;
}
// Il dettaglio di key, se non c'è già fresco e nessun'altra lettura è in corso (allora si accoda: parte
// appena quella finisce, o appena tarda più di DETAIL_LATE, TIMER_DETLATE)
static void detailRequest(uint64_t key) {
    auto it = A.byKey.find(key);
    if (it == A.byKey.end() || A.procs[it->second].gone) return;
    auto c = A.detCache.find(key);
    // Con la sezione dei file aperti aperta, un dettaglio letto senza i file non basta
    if (c != A.detCache.end() && c->second.ready && nowMs() - c->second.at < ui::DETAIL_REFRESH && (!A.filesOn || c->second.filesRead)) return;
    const bool files = A.filesOn && A.detW > 0;
    auto queue = [key] { if (!A.detQueued || key == A.detWant) A.detQueued = key; }; // la richiesta del pannello vale più di quella di un tooltip
    if (const App::DetFly* f = detailFlying(key)) {
        if (files && !f->files) queue(); // la sezione aperta mentre si leggeva senza i file: si rilegge appena arriva
        return;
    }
    if (!A.detFly.empty()) {
        double left = A.detFly.back().at + ui::DETAIL_LATE - nowMs(); // l'ultima partita
        bool full = A.detFly.size() >= (size_t)ui::DETAIL_FLY;
        if (left > 0 || full) {
            queue();
            if (!full) SetTimer(UI.hwnd, TIMER_DETLATE, (UINT)left + 1, nullptr);
            return;
        }
    }
    const Proc& p = A.procs[it->second];
    std::unique_ptr<DetailReq> r(new DetailReq{ A.hwnd, key, p.pid, procCreated(p), p.path, files });
    if (workStart<detailRun>(r)) A.detFly.push_back({ key, nowMs(), files });
}
static void detailQueued() { if (uint64_t q = A.detQueued) { A.detQueued = 0; detailRequest(q); } }

static void onDetail(DetailRes* raw) {
    std::unique_ptr<DetailRes> r(raw);
    if (r->over) { // di un processo finito restano comando e utente già letti (DESIGN §6)
        auto was = A.detCache.find(r->d.key);
        if (was != A.detCache.end()) {
            if (r->d.cmd.empty()) { r->d.cmd = was->second.cmd; r->d.cmdDenied = was->second.cmdDenied; }
            if (r->d.user.empty()) r->d.user = was->second.user;
        }
    }
    if (A.detCache.size() > ui::DETAIL_CACHE) { // al più qualche decina di processi guardati di recente: toglie il più vecchio
        auto old = A.detCache.begin();
        for (auto it = A.detCache.begin(); it != A.detCache.end(); ++it) if (it->second.at < old->second.at) old = it;
        A.detCache.erase(old);
    }
    r->d.at = nowMs();
    uint64_t key = r->d.key;
    A.detCache[key] = std::move(r->d);
    for (size_t i = 0; i < A.detFly.size(); i++) if (A.detFly[i].key == key) { A.detFly.erase(A.detFly.begin() + (ptrdiff_t)i); break; }
    A.detMs = r->ms;
    A.detMax = std::max(A.detMax, r->ms);
    if (r->ms > ui::DETAIL_SLOW) hitchLog("dettaglio lento", (unsigned)key, r->ms);
    detailQueued();
    // Il tooltip di questa riga: se aspettava le informazioni (appTipWait) si mostra ora; se è già comparso
    // senza (la lettura era in coda, o è arrivata dopo TIP_INFO_WAIT) si rifà con quello che è arrivato
    if ((T.waiting || T.visible) && T.kind == TIP_PROC && T.index >= 0 && T.index < (int)A.procs.size() && A.procs[(size_t)T.index].key == key) tipShow();
    UI.dirty = true;
}

// Il cursore è su un altro processo: il dettaglio si chiede quando si ferma (TIMER_DETAIL)
static void detailTrack() {
    if (A.detW <= 0) return;
    uint64_t key = A.sel >= 0 && A.sel < (int)A.view.size() ? A.procs[A.view[(size_t)A.sel]].key : 0;
    if (key == A.detWant) return;
    if (A.detQueued == A.detWant) A.detQueued = 0; // in coda per il pannello, che ora guarda un altro: gli passerebbe davanti
    A.detWant = key;
    if (key) SetTimer(UI.hwnd, TIMER_DETAIL, ui::DETAIL_DELAY, nullptr);
}
static void detailTimer() {
    KillTimer(UI.hwnd, TIMER_DETAIL);
    if (A.detW > 0 && A.detWant) detailRequest(A.detWant);
}
// Una lettura dei processi è arrivata: il dettaglio che si guarda si rilegge se è vecchio
static void detailTick() {
    if (A.detW > 0 && A.detWant) detailRequest(A.detWant);
}

static const Detail* detailOf(uint64_t key) {
    auto c = A.detCache.find(key);
    return c != A.detCache.end() && c->second.ready ? &c->second : nullptr;
}

// --- le letture lente per le colonne -----------------------------------------------------------------
// Descrizione (dalla versione dell'exe, dal disco), Utente (il token) e Riga di comando (una domanda
// a Windows sul processo aperto) non vengono dalla lettura al secondo e si leggono una volta per processo, su un thread, solo
// se una colonna, il gruppo o un filtro le vuole. Un lavoro alla volta: i processi che mancano, prima
// quelli che si vedono, a lotti di EXTRA_CHUNK perché le righe della finestra si riempiano subito. Un
// processo che non si apre (protetto) resta con la cella vuota: la lettura è fatta (Proc::have) e non si
// riprova. Il pannello di dettaglio e il tooltip hanno la loro lettura (detailRun), per un processo solo
struct ExtraItem { uint64_t key; DWORD pid; uint64_t created; uint8_t want; std::wstring path; };
struct ExtraReq { HWND hwnd; uint8_t want; std::vector<ExtraItem> items; };
struct ExtraRow { uint64_t key; uint8_t have; std::wstring desc, user, cmd; };
struct ExtraRes {
    std::vector<ExtraRow> rows;
    std::vector<std::pair<std::wstring, std::wstring>> descs; // exe → descrizione, per quelli che arrivano dopo
    bool done = false;     // l'ultimo lotto del lavoro
    uint8_t want = 0;      // quali letture il lavoro dava (all'ultimo lotto)
    double ms = 0;         // il lavoro intero (all'ultimo lotto)
};
ZF_WORK(WM_APP_EXTRA, ExtraRes)

static void extraRun(std::unique_ptr<ExtraReq> r) {
    double t0 = nowMs();
    std::unordered_map<std::wstring, std::wstring> descs; // un exe una volta
    std::unique_ptr<ExtraRes> res(new ExtraRes);
    size_t n = r->items.size();
    for (size_t i = 0; i < n; i++) {
        const ExtraItem& it = r->items[i];
        ExtraRow row{ it.key, 0, {}, {}, {} };
        if (it.want & EX_DESC) {
            row.have |= EX_DESC;
            if (!it.path.empty()) {
                auto d = descs.find(it.path);
                if (d == descs.end()) {
                    std::wstring desc, company;
                    detVersion(it.path, desc, company);
                    d = descs.emplace(it.path, std::move(desc)).first;
                    res->descs.push_back({ it.path, d->second });
                }
                row.desc = d->second;
            }
        }
        if (it.want & (EX_USER | EX_CMD)) {
            row.have = (uint8_t)(row.have | (it.want & (EX_USER | EX_CMD)));
            HANDLE h = actOpenId(it.pid, it.created, 0); // il processo della riga, non uno che ne ha preso il PID
            if (h) {
                if (it.want & EX_USER) row.user = detUser(h);
                if (it.want & EX_CMD) { bool denied = false; detCommandLine(h, row.cmd, denied); }
                CloseHandle(h);
            }
        }
        res->rows.push_back(std::move(row));
        bool last = i + 1 == n;
        if ((int)res->rows.size() >= ui::EXTRA_CHUNK || last) {
            if (last) { res->done = true; res->want = r->want; res->ms = nowMs() - t0; }
            if (!workPost<WM_APP_EXTRA>(r->hwnd, res.release())) return; // la finestra non c'è più
            res.reset(new ExtraRes);
        }
    }
}

// Le letture che le colonne, il gruppo e i filtri di adesso vogliono (EX_*)
static uint8_t extraWant() {
    uint8_t w = 0;
    if (A.colOn >> COL_DESC & 1) w |= EX_DESC;
    if ((A.colOn >> COL_USER & 1) || A.groupCol == COL_USER || A.colFilter.on(COL_USER)) w |= EX_USER;
    if (A.colOn >> COL_CMD & 1) w |= EX_CMD;
    return w;
}

// Chiede le letture che mancano, se nessun lavoro è in corso: a ogni lettura dei processi (ne arrivano di
// nuovi) e quando cambiano le colonne
static void extraTick() {
    if (A.exBusy || !A.loaded || !procsShown()) return; // le righe che si vedono sono quelle di A.view: solo in Processi
    uint8_t want = extraWant();
    if (!want) return;
    std::vector<ExtraItem> items;
    std::vector<uint8_t> asked(A.procs.size(), 0);
    auto add = [&](uint32_t row) {
        const Proc& p = A.procs[row];
        if (asked[row] || p.gone || !(want & ~p.have)) return;
        asked[row] = 1;
        items.push_back(ExtraItem{ p.key, p.pid, procCreated(p), (uint8_t)(want & ~p.have), p.path });
    };
    int first = 0, last = 0;
    tableItemsInSpan(A, A, A.scrollY, A.scrollY + A.listH, first, last); // prima le righe che si vedono
    for (int vi = first; vi < last && vi < (int)A.view.size(); vi++) add(A.view[(size_t)vi]);
    for (uint32_t row = 0; row < (uint32_t)A.procs.size(); row++) add(row);
    if (items.empty()) { // niente da leggere: i valori ci sono per tutti
        uint8_t was = A.exReady;
        A.exReady |= want;
        if ((A.exReady & EX_USER) && !(was & EX_USER) && A.groupCol == COL_USER) tableRebuild(true); // i gruppi per Utente compaiono
        return;
    }
    std::unique_ptr<ExtraReq> r(new ExtraReq{ A.hwnd, want, std::move(items) });
    if (workStart<extraRun>(r)) A.exBusy = true;
}

// Un lotto è arrivato: le celle delle righe che si vedono si riempiono. Alla fine del lavoro, se l'ordine, il
// gruppo o il filtro dipendono da queste colonne, la vista si rifà
static void onExtra(ExtraRes* raw) {
    std::unique_ptr<ExtraRes> r(raw);
    double t0 = nowMs();
    if (A.descByPath.size() > ui::DESC_CACHE) A.descByPath.clear(); // gli exe distinti di una sessione sono pochi: il limite è per le sessioni lunghe
    for (auto& d : r->descs) A.descByPath[d.first] = d.second;
    for (ExtraRow& row : r->rows) {
        auto it = A.byKey.find(row.key);
        if (it == A.byKey.end()) continue; // il processo è finito e compattato: niente
        Proc& p = A.procs[it->second];
        if (row.have & EX_DESC) p.desc = std::move(row.desc);
        if (row.have & EX_USER) p.user = std::move(row.user);
        if (row.have & EX_CMD) p.cmd = std::move(row.cmd);
        p.have |= row.have;
    }
    UI.dirty = true;
    if (r->done) {
        A.exBusy = false;
        A.exMs = r->ms;
        A.exMax = std::max(A.exMax, A.exMs);
        if (r->ms > ui::LOG_EXTRA) hitchLog("letture per le colonne lente", (unsigned)A.procs.size(), r->ms);
        uint8_t was = A.exReady;
        A.exReady |= r->want;
        if (!procsShown()) {
            A.procsStale = true; // si vede un'altra parte: la vista dei processi si rifà tornando
        } else {
            bool userGroup = A.groupCol == COL_USER && (A.exReady & EX_USER) && !(was & EX_USER);
            bool depends = A.sortCol == COL_DESC || A.sortCol == COL_USER || A.sortCol == COL_CMD || A.colFilter.on(COL_USER) || A.groupCol == COL_USER;
            if (depends) tableRebuild(userGroup);
            extraTick(); // i processi nati mentre il lavoro andava
        }
    }
    A.exUiMs = nowMs() - t0;
    A.exUiMax = std::max(A.exUiMax, A.exUiMs);
}

// --- il posto e il bordo -------------------------------------------------------------------------------
// La larghezza massima del pannello nella finestra di W pixel: la metà, e non oltre ciò che lascia alla
// tabella il suo minimo con la barra laterale al suo (la barra si stringe dopo, sideKeep)
static float detailMaxW(float W) {
    float side = UI.sidebar.visible ? px(ui::SIDE_MIN) : sidebarBandW(); // nascosta resta la banda di ⚙
    return std::min(floorf(W * ui::DETAIL_MAX), W - side - tableMinW());
}
// La larghezza del pannello nella finestra di W pixel: scelta, tra il minimo e detailMaxW; con la
// finestra stretta non c'è. Dà il bordo destro della tabella
static float detailPlace(float W) {
    // Il pannello è dei processi: nelle altre parti non c'è (il tooltip della riga dice il resto)
    float w = A.detOn && procsShown() ? std::min(px(A.detWidth), detailMaxW(W)) : 0;
    A.detW = w >= px(ui::DETAIL_MIN) ? w : 0;
    A.detX = W - A.detW;
    return A.detX;
}
static bool detEdgeAt(int x, int y) {
    return A.detW > 0 && !statsCovers(x, y) && x >= A.detX && x < A.detX + px(ui::COL_GRIP) && y >= UI.tabH && y < A.footY - UI.statusH;
}
static void detailToggle() {
    tipHide(); // il tooltip di una riga non resta quando il pannello cambia
    A.detLinkHover = -1;
    A.detEdgeHover = false;
    A.detOn = !A.detOn;
    A.detWant = 0;
    layout();
    settingsSave();
    UI.dirty = true;
}
// Il bordo si trascina con il gesto dei bordi del motore (ProcEdges, input.cpp), dopo il bordo della barra
static const int EDGE_DETAIL = TABLE_COLS + 1;
// Doppio clic sul bordo: la larghezza predefinita, come il bordo dell'anteprima di [z]f
static void detailEdgeReset() {
    A.detWidth = ui::DETAIL_W;
    layout();
    settingsSave();
    UI.dirty = true;
}

// "+ 3 altri", "+ 1 altro": quante voci di un elenco non si vedono
static std::wstring detMoreText(uint64_t n) { return L"+ " + withThousands(n) + (n == 1 ? L" altro" : L" altri"); }

// La riga del padre del processo di riga row (il PID si riusa: il padre è nato prima di lui), -1 se non c'è più
static int procParentRow(uint32_t row) {
    const Proc& p = A.procs[row];
    for (uint32_t q = 0; q < (uint32_t)A.procs.size(); q++)
        if (A.procs[q].pid == p.ppid && !A.procs[q].gone && procCreated(A.procs[q]) <= procCreated(p) && q != row) return (int)q;
    return -1;
}

// --- il disegno --------------------------------------------------------------------------------------------
// Le righe di s, spezzate in al più maxLines della larghezza w: a capo del motore (textLineEnd), dopo uno
// spazio o un "\", o dove capita; cut (se c'è): il testo non ci è stato tutto
static std::vector<std::wstring> detWrap(const std::wstring& s, float w, int maxLines, bool* cut = nullptr) {
    std::vector<std::wstring> out;
    int n = (int)std::min<size_t>(s.size(), ui::DETAIL_WRAP_MAX), i = 0;
    while (i < n && (int)out.size() < maxLines) {
        int j = textLineEnd(s.c_str(), n, i, w, L" \\");
        out.push_back(s.substr((size_t)i, (size_t)(j - i)));
        i = j;
        while (i < n && s[(size_t)i] == L' ') i++; // gli spazi all'inizio della riga dopo li salta chi chiama
    }
    if (i < (int)s.size() && !out.empty()) { // non è finito: i puntini, senza uscire dalla larghezza
        if (cut) *cut = true;
        std::wstring& l = out.back();
        while (!l.empty() && textWidth((l + L"…").c_str(), (int)l.size() + 1) > w) l.pop_back();
        l += L"…";
    }
    return out;
}

// L'ora di avvio come la colonna Avviato (colonne.cpp)
static std::wstring detStarted(const Proc& p) {
    wchar_t b[32];
    int n = procStartText(p, b);
    return std::wstring(b, (size_t)n);
}

// Gli ultimi secondi del processo nel grafico del motore (DESIGN §6): la storia compatta di Proc (un anello per
// processo, in decimi di % e KB) rifatta in A.detHist[mem], CPU in % di tutti i processori, Memoria in MB.
// Si rifà a ogni frame e prima di un tooltip: 60 campioni, e la storia segue il cursore senza copie per processo
static void detHistFill(bool mem, const Proc& p) {
    GraphHist& g = A.detHist[mem];
    if (!g.n) graphInit(g, ui::HIST_N, 1);
    g.count = g.next = 0;
    for (int i = 0; i < p.hn; i++) { // dal più vecchio
        int at = ((int)p.hp - (int)p.hn + i + ui::HIST_N * 2) % ui::HIST_N;
        bool gap = mem ? p.memH[at] == MEM_GAP : p.cpuH[at] == CPU_GAP;
        histPut(g, 1, !gap, true, mem ? (float)p.memH[at] / 1024.0f : (float)p.cpuH[at] / 10.0f);
    }
}
// La cima della scala: la CPU sul 100%, la Memoria sul massimo arrotondato, mai sotto 1 MB (DESIGN §6)
static float detGraphTop(bool mem) { return mem ? graphTop(A.detHist[1], 0, 1) : 100; }
static const wchar_t* detGraphName(bool mem) { return mem ? L"Memoria" : L"CPU"; } // sopra il grafico e nel tooltip
static std::wstring detGraphValue(bool mem, float v) {
    if (!std::isfinite(v)) return L"—"; // un vuoto (storia.cpp)
    wchar_t b[32];
    procTenths(v, mem ? L" MB" : L"%", b);
    return b;
}

// Il grafico (0 CPU, 1 Memoria) e il campione sotto il punto, dai posti dell'ultimo frame; -1 nessuno
static int detGraphAt(int x, int y, int& age) {
    age = -1;
    if (statsCovers(x, y)) return -1;
    for (int m = 0; m < 2; m++) {
        const Box& b = A.detGraphBox[m];
        if (b.w <= 0) continue;
        int a = graphAgeAt(A.detHist[m], b.x, b.y, b.w, b.h, (float)x, (float)y);
        if (a >= 0) { age = a; return m; }
    }
    return -1;
}

// Il tooltip del campione sotto il mouse (index: il grafico << 8 | il campione), dalla storia di adesso
static bool detGraphTip(int index) {
    int m = index >> 8, age = index & 0xFF;
    const Proc* p = menuProc();
    if (m < 0 || m > 1 || !p || A.detW <= 0 || A.detGraphBox[m].w <= 0) return false;
    detHistFill(m != 0, *p);
    A.detTipKey = p->key;
    return graphTip(detGraphName(m != 0), A.detHist[m], age, m ? kSeriesMem : kSeriesUse, ui::READ_PERIOD,
                    [m](float v) { return detGraphValue(m != 0, v); });
}
// Dopo una lettura: il tooltip di un grafico del pannello dice il campione che ora sta sotto il mouse fermo
// (DESIGN comune §7); se il cursore è passato a un altro processo sotto il mouse c'è un'altra cosa, e sparisce
// (DESIGN comune §8)
static void detGraphTipFollow() {
    if (!T.visible || T.kind != TIP_DET_GRAPH) return;
    const Proc* p = menuProc();
    if (!p || p->key != A.detTipKey) tipHide();
    else tipShow();
}
// A ogni frame (hoverFollow): i grafici si spostano sotto il mouse fermo (righe del pannello che arrivano o
// se ne vanno) e crescono da destra; la linea e il tooltip vanno al campione che ora sta lì
static void detGraphFollow() {
    int ga = -1, gm = detGraphAt((int)A.mx, (int)A.my, ga);
    if (gm == A.detGraphHover && ga == A.detGraphAge) return;
    A.detGraphHover = gm;
    A.detGraphAge = ga;
    UI.dirty = true;
    // Solo un tooltip già del grafico segue il campione: uno chiuso da un tasto non ricompare da solo (DESIGN comune §8)
    if (T.kind != TIP_DET_GRAPH) return;
    if (gm < 0 || gm != T.index >> 8) { tipHide(); return; } // l'altro grafico sotto il mouse fermo è un'altra voce (DESIGN comune §8)
    T.index = gm << 8 | ga;
    if (T.visible) tipShow();
}

// Il testo troncato sotto il punto, dai posti dell'ultimo frame; -1 nessuno
static int detCutAt(int x, int y) {
    if (statsCovers(x, y)) return -1;
    for (size_t i = 0; i < A.detCuts.size(); i++) {
        const DetCut& c = A.detCuts[i];
        if (x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) return (int)i;
    }
    return -1;
}
// Il testo intero del tooltip di un troncato: al più TIP_FULL_MAX, e non più righe di quante ne stanno nella
// finestra (il tooltip del motore non limita l'altezza, e il fondo uscirebbe). TIP_UNDER_ROWS righe restano
// per le spiegazioni sotto il titolo dei collegamenti
static std::wstring detCutText(int i) {
    const std::wstring& full = A.detCuts[(size_t)i].full;
    std::wstring s = full.substr(0, ui::TIP_FULL_MAX);
    float lh = (float)F.lineH + px(ui::LINE_GAP), w = px(ui::TIP_MAX_W) - px(ui::TIP_PAD) * 2;
    int rows = std::max(1, (int)((G.h - px(ui::GAP_S) * 2 - px(ui::TIP_PAD) * 2) / lh) - ui::TIP_UNDER_ROWS);
    int n = (int)s.size(), start = 0;
    for (int r = 0; r < rows && start < n; r++)
        for (start = textLineEnd(s.c_str(), n, start, w); start < n && s[(size_t)start] == L' '; start++) {}
    bool cut = start < n || s.size() < full.size();
    if (start < n) s.resize((size_t)std::max(0, start - 2)); // l'ultima riga lascia il posto ai puntini
    if (cut) {
        if (!s.empty() && IS_HIGH_SURROGATE(s.back())) s.pop_back(); // mai mezza coppia: sarebbe un quadratino
        s += L"…";
    }
    return s;
}

static void drawDetail(double dt, double now) {
    A.detLinks.clear();
    A.detCuts.clear();
    A.detGraphBox[0] = A.detGraphBox[1] = Box{}; // si rimettono se c'è posto (il mouse non li trova più altrimenti)
#ifdef ZF_DEV
    g_devText[1].clear();
#endif
    if (A.detW <= 0) return;
    float top = UI.tabH, bot = A.footY - UI.statusH;
    rect(A.detX, top, A.detW, bot - top, C_BG);
    rect(A.detX, top, 1, bot - top, A.detEdgeHover || A.colDrag == EDGE_DETAIL ? C_SEL_EDGE : C_LINE);
    float L = A.detX + UI.padX + 1, R = A.detX + A.detW - UI.padX, lh = (float)F.lineH + px(ui::GAP_XS);
    float y = top + px(ui::GAP_L);
    const Proc* p = menuProc();
    if (!p) {
        if (A.loaded && A.holdState == HOLD_NONE) { drawText(L, y, L"Nessun processo", C_DIM); DEV_SAY(1, L"Nessun processo"); }
        return;
    }
    uint32_t row = A.view[(size_t)A.sel];
    const Detail* d = detailOf(p->key);
    // Intestazione: l'icona grande, il nome, sotto la descrizione e l'editore. L'icona è quella del
    // file eseguibile, per estensione se non c'è il percorso (le stesse chiavi di drawProcIcon); entra con
    // la dissolvenza delle icone, e finché non arriva il suo posto resta vuoto (DESIGN comune §7)
    float bs = (float)I.bigSize;
    bool faint = p->gone || A.listOld;
    const IconEntry* ie = p->path.empty() || iconFailed(p->path) ? iconBigForKey(L".exe", L"file.exe", FILE_ATTRIBUTE_NORMAL, true)
                                                                 : iconBigForKey(p->path, p->path, 0, false, p->net);
    if (ie) drawIconBig(L, y, *ie, fadeA(faint ? C_ICON_HIDDEN : C_ICON, iconFade(*ie, now)));
    float tx = L + bs + px(ui::GAP_M);
    // Un testo di una riga: se non ci sta finisce in "…", e il tooltip lo dice per intero
    // Si tiene solo ciò che il tooltip può mostrare, e un carattere in più che gli dice di mettere i puntini
    // (detCutText): si copia a ogni frame, e la riga di comando arriva a 32.000 caratteri
    auto cutAt = [&](float x0, float yy, float w, float h, const std::wstring& s) { A.detCuts.push_back({ x0, yy, w, h, s.substr(0, ui::TIP_FULL_MAX + 1) }); };
    auto oneLine = [&](float x0, float yy, const std::wstring& s, uint32_t col) {
        drawText(x0, yy, s, col, R);
        if ((float)textWidth(s.c_str(), (int)s.size()) > R - x0) cutAt(x0, yy, R - x0, lh, s);
    };
    oneLine(tx, y + floorf((bs - (float)F.lineH) * 0.5f), p->name, faint ? C_FAINT : C_TEXT);
    y += std::max(bs, lh) + px(ui::GAP_XS);
    if (d && !d->desc.empty()) { oneLine(L, y, d->desc, C_DIM); y += lh; }
    if (d && !d->company.empty()) { oneLine(L, y, d->company, C_FAINT); y += lh; }
    y += px(ui::GAP_S);

    float labW = (float)textWidth(L"Connessioni", 11) + px(ui::GAP_M), vx = L + labW, vw = R - vx;
    auto label = [&](float yy, const wchar_t* s) { drawText(L, yy, std::wstring(s), C_DIM, vx - px(ui::GAP_S)); };
    // Una riga etichetta / valore, il valore a capo fino a maxLines; ritorna la riga dopo
    auto line = [&](const wchar_t* lab, const std::wstring& v, uint32_t col, int maxLines) {
        if (y + lh > bot) return;
        label(y, lab);
        bool cut = false;
        std::vector<std::wstring> ls = detWrap(v, vw, maxLines, &cut);
        DEV_SAY(1, std::wstring(lab) + L": " + (ls.empty() ? std::wstring(L"—") : v));
        if (ls.empty()) { drawText(vx, y, L"—", C_FAINT); y += lh; return; }
        float y0 = y;
        for (auto& s : ls) { if (y + lh > bot) break; drawText(vx, y, s, col, R); y += lh; }
        if (cut) cutAt(vx, y0, vw, y - y0, v);
    };
    // Una riga che è un collegamento: sottolineato col mouse sopra, C_ACCENT
    auto link = [&](const wchar_t* lab, const std::wstring& v, int kind, uint64_t key, bool first) {
        if (y + lh > bot) return;
        if (first) label(y, lab);
        float full = (float)textWidth(v.c_str(), (int)v.size()), w = std::min(full, vw);
        bool hot = !UI.menu.open && !statsCovers((int)A.mx, (int)A.my) && A.mx >= vx && A.mx < vx + w && A.my >= y && A.my < y + lh;
        drawText(vx, y, v, hot ? C_TEXT : C_ACCENT, R);
        if (hot) rect(vx, y + (float)F.lineH, w, 1, C_TEXT);
        A.detLinks.push_back({ vx, y, w, lh, kind, key });
        if (full > vw) cutAt(vx, y, w, lh, v);
        y += lh;
    };

    wchar_t b[48];
    _snwprintf(b, 47, L"%lu", (unsigned long)p->pid);
    line(L"PID", b, C_TEXT, 1);
    if (!p->path.empty()) {
        bool cut = false;
        std::vector<std::wstring> ls = detWrap(p->path, vw, ui::DETAIL_PATH_LINES, &cut);
        float y0 = y;
        for (size_t i = 0; i < ls.size(); i++) {
            if (y + lh > bot) break;
            if (!i) label(y, L"Percorso");
            bool hot = !UI.menu.open && !statsCovers((int)A.mx, (int)A.my) && A.mx >= vx && A.mx < R && A.my >= y && A.my < y + lh;
            drawText(vx, y, ls[i], hot ? C_TEXT : C_ACCENT, R);
            if (hot) rect(vx, y + (float)F.lineH, std::min((float)textWidth(ls[i].c_str(), (int)ls[i].size()), vw), 1, C_TEXT);
            A.detLinks.push_back({ vx, y, vw, lh, LINK_PATH, p->key });
            y += lh;
        }
        if (cut) cutAt(vx, y0, vw, y - y0, p->path);
    } else {
        line(L"Percorso", std::wstring(), C_TEXT, 1);
    }
    if (d) {
        if (d->cmd.empty() && d->cmdDenied) line(L"Comando", L"Accesso negato", C_FAINT, 1); // senza diritti: lo scudo li chiede
        else line(L"Comando", d->cmd, C_TEXT, ui::DETAIL_CMD_LINES);
        line(L"Utente", d->user, C_TEXT, 1);
    } else { // di un processo finito non arriva più niente
        line(L"Comando", p->gone ? L"" : L"…", C_FAINT, 1);
        line(L"Utente", p->gone ? L"" : L"…", C_FAINT, 1);
    }
    line(L"Avviato", detStarted(*p), C_TEXT, 1);
    { // padre e figli, collegamenti: portano il cursore lì
        int par = procParentRow(row);
        if (par >= 0) link(L"Padre", A.procs[(size_t)par].name + L" (" + std::to_wstring(p->ppid) + L")", LINK_PROC, A.procs[(size_t)par].key, true);
        else if (p->ppid) line(L"Padre", std::to_wstring(p->ppid) + L" (non più attivo)", C_DIM, 1);
        int shown = 0, more = 0;
        for (uint32_t q = 0; q < (uint32_t)A.procs.size(); q++) {
            if (!procIsChild(A.procs[q], p->pid, procCreated(*p))) continue;
            if (shown < ui::DETAIL_LIST) { link(L"Figli", A.procs[q].name + L" (" + std::to_wstring(A.procs[q].pid) + L")", LINK_PROC, A.procs[q].key, shown == 0); shown++; }
            else more++;
        }
        if (more && y + lh <= bot) { drawText(vx, y, detMoreText((uint64_t)more), C_DIM); y += lh; }
    }
    line(L"Priorità", prioText(p->basePrio), C_TEXT, 1);
    // Servizi e connessioni che non si sono letti, o di un processo finito: «—» al posto di ciò che c'era, non niente
    const bool svcGone = d && (d->svcUnread || (p->gone && !d->services.empty())), tcpGone = d && (d->tcpUnread || (p->gone && d->tcp));
    if (svcGone) line(L"Servizi", std::wstring(), C_TEXT, 1);
    else if (d) {
        for (size_t i = 0; i < d->services.size() && (int)i < ui::DETAIL_LIST; i++) line(i ? L"" : L"Servizi", d->services[i], C_TEXT, 1);
        if ((int)d->services.size() > ui::DETAIL_LIST && y + lh <= bot) {
            drawText(vx, y, detMoreText((uint64_t)(d->services.size() - ui::DETAIL_LIST)), C_DIM);
            y += lh;
        }
    }
    if (tcpGone) line(L"Connessioni", std::wstring(), C_TEXT, 1);
    else if (d) {
        if (d->tcp) line(L"Connessioni", std::to_wstring(d->tcp) + L" TCP", C_TEXT, 1);
    }
    y += px(ui::GAP_M);
    // CPU e Memoria degli ultimi 60 secondi
    for (int mem = 0; mem < 2; mem++) {
        float gh = px(ui::DETAIL_GRAPH_H);
        if (y + lh + gh > bot) break;
        detHistFill(mem != 0, *p);
        const GraphHist& g = A.detHist[mem];
        Box& gb = A.detGraphBox[mem];
        gb = { L, y + lh, R - L, gh };
        // Sotto il mouse fermo ora c'è un altro campione (il grafico spostato da una riga del pannello, o cresciuto da
        // destra): un altro frame, in cui hoverFollow lo ritrova. UI.dirty qui si perderebbe, render lo azzera dopo
        // Solo quando hoverFollow segue (mouse nella finestra, niente menu né gesto): altrimenti i frame non finirebbero
        if (A.mx >= 0 && !appBusy() && !UI.menu.open) {
            int under = statsCovers((int)A.mx, (int)A.my) ? -1 : graphAgeAt(g, gb.x, gb.y, gb.w, gb.h, (float)A.mx, (float)A.my);
            if (under != (A.detGraphHover == mem ? A.detGraphAge : -1)) UI.animActive = true;
        }
        histDraw(g, gb.x, gb.y, gb.w, gb.h, detGraphTop(mem != 0), A.detGraphHover == mem ? A.detGraphAge : -1);
        drawText(L, y, detGraphName(mem != 0), C_DIM);
        // Il valore di adesso è quello della tabella: l'ultimo misurato, finché vale
        bool on = !A.listOld && (mem || p->cpu >= 0);
        std::wstring t = histHead(g, on ? histLast(g, 0) : NAN, graphMax(g), [mem](float v) { return detGraphValue(mem != 0, v); });
        drawTextRight(L, R, y, t.c_str(), (int)t.size(), C_TEXT); // come sopra i grafici di Prestazioni
        y += lh + gh + px(ui::GAP_M);
    }
    // I file aperti: il titolo con la freccia apre e chiude la sezione (come un gruppo della tabella); aperta,
    // l'elenco letto con il dettaglio, il nome in C_TEXT e la cartella dopo, finché c'è posto
    if (y + lh > bot) return;
    {
        bool hot = !UI.menu.open && !statsCovers((int)A.mx, (int)A.my) && A.mx >= L && A.mx < R && A.my >= y && A.my < y + lh;
        std::wstring t = L"File aperti";
        if (A.filesOn && !p->gone && d && d->filesRead && !d->filesDenied && !d->filesUnread && !(d->files.empty() && d->filesMissing)) // "· 0" sopra una riga che dice che ne manca
            t += L" · " + withThousands((uint64_t)d->files.size());
        DEV_SAY(1, t);
        drawFold(L, y, (float)F.lineH, A.filesOn, hot, t, R);
        A.detLinks.push_back({ L, y, R - L, lh, LINK_FILES, 0ull });
        y += lh;
    }
    if (!A.filesOn) return;
    auto only = [&](const wchar_t* s, uint32_t col) { if (y + lh <= bot) { drawText(L, y, s, col); DEV_SAY(1, s); } }; // al posto dell'elenco
    if (p->gone) { only(L"—", C_FAINT); return; } // finito: non tiene più niente
    if (!d || !d->filesRead) { only(L"…", C_FAINT); return; }
    if (d->filesDenied) { only(L"Accesso negato", C_FAINT); return; } // senza diritti: lo scudo li chiede
    if (d->filesUnread) { only(L"—", C_FAINT); return; } // finito, o Windows non dà gli handle
    if (d->files.empty() && !d->filesMissing) { only(L"Nessun file aperto", C_DIM); return; }
    // Di qualche file il nome non è arrivato (nomi.cpp): l'ultima riga lo dice, e il suo posto si tiene
    int room = (int)floorf((bot - y) / lh) - (d->filesMissing ? 1 : 0), n = (int)d->files.size();
    int shown = n <= room ? n : std::max(0, room - 1); // se non ci stanno tutti, l'ultima riga dice quanti mancano
    for (int i = 0; i < shown; i++) {
        const std::wstring& f = d->files[(size_t)i];
        size_t cut = f.find_last_of(L'\\');
        std::wstring name = cut == std::wstring::npos ? f : f.substr(cut + 1), dir = cut == std::wstring::npos ? std::wstring() : f.substr(0, cut);
        if (name.empty()) { name = f; dir.clear(); } // la radice di un disco o di una condivisione ("C:\"): una volta sola
        drawText(L, y, name, C_TEXT, R);
        DEV_SAY(1, f);
        float nw = (float)textWidth(name.c_str(), (int)name.size()), nx = L + nw + px(ui::GAP_M);
        if (!dir.empty() && nx < R) drawText(nx, y, dir, C_DIM, R);
        // La cartella si misura solo se il suo inizio ci sta: se no è già troncato
        if (L + nw > R || (!dir.empty() && (nx >= R || nx + (float)textWidth(dir.c_str(), (int)dir.size()) > R))) cutAt(L, y, R - L, lh, f);
        y += lh;
    }
    // Con una riga sola libera resta l'avviso, non "+ N altri": il conto lo dice già il titolo
    if (shown < n && (!d->filesMissing || room >= 1) && y + lh <= bot) { drawText(L, y, detMoreText((uint64_t)(n - shown)), C_DIM); y += lh; }
    if (d->filesMissing) only(L"Qualche file non risponde", C_DIM);
}

// Apre o chiude la sezione dei file aperti: aperta, il dettaglio del processo col cursore si rilegge con i file
static void filesToggle() {
    A.filesOn = !A.filesOn;
    if (A.filesOn && A.sel >= 0 && A.sel < (int)A.view.size()) detailRequest(A.procs[A.view[(size_t)A.sel]].key);
    settingsSave();
    UI.dirty = true;
}

// Il collegamento sotto il mouse (x, y) dell'ultimo frame, -1 se nessuno
static int detLinkAt(int x, int y) {
    if (statsCovers(x, y)) return -1; // F12 sta sopra: a ciò che c'è sotto non arriva niente
    for (size_t i = 0; i < A.detLinks.size(); i++) {
        const DetLink& l = A.detLinks[i];
        if (x >= l.x && x < l.x + l.w && y >= l.y && y < l.y + l.h) return (int)i;
    }
    return -1;
}
// Clic su un collegamento: Apri percorso, o il cursore alla riga (procGoto, che dice perché non si vede)
static bool detLinkClick(int x, int y, bool dbl) {
    int i = detLinkAt(x, y);
    if (i < 0) return false;
    const DetLink l = A.detLinks[(size_t)i];
    if (dbl) return true; // il secondo clic non apre due volte la cartella né rifà il salto
    if (l.kind == LINK_PATH) { actOpenPathKey(l.key); return true; }
    if (l.kind == LINK_FILES) { filesToggle(); return true; }
    auto it = A.byKey.find(l.key); // per chiave: dall'ultimo frame le righe possono essersi compattate
    if (it == A.byKey.end() || A.procs[it->second].gone) { notice(L"Il processo non c'è più", false); return true; }
    procGoto(it->second);
    return true;
}
