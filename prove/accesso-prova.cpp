// [z]f — prova: che cosa riceve l'osservatore di una cartella (watch.cpp) quando si leggono le sue
// sottocartelle, e se la notifica dice qualcosa che la lettura della cartella non aveva. Con
// ReadDirectoryChangesExW e le informazioni estese la notifica porta attributi e data di scrittura
// della sottocartella; seenAsListed li confronta con la lettura (come farebbe la lista).
// Il 4/12: l'ora dell'ultimo accesso da sola non dà notifiche; una sottocartella appena scritta
// ("foto" di prove\cartella.sh) la dà al primo accesso, di solito con la data di scrittura che la
// lettura aveva indietro (NTFS aggiorna la copia nella cartella sopra solo allora: la rilettura
// serve), a volte uguale (accesso-a qui: 1 volta su 3). Un
// attributo cambiato, anche dalla compressione (che non sposta l'ora di cambio), arriva; un file
// creato dentro una sottocartella non arriva all'osservatore della cartella sopra.
// ARCHITETTURA, "Sottocartelle appena scritte".
//
// Uso: build.bat prova prove\accesso-prova.cpp user32.lib
//      build\accesso-prova.exe <cartella di prova>
// La cartella deve esistere; la prova ci crea e poi elimina due sottocartelle sue.
//      build\accesso-prova.exe <cartella> --osserva <s>
// Mostra per s secondi ogni notifica estesa, confrontata con la lettura fatta all'inizio (per
// vedere che cosa arriva mentre [z]f apre la cartella).
#include <windows.h>
#include <winioctl.h>
#include <stdio.h>
#include <map>
#include <string>

static int fails = 0;
static void check(const char* what, bool ok) {
    printf("%s %s\n", ok ? "OK  " : "NO  ", what);
    if (!ok) fails++;
}

// La stessa struttura di FILE_NOTIFY_EXTENDED_INFORMATION (winnt.h, Windows 10 1709+)
struct NotifyEx {
    DWORD NextEntryOffset, Action;
    LARGE_INTEGER CreationTime, LastModificationTime, LastChangeTime, LastAccessTime, AllocatedLength, FileSize;
    DWORD FileAttributes, ReparsePointTag;
    LARGE_INTEGER FileId, ParentFileId;
    DWORD FileNameLength;
    WCHAR FileName[1];
};
typedef BOOL(WINAPI* PFN_RDCEx)(HANDLE, LPVOID, DWORD, BOOL, DWORD, LPDWORD, LPOVERLAPPED, LPOVERLAPPED_COMPLETION_ROUTINE, int);

// La lettura della cartella, come listing.cpp: attributi e data di scrittura per nome (in minuscolo)
struct Seen { DWORD attr; unsigned long long mtime; };
typedef std::map<std::wstring, Seen> Snap;
static std::wstring lower(std::wstring s) {
    if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}
static Snap snapshot(const std::wstring& dir) {
    Snap s;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) return s;
    do {
        s[lower(fd.cFileName)] = { fd.dwFileAttributes,
                                   ((unsigned long long)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime };
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return s;
}

// La regola di watch.cpp: solo "modificato" su cartelle, e ognuna come nella lettura
static bool seenAsListed(const unsigned char* q, DWORD bytes, const Snap& snap) {
    if (!bytes) return false;
    for (;;) {
        const NotifyEx* fi = (const NotifyEx*)q;
        if (fi->Action != FILE_ACTION_MODIFIED || !(fi->FileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return false;
        auto it = snap.find(lower(std::wstring(fi->FileName, fi->FileNameLength / sizeof(wchar_t))));
        if (it == snap.end() || it->second.attr != fi->FileAttributes ||
            it->second.mtime != (unsigned long long)fi->LastModificationTime.QuadPart)
            return false;
        if (!fi->NextEntryOffset) return true;
        q += fi->NextEntryOffset;
    }
}

static long long nowFt() {
    FILETIME t;
    GetSystemTimeAsFileTime(&t);
    return ((long long)t.dwHighDateTime << 32) | t.dwLowDateTime;
}

static void listDir(const std::wstring& p) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW((p + L"\\*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) return;
    while (FindNextFileW(h, &fd)) {}
    FindClose(h);
}

// Comprime (o no) una cartella come compact /c: un attributo che cambia senza SetFileAttributes
static bool compress(const std::wstring& p, bool on) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    USHORT fmt = on ? COMPRESSION_FORMAT_DEFAULT : COMPRESSION_FORMAT_NONE;
    DWORD r;
    BOOL ok = DeviceIoControl(h, FSCTL_SET_COMPRESSION, &fmt, sizeof fmt, nullptr, 0, &r, nullptr);
    CloseHandle(h);
    return ok != 0;
}

struct Watch {
    HANDLE dir = INVALID_HANDLE_VALUE;
    OVERLAPPED ov = {};
    alignas(8) unsigned char buf[64 * 1024];
    PFN_RDCEx rdc = nullptr;
    bool arm() {
        ResetEvent(ov.hEvent);
        const DWORD filter = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_SIZE |
                             FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_ATTRIBUTES; // come watch.cpp
        return rdc(dir, buf, sizeof buf, FALSE, filter, nullptr, &ov, nullptr, 2 /* ReadDirectoryNotifyExtendedInformation */) != 0;
    }
    // Le notifiche arrivate entro ms (0 byte: nessuna, e la lettura resta armata)
    DWORD wait(DWORD ms) {
        DWORD bytes = 0;
        if (WaitForSingleObject(ov.hEvent, ms) != WAIT_OBJECT_0) return 0;
        GetOverlappedResult(dir, &ov, &bytes, FALSE);
        return bytes;
    }
};

static void dump(const unsigned char* q, DWORD bytes, long long t0) {
    if (!bytes) { printf("     (nessuna notifica)\n"); return; }
    for (;;) {
        const NotifyEx* fi = (const NotifyEx*)q;
        printf("     azione %lu %.*ls  attributi %04lx  scrittura %+.2f s  cambio %+.2f s  accesso %+.2f s\n", fi->Action,
               (int)(fi->FileNameLength / 2), fi->FileName, fi->FileAttributes, (fi->LastModificationTime.QuadPart - t0) / 1e7,
               (fi->LastChangeTime.QuadPart - t0) / 1e7, (fi->LastAccessTime.QuadPart - t0) / 1e7);
        if (!fi->NextEntryOffset) break;
        q += fi->NextEntryOffset;
    }
}

int wmain(int argc, wchar_t** argv) {
    bool watchOnly = argc > 2 && !wcscmp(argv[2], L"--osserva");
    if (argc < 2 || argc == 3 || argc > 4 || (argc == 4 && (!watchOnly || _wtoi(argv[3]) <= 0))) {
        printf("uso: accesso-prova <cartella> [--osserva <secondi>]\n");
        return 2;
    }
    std::wstring root = argv[1];
    while (!root.empty() && root.back() == L'\\') root.pop_back();
    std::wstring a = root + L"\\accesso-a", b = root + L"\\accesso-b";
    if (!watchOnly) {
        CreateDirectoryW(a.c_str(), nullptr);
        CreateDirectoryW(b.c_str(), nullptr);
        CloseHandle(CreateFileW((a + L"\\x.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr));
        // Appena create, la prima lettura aggiorna l'ultimo accesso (il 4/12 portarlo indietro con
        // SetFileTime non dava la notifica)
        Sleep(1000);
    }

    // Prima la lettura, poi l'osservatore: come [z]f (onListing → startWatch)
    Snap snap = snapshot(root);
    static Watch w;
    w.rdc = (PFN_RDCEx)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "ReadDirectoryChangesExW");
    w.dir = CreateFileW(root.c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
    w.ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    long long t0 = nowFt();
    check("ReadDirectoryChangesExW con le informazioni estese", w.rdc && w.dir != INVALID_HANDLE_VALUE && w.arm());

    if (watchOnly && !fails) {
        ULONGLONG end = GetTickCount64() + _wtoi(argv[3]) * 1000ULL;
        while (GetTickCount64() < end) {
            DWORD n = w.wait((DWORD)(end - GetTickCount64()));
            if (!n) continue;
            printf("  %+.2f s, %s:\n", (nowFt() - t0) / 1e7, seenAsListed(w.buf, n, snap) ? "solo lette" : "si rilegge");
            dump(w.buf, n, t0);
            for (const unsigned char* q = w.buf;;) { // che cosa diceva la lettura di queste voci
                const NotifyEx* fi = (const NotifyEx*)q;
                auto it = snap.find(lower(std::wstring(fi->FileName, fi->FileNameLength / sizeof(wchar_t))));
                if (it == snap.end()) printf("     lettura: %.*ls non c'era\n", (int)(fi->FileNameLength / 2), fi->FileName);
                else printf("     lettura: %.*ls  attributi %04lx  scrittura %+.4f s rispetto alla notifica\n",
                            (int)(fi->FileNameLength / 2), fi->FileName, it->second.attr,
                            ((long long)it->second.mtime - fi->LastModificationTime.QuadPart) / 1e7);
                if (!fi->NextEntryOffset) break;
                q += fi->NextEntryOffset;
            }
            w.arm();
        }
    } else if (!fails) {
        listDir(a); // solo lettura: aggiorna l'ultimo accesso
        DWORD n = w.wait(5000);
        printf("  elencata accesso-a:\n");
        dump(w.buf, n, t0);
        // Tutti e due i casi sono possibili (il 4/12: 1 volta su 3 uguale): solo da guardare
        if (n) printf("     %s\n", seenAsListed(w.buf, n, snap) ? "uguale alla lettura: la rilettura non cambierebbe niente"
                                                                  : "diversa dalla lettura: la rilettura porta la data vera");
        else printf("     nessuna notifica: qui l'ultimo accesso non si aggiorna (disablelastaccess = 1 o 3?)\n");
        if (n) w.arm();

        // Non arriva a questo osservatore (il 4/12, nemmeno in 60 s): se arriva, deve rileggere
        CloseHandle(CreateFileW((b + L"\\nuovo.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr));
        n = w.wait(5000);
        printf("  creato un file in accesso-b:\n");
        dump(w.buf, n, t0);
        check("un file creato dentro: nessuna notifica, o si rilegge", !n || !seenAsListed(w.buf, n, snap));
        if (n) w.arm();

        SetFileAttributesW(a.c_str(), FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY);
        n = w.wait(5000);
        printf("  attributo di accesso-a cambiato:\n");
        dump(w.buf, n, t0);
        check("un attributo cambiato: arriva e si rilegge", n && !seenAsListed(w.buf, n, snap));
        if (n) w.arm();
        SetFileAttributesW(a.c_str(), FILE_ATTRIBUTE_DIRECTORY);
        Sleep(200);
        if (w.wait(1000)) w.arm(); // il ritorno all'attributo di prima

        // La compressione cambia un attributo senza spostare l'ora di cambio (4/12, compact /c)
        bool comp = compress(b, true);
        n = comp ? w.wait(5000) : 0;
        printf("  accesso-b compressa:\n");
        dump(w.buf, n, t0);
        if (comp) check("una cartella compressa: arriva e si rilegge", n && !seenAsListed(w.buf, n, snap));
        else printf("     compressione non riuscita (file system senza compressione?)\n");
        compress(b, false);
    }

    CancelIoEx(w.dir, &w.ov);
    if (w.dir != INVALID_HANDLE_VALUE) CloseHandle(w.dir);
    if (!watchOnly) { // anche dopo un errore: la cartella di prova resta com'era
        DeleteFileW((a + L"\\x.txt").c_str());
        DeleteFileW((b + L"\\nuovo.txt").c_str());
        RemoveDirectoryW(a.c_str());
        RemoveDirectoryW(b.c_str());
    }
    printf(fails ? "\n%d prove NON passate\n" : "\ntutto bene\n", fails);
    return fails ? 1 : 0;
}
