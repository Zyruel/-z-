// [z] — aggiornamento automatico dalle Release di GitHub (o da una cartella: ZF_UPD_SOURCE, più sotto),
// per ogni app della suite.
//
// Un thread a priorità bassa chiede a GitHub le Release (API pubblica, senza login), sceglie la
// versione più alta del canale (stabili, o anche beta) tra quelle dell'app (il prefisso del tag,
// ZF_TAG), scarica l'exe e la sua firma, controlla dimensione, impronta SHA-256 (quella che dà
// GitHub) e firma ECDSA P-256 (chiave privata solo sul PC di chi pubblica: strumenti\firma.cpp), poi
// lo mette al posto di quello in uso: z-f.old.exe resta la copia di prima (un collegamento fisico, o una
// rinomina dove non ce ne sono) e il nuovo prende il nome z-f.exe (updReplaceExe). La versione nuova parte al prossimo avvio,
// o subito dalla riga della versione ("Aggiorna"), che chiude e riapre tutte le finestre dell'app, ognuna con il
// suo stato (appRestartSave, riavvio-<pid>.txt).
// Se la cartella dell'exe non è scrivibile (C:\Program Files: "accesso negato" scrivendo il .nuovo)
// l'exe verificato aspetta nella cartella dei dati, tenuto aperto (UP_ADMIN, updStage), e lo scambio lo
// fa il clic (updAdminStart → updSwapRun) con IFileOperation della shell, in un lotto, con il consenso
// di amministratore che chiede Windows: nessun processo in più, e il riavvio dopo resta senza diritti.
// La copia di prima va nella cartella dei dati (se è sullo stesso volume), dove la toglie updCleanRun.
// Il thread dell'interfaccia non tocca mai la rete né il disco: riceve solo il risultato.
// winhttp.dll e bcrypt.dll si caricano sul thread, al primo controllo (MSVC: /DELAYLOAD).
// Dall'id.h dell'app: ZF_VERSION, ZF_NAME (nei testi), ZF_FILE (nei nomi dei file: z-f-1.2.0.exe),
// ZF_TAG, ZF_TAG_OLD e, da GitHub, ZF_REPO e ZF_TAG_RELEASE. Un'app che non pubblica su GitHub
// definisce invece ZF_UPD_SOURCE (una cartella: sotto) e, se la firma con una sua chiave, ZF_UPD_KEY.

// Dopo un ripristino (updCleanRun) l'exe ha un altro nome di quello con cui il processo è partito, che
// GetModuleFileNameW continua a dire. g_updRestored: g_exeRestored è scritto
static std::wstring g_exeRestored;
static volatile LONG g_updRestored = 0;

// Percorso di questo eseguibile, anche oltre MAX_PATH; "" se non si riesce a leggerlo
static std::wstring exePath() {
    if (g_updRestored) return g_exeRestored;
    std::wstring b(MAX_PATH, L'\0');
    for (int i = 0; i < 6; i++) { // fino a 32.768 caratteri, il massimo di un percorso
        DWORD n = GetModuleFileNameW(nullptr, &b[0], (DWORD)b.size());
        if (!n) return L"";
        if (n < b.size()) { b.resize(n); return b; }
        b.resize(b.size() * 2);
    }
    return L"";
}

#ifdef ZF_UPD_SOURCE
// Da una cartella, anche di rete (D-026): releases.json (lo stesso formato dell'API di GitHub e di
// --aggiorna-da) accanto all'exe e alla firma di ogni versione. Niente rete: winhttp.dll non si
// carica, e l'app non ha bisogno di ZF_REPO. Un clic sulla versione nelle opzioni apre la cartella
static const wchar_t kUpdFixed[] = ZF_UPD_SOURCE;
static const wchar_t kUpdThisRelease[] = ZF_UPD_SOURCE;
#else
// Le Release di tutta la suite, a pagine (updRun). Le copie di prima chiedono ancora Zyruel/-z-f:
// GitHub risponde con un 301 verso il repository nuovo, e WinHTTP lo segue (D-013)
static const wchar_t kUpdFixed[] = L"https://api.github.com/repos/" ZF_REPO L"/releases";
// La Release di questa versione (novità e download): la apre un clic sulla versione nelle opzioni
static const wchar_t kUpdThisRelease[] = L"https://github.com/" ZF_REPO L"/releases/tag/" ZF_TAG_RELEASE ZF_VERSION;
#endif

// Chiave pubblica della firma dei rilasci (BCRYPT_ECCPUBLIC_BLOB: "ECS1", 32, X, Y). Un'app con una
// chiave sua la dà nell'id.h come ZF_UPD_KEY, i 72 byte separati da virgole (`build\firma.exe pubblica
// id` li stampa); quella di [z]f e [z]t sono i byte qui sotto, che `firma pubblica` stampa dopo una rotazione
static const uint8_t kUpdKey[] = {
#ifdef ZF_UPD_KEY
    ZF_UPD_KEY
#else
    0x45, 0x43, 0x53, 0x31, 0x20, 0x00, 0x00, 0x00, 0x4e, 0xc3, 0xf6, 0xa9,
    0xe0, 0x50, 0x15, 0x83, 0x39, 0xf4, 0xde, 0xc4, 0xa9, 0x8b, 0x2b, 0xcc,
    0xd0, 0xd3, 0xb7, 0x87, 0x46, 0x91, 0x34, 0x31, 0x3d, 0x32, 0xa2, 0xd2,
    0x9f, 0x2a, 0xa4, 0xc9, 0xcd, 0xd9, 0x50, 0x90, 0x92, 0x64, 0xfe, 0x92,
    0xb5, 0xa3, 0x21, 0x72, 0x55, 0xcf, 0xdf, 0xb9, 0x33, 0x73, 0x7e, 0x95,
    0x7c, 0xf9, 0x5f, 0x5f, 0x0c, 0xf5, 0xc4, 0x96, 0xb7, 0xd8, 0x3d, 0x77,
#endif
};
static_assert(sizeof(kUpdKey) == 72, "ZF_UPD_KEY: 72 byte (BCRYPT_ECCPUBLIC_BLOB di P-256)");

// UP_ADMIN: l'exe nuovo è scaricato e verificato (aspetta nella cartella dei dati, tenuto aperto), ma la
// cartella dell'exe non è scrivibile (Program Files): lo scambio lo fa il clic, con il consenso di
// amministratore di Windows (updAdminStart). In coda per non cambiare i numeri degli altri, che le prove
// leggono dal registro
enum UpdState { UP_IDLE, UP_CHECKING, UP_CURRENT, UP_READY, UP_MANUAL, UP_ERROR, UP_ADMIN };

// Lo stato è del processo: lo scrivono e lo leggono i thread UI di tutte le finestre (l'icona nelle
// opzioni di ognuna) e, se la finestra che ha chiesto il controllo è già chiusa, il thread di lavoro
// (updOrphan). Tutto con g_updLock, tenuto solo per copiare; tranne base, scritto all'avvio prima
// delle finestre e poi solo letto
static struct Upd {
    int st = UP_IDLE;
    bool running = false;
    uint64_t gen = 0;
    HWND asker = nullptr;  // la finestra che aspetta l'esito (WM_APP_UPDATE); nullptr se ha chiuso prima (updWindowClosed)
    std::wstring version;  // versione nuova (UP_READY, UP_MANUAL)
    std::wstring page;     // pagina della sua Release (UP_MANUAL: si scarica a mano)
    std::wstring base;     // --aggiorna-da=<url o cartella>: un server di prova o una cartella al posto della sorgente dell'app (releases.json)
    double checkAt = 0;    // inizio dell'ultimo controllo: l'anello resta almeno un giro (drawUpdateIcon)
    // UP_ADMIN: l'exe pronto nella cartella dei dati. Il file resta aperto (senza permesso di scrittura
    // né di cancellazione per gli altri) finché lo scambio non è finito: chi scrive nella cartella dei
    // dati non può cambiarlo tra la verifica e la copia fatta con i diritti di amministratore
    std::wstring staged;
    HANDLE hold = nullptr;
    uint8_t digest[32] = {}; // la sua impronta SHA-256: dice se lo scambio è riuscito
} U;
static SRWLOCK g_updLock = SRWLOCK_INIT;

// Lo stato per chi disegna o risponde a un clic, copiato con il lock (le stringhe solo se chieste)
static int updRead(double* checkAt = nullptr, std::wstring* version = nullptr, std::wstring* page = nullptr) {
    AcquireSRWLockShared(&g_updLock);
    int st = U.st;
    if (checkAt) *checkAt = U.checkAt;
    if (version) *version = U.version;
    if (page) *page = U.page;
    ReleaseSRWLockShared(&g_updLock);
    return st;
}

static volatile LONG g_restartAll = 0; // il processo si riavvia dopo un aggiornamento (restartBegin)

static bool updBeta() { return UI.updBeta >= 0 ? UI.updBeta == 1 : wcschr(ZF_VERSION, L'-') != nullptr; }

static long long unixNow() {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    return (long long)((((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime) / 10000000ULL) - 11644473600LL;
}

// --- JSON: quanto basta per la risposta delle Release --------------------------------------------
struct JVal {
    enum Type : uint8_t { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ } t = J_NULL;
    bool b = false;
    std::string s;              // stringa (UTF-8), o il testo di un numero
    std::vector<JVal> a;        // elementi dell'array, o valori dell'oggetto
    std::vector<std::string> k; // chiavi dell'oggetto, stesso indice di a
    const JVal* get(const char* key) const {
        for (size_t i = 0; i < k.size(); i++) if (k[i] == key) return &a[i];
        return nullptr;
    }
    std::string str(const char* key) const { const JVal* v = get(key); return v && v->t == J_STR ? v->s : std::string(); }
    bool flag(const char* key) const { const JVal* v = get(key); return v && v->t == J_BOOL && v->b; }
    long long num(const char* key) const { const JVal* v = get(key); return v && v->t == J_NUM ? _atoi64(v->s.c_str()) : -1; }
};

struct JParser {
    const char *p, *e;
    int depth = 0;
    void ws() { while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++; }
    bool lit(const char* w) {
        size_t n = strlen(w);
        if ((size_t)(e - p) < n || memcmp(p, w, n)) return false;
        p += n;
        return true;
    }
    bool hex4(uint32_t& v) {
        if (e - p < 4) return false;
        v = 0;
        for (int i = 0; i < 4; i++) {
            char c = *p++;
            v = v * 16 + (c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99);
            if (v > 0xFFFF) return false;
        }
        return true;
    }
    static void utf8(std::string& o, uint32_t c) {
        if (c < 0x80) o += (char)c;
        else if (c < 0x800) { o += (char)(0xC0 | (c >> 6)); o += (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { o += (char)(0xE0 | (c >> 12)); o += (char)(0x80 | ((c >> 6) & 0x3F)); o += (char)(0x80 | (c & 0x3F)); }
        else { o += (char)(0xF0 | (c >> 18)); o += (char)(0x80 | ((c >> 12) & 0x3F)); o += (char)(0x80 | ((c >> 6) & 0x3F)); o += (char)(0x80 | (c & 0x3F)); }
    }
    bool str(std::string& o) {
        if (p >= e || *p != '"') return false;
        p++;
        while (p < e && *p != '"') {
            char c = *p++;
            if (c != '\\') { o += c; continue; }
            if (p >= e) return false;
            char x = *p++;
            if (x == 'n') o += '\n';
            else if (x == 't') o += '\t';
            else if (x == 'r') o += '\r';
            else if (x == 'b') o += '\b';
            else if (x == 'f') o += '\f';
            else if (x == 'u') {
                uint32_t c1;
                if (!hex4(c1)) return false;
                if (c1 >= 0xD800 && c1 <= 0xDBFF && e - p >= 6 && p[0] == '\\' && p[1] == 'u') {
                    p += 2;
                    uint32_t c2;
                    if (!hex4(c2)) return false;
                    c1 = 0x10000 + ((c1 - 0xD800) << 10) + (c2 - 0xDC00);
                }
                utf8(o, c1);
            } else o += x; // \" \\ \/
        }
        if (p >= e) return false;
        p++;
        return true;
    }
    bool val(JVal& v) {
        if (++depth > 64) return false;
        ws();
        bool ok = p < e;
        if (!ok) {
        } else if (*p == '{' || *p == '[') {
            bool obj = *p++ == '{';
            v.t = obj ? JVal::J_OBJ : JVal::J_ARR;
            ws();
            if (p < e && *p == (obj ? '}' : ']')) p++;
            else for (;;) {
                if (obj) {
                    ws();
                    std::string key;
                    if (!str(key)) { ok = false; break; }
                    ws();
                    if (p >= e || *p != ':') { ok = false; break; }
                    p++;
                    v.k.push_back(std::move(key));
                }
                v.a.emplace_back();
                if (!val(v.a.back())) { ok = false; break; }
                ws();
                if (p < e && *p == ',') { p++; continue; }
                if (p < e && *p == (obj ? '}' : ']')) { p++; break; }
                ok = false;
                break;
            }
        } else if (*p == '"') {
            v.t = JVal::J_STR;
            ok = str(v.s);
        } else if (lit("true")) { v.t = JVal::J_BOOL; v.b = true; }
        else if (lit("false")) v.t = JVal::J_BOOL;
        else if (lit("null")) v.t = JVal::J_NULL;
        else {
            const char* b = p;
            while (p < e && ((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')) p++;
            v.t = JVal::J_NUM;
            v.s.assign(b, p);
            ok = p > b;
        }
        depth--;
        return ok;
    }
};

// --- versioni (Semantic Versioning: 1.0.0-beta.2 < 1.0.0-beta.10 < 1.0.0-rc.1 < 1.0.0) ----------
struct SemVer { long long n[3] = {}; std::vector<std::string> pre; bool ok = false; };

static bool allDigits(const std::string& s) { return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos; }

static SemVer semverParse(std::string s) {
    SemVer v;
    size_t plus = s.find('+'); // i metadati di build non contano
    if (plus != std::string::npos) s.resize(plus);
    std::string core = s, pre;
    size_t dash = s.find('-');
    if (dash != std::string::npos) { core = s.substr(0, dash); pre = s.substr(dash + 1); }
    int i = 0;
    for (size_t st = 0;;) {
        size_t d = core.find('.', st);
        std::string part = core.substr(st, d == std::string::npos ? std::string::npos : d - st);
        if (i > 2 || !allDigits(part)) return v;
        v.n[i++] = _atoi64(part.c_str());
        if (d == std::string::npos) break;
        st = d + 1;
    }
    if (i != 3) return v;
    for (size_t st = 0; dash != std::string::npos;) {
        size_t d = pre.find('.', st);
        std::string id = pre.substr(st, d == std::string::npos ? std::string::npos : d - st);
        if (id.empty()) return v;
        v.pre.push_back(id);
        if (d == std::string::npos) break;
        st = d + 1;
    }
    v.ok = true;
    return v;
}

// La versione dal tag di una Release dell'app ("z-f-v1.2.0", o "v1.2.0" di prima di D-014); vuota
// per le Release delle altre app della suite ("z-t-v0.1.0"), che si ignorano
static std::string tagVersion(const std::string& tag) {
    for (const wchar_t* w : { ZF_TAG, ZF_TAG_OLD }) {
        std::string p = toUtf8(w);
        if (tag.size() > p.size() && !tag.compare(0, p.size(), p)) return tag.substr(p.size());
    }
    return std::string();
}

static int semverCmp(const SemVer& a, const SemVer& b) {
    for (int i = 0; i < 3; i++)
        if (a.n[i] != b.n[i]) return a.n[i] < b.n[i] ? -1 : 1;
    if (a.pre.empty() || b.pre.empty()) return a.pre.empty() == b.pre.empty() ? 0 : a.pre.empty() ? 1 : -1;
    for (size_t i = 0; i < a.pre.size() && i < b.pre.size(); i++) {
        const std::string &x = a.pre[i], &y = b.pre[i];
        bool nx = allDigits(x), ny = allDigits(y);
        if (nx && ny) {
            long long p = _atoi64(x.c_str()), q = _atoi64(y.c_str());
            if (p != q) return p < q ? -1 : 1;
        } else if (nx != ny) return nx ? -1 : 1; // i numeri vengono prima delle parole
        else if (x != y) return x < y ? -1 : 1;
    }
    return a.pre.size() == b.pre.size() ? 0 : a.pre.size() < b.pre.size() ? -1 : 1;
}

// --- rete (WinHTTP) -------------------------------------------------------------------------
#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#endif

static std::wstring netError(DWORD e) {
    if (e == ERROR_WINHTTP_NAME_NOT_RESOLVED || e == ERROR_WINHTTP_CANNOT_CONNECT) return L"nessuna connessione";
    if (e == ERROR_WINHTTP_TIMEOUT) return L"la rete non risponde";
    return L"errore di rete (codice " + std::to_wstring(e) + L")"; // il codice tra parentesi, alla fine, come negli altri errori (DESIGN §9)
}

// GET di url in out (al massimo maxBytes). api: risposta JSON dell'API di GitHub
static bool httpGet(const std::wstring& url, size_t maxBytes, bool api, std::string& out, std::wstring& err) {
    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    uc.dwSchemeLength = uc.dwHostNameLength = uc.dwUrlPathLength = uc.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) { err = L"indirizzo non valido"; return false; }
    std::wstring host(uc.lpszHostName, uc.dwHostNameLength);
    std::wstring path = std::wstring(uc.lpszUrlPath, uc.dwUrlPathLength) + std::wstring(uc.lpszExtraInfo, uc.dwExtraInfoLength);
    // Proxy come il sistema; prima di Windows 8.1 c'era solo quello predefinito
    HINTERNET s = WinHttpOpen(ZF_FILE L"/" ZF_VERSION, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) s = WinHttpOpen(ZF_FILE L"/" ZF_VERSION, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) { err = netError(GetLastError()); return false; }
    WinHttpSetTimeouts(s, ui::UPD_TIMEOUT, ui::UPD_TIMEOUT, ui::UPD_TIMEOUT, ui::UPD_TIMEOUT_READ);
    const wchar_t* hdr = api ? L"Accept: application/vnd.github+json\r\n" : WINHTTP_NO_ADDITIONAL_HEADERS;
    bool ok = false;
    // Una GET si può ripetere: il 12030 (connessione chiusa o azzerata dal server prima della risposta) con
    // una connessione nuova di solito non torna (prove\winhttp-giri.cpp). Non si ripete se è già arrivato
    // qualcosa del corpo (un exe da 64 MB non riparte da zero), né per ogni altro errore
    for (int attempt = 0; attempt < ui::UPD_TRIES && !ok; attempt++) {
        out.clear();
        err.clear();
        DWORD code = 0;
        HINTERNET c = WinHttpConnect(s, host.c_str(), uc.nPort, 0);
        HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
        DWORD status = 0, sz = sizeof(status);
        if (r && WinHttpSendRequest(r, hdr, api ? (DWORD)-1L : 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr) &&
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX)) {
            if (status != 200) err = L"GitHub risponde " + std::to_wstring(status);
            else for (ok = true;;) {
                DWORD avail = 0, got = 0;
                if (!WinHttpQueryDataAvailable(r, &avail)) { ok = false; code = GetLastError(); err = netError(code); break; }
                if (!avail) break;
                if (out.size() + avail > maxBytes) { ok = false; err = L"risposta troppo grande"; break; }
                size_t at = out.size();
                out.resize(at + avail);
                if (!WinHttpReadData(r, &out[at], avail, &got)) { ok = false; code = GetLastError(); err = netError(code); break; }
                out.resize(at + got);
            }
        } else { code = GetLastError(); err = netError(code); }
        if (r) WinHttpCloseHandle(r);
        if (c) WinHttpCloseHandle(c);
        if (code != ERROR_WINHTTP_CONNECTION_ERROR || !out.empty()) break;
    }
    WinHttpCloseHandle(s);
    return ok;
}

// --- impronta e firma (CNG) ---------------------------------------------------------------------
static bool sha256(const void* data, size_t n, uint8_t out[32]) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE h = nullptr;
    bool ok = false;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return false;
    if (BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) == 0) {
        ok = BCryptHashData(h, (PUCHAR)data, (ULONG)n, 0) == 0 && BCryptFinishHash(h, out, 32, 0) == 0;
        BCryptDestroyHash(h);
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}

static bool signatureOk(const uint8_t hash[32], const std::string& sig) {
    if (sig.size() != 64) return false;
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_KEY_HANDLE key = nullptr;
    bool ok = false;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) != 0) return false;
    if (BCryptImportKeyPair(alg, nullptr, BCRYPT_ECCPUBLIC_BLOB, &key, (PUCHAR)kUpdKey, sizeof(kUpdKey), 0) == 0) {
        ok = BCryptVerifySignature(key, nullptr, (PUCHAR)hash, 32, (PUCHAR)sig.data(), 64, 0) == 0;
        BCryptDestroyKey(key);
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}

// "sha256:<64 cifre esadecimali>" dell'API di GitHub
static bool parseDigest(const std::string& d, uint8_t out[32]) {
    if (d.size() != 7 + 64 || d.compare(0, 7, "sha256:")) return false;
    auto nib = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    for (int i = 0; i < 32; i++) {
        int hi = nib(d[7 + i * 2]), lo = nib(d[8 + i * 2]);
        if (hi < 0 || lo < 0) return false;
        out[i] = (uint8_t)(hi * 16 + lo);
    }
    return true;
}

// Un file per intero, al massimo maxBytes. Sul thread del lavoro: da una cartella di rete può metterci
// un po'. err dice perché (con il nome del file, senza il percorso), per il registro e per l'avviso di
// un controllo chiesto dall'utente
static bool fileGet(const std::wstring& path, size_t maxBytes, std::string& out, std::wstring& err) {
    std::wstring name = path.substr(path.find_last_of(L'\\') + 1);
    double t0 = nowMs();
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD e = GetLastError();
        // Un server spento o fuori portata non è una cartella scritta male: «manca releases.json» manderebbe a
        // guardare la cartella. I codici di netErrorCode (core/base.h) lo dicono da sé; ERROR_BAD_NETPATH e
        // ERROR_BAD_NET_NAME (netErrorAmbiguous) valgono per un nome che non si risolve (subito: nome sbagliato,
        // «manca») come per un server che non risponde (dopo decine di secondi: provato con un indirizzo che non
        // c'è, 21 s). Il secondo caso si riconosce solo dall'attesa; una risposta ripetuta entro pochi minuti
        // Windows la dà subito dalla sua memoria, e torna a sembrare un nome sbagliato
        bool down = netErrorCode(e) || (netErrorAmbiguous(e) && nowMs() - t0 >= ui::UPD_NET_SLOW_MS);
        err = down ? L"il server della cartella degli aggiornamenti non risponde (codice " + std::to_wstring(e) + L")"
              : e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND || netErrorAmbiguous(e)
                  ? L"nella cartella degli aggiornamenti manca " + name
                  : L"la cartella degli aggiornamenti non si legge (" + name + L", codice " + std::to_wstring(e) + L")";
        return false;
    }
    LARGE_INTEGER sz;
    bool ok = false;
    if (!GetFileSizeEx(h, &sz)) err = L"la cartella degli aggiornamenti non si legge (" + name + L", codice " + std::to_wstring(GetLastError()) + L")";
    else if (sz.QuadPart > (long long)maxBytes) err = name + L" è troppo grande";
    else {
        out.resize((size_t)sz.QuadPart);
        DWORD got = 0;
        if (out.empty()) ok = true;
        else if (!ReadFile(h, &out[0], (DWORD)out.size(), &got, nullptr)) err = L"la cartella degli aggiornamenti non si legge (" + name + L", codice " + std::to_wstring(GetLastError()) + L")";
        else if (got != out.size()) err = name + L" è incompleto"; // accorciato mentre si copiava sulla condivisione
        else ok = true;
    }
    CloseHandle(h);
    return ok;
}

static bool readWhole(const std::wstring& path, std::string& out) {
    std::wstring err;
    return fileGet(path, ui::UPD_EXE_MAX - 1, out, err);
}

// La sorgente è una cartella (non un indirizzo http)? --aggiorna-da e ZF_UPD_SOURCE ammettono l'una o l'altro
static bool updIsFolder(const std::wstring& s) { return _wcsnicmp(s.c_str(), L"http://", 7) && _wcsnicmp(s.c_str(), L"https://", 8); }

// Se non riesce, GetLastError dice perché (ERROR_ACCESS_DENIED: la cartella è protetta)
static bool writeWhole(const std::wstring& path, const std::string& data) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    // Sul disco prima dello scambio: se il PC si spegne subito dopo, l'exe non resta di zeri
    bool ok = WriteFile(h, data.data(), (DWORD)data.size(), &w, nullptr) && w == data.size() && FlushFileBuffers(h);
    DWORD err = ok ? 0 : GetLastError();
    CloseHandle(h);
    if (!ok) { DeleteFileW(path.c_str()); SetLastError(err ? err : ERROR_WRITE_FAULT); }
    return ok;
}

// La cartella che contiene un percorso (senza barra finale)
static std::wstring updParentDir(const std::wstring& p) {
    size_t s = p.find_last_of(L'\\');
    return s == std::wstring::npos ? L"" : p.substr(0, s);
}

// La cartella dei dati (zfDataPath), senza barra finale: dove aspetta l'exe pronto di UP_ADMIN e dove va la copia di prima
static std::wstring updDataDir() { return updParentDir(zfDataPath(L"a")); }

// L'exe pronto per lo scambio con i diritti, nella cartella dei dati. Un nome per processo: un'altra
// finestra (un altro processo) che trova la stessa versione ne prepara una sua, senza contendere il file
static std::wstring updStagedPath() {
    std::wstring dir = updDataDir();
    return dir.empty() ? L"" : dir + L"\\" ZF_FILE L".nuovo-" + std::to_wstring(GetCurrentProcessId()) + L".exe";
}

// La copia della versione precedente, accanto all'exe: "z-f.exe" → "z-f.old.exe"
static std::wstring oldExeName(const std::wstring& exe, const wchar_t* suffix = L"") {
    size_t dot = exe.find_last_of(L'.'), slash = exe.find_last_of(L'\\');
    std::wstring stem = dot != std::wstring::npos && (slash == std::wstring::npos || dot > slash) ? exe.substr(0, dot) : exe;
    return stem + L".old" + suffix + L".exe";
}

// --- il controllo di ogni giorno ------------------------------------------------------------
// Mai controllato, più di UPD_EVERY fa, o in una data futura (l'orologio è stato spostato): si controlla
static bool updDue() {
    long long now = unixNow();
    return UI.updLast <= 0 || UI.updLast > now || now - UI.updLast >= ui::UPD_EVERY;
}

// --- lo scambio dell'exe senza diritti ------------------------------------------------------
// Il processo finisce con l'ultima finestra anche se un thread sta scambiando l'exe: uno scambio in corso si
// aspetta (updExitWait, dentro saveFlush), e da lì in poi non ne parte un altro
enum { SWAP_IDLE, SWAP_BUSY, SWAP_CLOSED };
static volatile LONG g_updSwap = SWAP_IDLE;

// tmp (l'exe nuovo, verificato) al posto di exe, con la copia di prima in "<nome>.old.exe" (o ".old-<n>" se
// quella è ancora in uso). Su NTFS la copia di prima è un collegamento fisico (un secondo nome dello stesso
// file) e il nuovo prende il nome con una sola rinomina: l'exe non manca mai, nemmeno se il PC si spegne.
// Senza collegamenti (FAT, exFAT) o se la rinomina non passa: due rinomine, e in mezzo l'exe non c'è
// (updRecover). link false: solo per le prove, il ramo senza collegamenti
static bool updReplaceNow(const std::wstring& exe, const std::wstring& tmp, bool link) {
    auto unique = [&] { return oldExeName(exe, (L"-" + std::to_wstring(GetTickCount64())).c_str()); };
    std::wstring old = oldExeName(exe);
    bool linked = link && CreateHardLinkW(old.c_str(), exe.c_str(), nullptr);
    if (link && !linked && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (!DeleteFileW(old.c_str())) old = unique();
        linked = CreateHardLinkW(old.c_str(), exe.c_str(), nullptr) != 0;
    }
    if (linked) {
        // Chi guarda l'exe anche solo per un istante (l'antivirus) la fa rifiutare: si riprova, come per i
        // file dei dati (saveThread), prima di ripiegare sulle due rinomine
        for (int t = 0;; t++) {
            if (MoveFileExW(tmp.c_str(), exe.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
            DWORD e = GetLastError();
            if (t + 1 >= ui::UPD_SWAP_TRIES || (e != ERROR_ACCESS_DENIED && e != ERROR_SHARING_VIOLATION)) break;
            Sleep(ui::SAVE_RETRY);
        }
        // Il collegamento non serve più. Se non si togliesse, serve un altro nome: rinominare l'exe su un
        // suo secondo nome non farebbe niente
        if (!DeleteFileW(old.c_str())) old = unique();
    }
    // Il file nuovo non c'è più (l'antivirus l'ha messo in quarantena): l'exe non si tocca nemmeno per un attimo
    if (GetFileAttributesW(tmp.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    if (!MoveFileExW(exe.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        old = unique();
        if (!MoveFileExW(exe.c_str(), old.c_str(), 0)) return false;
    }
    if (MoveFileExW(tmp.c_str(), exe.c_str(), MOVEFILE_WRITE_THROUGH)) return true;
    MoveFileExW(old.c_str(), exe.c_str(), 0); // si rimette com'era
    return false;
}

static bool updReplaceExe(const std::wstring& exe, const std::wstring& tmp, bool link = true) {
    bool ok = InterlockedCompareExchange(&g_updSwap, SWAP_BUSY, SWAP_IDLE) == SWAP_IDLE;
    if (ok) {
        ok = updReplaceNow(exe, tmp, link);
        InterlockedExchange(&g_updSwap, SWAP_IDLE);
    }
    if (!ok) DeleteFileW(tmp.c_str());
    return ok;
}

// L'ultima cosa di saveFlush: al massimo UPD_EXIT_WAIT per lo scambio in corso
static void updExitWait() {
    ULONGLONG until = GetTickCount64() + ui::UPD_EXIT_WAIT;
    while (InterlockedCompareExchange(&g_updSwap, SWAP_CLOSED, SWAP_IDLE) == SWAP_BUSY) {
        if (GetTickCount64() >= until) { hitchLog("uscita: scambio dell'exe non finito", 0, (double)ui::UPD_EXIT_WAIT); return; }
        Sleep(ui::UPD_EXIT_POLL);
    }
}

// Interrotto tra le due rinomine (PC spento, senza collegamenti fisici): restano "<nome>.old.exe" e
// "<nome>.exe.nuovo", e "<nome>.exe" non c'è. Chi lancia la copia di prima la riporta al suo nome.
// exe: quello in esecuzione. Il nome che ha adesso, o "" se non si è toccato niente
static std::wstring updRecover(const std::wstring& exe) {
    size_t slash = exe.find_last_of(L'\\'), dot = exe.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) return L"";
    std::wstring stem = exe.substr(0, dot), ext = exe.substr(dot);
    size_t old = stem.rfind(L".old");
    if (old == std::wstring::npos || (slash != std::wstring::npos && old < slash + 1)) return L"";
    std::wstring tail = stem.substr(old + 4); // "" o "-<numero>"
    if (!tail.empty() && (tail[0] != L'-' || tail.size() < 2 || tail.find_first_not_of(L"0123456789", 1) != std::wstring::npos)) return L"";
    std::wstring primary = stem.substr(0, old) + ext, fresh = primary + L".nuovo";
    // Il segno dello scambio interrotto sono tutti e due: l'exe manca e il nuovo è rimasto a metà strada
    if (GetFileAttributesW(primary.c_str()) != INVALID_FILE_ATTRIBUTES || GetFileAttributesW(fresh.c_str()) == INVALID_FILE_ATTRIBUTES) return L"";
    if (!MoveFileW(exe.c_str(), primary.c_str())) return L"";
    DeleteFileW(fresh.c_str());
    return primary;
}

// --- il lavoro sul thread -------------------------------------------------------------------
struct UpdJob {
    uint64_t gen;
    bool beta, manual;
    std::wstring exe, api;  // api: dove sono le Release (l'API di GitHub, un indirizzo con releases.json, o releases.json in una cartella)
    bool folder = false;    // la sorgente è una cartella: file letti da disco, niente rete (updGet)
    std::wstring dir;       // la cartella, senza barra finale (solo con folder)
    bool checkOnly = false; // build di prova: si controlla, ma non si scarica né si sostituisce l'exe
    int st = UP_ERROR;
    bool rejected = false; // scaricato ma rifiutato (impronta o firma): si dice sempre, anche nel controllo automatico
    std::wstring version, page, err;
    double checkMs = 0, downloadMs = 0;
    int pages = 0; // pagine di Release chieste: più di una se la prima non basta a decidere (updRun)
    // UP_ADMIN: l'exe pronto (updRun lo consegna con il file aperto; lo store lo passa a U) e, per lo
    // scambio fatto con il clic (swap, updSwapRun), dove è, la sua impronta e cosa fare dopo
    std::wstring staged;
    HANDLE hold = nullptr;
    uint8_t digest[32] = {};
    bool swap = false;      // il job è lo scambio con i diritti, non un controllo
    bool restart = true;    // swap riuscito: riavvia le finestre (updRestartAll)
    bool cancelled = false; // swap: il consenso è stato rifiutato
    HWND owner = nullptr;   // swap: la finestra che ha cliccato, per il consenso di Windows
};
// L'esito nello stato del processo, se è ancora quello del controllo in corso (gen). Da qualunque
// thread. Tutte le finestre si ridisegnano (WM_PAINT mette UI.dirty): icona di stato e pallino su ⚙
// sono in ognuna, non solo in quella che ha chiesto, che può non esserci più
static bool updStore(UpdJob* j) {
    AcquireSRWLockExclusive(&g_updLock);
    bool now = j->gen == U.gen;
    HANDLE close = nullptr; // il file di UP_ADMIN che non serve più: si chiude fuori dal lock
    if (now) {
        U.running = false;
        U.asker = nullptr;
        U.st = j->st;
        U.version = j->version;
        U.page = j->page;
        if (j->hold) { // un exe nuovo pronto (UP_ADMIN). Un controllo non parte con U.hold pieno (updCheck): il posto di quello di prima è solo per sicurezza
            close = U.hold;
            U.hold = j->hold;
            U.staged = j->staged;
            memcpy(U.digest, j->digest, sizeof(U.digest));
            j->hold = nullptr;
        }
    } else {
        close = j->hold; // l'esito di un controllo che non vale più
        j->hold = nullptr;
    }
    ReleaseSRWLockExclusive(&g_updLock);
    if (close) CloseHandle(close);
    if (now) winsEach([](HWND h, const std::shared_ptr<WinLive>&) { InvalidateRect(h, nullptr, FALSE); });
    return now;
}

// Lo scambio con i diritti è finito (U.running già falso, updStore): ogni finestra del processo lo sa sul
// suo thread (appUpdateSwapEnded), perché chi aspetta per uscire può essere una finestra qualunque, non
// quella che ha cliccato. Il messaggio si mette in coda dopo il cambio di stato: una finestra che ha
// guardato updSwapRunning() prima lo riceve dopo, una che guarda dopo vede già lo scambio finito
static void updSwapEnded() {
    winsEach([](HWND h, const std::shared_ptr<WinLive>&) { PostMessageW(h, WM_APP_UPDSWAP, 0, 0); });
}

// L'esito che nessuna finestra riceve: chi l'ha chiesto ha chiuso prima (workDrain, o updFinish dopo
// updWindowClosed). Senza questo U resterebbe "in controllo" per sempre: nelle altre finestre l'anello
// girerebbe senza fine e nessun controllo partirebbe più fino al riavvio. Niente avviso né ora salvata:
// sono della finestra
static void updOrphan(WPARAM, LPARAM p) {
    std::unique_ptr<UpdJob> j((UpdJob*)p);
    if (updStore(j.get())) {
        hitchLog("aggiornamento: esito senza finestra", (unsigned)j->st, j->checkMs);
        if (j->swap) updSwapEnded(); // senza finestra che riavvii: chi aspettava per uscire lo sa lo stesso
    }
}
ZF_WORK_FREE(WM_APP_UPDATE, UpdJob, updOrphan)

// L'esito alla finestra che l'ha chiesto. Con il lock: la finestra non passa da updWindowClosed in
// mezzo, e un messaggio messo in coda prima lo libera workDrain, con updOrphan. PostMessageW e non
// workPost, che liberando chiamerebbe updOrphan con il lock già preso
static void updFinish(UpdJob* j) {
    AcquireSRWLockExclusive(&g_updLock);
    bool sent = U.asker && PostMessageW(U.asker, WM_APP_UPDATE, 0, (LPARAM)j);
    ReleaseSRWLockExclusive(&g_updLock);
    if (!sent) updOrphan(0, (LPARAM)j);
}

// WM_DESTROY (core/loop.cpp, uiWndProc, prima di workDrain dell'app): l'esito non può più arrivare qui
static void updWindowClosed() {
    AcquireSRWLockExclusive(&g_updLock);
    if (U.asker == UI.hwnd) U.asker = nullptr;
    ReleaseSRWLockExclusive(&g_updLock);
}

// Un file della sorgente: da una cartella si legge dal disco, il resto è rete (httpGet)
static bool updGet(const UpdJob* j, const std::wstring& where, size_t maxBytes, bool api, std::string& out, std::wstring& err) {
    return j->folder ? fileGet(where, maxBytes, out, err) : httpGet(where, maxBytes, api, out, err);
}

// La cartella dell'exe non è scrivibile: l'exe verificato aspetta nella cartella dei dati (che l'utente
// scrive), con il file aperto per leggere e scrivere ma senza condividere la scrittura né la
// cancellazione: finché il handle è aperto nessuno lo cambia. Lo tiene U (updStore) fino allo scambio.
// Non si riapre con un secondo handle in sola lettura: aperto mentre il primo scrive dovrebbe
// condividere la scrittura, e dopo la chiusura del primo la lascerebbe a chiunque
static bool updStage(UpdJob* j, const std::string& bin, const uint8_t* digest) {
    std::wstring path = updStagedPath();
    DataIo io(DATA_WRITE); // la prima volta la cartella può non esserci
    if (path.empty() || io.err) return false;
    HANDLE h = dataOpen(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, CREATE_ALWAYS);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD w = 0;
    if (!WriteFile(h, bin.data(), (DWORD)bin.size(), &w, nullptr) || w != bin.size()) {
        CloseHandle(h);
        DeleteFileW(path.c_str());
        return false;
    }
    j->staged = path;
    j->hold = h;
    memcpy(j->digest, digest, sizeof(j->digest));
    return true;
}

// Ogni uscita consegna il lavoro con updFinish
static void updRun(std::unique_ptr<UpdJob> own) {
    UpdJob* j = own.release();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    double t0 = nowMs();
    // La versione più alta del canale, più nuova di questa. Le Release arrivano dalla più nuova, e
    // quelle delle altre app (o, per chi non vuole le beta, le beta) possono riempire una pagina
    // intera: ci si ferma alla prima pagina con una Release dell'app del canale, o con una non più
    // nuova di questa (le pagine dopo sono più vecchie), al massimo UPD_PAGES
    SemVer cur = semverParse(toUtf8(ZF_VERSION)), best;
    JVal root;
    const JVal* rel = nullptr;
    bool seen = false;
    for (int page = 1; page <= ui::UPD_PAGES && !seen; page++) {
        j->pages = page;
        std::string json;
        std::wstring url = j->folder ? j->api : j->api + L"?per_page=" + std::to_wstring(ui::UPD_PAGE) + L"&page=" + std::to_wstring(page);
        if (!updGet(j, url, ui::UPD_JSON_MAX, true, json, j->err)) { j->checkMs = nowMs() - t0; updFinish(j); return; }
        if (json.compare(0, 3, "\xEF\xBB\xBF") == 0) json.erase(0, 3); // un releases.json scritto a mano o da PowerShell può avere il BOM
        root = JVal();
        JParser jp{ json.data(), json.data() + json.size() };
        if (!jp.val(root) || root.t != JVal::J_ARR) {
            j->err = j->folder ? L"releases.json non valido" : L"risposta di GitHub non valida";
            j->checkMs = nowMs() - t0;
            updFinish(j);
            return;
        }
        for (const JVal& r : root.a) {
            if (r.t != JVal::J_OBJ || r.flag("draft")) continue;
            SemVer v = semverParse(tagVersion(r.str("tag_name")));
            if (!v.ok) continue; // un'altra app, o un tag che non è una versione
            bool channel = !r.flag("prerelease") || j->beta, newer = semverCmp(v, cur) > 0;
            // Ci si ferma anche a una Release dell'app fuori dal canale ma non più nuova di questa:
            // quelle dopo sono più vecchie. Se no chi non vuole le beta, finché escono solo beta,
            // scorrerebbe tutte le pagine a ogni controllo
            if (channel || !newer) seen = true;
            if (!channel || !newer || (rel && semverCmp(v, best) <= 0)) continue;
            best = v;
            rel = &r;
        }
        if (j->folder || root.a.size() < (size_t)ui::UPD_PAGE) break; // l'ultima pagina (una cartella ha un solo releases.json)
    }
    j->checkMs = nowMs() - t0;
    if (!rel) { j->st = UP_CURRENT; updFinish(j); return; }
    std::string ver = tagVersion(rel->str("tag_name"));
    j->version = fromUtf8(ver);
    j->page = j->folder ? j->dir : fromUtf8(rel->str("html_url")); // da una cartella, "scaricare a mano" è aprire la cartella
    if (j->checkOnly) { j->st = UP_MANUAL; j->err = L"la build di prova non si sostituisce"; updFinish(j); return; }
    // L'exe e la sua firma tra i file della Release (da una cartella stanno accanto a releases.json,
    // con il loro nome: l'indirizzo che il file dichiara non conta)
    std::string name = toUtf8(ZF_FILE) + "-" + ver + ".exe", exeUrl, sigUrl;
    bool haveExe = false, haveSig = false; // da una cartella l'indirizzo non c'è, o non conta: basta che i file siano nell'elenco
    long long size = -1;
    uint8_t digest[32];
    bool haveDigest = false;
    if (const JVal* assets = rel->get("assets"))
        for (const JVal& a : assets->a) {
            std::string n = a.str("name");
            if (n == name) { haveExe = true; exeUrl = a.str("browser_download_url"); size = a.num("size"); haveDigest = parseDigest(a.str("digest"), digest); }
            else if (n == name + ".sig") { haveSig = true; sigUrl = a.str("browser_download_url"); }
        }
    j->st = UP_MANUAL; // da qui in poi un problema lascia almeno il collegamento alla Release
    // Il nome viene dal tag, che non è controllato: da una cartella solo i caratteri di una versione (cifre, lettere, . - +),
    // così non porta fuori dalla cartella e Windows non lo tronca o rifiuta (un NUL, * ? " < > |)
    bool nameOk = !j->folder || ver.find_first_not_of("0123456789.-+abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") == std::string::npos;
    bool where = j->folder || (!exeUrl.empty() && !sigUrl.empty());
    if (!haveExe || !haveSig || !where || !haveDigest || size <= 0 || size > ui::UPD_EXE_MAX || !nameOk) {
        j->err = j->folder ? L"la cartella non ha l'exe firmato" : L"la Release non ha l'exe firmato";
        updFinish(j);
        return;
    }
    std::wstring exeAt = j->folder ? j->dir + L"\\" + fromUtf8(name) : fromUtf8(exeUrl);
    std::wstring sigAt = j->folder ? exeAt + L".sig" : fromUtf8(sigUrl);
    // Un'altra finestra dell'app ha già messo al suo posto la versione nuova: l'exe sul disco ha
    // l'impronta di quella pubblicata (si riconosce dall'impronta, non dalla copia di prima, che con lo
    // scambio fatto con i diritti sta nella cartella dei dati)
    std::string disk;
    uint8_t h[32];
    if (readWhole(j->exe, disk) && sha256(disk.data(), disk.size(), h) && !memcmp(h, digest, 32)) {
        j->st = UP_READY;
        updFinish(j);
        return;
    }
    double t1 = nowMs();
    std::string sig, bin;
    bool got = updGet(j, sigAt, ui::UPD_SIG_MAX, false, sig, j->err) && updGet(j, exeAt, ui::UPD_EXE_MAX, false, bin, j->err);
    j->downloadMs = nowMs() - t1;
    if (!got) { j->st = UP_ERROR; updFinish(j); return; }
    if ((long long)bin.size() != size || !sha256(bin.data(), bin.size(), h) || memcmp(h, digest, 32)) {
        j->st = UP_ERROR;
        j->rejected = true;
        j->err = L"il file scaricato non corrisponde a quello pubblicato";
        updFinish(j);
        return;
    }
    if (!signatureOk(h, sig)) {
        j->st = UP_ERROR;
        j->rejected = true;
        j->err = L"la firma dell'exe non è valida";
        updFinish(j);
        return;
    }
    // Accanto all'exe (stesso disco), poi lo scambio (updReplaceExe). Se la copia precedente è ancora
    // in uso (una finestra della versione di prima) non si può sostituire: se ne fa un'altra.
    std::wstring tmp = j->exe + L".nuovo";
    if (!writeWhole(tmp, bin)) {
        // Cartella protetta (Program Files): non è un errore, l'exe è pronto e lo scambia il clic con il
        // consenso di Windows. Solo "accesso negato": un disco pieno o un antivirus restano UP_MANUAL
        if (GetLastError() == ERROR_ACCESS_DENIED && updStage(j, bin, h)) { j->st = UP_ADMIN; updFinish(j); return; }
        j->err = L"la cartella di " ZF_NAME L" non è scrivibile";
        updFinish(j);
        return;
    }
    if (!updReplaceExe(j->exe, tmp)) {
        j->err = L"l'exe di " ZF_NAME L" non si può sostituire";
        updFinish(j);
        return;
    }
    j->st = UP_READY;
    updFinish(j);
}

// --- lo scambio con i diritti (UP_ADMIN) ------------------------------------------------------
// Con l'exe in una cartella che l'utente non scrive, lo scambio lo fa la shell di Windows
// (IFileOperation) in un lotto, con il consenso di amministratore che chiede lei con la sua finestra
// (DESIGN comune §1.7: una finestra di Windows non è una nostra). Nessun processo in più e nessun
// argomento di avvio. Provato con prove\diritti-prova.cpp: dal processo senza diritti il consenso parte
// da solo e un exe in uso si rinomina. FOF_NOERRORUI e FOF_SILENT NON vanno messi: sopprimono il
// consenso e il lotto fallisce subito con "accesso negato"
#ifndef FOFX_REQUIREELEVATION
#define FOFX_REQUIREELEVATION 0x10000000
#endif
#ifndef FOFX_NOCOPYHOOKS
#define FOFX_NOCOPYHOOKS 0x00800000
#endif
struct AdminOp {
    bool move;                      // sposta (o rinomina, nella stessa cartella); altrimenti copia
    std::wstring src, dir, name;    // il file, la cartella di arrivo e il nome che prende
};

// Il codice del lotto (0x80270000, COPYENGINE_E_USER_CANCELLED: consenso rifiutato). L'esito vero lo dice il
// disco: PerformOperations dà S_OK anche se un passo è fallito, e GetAnyOperationsAborted lo segnala
static HRESULT updAdminBatch(HWND owner, const std::vector<AdminOp>& ops) {
    IFileOperation* fo = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&fo));
    if (FAILED(hr)) return hr;
    hr = fo->SetOperationFlags(FOF_NOCONFIRMATION | FOFX_NOCOPYHOOKS | FOFX_REQUIREELEVATION);
    if (owner) fo->SetOwnerWindow(owner);
    for (size_t i = 0; SUCCEEDED(hr) && i < ops.size(); i++) {
        const AdminOp& o = ops[i];
        IShellItem *src = nullptr, *dir = nullptr;
        hr = SHCreateItemFromParsingName(o.src.c_str(), nullptr, IID_PPV_ARGS(&src));
        if (SUCCEEDED(hr)) hr = SHCreateItemFromParsingName(o.dir.c_str(), nullptr, IID_PPV_ARGS(&dir));
        if (SUCCEEDED(hr)) hr = o.move ? fo->MoveItem(src, dir, o.name.c_str(), nullptr) : fo->CopyItem(src, dir, o.name.c_str(), nullptr);
        if (src) src->Release();
        if (dir) dir->Release();
    }
    if (SUCCEEDED(hr)) {
        hr = fo->PerformOperations();
        BOOL aborted = FALSE;
        if (SUCCEEDED(hr) && SUCCEEDED(fo->GetAnyOperationsAborted(&aborted)) && aborted) hr = E_ABORT;
    }
    fo->Release();
    return hr;
}

static bool updSameVolume(const std::wstring& a, const std::wstring& b) {
    wchar_t va[MAX_PATH], vb[MAX_PATH];
    return GetVolumePathNameW(a.c_str(), va, MAX_PATH) && GetVolumePathNameW(b.c_str(), vb, MAX_PATH) && !_wcsicmp(va, vb);
}

// Sul thread, dal clic (updAdminStart). La copia di prima esce dalla cartella protetta (un exe in uso si
// rinomina, non si cancella) nella cartella dei dati, dove la toglie updCleanRun; poi l'exe nuovo, già
// verificato e tenuto aperto, prende il suo posto per copia. Se la cartella dei dati è su un altro
// volume lo spostamento sarebbe una copia con cancellazione, che un exe in uso rifiuta: la copia di
// prima resta dov'è con un altro nome, e il nuovo avvio (updCleanRun) dice che si cancella a mano
static void updSwapRun(std::unique_ptr<UpdJob> own) {
    UpdJob* j = own.release();
    double t0 = nowMs();
    j->st = UP_ADMIN; // se qualcosa non va resta com'era: un altro clic riprova
    bool co = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));
    std::wstring exeDir = updParentDir(j->exe), leaf = j->exe.substr(exeDir.size() + 1), dataDir = updParentDir(j->staged);
    bool same = updSameVolume(j->exe, j->staged);
    std::wstring oldName = oldExeName(leaf, (L"-" + std::to_wstring(GetTickCount64())).c_str()), oldDir = same ? dataDir : exeDir;
    HRESULT hr = updAdminBatch(j->owner, { { true, j->exe, oldDir, oldName }, { false, j->staged, exeDir, leaf } });
    std::string disk;
    uint8_t h[32];
    // Più letture: un antivirus che scansiona l'exe appena copiato può farne fallire una, e senza questo
    // lo scambio riuscito sembrerebbe fallito e il ripristino rimetterebbe la copia di prima sul nuovo
    // (solo se la copia di prima è uscita: con il consenso rifiutato non c'è niente da aspettare)
    std::wstring moved = oldDir + L"\\" + oldName;
    bool done = false;
    for (int t = 0; t < ui::UPD_VERIFY_TRIES && !done; t++) {
        if (t && GetFileAttributesW(moved.c_str()) == INVALID_FILE_ATTRIBUTES) break;
        if (t) Sleep(ui::UPD_VERIFY_WAIT);
        done = readWhole(j->exe, disk) && sha256(disk.data(), disk.size(), h) && !memcmp(h, j->digest, 32);
    }
    wchar_t code[40];
    _snwprintf(code, 39, L"0x%08lx", (unsigned long)hr);
    code[39] = 0;
    if (!done && GetFileAttributesW(moved.c_str()) != INVALID_FILE_ATTRIBUTES) {
        // La copia di prima è uscita e la nuova non è arrivata (disco pieno, un antivirus, o il file è
        // arrivato troncato): l'app non resterebbe dov'era. Si rimette com'era, con un altro consenso
        // che l'utente può rifiutare: allora l'avviso dice dove sta la copia di prima
        updAdminBatch(j->owner, { { true, moved, exeDir, leaf } });
        if (GetFileAttributesW(moved.c_str()) == INVALID_FILE_ATTRIBUTES)
            j->err = std::wstring(L"lo scambio si è interrotto e l'exe è stato rimesso com'era (") + code + L")";
        else
            j->err = L"lo scambio si è interrotto e manca l'exe: la copia di prima è " + moved;
    } else if (done) {
        j->st = UP_READY;
        // Il file pronto non serve più (lo toglie updCleanRun): si chiude qui, sul thread, e non
        // dall'esito sul thread dell'interfaccia (chiudere un exe appena scritto può aspettare l'antivirus)
        AcquireSRWLockExclusive(&g_updLock);
        HANDLE hold = U.hold;
        U.hold = nullptr;
        U.staged.clear();
        ReleaseSRWLockExclusive(&g_updLock);
        if (hold) CloseHandle(hold);
    } else if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED) || hr == (HRESULT)0x80270000L) { // 0x80270000: COPYENGINE_E_USER_CANCELLED, il «No» del consenso (provato)
        j->cancelled = true;
    } else {
        j->err = std::wstring(L"Windows non ha fatto lo scambio (") + code + L")";
    }
    if (co) CoUninitialize();
    j->checkMs = nowMs() - t0;
    updFinish(j);
}

// --- thread dell'interfaccia ----------------------------------------------------------------

// manual: chiesto dall'utente (clic sull'icona accanto alla versione): risponde sempre con un avviso
static void updCheck(bool manual) {
    if (int st = updRead(); st == UP_CHECKING || st == UP_READY || st == UP_ADMIN) return;
    bool checkOnly = false;
#ifdef ZF_DEV
    // La build di prova si aggiorna ricompilando: controlla solo a richiesta, per provare l'icona
    if (U.base.empty()) { if (!manual) return; checkOnly = true; }
#endif
    // Il controllo automatico lo fa solo la finestra principale (con il server di prova, ogni finestra), e
    // mai senza sapere se è acceso: impostazioni.txt non ancora letto, o che c'è e non si legge
    if (!manual && (!UI.updAuto || UI.setBad || !UI.setRead || (!UI.mainInstance && U.base.empty()))) return;
    std::wstring exe = exePath();
    if (exe.empty() || appSlowPath(exe)) { // su una condivisione: lo scambio lo farebbe la rete, a metà
        if (manual) notice(ZF_NAME L" è su un'unità di rete: gli aggiornamenti si scaricano a mano", false);
        return;
    }
    // Il controllo si prende con il lock, prima del thread: due finestre che cliccano insieme non ne
    // avviano due
    uint64_t gen = workGen();
    AcquireSRWLockExclusive(&g_updLock);
    bool busy = U.running || U.st == UP_READY || U.st == UP_ADMIN;
    int before = U.st;
    if (!busy) {
        U.running = true;
        U.st = UP_CHECKING;
        U.gen = gen;
        U.asker = UI.hwnd;
        U.checkAt = nowMs();
    }
    ReleaseSRWLockExclusive(&g_updLock);
    if (busy) return;
    // Dove sono le Release: --aggiorna-da (prove), altrimenti la sorgente dell'app (GitHub o ZF_UPD_SOURCE).
    // Una cartella ha releases.json dentro, un server di prova pure; l'API di GitHub no
    std::wstring src = U.base.empty() ? std::wstring(kUpdFixed) : U.base;
    bool folder = updIsFolder(src);
    // La barra finale si toglie, ma non quella della radice di un disco ("C:\": senza, "C:" è la cartella corrente di C)
    while (folder && src.size() > 1 && (src.back() == L'\\' || src.back() == L'/') && !(src.size() == 3 && src[1] == L':')) src.pop_back();
    std::unique_ptr<UpdJob> j(new UpdJob{ gen, updBeta(), manual, exe,
                                          folder ? src + L"\\releases.json" : U.base.empty() ? src : src + L"/releases.json" });
    j->checkOnly = checkOnly;
    j->folder = folder;
    if (folder) j->dir = src;
    if (!workStart<updRun>(j)) { // il thread non parte: com'era prima
        DWORD err = GetLastError();
        AcquireSRWLockExclusive(&g_updLock);
        if (U.gen == gen) { U.running = false; U.asker = nullptr; U.st = before; U.checkAt = 0; }
        ReleaseSRWLockExclusive(&g_updLock);
        if (manual) { // chi l'ha chiesto non resta senza risposta; il controllo di ogni giorno riprova da sé
            SetLastError(err);
            workStartFailed(L"Impossibile controllare gli aggiornamenti");
        }
        return;
    }
    UI.dirty = true;
}

static void updRestartAll();

// Lo scambio dell'exe con i diritti è in corso (il consenso di Windows aspetta, o il lotto lavora)? Per chi
// decide di uscire: uscire adesso lascerebbe l'exe rinominato e il nuovo a metà, un programma che non
// parte più. U.running da solo vale anche per un controllo, che si può lasciare; con UP_ADMIN è lo
// scambio. Chi aspetta, aspetta anche il consenso, che l'utente può lasciare aperto a lungo (come per la
// finestra di avanzamento della shell nelle operazioni sui file); a scambio finito arriva
// appUpdateSwapEnded (updSwapEnded) sul thread di ogni finestra
[[maybe_unused]] static bool updSwapRunning() {
    AcquireSRWLockShared(&g_updLock);
    bool r = U.running && U.st == UP_ADMIN;
    ReleaseSRWLockShared(&g_updLock);
    return r;
}

// Il clic su una versione nuova in UP_ADMIN (updMenuLabel, l'icona con lo scudo): lo scambio con il
// consenso di amministratore di Windows, su un thread (il consenso aspetta l'utente), poi, se riesce,
// il riavvio come per UP_READY. Il riavvio resta senza diritti: li ha avuti solo la shell, per il
// lotto. Lo chiama il clic (updClick): in un altro stato non fa niente. restart: false solo
// per le prove, che non vogliono un secondo processo
[[maybe_unused]] static void updAdminStart(bool restart = true) {
    AcquireSRWLockExclusive(&g_updLock);
    bool running = U.st == UP_ADMIN && U.running, ok = U.st == UP_ADMIN && !U.running && U.hold;
    std::unique_ptr<UpdJob> j;
    if (ok) {
        j.reset(new UpdJob{ U.gen, false, true, exePath() });
        j->staged = U.staged;
        j->version = U.version;
        j->page = U.page;
        memcpy(j->digest, U.digest, sizeof(j->digest));
        j->swap = true;
        j->restart = restart;
        j->owner = UI.hwnd;
        if (j->exe.empty()) ok = false;
        else { U.running = true; U.asker = UI.hwnd; }
    }
    ReleaseSRWLockExclusive(&g_updLock);
    if (!ok) {
        if (running) notice(L"Aggiornamento già in corso: aspetta il consenso di Windows", true); // un secondo clic non resta senza risposta
        return;
    }
    if (!workStart<updSwapRun>(j)) {
        DWORD err = GetLastError();
        AcquireSRWLockExclusive(&g_updLock);
        U.running = false;
        U.asker = nullptr;
        ReleaseSRWLockExclusive(&g_updLock);
        updSwapEnded(); // un'altra finestra può aver visto updSwapRunning() nel frattempo
        SetLastError(err);
        workStartFailed(L"Impossibile aggiornare");
    }
}

// L'avviso di una versione nuova: il motore dice che cosa è pronto, l'app dove si clicca (appUpdatePlace). Vuoto negli
// altri stati. Il posto viene prima del resto: in una finestra stretta l'avviso si tronca in fondo
static std::wstring updNewText(const UpdJob& j) {
    const std::wstring v = std::wstring(ZF_NAME L" ") + j.version, place = appUpdatePlace();
    if (j.st == UP_READY) return v + L" è pronto: parte subito " + place + L", o al prossimo avvio";
    if (j.st == UP_ADMIN) return v + L" è pronto: si mette " + place + L", con il consenso di amministratore";
    if (j.st == UP_MANUAL) return L"C'è " + v + L": si scarica " + place + L" (" + j.err + L")";
    return std::wstring();
}

static void onUpdate(UpdJob* j) {
    std::unique_ptr<UpdJob> own(j);
    if (!updStore(j)) return;
    if (j->swap) { // lo scambio con i diritti, dal clic
        hitchLog("aggiornamento: scambio con i diritti", (unsigned)j->st, j->checkMs);
        if (!j->err.empty()) hitchLog(("aggiornamento: " + toUtf8(j->err)).c_str(), (unsigned)j->st, 0);
        if (j->st == UP_READY) {
            // Anche con il riavvio: una finestra chiusa e nascosta in attesa (UI.closePending) non si riavvia
            // (restartBegin) e senza questo non si chiuderebbe mai; una che si riavvia non ha niente da richiudere
            if (j->restart) updRestartAll();
            else notice(ZF_NAME L" " + j->version + L" è pronto", true);
        } else if (j->cancelled) notice(L"Aggiornamento annullato", false);
        else notice(L"Aggiornamento non riuscito: " + j->err, false);
        updSwapEnded();
        UI.dirty = true;
        return;
    }
    hitchLog("aggiornamento: controllo", (unsigned)j->st, j->checkMs);
    if (j->pages > 1) hitchLog("aggiornamento: pagine chieste", (unsigned)j->pages, 0); // un controllo lento per le pagine, non per la rete
    if (j->downloadMs > 0) hitchLog("aggiornamento: download", (unsigned)j->st, j->downloadMs);
    if (!j->err.empty()) hitchLog(("aggiornamento: " + toUtf8(j->err)).c_str(), (unsigned)j->st, 0); // il perché, per chi legge il registro
    if (j->st != UP_ERROR) { UI.updLast = unixNow(); settingsSave(); }
    if (std::wstring text = updNewText(*j); !text.empty()) notice(text, j->st != UP_MANUAL, j->st == UP_ADMIN ? IC_SHIELD : 0);
    else if (j->manual && j->st == UP_CURRENT) notice(ZF_NAME L" " ZF_VERSION L" è l'ultima versione", true);
    else if (j->rejected) notice(ZF_NAME L" " + j->version + L" scaricato e scartato: " + j->err, false);
    else if (j->manual) notice(L"Aggiornamenti non controllati: " + j->err, false);
    UI.dirty = true;
}

// Riavvio con l'exe nuovo: tutte le finestre dell'app si chiudono, e il processo, finita l'ultima,
// ne avvia uno solo che le riapre tutte, ognuna al suo posto e con il suo stato (restartKeep,
// restartQueue, restartLaunch). Il processo nuovo riceve --riavvio=<pid> e --finestra=<posto> della
// prima, più gli argomenti dell'app (appRestartArgs), e legge lui riavvio-<pid>.txt (in [z]f
// sidebar.cpp e onStartTabs)
static void restartBegin(bool clicked) {
    if (UI.restartOnExit || UI.closePending) return;
    // Il processo si riavvia: anche una finestra che sta partendo adesso (Ctrl+N, una cartella da
    // fuori con finestre_separate), che il messaggio non raggiunge, si chiude per il riavvio (winRun).
    // Nel processo che ha cliccato il flag lo alza già updRestartAll, prima di avvisare le altre; qui
    // solo se questa si riavvia davvero (negli altri processi, la prima finestra che riceve il messaggio)
    InterlockedExchange(&g_restartAll, 1);
    UI.restartOnExit = true;
    UI.restartActive = clicked || GetForegroundWindow() == UI.hwnd;
    UI.restartPlace.length = sizeof(WINDOWPLACEMENT);
    GetWindowPlacement(UI.hwnd, &UI.restartPlace);
    PostMessageW(UI.hwnd, WM_CLOSE, 0, 0); // in [z]f, con operazioni sui file in corso aspetta che finiscano
}

// Le finestre di questo processo dal suo elenco; gli altri processi dell'app (in [z]f --new-window) si
// riavviano ognuno per sé, con il suo file
static void updRestartAll() {
    InterlockedExchange(&g_restartAll, 1); // prima di winsEach: chi entra in g_wins dopo lo vede (winRun)
    othersPost(g_msgRestart, 0);
    HWND me = UI.hwnd;
    winsEach([me](HWND h, const std::shared_ptr<WinLive>&) { if (h != me) PostMessageW(h, g_msgRestart, 0, 0); });
    restartBegin(true);
}

// Le finestre del processo che si riaprono dopo l'aggiornamento, la principale per prima: la
// riapre la riga di comando (restartLaunch), le altre lei (riavvio-<pid>.txt)
struct RestartWin {
    std::wstring place; // "sinistra,alto,destra,basso,stato,primo piano" (placeText, placeParse)
    bool main;          // la finestra principale: va per prima
    std::string tabs;   // lo stato della finestra, dall'app (appRestartSave; in [z]f le schede)
};
static std::vector<RestartWin> g_restartWins; // con g_restartLock: le scrivono i thread delle finestre
static SRWLOCK g_restartLock = SRWLOCK_INIT;
static std::wstring g_restartArgs;            // con g_restartLock: gli argomenti dell'app (appRestartArgs)

// WM_DESTROY di una finestra che si chiude per il riavvio: dove era, e il suo stato
static void restartKeep() {
    if (!UI.restartOnExit) return;
    RestartWin w{ placeText(UI.restartPlace, UI.restartActive), UI.mainInstance, appRestartSave() };
    AcquireSRWLockExclusive(&g_restartLock);
    g_restartWins.insert(w.main ? g_restartWins.begin() : g_restartWins.end(), std::move(w));
    std::wstring args = appRestartArgs(); // finché la finestra c'è: in [z]f il mutex lo chiude l'ultima, dopo questo
    if (!args.empty()) g_restartArgs = std::move(args);
    ReleaseSRWLockExclusive(&g_restartLock);
}

// Fine processo, prima di saveFlush: lo stato di tutte le finestre in riavvio-<pid>.txt, quello
// delle altre dopo la loro riga "finestra=". true se il processo si riapre
static bool restartQueue() {
    if (g_restartWins.empty()) return false; // le finestre sono finite: nessun altro thread scrive
    saveDataAsync((L"riavvio-" + std::to_wstring(GetCurrentProcessId()) + L".txt").c_str(), winsSerialize(g_restartWins));
    return true;
}

// Fine processo, dopo saveFlush: l'app si riapre con l'exe nuovo, la prima finestra dov'era
static void restartLaunch() {
    std::wstring exe = exePath();
    std::wstring cmd = L"\"" + exe + L"\" --riavvio=" + std::to_wstring(GetCurrentProcessId()) + L" --finestra=" +
                       g_restartWins[0].place + g_restartArgs;
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

// La cartella (con la barra finale) accetta un file nuovo? Un file provvisorio che sparisce alla chiusura
static bool updDirWritable(const std::wstring& dir) {
    // DELETE: lo chiede la documentazione di FILE_FLAG_DELETE_ON_CLOSE (su questo Windows funziona anche senza)
    HANDLE h = CreateFileW((dir + L"~z-prova-" + std::to_wstring(GetCurrentProcessId())).c_str(), GENERIC_WRITE | DELETE, FILE_SHARE_DELETE,
                           nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    CloseHandle(h);
    return true;
}

// Dopo il primo frame: via la copia della versione precedente (se nessuno la usa più) e il primo
// controllo più tardi, per non contendere disco e rete all'avvio
struct UpdClean { HWND hwnd; std::wstring exe; DWORD restartPid; };

static void updCleanRun(std::unique_ptr<UpdClean> c) {
    const std::wstring* exe = &c->exe;
    // Dopo "Aggiorna" la versione di prima lancia questa mentre sta ancora uscendo: finché il suo
    // processo c'è, il suo exe (z-f.old.exe) non si può cancellare. Si aspetta, al massimo un po'
    if (c->restartPid) {
        HANDLE old = OpenProcess(SYNCHRONIZE, FALSE, c->restartPid);
        if (old) { WaitForSingleObject(old, ui::UPD_OLD_WAIT); CloseHandle(old); }
    }
    // Lanciata la copia di prima dopo uno scambio interrotto: torna al suo nome
    if (std::wstring back = updRecover(*exe); !back.empty()) {
        g_exeRestored = std::move(back);
        InterlockedExchange(&g_updRestored, 1);
        PostMessageW(c->hwnd, WM_APP_UPDCLEAN, 2, 0);
        return;
    }
    // Accanto all'exe, e nella cartella dei dati (dove lo scambio con i diritti mette la copia di
    // prima e dove aspetta l'exe pronto di UP_ADMIN, updStagedPath: uno ancora tenuto aperto da una
    // finestra non si cancella, e va bene). left: la copia di prima rimasta accanto all'exe in una
    // cartella protetta (lo scambio con i diritti, con la cartella dei dati su un altro volume): non si
    // cancella senza amministratore, e la riga lo dice. Un "accesso negato" in una cartella scrivibile
    // è una copia ancora in uso, non questo
    bool removed = false, left = false;
    auto sweep = [&](const std::wstring& pattern, bool old, bool beside) {
        std::wstring dir = pattern.substr(0, pattern.find_last_of(L'\\') + 1);
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return;
        do {
            if (DeleteFileW((dir + fd.cFileName).c_str())) removed = removed || old;
            else if (beside && GetLastError() == ERROR_ACCESS_DENIED && !updDirWritable(dir)) left = true;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    };
    sweep(oldExeName(*exe, L"*"), true, true);
    std::wstring data = updDataDir();
    if (DataIo io(DATA_REMOVE); !io.err) {
        sweep(oldExeName(data + exe->substr(exe->find_last_of(L'\\')), L"*"), true, false);
        sweep(data + L"\\" ZF_FILE L".nuovo*.exe", false, false); // l'exe pronto di UP_ADMIN, scambiato o non più nuovo
    }
    // Il .nuovo rimasto è di un aggiornamento interrotto. Con lui lì, se l'interruzione è tra il collegamento e
    // la rinomina, la "copia" tolta era un secondo nome dell'exe di prima: non è cambiato niente
    if (DeleteFileW((*exe + L".nuovo").c_str()) && !c->restartPid) removed = false;
    // "Aggiornato a …": dopo un riavvio dall'aggiornamento, o quando si toglie la copia di prima
    // La copia rimasta nella cartella protetta si dice solo al primo avvio dopo lo scambio (restartPid):
    // se resta lì per sempre, un avviso a ogni avvio direbbe "Aggiornato a …" senza che sia cambiato niente
    if (!c->restartPid) left = false;
    if (removed || left || c->restartPid) PostMessageW(c->hwnd, WM_APP_UPDCLEAN, left ? 1 : 0, 0);
}

// Apre con la shell, dal thread che la chiama (mai il thread UI): un file con la sua app, un indirizzo.
// 0 se riuscito, altrimenti il codice di Windows. quiet: la shell non mostra la sua finestra d'errore,
// perché l'errore lo dice chi chiama (un avviso solo)
static DWORD shellOpenNow(const wchar_t* path, bool quiet = false) {
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    SHELLEXECUTEINFOW sei = { sizeof(sei) };
    sei.fMask = SEE_MASK_NOASYNC | (quiet ? SEE_MASK_FLAG_NO_UI : 0); // NOASYNC: il thread finisce subito dopo
    sei.lpVerb = L"open";
    sei.lpFile = path;
    sei.nShow = SW_SHOWNORMAL;
    bool ok = ShellExecuteExW(&sei) != 0;
    DWORD e = ok ? 0 : GetLastError();
    if (SUCCEEDED(co)) CoUninitialize();
    return ok ? 0 : (e ? e : ERROR_GEN_FAILURE); // un errore senza codice si dice lo stesso
}

// La pagina di una Release nel browser, o la cartella degli aggiornamenti: la shell può far aspettare,
// quindi su un thread; se non va lo dice la finestra (WM_APP_UPDOPEN)
#ifdef ZF_UPD_SOURCE
static const wchar_t kUpdOpenFail[] = L"Impossibile aprire la cartella degli aggiornamenti";
#else
static const wchar_t kUpdOpenFail[] = L"Impossibile aprire la pagina";
#endif
struct UpdUrl { HWND hwnd; std::wstring url; };
static void updUrlRun(std::unique_ptr<UpdUrl> u) {
    if (DWORD err = shellOpenNow(u->url.c_str(), true)) PostMessageW(u->hwnd, WM_APP_UPDOPEN, err, 0);
}
static void updOpenUrl(const std::wstring& url) {
    std::unique_ptr<UpdUrl> u(new UpdUrl{ UI.hwnd, url });
    if (!workStart<updUrlRun>(u)) workStartFailed(kUpdOpenFail);
}
// Il clic sulla versione: le novità e il download di questa
[[maybe_unused]] static void updOpenRelease() { updOpenUrl(kUpdThisRelease); }

// Il clic sul glifo (o sulla riga con una versione nuova): aggiorna, apre la Release, o controlla di nuovo
[[maybe_unused]] static void updClick() {
    std::wstring page;
    int st = updRead(nullptr, nullptr, &page); // lo stato è del processo, con il suo lock
    if (st == UP_READY) updRestartAll();
    else if (st == UP_ADMIN) updAdminStart(); // exe in una cartella protetta: lo scambio con il consenso di Windows, poi il riavvio
    else if (st == UP_MANUAL && !page.empty()) updOpenUrl(page);
    else updCheck(true);
}

static void updStartup() {
    std::wstring exe = exePath();
    if (!exe.empty() && !appSlowPath(exe)) {
        std::unique_ptr<UpdClean> c(new UpdClean{ UI.hwnd, exe, UI.restartPid });
        workStart<updCleanRun>(c);
    }
    // Con --aggiorna-da (prove) il controllo parte quasi subito e non aspetta un giorno dall'ultimo
    if (!U.base.empty()) UI.updLast = 0;
    SetTimer(UI.hwnd, TIMER_UPD, U.base.empty() ? ui::UPD_DELAY : ui::UPD_DELAY_TEST, nullptr);
    UI.updArmed = true;
    updSchedule();
}

// Chi tiene l'app pochi secondi non arriva a UPD_DELAY: se il controllo è in ritardo, il primo giro si
// anticipa. Lo chiamano updStartup e settingsLoaded, in qualunque ordine arrivino: prima delle impostazioni non
// si sa quando è stato l'ultimo
static void updSchedule() {
    if (UI.updArmed && UI.setRead && !UI.setBad && U.base.empty() && updDue()) SetTimer(UI.hwnd, TIMER_UPD, ui::UPD_DELAY_SOON, nullptr);
}

static void updOnTimer() { // ogni tanto: un giorno dopo l'ultimo controllo se ne fa un altro
    SetTimer(UI.hwnd, TIMER_UPD, ui::UPD_TICK, nullptr);
    if (UI.setRead) UI.updArmed = false; // senza le impostazioni il primo giro resta da anticipare
    if (updDue()) updCheck(false);
}

// wParam (updCleanRun): 1 la copia di prima è rimasta nella cartella dell'exe, che è protetta; 2 uno
// scambio interrotto, e l'exe è tornato al suo nome
static void onUpdClean(WPARAM what) {
    // L'avviso sta in una riga di circa 40 caratteri e dura pochi secondi: con la copia rimasta dice solo
    // quella (che l'app si è aggiornata lo mostra già il riavvio); non c'è posto per «con i diritti di amministratore»
    notice(what == 2 ? std::wstring(L"Ripristinato " ZF_FILE L".exe: riapri l'app")
           : what ? std::wstring(L"Togli la copia di prima accanto all'exe") : L"Aggiornato a " ZF_NAME L" " ZF_VERSION, true);
}

// --- disegno --------------------------------------------------------------------------------
// Icona dello stato, centrata in (x, y, w, h): anello di punti mentre controlla, spunta se è
// aggiornato, freccia di download se c'è una versione nuova, frecce circolari se non si sa ancora
static float updIconW() { return (float)FI.lineH; }

static void drawUpdateIcon(float x, float y, float w, float h, float k) {
    // Un controllo dura 300–800 ms, meno di un giro: l'anello resta fino al giro intero, se no si
    // vedrebbe solo un lampo. Senza animazioni l'anello è fermo, e il risultato si mostra subito
    double checkAt = 0;
    int st = updRead(&checkAt);
    bool spin = st == UP_CHECKING || (UI.animations && checkAt > 0 && nowMs() - checkAt < ui::SPIN_PERIOD);
    if (spin) { drawSpinner(x + w * 0.5f, y + h * 0.5f, floorf(FI.lineH * ui::SPIN_SIZE), fadeA(C_DIM, k)); return; }
    uint32_t cp = IC_SYNC, col = C_FAINT;
    if (st == UP_CURRENT) { cp = IC_DONE; col = C_DIM; }
    else if (st == UP_READY || st == UP_MANUAL) { cp = IC_DOWNLOAD; col = C_ACCENT; }
    else if (st == UP_ADMIN) { cp = IC_SHIELD; col = C_ACCENT; } // lo scudo al posto della freccia: serve il consenso di amministratore
    drawUiIcon(x, y, w, h, cp, fadeA(col, k));
}

static bool updBadge() { int st = updRead(); return st == UP_READY || st == UP_MANUAL || st == UP_ADMIN; }

// Testo della versione nel piede delle opzioni e nel tooltip di ⚙
static std::wstring updMenuLabel() {
    std::wstring version;
    int st = updRead(nullptr, &version);
    if (st == UP_READY || st == UP_ADMIN) return L"Aggiorna a " ZF_NAME L" " + version;
    if (st == UP_MANUAL) return L"Scarica " ZF_NAME L" " + version;
    return ZF_NAME L" " ZF_VERSION;
}

// La riga della versione (DESIGN §7): il testo, collegamento alla sua Release, e il glifo dello stato,
// che al clic aggiorna o controlla. Con una versione nuova il testo dice cosa fa il clic e la riga è un
// controllo solo. x, iy, h: dove comincia il testo, l'alto e l'altezza della riga; right: dove il testo si
// tronca, con il glifo dopo. Il fondo sotto il mouse lo disegna l'app con i rettangoli thx/thw e ihx/ihw
// (il testo, assente con una versione nuova: thw 0; il glifo)
struct UpdRow { float tx, tEnd, ix, iw, thx, thw, ihx, ihw, iy, h; bool upd; std::wstring text; };
[[maybe_unused]] static UpdRow updRowLayout(float x, float iy, float h, float right) {
    UpdRow r;
    r.text = updMenuLabel();
    r.upd = updBadge();
    r.iy = iy;
    r.h = h;
    r.tx = x;
    r.tEnd = std::min(right, x + (float)textWidth(r.text.c_str(), (int)r.text.size()));
    r.iw = updIconW();
    r.ix = r.tEnd + px(ui::GAP_M);
    r.ihx = r.ix - px(ui::GAP_S);
    r.ihw = r.iw + px(ui::GAP_M); // il glifo, con GAP_S per lato
    r.thx = x - px(ui::GAP_S);
    r.thw = r.tEnd + px(ui::GAP_S) - r.thx; // il testo, con GAP_S per lato
    if (r.upd) { r.ihw += r.ihx - r.thx; r.ihx = r.thx; r.thw = 0; }
    return r;
}
[[maybe_unused]] static void updRowDraw(const UpdRow& r, float k) {
    drawText(r.tx, r.iy + floorf((r.h - F.lineH) * 0.5f), r.text, fadeA(r.upd ? C_TEXT : C_DIM, k), r.tEnd);
    drawUpdateIcon(r.ix, r.iy, r.iw, r.h, k);
}
enum UpdRowHit { UPD_HIT_NONE, UPD_HIT_VERSION, UPD_HIT_ACTION };
[[maybe_unused]] static int updRowAt(const UpdRow& r, int x, int y) {
    if (y < r.iy || y >= r.iy + r.h) return UPD_HIT_NONE;
    if (x >= r.ihx && x < r.ihx + r.ihw) return UPD_HIT_ACTION;
    if (r.thw > 0 && x >= r.thx && x < r.thx + r.thw) return UPD_HIT_VERSION;
    return UPD_HIT_NONE;
}

// "25/11/2026 09:30": la data di DESIGN §9 sempre intera, anche per oggi e ieri (una regola sola)
static std::wstring updLastText() {
    if (UI.updLast <= 0 || UI.updLast > unixNow()) return L""; // nel futuro: come mai controllato (updDue)
    uint64_t t = (uint64_t)(UI.updLast + 11644473600LL) * 10000000ULL;
    FILETIME ft = { (DWORD)t, (DWORD)(t >> 32) };
    SYSTEMTIME utc, s;
    // Il fuso e l'ora legale di quella data, non di adesso (FileTimeToLocalFileTime userebbe quelli di oggi:
    // un controllo di ottobre letto a novembre sarebbe sbagliato di un'ora)
    if (!FileTimeToSystemTime(&ft, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &s)) return L"";
    wchar_t b[32];
    _snwprintf(b, 31, L"%02u/%02u/%04u %02u:%02u", s.wDay, s.wMonth, s.wYear, s.wHour, s.wMinute);
    b[31] = 0;
    return b;
}
