// [z]t — il pannello di dettaglio a destra (DESIGN §6): del processo che ha il cursore, ciò che la
// lettura al secondo non dà (descrizione, riga di comando, utente, servizi, connessioni), letto su un
// thread quando il cursore si ferma, e ciò che già c'è (percorso, avvio, padre e figli, priorità, gli
// ultimi 60 secondi di CPU e Memoria). I file aperti non ci sono ancora.

// --- la lettura, sul thread --------------------------------------------------------------------------
struct DetailReq { HWND hwnd; uint64_t key; DWORD pid; uint64_t created; std::wstring path; };
struct DetailRes { Detail d; double ms = 0; };
ZF_WORK(WM_APP_DETAIL, DetailRes)

// Descrizione ed editore dalla versione dell'exe. version.dll si carica qui, sul thread, al primo uso
// (come in [z]f per le informazioni di un file): niente DLL in più all'avvio
static void detVersion(const std::wstring& path, std::wstring& desc, std::wstring& company) {
    typedef DWORD(WINAPI * PFN_Size)(LPCWSTR, LPDWORD);
    typedef BOOL(WINAPI * PFN_Info)(LPCWSTR, DWORD, DWORD, LPVOID);
    typedef BOOL(WINAPI * PFN_Query)(LPCVOID, LPCWSTR, LPVOID*, PUINT);
    static HMODULE v = LoadLibraryExW(L"version.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); // solo da System32, una volta
    if (!v || path.empty()) return;
    PFN_Size size = (PFN_Size)GetProcAddress(v, "GetFileVersionInfoSizeW");
    PFN_Info info = (PFN_Info)GetProcAddress(v, "GetFileVersionInfoW");
    PFN_Query query = (PFN_Query)GetProcAddress(v, "VerQueryValueW");
    if (!size || !info || !query) return;
    DWORD z = 0, n = size(path.c_str(), &z);
    if (!n) return;
    std::vector<BYTE> b(n);
    if (!info(path.c_str(), 0, n, b.data())) return;
    // La lingua dell'exe; senza, inglese americano
    DWORD lang = 0x040904B0;
    void* t = nullptr;
    UINT tl = 0;
    if (query(b.data(), L"\\VarFileInfo\\Translation", &t, &tl) && tl >= 4) lang = ((DWORD)((WORD*)t)[0] << 16) | ((WORD*)t)[1];
    auto get = [&](const wchar_t* what, std::wstring& out) {
        wchar_t sub[64];
        _snwprintf(sub, 63, L"\\StringFileInfo\\%04X%04X\\%s", (unsigned)(lang >> 16), (unsigned)(lang & 0xFFFF), what);
        sub[63] = 0;
        void* p = nullptr;
        UINT pl = 0;
        if (query(b.data(), sub, &p, &pl) && pl > 1) out.assign((const wchar_t*)p, wcsnlen((const wchar_t*)p, pl));
    };
    get(L"FileDescription", desc);
    get(L"CompanyName", company);
}

// Il nome dell'utente del processo (senza il dominio: "SYSTEM", "utente")
static std::wstring detUser(HANDLE h) {
    std::wstring out;
    HANDLE tok = nullptr;
    if (!OpenProcessToken(h, TOKEN_QUERY, &tok)) return out;
    DWORD n = 0;
    GetTokenInformation(tok, TokenUser, nullptr, 0, &n);
    if (n) {
        std::vector<BYTE> b(n);
        if (GetTokenInformation(tok, TokenUser, b.data(), n, &n)) {
            wchar_t name[256], dom[256];
            DWORD nl = 256, dl = 256;
            SID_NAME_USE use;
            if (LookupAccountSidW(nullptr, ((TOKEN_USER*)b.data())->User.Sid, name, &nl, dom, &dl, &use)) out = name;
        }
    }
    CloseHandle(tok);
    return out;
}

// La riga di comando (ProcessCommandLineInformation, 60): non serve leggere la memoria del processo
typedef LONG(NTAPI* PFN_NtQIP)(HANDLE, ULONG, PVOID, ULONG, PULONG);
static bool detCommandLine(HANDLE h, std::wstring& out, bool& denied) {
    PFN_NtQIP fn = (PFN_NtQIP)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess");
    if (!fn) return false;
    std::vector<BYTE> b(2048);
    ULONG need = 0;
    LONG st = fn(h, 60, b.data(), (ULONG)b.size(), &need);
    if ((st == NT_LENGTH_MISMATCH || st == (LONG)0xC0000023L) && need > b.size() && need < (1u << 20)) { // STATUS_BUFFER_TOO_SMALL
        b.resize(need);
        st = fn(h, 60, b.data(), (ULONG)b.size(), &need);
    }
    if (st < 0) { denied = st == (LONG)0xC0000022L; return false; } // STATUS_ACCESS_DENIED
    const NtStr* s = (const NtStr*)b.data();
    if (s->buf && s->len) out.assign(s->buf, s->len / 2);
    return true;
}

// I servizi che il processo ospita (nomi da mostrare)
static void detServices(DWORD pid, std::vector<std::wstring>& out) {
    SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
    if (!scm) return;
    DWORD need = 0, count = 0, resume = 0;
    std::vector<BYTE> b(64 << 10);
    for (int tries = 0; tries < 4; tries++) {
        BOOL ok = EnumServicesStatusExW(scm, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_ACTIVE, b.data(), (DWORD)b.size(), &need, &count, &resume, nullptr);
        if (ok || GetLastError() == ERROR_MORE_DATA) {
            const ENUM_SERVICE_STATUS_PROCESSW* e = (const ENUM_SERVICE_STATUS_PROCESSW*)b.data();
            for (DWORD i = 0; i < count; i++)
                if (e[i].ServiceStatusProcess.dwProcessId == pid) out.push_back(e[i].lpDisplayName);
            if (ok) break;
            resume = 0; // troppi per il buffer: si riparte più largo (la lista di una sola volta)
            b.resize(b.size() * 2);
            out.clear();
        } else break;
    }
    CloseServiceHandle(scm);
}

// Le connessioni TCP del processo (iphlpapi.dll si carica qui, al primo uso)
static int detTcp(DWORD pid) {
    typedef DWORD(WINAPI * PFN_Tcp)(PVOID, PDWORD, BOOL, ULONG, int, ULONG);
    static HMODULE v = LoadLibraryExW(L"iphlpapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); // solo da System32, una volta
    PFN_Tcp fn = v ? (PFN_Tcp)GetProcAddress(v, "GetExtendedTcpTable") : nullptr;
    if (!fn) return 0;
    int total = 0;
    const ULONG kInet = 2, kInet6 = 23; // AF_INET e AF_INET6: senza includere winsock per due numeri
    for (ULONG af : { kInet, kInet6 }) {
        std::vector<BYTE> b(32 << 10);
        DWORD n = (DWORD)b.size();
        DWORD r = fn(b.data(), &n, FALSE, af, 5 /*TCP_TABLE_OWNER_PID_ALL*/, 0);
        for (int tries = 0; r == ERROR_INSUFFICIENT_BUFFER && tries < 3; tries++) {
            b.resize(n + (8 << 10));
            n = (DWORD)b.size();
            r = fn(b.data(), &n, FALSE, af, 5, 0);
        }
        if (r != NO_ERROR) continue;
        DWORD rows = *(DWORD*)b.data();
        if (af == kInet) { // MIB_TCPROW_OWNER_PID: stato, locale, porta, remoto, porta, pid
            const DWORD* t = (const DWORD*)(b.data() + 4);
            for (DWORD i = 0; i < rows; i++) if (t[i * 6 + 5] == pid) total++;
        } else { // MIB_TCP6ROW_OWNER_PID: locale (16), scope, porta, remoto (16), scope, porta, stato, pid = 56 byte
            const BYTE* t = b.data() + 4;
            for (DWORD i = 0; i < rows; i++) if (*(const DWORD*)(t + i * 56 + 52) == pid) total++;
        }
    }
    return total;
}

static void detailRun(std::unique_ptr<DetailReq> r) {
    double t0 = nowMs();
    std::unique_ptr<DetailRes> res(new DetailRes);
    Detail& d = res->d;
    d.key = r->key;
    detVersion(r->path, d.desc, d.company);
    HANDLE h = actOpenId(r->pid, r->created, 0); // il processo della riga, non uno che ne ha preso il PID
    if (h) {
        d.user = detUser(h);
        detCommandLine(h, d.cmd, d.cmdDenied);
        CloseHandle(h);
    } else {
        d.cmdDenied = GetLastError() == ERROR_ACCESS_DENIED; // finito, o un PID riusato: "—", non "Accesso negato"
    }
    detServices(r->pid, d.services);
    d.tcp = detTcp(r->pid);
    d.ready = true;
    res->ms = nowMs() - t0;
    HWND hw = r->hwnd;
    workPost<WM_APP_DETAIL>(hw, res.release());
}

// --- chiederlo ---------------------------------------------------------------------------------------
// Il dettaglio di key, se non c'è già fresco e nessun'altra lettura è in corso (allora si accoda: parte
// appena quella finisce)
static void detailRequest(uint64_t key) {
    auto it = A.byKey.find(key);
    if (it == A.byKey.end() || A.procs[it->second].gone) return;
    auto c = A.detCache.find(key);
    if (c != A.detCache.end() && c->second.ready && nowMs() - c->second.at < ui::DETAIL_REFRESH) return;
    if (A.detAsked) { if (!A.detQueued || key == A.detWant) A.detQueued = key; return; } // la richiesta del pannello vale più di quella di un tooltip
    const Proc& p = A.procs[it->second];
    std::unique_ptr<DetailReq> r(new DetailReq{ A.hwnd, key, p.pid, procCreated(p), p.path });
    if (workStart<detailRun>(r)) A.detAsked = key;
}

static void onDetail(DetailRes* raw) {
    std::unique_ptr<DetailRes> r(raw);
    if (A.detCache.size() > ui::DETAIL_CACHE) { // al più qualche decina di processi guardati di recente: toglie il più vecchio
        auto old = A.detCache.begin();
        for (auto it = A.detCache.begin(); it != A.detCache.end(); ++it) if (it->second.at < old->second.at) old = it;
        A.detCache.erase(old);
    }
    r->d.at = nowMs();
    uint64_t key = r->d.key;
    A.detCache[key] = std::move(r->d);
    A.detAsked = 0;
    A.detMs = r->ms;
    A.detMax = std::max(A.detMax, r->ms);
    if (r->ms > ui::DETAIL_SLOW) hitchLog("dettaglio lento", (unsigned)key, r->ms);
    if (A.detQueued) { uint64_t q = A.detQueued; A.detQueued = 0; detailRequest(q); }
    // Il tooltip di questa riga: se aspettava le informazioni (appTipWait) si mostra ora; se è già comparso
    // senza (la lettura era in coda, o è arrivata dopo TIP_INFO_WAIT) si rifà con quello che è arrivato
    if ((T.waiting || T.visible) && T.kind == TIP_PROC && T.index >= 0 && T.index < (int)A.procs.size() && A.procs[(size_t)T.index].key == key) tipShow();
    UI.dirty = true;
}

// Il cursore è su un altro processo: il dettaglio si chiede quando si ferma (TIMER_DETAIL)
static void detailTrack() {
    if (A.detW <= 0) return;
    uint64_t key = A.sel >= 0 && A.sel < (int)A.view.size() ? A.procs[A.view[(size_t)A.sel]].key : 0;
    if (key == A.detWant) return;
    A.detWant = key;
    if (key) SetTimer(UI.hwnd, TIMER_DETAIL, ui::DETAIL_DELAY, nullptr);
}
static void detailTimer() {
    KillTimer(UI.hwnd, TIMER_DETAIL);
    if (A.detW > 0 && A.detWant) detailRequest(A.detWant);
}
// Una lettura dei processi è arrivata: il dettaglio che si guarda si rilegge se è vecchio
static void detailTick() {
    if (A.detW > 0 && A.detWant) detailRequest(A.detWant);
}

static const Detail* detailOf(uint64_t key) {
    auto c = A.detCache.find(key);
    return c != A.detCache.end() && c->second.ready ? &c->second : nullptr;
}

// --- il posto e il bordo -------------------------------------------------------------------------------
// La larghezza del pannello nella finestra di W pixel: scelta, tra il minimo e la metà; con la finestra
// stretta non c'è. Dà il bordo destro della tabella
static float detailPlace(float W) {
    float w = A.detOn ? std::min(px(A.detWidth), floorf(W * ui::DETAIL_MAX)) : 0;
    A.detW = w >= px(ui::DETAIL_MIN) ? w : 0;
    A.detX = W - A.detW;
    return A.detX;
}
static bool detEdgeAt(int x, int y) {
    return A.detW > 0 && !statsCovers(x, y) && x >= A.detX && x < A.detX + px(ui::COL_GRIP) && y >= UI.tabH && y < A.footY - UI.statusH;
}
static void detailToggle() {
    tipHide(); // il tooltip di una riga non resta quando il pannello cambia
    A.detLinkHover = -1;
    A.detEdgeHover = false;
    A.detOn = !A.detOn;
    A.detWant = 0;
    layout();
    settingsSave();
    UI.dirty = true;
}
static bool detailDragStart(int x, int y) {
    if (!detEdgeAt(x, y)) return false;
    A.detDrag = true;
    A.detDragW0 = A.detWidth;
    SetCapture(UI.hwnd);
    UI.dirty = true;
    return true;
}
static void detailDragMove(int x) {
    // Con gli stessi limiti di detailPlace: ciò che si salva è ciò che si vede
    A.detWidth = std::min(std::max(ui::DETAIL_MIN, (float)(G.w - x) / UI.scale), ui::DETAIL_MAX * (float)G.w / UI.scale);
    layout();
    UI.dirty = true;
}
static bool detailDragEnd(bool keep) {
    if (!A.detDrag) return false;
    A.detDrag = false;
    if (GetCapture() == UI.hwnd) ReleaseCapture();
    if (!keep) A.detWidth = A.detDragW0;
    layout();
    settingsSave();
    UI.dirty = true;
    return true;
}

// La riga del padre del processo di riga row (il PID si riusa: il padre è nato prima di lui), -1 se non c'è più
static int procParentRow(uint32_t row) {
    const Proc& p = A.procs[row];
    for (uint32_t q = 0; q < (uint32_t)A.procs.size(); q++)
        if (A.procs[q].pid == p.ppid && !A.procs[q].gone && procCreated(A.procs[q]) <= procCreated(p) && q != row) return (int)q;
    return -1;
}

// --- il disegno --------------------------------------------------------------------------------------------
// Le righe di s, spezzate in al più maxLines della larghezza w (dopo uno spazio o un "\", o dove capita)
static std::vector<std::wstring> detWrapRaw(const std::wstring& s, float w, int maxLines) {
    std::vector<std::wstring> out;
    size_t n = std::min<size_t>(s.size(), ui::DETAIL_WRAP_MAX), i = 0;
    while (i < n && (int)out.size() < maxLines) {
        size_t j = i, brk = std::wstring::npos;
        float cur = 0;
        while (j < n) {
            float cw = (float)textWidth(&s[j], 1);
            if (cur + cw > w && j > i) break;
            cur += cw;
            if (s[j] == L' ' || s[j] == L'\\') brk = j + 1;
            j++;
        }
        if (j < n && brk != std::wstring::npos && brk > i) j = brk;
        out.push_back(s.substr(i, j - i));
        i = j;
    }
    if (i < s.size() && !out.empty()) { // non è finito: i puntini, senza uscire dalla larghezza
        std::wstring& l = out.back();
        while (!l.empty() && textWidth((l + L"…").c_str(), (int)l.size() + 1) > w) l.pop_back();
        l += L"…";
    }
    return out;
}

// Lo stesso, ricordato: misurare fino a 600 caratteri uno a uno a ogni frame costa; il risultato dipende
// solo dal testo, dalla larghezza, dalle righe e dal carattere (F.px e la scala stanno nella chiave)
static std::vector<std::wstring> detWrap(const std::wstring& s, float w, int maxLines) {
    static std::unordered_map<std::wstring, std::vector<std::wstring>> memo;
    if (s.size() < ui::DETAIL_WRAP_SHORT) return detWrapRaw(s, w, maxLines);
    // detWrapRaw guarda solo i primi DETAIL_WRAP_MAX caratteri (e se ce ne sono altri): la chiave non ne ricopia di più
    std::wstring k = std::to_wstring(lroundf(w * 100)) + L'|' + std::to_wstring(maxLines) + L'|' + F.face + std::to_wstring(F.px) + L'|' +
                     std::to_wstring(lroundf(UI.scale * 100)) + L'|' + std::to_wstring(s.size() > ui::DETAIL_WRAP_MAX) + L'|' + s.substr(0, ui::DETAIL_WRAP_MAX);
    auto it = memo.find(k);
    if (it != memo.end()) return it->second;
    if (memo.size() >= ui::DETAIL_WRAP_MEMO) memo.clear();
    return memo.emplace(std::move(k), detWrapRaw(s, w, maxLines)).first->second;
}

static std::wstring detStarted(const Proc& p) {
    uint64_t c = procCreated(p);
    FILETIME ft = { (DWORD)c, (DWORD)(c >> 32) }, lt;
    SYSTEMTIME st, now;
    if (!FileTimeToLocalFileTime(&ft, &lt) || !FileTimeToSystemTime(&lt, &st)) return std::wstring();
    GetLocalTime(&now);
    wchar_t b[32];
    if (st.wYear == now.wYear && st.wMonth == now.wMonth && st.wDay == now.wDay) _snwprintf(b, 31, L"%02d:%02d", st.wHour, st.wMinute);
    else _snwprintf(b, 31, L"%02d/%02d/%04d %02d:%02d", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
    b[31] = 0;
    return b;
}

// Gli ultimi secondi come barre, la più recente a destra, in scala sul massimo; max: il massimo dei valori
static void detGraph(float x, float y, float w, float h, const Proc& p, bool mem, double& cur, double& mx) {
    cur = mx = 0;
    rrect(x, y, w, h, px(ui::R_S), C_INPUT);
    if (!p.hn) return;
    auto val = [&](int i) { // il valore i-esimo, dal più vecchio
        int at = ((int)p.hp - (int)p.hn + i + ui::HIST_N * 2) % ui::HIST_N;
        return mem ? (double)p.memH[at] / 1024.0 : (double)p.cpuH[at] / 10.0; // MB, o % di tutti i processori
    };
    for (int i = 0; i < p.hn; i++) mx = std::max(mx, val(i));
    cur = val(p.hn - 1);
    double scale = std::max(mx, 1.0); // sotto 1 (% o MB) le barre non si ingrandiscono
    float bw = w / (float)ui::HIST_N;
    for (int i = 0; i < p.hn; i++) {
        float bh = (float)(val(i) / scale) * h;
        if (val(i) > 0 && bh < 1) bh = 1;
        float bx = floorf(x + w - (float)(p.hn - i) * bw);
        rect(bx, y + h - floorf(bh), std::max(1.0f, floorf(bw) - (bw > px(ui::DETAIL_BAR_GAP_MIN) ? 1.0f : 0.0f)), floorf(bh), fadeA(C_ACCENT, ui::DETAIL_BAR_ALPHA));
    }
}

static void drawDetail(double dt) {
    A.detLinks.clear();
    if (A.detW <= 0) return;
    float top = UI.tabH, bot = A.footY - UI.statusH;
    rect(A.detX, top, A.detW, bot - top, C_BG);
    rect(A.detX, top, 1, bot - top, A.detEdgeHover || A.detDrag ? C_SEL_EDGE : C_LINE);
    float L = A.detX + UI.padX + 1, R = A.detX + A.detW - UI.padX, lh = (float)F.lineH + px(ui::GAP_XS);
    float y = top + px(ui::GAP_L);
    const Proc* p = A.sel >= 0 && A.sel < (int)A.view.size() ? &A.procs[A.view[(size_t)A.sel]] : nullptr;
    if (!p) {
        drawText(L, y, A.loaded ? L"Nessun processo" : L"", C_DIM);
        return;
    }
    uint32_t row = A.view[(size_t)A.sel];
    const Detail* d = detailOf(p->key);
    // Intestazione: l'icona, il nome, sotto la descrizione e l'editore
    float is = (float)I.size;
    const IconEntry* ie = p->path.empty() ? iconExt(L"file.exe") : iconReal(p->path, false);
    if (ie) drawIcon(L, y, *ie, fadeA(p->gone ? C_ICON_HIDDEN : C_ICON, 1.0f));
    else rect(L + floorf(is * ui::PH_FILE_X), y, floorf(is * ui::PH_FILE_W), is, C_FILE);
    float tx = L + is + px(ui::GAP_M);
    drawText(tx, y, p->name, p->gone ? C_FAINT : C_TEXT, R);
    y += std::max(is, lh) + px(ui::GAP_XS);
    if (d && !d->desc.empty()) { drawText(L, y, d->desc, C_DIM, R); y += lh; }
    if (d && !d->company.empty()) { drawText(L, y, d->company, C_FAINT, R); y += lh; }
    y += px(ui::GAP_S);

    float labW = (float)textWidth(L"Connessioni", 11) + px(ui::GAP_M), vx = L + labW, vw = R - vx;
    auto label = [&](float yy, const wchar_t* s) { drawText(L, yy, std::wstring(s), C_DIM, vx - px(ui::GAP_S)); };
    // Una riga etichetta / valore, il valore a capo fino a maxLines; ritorna la riga dopo
    auto line = [&](const wchar_t* lab, const std::wstring& v, uint32_t col, int maxLines) {
        if (y + lh > bot) return;
        label(y, lab);
        std::vector<std::wstring> ls = detWrap(v, vw, maxLines);
        if (ls.empty()) { drawText(vx, y, L"—", C_FAINT); y += lh; return; }
        for (auto& s : ls) { if (y + lh > bot) break; drawText(vx, y, s, col, R); y += lh; }
    };
    // Una riga che è un collegamento: sottolineato col mouse sopra, C_ACCENT
    auto link = [&](const wchar_t* lab, const std::wstring& v, int kind, uint64_t key, bool first) {
        if (y + lh > bot) return;
        if (first) label(y, lab);
        float w = std::min((float)textWidth(v.c_str(), (int)v.size()), vw);
        bool hot = !UI.menu.open && !statsCovers((int)A.mx, (int)A.my) && A.mx >= vx && A.mx < vx + w && A.my >= y && A.my < y + lh;
        drawText(vx, y, v, hot ? C_TEXT : C_ACCENT, R);
        if (hot) rect(vx, y + (float)F.lineH, w, 1, C_TEXT);
        A.detLinks.push_back({ vx, y, w, lh, kind, key });
        y += lh;
    };

    wchar_t b[48];
    _snwprintf(b, 47, L"%lu", (unsigned long)p->pid);
    line(L"PID", b, C_TEXT, 1);
    if (!p->path.empty()) {
        std::vector<std::wstring> ls = detWrap(p->path, vw, ui::DETAIL_PATH_LINES);
        for (size_t i = 0; i < ls.size(); i++) {
            if (y + lh > bot) break;
            if (!i) label(y, L"Percorso");
            bool hot = !UI.menu.open && !statsCovers((int)A.mx, (int)A.my) && A.mx >= vx && A.mx < R && A.my >= y && A.my < y + lh;
            drawText(vx, y, ls[i], hot ? C_TEXT : C_ACCENT, R);
            if (hot) rect(vx, y + (float)F.lineH, std::min((float)textWidth(ls[i].c_str(), (int)ls[i].size()), vw), 1, C_TEXT);
            A.detLinks.push_back({ vx, y, vw, lh, 0, 0ull });
            y += lh;
        }
    } else {
        line(L"Percorso", std::wstring(), C_TEXT, 1);
    }
    if (d) {
        if (d->cmd.empty() && d->cmdDenied) line(L"Comando", L"Accesso negato", C_FAINT, 1); // senza diritti: lo scudo li chiede
        else line(L"Comando", d->cmd, C_TEXT, ui::DETAIL_CMD_LINES);
        line(L"Utente", d->user, C_TEXT, 1);
    } else {
        line(L"Comando", L"…", C_FAINT, 1);
        line(L"Utente", L"…", C_FAINT, 1);
    }
    line(L"Avviato", detStarted(*p), C_TEXT, 1);
    { // padre e figli, collegamenti: portano il cursore lì
        int par = procParentRow(row);
        if (par >= 0) link(L"Padre", A.procs[(size_t)par].name + L" (" + std::to_wstring(p->ppid) + L")", 1, A.procs[(size_t)par].key, true);
        else if (p->ppid) line(L"Padre", std::to_wstring(p->ppid) + L" (non più attivo)", C_DIM, 1);
        int shown = 0, more = 0;
        for (uint32_t q = 0; q < (uint32_t)A.procs.size(); q++) {
            if (!procIsChild(A.procs[q], *p)) continue;
            if (shown < ui::DETAIL_LIST) { link(L"Figli", A.procs[q].name + L" (" + std::to_wstring(A.procs[q].pid) + L")", 1, A.procs[q].key, shown == 0); shown++; }
            else more++;
        }
        if (more && y + lh <= bot) { drawText(vx, y, L"+ " + std::to_wstring(more) + L" altri", C_DIM); y += lh; }
    }
    int lvl = prioLevel(p->basePrio);
    line(L"Priorità", lvl >= 0 ? std::wstring(kPrioName[lvl]) : p->basePrio >= PRIO_REALTIME ? L"Tempo reale" : std::to_wstring(p->basePrio), C_TEXT, 1);
    if (d) {
        for (size_t i = 0; i < d->services.size() && (int)i < ui::DETAIL_LIST; i++) line(i ? L"" : L"Servizi", d->services[i], C_TEXT, 1);
        if ((int)d->services.size() > ui::DETAIL_LIST && y + lh <= bot) {
            drawText(vx, y, L"+ " + std::to_wstring(d->services.size() - ui::DETAIL_LIST) + L" altri", C_DIM);
            y += lh;
        }
        if (d->tcp) line(L"Connessioni", std::to_wstring(d->tcp) + L" TCP", C_TEXT, 1);
    }
    y += px(ui::GAP_M);
    // CPU e Memoria degli ultimi 60 secondi
    for (int mem = 0; mem < 2; mem++) {
        float gh = px(ui::DETAIL_GRAPH_H);
        if (y + lh + gh > bot) break;
        double cur, mx;
        detGraph(L, y + lh, R - L, gh, *p, mem != 0, cur, mx);
        drawText(L, y, mem ? L"Memoria" : L"CPU", C_DIM);
        wchar_t t[64], n1[32], n2[32];
        procTenths(cur, mem ? L" MB" : L"%", n1);
        procTenths(mx, mem ? L" MB" : L"%", n2);
        int n = _snwprintf(t, 63, L"%s · max %s", n1, n2);
        if (n > 0) drawTextRight(L, R, y, t, n, C_DIM);
        y += lh + gh + px(ui::GAP_M);
    }
}

// Il collegamento sotto il mouse (x, y) dell'ultimo frame, -1 se nessuno
static int detLinkAt(int x, int y) {
    if (statsCovers(x, y)) return -1; // F12 sta sopra: a ciò che c'è sotto non arriva niente
    for (size_t i = 0; i < A.detLinks.size(); i++) {
        const DetLink& l = A.detLinks[i];
        if (x >= l.x && x < l.x + l.w && y >= l.y && y < l.y + l.h) return (int)i;
    }
    return -1;
}
// Clic su un collegamento: Apri percorso, o il cursore alla riga (se il filtro la nasconde lo dice)
static bool detLinkClick(int x, int y, bool dbl) {
    int i = detLinkAt(x, y);
    if (i < 0) return false;
    const DetLink l = A.detLinks[(size_t)i];
    if (dbl) return true; // il secondo clic non apre due volte la cartella né rifà il salto
    if (l.kind == 0) { actOpenPath(); return true; }
    auto it = A.byKey.find(l.key); // per chiave: dall'ultimo frame le righe possono essersi compattate
    if (it == A.byKey.end() || A.procs[it->second].gone) { notice(L"Il processo non c'è più", false); return true; }
    int vi = tableViewIndexOf(A, (int)it->second);
    if (vi < 0) notice(L"Il filtro nasconde " + A.procs[it->second].name, false);
    else cursorTo(vi, false);
    return true;
}
