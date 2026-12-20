// Prova (prompt 158): il registro dei crash di [z]f, z-f-crash.txt (crashFilter, app/z-f/main.cpp), col codice vero del
// filtro. Verifica:
//   1. in coda: tre processi che cedono uno dopo l'altro (un'eccezione vera, scrittura a zero) lasciano tre voci, ognuna con
//      data e ora, il PID del suo processo e la versione (ZF_TAG + ZF_VERSION); il file non viene riscritto da capo;
//   2. il file di prima (di un'altra versione, con il formato vecchio) resta dov'è: la voce nuova si aggiunge;
//   3. il tetto: oltre kCrashMax il file riparte da capo, con una voce intera, e non cresce più;
//   4. senza allocazioni: la voce (crashText) si compone su un altro thread mentre questo tiene bloccato l'heap del processo
//      (e quello del C runtime): se allocasse, aspetterebbe per sempre (la prova lo dice dopo 5 s). L'apertura del file
//      (CreateFileW) prende dall'heap il percorso in forma NT, come ogni programma che scrive un file: non si prova così;
//   5. un file che non si può scrivere (tenuto aperto da un altro con FILE_SHARE_NONE) non fa cedere il filtro.
// Esce con 0 se tutto torna. Con -DPROVA_PRIMA compila solo contro il main.cpp del commit precedente al 158 (senza tetto né crashText).
//
// Compilare e eseguire (da Bash, nella cartella del progetto; il file dei crash va accanto all'exe, quindi da una cartella sua):
//   cmd //c '.\build.bat prova prove\crash-prova.cpp /Ibuild'
//   mkdir -p build/misura && cp build/crash-prova.exe build/misura/ && build/misura/crash-prova.exe
//
// Argomenti interni (il programma si rilancia): "cedi" scrive a zero e lascia che il filtro scriva il crash.

#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>
#include <string>

#ifdef PROVA_PRIMA // il codice di prima del 158 (il caso che fallisce): niente tetto, il filtro riscrive da capo
static const DWORD kCrashMax = 64 * 1024;
static int crashText(const EXCEPTION_POINTERS*, char*, int, wchar_t*) { return 0; } // non c'era: il punto 4 si salta
#endif

static int g_fail = 0;
static void check(bool ok, const char* what) {
    printf("%s  %s\n", ok ? "ok    " : "FALLITA", what);
    if (!ok) g_fail++;
}

static std::wstring crashPath() {
    wchar_t p[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, p, MAX_PATH);
    while (n && p[n - 1] != L'\\') n--;
    p[n] = 0;
    return std::wstring(p) + L"z-f-crash.txt";
}

static std::string readAll() {
    std::string s;
    HANDLE f = CreateFileW(crashPath().c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return s;
    char b[4096];
    DWORD r;
    while (ReadFile(f, b, sizeof(b), &r, nullptr) && r) s.append(b, r);
    CloseHandle(f);
    return s;
}

static void writeAll(const std::string& s) {
    HANDLE f = CreateFileW(crashPath().c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD w;
    WriteFile(f, s.data(), (DWORD)s.size(), &w, nullptr);
    CloseHandle(f);
}

static size_t count(const std::string& s, const char* what) {
    size_t n = 0, at = 0, len = strlen(what);
    while ((at = s.find(what, at)) != std::string::npos) { n++; at += len; }
    return n;
}

// Un'eccezione vera (accesso a zero) passata al filtro vero; il gestore la prende, così il processo va avanti
static void crashHere() {
    __try {
        *(volatile int*)nullptr = 1;
    } __except ((void)crashFilter(GetExceptionInformation()), EXCEPTION_EXECUTE_HANDLER) {
    }
}

// Il processo che cede davvero: il filtro come in z-f (SetUnhandledExceptionFilter), niente gestore
static int cedi() {
    SetUnhandledExceptionFilter(crashFilter);
    *(volatile int*)nullptr = 1;
    return 0;
}

// Una pila esaurita (ricorsione senza fine): il filtro gira sull'ultima pagina della pila, con pochissimo spazio
static volatile int g_ricorriFine = 0; // mai vero: serve solo a non avere l'avviso C4717 (ricorsione su tutti i percorsi)
__declspec(noinline) static int ricorri(int n) {
    volatile char b[512];
    b[0] = (char)n;
    if (g_ricorriFine) return 0;
    return ricorri(n + 1) + b[0];
}

static int cediPila() {
    SetUnhandledExceptionFilter(crashFilter);
    return ricorri(0);
}

static DWORD runChild(const wchar_t* arg) {
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring cmd = std::wstring(L"\"") + exe + L"\" " + arg;
    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return 0;
    WaitForSingleObject(pi.hProcess, 20000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return pi.dwProcessId;
}

// Il thread parte prima (l'avvio di un thread usa l'heap), dice di essere pronto e aspetta il via con l'heap già bloccato
struct HeapRun { HANDLE ready, go, done; char buf[512]; int len; };
static DWORD WINAPI heapThread(void* p) {
    HeapRun* h = (HeapRun*)p;
    EXCEPTION_RECORD er = {};
    er.ExceptionCode = 0xC0000005;
    er.ExceptionAddress = (void*)&crashHere;
    CONTEXT cx = {};
    EXCEPTION_POINTERS ep = { &er, &cx };
    SetEvent(h->ready);
    WaitForSingleObject(h->go, INFINITE);
    wchar_t work[MAX_PATH];
    h->len = crashText(&ep, h->buf, (int)sizeof(h->buf), work);
    SetEvent(h->done);
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "cedi")) return cedi();
    if (argc > 1 && !strcmp(argv[1], "pila")) return cediPila();
    SetErrorMode(SEM_NOGPFAULTERRORBOX); // i processi che cedono non aprono la finestra di Windows
    DeleteFileW(crashPath().c_str());

    // 1. In coda, con data e ora, PID e versione
    DWORD pid[3];
    for (int i = 0; i < 3; i++) pid[i] = runChild(L"cedi");
    std::string s = readAll();
    check(count(s, "eccezione 0xC0000005") == 3, "tre crash, tre voci (accesso a zero)");
    bool pids = true;
    for (int i = 0; i < 3; i++) {
        char k[64];
        _snprintf(k, 63, " PID %lu ", (unsigned long)pid[i]);
        pids &= s.find(k) != std::string::npos;
    }
    check(pids, "ogni voce ha il PID del suo processo");
    char ver[96];
    for (size_t i = 0; i < sizeof(ver); i++) ver[i] = 0;
    {
        std::wstring w = std::wstring(ZF_TAG) + ZF_VERSION;
        for (size_t i = 0; i < w.size() && i < sizeof(ver) - 1; i++) ver[i] = (char)w[i];
    }
    check(count(s, ver) == 3, "ogni voce ha la versione (ZF_TAG + ZF_VERSION)");
    check(s.size() > 3 && s[0] == '[' && s[5] == '-' && s[8] == '-' && s[11] == ' ' && s[14] == ':' && s[17] == ':' && s[20] == ']',
          "ogni voce comincia con [AAAA-MM-GG HH:MM:SS]");
    check(count(s, "\r\n\r\n") == 3, "una riga vuota dopo ogni voce");
    printf("-- il file:\n%s--\n", s.c_str());

    // 2. Il file di prima resta: la voce nuova si aggiunge in coda
    writeAll("eccezione 0x00000001 a 0000000000000000\r\nmodulo vecchio + 0x0\r\n");
    runChild(L"cedi");
    s = readAll();
    check(s.rfind("eccezione 0x00000001", 0) == 0 && count(s, "eccezione 0xC0000005") == 1, "il formato vecchio resta in testa, la voce nuova dopo");

    // 3. Il tetto: dopo molte voci il file non supera kCrashMax più di una voce, e riparte da capo con una voce intera
    DeleteFileW(crashPath().c_str());
    size_t maxSeen = 0;
    bool restarted = false;
    size_t before = 0;
    for (int i = 0; i < 600; i++) {
        crashHere();
        std::string t = readAll();
        maxSeen = std::max(maxSeen, t.size());
        if (t.size() < before) { restarted = true; check(t[0] == '[' && count(t, "eccezione") == 1, "ripartito da capo: una voce intera"); }
        before = t.size();
    }
    check(restarted, "oltre il tetto il file riparte da capo");
    check(maxSeen < kCrashMax + 1024, "il file non supera il tetto più di una voce");
    printf("   dimensione massima %zu byte (tetto %lu)\n", maxSeen, (unsigned long)kCrashMax);

    // 4. Senza allocazioni: la voce (crashText) si compone su un altro thread mentre questo tiene bloccati l'heap del processo
    //    e quello del runtime. L'apertura del file (CreateFileW) no: prende dall'heap il percorso NT, come ogni programma
#ifndef PROVA_PRIMA
    HANDLE ph = GetProcessHeap();
    HANDLE ch = (HANDLE)_get_heap_handle();
    HeapRun hr = { CreateEventW(nullptr, TRUE, FALSE, nullptr), CreateEventW(nullptr, TRUE, FALSE, nullptr),
                   CreateEventW(nullptr, TRUE, FALSE, nullptr) };
    HANDLE th = CreateThread(nullptr, 0, heapThread, &hr, 0, nullptr);
    WaitForSingleObject(hr.ready, 5000);
    HeapLock(ph);
    if (ch != ph) HeapLock(ch);
    SetEvent(hr.go);
    bool finished = WaitForSingleObject(hr.done, 5000) == WAIT_OBJECT_0;
    if (ch != ph) HeapUnlock(ch);
    HeapUnlock(ph);
    WaitForSingleObject(th, 5000);
    CloseHandle(th);
    check(finished, "crashText non alloca (finisce con l'heap bloccato)");
    check(finished && hr.len > 50 && count(std::string(hr.buf, (size_t)hr.len), " PID ") == 1, "…e la voce è composta");
#endif

    // 5. Un file che non si può aprire (tenuto da un altro in modo esclusivo): il filtro non cede e restituisce
    HANDLE ex = CreateFileW(crashPath().c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    LONG r = EXCEPTION_EXECUTE_HANDLER;
    if (ex != INVALID_HANDLE_VALUE) {
        EXCEPTION_RECORD er = {};
        er.ExceptionCode = 0xC0000005;
        er.ExceptionAddress = (void*)&crashHere;
        CONTEXT cx = {};
        EXCEPTION_POINTERS ep = { &er, &cx };
        r = crashFilter(&ep);
        CloseHandle(ex);
    }
    check(ex != INVALID_HANDLE_VALUE && r == EXCEPTION_CONTINUE_SEARCH, "file bloccato da un altro: il filtro torna senza scrivere");

    // 6. Un crash per pila esaurita (EXCEPTION_STACK_OVERFLOW, la ricorsione senza fine): il filtro ha pochissima pila e deve
    //    lasciare la sua voce lo stesso
    DeleteFileW(crashPath().c_str());
    DWORD pidPila = runChild(L"pila");
    s = readAll();
    char kp[64];
    _snprintf(kp, 63, " PID %lu ", (unsigned long)pidPila);
    check(count(s, "eccezione 0xC00000FD") == 1 && s.find(kp) != std::string::npos, "pila esaurita: il filtro scrive la sua voce");
    printf("-- il file (pila):\n%s--\n", s.c_str());

    // 7. Un secondo crash dentro il filtro, sullo stesso thread: rientra, e deve tornare subito senza toccare il file
    //    (a filtro già in corso su questo thread, g_crashBusy ha il suo id)
#ifndef PROVA_PRIMA
    {
        DeleteFileW(crashPath().c_str());
        EXCEPTION_RECORD er = {};
        er.ExceptionCode = 0xC0000005;
        er.ExceptionAddress = (void*)&crashHere;
        CONTEXT cx = {};
        EXCEPTION_POINTERS ep = { &er, &cx };
        InterlockedExchange(&g_crashBusy, (LONG)GetCurrentThreadId());
        LONG r2 = crashFilter(&ep);
        InterlockedExchange(&g_crashBusy, 0);
        check(r2 == EXCEPTION_CONTINUE_SEARCH && readAll().empty(), "rientro sullo stesso thread: torna subito, il file non cambia");
        crashHere();
        check(count(readAll(), "eccezione 0xC0000005") == 1, "…e dopo, il filtro scrive di nuovo (la guardia si è liberata)");
    }
#endif

    DeleteFileW(crashPath().c_str());
    printf("%s\n", g_fail ? "QUALCOSA NON VA" : "tutto bene");
    return g_fail ? 1 : 0;
}
