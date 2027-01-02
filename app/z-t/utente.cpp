// [z]t — il registro e le variabili di chi sta usando il PC (DESIGN §7): l'utente di cui sono le voci «dell'utente»
// delle App di avvio. Con i diritti presi dalla password di un altro account non è quello di [z]t, e
// HKEY_CURRENT_USER, le variabili e le cartelle di [z]t sono dell'amministratore.
//
// Chi è lo dice il motore (userWho, core/utente.cpp), e qui si chiede a ogni lettura e a ogni scrittura. La risposta
// che il motore tiene per tutto il processo (dataUser) è dei file dei dati: se Windows adesso non lo dice una voce non
// si cambia, anche se all'avvio lo diceva; e se torna a dirlo le voci tornano.
//
// Dell'altro utente si legge solo il registro (HKEY_USERS\<SID>). Il suo token darebbe cartelle e variabili già
// pronte, ma chiederebbe di impersonarlo, e a un amministratore Windows lo lascia soltanto leggere (TOKEN_QUERY).

static const wchar_t* const kUserUnknownText = L"Windows non dice chi sta usando il PC";

struct DeskUser {
    bool me = false;       // è l'account di [z]t: valgono le funzioni normali di Windows
    DWORD err = 0;         // delle sue voci non si sa niente, e perché: USER_UNKNOWN o un errore di Windows
    HKEY hive = nullptr;   // la radice del suo registro
    std::vector<BYTE> sid;
    std::wstring root = L"HKCU";   // come si scrive la radice: di un altro HKU\<SID>
    std::wstring path;             // di un altro: il suo PATH
    std::vector<std::pair<std::wstring, std::wstring>> vars; // di un altro: le sue variabili, il nome in minuscolo
    DeskUser() {}
    DeskUser(const DeskUser&) = delete;
    DeskUser& operator=(const DeskUser&) = delete;
    ~DeskUser() { if (hive && !me) RegCloseKey(hive); }
};

// --- il registro, per tutte le App di avvio --------------------------------------------------------------
struct RunKey { HKEY root; std::wstring path; };

// L'errore di chi non trova una chiave, una cartella o un file: non c'è, ed è una risposta
static bool runMissing(DWORD e) { return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND; }

// I valori di una chiave: fn(nome, tipo, dati, byte). 0: letta, anche se la chiave non c'è o è stata eliminata
// intanto; se no l'errore
template <class Fn> static DWORD runEachValue(const RunKey& k, Fn&& fn) {
    HKEY h;
    DWORD e = (DWORD)RegOpenKeyExW(k.root, k.path.c_str(), 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &h);
    if (e) return runMissing(e) ? 0 : e;
    std::vector<wchar_t> name(16384); // il nome più lungo di un valore
    std::vector<BYTE> data(4096);
    for (DWORD i = 0;; i++) {
        DWORD nl = (DWORD)name.size(), dl = (DWORD)data.size(), type = 0;
        e = (DWORD)RegEnumValueW(h, i, name.data(), &nl, nullptr, &type, data.data(), &dl);
        if (e == ERROR_MORE_DATA && dl > data.size()) { data.resize(dl); i--; continue; } // lo stesso valore con più posto
        if (e) break;
        fn(std::wstring(name.data(), nl), type, data.data(), dl);
    }
    RegCloseKey(h);
    return e == ERROR_NO_MORE_ITEMS || e == ERROR_KEY_DELETED ? 0 : e;
}
// Il testo di un valore: nei dati lo zero finale può mancare
static std::wstring runValueText(const BYTE* data, DWORD n) {
    return std::wstring((const wchar_t*)data, wcsnlen((const wchar_t*)data, n / sizeof(wchar_t)));
}

#ifdef ZF_DEV
// --utente-prova=altro: l'account di [z]t vale come quello di un altro (g_devUser, core/utente.cpp), e HKEY_CURRENT_USER
// diventa la chiave Software\z-t-prova\amministratore: ciò che si legge da lì, invece che dall'utente della sessione, si
// vede subito. =nessuno: Windows non risponde. Se no è il nome al posto di quello della sessione.
// Prima di themeStart: lì il motore decide di chi sono i dati, una volta per processo, e dopo impostazioni e App di
// avvio sarebbero di due utenti diversi
static HKEY g_devRoot = HKEY_CURRENT_USER;           // il vero HKCU, dove stanno le chiavi di prova
static std::wstring g_runTest;                       // --avvio-prova=<chiave> (run.cpp)
static void devUserSet(const std::wstring& who) {
    g_devUser = who == L"altro" ? DEVU_OTHER : who == L"nessuno" ? DEVU_NONE : DEVU_NAME;
    g_devUserName = who;
    HKEY real, admin;
    if (who != L"altro" || RegOpenCurrentUser(KEY_READ, &real)) return;
    g_devRoot = real;
    if (RegCreateKeyExW(real, L"Software\\z-t-prova\\amministratore", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &admin, nullptr)) return;
    RegOverridePredefKey(HKEY_CURRENT_USER, admin);
    RegCloseKey(admin);
}
#endif

// --- le sue variabili ----------------------------------------------------------------------------------------
static const std::wstring* userVar(const DeskUser& u, const std::wstring& lower) {
    for (const auto& v : u.vars) if (v.first == lower) return &v.second;
    return nullptr;
}
// Le variabili di s, %così%, come le vedrebbe chi sta usando il PC; una che non c'è resta com'è scritta. Di chi non si
// sa (u.err) solo quelle del sistema: mai quelle dell'account di [z]t
static std::wstring userExpand(const DeskUser& u, const std::wstring& s) {
    if (s.find(L'%') == std::wstring::npos) return s;
    if (u.me) {
        DWORD n = ExpandEnvironmentStringsW(s.c_str(), nullptr, 0);
        std::vector<wchar_t> b((size_t)n + 1);
        DWORD m = n ? ExpandEnvironmentStringsW(s.c_str(), b.data(), n + 1) : 0;
        return m && m <= n + 1 ? std::wstring(b.data()) : s;
    }
    std::wstring out;
    size_t at = 0;
    for (size_t a; (a = s.find(L'%', at)) != std::wstring::npos;) {
        size_t z = s.find(L'%', a + 1);
        if (z == std::wstring::npos) break;
        const std::wstring* v = userVar(u, textLower(s.substr(a + 1, z - a - 1)));
        out.append(s, at, a - at);
        if (v) { out += *v; at = z + 1; }
        else { out.append(s, a, z - a); at = z; } // il secondo % può cominciare una variabile
    }
    out.append(s, at, std::wstring::npos);
    return out.find(L'%') == std::wstring::npos ? out : userExpandSystem(out);
}

// Le variabili dell'altro utente, come le compone Windows al suo accesso: quelle della sessione (Volatile Environment,
// con il profilo), poi le sue; il suo PATH sta dopo quello del sistema
static DWORD userVarsRead(DeskUser& u) {
    // Di ogni chiave prima i testi semplici: gli altri possono averli dentro (Path = %STRUMENTI%\bin)
    std::vector<std::wstring> keys = { L"Volatile Environment", L"Environment" };
#ifdef ZF_DEV
    // Variabili finte, in più: per prime, così un PATH finto vale al posto del suo
    if (!g_runTest.empty()) keys.insert(keys.begin(), L"Software\\z-t-prova\\" + g_runTest + L"\\HKCU\\Environment");
#endif
    for (const std::wstring& key : keys) {
        for (DWORD want : { (DWORD)REG_SZ, (DWORD)REG_EXPAND_SZ }) {
            DWORD e = runEachValue(RunKey{ u.hive, key }, [&](const std::wstring& name, DWORD type, const BYTE* data, DWORD n) {
                if (name.empty() || type != want) return;
                std::wstring low = textLower(name), v = runValueText(data, n);
                if (userVar(u, low)) return;
                if (type == REG_EXPAND_SZ) v = userExpand(u, v);
                if (low == L"path") v = userExpandSystem(L"%PATH%") + L";" + v;
                u.vars.emplace_back(std::move(low), std::move(v));
            });
            if (e) return e;
        }
    }
    return userVar(u, L"userprofile") ? 0 : ERROR_ENVVAR_NOT_FOUND;
}

// Chi sta usando il PC, con il suo registro aperto. Su un thread, a ogni lettura e a ogni scrittura
static void userAsk(DeskUser& u) {
    u.err = userWho(u.sid, u.me);
    if (!u.err && u.me) { u.hive = HKEY_CURRENT_USER; return; }
    u.path = userExpandSystem(L"%PATH%"); // finché non si leggono le sue variabili
    if (u.err) return;
    LPWSTR s = nullptr;
    if (!ConvertSidToStringSidW(u.sid.data(), &s)) { u.err = GetLastError(); return; }
    u.err = (DWORD)RegOpenKeyExW(HKEY_USERS, s, 0, KEY_QUERY_VALUE | KEY_ENUMERATE_SUB_KEYS, &u.hive);
    u.root = std::wstring(L"HKU\\") + s;
    LocalFree(s);
    if (!u.err) u.err = userVarsRead(u);
    u.path = userExpand(u, L"%PATH%");
}
