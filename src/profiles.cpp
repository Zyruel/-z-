// [z]f — profili: le schede di una finestra e la sua anteprima salvate con un nome, da riaprire al
// volo (tendina nella barra del titolo).
//
// profili.txt in %APPDATA%\z-f, modificabile a mano: un blocco per profilo che comincia con
// "profilo=<nome>"; poi l'anteprima, con le chiavi di impostazioni.txt (kProfPrevKeys), e le schede
// come in schede.txt ("attiva=<n>", "scheda=<cartella>|<voce selezionata>", tabsSerialize). Una
// riga sconosciuta si salta; un blocco senza nome, senza schede o con un nome già visto non è un
// profilo. Il file si legge all'avvio sul thread veloce della barra laterale (così la tendina si
// apre in un frame) e di nuovo su un thread a ogni apertura della tendina: un altro processo di
// [z]f (una finestra separata aperta da fuori, una copia di prova) può averlo cambiato. Si scrive intero, con saveDataAsync, ma dal file riletto
// sul thread di scrittura appena prima, con le sole modifiche di questo processo (profilesMake):
// riscrivere l'elenco in memoria cancellerebbe un profilo salvato intanto da un'altra finestra.
//
// Aprire un profilo (opzione profili_apertura): al posto delle schede della finestra, che entrano
// in attesa e si leggono quando diventano attive (tabsReplace), o in una finestra nuova dello stesso
// processo (winOpenNew, con il profilo letto dal suo thread veloce come le schede da riaprire).

struct Profile { std::wstring name; std::vector<std::wstring> lines; }; // lines: anteprima e schede
// L'elenco come lo conosce una finestra: è della finestra (base.h, winStateNew). L'elenco scritto
// arriva a tutte le finestre del processo (profilesDone); un altro processo lo rilegge dal file
// all'apertura della tendina
struct Profiles {
    std::vector<Profile> v;
    bool loaded = false; // prima del file si salverebbe un elenco parziale
    uint32_t gen = 0;    // l'ultima scrittura di questa finestra (g_profOpGen): una rilettura partita prima si scarta
    uint32_t reads = 0;  // riletture della tendina: vale l'ultima, anche se arriva prima di una vecchia
    uint32_t written = 0; // l'elenco scritto più nuovo arrivato (g_profWrittenGen): una rilettura che ha letto il file di prima si scarta
    // Profili da aprire in una finestra nuova appena profili.txt li contiene: la finestra nuova legge
    // il suo dal file, e prima troverebbe la versione di prima, o niente (profileOpen). Più d'uno se
    // se ne aprono due appena salvati mentre il file è lento
    std::vector<std::wstring> openNew;
};
static thread_local Profiles* t_pf = nullptr;
#define PF ZF_WIN(t_pf, "PF")

// Una modifica di una finestra in attesa di scrittura (profilesMake): salva (con le righe) o
// elimina. Resta qui finché il file non la contiene (profilesDone). gen viene da un contatore del
// processo, così le modifiche di più finestre stanno in ordine nella stessa coda
struct ProfOp { bool del; std::wstring name; std::vector<std::wstring> lines; uint32_t gen; HWND hwnd; std::shared_ptr<WinLive> live; };
static std::vector<ProfOp> g_profOps; // con g_saveLock
static volatile LONG g_profOpGen = 0;
static uint32_t g_profWrittenGen = 0; // le modifiche comprese nell'ultimo testo preparato: gen fino a questa (con g_writeLock)

// L'anteprima che un profilo porta con sé: le stesse chiavi di impostazioni.txt (settingsText)
static const wchar_t* const kProfPrevKeys[] = { L"anteprima", L"anteprima_posizione", L"anteprima_larghezza", L"anteprima_altezza" };

static bool profPrevLine(const std::wstring& l) {
    size_t eq = l.find(L'=');
    if (eq == std::wstring::npos) return false;
    for (const wchar_t* k : kProfPrevKeys) if (!l.compare(0, eq, k)) return true;
    return false;
}
static bool profTabLine(const std::wstring& l) { return !l.compare(0, 7, L"attiva=") || !l.compare(0, 7, L"scheda="); }

// Il nome come si salva: senza spazi ai capi, senza virgolette e senza "\" in fondo, che
// romperebbero --profilo="…" sulla riga di comando della finestra nuova (\" è una virgoletta)
static std::wstring profName(const std::wstring& s) {
    std::wstring n;
    for (wchar_t c : s) if (c != L'"' && c >= L' ') n += c;
    size_t a = n.find_first_not_of(L' '), b = n.find_last_not_of(L" \\");
    return a == std::wstring::npos || b == std::wstring::npos || b < a ? std::wstring() : n.substr(a, b - a + 1);
}

// Lo stesso nome, con le maiuscole di qualsiasi lingua ("Èlite" ed "èlite"): _wcsicmp nel locale C
// le riconosce solo per le lettere ASCII
static bool profSame(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), (int)a.size(), b.c_str(), (int)b.size(), TRUE) == CSTR_EQUAL;
}

// Il profilo name ha un salvataggio di questo processo (g_profOps) non ancora scritto in profili.txt
static bool profPendingSave(const std::wstring& name) {
    bool pending = false;
    EnterCriticalSection(&g_saveLock);
    for (const ProfOp& op : g_profOps) if (!op.del && profSame(op.name, name)) pending = true;
    LeaveCriticalSection(&g_saveLock);
    return pending;
}

// Righe di profili.txt → profili. Anche su un thread (profileFind): non tocca lo stato
static std::vector<Profile> profilesParse(const std::vector<std::wstring>& lines) {
    std::vector<Profile> out;
    for (const std::wstring& l : lines) {
        if (!l.compare(0, 8, L"profilo=")) out.push_back(Profile{ profName(l.substr(8)), {} });
        else if (!out.empty() && (profPrevLine(l) || profTabLine(l))) out.back().lines.push_back(l);
    }
    std::vector<Profile> ok;
    for (Profile& p : out) {
        bool tabs = false, seen = false;
        for (const std::wstring& l : p.lines) if (!l.compare(0, 7, L"scheda=")) tabs = true;
        for (const Profile& q : ok) if (profSame(q.name, p.name)) seen = true;
        if (!p.name.empty() && tabs && !seen) ok.push_back(std::move(p));
    }
    return ok;
}

// Il profilo name tra le righe di profili.txt, diviso in schede e anteprima. Dal thread veloce
// dell'avvio di una finestra aperta con --profilo. Le schede cominciano con "profilo=<nome>" col
// nome com'è salvato (non come l'ha scritto la riga di comando): è quello che mostra il pulsante
static bool profileFind(const std::vector<std::wstring>& lines, const std::wstring& name,
                        std::vector<std::wstring>& tabs, std::vector<std::wstring>& prev) {
    for (const Profile& p : profilesParse(lines)) {
        if (!profSame(p.name, name)) continue;
        tabs.push_back(L"profilo=" + p.name);
        for (const std::wstring& l : p.lines) (profPrevLine(l) ? prev : tabs).push_back(l);
        return true;
    }
    return false;
}

static int profIndex(const std::wstring& name);

// profili.txt letto: all'avvio (onSideLoaded) e a ogni apertura della tendina (WM_APP_PROFILES).
// Il profilo in uso che non c'è più (eliminato da un'altra finestra, o a mano) lascia il pulsante:
// le schede restano com'erano (scelta di Zyruel)
static void profilesLoaded(const std::vector<std::wstring>& lines) {
    PF.v = profilesParse(lines);
    PF.loaded = true;
    if (!A.profile.empty() && profIndex(A.profile) < 0) { A.profile.clear(); layout(); sessionTouch(); }
    A.dirty = true;
}

// profili.txt, su un thread. Vero se letto o se non c'è (nessun profilo); falso se c'è e non si è
// aperto (un'altra finestra lo sta sostituendo, un antivirus): righe vuote prese per "nessun
// profilo" svuoterebbero l'elenco, e il salvataggio dopo riscriverebbe il file senza gli altri
static bool profilesReadFile(std::vector<std::wstring>& lines) {
    bool whole = true;
    if (readDataLines(L"profili.txt", lines, &whole)) return whole; // letto solo in parte: non vale
    DWORD e = GetLastError();
    return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
}

// Lo stesso, riprovato SAVE_TRIES volte a SAVE_RETRY: dove serve il file e si può aspettare un
// attimo (la scrittura, profilesMake; una finestra aperta con --profilo, sideFastThread)
static bool profilesReadRetry(std::vector<std::wstring>& lines) {
    for (int t = 0; t < ui::SAVE_TRIES; t++) {
        if (profilesReadFile(lines)) return true;
        lines.clear();
        if (t + 1 < ui::SAVE_TRIES) Sleep(ui::SAVE_RETRY);
    }
    return false;
}

// profili.txt è nella coda del thread di scrittura (con g_saveLock)
static bool profilesQueued() {
    for (const PendingWrite& w : g_pendingWrites) if (w.name == L"profili.txt") return true;
    return false;
}

// WM_APP_PROFILES: una rilettura della tendina (read, PF.reads alla partenza; gen, PF.gen alla
// partenza), l'elenco appena scritto da profilesDone (read 0; gen, l'ultima modifica compresa), o
// retry, l'esito di una scrittura non riuscita (profilesRequeue): timer, questa finestra arma il
// tentativo dopo; mine, la finestra ha modifiche in attesa; skip, troppi tentativi (l'avviso);
// handOff, solo il timer, da una finestra che si chiude (profilesTimerHandOff). written: per una
// rilettura, l'ultimo elenco scritto quando ha letto il file (g_profWrittenGen)
struct ProfRead {
    HWND hwnd; uint32_t gen; uint32_t read = 0, written = 0;
    bool skip = false, retry = false, timer = false, mine = false, handOff = false;
    std::vector<std::wstring> lines;
};

static DWORD WINAPI profilesReadThread(void* p) {
    ProfRead* r = (ProfRead*)p;
    // Con la scrittura bloccata: un salvataggio di questo processo ancora in coda (o non riuscito,
    // con le sue modifiche in g_profOps) è più nuovo del file, e la memoria resta com'è. Così anche
    // se il file non si legge
    EnterCriticalSection(&g_writeLock);
    EnterCriticalSection(&g_saveLock);
    if (profilesQueued() || !g_profOps.empty()) r->skip = true;
    LeaveCriticalSection(&g_saveLock);
    if (!r->skip && !profilesReadFile(r->lines)) r->skip = true;
    // Con g_writeLock il file e la generazione scritta vanno insieme: una scrittura (profilesMake →
    // profilesDone) è tutta prima o tutta dopo questa lettura
    r->written = g_profWrittenGen;
    LeaveCriticalSection(&g_writeLock);
    if (!PostMessageW(r->hwnd, WM_APP_PROFILES, 0, (LPARAM)r)) delete r;
    return 0;
}

// Apertura della tendina: il file di nuovo, se un'altra finestra l'ha cambiato, o se all'avvio non
// si è letto (PF.loaded falso)
static void profilesRefresh() {
    if (!A.sideFastDone) return; // la lettura dell'avvio non è ancora arrivata: sarebbe più vecchia
    ProfRead* r = new ProfRead{ A.hwnd, PF.gen, ++PF.reads };
    HANDLE h = CreateThread(nullptr, 0, profilesReadThread, r, 0, nullptr);
    if (h) CloseHandle(h);
    else delete r;
}

static void profMenuRebuild();

static void onProfilesRead(ProfRead* r) {
    if (r->retry) { // profili.txt non scritto: un altro tentativo fra poco (timer 22, profilesRetry)
        if (!r->skip && r->timer) SetTimer(A.hwnd, 22, ui::PROFILE_RETRY, nullptr);
        if (r->handOff) { delete r; return; } // nessun esito nuovo: solo il timer
        if (r->skip && r->mine) notice(L"Impossibile salvare i profili in profili.txt: si riprova alla chiusura di [z]f", false);
        else if (!PF.openNew.empty()) { // la finestra nuova troverebbe il profilo di prima: si riprova a mano
            std::vector<std::wstring> v; // lo stesso profilo aperto due volte si nomina una volta
            for (const std::wstring& n : PF.openNew) {
                bool seen = false;
                for (const std::wstring& m : v) seen = seen || profSame(m, n);
                if (!seen) v.push_back(n);
            }
            std::wstring names;
            for (size_t i = 0; i < v.size(); i++) names += (i ? (i + 1 == v.size() ? L" e " : L", ") : L"") + v[i];
            bool many = v.size() > 1;
            notice((many ? L"Impossibile aprire i profili " : L"Impossibile aprire il profilo ") + names +
                   (many ? L" in finestre nuove" : L" in una nuova finestra") + L": profili.txt non è ancora salvato, riprova", false);
        }
        PF.openNew.clear();
        delete r;
        return;
    }
    // Un salvataggio scritto (read 0): i profili che aspettavano il file si aprono, ognuno nella sua
    // finestra nuova; quelli con un altro salvataggio ancora da scrivere aspettano il prossimo
    if (!r->read)
        for (size_t i = 0; i < PF.openNew.size();) {
            if (profPendingSave(PF.openNew[i])) { i++; continue; }
            winOpenNew(std::wstring(), PF.openNew[i]);
            PF.openNew.erase(PF.openNew.begin() + i);
        }
    // Superata da una scrittura di questa finestra, o da una rilettura partita dopo (due aperture
    // della tendina: quella vecchia, arrivata per ultima, rimetterebbe l'elenco di prima). L'elenco
    // scritto vale se comprende l'ultima modifica di questa finestra: le generazioni sono del processo,
    // e una finestra senza modifiche nel lotto (PF.gen più piccolo) lo prende anche lei. Una rilettura
    // che ha letto il file prima di una scrittura e arriva dopo il suo elenco (il thread posta dopo
    // aver lasciato g_writeLock) rimetterebbe l'elenco di prima: si scarta
    if (!r->read) PF.written = std::max(PF.written, r->gen);
    bool current = r->read ? r->gen == PF.gen && r->read == PF.reads && r->written >= PF.written : PF.gen <= r->gen;
    if (!r->skip && current) {
        std::vector<Profile> before = PF.v;
        profilesLoaded(r->lines);
        bool same = before.size() == PF.v.size();
        for (size_t i = 0; same && i < before.size(); i++) same = before[i].name == PF.v[i].name;
        if (!same) profMenuRebuild(); // un'altra finestra li ha cambiati mentre la tendina si apriva
    }
    delete r;
}

static std::string profilesText(const std::vector<Profile>& v) {
    std::string d;
    for (const Profile& p : v) {
        d += "profilo=" + toUtf8(p.name) + "\r\n";
        for (const std::wstring& l : p.lines) d += toUtf8(l) + "\r\n";
    }
    return d;
}

// --- scrittura (sul thread di scrittura, saveThread, con g_writeLock) --------------------------
// Il file com'è adesso, con sopra le modifiche di questo processo in attesa, così un profilo salvato
// intanto da un'altra finestra resta. Tra la rilettura (profilesMake) e la rinomina (profilesDone)
// un mutex con nome tiene fuori gli altri processi; le modifiche delle finestre dello stesso processo
// stanno insieme in g_profOps e si scrivono con g_writeLock. Le modifiche si tolgono
// da g_profOps solo a file scritto: se la scrittura non riesce (o il file non si rilegge) restano
// per la prossima, al più tardi all'uscita (saveFlush), e intanto nessuna rilettura le cancella
// dalla memoria (profilesReadThread). L'elenco scritto va a tutte le finestre del processo, che così
// vedono anche i profili delle altre senza riaprire la tendina; anche a quelle senza modifiche: la
// loro rilettura della tendina si salta mentre un'altra finestra ha una modifica in attesa
static HANDLE g_profMutex = nullptr;    // tenuto da profilesMake a profilesDone
// Scritture non riuscite di fila: oltre PROFILE_RETRY_MAX si smette e si avvisa. Scritto dal thread
// di scrittura, letto anche dal thread UI (profileOpen): solo con Interlocked*
static volatile LONG g_profRetries = 0;
// La finestra che chiude (WM_DESTROY, WM_ENDSESSION, prima di saveFlush) non riceve più messaggi,
// che le arriverebbero distrutta: WinLive::profClosing della sua, nella modifica (ProfOp::live).
// Scritto dal thread UI, letto dai thread di scrittura
static bool profClosing(const std::shared_ptr<WinLive>& live) {
    return !live || InterlockedCompareExchange(&live->profClosing, 0, 0);
}
static std::vector<std::wstring> g_profWritten; // l'elenco del testo preparato, per le finestre a file scritto
static void profilesRequeue();

static void profilesUnlock() {
    if (!g_profMutex) return;
    ReleaseMutex(g_profMutex);
    CloseHandle(g_profMutex);
    g_profMutex = nullptr;
}

static std::string profilesMake(bool& write) {
    double t0 = nowMs();
    std::vector<ProfOp> ops;
    EnterCriticalSection(&g_saveLock);
    ops = g_profOps;
    LeaveCriticalSection(&g_saveLock);
    if (ops.empty()) { write = false; return std::string(); } // le ha già scritte una scrittura partita prima
    g_profMutex = CreateMutexW(nullptr, FALSE, L"Local\\" ZF_ID L"-profili");
    // Un'altra finestra ferma col mutex oltre l'attesa (non dovrebbe: è una lettura e una rinomina)
    // non blocca il salvataggio: si scrive lo stesso, come senza mutex
    if (g_profMutex && WaitForSingleObject(g_profMutex, ui::PROFILE_LOCK_WAIT) == WAIT_TIMEOUT) {
        CloseHandle(g_profMutex);
        g_profMutex = nullptr;
    }
    // Un file che non si apre adesso (un'altra finestra lo sta sostituendo, un antivirus) si
    // riprova; se non si apre mai, niente scrittura: scriverci l'elenco di questa finestra
    // cancellerebbe i profili salvati dalle altre
    std::vector<std::wstring> lines;
    if (!profilesReadRetry(lines)) {
        profilesUnlock();
        profilesRequeue();
        write = false;
        return std::string();
    }
    std::vector<Profile> v = profilesParse(lines);
    for (ProfOp& op : ops) {
        auto it = std::find_if(v.begin(), v.end(), [&](const Profile& p) { return profSame(p.name, op.name); });
        if (op.del) { if (it != v.end()) v.erase(it); }
        else if (it != v.end()) it->lines = std::move(op.lines);
        else v.push_back(Profile{ op.name, std::move(op.lines) });
    }
    g_profWrittenGen = ops.back().gen;
    g_profWritten.clear();
    for (const Profile& p : v) {
        g_profWritten.push_back(L"profilo=" + p.name);
        g_profWritten.insert(g_profWritten.end(), p.lines.begin(), p.lines.end());
    }
    InterlockedExchange64(&g_profMergeUs, (LONG64)((nowMs() - t0) * 1000)); // F12: attese comprese
    return profilesText(v);
}

static void profilesDone(bool ok) {
    if (ok) {
        InterlockedExchange(&g_profRetries, 0);
        EnterCriticalSection(&g_saveLock);
        g_profOps.erase(std::remove_if(g_profOps.begin(), g_profOps.end(),
                                       [](const ProfOp& op) { return op.gen <= g_profWrittenGen; }), g_profOps.end());
        LeaveCriticalSection(&g_saveLock);
        winsEach([](HWND h, const std::shared_ptr<WinLive>& live) {
            if (profClosing(live)) return;
            ProfRead* r = new ProfRead{ h, g_profWrittenGen };
            r->lines = g_profWritten;
            if (!PostMessageW(h, WM_APP_PROFILES, 0, (LPARAM)r)) delete r;
        });
    } else {
        profilesRequeue();
    }
    std::vector<std::wstring>().swap(g_profWritten);
    profilesUnlock();
}

static const MergeWrite kProfWrite = { profilesMake, profilesDone };

// Non scritto: profili.txt torna in coda senza un thread nuovo (siamo nel thread di scrittura), e la
// finestra arma un nuovo tentativo fra PROFILE_RETRY (profilesRetry). Lo scrive anche un salvataggio
// che arriva prima, o saveFlush all'uscita. Dopo PROFILE_RETRY_MAX tentativi di fila (disco pieno,
// cartella non scrivibile) niente più timer, che girerebbe per sempre: la finestra lo dice una
// volta, e resta il tentativo di un altro salvataggio o della chiusura. In coda resta anche durante
// la chiusura: un tentativo già partito che fallisce lì lo lascia al saveFlush che segue.
// L'esito va a ogni finestra del processo: quelle con una modifica in attesa (mine) dicono delle
// loro, e ognuna può avere profili da aprire in una finestra nuova (PF.openNew), anche salvati da
// un'altra. Il timer lo arma una sola: con un timer per finestra i tentativi
// sarebbero uno ogni PROFILE_RETRY per finestra, e il limite di un minuto (PROFILE_RETRY_MAX)
// arriverebbe prima (con due finestre in 30 s, provato). Se quella si chiude, il timer passa a
// un'altra (profilesTimerHandOff)
static void profilesRequeue() {
    std::vector<HWND> mine;
    EnterCriticalSection(&g_saveLock);
    if (!profilesQueued()) g_pendingWrites.push_back(PendingWrite{ L"profili.txt", std::string(), &kProfWrite });
    for (const ProfOp& op : g_profOps) mine.push_back(op.hwnd);
    LeaveCriticalSection(&g_saveLock);
    if (mine.empty()) return;
    LONG n = InterlockedIncrement(&g_profRetries);
    if (n > ui::PROFILE_RETRY_MAX + 1) return; // già detto: niente timer, niente altri avvisi
    // I messaggi partono con il lock delle finestre preso (winsEach): una finestra che intanto si
    // chiude o è già fuori, o libera il suo messaggio con il timer passandolo a un'altra
    // (winDrainPosted). Il timer alla prima finestra che riceve: se un PostMessage fallisce, alla dopo
    bool timerSent = false;
    winsEach([&](HWND h, const std::shared_ptr<WinLive>& live) {
        if (profClosing(live)) return;
        ProfRead* r = new ProfRead{ h, 0 };
        r->retry = true;
        r->mine = std::find(mine.begin(), mine.end(), h) != mine.end();
        r->timer = !timerSent;
        r->skip = n > ui::PROFILE_RETRY_MAX; // skip: troppi tentativi, l'avviso invece del timer
        if (PostMessageW(h, WM_APP_PROFILES, 0, (LPARAM)r)) timerSent = true;
        else delete r;
    });
}

// La finestra che aveva il timer dei tentativi si chiude (WM_DESTROY, anche con il timer ancora in
// un messaggio in coda: winDrainPosted) e il processo resta: il timer passa a un'altra, altrimenti
// le modifiche in attesa aspetterebbero il prossimo salvataggio o la fine del processo
static void profilesTimerHandOff() {
    HWND me = A.hwnd;
    bool done = false;
    winsEach([&](HWND h, const std::shared_ptr<WinLive>& live) {
        if (done || h == me || profClosing(live)) return;
        ProfRead* r = new ProfRead{ h, 0 };
        r->retry = r->timer = r->handOff = true;
        done = PostMessageW(h, WM_APP_PROFILES, 0, (LPARAM)r) != 0;
        if (!done) delete r;
    });
}

// Timer 22: profili.txt ancora da scrivere
static void profilesRetry() {
    EnterCriticalSection(&g_saveLock);
    bool pending = !g_profOps.empty();
    LeaveCriticalSection(&g_saveLock);
    if (pending) saveDataAsync(L"profili.txt", std::string(), &kProfWrite);
}

// Una modifica da scrivere. L'elenco in memoria è già quello nuovo (tendina, pulsante); il file lo
// prepara profilesMake
static void profilesWrite(ProfOp op) {
    op.hwnd = A.hwnd;
    op.live = WIN_LIVE;
    EnterCriticalSection(&g_saveLock);
    // Dentro il lock: due finestre che salvano insieme entrano in g_profOps nell'ordine delle
    // generazioni, e profilesDone (gen fino a quella scritta) non toglie una modifica non scritta
    op.gen = PF.gen = (uint32_t)InterlockedIncrement(&g_profOpGen);
    g_profOps.push_back(std::move(op));
    LeaveCriticalSection(&g_saveLock);
    saveDataAsync(L"profili.txt", std::string(), &kProfWrite);
}

static int profIndex(const std::wstring& name) {
    for (int i = 0; i < (int)PF.v.size(); i++) if (profSame(PF.v[i].name, name)) return i;
    return -1;
}

// Le righe di un profilo dalla finestra com'è ora: l'anteprima da settingsText, le schede da
// tabsSerialize (lo stesso testo di impostazioni.txt e schede.txt)
static std::vector<std::wstring> profileCapture() {
    std::vector<std::wstring> out;
    std::string d = settingsText();
    for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) {
        std::wstring l = fromUtf8(d.substr(i, e - i));
        if (profPrevLine(l)) out.push_back(std::move(l));
    }
    d = tabsSerialize();
    for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) out.push_back(fromUtf8(d.substr(i, e - i)));
    return out;
}

// Salva le schede e l'anteprima di adesso come profilo name: nuovo, o aggiornato se il nome c'è già
static void profileSave(const std::wstring& raw) {
    std::wstring name = profName(raw);
    if (name.empty()) return;
    if (!PF.loaded) { // l'elenco non si è letto: salvando si perderebbero gli altri profili
        notice(L"Impossibile salvare il profilo " + name + L": profili.txt non si legge, riprova", false);
        return;
    }
    int i = profIndex(name);
    std::vector<std::wstring> lines = profileCapture();
    if (i >= 0) PF.v[i].lines = lines;
    else PF.v.push_back(Profile{ name, lines });
    A.profile = i >= 0 ? PF.v[i].name : name;
    titleHoldRelease(); // un nome nuovo si vede intero, e la barra si ridispone una volta sola
    layout(); // il nome sul pulsante della barra del titolo
    sessionTouch(); // il nome del profilo torna con le schede riaperte
    profilesWrite(ProfOp{ false, A.profile, std::move(lines), 0, nullptr });
    notice(L"Profilo " + A.profile + (i >= 0 ? L" aggiornato" : L" salvato"), true);
}

static void profileDelete(int i) {
    if (i < 0 || i >= (int)PF.v.size()) return;
    std::wstring name = PF.v[i].name;
    PF.v.erase(PF.v.begin() + i);
    if (profSame(A.profile, name)) { A.profile.clear(); layout(); sessionTouch(); }
    for (size_t k = 0; k < PF.openNew.size();) // aspettava il file per aprirsi: non c'è più (anche se chiesto più volte)
        if (profSame(PF.openNew[k], name)) PF.openNew.erase(PF.openNew.begin() + k);
        else k++;
    profilesWrite(ProfOp{ true, name, {}, 0, nullptr });
    notice(L"Profilo " + name + L" eliminato", true);
}

// L'anteprima del profilo: aperta, posizione e misure. settingsApply legge le righe come quelle di
// impostazioni.txt; apertura e posizione passano poi da previewToggle e previewPlace, che sanno
// cosa liberare e cosa ridisporre (e salvano)
static void profilePreview(const std::vector<std::wstring>& prev) {
    bool open = A.prevOpen, bottom = A.prevBottom;
    settingsApply(prev);
    bool wantOpen = A.prevOpen, wantBottom = A.prevBottom;
    A.prevOpen = open;
    A.prevBottom = bottom;
    if (wantBottom != bottom) previewPlace(wantBottom);
    if (wantOpen != open) previewToggle();
    settingsSave(); // le misure, anche se apertura e posizione non sono cambiate
    layout();
    A.dirty = true;
}

static void profileOpen(int i) {
    if (i < 0 || i >= (int)PF.v.size()) return;
    const Profile& p = PF.v[i];
    if (A.profileNewWindow) { // un'altra finestra, che legge il profilo da profili.txt (sideFastThread)
        // Salvato da poco e non ancora nel file: si apre quando c'è (onProfilesRead)
        // Se una scrittura è già fallita l'esito può non arrivare più (dopo PROFILE_RETRY_MAX
        // tentativi niente messaggi), o arrivare minuti dopo: lo si dice subito
        if (!profPendingSave(p.name)) winOpenNew(std::wstring(), p.name);
        else if (InterlockedCompareExchange(&g_profRetries, 0, 0) > 0)
            notice(L"Impossibile aprire il profilo " + p.name + L" in una nuova finestra: profili.txt non è ancora salvato, riprova", false);
        else PF.openNew.push_back(p.name); // ogni clic una finestra, come col profilo già nel file
        return;
    }
    std::vector<std::wstring> tabs, prev;
    for (const std::wstring& l : p.lines) (profPrevLine(l) ? prev : tabs).push_back(l);
    std::vector<SavedTab> saved;
    int active = 0;
    if (!tabsParse(tabs, saved, active)) return; // profilesParse vuole almeno una scheda
    A.profile = p.name;
    profilePreview(prev); // prima delle schede: la cartella si dispone già alla misura giusta
    tabsReplace(saved, active);
}

// --- tendina dei profili (barra del titolo) ----------------------------------------------------
// Un menu (MENU_PROFILE): i profili, con la spunta su quello in uso, e in fondo "Crea profilo…".
// Sulla voce attiva, al posto della scorciatoia, due glifi: salva (il profilo prende le schede e
// l'anteprima di adesso) ed elimina, con la conferma sul posto del cestino dei preferiti ("Elimina?"
// in C_ERR, poi il secondo clic). "Crea profilo…" diventa una casella per il nome nella tendina
// stessa: Invio salva, Esc torna alla voce. Niente finestre di dialogo (principio 6).
enum { PG_NONE, PG_SAVE, PG_DEL };
// Il tasto premuto è una ripetizione automatica (WM_KEYDOWN, bit 30 di lParam; lo scrive input.cpp):
// Canc tenuto premuto non deve confermare l'eliminazione, né poi andare alla lista come "Sposta nel Cestino"
static thread_local bool g_keyRepeat = false;
// Canc premuto nella tendina e non ancora rilasciato: le sue ripetizioni, anche a tendina chiusa
// dopo la conferma, non vanno alla lista (input.cpp, WM_KEYDOWN)
static thread_local bool g_profDelHeld = false;
struct ProfileMenu {
    int glyph = PG_NONE; // glifo sotto il mouse, sulla voce attiva
    HoverFade glyphFade; // il suo fondo in dissolvenza (DESIGN §5): voce i, glifo g → i * 4 + g
    int armed = -1;      // voce con l'eliminazione da confermare
    bool naming = false; // "Crea profilo…" è la casella del nome
    TextField field;
};
static thread_local ProfileMenu* t_pm = nullptr; // della finestra (base.h, ZF_WIN; winStateNew)
#define PM ZF_WIN(t_pm, "PM")

static bool profNaming() { return A.menu.open && A.menu.kind == MENU_PROFILE && PM.naming; }

// Glifi di una voce: elimina in fondo a destra, salva prima; quadrati alti una riga
static void profGlyphs(float& saveX, float& delX, float& gw) {
    const PopupMenu& m = A.menu;
    gw = m.ih;
    delX = m.x + m.w - floorf(m.pad * 0.5f) - gw;
    saveX = delX - gw;
}
static const wchar_t kProfArmed[] = L"Elimina?";

static void profMenuBuild(double t0, bool fromKeyboard) {
    PopupMenu& m = A.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    m.kind = MENU_PROFILE;
    m.target = -1;
    for (const Profile& p : PF.v) {
        m.labels.push_back(p.name); // deque: l'indirizzo dell'etichetta resta
        menuAdd(m.labels.back().c_str(), M_PROFILE, true, L"");
        if (profSame(p.name, A.profile)) m.items.back().icon = 3;
    }
    // Senza separatore: con molti profili il menu scorre voce per voce, alto un numero intero di voci (menuPlace)
    menuAdd(L"Crea profilo\x2026", M_PROFILE_NEW, true, L"");
    float x, y, w, h;
    chromeRect(CH_PROFILE, x, y, w, h);
    if (fromKeyboard) m.hot = -1; // la prima voce attiva (menuPlace)
    menuPlace(x, y + h, fromKeyboard, t0);
    // Lo spazio dei glifi, e quello della casella del nome; sempre dentro la finestra
    float edge = px(ui::GAP_XS);
    m.w = floorf(std::min((float)G.w - px(ui::GAP_S), std::max(px(ui::PROFILE_MENU_W), m.w + m.ih * 2 + px(ui::GAP_M))));
    if (m.x + m.w > G.w - edge) m.x = floorf(std::max(edge, G.w - edge - m.w));
}

// Dal pulsante o da Ctrl+Shift+P (fromKeyboard: la prima voce già attiva)
static void profMenuOpen(bool fromKeyboard) {
    double t0 = nowMs();
    PM = ProfileMenu();
    profilesRefresh(); // se un'altra finestra li ha cambiati, la tendina si rifà all'arrivo
    profMenuBuild(t0, fromKeyboard);
}

// I profili riletti sono cambiati con la tendina aperta: le voci nuove, senza rifare la dissolvenza
static void profMenuRebuild() {
    if (!A.menu.open || A.menu.kind != MENU_PROFILE) return;
    PopupMenu& m = A.menu;
    double opened = m.openedAt;
    HoverFade fade = m.fade; // la voce attiva non rientra in dissolvenza (hoverFadeMoved, sotto)
    bool onNew = m.hot >= 0 && m.hot < (int)m.items.size() && m.items[m.hot].id == M_PROFILE_NEW;
    int hot = m.hot, first = m.first;
    bool pressed = m.pressed; // un clic già premuto vale al rilascio
    PM.armed = -1;
    PM.glyph = PG_NONE;
    PM.glyphFade = HoverFade(); // le voci cambiano posto: il fondo di un glifo non resta su un'altra
    profMenuBuild(nowMs(), false); // menuPlace rimette in cima un menu che scorre
    m.openedAt = opened;
    m.fade = fade;
    m.pressed = pressed;
    m.hot = onNew ? (int)m.items.size() - 1 : hot < (int)PF.v.size() ? hot : -1;
    hoverFadeMoved(m.fade, m.hot);
    m.first = std::max(0, std::min(first, (int)m.items.size() - m.visible));
    menuEnsureVisible();
}

static void profMenuMove(int x, int y) {
    PopupMenu& m = A.menu;
    int h = menuHit(x, y), g = PG_NONE;
    if (h >= 0 && m.items[h].id == M_PROFILE) {
        float saveX, delX, gw;
        profGlyphs(saveX, delX, gw);
        // Con la conferma, "Elimina?" sta al posto di salva e si clicca come il cestino
        float delL = PM.armed == h ? delX - px(ui::GAP_XS) - (float)textWidth(kProfArmed, (int)wcslen(kProfArmed)) : delX;
        if (x >= delL && x < delX + gw) g = PG_DEL;
        else if (PM.armed != h && x >= saveX && x < saveX + gw) g = PG_SAVE;
    }
    if (h != PM.armed && PM.armed >= 0) { PM.armed = -1; A.dirty = true; } // uscendo dalla voce la conferma si annulla
    if (h != m.hot || g != PM.glyph) { m.hot = h; PM.glyph = g; A.dirty = true; }
}

// Una voce scelta (clic o Invio): un profilo si apre, si salva o si elimina secondo il glifo sotto
// il mouse; "Crea profilo…" diventa la casella del nome
static void profMenuExec(int i) {
    PopupMenu& m = A.menu;
    int id = m.items[i].id;
    // Il secondo clic di un doppio clic (il primo non ha chiuso il menu: ha armato il cestino) non
    // apre, salva né elimina, anche se scivola fuori dal glifo o sulla voce accanto; né apre la
    // casella del nome, se la voce accanto è "Crea profilo…"
    if (A.menu.pressedDbl && !g_menuByKey) return;
    if (id == M_PROFILE_NEW) {
        if (!PM.naming) { PM.naming = true; PM.field.set(L"", 0, 0); }
        m.hot = i;
        A.dirty = true;
        return;
    }
    PM.naming = false;
    if (id != M_PROFILE || i >= (int)PF.v.size()) return;
    int g = g_menuByKey ? PG_NONE : PM.glyph;
    if (g == PG_DEL) {
        // Un clic nuovo, anche in fretta ma fuori dal rettangolo del doppio clic (WM_LBUTTONDOWN),
        // conferma: il secondo clic di un doppio clic si è già fermato sopra
        if (PM.armed != i) { PM.armed = i; A.dirty = true; return; }
        menuClose();
        profileDelete(i);
        return;
    }
    std::wstring name = PF.v[i].name;
    menuClose();
    if (g == PG_SAVE) profileSave(name);
    else profileOpen(i);
}

// true se il tasto è della tendina e non va a menuKey
static bool profMenuKey(WPARAM vk) {
    PopupMenu& m = A.menu;
    if (PM.naming) {
        if (vk == VK_RETURN) {
            std::wstring name = profName(PM.field.text);
            if (name.empty()) return true; // senza nome niente profilo: la casella resta
            PM.naming = false;
            menuClose();
            profileSave(name);
            return true;
        }
        if (vk == VK_ESCAPE) { PM.naming = false; A.dirty = true; return true; } // torna la voce, il menu resta
        if (vk == VK_UP || vk == VK_DOWN) { PM.naming = false; return false; }  // si torna alle voci
        PM.field.key(A.hwnd, vk, GetKeyState(VK_CONTROL) < 0, GetKeyState(VK_SHIFT) < 0);
        A.dirty = true;
        return true; // anche i tasti che la casella non usa: non chiudono il menu mentre si scrive
    }
    PM.glyph = PG_NONE; // da tastiera Invio apre, non salva né elimina
    if (vk == VK_DELETE && g_keyRepeat) return true; // la conferma vuole una pressione nuova
    if (vk == VK_DELETE) g_profDelHeld = true;
    if (vk == VK_DELETE && m.hot >= 0 && m.hot < (int)PF.v.size() && m.items[m.hot].id == M_PROFILE) {
        if (PM.armed != m.hot) { PM.armed = m.hot; A.dirty = true; return true; }
        int i = m.hot;
        menuClose();
        profileDelete(i);
        return true;
    }
    if (PM.armed >= 0) { // ogni altro tasto toglie la conferma. Esc, Invio e Spazio solo quella: Esc
        PM.armed = -1;   // toglie un livello alla volta, e Invio aprirebbe il profilo, cioè sostituirebbe
        A.dirty = true;  // le schede, a chi voleva confermare (scelta di Zyruel: si elimina con Canc)
        if (vk == VK_ESCAPE || vk == VK_RETURN || vk == VK_SPACE) return true;
    }
    return false;
}

static void profMenuChar(wchar_t c) {
    if (!profNaming()) return;
    PM.field.insert(std::wstring(1, c));
    A.dirty = true;
}

// Una volta per frame, prima delle voci (drawMenu)
static void profMenuFade(double dt) {
    int hot = A.menu.hot;
    hoverFadeUpdate(PM.glyphFade, PM.glyph != PG_NONE && hot >= 0 ? hot * 4 + PM.glyph : -1, dt);
}

// Disegno di una voce (drawMenu): la casella al posto di "Crea profilo…" (-1: la riga è fatta);
// sulla voce attiva i glifi. Restituisce dove finisce l'etichetta
static float profMenuItem(int i, float y, float k, float textEnd) {
    const PopupMenu& m = A.menu;
    if (m.items[i].id == M_PROFILE_NEW) {
        if (!PM.naming) return textEnd;
        float in = floorf(m.pad * 0.5f);
        drawField(PM.field, m.x + in, y, m.w - in * 2, m.ih, A.scale, L"Nome del profilo", k);
        return -1;
    }
    if (i != m.hot) return textEnd;
    float saveX, delX, gw;
    profGlyphs(saveX, delX, gw);
    k *= hoverAlpha(m.fade, i); // i glifi entrano con la voce
    auto glyph = [&](float gx, uint32_t cp, int g, uint32_t col) {
        float ga = hoverAlpha(PM.glyphFade, i * 4 + g);
        if (ga > 0) drawChromeBg(gx, y, gw, m.ih, C_HOVER_STRONG, k * ga);
        drawUiIcon(gx, y, gw, m.ih, cp, fadeA(col, k));
    };
    bool armed = PM.armed == i;
    glyph(delX, IC_DELETE, PG_DEL, armed ? C_ERR : PM.glyph == PG_DEL ? C_TEXT : C_DIM_SEL);
    float left = saveX;
    if (armed) {
        int n = (int)wcslen(kProfArmed);
        left = delX - px(ui::GAP_XS) - (float)textWidth(kProfArmed, n);
        drawText(left, y + floorf((m.ih - F.lineH) * 0.5f), kProfArmed, n, fadeA(C_ERR, k));
    } else {
        glyph(saveX, IC_SAVE, PG_SAVE, PM.glyph == PG_SAVE ? C_TEXT : C_DIM_SEL);
    }
    return std::min(textEnd, left - px(ui::GAP_M));
}
