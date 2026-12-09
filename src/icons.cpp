// [z]f — icone della shell caricate su un thread dedicato e messe in un atlante BGRA.
//
// Un thread dedicato chiede le icone alla shell (SHGetFileInfo) e le rasterizza.
// Quasi tutte si risolvono per estensione (SHGFI_USEFILEATTRIBUTES: il disco non
// viene toccato e la shell le tiene già in cache). Solo i tipi con un'icona propria
// per ogni file (exe, lnk, ico, url, ...) e le unità usano il percorso vero.
// Il thread UI non aspetta mai: finché l'icona non c'è, disegna il segnaposto.
// Tre code e tre thread: le icone per estensione (veloci, in cache nella shell), quelle che
// leggono il file o l'unità (.lnk, .exe, unità) in locale, e le stesse su un'unità di rete o
// ottica (lente, o ferme fino al timeout se la condivisione non risponde), come i thread della
// rete delle miniature. Così un collegamento o un'unità che non risponde non ferma le icone di
// tutto il resto. Il secondo e il terzo thread partono alla prima richiesta che spetta loro.
// Le icone stanno in un atlante BGRA sulla GPU; nello shader le UV con x >= 1
// indicano l'atlante delle icone invece di quello dei glifi.

struct IconReq {
    std::wstring key;   // chiave di cache: ".txt", "<dir>", oppure percorso completo
    std::wstring path;  // nome finto (per estensione) o percorso reale
    DWORD attr;
    bool byAttr;        // SHGFI_USEFILEATTRIBUTES
    bool linkOverlay;
    int size;
    uint32_t gen;
    HWND hwnd;          // la finestra che l'aspetta: il thread non legge A
    std::shared_ptr<WinLive> live; // la sua parte per i thread (il messaggio in coda)
};

struct IconRes {
    std::wstring key;
    std::vector<uint32_t> px; // size*size, BGRA non premoltiplicato
    int size;
    uint32_t gen;
    bool ok;
    bool dropped = false; // tolta dalla coda piena prima di farla: si richiede se torna visibile
    double ms;
    std::shared_ptr<WinLive> live; // la finestra che l'ha chiesta: solo lei la prende (onIconResults)
};

struct IconEntry {
    uint8_t state = 0; // 0 = da chiedere, 1 = in coda, 2 = pronta, 3 = fallita
    int slot = -1;
    double readyAt = 0; // per la dissolvenza d'ingresso
};

// per estensione; dal file o dall'unità; lo stesso, su un'unità di rete o ottica
enum { IQ_EXT = 0, IQ_FILE = 1, IQ_SLOW = 2, IQ_COUNT = 3 };

// Del processo: thread, code e risultati per tutte le finestre. Le icone stanno nell'atlante del
// device della finestra, quindi la cache con i posti è della finestra (I, DESIGN §7)
static struct IconShared {
    CRITICAL_SECTION lock;
    std::vector<IconReq> queue[IQ_COUNT]; // protetto da lock; il thread prende dal fondo (le più recenti = visibili ora)
    std::vector<IconRes> results; // protetto da lock; ognuno con la sua finestra (IconRes::live)
    HANDLE wake[IQ_COUNT] = {}, thread[IQ_COUNT] = {}; // con lock (iconThreadStart)
    HANDLE shellReady = nullptr;  // il thread IQ_EXT ha fatto la prima SHGetFileInfo
} IS;

// Della finestra (base.h, winStateNew): solo il suo thread UI
struct IconSys {
    std::unordered_map<std::wstring, IconEntry> cache;
    uint32_t gen = 1;
    int size = 16;
    int nextSlot = 0;
    // statistiche
    int loaded = 0, failed = 0;
    double totalMs = 0, firstAt = 0;
};
static thread_local IconSys* t_icons = nullptr;
#define I ZF_WIN(t_icons, "I")

static const int ICON_QUEUE_MAX = 256;
static void iconResultPush(HWND hwnd, IconRes&& res);

static void iconRaster(HDC dc, uint32_t* bits, int S, HICON h, std::vector<uint32_t>& out) {
    // Si disegna l'icona due volte, su nero e su bianco: dalla differenza si ricava l'alfa.
    // Funziona per qualsiasi icona (con alfa, con maschera, vecchie a 4 bit).
    std::vector<uint32_t> black((size_t)S * S);
    for (int pass = 0; pass < 2; pass++) {
        uint32_t fill = pass ? 0x00FFFFFFu : 0;
        for (int i = 0; i < S * S; i++) bits[i] = fill;
        GdiFlush();
        DrawIconEx(dc, 0, 0, h, S, S, 0, nullptr, DI_NORMAL);
        GdiFlush();
        if (!pass) memcpy(black.data(), bits, (size_t)S * S * 4);
    }
    out.resize((size_t)S * S);
    for (int i = 0; i < S * S; i++) {
        uint32_t b = black[i], w = bits[i];
        int bg = (b >> 8) & 0xFF, wg = (w >> 8) & 0xFF;
        int a = 255 - (wg - bg);
        if (a <= 0) { out[i] = 0; continue; }
        if (a > 255) a = 255;
        int r = std::min(255, (int)((b >> 16) & 0xFF) * 255 / a);
        int g = std::min(255, bg * 255 / a);
        int bl = std::min(255, (int)(b & 0xFF) * 255 / a);
        out[i] = ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
    }
}

static DWORD WINAPI iconThread(void* p) {
    int q = (int)(INT_PTR)p;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // richiesto da SHGetFileInfo
    // La prima SHGetFileInfo prepara le icone di sistema della shell; due thread che la fanno
    // insieme falliscono (provato: "<dir>" e altre restavano col segnaposto). La fa il primo
    // thread, il secondo aspetta.
    if (q == IQ_EXT) {
        SHFILEINFOW fi = {};
        SHGetFileInfoW(L"file", FILE_ATTRIBUTE_NORMAL, &fi, sizeof(fi), SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
        SetEvent(IS.shellReady);
    } else {
        WaitForSingleObject(IS.shellReady, INFINITE);
    }
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = nullptr;
    uint32_t* bits = nullptr;
    int bmpSize = 0;
    // Un thread STA deve smistare i messaggi: la shell può creare finestre nascoste su questo
    // thread (estensioni caricate leggendo .lnk e simili), e chi manda loro un messaggio
    // resterebbe bloccato finché non rispondiamo.
    auto pump = []() {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    };
    for (;;) {
        DWORD w = MsgWaitForMultipleObjectsEx(1, &IS.wake[q], INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        pump();
        if (w != WAIT_OBJECT_0) continue; // solo messaggi
        for (;;) {
            pump();
            IconReq r;
            EnterCriticalSection(&IS.lock);
            bool have = !IS.queue[q].empty();
            if (have) { r = std::move(IS.queue[q].back()); IS.queue[q].pop_back(); }
            LeaveCriticalSection(&IS.lock);
            if (!have) break;

            double t0 = nowMs();
            IconRes res;
            res.key = r.key;
            res.size = r.size;
            res.gen = r.gen;
            res.ok = false;
            res.live = r.live;
            if (bmpSize != r.size) {
                if (bmp) DeleteObject(bmp);
                BITMAPINFO bi = {};
                bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
                bi.bmiHeader.biWidth = r.size;
                bi.bmiHeader.biHeight = -r.size;
                bi.bmiHeader.biPlanes = 1;
                bi.bmiHeader.biBitCount = 32;
                bi.bmiHeader.biCompression = BI_RGB;
                bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&bits, nullptr, 0);
                SelectObject(dc, bmp);
                bmpSize = r.size;
            }
            UINT flags = SHGFI_ICON | (r.size <= GetSystemMetrics(SM_CXSMICON) ? SHGFI_SMALLICON : SHGFI_LARGEICON);
            if (r.byAttr) flags |= SHGFI_USEFILEATTRIBUTES;
            if (r.linkOverlay) flags |= SHGFI_LINKOVERLAY;
            SHFILEINFOW fi = {};
            // Cartelle virtuali ("::{CLSID}", Questo PC): SHGetFileInfo non le accetta come
            // percorso, vuole il loro PIDL
            PIDLIST_ABSOLUTE pidl = nullptr;
            if (!r.byAttr && r.path.compare(0, 2, L"::") == 0 &&
                SUCCEEDED(SHParseDisplayName(r.path.c_str(), nullptr, &pidl, 0, nullptr)))
                flags |= SHGFI_PIDL;
            DWORD_PTR got = SHGetFileInfoW(pidl ? (LPCWSTR)pidl : r.path.c_str(), r.attr, &fi, sizeof(fi), flags);
            CoTaskMemFree(pidl);
            if (got && fi.hIcon) {
                iconRaster(dc, bits, r.size, fi.hIcon, res.px);
                DestroyIcon(fi.hIcon);
                res.ok = true;
            }
            res.ms = nowMs() - t0;
            iconResultPush(r.hwnd, std::move(res));
        }
    }
    return 0;
}

// Un risultato per la finestra che l'ha chiesto: un messaggio per lotto e per finestra, non per
// icona (lo riarma onIconResults)
static void iconResultPush(HWND hwnd, IconRes&& res) {
    std::shared_ptr<WinLive> live = res.live;
    EnterCriticalSection(&IS.lock);
    bool closed = live->closed != 0; // nessuno lo prenderebbe più (iconsWindowClosed)
    if (!closed) IS.results.push_back(std::move(res));
    LeaveCriticalSection(&IS.lock);
    if (closed) return;
    if (InterlockedExchange(&live->iconPosted, 1) == 0 && !PostMessageW(hwnd, WM_APP_ICON, 0, 0))
        InterlockedExchange(&live->iconPosted, 0);
}

// Con IS.lock preso: il thread q parte alla prima richiesta che gli spetta, da qualsiasi finestra
static void iconThreadStart(int q) {
    if (IS.thread[q]) return;
    IS.wake[q] = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    IS.thread[q] = CreateThread(nullptr, 0, iconThread, (void*)(INT_PTR)q, 0, nullptr);
}

// Una volta per processo, prima della prima finestra che chiede icone
static void iconInit() {
    InitializeCriticalSection(&IS.lock);
    IS.shellReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    EnterCriticalSection(&IS.lock);
    iconThreadStart(IQ_EXT); // IQ_FILE e IQ_SLOW alla prima richiesta (iconForKey)
    LeaveCriticalSection(&IS.lock);
}

// L'atlante della finestra non vale più (altra dimensione, o device nuovo dopo una GPU persa): tutte
// le sue icone si richiedono al primo disegno. Le richieste delle altre finestre restano in coda
static void iconsForget() {
    I.gen++;           // i risultati in arrivo per l'atlante vecchio vengono scartati
    I.cache.clear();
    I.nextSlot = 0;
    const WinLive* me = WIN_LIVE.get();
    EnterCriticalSection(&IS.lock);
    for (auto& q : IS.queue)
        q.erase(std::remove_if(q.begin(), q.end(), [&](const IconReq& r) { return r.live.get() == me; }), q.end());
    LeaveCriticalSection(&IS.lock);
}

// La finestra chiude (winStateFree): le sue richieste ancora in coda e i suoi risultati non presi
// lasciano le code del processo, che le altre finestre continuano a usare; quelli in lavorazione su
// un thread non ci entrano più (WinLive::closed)
static void iconsWindowClosed() {
    iconsForget();
    WinLive* me = WIN_LIVE.get();
    EnterCriticalSection(&IS.lock);
    me->closed = 1;
    IS.results.erase(std::remove_if(IS.results.begin(), IS.results.end(), [&](const IconRes& r) { return r.live.get() == me; }),
                     IS.results.end());
    LeaveCriticalSection(&IS.lock);
}

static void iconSetSize(int size) {
    if (size == I.size && !I.cache.empty()) return;
    I.size = std::max(8, std::min(size, 64));
    iconsForget();
}

// Con il contesto già preso (CtxLock di onIconResults: una volta per lotto, non per icona)
static void iconUpload(int slot, const std::vector<uint32_t>& px) {
    if (!G.iconAtlas || slot < 0) return;
    int per = ICON_ATLAS / I.size;
    int x = (slot % per) * I.size, y = (slot / per) * I.size;
    D3D11_BOX box = { (UINT)x, (UINT)y, 0, (UINT)(x + I.size), (UINT)(y + I.size), 1 };
    G.ctx->UpdateSubresource(G.iconAtlas, 0, &box, px.data(), (UINT)I.size * 4, 0);
}

// Righe dell'atlante occupate (per copiarlo sul nuovo device nel passaggio WARP → GPU)
static int iconRowsUsed() {
    int per = ICON_ATLAS / I.size;
    return ((I.nextSlot + per - 1) / per) * I.size;
}

// I risultati di questa finestra (WM_APP_ICON), tolti da quelli del processo; quelli delle altre
// restano. Il messaggio si riarma prima di prenderli: un risultato che arriva dopo ne manda un altro
static void onIconResults() {
    std::vector<IconRes> res;
    const std::shared_ptr<WinLive>& live = WIN_LIVE;
    InterlockedExchange(&live->iconPosted, 0);
    EnterCriticalSection(&IS.lock);
    size_t keep = 0;
    for (size_t i = 0; i < IS.results.size(); i++) {
        if (IS.results[i].live == live) res.push_back(std::move(IS.results[i]));
        else if (keep != i) IS.results[keep++] = std::move(IS.results[i]);
        else keep++;
    }
    IS.results.resize(keep);
    LeaveCriticalSection(&IS.lock);
    if (res.empty()) return;
    int per = ICON_ATLAS / I.size;
    // Il contesto è di tutte le finestre: una volta per lotto, e l'attesa si misura (F12, registro).
    // Solo se il lotto ha un'icona da caricare: per risultati tutti superati, persi o falliti non si
    // aspetta il frame di un'altra finestra
    bool upload = false;
    for (const IconRes& r : res) if (r.gen == I.gen && r.size == I.size && !r.dropped && r.ok) { upload = true; break; }
    double tLock = nowMs();
    CtxLock ctxLock(upload ? G.d : nullptr);
    double wait = nowMs() - tLock;
    if (wait > A.ctxWaitMax) A.ctxWaitMax = wait;
    if (wait > ui::LOG_FRAME) hitchLog("attesa contesto D3D (icone)", (unsigned)res.size(), wait);
    for (IconRes& r : res) {
        if (r.gen != I.gen || r.size != I.size) continue;
        auto it = I.cache.find(r.key);
        if (it == I.cache.end()) continue;
        IconEntry& e = it->second;
        if (r.dropped) { if (e.state == 1) e.state = 0; continue; } // verrà richiesta se torna visibile
        I.totalMs += r.ms;
        if (!r.ok) { e.state = 3; I.failed++; continue; }
        if (I.nextSlot >= per * per) { // atlante pieno: si ricomincia (raro: 4096 icone a 16 px)
            for (auto& kv : I.cache) if (kv.second.state == 2) { kv.second.state = 0; kv.second.slot = -1; }
            I.nextSlot = 0;
        }
        e.slot = I.nextSlot++;
        e.state = 2;
        e.readyAt = nowMs();
        iconUpload(e.slot, r.px);
        I.loaded++;
        if (!I.firstAt) I.firstAt = winAgeMs();
    }
    A.dirty = true;
}

// Tipi con un'icona propria per ogni file (la shell la legge dal file)
static bool iconPerFile(const wchar_t* ext) {
    static const wchar_t* k[] = { L".exe", L".lnk", L".ico", L".url", L".cur", L".ani", L".cpl", L".scr", L".msc",
                                  L".appref-ms", nullptr };
    for (int i = 0; k[i]; i++) if (!_wcsicmp(ext, k[i])) return true;
    return false;
}

// Da dove viene l'icona di una voce, la stessa in elenco (qui), in griglia (thIconKeyFor) e
// nell'anteprima (pvBigIcon): ICON_REAL dal percorso vero (le unità e i tipi con un'icona per file),
// ICON_DIR quella di cartella, ICON_EXT quella del tipo. Dentro uno zip il file non c'è sul disco:
// per estensione. Un file solo online anche: la shell gli darebbe comunque l'icona generica, e con
// la chiave per tipo, quando il file si scarica e gli attributi cambiano, cambia anche la chiave e
// l'icona vera arriva da sola (con la chiave per percorso resterebbe quella generica in cache).
enum { ICON_EXT, ICON_DIR, ICON_REAL };
static int iconSource(const wchar_t* name, DWORD attr, bool drive, bool inZip) {
    if (drive) return ICON_REAL;
    if (attr & FILE_ATTRIBUTE_DIRECTORY) return ICON_DIR;
    const wchar_t* dot = wcsrchr(name, L'.');
    return dot && iconPerFile(dot) && !inZip && !onlineOnly(attr) ? ICON_REAL : ICON_EXT;
}

// Un'unità di Questo PC, con l'icona sua (in background: può toccare l'unità). Un percorso di rete
// lì è una cartella, come in Explorer: niente rete per chiederne l'icona.
static bool iconDrive(const Listing* l, const Entry& e) { return l->isDrives && e.size != DRIVE_NETPLACE; }

static const IconEntry* iconForKey(const std::wstring& key, const std::wstring& path, DWORD attr, bool byAttr, bool overlay,
                                   bool slow = false);

// ICON_REAL: dal percorso vero (un file con l'icona sua, o un'unità: "C:\"), con la freccia dei
// collegamenti; slow: sulla coda delle unità di rete e ottiche
static const IconEntry* iconReal(const std::wstring& path, bool slow) {
    const wchar_t* dot = wcsrchr(path.c_str(), L'.');
    bool overlay = dot && (!_wcsicmp(dot, L".lnk") || !_wcsicmp(dot, L".url"));
    return iconForKey(path, path, 0, false, overlay, slow);
}
// ICON_EXT: quella del tipo, per estensione
static const IconEntry* iconExt(const wchar_t* name) {
    const wchar_t* dot = wcsrchr(name, L'.');
    std::wstring key = dot ? dot : L".";
    for (auto& c : key) c = (wchar_t)towlower(c);
    return iconForKey(key, L"file" + key, FILE_ATTRIBUTE_NORMAL, true, false);
}

// Icona per una voce della lista (accodando la richiesta se manca), o nullptr
static const IconEntry* iconFor(const Listing* l, const Entry& e) {
    const wchar_t* name = l->name(e);
    bool drive = iconDrive(l, e);
    int src = iconSource(name, e.attr, drive, l->zipLen != 0);
    if (src == ICON_REAL) // come la griglia (thPoolFor)
        return iconReal(joinPath(l->path, name), drive ? slowDriveType((UINT)e.size) : slowPath(l->path));
    if (src == ICON_DIR) return iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
    return iconExt(name);
}

// Icona di un file dal percorso completo (un preferito-file), con le regole della lista: attr sono gli
// attributi letti dai thread della barra (0: non ancora; INVALID_FILE_ATTRIBUTES: il file non c'è,
// anche perché è dentro uno zip). Un tipo con l'icona per file aspetta gli attributi senza icona (un
// file solo online non si legge, e l'icona del tipo prima di quella vera sarebbe un cambio a vista);
// off: la sua rete non risponde, la shell aspetterebbe 20–45 s
static const IconEntry* iconForFile(const std::wstring& path, DWORD attr, bool off) {
    const wchar_t* name = path.c_str() + (path.find_last_of(L'\\') + 1);
    const wchar_t* dot = wcsrchr(name, L'.');
    if (!off && attr != INVALID_FILE_ATTRIBUTES && dot && iconPerFile(dot)) {
        if (!attr) return nullptr;
        if (iconSource(name, attr, false, false) == ICON_REAL) return iconReal(path, slowPath(path));
    }
    return iconExt(name);
}

// Ritorna l'icona per una chiave di cache (accodando la richiesta se manca), o nullptr.
// slow: il percorso è su un'unità di rete o ottica (slowPath), la sua coda è IQ_SLOW
static const IconEntry* iconForKey(const std::wstring& key, const std::wstring& path, DWORD attr, bool byAttr, bool overlay,
                                   bool slow) {
    IconEntry& ce = I.cache[key];
    if (ce.state == 2) return &ce;
    if (ce.state == 0) {
        ce.state = 1;
        IconReq r{ key, path, attr, byAttr, overlay, I.size, I.gen, A.hwnd, WIN_LIVE };
        int q = byAttr ? IQ_EXT : slow ? IQ_SLOW : IQ_FILE;
        IconReq dropped;
        bool drop = false;
        EnterCriticalSection(&IS.lock);
        iconThreadStart(q);
        HANDLE wake = IS.wake[q];
        std::vector<IconReq>& qu = IS.queue[q];
        qu.push_back(std::move(r));
        if ((int)qu.size() > ICON_QUEUE_MAX) { // scorrimento veloce: si scartano le richieste più vecchie
            dropped = std::move(qu.front());
            qu.erase(qu.begin());
            drop = true;
        }
        LeaveCriticalSection(&IS.lock);
        if (wake) SetEvent(wake);
        // Torna alla sua finestra (anche un'altra) come risultato: solo lei tocca la sua cache
        if (drop) {
            IconRes d;
            d.key = std::move(dropped.key);
            d.size = dropped.size;
            d.gen = dropped.gen;
            d.ok = false;
            d.dropped = true;
            d.ms = 0;
            d.live = std::move(dropped.live);
            iconResultPush(dropped.hwnd, std::move(d));
        }
    }
    return nullptr;
}

static void drawIcon(float x, float y, const IconEntry& ie, uint32_t tint) {
    int per = ICON_ATLAS / I.size;
    float k = 1.0f / ICON_ATLAS;
    float u = (float)((ie.slot % per) * I.size), v = (float)((ie.slot / per) * I.size);
    // u + 1: nello shader indica l'atlante delle icone
    quad(x, y, x + I.size, y + I.size, 1.0f + u * k, v * k, 1.0f + (u + I.size) * k, (v + I.size) * k, tint);
}
