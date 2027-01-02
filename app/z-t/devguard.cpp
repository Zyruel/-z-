// [z]t — il blocco della build di prova (prompt 218): z-t-dev agisce solo sui processi di prova, mai sui servizi e
// sulle app di avvio vere. Sotto ZF_DEV: in z-t.exe non resta niente. Le prove lanciano gesti veri (Canc, menu), e
// una sola riga selezionata male agirebbe su un programma di chi usa il PC: non basta che lo script stia attento.
//
// Un processo è di prova se il suo eseguibile, chiesto a Windows sull'handle aperto, è processo-prova.exe nella
// cartella di z-t-dev; il nome della riga non conta. Se non si riesce a sapere, no. Il controllo sta prima di ogni
// gesto, su tutte le righe (tutto o niente), e di nuovo sull'handle su cui si agisce.
#ifdef ZF_DEV

// --processi-veri (main.cpp): il blocco dei processi è tolto, per questo processo soltanto. La richiesta dei diritti
// (elevateRun) non lo passa e nessuno script lo usa. Servizi e app di avvio vere restano rifiutati anche con lui
static bool g_devRealProcs = false;

// processo-prova.exe accanto a z-t-dev. La cartella si chiede con la stessa funzione usata per gli altri processi,
// così i due percorsi hanno la stessa forma; vuoto (Windows non risponde): nessun processo è di prova
static const std::wstring& devProbePath() {
    static const std::wstring path = [] {
        wchar_t b[1024];
        DWORD n = _countof(b);
        if (!QueryFullProcessImageNameW(GetCurrentProcess(), 0, b, &n)) return std::wstring();
        std::wstring self(b, n);
        return self.substr(0, self.find_last_of(L'\\') + 1) + L"processo-prova.exe";
    }();
    return path;
}

// Le prove di prove\zt-blocco-prova.py: g_devKeepGone lascia passare i processi finiti, per vedere che cosa ne dice
// z-t.exe (su un processo finito un'azione non fa niente)
static bool g_devKeepGone = false;

// Si può agire sul processo di h (aperto almeno con PROCESS_QUERY_LIMITED_INFORMATION)? Anche da un thread
static bool devProcOk(HANDLE h) {
    if (g_devRealProcs) return true;
    wchar_t b[1024];
    DWORD n = _countof(b);
    const std::wstring& probe = devProbePath();
    return !probe.empty() && QueryFullProcessImageNameW(h, 0, b, &n) &&
           CompareStringOrdinal(b, (int)n, probe.c_str(), (int)probe.size(), TRUE) == CSTR_EQUAL;
}

// ZF_LENTO=<ms> rallenta la prima lettura di Servizi e App di avvio, per provare «caricamento…»
static void devSlowRead() {
    wchar_t b[16];
    if (GetEnvironmentVariableW(L"ZF_LENTO", b, 16)) Sleep((DWORD)_wtoi(b));
}

// Un servizio si ferma, si avvia e si riavvia solo se è uno di quelli finti di prove\zt-diritti-prova.py: il nome
// comincia per z-t-prova- e il suo eseguibile, tra virgolette, è processo-prova.exe nella cartella di z-t-dev. Se
// non si riesce a sapere, no. I servizi veri hanno un altro nome e un altro eseguibile
static bool devServiceName(const std::wstring& name) { return name.size() > 10 && !name.compare(0, 10, L"z-t-prova-"); }

// La riga di comando di un servizio comincia con "<processo-prova.exe>". Senza virgolette, no: Windows la
// leggerebbe in più modi
static bool devServicePath(const wchar_t* cmd) {
    const std::wstring& probe = devProbePath();
    const size_t n = probe.size();
    return n && cmd && cmd[0] == L'"' && wcsnlen(cmd + 1, n + 1) == n + 1 &&
           CompareStringOrdinal(cmd + 1, (int)n, probe.c_str(), (int)n, TRUE) == CSTR_EQUAL && cmd[n + 1] == L'"' &&
           (!cmd[n + 2] || cmd[n + 2] == L' ');
}

// Il controllo che conta: chiesto a Windows sul servizio aperto in h (con SERVICE_QUERY_CONFIG), anche da un
// thread. Anche ciò da cui dipende dev'essere di prova: avviarlo avvia anche quello
static bool devServiceOk(SC_HANDLE h, const std::wstring& name) {
    if (!devServiceName(name)) return false;
    union { QUERY_SERVICE_CONFIGW c; BYTE b[8192]; } u; // il massimo che Windows dà
    DWORD need = 0;
    if (!QueryServiceConfigW(h, &u.c, sizeof(u), &need) || !devServicePath(u.c.lpBinaryPathName)) return false;
    for (const wchar_t* d = u.c.lpDependencies; d && *d; d += wcslen(d) + 1)
        if (!devServiceName(d)) return false; // anche un gruppo ('+' davanti) non è di prova
    return true;
}

// Si scrive solo nelle chiavi finte di --avvio-prova (run.cpp): la chiave che si sta per scrivere sta sotto
// Software\z-t-prova, in HKCU o nella radice di chi sta usando il PC (--utente-prova)
static bool g_devRunRefuse = false; // lo accende una prova (devAsk): no anche alle chiavi finte, così si vede con un
                                    // gesto vero che l'interruttore passa da qui senza toccare quelle vere
static bool devRunKeyOk(HKEY root, const std::wstring& path) {
    return !g_devRunRefuse && root != HKEY_LOCAL_MACHINE && path.rfind(L"Software\\z-t-prova\\", 0) == 0; // comincia così
}

// Gli avvisi di un gesto fermato. Nel registro va il fatto, senza il nome del processo
static const wchar_t* const kDevRefusedProc = L"Build di prova: si agisce solo sui processi di processo-prova.exe";
static const wchar_t* const kDevRefusedSvc = L"Build di prova: si avviano e si fermano solo i servizi di prova";
static const wchar_t* const kDevRefusedRun = L"Build di prova: le app di avvio vere non si cambiano";
static void devRefuse(const wchar_t* text) {
    actCancel(); // nessuna riga resta in "Terminare?" o "Chiusura…"
    notice(text, false);
    hitchLog(text == kDevRefusedProc ? "prova: azione su un processo rifiutata"
             : text == kDevRefusedSvc ? "prova: azione su un servizio rifiutata" : "prova: modifica a un'app di avvio rifiutata", 0, 0);
}

// Gli handle dei processi controllati, aperti finché il gesto non è finito: finché sono aperti Windows non dà il
// loro PID a un altro processo, e la chiusura gentile (WM_CLOSE alle finestre di un PID) resta su quelli controllati
struct DevHold {
    std::vector<HANDLE> h;
    ~DevHold() { for (HANDLE x : h) CloseHandle(x); }
};

// Prima di un gesto sulle righe rows di A.procs: su tutte si può agire? Se no non parte niente (avviso e registro).
// Le righe dei processi finiti si tolgono da rows. close: il gesto è la chiusura, e z-t-dev si può chiudere
static bool devRows(std::vector<uint32_t>& rows, DevHold& hold, bool close) {
    std::vector<uint32_t> ok;
    std::wstring gone; // il nome di un processo finito
    for (uint32_t r : rows) {
        const Proc& p = A.procs[r];
        if (!(close && p.pid == GetCurrentProcessId())) {
            HANDLE h = actOpenId(p.pid, procCreated(p), 0);
            if (!h && GetLastError() == ERROR_NOT_FOUND) { // finito
                if (g_devKeepGone) ok.push_back(r);     // come in z-t.exe: lo dice l'esito
                else gone = p.name;
                continue;
            }
            if (h) hold.h.push_back(h);
            if (!h || !devProcOk(h)) { devRefuse(kDevRefusedProc); return false; }
        }
        ok.push_back(r);
    }
    // z-t.exe conta le righe finite nell'esito (actReport); qui l'avviso c'è solo se non ne resta nessuna
    if (ok.empty() && !gone.empty()) notice(gone + L" non c'è più", false);
    rows.swap(ok);
    return true;
}

#endif
