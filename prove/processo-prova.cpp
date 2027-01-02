// Processi di prova per [z]t (prompt 073): chiudere, terminare, sospendere, priorità, affinità, albero.
// Le prove di [z]t agiscono solo su questi, mai sui processi di chi usa il PC: gli script li riconoscono dal
// nome (processo-prova.exe), z-t-dev dal percorso (solo quello nella sua cartella, app/z-t/devguard.cpp).
// Finiscono da soli dopo 15 minuti.
//
// Uso:  processo-prova.exe dorme|ignora|chiude|strumenti|albero|padre|famiglia
//   dorme   nessuna finestra, aspetta
//   ignora  una finestra "z-t prova ignora" che non si chiude con WM_CLOSE (chiede la conferma di [z]t)
//   chiude  una finestra "z-t prova chiude" che si chiude con WM_CLOSE (la chiusura gentile)
//   strumenti  come chiude, ma la finestra è di strumenti (WS_EX_TOOLWINDOW, come la barra delle applicazioni):
//           [z]t non le chiede di chiudersi, e passa subito alla conferma
//   albero  aspetta e lancia un figlio "albero2", che lancia un nipote "dorme": padre, figlio, nipote
//   padre <exe>  aspetta e lancia <exe> in "dorme": l'albero misto, con un figlio che non è di prova
//           (prove\zt-blocco-prova.py gli dà una sua copia)
//   erede   come chiude, ma a WM_CLOSE lancia prima un figlio "dorme": un figlio nato durante la chiusura
//   famiglia chiude|ignora [<file>]  la finestra di quel modo, e un figlio in "dorme": l'albero con e senza finestre;
//           il file lo tiene aperto solo il padre
//   tardi   come ignora, e un figlio in "dorme" ogni volta che compare build\processo-prova.nasci (poi il file
//           sparisce): un figlio nato dopo il primo Canc
//   modale  una finestra disattivata con un dialogo suo davanti, come un programma che chiede di salvare; a
//           WM_CLOSE a una delle due il processo finisce
//   proprietaria  una finestra visibile di proprietà di una invisibile (la finestra principale di certi programmi),
//           che si chiude con WM_CLOSE
//   protetto [chiude|ignora]  come dorme (o con la finestra di quel modo), ma nessuno può terminarlo,
//           sospenderlo, cambiargli priorità e affinità: il caso "accesso negato". Finisce quando esiste build\processo-prova.fine
//   servizio <nome> [avvio=<ms>] [arresto=<ms>] [cade=<ms>]  un servizio di Windows (prove\zt-diritti-prova.py, che lo
//           crea e lo toglie, coi diritti): ci mette 2 s, o i ms dati, ad avviarsi e a fermarsi, così si vede «Avvio…» e
//           «Arresto…»; con cade si ferma da solo dopo quei ms, con l'errore 1067
//   lampo   60 ms di CPU e finisce, tra due letture;  soffio  1,6 s senza CPU: in tabella per una o due letture
//   brevi <modo> <quanti al secondo> <secondi>  lancia processi di quel modo (al massimo 15 s), poi finisce
//   cornice  una finestra della classe delle cornici delle app di Windows, vuota;  cuore <hwnd>  ci mette dentro la
//           finestra dell'app, di un altro processo (prove\zt-letture-prova.py)
//   blocca <cartella>  come dorme, con la cartella letta da un ReadDirectoryChangesW sincrono che non torna
//           finché nessuno la cambia: chi chiede il nome di quell'handle aspetta il lock dell'oggetto (232)
//   tiene <file o cartella>  come dorme, con quel percorso aperto (e condiviso);  carica <dll>  come dorme, con quella
//           DLL caricata;  muto  come dorme, ma non si apre per leggerne handle e moduli (prove\zt-aperti-prova.py)
//
// Compilare (da Bash, nella cartella del progetto):  cmd //c '.\build.bat prova prove\processo-prova.cpp user32.lib advapi32.lib'
#define NOMINMAX
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#include <wchar.h>
#include <algorithm>

static const wchar_t* g_mode = L"dorme";
static void spawn(const wchar_t* mode, const wchar_t* other = nullptr);

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_CLOSE) {
        if (!wcscmp(g_mode, L"ignora")) return 0; // non si chiude: serve terminarlo
        if (!wcscmp(g_mode, L"erede")) spawn(L"dorme"); // chiudendosi lascia un figlio
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, w, l);
}

// other: un altro exe al posto di questo (il figlio di "padre")
static void spawn(const wchar_t* mode, const wchar_t* other) {
    wchar_t exe[MAX_PATH * 2], cmd[MAX_PATH * 2 + 32];
    GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
    if (other) wcscpy_s(exe, other);
    _snwprintf_s(cmd, _TRUNCATE, L"\"%s\" %s", exe, mode);
    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
}

// Il file che dice di finire (lo crea prove\zt-prova.py "fine"): un processo "protetto" non si può
// terminare da fuori, ed è il solo modo di toglierlo prima dei 15 minuti
static bool stopFile() {
    wchar_t exe[MAX_PATH * 2];
    GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
    wchar_t* dot = wcsrchr(exe, L'.');
    if (dot) *dot = 0;
    wcscat_s(exe, L".fine");
    return GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES;
}

// "protetto": il processo non concede a nessuno di terminarlo, sospenderlo e cambiargli priorità e affinità
// (la DACL del suo oggetto); si apre per leggerne i dati: il caso "accesso negato" di [z]t senza toccare i processi di nessuno
static void protect() {
    SID_IDENTIFIER_AUTHORITY world = SECURITY_WORLD_SID_AUTHORITY;
    PSID everyone = nullptr;
    if (!AllocateAndInitializeSid(&world, 1, SECURITY_WORLD_RID, 0, 0, 0, 0, 0, 0, 0, &everyone)) return;
    EXPLICIT_ACCESSW ea = {};
    // Solo una ACE che concede il resto: con una sola ACE di rifiuto non si aprirebbe nemmeno per leggerlo
    ea.grfAccessPermissions = PROCESS_ALL_ACCESS & ~(PROCESS_TERMINATE | PROCESS_SUSPEND_RESUME | PROCESS_SET_INFORMATION | PROCESS_SET_QUOTA);
    ea.grfAccessMode = GRANT_ACCESS;
    ea.grfInheritance = NO_INHERITANCE;
    ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
    ea.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
    ea.Trustee.ptstrName = (LPWSTR)everyone;
    PACL acl = nullptr;
    if (SetEntriesInAclW(1, &ea, nullptr, &acl) == ERROR_SUCCESS)
        SetSecurityInfo(GetCurrentProcess(), SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, acl, nullptr);
}

// Il file che fa nascere un figlio al processo "tardi" (prove\zt-blocco-prova.py)
static bool bornFile() {
    wchar_t exe[MAX_PATH * 2];
    GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
    wchar_t* dot = wcsrchr(exe, L'.');
    if (dot) *dot = 0;
    wcscat_s(exe, L".nasci");
    return DeleteFileW(exe) != FALSE;
}

// "blocca": il thread resta dentro la lettura sincrona (l'handle è aperto senza FILE_FLAG_OVERLAPPED), e con
// lui resta preso il lock dell'oggetto file. Finisce col processo
static DWORD WINAPI watchDir(void* dir) {
    BYTE buf[1024];
    DWORD got;
    while (ReadDirectoryChangesW((HANDLE)dir, buf, sizeof(buf), FALSE, FILE_NOTIFY_CHANGE_FILE_NAME, &got, nullptr, nullptr)) {}
    return 0;
}

static void block(const wchar_t* path) {
    HANDLE dir = CreateFileW(path, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                             OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (dir == INVALID_HANDLE_VALUE) return;
    HANDLE t = CreateThread(nullptr, 0, watchDir, dir, 0, nullptr);
    if (t) CloseHandle(t);
}

// "muto": il processo si conosce, e si termina, ma non si apre per copiarne gli handle né per leggerne i moduli, come
// uno di un altro utente o protetto da Windows
static void mute() {
    PACL acl = nullptr;
    wchar_t everyone[] = L"S-1-1-0";
    PSID sid = nullptr;
    if (!ConvertStringSidToSidW(everyone, &sid)) return;
    EXPLICIT_ACCESSW ea = {};
    ea.grfAccessPermissions = PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE | SYNCHRONIZE;
    ea.grfAccessMode = GRANT_ACCESS;
    ea.Trustee.TrusteeForm = TRUSTEE_IS_SID;
    ea.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
    ea.Trustee.ptstrName = (LPWSTR)sid;
    if (SetEntriesInAclW(1, &ea, nullptr, &acl) == ERROR_SUCCESS)
        SetSecurityInfo(GetCurrentProcess(), SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, nullptr, nullptr, acl, nullptr);
}

// Un servizio finto: i 2 s di START_PENDING e STOP_PENDING fanno vedere a [z]t i passaggi. Finisce con Ferma, dopo
// 15 minuti o quando esiste il file che dice di finire
static SERVICE_STATUS_HANDLE g_svcStatus;
static HANDLE g_svcStop;
static DWORD svcArg(const wchar_t* key, DWORD none) { // "chiave=ms" dopo il nome, nella riga di comando del servizio
    for (int i = 3; i < __argc; i++) if (!wcsncmp(__wargv[i], key, wcslen(key))) return (DWORD)_wtoi(__wargv[i] + wcslen(key));
    return none;
}
static void svcState(DWORD state, DWORD exit = 0) {
    SERVICE_STATUS s = { SERVICE_WIN32_OWN_PROCESS, state, state == SERVICE_RUNNING ? (DWORD)SERVICE_ACCEPT_STOP : 0u, exit, 0, 0, 0 };
    s.dwWaitHint = 10000;
    SetServiceStatus(g_svcStatus, &s);
}
static DWORD WINAPI svcControl(DWORD control, DWORD, void*, void*) {
    if (control == SERVICE_CONTROL_STOP) { svcState(SERVICE_STOP_PENDING); SetEvent(g_svcStop); }
    return NO_ERROR;
}
static void WINAPI svcMain(DWORD, LPWSTR* argv) {
    g_svcStatus = RegisterServiceCtrlHandlerExW(argv[0], svcControl, nullptr);
    g_svcStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_svcStatus || !g_svcStop) return;
    svcState(SERVICE_START_PENDING);
    Sleep(svcArg(L"avvio=", 2000));
    svcState(SERVICE_RUNNING);
    if (const DWORD fall = svcArg(L"cade=", 0)) {
        Sleep(fall);
        svcState(SERVICE_STOPPED, ERROR_PROCESS_ABORTED);
        return;
    }
    for (ULONGLONG until = GetTickCount64() + 15 * 60 * 1000; GetTickCount64() < until && !stopFile();)
        if (WaitForSingleObject(g_svcStop, 500) == WAIT_OBJECT_0) break;
    svcState(SERVICE_STOP_PENDING);
    Sleep(svcArg(L"arresto=", 2000));
    svcState(SERVICE_STOPPED);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    if (__argc > 1) g_mode = __wargv[1];
    if (!wcscmp(g_mode, L"servizio") && __argc > 2) {
        SERVICE_TABLE_ENTRYW table[] = { { __wargv[2], svcMain }, { nullptr, nullptr } };
        return StartServiceCtrlDispatcherW(table) ? 0 : 1; // lanciato a mano: non è un servizio, esce
    }
    if (!wcscmp(g_mode, L"protetto")) {
        protect();
        if (__argc > 2) g_mode = __wargv[2]; // con la finestra di quel modo (chiude, ignora)
    }
    if (!wcscmp(g_mode, L"blocca") && __argc > 2) block(__wargv[2]);
    if (!wcscmp(g_mode, L"muto")) mute();
    if (!wcscmp(g_mode, L"carica") && __argc > 2 && !LoadLibraryExW(__wargv[2], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH)) return 2;
    const int held = !wcscmp(g_mode, L"tiene") ? 2 : !wcscmp(g_mode, L"famiglia") ? 3 : 0; // l'argomento con il percorso da tenere
    if (held && __argc > held && // l'handle resta aperto finché il processo vive, e i figli non lo ereditano
        CreateFileW(__wargv[held], GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                    FILE_FLAG_BACKUP_SEMANTICS, nullptr) == INVALID_HANDLE_VALUE) return 2;
    if (!wcscmp(g_mode, L"lampo")) { // 60 ms di CPU, poi finisce: troppo breve per essere in due letture
        for (ULONGLONG until = GetTickCount64() + 60; GetTickCount64() < until;) {}
        return 0;
    }
    if (!wcscmp(g_mode, L"soffio")) { Sleep(1600); return 0; } // in tabella per una o due letture, senza CPU
    if (!wcscmp(g_mode, L"brevi") && __argc > 4) { // brevi <modo> <quanti al secondo> <secondi>
        const int each = (std::max)(1, 1000 / (std::max)(1, _wtoi(__wargv[3])));
        const ULONGLONG from = GetTickCount64(), until = from + (ULONGLONG)(std::min)(15, _wtoi(__wargv[4])) * 1000;
        for (ULONGLONG next = from; GetTickCount64() < until; next += (ULONGLONG)each) {
            spawn(__wargv[2]);
            const ULONGLONG t = GetTickCount64();
            if (next > t) Sleep((DWORD)(next - t));
        }
        return 0;
    }
    if (!wcscmp(g_mode, L"cornice") || (!wcscmp(g_mode, L"cuore") && __argc > 2)) { // un'app di Windows: la cornice è di un processo, ciò che contiene di un altro
        const bool frame = !wcscmp(g_mode, L"cornice");
        const wchar_t* cls = frame ? L"ApplicationFrameWindow" : L"Windows.UI.Core.CoreWindow";
        WNDCLASSW wc = {};
        wc.lpfnWndProc = proc;
        wc.hInstance = inst;
        wc.lpszClassName = cls;
        RegisterClassW(&wc);
        HWND in = frame ? nullptr : (HWND)(ULONG_PTR)_wcstoui64(__wargv[2], nullptr, 10);
        HWND w = CreateWindowExW(0, cls, L"z-t prova cornice", frame ? WS_OVERLAPPEDWINDOW : WS_CHILD | WS_VISIBLE, 40, 40, 260, 120, in, nullptr, inst, nullptr);
        if (frame) SetWindowPos(w, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        MSG m;
        for (ULONGLONG until = GetTickCount64() + 5 * 60 * 1000; GetTickCount64() < until && IsWindow(w);) {
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
                if (m.message == WM_QUIT) return 0;
                DispatchMessageW(&m);
            }
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 200, QS_ALLINPUT);
        }
        return 0;
    }
    if (!wcscmp(g_mode, L"albero")) spawn(L"albero2");
    else if (!wcscmp(g_mode, L"albero2")) spawn(L"dorme");
    else if (!wcscmp(g_mode, L"padre") && __argc > 2) spawn(L"dorme", __wargv[2]);
    else if (!wcscmp(g_mode, L"famiglia") && __argc > 2) { spawn(L"dorme"); g_mode = __wargv[2]; }
    const bool tool = !wcscmp(g_mode, L"strumenti"), late = !wcscmp(g_mode, L"tardi");
    const bool modal = !wcscmp(g_mode, L"modale"), owned = !wcscmp(g_mode, L"proprietaria");
    if (late) g_mode = L"ignora";
    if (tool || modal || owned || !wcscmp(g_mode, L"ignora") || !wcscmp(g_mode, L"chiude") || !wcscmp(g_mode, L"erede")) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = proc;
        wc.hInstance = inst;
        wc.lpszClassName = L"zt-prova";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassW(&wc);
        HWND owner = owned ? CreateWindowExW(0, L"zt-prova", L"z-t prova nascosta", WS_OVERLAPPEDWINDOW, 40, 40, 260, 120, nullptr, nullptr, inst, nullptr) : nullptr;
        HWND main = CreateWindowExW(tool ? WS_EX_TOOLWINDOW : 0, L"zt-prova", !wcscmp(g_mode, L"ignora") ? L"z-t prova ignora" : L"z-t prova chiude", WS_OVERLAPPEDWINDOW,
                                    40, 40, 260, 120, owner, nullptr, inst, nullptr);
        // Visibile ma in fondo e senza attivarsi: non prende il fuoco a chi usa il PC
        auto show = [](HWND h) { SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); };
        show(main);
        if (modal) { // il dialogo davanti, e la finestra sotto disattivata
            show(CreateWindowExW(0, L"zt-prova", L"z-t prova dialogo", WS_OVERLAPPEDWINDOW, 80, 80, 200, 90, main, nullptr, inst, nullptr));
            EnableWindow(main, FALSE);
        }
        ULONGLONG until = GetTickCount64() + 15 * 60 * 1000;
        MSG m;
        for (;;) { // ogni mezzo secondo si guarda il file che dice di finire
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
                if (m.message == WM_QUIT) return 0;
                TranslateMessage(&m);
                DispatchMessageW(&m);
            }
            if (GetTickCount64() > until || stopFile()) return 0;
            if (late && bornFile()) spawn(L"dorme");
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 500, QS_ALLINPUT);
        }
    }
    for (ULONGLONG until = GetTickCount64() + 15 * 60 * 1000; GetTickCount64() < until && !stopFile();) Sleep(500);
    return 0;
}
