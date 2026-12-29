// [z]f — la build di prova (z-f-dev) modifica i file solo sotto %LOCALAPPDATA%\Temp\z-f-prova\: il 28/12/2026 uno
// script di prova ha mandato nel Cestino una cartella vera, e il controllo negli script non basta. Tutto sotto ZF_DEV:
// in z-f.exe non resta niente.
// La domanda si fa subito prima di scrivere (fileops.cpp, shell.cpp, drag.cpp), sui thread di lavoro: apre le
// cartelle. Al thread dell'interfaccia (Taglia, trascinamento) resta ciò che la lettura della cartella ha già saputo
// (Listing::devInside). --file-veri la spegne, per quel processo soltanto (main.cpp): niente variabili d'ambiente, che
// gli script erediterebbero, e il riavvio non lo passa.

#ifdef ZF_DEV
static bool g_devRealFiles = false;            // --file-veri
static thread_local bool t_devRefused = false; // il lavoro di questo thread ha rifiutato una modifica: l'esito lo dice
static const wchar_t* const kDevRefused = L"Build di prova: fuori dalla cartella delle prove non si modifica niente";
static const wchar_t* const kDevNoMove = L"Build di prova: fuori dalla cartella delle prove il trascinamento non sposta";

static std::wstring longPath(const std::wstring& p); // listing.cpp

// Il segno del rifiuto e la riga nel registro, senza percorso
static void devRefuse() {
    t_devRefused = true;
    hitchLog("prova: modifica fuori dalla cartella delle prove rifiutata", 0, 0);
}

// La radice, chiesta a Windows e non alla variabile d'ambiente
static const std::wstring& devRoot() {
    static const std::wstring root = [] {
        std::wstring r;
        PWSTR p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p)) && p)
            r = std::wstring(p) + L"\\Temp\\z-f-prova";
        CoTaskMemFree(p);
        return r;
    }();
    return root;
}

// Chi è una voce: volume e numero del file, gli stessi da una lettera, da \\?\ e da \\localhost\C$. truePath, se
// chiesto: dove porta davvero (giunzioni, collegamenti, nomi 8.3 e maiuscole risolti)
struct DevId { DWORD volume = 0, attr = 0, links = 0; uint64_t index = 0; };
static bool devOpen(const std::wstring& p, DevId& id, std::wstring* truePath = nullptr) {
    HANDLE h = CreateFileW(longPath(p).c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION fi = {};
    bool ok = GetFileInformationByHandle(h, &fi) != 0;
    if (ok && truePath) {
        std::vector<wchar_t> buf(32768);
        const DWORD n = GetFinalPathNameByHandleW(h, buf.data(), (DWORD)buf.size(), FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
        ok = n > 0 && n < buf.size();
        if (ok) truePath->assign(buf.data(), n);
    }
    CloseHandle(h);
    id.volume = fi.dwVolumeSerialNumber;
    id.attr = fi.dwFileAttributes;
    id.links = fi.nNumberOfLinks;
    id.index = ((uint64_t)fi.nFileIndexHigh << 32) | fi.nFileIndexLow;
    return ok && id.index != 0;
}

// Un percorso intero senza nomi che finiscono con punto o spazio: Windows li toglierebbe in alcune chiamate e non in
// altre, e si giudicherebbe una cartella diversa da quella scritta. Nemmeno «file:nome» (i due punti solo dopo la
// lettera dell'unità): scrive dentro il file, che con un collegamento sta anche altrove
static bool devPathPlain(const std::wstring& p) {
    const bool drive = p.size() >= 3 && p[1] == L':' && p[2] == L'\\';
    const bool unc = p.size() > 2 && p[0] == L'\\' && p[1] == L'\\';
    if (!drive && !unc) return false;
    for (size_t a = 0; a < p.size();) {
        size_t b = p.find(L'\\', a);
        if (b == std::wstring::npos) b = p.size();
        const std::wstring_view c(p.data() + a, b - a);
        if (!c.empty() && (c.back() == L'.' || c.back() == L' ') && c != L"." && c != L"..") return false;
        if (c.find(L':') != std::wstring_view::npos && !(c.size() == 2 && c[1] == L':')) return false;
        a = b + 1;
    }
    return true;
}

// La cartella dir è la radice o sta sotto, guardando dove porta davvero. Si risale il percorso vero confrontando chi
// è ogni cartella, non il testo. Su una condivisione dello stesso PC la risalita si ferma alla radice della
// condivisione: valgono anche le cartelle figlie della radice (prove\rete.ps1 condivide z-f-prova\condivisa). Se
// qualcosa non si riesce a sapere, no
static bool devDirInRoot(const std::wstring& dir) {
    if (!devPathPlain(dir) || devRoot().empty()) return false;
    DevId root, id;
    std::wstring t;
    // La radice non deve essere essa stessa un collegamento: porterebbe il permesso dove punta
    const DWORD ra = GetFileAttributesW(longPath(devRoot()).c_str());
    if (ra == INVALID_FILE_ATTRIBUTES || (ra & FILE_ATTRIBUTE_REPARSE_POINT)) return false;
    if (!devOpen(devRoot(), root) || !devOpen(dir, id, &t) || !(id.attr & FILE_ATTRIBUTE_DIRECTORY)) return false;
    std::vector<DevId> roots{ root };
    if (t.compare(0, 8, L"\\\\?\\UNC\\") == 0) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(longPath(devRoot() + L"\\*").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
                    !wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
                    continue;
                DevId child;
                if (devOpen(devRoot() + L"\\" + fd.cFileName, child)) roots.push_back(child);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
    for (;;) {
        // Una «cartella collegamento» di Windows (target.lnk con desktop.ini): la shell scrive dove porta il
        // collegamento, non dentro. Basta il collegamento: in dubbio no
        if (GetFileAttributesW(longPath(t + L"\\target.lnk").c_str()) != INVALID_FILE_ATTRIBUTES) return false;
        for (const DevId& r : roots)
            if (r.volume == id.volume && r.index == id.index) return true;
        const size_t k = t.find_last_of(L'\\');
        if (k == std::wstring::npos || k < 4) return false;
        t.resize(k);
        if (!devOpen(t, id)) return false;
    }
}

// Dove porta un collegamento (giunzione, simbolico) è sotto la radice
static bool devTargetInRoot(const std::wstring& p) {
    DevId id;
    std::wstring t;
    if (!devOpen(p, id, &t)) return false;
    if (id.attr & FILE_ATTRIBUTE_DIRECTORY) return devDirInRoot(t);
    const size_t k = t.find_last_of(L'\\');
    return k != std::wstring::npos && devDirInRoot(t.substr(0, k));
}

// Dentro la cartella non ci sono collegamenti che portano fuori, né file con altri nomi (collegamenti fisici): unendo
// una copia o uno spostamento a una cartella che c'è già la shell ci passerebbe dentro, o li riscriverebbe. Vale anche
// oltre i collegamenti che restano dentro: la shell li passa, e il secondo può portare fuori
static bool devTreeInRoot(const std::wstring& dir) {
    std::vector<std::wstring> todo{ dir };
    std::vector<DevId> seen; // le cartelle raggiunte da un collegamento, una volta sola: un anello non gira per sempre
    while (!todo.empty()) {
        const std::wstring d = std::move(todo.back());
        todo.pop_back();
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(longPath(d + L"\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return false;
        bool ok = true;
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
            const std::wstring p = d + L"\\" + fd.cFileName;
            DevId id; // devOpen segue il collegamento: chi è e quanti nomi ha ciò che sta in fondo
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                ok = devTargetInRoot(p) && devOpen(p, id);
                if (!ok) break;
                if (!(id.attr & FILE_ATTRIBUTE_DIRECTORY)) ok = id.links <= 1;
                else if (std::none_of(seen.begin(), seen.end(),
                                      [&](const DevId& s) { return s.volume == id.volume && s.index == id.index; })) {
                    seen.push_back(id);
                    todo.push_back(p);
                }
            }
            else if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) todo.push_back(p);
            else ok = devOpen(p, id) && id.links <= 1;
        } while (ok && FindNextFileW(h, &fd));
        FindClose(h);
        if (!ok) return false;
    }
    return true;
}

// Si può modificare la voce path? Conta la cartella che la contiene, quindi la radice stessa no. into: si scrive dentro
// la voce (una destinazione): se c'è già, conta anche dove porta se è un collegamento, che un file non abbia altri nomi
// (collegamento fisico) e che in una cartella non ci siano collegamenti verso fuori
static bool devWritable(const std::wstring& path, bool into) {
    const size_t k = path.find_last_of(L'\\');
    if (!devPathPlain(path) || k == std::wstring::npos || k + 1 >= path.size()) return false;
    const wchar_t* leaf = path.c_str() + k + 1;
    if (!wcscmp(leaf, L".") || !wcscmp(leaf, L"..")) return false; // non è una voce di quella cartella
    if (!devDirInRoot(k == 2 ? path.substr(0, 3) : path.substr(0, k))) return false;
    if (!into) return true;
    const DWORD a = GetFileAttributesW(longPath(path).c_str());
    if (a == INVALID_FILE_ATTRIBUTES) {
        const DWORD e = GetLastError();
        return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
    }
    if ((a & FILE_ATTRIBUTE_REPARSE_POINT) && !devTargetInRoot(path)) return false;
    if (a & FILE_ATTRIBUTE_DIRECTORY) return devTreeInRoot(path);
    DevId id;
    return devOpen(path, id) && id.links <= 1;
}

// La domanda da fare subito prima di scrivere: un no lascia il segno e la riga nel registro
static bool devAllowed(const std::wstring& path, bool into = false) {
    if (g_devRealFiles || devWritable(path, into)) return true;
    devRefuse();
    return false;
}

// Il posto di un elemento nel Cestino: un $R… subito sotto $Recycle.Bin\<utente> di un'unità. Un ripristino lo toglie
// da lì, e annulla.txt è un file di testo: con un'origine altrove sposterebbe il file che c'è scritto
static bool devBinItem(const std::wstring& p) {
    if (!devPathPlain(p) || p.size() < 18 || p[1] != L':' || _wcsnicmp(p.c_str() + 2, L"\\$Recycle.Bin\\S-", 16) != 0)
        return false;
    const size_t k = p.find(L'\\', 16);
    return k != std::wstring::npos && p.compare(k, 3, L"\\$R") == 0 && p.find(L'\\', k + 1) == std::wstring::npos;
}

// Per Listing::devInside, sul thread della lettura. Prima il testo: fuori dalla radice non si apre niente, e il dubbio
// (un percorso scritto in altro modo) finisce dal lato del rifiuto. Il testo dalla variabile d'ambiente, per non
// caricare shell32 alla prima lettura (le misure d'avvio si fanno anche con la build di prova): chi è dentro lo decide
// poi devDirInRoot con la radice chiesta a Windows
static bool devListedInside(const std::wstring& dir) {
    if (g_devRealFiles) return true;
    wchar_t local[MAX_PATH];
    if (GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH) - 1u >= MAX_PATH - 1u) return false;
    const std::wstring root = std::wstring(local) + L"\\Temp\\z-f-prova";
    if (dir.size() < root.size() || _wcsnicmp(dir.c_str(), root.c_str(), root.size()) != 0) return false;
    if (dir.size() > root.size() && dir[root.size()] != L'\\') return false;
    return devDirInRoot(dir);
}
#endif
