// [z]t — le azioni sui processi (DESIGN §5): chiudi (gentile, poi forzata con la conferma sul posto),
// chiudi l'albero, sospendi e riprendi, priorità, affinità, modalità efficienza, apri percorso, copia, e
// la richiesta dei diritti di amministratore. Il menu del tasto destro e i suoi sottomenu.
//
// Dove girano: le azioni sono poche chiamate al kernel che non aspettano niente (OpenProcess,
// TerminateProcess, SetPriorityClass, PostMessage): sul thread dell'interfaccia, misurate (LOG_ACT).
// Sul thread vanno quelle che possono aspettare: "Apri percorso" (registro, shell), la richiesta dei
// diritti (ShellExecuteEx aspetta la risposta di Windows) e Sospendi/Riprendi (aspettano i thread di
// ogni processo).

// Le parole sulla riga (DESIGN §5): la conferma in C_ERR, l'attesa della chiusura gentile in C_DIM
static const wchar_t kConfirmText[] = L"Terminare?";
static const wchar_t kClosingText[] = L"Chiusura…";

// --- i bersagli ------------------------------------------------------------------------------------
// Le decide partSelRows (servizi.cpp), per tutte le parti. alive: senza i processi già finiti
static std::vector<uint32_t> actRows(bool alive) { return partSelRows(A.procs, alive); }

// Un processo nato da un altro: stesso padre e avviato dopo di lui. Un PID riusato non è un figlio: il
// processo che ha preso il PID di un padre morto è nato dopo, ma suo padre è quello di prima, e un
// processo che ha il PID di un padre nuovo ma è più vecchio di lui non può esserne figlio
static bool procIsChild(const Proc& child, DWORD pid, uint64_t created) {
    return child.ppid == pid && child.pid != pid && !child.gone && procCreated(child) >= created;
}

// root e tutti i suoi discendenti (per padre e ora di avvio), senza ripetizioni, in out
static void actTree(uint32_t root, std::vector<uint32_t>& out) {
    std::vector<uint8_t> in(A.procs.size(), 0);
    for (uint32_t r : out) in[r] = 1;
    if (in[root]) return;
    in[root] = 1;
    out.push_back(root);
    for (size_t i = out.size() - 1; i < out.size(); i++) // la lista cresce mentre la si scorre: a livelli
        for (uint32_t q = 0; q < (uint32_t)A.procs.size(); q++)
            if (!in[q] && procIsChild(A.procs[q], A.procs[out[i]].pid, procCreated(A.procs[out[i]]))) { in[q] = 1; out.push_back(q); }
}

// --- aprire un processo ------------------------------------------------------------------------------
// Il processo di p, non quello che ne ha preso il PID: l'ora di avvio deve essere la stessa. nullptr se
// non si apre (GetLastError: ERROR_ACCESS_DENIED, o ERROR_NOT_FOUND se non c'è più)
static HANDLE actOpenId(DWORD pid, uint64_t created, DWORD access) { // anche da un thread: niente stato dell'app
    HANDLE h = OpenProcess(access | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) { if (GetLastError() == ERROR_INVALID_PARAMETER) SetLastError(ERROR_NOT_FOUND); return nullptr; }
    FILETIME c, e, k, u;
    DWORD code = 0;
    // Anche un processo finito di cui qualcuno tiene un handle si apre: non c'è più, e agirci direbbe «Accesso negato»
    if ((GetProcessTimes(h, &c, &e, &k, &u) && (((uint64_t)c.dwHighDateTime << 32) | c.dwLowDateTime) != created) ||
        (GetExitCodeProcess(h, &code) && code != STILL_ACTIVE)) {
        CloseHandle(h);
        SetLastError(ERROR_NOT_FOUND);
        return nullptr;
    }
    return h;
}
static HANDLE actOpen(const Proc& p, DWORD access) { return actOpenId(p.pid, procCreated(p), access); }

// Il processo c'è ancora? Un processo che non si apre (protetto) si dà per vivo: lo rifiuta actCriticalRefuse
static bool actAlive(const Proc& p) {
    HANDLE h = actOpen(p, 0);
    if (!h) return GetLastError() != ERROR_NOT_FOUND;
    CloseHandle(h);
    return true;
}

// Windows si ferma con una schermata blu se questo processo finisce (csrss, wininit, alcuni svchost): [z]t non lo
// termina né lo sospende mai, nemmeno con i diritti (DESIGN §5, Deciso). Se Windows non risponde vale come critico: chi non si sa
// non si tocca
#ifdef ZF_DEV
static DWORD g_devCritical = 0; // la prova fa passare per critico questo PID: uno vero non si apre senza diritti
#endif
static bool actCritical(HANDLE h) {
#ifdef ZF_DEV
    if (g_devCritical && GetProcessId(h) == g_devCritical) return true;
#endif
    BOOL critical = FALSE;
    return !IsProcessCritical(h, &critical) || critical;
}
// L'errore di un'azione rifiutata da actCritical: il bit 29 è dei programmi, Windows non dà mai questo codice
static const DWORD ACT_ERR_CRITICAL = 0x20000001;
static const DWORD ACT_ERR_NOCPU = 0x20000002;  // l'affinità resterebbe senza processori
static const DWORD ACT_ERR_STILL = 0x20000003;  // ripreso, ma resta sospeso
static std::wstring actCriticalText(const std::wstring& name, int n, bool suspend) {
    std::wstring who = n == 1 ? name + L" è indispensabile a Windows: " : std::to_wstring(n) + L" processi sono indispensabili a Windows: ";
    const wchar_t* why = suspend ? (n == 1 ? L"sospenderlo bloccherebbe il PC" : L"sospenderli bloccherebbe il PC")
                                 : (n == 1 ? L"terminarlo fermerebbe il PC" : L"terminarli fermerebbe il PC");
    return who + why;
}
static void actCriticalNotice(const std::wstring& name, int n, bool suspend) { notice(actCriticalText(name, n, suspend), false); }
// Decide Windows (DESIGN §5): prima di chiedere «Terminare?» e di sospendere si apre ogni riga di rows con il
// diritto del gesto (access: PROCESS_TERMINATE o PROCESS_SUSPEND_RESUME). In denied vanno quelle che Windows non
// lascia aprire così. Torna true, con l'avviso, se tra le righe c'è un processo critico: allora non parte niente
static bool actCriticalRefuse(const std::vector<uint32_t>& rows, DWORD access, std::vector<uint32_t>& denied) {
    double t0 = nowMs(); // si misura qui: chi rifiuta esce senza passare da actEach
    int n = 0;
    std::wstring name;
    for (uint32_t r : rows) {
        HANDLE h = actOpen(A.procs[r], access);
        if (!h) {
            if (GetLastError() == ERROR_NOT_FOUND) continue; // finito: lo dirà l'esito
            denied.push_back(r);
            h = actOpen(A.procs[r], 0); // rifiutato, ma può essere un critico: allora l'avviso è quello
            if (!h) continue;
        }
        if (actCritical(h) && !n++) name = A.procs[r].name;
        CloseHandle(h);
    }
    double ms = nowMs() - t0;
    A.actMs = ms;
    A.actMax = std::max(A.actMax, ms);
    if (ms > ui::LOG_ACT) hitchLog("controllo prima del gesto lento", (unsigned)rows.size(), ms);
    if (n) actCriticalNotice(name, n, access == PROCESS_SUSPEND_RESUME);
    return n > 0;
}
// "Accesso negato a <nome>", prima del gesto (le righe denied) o dal suo esito (actReport): lo scudo dà i diritti
static std::wstring actDeniedText(const std::wstring& name, int n) {
    return L"Accesso negato a " + (n == 1 ? name : std::to_wstring(n) + L" processi");
}
static void actDeniedNotice(const std::wstring& name, int n) { notice(actDeniedText(name, n), false, A.elevated ? 0 : IC_SHIELD); }
static void actDeniedNotice(const std::vector<uint32_t>& denied) { actDeniedNotice(A.procs[denied.front()].name, (int)denied.size()); }

// --- l'esito, in un avviso ----------------------------------------------------------------------------
// I modi di non riuscire: si contano uno per uno, perché con più processi possono essere diversi insieme
enum { FAIL_DENIED, FAIL_GONE, FAIL_CRITICAL, FAIL_NOCPU, FAIL_STILL, FAIL_OTHER, FAIL_KINDS };
struct ActRes {
    int ok = 0, fail = 0;
    int n[FAIL_KINDS] = {};
    std::wstring name[FAIL_KINDS]; // il nome del primo di ogni modo
    DWORD err = 0;                 // l'errore del primo degli altri (FAIL_OTHER)
    std::wstring okName;           // il nome di uno che è riuscito
    std::vector<uint32_t> done;    // le righe riuscite (actEach)
};
struct ActVerb { const wchar_t *done1, *doneN, *fail1, *failN; };
static const ActVerb kVerbKill = { L" terminato", L" processi terminati", L" non terminato", L" processi non terminati" };
static const ActVerb kVerbSuspend = { L" sospeso", L" processi sospesi", L" non sospeso", L" processi non sospesi" };
static const ActVerb kVerbResume = { L" ripreso", L" processi ripresi", L" non ripreso", L" processi non ripresi" };
static const ActVerb kVerbPrio = { L"", L"", L" non cambiato", L" processi non cambiati" };

static void actCount(ActRes& r, const std::wstring& name, bool ok, DWORD err) {
    if (ok) { if (!r.ok++) r.okName = name; return; }
    int k = err == ERROR_ACCESS_DENIED ? FAIL_DENIED : err == ERROR_NOT_FOUND ? FAIL_GONE : err == ACT_ERR_CRITICAL ? FAIL_CRITICAL
          : err == ACT_ERR_NOCPU ? FAIL_NOCPU : err == ACT_ERR_STILL ? FAIL_STILL : FAIL_OTHER;
    r.fail++;
    if (!r.n[k]++) { r.name[k] = name; if (k == FAIL_OTHER) r.err = err; }
}
// "X terminato", o chi non è riuscito e perché (lo scudo dà i diritti); insieme, se sono più cose. custom: il testo
// di un esito riuscito
static void actReport(const ActRes& r, const ActVerb& v, const std::wstring& custom = std::wstring()) {
    std::wstring t;
    auto add = [&](const std::wstring& s) { if (!t.empty()) t += L" · "; t += s; };
    if (r.ok) add(!custom.empty() ? custom : r.ok == 1 ? r.okName + v.done1 : std::to_wstring(r.ok) + v.doneN);
    for (int k = 0; k < FAIL_KINDS; k++) {
        int n = r.n[k];
        if (!n) continue;
        const std::wstring who = n == 1 ? r.name[k] : std::to_wstring(n) + L" processi";
        switch (k) {
        case FAIL_DENIED: add(actDeniedText(r.name[k], n)); break;
        case FAIL_GONE: add(who + (n == 1 ? L" non c'è più" : L" non ci sono più")); break;
        case FAIL_CRITICAL: add(actCriticalText(r.name[k], n, &v == &kVerbSuspend)); break;
        case FAIL_NOCPU: add(L"Serve almeno un processore"); break;
        case FAIL_STILL: add(who + (n == 1 ? L" è ancora sospeso" : L" sono ancora sospesi")); break;
        default: add((n == 1 ? r.name[k] + v.fail1 : std::to_wstring(n) + v.failN) + L" (errore " + std::to_wstring(r.err) + L")"); break;
        }
    }
    if (!t.empty()) notice(t, !r.fail, r.n[FAIL_DENIED] && !A.elevated ? IC_SHIELD : 0);
}

// fn(HANDLE) → BOOL su ogni riga, aperta con access; l'esito si conta (actCount) e il tempo si misura
template <class Fn> static ActRes actEach(const std::vector<uint32_t>& rows, DWORD access, Fn fn) {
    double t0 = nowMs();
    ActRes r;
    for (uint32_t row : rows) {
        const Proc& p = A.procs[row];
        HANDLE h = actOpen(p, access);
        if (!h) { actCount(r, p.name, false, GetLastError()); continue; }
#ifdef ZF_DEV
        // Il controllo anche sull'handle su cui si agisce (devRows ha già guardato tutte le righe)
        if (!devProcOk(h)) { CloseHandle(h); actCount(r, p.name, false, ERROR_ACCESS_DENIED); continue; }
#endif
        BOOL ok = fn(h);
        DWORD e = ok ? 0 : GetLastError(), code = 0;
        // Finito tra l'apertura e l'azione: Windows risponde «Accesso negato»
        if (!ok && GetExitCodeProcess(h, &code) && code != STILL_ACTIVE) e = ERROR_NOT_FOUND;
        CloseHandle(h);
        actCount(r, p.name, ok != FALSE, e ? e : ERROR_GEN_FAILURE);
        if (ok) r.done.push_back(row);
    }
    double ms = nowMs() - t0;
    A.actMs = ms;
    A.actMax = std::max(A.actMax, ms);
    if (ms > ui::LOG_ACT) hitchLog("azione sui processi lenta", (unsigned)rows.size(), ms);
    return r;
}

// --- chiudi ---------------------------------------------------------------------------------------------
// Il primo Canc chiede alle finestre di primo livello del processo di chiudersi, come un clic sulla
// loro ×: l'app può chiedere di salvare. Se dopo CLOSE_WAIT è viva, o nessuna riga ha finestre, la riga chiede
// la conferma sul posto ("Terminare?" in C_ERR, se Windows lascia terminare tutte) e il secondo Canc la termina. Qualsiasi altra cosa la
// annulla (actCancel)
// Le finestre di strumenti si saltano: la barra delle applicazioni e il desktop, di explorer.exe, a un
// WM_CLOSE rispondono con la finestra "Arresta Windows"
static BOOL CALLBACK closeEnum(HWND w, LPARAM lp) {
    DWORD pid = winOwner(w);
    if (!pid) return TRUE;
    // Una finestra disattivata aspetta un suo dialogo, e un dialogo si chiude con la finestra di cui è: chiedere a
    // loro lascerebbe il programma a metà. Quella di proprietà di una finestra invisibile è la sua finestra
    HWND owner = GetWindow(w, GW_OWNER);
    if (!IsWindowEnabled(w) || (owner && IsWindowVisible(owner))) return TRUE;
    auto* m = (std::unordered_map<DWORD, int>*)lp;
    auto it = m->find(pid);
    if (it != m->end() && PostMessageW(w, WM_CLOSE, 0, 0)) it->second++; // un processo elevato (UIPI) non riceve: niente finestre a cui si è chiesto
    return TRUE;
}

static bool actAny(uint8_t act) {
    for (const Proc& p : A.procs) if (p.act == act) return true;
    return false;
}

// Quante righe chiedono "Terminare?", e il nome della prima
static int actAsking(std::wstring& name) {
    int n = 0;
    for (const Proc& p : A.procs) if (p.act == ACT_CONFIRM && !n++) name = p.name;
    return n;
}

// L'avviso con quante righe chiedono, se non è la sola riga del cursore: alcune possono non vedersi (il filtro, un
// gruppo chiuso, più in basso) e il secondo Canc le termina tutte. Dura quanto la domanda e ne segue il conto; un
// avviso arrivato dopo (notice spegne A.actNoteOn) resta il suo tempo, poi il conto torna, a ogni lettura
// (actConfirmCheck). first: la domanda è appena comparsa, e vince sull'avviso che c'è ("Chiesto a … di chiudersi")
static void actNote(bool first) {
    std::wstring name;
    int n = confirmIs(CONFIRM_PROC) ? actAsking(name) : 0;
    bool here = n == 1 && A.sel >= 0 && A.sel < (int)A.view.size() && A.procs[A.view[(size_t)A.sel]].act == ACT_CONFIRM;
    if (n && !here) {
        if (!first && !A.actNoteOn && nowMs() < A.note.until) return;
        notice((n == 1 ? name : std::to_wstring(n) + L" processi") + L" da terminare: Canc per confermare", true);
        KillTimer(UI.hwnd, TIMER_NOTICE);
        A.note.until = 1e18;
        A.actNoteOn = true;
    } else if (A.actNoteOn) {
        A.note.until = 0;
        A.actNoteOn = false;
        UI.dirty = true;
    }
}

// --- le righe di "Chiudi" finché il gesto dura ---------------------------------------------------------
// L'handle di ognuna resta aperto: finché c'è, Windows non dà il suo PID a un altro processo, e né il WM_CLOSE né il
// TerminateProcess vanno a chi è nato dopo. Di "Chiudi l'albero" restano anche padre e ora d'avvio, per trovare chi
// nasce intanto
struct ActMember { DWORD pid; uint64_t created; HANDLE h; };
static std::vector<ActMember> g_gest;
static bool g_gestTree = false;

static void actGestEnd() {
    for (const ActMember& m : g_gest) if (m.h) CloseHandle(m.h);
    g_gest.clear();
    g_gestTree = false;
}
static bool actInGest(const Proc& p) {
    for (const ActMember& m : g_gest) if (m.pid == p.pid && m.created == procCreated(p)) return true;
    return false;
}
// false se il processo non c'è più. Uno che non si apre (protetto) entra senza handle
static bool actGestAdd(const Proc& p) {
    HANDLE h = actOpen(p, 0);
    if (!h && GetLastError() == ERROR_NOT_FOUND) return false;
    g_gest.push_back({ p.pid, procCreated(p), h });
    return true;
}
// Con "Chiudi l'albero": chi è nato intanto da un processo del gesto entra, con i suoi figli, in quello stato
static void actGestChildren(uint8_t act) {
    if (!g_gestTree) return;
    for (size_t i = 0; i < g_gest.size(); i++) { // la lista cresce mentre la si scorre
        const ActMember m = g_gest[i];
        for (Proc& q : A.procs)
            if (procIsChild(q, m.pid, m.created) && !actInGest(q) && actGestAdd(q)) q.act = act;
    }
}

// L'azione in corso, annullata: nessuna riga aspetta più niente
static void actCancel() {
    actGestEnd();
    confirmCancel();
    actNote();
    A.actHold = 0;
    A.actCursor = 0;
    if (!A.closeAt && !actAny(ACT_CONFIRM) && !actAny(ACT_CLOSING)) return;
    for (Proc& p : A.procs) p.act = ACT_NONE;
    A.closeAt = 0;
    KillTimer(UI.hwnd, TIMER_CLOSE);
    UI.dirty = true;
}

// Una riga che aspettava il secondo gesto è finita (procs.cpp): se non ne resta nessuna, la conferma
// del motore non ha più niente da chiedere. Senza, Esc la troverebbe accesa e annullerebbe lei
static void actConfirmCheck() {
    // Chi è nato intanto da un processo del gesto aspetta con lui, prima di dire che il gesto è finito: il padre può
    // essersi chiuso da solo lasciando un figlio. In "Chiusura…" (closeAt) lo chiederà actConfirmArm
    actGestChildren(A.closeAt ? ACT_CLOSING : ACT_CONFIRM);
    if (confirmIs(CONFIRM_PROC) && !actAny(ACT_CONFIRM)) confirmCancel();
    if (!actAny(ACT_CONFIRM) && !actAny(ACT_CLOSING)) actGestEnd();
    actNote();
}

// Il mouse è sulla riga vi della vista (-1: su nessuna, o fuori dalla finestra). Uscire dalla riga che
// chiede "Terminare?" annulla la conferma, come in ogni app (confirmHover, DESIGN comune §7), anche se
// l'ha armata un tasto o il menu e il mouse stava altrove: la regola è una sola. Le righe seguono il
// motore; "Chiusura…" non è una conferma, e il mouse non la tocca. Una riga dello stesso gesto già finita
// (ACT_ENDED) vale come quelle che chiedono: con "Chiudi l'albero" il mouse è di solito sul padre, che si
// chiude per primo, e un suo movimento lì lascerebbe vivi i figli senza dirlo
static void actHover(int vi) {
    if (!confirmIs(CONFIRM_PROC)) return;
    if (!procsShown()) vi = -1; // le righe di un'altra parte non sono processi
    uint8_t act = vi >= 0 ? A.procs[A.view[(size_t)vi]].act : (uint8_t)ACT_NONE;
    confirmHover(act == ACT_CONFIRM || act == ACT_ENDED ? CONFIRM_PROC : -1);
    if (confirmIs(CONFIRM_PROC)) return;
    for (Proc& p : A.procs) if (p.act == ACT_CONFIRM) p.act = ACT_NONE;
    actGestEnd();
    actNote();
    UI.dirty = true;
}

// La domanda deve stare dove si guarda: il secondo Canc termina tutte le righe che chiedono, e il cursore può essere
// passato da solo a un'altra (la sua era finita e se n'è andata). Se la riga del cursore non è del gesto né quella
// da cui è partito (A.actCursor), il cursore va alla prima che chiede; se nella vista non ce n'è nessuna (il filtro,
// un gruppo chiuso) la domanda si annulla e un avviso lo dice. Dopo ogni vista rifatta (procsViewRebuild), quando la
// domanda compare e al ripristino da ridotta a icona (appResized)
static void actCursorCheck() {
    if (!confirmIs(CONFIRM_PROC) || !procsShown() || A.minimized) return;
    if (A.sel >= 0 && A.sel < (int)A.view.size()) {
        const Proc& c = A.procs[A.view[(size_t)A.sel]];
        // Il conto di onProcs è di prima della vista rifatta: se il cursore è arrivato da solo sull'unica che chiede non serve più
        if (c.act != ACT_NONE || c.key == A.actCursor) { A.actCursor = c.key; actNote(); return; }
    }
    for (size_t i = 0; i < A.view.size(); i++) {
        if (A.procs[A.view[i]].act != ACT_CONFIRM) continue;
        A.sel = (int)i;
        A.actCursor = A.procs[A.view[i]].key; // la mossa è di [z]t: la riga non diventa scelta (A.pick)
        tableEnsureVisible(A, A);
        // Senza actHover: la riga che lo scorrimento porta sotto il mouse fermo annullerebbe la domanda
        if (A.mx >= 0) { A.hover = rowAt(A.mx, A.my); hoverFadeMoved(A.rowFade, A.hover); }
        actNote();
        UI.dirty = true;
        return;
    }
    std::wstring name;
    int n = actAsking(name);
    actCancel();
    if (!n) return;
    notice(n == 1 ? name + L" non terminato: non si vede nella lista" : std::to_wstring(n) + L" processi non terminati: non si vedono nella lista", false);
    A.actHold = nowMs() + ui::NOTICE_ERROR;
}

static void actAsk() {
    confirmSet(CONFIRM_PROC);
    actNote(true);
    actCursorCheck();
}

// Canc: se una riga aspetta la conferma la termina; se aspetta la chiusura gentile salta l'attesa;
// altrimenti comincia (tree: anche chi è nato dal processo)
static void actTerminate() {
    actGestChildren(ACT_CONFIRM);
    std::vector<uint32_t> rows;
    bool self = false; // [z]t stesso: chiude la sua finestra (salva le impostazioni), non si termina da fuori
    for (uint32_t r = 0; r < (uint32_t)A.procs.size(); r++) {
        if (A.procs[r].act != ACT_CONFIRM || A.procs[r].gone) continue;
        if (A.procs[r].pid == GetCurrentProcessId()) self = true;
        else rows.push_back(r);
    }
#ifdef ZF_DEV
    DevHold hold;
    if (!devRows(rows, hold, false)) return;
#endif
    ActRes res = actEach(rows, PROCESS_TERMINATE, [](HANDLE h) -> BOOL {
        // actCloseCmd l'ha già guardato: qui sull'handle che si termina, perché un processo può diventarlo dopo
        if (actCritical(h)) { SetLastError(ACT_ERR_CRITICAL); return FALSE; }
        return TerminateProcess(h, 1);
    });
    for (Proc& p : A.procs) if (p.act == ACT_CONFIRM) p.act = ACT_NONE; // un processo che non è riuscito non resta in attesa
    A.actCursor = 0; // il gesto è arrivato in fondo: un altro Canc ne comincia uno nuovo
    actGestEnd();
    confirmCancel();
    actNote();
    actReport(res, kVerbKill);
    if (self) PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
    UI.dirty = true;
}

// Finita l'attesa di "Chiusura…" (scaduta, o saltata con un secondo Canc): chi è ancora vivo chiede "Terminare?",
// chi è finito no, anche se la lettura non l'ha ancora visto
static void actConfirmArm() {
    KillTimer(UI.hwnd, TIMER_CLOSE);
    A.closeAt = 0;
    double t0 = nowMs();
    actGestChildren(ACT_CLOSING);
    std::vector<uint32_t> alive, denied;
    int n = 0;
    for (uint32_t r = 0; r < (uint32_t)A.procs.size(); r++) {
        Proc& p = A.procs[r];
        if (p.act != ACT_CLOSING) continue;
        n++;
        if (actAlive(p)) alive.push_back(r);
        else p.act = ACT_ENDED;
    }
    // A chi Windows non lascia terminare si è solo chiesto di chiudersi: se è ancora vivo nessuna riga chiede
    const bool critical = actCriticalRefuse(alive, PROCESS_TERMINATE, denied);
    if (critical || !denied.empty()) {
        if (!critical) actDeniedNotice(denied);
        for (Proc& p : A.procs) p.act = ACT_NONE;
        A.actCursor = 0; // il gesto è finito
        actGestEnd();
    } else if (alive.size() == 1 && A.procs[alive.front()].pid == GetCurrentProcessId()) {
        // Resta solo [z]t, che si chiude per ultimo: la sua finestra, senza domanda
        for (Proc& p : A.procs) p.act = ACT_NONE;
        actGestEnd();
        PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
    } else if (!alive.empty()) {
        for (uint32_t r : alive) A.procs[r].act = ACT_CONFIRM;
        actAsk();
    } else {
        A.actCursor = 0;
        actGestEnd();
    }
    double ms = nowMs() - t0;
    A.actMs = ms;
    A.actMax = std::max(A.actMax, ms);
    if (ms > ui::LOG_ACT) hitchLog("chiudi: attesa finita, lenta", (unsigned)n, ms);
    UI.dirty = true;
}

static void actCloseCmd(bool tree) {
    if (actAny(ACT_CONFIRM)) { actTerminate(); return; }
    if (actAny(ACT_CLOSING)) { actConfirmArm(); return; } // non aspettare oltre: la conferma subito
    // La domanda si è appena annullata da sola (actCursorCheck): questo Canc era per lei. Finché si legge l'avviso
    // non agisce; un altro tasto o un clic lo libera (actCancel)
    if (nowMs() < A.actHold) return;
    std::vector<uint32_t> rows;
    for (uint32_t r : actRows(true)) {
        if (tree) actTree(r, rows);
        else if (std::find(rows.begin(), rows.end(), r) == rows.end()) rows.push_back(r);
    }
    if (rows.empty()) { partNoRows(); return; }
    const DWORD me = GetCurrentProcessId();
    double t0 = nowMs();
    std::vector<uint32_t> denied;
    if (actCriticalRefuse(rows, PROCESS_TERMINATE, denied)) return; // anche nell'albero, e prima di chiedere alle finestre
#ifdef ZF_DEV
    DevHold hold; // vive fino alla fine di EnumWindows: i PID a cui si scrive sono quelli controllati
    if (!devRows(rows, hold, true) || rows.empty()) return;
#endif
    auto measure = [&] { // anche quando si rifiuta: le finestre si sono già guardate
        double ms = nowMs() - t0;
        A.actMs = ms;
        A.actMax = std::max(A.actMax, ms);
        if (ms > ui::LOG_ACT) hitchLog("chiudi: finestre lente", (unsigned)rows.size(), ms);
    };
    actGestEnd();
    g_gestTree = tree;
    std::wstring gone; // il nome di uno finito
    size_t k = 0;
    for (uint32_t r : rows) {
        if (actGestAdd(A.procs[r])) rows[k++] = r;
        else gone = A.procs[r].name;
    }
    rows.resize(k);
    denied.erase(std::remove_if(denied.begin(), denied.end(), [&](uint32_t r) { return std::find(rows.begin(), rows.end(), r) == rows.end(); }), denied.end());
    if (rows.empty()) { actGestEnd(); notice(gone + L" non c'è più", false); return; }
    if (A.holdState == HOLD_DONE) A.holdAgain = true; // finiti i trovati, la ricerca può ripartire (holdTick)
    // Solo [z]t: la sua finestra si chiude (salva le impostazioni)
    if (rows.size() == 1 && A.procs[rows.front()].pid == me) { actGestEnd(); PostMessageW(UI.hwnd, WM_CLOSE, 0, 0); return; }
    // PID → finestre a cui si è chiesto di chiudersi. A [z]t no: si chiude per ultimo. Prima a chi Windows non lascia terminare: se uno di loro non
    // ha una finestra che la riceve non si potrà chiudere in nessun modo, e non parte niente per nessuna riga
    std::unordered_map<DWORD, int> windows, rest;
    for (uint32_t r : denied) windows[A.procs[r].pid] = 0;
    if (!denied.empty()) EnumWindows(closeEnum, (LPARAM)&windows);
    for (uint32_t r : denied)
        if (!windows[A.procs[r].pid]) { actDeniedNotice(denied); actGestEnd(); measure(); return; }
    for (uint32_t r : rows)
        if (A.procs[r].pid != me && !windows.count(A.procs[r].pid)) rest[A.procs[r].pid] = 0;
    EnumWindows(closeEnum, (LPARAM)&rest);
    windows.insert(rest.begin(), rest.end());
    int asked = 0;
    for (uint32_t r : rows) if (windows[A.procs[r].pid]) asked++;
    // Un gesto, una sola attesa e una sola domanda: se una riga aspetta la chiusura gentile aspettano tutte,
    // anche quelle senza finestre. Con la domanda già su alcune, il mouse sulle altre la annullerebbe; e un
    // figlio può finire da solo con il padre
    for (Proc& p : A.procs) p.act = ACT_NONE; // le righe finite (ACT_ENDED) del gesto di prima
    for (uint32_t r : rows) A.procs[r].act = asked ? ACT_CLOSING : ACT_CONFIRM;
    A.cursorMoved = true; // da qui il cursore segue il suo processo, anche se non l'ha mosso nessuno
    A.actCursor = A.sel >= 0 && A.sel < (int)A.view.size() ? A.procs[A.view[(size_t)A.sel]].key : 0;
    if (!asked) actAsk(); // nessuna finestra: non c'è niente da chiedere con le buone
    else {
        A.closeAt = nowMs() + ui::CLOSE_WAIT;
        SetTimer(UI.hwnd, TIMER_CLOSE, ui::CLOSE_WAIT + 1, nullptr);
        std::wstring who;
        for (uint32_t r : rows) if (windows[A.procs[r].pid]) { who = A.procs[r].name; break; }
        notice(asked == 1 ? L"Chiesto a " + who + L" di chiudersi" : L"Chiesto a " + std::to_wstring(asked) + L" processi di chiudersi", true);
    }
    measure();
    UI.dirty = true;
}

// TIMER_CLOSE: CLOSE_WAIT è passato
static void actCloseTimer() {
    KillTimer(UI.hwnd, TIMER_CLOSE);
    double left = A.closeAt - nowMs();
    if (A.closeAt && left > 0) { SetTimer(UI.hwnd, TIMER_CLOSE, (UINT)left + 1, nullptr); return; } // il timer di Windows può arrivare in anticipo
    actConfirmArm();
}

// --- sospendi, riprendi, priorità, affinità, efficienza ---------------------------------------------------
typedef LONG(NTAPI* PFN_NtProc)(HANDLE);
static PFN_NtProc ntProcFn(const char* name) {
    return (PFN_NtProc)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), name);
}

// Il risultato di un lavoro su un thread: kind 0 apri percorso, 1 diritti, 2 sospendi o riprendi, 3 le impostazioni di avvio
struct ActDone {
    int kind = 0;
    DWORD err = 0;
    std::wstring text;
    ActRes res;                  // kind 2: l'esito, contato sul thread
    bool resume = false;         // kind 2
    std::vector<uint64_t> keys;  // kind 2: i processi toccati (chiavi, le righe si compattano)
    double ms = 0;               // kind 2: quanto ha impiegato il thread
    uint64_t gen = 0;            // kind 1: quale richiesta (g_elevating)
};
ZF_WORK(WM_APP_ACTDONE, ActDone)
struct ActReq { HWND hwnd; std::wstring path, name; bool elevated = false; int part = PART_PROCS; uint64_t gen = 0; }; // part, gen: la richiesta dei diritti

// NtSuspendProcess e NtResumeProcess aspettano che ogni thread del processo si fermi o riparta: con molti
// processi, o uno con molti thread, il thread dell'interfaccia resterebbe fermo. Quindi su un thread, con
// una copia di ciò che serve (mai A.procs da lì)
struct ActTarget { DWORD pid; uint64_t created, key; std::wstring name; };
struct ActSusp { HWND hwnd; bool resume; std::vector<ActTarget> t; };

static bool g_susBusy = false; // un lavoro di sospendi/riprendi è in corso (thread UI)
static double g_susSince = 0;  // da quando (nowMs)
static void suspendRun(std::unique_ptr<ActSusp> r) {
    std::unique_ptr<ActDone> d(new ActDone);
    d->kind = 2;
    d->resume = r->resume;
    double t0 = nowMs();
    PFN_NtProc fn = ntProcFn(r->resume ? "NtResumeProcess" : "NtSuspendProcess");
    std::vector<DWORD> errs;
    for (const ActTarget& t : r->t) {
        DWORD err = 0;
        HANDLE h = actOpenId(t.pid, t.created, PROCESS_SUSPEND_RESUME);
        if (!h) err = GetLastError();
#ifdef ZF_DEV
        // Il lavoro è passato sul thread: il controllo si rifà sul suo handle, quello su cui si agisce
        else if (!devProcOk(h)) { CloseHandle(h); err = ERROR_ACCESS_DENIED; }
#endif
        // actSuspend l'ha già guardato: qui sull'handle che si sospende, come in actTerminate
        else if (!r->resume && actCritical(h)) { CloseHandle(h); err = ACT_ERR_CRITICAL; }
        else {
            LONG st = fn(h);
            CloseHandle(h);
            if (st < 0) err = st == (LONG)0xC0000022L ? ERROR_ACCESS_DENIED : ERROR_GEN_FAILURE; // STATUS_ACCESS_DENIED
        }
        errs.push_back(err);
    }
    // Sospeso più volte (da un altro programma, o un altro [z]t): un Riprendi ne toglie una sola
    std::vector<DWORD> still;
    if (r->resume) still = procsSuspendedNow();
    for (size_t i = 0; i < r->t.size(); i++) {
        const ActTarget& t = r->t[i];
        DWORD err = errs[i];
        if (!err && std::find(still.begin(), still.end(), t.pid) != still.end()) err = ACT_ERR_STILL;
        actCount(d->res, t.name, !err, err);
        if (!err) d->keys.push_back(t.key);
    }
    d->ms = nowMs() - t0;
    HWND h = r->hwnd;
    workPost<WM_APP_ACTDONE>(h, d.release());
}

static void actSuspend(bool resume) {
    if (!ntProcFn(resume ? "NtResumeProcess" : "NtSuspendProcess")) { notice(L"Windows non permette di sospendere i processi", false); return; }
    // Finché il lavoro di prima non è finito, p.suspended è ancora quello vecchio: due Sospendi di fila
    // sospenderebbero due volte (e servirebbero due Riprendi)
    if (g_susBusy) {
        double s = (nowMs() - g_susSince) / 1000;
        notice(nowMs() - g_susSince > ui::SUSPEND_LATE ? L"Un'altra sospensione è in corso da " + std::to_wstring((int)s) + L" s: un processo non risponde"
                                                       : L"Un'altra sospensione è ancora in corso", nowMs() - g_susSince <= ui::SUSPEND_LATE);
        return;
    }
    std::unique_ptr<ActSusp> r(new ActSusp{ A.hwnd, resume, {} });
    bool self = false;
    std::vector<uint32_t> rows = actRows(true);
    if (rows.empty()) { partNoRows(); return; }
    if (!resume) { // riprenderne uno sospeso da altri si può
        std::vector<uint32_t> denied;
        if (actCriticalRefuse(rows, PROCESS_SUSPEND_RESUME, denied)) return;
        if (!denied.empty()) { actDeniedNotice(denied); return; }
    }
#ifdef ZF_DEV
    DevHold hold;
    if (!devRows(rows, hold, false)) return;
#endif
    for (uint32_t row : rows) {
        const Proc& p = A.procs[row];
        if (p.pid == GetCurrentProcessId()) { self = true; continue; } // sospendere [z]t ferma anche la sua finestra, e nessuno lo riprende
        if (p.suspended == resume) r->t.push_back({ p.pid, procCreated(p), p.key, p.name }); // solo chi cambia
    }
    if (self) notice(L"[z]t non può sospendere se stesso", false); // se gli altri partono, l'esito li sostituisce
    if (r->t.empty()) {
        if (!self) notice(resume ? L"Nessun processo sospeso da riprendere" : L"Già sospesi", true);
        return;
    }
    if (workStart<suspendRun>(r)) { g_susBusy = true; g_susSince = nowMs(); }
    else workStartFailed(L"Impossibile avviare l'azione");
}

// L'esito di sospendi/riprendi: lo stato subito (senza aspettare la lettura dopo) per chi è riuscito, poi l'avviso
static void onSuspendDone(const ActDone& d) {
    for (uint64_t k : d.keys) {
        auto it = A.byKey.find(k);
        if (it == A.byKey.end()) continue;
        A.procs[it->second].suspended = !d.resume;
        A.procs[it->second].susHold = nowMs() + ui::SUSPEND_HOLD; // una lettura già partita è di prima: non lo rimette com'era
    }
    g_susBusy = false;
    A.susMs = d.ms;
    A.susMax = std::max(A.susMax, d.ms);
    if (d.ms > ui::LOG_SUSPEND) hitchLog("sospendi: lento (thread)", (unsigned)d.keys.size(), d.ms);
    actReport(d.res, d.resume ? kVerbResume : kVerbSuspend);
    UI.dirty = true;
}

// (I nomi, le classi e le priorità di base dei cinque livelli sono in app.h: li usano anche la colonna
// Priorità e il suo filtro)
static void actPriority(int level) {
    if (level < 0 || level > 4) return;
    std::vector<uint32_t> rows = actRows(true);
    if (rows.empty()) { partNoRows(); return; }
#ifdef ZF_DEV
    DevHold hold;
    if (!devRows(rows, hold, false)) return;
#endif
    ActRes res = actEach(rows, PROCESS_SET_INFORMATION, [&](HANDLE h) { return SetPriorityClass(h, kPrioClass[level]); });
    for (uint32_t r : res.done) A.procs[r].basePrio = kPrioBase[level];
    std::wstring who = res.ok == 1 ? res.okName : std::to_wstring(res.ok) + L" processi";
    actReport(res, kVerbPrio, res.ok ? L"Priorità di " + who + L": " + kPrioName[level] : std::wstring());
    UI.dirty = true;
}

// L'affinità del processo di p: i processori del gruppo 0 che può usare, e quelli che ci sono
static bool procAffinity(const Proc& p, DWORD_PTR& mask, DWORD_PTR& sys) {
    HANDLE h = actOpen(p, 0);
    if (!h) return false;
    BOOL ok = GetProcessAffinityMask(h, &mask, &sys);
    CloseHandle(h);
    return ok != FALSE;
}
// La riga che guida fra quelle di un'azione (partRef); se il suo processo è finito e la lettura non l'ha ancora
// detto, la prima viva: da una finita lo stato non si legge
static uint32_t actLiveRef(const std::vector<uint32_t>& rows) {
    uint32_t ref = partRef(rows);
    if (actAlive(A.procs[ref])) return ref;
    for (uint32_t r : rows) if (actAlive(A.procs[r])) return r;
    return ref;
}
// Perché procAffinity non è riuscita
static void procAffinityNotice(const Proc& p) {
    if (GetLastError() == ERROR_NOT_FOUND) notice(p.name + L" non c'è più", false);
    else actDeniedNotice(p.name, 1);
}

// Un processore acceso o spento per i processi scelti; il bit lo decide la riga che guida, actLiveRef (se ce
// l'ha acceso si spegne per tutti, altrimenti si accende per tutti). all: tutti i processori
static void actAffinity(int cpu, bool all) {
    std::vector<uint32_t> rows = actRows(true);
    if (rows.empty()) { partNoRows(); return; }
#ifdef ZF_DEV
    DevHold hold;
    if (!devRows(rows, hold, false)) return;
#endif
    if (rows.empty()) return;
    DWORD_PTR cur = 0, sys = 0;
    const uint32_t ref = actLiveRef(rows);
    if (!procAffinity(A.procs[ref], cur, sys)) { procAffinityNotice(A.procs[ref]); return; }
    bool on = !all && !(cur >> cpu & 1); // il bit del cursore, rovesciato
    ActRes res = actEach(rows, PROCESS_SET_INFORMATION, [&](HANDLE h) {
        DWORD_PTR m = 0, s = 0;
        if (!GetProcessAffinityMask(h, &m, &s)) return FALSE;
        DWORD_PTR n = all ? s : on ? (m | ((DWORD_PTR)1 << cpu)) : (m & ~((DWORD_PTR)1 << cpu));
        if (!n) { SetLastError(ACT_ERR_NOCPU); return FALSE; }
        return SetProcessAffinityMask(h, n);
    });
    actReport(res, kVerbPrio, res.ok ? L"Affinità di " + (res.ok == 1 ? res.okName : std::to_wstring(res.ok) + L" processi") + L" cambiata" : std::wstring());
    UI.dirty = true;
}

// La modalità efficienza: limite di velocità del processo (EcoQoS) e priorità Bassa, come in Windows
static bool procEfficiency(const Proc& p) {
    HANDLE h = actOpen(p, 0);
    if (!h) return false;
    PROCESS_POWER_THROTTLING_STATE st = {};
    st.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION; // anche per leggere: senza, Windows rifiuta la domanda
    bool on = GetProcessInformation(h, ProcessPowerThrottling, &st, sizeof(st)) &&
              (st.ControlMask & PROCESS_POWER_THROTTLING_EXECUTION_SPEED) && (st.StateMask & PROCESS_POWER_THROTTLING_EXECUTION_SPEED);
    CloseHandle(h);
    return on;
}
static void actEfficiency() {
    std::vector<uint32_t> rows = actRows(true);
    if (rows.empty()) { partNoRows(); return; }
#ifdef ZF_DEV
    DevHold hold;
    if (!devRows(rows, hold, false)) return;
#endif
    if (rows.empty()) return;
    bool on = !procEfficiency(A.procs[actLiveRef(rows)]);
    ActRes res = actEach(rows, PROCESS_SET_INFORMATION, [&](HANDLE h) {
        PROCESS_POWER_THROTTLING_STATE st = {};
        st.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
        if (on) st.ControlMask = st.StateMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED; // spento: Windows decide da solo
        if (!SetProcessInformation(h, ProcessPowerThrottling, &st, sizeof(st))) return FALSE;
        return SetPriorityClass(h, on ? IDLE_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
    });
    for (uint32_t r : res.done) A.procs[r].basePrio = on ? PRIO_EFFICIENT : PRIO_NORMAL;
    std::wstring who = res.ok == 1 ? res.okName : std::to_wstring(res.ok) + L" processi";
    actReport(res, kVerbPrio, res.ok ? L"Modalità efficienza " + std::wstring(on ? L"accesa" : L"spenta") + L" per " + who : std::wstring());
    UI.dirty = true;
}

// --- apri percorso, richiesta dei diritti (su un thread) ---------------------------------------------------
// (ActDone, ActReq e ActSusp sono sopra, con sospendi)

// [z]f è il file explorer predefinito (il suo verbo "z-f" su Directory\shell, DESIGN [z]f "Integrazione")?
// Allora l'exe del suo comando; SHOpenFolderAndSelectItems no: senza diritti parla con Explorer e non passa
// dal verbo (lo dice integration.cpp di [z]f), quindi per [z]f serve il suo exe con /select,
static bool zfDefaultExe(std::wstring& exe) {
    wchar_t verb[64] = {}, cmd[1024] = {};
    DWORD n = sizeof(verb), m = sizeof(cmd);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell", nullptr, RRF_RT_REG_SZ, nullptr, verb, &n) != ERROR_SUCCESS ||
        wcscmp(verb, L"z-f")) return false;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell\\z-f\\command", nullptr, RRF_RT_REG_SZ, nullptr, cmd, &m) != ERROR_SUCCESS ||
        cmd[0] != L'"') return false;
    wchar_t* q = wcschr(cmd + 1, L'"');
    if (!q) return false;
    exe.assign(cmd + 1, q);
    return GetFileAttributesW(exe.c_str()) != INVALID_FILE_ATTRIBUTES;
}

static DWORD shellDesktopOpen(const wchar_t* target, const wchar_t* args = nullptr); // sotto

static void openRun(std::unique_ptr<ActReq> r) {
    std::unique_ptr<ActDone> d(new ActDone);
    d->text = r->name;
    std::wstring exe;
    // Con i diritti mai un programma scritto nel registro dell'utente (una chiave che un programma senza diritti
    // può riscrivere): partirebbe con i diritti, senza richiesta. Nemmeno SHOpenFolderAndSelectItems va bene: in un
    // processo con i diritti avvia il verbo di Directory scritto in HKCU ([z]f quando è il predefinito, o qualsiasi
    // cosa ci stia). Si avvia l'explorer.exe di Windows, che passa la cartella alla shell già aperta, senza diritti;
    // se la shell è di un altro account (i diritti presi con la sua password) non può, e allora lo avvia lei
    wchar_t win[MAX_PATH];
    std::vector<BYTE> sid;
    bool me = true;
    const bool byShell = r->elevated && (userWho(sid, me) || !me);
    if (r->elevated) {
        UINT n = GetWindowsDirectoryW(win, MAX_PATH);
        if (n && n < MAX_PATH) exe = std::wstring(win, n) + L"\\explorer.exe";
    }
    if (r->elevated && GetFileAttributesW(r->path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        d->err = GetLastError(); // explorer.exe /select su un file che non c'è apre un'altra cartella senza dirlo
    } else if (byShell) {
        d->err = shellDesktopOpen(exe.c_str(), (L"/select,\"" + r->path + L"\"").c_str());
    } else if (r->elevated || zfDefaultExe(exe)) {
        std::wstring cmd = L"\"" + exe + L"\" /select,\"" + r->path + L"\"";
        STARTUPINFOW si = { sizeof(si) };
        PROCESS_INFORMATION pi = {};
        if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
        else d->err = GetLastError();
    } else {
        HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        PIDLIST_ABSOLUTE pidl = ILCreateFromPathW(r->path.c_str());
        HRESULT hr = pidl ? SHOpenFolderAndSelectItems(pidl, 0, nullptr, 0) : HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        if (pidl) ILFree(pidl);
        if (SUCCEEDED(co)) CoUninitialize();
        if (FAILED(hr)) d->err = (DWORD)(HRESULT_FACILITY(hr) == FACILITY_WIN32 ? HRESULT_CODE(hr) : hr);
    }
    HWND h = r->hwnd;
    workPost<WM_APP_ACTDONE>(h, d.release());
}

// Apre target con la shell del desktop, che gira senza i diritti di [z]t: chiunque risponda a target parte senza. È il
// modo documentato da Microsoft (l'esempio "Execute in Explorer"): la finestra del desktop, la sua vista, e da lì la
// ShellExecute del processo di explorer.exe. Con args target è un programma, e quelli i suoi argomenti. 0, o l'errore
// (anche senza una shell aperta)
static DWORD shellDesktopOpen(const wchar_t* target, const wchar_t* args) {
    // oleaut32 si carica qui: serve solo per queste stringhe
    typedef BSTR(WINAPI * PFN_Alloc)(const OLECHAR*);
    typedef void(WINAPI * PFN_Free)(BSTR);
    HMODULE ole = LoadLibraryExW(L"oleaut32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    PFN_Alloc alloc = ole ? (PFN_Alloc)(void*)GetProcAddress(ole, "SysAllocString") : nullptr;
    PFN_Free release = ole ? (PFN_Free)(void*)GetProcAddress(ole, "SysFreeString") : nullptr;
    if (!alloc || !release) return ERROR_PROC_NOT_FOUND;
    HRESULT co = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    IShellWindows* wins = nullptr;
    IDispatch *desk = nullptr, *back = nullptr, *app = nullptr;
    IServiceProvider* sp = nullptr;
    IShellBrowser* browser = nullptr;
    IShellView* view = nullptr;
    IShellFolderViewDual* dual = nullptr;
    IShellDispatch2* shell = nullptr;
    VARIANT where = {}, none = {};
    where.vt = VT_I4; // lVal 0: CSIDL_DESKTOP
    long hwnd = 0;
    HRESULT hr = CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_LOCAL_SERVER, IID_IShellWindows, (void**)&wins);
    if (SUCCEEDED(hr)) hr = wins->FindWindowSW(&where, &none, SWC_DESKTOP, &hwnd, SWFO_NEEDDISPATCH, &desk);
    if (hr == S_FALSE || (SUCCEEDED(hr) && !desk)) hr = HRESULT_FROM_WIN32(ERROR_NOT_FOUND); // nessuna shell aperta
    if (SUCCEEDED(hr)) hr = desk->QueryInterface(IID_IServiceProvider, (void**)&sp);
    if (SUCCEEDED(hr)) hr = sp->QueryService(SID_STopLevelBrowser, IID_IShellBrowser, (void**)&browser);
    if (SUCCEEDED(hr)) hr = browser->QueryActiveShellView(&view);
    if (SUCCEEDED(hr)) hr = view->GetItemObject(SVGIO_BACKGROUND, IID_IDispatch, (void**)&back);
    if (SUCCEEDED(hr)) hr = back->QueryInterface(IID_IShellFolderViewDual, (void**)&dual);
    if (SUCCEEDED(hr)) hr = dual->get_Application(&app);
    if (SUCCEEDED(hr)) hr = app->QueryInterface(IID_IShellDispatch2, (void**)&shell);
    if (SUCCEEDED(hr)) {
        AllowSetForegroundWindow(ASFW_ANY); // la pagina la apre un altro processo: senza, resterebbe dietro [z]t
        BSTR file = alloc(target);
        VARIANT show = {}, with = {};
        show.vt = VT_I4;
        show.lVal = SW_SHOWNORMAL;
        if (args) { with.vt = VT_BSTR; with.bstrVal = alloc(args); }
        hr = file && (!args || with.bstrVal) ? shell->ShellExecute(file, with, none, none, show) : E_OUTOFMEMORY;
        release(file);
        if (args) release(with.bstrVal);
    }
    for (IUnknown* u : { (IUnknown*)shell, (IUnknown*)app, (IUnknown*)dual, (IUnknown*)back, (IUnknown*)view, (IUnknown*)browser, (IUnknown*)sp, (IUnknown*)desk, (IUnknown*)wins })
        if (u) u->Release();
    if (SUCCEEDED(co)) CoUninitialize();
    return SUCCEEDED(hr) ? 0 : (DWORD)(HRESULT_FACILITY(hr) == FACILITY_WIN32 ? HRESULT_CODE(hr) : hr);
}

// La pagina App > Avvio delle Impostazioni di Windows. Chi apre ms-settings: lo può riscrivere in HKCU anche un
// programma senza diritti: con i diritti di [z]t lo apre la shell del desktop
static void runSettingsRun(std::unique_ptr<ActReq> r) {
    static const wchar_t kPage[] = L"ms-settings:startupapps";
    std::unique_ptr<ActDone> d(new ActDone);
    d->kind = 3;
    d->err = r->elevated ? shellDesktopOpen(kPage) : shellOpenNow(kPage, true);
    HWND h = r->hwnd;
    workPost<WM_APP_ACTDONE>(h, d.release());
}
static void runSettingsOpen() {
    A.runSettings = true; // da adesso ogni ritorno a [z]t rilegge: l'elenco si cambia là
#ifdef ZF_DEV
    if (!g_runTest.empty()) return; // le prove non aprono finestre sullo schermo di chi usa il PC
#endif
    std::unique_ptr<ActReq> r(new ActReq{ A.hwnd, L"", L"", A.elevated });
    if (!workStart<runSettingsRun>(r)) workStartFailed(L"Impossibile aprire le impostazioni di avvio");
}

#ifdef ZF_DEV
// La prova del clic sul percorso (devAsk): si guarda chi si aprirebbe, e non si apre niente (la cartella comparirebbe
// sullo schermo di chi usa il PC)
static bool g_devNoOpen = false;
static DWORD g_devOpened = 0;
#endif
static void actOpenPathOf(const Proc& p) {
#ifdef ZF_DEV
    if (g_devNoOpen) { g_devOpened = p.pid; return; }
#endif
    if (p.path.empty()) { notice(L"Nessun percorso per " + p.name, false); return; }
    std::unique_ptr<ActReq> r(new ActReq{ A.hwnd, p.path, p.name, A.elevated });
    std::wstring fail = L"Impossibile aprire la cartella di " + p.name; // prima di workStart: comporlo dopo può cambiare il codice
    if (!workStart<openRun>(r)) workStartFailed(fail.c_str());
}
// Dal menu o da Ctrl+Invio: il percorso della riga che guida
static void actOpenPath() {
    std::vector<uint32_t> rows = actRows(false);
    if (rows.empty()) { partNoRows(); return; }
    actOpenPathOf(A.procs[partRef(rows)]);
}
// Il collegamento del pannello di dettaglio: il processo che il pannello mostrava (un clic sul suo percorso)
static void actOpenPathKey(uint64_t key) {
    auto it = A.byKey.find(key);
    if (it != A.byKey.end()) actOpenPathOf(A.procs[it->second]);
    else notice(L"Il processo non c'è più", false); // dall'ultimo frame la riga è stata tolta
}

// Gli argomenti per riaprire [z]t com'è: la parte, il filtro (path: il suo testo) e, nella build di prova, le
// chiavi di prova. Li usano la richiesta dei diritti e il riavvio dopo un aggiornamento (appRestartArgs)
static std::wstring restartViewArgs(int part, const std::wstring& path) {
    std::wstring args;
    if (part == PART_SVC) args += L" --parte=servizi"; // la stessa parte (DESIGN §5)
    if (part == PART_RUN) args += L" --parte=avvio";
    if (part == PART_PERF) args += L" --parte=prestazioni";
#ifdef ZF_DEV
    if (!g_runTest.empty()) args += L" --avvio-prova=" + g_runTest; // la prova resta sulle sue chiavi
#endif
    if (!path.empty()) { // il filtro tra virgolette: un backslash vale come escape solo davanti a una virgoletta (o alla chiusura)
        std::wstring f;
        size_t bs = 0;
        for (wchar_t c : path) {
            if (c == L'\\') { bs++; continue; }
            if (c == L'"') f.append(bs * 2 + 1, L'\\'); // i backslash prima di una virgoletta si raddoppiano, e la virgoletta si protegge
            else f.append(bs, L'\\');
            bs = 0;
            f += c;
        }
        f.append(bs * 2, L'\\'); // quelli in fondo precedono la virgoletta di chiusura
        args += L" \"--filtro=" + f + L"\"";
    }
    return args;
}

#ifdef ZF_DEV
static int g_devElevate = 0; // la prova del passaggio senza la richiesta di Windows (devAsk 82)
#endif
// La richiesta dei diritti: il [z]t con i diritti parte, chiude questo (takeOver, main.cpp) e aspetta che
// abbia finito (--dopo, così il mutex dell'istanza unica è libero e impostazioni.txt già scritto); poi si apre con lo
// stesso filtro. Questo [z]t non si chiude da solo: se l'altro finisce senza averlo chiamato (l'antivirus, un exe che
// l'altro account non può leggere) resta aperto e lo dice. ShellExecuteEx con "runas" aspetta la risposta di Windows,
// e poi si aspetta il processo: su un thread
static void elevateRun(std::unique_ptr<ActReq> r) {
    std::unique_ptr<ActDone> d(new ActDone);
    d->kind = 1;
    d->gen = r->gen;
    wchar_t exe[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
    std::wstring args = L"--dopo=" + std::to_wstring(GetCurrentProcessId()) + restartViewArgs(r->part, r->path);
    SHELLEXECUTEINFOW sei = { sizeof(sei) };
    sei.fMask = SEE_MASK_NOASYNC | SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = exe;
    sei.lpParameters = args.c_str();
    sei.nShow = SW_SHOWNORMAL;
#ifdef ZF_DEV
    if (g_devElevate) sei.lpVerb = L"open";
    if (g_devElevate == 2) sei.lpFile = L"rundll32.exe"; // con questi argomenti finisce subito, senza finestre
    if (g_devElevate == 3) { Sleep(4000); d->err = ERROR_CANCELLED; } else // la richiesta resta aperta, poi no
#endif
    if (!n || n >= MAX_PATH * 2) d->err = ERROR_FILE_NOT_FOUND;
    else if (!ShellExecuteExW(&sei)) d->err = GetLastError();
    else if (sei.hProcess) { // se questo [z]t si chiude, il thread finisce con lui
        if (WaitForSingleObject(sei.hProcess, INFINITE) == WAIT_OBJECT_0) d->err = ERROR_PROCESS_ABORTED;
        CloseHandle(sei.hProcess);
    }
    HWND h = r->hwnd;
    workPost<WM_APP_ACTDONE>(h, d.release());
}
// La richiesta di Windows aperta, o l'altro [z]t che sta partendo: una seconda non parte. 0: nessuna (anche quando
// l'altro ha chiuso questo, WM_CLOSE: il suo thread aspetta ancora, e questo può tornare e chiederne una nuova)
static uint64_t g_elevating = 0;
static void actElevate() {
    if (A.elevated) { notice(L"[z]t ha già i diritti di amministratore", true); return; }
    if (g_elevating) { notice(L"[z]t con i diritti sta già partendo", true); return; }
    std::unique_ptr<ActReq> r(new ActReq{ A.hwnd, A.filter, L"", false, A.part, workGen() });
    const uint64_t gen = r->gen;
    if (workStart<elevateRun>(r)) g_elevating = gen;
    else workStartFailed(L"Impossibile chiedere i diritti");
}

// Il thread ha finito. Diritti: questo [z]t resta com'è, perché l'utente ha detto no (ERROR_CANCELLED) o perché l'altro
// non è partito; senza errore Windows non ha dato il processo da aspettare, e se parte chiude lui questo
static void onActDone(ActDone* raw) {
    std::unique_ptr<ActDone> d(raw);
    if (d->kind == 2) { onSuspendDone(*d); return; }
    if (d->kind == 1) {
        if (d->gen != g_elevating) return; // l'altro era partito e aveva chiuso questo, che è tornato (closeWaitUndo)
        g_elevating = 0;
        if (!d->err) return;
        if (d->err == ERROR_CANCELLED) notice(L"Diritti non concessi: [z]t resta com'è", true);
        else if (d->err == ERROR_PROCESS_ABORTED) notice(L"[z]t con i diritti si è chiuso prima di aprirsi: questo resta com'è", false);
        else notice(L"Impossibile chiedere i diritti (errore " + std::to_wstring(d->err) + L")", false);
        return;
    }
    if (d->kind == 3) {
        if (d->err) notice(L"Impossibile aprire le impostazioni di avvio (errore " + std::to_wstring(d->err) + L")", false);
        return;
    }
    if (d->err) notice(L"Impossibile aprire la cartella di " + d->text + L" (errore " + std::to_wstring(d->err) + L")", false);
}

// --- copia -------------------------------------------------------------------------------------------------
// Le righe scelte come testo (partCopy, servizi.cpp)
static void actCopy() {
    wchar_t buf[32];
    partCopy(actRows(false), kColOrder, [&](uint32_t r, int c, std::wstring& s) {
        const Proc& p = A.procs[r];
        if (c < 0) { s += p.name; return; }
        if (const std::wstring* t = procString(p, c)) { s += *t; return; } // un testo si copia intero, non come si disegna
        int len;
        const wchar_t* v = procText(p, c, buf, len);
        if (len) s.append(v, (size_t)len);
    });
}

// --- il menu -------------------------------------------------------------------------------------------------
// Per "Priorità" e "Affinità" un secondo menu prende il posto del primo, come "Raggruppa per…" in [z]f.
// Il processo del cursore, di cui parlano il menu e il pannello di dettaglio
static const Proc* menuProc() {
    return A.sel >= 0 && A.sel < (int)A.view.size() ? &A.procs[A.view[(size_t)A.sel]] : nullptr;
}
// Il processo di cui il menu dice lo stato (Riprendi, la priorità, le spunte): la riga che guida l'azione
static const Proc* menuTarget() {
    std::vector<uint32_t> rows = actRows(true);
    return rows.empty() ? menuProc() : &A.procs[actLiveRef(rows)];
}

// Le voci dei Servizi (DESIGN §7): Avvia, Ferma, Riavvia solo se cambiano qualcosa sulle righe scelte; Vai
// al processo per il servizio del cursore; i diritti se mancano (senza, le azioni danno l'avviso)
static void menuSvcRows() {
    bool start = false, stop = false;
    std::vector<uint32_t> rows = svcRows(true);
    for (uint32_t r : rows) {
        start = start || svcActChanges(A.svcs[r], SVA_START);
        stop = stop || svcActChanges(A.svcs[r], SVA_STOP);
    }
    const Svc* v = !rows.empty() ? &A.svcs[partRef(rows)] : A.sel >= 0 && A.sel < (int)A.view.size() ? &A.svcs[A.view[(size_t)A.sel]] : nullptr;
    if (start) menuAdd(L"Avvia", CMD_SVC_START);
    if (stop) {
        menuAdd(L"Ferma", CMD_SVC_STOP);
        menuAdd(L"Riavvia", CMD_SVC_RESTART);
    }
    if (start || stop) menuSep();
    menuAdd(L"Vai al processo", CMD_GOTO_PROC, v && v->pid && !v->gone);
    menuAdd(L"Copia", CMD_COPY, v != nullptr);
    if (!A.elevated) {
        menuSep();
        menuAdd(L"Riavvia come amministratore", CMD_ELEVATE);
    }
}

// Le voci delle App di avvio (DESIGN §7): Accendi e Spegni solo se cambiano qualcosa sulle righe scelte
// (senza diritti anche sulle voci di tutti: l'azione dà l'avviso dei diritti). Le app in pacchetto si cambiano nelle
// Impostazioni di Windows: la voce che ci porta, al posto di due che non farebbero niente
static void menuRunRows() {
    bool on = false, off = false, pkgs = false;
    for (uint32_t r : runRows(true)) {
        const RunItem& v = A.runs[r];
        if (v.pkg) { pkgs = true; continue; }
        on = on || !v.on;
        off = off || v.on;
    }
    if (on) menuAdd(L"Accendi", CMD_RUN_ON);
    if (off) menuAdd(L"Spegni", CMD_RUN_OFF);
    if (pkgs) menuAdd(L"Apri le impostazioni di avvio", CMD_RUN_SETTINGS);
    if (on || off || pkgs) menuSep();
    menuAdd(L"Copia", CMD_COPY, A.sel >= 0 && A.sel < (int)A.view.size());
    if (!A.elevated) {
        menuSep();
        menuAdd(L"Riavvia come amministratore", CMD_ELEVATE);
    }
}

static void menuRows(float x, float y, bool fromKeyboard, double t0) {
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    m.vals.clear();
    m.kind = MENU_ROWS;
    m.target = -1;
    m.hot = -1; // da tastiera la prima voce attiva, mai quella che il mouse aveva in un menu di prima
    if (A.part == PART_SVC) { menuSvcRows(); menuPlace(x, y, fromKeyboard, t0); return; }
    if (A.part == PART_RUN) { menuRunRows(); menuPlace(x, y, fromKeyboard, t0); return; }
    const Proc* p = menuTarget();
    int rows = (int)actRows(true).size();
    bool one = rows <= 1;
    bool live = p && !p->gone;
    menuAdd(L"Chiudi", CMD_CLOSE, live);
    menuAdd(one ? L"Chiudi l'albero" : L"Chiudi gli alberi", CMD_TREE, live);
    menuSep();
    menuAdd(p && p->suspended ? L"Riprendi" : L"Sospendi", p && p->suspended ? CMD_RESUME : CMD_SUSPEND, live);
    menuAdd(L"Priorità…", CMD_PRIO_MENU, live);
    menuAdd(L"Affinità…", CMD_AFF_MENU, live);
    menuAdd(L"Modalità efficienza", CMD_EFFICIENCY, live);
    if (live && procEfficiency(*p)) m.items.back().icon = 3;
    menuSep();
    menuAdd(L"Apri percorso", CMD_OPEN_PATH, p && !p->path.empty());
    menuAdd(L"Copia", CMD_COPY, p != nullptr);
    if (!A.elevated) {
        menuSep();
        menuAdd(L"Riavvia come amministratore", CMD_ELEVATE);
    }
    menuPlace(x, y, fromKeyboard, t0);
}

static void menuPrio(float x, float y, bool fromKeyboard, double t0) {
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.kind = MENU_PRIO;
    m.hot = -1;
    const Proc* p = menuTarget();
    int cur = p ? prioLevel(p->basePrio) : -1;
    for (int i = 4; i >= 0; i--) { // dalla più alta, come in Windows
        menuAdd(kPrioName[i], M_PRIO + i);
        if (i == cur) m.items.back().icon = 3;
    }
    menuPlace(x, y, fromKeyboard, t0);
}

// Le spunte dell'affinità dal processo del cursore, riletta a ogni clic: il menu resta aperto (keep)
static void menuAffChecks() {
    PopupMenu& m = UI.menu;
    DWORD_PTR mask = 0, sys = 0;
    const Proc* p = menuTarget();
    bool ok = p && procAffinity(*p, mask, sys);
    for (MenuItem& it : m.items) {
        if (it.id < M_AFF || it.id >= M_AFF + 64) { it.icon = 0; continue; }
        it.icon = ok && (mask >> (it.id - M_AFF) & 1) ? 3 : 0;
    }
}
static void menuAff(float x, float y, bool fromKeyboard, double t0) {
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.kind = MENU_AFF;
    m.hot = -1;
    DWORD_PTR mask = 0, sys = 0;
    const Proc* p = menuTarget();
    if (!p) { notice(L"Accesso negato a questo processo", false, A.elevated ? 0 : IC_SHIELD); menuClose(); return; }
    if (!procAffinity(*p, mask, sys)) { procAffinityNotice(*p); menuClose(); return; }
    menuAdd(L"Tutti i processori", M_AFF + 64);
    menuSep();
    for (int c = 0; c < 64; c++) {
        if (!(sys >> c & 1)) continue;
        m.labels.push_back(L"Processore " + std::to_wstring(c));
        menuAdd(m.labels.back().c_str(), M_AFF + c);
        m.items.back().keep = true;
    }
    menuAffChecks();
    menuPlace(x, y, fromKeyboard, t0);
}

// Il menu del tasto destro su una riga (o di Menu, Maiusc+F10): se la riga non è selezionata prende lei
// la selezione; in (x, y) del mouse o, da tastiera, sotto la riga del cursore
static void menuOpenRows(int x, int y, bool fromKeyboard) {
    if (A.part == PART_PERF) { if (fromKeyboard) perfMenu(0, 0, true); return; } // il menu della pagina, non delle righe (prestazioni.cpp)
    double t0 = nowMs();
    actCancel();
    tipHide();
    if (!fromKeyboard) {
        int vi = rowAt(x, y);
        if (vi < 0) return;
        if (!tableIsSel(A, A.view[(size_t)vi])) rowClick(vi, false, false);
        else { A.sel = vi; A.cursorMoved = true; A.pick = (int)A.view[(size_t)vi]; }
    }
    if (A.view.empty()) return;
    if (fromKeyboard && partCursorUnchosen()) { partNoRows(); return; } // il tasto Menu non sceglie la riga
    if (fromKeyboard) {
        float oy;
        float ox;
        tableScrollOffset(A, A, ox, oy);
        x = (int)(A.nameX + px(ui::GAP_L));
        y = (int)(A.listTop + tableItemAlong(A, A, A.sel) - oy + UI.rowH);
    }
    menuRows((float)x, (float)y, fromKeyboard, t0);
}

// Un comando, dal menu o dalla tastiera (kKeys): lo stesso codice
static void runCmd(int id) {
    // Le azioni sui processi valgono solo in Processi, quelle sui servizi solo in Servizi: la vista è delle righe
    // della parte che si vede. Copia vale per tutte. Il pannello di dettaglio c'è solo in Processi: Alt+P altrove
    // lo aprirebbe o chiuderebbe senza vederlo
    bool procCmd = id == CMD_CLOSE || id == CMD_TREE || id == CMD_SUSPEND || id == CMD_RESUME || id == CMD_EFFICIENCY ||
                   id == CMD_OPEN_PATH || id == CMD_DETAIL;
    bool svcCmd = id == CMD_SVC_START || id == CMD_SVC_STOP || id == CMD_SVC_RESTART || id == CMD_GOTO_PROC;
    bool startCmd = id == CMD_RUN_ON || id == CMD_RUN_OFF || id == CMD_RUN_TOGGLE || id == CMD_RUN_SETTINGS;
    if ((procCmd && !procsShown()) || (svcCmd && A.part != PART_SVC) || (startCmd && A.part != PART_RUN)) return;
    // Copia è delle tabelle (Prestazioni non ha righe), "Per processore" solo di Prestazioni
    if ((id == CMD_COPY && A.part == PART_PERF) || (id == CMD_PERF_EACH && A.part != PART_PERF)) return;
    switch (id) {
    case CMD_PERF_EACH: perfEachToggle(); break;
    case CMD_FONT_UP: fontSizeStep(1); break;
    case CMD_FONT_DOWN: fontSizeStep(-1); break;
    case CMD_FONT_RESET: fontSizeStep(0); break;
    case CMD_STATS: statsToggle(); break;
    case CMD_RUN_ON:
    case CMD_RUN_OFF: {
        std::vector<uint32_t> rows = runRows(true);
        if (rows.empty()) partNoRows();
        else runSet(rows, id == CMD_RUN_ON);
        break;
    }
    case CMD_RUN_TOGGLE: runToggle(); break;
    case CMD_RUN_SETTINGS: runSettingsOpen(); break;
    case CMD_SVC_START: svcAct(SVA_START); break;
    case CMD_SVC_STOP: svcAct(SVA_STOP); break;
    case CMD_SVC_RESTART: svcAct(SVA_RESTART); break;
    case CMD_GOTO_PROC: svcGotoProc(); break;
    case CMD_CLOSE: actCloseCmd(false); break;
    case CMD_TREE: actCloseCmd(true); break;
    case CMD_SUSPEND: actSuspend(false); break;
    case CMD_RESUME: actSuspend(true); break;
    case CMD_EFFICIENCY: actEfficiency(); break;
    case CMD_OPEN_PATH: actOpenPath(); break;
    case CMD_COPY: if (A.part == PART_SVC) svcCopy(); else if (A.part == PART_RUN) runCopy(); else actCopy(); break;
    case CMD_ELEVATE: actElevate(); break;
    case CMD_DETAIL: detailToggle(); break;
    case CMD_PART + PART_PROCS:
    case CMD_PART + PART_SVC:
    case CMD_PART + PART_RUN:
    case CMD_PART + PART_PERF: partShow(id - CMD_PART); break; // Ctrl+1…4, come un clic sulla voce
    case CMD_SIDEBAR: // la barra laterale si nasconde e torna larga com'era (Deciso con Zyruel il 12/12/2026, come in [z]f)
        tipHide();
        sidebarShow(!UI.sidebar.visible);
        layout();
        break;
    }
}

static void appMenuExec(int i) {
    PopupMenu& m = UI.menu;
    int id = m.items[i].id;
    if (m.kind == MENU_FILTER) { // il filtro di una colonna: la vista cambia subito, il menu resta con le spunte nuove
        m.hot = i;
        tableMenuFilterToggle(A, i);
        filterChanged(true);
        return;
    }
    if (m.kind == MENU_GROUP) { menuClose(); groupSet(id - M_GROUP); return; }
    if (m.kind == MENU_PRIO) { menuClose(); actPriority(id - M_PRIO); return; }
    if (m.kind == MENU_AFF) {
        if (id == M_AFF + 64) { menuClose(); actAffinity(0, true); return; }
        m.hot = i;
        actAffinity(id - M_AFF, false); // il menu resta, con le spunte nuove
        menuAffChecks();
        return;
    }
    float x = m.x, y = m.y;
    bool key = g_menuByKey;
    if (id == CMD_PRIO_MENU) { menuPrio(x, y, key, nowMs()); return; }
    if (id == CMD_AFF_MENU) { menuAff(x, y, key, nowMs()); return; }
    if (id == CMD_GROUP_MENU) { menuGroups(x, y, key, nowMs()); return; }
    if (m.kind == MENU_HEADER && id >= M_COLUMN && id < M_COLUMN + partCols().n) { menuClose(); colToggle(id - M_COLUMN); return; }
    menuClose();
    runCmd(id);
}
