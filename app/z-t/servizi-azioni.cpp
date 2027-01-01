// [z]t — Avvia, Ferma e Riavvia sui servizi (DESIGN §7): il thread che li porta allo stato chiesto, l'avviso con
// l'esito, e la finestra chiusa che aspetta la fine.

// --- il thread ----------------------------------------------------------------------------------------------
// Un'azione su un servizio è finita quando Windows dice lo stato chiesto. Se non ci arriva, l'avviso dice in che
// stato è rimasto e perché. Riavvia non ferma ciò che sa di non poter riavviare, e ciò che ha fermato lo riavvia o
// lo dice. Tutto su un thread, che riceve i nomi (mai A.svcs) e guarda i servizi insieme ogni SVC_POLL: uno lento
// ferma solo chi dipende da lui. Il tipo di avvio non si cambia (DESIGN §7)
struct SvcAct { HWND hwnd; int verb; std::vector<std::wstring> names; };

// Com'è finita per un servizio
enum {
    SO_OK,         // lo stato chiesto c'è
    SO_ERR,        // non riuscita, e il servizio è com'era: err dice perché
    SO_LEFT,       // Riavvia l'ha fermato e Windows non l'ha riavviato: err dice perché
    SO_FELL,       // avviato, e subito dopo si è fermato: err è il suo codice di uscita
    SO_BACK,       // fermato, e ripartito da solo prima che lo si vedesse fermo
    SO_STOPPING,   // oltre il tempo: si sta ancora fermando
    SO_NOTSTOPPED, // oltre il tempo: ha accettato l'arresto ma è ancora avviato
    SO_STARTING,   // oltre il tempo: è ancora in avvio
    SO_PAUSED      // è in pausa: Avvia non vale
};
struct SvcRes {
    std::wstring name;
    uint8_t out = SO_OK;
    DWORD err = 0;
    bool seen = false;         // state è quello letto dal thread; se no la riga torna allo stato di prima
    uint8_t state = SS_STOP;
};
// Che cosa dice il thread: questi servizi ora si avviano (Riavvia, a servizio fermo); hanno finito; ci mettono
// molto a fermarsi e si aspetta ancora (Riavvia); l'azione è finita, con l'esito di tutti
enum { SVD_UP, SVD_ROW, SVD_SLOW, SVD_END };
struct SvcDone {
    int verb = SVA_NONE, what = SVD_END;
    std::vector<SvcRes> rows;
    double ms = 0;
};
ZF_WORK(WM_APP_SVCDONE, SvcDone)

// La finestra è chiusa e aspetta (closeWaitStart): un riavvio non ancora cominciato non ferma più niente
static volatile LONG g_svcClosing = 0;

// I tempi massimi di theme.h. Nella build di prova ZF_FRETTA=<n> li divide, per provarli senza aspettare minuti
static double svcLimit(int ms) {
#ifdef ZF_DEV
    static const int fast = [] {
        wchar_t b[16];
        return GetEnvironmentVariableW(L"ZF_FRETTA", b, 16) ? std::max(1, _wtoi(b)) : 1;
    }();
    return (double)ms / fast;
#else
    return ms;
#endif
}

// A che punto è un servizio. Le due attese: di poterlo fermare (chi dipende da lui, tra gli scelti, è fermo) e di
// poterlo avviare (ciò da cui dipende, tra gli scelti, è avviato)
enum { SP_STOP_WAIT, SP_STOPPING, SP_START_WAIT, SP_STARTING, SP_SETTLE, SP_END };
struct SvcJob {
    SvcRes res;
    SC_HANDLE h = nullptr;     // lo stesso dall'inizio alla fine: un servizio tolto e ricreato non è lui
    int phase = SP_END;
    std::vector<size_t> over, under; // tra gli scelti: chi dipende da lui, e da chi dipende
    DWORD state = 0, check = 0, pid = 0; // l'ultimo stato letto; pid: il processo a cui si è chiesto l'arresto
    double from = -1, since = 0; // da quando è in questa fase, e dall'ultimo progresso (stato o checkpoint)
    bool slow = false;         // il ritardo è già stato detto
    bool force = false;        // non aspetta gli altri (dipendenze in cerchio)
};

// Windows sta eliminando il servizio (DeleteService: sparisce quando è fermo e nessuno lo tiene aperto)? Avviarlo dà
// l'errore di un Disabilitato: lo distingue solo DeleteFlag nella sua chiave del registro, che non è un contratto
// documentato. Se un giorno non ci fosse più, l'avviso tornerebbe a dire "è disabilitato"
static bool svcDeleting(const std::wstring& name) {
    DWORD v = 0, n = sizeof(v);
    return !RegGetValueW(HKEY_LOCAL_MACHINE, (L"SYSTEM\\CurrentControlSet\\Services\\" + name).c_str(), L"DeleteFlag", RRF_RT_REG_DWORD, nullptr, &v, &n) && v;
}

// Windows lo avvierebbe? Riavvia lo chiede subito prima di fermarlo: la configurazione della tabella può essere vecchia
static DWORD svcStartable(SC_HANDLE h, const std::wstring& name) {
    if (svcDeleting(name)) return ERROR_SERVICE_MARKED_FOR_DELETE;
    std::vector<BYTE> b(8 << 10); // il massimo che Windows dà
    DWORD need = 0;
    if (!QueryServiceConfigW(h, (QUERY_SERVICE_CONFIGW*)b.data(), (DWORD)b.size(), &need)) return GetLastError();
    return ((const QUERY_SERVICE_CONFIGW*)b.data())->dwStartType == SERVICE_DISABLED ? ERROR_SERVICE_DISABLED : 0;
}

struct SvcRun {
    HWND hwnd = nullptr;
    int verb = SVA_NONE;
    std::vector<SvcJob> jobs;
    std::vector<SvcRes> slow;
    double clock = 0;          // il tempo delle attese: una chiamata che blocca (fino a 30 s) vi conta poco, perché
                               // il ritardo non è di chi aspettava il suo turno

    void post(int what, std::vector<SvcRes> rows, double ms = 0) {
        std::unique_ptr<SvcDone> d(new SvcDone);
        d->verb = verb;
        d->what = what;
        d->rows = std::move(rows);
        d->ms = ms;
        workPost<WM_APP_SVCDONE>(hwnd, d.release());
    }
    void phase(SvcJob& j, int p) { j.phase = p; j.from = j.since = clock; }
    void end(SvcJob& j, int out, DWORD err = 0) {
        j.phase = SP_END;
        // Lo dice StartServiceW. Prima di chiudere l'handle, che può farlo sparire con la sua chiave. Il codice di chi è caduto (SO_FELL) è suo
        if ((out == SO_ERR || out == SO_LEFT) && err == ERROR_SERVICE_DISABLED && svcDeleting(j.res.name)) err = ERROR_SERVICE_MARKED_FOR_DELETE;
        j.res.out = (uint8_t)out;
        j.res.err = err;
        j.res.seen = j.state != 0;
        j.res.state = svcState(j.state);
        if (j.h) CloseServiceHandle(j.h);
        j.h = nullptr;
        post(SVD_ROW, { j.res });
    }
    bool open(SC_HANDLE scm, SvcJob& j) {
        DWORD access = SERVICE_QUERY_STATUS;
        if (verb != SVA_STOP) access |= SERVICE_START;
        if (verb != SVA_START) access |= SERVICE_STOP;
        if (verb == SVA_RESTART) access |= SERVICE_QUERY_CONFIG;
#ifdef ZF_DEV
        access |= SERVICE_QUERY_CONFIG; // il blocco della build di prova chiede a Windows l'eseguibile sull'handle
#endif
        j.h = OpenServiceW(scm, j.res.name.c_str(), access | SERVICE_ENUMERATE_DEPENDENTS);
        if (!j.h && GetLastError() == ERROR_ACCESS_DENIED) j.h = OpenServiceW(scm, j.res.name.c_str(), access); // senza l'ordine
        return j.h != nullptr;
    }
    // Chi dipende da chi, tra gli scelti. EnumDependentServices dà anche chi dipende attraverso un altro
    void links() {
        std::unordered_map<std::wstring, size_t> at;
        for (size_t i = 0; i < jobs.size(); i++) at[jobs[i].res.name] = i;
        std::vector<BYTE> b(16 << 10);
        for (size_t i = 0; i < jobs.size(); i++) {
            if (!jobs[i].h) continue;
            DWORD need = 0, n = 0;
            BOOL ok = EnumDependentServicesW(jobs[i].h, SERVICE_STATE_ALL, (ENUM_SERVICE_STATUSW*)b.data(), (DWORD)b.size(), &need, &n);
            if (!ok && GetLastError() == ERROR_MORE_DATA) {
                b.resize(b.size() + need); // need è quanto manca per gli altri, non il totale
                ok = EnumDependentServicesW(jobs[i].h, SERVICE_STATE_ALL, (ENUM_SERVICE_STATUSW*)b.data(), (DWORD)b.size(), &need, &n);
            }
            if (!ok) continue; // senza l'ordine: Windows rifiuta chi è fuori posto, e l'avviso lo dice
            const ENUM_SERVICE_STATUSW* e = (const ENUM_SERVICE_STATUSW*)b.data();
            for (DWORD k = 0; k < n; k++) {
                auto it = at.find(e[k].lpServiceName);
                if (it == at.end() || it->second == i) continue;
                jobs[i].over.push_back(it->second);
                jobs[it->second].under.push_back(i);
            }
        }
    }
    bool free(const SvcJob& j) const {
        if (j.force) return true;
        if (j.phase == SP_STOP_WAIT) {
            for (size_t k : j.over) if (jobs[k].phase < SP_START_WAIT) return false;
        } else {
            for (size_t k : j.under) if (jobs[k].phase < SP_SETTLE) return false;
        }
        return true;
    }
    void stopped(SvcJob& j) {
        if (verb == SVA_STOP) { end(j, SO_OK); return; }
        phase(j, SP_START_WAIT);
        post(SVD_UP, { j.res });
    }
    // Il passo di un servizio: guarda lo stato e, se tocca a lui, chiede il prossimo
    void step(SvcJob& j) {
        if (j.phase == SP_END) return;
        if (j.phase == SP_STOP_WAIT && verb == SVA_RESTART && InterlockedCompareExchange(&g_svcClosing, 0, 0)) { end(j, SO_ERR, ERROR_CANCELLED); return; }
        if ((j.phase == SP_STOP_WAIT || j.phase == SP_START_WAIT) && !free(j)) { j.from = -1; return; }
        if (j.from < 0) j.from = j.since = clock; // tocca a lui adesso: il suo tempo comincia qui
        SERVICE_STATUS_PROCESS s = {};
        DWORD n = 0;
        if (!QueryServiceStatusEx(j.h, SC_STATUS_PROCESS_INFO, (BYTE*)&s, sizeof(s), &n)) {
            const DWORD e = GetLastError();
            end(j, verb == SVA_RESTART && j.phase == SP_START_WAIT ? SO_LEFT : SO_ERR, e); // Riavvia l'aveva già visto fermo
            return;
        }
        if (s.dwCurrentState != j.state || s.dwCheckPoint != j.check) { j.state = s.dwCurrentState; j.check = s.dwCheckPoint; j.since = clock; }
        const double idle = clock - j.since;
        const bool most = clock - j.from > svcLimit(ui::SVC_MAX), late = most || idle > svcLimit(ui::SVC_SLOW);
        switch (j.phase) {
        case SP_STOP_WAIT: stopAsk(j, s, idle, late); break;
        case SP_STOPPING: stopWatch(j, s, idle, late, most); break;
        case SP_START_WAIT: startAsk(j, late); break;
        case SP_STARTING:
            if (j.state == SERVICE_RUNNING) phase(j, SP_SETTLE);
            else if (j.state == SERVICE_STOPPED) fell(j, s);
            else if (j.state == SERVICE_PAUSED) end(j, SO_PAUSED);
            else if (late) end(j, j.state == SERVICE_STOP_PENDING ? SO_STOPPING : SO_STARTING);
            break;
        case SP_SETTLE: // avviato: si guarda ancora un momento, perché chi parte male cade subito
            if (j.state == SERVICE_STOPPED) fell(j, s);
            else if (j.state == SERVICE_STOP_PENDING ? late : clock - j.from >= ui::SVC_SETTLE) end(j, j.state == SERVICE_STOP_PENDING ? SO_STOPPING : SO_OK);
            break;
        }
    }
    void fell(SvcJob& j, const SERVICE_STATUS_PROCESS& s) {
        end(j, SO_FELL, s.dwWin32ExitCode == ERROR_SERVICE_SPECIFIC_ERROR ? s.dwServiceSpecificExitCode : s.dwWin32ExitCode);
    }
    void stopAsk(SvcJob& j, const SERVICE_STATUS_PROCESS& s, double idle, bool late) {
        if (j.state == SERVICE_STOPPED) { stopped(j); return; }
        j.pid = s.dwProcessId;
        if (j.state == SERVICE_STOP_PENDING) { phase(j, SP_STOPPING); return; } // qualcuno l'ha già chiesto
        if (j.state != SERVICE_RUNNING && j.state != SERVICE_PAUSED) { // a metà di un passaggio: si aspetta che finisca
            if (late) j.state == SERVICE_PAUSE_PENDING ? end(j, SO_ERR, ERROR_SERVICE_CANNOT_ACCEPT_CTRL) : end(j, SO_STARTING);
            return;
        }
        DWORD e = verb == SVA_RESTART ? svcStartable(j.h, j.res.name) : 0;
#ifdef ZF_DEV
        if (!e && !devServiceOk(j.h, j.res.name)) e = ERROR_ACCESS_DENIED; // subito prima di ControlService e StartServiceW
#endif
        if (e) { end(j, SO_ERR, e); return; }
        SERVICE_STATUS st = {};
        e = ControlService(j.h, SERVICE_CONTROL_STOP, &st) ? 0 : GetLastError();
        if (!e || e == ERROR_SERVICE_REQUEST_TIMEOUT) { phase(j, SP_STOPPING); return; } // oltre il tempo di Windows la richiesta resta data
        // Cambiato fra lo stato letto e la richiesta: si riguarda
        if (e == ERROR_SERVICE_NOT_ACTIVE || (e == ERROR_SERVICE_CANNOT_ACCEPT_CTRL && idle < ui::SVC_SETTLE)) return;
        end(j, SO_ERR, e);
    }
    void stopWatch(SvcJob& j, const SERVICE_STATUS_PROCESS& s, double idle, bool late, bool most) {
        if (j.state == SERVICE_STOPPED) { stopped(j); return; }
        // Un altro processo: si è fermato ed è ripartito da solo fra due sguardi (un servizio che Windows riavvia)
        if (j.state == SERVICE_RUNNING && j.pid && s.dwProcessId && s.dwProcessId != j.pid) {
            if (verb == SVA_STOP) end(j, SO_BACK);
            else { phase(j, SP_SETTLE); post(SVD_UP, { j.res }); }
            return;
        }
        // Riavvia ha già chiesto l'arresto: aspetta molto più a lungo, perché arrendersi lascia il servizio fermo
        if (verb == SVA_RESTART ? most || idle > svcLimit(ui::SVC_GIVEUP) : late) {
            end(j, j.state == SERVICE_STOP_PENDING ? SO_STOPPING : SO_NOTSTOPPED);
        } else if (verb == SVA_RESTART && late && !j.slow) {
            j.slow = true;
            slow.push_back(j.res);
            slow.back().state = svcState(j.state);
        }
    }
    void startAsk(SvcJob& j, bool late) {
        switch (j.state) {
        case SERVICE_RUNNING: phase(j, SP_SETTLE); return;
        case SERVICE_START_PENDING: case SERVICE_CONTINUE_PENDING: phase(j, SP_STARTING); return;
        case SERVICE_PAUSED: end(j, SO_PAUSED); return;
        case SERVICE_STOPPED: break;
        default: if (late) end(j, j.state == SERVICE_STOP_PENDING ? SO_STOPPING : SO_PAUSED); return; // si aspetta la fine del passaggio
        }
        DWORD e = 0;
#ifdef ZF_DEV
        if (!devServiceOk(j.h, j.res.name)) e = ERROR_ACCESS_DENIED;
#endif
        if (!e && !StartServiceW(j.h, 0, nullptr)) e = GetLastError();
        if (!e || e == ERROR_SERVICE_ALREADY_RUNNING) { phase(j, SP_STARTING); return; } // partito da solo nel frattempo: va bene
        if (e == ERROR_SERVICE_DATABASE_LOCKED && !late) return; // Windows è occupato: si riprova
        end(j, verb == SVA_RESTART ? SO_LEFT : SO_ERR, e);
    }
    // Fino alla fine di tutti
    void run() {
        double last = nowMs();
        for (;;) {
            bool left = false, moved = false, able = false;
            for (SvcJob& j : jobs) {
                const int was = j.phase;
                step(j);
                moved = moved || j.phase != was;
            }
            for (const SvcJob& j : jobs) {
                if (j.phase == SP_END) continue;
                left = true;
                able = able || (j.phase != SP_STOP_WAIT && j.phase != SP_START_WAIT) || free(j);
            }
            if (!left) return;
            if (!slow.empty()) { post(SVD_SLOW, std::move(slow)); slow.clear(); }
            if (!able) { // si aspettano a vicenda: il primo va avanti, e se è fuori posto Windows lo rifiuta
                for (SvcJob& j : jobs) if (j.phase != SP_END) { j.force = true; break; }
                continue;
            }
            if (!moved) Sleep(ui::SVC_POLL);
            const double now = nowMs();
            clock += std::min(now - last, ui::SVC_POLL * 5.0);
            last = now;
        }
    }
};

static void svcActRun(std::unique_ptr<SvcAct> r) {
    double t0 = nowMs();
    SvcRun run;
    run.hwnd = r->hwnd;
    run.verb = r->verb;
    run.jobs.resize(r->names.size());
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
    DWORD scmErr = scm ? 0 : GetLastError();
    for (size_t i = 0; i < run.jobs.size(); i++) {
        SvcJob& j = run.jobs[i];
        j.res.name = std::move(r->names[i]);
        if (scm && run.open(scm, j)) j.phase = r->verb == SVA_START ? SP_START_WAIT : SP_STOP_WAIT;
        else run.end(j, SO_ERR, scm ? GetLastError() : scmErr);
    }
    if (run.jobs.size() > 1) run.links();
    run.run();
    if (scm) CloseServiceHandle(scm);
    std::vector<SvcRes> all;
    for (SvcJob& j : run.jobs) all.push_back(std::move(j.res));
    run.post(SVD_END, std::move(all), nowMs() - t0);
}

// --- il comando ---------------------------------------------------------------------------------------------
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
    // controllo sull'handle lo rifà il thread (SvcRun) prima di agire
    for (uint32_t row : rows)
        if (!devServiceName(A.svcs[row].name) || !devServicePath(A.svcs[row].path.c_str())) { devRefuse(kDevRefusedSvc); return; }
#endif
    bool rights = A.elevated;
#ifdef ZF_DEV
    rights = rights || !g_fakeFile.empty(); // quelli finti non li chiedono
#endif
    // Lo scudo come icona dell'avviso (drawNotice): il carattere 🛡 nel font del testo esce come un quadratino
    if (!rights) { notice(L"Servizi: servono i diritti di amministratore", false, IC_SHIELD); return; }
    std::unique_ptr<SvcAct> r(new SvcAct{ A.hwnd, verb, {} });
    for (uint32_t row : rows) if (svcActChanges(A.svcs[row], verb)) r->names.push_back(A.svcs[row].name);
    if (r->names.empty()) {
        bool busy = false, moving = false, paused = false; // in avvio o arresto (anche non chiesto da [z]t): né già avviato né già fermo
        for (uint32_t row : rows) {
            busy = busy || A.svcs[row].act;
            moving = moving || A.svcs[row].state == SS_STARTING || A.svcs[row].state == SS_STOPPING;
            paused = paused || A.svcs[row].state == SS_PAUSED;
        }
        bool one = rows.size() == 1;
        notice(busy ? L"Un'azione è già in corso" : moving ? L"È in corso un avvio o un arresto" : verb == SVA_START && paused ? L"In pausa: Riavvia lo fa ripartire"
               : verb == SVA_START ? (one ? L"Già avviato" : L"Già avviati") : (one ? L"Già fermo" : L"Già fermi"), true);
        return;
    }
    if (!workStart<svcActRun>(r)) { workStartFailed(L"Impossibile avviare l'azione"); return; }
    A.svcJobs++;
    double now = nowMs();
    for (uint32_t row : rows) {
        Svc& v = A.svcs[row];
        if (!svcActChanges(v, verb)) continue;
        v.actFrom = v.state;
        v.act = (uint8_t)verb;
        v.actBusy = true;
        v.actUp = false;
        svcActHold(v, now); // "Avvio…" o "Arresto…" subito
    }
    UI.dirty = true;
}

// --- l'esito, in un avviso ----------------------------------------------------------------------------------
static const wchar_t* const kSvcDone1[4] = { L"", L" avviato", L" fermato", L" riavviato" };
static const wchar_t* const kSvcDoneN[4] = { L"", L" servizi avviati", L" servizi fermati", L" servizi riavviati" };
static const wchar_t* const kSvcFail1[4] = { L"", L" non avviato", L" non fermato", L" non riavviato" };
static const wchar_t* const kSvcFailN[4] = { L"", L" servizi non avviati", L" servizi non fermati", L" servizi non riavviati" };

// Perché Windows non avvia un servizio, dopo i due punti
static std::wstring svcWhyNot(DWORD e) {
    switch (e) {
    case ERROR_ACCESS_DENIED: return L"accesso negato";
    case ERROR_SERVICE_DISABLED: return L"è disabilitato";
    case ERROR_SERVICE_MARKED_FOR_DELETE: return L"Windows lo sta eliminando";
    case ERROR_SERVICE_DEPENDENCY_FAIL: case ERROR_SERVICE_DEPENDENCY_DELETED: return L"un servizio da cui dipende non parte";
    case ERROR_SERVICE_LOGON_FAILED: return L"il suo account non riesce ad accedere";
    case ERROR_SERVICE_REQUEST_TIMEOUT: return L"non ha risposto in tempo";
    }
    return L"errore " + std::to_wstring(e);
}
// Com'è finita per un servizio, in parole (DESIGN §7)
static std::wstring svcResText(const std::wstring& who, int verb, const SvcRes& r) {
    switch (r.out) {
    case SO_LEFT: return who + L" è rimasto fermo: " + svcWhyNot(r.err);
    case SO_FELL: {
        const std::wstring code = r.err ? L" (errore " + std::to_wstring(r.err) + L")" : std::wstring();
        return who + (verb == SVA_RESTART ? L" è rimasto fermo: si è avviato e poi si è fermato" : L" si è avviato e poi si è fermato") + code;
    }
    case SO_BACK: return who + L" si è fermato ed è ripartito da solo";
    case SO_STOPPING: return who + (verb == SVA_STOP ? L" si sta ancora fermando" : L" si sta ancora fermando: quando è fermo va avviato a mano");
    case SO_NOTSTOPPED: return who + (verb == SVA_RESTART ? L" non si è fermato: se si ferma più tardi va avviato a mano" : L" non si è fermato");
    case SO_STARTING: return who + L" è ancora in avvio";
    case SO_PAUSED: return who + (verb == SVA_RESTART ? L" è rimasto in pausa" : L" è in pausa: Riavvia lo fa ripartire");
    }
    switch (r.err) {
    case ERROR_ACCESS_DENIED: return L"Accesso negato a " + who;
    case ERROR_DEPENDENT_SERVICES_RUNNING: return who + L" non si ferma: altri servizi avviati dipendono da lui";
    case ERROR_INVALID_SERVICE_CONTROL: return who + L" non accetta l'arresto";
    case ERROR_SERVICE_CANNOT_ACCEPT_CTRL: return who + L" adesso non accetta comandi";
    case ERROR_SERVICE_DISABLED: return who + (verb == SVA_RESTART ? L" non riavviato: è disabilitato, e una volta fermo non ripartirebbe" : L" è disabilitato: non si avvia");
    case ERROR_SERVICE_DOES_NOT_EXIST: return who + L" non c'è più";
    case ERROR_CANCELLED: return who + L" non riavviato: [z]t si stava chiudendo";
    case ERROR_SERVICE_MARKED_FOR_DELETE: case ERROR_SERVICE_DEPENDENCY_FAIL: case ERROR_SERVICE_DEPENDENCY_DELETED:
    case ERROR_SERVICE_LOGON_FAILED: case ERROR_SERVICE_REQUEST_TIMEOUT: return who + kSvcFail1[verb] + L": " + svcWhyNot(r.err);
    }
    return who + kSvcFail1[verb] + L" (errore " + std::to_wstring(r.err) + L")";
}

static Svc* svcNamed(const std::wstring& name) {
    auto it = A.svcByName.find(name);
    return it != A.svcByName.end() ? &A.svcs[it->second] : nullptr;
}
static std::wstring svcShown1(const std::wstring& name) { const Svc* v = svcNamed(name); return v ? v->disp : name; }

// Chi è riuscito, e ogni motivo di chi non lo è, contati (come actReport, azioni.cpp). fail: quanti no
static std::wstring svcReport(const SvcDone& d, int& fail) {
    struct Kind { const SvcRes* first; int n; };
    std::vector<Kind> kinds;
    int ok = 0;
    const SvcRes* okFirst = nullptr;
    for (const SvcRes& r : d.rows) {
        if (r.out == SO_OK) { if (!ok++) okFirst = &r; continue; }
        auto k = std::find_if(kinds.begin(), kinds.end(), [&](const Kind& x) { return x.first->out == r.out && x.first->err == r.err; });
        if (k == kinds.end()) kinds.push_back(Kind{ &r, 1 });
        else k->n++;
    }
    fail = (int)d.rows.size() - ok;
    std::wstring t;
    if (ok) t = ok == 1 ? svcShown1(okFirst->name) + kSvcDone1[d.verb] : std::to_wstring(ok) + kSvcDoneN[d.verb];
    for (const Kind& k : kinds) {
        if (!t.empty()) t += L" · ";
        const std::wstring one = svcResText(svcShown1(k.first->name), d.verb, *k.first);
        t += k.n == 1 ? one : std::to_wstring(k.n) + kSvcFailN[d.verb] + L" (" + one + L")";
    }
    return t;
}

// --- [z]t chiuso con un'azione in corso (DESIGN §7) ----------------------------------------------------------
// Uscire fra l'arresto e l'avvio lascerebbe il servizio fermo: la finestra sparisce e il processo esce quando
// l'azione è finita (closeIfIdle), al più dopo SVC_CLOSE_WAIT. Se non riesce lo dice un avviso a comparsa. Lo
// stesso modo serve allo scambio dell'exe di un aggiornamento (WM_CLOSE, input.cpp)
static void closeIfIdle() {
    if (!UI.closePending || (A.svcJobs && !A.svcLate) || updSwapRunning()) return;
    RemovePropW(UI.hwnd, kClosingProp); // Windows lo chiede prima di distruggerla
    DestroyWindow(UI.hwnd);
}
static void svcCloseTell(const std::wstring& text, int n) { // n: i servizi di cui parla
    hitchLogCount("chiuso con un'azione sui servizi non riuscita (servizi)", (unsigned)n, 0);
    PopupNoticeReq q;
    q.text = text;
    q.info = false;
    q.fontPx = F.px;
    q.face = F.face;
    q.animations = UI.animations;
    popupNoticeShow(std::move(q)); // wWinMain aspetta che sparisca
}
static void closeWaitStart() {
    UI.closePending = true;
    if (A.svcJobs) {
        SetPropW(UI.hwnd, kClosingProp, (HANDLE)1); // un altro [z]t la fa tornare (otherInstance, main.cpp)
        InterlockedExchange(&g_svcClosing, 1);
        SetTimer(UI.hwnd, TIMER_SVCCLOSE, (UINT)svcLimit(ui::SVC_CLOSE_WAIT), nullptr);
    }
    ShowWindow(UI.hwnd, SW_HIDE);
}
// La finestra torna a vedersi prima di essere uscita: non si chiude più. Se aspettava per riaprirsi aggiornata sì:
// si vede intanto, e si riapre a lavoro finito
static void closeWaitUndo() {
    if (!UI.closePending || UI.restartOnExit || !GetPropW(UI.hwnd, kClosingProp)) return;
    UI.closePending = A.svcLate = false;
    RemovePropW(UI.hwnd, kClosingProp);
    InterlockedExchange(&g_svcClosing, 0);
    KillTimer(UI.hwnd, TIMER_SVCCLOSE);
}
// TIMER_SVCCLOSE: l'azione non è finita in tempo
static void svcCloseExpired() {
    KillTimer(UI.hwnd, TIMER_SVCCLOSE);
    if (!UI.closePending || !A.svcJobs) return;
    std::wstring who;
    int n = 0;
    for (const Svc& v : A.svcs) if (v.actBusy && !n++) who = v.disp;
    // n è zero se la riga non c'è più (Windows sta eliminando il servizio)
    const std::wstring early = L"[z]t si è chiuso prima della fine dell'azione sui servizi";
    std::wstring t = !n ? early : early + L": controlla " + (n == 1 ? who : std::to_wstring(n) + L" servizi (" + who + L"…)");
    // Chi ha già finito male: l'avviso con l'esito di tutti non arriverà
    const int bad = (int)A.svcFails.size();
    if (bad) t += L" · " + A.svcFails.front().second;
    if (bad > 1) t += L" · e altri " + std::to_wstring(bad - 1) + L" non riusciti";
    svcCloseTell(t, n + bad);
    A.svcLate = true; // non A.svcJobs = 0: il thread manda ancora la sua fine
    closeIfIdle();
}

// Ciò che dice il thread. Una riga finita si libera subito, con lo stato letto dal thread; chi è riuscito aspetta
// la lettura (SVC_HOLD), che si chiede adesso invece che al giro dopo. L'esito di tutti è in un avviso solo
static void onSvcDone(SvcDone* raw) {
    std::unique_ptr<SvcDone> d(raw);
    UI.dirty = true;
    if (d->what == SVD_SLOW) {
        const SvcRes& r = d->rows.front();
        const wchar_t* say = r.state == SS_STOPPING ? L" si sta ancora fermando" : L" non si è ancora fermato";
        notice(d->rows.size() == 1 ? svcShown1(r.name) + say + L": [z]t lo riavvia appena è fermo"
                                   : std::to_wstring(d->rows.size()) + L" servizi non si sono ancora fermati: [z]t li riavvia appena sono fermi", true);
        return;
    }
    if (d->what != SVD_END) {
        const double now = nowMs();
        for (const SvcRes& r : d->rows) {
            Svc* v = svcNamed(r.name);
            if (d->what == SVD_ROW && r.out != SO_OK) A.svcFails.emplace_back(r.name, svcResText(svcShown1(r.name), d->verb, r));
            if (!v || !v->actBusy) continue;
            if (d->what == SVD_UP) { v->actUp = true; svcActHold(*v, now); continue; }
            v->actBusy = false;
            v->actUntil = now + ui::SVC_HOLD;
            if (r.out != SO_OK) { v->act = SVA_NONE; v->state = r.seen ? r.state : v->actFrom; }
        }
        if (d->what == SVD_ROW && A.svcReader) SetEvent(A.svcReader->wake);
        return;
    }
    InterlockedCompareExchange(&g_svcCfg, 2, 1); // anche la configurazione: un rifiuto può dire che è cambiata
    if (A.svcReader) SetEvent(A.svcReader->wake);
    A.svcJobs = std::max(0, A.svcJobs - 1);
    for (const SvcRes& r : d->rows) // li dice l'avviso di adesso
        A.svcFails.erase(std::remove_if(A.svcFails.begin(), A.svcFails.end(), [&](const auto& f) { return f.first == r.name; }), A.svcFails.end());
    A.svcActMs = d->ms;
    A.svcActMax = std::max(A.svcActMax, d->ms);
    if (d->ms > ui::LOG_SVC_ACT) hitchLog("azione sui servizi lenta (thread)", (unsigned)d->rows.size(), d->ms);
    int fail = 0;
    const std::wstring t = svcReport(*d, fail);
    if (fail && UI.closePending) svcCloseTell(t, fail);
    else notice(t, !fail);
    closeIfIdle();
}
