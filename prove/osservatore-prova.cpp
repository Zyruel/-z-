// [z]f — prova: la data della voce "." letta con FindFirstFileExW (come listing.cpp) è la stessa
// che l'osservatore legge dall'handle della cartella (GetFileInformationByHandleEx), e cambia
// subito quando nella cartella si crea, si rinomina o si elimina un file?
// Su questo si basa il controllo di watch.cpp per i cambiamenti tra la lettura e l'osservatore.
//
// Uso: build.bat prova prove\osservatore-prova.cpp
//      build\osservatore-prova.exe <cartella di prova>   (per la rete: \\server\condivisione\cartella;
//      \\localhost\C$ dalla sessione di Claude dà "percorso non trovato")
// La cartella deve esistere; la prova ci crea, rinomina ed elimina un file suo.
#include <windows.h>
#include <stdio.h>
#include <string>

static unsigned long long ft64(const FILETIME& t) { return ((unsigned long long)t.dwHighDateTime << 32) | t.dwLowDateTime; }

// La data di "." come la vede la lettura della lista (0: nessuna voce ".", come nella radice di un'unità)
static unsigned long long dotTime(const std::wstring& dir) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr,
                                FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return 0;
    unsigned long long t = 0;
    do {
        if (!wcscmp(fd.cFileName, L".")) { t = ft64(fd.ftLastWriteTime); break; }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return t;
}

// La data dall'handle aperto come in watch.cpp (watchOpen)
static unsigned long long handleTime(HANDLE d) {
    FILE_BASIC_INFO bi;
    if (!GetFileInformationByHandleEx(d, FileBasicInfo, &bi, sizeof bi)) return 0;
    return (unsigned long long)bi.LastWriteTime.QuadPart;
}

static int fails = 0;
static void check(const char* what, bool ok) {
    printf("%s %s\n", ok ? "OK  " : "NO  ", what);
    if (!ok) fails++;
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { printf("uso: osservatore-prova <cartella>\n"); return 2; }
    std::wstring dir = argv[1];
    while (dir.size() > 3 && dir.back() == L'\\') dir.pop_back();
    HANDLE d = CreateFileW(dir.c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
    if (d == INVALID_HANDLE_VALUE) { printf("cartella non aperta: %lu\n", GetLastError()); return 2; }

    unsigned long long t0 = dotTime(dir), h0 = handleTime(d);
    printf("\".\" %llu, handle %llu\n", t0, h0);
    check("la voce \".\" c'è", t0 != 0);
    check("\".\" e handle danno la stessa data", t0 == h0);
    {   // Quanto costa il confronto all'osservatore (una GetFileInformationByHandleEx sul suo thread)
        LARGE_INTEGER f, a0, a1;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&a0);
        for (int i = 0; i < 1000; i++) handleTime(d);
        QueryPerformanceCounter(&a1);
        printf("data dall'handle: %.2f us a chiamata (media di 1000)\n", (a1.QuadPart - a0.QuadPart) * 1e6 / f.QuadPart / 1000);
    }

    std::wstring f = dir + L"\\osservatore-prova.tmp", g = dir + L"\\osservatore-prova-2.tmp";
    DeleteFileW(f.c_str());
    DeleteFileW(g.c_str());
    Sleep(20);
    unsigned long long a = handleTime(d);
    HANDLE fh = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
    if (fh != INVALID_HANDLE_VALUE) CloseHandle(fh);
    unsigned long long b = handleTime(d), bd = dotTime(dir);
    check("creato un file: la data dall'handle cambia subito", b != a);
    check("creato un file: \".\" uguale all'handle", bd == b);

    Sleep(20);
    MoveFileW(f.c_str(), g.c_str());
    unsigned long long c = handleTime(d);
    check("rinominato: la data cambia", c != b);

    Sleep(20);
    MoveFileW(g.c_str(), (dir + L"\\OSSERVATORE-PROVA-2.tmp").c_str());
    unsigned long long c2 = handleTime(d);
    check("rinominato cambiando solo le maiuscole: la data cambia", c2 != c);
    g = dir + L"\\OSSERVATORE-PROVA-2.tmp";

    Sleep(20);
    fh = CreateFileW(g.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (fh != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(fh, "x", 1, &w, nullptr); CloseHandle(fh); }
    unsigned long long e = handleTime(d);
    printf("scritto dentro un file: la data %s (atteso: non cambia, lo dice l'osservatore)\n",
           e != c2 ? "cambia" : "non cambia");

    Sleep(20);
    DeleteFileW(g.c_str());
    unsigned long long z = handleTime(d);
    check("eliminato: la data cambia", z != e);
    check("dopo tutto, \".\" uguale all'handle", dotTime(dir) == z);

    CloseHandle(d);
    printf(fails ? "\n%d controlli NON passati\n" : "\ntutti i controlli passati\n", fails);
    return fails ? 1 : 0;
}
