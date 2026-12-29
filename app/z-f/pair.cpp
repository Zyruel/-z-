// [z]f — due riquadri collegati navigano insieme: i due lati della finestra del confronto (DESIGN §7,
// "Confrontare").
//
// Il collegamento lo fa solo la finestra del confronto, alla nascita (cmpWinSetup, compare.cpp): il doppio
// clic su una cartella, Indietro, Avanti e Su dell'uno portano l'altro alla cartella corrispondente.
// "Corrispondente" è lo stesso percorso relativo alla radice, cioè la cartella di partenza di ognuno; non si
// esce dalla radice (cmpWinStays) e il collegamento non si scioglie da sé: la finestra non ha schede né riquadri che si
// chiudono, quindi pairCheck (rete di sicurezza, in pairNavigated) non scatta mai. Non si salva e non si riapre: una
// riga "collegati=" di un schede.txt o di un profilo di prima si ignora (tabs.cpp).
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
}

// I due riquadri ci sono ancora, ognuno con la scheda di quando si è collegato? Rete di sicurezza di pairNavigated: nella
// finestra del confronto nessun riquadro si chiude e nessuna scheda cambia (non ci sono schede)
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

// Un errore che deve restare quando la finestra se ne va (notice() sparirebbe con lei): l'avviso a comparsa del
// motore. Vive quanto il processo: chiusa l'ultima finestra sparisce con lui. Con l'aspetto passato lo usa anche chi
// non ha una finestra (il launcher)
static void popupError(const wchar_t* text, int fontPx, const std::wstring& face, bool animations) {
    PopupNoticeReq r;
    r.text = text;
    r.info = false;
    r.fontPx = fontPx;
    r.face = face;
    r.animations = animations;
    popupNoticeShow(r); // false: il thread non parte, e non si dice niente (nel registro lo scrive il motore)
}
static void popupError(const wchar_t* text) { popupError(text, F.px, F.face, UI.animations); }

// La finestra del confronto non può restare com'è (una cartella di partenza sparita o rinominata da fuori, il
// collegamento che non riesce): si chiude, e il perché lo dice popupError. DESIGN §7, «Confrontare». Una volta sola
static void cmpWinClose(const wchar_t* why) {
    if (!A.cmpWin || A.cmpClosing) return;
    A.cmpClosing = true;
    popupError(why);
    PostMessageW(A.hwnd, WM_CLOSE, 0, 0);
}
// Una cartella di partenza non c'è più (eliminata, spostata o rinominata da fuori). Il testo è corto di
// proposito: l'avviso del motore è largo 420 px e un testo più lungo si taglia (a 100%, 175% e 200%)
static void cmpWinFolderGone() { cmpWinClose(L"Il confronto si chiude: una cartella non c'è più"); }

// Una navigazione del riquadro di App è arrivata (onListing): se è collegato, l'altro la segue; se la
// cartella è fuori dalla radice, la finestra del confronto si chiude con un avviso. select: la voce che la cartella
// seleziona all'arrivo, per averla anche dall'altro lato (salendo, la cartella da cui si viene)
static void pairNavigated(const std::wstring& select) {
    if (!A.pair.on || g_inPane || !A.cur) return;
    int me = pairSideOf(pairHereId());
    if (me < 0) return;
    A.pair.following[me] = false; // la sua lettura è finita
    // Copie: dentro il PaneOn che segue App è l'altro riquadro, e i riferimenti a A.cur o a A.pendingSelect
    // puntano ai suoi campi
    const std::wstring path = A.cur->path, sel = select;
    int ok = paneIndex(A.pair.pane[1 - me]);
    if (ok < 0 || pairTabId(A.pane) != A.pair.tab[me]) { pairCheck(); return; }
    std::wstring& root = A.pair.root[me];
    if (A.pair.rootAsked[me]) { // la prima lista del lato: la radice prende la sua forma, salvo che sia una cartella più su (la chiesta non c'è più)
        A.pair.rootAsked[me] = false;
        if (!samePath(path, root) && !insidePath(root, path)) root = path;
    }
    // Fuori dalla radice non si va da soli (cmpWinStays): se la lista è arrivata lì, è il disco che ha portato più su
    // la cartella di partenza (eliminata, spostata, rinominata da fuori): il confronto non ha più senso (DESIGN §7)
    if (!samePath(path, root) && !insidePath(path, root)) {
        cmpWinFolderGone();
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

// Lega i riquadri a e b (Pane::id) nelle cartelle in cui sono: le radici. true se si collega; se no la finestra del
// confronto si chiude dicendo perché (cmpWinClose)
static bool pairMake(uint32_t a, uint32_t b) {
    int k[2] = { paneIndex(a), paneIndex(b) };
    if (k[0] < 0 || k[1] < 0 || k[0] == k[1]) {
        cmpWinClose(L"Il confronto non si apre: un riquadro non c'è più");
        return false;
    }
    std::wstring root[2];
    bool asked[2] = {};
    for (int s = 0; s < 2; s++) {
        const PaneState& st = paneSt(k[s]);
        if (st.loading) { root[s] = st.loadPath; asked[s] = true; }
        else if (st.cur) root[s] = st.cur->path;
        else {
            cmpWinClose(L"Il confronto non si apre: una delle due cartelle non si è potuta aprire");
            return false;
        }
        if (root[s].empty()) { // Questo PC non è una cartella con dei percorsi relativi
            cmpWinClose(L"Il confronto non si apre: Questo PC non è una cartella");
            return false;
        }
    }
    cmpOff(); // un collegamento che c'era si perde col suo confronto: senza, il conto delle finestre col confronto (g_cmpOnWins) resterebbe acceso
    A.pair = PairState();
    A.pair.on = true;
    for (int s = 0; s < 2; s++) {
        A.pair.pane[s] = s ? b : a;
        A.pair.tab[s] = pairTabId(k[s]);
        A.pair.root[s] = root[s];
        A.pair.rootAsked[s] = asked[s];
    }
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
