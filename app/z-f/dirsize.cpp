// [z]f — dimensione totale delle cartelle: tooltip, colonna Dimensione.
//
// Un thread solo, con priorità di I/O bassa per il lavoro di sfondo, somma i file sotto una
// cartella. Non segue collegamenti e junction (come Explorer): niente giri infiniti né doppi conti.
// Due tipi di richieste:
//  - urgenti (tooltip): una per chi chiede, sostituita dalla successiva; il totale si
//    vede mentre cresce, aggiornato ogni DS_PROGRESS;
//  - di sfondo (colonna Dimensione): le sottocartelle della cartella aperta, nell'ordine della
//    vista; la coda ricomincia a ogni cartella nuova. Una richiesta urgente le interrompe: la
//    cartella interrotta si riconta dopo.
// I risultati vanno in una cache: la cartella contata e le sue sottocartelle dirette, così entrando
// le dimensioni ci sono già. Valgono DS_FRESH, poi si ricontano a richiesta (entrando nella
// cartella, il ritorno su una scheda, il tooltip); un'operazione sui file e una ricarica della
// cartella aperta le dimenticano prima, F5 fa scadere anche le sottocartelle dirette
// (dirSizeExpireSubs). La rilettura per una notifica non riconta le scadute, solo quelle mai
// contate o scadute da F5 (dirSizeQueueCurrent, onlyNew). Oltre
// kDsCacheMax voci quelle scadute si tolgono, tranne le sottocartelle della cartella aperta (la
// colonna le mostra; nella finestra del confronto, delle due cartelle), della finestra che ha la
// coda. Le unità di rete non si contano da sole: solo a richiesta.
//
// Memoria (WinSxS, 30.734 cartelle): la coda teneva un percorso completo per cartella e la cache lo
// usava come chiave, circa 24 MB in tutto. Ora la coda si riempie a pezzi di kDsChunk dal thread UI
// e la cache ha per chiave un hash a 64 bit.

struct DirSize {
    uint64_t bytes = 0, files = 0;
    bool denied = false;    // qualche cartella non si è potuta leggere: il totale è un minimo
    double at = 0;          // quando è stato contato (nowMs)
    uint64_t parent = 0;    // dsHash della cartella che la contiene (dsTrim)
};

enum { DS_TIP = 0, DS_SLOTS = 1 }; // chi chiede con urgenza: un posto ciascuno

static constexpr size_t kDsChunk = 256;       // percorsi passati al thread in una volta (sfondo)
static constexpr size_t kDsCacheMax = 50000;  // voci in cache oltre le quali si tolgono le scadute
static constexpr size_t kDsTrimBuckets = 4096;  // bucket esaminati a ogni presa del lock

// Più finestre nello stesso processo (DESIGN §7): la cache e il thread sono di tutte; la coda di
// sfondo è della finestra attiva (hwnd, owner: chi l'ha riempita per ultima, dsMayQueue), la
// richiesta urgente di chi l'ha fatta (askHwnd, askLive). Il messaggio va a tutte e due
static struct DirSizer {
    CRITICAL_SECTION lock;
    HANDLE wake = nullptr;
    HWND hwnd = nullptr;              // la finestra della coda di sfondo
    std::shared_ptr<WinLive> owner;
    HWND askHwnd[DS_SLOTS] = {};      // la finestra di ogni richiesta urgente
    std::shared_ptr<WinLive> askLive[DS_SLOTS];
    std::unordered_map<uint64_t, DirSize> cache; // chiave: dsHash(dirKey(percorso))
    // F5 (dirSizeExpireSubs): per la cartella (dsHash), da quando i totali delle sue sottocartelle
    // dirette non sono più freschi (DirSize::parent). Poche voci: si tolgono dopo DS_FRESH
    std::unordered_map<uint64_t, double> staleBefore;
    std::wstring ask[DS_SLOTS];       // richiesta urgente in attesa o in corso, per chi chiede
    bool askPending[DS_SLOTS] = {};   // in attesa (non ancora presa dal thread)
    uint64_t askGen[DS_SLOTS] = {};
    std::wstring liveKey[DS_SLOTS];   // conto urgente in corso e il suo totale parziale
    DirSize live[DS_SLOTS];
    std::vector<std::wstring> queue;  // sfondo: il pezzo in corso, nell'ordine della vista
    size_t next = 0;
    uint64_t queueGen = 0;
    // La coda conta solo le cartelle senza totale in cache (dirSizeQueueCurrent)
    bool queueOnlyNew = false;
    // Una coda piena (anche le scadute) non è finita: una notifica non la sostituisce con una onlyNew
    bool fullPending = false;
    // La prossima coda è piena anche se arriva da una ricarica (dirSizeWantFull)
    bool wantFull = false;
    bool more = false;                // dopo questo pezzo ce ne sono altri (pending)
    bool moreAsked = false;           // il thread ha finito il pezzo e aspetta il prossimo
    uint64_t keep[2] = {};            // dsHash della cartella aperta (nel confronto, anche dell'altra): dsTrim non tocca le loro sottocartelle
    std::wstring runKey;              // cartella che il thread sta contando
    bool runStale = false;            // durante il conto è arrivato un cambiamento che la riguarda (dirSizeForget, dirSizeForgetAll, F5: dirSizeExpireSubs)
    double busyMs = 0;                // F12: tempo totale del thread
    uint64_t counted = 0;             // F12: cartelle contate
    double trimAt = 0;                // ultima pulizia della cache (solo il thread)
} DS;

// Della finestra (base.h, winStateNew), solo il suo thread UI: le cartelle della sua lista ancora da
// passare al thread (indici delle voci), finché la coda è sua
struct DsPending {
    std::vector<uint32_t> pending;
    size_t pendingPos = 0;
    const Listing* pendingList = nullptr;
    uint64_t pendingGen = 0;
    // Nella finestra del confronto anche le cartelle dell'altro riquadro (DESIGN §7, «Riquadri non attivi»): come
    // sopra, dopo quelle del riquadro attivo. Il riquadro è per id: l'indice cambia con le chiusure
    std::vector<uint32_t> pendingO;
    size_t pendingPosO = 0;
    const Listing* pendingListO = nullptr;
    uint64_t pendingGenO = 0;
    uint32_t paneO = 0;
};
static thread_local DsPending* t_dsw = nullptr;
#define DSW ZF_WIN(t_dsw, "DSW")

// Hash a 64 bit dei primi n caratteri di una chiave (FNV-1a e il rimescolamento finale di
// MurmurHash3). Due percorsi con lo stesso hash si confonderebbero: con 100.000 cartelle in cache
// la probabilità è circa 3·10⁻¹⁰.
// In due passi (dsHashAdd, dsHashEnd): le sottocartelle di una cartella continuano dal suo stato
// (dsEachDir), senza ricostruire ogni percorso
static constexpr uint64_t kDsHashStart = 0xcbf29ce484222325ull;
static inline uint64_t dsHashAdd(uint64_t h, const wchar_t* s, size_t n) {
    for (size_t i = 0; i < n; i++) { h ^= (uint16_t)s[i]; h *= 0x100000001b3ull; }
    return h;
}
static inline uint64_t dsHashEnd(uint64_t h) {
    h ^= h >> 33; h *= 0xff51afd7ed558ccdull;
    h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ull;
    h ^= h >> 33;
    return h;
}
static uint64_t dsHash(const std::wstring& k, size_t n = std::wstring::npos) {
    return dsHashEnd(dsHashAdd(kDsHashStart, k.data(), std::min(n, k.size())));
}

// Lunghezza della cartella che contiene la chiave k ("c:\users" → "c:\"); 0 se non ce n'è
static size_t dsParentLen(const std::wstring& k) {
    size_t s = k.find_last_of(L'\\');
    if (s == std::wstring::npos || k.size() <= 3) return 0;
    return s < 3 && k.size() > 1 && k[1] == L':' ? 3 : s;
}

// Scrive in cache il totale della chiave k (con il lock preso)
static void dsPut(const std::wstring& k, DirSize s) {
    size_t p = dsParentLen(k);
    s.parent = p ? dsHash(k, p) : 0;
    DS.cache[dsHash(k)] = s;
}

// WM_APP_DIRSIZE alla finestra della coda e a quelle delle richieste urgenti: uno in coda per
// finestra (WinLive::dsPosted, lo riarma onDirSize)
static void dsPostTo(const std::shared_ptr<WinLive>& l, HWND h) {
    if (l && h) workPostOnce(&l->dsPosted, h, WM_APP_DIRSIZE);
}
static void dsPost() {
    EnterCriticalSection(&DS.lock);
    std::shared_ptr<WinLive> live = DS.owner, ask[DS_SLOTS];
    HWND hwnd = DS.hwnd, askHwnd[DS_SLOTS];
    for (int s = 0; s < DS_SLOTS; s++) { ask[s] = DS.askLive[s]; askHwnd[s] = DS.askHwnd[s]; }
    LeaveCriticalSection(&DS.lock);
    dsPostTo(live, hwnd);
    for (int s = 0; s < DS_SLOTS; s++)
        if (ask[s] != live) dsPostTo(ask[s], askHwnd[s]);
}

struct DsJob { std::wstring path; int slot; uint64_t gen; }; // slot -1: sfondo

static bool dsCanceled(const DsJob& j) {
    EnterCriticalSection(&DS.lock);
    bool c;
    if (j.slot >= 0) c = DS.askGen[j.slot] != j.gen;
    else {
        c = DS.queueGen != j.gen;
        for (int s = 0; s < DS_SLOTS && !c; s++) c = DS.askPending[s]; // un'urgente passa davanti
    }
    LeaveCriticalSection(&DS.lock);
    return c;
}

struct DsWalk { DsJob job; DirSize live; double lastPost = 0; uint32_t tick = 0; };

// Le sottocartelle dirette della cartella contata vanno anche nella cache: entrando ci sono già
static void dsCacheSub(const std::wstring& sub, DirSize s) {
    s.at = nowMs();
    EnterCriticalSection(&DS.lock);
    if (!DS.runStale) dsPut(dirKey(sub), s);
    LeaveCriticalSection(&DS.lock);
}

// Somma root in out. false se interrotto. Iterativa, con una pila delle cartelle da finire: la
// ricorsione, con un WIN32_FIND_DATAW per livello, esaurirebbe lo stack del thread in un albero
// profondissimo (con i percorsi lunghi si superano i mille livelli).
// Una cartella alla volta si legge per intero e il suo handle si chiude prima di scendere nelle
// sottocartelle: un handle aperto per livello (con FIND_FIRST_EX_LARGE_FETCH, più il percorso
// intero di ogni livello) costava circa 60 KB a livello, 200 MB in un albero di 3000 livelli
// (prove\dirsize-profondo.py). In pila restano solo i nomi delle sottocartelle ancora da
// visitare, e il percorso è uno solo, allungato e accorciato mentre si scende e si risale.
static bool dsWalk(const std::wstring& root, DirSize& out, DsWalk& w) {
    // len: la lunghezza di path che è di questa cartella
    struct Frame { std::vector<std::wstring> subs; size_t next = 0; size_t len = 0; DirSize sum; };
    std::vector<Frame> st;
    std::wstring path = root;
    enum Read { R_OK, R_FAIL, R_STOP };
    // Legge la cartella path in un frame nuovo in cima alla pila. R_FAIL: illeggibile, e denied dice
    // se per un errore vero (una cartella vuota non lo è); R_STOP: interrotto
    auto read = [&](bool& denied) -> Read {
        std::wstring pat = longPath(path);
        pat += pat.back() == L'\\' ? L"*" : L"\\*";
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileExW(pat.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (h == INVALID_HANDLE_VALUE) {
            // Una sottocartella sparita dopo l'elenco del padre (si apre minuti dopo, quando le sorelle
            // prima di lei sono state contate) non è negata: nessun file, come una cartella vuota
            DWORD err = GetLastError();
            denied = err != ERROR_FILE_NOT_FOUND && !(err == ERROR_PATH_NOT_FOUND && !st.empty());
            if (denied) w.live.denied = true;
            return R_FAIL;
        }
        Frame f;
        f.len = path.size();
        do {
            if ((++w.tick & 255) == 0) {
                if (dsCanceled(w.job)) {
                    FindClose(h);
                    return R_STOP;
                }
                double now = nowMs();
                if (w.job.slot >= 0 && now - w.lastPost >= ui::DS_PROGRESS) {
                    w.lastPost = now;
                    EnterCriticalSection(&DS.lock);
                    DS.live[w.job.slot] = w.live;
                    LeaveCriticalSection(&DS.lock);
                    dsPost();
                }
            }
            const wchar_t* nm = fd.cFileName;
            if (nm[0] == L'.' && (!nm[1] || (nm[1] == L'.' && !nm[2]))) continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) f.subs.push_back(nm); // junction, collegamento: no
            } else {
                uint64_t b = ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
                f.sum.bytes += b;
                f.sum.files++;
                w.live.bytes += b;
                w.live.files++;
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
        st.push_back(std::move(f));
        return R_OK;
    };
    bool denied = false;
    Read r = read(denied);
    if (r == R_STOP) return false;
    if (r == R_FAIL) { out.denied = denied; return true; }
    for (;;) {
        Frame& f = st.back();
        if (f.next == f.subs.size()) { // cartella finita: il suo totale va a quella sopra
            DirSize s = f.sum;
            st.pop_back();
            if (st.empty()) { out = s; return true; }
            Frame& up = st.back();
            up.sum.bytes += s.bytes;
            up.sum.files += s.files;
            up.sum.denied |= s.denied;
            if (st.size() == 1) dsCacheSub(path, s); // path è ancora la cartella appena finita
            path.resize(up.len);
            continue;
        }
        bool top = st.size() == 1;
        if (path.back() != L'\\') path += L'\\';
        path += f.subs[f.next++];
        r = read(denied); // f non vale più se la pila è cresciuta
        if (r == R_STOP) return false;
        if (r == R_OK) continue;
        // sottocartella illeggibile: il totale della cartella sopra è un minimo
        st.back().sum.denied |= denied;
        if (top) { DirSize s; s.denied = denied; dsCacheSub(path, s); }
        path.resize(st.back().len);
    }
}

// anyAge: un totale già in cache vale a qualunque età (la coda dopo una notifica, DS.queueOnlyNew);
// quello che F5 ha fatto scadere (staleBefore) no
static bool dsFresh(const std::wstring& key, bool anyAge = false) {
    auto it = DS.cache.find(dsHash(key));
    if (it == DS.cache.end() || (!anyAge && nowMs() - it->second.at >= ui::DS_FRESH)) return false;
    auto s = DS.staleBefore.find(it->second.parent);
    return s == DS.staleBefore.end() || it->second.at > s->second;
}

// Cache oltre kDsCacheMax voci: si tolgono le scadute, tranne le sottocartelle della cartella
// aperta (nel confronto, delle due: DS.keep, scritto dalla finestra che ha la coda; 0: nessuna). Solo
// dal thread del conto, che è l'unico a inserire: una cancellazione non ridistribuisce
// i bucket, quindi si può lasciare il lock fra un blocco e l'altro, e il thread UI non aspetta più
// di un blocco. Il numero dei bucket si ricontrolla a ogni blocco: lo standard non garantisce che
// clear() (dirSizeForgetAll, dal thread UI) lo lasci com'è.
static bool dsKept(uint64_t key, uint64_t parent) {
    for (uint64_t k : DS.keep)
        if (k && (parent == k || key == k)) return true;
    return false;
}

static void dsTrim() {
#ifdef ZF_DEV
    // Prove (confronto-messaggi-prova.py cache-altro-lato): con ZF_CACHE_PIENA la cache è piena e ogni totale scaduto
    static const bool full = GetEnvironmentVariableW(L"ZF_CACHE_PIENA", nullptr, 0) != 0;
#else
    constexpr bool full = false;
#endif
    double now = nowMs();
    if (!full && now - DS.trimAt < ui::DS_TRIM_EVERY) return;
    EnterCriticalSection(&DS.lock);
    size_t n = DS.cache.size(), nb = DS.cache.bucket_count();
    LeaveCriticalSection(&DS.lock);
    if (!full && n <= kDsCacheMax) return;
    DS.trimAt = now;
    std::vector<uint64_t> old;
    for (size_t b = 0; b < nb; b += kDsTrimBuckets) {
        EnterCriticalSection(&DS.lock);
        if (DS.cache.bucket_count() != nb) { LeaveCriticalSection(&DS.lock); break; }
        size_t e = std::min(nb, b + kDsTrimBuckets);
        old.clear();
        for (size_t i = b; i < e; i++)
            for (auto it = DS.cache.begin(i); it != DS.cache.end(i); ++it)
                if ((full || now - it->second.at >= ui::DS_FRESH) && !dsKept(it->first, it->second.parent))
                    old.push_back(it->first);
        for (uint64_t k : old) DS.cache.erase(k);
        LeaveCriticalSection(&DS.lock);
    }
}

static DWORD WINAPI dsThread(void*) {
    bool background = false;
    for (;;) {
        DsJob j;
        bool have = false, askMore = false;
        EnterCriticalSection(&DS.lock);
        for (int s = 0; s < DS_SLOTS && !have; s++)
            if (DS.askPending[s]) {
                DS.askPending[s] = false;
                j = DsJob{ DS.ask[s], s, DS.askGen[s] };
                DS.liveKey[s] = dirKey(j.path);
                DS.live[s] = DirSize();
                have = true;
            }
        while (!have && DS.next < DS.queue.size()) {
            const std::wstring& p = DS.queue[DS.next++];
            if (!dsFresh(dirKey(p), DS.queueOnlyNew)) { j = DsJob{ p, -1, DS.queueGen }; have = true; }
        }
        if (!have && !DS.more && !DS.queue.empty()) DS.fullPending = false; // la coda è finita
        if (!have && DS.more && !DS.moreAsked) { DS.moreAsked = true; askMore = true; } // il pezzo dopo: dirSizeRefill
        if (have) { DS.runKey = dirKey(j.path); DS.runStale = false; }
        LeaveCriticalSection(&DS.lock);
        if (!have) {
            if (askMore) dsPost();
            dsTrim();
            WaitForSingleObject(DS.wake, INFINITE);
            continue;
        }

        // Sfondo: I/O a priorità bassa, per non rallentare il resto del PC; urgente: normale
        bool bg = j.slot < 0;
        if (bg != background) {
            SetThreadPriority(GetCurrentThread(), bg ? THREAD_MODE_BACKGROUND_BEGIN : THREAD_MODE_BACKGROUND_END);
            background = bg;
        }
        double t0 = nowMs();
        DsWalk w;
        w.job = j;
        DirSize d;
        bool ok = dsWalk(j.path, d, w);
#ifdef ZF_DEV
        // Prove (confronto-messaggi-prova.py lotto-totali): ZF_TOTALE_LENTO=<ms> allunga il conto di ogni cartella
        testDelay(L"ZF_TOTALE_LENTO");
#endif
        EnterCriticalSection(&DS.lock);
        DS.busyMs += nowMs() - t0;
        bool stale = DS.runStale;
        DS.runKey.clear();
        if (ok && !stale) {
            d.at = nowMs();
            dsPut(dirKey(j.path), d);
            DS.counted++;
        } else if (bg && DS.queueGen == j.gen && DS.next > 0) {
            DS.next--; // interrotta da un'urgente, o contata prima di un cambiamento: si riprende da questa
        } else if (!bg && ok && DS.askGen[j.slot] == j.gen) {
            DS.askPending[j.slot] = true; // cambiata durante il conto: il totale si rifà
        }
        if (j.slot >= 0 && DS.askGen[j.slot] == j.gen && !DS.askPending[j.slot]) DS.liveKey[j.slot].clear();
        LeaveCriticalSection(&DS.lock);
        if (ok) dsPost();
    }
}

// Una volta per processo, alla prima richiesta di una finestra: lo statico locale si inizializza una
// volta sola anche con due finestre insieme
static void dsStart() {
    static const bool once = [] {
        InitializeCriticalSection(&DS.lock);
        DS.wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HANDLE h = CreateThread(nullptr, 0, dsThread, nullptr, 0, nullptr);
        if (h) CloseHandle(h);
        return true;
    }();
    (void)once;
}

// Dimensione nota di una cartella. computing: il conto è in corso (out è il parziale, o il
// valore vecchio se c'era). false: niente da mostrare.
static bool dirSizeGet(const std::wstring& path, DirSize& out, bool& computing) {
    if (!DS.wake) return false;
    std::wstring k = dirKey(path);
    EnterCriticalSection(&DS.lock);
    computing = false;
    for (int s = 0; s < DS_SLOTS; s++)
        if ((DS.askPending[s] && dirKey(DS.ask[s]) == k) || DS.liveKey[s] == k) { computing = true; out = DS.live[s]; }
    auto it = DS.cache.find(dsHash(k));
    bool known = it != DS.cache.end();
    if (known && (!computing || it->second.bytes >= out.bytes)) out = it->second; // il vecchio totale finché il nuovo non lo supera
    LeaveCriticalSection(&DS.lock);
    return known || computing;
}

// Richiesta urgente (tooltip); path vuoto: non serve più (si ferma il conto)
static void dirSizeAsk(int slot, const std::wstring& path) {
    dsStart();
    EnterCriticalSection(&DS.lock);
    // "Non serve più" vale solo per la richiesta di questa finestra, non per quella di un'altra
    if (path.empty() && DS.askLive[slot] && DS.askLive[slot] != WIN_LIVE) { LeaveCriticalSection(&DS.lock); return; }
    std::wstring k = dirKey(path);
    bool same = !path.empty() && dirKey(DS.ask[slot]) == k && (DS.askPending[slot] || DS.liveKey[slot] == k);
    if (!same) {
        DS.askGen[slot]++;
        DS.liveKey[slot].clear();
        DS.ask[slot] = path;
        DS.askPending[slot] = !path.empty() && !dsFresh(k);
        // Chi ha chiesto riceve i messaggi del conto; senza richiesta nessuno (dsPost)
        DS.askHwnd[slot] = path.empty() ? nullptr : A.hwnd;
        DS.askLive[slot] = path.empty() ? nullptr : WIN_LIVE;
    }
    LeaveCriticalSection(&DS.lock);
    if (!same) SetEvent(DS.wake);
}


// Dal riquadro dato (A, dentro un PaneOn se non è l'attivo) un pezzo di pending, fino a kDsChunk percorsi in chunk
static void dsTake(std::vector<std::wstring>& chunk, std::vector<uint32_t>& pending, size_t& pos, const Listing* want, uint64_t wantGen) {
    const Listing* l = A.cur;
    if (l && want == l && wantGen == l->gen) {
        size_t end = std::min(pos + (kDsChunk - chunk.size()), pending.size());
        for (; pos < end; pos++) {
            uint32_t ei = pending[pos];
            if (ei < l->e.size()) chunk.push_back(joinPath(l->path, l->name(l->e[ei])));
        }
    } else {
        pos = pending.size(); // la lista è cambiata: ci penserà la prossima dirSizeQueueCurrent
    }
}

// Passa al thread il pezzo successivo della coda (thread UI). I percorsi si compongono qui un pezzo
// alla volta: tutti insieme erano 8 MB in WinSxS, e qualche ms sul thread UI a ogni ingresso.
// Prima il riquadro attivo, poi (nel confronto) l'altro
static void dsRefill() {
    std::vector<std::wstring> chunk;
    DsPending& w = DSW;
    chunk.reserve(std::min(kDsChunk, w.pending.size() - w.pendingPos + w.pendingO.size() - w.pendingPosO));
    dsTake(chunk, w.pending, w.pendingPos, w.pendingList, w.pendingGen);
    if (w.pendingPosO < w.pendingO.size() && chunk.size() < kDsChunk) {
        const int o = paneIndex(w.paneO);
        if (o >= 0 && o != A.pane && !g_inPane && !g_paneOther) {
            PaneOn on(o);
            dsTake(chunk, w.pendingO, w.pendingPosO, w.pendingListO, w.pendingGenO);
        } else {
            w.pendingPosO = w.pendingO.size(); // il riquadro non c'è più (o non si può scambiare qui)
            if (g_paneOther) g_paneQueuesLater |= 1; // dentro il PaneOn di un altro riquadro: le code si rifanno all'uscita
        }
    }
    bool more = w.pendingPos < w.pending.size() || w.pendingPosO < w.pendingO.size();
    if (!more) {
        std::vector<uint32_t>().swap(w.pending);
        std::vector<uint32_t>().swap(w.pendingO);
        w.pendingPos = w.pendingPosO = 0;
    }
    EnterCriticalSection(&DS.lock);
    // Ricontrollato qui: tra la presa di prima e questa un'altra finestra può essersi presa la coda
    if (DS.owner == WIN_LIVE) {
        DS.queue.swap(chunk);
        DS.next = 0;
        DS.more = more;
        DS.moreAsked = false;
    }
    LeaveCriticalSection(&DS.lock);
}

// La coda di sfondo è di questa finestra, o può diventarlo: nessuna ancora, o questa è attiva (una
// finestra in secondo piano che si ricarica non la porta via a quella che si sta guardando). Con
// DS.lock preso
// In primo piano con GetForegroundWindow, che vale per tutto il sistema (GetActiveWindow dice solo
// la finestra attiva del thread che chiama, e le finestre stanno su thread diversi), risalendo al
// proprietario: davanti può esserci una finestra della shell di questa finestra.
// activated: la finestra si sta attivando (WM_ACTIVATE), e l'attivazione basta. Windows può consegnare il
// messaggio prima di cambiare il primo piano, che è ancora la finestra di prima, anche di [z]f (misurato
// attivandola da un altro processo: anche un messaggio accodato dopo lo trovava uguale); senza, chi torna su una
// finestra non avrebbe i suoi totali fino al gesto successivo. Se una finestra dietro si attivasse senza venire
// davanti, quella davanti riprende la coda al suo gesto successivo
static bool dsForeground(bool activated) {
    return activated || GetAncestor(GetForegroundWindow(), GA_ROOTOWNER) == A.hwnd;
}
static bool dsMayQueue(bool activated) { return !DS.owner || DS.owner == WIN_LIVE || dsForeground(activated); }

// Le cartelle del riquadro in App (quello attivo, o un altro dentro un PaneOn) che vanno contate, nell'ordine della vista
static void dsCollect(std::vector<uint32_t>& out) {
    if (!A.dirSizes || !A.cur || A.cur->isDrives || A.cur->zipLen || slowPath(A.cur->path)) return; // zip: i totali li dà l'archivio
    const Listing* l = A.cur;
    auto add = [l, &out](uint32_t ei) {
        const Entry& e = l->e[ei];
        if ((e.attr & FILE_ATTRIBUTE_DIRECTORY) && !(e.attr & FILE_ATTRIBUTE_REPARSE_POINT))
            out.push_back(ei);
    };
    for (uint32_t ei : A.view) add(ei);
    // Filtro o gruppi per Dimensione: una cartella non ancora contata sta in "Cartelle", fuori
    // dalla vista se quel valore non è scelto o il suo gruppo è chiuso. Senza contarla non
    // entrerebbe mai: si contano anche le cartelle che passano gli altri filtri, dopo quelle visibili
    if (viewUsesDirTotals()) {
        std::vector<uint8_t> queued(l->e.size(), 0);
        for (uint32_t ei : A.view) queued[ei] = 1;
        std::vector<uint32_t> rest;
        tableFilterInto(FileRows(l, A.colFilter.cols(COL_SIZE)), A, rest, COL_SIZE);
        for (uint32_t ei : rest) if (!queued[ei]) add(ei);
    }
}

// Colonna Dimensione: si contano le sottocartelle della cartella aperta, nell'ordine della vista.
// onlyNew (la rilettura per una notifica dell'osservatore): solo quelle senza totale in cache, cioè
// nuove o dimenticate da un'operazione. Un file che cambia nella cartella non deve far ricontare
// a ogni notifica tutte le sottocartelle (un core al 100% con cartelle grandi): i totali vecchi si
// rinnovano a richiesta, con F5, entrando di nuovo nella cartella, tornando su una scheda o con il
// tooltip
static void dirSizeQueueCurrent(bool onlyNew, bool activated) {
    // La coda segue il riquadro attivo (PaneOn, app.h); nella finestra del confronto anche l'altro riquadro, quindi
    // la lista dell'altro che arriva rifà la coda all'uscita (~PaneOn), dal riquadro attivo vero
    if (g_paneOther) { if (A.cmpWin) g_paneQueuesLater |= onlyNew ? 1 : 3; return; }
    if (!A.sideStarted) return; // prima del primo frame: ci pensa il ciclo principale
    dsStart();
    EnterCriticalSection(&DS.lock);
    if (!dsMayQueue(activated)) { LeaveCriticalSection(&DS.lock); return; }
    DS.hwnd = A.hwnd;
    DS.owner = WIN_LIVE;
    DS.queueGen++;
    // Insieme alla generazione: altrimenti fino a dsRefill il thread potrebbe prendere una cartella
    // della coda vecchia con la generazione nuova, e contarla tutta prima di quelle di qui
    DS.queue.clear();
    DS.next = 0;
    // Una coda piena ancora in corso (un ingresso, F5) non si sostituisce con una onlyNew: le
    // scadute che non ha ancora contato resterebbero vecchie
    if (DS.wantFull) { onlyNew = false; DS.wantFull = false; }
    onlyNew = onlyNew && !DS.fullPending;
    DS.queueOnlyNew = onlyNew;
    DS.fullPending = !onlyNew;
    DS.more = DS.moreAsked = false;
    const bool other = A.cmpWin && A.panes.size() == 2 && !g_inPane; // nel confronto conta anche l'altro lato
    auto keepOf = [](const Listing* l) { return l && !l->isDrives ? dsHash(dirKey(l->path)) : 0; };
    DS.keep[0] = keepOf(A.cur);
    DS.keep[1] = other ? keepOf(paneSt(1 - A.pane).cur) : 0;
    LeaveCriticalSection(&DS.lock);
    DsPending& w = DSW;
    w.pending.clear();
    w.pendingPos = 0;
    w.pendingList = A.cur;
    w.pendingGen = A.cur ? A.cur->gen : 0;
    dsCollect(w.pending);
    w.pendingO.clear();
    w.pendingPosO = 0;
    w.pendingListO = nullptr;
    w.pendingGenO = 0;
    w.paneO = 0;
    if (other) { // l'altro lato del confronto: i suoi totali non cambiano posto quando lo si attiva
        const int o = 1 - A.pane;
        w.paneO = A.panes[(size_t)o].id;
        PaneOn on(o);
        w.pendingListO = A.cur;
        w.pendingGenO = A.cur ? A.cur->gen : 0;
        dsCollect(w.pendingO);
    }
    dsRefill();
    // Niente da contare: il thread non arriva a dire "finita" (lo fa solo con una coda non vuota)
    EnterCriticalSection(&DS.lock);
    if (DS.queue.empty() && !DS.more) DS.fullPending = false;
    LeaveCriticalSection(&DS.lock);
    SetEvent(DS.wake);
}

// All'uscita di ~PaneOn, dopo una lista dell'altro riquadro del confronto. Rifare la coda ferma il
// conto in corso (queueGen), anche quello del riquadro attivo, e lo ricomincia da zero: per una
// notifica (onlyNew) si rifà solo se l'altro lato ha una cartella senza totale in cache, non per un
// file che cambia in una cartella di build mentre a sinistra si conta WinSxS
static void dirSizeQueueAfterOther(bool onlyNew) {
    if (onlyNew && DS.wake && A.cmpWin && A.panes.size() == 2 && !g_inPane) {
        bool need = false;
        {
            PaneOn on(1 - A.pane);
            std::vector<uint32_t> v;
            dsCollect(v);
            const Listing* l = A.cur;
            EnterCriticalSection(&DS.lock);
            for (uint32_t ei : v)
                if (!dsFresh(dirKey(joinPath(l->path, l->name(l->e[ei]))), true)) { need = true; break; }
            LeaveCriticalSection(&DS.lock);
        }
        if (!need) return;
    }
    dirSizeQueueCurrent(onlyNew);
}

// La prossima coda è piena anche se arriva da una ricarica: chi torna su una scheda, che si rilegge
// come per una notifica, chiede i totali aggiornati (un ingresso nella cartella)
static void dirSizeWantFull() {
    if (!DS.wake) return;
    EnterCriticalSection(&DS.lock);
    DS.wantFull = true;
    LeaveCriticalSection(&DS.lock);
}

// Il thread ha finito il pezzo della coda (WM_APP_DIRSIZE): gli si passa il successivo, se la coda
// è di questa finestra
static void dirSizeRefill() {
    if (!DS.wake) return;
    EnterCriticalSection(&DS.lock);
    bool ask = DS.moreAsked && DS.owner == WIN_LIVE;
    LeaveCriticalSection(&DS.lock);
    if (!ask) return;
    dsRefill();
    EnterCriticalSection(&DS.lock);
    if (DS.queue.empty() && !DS.more) DS.fullPending = false; // la lista è cambiata: nessun pezzo da contare
    LeaveCriticalSection(&DS.lock);
    SetEvent(DS.wake);
}

// Qualcosa è cambiato in path: il suo totale e quelli delle cartelle che la contengono non valgono più
static void dirSizeForget(const std::wstring& path) {
    if (!DS.wake || path.empty()) return;
    std::wstring k = dirKey(path);
    EnterCriticalSection(&DS.lock);
    // Il conto in corso la comprende (è lei o una che la contiene): il suo totale sarebbe quello di
    // prima e resterebbe "fresco" per DS_FRESH. Il thread non lo scrive e riconta.
    const std::wstring& rk = DS.runKey;
    if (!rk.empty() && k.compare(0, rk.size(), rk) == 0 &&
        (k.size() == rk.size() || rk.back() == L'\\' || k[rk.size()] == L'\\'))
        DS.runStale = true;
    for (size_t n = k.size(); n; n = dsParentLen(k.substr(0, n)))
        DS.cache.erase(dsHash(k, n));
    LeaveCriticalSection(&DS.lock);
}

// F5 (refreshNow): anche i totali delle sottocartelle dirette di l, che resterebbero "freschi" per
// DS_FRESH senza vedere un file messo dentro di loro (l'osservatore guarda solo la cartella aperta).
// Non le ricariche da notifica: lì è cambiata questa cartella, e basta dirSizeForget. Scaduti, non
// tolti: la rilettura riordina per Dimensione con la cache (dirSizeFill), e senza totale le cartelle
// finirebbero in fondo; così colonna, ordine e gruppi tengono il vecchio finché arriva il nuovo
// (dirSizeGet), e la coda o il tooltip li ricontano (dsFresh). Un segno sulla cartella
// (staleBefore) invece di toccare ogni voce: in WinSxS (30.734 voci) toccarle costava 5–6 ms a F5
static void dirSizeExpireSubs(const Listing* l) {
    if (!DS.wake || !l || l->isDrives || l->zipLen) return;
    std::wstring base = dirKey(l->path);
    double now = nowMs();
    EnterCriticalSection(&DS.lock);
    // Un segno oltre DS_FRESH si toglie: le voci sono scadute comunque per chi usa DS_FRESH (la coda
    // dopo un ingresso, il tooltip). Quelle che un vecchio F5 non ha fatto in tempo a ricontare
    // restano valide per la rilettura da notifica (onlyNew), fino alla prossima richiesta
    for (auto it = DS.staleBefore.begin(); it != DS.staleBefore.end();)
        it = now - it->second >= ui::DS_FRESH ? DS.staleBefore.erase(it) : std::next(it);
    DS.staleBefore[dsHash(base)] = now;
    bool self = DS.runKey == base; // stessa forma di dirKey, anche per "c:\"
    if (base.back() != L'\\') base += L'\\';
    // Il conto in corso di una di loro, o della cartella stessa (che mette in cache anche le sue
    // sottocartelle, ognuna con l'ora in cui finisce), darebbe il totale di prima, "fresco": il
    // thread riconta
    const std::wstring& rk = DS.runKey;
    if (self || (rk.size() > base.size() && rk.compare(0, base.size(), base) == 0 && rk.find(L'\\', base.size()) == std::wstring::npos))
        DS.runStale = true;
    LeaveCriticalSection(&DS.lock);
}

// Un'operazione su migliaia di voci: si dimentica tutto in un colpo invece che percorso per percorso
static void dirSizeForgetAll() {
    if (!DS.wake) return;
    EnterCriticalSection(&DS.lock);
    DS.cache.clear();
    if (!DS.runKey.empty()) DS.runStale = true; // il conto in corso si rifà
    LeaveCriticalSection(&DS.lock);
}

// Ogni cartella di l (per indice di voce) col suo totale in cache, nullptr se non c'è: una presa del
// lock per tutte. La chiave di una sottocartella è quella della cartella più il nome minuscolo, che la
// lettura ha già (Listing::lower, con la stessa CharLowerBuffW di dirKey): l'hash continua dallo stato
// della cartella. Misurato su WinSxS (30.732 cartelle, il filtro per Dimensione): da 11,1 a 6,6 ms;
// il resto sono le ricerche nella cache
template <class Fn> static void dsEachDir(const Listing* l, Fn f) {
    if (!DS.wake || l->isDrives || l->zipLen) return; // zip: le cartelle hanno già il totale
    std::wstring base = dirKey(l->path);
    if (base.back() != L'\\') base += L'\\';
    uint64_t h0 = dsHashAdd(kDsHashStart, base.data(), base.size());
    EnterCriticalSection(&DS.lock);
    for (size_t i = 0; i < l->e.size(); i++) {
        const Entry& e = l->e[i];
        if (!(e.attr & FILE_ATTRIBUTE_DIRECTORY)) continue;
        auto it = DS.cache.find(dsHashEnd(dsHashAdd(h0, l->lowerName(e), e.nameLen)));
        f(i, it != DS.cache.end() ? &it->second : nullptr);
    }
    LeaveCriticalSection(&DS.lock);
}

// Ordinamento per dimensione (thread di lettura o thread UI): le cartelle prendono il totale noto
static void dirSizeFill(Listing* l) {
    dsEachDir(l, [l](size_t i, const DirSize* d) { l->e[i].size = d ? d->bytes : 0; });
}

// Filtro per Dimensione (columns.cpp): il totale di ogni cartella già contata, UINT64_MAX per le altre
// voci e per le cartelle illeggibili, che nella colonna restano vuote
static void dirSizeTotals(const Listing* l, std::vector<uint64_t>& out) {
    out.assign(l->e.size(), UINT64_MAX);
    dsEachDir(l, [&out](size_t i, const DirSize* d) { if (d && (d->files || !d->denied)) out[i] = d->bytes; });
}
