// [z]f — il confronto tra due cartelle: lo stato di ogni voce (DESIGN §7, "Confrontare"), e "Confronta con…"
// (cmpWithCommand) che porta alla finestra del confronto.
//
// Sopra il collegamento (pair.cpp) la finestra del confronto (cmpWinSetup) accende il confronto: ogni voce dei due
// riquadri è "uguale", "diversa" o "solo qui" (e, finché un secondo thread non l'ha deciso, "in calcolo"; una
// cartella può essere "con differenze", una coppia "non verificata"). Lo stato sta in Listing::cmp (per indice di voce) e lo
// mostrano la colonna Stato (columns.cpp; nella finestra del confronto la colonna di mezzo, in fondo a questo file) e la
// tinta della riga (render.cpp); ordine, gruppi e filtro
// "solo differenze" passano dai menu delle colonne come per le altre.
//
// Uguale = stesso nome, e per un file stessa dimensione e data di modifica entro 2 s (FAT le arrotonda), o
// per contenuto (opzione, A.cmpByContent). Il primo thread (cmpRun) legge solo ciò che c'è già nelle due liste:
// niente disco; le coppie che chiedono il disco (stessa dimensione per contenuto, ogni cartella da tutte e due
// le parti) restano "in calcolo" e le decide un secondo thread (cmpDeepRun; i dischi sono di comparefs.cpp). In fondo al file i comandi
// Copia → e Copia ← (cmpCopyCommand), che portano le voci selezionate nell'altro riquadro (fileops.cpp, runSync).
//
// Il lavoro è su un thread (principio 3; l'unione costa circa 2 ms a 100.000 voci per lato, ARCHITETTURA,
// "Confronto di due riquadri collegati"): il thread UI copia ciò che serve delle due liste (voci, chiavi e nomi minuscoli: le liste si
// liberano sul thread UI mentre il thread legge), il thread le unisce per nome e consegna lo stato di ogni
// voce con WM_APP_COMPARE e la generazione della richiesta; un risultato superato, o di una lista che
// intanto è stata riletta, si scarta (quella nuova ne chiede un altro: cmpListingArrived).

// Il confronto è acceso per il riquadro di App? Non per l'anteprima di una cartella (PaneScope: App è la
// sua lista, e il riquadro che la ospita non è collegato a lei)
static bool cmpHere() { return A.pair.on && A.pair.compare && !g_inPane && pairSideOf(pairHereId()) >= 0; }
// Il riquadro di destra (lato 1): nella finestra del confronto i due riquadri stanno sempre uno accanto all'altro, il
// lato 0 a sinistra, e non si scambiano (schede, divisioni e trascinamento del riquadro sono rifiutati: cmpWinRefuses)
static bool cmpHereSecond() { return cmpHere() && pairSideOf(pairHereId()) == 1; }

// --- il calcolo, sul thread ----------------------------------------------------------------------------

// Ciò che serve di una lista al confronto: una copia, perché il thread UI può liberare la lista mentre
// il thread lavora
struct CmpSide {
    uint64_t id = 0;               // Listing::id, per riconoscere la lista a cui il risultato appartiene
    std::vector<Entry> e;
    std::vector<uint16_t> keys;    // chiavi di ordinamento (Listing::keys)
    std::vector<wchar_t> lower;    // nomi minuscoli (Listing::lower)
    std::vector<uint32_t> order;   // indici per nome crescente, cartelle prima: quello del riquadro se è così
    bool ordered = false;          // order è già per nome (altrimenti lo rifà il thread)
};
struct CmpReq { HWND hwnd = nullptr; uint64_t gen = 0; bool byContent = false; CmpSide s[2]; };
struct CmpRes {
    uint64_t gen = 0;
    uint64_t id[2] = {};
    std::vector<uint8_t> st[2];    // CMP_* di ogni voce, per indice di Entry
    std::vector<CmpRow> rows;      // le righe unite, in ordine di nome: cartelle prima
    uint32_t len[2] = {};          // quante voci avevano le due liste: le righe valgono solo per liste di questa misura
    uint32_t dirs = 0;             // le prime dirs righe sono cartelle
    double ms = 0;
};
ZF_WORK(WM_APP_COMPARE, CmpRes)

static inline bool cmpIsDir(const Entry& x) { return (x.attr & FILE_ATTRIBUTE_DIRECTORY) != 0; }

// Come keyCmp di listing.cpp, ma su due lati (le copie, CmpSide, o le liste, Listing: servono le sole chiavi).
// Cartelle prima, poi la chiave naturale del nome (lo stesso ordine di Listing::order per nome), senza lo
// spareggio col nome: due nomi con la stessa chiave ("e" ed "è") sono "dello stesso gruppo" e li distingue
// cmpMerge dal nome minuscolo, perché lo spareggio di order usa il nome com'è e quello dell'altra lista può
// andare in un altro ordine
template <class SideA, class SideB>
static inline int cmpKeyCmp(const SideA& a, const Entry& x, const SideB& b, const Entry& y) {
    bool dx = cmpIsDir(x), dy = cmpIsDir(y);
    if (dx != dy) return dx ? -1 : 1;
    uint32_t n = std::min(x.keyLen, y.keyLen);
    int c = memcmp(a.keys.data() + x.keyOff, b.keys.data() + y.keyOff, n * sizeof(uint16_t));
    if (c) return c;
    return x.keyLen == y.keyLen ? 0 : (x.keyLen < y.keyLen ? -1 : 1);
}

// L'ordine per nome, quando la lista del riquadro è ordinata per un'altra colonna (circa 50 ms a 100.000
// voci: sul thread, e solo in questo caso)
static void cmpOrder(CmpSide& s) {
    s.order.resize(s.e.size());
    for (uint32_t i = 0; i < s.order.size(); i++) s.order[i] = i;
    std::sort(s.order.begin(), s.order.end(), [&](uint32_t a, uint32_t b) {
        int c = cmpKeyCmp(s, s.e[a], s, s.e[b]);
        return c ? c < 0 : a < b;
    });
}

// Uguale o diversa, per due voci con lo stesso nome (e la stessa natura: tutte e due cartelle o tutte e due
// file, lo garantisce cmpKeyCmp). Sull'elenco, senza disco: quello che solo il disco sa (una cartella con
// differenze dentro, due file della stessa dimensione che il contenuto deve distinguere) è "in calcolo", e lo
// dice poi cmpDeepRun
static inline uint8_t cmpStateOf(const Entry& x, const Entry& y, bool byContent) {
    if (cmpIsDir(x)) return CMP_BUSY;
    uint8_t v = cmpSameFile(x.size, x.mtime, y.size, y.mtime, byContent);
    return v == CMF_SAME ? CMP_SAME : v == CMF_READ ? CMP_BUSY : CMP_DIFF;
}

// L'unione: un passaggio sulle due liste per nome. Le voci senza una corrispondente restano "solo qui".
// Con la stessa chiave le voci dei due lati si abbinano per nome minuscolo, dentro il gruppo (quasi sempre
// una e una): l'ordine dentro il gruppo non conta. Oltre allo stato di ogni voce (sa, sb) consegna le righe
// unite (rows): una per nome, in ordine di chiave (cartelle prima), con le due voci o CMP_NOENT da dove manca
static void cmpMerge(const CmpSide& A_, const CmpSide& B_, std::vector<uint8_t>& sa, std::vector<uint8_t>& sb,
                     std::vector<CmpRow>& rows, bool byContent) {
    sa.assign(A_.e.size(), CMP_NONE);
    sb.assign(B_.e.size(), CMP_NONE);
    rows.clear();
    rows.reserve(std::max(A_.e.size(), B_.e.size()) + 16);
    size_t i = 0, j = 0, na = A_.order.size(), nb = B_.order.size();
    std::vector<uint32_t> pairOf, sortA, sortB; // per gruppo, riusati
    auto only = [&rows](uint32_t ia, uint32_t ib) { CmpRow r; r.a = ia; r.b = ib; r.stato = CMP_ONLY; rows.push_back(r); };
    while (i < na && j < nb) {
        const Entry& x = A_.e[A_.order[i]];
        const Entry& y = B_.e[B_.order[j]];
        int c = cmpKeyCmp(A_, x, B_, y);
        if (c < 0) { only(A_.order[i], CMP_NOENT); i++; continue; }
        if (c > 0) { only(CMP_NOENT, B_.order[j]); j++; continue; }
        size_t i2 = i + 1, j2 = j + 1;
        while (i2 < na && cmpKeyCmp(A_, A_.e[A_.order[i2]], B_, y) == 0) i2++;
        while (j2 < nb && cmpKeyCmp(A_, x, B_, B_.e[B_.order[j2]]) == 0) j2++;
        size_t ga = i2 - i, gb = j2 - j;
        if (ga == 1 && gb == 1) { // quasi sempre: niente vettori
            uint32_t ia = A_.order[i], ib = B_.order[j];
            if (wcscmp(A_.lower.data() + A_.e[ia].nameOff, B_.lower.data() + B_.e[ib].nameOff) == 0) {
                sa[ia] = sb[ib] = cmpStateOf(A_.e[ia], B_.e[ib], byContent);
                CmpRow r; r.a = ia; r.b = ib; r.stato = sa[ia]; rows.push_back(r);
            } else {
                only(ia, CMP_NOENT);
                only(CMP_NOENT, ib);
            }
            i = i2;
            j = j2;
            continue;
        }
        // pairOf[p]: la posizione nel gruppo di B (da j) della voce abbinata alla p-esima del gruppo di A, o CMP_NOENT
        pairOf.assign(ga, CMP_NOENT);
        auto lowA = [&](size_t p) { return A_.lower.data() + A_.e[A_.order[i + p]].nameOff; };
        auto lowB = [&](size_t q) { return B_.lower.data() + B_.e[B_.order[j + q]].nameOff; };
        if (ga <= 2 || gb <= 2 || ga * gb <= ui::CMP_PAIR_SCAN) { // un lato piccolo, o pochi confronti: la scansione costa meno di un ordinamento
            for (size_t p = 0; p < ga; p++)
                for (size_t q = 0; q < gb; q++) {
                    if (sb[B_.order[j + q]] != CMP_NONE) continue; // già abbinata (il segno provvisorio: lo stato vero lo dà l'emissione qui sotto)
                    if (wcscmp(lowA(p), lowB(q)) != 0) continue;
                    pairOf[p] = (uint32_t)q;
                    sb[B_.order[j + q]] = CMP_SAME;
                    break;
                }
        } else { // migliaia di nomi che differiscono solo per accenti o maiuscole: i due lati per nome minuscolo, e un passaggio
            sortA.resize(ga);
            sortB.resize(gb);
            for (size_t p = 0; p < ga; p++) sortA[p] = (uint32_t)p;
            for (size_t q = 0; q < gb; q++) sortB[q] = (uint32_t)q;
            // a parità di nome la posizione: il primo di A prende il primo di B, come la scansione
            std::sort(sortA.begin(), sortA.end(), [&](uint32_t a, uint32_t b) { int c = wcscmp(lowA(a), lowA(b)); return c ? c < 0 : a < b; });
            std::sort(sortB.begin(), sortB.end(), [&](uint32_t a, uint32_t b) { int c = wcscmp(lowB(a), lowB(b)); return c ? c < 0 : a < b; });
            for (size_t u = 0, v = 0; u < ga && v < gb;) {
                int c = wcscmp(lowA(sortA[u]), lowB(sortB[v]));
                if (c < 0) u++;
                else if (c > 0) v++;
                else { pairOf[sortA[u]] = sortB[v]; u++; v++; }
            }
        }
        for (size_t p = 0; p < ga; p++) {
            uint32_t ia = A_.order[i + p], pair = CMP_NOENT;
            if (pairOf[p] != CMP_NOENT) {
                pair = B_.order[j + pairOf[p]];
                sa[ia] = sb[pair] = cmpStateOf(A_.e[ia], B_.e[pair], byContent);
            }
            if (pair == CMP_NOENT) only(ia, CMP_NOENT);
            else { CmpRow r; r.a = ia; r.b = pair; r.stato = sa[ia]; rows.push_back(r); }
        }
        for (size_t q = j; q < j2; q++) // le voci del gruppo che nessuna dell'altro lato ha preso
            if (sb[B_.order[q]] == CMP_NONE) only(CMP_NOENT, B_.order[q]);
        i = i2;
        j = j2;
    }
    for (; i < na; i++) only(A_.order[i], CMP_NOENT);
    for (; j < nb; j++) only(CMP_NOENT, B_.order[j]);
    for (uint8_t& s : sa) if (s == CMP_NONE) s = CMP_ONLY;
    for (uint8_t& s : sb) if (s == CMP_NONE) s = CMP_ONLY;
}

// Quante righe sono cartelle: sono le prime, perché l'unione le mette prima (cmpRowsSort ordina le due fasce a parte)
static uint32_t cmpRowDirs(const std::vector<Entry>& ea, const std::vector<Entry>& eb, const std::vector<CmpRow>& rows) {
    uint32_t dirs = 0;
    for (uint32_t i = 0; i < (uint32_t)rows.size(); i++) {
        const CmpRow& w = rows[i];
        if (!cmpIsDir(w.a != CMP_NOENT ? ea[w.a] : eb[w.b])) break;
        dirs = i + 1;
    }
    return dirs;
}

#ifdef ZF_DEV
// L'ordine che cmpSnap ha copiato dal riquadro (PaneState::order, Nome crescente) è davvero per nome, e una
// permutazione delle voci: cmpMerge se ne fida senza guardare, e un riordino rimandato che lo lasciasse vecchio
// darebbe righe sbagliate senza dirlo. Un passaggio (O(n)), solo nelle build di prova
static bool cmpOrderOk(const CmpSide& s) {
    if (s.order.size() != s.e.size()) return false;
    std::vector<uint8_t> seen(s.e.size(), 0);
    for (size_t k = 0; k < s.order.size(); k++) {
        uint32_t x = s.order[k];
        if (x >= s.e.size() || seen[x]) return false;
        seen[x] = 1;
        if (k && cmpKeyCmp(s, s.e[s.order[k - 1]], s, s.e[x]) > 0) return false;
    }
    return true;
}
#endif

static void cmpRun(std::unique_ptr<CmpReq> r) {
    double t0 = nowMs();
    for (int s = 0; s < 2; s++) {
        if (!r->s[s].ordered) cmpOrder(r->s[s]);
#ifdef ZF_DEV
        else if (!cmpOrderOk(r->s[s])) { // lo dice il registro, e il risultato resta giusto
            hitchLog("confronto: ordine del riquadro non per nome", (unsigned)s, 0);
            cmpOrder(r->s[s]);
        }
#endif
    }
    CmpRes* res = new CmpRes();
    res->gen = r->gen;
    res->id[0] = r->s[0].id;
    res->id[1] = r->s[1].id;
    cmpMerge(r->s[0], r->s[1], res->st[0], res->st[1], res->rows, r->byContent);
    for (int s = 0; s < 2; s++) res->len[s] = (uint32_t)r->s[s].e.size();
    res->dirs = cmpRowDirs(r->s[0].e, r->s[1].e, res->rows);
    res->ms = nowMs() - t0;
    workPost<WM_APP_COMPARE>(r->hwnd, res);
}

// --- chiedere il calcolo e ricevere il risultato, sul thread UI -------------------------------------------

// La copia di ciò che serve della lista del riquadro k; false se non c'è ancora una cartella da confrontare
// (legge, o è Questo PC): quando arriva, onListing chiede il calcolo
static bool cmpSnap(int k, CmpSide& out) {
    const PaneState& s = paneSt(k);
    const Listing* l = s.cur;
    if (!l || s.loading || l->isDrives) return false;
    out.id = l->id;
    out.e = l->e;
    out.keys = l->keys;
    out.lower = l->lower;
    // Dopo una rinomina la voce ha il nome nuovo ma sta ancora al suo vecchio posto: l'ordine lo rifà il thread
    out.ordered = s.sortCol == COL_NAME && !s.sortDesc && s.order.size() == l->e.size() && l->renamed == UINT32_MAX;
    if (out.ordered) out.order = s.order;
    return true;
}

// L'avanzamento e gli anelli del lavoro lungo non valgono più
static void cmpProgressDrop() {
    A.pair.cmpDeepFrom = 0;
    A.pair.cmpDeepPairs = 0;
    A.pair.cmpRings.clear();
    A.pair.cmpVisit.reset();
    A.pair.cmpTickShown = false;
    A.dirty = true;
}

// Una generazione nuova per il confronto: quella dell'ultima richiesta, che il risultato deve avere per valere, e
// quella che il thread del lavoro lungo legge (cmpLatest) per smettere appena un'altra la supera
static uint64_t cmpGenNew() {
    uint64_t g = workGen();
    cmpProgressDrop(); // i numeri e gli anelli erano del lavoro di prima
    A.pair.cmpGen = g;
    if (!A.pair.cmpLatest) A.pair.cmpLatest = std::shared_ptr<volatile LONG64>(new volatile LONG64(0));
    InterlockedExchange64(A.pair.cmpLatest.get(), (LONG64)g);
    return g;
}

// Le righe unite non valgono più (le liste sono cambiate): si liberano
static void cmpRowsDrop() {
    cmpProgressDrop();
    A.pair.cmpBusy = 0;
    std::vector<CmpRow>().swap(A.pair.cmpRows);
    A.pair.cmpLen[0] = A.pair.cmpLen[1] = 0;
    A.pair.cmpId[0] = A.pair.cmpId[1] = 0;
    A.pair.cmpDirs = 0;
    A.pair.cmpViewMs = A.pair.cmpCarryMs = 0; // F12 non mostra il tempo di una vista che non c'è più
    A.pair.cmpDeepFiles = A.pair.cmpDeepDirs = 0;
    A.pair.cmpDeepBytes = A.pair.cmpDeepEntries = 0;
    A.pair.cmpDeepMs = A.pair.cmpDeepPrepMs = 0;
}

// Uno dei due riquadri collegati (gli id restano anche se il collegamento si è sciolto)
static inline bool cmpPaired(uint32_t paneId) { return paneId == A.pair.pane[0] || paneId == A.pair.pane[1]; }

// Una richiesta nuova al thread, con le liste di adesso dei due riquadri collegati: la più recente vale,
// le altre, quando arrivano, si scartano (cmpGen)
static void cmpStart() {
    if (g_inPane || !A.pair.on || !A.pair.compare) return;
    int k[2] = { paneIndex(A.pair.pane[0]), paneIndex(A.pair.pane[1]) };
    if (k[0] < 0 || k[1] < 0) return;
    double t0 = nowMs();
    std::unique_ptr<CmpReq> r(new CmpReq());
    for (int s = 0; s < 2; s++) if (!cmpSnap(k[s], r->s[s])) { // uno dei due legge ancora, o non è una cartella: il suo arrivo riparte
        // Lo stato di prima non descrive più nessuna coppia di cartelle (uno è andato in Questo PC, o ha un
        // errore): si toglie dai due lati, con la sua tinta, e un risultato in volo non vale più
        cmpGenNew();
        A.pair.cmpN = 0; // F12 dice "in attesa delle due cartelle", non i numeri di prima
        bool any = A.pair.cmpId[0] || A.pair.cmpId[1];
        for (int q = 0; q < 2; q++) {
            Listing* l = paneSt(k[q]).cur;
            if (l && !l->cmp.empty()) { std::vector<uint8_t>().swap(l->cmp); any = true; }
        }
        if (any) { // anche le righe unite: le viste tornano normali, senza righe vuote, finché non c'è un risultato nuovo
            cmpRowsDrop();
            for (int q = 0; q < 2; q++) { PaneOn on(k[q]); refilterQuiet(); }
            A.dirty = true;
        }
        return;
    }
    r->hwnd = A.hwnd;
    r->gen = cmpGenNew();
    r->byContent = A.cmpByContent;
    A.pair.cmpN = (uint32_t)(r->s[0].e.size() + r->s[1].e.size());
    A.pair.cmpSnapMs = nowMs() - t0;
    if (A.pair.cmpSnapMs > ui::LOG_MSG) hitchLog("confronto: copia delle liste lenta", A.pair.cmpN, A.pair.cmpSnapMs);
    if (!workStart<cmpRun>(r)) workStartFailed(L"Impossibile confrontare le cartelle");
}

// Una cartella nuova o riletta è arrivata nel riquadro di App (onListing, dopo l'avvio dell'altro lato del
// collegamento: se lo segue, sta già "leggendo" e il confronto parte quando arriva anche lui)
static void cmpListingArrived() {
    if (cmpHere()) cmpStart();
}

// Una navigazione parte nel riquadro di App (navigate): il lavoro lungo di prima smette adesso, non quando la
// cartella nuova arriva. Se la lettura è lenta (rete) fino ad allora leggerebbe ancora, con fino a 32 thread sulla
// stessa rete dell'elenco che si aspetta. Le righe restano com'erano, anche «in calcolo»: se la cartella nuova non si
// apre, o la lettura finisce con un errore, onListing chiede comunque un confronto nuovo (cmpListingArrived), che le
// ricalcola; con la cartella nuova ne parte uno in ogni caso. cmpGen resta: gli esiti già consegnati valgono
static void cmpNavStarted() {
    if (!cmpHere() || !A.pair.cmpLatest) return;
    InterlockedExchange64(A.pair.cmpLatest.get(), (LONG64)workGen());
}

// --- la vista allineata: le righe unite, ordinate, filtrate e raggruppate per la coppia ---------------------------
//
// Col confronto acceso la vista di un riquadro (TableState::view) resta fatta di sole voci vere, ma sono quelle
// delle righe unite visibili, nell'ordine delle righe, e la mappa dei posti (TableState::slot, core/table.h)
// dice dove sta ognuna: un posto senza voce è una riga vuota. Ordine, gruppi e filtri sono della coppia, non di
// un riquadro (DESIGN §7, "Righe allineate"): ogni riga ha un valore solo per colonna, preso dai due lati, e il
// cambio del riquadro attivo non sposta niente. Il riquadro dove l'utente agisce li dà all'altro (cmpMirror).

// Le righe unite come righe della tabella del motore (core/table.h): filtro per testo e per colonna, valori,
// gruppi e, in cmpRowsSort, l'ordine. Il valore di una riga in una colonna è uno solo: se la voce c'è da un lato
// solo, la sua; da tutti e due, per Data modifica e Data creazione la più recente, per Dimensione la più grande,
// per Attributi l'unione, per le altre (Tipo, Destinazione) quella di sinistra
struct CmpRows {
    const CmpRow* r;
    uint32_t n;
    FileRows fr[2];         // le voci dei due lati (0 primo riquadro, 1 secondo), con il ColCtx delle colonne filtrate e raggruppate
    CmpRows(const std::vector<CmpRow>& rows, const Listing* l0, const Listing* l1, uint32_t cols)
        : r(rows.data()), n((uint32_t)rows.size()), fr{ FileRows(l0, cols), FileRows(l1, cols) } {}
    uint32_t ent(uint32_t row, int side) const { return side ? r[row].b : r[row].a; }
    uint32_t count() const { return n; }
    // Il nome di qualunque dei due lati
    bool textHas(uint32_t row, const wchar_t* lower) const {
        uint32_t a = r[row].a, b = r[row].b;
        return (a != CMP_NOENT && fr[0].textHas(a, lower)) || (b != CMP_NOENT && fr[1].textHas(b, lower));
    }
    // Il lato che dà il valore della riga per le colonne che scelgono una voce: l'unico che c'è, o per le date la
    // più recente (a pari data, la sinistra), o la sinistra
    int pick(int col, uint32_t row) const {
        const uint32_t a = r[row].a, b = r[row].b;
        if (a == CMP_NOENT) return 1;
        if (b == CMP_NOENT) return 0;
        if (col == COL_DATE) return fr[1].E[b].mtime > fr[0].E[a].mtime ? 1 : 0;
        if (col == COL_CTIME) return fr[1].E[b].ctime > fr[0].E[a].ctime ? 1 : 0;
        return 0;
    }
    // Lo Stato è della riga (uguale nei due lati); «solo qui» si divide per il lato dove sta la voce (a sinistra:
    // chiave CMP_ONLY, a destra: CMP_GROUP_ONLY_2). Dimensione: la chiave più alta (le fasce crescono, «cartella senza
    // totale» è la più bassa). Attributi: gli attributi dei due lati insieme
    TableBucket bucket(int col, uint32_t row) const {
        if (col == COL_STATE) {
            if (r[row].stato != CMP_ONLY) return { cmpGroupOf(r[row].stato), nullptr };
            return { r[row].a != CMP_NOENT ? (uint8_t)CMP_ONLY : CMP_GROUP_ONLY_2, nullptr }; // il lato 0 è quello di sinistra
        }
        const uint32_t a = r[row].a, b = r[row].b;
        if (col == COL_SIZE && a != CMP_NOENT && b != CMP_NOENT) {
            TableBucket x = fr[0].bucket(col, a), y = fr[1].bucket(col, b);
            return y.key > x.key ? y : x;
        }
        if (col == COL_ATTR && a != CMP_NOENT && b != CMP_NOENT) {
            const uint32_t x = fr[0].bucket(col, a).key, y = fr[1].bucket(col, b).key;
            const uint32_t m = (x == AK_NONE ? 0 : x) | (y == AK_NONE ? 0 : y);
            return { m ? m : AK_NONE, nullptr };
        }
        const int s = pick(col, row);
        return fr[s].bucket(col, s ? b : a);
    }
    std::wstring label(int col, const TableValue& v) const { return fr[0].label(col, v); }
    bool valueBefore(int col, const TableValue& a, const TableValue& b) const { return fr[0].valueBefore(col, a, b); }
    bool valueDesc(int col) const { return fr[0].valueDesc(col); }
    bool flags(int col) const { return fr[0].flags(col); }
    bool groupable(int col) const { return col == COL_STATE || fr[0].groupable(col); }
};

// Il lato che comanda lo scorrimento: il riquadro attivo se è uno dei due, altrimenti l'ultimo che lo è stato.
// Lo scorrimento (cmpScrollLead) e da quale riquadro si rifà la vista (cmpViewApply): ordine, gruppi e filtri non
// dipendono dal riquadro attivo
static int cmpLead() {
    int s = pairSideOf(paneActiveId());
    if (s >= 0) A.pair.lead = s;
    return A.pair.lead;
}

// Le righe valgono per le liste che i due riquadri mostrano adesso?
static bool cmpRowsValid(int ka, int kb) {
    if (ka < 0 || kb < 0) return false;
    const Listing* l[2] = { paneSt(ka).cur, paneSt(kb).cur };
    for (int s = 0; s < 2; s++) {
        if (!l[s] || !A.pair.cmpId[s] || l[s]->id != A.pair.cmpId[s]) return false;
        if (A.pair.cmpLen[s] != l[s]->e.size()) return false;
    }
    return true;
}

// Lo stesso per i due riquadri collegati di questa finestra
static bool cmpRowsValidHere() {
    return cmpRowsValid(paneIndex(A.pair.pane[0]), paneIndex(A.pair.pane[1]));
}

// La vista nuova di un riquadro, calcolata sulle righe: le sue voci, i posti, i gruppi
struct CmpSideView {
    std::vector<uint32_t> view, slot;
    std::vector<Group> groups;
};

// L'altro riquadro prende la sua vista: come refilterQuiet, il cursore e la selezione restano sulle stesse voci
static void cmpSideApply(int k, CmpSideView& v, uint32_t slots) {
    PaneOn on(k);
    // Una lista appena riletta (listReload: A.cur è già la nuova) ha ancora la selezione della vecchia, con un'altra
    // misura, finché remapByName non la rifà: con la vista nuova (indici della lista nuova) non si può toccare. Cursore e
    // selezione li sistema listReload
    const bool reloading = A.cur && A.selFlags.size() != A.cur->e.size();
    bool hadSel = !reloading && selCount(nullptr) > 0;
    uint32_t selEntry = !reloading && A.sel >= 0 && A.sel < (int)A.view.size() ? A.view[A.sel] : UINT32_MAX;
    A.view.swap(v.view);
    A.slot.swap(v.slot);
    A.slots = slots;
    A.groups.swap(v.groups);
    groupsPlace();
    if (reloading) A.sel = std::max(0, std::min(A.sel, (int)A.view.size() - 1));
    else viewKeepSel(hadSel, selEntry);
    A.counts.dirty = true;
}

// L'ordine delle righe unite per la colonna col (rows è già per nome, cartelle prima: Nome è quell'ordine, o il suo
// rovescio dentro cartelle e file). Cartelle sempre prima; poi il valore della riga (CmpRows): per Data modifica,
// Data creazione e Dimensione il più recente o il più grande dei due lati, per Attributi l'unione, per Tipo e
// Destinazione quello di sinistra (di destra se a sinistra manca la voce); a parità il nome, e per Destinazione
// le righe senza destinazione in fondo, in tutti e due i versi. Come FileRows::less, ma sulle righe: nessuna
// delle due liste ha un ordine che valga per l'altra. Con desc anche il nome si rovescia (come less)
static void cmpRowsSort(const CmpRows& src, int col, bool desc, uint32_t dirs, std::vector<uint32_t>& out) {
    const uint32_t R = src.n;
    // Attributi: il rango di ogni insieme di lettere, come le legge la colonna ("A" prima di "HA", senza prima di tutto)
    uint32_t attrRank[1u << kAttrN] = {};
    if (col == COL_ATTR) {
        std::vector<std::pair<std::wstring, uint32_t>> txt;
        for (uint32_t m = 0; m < (1u << kAttrN); m++) {
            wchar_t b[8];
            uint32_t attr = 0;
            for (int i = 0; i < kAttrN; i++) if (m >> i & 1) attr |= kAttrBits[i];
            attrText(attr, b);
            txt.push_back({ b, m });
        }
        std::sort(txt.begin(), txt.end());
        for (uint32_t k = 0; k < (uint32_t)txt.size(); k++) attrRank[txt[k].second] = k;
    }
    // La chiave di ogni riga: un numero, o un testo (Tipo: l'estensione; Destinazione: dove va, nullptr senza)
    std::vector<uint64_t> num;
    std::vector<const wchar_t*> txt;
    std::vector<const std::wstring*> link[2]; // Destinazione: per voce di ogni lato
    if (col == COL_DATE || col == COL_CTIME || col == COL_SIZE || col == COL_ATTR) {
        num.resize(R);
        for (uint32_t i = 0; i < R; i++) {
            uint64_t v = 0;
            uint32_t m = 0;
            for (int s = 0; s < 2; s++) {
                const uint32_t e = src.ent(i, s);
                if (e == CMP_NOENT) continue;
                const Entry& x = src.fr[s].E[e];
                if (col == COL_DATE) v = std::max<uint64_t>(v, x.mtime);
                else if (col == COL_CTIME) v = std::max<uint64_t>(v, x.ctime);
                else if (col == COL_SIZE) v = std::max<uint64_t>(v, x.size);
                else for (int k = 0; k < kAttrN; k++) if (x.attr & kAttrBits[k]) m |= 1u << k;
            }
            num[i] = col == COL_ATTR ? attrRank[m] : v;
        }
    } else if (col == COL_TYPE || col == COL_LINK) {
        txt.assign(R, nullptr);
        if (col == COL_LINK)
            for (int s = 0; s < 2; s++) {
                const Listing* l = src.fr[s].l;
                link[s].assign(l ? l->e.size() : 0, nullptr);
                if (l) for (size_t k = 0; k < l->lnk.size(); k++) if (!l->lnkTo[k].path.empty()) link[s][l->lnk[k]] = &l->lnkTo[k].path;
            }
        for (uint32_t i = 0; i < R; i++) {
            const int s = src.ent(i, 0) != CMP_NOENT ? 0 : 1;
            const uint32_t e = src.ent(i, s);
            const Entry& x = src.fr[s].E[e];
            if (col == COL_TYPE) txt[i] = x.extOff && !cmpIsDir(x) ? src.fr[s].l->lowerName(x) + x.extOff : L"";
            else if (link[s][e]) txt[i] = link[s][e]->c_str();
        }
    }
    auto seg = [&](uint32_t from, uint32_t to) {
        const size_t base = out.size();
        for (uint32_t i = from; i < to; i++) out.push_back(i);
        auto first = out.begin() + (std::ptrdiff_t)base;
        if (col == COL_NAME) {
            if (desc) std::reverse(first, out.end());
        } else if (!num.empty()) {
            std::sort(first, out.end(), [&](uint32_t a, uint32_t b) {
                int c = num[a] < num[b] ? -1 : (num[a] > num[b] ? 1 : 0);
                if (!c) c = a < b ? -1 : (a > b ? 1 : 0); // a parità di tutto 0: un ordine debole stretto anche con desc
                return desc ? c > 0 : c < 0;
            });
        } else if (!txt.empty()) {
            std::sort(first, out.end(), [&](uint32_t a, uint32_t b) {
                const wchar_t *p = txt[a], *q = txt[b];
                if (col == COL_LINK && !p != !q) return p != nullptr;
                int c = p && q ? (col == COL_LINK ? _wcsicmp(p, q) : wcscmp(p, q)) : 0;
                if (!c) c = a < b ? -1 : (a > b ? 1 : 0); // a parità di tutto 0: un ordine debole stretto anche con desc
                return desc ? c > 0 : c < 0;
            });
        }
    };
    seg(0, dirs);
    seg(dirs, R);
}

// Ordine, filtro e gruppi delle righe unite per lo stato st della coppia (src: le voci dei due lati e le righe;
// dirs: quante righe sono cartelle), e da lì le viste dei due riquadri e i loro posti (slots: 0 per un lato senza
// righe vuote, che non ha bisogno della mappa). Non tocca lo stato dell'app: la prova
// (prove\confronto-stato-prova.cpp) la chiama da sola. Che le righe siano di queste liste lo controlla chi chiama
// (cmpRowsValid): qui false solo se l'ordine non ha dato una posizione per riga
static bool cmpSidesBuild(const CmpRows& src, const TableState& st, uint32_t dirs,
                          CmpSideView sv[2], uint32_t slots[2], double* filterMs, double* groupMs = nullptr) {
    const CmpRow* rows = src.r;
    const uint32_t R = src.n;
    // 1. L'ordine delle righe. Per Stato (la riga ha lo stato anche dove una voce non c'è): cartelle prima, poi
    // differenze, solo qui, non verificate, uguali; dentro, per nome. Per le altre colonne cmpRowsSort
    TableState rs;
    rs.order.reserve(R);
    if (st.sortCol == COL_STATE) {
        auto seg = [&](uint32_t from, uint32_t to) {
            size_t base = rs.order.size();
            for (int rank = 1; rank <= CMP_RANKS; rank++)
                for (uint32_t i = from; i < to; i++) if (cmpRank(rows[i].stato) == rank) rs.order.push_back(i);
            if (st.sortDesc) std::reverse(rs.order.begin() + (std::ptrdiff_t)base, rs.order.end());
        };
        seg(0, dirs);
        seg(dirs, R);
    } else {
        cmpRowsSort(src, st.sortCol, st.sortDesc, dirs, rs.order);
    }
    if (rs.order.size() != R) return false;
    // 2. Filtro e gruppi sulle righe; i gruppi chiusi si tolgono dopo (qui contano le righe di tutto il gruppo)
    rs.filter = st.filter;
    rs.colFilter = st.colFilter;
    rs.groupCol = st.groupCol;
    rs.sortCol = st.sortCol;
    rs.sortDesc = st.sortDesc;
    double t1 = nowMs();
    tableFilterInto(src, rs, rs.view, -1);
    double t2 = nowMs();
    if (filterMs) *filterMs = t2 - t1; // solo il filtro: F12 «filtro» dice quello che dice
    tableGroupsBuild(src, rs);
    if (groupMs) *groupMs = rs.groups.empty() ? 0 : nowMs() - t2;
    // 3. Le due viste: ognuna le sue voci, nell'ordine delle righe, con il posto di ognuna; le righe senza voce sono
    // posti vuoti. Un gruppo è uno solo per la coppia: i due lati ne hanno l'intestazione alla stessa altezza
    uint32_t pos = 0;
    if (rs.groups.empty()) {
        for (uint32_t row : rs.view) {
            for (int s = 0; s < 2; s++)
                if (uint32_t e = src.ent(row, s); e != CMP_NOENT) { sv[s].view.push_back(e); sv[s].slot.push_back(pos); }
            pos++;
        }
    } else {
        for (const Group& g : rs.groups) {
            bool closed = false;
            for (const TableValue& v : st.groupClosed) if (tableValueSame(v, g.v)) { closed = true; break; }
            Group out[2];
            int cnt[2] = { 0, 0 };
            for (int s = 0; s < 2; s++) {
                out[s].v = g.v;
                out[s].closed = closed;
                out[s].first = (int)sv[s].view.size();
                out[s].slot0 = pos;
            }
            for (int i = g.first; i < g.first + g.total; i++) {
                uint32_t row = rs.view[(size_t)i];
                for (int s = 0; s < 2; s++)
                    if (uint32_t e = src.ent(row, s); e != CMP_NOENT) {
                        cnt[s]++;
                        if (!closed) { sv[s].view.push_back(e); sv[s].slot.push_back(pos); }
                    }
                if (!closed) pos++;
            }
            for (int s = 0; s < 2; s++) {
                out[s].total = cnt[s];
                out[s].n = closed ? 0 : cnt[s];
                out[s].slots = closed ? 0 : (uint32_t)g.total;
                sv[s].groups.push_back(out[s]);
            }
        }
    }
    // Un lato senza righe vuote non ha bisogno della mappa: la geometria è quella veloce di sempre
    for (int s = 0; s < 2; s++) {
        if (sv[s].view.size() != pos) continue;
        sv[s].slot.clear();
        for (Group& g : sv[s].groups) g.slot0 = g.slots = 0;
    }
    // Una lista senza nessuna voce (una cartella vuota di fronte a una piena) ha la mappa vuota ma i posti sì
    for (int s = 0; s < 2; s++) slots[s] = sv[s].view.size() == pos ? 0u : pos;
    return true;
}

// Il riquadro di App dà all'altro dei due ordine, filtro per testo, filtri di colonna, gruppi e gruppi chiusi: sono della
// coppia, e dove l'utente agisce sta la verità (DESIGN §7, "Righe allineate"). Un ordine diverso vuol dire anche
// l'ordine delle voci della lista dell'altro (PaneState::order), che il thread del confronto e chi esce dal confronto
// leggono: si rifà qui, senza vista (la fa cmpViewBuild). L'altro riquadro non è mai quello di App: paneSt dà il suo
// stato, non A
static void cmpMirror(int ko) {
    PaneState& o = paneSt(ko);
    if (o.filter != A.filter) o.filter = A.filter;
    o.colFilter = A.colFilter;
    o.groupCol = A.groupCol;
    o.groupClosed = A.groupClosed;
    if (o.sortCol == A.sortCol && o.sortDesc == A.sortDesc) return;
    o.sortCol = A.sortCol;
    o.sortDesc = A.sortDesc;
    if (!o.cur || o.order.size() != o.cur->e.size()) return; // una lista che si sta rileggendo: la lettura nuova arriva già ordinata così
    if (o.sortCol == COL_SIZE) dirSizeFill(o.cur); // le cartelle col totale già contato
    sortListing(o.cur, o.order, o.sortCol, o.sortDesc);
}

// Chiamata da applyFilter (app.cpp) di un riquadro in confronto: rifà ordine, filtro e gruppi delle righe unite
// come li ha questo riquadro, li dà all'altro e rifà la vista dei due. false se le righe non valgono per le liste
// di adesso (una è appena stata riletta: il risultato nuovo arriva da solo): allora la vista è quella di sempre
static bool cmpViewBuild() {
    if (!cmpHere()) return false;
    const int me = pairSideOf(pairHereId()), other = 1 - me;
    const int ko = paneIndex(A.pair.pane[other]);
    if (!cmpRowsValidHere()) return false;
    // Da qui App è il riquadro dove si agisce (o che ha ricevuto le righe): ordine, filtri e gruppi sono i suoi, e l'altro li prende
    double t0 = nowMs();
    cmpMirror(ko);
    const Listing* lists[2];
    lists[me] = A.cur;
    lists[other] = paneSt(ko).cur;
    CmpRows src(A.pair.cmpRows, lists[0], lists[1], viewCtxCols());
    CmpSideView sv[2];
    uint32_t slots[2];
    double filterMs = 0, groupMs = 0;
    if (!cmpSidesBuild(src, A, A.pair.cmpDirs, sv, slots, &filterMs, &groupMs)) {
        // Le righe non sono di queste liste (una è cambiata senza che ce ne accorgessimo): si buttano, anche l'altro
        // riquadro torna alla vista normale (senza righe cadute resterebbe con la vista di prima) e se ne chiedono di nuove
        cmpRowsDrop();
        { PaneOn on(ko); refilterQuiet(); }
        cmpStart();
        return false;
    }
    A.view.swap(sv[me].view);
    A.slot.swap(sv[me].slot);
    A.slots = slots[me];
    A.groups.swap(sv[me].groups);
    groupsPlace();
    cmpSideApply(ko, sv[other], slots[other]);
    double t2 = nowMs();
    A.filterMs = filterMs;
    A.groupMs = groupMs; // 0 senza gruppi: come nella vista normale, F12 non ha la riga
    A.pair.cmpViewMs = t2 - t0; // tutto: ordine, filtro, gruppi e le due viste
    if (A.pair.cmpViewMs > ui::LOG_MSG) hitchLog("confronto: vista allineata lenta", (uint32_t)A.pair.cmpRows.size(), A.pair.cmpViewMs);
    return true;
}

// Le righe sono arrivate: la vista dei due si rifà, dal riquadro attivo (o dall'ultimo dei due che lo era: ordine,
// filtri e gruppi sono uguali nei due). Fuori da ogni scambio di riquadri (da un messaggio o da un comando)
static void cmpViewApply() {
    int k = paneIndex(A.pair.pane[cmpLead()]);
    if (k < 0) return;
    PaneOn on(k);
    refilterQuiet();
    A.dirty = true;
}

// L'ordine, i gruppi o un filtro della coppia guardano lo Stato? Solo allora un cambio di stato (cmpDeepRun)
// sposta le righe
static bool cmpViewUsesState() {
    int k = paneIndex(A.pair.pane[cmpLead()]);
    if (k < 0) return false;
    const ListPane& s = paneSt(k);
    return s.sortCol == COL_STATE || s.groupCol == COL_STATE || s.colFilter.on(COL_STATE);
}

// Il riquadro attivo è un altro (paneActivate): se è uno dei due, lo scorrimento è ora il suo. Le righe non si
// spostano: ordine, gruppi e filtri sono della coppia (DESIGN §7, "Righe allineate")
static void cmpLeadChanged() {
    if (!A.pair.on || !A.pair.compare || g_inPane || g_paneOther) return;
    int s = pairSideOf(paneActiveId());
    if (s < 0 || s == A.pair.lead) return;
    A.pair.lead = s;
}

// --- scorrimento comune e cursore (DESIGN §7, "Righe allineate") ----------------------------------------------
//
// Con le righe allineate un posto è alla stessa altezza nei due riquadri: lo scorrimento è uno, quello del riquadro
// che comanda (il riquadro attivo, o l'ultimo dei due che lo era), e l'altro lo prende a ogni frame. Chi scorre da
// solo un riquadro che non comanda (rotellina, trascinamento di file) passa da scrollBy (app.cpp), che cambia quello
// di chi comanda; tutti gli altri gesti (barra, tastiera, rettangolo, ensureVisible) agiscono nel riquadro attivo,
// che di solito è quello che comanda (con 3 o più riquadri può non esserlo). Un posto solo per la regola: qui.

// Lo stato del riquadro che comanda lo scorrimento, se il riquadro di App è l'altro dei due e le righe valgono (le due viste sono
// allineate, e hanno la stessa lunghezza dei contenuti); altrimenti nullptr: lo scorrimento di App è suo
static PaneState* cmpScrollLead() {
    if (!cmpHere()) return nullptr;
    const int lead = cmpLead();
    if (pairSideOf(pairHereId()) == lead) return nullptr;
    const int ka = paneIndex(A.pair.pane[0]), kb = paneIndex(A.pair.pane[1]);
    if (!cmpRowsValid(ka, kb)) return nullptr;
    return &paneSt(lead ? kb : ka);
}

// Il riquadro di App prende lo scorrimento di chi comanda (true se lo ha preso: niente animazione sua)
static bool cmpScrollFollow() {
    const PaneState* s = cmpScrollLead();
    if (!s) return false;
    A.scrollY = s->scrollY;
    A.scrollTarget = s->scrollTarget;
    clampScroll();
    // L'altezza della lista può non essere la stessa nei due riquadri (l'anteprima in basso in uno solo): chi segue si
    // ferma al suo scorrimento massimo e in fondo le righe possono non essere di fronte, ma nessuna riga di chi comanda
    // diventa irraggiungibile
    return true;
}

// Il menu del filtro di una colonna col confronto: i conteggi sono delle righe unite (ogni riga un valore, preso dai
// due lati: CmpRows), non delle voci del riquadro. true se il menu è aperto (confronto acceso e righe valide)
static bool cmpMenuFilter(int c, float x, double t0) {
    if (!cmpHere()) return false;
    const int me = pairSideOf(pairHereId());
    if (!cmpRowsValidHere()) return false;
    const Listing* lists[2];
    lists[me] = A.cur;
    lists[1 - me] = paneSt(paneIndex(A.pair.pane[1 - me])).cur;
    CmpRows rows(A.pair.cmpRows, lists[0], lists[1], A.colFilter.cols(c) | 1u << c);
    TableState rs; // il motore conta le righe di st.order: qui sono le righe unite, non le voci di App
    rs.order.reserve(A.pair.cmpRows.size());
    for (uint32_t i = 0; i < (uint32_t)A.pair.cmpRows.size(); i++) rs.order.push_back(i);
    rs.filter = A.filter;
    rs.colFilter = A.colFilter;
    tableMenuFilter(kCols, rs, A, rows, MENU_FILTER, M_COLFILTER, c, x, A.listTop, t0);
    return true;
}

#ifdef ZF_DEV
// Per prove\confronto-prova.py `rilettura`: un fotogramma disegnato con il confronto acceso e le righe non valide (non
// sono delle liste che i due riquadri mostrano) è, per un attimo, la vista normale in uno e quella allineata
// nell'altro; una foto non lo prende (dura un fotogramma), il registro sì. Lo stesso lo scrive anche un fotogramma
// legittimo (avvio della finestra, cartella cambiata): la prova guarda solo che non ne arrivino durante le riletture. Solo nella
// build di prova
static void cmpFrameCheck() {
    if (cmpHere() && !cmpRowsValidHere())
        hitchLogCount("confronto: fotogramma senza righe", (unsigned)pairSideOf(pairHereId()), 0); // il testo lo cerca la prova
}
#endif

// Il riquadro attivo era from, ed è uno dei due: il suo cursore va alla voce dello stesso posto di quello che aveva
// l'altro, o se lì manca (riga vuota) alla voce più vicina, la successiva se a pari distanza (DESIGN §7, "Righe allineate").
// L'ordine è uno per i due lati: i posti dell'altro sono gli stessi di questo (cmpLeadChanged non rifà la vista). La
// selezione resta com'è: si sposta solo il cursore
static void cmpCursorFollow(int from) {
    if (!cmpHere() || from < 0 || from >= (int)A.panes.size() || from == A.pane || A.view.empty()) return;
    if (pairSideOf(A.panes[(size_t)from].id) != 1 - pairSideOf(pairHereId())) return;
    if (!cmpRowsValidHere()) return;
    const PaneState& o = paneSt(from);
    if (o.sel < 0 || o.sel >= (int)o.view.size()) return;
    const int slot = tableSlotted(o, lines()) ? (int)o.slot[(size_t)o.sel] : o.sel; // senza la mappa il posto è l'indice
    const int vi = tableSlotNearest(A, lines(), slot); // A.view non è vuota
    // Il cursore si è spostato: Maiusc+freccia parte da qui, non dalla voce lasciata. Fermo, l'ancora (e un intervallo
    // selezionato con Maiusc) resta. Col mouse resta dov'era: il primo clic su un riquadro non attivo fa solo da
    // attivazione (input.cpp, WM_LBUTTONDOWN) e non tocca la selezione, quindi nemmeno l'ancora; Maiusc+clic
    // estende dall'ultima voce cliccata (deciso il 20/12/2026, DESIGN §7, "Riquadro attivo")
    if (vi != A.sel && !g_activateByMouse) A.anchor = (int)A.view[(size_t)vi];
    A.sel = vi;
    A.cursorMoved = A.cursorMoved || o.cursorMoved; // il cursore dell'altro, mosso, lo è anche qui
    ensureVisible();
    A.dirty = true;
}

// Le destinazioni arrivate (resort, o una rilettura), le prime righe unite o la fine del primo calcolo lungo hanno
// rifatto anche la vista dell'altro lato: lì il cursore mai mosso segue la stessa regola (cursorToView, app.cpp)
static void cmpOtherCursorToView() {
    if (!cmpHere() || !cmpRowsValidHere()) return;
    PaneOn on(paneIndex(A.pair.pane[1 - pairSideOf(pairHereId())]));
    cursorToView();
}

// Il primo arrivo delle righe di due liste mette righe vuote tra le voci, e la fine del primo calcolo lungo sposta
// quelle decise (gruppi o filtro per Stato): la voce selezionata può finire fuori vista. Il cursore mai mosso
// va alla prima voce in vista nei due lati, come all'arrivo delle destinazioni (cursorToView: solo per Destinazione).
// Una volta ciascuno (Listing::cmpPlaced e cmpDone): un riconfronto non sposta niente
static void cmpRowsCursorToView() {
    const int k = paneIndex(A.pair.pane[cmpLead()]);
    if (k < 0) return;
    PaneOn on(k);
    cursorToViewNow();
}

// Quanto lontano si cerca: le voci tolte di fila tra le due letture che cmpCarryMatch salta (oltre, cerca per
// nome), e le righe con la stessa chiave tra cui cmpCarryNew cerca la compagna di una voce nuova
static constexpr size_t kCarryAhead = 32;

// Le voci nuove di una rilettura (fresh, della lista l del lato s) nelle righe portate (rows, per nome): ognuna al
// suo posto per nome e, se di là c'è una riga di una sola voce con lo stesso nome (un file tolto e rimesso, uno
// copiato dall'altro lato), nella stessa riga, con lo stato che darà cmpMerge. La vista di prima del risultato è
// così già quella di dopo: la voce tornata non compare per un istante in fondo, dove il cursore messo su di lei
// (Annulla, Nuova cartella) porterebbe lo scorrimento, che resterebbe lì. Due casi aspettano il risultato: a
// chiave uguale (foto1 e foto01) la voce nuova, con o senza compagna, può cambiare riga, perché cmpMerge segue
// l'ordine di sinistra; oltre kCarryAhead righe con la stessa chiave la compagna non si cerca. Chi resta senza
// compagna non prende uno stato nella lista (Listing::cmp): che di là non c'è lo dice il risultato, e Copia →
// intanto non la copia
static void cmpCarryNew(std::vector<CmpRow>& rows, Listing* l, int s, Listing* other, std::vector<uint32_t>& fresh) {
    std::sort(fresh.begin(), fresh.end(), [&](uint32_t a, uint32_t b) {
        int c = cmpKeyCmp(*l, l->e[a], *l, l->e[b]);
        return c ? c < 0 : a < b;
    });
    // La riga w contro la voce x di l: <0 la riga viene prima
    auto rowCmp = [&](const CmpRow& w, const Entry& x) {
        const uint32_t mine = s ? w.b : w.a, his = s ? w.a : w.b;
        const Listing& from = mine != CMP_NOENT ? *l : *other;
        return cmpKeyCmp(from, from.e[mine != CMP_NOENT ? mine : his], *l, x);
    };
    std::vector<CmpRow> out;
    out.reserve(rows.size() + fresh.size());
    size_t r = 0;
    for (uint32_t i : fresh) {
        const Entry& x = l->e[i];
        while (r < rows.size() && rowCmp(rows[r], x) < 0) out.push_back(rows[r++]);
        bool paired = false;
        for (size_t k = r; !paired && k < rows.size() && k < r + kCarryAhead && rowCmp(rows[k], x) == 0; k++) {
            uint32_t& mine = s ? rows[k].b : rows[k].a;
            const uint32_t his = s ? rows[k].a : rows[k].b;
            if (mine != CMP_NOENT || wcscmp(l->lowerName(x), other->lowerName(other->e[his]))) continue;
            mine = i;
            rows[k].stato = cmpStateOf(l->e[i], other->e[his], A.cmpByContent);
            l->cmp[i] = rows[k].stato;
            if (his < other->cmp.size()) other->cmp[his] = rows[k].stato;
            paired = true;
        }
        if (paired) continue;
        CmpRow w;
        (s ? w.b : w.a) = i;
        w.stato = CMP_ONLY;
        out.push_back(w);
    }
    out.insert(out.end(), rows.begin() + r, rows.end());
    rows.swap(out);
}

// Le righe unite di prima per la lista riletta l (cmpCarry), finché non arriva il risultato nuovo: ogni voce di
// prima passa alla sua nuova posizione (nm: indice di prima → indice nuovo, CMP_NOENT se non l'ha trovata), una
// voce sparita lascia la riga all'altro lato (solo qui), una voce nuova va al suo posto (cmpCarryNew). Così la vista
// dei due riquadri resta quella allineata (cmpRowsValid vale) invece di cadere alla vista normale per il tempo del
// calcolo: a 100.000 voci per lato un fotogramma intermedio si vedeva a ogni rilettura (registro, prova `rilettura 100k`).
// s: il lato di l; other: la lista dell'altro lato, che non è cambiata
static void cmpCarryRows(Listing* l, int s, Listing* other, const std::vector<uint32_t>& nm) {
    std::vector<CmpRow> rows;
    rows.reserve(A.pair.cmpRows.size() + 8);
    std::vector<uint8_t> seen(l->e.size(), 0);
    for (CmpRow w : A.pair.cmpRows) {
        uint32_t& mine = s ? w.b : w.a;
        if (mine != CMP_NOENT) {
            mine = mine < nm.size() ? nm[mine] : CMP_NOENT;
            if (mine == CMP_NOENT) w.stato = CMP_ONLY; // l'abbinamento non c'è più
            else seen[mine] = 1;
        }
        if (w.a != CMP_NOENT || w.b != CMP_NOENT) rows.push_back(w);
    }
    std::vector<uint32_t> fresh;
    for (uint32_t i = 0; i < (uint32_t)l->e.size(); i++) if (!seen[i]) fresh.push_back(i);
    if (!fresh.empty()) cmpCarryNew(rows, l, s, other, fresh);
    A.pair.cmpRows.swap(rows);
    A.pair.cmpDirs = cmpRowDirs(s ? other->e : l->e, s ? l->e : other->e, A.pair.cmpRows);
    A.pair.cmpLen[s] = (uint32_t)l->e.size();
    A.pair.cmpId[s] = l->id;
    cmpGenNew(); // un risultato (o un lotto del lavoro lungo) delle righe di prima non vale più: gli indici sono cambiati
}

// L'abbinamento di cmpCarry, senza lo stato della finestra (la prova lo guarda da sola, prove\confronto-stato-prova.cpp):
// l->cmp (della misura di l->e, già a CMP_NONE) prende lo stato della voce di old con lo stesso nome e la stessa
// natura (un file diventato cartella è una voce nuova: le cartelle stanno prima); nm, se c'è (misura di old->e, a
// CMP_NOENT), l'indice nuovo di ogni voce di prima. Dà quante voci ha abbinato
static size_t cmpCarryMatch(const Listing* old, Listing* l, std::vector<uint32_t>* nm) {
    const size_t on = std::min(old->e.size(), old->cmp.size());
    size_t j = 0, matched = 0;
    std::vector<uint8_t> usedOld(on, 0);
    for (size_t i = 0; i < l->e.size() && j < on; i++) {
        const wchar_t* n = l->lowerName(l->e[i]);
        for (size_t k = j; k < on && k <= j + kCarryAhead; k++) {
            if (cmpIsDir(l->e[i]) != cmpIsDir(old->e[k]) || wcscmp(n, old->lowerName(old->e[k]))) continue;
            l->cmp[i] = old->cmp[k];
            usedOld[k] = 1;
            if (nm) (*nm)[k] = (uint32_t)i;
            matched++;
            j = k + 1;
            break;
        }
    }
    // Voci tolte di fila oltre la finestra (una cancellazione di massa): j non avanza più e le seguenti restano senza
    // stato. Quelle che non hanno trovato la loro si cercano per nome tra le voci di prima rimaste senza compagna: una
    // tabella solo se ne restano da una parte e dall'altra (una voce in più, o in meno, non la costruisce). Le chiavi
    // sono viste sui nomi minuscoli di old (vivono quanto la lista), niente copie di stringhe
    if (matched < l->e.size() && matched < on) {
        std::unordered_map<std::wstring_view, uint32_t> left;
        for (size_t k = 0; k < on; k++) if (!usedOld[k]) left.emplace(old->lowerName(old->e[k]), (uint32_t)k);
        for (size_t i = 0; i < l->e.size() && !left.empty(); i++) {
            if (l->cmp[i] != CMP_NONE) continue;
            auto it = left.find(std::wstring_view(l->lowerName(l->e[i])));
            if (it == left.end() || cmpIsDir(l->e[i]) != cmpIsDir(old->e[it->second])) continue;
            l->cmp[i] = old->cmp[it->second];
            if (nm) (*nm)[it->second] = (uint32_t)i;
            matched++;
            left.erase(it);
        }
    }
    return matched;
}

// Una lista riletta (listReload) nasce senza stato: fino al nuovo risultato porta quello della lista che
// sostituisce, voce per voce per nome (le due letture hanno le voci nello stesso ordine: si cerca solo poco
// più avanti, come remapByName; quelle che restano senza compagna, per una cancellazione di massa, per nome in una
// tabella delle voci di prima rimaste). Una voce cambiata tiene lo stato di prima per qualche frame, finché non
// arriva il risultato nuovo. Senza, il filtro per Stato la svuota per qualche frame, e con lei la
// selezione e lo scorrimento; la tinta e la colonna lampeggerebbero a ogni rilettura. Lo stesso per le righe
// unite (cmpCarryRows), se valevano per le due liste di prima
static void cmpCarry(const Listing* old, Listing* l) {
    if (old) { l->cmpPlaced = old->cmpPlaced; l->cmpDone = old->cmpDone; } // anche se le righe cadono: un riconfronto non è un primo arrivo
    if (!old || old->cmp.empty() || !cmpHere()) return;
    const double t0 = nowMs();
    l->cmp.assign(l->e.size(), (uint8_t)CMP_NONE);
    const int s = pairSideOf(pairHereId());
    const int ko = paneIndex(A.pair.pane[1 - s]);
    Listing* other = ko < 0 ? nullptr : paneSt(ko).cur;
    bool rows = other && A.pair.cmpId[s] == old->id && A.pair.cmpId[1 - s] == other->id &&
                      A.pair.cmpLen[s] == old->e.size() && A.pair.cmpLen[1 - s] == other->e.size();
    std::vector<uint32_t> nm;
    if (rows) nm.assign(old->e.size(), CMP_NOENT);
    const size_t matched = cmpCarryMatch(old, l, rows ? &nm : nullptr);
    // Se tra le due letture ne sono cambiate tante (oltre la finestra di ricerca da entrambe le parti: una cartella
    // svuotata e riempita d'altro) l'abbinamento si è perso e le righe di prima sarebbero quasi tutte sbagliate: meglio
    // lasciarle cadere (vista normale fino al risultato) che mostrarne di false
    if (rows && l->e.size() - matched > kCarryAhead && old->e.size() - matched > kCarryAhead) rows = false;
    if (rows) cmpCarryRows(l, s, other, nm);
    A.pair.cmpCarryMs = nowMs() - t0;
    if (A.pair.cmpCarryMs > ui::LOG_MSG) hitchLogCount("confronto: portare stato e righe lento", (unsigned)l->e.size(), A.pair.cmpCarryMs);
}

// La vista fissa in Dettagli (DESIGN §10): acceso, i due riquadri collegati passano a Dettagli, l'unica vista con
// lo Stato in colonna e le righe da allineare; spento, ogni riquadro torna alla vista della sua cartella. La
// vista di prima non si salva né si ricorda a parte: è in viste.txt, per cartella, che col confronto non si
// tocca (viewZoom, viewRemember), e vale anche se nel frattempo i riquadri hanno cambiato cartella. Fuori da
// ogni scambio di riquadri; la prima voce che si vedeva resta in cima
static void cmpZoomSet(bool on) {
    const int n = (int)A.panes.size();
    std::vector<uint32_t> top((size_t)n, UINT32_MAX);
    std::vector<uint8_t> moved((size_t)n, 0);
    for (int k = 0; k < n; k++) {
        PaneOn go(k);
        if (!A.cur || !cmpPaired(A.panes[(size_t)k].id)) continue; // solo i due: gli altri riquadri non c'entrano
        int z = on ? (int)ZOOM_DETAILS : viewZoomOf(A.cur->path, nullptr);
        if (z == A.zoom) continue;
        int fv = firstVisibleItem();
        if (fv >= 0 && fv < (int)A.view.size()) top[(size_t)k] = A.view[(size_t)fv];
        A.zoom = z;
        A.cursorFor = nullptr; // il cursore salta, non scivola da una forma all'altra
        A.hover = A.groupHover = -1;
        A.rowFade = HoverFade();
        moved[(size_t)k] = 1;
    }
    tipHide();
    layout(); // la colonna Stato compare o se ne va (fuori dalla finestra del confronto), e la geometria è quella della vista nuova
    for (int k = 0; k < n; k++) {
        if (!moved[(size_t)k]) continue;
        PaneOn go(k);
        int vi = top[(size_t)k] == UINT32_MAX ? 0 : std::max(0, viewIndexOf((int)top[(size_t)k]));
        scrollToItem(vi);
        clampScroll();
        ensureVisible();
    }
    A.dirty = true;
}

// Senza confronto lo Stato non c'è: niente ordine, filtro o gruppi per lui in nessuna scheda di nessun
// riquadro, le viste senza righe vuote (ognuna le sue voci), il layout senza la colonna e ogni riquadro nella sua
// vista. Fuori da ogni scambio di riquadri (da un messaggio)
static void cmpFixAll() {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        const uint32_t id = A.panes[(size_t)k].id;
        PaneOn on(k);
        colHidden(COL_STATE);
        // Uno dei due riquadri collegati (gli id restano anche se il collegamento si è sciolto), o raggruppato per
        // Stato: la vista torna quella normale con l'ordine, i filtri e i gruppi che ha ora (quelli della coppia:
        // cmpMirror li ha copiati), e le voci senza i posti. Anche un riquadro senza righe vuote aveva le voci
        // nell'ordine della coppia
        if (cmpPaired(id) || A.slots || A.groupCol == COL_STATE) refilterQuiet();
        if (!cmpPaired(id)) continue;
        // Le altre schede dei due riquadri: la scheda lasciata (se il collegamento si è rotto) ha ancora la vista
        // fissa, la mappa dei posti e le voci nell'ordine della coppia; tornando attiva si riordina da sé
        // (resort), con la vista della sua cartella
        for (int i = 0; i < (int)A.tabs.size(); i++) {
            if (i == A.tab) continue; // il guscio della scheda viva è vuoto: il suo stato è in App
            TabState& t = A.tabs[(size_t)i];
            if (!t.cur) continue;
            t.zoom = viewZoomOf(t.cur->path, nullptr);
            std::vector<uint32_t>().swap(t.slot);
            t.slots = 0;
            for (Group& g : t.groups) g.slot0 = g.slots = 0;
            t.resort = true;
        }
    }
    cmpZoomSet(false);
}

// --- il lavoro lungo: il contenuto dei file e le cartelle con differenze, su un thread (comparefs.cpp) ------------
//
// Dopo l'unione per nome (cmpRun) restano righe "in calcolo" (CMP_BUSY): due file della stessa dimensione che solo
// il contenuto distingue (per contenuto), e ogni cartella che c'è da tutte e due le parti. Un secondo thread le
// risolve, i file a gruppi e le cartelle una alla volta, leggendo più file insieme (comparefs.cpp): prima i file,
// perché si vedono subito e costano meno, poi le cartelle. Consegna gli esiti a lotti (ui::CMP_DEEP_BATCH_MS e _N:
// un lotto rifà la vista se dipende dallo Stato) e in mezzo l'avanzamento, al più uno ogni CMP_DEEP_BATCH_MS.
// Smette appena la generazione di cmpLatest non è più la sua (una navigazione, la rilettura di una delle due
// cartelle, il confronto spento o l'opzione cambiata) o la finestra si chiude, anche in attesa di un'operazione
// sui file (WinLive::gone).

// na e nb sono gli offset del nome nei `names` dei due lati: i percorsi interi li costruisce il thread (100.000
// righe in calcolo: 33 ms sul thread UI, F12 «preparazione»), qui si copiano solo i numeri
struct CmpJob { uint32_t row = 0; bool dir = false; uint32_t na = 0, nb = 0; uint64_t size = 0, ma = 0, mb = 0; };
struct CmpDeepReq {
    HWND hwnd = nullptr;
    uint64_t gen = 0, id[2] = {};
    std::shared_ptr<volatile LONG64> latest;
    std::shared_ptr<CmpVisit> visit; // la cartella in visita, per il timer 28 (anello di una visita ferma)
    std::shared_ptr<WinLive> live;  // la finestra che l'ha chiesto: chiusa, anche se aspetta ancora una copia (WinLive::gone), si smette
    bool byContent = false;
    size_t threads = 0;            // quanti file si leggono insieme (cmpReadThreads, deciso da cmpDeepStart)
    std::wstring path[2];           // le due cartelle
    std::vector<wchar_t> names[2];  // i nomi delle voci dei due lati (Listing::names), per gli offset dei lavori
    std::vector<CmpJob> jobs;
    std::wstring pathOf(int s, uint32_t off) const { return joinPath(path[s], names[s].data() + off); }
};
struct CmpDeepRes {
    uint64_t gen = 0, id[2] = {};
    std::vector<std::pair<uint32_t, uint8_t>> upd; // la riga e il suo stato nuovo (CMP_SAME, CMP_DIFF, CMP_DIRDIFF, CMP_OVER)
    // Le righe che si stanno leggendo adesso da almeno LOADING_AFTER: la cartella in visita, o i file presi e non
    // finiti (l'anello nella colonna di mezzo, cmpRingsSet)
    std::vector<uint32_t> reading;
    uint64_t pairs = 0; // coppie di file decise fin qui, anche dentro le cartelle (l'avanzamento)
    // Totali di tutto il lavoro fin qui (per F12; dirs anche per l'avanzamento)
    double ms = 0;
    uint64_t bytes = 0, entries = 0;
    uint32_t files = 0, dirs = 0;
};
ZF_WORK(WM_APP_CMPDEEP, CmpDeepRes)

static void cmpDeepRun(std::unique_ptr<CmpDeepReq> r) {
    SetThreadPriority(GetCurrentThread(), g_cmpPrio); // la visita con la priorità delle letture (comparefs.cpp)
    const double t0 = nowMs();
#ifdef ZF_DEV
    // Prove (confronto-messaggi-prova.py ricalcolo): quante volte il lavoro riparte, quante cartelle fa e quanto
    // dura, finito o superato da una richiesta nuova
    struct DeepLog {
        double t0; uint32_t dirs = 0; bool done = false;
        ~DeepLog() { hitchLogCount(done ? "confronto: lavoro finito" : "confronto: lavoro superato", dirs, nowMs() - t0); }
    } deepLog{ t0 };
#endif
    CmpGroup grp(r->threads); // i thread di lettura: quanto il lavoro, non un gruppo di file
    auto stop = [&r] { return workGone(r->latest.get(), r->gen) || InterlockedCompareExchange(&r->live->gone, 0, 0) != 0; };
    CmpDeepRes tot; // i totali, copiati in ogni lotto
    std::unique_ptr<CmpDeepRes> out(new CmpDeepRes());
    double last = t0;
    // Che cosa si sta leggendo, per l'anello: la cartella in visita (r->visit, che legge anche il thread UI) e i file
    // del gruppo (i lavori da grpFrom), ognuno da quando un lettore l'ha preso (since: GetTickCount64; 0 non preso,
    // -1 letto, -2 nel lotto)
    CmpVisit& visit = *r->visit;
    bool visitLong = false; // l'ultima visita è durata da anello: l'esito parte subito, l'anello non gira su una riga finita
    size_t grpFrom = 0, grpN = 0;
    std::vector<LONG64> since;
    std::vector<uint8_t> res;
    std::vector<uint64_t> got;
    volatile LONG64 pairs = 0; // le contano i lettori, anche dentro le visite
    uint64_t sentPairs = 0;    // e ciò che l'ultimo messaggio ha detto, per non mandarne uno uguale
    std::vector<uint32_t> sentReading;
    // false: la finestra non c'è più, e leggere ancora non serve a nessuno. changed: manda solo se c'è qualcosa di
    // nuovo (un messaggio è un frame: con una lettura lunga e l'anello fuori vista non se ne disegna nessuno)
    auto flush = [&](bool changed = false) -> bool {
        const ULONGLONG now = GetTickCount64();
        const LONG64 vs = InterlockedCompareExchange64(&visit.since, 0, 0);
        if (vs && now >= (ULONGLONG)vs + (ULONGLONG)ui::LOADING_AFTER) out->reading.push_back((uint32_t)visit.row);
        for (size_t k = 0; k < grpN; k++) {
            const LONG64 s = InterlockedCompareExchange64(&since[k], 0, 0);
            // In somma e non in differenza: un lettore può aver preso il file dopo che si è letto now
            if (s > 0 && now >= (ULONGLONG)s + (ULONGLONG)ui::LOADING_AFTER) out->reading.push_back(r->jobs[grpFrom + k].row);
        }
        out->pairs = (uint64_t)InterlockedCompareExchange64(&pairs, 0, 0);
        if (changed && out->upd.empty() && out->pairs == sentPairs && out->reading == sentReading) {
            out->reading.clear();
            last = nowMs();
            return true;
        }
        sentPairs = out->pairs;
        sentReading = out->reading;
        tot.ms = nowMs() - t0;
        out->gen = r->gen;
        out->id[0] = r->id[0];
        out->id[1] = r->id[1];
        out->ms = tot.ms;
        out->bytes = tot.bytes;
        out->entries = tot.entries;
        out->files = tot.files;
        out->dirs = tot.dirs;
        const bool ok = workPost<WM_APP_CMPDEEP>(r->hwnd, out.release());
        out.reset(new CmpDeepRes());
        last = nowMs();
        return ok;
    };
    // L'esito del file k del gruppo nel lotto
    auto take = [&](size_t k) {
        const uint8_t v = res[k];
        out->upd.emplace_back(r->jobs[grpFrom + k].row, v == CMR_SAME ? CMP_SAME : v == CMR_DIFF ? CMP_DIFF : CMP_OVER);
        tot.bytes += got[k];
        tot.files++;
        InterlockedExchange64(&since[k], -2);
    };
    // Mentre il thread aspetta i lettori o visita una cartella: al massimo ogni CMP_DEEP_BATCH_MS un messaggio con
    // l'avanzamento, anche senza esiti, se è cambiato. I file del gruppo già letti vanno con lui, o resterebbero «in
    // coda» fino alla fine del gruppo. Superato, niente: una lettura annullata non è un esito
    auto watchTick = [&] {
        if (nowMs() - last < ui::CMP_DEEP_BATCH_MS || stop()) return;
        for (size_t k = 0; k < grpN; k++)
            if (InterlockedCompareExchange64(&since[k], 0, 0) == -1) take(k);
        flush(true);
    };
    CmpWatch<decltype(watchTick)> watch{ &pairs, watchTick };
    size_t dirFrom = 0; // le cartelle sono in coda ai file (cmpDeepStart)
    while (dirFrom < r->jobs.size() && !r->jobs[dirFrom].dir) dirFrom++;
    for (size_t i = 0; i < r->jobs.size();) {
        if (stop()) return;
        // Prima della prima cartella, con gli esiti dei file già consegnati. NTFS riporta l'orario di una cartella
        // nell'elenco di quella sopra solo alla sua prima apertura, e l'osservatore lo dice: visitandole una per volta
        // arriverebbe una rilettura per cartella, ognuna con il lavoro da capo. Con gli attributi di tutte chiesti
        // insieme le correzioni arrivano insieme (ARCHITETTURA, «Gli orari delle cartelle»)
        if (i == dirFrom) {
            if (!out->upd.empty() && !flush()) return;
#ifdef ZF_DEV
            const double touchFrom = nowMs();
#endif
            cmpParallel(grp, r->jobs.size() - dirFrom, stop, [&](size_t k, CmpIo&) {
                if (stop()) return;
                const CmpJob& j = r->jobs[dirFrom + k];
                cmpDirTouch(r->pathOf(0, j.na));
                cmpDirTouch(r->pathOf(1, j.nb));
            }, watch);
#ifdef ZF_DEV
            hitchLogCount("confronto: cartelle toccate", (unsigned)(2 * (r->jobs.size() - dirFrom)), nowMs() - touchFrom);
#endif
            if (stop()) return;
        }
        if (r->jobs[i].dir) {
            const CmpJob& j = r->jobs[i++];
            CmpTreeStats ts;
            const ULONGLONG visitFrom = GetTickCount64();
            InterlockedExchange(&visit.row, (LONG)j.row);
            InterlockedExchange64(&visit.since, (LONG64)visitFrom);
            uint8_t t = cmpTree(grp, r->pathOf(0, j.na), r->pathOf(1, j.nb), r->byContent, stop, ts, watch);
            InterlockedExchange64(&visit.since, 0);
            visitLong = GetTickCount64() - visitFrom >= (ULONGLONG)ui::LOADING_AFTER;
            if (t == CMT_STOP) return;
            out->upd.emplace_back(j.row, t == CMT_SAME ? CMP_SAME : t == CMT_DIFF ? CMP_DIRDIFF : CMP_OVER);
            tot.entries += ts.entries;
            tot.bytes += ts.bytes;
            tot.dirs++;
#ifdef ZF_DEV
            deepLog.dirs++;
#endif
        } else {
            // I file a gruppi, letti insieme (cmpParallel): un gruppo alla volta, perché un lotto di esiti non
            // aspetti la fine di tutti e perché fermarsi costi al più un gruppo
            size_t n = 0;
            while (i + n < r->jobs.size() && !r->jobs[i + n].dir && n < ui::CMP_DEEP_GROUP_N) n++;
            res.assign(n, CMR_STOP);
            got.assign(n, 0);
            since.assign(n, 0);
            grpFrom = i;
            grpN = n;
            cmpParallel(grp, n, stop, [&](size_t k, CmpIo& w) {
                if (stop()) return;
                InterlockedExchange64(&since[k], (LONG64)GetTickCount64());
#ifdef ZF_DEV
                // Prove (confronto-messaggi-prova.py avanzamento): ZF_CONTENUTO_FILE_LENTO=<ms> allunga la lettura di ogni file del gruppo
                testDelay(L"ZF_CONTENUTO_FILE_LENTO");
#endif
                const CmpJob& j = r->jobs[i + k];
                res[k] = cmpFilesEqual(w, r->pathOf(0, j.na), j.size, j.ma, r->pathOf(1, j.nb), j.size, j.mb, stop, &got[k]);
                if (res[k] == CMR_STOP) return;
                watch.pairDone();
                InterlockedExchange64(&since[k], -1);
            }, watch);
            if (stop()) return;
            for (size_t k = 0; k < n; k++)
                if (since[k] != -2) take(k);
            grpN = 0;
            i += n;
        }
#ifdef ZF_DEV
        // Prove (confronto-messaggi-prova.py lotto-gesto): ZF_CONTENUTO_LENTO=<ms> allunga ogni gruppo di file o cartella
        testDelay(L"ZF_CONTENUTO_LENTO");
#endif
        // Con un anello annunciato (o nato sul thread UI, dopo una visita lunga) l'esito parte subito: la lettura dopo
        // può stare a lungo in una sola chiamata, senza altri messaggi, e l'anello girerebbe su una riga finita
        if ((out->upd.size() >= ui::CMP_DEEP_BATCH_N || nowMs() - last >= ui::CMP_DEEP_BATCH_MS || !sentReading.empty() || visitLong) && !flush()) return;
        visitLong = false;
    }
#ifdef ZF_DEV
    deepLog.done = true;
#endif
    flush();
}

// Le righe "in calcolo" dell'ultimo risultato come lavori per il thread: percorsi interi dei due lati (solo
// qui, dove ci sono i nomi), i file prima delle cartelle, ognuno nell'ordine delle righe. Niente se non c'è niente
// da calcolare
static void cmpDeepStart() {
    A.pair.cmpBusy = 0;
    A.pair.cmpDeepFiles = A.pair.cmpDeepDirs = 0;
    A.pair.cmpDeepBytes = A.pair.cmpDeepEntries = 0;
    A.pair.cmpDeepMs = A.pair.cmpDeepPrepMs = 0;
    A.pair.cmpProgFiles = A.pair.cmpProgDirs = 0;
    cmpProgressDrop();
    // Quanto costa sul thread UI preparare i lavori (F12; nel registro se supera la soglia dei messaggi)
    struct PrepTime {
        double t0 = nowMs();
        ~PrepTime() {
            A.pair.cmpDeepPrepMs = nowMs() - t0;
            if (A.pair.cmpDeepPrepMs > ui::LOG_MSG) hitchLog("confronto: preparazione del lavoro lungo lenta", (uint32_t)A.pair.cmpRows.size(), A.pair.cmpDeepPrepMs);
        }
    } prepTime;
    const Listing* l[2];
    for (int s = 0; s < 2; s++) {
        int k = paneIndex(A.pair.pane[s]);
        l[s] = k < 0 ? nullptr : paneSt(k).cur;
        if (!l[s] || l[s]->id != A.pair.cmpId[s]) return;
    }
    std::unique_ptr<CmpDeepReq> r(new CmpDeepReq());
    std::vector<CmpJob> dirs;
    std::unique_ptr<CmpDeepRes> skip(new CmpDeepRes()); // le righe che non si leggono: «non verificate» subito
    const bool inZip = l[0]->zipLen || l[1]->zipLen;    // dentro uno zip il disco non ha quei percorsi
    // Rete e unità ottiche (slowPath: solo sul thread UI, ed è questo): senza «per contenuto» una cartella non si
    // visita dentro, come i totali delle cartelle (dirsize.cpp) che lì non partono da soli. Con «per contenuto»
    // l'utente ha chiesto di leggere, e la visita parte coi suoi tetti (quante letture insieme: cmpReadThreads)
    const bool slow = slowPath(l[0]->path) || slowPath(l[1]->path);
    const bool slowNoContent = !A.cmpByContent && slow;
    for (uint32_t i = 0; i < (uint32_t)A.pair.cmpRows.size(); i++) {
        const CmpRow& w = A.pair.cmpRows[i];
        if (w.stato != CMP_BUSY || w.a == CMP_NOENT || w.b == CMP_NOENT) continue;
        const Entry& x = l[0]->e[w.a];
        const Entry& y = l[1]->e[w.b];
        // Uno zip, una cartella su un'unità lenta senza «per contenuto», o un file solo online (leggerlo lo
        // scaricherebbe: `onlineOnly`) non si legge
        if (inZip || (slowNoContent && cmpIsDir(x)) || onlineOnly(x.attr) || onlineOnly(y.attr)) {
            skip->upd.emplace_back(i, (uint8_t)CMP_OVER);
            continue;
        }
        // Un collegamento o una junction non si segue (come dentro cmpTree): ci sono da tutte e due le parti, e basta;
        // da una parte sola, è una differenza
        if (cmpIsDir(x) && ((x.attr | y.attr) & FILE_ATTRIBUTE_REPARSE_POINT)) {
            const bool both = (x.attr & y.attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
            skip->upd.emplace_back(i, (uint8_t)(both ? CMP_SAME : CMP_DIRDIFF));
            continue;
        }
        CmpJob j;
        j.row = i;
        j.dir = cmpIsDir(x);
        j.na = x.nameOff;
        j.nb = y.nameOff;
        j.size = x.size;
        j.ma = x.mtime;
        j.mb = y.mtime;
        (j.dir ? dirs : r->jobs).push_back(std::move(j));
    }
    const uint32_t nFiles = (uint32_t)r->jobs.size(), nDirs = (uint32_t)dirs.size();
    for (CmpJob& j : dirs) r->jobs.push_back(std::move(j));
    A.pair.cmpBusy = (uint32_t)(r->jobs.size() + skip->upd.size());
    if (!skip->upd.empty()) {
        skip->gen = A.pair.cmpGen;
        skip->id[0] = A.pair.cmpId[0];
        skip->id[1] = A.pair.cmpId[1];
        onCmpDeep(skip.release(), false);
    }
    if (r->jobs.empty()) return;
    r->hwnd = A.hwnd;
    r->gen = A.pair.cmpGen;
    r->id[0] = A.pair.cmpId[0];
    r->id[1] = A.pair.cmpId[1];
    r->latest = A.pair.cmpLatest;
    r->visit = std::make_shared<CmpVisit>();
    const std::shared_ptr<CmpVisit> visit = r->visit; // dopo workStart la richiesta è del thread
    r->live = WIN_LIVE;
    r->byContent = A.cmpByContent;
    r->threads = cmpReadThreads(pathDriveType(l[0]->path, A.drives), pathDriveType(l[1]->path, A.drives));
#ifdef ZF_DEV
    hitchLogCount("confronto: lavoro partito", (unsigned)r->jobs.size(), 0); // confronto-messaggi-prova.py ricalcolo
    hitchLogCount("confronto: letture insieme", (unsigned)r->threads, 0);    // confronto-messaggi-prova.py ferma
#endif
    for (int s = 0; s < 2; s++) { // le liste possono essere liberate dal thread UI mentre il thread lavora: ci vanno una copia dei nomi (una memcpy) e il percorso
        r->path[s] = l[s]->path;
        r->names[s] = l[s]->names;
    }
    if (workStart<cmpDeepRun>(r)) {
        A.pair.cmpProgFiles = nFiles;
        A.pair.cmpProgDirs = nDirs;
        A.pair.cmpDeepFrom = nowMs();
        A.pair.cmpVisit = visit;
        A.pair.cmpTickShown = false;
        SetTimer(A.hwnd, 28, ui::LOADING_AFTER, nullptr); // l'avanzamento compare anche se non arriva nessun messaggio
        return;
    }
    // Il thread non parte: le righe non restano "in calcolo" per sempre, sono "non verificate"
    workStartFailed(L"Impossibile leggere il contenuto per il confronto");
    std::unique_ptr<CmpDeepRes> res(new CmpDeepRes());
    res->gen = r->gen;
    res->id[0] = r->id[0];
    res->id[1] = r->id[1];
    for (const CmpJob& j : r->jobs) res->upd.emplace_back(j.row, (uint8_t)CMP_OVER);
    onCmpDeep(res.release(), false); // la vista la rifà onCompare, che chiama: la regola di fine calcolo viene dopo
}

// Nessuna riga è più "in calcolo" per la prima volta in queste due cartelle (un calcolo ripartito da una rilettura
// non cambia niente: vale il primo che finisce): la regola di cmpRowsCursorToView è da rifare
static void cmpDeepEnded(Listing* const l[2]) {
    if (A.pair.cmpBusy || (l[0]->cmpDone && l[1]->cmpDone)) return;
    l[0]->cmpDone = l[1]->cmpDone = true;
    A.pair.cmpCursorDue = true;
}

// La riga ha l'anello, ed è quello di adesso (live). Dice se l'anello è nato in questo momento
static bool cmpRingLive(uint32_t row) {
    if (row >= A.pair.cmpRows.size()) return false;
    std::vector<CmpRing>& v = A.pair.cmpRings;
    auto it = std::find_if(v.begin(), v.end(), [row](const CmpRing& g) { return g.row == row; });
    if (it != v.end()) { it->live = true; return false; }
    v.push_back(CmpRing{ row, A.pair.cmpRows[row].a, A.pair.cmpRows[row].b, nowMs(), true });
    return true; // è nato adesso
}

// La cartella che il thread visita da almeno LOADING_AFTER, letta da qui: una visita ferma in una sola chiamata del
// disco non manda messaggi (cmpDeepRun), e l'anello deve nascere lo stesso. Dice se ne è nato uno
static bool cmpVisitRing() {
    if (!A.pair.cmpVisit) return false;
    CmpVisit& v = *A.pair.cmpVisit;
    const LONG64 since = InterlockedCompareExchange64(&v.since, 0, 0);
    const LONG row = v.row;
    // Riletta: se tra le due letture è cominciata un'altra visita, riga e inizio non sono della stessa
    if (!since || GetTickCount64() < (ULONGLONG)since + (ULONGLONG)ui::LOADING_AFTER
        || InterlockedCompareExchange64(&v.since, 0, 0) != since) return false;
    return cmpRingLive((uint32_t)row);
}

// Le righe in lettura dell'ultimo messaggio prendono l'anello. Chi non si legge più lo tiene fino alla fine del primo
// giro (DESIGN comune §5: un lavoro breve non è un lampo); senza animazioni nessun frame lo toglierebbe, va via subito
static void cmpRingsSet(const std::vector<uint32_t>& reading) {
    std::vector<CmpRing>& v = A.pair.cmpRings;
    const double now = nowMs();
    for (CmpRing& g : v) g.live = false;
    for (uint32_t row : reading) cmpRingLive(row);
    cmpVisitRing(); // una visita lunga che il messaggio non dice ancora (nato dopo il suo flush) non perde l'anello
    v.erase(std::remove_if(v.begin(), v.end(), [now](const CmpRing& g) { return !g.live && (!A.animations || now >= g.from + ui::SPIN_PERIOD); }), v.end());
}

// L'avanzamento e gli anelli si vedono: non mentre uno dei due riquadri sta leggendo un'altra cartella (ciò che il
// lavoro dice riguarda quella che si sta lasciando)
static bool cmpProgressLive() {
    if (!A.pair.on || !A.pair.compare) return false;
    for (int s = 0; s < 2; s++) {
        const int k = paneIndex(A.pair.pane[s]);
        if (k < 0 || paneSt(k).loading) return false;
    }
    return true;
}

// Il timer 28 (ogni LOADING_AFTER): l'avanzamento compare anche senza messaggi, e, finché restano cartelle da
// visitare, l'anello di quella ferma in una sola chiamata del disco nasce a ogni giro. Si spegne a lavoro finito (o
// senza cartelle: nessuna visita da guardare), così a riposo non gira niente. Il timer può scattare un po' prima
// dei LOADING_AFTER: si ripete
static void cmpProgressTick(HWND hwnd) {
    // Nascosta in attesa di chiudersi (closeDeferred): il lavoro si è fermato senza consegnare, e le righe restano
    // «in calcolo» finché una copia non finisce. Il timer non ha niente da guardare; riaperta, lo rimette cmpStart
    if (A.closePending) { KillTimer(hwnd, 28); return; }
    if (nowMs() - A.pair.cmpDeepFrom < ui::LOADING_AFTER) return;
    // Un lavoro superato (una navigazione, cmpNavStarted) non ha visite da guardare: il timer si spegne subito
    const bool visits = A.pair.cmpDeepFrom > 0 && A.pair.cmpBusy > 0 && A.pair.cmpVisit && A.pair.cmpDeepDirs < A.pair.cmpProgDirs
        && A.pair.cmpLatest && !workGone(A.pair.cmpLatest.get(), A.pair.cmpGen);
    const bool born = visits && cmpVisitRing();
    if (!visits) KillTimer(hwnd, 28);
    if (born || !visits || !A.pair.cmpTickShown) A.dirty = true;
    A.pair.cmpTickShown = true;
}

// Un lotto di esiti: le righe e le voci dei due lati prendono il loro stato, e la vista si rifà dal riquadro di App
// (ordine, filtro e gruppi per Stato dipendono dallo stato della coppia). Un lotto di una richiesta superata, o di liste
// che intanto sono cambiate, non vale
static void onCmpDeep(CmpDeepRes* raw, bool viewNow) {
    std::unique_ptr<CmpDeepRes> r(raw);
    if (!r || !A.pair.on || !A.pair.compare || r->gen != A.pair.cmpGen) return;
    Listing* l[2];
    for (int s = 0; s < 2; s++) {
        int k = paneIndex(A.pair.pane[s]);
        l[s] = k < 0 ? nullptr : paneSt(k).cur;
        if (!l[s] || l[s]->id != r->id[s] || A.pair.cmpId[s] != r->id[s]) return;
        if (l[s]->cmp.size() != l[s]->e.size() || A.pair.cmpLen[s] != l[s]->e.size()) return;
    }
    for (const auto& u : r->upd) {
        if (u.first >= A.pair.cmpRows.size()) continue;
        CmpRow& w = A.pair.cmpRows[u.first];
        if (w.stato == CMP_BUSY && A.pair.cmpBusy) A.pair.cmpBusy--;
        w.stato = u.second;
        if (w.a != CMP_NOENT) l[0]->cmp[w.a] = u.second;
        if (w.b != CMP_NOENT) l[1]->cmp[w.b] = u.second;
    }
    A.pair.cmpDeepMs = r->ms;
    A.pair.cmpDeepBytes = r->bytes;
    A.pair.cmpDeepEntries = r->entries;
    A.pair.cmpDeepFiles = r->files;
    A.pair.cmpDeepDirs = r->dirs;
    A.pair.cmpDeepPairs = r->pairs;
    cmpRingsSet(r->reading);
#ifdef ZF_DEV
    // Prove (confronto-messaggi-prova.py avanzamento): ZF_LOG_AVANZAMENTO scrive i conteggi e le righe in lettura di ogni messaggio
    if (GetEnvironmentVariableW(L"ZF_LOG_AVANZAMENTO", nullptr, 0)) {
        hitchLogCount("confronto: avanzamento, coppie", (unsigned)r->pairs, r->ms);
        hitchLogCount("confronto: avanzamento, in lettura", (unsigned)r->reading.size(), r->ms);
    }
#endif
    cmpDeepEnded(l);
    // Un lotto rifà la vista solo se ordine, gruppi o un filtro della coppia dipendono dallo Stato: altrimenti
    // le righe stanno dove stavano e basta ridisegnare la colonna e la tinta. viewNow falso: lo fa chi chiama
    if (!r->upd.empty() && viewNow) cmpViewWhenIdle();
    A.dirty = true;
}

// La vista rifatta per i lotti di esiti, ma non sotto un gesto: le righe si muoverebbero sotto il mouse (rettangolo, file
// premuto o trascinato, barra di scorrimento, secondo clic di un doppio clic…). Lo stato è già nelle righe e la colonna di
// mezzo lo mostra; il timer 26 aspetta che rowsHeld sia falso, comunque finisca il gesto (rilascio, Esc, cattura persa).
// A calcolo finito, con la vista rifatta, il cursore mai mosso torna in vista (cmpRowsCursorToView), anche lui non sotto un
// gesto. viewDone: chi chiama ha appena rifatto la vista (onCompare), non la si ordina una seconda volta
static void cmpViewWhenIdle(bool viewDone) {
    const bool on = A.pair.on && A.pair.compare;
    // Non su liste di cartelle nuove, ancora senza righe (cmpDone falso): le loro le sistema il primo arrivo (onCompare)
    const bool due = !viewDone && on && cmpViewUsesState(), cursor = on && A.pair.cmpCursorDue && A.cur && A.cur->cmpDone;
    if ((due || cursor) && rowsHeld()) { SetTimer(A.hwnd, 26, ui::DRAG_TICK, nullptr); return; }
    KillTimer(A.hwnd, 26);
    if (due) cmpViewApply();
    if (cursor) { A.pair.cmpCursorDue = false; cmpRowsCursorToView(); }
}

// lParam nullptr: il confronto si è spento (cmpOff), si sistemano i riquadri
static void onCompare(CmpRes* raw) {
    std::unique_ptr<CmpRes> r(raw);
    if (!r) { if (!A.pair.compare) cmpFixAll(); return; } // riacceso prima che arrivasse: la colonna c'è, niente da sistemare
    if (!A.pair.on || !A.pair.compare || r->gen != A.pair.cmpGen) return;
    Listing* l[2] = { nullptr, nullptr };
    for (int s = 0; s < 2; s++) {
        int k = paneIndex(A.pair.pane[s]);
        l[s] = k < 0 ? nullptr : paneSt(k).cur;
        if (!l[s] || l[s]->id != r->id[s]) return; // una riletta nel frattempo: la lista nuova ne ha chiesto un altro
    }
    A.pair.cmpMs = r->ms;
    const bool first = !l[0]->cmpPlaced || !l[1]->cmpPlaced; // il primo arrivo delle righe per una delle due cartelle
    for (int s = 0; s < 2; s++) {
        l[s]->cmpPlaced = true;
        l[s]->cmp = std::move(r->st[s]);
        A.pair.cmpId[s] = r->id[s];
        A.pair.cmpLen[s] = r->len[s];
    }
    A.pair.cmpRows = std::move(r->rows);
    A.pair.cmpDirs = r->dirs;
    cmpDeepStart(); // le righe "in calcolo" (contenuto, cartelle): il resto lo dice un secondo thread, a lotti
    cmpDeepEnded(l); // niente da calcolare (o tutto deciso subito): il primo calcolo è già finito
    cmpViewApply(); // la vista dei due, dal riquadro di App (con le righe che cmpDeepStart ha deciso subito)
    if (first) { A.pair.cmpCursorDue = false; cmpRowsCursorToView(); }
    else if (A.pair.cmpCursorDue) cmpViewWhenIdle(true); // la regola di fine calcolo non passa sotto un gesto
}

// Il conto delle finestre col confronto acceso (g_cmpOnWins, comparefs.cpp): gli esiti ricordati (g_cmpV) si liberano
// quando l'ultima lo spegne (cmpOff) o viene chiusa (cmpWinGone)
static void cmpWinGone() {
    if (InterlockedDecrement(&g_cmpOnWins) <= 0) cmpVerdictsClear(); // gli esiti dei file ricordati non servono più a nessuna finestra
}

// Una finestra col confronto acceso si chiude (WM_DESTROY): senza lo spegnimento di cmpOff, solo il conto
static void cmpWindowClosed() { if (A.pair.compare) cmpWinGone(); }

// Il confronto si spegne, perché il collegamento si scioglie (pairBreak) o la finestra si chiude. Qui il
// poco che si può fare da qualunque punto: un risultato in arrivo non vale più, gli stati si liberano; il
// resto (ordine, filtro, gruppi, layout dei riquadri) lo sistema un messaggio, fuori da ogni scambio
static void cmpOff() {
    if (!A.pair.compare) return;
    A.pair.compare = false;
    cmpGenNew();
    for (int s = 0; s < 2; s++) {
        int k = paneIndex(A.pair.pane[s]);
        if (k >= 0 && paneSt(k).cur) std::vector<uint8_t>().swap(paneSt(k).cur->cmp);
    }
    cmpRowsDrop();
    cmpWinGone();
    PostMessageW(A.hwnd, WM_APP_COMPARE, 0, 0);
    A.dirty = true;
}

// Il confronto si accende su una coppia già collegata: il solo punto che lo fa (cmpWinSetup)
static void cmpOn() {
    A.pair.compare = true;
    InterlockedIncrement(&g_cmpOnWins);
    cmpZoomSet(true); // i due riquadri in Dettagli, e la colonna Stato compare (non nella finestra del confronto: lì c'è quella di mezzo)
    cmpStart();
    A.dirty = true;
}

// "Confronta con…" (DESIGN §7, "Confrontare"): apre "Vai a" per scegliere la cartella da
// confrontare, e la scelta apre la finestra del confronto (gotoGo). La cartella di partenza, a sinistra: quella
// selezionata nella lista (M_CMP_WITH_SEL), o quella della scheda tab (M_CMP_WITH: la scheda del menu, o la scheda
// attiva con Alt+C). Questo PC e gli archivi non sono cartelle da confrontare
static void cmpWithCommand(int id, int tab) {
    // La selezione è quella della lista da cui è partito il menu, anche dentro il PaneScope dell'anteprima: subito.
    // Gli altri due partono dalla scheda e non dipendono dalla lista
    if (g_inPane && id != M_CMP_WITH_SEL) { g_paneAfter.push_back([id, tab] { cmpWithCommand(id, tab); }); return; }
    if (g_paneOther) return;
    const std::wstring from = id == M_CMP_WITH_SEL ? selectedFolder() : tabPath(tab);
    if (renameRefuses(renameBlocks(from))) return; // "Vai a" si aprirebbe per confrontare il nome di prima
    if (!cmpFolderOk(from)) {
        notice(L"Si confrontano due cartelle: non Questo PC né un archivio", true);
        return;
    }
    // "Vai a" legge la lista (cartella corrente, passaggio del mouse): nel PaneScope sarebbe quella dell'anteprima
    if (g_inPane) { g_paneAfter.push_back([from] { gotoOpenCompare(from); }); return; }
    gotoOpenCompare(from);
}

// L'opzione "per contenuto" è cambiata (qui, in un'altra finestra: appSettingsOther, o con impostazioni.txt
// arrivato dopo le liste: onSideLoaded): un confronto acceso si rifà da capo, perché lo stato di ogni coppia
// dipende da lei. Dalla generazione nuova il lavoro lungo di prima smette da solo
static void cmpOptionChanged() {
    if (A.pair.on && A.pair.compare) cmpStart();
}

// L'interruttore «Per contenuto» della finestra del confronto: "diverso" dal contenuto (la dimensione cambia, o i byte) invece che da dimensione e data; la
// scelta resta in impostazioni.txt
static void cmpContentCommand() {
    if (g_inPane) { g_paneAfter.push_back([] { cmpContentCommand(); }); return; } // App è l'anteprima (PaneScope): all'uscita
    if (g_paneOther) return;
    A.cmpByContent = !A.cmpByContent;
    settingsSave();
    cmpOptionChanged();
    // Senza confronto acceso il clic non cambia niente che si veda: l'avviso dice che la scelta c'è
    if (!(A.pair.on && A.pair.compare)) notice(A.cmpByContent ? L"Confronto per contenuto acceso" : L"Confronto per dimensione e data acceso", true);
    A.dirty = true;
}

// --- Copia → e Copia ← (DESIGN §10, "Azioni") ---------------------------------------------------------------

static int cmpCopyKind(const Listing* l, uint32_t ei) {
    const uint8_t st = cmpOf(l, ei);
    if ((l->e[ei].attr & FILE_ATTRIBUTE_DIRECTORY) && st != CMP_ONLY) { // una cartella che c'è dalle due parti (uguale, con differenze, ancora in calcolo): si salta, non si unisce
        if (!CMP_COPY_MERGES_DIRS) return st == CMP_SAME ? CMPC_SAME : CMPC_HELD;
    } else if (st == CMP_SAME) return CMPC_SAME; // già uguale: non c'è niente da fare, e senza un lavoro per dirlo
    else if (st == CMP_BUSY || st == CMP_NONE) return CMPC_BUSY; // il contenuto lo sta ancora leggendo un thread, o la voce è appena comparsa e lo stato non è arrivato: non si sa se è diversa
    else if (st == CMP_OVER) return CMPC_HELD; // non si è potuta verificare: non si sostituisce a occhi chiusi
    return CMPC_ITEM;
}
// M_CMP_TO_RIGHT (right) e M_CMP_TO_LEFT, Ctrl+Alt+→ e ←: le voci selezionate del riquadro di partenza vanno nella
// cartella dell'altro, a prescindere da quale dei due è attivo. Quelle "uguali" non si toccano; una "solo qui" va
// nella riga vuota di fronte; una "diversa" sostituisce quella di fronte (runSync: la nuova prima accanto, poi
// la vecchia nel Cestino; la shell chiede solo prima di eliminarla per sempre). La copia è un lavoro dei file (foRun, annullabile) e le righe si aggiornano con la rilettura
static void cmpCopyCommand(bool right) {
    if (g_inPane) { g_paneAfter.push_back([right] { cmpCopyCommand(right); }); return; } // App è l'anteprima (PaneScope): all'uscita
    if (g_paneOther) return;
    if (!A.pair.on || !A.pair.compare) {
        notice(L"Copia → e Copia ← valgono nella finestra del confronto («Confronta con…», " + shortcutsOf(M_CMP_WITH) + L")", true);
        return;
    }
    if (g_syncRunning) { notice(L"Una copia del confronto è ancora in corso", true); return; } // anche il tasto tenuto premuto
    int from = right ? 0 : 1, to = 1 - from; // il lato 0 è il riquadro di sinistra
    int kf = paneIndex(A.pair.pane[from]), kt = paneIndex(A.pair.pane[to]);
    if (kf < 0 || kt < 0) return;
    const wchar_t* fromName = from == 0 ? L"di sinistra" : L"di destra";
    const Listing* src = paneSt(kf).cur;
    const Listing* dst = paneSt(kt).cur;
    // cmpRowsValid vuole i due riquadri nell'ordine dei lati (pane[0], pane[1]), non di partenza e arrivo
    if (!src || !dst || paneSt(kf).loading || paneSt(kt).loading || !cmpRowsValidHere() ||
        src->cmp.size() != src->e.size()) {
        notice(L"Il confronto si sta rifacendo: riprova tra un momento", true);
        return;
    }
    if (src->isDrives || dst->isDrives || dst->path.empty() || src->zipLen || dst->zipLen) {
        notice(L"Copia → e Copia ← valgono tra due cartelle, non in Questo PC né dentro un archivio", true);
        return;
    }
    std::vector<SyncItem> items;
    int same = 0, busy = 0, held = 0;
    // Le voci di partenza e, nella cartella d'arrivo, quelle con lo stesso nome: nessuna col nome di prima
    bool renaming = renameActive() && renameBlocks(dst->path);
    {
        PaneOn on(kf); // la selezione è del riquadro di partenza; il cursore senza selezione non vale (anche l'altro riquadro ne ha uno)
        renaming = renaming || renameBlocksHere(false);
        for (uint32_t ei : A.view) {
            if (!A.selFlags[ei]) continue;
            const Entry& x = src->e[ei];
            if (renameActive())
                renaming = renaming || renameBlocks(joinPath(src->path, src->name(x))) || renameBlocks(joinPath(dst->path, src->name(x)));
            const int k = cmpCopyKind(src, ei);
            if (k != CMPC_ITEM) { (k == CMPC_SAME ? same : k == CMPC_BUSY ? busy : held)++; continue; }
            items.push_back(SyncItem{ joinPath(src->path, src->name(x)), src->cmp[ei] });
        }
    }
    if (renameRefuses(renaming)) return; // fuori dal PaneOn: l'avviso va nel riquadro attivo
    if (busy) { notice(L"Il contenuto è ancora in calcolo: riprova tra un momento", true); return; }
    if (items.empty()) {
        notice(same ? (same == 1 ? L"Niente da copiare: già uguale" : L"Niente da copiare: già uguali")
                    : held ? L"Niente da copiare: cartelle comuni o righe non verificate" // corto: nella barra di un riquadro stretto il testo lungo veniva tagliato
                           : std::wstring(L"Niente di selezionato nel riquadro ") + fromName, true);
        return;
    }
    syncCopyStart(std::move(items), same, held, A.cmpByContent, dst->path, tabTitleFor(dst->path), A.pair.pane[from], A.pair.pane[to]);
}

// --- la finestra del confronto (DESIGN §7, "Confrontare") ---------------------------------
// Una finestra di [z]f che nasce con due riquadri affiancati, collegati e col confronto acceso (calcolo, righe
// allineate, Copia → e ←: gli stessi di sempre), senza barra laterale, anteprima e schede, e che non si salva né si
// riapre. Chiuderla chiude il confronto (WM_DESTROY, cmpWindowClosed); il collegamento non si scioglie mai da sé

// "Confronta" nel menu della lista con due cartelle selezionate (la prima, nell'ordine della lista, a sinistra)
static void cmpNewCommand() {
    // Subito, anche dentro il PaneScope dell'anteprima: la selezione è quella della lista da cui è partito il menu, e
    // all'uscita dallo scope sarebbe quella della lista principale. La finestra nuova non dipende dalla lista
    std::wstring left, right;
    if (!selectedTwoFolders(left, right)) { notice(L"Per confrontare servono due cartelle selezionate", true); return; }
    cmpWinOpen(left, right);
}

// La finestra nasce (winRun, dopo il font e la misura, prima che la cartella di sinistra sia arrivata): il riquadro
// diviso a destra, la cartella right nel nuovo, i due collegati con le cartelle di partenza come radici e il confronto
// acceso. Resta attivo il riquadro di sinistra. Le liste arrivano dopo: il
// confronto parte quando ci sono tutte e due (cmpListingArrived), e la vista fissa in Dettagli la mette onListing
static void cmpWinSetup(const std::wstring& right) {
    const uint32_t left = A.panes[(size_t)A.pane].id;
    paneTreeSplit(left, false, false, paneNewFrom(A.pane));
    const int k = (int)A.panes.size() - 1;
    {
        PaneOn on(k);
        navigate(right, 0, std::wstring());
    }
    if (!pairMake(left, A.panes[(size_t)k].id)) return; // una finestra del confronto senza confronto non ha senso: pairMake l'ha chiusa dicendo perché (cmpWinClose)
    cmpOn();
}

// Dal layout: barra laterale e anteprima restano chiuse, senza toccare ciò che dice impostazioni.txt per le altre
// finestre (appSettingsText scrive com'erano nel file). Prima che il file sia arrivato (cmpLoaded) niente: le chiavi
// cambiate rispetto all'avvio, che settingsLoaded rimette sopra il file, non devono includere queste due
static void cmpWinQuiet() {
    if (!A.cmpWin || !A.cmpLoaded) return;
    A.sidebar.visible = false;
    for (size_t k = 0; k < A.panes.size(); k++) paneSt((int)k).prevOpen = false;
}

// L'interruttore «Per contenuto» nella barra in fondo del riquadro di destra, prima dei contatori (DESIGN §7, "Confrontare"): la
// scritta e la pillola di drawSwitch, col fondo dei pulsanti della barra sotto il mouse; è l'impostazione
// confronto_contenuto (cmpContentCommand). Disegnato da destra: dà il bordo destro libero
// per ciò che viene prima (il filtro). È della finestra, come ▯: il clic vale anche nel riquadro non attivo, senza attivarlo
static float drawBarCmpSwitch(float right, float left, float y0, double dt) {
    if (!A.cmpWin || !A.lastPane) return right;
    A.cmpSwW = 0; // senza posto non si clicca (solo il riquadro che lo disegna: i campi sono della finestra)
    const wchar_t* t = L"Per contenuto";
    int n = (int)wcslen(t);
    const float pad = px(ui::GAP_S), sw = px(ui::SWITCH_W);
    float tw = (float)textWidth(t, n);
    // Il riquadro stretto: prima ci vogliono i conteggi e la vista (right è già dopo di loro). Senza posto l'etichetta
    // va via e resta la pillola (il tooltip la dice), e se non ci sta nemmeno quella niente: non sporge sulla barra accanto
    const float barW = px(ui::GAP_M) + 1 + px(ui::GAP_L);
    if (pad + tw + pad + sw + pad + barW > right - left) { n = 0; tw = 0; }
    if (pad + sw + pad + barW > right - left) return right;
    const float w = n ? pad + tw + pad + sw + pad : pad + sw + pad, x = right - w;
    const float fy = y0 + px(ui::GAP_XS), fh = A.statusH - px(ui::GAP_XS) * 2;
    hoverFadeUpdate(A.cmpSwHoverFade, A.cmpSwHover ? 0 : -1, dt);
    const float ha = hoverAlpha(A.cmpSwHoverFade, 0);
    if (ha > 0) rrect(x, fy, w, fh, px(ui::R_S), fadeA(C_HOVER, ha));
    if (n) drawText(x + pad, y0 + floorf((A.statusH - F.lineH) * 0.5f), t, n, C_DIM);
    drawSwitch(x + pad + (n ? tw + pad : 0.0f), y0, A.statusH, A.cmpByContent, A.cmpSwAnim, dt, 1.0f);
    A.cmpSwX = x; A.cmpSwY = y0; A.cmpSwW = w; A.cmpSwH = A.statusH;
    const float bar = x - px(ui::GAP_M);
    rect(bar, fy + px(ui::GAP_XS), 1, fh - px(ui::GAP_XS) * 2, C_LINE); // come la barretta della vista
    return bar - px(ui::GAP_L);
}

static bool cmpSwitchAt(int x, int y) {
    return A.cmpWin && A.cmpSwW > 0 && x >= A.cmpSwX && x < A.cmpSwX + A.cmpSwW && y >= A.cmpSwY && y < A.cmpSwY + A.cmpSwH;
}

// L'avanzamento del lavoro lungo nella barra in fondo del riquadro di destra, a sinistra dell'interruttore (DESIGN §7,
// "Confrontare"): «3 di 10 cartelle · 12.400 file», senza cartelle «1.200 di 4.000 file», senza «Per contenuto» solo le
// cartelle; dopo LOADING_AFTER, finché c'è qualcosa in calcolo. Se non ci sta si accorcia a «3 di 10», poi sparisce.
// La larghezza è quella con tutte le cifre più larghe e, per i file dentro le cartelle (il totale non si conosce),
// almeno quattro cifre: il filtro, che si adatta a ciò che resta, non balla. Dà il bordo destro libero
static float drawBarCmpProgress(float right, float left, float y0) {
    if (!A.cmpWin || !A.lastPane || !A.pair.cmpBusy || A.pair.cmpDeepFrom <= 0 || nowMs() - A.pair.cmpDeepFrom < ui::LOADING_AFTER
        || !cmpProgressLive())
        return right;
    const uint32_t nDirs = A.pair.cmpProgDirs, nFiles = A.pair.cmpProgFiles;
    std::wstring shortT, shortShape, full, fullShape;
    if (nDirs) {
        const std::wstring total = withThousands(nDirs), word = nDirs == 1 ? L" cartella" : L" cartelle";
        shortT = withThousands(A.pair.cmpDeepDirs) + L" di " + total;
        shortShape = total + L" di " + total;
        full = shortT + word;
        fullShape = shortShape + word;
        if (A.cmpByContent) {
            full += L" \x00B7 " + withThousands(A.pair.cmpDeepPairs) + L" file";
            fullShape += L" \x00B7 " + withThousands(std::max<uint64_t>(A.pair.cmpDeepPairs, 1000)) + L" file";
        }
    } else {
        const std::wstring total = withThousands(nFiles);
        shortT = withThousands(A.pair.cmpDeepPairs) + L" di " + total;
        shortShape = total + L" di " + total;
        full = shortT + L" file";
        fullShape = shortShape + L" file";
    }
    const std::wstring* t = &full;
    float w = digitsWidth(fullShape.c_str(), (int)fullShape.size());
    // Il posto è il testo più lo stacco che lo separa da ciò che sta a sinistra (il filtro)
    if (w + px(ui::GAP_L) > right - left) {
        t = &shortT;
        w = digitsWidth(shortShape.c_str(), (int)shortShape.size());
        if (w + px(ui::GAP_L) > right - left) return right;
    }
    drawText(right - textWidth(t->c_str(), (int)t->size()), y0 + floorf((A.statusH - F.lineH) * 0.5f), *t, C_DIM);
    return right - w - px(ui::GAP_L);
}

// --- la colonna di mezzo (DESIGN §7, "Confrontare") ---------------------------------------
//
// Lo stato di ogni riga è un glifo colorato in una colonna sola, tra i due riquadri, al posto del bordo (paneGap, panes.cpp): niente
// glifo per *uguale*, ≠ per *diverso* e *con differenze*, ◂ e ▸ dove la voce c'è solo a sinistra o a destra, ⋯ per *in calcolo*
// e ? per *non verificata*. Si disegna dal riquadro attivo: le sue righe (posti, anche quelli vuoti) sono le
// stesse alla stessa altezza dell'altro, e lo scorrimento è uno. L'intestazione è senza titolo, con la freccia dell'ordine e
// l'imbuto del filtro come le altre colonne (tableHeadDraw, del motore, con la sola colonna Stato); ordine, filtro e gruppi
// restano quelli di COL_STATE dei riquadri. I lati e il fondo sono suoi: nessuno dei due riquadri li disegna.

enum { CG_NONE, CG_DIFF, CG_LEFT, CG_RIGHT, CG_BUSY, CG_OVER };

// Dove sta la colonna: x e larghezza tra i due riquadri, y0 e y1 sono quelle della finestra. ok: la finestra ha la colonna
// (due riquadri affiancati nella finestra del confronto, anche prima che il confronto sia acceso)
struct CmpColGeom { float x = 0, w = 0, y0 = 0, y1 = 0; bool ok = false; };
static CmpColGeom cmpColGeom() {
    CmpColGeom g;
    if (!A.cmpWin || A.paneTree.empty()) return g;
    const PaneNode& d = A.paneTree[0];
    if (d.down || d.a < 0 || !paneIsCmpCol(0)) return g;
    const PaneNode& a = A.paneTree[(size_t)d.a];
    g.x = a.x + a.w;
    g.w = paneGap(0);
    g.y0 = d.y;
    g.y1 = d.y + d.h;
    g.ok = true;
    return g;
}

// Le colonne del motore per l'intestazione di mezzo: Stato, senza titolo e con i testi dei suoi tooltip, e Nome senza titolo
// (tableHeadDraw lo disegna sempre). Il resto delle definizioni non si usa: nessuna di quelle colonne ha larghezza.
// Allineata a destra: il motore dà il posto all'imbuto a sinistra del titolo e lo tiene fermo quando compare
static const TableCols& cmpColCols() {
    static const TableCols cols = [] {
        static TableColDef d[COL_COUNT];
        d[COL_NAME] = kColDefs[COL_NAME];
        d[COL_NAME].title = L"";
        d[COL_STATE] = kColDefs[COL_STATE];
        d[COL_STATE].title = L"";
        d[COL_STATE].right = true;
        return TableCols{ d, COL_COUNT, kColOrder, kColYield };
    }();
    return cols;
}

// La disposizione e l'intestazione della colonna di mezzo, per le funzioni del motore: Stato è l'unica colonna e occupa
// la colonna meno un margine per lato; il titolo di Nome (che non c'è) non ha posto
static void cmpColHead(const CmpColGeom& g, TableLayout& lay, TableHead& hd) {
    const float pad = px(ui::GAP_S);
    lay.colX[COL_STATE] = g.x + pad;
    lay.colWd[COL_STATE] = g.w - pad * 2;
    // nameEnd non oltre nameX: il motore non disegna il titolo di Nome
    hd = { g.x, g.x + g.w, A.bodyY, A.headH, A.bodyY + floorf((A.rowH - F.lineH) * 0.5f), 0.0f, 0.0f };
}

// Il glifo di una riga e lo stato che dice. vi: la voce nella vista del riquadro attivo, -1 se il posto è una riga vuota (la
// voce c'è solo nell'altro). leftHere: il riquadro attivo è quello di sinistra. onLeft: dove sta la voce, per ◂ e ▸
struct CmpColCell { int glyph = CG_NONE; uint8_t st = CMP_NONE; bool onLeft = false, ring = false; };
static CmpColCell cmpColCellOf(int vi, bool leftHere) {
    CmpColCell c;
    if (vi < 0) {
        c.st = CMP_ONLY;
        c.onLeft = !leftHere;
    } else {
        const uint32_t ei = A.view[(size_t)vi];
        c.st = cmpOf(A.cur, ei);
        c.onLeft = leftHere;
        if (!A.pair.cmpRings.empty() && cmpProgressLive()) {
            const double now = nowMs();
            for (const CmpRing& g : A.pair.cmpRings)
                if ((leftHere ? g.a : g.b) == ei && (g.live || now < g.from + ui::SPIN_PERIOD)) c.ring = true;
        }
    }
    switch (c.st) {
    case CMP_DIFF: case CMP_DIRDIFF: c.glyph = CG_DIFF; break;
    case CMP_ONLY: c.glyph = c.onLeft ? CG_LEFT : CG_RIGHT; break;
    case CMP_BUSY: c.glyph = CG_BUSY; break;
    case CMP_OVER: c.glyph = CG_OVER; break;
    }
    return c;
}

// Un carattere del testo, al centro della colonna (x, w) nella riga che comincia a y
static void cmpColChar(wchar_t ch, float x, float w, float y, uint32_t col) {
    float tw = (float)textWidth(&ch, 1);
    drawText(x + floorf((w - tw) * 0.5f), y + floorf((A.rowH - F.lineH) * 0.5f), &ch, 1, col);
}

static void cmpColGlyphDraw(int glyph, float x, float w, float y) {
    switch (glyph) {
    case CG_DIFF:  cmpColChar(L'\x2260', x, w, y, C_CMP_DIFF_G); break;
    case CG_LEFT:  drawUiIcon(x, y, w, A.rowH, IC_CARET_LEFT, C_CMP_ONLY_G); break;
    case CG_RIGHT: drawUiIcon(x, y, w, A.rowH, IC_CARET_RIGHT, C_CMP_ONLY_G); break;
    case CG_BUSY:  drawUiIcon(x, y, w, A.rowH, IC_MORE, C_FAINT); break;
    case CG_OVER:  cmpColChar(L'?', x, w, y, C_FAINT); break;
    }
}

// I posti visibili della lista del riquadro attivo e dove cadono: per disegnarli e per il tooltip. oy: lo scorrimento
// che sposta le righe (con la dissolvenza d'ingresso della lista, come drawListItems)
template <class Fn> static void cmpColEachRow(Fn&& fn) {
    float ox, oy;
    scrollOffset(ox, oy);
    oy -= floorf((1 - A.listFade) * px(ui::LIST_ENTER_DY));
    int s0, s1;
    tableSlotsInSpan(A, lines(), oy, oy + viewLen(), s0, s1);
    const bool leftHere = !cmpHereSecond();
    for (int s = s0; s < s1; s++)
        fn(cmpColCellOf(tableSlotItem(A, lines(), s), leftHere), A.listTop + tableSlotAlong(A, lines(), s) - oy);
}

// La colonna c'è e il confronto è acceso: l'intestazione e i glifi hanno senso (prima, solo il fondo)
static bool cmpColLive() { return A.zoom == ZOOM_DETAILS && cmpHere(); }

// Il disegno della colonna di mezzo: quanto costa a ogni frame (F12), perché i glifi sono uno per riga visibile e la
// colonna non ha altra misura sua. Scrive nel registro se un solo frame supera la soglia dei messaggi
struct CmpColTime {
    double t0 = nowMs();
    ~CmpColTime() {
        A.pair.cmpColMs = nowMs() - t0;
        if (A.pair.cmpColMs > A.pair.cmpColMax) A.pair.cmpColMax = A.pair.cmpColMs;
        if (A.pair.cmpColMs > ui::LOG_MSG) hitchLog("confronto: colonna di mezzo lenta", (uint32_t)A.view.size(), A.pair.cmpColMs);
    }
};

static void cmpColDraw(double dt) {
    const CmpColGeom g = cmpColGeom();
    if (!g.ok) return;
    CmpColTime colTime;
    const float x = g.x, w = g.w;
    // Il fondo, a fasce come quelle dei due riquadri: la fila delle schede (la barra del titolo), la riga del percorso,
    // l'intestazione, la lista e le barre in fondo
    rect(x, A.tabY, w, A.tabH, C_TABBAR);
    rect(x, A.tabY + A.tabH - 1, w, 1, C_LINE);
    rect(x, A.pathY, w, A.topH, C_BAR);
    rect(x, A.pathY + A.topH - 1, w, 1, C_LINE);
    rect(x, A.bodyY, w, A.headH, C_HEADER);
    rect(x, A.bodyY + A.headH - 1, w, 1, C_LINE);
    rect(x, A.listTop, w, A.listH, C_BG);
    drawBarBand(x, x + w, A.footY - A.statusH, A.statusH);
    if (A.timesH > 0) drawBarBand(x, x + w, A.footY - A.statusH - A.timesH, A.timesH);
    if (cmpColLive()) {
        TableLayout lay;
        TableHead hd;
        cmpColHead(g, lay, hd);
        tableHeadDraw(cmpColCols(), lay, A.cmpColWin, A, hd, 0, true, colFltMenu(), dt);
        if (A.cur && A.listH > 0) {
            clipBegin(x, A.listTop, x + w, A.listTop + A.listH);
            const float ringD = floorf(FI.lineH * ui::SPIN_SIZE);
            // L'anello solo dove si vede (DESIGN comune §5): a finestra ridotta o nascosta il motore non chiede frame
            // (animating() in core/loop.cpp), quindi qui non serve altro controllo
            cmpColEachRow([&](const CmpColCell& c, float y) {
                const float cy = y + A.rowH * 0.5f;
                if (c.ring && cy >= A.listTop && cy < A.listTop + A.listH) drawSpinner(x + w * 0.5f, cy, ringD, C_DIM);
                else if (c.glyph) cmpColGlyphDraw(c.glyph, x, w, y);
            });
            // Entrando in una cartella i glifi si dissolvono come le righe dei lati (la stessa copertura di drawListItems)
            if (A.listFade < 1) rect(x, A.listTop, w, A.listH, fadeA(C_BG, (1 - A.listFade) * ui::LIST_ENTER_COVER));
            clipEnd();
        }
    }
    // I due lati, sopra tutto: come il bordo tra due riquadri (C_SEL_EDGE mentre si trascina)
    const uint32_t lc = A.paneDrag == 0 ? C_SEL_EDGE : C_LINE;
    rect(x, g.y0, 1, g.y1 - g.y0, lc);
    rect(x + w - 1, g.y0, 1, g.y1 - g.y0, lc);
}

static int cmpColAt(int x, int y) {
    const CmpColGeom g = cmpColGeom();
    if (!g.ok || !cmpColLive() || x < g.x || x >= g.x + g.w) return CMC_NONE;
    if (y >= A.bodyY && y < A.listTop) return CMC_HEAD;
    if (y >= A.listTop && y < A.listTop + A.listH) return CMC_ROW;
    return CMC_NONE;
}

// L'imbuto dell'intestazione di mezzo sotto il punto: COL_STATE o -1
static int cmpColGlyphAt(int x, int y) {
    const CmpColGeom g = cmpColGeom();
    TableLayout lay;
    TableHead hd;
    cmpColHead(g, lay, hd);
    return tableGlyphAt(cmpColCols(), lay, A.cmpColWin, A, hd, x, y, 0, colFltMenu());
}

static bool cmpColHover(int x, int y) {
    const bool head = cmpColAt(x, y) == CMC_HEAD;
    TableWin& w = A.cmpColWin;
    bool changed = false;
    const int fh = head ? COL_STATE : -1;
    if (fh != w.colFltHead) { w.colFltHead = fh; changed = true; }
    const int fg = head ? cmpColGlyphAt(x, y) : -1; // dopo colFltHead: se l'imbuto si vede ne dipende (tableGlyphShown)
    if (fg != w.colFltGlyph) { w.colFltGlyph = fg; changed = true; }
    if (changed) A.dirty = true;
    return changed;
}

static bool cmpColDown(int x, int y) {
    if (cmpColAt(x, y) != CMC_HEAD) return false;
    tipHide();
    if (cmpColGlyphAt(x, y) >= 0) {
        TableLayout lay;
        TableHead hd;
        cmpColHead(cmpColGeom(), lay, hd);
        menuOpenFilter(COL_STATE, tableGlyphBox(cmpColCols(), lay, A, hd, COL_STATE, 0).x); // il filtro per stato
    } else {
        colSortClick(COL_STATE);
    }
    return true;
}

static bool cmpColMenu(int x, int y) {
    if (cmpColAt(x, y) != CMC_HEAD) return false;
    if (A.cur) menuOpenGroup((float)x, (float)y); // la colonna di mezzo non ha colonne da mostrare: solo i gruppi, che senza cartella non ci sono
    return true;
}

// Il tooltip sotto il punto: l'intestazione (titolo e imbuto, del motore, con la colonna Stato) o un glifo (l'indice dice lo
// stato e dove sta la voce, cmpColTipTitle). true se il punto è della colonna, anche senza tooltip (una riga uguale)
static bool cmpColTip(int x, int y, int& kind, int& index) {
    const int at = cmpColAt(x, y);
    if (at == CMC_NONE) return false;
    if (at == CMC_HEAD) {
        kind = cmpColGlyphAt(x, y) >= 0 ? TIP_TABLE_COLFILTER : TIP_TABLE_SORT;
        index = COL_STATE;
        return true;
    }
    cmpColEachRow([&](const CmpColCell& c, float ry) {
        if (c.glyph && y >= ry && y < ry + A.rowH) { kind = TIP_CMPSTATE; index = c.st | (c.onLeft ? 0 : 0x100) | (c.ring ? 0x200 : 0); }
    });
    return true;
}

// Lo stato per parola, nel titolo del tooltip, e sotto che cosa vuol dire (note, se non nullptr)
static std::wstring cmpColTipTitle(int index, std::wstring* note) {
    const uint8_t st = (uint8_t)(index & 0xFF);
    const bool onLeft = (index & 0x100) == 0;
    std::wstring n;
    std::wstring t;
    switch (st) {
    case CMP_DIFF:
        t = L"Diverso";
        n = A.cmpByContent ? L"I byte dei due file non sono gli stessi" : L"Dimensione o data di modifica non sono le stesse";
        break;
    case CMP_DIRDIFF: t = L"Con differenze"; n = L"La cartella c'è da tutte e due le parti, ma dentro non è uguale"; break;
    case CMP_ONLY:    t = onLeft ? L"Solo a sinistra" : L"Solo a destra"; n = L"Dall'altra parte non c'è"; break;
    case CMP_BUSY:
        if (index & 0x200) { // con l'anello: quella che si legge adesso
            t = L"In lettura";
            n = A.cmpByContent ? L"Si sta leggendo il contenuto" : L"Si sta guardando dentro la cartella";
        } else {
            t = L"In coda";
            n = L"Si legge dopo le altre";
        }
        break;
    case CMP_OVER:    t = L"Non verificata"; n = L"Non si è potuta controllare (troppo grande, lenta o illeggibile)"; break;
    }
    if (note) *note = n;
    return t;
}
