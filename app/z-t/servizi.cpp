// [z]t — i Servizi (DESIGN §7): la lettura su un thread periodico, i servizi come righe della tabella del
// motore (SvcRows: ordine, filtro, gruppi), la vista con l'ordine fermo, il disegno di una riga e il
// cambio di parte (partShow), che scambia le tabelle.

// --- la lettura, sul thread ---------------------------------------------------------------------------
// Ogni giro: tutti i servizi con stato e PID (EnumServicesStatusEx, una chiamata). La configurazione
// (avvio, account, percorso, descrizione) costa un'apertura per servizio: si legge solo con la parte
// Servizi che si vede, pochi servizi per giro, e da capo a ogni apertura della parte e dopo un'azione (g_svcCfg)
struct SvcInfo {
    std::wstring name, disp;
    DWORD pid = 0;
    uint8_t state = SS_STOP;
    bool cfg = false;          // questo giro porta la configurazione (letta adesso)
    bool noDelay = false, noDesc = false; // l'avvio ritardato, la descrizione non letti: la riga tiene quelli che ha
    uint8_t start = SV_UNREAD;
    std::wstring desc, account, path;
};
struct SvcSnap {
    std::vector<SvcInfo> rows;
    bool ok = false;
    DWORD err = 0;
    double readMs = 0, cfgMs = 0;
    uint64_t gen = 0;
};
ZF_WORK(WM_APP_SVCS, SvcSnap)

// 1: la parte Servizi si vede, la configurazione si legge; 2: si legge tutta da capo, una volta
static volatile LONG g_svcCfg = 0;
struct SvcReader {
    HWND hwnd = nullptr;
    std::unordered_map<std::wstring, uint8_t> cfgDone; // chi ha già mandato la configurazione, e in che stato era
    size_t cfgNext = 0;        // da quale servizio riprende la rilettura a giro
};

static uint8_t svcState(DWORD s) {
    switch (s) {
    case SERVICE_RUNNING: return SS_RUN;
    case SERVICE_START_PENDING: case SERVICE_CONTINUE_PENDING: return SS_STARTING;
    case SERVICE_STOP_PENDING: return SS_STOPPING;
    case SERVICE_PAUSED: case SERVICE_PAUSE_PENDING: return SS_PAUSED;
    }
    return SS_STOP;
}

// La configurazione di un servizio; senza accesso (alcuni servizi la negano senza diritti) resta SV_UNREAD e
// le celle vuote. Un altro errore può essere di passaggio: i.cfg resta falso, e la riga tiene quella di prima
static void svcConfig(SC_HANDLE scm, SvcInfo& i, std::vector<BYTE>& b) {
    SC_HANDLE h = OpenServiceW(scm, i.name.c_str(), SERVICE_QUERY_CONFIG);
    if (!h) { i.cfg = GetLastError() == ERROR_ACCESS_DENIED; return; }
    DWORD need = 0;
    BOOL ok = QueryServiceConfigW(h, (QUERY_SERVICE_CONFIGW*)b.data(), (DWORD)b.size(), &need);
    if (!ok && GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
        b.resize(need);
        ok = QueryServiceConfigW(h, (QUERY_SERVICE_CONFIGW*)b.data(), (DWORD)b.size(), &need);
    }
    if (!ok) { CloseServiceHandle(h); return; }
    i.cfg = true;
    const QUERY_SERVICE_CONFIGW* c = (const QUERY_SERVICE_CONFIGW*)b.data();
    bool delayed = false;
    if (c->dwStartType == SERVICE_AUTO_START) {
        SERVICE_DELAYED_AUTO_START_INFO d = {};
        DWORD n = 0;
        if (QueryServiceConfig2W(h, SERVICE_CONFIG_DELAYED_AUTO_START_INFO, (BYTE*)&d, sizeof(d), &n)) delayed = d.fDelayedAutostart != 0;
        else i.noDelay = true;
    }
    i.start = c->dwStartType == SERVICE_DISABLED ? SV_DISABLED : c->dwStartType == SERVICE_DEMAND_START ? SV_MANUAL : delayed ? SV_DELAYED : SV_AUTO;
    if (c->lpServiceStartName) i.account = c->lpServiceStartName;
    if (c->lpBinaryPathName) i.path = c->lpBinaryPathName;
    need = 0;
    ok = QueryServiceConfig2W(h, SERVICE_CONFIG_DESCRIPTION, b.data(), (DWORD)b.size(), &need);
    if (!ok && GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
        b.resize(need);
        ok = QueryServiceConfig2W(h, SERVICE_CONFIG_DESCRIPTION, b.data(), (DWORD)b.size(), &need);
    }
    const SERVICE_DESCRIPTIONW* d = (const SERVICE_DESCRIPTIONW*)b.data();
    if (ok && d->lpDescription) i.desc = d->lpDescription;
    i.noDesc = !ok;
    CloseServiceHandle(h);
}

static void svcRead(SvcReader& r) {
#ifdef ZF_DEV
    static bool slowed = false; // solo la prima lettura
    if (!slowed) { slowed = true; devSlowRead(); }
#endif
    double t0 = nowMs();
    std::unique_ptr<SvcSnap> s(new SvcSnap);
    LONG want = InterlockedCompareExchange(&g_svcCfg, 0, 0);
    if (want == 2) { r.cfgDone.clear(); InterlockedCompareExchange(&g_svcCfg, 1, 2); } // da capo una volta sola
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT | SC_MANAGER_ENUMERATE_SERVICE);
    if (!scm) {
        s->err = GetLastError();
    } else {
        DWORD need = 0, count = 0, resume = 0;
        std::vector<BYTE> b(128 << 10);
        for (int tries = 0; tries < 4; tries++) {
            BOOL ok = EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_STATE_ALL, b.data(), (DWORD)b.size(), &need, &count, &resume, nullptr);
            if (ok) {
                s->ok = true;
                const ENUM_SERVICE_STATUS_PROCESSW* e = (const ENUM_SERVICE_STATUS_PROCESSW*)b.data();
                s->rows.resize(count);
                for (DWORD i = 0; i < count; i++) {
                    SvcInfo& v = s->rows[i];
                    v.name = e[i].lpServiceName;
                    if (e[i].lpDisplayName) v.disp = e[i].lpDisplayName;
                    v.state = svcState(e[i].ServiceStatusProcess.dwCurrentState);
                    v.pid = v.state == SS_STOP ? 0 : e[i].ServiceStatusProcess.dwProcessId;
                }
                break;
            }
            s->err = GetLastError();
            if (s->err != ERROR_MORE_DATA) break;
            resume = 0; // troppi per il buffer: si riparte più largo
            b.resize(std::max<size_t>(b.size() * 2, (size_t)need + (16 << 10)));
        }
        // La configurazione letta scade: si rilegge subito per un servizio nuovo, ricreato o con lo stato cambiato,
        // e degli altri SVC_CFG_TURN per giro, a turno (Windows non dice quando cambia)
        if (s->ok && want) {
            double c0 = nowMs();
            std::vector<BYTE> cb(8 << 10);
            std::unordered_map<std::wstring, uint8_t> done; // solo chi c'è adesso: uno tolto e ricreato è nuovo
            const size_t n = s->rows.size();
            if (r.cfgNext >= n) r.cfgNext = 0;
            for (size_t i = 0; i < n; i++) {
                SvcInfo& v = s->rows[i];
                auto it = r.cfgDone.find(v.name);
                const bool known = it != r.cfgDone.end() && it->second == v.state;
                if (known && (i + n - r.cfgNext) % n >= (size_t)ui::SVC_CFG_TURN) { done.emplace(v.name, v.state); continue; }
                svcConfig(scm, v, cb);
                if (v.cfg || known) done.emplace(v.name, v.state); // non riuscita e mai letta: si riprova al giro dopo
            }
            r.cfgNext += ui::SVC_CFG_TURN;
            r.cfgDone.swap(done);
            s->cfgMs = nowMs() - c0;
        }
        CloseServiceHandle(scm);
    }
    s->readMs = nowMs() - t0;
    s->gen = workGen();
    workPost<WM_APP_SVCS>(r.hwnd, s.release());
}

// Il thread parte dopo il primo frame (main.cpp): la prima lettura dà il numero della barra laterale. Con
// [z]t aperto sui Servizi (--parte=servizi, dopo la richiesta dei diritti) un giro al secondo da subito
// Se il thread non parte: l'errore in A.svcErrCode, letto subito (i distruttori dopo possono cambiarlo);
// workEveryStart lascia A.svcReader vuoto, e svcShown non sveglia niente
static bool svcStart() {
    std::unique_ptr<SvcReader> r(new SvcReader);
    r->hwnd = A.hwnd;
    DWORD ms = A.part == PART_SVC ? ui::READ_PERIOD : ui::SVC_IDLE;
    if (workEveryStart<svcRead>(A.svcReader, r, ms, ms)) { UI.dirty = true; return true; } // come in runAsk
    A.svcErrCode = GetLastError();
    return false;
}
// La parte Servizi si vede (un giro al secondo, con la configurazione letta da capo) o no (un giro ogni
// SVC_IDLE, solo per il numero degli avviati)
static void svcShown(bool on) {
    InterlockedExchange(&g_svcCfg, on ? 2 : 0);
    if (!A.svcReader) return;
    LONG ms = on ? ui::READ_PERIOD : ui::SVC_IDLE;
    InterlockedExchange(&A.svcReader->second, ms);
    InterlockedExchange(&A.svcReader->period, ms);
    if (on) SetEvent(A.svcReader->wake);
}

// --- il testo delle celle -----------------------------------------------------------------------------
static const wchar_t* const kSvcStateNames[5] = { L"Avviato", L"Avvio…", L"Arresto…", L"In pausa", L"Fermo" }; // le parole di DESIGN §7
static const wchar_t* const kSvcStartNames[4] = { L"Automatico", L"Automatico (ritardato)", L"Manuale", L"Disabilitato" };

static const std::wstring* svcString(const Svc& s, int c) {
    switch (c) {
    case SC_KEY: return &s.name;
    case SC_DESC: return &s.desc;
    case SC_ACCOUNT: return &s.account;
    case SC_PATH: return &s.path;
    }
    return nullptr;
}
// Il testo della cella della colonna c (come procText): in buf o una stringa del servizio; n quanti caratteri
static const wchar_t* svcText(const Svc& s, int c, wchar_t* buf, int& n) {
    n = 0;
    buf[0] = 0;
    if (const std::wstring* t = svcString(s, c)) {
        n = (int)std::min<size_t>(t->size(), (size_t)ui::CELL_MAX);
        return t->c_str();
    }
    const wchar_t* w = nullptr;
    switch (c) {
    case SC_NAME: n = (int)std::min<size_t>(s.disp.size(), (size_t)ui::CELL_MAX); return s.disp.c_str();
    case SC_STATE: w = kSvcStateNames[s.state]; break;
    case SC_START: if (s.start < SV_UNREAD) w = kSvcStartNames[s.start]; break;
    case SC_PID: if (s.pid) { n = (int)wcslen(s.pidText); return s.pidText; } break;
    }
    if (w) { n = (int)wcslen(w); return w; }
    return buf;
}

// Il nome del processo con quel PID (il gruppo Processo): "svchost.exe"; "Processo" se non c'è. Dalla mappa
// che svcHostsUpdate rifà prima di ogni vista con il gruppo Processo: l'ordine dei gruppi confronta i nomi
// centinaia di volte, e costruire le etichette a ogni confronto portava la presa da 0,1 a 0,56 ms
static const std::wstring& procNameOfPid(DWORD pid) {
    static const std::wstring none = L"Processo";
    auto it = A.svcHosts.find(pid);
    return it != A.svcHosts.end() ? it->second : none;
}
static void svcHostsUpdate() {
    A.svcHosts.clear();
    for (const Proc& p : A.procs) if (!p.gone) A.svcHosts[p.pid] = p.name;
}

// --- i servizi come righe della tabella del motore ---------------------------------------------------------
struct SvcRows {
    const std::vector<Svc>& s;
    uint32_t count() const { return (uint32_t)s.size(); }
    // A parità il nome leggibile, poi il nome breve: un ordine stabile. I testi vuoti in fondo
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        const Svc &x = s[a], &y = s[b];
        int c = 0;
        switch (col) {
        case SC_NAME: c = wcscmp(x.dispLower.c_str(), y.dispLower.c_str()); break;
        case SC_STATE: c = procCmp(x.state, y.state); break;
        case SC_START: c = procCmp(x.start, y.start); break;
        case SC_PID: c = procCmp(x.pid, y.pid); break;
        default: {
            const std::wstring *sx = svcString(x, col), *sy = svcString(y, col);
            if (sx && sy) {
                if (sx->empty() != sy->empty()) return sy->empty();
                c = _wcsicmp(sx->c_str(), sy->c_str());
            }
        }
        }
        if (c) return desc ? c > 0 : c < 0;
        c = wcscmp(x.dispLower.c_str(), y.dispLower.c_str());
        if (c) return c < 0;
        return x.lower < y.lower;
    }
    // Digitare filtra per nome (leggibile o breve) e PID
    bool textHas(uint32_t row, const wchar_t* lower) const {
        const Svc& v = s[row];
        return wcsstr(v.dispLower.c_str(), lower) || wcsstr(v.lower.c_str(), lower) || (v.pid && wcsstr(v.pidText, lower));
    }
    TableBucket bucket(int col, uint32_t row) const {
        const Svc& v = s[row];
        switch (col) {
        case SC_STATE: return TableBucket{ v.state, nullptr };
        case SC_START: return TableBucket{ v.start, nullptr };
        case SC_PID: return TableBucket{ v.pid, nullptr };
        }
        return TableBucket{ 0, nullptr };
    }
    std::wstring label(int col, const TableValue& v) const {
        switch (col) {
        case SC_STATE: return kSvcStateNames[std::min<uint32_t>(v.key, SS_STOP)];
        case SC_START: return v.key < SV_UNREAD ? kSvcStartNames[v.key] : L"Non letto";
        case SC_PID: { // il processo che li ospita: "svchost.exe (1234)"; i fermi non ne hanno
            if (!v.key) return L"Nessun processo";
            return procNameOfPid(v.key) + L" (" + std::to_wstring(v.key) + L")";
        }
        }
        return std::wstring();
    }
    // Stato e Avvio nell'ordine delle loro parole (SS_*, SV_*); i processi per nome, i fermi in fondo
    bool valueBefore(int col, const TableValue& a, const TableValue& b) const {
        if (col == SC_PID) {
            if (!a.key != !b.key) return b.key == 0;
            int c = _wcsicmp(procNameOfPid(a.key).c_str(), procNameOfPid(b.key).c_str()); // come label, senza costruirla
            return c ? c < 0 : a.key < b.key;
        }
        return a.key < b.key;
    }
    bool valueDesc(int) const { return false; }
    bool flags(int) const { return false; }
    bool groupable(int c) const { return c == SC_STATE || c == SC_START || c == SC_PID; }
    template <class Fn> void fitTexts(int c, const std::vector<uint32_t>& view, Fn&& fn) const {
        wchar_t buf[32];
        bool digits = c == SC_PID;
        for (uint32_t row : view) {
            int n;
            const wchar_t* t = svcText(s[row], c, buf, n);
            if (n) fn(t, n, digits);
        }
    }
};

// --- la vista e l'ordine fermo ----------------------------------------------------------------------------
// Come per i processi (procs.cpp): con il mouse sulla tabella le righe restano dove sono, un servizio nuovo
// va in fondo, uno sparito resta in C_FAINT fino al riordino (partCompact, procs.cpp)

// La vista dall'ordine, con il filtro e i gruppi; il cursore resta sulla sua riga, o nella stessa posizione
// (servizi e App di avvio: i processi hanno i loro gruppi con i totali, procs.cpp). Senza refilter (un
// gruppo chiuso o aperto) i gruppi si rifanno sulla vista filtrata di prima (pre, una per parte), come
// procsViewRebuild con groupRows: un servizio fermato sotto il filtro "Avviato" non sparisce sotto il mouse
template <class Rows> static void partViewRebuild(const Rows& rows, int curRow, bool refilter, std::vector<uint32_t>& pre) {
    int oldSel = A.sel;
    if (refilter || pre.empty()) tableFilterInto(rows, A, A.view, -1);
    else A.view = pre;
    pre = A.view; // prima dei gruppi: tableGroupsBuild riordina la vista e toglie i gruppi chiusi
    A.groups.clear();
    if (A.groupCol >= 0) tableGroupsBuild(rows, A);
    tableGroupsPlace(A, A);
    int vi = tableViewIndexOf(A, curRow);
    A.sel = vi >= 0 ? vi : std::max(0, std::min(oldSel, (int)A.view.size() - 1));
    tableClampScroll(A, A);
}
// Ogni strada che rifà i gruppi passa da qui (anche un gruppo chiuso o il filtro a ordine fermo): la mappa dei
// nomi dei processi segue i PID di adesso
static void svcViewRebuild(int curRow, bool refilter) {
    if (A.groupCol == SC_PID) svcHostsUpdate();
    partViewRebuild(SvcRows{ A.svcs }, curRow, refilter, A.svcPre);
}

// Il riordino di Servizi e App di avvio, come procsRebuild: a ordine fermo una riga nuova va in fondo e una
// sparita resta in C_FAINT fino al riordino. Con i gruppi o un filtro su un valore che cambia (dynamic: lo
// Stato; l'Avvio dei servizi, che arriva dopo, con la configurazione) la vista cambierebbe sotto il mouse: a
// ordine fermo non si rifà, e stale dice di rifarla al riordino
template <class Row, class Rows, class View>
static void partRebuild(std::vector<Row>& rows, std::unordered_map<std::wstring, uint32_t>& by, std::wstring Row::*id,
                        const Rows& src, bool dynamic, bool& stale, bool force, View view) {
    int curRow = A.sel >= 0 && A.sel < (int)A.view.size() ? (int)A.view[(size_t)A.sel] : -1;
    if (!force && frozen()) {
        stale = true;
        if (A.groupCol >= 0 || dynamic) return;
        std::vector<uint8_t> in(rows.size(), 0);
        for (uint32_t r : A.order) in[r] = 1;
        for (uint32_t r = 0; r < (uint32_t)rows.size(); r++) if (!in[r]) A.order.push_back(r);
        view(curRow);
        return;
    }
    partCompact(rows, by, id, curRow, A, A.pick);
    tableSort(src, A.order, A.sortCol, A.sortDesc);
    view(curRow);
    stale = false;
    hoverFadeMoved(A.rowFade, A.hover);
}
static void svcRebuild(bool force) {
    bool dynamic = A.colFilter.on(SC_STATE) || A.colFilter.on(SC_START);
    partRebuild(A.svcs, A.svcByName, &Svc::name, SvcRows{ A.svcs }, dynamic, A.svcStale, force,
                [](int curRow) { svcViewRebuild(curRow, true); });
}

// Le righe di un'azione, il solo punto che le decide: quelle scelte che si vedono; senza selezione quella del
// cursore, solo se l'ha scelta l'utente (A.pick). Una riga dove il cursore è arrivato da solo non si tocca.
// alive: senza quelle sparite (processi, servizi, App di avvio)
template <class Row> static std::vector<uint32_t> partSelRows(const std::vector<Row>& rows, bool alive) {
    std::vector<uint32_t> t;
    tableSelEach(A, [&](uint32_t r) { if (!alive || !rows[r].gone) t.push_back(r); });
    if (t.empty() && A.sel >= 0 && A.sel < (int)A.view.size() && (int)A.view[(size_t)A.sel] == A.pick) {
        uint32_t r = A.view[(size_t)A.sel];
        if (!alive || !rows[r].gone) t.push_back(r);
    }
    return t;
}
// Il cursore è su una riga che nessuno ha scelto, e non c'è selezione
static bool partCursorUnchosen() {
    return tableSelCount(A) == 0 && A.sel >= 0 && A.sel < (int)A.view.size() && (int)A.view[(size_t)A.sel] != A.pick;
}
// Un'azione chiesta senza righe dice perché: la riga non è scelta, o quelle scelte non ci sono più (restano in
// grigio finché l'ordine è fermo)
static void partNoRows() {
    if (partCursorUnchosen()) notice(L"Scegli prima la riga: clic o frecce", false);
    else if (A.sel >= 0 && A.sel < (int)A.view.size())
        notice(tableSelCount(A) > 1 ? L"Le righe scelte non ci sono più" : L"La riga scelta non c'è più", false);
}
// Fra le righe di un'azione quella che la guida (l'interruttore, la spunta, l'icona rovesciata, il percorso):
// quella del cursore se c'è, se no la prima
static uint32_t partRef(const std::vector<uint32_t>& rows) {
    if (A.sel >= 0 && A.sel < (int)A.view.size() && std::find(rows.begin(), rows.end(), A.view[(size_t)A.sel]) != rows.end())
        return A.view[(size_t)A.sel];
    return rows.front();
}

// Le righe come testo (Ctrl+C): il nome e le colonne scelte, anche quelle nascoste per lo spazio (ciò che si
// copia non dipende dalla larghezza della finestra), nell'ordine dello schermo, separate da
// tabulazioni (un foglio di calcolo le mette in colonne), una riga per riga della tabella. cell(r, c, s)
// aggiunge a s il testo della colonna c della riga r (c < 0: il nome)
template <class Order, class Cell> static void partCopy(const std::vector<uint32_t>& rows, const Order& order, Cell cell) {
    std::wstring s;
    int n = 0;
    for (uint32_t r : rows) {
        cell(r, -1, s);
        for (int c : order) {
            if (!(A.colOn >> c & 1)) continue;
            s += L'\t';
            cell(r, c, s);
        }
        s += L"\r\n";
        n++;
    }
    if (!n) { partNoRows(); return; }
    clipSetText(new ClipSet{ A.hwnd, std::move(s), n == 1 ? L"Riga copiata" : L"Righe copiate", L"Impossibile copiare le righe" });
}

// --- la lettura presa dal thread dell'interfaccia --------------------------------------------------------
// Un servizio su cui un'azione è in corso: la riga dice "Avvio…" o "Arresto…" finché la lettura non dà lo
// stato a cui l'azione porta, o finché SVC_HOLD non è passato dalla fine del thread. Riavvia dice
// "Arresto…" finché il servizio non è fermo, poi "Avvio…"
static void svcActHold(Svc& v, double now) {
    if (!v.act) return;
    uint8_t s = v.state;
    bool reached = v.act == SVA_STOP ? s == SS_STOP : s == SS_RUN;
    if (!v.actBusy && (reached || now > v.actUntil)) { v.act = SVA_NONE; return; }
    if (v.act == SVA_START) v.state = SS_STARTING;
    else if (v.act == SVA_STOP) v.state = SS_STOPPING;
    else v.state = s == SS_STOP || s == SS_STARTING || (s == SS_RUN && !v.actBusy) ? SS_STARTING : SS_STOPPING;
}

// L'avviso dell'errore dei servizi, una volta per errore e solo con la parte che si vede: lo stesso errore ogni
// secondo non dice niente di nuovo, e uno arrivato con un'altra parte si dice quando si apre Servizi (partShow)
static void svcErrSay() {
    if (!A.svcErr || A.svcErrSaid || A.part != PART_SVC) return;
    A.svcErrSaid = true;
    notice(L"Servizi non letti (errore " + std::to_wstring(A.svcErrCode) + L")", false);
}

static void onSvcs(SvcSnap* raw) {
    std::unique_ptr<SvcSnap> s(raw);
    if (s->gen <= A.svcGen) return;
    A.svcGen = s->gen;
    if (!s->ok) {
        if (!A.svcErr || A.svcErrCode != (DWORD)s->err) { // un errore nuovo si dice di nuovo
            hitchLog("lettura dei servizi: errore", (unsigned)s->err, s->readMs);
            A.svcErrSaid = false;
        }
        A.svcErr = true;
        A.svcErrCode = (DWORD)s->err;
        svcErrSay();
        return;
    }
    A.svcErr = A.svcErrSaid = false;
    double t0 = nowMs();
    bool first = !A.svcLoaded;
    for (Svc& v : A.svcs) v.seen = false;
    int live = 0;
    for (SvcInfo& i : s->rows) {
        auto it = A.svcByName.find(i.name);
        uint32_t row;
        if (it == A.svcByName.end()) {
            row = (uint32_t)A.svcs.size();
            A.svcs.emplace_back();
            Svc& v = A.svcs.back();
            v.name = i.name;
            v.lower = v.name;
            if (!v.lower.empty()) CharLowerBuffW(&v.lower[0], (DWORD)v.lower.size());
            v.bornAt = first ? 0 : t0;
            A.svcByName.emplace(i.name, row);
        } else {
            row = it->second;
        }
        Svc& v = A.svcs[row];
        if (v.disp != i.disp) {
            v.disp = std::move(i.disp);
            if (v.disp.empty()) v.disp = v.name;
            v.dispLower = v.disp;
            if (!v.dispLower.empty()) CharLowerBuffW(&v.dispLower[0], (DWORD)v.dispLower.size());
        }
        v.state = i.state;
        svcActHold(v, t0);
        if (v.pid != i.pid) {
            v.pid = i.pid;
            v.pidGen = s->gen;
            _snwprintf(v.pidText, 11, L"%lu", (unsigned long)i.pid);
        }
        if (i.cfg) {
            if (!i.noDelay || v.start != SV_DELAYED) v.start = i.start;
            if (!i.noDesc) v.desc = std::move(i.desc);
            v.account = std::move(i.account);
            v.path = std::move(i.path);
        }
        v.gone = false;
        v.seen = true;
        if (v.state == SS_RUN) live++;
    }
    for (Svc& v : A.svcs) if (!v.seen) v.gone = true;
    A.svcLive = live;
    A.svcLoaded = true;
    A.svcMs = s->readMs;
    A.svcMax = std::max(A.svcMax, A.svcMs);
    A.svcCfgMs = s->cfgMs;
    A.svcCfgMax = std::max(A.svcCfgMax, A.svcCfgMs);
    // La selezione segue il numero delle righe (un servizio nuovo, o la prima lettura con la parte già aperta:
    // --parte=servizi); se la tabella non si vede è quella salvata, e la vista si rifà tornando
    partSt(PART_SVC).selFlags.resize(A.svcs.size(), 0);
    if (A.part == PART_SVC) svcRebuild(first);
    else A.svcStale = true;
    A.svcMergeMs = nowMs() - t0;
    A.svcMergeMax = std::max(A.svcMergeMax, A.svcMergeMs);
    if (A.svcMs > ui::LOG_SVC) hitchLog("lettura servizi lenta", (unsigned)s->rows.size(), A.svcMs);
    if (A.svcMergeMs > ui::LOG_MERGE) hitchLog("servizi presi lenti", (unsigned)s->rows.size(), A.svcMergeMs);
    UI.dirty = true;
}

// --- il disegno di una riga --------------------------------------------------------------------------------
// Il PID della riga vi della vista è sotto il punto x? Il collegamento è il testo, come nel pannello di
// dettaglio; un servizio fermo (PID vuoto) o che non c'è più non ne ha
static bool svcPidAt(int vi, int x) {
    if (A.part != PART_SVC || vi < 0 || vi >= (int)A.view.size() || A.colWd[SC_PID] <= 0) return false;
    const Svc& v = A.svcs[A.view[(size_t)vi]];
    if (!v.pid || v.gone) return false;
    float x0 = tableColStart(kSvcCols, A, SC_PID, UI.padX), x1 = tableColEnd(kSvcCols, A, SC_PID, UI.padX);
    float w = (float)textWidth(v.pidText, (int)wcslen(v.pidText));
    return (float)x >= std::max(x0, x1 - w) && (float)x < x1;
}

// Al posto dell'icona dell'exe l'ingranaggio del font di icone, come i servizi nel task manager di Windows: il
// nome sta dove sta quello dei processi, allineato all'intestazione, ai gruppi e al filtro
static void drawSvcRow(const Svc& v, uint32_t row, float y, float textOff, float k) {
    uint32_t dimC = v.gone ? C_FAINT : tableIsSel(A, row) ? C_DIM_SEL : C_DIM;
    drawUiIcon(A.iconX, y, (float)I.size, UI.rowH, IC_SETTINGS, fadeA(dimC, k));
    drawText(A.nameX, y + textOff, v.disp, fadeA(v.gone ? C_FAINT : C_TEXT, k), A.nameEnd);
    wchar_t buf[32];
    for (int c : kSvcColOrder) {
        if (A.colWd[c] <= 0) continue;
        int n;
        const wchar_t* s = svcText(v, c, buf, n);
        if (!n) continue;
        float x0 = tableColStart(kSvcCols, A, c, UI.padX), x1 = tableColEnd(kSvcCols, A, c, UI.padX);
        // il PID è un collegamento al suo processo (DESIGN §7), come quelli del pannello di dettaglio:
        // C_ACCENT, e col mouse sopra C_TEXT sottolineato. Deciso qui, dalla riga sotto il mouse di
        // questo frame (la rotellina la cambia prima di svcPidHover), e mai sotto un menu aperto
        bool link = c == SC_PID && !v.gone;
        bool hot = link && !UI.menu.open && A.hover >= 0 && A.hover < (int)A.view.size() && A.view[(size_t)A.hover] == row &&
                   svcPidAt(A.hover, A.mx);
        uint32_t tc = hot ? C_TEXT : link ? C_ACCENT : dimC;
        if (kSvcCols[c].right) drawTextRight(x0, x1, y + textOff, s, n, fadeA(tc, k));
        else drawText(x0, y + textOff, s, n, fadeA(tc, k), x1);
        if (hot) {
            float w = std::min((float)textWidth(s, n), x1 - x0);
            rect(x1 - w, y + textOff + (float)F.lineH, w, 1, fadeA(C_TEXT, k));
        }
    }
}

// Il tooltip di una riga: il nome intero, il nome breve, la descrizione, l'account, il percorso
static bool svcTip(int row) {
    if (row < 0 || row >= (int)A.svcs.size()) return false;
    const Svc& v = A.svcs[(size_t)row];
    T.rows.clear();
    T.title = v.disp;
    tipRow(L"Nome breve", v.name);
    if (!v.desc.empty()) tipRow(L"Descrizione", v.desc.size() > ui::TIP_CMD_MAX ? v.desc.substr(0, ui::TIP_CMD_MAX) + L"…" : v.desc);
    if (!v.account.empty()) tipRow(L"Account", v.account);
    if (!v.path.empty()) tipRow(L"Percorso", v.path.size() > ui::TIP_CMD_MAX ? v.path.substr(0, ui::TIP_CMD_MAX) + L"…" : v.path);
    return true;
}

// --- il cambio di parte ----------------------------------------------------------------------------------
// Le tabelle della finestra: quella della parte che si vede sta nelle basi di A, le altre in A.parts
static TableState& partSt(int p) { return p == A.part ? static_cast<TableState&>(A) : A.parts[p].st; }
static TableWin& partWin(int p) { return p == A.part ? static_cast<TableWin&>(A) : A.parts[p].win; }

static void partSwap(PartTable& t) {
    std::swap(static_cast<TableState&>(A), t.st);
    std::swap(static_cast<TableLayout&>(A), t.lay);
    std::swap(static_cast<TableLines&>(A), t.lines);
    std::swap(static_cast<TableFilterBar&>(A), t.fb);
    std::swap(static_cast<TableWin&>(A), t.win);
    std::swap(static_cast<PartPick&>(A), t.pick);
}

// Mostra la parte p (un clic sulla sua voce della barra laterale): la tabella di adesso va al suo posto in
// A.parts, quella di p nelle basi di A. Come uscire dalla tabella: la vista di p si rifà, riordinata
static void partShow(int p) {
    if (p == A.part || p < 0 || p >= PART_COUNT) return;
    actCancel();
    tipHide();
    tableFilterBlur(A); // la casella è del filtro della parte che si lascia: un Ctrl+V in ritardo non va all'altra
    partSwap(A.parts[A.part]);
    partSwap(A.parts[p]);
    A.part = p;
    A.hover = -1;
    A.groupHover = -1;
    A.colHover = -1;
    A.detLinks.clear();
    A.detLinkHover = -1;
    A.svcPidHover = false;
    A.perf.hoverId = A.perf.hoverAge = -1;
    A.perf.titleHover = false;
    A.perf.flashWait = A.perf.flash.prev = -1; // un lampeggio in attesa o a metà non riprende tornando
    A.perf.flash.pa = 0;
    if (p == PART_PERF) perfWant(); // la prima apertura: il thread legge anche CPU per processore e GPU
    svcShown(p == PART_SVC);
    // Lo scorrimento torna com'era, anche col cursore fuori vista: layout e la vista rifatta possono stringerlo su
    // righe che non ci sono ancora
    const float scroll = A.scrollTarget;
    layout();
    if (p == PART_PROCS) {
        A.selFlags.resize(A.procs.size(), 0);
        if (A.procsStale) { A.procsStale = false; procsRebuild(true); }
    } else if (p == PART_SVC) {
        A.selFlags.resize(A.svcs.size(), 0);
        if (A.svcLoaded) svcRebuild(true);
        svcErrSay();
    } else if (p == PART_RUN) {
        A.selFlags.resize(A.runs.size(), 0);
        runRebuild(true); // anche a prima lettura non finita: una parte può essere già arrivata
        runErrSay();
        // A ogni apertura: le voci cambiano quando si installa qualcosa, e nessuno lo dice. Non prima del primo
        // frame (riaperto con --parte=avvio): la lettura carica shell32, e la chiede main.cpp dopo
        // Una lettura già in corso è di adesso (quella dopo il primo frame): non se ne accoda un'altra
        if (UI.firstFrameDone && !A.runBusy) runAsk();
    }
    A.scrollY = A.scrollTarget = scroll;
    tableClampScroll(A, A);
    mouseAtCursor();
    UI.dirty = true;
}

// --- Avvia, Ferma, Riavvia (DESIGN §7) ---------------------------------------------------------------------
// Su un thread: Riavvia aspetta che il servizio sia fermo (fino a SVC_STOP_WAIT) e un servizio lento a
// rispondere terrebbe fermo il thread dell'interfaccia. Il thread riceve i nomi (mai A.svcs) e dà l'esito di
// ognuno. Il tipo di avvio non si cambia (DESIGN §7)
struct SvcAct { HWND hwnd; int verb; std::vector<std::wstring> names; };
struct SvcDone {
    int verb = SVA_NONE;
    std::vector<std::wstring> names;
    std::vector<DWORD> errs; // per nome, 0: riuscito
    double ms = 0;
};
ZF_WORK(WM_APP_SVCDONE, SvcDone)

// Ferma il servizio aperto in h; wait: aspetta che sia fermo (Riavvia). Uno già fermo va bene
static DWORD svcStopOne(SC_HANDLE h, bool wait) {
    SERVICE_STATUS st = {};
    if (!ControlService(h, SERVICE_CONTROL_STOP, &st)) {
        DWORD e = GetLastError();
        if (e != ERROR_SERVICE_NOT_ACTIVE) return e;
    }
    if (!wait) return 0;
    double t0 = nowMs();
    for (;;) {
        SERVICE_STATUS_PROCESS sp = {};
        DWORD n = 0;
        if (!QueryServiceStatusEx(h, SC_STATUS_PROCESS_INFO, (BYTE*)&sp, sizeof(sp), &n)) return GetLastError();
        if (sp.dwCurrentState == SERVICE_STOPPED) return 0;
        if (nowMs() - t0 > ui::SVC_STOP_WAIT) return ERROR_SERVICE_REQUEST_TIMEOUT;
        Sleep(ui::SVC_POLL);
    }
}

static void svcActRun(std::unique_ptr<SvcAct> r) {
    std::unique_ptr<SvcDone> d(new SvcDone);
    d->verb = r->verb;
    double t0 = nowMs();
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    DWORD scmErr = scm ? 0 : GetLastError();
    DWORD access = r->verb == SVA_START ? SERVICE_START : r->verb == SVA_STOP ? SERVICE_STOP : SERVICE_STOP | SERVICE_START | SERVICE_QUERY_STATUS;
#ifdef ZF_DEV
    access |= SERVICE_QUERY_CONFIG; // il blocco della build di prova chiede a Windows l'eseguibile sull'handle
#endif
    for (std::wstring& name : r->names) {
        DWORD e = scmErr;
        if (scm) {
            SC_HANDLE h = OpenServiceW(scm, name.c_str(), access);
            if (!h) {
                e = GetLastError();
            } else {
#ifdef ZF_DEV
                if (!devServiceOk(h, name)) e = ERROR_ACCESS_DENIED; // subito prima di ControlService e StartServiceW
#endif
                if (!e && r->verb != SVA_START) e = svcStopOne(h, r->verb == SVA_RESTART);
                if (!e && r->verb != SVA_STOP && !StartServiceW(h, 0, nullptr)) {
                    e = GetLastError();
                    if (e == ERROR_SERVICE_ALREADY_RUNNING) e = 0; // partito da solo nel frattempo: lo stato chiesto c'è
                }
                CloseServiceHandle(h);
            }
        }
        d->names.push_back(std::move(name));
        d->errs.push_back(e);
    }
    if (scm) CloseServiceHandle(scm);
    d->ms = nowMs() - t0;
    HWND h = r->hwnd;
    workPost<WM_APP_SVCDONE>(h, d.release());
}

static std::vector<uint32_t> svcRows(bool alive) { return partSelRows(A.svcs, alive); }

// L'azione cambia qualcosa su v? Avvia un servizio fermo; Ferma e Riavvia uno avviato (anche in pausa). Non
// uno su cui un'altra azione è in corso
static bool svcActChanges(const Svc& v, int verb) {
    if (v.act || v.gone) return false;
    if (verb == SVA_START) return v.state == SS_STOP;
    return v.state == SS_RUN || v.state == SS_PAUSED;
}

// Il comando, sulle righe scelte che cambiano (le altre restano com'erano). Senza diritti Windows rifiuta
// quasi tutti i servizi: l'avviso dice come averli e la riga non mostra un cambio che non avverrà
static void svcAct(int verb) {
    std::vector<uint32_t> rows = svcRows(true);
    if (rows.empty()) { partNoRows(); return; }
#ifdef ZF_DEV
    // Tutto o niente, sulla configurazione già letta (il thread dell'interfaccia non chiede a Windows); il
    // controllo sull'handle lo rifà il thread (svcActRun) prima di agire
    for (uint32_t row : rows)
        if (!devServiceName(A.svcs[row].name) || !devServicePath(A.svcs[row].path.c_str())) { devRefuse(kDevRefusedSvc); return; }
#endif
    // Lo scudo come icona dell'avviso (drawNotice): il carattere 🛡 nel font del testo esce come un quadratino
    if (!A.elevated) { notice(L"Servizi: servono i diritti di amministratore", false, IC_SHIELD); return; }
    std::unique_ptr<SvcAct> r(new SvcAct{ A.hwnd, verb, {} });
    for (uint32_t row : rows) if (svcActChanges(A.svcs[row], verb)) r->names.push_back(A.svcs[row].name);
    if (r->names.empty()) {
        bool busy = false, moving = false; // in avvio o arresto (anche non chiesto da [z]t): né già avviato né già fermo
        for (uint32_t row : rows) {
            busy = busy || A.svcs[row].act;
            moving = moving || A.svcs[row].state == SS_STARTING || A.svcs[row].state == SS_STOPPING;
        }
        bool one = rows.size() == 1;
        notice(busy ? L"Un'azione è già in corso" : moving ? L"È in corso un avvio o un arresto" : verb == SVA_START ? (one ? L"Già avviato" : L"Già avviati") : (one ? L"Già fermo" : L"Già fermi"), true);
        return;
    }
    if (!workStart<svcActRun>(r)) { workStartFailed(L"Impossibile avviare l'azione"); return; }
    double now = nowMs();
    for (uint32_t row : rows) {
        Svc& v = A.svcs[row];
        if (!svcActChanges(v, verb)) continue;
        v.actFrom = v.state;
        v.act = (uint8_t)verb;
        v.actBusy = true;
        svcActHold(v, now); // "Avvio…" o "Arresto…" subito
    }
    UI.dirty = true;
}

static const wchar_t* const kSvcDone1[4] = { L"", L" avviato", L" fermato", L" riavviato" };
static const wchar_t* const kSvcDoneN[4] = { L"", L" servizi avviati", L" servizi fermati", L" servizi riavviati" };
static const wchar_t* const kSvcFail1[4] = { L"", L" non avviato", L" non fermato", L" non riavviato" };
static const wchar_t* const kSvcFailN[4] = { L"", L" servizi non avviati", L" servizi non fermati", L" servizi non riavviati" };

// Perché un servizio non ha cambiato stato, in parole (DESIGN §7: chi non si ferma lo dice l'avviso)
static std::wstring svcErrText(const std::wstring& who, int verb, DWORD e) {
    switch (e) {
    case ERROR_ACCESS_DENIED: return L"Accesso negato a " + who;
    case ERROR_DEPENDENT_SERVICES_RUNNING: return who + L" non si ferma: altri servizi avviati dipendono da lui";
    case ERROR_INVALID_SERVICE_CONTROL: return who + L" non accetta l'arresto";
    case ERROR_SERVICE_CANNOT_ACCEPT_CTRL: return who + L" adesso non accetta comandi";
    case ERROR_SERVICE_DISABLED: return who + L" è disabilitato: non si avvia";
    case ERROR_SERVICE_DEPENDENCY_FAIL: case ERROR_SERVICE_DEPENDENCY_DELETED: return who + L" non si avvia: un servizio da cui dipende non parte";
    case ERROR_SERVICE_REQUEST_TIMEOUT: return who + L" non ha risposto in tempo";
    case ERROR_SERVICE_DOES_NOT_EXIST: return who + L" non c'è più";
    }
    return who + kSvcFail1[verb] + L" (errore " + std::to_wstring(e) + L")";
}

// L'esito dal thread: chi non è riuscito torna com'era subito, chi è riuscito aspetta la lettura (SVC_HOLD),
// che si chiede adesso invece che al giro dopo
static void onSvcDone(SvcDone* raw) {
    std::unique_ptr<SvcDone> d(raw);
    double now = nowMs();
    int ok = 0, fail = 0;
    std::wstring okName, failText;
    for (size_t i = 0; i < d->names.size(); i++) {
        auto it = A.svcByName.find(d->names[i]);
        Svc* v = it != A.svcByName.end() ? &A.svcs[it->second] : nullptr;
        const std::wstring& who = v ? v->disp : d->names[i];
        DWORD e = d->errs[i];
        if (v) {
            v->actBusy = false;
            v->actUntil = now + ui::SVC_HOLD;
            if (e) { v->act = SVA_NONE; v->state = v->actFrom; }
        }
        if (!e) { if (!ok++) okName = who; }
        else if (!fail++) failText = svcErrText(who, d->verb, e);
    }
    A.svcActMs = d->ms;
    A.svcActMax = std::max(A.svcActMax, d->ms);
    if (d->ms > ui::LOG_SVC_ACT) hitchLog("azione sui servizi lenta (thread)", (unsigned)d->names.size(), d->ms);
    if (fail) notice(fail == 1 ? failText : std::to_wstring(fail) + kSvcFailN[d->verb] + L" (" + failText + L")", false);
    else if (ok) notice(ok == 1 ? okName + kSvcDone1[d->verb] : std::to_wstring(ok) + kSvcDoneN[d->verb], true);
    if (A.svcReader) SetEvent(A.svcReader->wake);
    UI.dirty = true;
}

// --- copia, vai al processo ------------------------------------------------------------------------------
static void svcCopy() {
    wchar_t buf[32];
    partCopy(svcRows(false), kSvcColOrder, [&](uint32_t r, int c, std::wstring& s) {
        const Svc& v = A.svcs[r];
        if (c < 0) { s += v.disp; return; }
        if (const std::wstring* t = svcString(v, c)) { s += *t; return; } // un testo si copia intero, non come si disegna
        int len;
        const wchar_t* x = svcText(v, c, buf, len);
        if (len) s.append(x, (size_t)len);
    });
}

// Il cursore alla riga di un processo, con Processi in vista; se non si vede l'avviso dice perché. Il solo punto
// che ci porta: "Vai al processo" e i collegamenti del pannello di dettaglio
static void procGoto(uint32_t row) {
    int vi = tableViewIndexOf(A, (int)row);
    if (vi >= 0) { cursorTo(vi, false); return; }
    const std::wstring& name = A.procs[row].name;
    // groupRows è la vista prima dei gruppi: chi c'è e non si vede sta in un gruppo chiuso
    if (std::find(A.order.begin(), A.order.end(), row) == A.order.end()) notice(name + L" non è ancora nell'elenco", false);
    else if (A.groupCol >= 0 && std::find(A.groupRows.begin(), A.groupRows.end(), row) != A.groupRows.end()) notice(L"Un gruppo chiuso nasconde " + name, false);
    else notice(L"Il filtro nasconde " + name, false);
}

// "Vai al processo" (menu, doppio clic sulla cella PID): Processi, con il cursore sul processo che ospita il
// servizio del cursore
static void svcGotoProc() {
    if (A.part != PART_SVC) return;
    std::vector<uint32_t> rows = svcRows(true);
    if (rows.empty()) { partNoRows(); return; }
    const Svc& v = A.svcs[partRef(rows)];
    if (!v.pid) { notice(v.disp + L" è fermo: non ha un processo", false); return; }
    DWORD pid = v.pid;
    const bool unread = !A.loaded || A.gen < v.pidGen; // le due letture si contano insieme (workGen)
    partShow(PART_PROCS);
    for (uint32_t r = 0; r < (uint32_t)A.procs.size(); r++)
        if (A.procs[r].pid == pid && !A.procs[r].gone) { procGoto(r); return; }
    notice(L"Il processo " + std::to_wstring(pid) + (unread ? L" non è ancora nell'elenco" : L" non c'è più"), false);
}
