// Prova (prompt 162): gli esiti ricordati del confronto (g_cmpV, comparefs.cpp) e il conto delle finestre col confronto
// acceso (g_cmpOnWins, che dice quando servono) con il codice vero di [z]f, e il gruppo di thread di lettura (CmpGroup).
//   1. senza finestre col confronto cmpVerdictPut non scrive: un thread di lavoro che finisce dopo la chiusura
//      dell'ultima finestra non rimette gli esiti che cmpVerdictsClear ha tolto;
//   2. con una finestra scrive, cmpVerdictGet li ritrova, cmpVerdictDrop toglie solo le chiavi date;
//   3. cmpWinGone (chiusura o spegnimento di una finestra) svuota gli esiti solo quando l'ultima se n'è andata;
//   4. cmpFilesEqual ricorda l'esito di una coppia di file solo con una finestra accesa;
//   5. cmpParallel dà ogni elemento a un thread una volta sola, a giri ripetuti sullo stesso gruppo (i thread restano
//      quelli, non ne nascono di nuovi), e il chiamante non legge: gli elementi girano tutti sui thread del gruppo;
//   6. lo stop annulla tutte le letture appese anche con i 32 thread della rete (prompt 181);
//   7. quanti file si leggono insieme (cmpReadThreads) secondo le unità dei due lati: locali, rete, disco ottico.
// Esce con 0 se tutti i controlli tornano.
//
// Compilare e eseguire (da Bash, nella cartella del progetto):
//   cmd //c '.\build.bat prova prove\confronto-esiti-prova.cpp' && build/confronto-esiti-prova.exe
#define ZF_NO_MAIN
#define ZF_MISURA // g_cmpThreads è una variabile: la prova ne chiede un numero preciso
#include "../app/z-f/z-f.cpp"
#include <cstdio>
#include <set>

static int g_fail = 0;
static void check(bool ok, const char* what) {
    printf("%s  %s\n", ok ? "ok    " : "FALLITA", what);
    if (!ok) g_fail++;
}

static size_t esiti() {
    AcquireSRWLockShared(&g_cmpV.lock);
    size_t n = g_cmpV.m.size();
    ReleaseSRWLockShared(&g_cmpV.lock);
    return n;
}

static bool scrivi(const std::wstring& p, const char* testo) {
    HANDLE h = CreateFileW(longPath(p).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    bool ok = WriteFile(h, testo, (DWORD)strlen(testo), &w, nullptr) && w == strlen(testo);
    CloseHandle(h);
    return ok;
}

int wmain(int argc, wchar_t** argv) {
    LARGE_INTEGER qf;
    QueryPerformanceFrequency(&qf);
    g_qpcFreq = (double)qf.QuadPart;
    std::wstring base = argc > 1 ? argv[1] : L"";
    if (base.empty()) {
        wchar_t cwd[MAX_PATH];
        GetCurrentDirectoryW(MAX_PATH, cwd);
        base = std::wstring(cwd) + L"\\esiti-dati";
    }
    CreateDirectoryW(longPath(base).c_str(), nullptr);

    printf("== 1. senza finestre col confronto cmpVerdictPut non scrive ==\n");
    g_cmpOnWins = 0;
    cmpVerdictPut(1, CMR_SAME);
    cmpVerdictPut(2, CMR_DIFF);
    check(esiti() == 0, "nessuna finestra: niente esiti dopo due Put");
    uint8_t v = 9;
    check(!cmpVerdictGet(1, v), "nessuna finestra: Get non trova niente");

    printf("\n== 2. con una finestra scrive, Get e Drop ==\n");
    g_cmpOnWins = 1;
    cmpVerdictPut(1, CMR_SAME);
    cmpVerdictPut(2, CMR_DIFF);
    cmpVerdictPut(3, CMR_SAME);
    check(esiti() == 3, "una finestra: tre esiti");
    check(cmpVerdictGet(2, v) && v == CMR_DIFF, "Get ritrova l'esito di 2 (diversi)");
    cmpVerdictDrop(std::vector<uint64_t>{ 1, 3, 77 }); // 77 non c'è: non è un errore
    check(esiti() == 1 && cmpVerdictGet(2, v) && !cmpVerdictGet(1, v) && !cmpVerdictGet(3, v), "Drop toglie solo 1 e 3");
    cmpVerdictDrop(std::vector<uint64_t>());
    check(esiti() == 1, "Drop con un elenco vuoto non tocca niente");

    printf("\n== 3. cmpWinGone: svuota solo quando se ne va l'ultima ==\n");
    g_cmpOnWins = 2;
    cmpVerdictPut(5, CMR_SAME);
    cmpWinGone();
    check(g_cmpOnWins == 1 && esiti() == 2, "da due finestre a una: gli esiti restano");
    cmpWinGone();
    check(g_cmpOnWins == 0 && esiti() == 0, "l'ultima se ne va: gli esiti si liberano");
    cmpVerdictPut(6, CMR_SAME); // un thread di lavoro in ritardo
    check(esiti() == 0, "un Put dopo la chiusura dell'ultima non rimette niente");

    printf("\n== 4. cmpFilesEqual ricorda l'esito solo con una finestra ==\n");
    const std::wstring fa = base + L"\\a.txt", fb = base + L"\\b.txt";
    bool scritti = scrivi(fa, "stesso contenuto") && scrivi(fb, "stesso contenuto");
    check(scritti, "i due file di prova sono scritti");
    CmpIo io;
    auto mai = [] { return false; };
    g_cmpOnWins = 0;
    check(cmpFilesEqual(io, fa, 16, 1, fb, 16, 1, mai) == CMR_SAME && esiti() == 0, "senza finestre: uguali, esito non ricordato");
    g_cmpOnWins = 1;
    check(cmpFilesEqual(io, fa, 16, 1, fb, 16, 1, mai) == CMR_SAME && esiti() == 1, "con una finestra: uguali, esito ricordato");
    cmpWinGone();
    check(esiti() == 0, "chiusa l'ultima: l'esito è libero");
    DeleteFileW(longPath(fa).c_str());
    DeleteFileW(longPath(fb).c_str());

    printf("\n== 5. cmpParallel: un gruppo di thread per tutti i giri ==\n");
    g_cmpThreads = 4;
    double t_chiusura = 0;
    {
        CmpGroup grp;
        std::vector<LONG> volte(200, 0);
        std::set<DWORD> thread;
        CRITICAL_SECTION cs;
        InitializeCriticalSection(&cs);
        const DWORD io_chiamante = GetCurrentThreadId();
        bool delChiamante = false;
        for (int giro = 0; giro < 5; giro++) {
            cmpParallel(grp, volte.size(), mai, [&](size_t i, CmpIo&) {
                InterlockedIncrement(&volte[i]);
                EnterCriticalSection(&cs);
                thread.insert(GetCurrentThreadId());
                if (GetCurrentThreadId() == io_chiamante) delChiamante = true;
                LeaveCriticalSection(&cs);
                Sleep(1);
            });
        }
        bool tutti = true;
        for (LONG x : volte) if (x != 5) tutti = false;
        check(tutti, "cinque giri su 200 elementi: ognuno è girato cinque volte, né una di più né una di meno");
        check(thread.size() <= 4 && thread.size() >= 2, "i thread sono quelli del gruppo (al più 4), non uno nuovo a ogni giro");
        check(!delChiamante, "chi chiama non legge (la sua lettura non si annullerebbe)");
        // Lo stop lo guarda l'attesa: una lettura che non finisce mai (ReadFile su una pipe senza dati, sincrona come quella di
        // un file di rete che non risponde) si annulla con CancelSynchronousIo quando stop() dice sì
        HANDLE pr = nullptr, pw = nullptr;
        check(CreatePipe(&pr, &pw, nullptr, 0) != 0, "una pipe per una lettura che non finisce");
        volatile LONG annullate = 0;
        const double t0 = nowMs();
        cmpParallel(grp, 4, [&] { return nowMs() - t0 > 150; }, [&](size_t, CmpIo&) {
            char b[1];
            DWORD n = 0;
            if (!ReadFile(pr, b, 1, &n, nullptr) && GetLastError() == ERROR_OPERATION_ABORTED) InterlockedIncrement(&annullate);
        });
        const double dt = nowMs() - t0;
        check(annullate == 4, "le quattro letture bloccate sono state annullate");
        check(dt >= 100 && dt < 3000, "il giro finisce dopo lo stop, non prima e non resta appeso");
        CloseHandle(pr);
        CloseHandle(pw);
        DeleteCriticalSection(&cs);
        t_chiusura = nowMs();
    } // ~CmpGroup: i thread si fermano e si chiudono
    check(nowMs() - t_chiusura < 3000, "il gruppo si chiude senza bloccarsi");

    printf("\n== 6. fermarsi con tante letture appese (in rete, CMP_READ_THREADS_SLOW) ==\n");
    {
        CmpGroup grp(ui::CMP_READ_THREADS_SLOW);
        const size_t n = ui::CMP_READ_THREADS_SLOW;
        // Una pipe per lettura: su un handle sincrono Windows fa passare una lettura alla volta, e le altre aspettano
        // il file, non l'I/O (CancelSynchronousIo le prenderebbe una per giro). Ogni lettura di un confronto ha il suo
        std::vector<HANDLE> pr(n), pw(n);
        bool pipe = true;
        for (size_t k = 0; k < n; k++) pipe &= CreatePipe(&pr[k], &pw[k], nullptr, 0) != 0;
        check(pipe, "le pipe per letture che non finiscono");
        volatile LONG annullate = 0;
        const double t0 = nowMs();
        cmpParallel(grp, n, [&] { return nowMs() - t0 > 150; }, [&](size_t i, CmpIo&) {
            char b[1];
            DWORD r = 0;
            if (!ReadFile(pr[i], b, 1, &r, nullptr) && GetLastError() == ERROR_OPERATION_ABORTED) InterlockedIncrement(&annullate);
        });
        const double dt = nowMs() - t0;
        printf("      %ld annullate su %zu, giro finito in %.0f ms\n", annullate, n, dt);
        check(annullate == (LONG)n, "tutte le letture bloccate sono annullate");
        check(dt < 1000, "il giro finisce subito dopo lo stop");
        for (size_t k = 0; k < n; k++) { CloseHandle(pr[k]); CloseHandle(pw[k]); }
    }

    printf("\n== 7. quanti file si leggono insieme secondo le unità dei due lati (cmpReadThreads) ==\n");
    check(cmpReadThreads(DRIVE_FIXED, DRIVE_FIXED) == 16 && cmpReadThreads(DRIVE_REMOVABLE, DRIVE_RAMDISK) == 16, "due lati locali: 16");
    check(cmpReadThreads(DRIVE_REMOTE, DRIVE_FIXED) == 32 && cmpReadThreads(DRIVE_FIXED, DRIVE_REMOTE) == 32, "un lato in rete: 32");
    check(cmpReadThreads(DRIVE_CDROM, DRIVE_FIXED) == 1 && cmpReadThreads(DRIVE_FIXED, DRIVE_CDROM) == 1, "un lato su disco ottico: 1");
    check(cmpReadThreads(DRIVE_CDROM, DRIVE_REMOTE) == 1 && cmpReadThreads(DRIVE_CDROM, DRIVE_CDROM) == 1, "ottico e rete, o due ottici: 1");

    printf("\n%s (%d controlli falliti)\n", g_fail ? "FALLITA" : "TUTTO OK", g_fail);
    return g_fail ? 1 : 0;
}
