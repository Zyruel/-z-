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

// Un servizio non si ferma, non si avvia e non si riavvia: di servizi di prova non ce ne sono
static bool devServiceOk() { return false; }

// Si scrive solo nelle chiavi finte di --avvio-prova (run.cpp): la chiave che si sta per scrivere sta sotto
// HKCU\Software\z-t-prova
static bool g_devRunRefuse = false; // lo accende una prova (devAsk): no anche alle chiavi finte, così si vede con un
                                    // gesto vero che l'interruttore passa da qui senza toccare quelle vere
static bool devRunKeyOk(HKEY root, const std::wstring& path) {
    return !g_devRunRefuse && root == HKEY_CURRENT_USER && path.rfind(L"Software\\z-t-prova\\", 0) == 0; // comincia così
}

// Gli avvisi di un gesto fermato. Nel registro va il fatto, senza il nome del processo
static const wchar_t* const kDevRefusedProc = L"Build di prova: si agisce solo sui processi di processo-prova.exe";
static const wchar_t* const kDevRefusedSvc = L"Build di prova: i servizi non si avviano e non si fermano";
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
            if (!h && GetLastError() == ERROR_NOT_FOUND) { gone = p.name; continue; }
            if (h) hold.h.push_back(h);
            // Finito ma ancora apribile (qualcuno ne tiene un handle): Windows non ne dà più il percorso
            DWORD code = 0;
            if (h && GetExitCodeProcess(h, &code) && code != STILL_ACTIVE) { gone = p.name; continue; }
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
