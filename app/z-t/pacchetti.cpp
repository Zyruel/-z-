// [z]t — le App di avvio in pacchetto (MSIX, quasi sempre dal Microsoft Store): la sola lettura, sul thread di
// runRead (run.cpp). Windows non le tiene in Run ma in un'attività di avvio dichiarata dal pacchetto: lo stato sta
// nel registro dell'utente (SystemAppData\<famiglia>\<TaskId>, valore State), tutto il resto nel suo manifesto.
//
// La chiave non è documentata, i suoi valori sì (StartupTaskState di WinRT). Chiedere a WinRT non si può: risponde
// solo all'app del pacchetto. Per questo [z]t la legge e non la scrive (DESIGN §7).

#include <appmodel.h> // i pacchetti installati: funzioni di kernel32
#include <xmllite.h>  // solo tipi: la DLL si carica alla prima app in pacchetto

// Lì sotto: SystemAppData, gli stati; Repository\Packages, i pacchetti (pkgNames)
#define PKG_MODEL L"Software\\Classes\\Local Settings\\Software\\Microsoft\\Windows\\CurrentVersion\\AppModel"

// Un'attività di avvio. state: RP_* (app.h)
struct PkgTask { std::wstring family, task, name, publisher, cmd, exe; uint8_t state = RP_UNKNOWN; };

// --- lo stato, dal registro ---------------------------------------------------------------------------
// Le sottochiavi di una chiave: fn(nome). 0, o l'errore
template <class Fn> static DWORD pkgEachKey(HKEY h, Fn&& fn) {
    for (DWORD i = 0;; i++) {
        wchar_t name[256]; // il nome più lungo di una chiave
        DWORD n = _countof(name);
        DWORD e = (DWORD)RegEnumKeyExW(h, i, name, &n, nullptr, nullptr, nullptr, nullptr);
        if (e) return e == ERROR_NO_MORE_ITEMS || e == ERROR_KEY_DELETED ? 0 : e;
        fn(std::wstring(name, n));
    }
}

// Lo stato di un'attività: 0 e RP_*, o l'errore (runMissing: la chiave non ha State, non è un'attività)
static DWORD pkgState(HKEY family, const std::wstring& task, uint8_t& state) {
    // I valori di StartupTaskState: Disabled, DisabledByUser, Enabled, DisabledByPolicy, EnabledByPolicy
    static const uint8_t kStates[] = { RP_OFF, RP_OFF_USER, RP_ON, RP_OFF_POLICY, RP_ON_POLICY };
    DWORD v = 0, n = sizeof(v), type = 0;
    DWORD e = (DWORD)RegGetValueW(family, task.c_str(), L"State", RRF_RT_ANY, &type, &v, &n);
    if (e && e != ERROR_MORE_DATA) return e;
    // Un valore che Windows aggiungerà, o di un altro tipo: non si indovina se è accesa
    state = !e && type == REG_DWORD && v < _countof(kStates) ? kStates[v] : (uint8_t)RP_UNKNOWN;
    return 0;
}

// --- il manifesto -------------------------------------------------------------------------------------
struct PkgApp { std::wstring name, exe; };
struct PkgDecl { std::wstring task, name, exe; int app; }; // app: l'indice in PkgManifest::apps, -1 nessuna
struct PkgManifest {
    std::wstring full, dir;        // il nome intero del pacchetto, la sua cartella
    std::wstring name, publisher;
    std::vector<PkgApp> apps;
    std::vector<PkgDecl> tasks;
    bool read = false;             // letto fino in fondo
};

// shlwapi e xmllite si caricano qui, sul thread, alla prima app in pacchetto: niente DLL in più all'avvio
static FARPROC pkgProc(const char* name) {
    static HMODULE m = LoadLibraryExW(L"shlwapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return m ? GetProcAddress(m, name) : nullptr;
}

static std::wstring pkgAttr(IXmlReader* x, const wchar_t* name) {
    std::wstring v;
    for (HRESULT hr = x->MoveToFirstAttribute(); hr == S_OK; hr = x->MoveToNextAttribute()) {
        const wchar_t* p = nullptr;
        UINT n = 0;
        if (FAILED(x->GetLocalName(&p, nullptr)) || wcscmp(p, name)) continue;
        if (SUCCEEDED(x->GetValue(&p, &n))) v.assign(p, n);
        break;
    }
    x->MoveToElement();
    return v;
}

// Gli elementi si riconoscono dal nome senza prefisso: la stessa attività si dichiara con desktop: o con uap5:.
// Un DTD nel file è un errore (il predefinito di XmlLite), quindi niente entità da espandere o da scaricare
static void pkgManifestRead(PkgManifest& m) {
    typedef HRESULT(WINAPI * PFN_Reader)(REFIID, void**, IMalloc*);
    typedef HRESULT(WINAPI * PFN_Stream)(LPCWSTR, DWORD, DWORD, BOOL, IStream*, IStream**);
    static HMODULE lib = LoadLibraryExW(L"xmllite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    static PFN_Reader make = lib ? (PFN_Reader)(void*)GetProcAddress(lib, "CreateXmlReader") : nullptr;
    static PFN_Stream open = (PFN_Stream)(void*)pkgProc("SHCreateStreamOnFileEx");
    static const IID kReader = { 0x7279FC81, 0x709D, 0x4095, { 0xB6, 0x3D, 0x69, 0xFE, 0x4B, 0x0D, 0x90, 0x30 } }; // IXmlReader
    IStream* s = nullptr;
    IXmlReader* x = nullptr;
    if (!make || !open || FAILED(open((m.dir + L"\\AppxManifest.xml").c_str(), STGM_READ | STGM_SHARE_DENY_NONE, 0, FALSE, nullptr, &s))) return;
    if (SUCCEEDED(make(kReader, (void**)&x, nullptr)) && SUCCEEDED(x->SetInput(s))) {
        int app = -1;
        bool props = false; // dentro Properties: anche un tipo di file o un protocollo ha un DisplayName
        std::wstring ext, *text = nullptr; // l'exe dell'Extension in corso; dove va il testo dell'elemento in corso
        XmlNodeType type;
        HRESULT hr;
        while ((hr = x->Read(&type)) == S_OK) {
            const wchar_t* p = nullptr;
            UINT n = 0;
            if (type == XmlNodeType_Text || type == XmlNodeType_CDATA) {
                if (text && SUCCEEDED(x->GetValue(&p, &n))) text->append(p, n);
                continue;
            }
            if (type != XmlNodeType_Element && type != XmlNodeType_EndElement) continue;
            text = nullptr;
            if (FAILED(x->GetLocalName(&p, &n))) continue;
            const std::wstring e(p, n);
            if (type == XmlNodeType_EndElement) {
                if (e == L"Application") app = -1;
                else if (e == L"Properties") props = false;
                continue;
            }
            if (e == L"Properties") props = true;
            else if (props && e == L"DisplayName") text = &m.name;
            else if (props && e == L"PublisherDisplayName") text = &m.publisher;
            else if (e == L"Application") { app = (int)m.apps.size(); m.apps.push_back(PkgApp{ std::wstring(), pkgAttr(x, L"Executable") }); }
            else if (e == L"VisualElements" && app >= 0) m.apps[(size_t)app].name = pkgAttr(x, L"DisplayName");
            else if (e == L"Extension") ext = pkgAttr(x, L"Executable");
            else if (e == L"StartupTask") m.tasks.push_back(PkgDecl{ pkgAttr(x, L"TaskId"), pkgAttr(x, L"DisplayName"), ext, app });
        }
        m.read = hr == S_FALSE; // la fine del file; un errore è un manifesto rotto
    }
    if (x) x->Release();
    s->Release();
}

// Un testo del manifesto: com'è, o da leggere nelle risorse del pacchetto ("ms-resource:…"). Vuoto se non si trova:
// il nome di una risorsa non si mostra mai
static std::wstring pkgText(const PkgManifest& m, const std::wstring& s) {
    typedef HRESULT(WINAPI * PFN_Load)(PCWSTR, PWSTR, UINT, void**);
    static const wchar_t kRes[] = L"ms-resource:";
    const size_t kn = _countof(kRes) - 1;
    if (_wcsnicmp(s.c_str(), kRes, kn)) return s;
    static PFN_Load load = (PFN_Load)(void*)pkgProc("SHLoadIndirectString");
    // SHLoadIndirectString vuole l'indirizzo intero, e il manifesto può abbreviarlo
    const std::wstring key = s.substr(kn), host = L"ms-resource://" + m.full.substr(0, m.full.find(L'_'));
    const std::wstring uri = !key.compare(0, 2, L"//") ? s
                             : !key.compare(0, 1, L"/") ? host + key
                             : key.find(L'/') != std::wstring::npos ? host + L"/" + key
                                                                    : host + L"/resources/" + key;
    // Dal nome del pacchetto, nella lingua di Windows, solo se è installato per l'account di [z]t; dal file delle sue
    // risorse sempre, ma senza i pacchetti delle lingue
    for (const std::wstring& from : { m.full, m.dir + L"\\resources.pri" }) {
        wchar_t b[1024] = {};
        if (load && SUCCEEDED(load((L"@{" + from + L"?" + uri + L"}").c_str(), b, _countof(b), nullptr)) && b[0]) return b;
    }
    return std::wstring();
}

// Solo i permessi che servono: KEY_READ ne chiede altri, e un rifiuto su quelli passerebbe per «non letta»
constexpr REGSAM PKG_KEY = KEY_QUERY_VALUE | KEY_ENUMERATE_SUB_KEYS;

// --- i pacchetti di una famiglia ------------------------------------------------------------------------
// I pacchetti di un altro account. GetPackagesByPackageFamily risponde solo per quello di [z]t: i nomi si prendono dal
// registro dell'altro (una chiave non documentata, che ricorda anche quelli aggiornati o tolti), e per ognuno Windows
// dice se è installato per lui e dove (OpenPackageInfoByFullNameForUser)
struct PkgNames {
    bool read = false;
    DWORD err = 0;
    std::vector<std::pair<std::wstring, std::wstring>> full; // la famiglia, il nome intero
};
static void pkgNames(const DeskUser& u, const std::wstring& model, PkgNames& out) {
    if (out.read) return;
    out.read = true;
    HKEY h;
    out.err = (DWORD)RegOpenKeyExW(u.hive, (model + L"\\Repository\\Packages").c_str(), 0, PKG_KEY, &h);
    if (runMissing(out.err)) out.err = ERROR_NOT_FOUND; // non «non ne ha»: non si sa
    if (out.err) return;
    out.err = pkgEachKey(h, [&](const std::wstring& full) {
        wchar_t fam[256]; // come una chiave: il limite di Windows è più basso
        UINT32 n = _countof(fam);
        if (PackageFamilyNameFromFullName(full.c_str(), &n, fam) == ERROR_SUCCESS) out.full.emplace_back(fam, full);
    });
    RegCloseKey(h);
}
// La cartella di un pacchetto dell'altro account in dir; ERROR_NOT_FOUND se per lui non è installato
static DWORD pkgDirFor(const DeskUser& u, const std::wstring& full, std::wstring& dir) {
    // Il riferimento è un puntatore (void*): le intestazioni di zig lo dichiarano in un altro modo
    typedef LONG(WINAPI * PFN_Open)(PSID, PCWSTR, UINT32, void**);
    typedef LONG(WINAPI * PFN_Info)(void*, UINT32, UINT32*, BYTE*, UINT32*);
    typedef LONG(WINAPI * PFN_Close)(void*);
    static HMODULE k = GetModuleHandleW(L"kernelbase.dll"); // kernel32 non ha la prima
    static PFN_Open open = (PFN_Open)(void*)GetProcAddress(k, "OpenPackageInfoByFullNameForUser");
    static PFN_Info info = (PFN_Info)(void*)GetProcAddress(k, "GetPackageInfo");
    static PFN_Close close = (PFN_Close)(void*)GetProcAddress(k, "ClosePackageInfo");
    if (!open || !info || !close) return ERROR_PROC_NOT_FOUND;
    void* ref = nullptr;
    LONG e = open((PSID)u.sid.data(), full.c_str(), 0, &ref);
    if (e) return (DWORD)e;
    UINT32 n = 0, count = 0;
    std::vector<BYTE> b;
    while ((e = info(ref, PACKAGE_FILTER_HEAD, &n, b.data(), &count)) == ERROR_INSUFFICIENT_BUFFER && n > b.size()) b.resize(n);
    if (!e && count && ((const PACKAGE_INFO*)b.data())->path) dir = ((const PACKAGE_INFO*)b.data())->path;
    close(ref);
    return (DWORD)e;
}

// Quelli installati per chi sta usando il PC, con il manifesto letto; vuoto se non ce ne sono. Possono essere più d'uno
// (un gioco con le sue parti). known: di un altro account, letti una volta per lettura. test: nella build di prova la
// cartella dei manifesti finti, test\<famiglia>\<nome intero>
static DWORD pkgOfFamily(const DeskUser& u, const std::wstring& model, const std::wstring& family, const std::wstring& test,
                         PkgNames& known, std::vector<PkgManifest>& out) {
    DWORD err = 0; // di un pacchetto: gli altri della famiglia si leggono lo stesso
    if (!u.me) {
        pkgNames(u, model, known);
        if (known.err) return known.err;
        for (const auto& p : known.full) {
            if (_wcsicmp(p.first.c_str(), family.c_str())) continue;
            PkgManifest m;
            m.full = p.second;
            DWORD e = 0;
            if (test.empty()) e = pkgDirFor(u, p.second, m.dir);
            else if (m.dir = test + L"\\" + family + L"\\" + p.second; GetFileAttributesW(m.dir.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
            if (e && e != ERROR_NOT_FOUND && !runMissing(e) && !err) err = e; // «non c'è» non copre un errore vero di un altro
            if (e) continue;
            out.push_back(std::move(m));
        }
    } else if (!test.empty()) {
        WIN32_FIND_DATAW fd;
        HANDLE f = FindFirstFileW((test + L"\\" + family + L"\\*").c_str(), &fd);
        if (f == INVALID_HANDLE_VALUE) return 0;
        do {
            if (fd.cFileName[0] == L'.') continue;
            out.emplace_back();
            out.back().full = fd.cFileName;
            out.back().dir = test + L"\\" + family + L"\\" + fd.cFileName;
        } while (FindNextFileW(f, &fd));
        FindClose(f);
    } else {
        std::vector<wchar_t> text;
        std::vector<PWSTR> names;
        UINT32 count = 0, len = 0;
        LONG e;
        // Tra una domanda e l'altra un'app può essersi aggiornata, e il posto non bastare più
        while ((e = GetPackagesByPackageFamily(family.c_str(), &count, names.data(), &len, text.data())) == ERROR_INSUFFICIENT_BUFFER) {
            names.resize(count);
            text.resize(len);
        }
        if (e == ERROR_INVALID_PARAMETER) return 0; // il nome della chiave non è una famiglia
        if (e) return (DWORD)e;
        for (UINT32 i = 0; i < count && i < names.size(); i++) {
            out.emplace_back();
            out.back().full = names[i];
            UINT32 n = 0;
            if (GetPackagePathByFullName(names[i], &n, nullptr) != ERROR_INSUFFICIENT_BUFFER) continue; // senza cartella: come un manifesto che non si legge
            std::vector<wchar_t> dir(n);
            if (GetPackagePathByFullName(names[i], &n, dir.data()) == ERROR_SUCCESS) out.back().dir = dir.data();
        }
    }
    for (PkgManifest& m : out) if (!m.dir.empty()) pkgManifestRead(m);
    return err;
}

// Nome, editore ed exe di un'attività dai manifesti della sua famiglia. Falso: non c'è più (il pacchetto è stato
// tolto, o una versione nuova non la dichiara): il registro la ricorda, Windows non la avvia
static bool pkgDetails(PkgTask& t, const std::vector<PkgManifest>& pkgs) {
    bool unread = false;
    for (const PkgManifest& m : pkgs) {
        for (const PkgDecl& d : m.tasks) {
            if (_wcsicmp(d.task.c_str(), t.task.c_str())) continue;
            const PkgApp* app = d.app >= 0 ? &m.apps[(size_t)d.app] : nullptr;
            t.name = pkgText(m, d.name);
            if (t.name.empty() && app) t.name = pkgText(m, app->name);
            if (t.name.empty()) t.name = pkgText(m, m.name);
            if (t.name.empty()) t.name = t.task;
            t.publisher = pkgText(m, m.publisher);
            const std::wstring run = !d.exe.empty() ? d.exe : app ? app->exe : std::wstring();
            if (!run.empty()) t.cmd = m.dir + L"\\" + run;
            // L'icona è quella dell'app: l'exe dell'attività è spesso un programma d'avvio senza la sua
            t.exe = app && !app->exe.empty() ? m.dir + L"\\" + app->exe : t.cmd;
            if (GetFileAttributesW(t.exe.c_str()) == INVALID_FILE_ATTRIBUTES) t.exe.clear();
            return true;
        }
        unread = unread || !m.read;
    }
    t.name = t.task; // un manifesto che non si legge non vale «non c'è più»
    return unread;
}

// Aggiunge a out le attività di avvio di chi sta usando il PC (model: PKG_MODEL, o la chiave di prova). 0, o il
// primo errore: le altre si leggono lo stesso, e unread ha l'inizio della voce ("famiglia\") di quelle non lette
// (vuoto: tutte). Solo le famiglie con un'attività aprono il pacchetto: sono poche su un centinaio, e prima di ognuna
// si chiama step
template <class Step>
static DWORD pkgRead(const DeskUser& u, const std::wstring& model, const std::wstring& test, std::vector<PkgTask>& out,
                     std::vector<std::wstring>& unread, Step&& step) {
    HKEY h;
    DWORD first = 0;
    PkgNames names;
    auto fail = [&](DWORD e, const std::wstring& start) {
        if (!e || runMissing(e) || e == ERROR_KEY_DELETED) return;
        if (!first) first = e;
        unread.push_back(start);
    };
    if (DWORD e = (DWORD)RegOpenKeyExW(u.hive, (model + L"\\SystemAppData").c_str(), 0, PKG_KEY, &h)) { fail(e, std::wstring()); return first; }
    fail(pkgEachKey(h, [&](const std::wstring& family) {
        const std::wstring start = family + L"\\";
        HKEY f;
        DWORD e = (DWORD)RegOpenKeyExW(h, family.c_str(), 0, PKG_KEY, &f);
        if (e) { fail(e, start); return; }
        std::vector<PkgTask> tasks;
        fail(pkgEachKey(f, [&](const std::wstring& task) {
            PkgTask t;
            e = pkgState(f, task, t.state);
            if (e) { fail(e, start); return; }
            t.family = family;
            t.task = task;
            tasks.push_back(std::move(t));
        }), start);
        RegCloseKey(f);
        if (tasks.empty()) return;
        step();
        std::vector<PkgManifest> pkgs;
        fail(pkgOfFamily(u, model, family, test, names, pkgs), start);
        for (PkgTask& t : tasks) if (pkgDetails(t, pkgs)) out.push_back(std::move(t));
    }), std::wstring());
    RegCloseKey(h);
    return first;
}
