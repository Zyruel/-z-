// [z]t — un gestore dei servizi finto, in memoria, per la build di prova (prompt 237): con --servizi-finti=<file> le
// funzioni dei servizi di Windows che [z]t chiama da qui in poi rispondono da quel file, e quelle vere non si chiamano
// mai (prima di qui c'è solo svcEach, procs.cpp: legge i nomi dei servizi avviati per la tabella dei processi). Il file e
// il registro si leggono e si scrivono dove capita, anche col blocco preso: è solo una prova. Serve a provare Avvia, Ferma e Riavvia, con arresti lenti, servizi che cadono e dipendenze, senza i diritti di
// amministratore e senza toccare i servizi del PC (prove\zt-servizi-prova.py). Senza l'argomento passa tutto a Windows.
// Sotto ZF_DEV: in z-t.exe non resta niente.
//
// Una riga per servizio, "chiave=valore" separati da |. Il nome comincia per z-t-prova- (devguard.cpp), se no la riga
// si salta:
//   nome=z-t-prova-a1|stato=avviato|arresto=300|avvio=300
//   stato    avviato, fermo, pausa, parte, smette: quello iniziale (vale quando il servizio compare, o con forza=1)
//   tipo     manuale, disabilitato, automatico
//   arresto  quanto ci mette a fermarsi, ms; avvio: ad avviarsi
//   dip      i servizi da cui dipende, con la virgola. Avviarlo con uno di loro non avviato è un errore (Windows lo
//            avvierebbe da sé): così si vede se [z]t segue l'ordine
//   pid      il processo che lo ospita quando non è fermo
//   cade     ms dopo l'avvio in cui si ferma da solo; esce: con quale errore
//   torna=1  appena fermo è di nuovo avviato, in un altro processo (pid + 4)
//   sordo=1  accetta l'arresto e resta avviato; rifiuta=1: non accetta l'arresto
//   nega=1   non si apre per avviarlo o fermarlo
//   sparisce=1  Windows lo sta eliminando (DeleteService): si ferma, ma per Windows è Disabilitato e avviarlo dà quell'errore;
//            lo distingue solo DeleteFlag nella sua chiave del registro (qui resta in elenco finché il file lo nomina)
//   poi=disabilitato  quando si ferma diventa Disabilitato
// Ogni arresto e ogni avvio chiesto si scrive in <file>.log, nell'ordine.
#ifdef ZF_DEV
#include <map>

static const std::wstring& devProbePath(); // devguard.cpp

struct FakeSvc {
    std::wstring name, disp, poi;
    std::vector<std::wstring> deps;
    DWORD state = SERVICE_STOPPED, start = SERVICE_DEMAND_START, pid = 0, exit = 0;
    double stopMs = 0, startMs = 0, fallMs = -1, since = 0;
    bool deaf = false, refuse = false, deny = false, leaving = false, back = false, fell = false;
};
static std::wstring g_fakeFile; // vuoto: i servizi sono quelli di Windows
static SRWLOCK g_fakeLock = SRWLOCK_INIT;
static std::map<std::wstring, std::shared_ptr<FakeSvc>> g_fakes;
struct FakeHandle { std::shared_ptr<FakeSvc> s; }; // s vuoto: il gestore dei servizi
struct FakeLock {
    FakeLock() { AcquireSRWLockExclusive(&g_fakeLock); }
    ~FakeLock() { ReleaseSRWLockExclusive(&g_fakeLock); }
};

static void fakeLog(const wchar_t* what, const FakeSvc& s) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, (g_fakeFile + L".log").c_str(), L"ab") || !f) return;
    fprintf(f, "%s %s\n", toUtf8(what).c_str(), toUtf8(s.name).c_str());
    fclose(f);
}

static std::vector<std::wstring> fakeSplit(const std::wstring& t, wchar_t by) {
    std::vector<std::wstring> v;
    for (size_t a = 0; a <= t.size();) {
        size_t b = std::min(t.find(by, a), t.size());
        if (b > a) v.push_back(t.substr(a, b - a));
        a = b + 1;
    }
    return v;
}

// Legge il file, all'avvio e a ogni domanda 60 (input.cpp). Un servizio che c'era tiene il suo stato e prende la
// configurazione nuova; uno che non è più nel file non c'è più
static void fakeLoad() {
    std::wstring t;
    FILE* f = nullptr;
    if (_wfopen_s(&f, g_fakeFile.c_str(), L"rb") || !f) return;
    for (int c; (c = fgetc(f)) != EOF;) if (c != '\r') t += (wchar_t)c; // solo ASCII
    fclose(f);
    FakeLock lock;
    std::map<std::wstring, std::shared_ptr<FakeSvc>> now;
    for (const std::wstring& line : fakeSplit(t, L'\n')) {
        std::map<std::wstring, std::wstring> k;
        for (const std::wstring& p : fakeSplit(line, L'|')) {
            size_t e = p.find(L'=');
            if (e != std::wstring::npos) k[p.substr(0, e)] = p.substr(e + 1);
        }
        const std::wstring& name = k[L"nome"];
        if (name.compare(0, 10, L"z-t-prova-")) continue;
        auto was = g_fakes.find(name);
        std::shared_ptr<FakeSvc> s = was != g_fakes.end() ? was->second : std::make_shared<FakeSvc>();
        if (was == g_fakes.end() || k.count(L"forza")) {
            const std::wstring& st = k[L"stato"];
            s->state = st == L"avviato" ? SERVICE_RUNNING : st == L"pausa" ? SERVICE_PAUSED : st == L"parte" ? SERVICE_START_PENDING
                     : st == L"smette" ? SERVICE_STOP_PENDING : SERVICE_STOPPED;
            s->since = nowMs();
            s->fell = false;
        }
        auto num = [&](const wchar_t* key, double none) { return k.count(key) ? _wtof(k[key].c_str()) : none; };
        s->name = name;
        s->disp = k.count(L"titolo") ? k[L"titolo"] : name;
        s->start = k[L"tipo"] == L"disabilitato" ? SERVICE_DISABLED : k[L"tipo"] == L"automatico" ? SERVICE_AUTO_START : SERVICE_DEMAND_START;
        s->poi = k[L"poi"];
        s->deps = fakeSplit(k[L"dip"], L',');
        s->stopMs = num(L"arresto", 200);
        s->startMs = num(L"avvio", 200);
        s->fallMs = num(L"cade", -1);
        s->exit = (DWORD)num(L"esce", 0);
        s->pid = (DWORD)num(L"pid", 0);
        s->deaf = k.count(L"sordo") != 0;
        s->refuse = k.count(L"rifiuta") != 0;
        s->deny = k.count(L"nega") != 0;
        s->leaving = k.count(L"sparisce") != 0;
        s->back = k.count(L"torna") != 0;
        now[name] = s;
    }
    g_fakes.swap(now);
}

// Lo stato di adesso: i passaggi avvengono col tempo, guardati quando qualcuno li chiede
static DWORD fakeState(FakeSvc& s) {
    const double age = nowMs() - s.since;
    if (s.state == SERVICE_STOP_PENDING && age >= s.stopMs) {
        s.state = SERVICE_STOPPED;
        if (s.poi == L"disabilitato") s.start = SERVICE_DISABLED;
        if (s.back) { s.state = SERVICE_RUNNING; s.since = nowMs(); s.pid += 4; }
    }
    if (s.state == SERVICE_START_PENDING && age >= s.startMs) { s.state = SERVICE_RUNNING; s.since += s.startMs; }
    if (s.state == SERVICE_RUNNING && s.fallMs >= 0 && nowMs() - s.since >= s.fallMs) { s.state = SERVICE_STOPPED; s.fell = true; }
    return s.state;
}
static SERVICE_STATUS_PROCESS fakeStatus(FakeSvc& s) {
    SERVICE_STATUS_PROCESS p = {};
    p.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    p.dwCurrentState = fakeState(s);
    p.dwWin32ExitCode = s.fell ? s.exit : 0;
    p.dwProcessId = p.dwCurrentState == SERVICE_STOPPED ? 0 : s.pid;
    return p;
}
static BOOL fakeErr(DWORD e) { SetLastError(e); return FALSE; }
static FakeSvc* fakeOf(SC_HANDLE h) { return ((FakeHandle*)h)->s.get(); }

// Chi dipende da s, anche attraverso un altro, come EnumDependentServices
static void fakeDependents(const FakeSvc& s, std::vector<FakeSvc*>& out) {
    for (auto& e : g_fakes) {
        FakeSvc* d = e.second.get();
        if (std::find(d->deps.begin(), d->deps.end(), s.name) == d->deps.end() || std::find(out.begin(), out.end(), d) != out.end()) continue;
        out.push_back(d);
        fakeDependents(*d, out);
    }
}

static SC_HANDLE devOpenSCManagerW(LPCWSTR m, LPCWSTR d, DWORD a) {
    return g_fakeFile.empty() ? OpenSCManagerW(m, d, a) : (SC_HANDLE)new FakeHandle;
}
static SC_HANDLE devOpenServiceW(SC_HANDLE scm, LPCWSTR name, DWORD a) {
    if (g_fakeFile.empty()) return OpenServiceW(scm, name, a);
    FakeLock lock;
    auto it = g_fakes.find(name);
    if (it == g_fakes.end()) { SetLastError(ERROR_SERVICE_DOES_NOT_EXIST); return nullptr; }
    if (it->second->deny && (a & (SERVICE_START | SERVICE_STOP))) { SetLastError(ERROR_ACCESS_DENIED); return nullptr; }
    return (SC_HANDLE)new FakeHandle{ it->second };
}
static BOOL devCloseServiceHandle(SC_HANDLE h) {
    if (g_fakeFile.empty()) return CloseServiceHandle(h);
    delete (FakeHandle*)h;
    return TRUE;
}
static BOOL devControlService(SC_HANDLE h, DWORD c, LPSERVICE_STATUS st) {
    if (g_fakeFile.empty()) return ControlService(h, c, st);
    FakeLock lock;
    FakeSvc& s = *fakeOf(h);
    fakeLog(L"ferma", s);
    const DWORD now = fakeState(s);
    if (now == SERVICE_STOPPED) return fakeErr(ERROR_SERVICE_NOT_ACTIVE);
    if (now == SERVICE_START_PENDING || now == SERVICE_STOP_PENDING) return fakeErr(ERROR_SERVICE_CANNOT_ACCEPT_CTRL);
    if (s.refuse) return fakeErr(ERROR_INVALID_SERVICE_CONTROL);
    std::vector<FakeSvc*> d;
    fakeDependents(s, d);
    for (FakeSvc* x : d) if (fakeState(*x) != SERVICE_STOPPED) return fakeErr(ERROR_DEPENDENT_SERVICES_RUNNING);
    if (!s.deaf) { s.state = SERVICE_STOP_PENDING; s.since = nowMs(); }
    return TRUE;
}
static BOOL devStartServiceW(SC_HANDLE h, DWORD n, LPCWSTR* v) {
    if (g_fakeFile.empty()) return StartServiceW(h, n, v);
    FakeLock lock;
    FakeSvc& s = *fakeOf(h);
    fakeLog(L"avvia", s);
    if (fakeState(s) != SERVICE_STOPPED) return fakeErr(ERROR_SERVICE_ALREADY_RUNNING);
    if (s.leaving || s.start == SERVICE_DISABLED) return fakeErr(ERROR_SERVICE_DISABLED);
    for (const std::wstring& d : s.deps) {
        auto it = g_fakes.find(d);
        if (it == g_fakes.end() || fakeState(*it->second) != SERVICE_RUNNING) return fakeErr(ERROR_SERVICE_DEPENDENCY_FAIL);
    }
    s.state = SERVICE_START_PENDING;
    s.since = nowMs();
    s.fell = false;
    return TRUE;
}
static BOOL devQueryServiceStatusEx(SC_HANDLE h, SC_STATUS_TYPE t, LPBYTE b, DWORD n, LPDWORD need) {
    if (g_fakeFile.empty()) return QueryServiceStatusEx(h, t, b, n, need);
    FakeLock lock;
    *(SERVICE_STATUS_PROCESS*)b = fakeStatus(*fakeOf(h));
    return TRUE;
}

// I testi in fondo al buffer, dopo le strutture; con base nullo conta solo lo spazio
struct FakeText {
    BYTE* base;
    size_t at;
    LPWSTR put(const std::wstring& t) { // t può avere degli zeri dentro (le dipendenze)
        const size_t n = (t.size() + 1) * sizeof(wchar_t);
        LPWSTR p = base ? (LPWSTR)(base + at) : nullptr;
        if (p) memcpy(p, t.c_str(), n);
        at += n;
        return p;
    }
};
static BOOL devQueryServiceConfigW(SC_HANDLE h, LPQUERY_SERVICE_CONFIGW c, DWORD n, LPDWORD need) {
    if (g_fakeFile.empty()) return QueryServiceConfigW(h, c, n, need);
    FakeLock lock;
    const FakeSvc& s = *fakeOf(h);
    const std::wstring path = L"\"" + devProbePath() + L"\" servizio " + s.name;
    std::wstring deps;
    for (const std::wstring& d : s.deps) deps += d + std::wstring(1, L'\0');
    auto fill = [&](BYTE* b) {
        FakeText t{ b, sizeof(QUERY_SERVICE_CONFIGW) };
        QUERY_SERVICE_CONFIGW q = { SERVICE_WIN32_OWN_PROCESS, s.leaving ? (DWORD)SERVICE_DISABLED : s.start, SERVICE_ERROR_NORMAL };
        q.lpBinaryPathName = t.put(path);
        q.lpLoadOrderGroup = t.put(L"");
        q.lpDependencies = t.put(deps);
        q.lpServiceStartName = t.put(L"LocalSystem");
        q.lpDisplayName = t.put(s.disp);
        if (b) *(QUERY_SERVICE_CONFIGW*)b = q;
        return t.at;
    };
    *need = (DWORD)fill(nullptr);
    if (n < *need) return fakeErr(ERROR_INSUFFICIENT_BUFFER);
    fill((BYTE*)c);
    return TRUE;
}
static BOOL devQueryServiceConfig2W(SC_HANDLE h, DWORD level, LPBYTE b, DWORD n, LPDWORD need) {
    if (g_fakeFile.empty()) return QueryServiceConfig2W(h, level, b, n, need);
    *need = sizeof(SERVICE_DESCRIPTIONW); // né descrizione né avvio ritardato
    if (n < *need) return fakeErr(ERROR_INSUFFICIENT_BUFFER);
    memset(b, 0, *need);
    return TRUE;
}
static BOOL devEnumServicesStatusExW(SC_HANDLE h, SC_ENUM_TYPE i, DWORD type, DWORD state, LPBYTE b, DWORD n, LPDWORD need, LPDWORD count,
                                     LPDWORD resume, LPCWSTR group) {
    if (g_fakeFile.empty()) return EnumServicesStatusExW(h, i, type, state, b, n, need, count, resume, group);
    FakeLock lock;
    auto fill = [&](BYTE* to) {
        FakeText t{ to, g_fakes.size() * sizeof(ENUM_SERVICE_STATUS_PROCESSW) };
        size_t k = 0;
        for (auto& e : g_fakes) {
            ENUM_SERVICE_STATUS_PROCESSW r = {};
            r.lpServiceName = t.put(e.second->name);
            r.lpDisplayName = t.put(e.second->disp);
            r.ServiceStatusProcess = fakeStatus(*e.second);
            if (to) ((ENUM_SERVICE_STATUS_PROCESSW*)to)[k++] = r;
        }
        return t.at;
    };
    const DWORD all = (DWORD)fill(nullptr);
    *count = 0;
    *need = all;
    if (n < all) return fakeErr(ERROR_MORE_DATA);
    fill(b);
    *need = 0;
    *count = (DWORD)g_fakes.size();
    return TRUE;
}
static BOOL devEnumDependentServicesW(SC_HANDLE h, DWORD state, LPENUM_SERVICE_STATUSW b, DWORD n, LPDWORD need, LPDWORD count) {
    if (g_fakeFile.empty()) return EnumDependentServicesW(h, state, b, n, need, count);
    FakeLock lock;
    std::vector<FakeSvc*> d;
    fakeDependents(*fakeOf(h), d);
    auto fill = [&](BYTE* to) {
        FakeText t{ to, d.size() * sizeof(ENUM_SERVICE_STATUSW) };
        for (size_t k = 0; k < d.size(); k++) {
            ENUM_SERVICE_STATUSW r = {};
            r.lpServiceName = t.put(d[k]->name);
            r.lpDisplayName = t.put(d[k]->disp);
            r.ServiceStatus.dwCurrentState = fakeState(*d[k]);
            if (to) ((ENUM_SERVICE_STATUSW*)to)[k] = r;
        }
        return t.at;
    };
    *need = (DWORD)fill(nullptr);
    *count = 0;
    if (n < *need) return fakeErr(ERROR_MORE_DATA);
    fill((BYTE*)b);
    *count = (DWORD)d.size();
    return TRUE;
}

// La chiave di un servizio: solo DeleteFlag. Le altre letture del registro vanno a Windows
static LSTATUS devRegGetValueW(HKEY root, LPCWSTR key, LPCWSTR value, DWORD flags, LPDWORD type, PVOID data, LPDWORD size) {
    static const std::wstring under = L"SYSTEM\\CurrentControlSet\\Services\\";
    if (g_fakeFile.empty() || root != HKEY_LOCAL_MACHINE || !key || under.compare(0, under.size(), key, std::min(under.size(), wcslen(key))))
        return RegGetValueW(root, key, value, flags, type, data, size);
    FakeLock lock;
    auto it = g_fakes.find(key + under.size());
    if (it == g_fakes.end() || !it->second->leaving || wcscmp(value, L"DeleteFlag")) return ERROR_FILE_NOT_FOUND;
    *(DWORD*)data = 1;
    return ERROR_SUCCESS;
}

// Da qui in poi [z]t passa da queste
#define RegGetValueW devRegGetValueW
#define OpenSCManagerW devOpenSCManagerW
#define OpenServiceW devOpenServiceW
#define CloseServiceHandle devCloseServiceHandle
#define ControlService devControlService
#define StartServiceW devStartServiceW
#define QueryServiceStatusEx devQueryServiceStatusEx
#define QueryServiceConfigW devQueryServiceConfigW
#define QueryServiceConfig2W devQueryServiceConfig2W
#define EnumServicesStatusExW devEnumServicesStatusExW
#define EnumDependentServicesW devEnumDependentServicesW

#endif
