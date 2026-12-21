// [z]f — due riquadri collegati navigano insieme (DESIGN §10, "Confronto tra cartelle e navigazione
// collegata").
//
// Un comando (M_PAIR) lega il riquadro attivo a un altro: il doppio clic su una cartella, Indietro,
// Avanti e Su dell'uno portano l'altro alla cartella corrispondente. "Corrispondente" è lo stesso
// percorso relativo alla radice, cioè la cartella di ognuno di quando si è collegato. Uscire dalla
// radice (sopra, un'altra unità, un preferito, un percorso scritto), chiudere uno dei due riquadri o
// cambiarne la scheda scioglie il collegamento con un avviso (notice) e basta: il comando lo ricrea.
//
// Il nome del modulo non è "link": in [z]f i collegamenti sono i .lnk (links.cpp, lnk.cpp).
//
// Il lavoro è tutto sul thread UI e senza disco: il seguito è una navigazione normale (navigate)
// dell'altro riquadro, che legge su un thread con la sua generazione. Sta in onListing, dove una
// cartella nuova è arrivata, quindi vale per ogni modo di aprirla; la lettura chiesta da qui è
// "lenient" (ListRequest): una cartella che dall'altro lato non c'è dà un elenco vuoto "manca" e il
// collegamento resta. Nessun rimbalzo: l'altro riquadro, arrivato dove doveva, trova il primo già lì.

// Il riquadro nei campi di App, anche dentro un PaneOn (paneActiveId è invece quello attivo vero)
static uint32_t pairHereId() { return A.panes[(size_t)A.pane].id; }

// 0 o 1: quale dei due è il riquadro id; -1 se non è collegato
static int pairSideOf(uint32_t id) {
    if (!A.pair.on) return -1;
    return A.pair.pane[0] == id ? 0 : A.pair.pane[1] == id ? 1 : -1;
}

static bool pairOn(int k) { return k >= 0 && k < (int)A.panes.size() && pairSideOf(A.panes[(size_t)k].id) >= 0; }

// La scheda attiva del riquadro k (quello attivo ha le sue schede nei campi di App)
static uint32_t pairTabId(int k) {
    const PaneState& s = paneSt(k);
    return s.tabs[(size_t)s.tab].id;
}

// Un avviso nel riquadro paneId, attivo o no (DESIGN §7, "Avvisi dei riquadri"): quello che resta, o quello
// che è uscito dalla radice. Chiuso, o dentro un PaneScope (nessuno scambio), va al riquadro di App
static void pairNoticeOn(uint32_t paneId, const wchar_t* text) {
    PaneOn on(paneIndex(paneId));
    notice(text, true);
}

// Il collegamento è sciolto: why dice perché, nel riquadro noticePane (nullptr: l'avviso lo dà chi chiama)
static void pairBreak(const wchar_t* why, uint32_t noticePane) {
    cmpOff(); // il confronto è sopra il collegamento: se ne va con lui (prima, finché i due riquadri si trovano ancora)
    A.pair.on = false;
    A.pair.following[0] = A.pair.following[1] = false;
    A.pair.root[0].clear();
    A.pair.root[1].clear();
    if (why) pairNoticeOn(noticePane, why);
    sessionTouch(); // schede.txt non ha più il collegamento
}

// "Collega a…" aspetta il clic sul riquadro? Solo finché dura l'avviso che lo dice: dopo, un clic è solo
// un clic, e il comando o Esc non trovano una scelta scaduta da annullare
static bool pairPicking() {
    if (A.pair.picking && nowMs() > A.pair.pickUntil) A.pair.picking = false;
    return A.pair.picking;
}

// I due riquadri ci sono ancora, ognuno con la scheda di quando si è collegato? Chiamata dove un riquadro
// o una scheda cambiano (tabActivate, tabClose, paneClose, il trascinamento di una scheda)
static void pairCheck() {
    if (!A.pair.on) return;
    for (int s = 0; s < 2; s++) {
        if (paneIndex(A.pair.pane[s]) < 0) {
            pairBreak(L"Riquadri scollegati: l'altro riquadro è stato chiuso", A.pair.pane[1 - s]);
            return;
        }
    }
    for (int s = 0; s < 2; s++) {
        if (pairTabId(paneIndex(A.pair.pane[s])) != A.pair.tab[s]) {
            pairBreak(L"Riquadri scollegati: è cambiata la scheda", A.pair.pane[s]);
            return;
        }
    }
}

// La cartella dell'altro lato che corrisponde a path del lato me: la sua radice più il percorso relativo
// a quella di me. path sta dentro la radice di me (o è lei). Solo testo, niente disco
static std::wstring pairTarget(const std::wstring& path, int me) {
    const std::wstring& rm = A.pair.root[me];
    const std::wstring& ro = A.pair.root[1 - me];
    if (samePath(path, rm)) return ro;
    size_t n = rm.size(), m = ro.size();
    while (n > 0 && rm[n - 1] == L'\\') n--;
    while (m > 0 && ro[m - 1] == L'\\') m--;
    return ro.substr(0, m) + path.substr(n); // path[n] è il '\' che insidePath ha già verificato
}

// Una navigazione del riquadro di App è arrivata (onListing): se è collegato, l'altro la segue; se la
// cartella è fuori dalla radice, il collegamento si scioglie. select: la voce che la cartella
// seleziona all'arrivo, per averla anche dall'altro lato (salendo, la cartella da cui si viene)
static void pairNavigated(const std::wstring& select) {
    if (!A.pair.on || g_inPane || !A.cur) return;
    int me = pairSideOf(pairHereId());
    if (me < 0) return;
    A.pair.following[me] = false; // la sua lettura è finita
    // Copie: dentro il PaneOn che segue App è l'altro riquadro, e i riferimenti a A.cur o a A.pendingSelect
    // puntano ai suoi campi
    const std::wstring path = A.cur->path, sel = select;
    const uint32_t here = pairHereId();
    int ok = paneIndex(A.pair.pane[1 - me]);
    if (ok < 0 || pairTabId(A.pane) != A.pair.tab[me]) { pairCheck(); return; }
    const std::wstring& root = A.pair.root[me];
    if (!samePath(path, root) && !insidePath(path, root)) {
        if (A.cmpWin) return; // il collegamento qui non si scioglie (DESIGN §10): una cartella sparita, che porta più su, lascia il lato com'è
        if (A.note.text.empty()) {
            pairBreak(L"Riquadri scollegati: si è usciti dalla cartella di partenza", here);
        } else {
            // Un avviso che spiega questo cambio di cartella (la cartella è sparita) resta in primo piano:
            // lo scioglimento gli si accoda
            const std::wstring t = A.note.text + L" · riquadri scollegati";
            const bool info = A.note.info;
            const uint32_t icon = A.note.icon;
            pairBreak(nullptr, here);
            notice(t, info, icon);
        }
        return;
    }
    const std::wstring target = pairTarget(path, me);
    const PaneState& os = paneSt(ok);
    if (os.loading) {
        // Sta aprendo già la cartella giusta, o una che ha chiesto lui: non gliela si porta via. Una che
        // aveva chiesto il collegamento invece si sostituisce (due navigazioni di fila: vale l'ultima)
        if (samePath(os.loadPath, target) || !A.pair.following[1 - me]) return;
    } else if (os.cur && samePath(os.cur->path, target)) {
        return; // già lì: anche l'arrivo dell'altro lato, che qui non rimbalza
    }
    {
        PaneOn on(ok);
        PairFollow follow;
        navigate(target, 1, sel);
    }
    A.pair.following[1 - me] = true;
}

// Il riquadro di App naviga per conto suo (navigate): la sua lettura non è più quella del collegamento
static void pairNavStart() {
    if (!A.pair.on) return;
    int s = pairSideOf(pairHereId());
    if (s >= 0) A.pair.following[s] = false;
}

// Lega i riquadri a e b (Pane::id) nelle cartelle in cui sono: le radici. true se si collega
static bool pairMake(uint32_t a, uint32_t b) {
    int k[2] = { paneIndex(a), paneIndex(b) };
    if (k[0] < 0 || k[1] < 0 || k[0] == k[1]) {
        notice(L"Impossibile collegare: un riquadro non c'è più", true);
        return false;
    }
    std::wstring root[2];
    for (int s = 0; s < 2; s++) {
        const PaneState& st = paneSt(k[s]);
        if (st.loading) root[s] = st.loadPath;
        else if (st.cur) root[s] = st.cur->path;
        else {
            notice(L"Impossibile collegare: un riquadro non ha ancora una cartella", true);
            return false;
        }
        if (root[s].empty()) { // Questo PC non è una cartella con dei percorsi relativi
            notice(L"Impossibile collegare: Questo PC non è una cartella", true);
            return false;
        }
    }
    cmpOff(); // un collegamento che c'era (con 3 o più riquadri, tra altri due) si perde col suo confronto: senza, il conto delle finestre col confronto (g_cmpOnWins) resterebbe acceso
    A.pair = PairState();
    A.pair.on = true;
    for (int s = 0; s < 2; s++) {
        A.pair.pane[s] = s ? b : a;
        A.pair.tab[s] = pairTabId(k[s]);
        A.pair.root[s] = root[s];
    }
    if (!A.cmpWin) notice(L"Riquadri collegati: navigano insieme", true); // la finestra del confronto nasce così: niente da dire
    sessionTouch();
    return true;
}

// Nella finestra del confronto non si esce dalle due cartelle di partenza (DESIGN §10): Su, un segmento del percorso,
// "Vai a", un clic su un'altra cartella non fanno niente. true: path sta dentro la radice del riquadro di App (o è lei),
// o non c'è un collegamento da rispettare. Da navigate, per le navigazioni dell'utente; quelle che il collegamento
// stesso porta all'altro lato (PairFollow) sono già dentro la sua radice
static bool cmpWinStays(const std::wstring& path) {
    if (!A.cmpWin || !A.pair.on) return true;
    const int me = pairSideOf(pairHereId());
    if (me < 0) return true;
    const std::wstring& root = A.pair.root[me];
    return samePath(path, root) || insidePath(path, root);
}

// M_PAIR: collega il riquadro attivo a un altro, o lo scollega se lo è già (lo stesso comando, DESIGN §10).
// Con due soli riquadri collega subito, con più di due aspetta il riquadro da collegare (pairPicked)
static void pairCommand() {
    if (g_inPane) { g_paneAfter.push_back([] { pairCommand(); }); return; } // App è l'anteprima (PaneScope): all'uscita
    if (g_paneOther) return; // un comando dell'utente non arriva mai dentro un PaneOn: nessun avviso da dare
    const uint32_t me = pairHereId();
    if (pairPicking()) { pairPickCancel(); return; }
    if (pairSideOf(me) >= 0) {
        pairBreak(L"Riquadri scollegati", me);
        return;
    }
    if (A.panes.size() < 2) { paneOnlyOneNotice(); return; }
    if (A.panes.size() == 2) {
        pairMake(me, A.panes[A.pane == 0 ? 1 : 0].id);
        return;
    }
    A.pair.picking = true;
    A.pair.pickFrom = me;
    A.pair.pickPanes = A.panes.size();
    A.pair.pickUntil = nowMs() + ui::NOTICE_INFO; // quanto resta l'avviso che lo dice: dopo, un clic è solo un clic
    notice(L"Clic sul riquadro da collegare (Esc: annulla)", true);
}

// Un riquadro è diventato attivo (paneActivate): è quello che "Collega a…" aspettava
static void pairPicked() {
    if (!pairPicking()) return; // scaduta: quel clic è solo un clic
    A.pair.picking = false;
    // Un riquadro diviso o chiuso nel frattempo (anche un trascinamento che ne crea uno): non è quello scelto
    if (A.panes.size() != A.pair.pickPanes) { notice(L"Collegamento annullato", true); return; }
    pairMake(A.pair.pickFrom, pairHereId());
}

// Esc: "Collega a…" non aspetta più. true se aspettava (Esc non fa altro)
static bool pairPickCancel() {
    if (!pairPicking()) return false;
    A.pair.picking = false;
    notice(L"Collegamento annullato", true);
    return true;
}

// --- salvare e riaprire (tabs.cpp, panes.cpp) --------------------------------------------------------

// La riga di una finestra con più riquadri: i due per numero d'ordine tra le foglie (da 1, come
// "riquadro=") e le due radici, separate da '|' (che in un percorso non c'è). Vuota senza collegamento
static std::string pairText(const std::vector<uint32_t>& leaves) {
    if (!A.pair.on) return std::string();
    int n[2] = { 0, 0 };
    for (size_t k = 0; k < leaves.size(); k++)
        for (int s = 0; s < 2; s++) if (leaves[k] == A.pair.pane[s]) n[s] = (int)k + 1;
    if (!n[0] || !n[1]) return std::string();
    return "collegati=" + std::to_string(n[0]) + "|" + std::to_string(n[1]) + "|" + toUtf8(A.pair.root[0]) + "|" +
           toUtf8(A.pair.root[1]) + "\r\n";
}

// Il collegamento salvato in L, dopo che i riquadri sono tornati (ids: i loro Pane::id, nell'ordine di L.panes).
// Torna solo se la scheda attiva di ognuno è dentro la sua radice: un file scritto male, o cambiato a mano,
// non lega due cartelle che non si corrispondono
static void pairRestore(const SavedLayout& L, const std::vector<uint32_t>& ids) {
    const SavedPair& sp = L.pair;
    if (sp.a < 1 || sp.b < 1 || sp.a == sp.b || sp.a > (int)ids.size() || sp.b > (int)ids.size()) return;
    const size_t k[2] = { (size_t)sp.a - 1, (size_t)sp.b - 1 };
    const std::wstring* root[2] = { &sp.rootA, &sp.rootB };
    int idx[2];
    for (int s = 0; s < 2; s++) {
        if (k[s] >= L.panes.size() || root[s]->empty()) return;
        const SavedPane& p = L.panes[k[s]];
        if (p.active < 0 || p.active >= (int)p.tabs.size()) return;
        const std::wstring& path = p.tabs[(size_t)p.active].path;
        if (!samePath(path, *root[s]) && !insidePath(path, *root[s])) return;
        idx[s] = paneIndex(ids[k[s]]);
        if (idx[s] < 0) return;
    }
    A.pair = PairState();
    A.pair.on = true;
    for (int s = 0; s < 2; s++) {
        A.pair.pane[s] = ids[k[s]];
        A.pair.tab[s] = pairTabId(idx[s]);
        A.pair.root[s] = *root[s];
    }
}
