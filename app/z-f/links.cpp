// [z]f — collegamenti (.lnk): destinazione letta su un thread, colonna Destinazione.
//
// Il formato lo legge lnk.cpp, senza la shell. I collegamenti senza percorso (app dello Store,
// Pannello di controllo) non hanno destinazione e la cella resta vuota, come "Apri percorso file"
// disattivato in Explorer.
//
// La colonna c'è solo nelle cartelle con almeno un .lnk (e in Questo PC, sotto): lo dice il thread di lettura dai nomi,
// senza aprire niente, quindi la lista non cambia forma quando arrivano le destinazioni. Queste le
// legge un thread, nell'ordine della vista, e restano in memoria per percorso e data di modifica:
// una ricarica della cartella (watcher, cambio di scheda) le ritrova già sul thread di lettura.
//
// Clic sulla destinazione: va nella cartella che la contiene, con la destinazione selezionata
// ("Apri percorso file" di Explorer); clic centrale: in una nuova scheda.
// In Questo PC la stessa colonna porta dove vanno le unità e i percorsi di rete (\\server\condivisione,
// dal thread di lettura in listing.cpp): lì il clic apre la destinazione stessa.

// pane: l'id del riquadro della lista (Pane::id): nella finestra del confronto le destinazioni si leggono per tutti e due
struct LinkJob { std::wstring path; uint64_t mtime; uint64_t listGen; uint32_t ei; uint64_t gen; uint32_t pane; };
struct LinkDone { uint64_t listGen; uint32_t ei; LinkTarget t; uint32_t pane; };
struct LinkCached { uint64_t mtime; LinkTarget t; };

static constexpr size_t kLinkCacheMax = 20000;     // destinazioni in memoria: oltre si ricomincia da capo

// Più finestre nello stesso processo (DESIGN §7): cache e thread di tutte; la coda e i risultati
// della finestra attiva (hwnd, live: chi l'ha riempita per ultima), come per le dimensioni delle
// cartelle (dsMayQueue). Le altre trovano le destinazioni già lette nella cache (linksFind)
static struct Links {
    CRITICAL_SECTION lock;
    HANDLE wake = nullptr;
    HWND hwnd = nullptr;
    std::shared_ptr<WinLive> live;
    std::unordered_map<std::wstring, LinkCached> cache; // chiave: percorso del .lnk in minuscolo
    std::vector<LinkJob> queue;       // cartella aperta, nell'ordine della vista
    size_t next = 0;
    uint64_t gen = 0;                 // cambia a ogni cartella nuova: i risultati vecchi si scartano
    std::vector<LinkDone> done;       // per il thread UI della finestra della coda
    double busyMs = 0, maxMs = 0;     // F12: tempo totale del thread, lettura più lenta
    uint64_t read = 0;                // F12: collegamenti letti dal disco
} LK;

// --- thread ------------------------------------------------------------------------------
// Uno in coda per finestra (WinLive::lkPosted, lo riarma onLinks)
static void lkPost(const std::shared_ptr<WinLive>& live, HWND hwnd) {
    if (live) workPostOnce(&live->lkPosted, hwnd, WM_APP_LINKS);
}

static DWORD WINAPI linksThread(void*) {
    for (;;) {
        LinkJob j;
        bool have = false;
        EnterCriticalSection(&LK.lock);
        if (LK.next < LK.queue.size()) { j = LK.queue[LK.next++]; have = true; }
        LeaveCriticalSection(&LK.lock);
        if (!have) { WaitForSingleObject(LK.wake, INFINITE); continue; }
        std::wstring key = pathKey(j.path);
        LinkTarget t;
        EnterCriticalSection(&LK.lock);
        auto it = LK.cache.find(key);
        if (it != LK.cache.end() && it->second.mtime == j.mtime) t = it->second.t; // letto per un'altra scheda o ricarica
        LeaveCriticalSection(&LK.lock);
        if (!t.known) {
#ifdef ZF_DEV
            // Prove a messaggi: ZF_LNK_LENTO=<ms> allunga la lettura di ogni collegamento
            testDelay(L"ZF_LNK_LENTO");
#endif
            double t0 = nowMs();
            linkRead(j.path, t.path, t.dir);
            t.known = true; // anche se illeggibile: non si riprova a ogni ricarica
            double ms = nowMs() - t0;
            EnterCriticalSection(&LK.lock);
            if (LK.cache.size() >= kLinkCacheMax) LK.cache.clear();
            LK.cache[key] = LinkCached{ j.mtime, t };
            LK.busyMs += ms;
            LK.maxMs = std::max(LK.maxMs, ms);
            LK.read++;
            LeaveCriticalSection(&LK.lock);
        }
        EnterCriticalSection(&LK.lock);
        bool current = LK.gen == j.gen;
        if (current) LK.done.push_back(LinkDone{ j.listGen, j.ei, std::move(t), j.pane });
        std::shared_ptr<WinLive> live = LK.live;
        HWND hwnd = LK.hwnd;
        LeaveCriticalSection(&LK.lock);
        if (current) lkPost(live, hwnd);
    }
}

// Una volta per processo, come dsStart
static void linksStart() {
    static const bool once = [] {
        InitializeCriticalSection(&LK.lock);
        LK.wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HANDLE h = CreateThread(nullptr, 0, linksThread, nullptr, 0, nullptr);
        if (h) CloseHandle(h);
        return true;
    }();
    (void)once;
}

// Thread di lettura della cartella: le voci .lnk (dal nome, senza aprirle) e le destinazioni già
// in memoria con la stessa data di modifica. I file solo online non si leggono: li scaricherebbe.
static void linksFind(Listing* l) {
    for (uint32_t i = 0; i < (uint32_t)l->e.size(); i++) {
        const Entry& x = l->e[i];
        if ((x.attr & FILE_ATTRIBUTE_DIRECTORY) || x.nameLen < 5 || _wcsicmp(l->name(x) + x.nameLen - 4, L".lnk")) continue;
        l->lnk.push_back(i);
    }
    l->lnkTo.resize(l->lnk.size());
    for (size_t k = 0; k < l->lnk.size(); k++)
        if (onlineOnly(l->e[l->lnk[k]].attr)) l->lnkTo[k].known = true;
    if (l->lnk.empty() || !LK.wake) return;
    EnterCriticalSection(&LK.lock);
    for (size_t k = 0; k < l->lnk.size(); k++) {
        const Entry& x = l->e[l->lnk[k]];
        auto it = LK.cache.find(pathKey(joinPath(l->path, l->name(x))));
        if (it != LK.cache.end() && it->second.mtime == x.mtime) l->lnkTo[k] = it->second.t;
    }
    LeaveCriticalSection(&LK.lock);
}

// Posto della voce ei tra i collegamenti della cartella, -1 se non è un collegamento
static int linkSlot(const Listing* l, uint32_t ei) {
    auto it = std::lower_bound(l->lnk.begin(), l->lnk.end(), ei);
    return it != l->lnk.end() && *it == ei ? (int)(it - l->lnk.begin()) : -1;
}
// Destinazione nota della voce ei, nullptr se non c'è (o non è ancora arrivata)
static const LinkTarget* linkOf(const Listing* l, uint32_t ei) {
    if (!l || l->lnk.empty()) return nullptr;
    int s = linkSlot(l, ei);
    return s >= 0 && !l->lnkTo[s].path.empty() ? &l->lnkTo[s] : nullptr;
}

// Le destinazioni note di una lista, un numero per collegamento (nome e dove porta), in ordine di numero: per sapere
// se una rilettura ne porta di nuove (onListing)
static std::vector<size_t> linksKnown(const Listing* l) {
    std::vector<size_t> v;
    for (size_t k = 0; l && k < l->lnk.size(); k++)
        if (!l->lnkTo[k].path.empty())
            v.push_back(std::hash<std::wstring>{}(std::wstring(l->lowerName(l->e[l->lnk[k]])) + L'|' + l->lnkTo[k].path));
    std::sort(v.begin(), v.end());
    return v;
}

// Ordinata per destinazione, quelle che arrivano spostano le righe: non sotto il mouse (rowsHeld, come la
// vista del confronto; DESIGN §7). Sono già nella Listing e la colonna le mostra; l'ordine si rifà col
// timer 27, in ogni riquadro che lo aspetta (il segno lo toglie resort). Dentro un PaneOn si aspetta
// sempre il timer: lì barre e campo del filtro sono dell'altro riquadro, e rowsHeld non vedrebbe il gesto
static void linksResort() {
    if (A.sortCol != COL_LINK) return;
    if (!g_paneOther && !rowsHeld()) { resort(true); return; }
    A.cur->lnkResort = true;
    if (!A.lnkTimer) { A.lnkTimer = true; SetTimer(A.hwnd, 27, ui::DRAG_TICK, nullptr); }
}

static void linksResortDue() {
    if (g_inPane || rowsHeld()) return; // il timer riprova
    KillTimer(A.hwnd, 27);
    A.lnkTimer = false;
    for (int k = 0; k < (int)A.panes.size(); k++) {
        PaneOn on(k); // il riquadro attivo non si scambia
        if (A.cur && A.cur->lnkResort && A.sortCol == COL_LINK) resort(true);
    }
    A.dirty = true;
}

// Questo PC: la destinazione delle unità di rete è \\server\condivisione che la barra laterale ha già
// letto (SideItem::unc, sideSlowRun: mpr.dll dopo il primo frame), non una seconda lettura sul
// thread della lista. Si rimette all'arrivo della lista e di ogni voce della barra.
// arrived: la lista è appena arrivata o riletta e non è ancora stata disegnata, quindi si ordina subito, anche
// col gesto che l'ha chiesta ancora in corso (se no comparirebbe in un ordine e salterebbe in un altro). reread: è
// la stessa lista riletta (dove il cursore si vedeva prima, resort). Col cursore mai mosso la lista appena arrivata
// non lo segue (cursorHeld): è lui ad andare alla prima voce in vista (cursorToView)
static void linksDrivesFill(bool arrived, const int* reread) {
    if (!A.cur || !A.cur->isDrives) return;
    bool any = false;
    for (size_t k = 0; k < A.cur->lnk.size(); k++) {
        const Entry& e = A.cur->e[A.cur->lnk[k]];
        if (e.size != DRIVE_REMOTE) continue; // un percorso di rete ha già il suo (listing.cpp)
        const SideItem* d = driveInfo(std::wstring(A.cur->name(e), e.nameLen));
        std::wstring to = d ? d->unc : L"";
        if (to != A.cur->lnkTo[k].path) { A.cur->lnkTo[k].path.swap(to); any = true; }
    }
    if (!any) return;
    if (!arrived) linksResort();
    else if (A.sortCol == COL_LINK) resort(reread || !cursorHeld(A), reread);
    A.dirty = true;
}

// Le destinazioni non ancora lette della cartella del riquadro in App (pane è il suo id), nell'ordine della vista
static void linksJobsHere(std::vector<LinkJob>& jobs, uint32_t pane) {
    if (!A.cur || A.cur->lnk.empty()) return;
    for (uint32_t ei : A.view) {
        int s = linkSlot(A.cur, ei);
        if (s >= 0 && !A.cur->lnkTo[s].known)
            jobs.push_back(LinkJob{ joinPath(A.cur->path, A.cur->name(A.cur->e[ei])), A.cur->e[ei].mtime, A.cur->gen, ei, 0, pane });
    }
}

// Cartella aperta: le destinazioni non ancora lette, nell'ordine della vista (prima quelle in alto). Nella finestra
// del confronto anche quelle dell'altro riquadro, dopo (DESIGN §7, «Riquadri non attivi»)
// onlyNew: dopo la notifica di una lista dell'altro lato (~PaneOn): senza destinazioni da leggere e con la coda finita non
// si rifà niente (rifarla scarterebbe la lettura in corso a ogni notifica)
static void linksQueueCurrent(bool onlyNew, bool activated) {
    // La coda segue il riquadro attivo (PaneOn, app.h); la lista dell'altro lato del confronto che arriva la rifà all'uscita
    if (g_paneOther) { if (A.cmpWin) g_paneQueuesLater |= 1; return; }
    linksDrivesFill();
    if (!A.sideStarted) return; // prima del primo frame: ci pensa il ciclo principale
    std::vector<LinkJob> jobs;
    linksJobsHere(jobs, A.panes[(size_t)A.pane].id);
    if (A.cmpWin && A.panes.size() == 2 && !g_inPane) {
        const int o = 1 - A.pane;
        const uint32_t oid = A.panes[(size_t)o].id;
        PaneOn on(o);
        linksJobsHere(jobs, oid);
    }
    if (jobs.empty() && !LK.wake) return;
    if (onlyNew && jobs.empty()) {
        EnterCriticalSection(&LK.lock);
        const bool idle = LK.live == WIN_LIVE && LK.next >= LK.queue.size();
        LeaveCriticalSection(&LK.lock);
        if (idle) return;
    }
    linksStart();
    EnterCriticalSection(&LK.lock);
    // Come dsMayQueue: la coda è di questa finestra, o di nessuna, o questa è attiva
    if (LK.live && LK.live != WIN_LIVE && !dsForeground(activated)) { LeaveCriticalSection(&LK.lock); return; }
    if (LK.live != WIN_LIVE) LK.done.clear(); // dell'altra finestra, con le sue generazioni
    LK.hwnd = A.hwnd;
    LK.live = WIN_LIVE;
    LK.gen++;
    for (LinkJob& j : jobs) j.gen = LK.gen;
    LK.queue.swap(jobs);
    LK.next = 0;
    LeaveCriticalSection(&LK.lock);
    SetEvent(LK.wake);
}

// La finestra si attiva (WM_ACTIVATE): le code di sfondo delle dimensioni e dei collegamenti, se sono
// di un'altra finestra o di nessuna (quella che le aveva si è chiusa a metà del conto: bgQueuesClosed),
// passano a questa (DESIGN §7). Con una finestra sola non succede niente
static void bgQueuesActivated() {
    if (!A.sideStarted) return;
    bool ds = false, lk = false;
    if (DS.wake) { EnterCriticalSection(&DS.lock); ds = DS.owner != WIN_LIVE; LeaveCriticalSection(&DS.lock); }
    if (LK.wake) { EnterCriticalSection(&LK.lock); lk = LK.live != WIN_LIVE; LeaveCriticalSection(&LK.lock); }
    if (ds) dirSizeQueueCurrent(false, true);
    if (lk) linksQueueCurrent(false, true);
}

// La finestra chiude (winStateFree): le code di sfondo che erano sue si fermano e non sono più di
// nessuno (la prossima finestra che le vuole le prende), le sue richieste urgenti del tooltip pure.
// I totali già contati e le destinazioni lette restano nelle cache, per le altre finestre
static void bgQueuesClosed() {
    const std::shared_ptr<WinLive>& me = WIN_LIVE;
    if (DS.wake) {
        EnterCriticalSection(&DS.lock);
        if (DS.owner == me) {
            DS.owner = nullptr;
            DS.hwnd = nullptr;
            DS.queueGen++; // il conto in corso si ferma (dsCanceled)
            DS.queue.clear();
            DS.next = 0;
            DS.more = DS.moreAsked = false;
        }
        for (int s = 0; s < DS_SLOTS; s++)
            if (DS.askLive[s] == me) {
                DS.askGen[s]++;
                DS.ask[s].clear();
                DS.askPending[s] = false;
                DS.liveKey[s].clear();
                DS.askHwnd[s] = nullptr;
                DS.askLive[s] = nullptr;
            }
        LeaveCriticalSection(&DS.lock);
        SetEvent(DS.wake);
    }
    if (LK.wake) {
        EnterCriticalSection(&LK.lock);
        if (LK.live == me) {
            LK.live = nullptr;
            LK.hwnd = nullptr;
            LK.gen++;
            LK.queue.clear();
            LK.next = 0;
            LK.done.clear();
        }
        LeaveCriticalSection(&LK.lock);
    }
}

// Le destinazioni arrivate per il riquadro in App (pane è il suo id), se la sua cartella è ancora quella
static void linksApplyHere(std::vector<LinkDone>& d, uint32_t pane) {
    bool any = false;
    for (LinkDone& x : d) {
        if (x.pane != pane || !A.cur || A.cur->gen != x.listGen) continue;
        int s = linkSlot(A.cur, x.ei);
        if (s < 0) continue;
        A.cur->lnkTo[s] = std::move(x.t);
        any = true;
    }
    if (!any) return;
    linksResort(); // ordinata per destinazione: ora si sa dove va
    A.dirty = true;
}

// Destinazioni arrivate: nella cartella aperta, se è ancora quella
static void onLinks() {
    InterlockedExchange(&WIN_LIVE->lkPosted, 0);
    std::vector<LinkDone> d;
    EnterCriticalSection(&LK.lock);
    if (LK.live == WIN_LIVE) d.swap(LK.done); // la coda è passata a un'altra finestra: i risultati sono suoi
    LeaveCriticalSection(&LK.lock);
    linksApplyHere(d, A.panes[(size_t)A.pane].id);
    if (A.cmpWin && A.panes.size() == 2 && !g_inPane) { // l'altro lato del confronto
        const int o = 1 - A.pane;
        const uint32_t oid = A.panes[(size_t)o].id;
        PaneOn on(o);
        linksApplyHere(d, oid);
    }
}

// --- aprire la destinazione ------------------------------------------------------------------
// La cartella che contiene la destinazione, con la destinazione selezionata ("Apri percorso
// file"). Un'unità si mostra in Questo PC; \\server\condivisione si apre (sopra non si elenca).
static void linkReveal(const std::wstring& target, bool newTab) {
    if (renameRefuses(renameBlocks(target))) return; // la cartella che la contiene si aprirebbe cercando la voce col nome di prima
    std::wstring parent, child;
    if (uncShareRoot(target)) parent = target;
    else if (!parentOf(target, parent, child)) return;
    if (newTab) tabNew(parent, false, child);
    else navigate(parent, 1, child);
}

// Voce della vista vi: clic (newTab false) o clic centrale sulla destinazione
static void linkOpen(int vi, bool newTab) {
    if (!A.cur || vi < 0 || vi >= (int)A.view.size()) return;
    const LinkTarget* t = linkOf(A.cur, A.view[vi]);
    if (!t || renameRefuses(renameBlocks(t->path))) return; // anche nel ramo di Questo PC, che non passa da linkReveal (lo chiede anche lui)
    if (!A.cur->isDrives) { linkReveal(t->path, newTab); return; }
    // Questo PC: la destinazione di un'unità o di un percorso di rete (listing.cpp) si apre
    std::wstring to = t->path; // navigate cambia A.cur
    if (newTab) tabNew(to, false);
    else navigate(to, 1, L"");
}

// Destinazione sotto il mouse (indice di vista), -1 se nessuna. Vale solo il testo (più GAP_S per
// lato, come il fondo che si accende), non lo spazio vuoto della colonna: lì parte il rettangolo.
static int linkHit(int x, int y) {
    if (A.zoom != ZOOM_DETAILS || A.colWd[COL_LINK] <= 0 || !A.cur) return -1;
    int r = itemAt(x, y);
    if (r < 0) return -1;
    const LinkTarget* t = linkOf(A.cur, A.view[r]);
    if (!t) return -1;
    float pad = px(ui::GAP_S), lx = colStart(COL_LINK);
    float w = std::min((float)textWidth(t->path.c_str(), (int)t->path.size()), colEnd(COL_LINK) - lx);
    return x >= lx - pad && x < lx + w + pad ? r : -1;
}
