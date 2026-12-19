// [z]f — il confronto tra due cartelle collegate: lo stato di ogni voce (DESIGN §10, "Confronto tra
// cartelle e navigazione collegata").
//
// Sopra il collegamento (pair.cpp) un secondo comando (M_COMPARE) accende il confronto: ogni voce dei due
// riquadri è "uguale", "diversa" o "solo qui". Lo stato sta in Listing::cmp (per indice di voce) e lo
// mostrano la colonna Stato (columns.cpp) e la tinta della riga (render.cpp); ordine, gruppi e filtro
// "solo differenze" passano dai menu delle colonne come per le altre.
//
// Uguale = stesso nome, e per un file stessa dimensione e data di modifica entro 2 s (FAT le arrotonda);
// una cartella presente da tutte e due le parti è uguale per nome (le differenze al suo interno sono ancora
// da fare). Si legge solo ciò che c'è già nelle due liste: niente disco.
//
// Il lavoro è su un thread (principio 3; l'unione costa circa 2 ms a 100.000 voci per lato, ARCHITETTURA,
// "Confronto di due riquadri collegati"): il thread UI copia ciò che serve delle due liste (voci, chiavi e nomi minuscoli: le liste si
// liberano sul thread UI mentre il thread legge), il thread le unisce per nome e consegna lo stato di ogni
// voce con WM_APP_COMPARE e la generazione della richiesta; un risultato superato, o di una lista che
// intanto è stata riletta, si scarta (quella nuova ne chiede un altro: cmpListingArrived).

// Il confronto è acceso per il riquadro di App? Non per l'anteprima di una cartella (PaneScope: App è la
// sua lista, e il riquadro che la ospita non è collegato a lei)
static bool cmpHere() { return A.pair.on && A.pair.compare && !g_inPane && pairSideOf(pairHereId()) >= 0; }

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
struct CmpReq { HWND hwnd = nullptr; uint64_t gen = 0; CmpSide s[2]; };
struct CmpRes {
    uint64_t gen = 0;
    uint64_t id[2] = {};
    std::vector<uint8_t> st[2];    // CMP_* di ogni voce, per indice di Entry
    double ms = 0;
};
ZF_WORK(WM_APP_COMPARE, CmpRes)

static inline bool cmpIsDir(const Entry& x) { return (x.attr & FILE_ATTRIBUTE_DIRECTORY) != 0; }

// Come keyCmp di listing.cpp, ma su due copie (CmpSide) e senza lo spareggio col nome. Cartelle prima, poi
// la chiave naturale del nome (lo stesso ordine di Listing::order per nome), senza lo
// spareggio col nome: due nomi con la stessa chiave ("e" ed "è") sono "dello stesso gruppo" e li distingue
// cmpMerge dal nome minuscolo, perché lo spareggio di order usa il nome com'è e quello dell'altra lista
// può andare in un altro ordine
static inline int cmpKeyCmp(const CmpSide& a, const Entry& x, const CmpSide& b, const Entry& y) {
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
// file, lo garantisce cmpKeyCmp)
static inline uint8_t cmpStateOf(const Entry& x, const Entry& y) {
    if (cmpIsDir(x)) return CMP_SAME;
    if (x.size != y.size) return CMP_DIFF;
    uint64_t d = x.mtime > y.mtime ? x.mtime - y.mtime : y.mtime - x.mtime;
    return d > ui::CMP_MTIME_TOL ? CMP_DIFF : CMP_SAME;
}

// L'unione: un passaggio sulle due liste per nome. Le voci senza una corrispondente restano "solo qui".
// Con la stessa chiave le voci dei due lati si abbinano per nome minuscolo, dentro il gruppo (quasi sempre
// una e una): l'ordine dentro il gruppo non conta
static void cmpMerge(const CmpSide& A_, const CmpSide& B_, std::vector<uint8_t>& sa, std::vector<uint8_t>& sb) {
    sa.assign(A_.e.size(), CMP_NONE);
    sb.assign(B_.e.size(), CMP_NONE);
    size_t i = 0, j = 0, na = A_.order.size(), nb = B_.order.size();
    while (i < na && j < nb) {
        const Entry& x = A_.e[A_.order[i]];
        const Entry& y = B_.e[B_.order[j]];
        int c = cmpKeyCmp(A_, x, B_, y);
        if (c < 0) { i++; continue; }
        if (c > 0) { j++; continue; }
        size_t i2 = i + 1, j2 = j + 1;
        while (i2 < na && cmpKeyCmp(A_, A_.e[A_.order[i2]], B_, y) == 0) i2++;
        while (j2 < nb && cmpKeyCmp(A_, x, B_, B_.e[B_.order[j2]]) == 0) j2++;
        for (size_t p = i; p < i2; p++) {
            uint32_t ia = A_.order[p];
            const Entry& xa = A_.e[ia];
            const wchar_t* na_ = A_.lower.data() + xa.nameOff;
            for (size_t q = j; q < j2; q++) {
                uint32_t ib = B_.order[q];
                if (sb[ib] != CMP_NONE) continue; // già abbinata
                if (wcscmp(na_, B_.lower.data() + B_.e[ib].nameOff) != 0) continue;
                sa[ia] = sb[ib] = cmpStateOf(xa, B_.e[ib]);
                break;
            }
        }
        i = i2;
        j = j2;
    }
    for (uint8_t& s : sa) if (s == CMP_NONE) s = CMP_ONLY;
    for (uint8_t& s : sb) if (s == CMP_NONE) s = CMP_ONLY;
}

static void cmpRun(std::unique_ptr<CmpReq> r) {
    double t0 = nowMs();
    for (int s = 0; s < 2; s++) if (!r->s[s].ordered) cmpOrder(r->s[s]);
    CmpRes* res = new CmpRes();
    res->gen = r->gen;
    res->id[0] = r->s[0].id;
    res->id[1] = r->s[1].id;
    cmpMerge(r->s[0], r->s[1], res->st[0], res->st[1]);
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
    out.ordered = s.sortCol == COL_NAME && !s.sortDesc && s.order.size() == l->e.size();
    if (out.ordered) out.order = s.order;
    return true;
}

static void cmpApplied();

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
        A.pair.cmpGen = workGen();
        A.pair.cmpN = 0; // F12 dice "in attesa delle due cartelle", non i numeri di prima
        bool any = false;
        for (int q = 0; q < 2; q++) {
            Listing* l = paneSt(k[q]).cur;
            if (l && !l->cmp.empty()) { std::vector<uint8_t>().swap(l->cmp); any = true; }
        }
        if (any) for (int q = 0; q < 2; q++) { PaneOn on(k[q]); cmpApplied(); }
        return;
    }
    r->hwnd = A.hwnd;
    r->gen = A.pair.cmpGen = workGen();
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

// Lo stato è arrivato nella lista del riquadro di App: ordine, filtro o gruppi per Stato cambiano. La
// tinta e il testo li legge il disegno da soli
static void cmpApplied() {
    double t0 = nowMs();
    if (A.sortCol == COL_STATE) resort();
    else if (A.colFilter.on(COL_STATE) || A.groupCol == COL_STATE) refilterQuiet();
    else return; // né ordine né filtro né gruppi per Stato: la tinta e il testo li legge il disegno
    A.dirty = true;
    double ms = nowMs() - t0;
    if (ms > ui::LOG_MSG) hitchLog("confronto: ordine o filtro per Stato lenti", (uint32_t)A.view.size(), ms);
}

// Una lista riletta (listReload) nasce senza stato: fino al nuovo risultato porta quello della lista che
// sostituisce, voce per voce per nome (le due letture hanno le voci nello stesso ordine: si cerca solo poco
// più avanti, come remapByName). Una voce cambiata tiene lo stato di prima per qualche frame, finché non
// arriva il risultato nuovo. Senza, il filtro per Stato la svuota per qualche frame, e con lei la
// selezione e lo scorrimento; la tinta e la colonna lampeggerebbero a ogni rilettura
static void cmpCarry(const Listing* old, Listing* l) {
    if (!old || old->cmp.empty() || !cmpHere()) return;
    l->cmp.assign(l->e.size(), (uint8_t)CMP_NONE);
    const size_t on = std::min(old->e.size(), old->cmp.size());
    const size_t kAhead = 32; // voci tolte di fila tra le due letture: oltre, le seguenti restano senza stato fino al risultato
    size_t j = 0;
    for (size_t i = 0; i < l->e.size() && j < on; i++) {
        const wchar_t* n = l->lowerName(l->e[i]);
        for (size_t k = j; k < on && k <= j + kAhead; k++) {
            if (wcscmp(n, old->lowerName(old->e[k]))) continue;
            l->cmp[i] = old->cmp[k];
            j = k + 1;
            break;
        }
    }
}

// Senza confronto lo Stato non c'è: niente ordine, filtro o gruppi per lui in nessuna scheda di nessun
// riquadro, e il layout senza la colonna. Fuori da ogni scambio di riquadri (da un messaggio)
static void cmpFixAll() {
    for (int k = 0; k < (int)A.panes.size(); k++) {
        PaneOn on(k);
        colHidden(COL_STATE);
        if (A.groupCol == COL_STATE) refilterQuiet();
    }
    layout();
    A.dirty = true;
}

// lParam nullptr: il confronto si è spento (cmpOff), si sistemano i riquadri
static void onCompare(CmpRes* raw) {
    std::unique_ptr<CmpRes> r(raw);
    if (!r) { if (!A.pair.compare) cmpFixAll(); return; } // riacceso prima che arrivasse: la colonna c'è, niente da sistemare
    if (!A.pair.on || !A.pair.compare || r->gen != A.pair.cmpGen) return;
    A.pair.cmpMs = r->ms;
    bool any = false;
    for (int s = 0; s < 2; s++) {
        int k = paneIndex(A.pair.pane[s]);
        if (k < 0) continue;
        Listing* l = paneSt(k).cur;
        if (!l || l->id != r->id[s]) continue; // riletta nel frattempo: la lista nuova ne ha chiesto un altro
        l->cmp = std::move(r->st[s]);
        PaneOn on(k);
        cmpApplied();
        any = true;
    }
    if (any) A.dirty = true;
}

// Il confronto si spegne, perché lo si è chiesto o perché il collegamento si scioglie (pairBreak). Qui il
// poco che si può fare da qualunque punto: un risultato in arrivo non vale più, gli stati si liberano; il
// resto (ordine, filtro, gruppi, layout dei riquadri) lo sistema un messaggio, fuori da ogni scambio
static void cmpOff() {
    if (!A.pair.compare) return;
    A.pair.compare = false;
    A.pair.cmpGen = workGen();
    for (int s = 0; s < 2; s++) {
        int k = paneIndex(A.pair.pane[s]);
        if (k >= 0 && paneSt(k).cur) std::vector<uint8_t>().swap(paneSt(k).cur->cmp);
    }
    PostMessageW(A.hwnd, WM_APP_COMPARE, 0, 0);
    A.dirty = true;
}

// M_COMPARE, Alt+C: acceso o spento, come "Collega a…" (un solo comando)
static void cmpCommand() {
    if (g_inPane) { g_paneAfter.push_back([] { cmpCommand(); }); return; } // App è l'anteprima (PaneScope): all'uscita
    if (g_paneOther) return;
    if (!pairOn(A.pane)) {
        notice(L"Impossibile confrontare: servono due riquadri collegati (Alt+L)", true);
        return;
    }
    if (A.pair.compare) { cmpOff(); return; }
    A.pair.compare = true;
    layout(); // la colonna Stato compare
    cmpStart();
    A.dirty = true;
}
