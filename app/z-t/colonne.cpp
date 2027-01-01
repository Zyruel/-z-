// [z]t — le colonne dei processi: il testo di una cella, i processi come righe della tabella del motore
// (ProcRows: ordine, valori per il filtro e per i gruppi), i gruppi con i loro totali, e i menu delle
// colonne, dei gruppi e del filtro di una colonna. Le regole: docs/z-t/DESIGN.md §4; la tabella, i
// gruppi e i menu sono del motore (core/table.h, table-cols.cpp, table-rows.cpp).

// --- il testo delle celle ----------------------------------------------------------------------------
// Uno zero si scrive vuoto (DESIGN §4), così l'occhio va su chi consuma. Ogni funzione scrive in buf
// (31 caratteri) e dà quanti ne ha scritti, 0 per una cella vuota
// Un numero con un decimale, il punto delle migliaia e la virgola (DESIGN comune §9): "1.234,5 MB"
static int procTenths(double v, const wchar_t* unit, wchar_t* buf) {
    uint64_t t = (uint64_t)llround(v * 10.0);
    int n = _snwprintf(buf, 31, L"%s,%u%s", withThousands(t / 10).c_str(), (unsigned)(t % 10), unit);
    return n < 0 ? 0 : n;
}
static int fmtCpu(double v, wchar_t* buf) { return v >= ui::DEC_MIN ? procTenths(v, L"", buf) : 0; } // sotto si scriverebbe 0,0
static int fmtMb(double bytes, wchar_t* buf) { return bytes >= ui::DEC_MIN * 1048576.0 ? procTenths(bytes / 1048576.0, L" MB", buf) : 0; }
static int fmtIo(double v, wchar_t* buf) {
    if (v >= 1048576.0 * 0.95) return procTenths(v / 1048576.0, L" MB/s", buf);
    if (v >= 512.0) { int n = _snwprintf(buf, 31, L"%.0f KB/s", v / 1024.0); return n < 0 ? 0 : n; }
    return 0;
}
static int fmtCount(uint64_t v, wchar_t* buf) {
    if (!v) return 0;
    int n = _snwprintf(buf, 31, L"%s", withThousands(v).c_str());
    return n < 0 ? 0 : n;
}

// L'ora di avvio: l'ora se è di oggi, altrimenti la data e l'ora
static int procStartText(const Proc& p, wchar_t* buf) {
    uint64_t c = procCreated(p);
    FILETIME ft = { (DWORD)c, (DWORD)(c >> 32) };
    SYSTEMTIME utc, st, now;
    // Il fuso e l'ora legale di quella data, non di adesso (come updLastText del motore)
    if (!FileTimeToSystemTime(&ft, &utc) || !SystemTimeToTzSpecificLocalTime(nullptr, &utc, &st)) return 0;
    GetLocalTime(&now);
    int n;
    if (st.wYear == now.wYear && st.wMonth == now.wMonth && st.wDay == now.wDay) n = _snwprintf(buf, 31, L"%02d:%02d", st.wHour, st.wMinute);
    else n = _snwprintf(buf, 31, L"%02d/%02d/%04d %02d:%02d", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
    return n < 0 ? 0 : n;
}

// La priorità di base come si legge: il livello che si sceglie (Bassa…Alta), Tempo reale, o il numero
static const wchar_t kPrioRealtimeName[] = L"Tempo reale";
static const wchar_t* prioText(LONG base, wchar_t* buf, int& n) {
    int lvl = prioLevel(base);
    const wchar_t* s = lvl >= 0 ? kPrioName[lvl] : base >= PRIO_REALTIME ? kPrioRealtimeName : nullptr;
    if (!s) { n = _snwprintf(buf, 31, L"%ld", (long)base); if (n < 0) n = 0; buf[n] = 0; return buf; }
    n = (int)wcslen(s);
    return s;
}

// Il tipo del processo (colonna e gruppo Tipo): ha una finestra di primo livello visibile, o ospita servizi, o
// niente. Le finestre e i servizi li legge il thread solo se il tipo si vede (typeWanted): finché non sono
// arrivati (A.typeSeen) il valore è TY_UNREAD, uguale per tutte le righe
static const wchar_t* const kTypeNames[TY_UNREAD] = { L"App con finestre", L"In background", L"Servizi" };
static int procType(const Proc& q) { return q.hasWin ? TY_APP : q.hostsSvc ? TY_SERVICE : TY_BACKGROUND; }
static uint32_t procTypeKey(const Proc& q) { return A.typeSeen ? (uint32_t)procType(q) : (uint32_t)TY_UNREAD; }
// Il tipo si vede: la colonna è mostrata, o si raggruppa per Tipo. Il suo filtro e il suo ordine ci sono solo
// con la colonna mostrata (colToggle li toglie quando si nasconde, main.cpp riporta l'ordine a Nome)
// Della tabella dei processi anche quando si vede un'altra parte: la lettura dei processi continua
static bool typeWanted() { return (partWin(PART_PROCS).colOn >> COL_TYPE & 1) || partSt(PART_PROCS).groupCol == COL_TYPE; }

// Le colonne che sono un testo del processo (il resto sono numeri o date): descrizione, utente, riga di
// comando, percorso, servizi. nullptr per le altre
static const std::wstring* procString(const Proc& q, int c) {
    switch (c) {
    case COL_DESC: return &q.desc;
    case COL_USER: return &q.user;
    case COL_CMD: return &q.cmd;
    case COL_PATH: return &q.path;
    case COL_SVC: return &q.svc;
    }
    return nullptr;
}

// Il testo della cella della colonna c: in buf, o il testo del processo stesso (le colonne di testo, di
// al più CELL_MAX caratteri); n: quanti. 0 caratteri: la cella è vuota
static const wchar_t* procText(const Proc& q, int c, wchar_t* buf, int& n) {
    n = 0;
    buf[0] = 0;
    if (const std::wstring* s = procString(q, c)) {
        n = (int)std::min<size_t>(s->size(), (size_t)ui::CELL_MAX);
        return s->c_str();
    }
    switch (c) {
    case COL_PID: n = _snwprintf(buf, 31, L"%lu", (unsigned long)q.pid); break;
    case COL_CPU: // un processo sospeso ha la CPU vuota e "Sospeso" al suo posto (DESIGN §5)
        n = q.suspended ? _snwprintf(buf, 31, L"Sospeso") : fmtCpu(q.cpu, buf);
        break;
    case COL_MEM: n = fmtMb((double)q.ws, buf); break;
    case COL_IO: n = fmtIo(q.io, buf); break;
    case COL_COMMIT: n = fmtMb((double)q.commit, buf); break;
    case COL_THREADS: n = fmtCount(q.threads, buf); break;
    case COL_HANDLES: n = fmtCount(q.handles, buf); break;
    case COL_CONN: n = fmtCount((uint64_t)q.tcp, buf); break;
    case COL_START: n = procStartText(q, buf); break;
    case COL_PRIO: return prioText(q.basePrio, buf, n);
    case COL_TYPE: { // finché non si sa, la cella è vuota
        uint32_t k = procTypeKey(q);
        if (k >= TY_UNREAD) break;
        n = (int)wcslen(kTypeNames[k]);
        return kTypeNames[k];
    }
    }
    if (n < 0) n = 0;
    buf[n] = 0;
    return buf;
}
// La forma più lunga che la cella di una colonna di numeri o date può avere (anche il totale di un gruppo), da cui
// il suo minimo (colsSize); nullptr per le colonne di testo. Le cifre contano tutte come la più larga (digitsWidth)
static const wchar_t* procColForm(int c) {
    switch (c) {
    case COL_PID: return L"99999999";
    case COL_CPU: return L"Sospeso"; // più largo di "100,0"
    case COL_MEM: case COL_COMMIT: return L"999.999,9 MB";
    case COL_IO: return L"99.999,9 MB/s";
    case COL_THREADS: case COL_CONN: return L"9.999.999";
    case COL_HANDLES: return L"99.999.999";
    case COL_START: return L"00/00/0000 00:00";
    case COL_PRIO: return L"00"; // i nomi si troncano come gli altri testi, il numero di una base fuori dai livelli no
    }
    return nullptr;
}
// Le colonne che si misurano con le cifre più larghe (tableColFit): quelle di numeri e date
static bool colDigits(int c) { return procColForm(c) != nullptr; }

// --- i valori per il filtro e per i gruppi ----------------------------------------------------------
// Le fasce di CPU e di Memoria del filtro (DESIGN §4, *Proposta*: le sceglie Zyruel): il limite
// superiore di ognuna tranne l'ultima, e le parole nel menu. La CPU è in % di tutti i processori, la
// Memoria in MB (il working set privato)
static const float kCpuLimit[4] = { (float)ui::DEC_MIN, 1, 5, 25 }; // "Inattivo" è la cella vuota
static const wchar_t* const kCpuBands[5] = { L"Inattivo", L"Meno di 1%", L"Da 1 a 5%", L"Da 5 a 25%", L"Oltre 25%" }; // % senza spazio: docs/core/DESIGN.md §9
static const uint64_t kMemLimitMb[4] = { 10, 100, 500, 1024 };
static const wchar_t* const kMemBands[5] = { L"Meno di 10 MB", L"Da 10 a 100 MB", L"Da 100 a 500 MB", L"Da 500 MB a 1 GB", L"Oltre 1 GB" };
static uint32_t procCpuBand(const Proc& q) {
    uint32_t b = 0;
    while (b < 4 && q.cpu >= kCpuLimit[b]) b++;
    return b;
}
static uint32_t procMemBand(const Proc& q) {
    uint64_t mb = q.ws >> 20;
    uint32_t b = 0;
    while (b < 4 && mb >= kMemLimitMb[b]) b++;
    return b;
}
// Il valore della priorità nel filtro: il livello (0 Bassa … 4 Alta), 5 Tempo reale, 6 un'altra
static uint32_t procPrioKey(const Proc& q) {
    int lvl = prioLevel(q.basePrio);
    return lvl >= 0 ? (uint32_t)lvl : q.basePrio >= PRIO_REALTIME ? 5u : 6u;
}
static uint32_t prioRank(uint32_t key) { return key >= 6 ? 6u : 5u - key; } // dalla più alta; "Altra" in fondo
// (non "T": è lo stato del tooltip del motore)
template <class V> static int procCmp(V a, V b) { return a < b ? -1 : a > b ? 1 : 0; }

// I processi come righe della tabella del motore (core/table.h). Sono quelli di A.procs, l'indice è la riga
struct ProcRows {
    const std::vector<Proc>& p;
    uint32_t count() const { return (uint32_t)p.size(); }
    // Il valore della colonna con cui si ordina; a parità il nome, poi il PID: un ordine stabile tra
    // una lettura e l'altra. Nelle colonne di testo i vuoti stanno in fondo, in tutti e due i versi
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        const Proc &x = p[a], &y = p[b];
        int c = 0;
        switch (col) {
        case COL_NAME: c = wcscmp(x.lower.c_str(), y.lower.c_str()); break;
        case COL_PID: c = procCmp(x.pid, y.pid); break;
        case COL_CPU: c = procCmp(x.cpu, y.cpu); break;
        case COL_MEM: c = procCmp(x.ws, y.ws); break;
        case COL_IO: c = procCmp(x.io, y.io); break;
        case COL_COMMIT: c = procCmp(x.commit, y.commit); break;
        case COL_THREADS: c = procCmp(x.threads, y.threads); break;
        case COL_HANDLES: c = procCmp(x.handles, y.handles); break;
        case COL_CONN: c = procCmp(x.tcp, y.tcp); break;
        case COL_START: c = procCmp(procCreated(x), procCreated(y)); break;
        case COL_PRIO: c = procCmp(x.basePrio, y.basePrio); break;
        case COL_TYPE: c = procCmp(procTypeKey(x), procTypeKey(y)); break;
        default: {
            const std::wstring *sx = procString(x, col), *sy = procString(y, col);
            if (sx && sy) {
                if (sx->empty() != sy->empty()) return sy->empty();
                c = _wcsicmp(sx->c_str(), sy->c_str());
            }
        }
        }
        if (c) return desc ? c > 0 : c < 0;
        c = wcscmp(x.lower.c_str(), y.lower.c_str());
        if (c) return c < 0;
        return x.pid < y.pid;
    }
    // Il filtro digitando: nel nome o nel PID (DESIGN §4); la descrizione e il percorso non si cercano. Con un
    // percorso nel filtro (holdState) contano solo i processi che aperti.cpp ha trovato: durante la ricerca nessuno
    bool textHas(uint32_t row, const wchar_t* lower) const {
        if (A.holdState != HOLD_NONE) return A.holdKeys.count(p[row].key) != 0;
        return wcsstr(p[row].lower.c_str(), lower) || wcsstr(p[row].pidText, lower);
    }
    // Il valore della riga nella colonna, per il filtro e per i gruppi. App (colonna Nome): il percorso
    // dell'exe, o il nome; Utente: il nome, uno solo per chi non si legge ("Non letto")
    TableBucket bucket(int col, uint32_t row) const {
        const Proc& q = p[row];
        switch (col) {
        case COL_NAME: return TableBucket{ 0, q.appKey.c_str() };
        case COL_USER: return q.user.empty() ? TableBucket{ 0, nullptr } : TableBucket{ 1, q.user.c_str() };
        case COL_CPU: return TableBucket{ procCpuBand(q), nullptr };
        case COL_MEM: return TableBucket{ procMemBand(q), nullptr };
        case COL_PRIO: return TableBucket{ procPrioKey(q), nullptr };
        case COL_TYPE: return TableBucket{ procTypeKey(q), nullptr };
        }
        return TableBucket{ 0, nullptr };
    }
    // Il testo di un valore: nel menu del filtro, nei gruppi, nel tooltip dell'imbuto
    std::wstring label(int col, const TableValue& v) const {
        switch (col) {
        case COL_NAME: { size_t s = v.text.rfind(L'\\'); return s == std::wstring::npos ? v.text : v.text.substr(s + 1); }
        case COL_USER: return v.text.empty() ? std::wstring(L"Non letto") : v.text;
        case COL_CPU: return kCpuBands[std::min<uint32_t>(v.key, 4)];
        case COL_MEM: return kMemBands[std::min<uint32_t>(v.key, 4)];
        case COL_PRIO: return v.key < 5 ? kPrioName[v.key] : v.key == 5 ? kPrioRealtimeName : L"Altra";
        case COL_TYPE: return kTypeNames[std::min<uint32_t>(v.key, TY_SERVICE)]; // TY_UNREAD non arriva qui: il menu e i gruppi aspettano typeSeen
        }
        return std::wstring();
    }
    // L'ordine dei valori nel menu e dei gruppi: App e Utente per nome (chi non si legge in fondo), le
    // fasce dalla più bassa, la priorità dalla più alta, il tipo come in TY_*
    bool valueBefore(int col, const TableValue& a, const TableValue& b) const {
        switch (col) {
        case COL_NAME: {
            int c = _wcsicmp(label(col, a).c_str(), label(col, b).c_str());
            return c ? c < 0 : a.text < b.text;
        }
        case COL_USER:
            if (a.text.empty() != b.text.empty()) return b.text.empty();
            return _wcsicmp(a.text.c_str(), b.text.c_str()) < 0;
        case COL_PRIO: return prioRank(a.key) < prioRank(b.key);
        }
        return a.key < b.key;
    }
    bool valueDesc(int) const { return false; }
    bool flags(int) const { return false; }
    bool groupable(int c) const { return c == COL_NAME || c == COL_USER || c == COL_TYPE; }
    // Doppio clic sul bordo (tableColFit): i testi delle righe della vista; i numeri con le cifre più larghe
    template <class Fn> void fitTexts(int c, const std::vector<uint32_t>& view, Fn&& fn) const {
        wchar_t buf[32];
        bool digits = colDigits(c);
        for (uint32_t row : view) {
            int n;
            const wchar_t* s = procText(p[row], c, buf, n);
            if (n) fn(s, n, digits);
        }
    }
};

// --- i gruppi -----------------------------------------------------------------------------------------
// I gruppi si fanno quando i valori ci sono: il tipo vuole le finestre e i servizi (una lettura in più
// del thread, App::typeSeen), l'utente la lettura lenta (App::exReady). Prima la lista è piatta
static bool groupsReady() {
    if (A.groupCol == COL_TYPE) return A.typeSeen;
    if (A.groupCol == COL_USER) return (A.exReady & EX_USER) != 0;
    return A.groupCol >= 0;
}

// I totali di ogni gruppo (DESIGN §4), dalle righe di prima dei gruppi: i processi di un gruppo chiuso
// ci sono lo stesso, quelli finiti no. A ogni lettura anche con l'ordine fermo: i numeri cambiano, le
// righe no
static void groupSumsUpdate() {
    A.groupSums.assign(A.groups.size(), GroupSum{});
    for (size_t i = 0; i < A.groupRows.size(); i++) {
        int g = A.groupOf[i];
        if (g < 0) continue;
        const Proc& q = A.procs[A.groupRows[i]];
        if (q.gone) continue; // finito, e in C_FAINT fino al riordino: i suoi ultimi valori non sono più di nessuno
        GroupSum& s = A.groupSums[(size_t)g];
        if (q.cpu > 0) s.cpu += q.cpu;
        if (q.io > 0) s.io += q.io;
        s.ws += q.ws;
        s.commit += q.commit;
        s.threads += q.threads;
        s.handles += q.handles;
        s.tcp += (uint64_t)q.tcp;
    }
}

// I gruppi della vista (dopo il filtro): la tabella A.groups e la vista riordinata del motore, e
// da quali righe di prima ogni gruppo è fatto, per i totali. Senza raggruppamento, o prima che i valori ci
// siano, niente gruppi e la vista com'è
static void groupsBuild() {
    A.groups.clear();
    A.groupSums.clear();
    A.groupRows.clear();
    A.groupOf.clear();
    if (!groupsReady()) { tableGroupsPlace(A, A); return; }
    ProcRows rows{ A.procs };
    A.groupRows = A.view; // la vista di prima dei gruppi: tableGroupsBuild la riordina e toglie i gruppi chiusi
    tableGroupsBuild(rows, A);
    // Il gruppo di ogni riga di prima, dal valore: il testo per chi lo ha (App, Utente), la chiave per gli altri
    std::unordered_map<std::wstring_view, int> byText;
    std::unordered_map<uint32_t, int> byKey;
    for (size_t i = 0; i < A.groups.size(); i++) {
        const TableValue& v = A.groups[i].v;
        if (!v.text.empty()) byText[std::wstring_view(v.text)] = (int)i;
        else byKey[v.key] = (int)i;
    }
    A.groupOf.resize(A.groupRows.size(), -1);
    for (size_t i = 0; i < A.groupRows.size(); i++) {
        TableBucket b = rows.bucket(A.groupCol, A.groupRows[i]);
        if (b.text) { auto it = byText.find(std::wstring_view(b.text)); if (it != byText.end()) A.groupOf[i] = it->second; }
        else { auto it = byKey.find(b.key); if (it != byKey.end()) A.groupOf[i] = it->second; }
    }
    groupSumsUpdate();
    tableGroupsPlace(A, A);
}

// Con i gruppi, o con un filtro che segue un valore che cambia (CPU, Memoria, Priorità, Tipo), la vista cambia a ogni
// lettura: a ordine fermo (il mouse sulla tabella) non si rifà, così nessuna riga si sposta o sparisce
// sotto il mouse; i numeri e i totali sì (procs.cpp, procsRebuild)
static bool viewDynamic() {
    return A.groupCol >= 0 || A.colFilter.on(COL_CPU) || A.colFilter.on(COL_MEM) || A.colFilter.on(COL_PRIO) || A.colFilter.on(COL_TYPE);
}

// Le colonne che hanno un totale nell'intestazione di un gruppo: le quantità che si sommano
static bool groupTotalCol(int c) {
    return c == COL_CPU || c == COL_MEM || c == COL_IO || c == COL_COMMIT || c == COL_THREADS || c == COL_HANDLES || c == COL_CONN;
}

// Il totale t di un gruppo nella colonna c (groupTotalCol), in buf; dà quanti caratteri, 0 per una cella vuota
static int groupSumText(const GroupSum& t, int c, wchar_t* buf) {
    switch (c) {
    case COL_CPU: return fmtCpu(t.cpu, buf);
    case COL_MEM: return fmtMb((double)t.ws, buf);
    case COL_IO: return fmtIo(t.io, buf);
    case COL_COMMIT: return fmtMb((double)t.commit, buf);
    case COL_THREADS: return fmtCount(t.threads, buf);
    case COL_HANDLES: return fmtCount(t.handles, buf);
    case COL_CONN: return fmtCount(t.tcp, buf);
    }
    return 0;
}

// Dove finisce il posto del nome nell'intestazione di un gruppo: alla prima colonna che mostra un totale
// (le colonne di testo e il PID sono vuote su quella riga: il nome ci passa sopra)
static float groupLabelEnd() {
    float end = tableItemsRight(A) - UI.padX;
    if (!procsShown()) return end; // i gruppi dei servizi non hanno totali
    for (int c : kColOrder)
        if (A.colWd[c] > 0 && groupTotalCol(c)) end = std::min(end, tableColStart(kCols, A, c, UI.padX) - px(ui::GAP_S));
    return end;
}

// Il nome del gruppo nell'intestazione, accorciato con i puntini per lasciare posto a " · N" prima delle
// colonne dei numeri, dove stanno i totali
static std::wstring groupLabel(const Group& g) {
    std::wstring s;
    partRows([&](const auto& rows) { s = rows.label(A.groupCol, g.v); });
    std::wstring cnt = L" \x00B7 " + withThousands((uint64_t)g.total);
    float room = groupLabelEnd() - A.nameX - (float)textWidth(cnt.c_str(), (int)cnt.size());
    if ((float)textWidth(s.c_str(), (int)s.size()) <= room) return s;
    while (!s.empty() && (float)textWidth((s + L"\x2026").c_str(), (int)s.size() + 1) > room) s.pop_back();
    return s + L"\x2026";
}

// Clic sull'intestazione del gruppo g: lo chiude o lo apre. La vista si rifà com'è adesso (le righe non
// si riordinano e il filtro non si rivaluta per un clic sul gruppo) e i selezionati di un gruppo chiuso
// escono dalla selezione, come col filtro. Le intestazioni prima non cambiano: quella cliccata resta
// sotto il mouse
static void groupToggle(int g) {
    if (g < 0 || g >= (int)A.groups.size()) return;
    actCancel();
    const TableValue v = A.groups[(size_t)g].v;
    auto it = std::find_if(A.groupClosed.begin(), A.groupClosed.end(), [&](const TableValue& c) { return tableValueSame(c, v); });
    if (it != A.groupClosed.end()) A.groupClosed.erase(it);
    else A.groupClosed.push_back(v);
    bool hadSel = tableSelCount(A) > 0;
    int curRow = A.sel >= 0 && A.sel < (int)A.view.size() ? (int)A.view[(size_t)A.sel] : -1;
    viewRebuild(curRow, false);
    // Il cursore di un gruppo che si chiude passa alla prima voce dei gruppi dopo (all'ultima prima, se
    // dopo sono tutti chiusi: il first del gruppo chiuso è la fine della vista): docs/core/DESIGN.md §7,
    // come in [z]f. Se la selezione è uscita tutta dalla vista, si seleziona il cursore
    if (curRow >= 0 && tableViewIndexOf(A, curRow) < 0 && g < (int)A.groups.size())
        A.sel = std::max(0, std::min(A.groups[(size_t)g].first, (int)A.view.size() - 1));
    tableSelKeepVisible(A);
    if (hadSel && !A.view.empty() && tableSelCount(A) == 0) tableSelOnly(A, A.sel);
    UI.dirty = true;
}

// La larghezza (px) con cui un numero o una data della colonna c, nella parte che si vede, sta sempre intero: la
// forma più lunga con lo spazio tra due testi, da tutti e due i lati per chi è allineato a sinistra
// (tableColStart, tableColEnd). Segue il carattere; 0 per le colonne di testo
static float colNeed(int c) {
    const wchar_t* form = procsShown() ? procColForm(c) : A.part == PART_SVC && c == SC_PID ? procColForm(COL_PID) : nullptr;
    return form ? ceilf(digitsWidth(form, (int)wcslen(form))) + UI.padX * (partCols()[c].right ? 1 : 2) : 0;
}
// Le larghezze volute e i minimi delle colonne della parte che si vede, prima di tableColsPlace (layout): un
// numero o una data si vede intero, con la sua unità, o la colonna si nasconde (DESIGN §4). La larghezza
// predefinita si allarga a colNeed se non basta; quella scelta a mano resta com'è, anche più stretta (una che
// impostazioni.txt arrotonda proprio alla predefinita, riaprendo vale come predefinita). Anche per le colonne
// non scelte: il menu dice se ci starebbero
static void colsSize() {
    const TableCols& cols = partCols();
    for (int c = 1; c < cols.n; c++) {
        float w = px(A.colW[c]);
        A.colMin[c] = colNeed(c);
        if (A.colW[c] == cols[c].w) w = std::max(w, A.colMin[c]);
        else A.colMin[c] = std::min(A.colMin[c], w); // qui e non solo nel motore: la colonna può non essere scelta
        A.colWd[c] = (A.colOn >> c & 1) ? w : 0;
    }
}

// La larghezza sotto cui la tabella non scende quando barra laterale e pannello di dettaglio prendono
// spazio: Nome al minimo, COL_MIN per ogni colonna scelta (anche nascosta per lo spazio), la barra di scorrimento
// e il margine a destra, come le misura layout (NAME_MIN conta già da dove comincia la lista). Non è il minimo dei
// numeri (colNeed): pannello e barra non cedono di più per loro, e le colonne che non ci stanno si nascondono
static float tableMinW() {
    if (A.part == PART_PERF) return px(ui::PERF_COL_MIN) + px(ui::GAP_L) * 2 + UI.sbW; // i grafici in una colonna, con i margini e la barra di scorrimento (perfPlace)
    int cols = 0;
    for (int c = 1; c < partCols().n; c++) cols += (int)(A.colOn >> c & 1);
    return px(ui::NAME_MIN) + px(ui::COL_MIN) * (float)cols + UI.sbW + UI.padX;
}

// --- le colonne mostrate, i gruppi, i filtri: dopo ogni cambio ---------------------------------------
// Le letture che il thread fa in più (procs.cpp) e quelle lente (dettaglio.cpp) seguono ciò che si vede
static void colsChanged() {
    if (!typeWanted()) A.typeSeen = false; // le finestre e i servizi di una volta fa non valgono più quando si tornerà a volerli
    procsWantUpdate();
    extraTick();
}

// Mostra o nasconde la colonna c (menu delle colonne). Nascosta, non filtra e non ordina più: il suo filtro
// si toglie, e se era l'ordine torna Nome dalla A
static void colToggle(int c) {
    if (c <= 0 || c >= partCols().n) return;
    actCancel();
    A.colOn ^= 1u << c;
    bool rebuild = false;
    if (!(A.colOn >> c & 1)) {
        if (A.colFilter.on(c)) { A.colFilter.clear(c); rebuild = true; }
        if (A.sortCol == c) { A.sortCol = COL_NAME; A.sortDesc = false; rebuild = true; }
    }
    layout();
    colsChanged();
    if (rebuild) tableRebuild(true);
    settingsSave();
    UI.dirty = true;
}

// I gruppi che si scelgono nella parte che si vede: le colonne e i titoli del menu "Raggruppa per…". Come
// partCols e partRows, fuori da Servizi e App di avvio sono quelli dei processi: Prestazioni non ha tabella
// né menu dei gruppi, lì non servono
static const int* partGroupCols() { return A.part == PART_SVC ? kSvcGroupCols : A.part == PART_RUN ? kRunGroupCols : kGroupCols; }
static const wchar_t* const* partGroupTitles() { return A.part == PART_SVC ? kSvcGroupTitles : A.part == PART_RUN ? kRunGroupTitles : kGroupTitles; }

// Il raggruppamento scelto: i = 0 nessuno, 1..3 App, Utente, Tipo (kGroupCols; per i servizi Stato, Avvio,
// Processo; per le App di avvio Dove, Stato, Editore). I gruppi chiusi erano del raggruppamento di prima
static void groupSet(int i) {
    int c = i >= 1 && i <= 3 ? partGroupCols()[i - 1] : -1;
    if (c == A.groupCol) return;
    actCancel();
    A.groupCol = c;
    A.groupClosed.clear();
    A.scrollY = A.scrollTarget = 0;
    colsChanged();
    tableRebuild(true);
    tableEnsureVisible(A, A);
    settingsSave();
    UI.dirty = true;
}

// --- i menu -------------------------------------------------------------------------------------------
// La colonna del menu del filtro aperto, -1 se non c'è: il suo imbuto resta acceso (tableGlyphShown)
static int colFltMenu() { return UI.menu.open && UI.menu.kind == MENU_FILTER ? UI.menu.target : -1; }

// Tasto destro sull'intestazione: le colonne da mostrare (menu del motore) e "Raggruppa per…"
static void menuOpenHeader(float x, float y) {
    tipHide();
    tableMenuCols(partCols(), A, MENU_HEADER, M_COLUMN, 0, CMD_GROUP_MENU, x, y, nowMs(), 0, &A); // &A: «non ci sta» su quelle che non si vedrebbero
}

// "Raggruppa per…": al posto del menu delle colonne (x, y: il suo angolo in alto a sinistra). Non
// è tableMenuGroups del motore: App è la colonna Nome, che non sta nel suo elenco
static void menuGroups(float x, float y, bool fromKeyboard, double t0) {
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.kind = MENU_GROUP;
    m.target = -1;
    m.hot = -1; // quella del menu delle colonne non vale qui
    menuAdd(L"Nessun gruppo", M_GROUP);
    if (A.groupCol < 0) m.items.back().icon = 3;
    for (int i = 0; i < 3; i++) {
        menuAdd(partGroupTitles()[i], M_GROUP + 1 + i);
        if (A.groupCol == partGroupCols()[i]) m.items.back().icon = 3;
    }
    menuPlace(x, y, fromKeyboard, t0);
}

// Imbuto accanto al titolo della colonna c: il menu del filtro, sotto l'intestazione, allineato all'imbuto (x)
static void menuOpenFilter(int c, float x) {
    double t0 = nowMs();
    const TableCols& cols = partCols();
    if (c <= 0 || c >= cols.n || !cols[c].filterBy) return;
    // Con il tipo non letto il menu avrebbe solo "tutte le righe uguali": scegliere quel valore lascerebbe la
    // lista vuota quando i dati arrivano. Passa al massimo un quarto di secondo dopo aver mostrato la colonna
    if (procsShown() && c == COL_TYPE && !A.typeSeen) return;
    tipHide();
    actCancel();
    partRows([&](const auto& rows) { tableMenuFilter(cols, A, A, rows, MENU_FILTER, M_COLFILTER, c, x, A.listTop, t0); });
}

// --- impostazioni.txt ---------------------------------------------------------------------------------
// Per ogni parte, con il suo prefisso (i processi senza, i servizi "servizi_", le App di avvio "avvio_"):
//   ordine=cpu                   la colonna dell'ordinamento ("nome" per Nome)
//   ordine_decrescente=1         dal più grande
//   colonne=pid,cpu,memoria,io   le colonne mostrate dopo Nome, nell'ordine dello schermo
//   gruppo=app                   nessuno, app, utente, tipo (i servizi: nessuno, stato, avvio, processo; le
//                                App di avvio: nessuno, dove, stato, editore)
// Le larghezze (colonna_cpu=56…, colonna_servizio_stato=96…) le scrive e le legge il motore: le chiavi delle
// colonne sono diverse tra le parti
static const char* const kGroupKeys[4] = { "nessuno", "app", "utente", "tipo" };
static const char* const kSvcGroupKeys[4] = { "nessuno", "stato", "avvio", "processo" };
static const char* const kRunGroupKeys[4] = { "nessuno", "dove", "stato", "editore" };
struct PartKeys { const char* prefix; const TableCols* cols; const int* groupCols; const char* const* groupKeys; };
static PartKeys partKeys(int p) {
    if (p == PART_SVC) return PartKeys{ "servizi_", &kSvcCols, kSvcGroupCols, kSvcGroupKeys };
    if (p == PART_RUN) return PartKeys{ "avvio_", &kRunCols, kRunGroupCols, kRunGroupKeys };
    return PartKeys{ "", &kCols, kGroupCols, kGroupKeys };
}
static bool keyIs(const std::wstring& k, const char* s) { return k.size() == strlen(s) && std::equal(k.begin(), k.end(), s); }

static void colsSettingsText(std::string& d, std::string* shared) {
    for (int p = 0; p < PART_TABLES; p++) {
        PartKeys pk = partKeys(p);
        const TableCols& cols = *pk.cols;
        const TableState& st = partSt(p);
        const TableWin& win = partWin(p);
        std::string pre = pk.prefix;
        settingsPut(d, shared, pre + "ordine", st.sortCol == 0 ? "nome" : cols[st.sortCol].key);
        settingsPut(d, shared, pre + "ordine_decrescente", st.sortDesc ? "1" : "0");
        std::string on;
        for (int i = 0; i < cols.n - 1; i++) {
            int c = cols.order[i];
            if (win.colOn >> c & 1) on += std::string(on.empty() ? "" : ",") + cols[c].key;
        }
        settingsPut(d, shared, pre + "colonne", on);
        int g = 0;
        for (int i = 0; i < 3; i++) if (st.groupCol == pk.groupCols[i]) g = i + 1;
        settingsPut(d, shared, pre + "gruppo", pk.groupKeys[g]);
        tableColsSettingsText(cols, win, d, shared);
    }
}
// true se la chiave è dell'ordine, di una colonna o del gruppo di una parte
static bool colsSettingsApply(const std::wstring& key, const std::wstring& v) {
    for (int p = PART_TABLES - 1; p >= 0; p--) { // i prefissi più lunghi prima: "servizi_ordine" non è "ordine"
        PartKeys pk = partKeys(p);
        size_t pl = strlen(pk.prefix);
        if (key.size() < pl || !std::equal(key.begin(), key.begin() + (ptrdiff_t)pl, pk.prefix)) continue;
        std::wstring k = key.substr(pl);
        const TableCols& cols = *pk.cols;
        TableState& st = partSt(p);
        TableWin& win = partWin(p);
        if (keyIs(k, "ordine")) { int c = tableColByKey(cols, v); st.sortCol = c > 0 ? c : 0; return true; }
        if (keyIs(k, "ordine_decrescente")) { st.sortDesc = v == L"1"; return true; }
        if (keyIs(k, "colonne")) {
            win.colOn = 0;
            for (size_t i = 0; i <= v.size();) {
                size_t e = v.find(L',', i);
                if (e == std::wstring::npos) e = v.size();
                size_t a = i, b = e; // scritta a mano, "pid, cpu": senza gli spazi ai capi pid sparirebbe
                while (a < b && (v[a] == L' ' || v[a] == L'\t')) a++;
                while (b > a && (v[b - 1] == L' ' || v[b - 1] == L'\t')) b--;
                int c = tableColByKey(cols, v.substr(a, b - a));
                if (c > 0) win.colOn |= 1u << c;
                i = e + 1;
            }
            return true;
        }
        if (keyIs(k, "gruppo")) {
            st.groupCol = -1;
            for (int i = 1; i < 4; i++)
                if (keyIs(v, pk.groupKeys[i])) st.groupCol = pk.groupCols[i - 1];
            return true;
        }
    }
    // Le larghezze: colonna_<chiave>, con le chiavi diverse da una parte all'altra
    for (int p = 0; p < PART_TABLES; p++)
        if (tableColsSettingsApply(*partKeys(p).cols, partWin(p), key, v)) return true;
    return false;
}
