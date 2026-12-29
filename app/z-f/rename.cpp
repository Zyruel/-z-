// ---------------------------------------------------------------------------
// Rinomina nella riga (DESIGN §8)
// ---------------------------------------------------------------------------
// La casella del nome e lo stato «questo nome si sta rinominando» o «l'ha appena confermato questo clic».
// Le variabili dello stato (g_rename) sono solo qui e gli altri file chiedono a queste funzioni; quelle della
// casella sono della lista (app.h). La rinomina avviene su un thread (fsStart, fileops.cpp): il thread UI non
// tocca mai il disco.
//
// A rinomina riuscita il nome nuovo vale subito in ogni lista (renameApply, fileops.cpp): le due domande sotto
// servono mentre è in corso, e al clic che l'ha confermata.
//
// Prima di aprire un percorso si fa una di due domande, che non sono la stessa:
//   renameInFlight  dalla richiesta a onFsDone: il nome di prima non si usa più
//   renameBlocks    anche a rinomina finita, se il nome l'ha confermato questo clic (fino alla pressione o al
//                   tasto dopo, non un modificatore da solo): per i gesti che agiscono al rilascio, o che il
//                   percorso l'hanno deciso prima
// Ogni gesto fermato lo dice (renameRefuses, shell.cpp): uno solo per gesto. Tacciono solo la cartella proposta ai
// dialoghi Apri e Salva, che non è un gesto su [z]f, il rilascio dove il cursore è già il divieto, e il clic sulla
// riga rinominata, sinistro o destro, che è la conferma del nome (il secondo di un doppio clic, a rinomina finita).
// Quale gesto chiede quale:
//   navigate (app.cpp)              renameInFlight: è il fondo di tutte le navigazioni (Su, percorso, "Vai a"…)
//   tabActivate (tabs.cpp)          renameInFlight: la scheda non ancora letta non si rifiuta, si apre a
//                                   rinomina finita
//   il rilascio (drag.cpp)          renameInFlight: niente va nella cartella che si sta rinominando
//   goBack, goForward (app.cpp)     renameBlocks prima di togliere la voce dalla cronologia (navigate
//                                   rifiuterebbe a voce già tolta)
//   openSelected (app.cpp)          renameBlocks: anche un file, che navigate non vede (shell, zip)
//   il clic su una scheda           renameBlocks sul percorso della scheda, prima di tabActivate (input.cpp)
//   linkOpen, linkReveal (links.cpp) renameBlocks sulla destinazione: linkReveal apre la cartella che la contiene
//                                   (anche da «Apri percorso file» del menu e della barra laterale)
//   sideOpen (sidebar.cpp)          renameBlocks prima della verifica del preferito (lo direbbe sparito); un
//                                   preferito-file non passa da navigate
//   tabNew (tabs.cpp)               renameBlocks: la scheda nascerebbe col nome di prima
//   paneSplit (panes.cpp)           renameBlocks: così il riquadro nuovo
//   i gesti che danno un percorso alla shell o a un'altra finestra, che lo userebbero col nome di prima:
//     «Apri con» e il menu completo di Windows (renameBlocksHere, shell.cpp: la cartella aperta e la selezione),
//     il terminale (openTerminal: la cartella aperta), «Nuova finestra» (menu.cpp), il confronto in una finestra
//     nuova (cmpWinOpen, main.cpp: le due cartelle), «Confronta con…» (cmpWithCommand), il trascinamento in
//     partenza (dragPrepare), il salvataggio di un profilo (profileSaveDone, renameInFlight di ogni finestra) e
//     la cartella proposta ai dialoghi Apri e Salva (fdOnForeground, renameInFlight: tace)
//   i comandi sui file: Copia, Taglia, Maiusc+Canc e Proprietà della selezione (shellVerb), Canc
//     (deleteSelected), Copia percorso, Proprietà della cartella e di una voce della barra laterale, Nuova
//     cartella e Nuovo file, Incolla (pasteFiles: la cartella d'arrivo), F2 (beginRename), Copia → e ←
//     (cmpCopyCommand: le voci e le cartelle d'arrivo), i preferiti dalla cartella o dalla selezione, «Esegui»
//     di «Vai a» (gotoRunLaunch: il programma e la sua cartella)
// Ogni controllo deve venire prima del suo effetto (la cronologia, la verifica del preferito, la scheda nuova, la
// shell o lo zip): accorpati in navigate, che chiede solo renameInFlight, cambierebbero il comportamento (sideOpen
// in una nuova scheda lo chiede due volte, lui e tabNew: il doppione non cambia niente).

struct RenamePaths { std::wstring from, to; };

struct RenameState {
    std::vector<RenamePaths> running; // le rinomine chieste e non ancora finite
    RenamePaths last;                 // l'ultima chiesta
    bool clicked = false;             // il clic in corso ha confermato un nome (lo spegne la pressione o il tasto dopo,
                                      // non un modificatore da solo: appInput; o una richiesta da fuori)
    // La voce sotto il mouse alla pressione che ha confermato il nome (vuoti: nessuna). Riletta col nome nuovo la
    // lista può riordinarsi prima del rilascio o del secondo clic: il menu del destro e il doppio clic restano di lei
    std::wstring hitDir, hitName;
    bool dropped = false;             // endRename ha perso un nome (lo spegne, come clicked, il tasto o la pressione dopo)
    bool failed = false;              // la rinomina confermata dal clic in corso non è riuscita, e l'avviso lo dice
};
static thread_local RenameState g_rename; // della finestra: una per thread

static bool renameInFlight(const std::wstring& p) {
    for (const RenamePaths& r : g_rename.running)
        if (pathIsOrInside(p, r.from)) return true;
    return false;
}

// Ciò che si apre col gesto: anche a rinomina già finita, se il nome lo ha confermato questo clic. Un preferito e
// un collegamento agiscono al rilascio; ← → hanno il percorso deciso prima
static bool renameBlocks(const std::wstring& p) {
    return renameInFlight(p) || (g_rename.clicked && pathIsOrInside(p, g_rename.last.from));
}

// C'è qualcosa che renameBlocks potrebbe fermare? Per chi controlla molti percorsi (la selezione intera) e vuole
// saltare il giro, e le stringhe, quando non si rinomina niente
static bool renameActive() {
    return !g_rename.running.empty() || g_rename.clicked;
}

// La voce che il clic in corso ha appena rinominato, o dentro di lei, col nome di prima o col nuovo: il secondo clic
// di un doppio clic non la apre, e il destro non apre il suo menu
static bool renameClicked(const std::wstring& p) {
    return g_rename.clicked && (pathIsOrInside(p, g_rename.last.from) || pathIsOrInside(p, g_rename.last.to));
}

// Il secondo clic di un doppio clic su p si ferma lì? A rinomina finita tace: il clic era la conferma del nome, e
// «Rinomina in corso» non sarebbe più vero
static bool renameDblStops(const std::wstring& p) {
    if (!renameClicked(p)) return false;
    renameRefuses(renameInFlight(g_rename.last.from));
    return true;
}

// La rinomina è chiesta (fsStart). Un nome che cambia solo le maiuscole non sposta niente
static void renameStarted(const std::wstring& from, const std::wstring& to) {
    if (!samePath(from, to)) g_rename.running.push_back(g_rename.last = { from, to });
}

// La rinomina di from è finita, riuscita o no (onFsDone)
static void renameFinished(const std::wstring& from, bool ok) {
    if (!ok && g_rename.clicked && g_rename.last.from == from) g_rename.failed = true;
    for (size_t i = 0; i < g_rename.running.size(); i++)
        if (g_rename.running[i].from == from) { g_rename.running.erase(g_rename.running.begin() + (ptrdiff_t)i); break; }
}

// La rilettura può arrivare a rinomina fatta e non ancora finita per [z]f: la voce della lista di prima (old)
// prende il nome nuovo, così il cursore e la selezione la ritrovano in l (listReload). Fatta vuol dire che in l il
// nome di prima non c'è, o che quello nuovo è già lei, con lo stesso tipo, data e dimensione (il nome di prima è
// allora di un file nato intanto). Finché il nome di prima c'è, un altro file col nome nuovo non la riceve: la
// rinomina sta per non riuscire
static void renameCatchUp(Listing* old, const Listing* l) {
    for (const RenamePaths& r : g_rename.running) {
        if (!samePath(parentPath(r.from), old->path)) continue;
        const wchar_t* from = leafOf(r.from);
        const wchar_t* to = leafOf(r.to);
        const Entry* was = nullptr;
        for (size_t i = 0; i < old->e.size() && !was; i++)
            if (!wcscmp(old->name(old->e[i]), from)) was = &old->e[i];
        if (!was) continue;
        const bool dir = was->attr & FILE_ATTRIBUTE_DIRECTORY;
        bool hasFrom = false, moved = false;
        for (size_t i = 0; i < l->e.size(); i++) {
            const Entry& x = l->e[i];
            const wchar_t* n = l->name(x);
            hasFrom = hasFrom || !wcscmp(n, from);
            // Di una cartella la dimensione è il totale calcolato dopo, non quella letta
            moved = moved || (!wcscmp(n, to) && x.mtime == was->mtime && !!(x.attr & FILE_ATTRIBUTE_DIRECTORY) == dir
                              && (dir || x.size == was->size));
        }
        if (!hasFrom || moved) listingRename(old, from, to);
    }
}

// Le voci che questa finestra sta rinominando, col percorso di prima (profileSave)
static void renameRunning(std::vector<std::wstring>& out) {
    for (const RenamePaths& r : g_rename.running) out.push_back(r.from);
}

// La voce premuta ha cambiato nome, o la sua cartella percorso (renameApply): il doppio clic e il menu restano di lei
static void renameHitMoved(const std::wstring& from, const std::wstring& to) {
    if (g_rename.hitName.empty()) return;
    std::wstring& dir = g_rename.hitDir;
    if (pathIsOrInside(dir, from)) dir = to + dir.substr(from.size());
    else if (samePath(dir, parentPath(from)) && g_rename.hitName == leafOf(from)) g_rename.hitName = leafOf(to);
}

static void renameHitSet(int x, int y) {
    PaneOn on(paneAt(x, y)); // il destro in un altro riquadro lo attiva, e il menu è delle sue voci
    PaneScope ps(pvPaneAt(x, y));
    const int r = itemAt(x, y);
    if (r < 0 || !A.cur) return;
    g_rename.hitDir = A.cur->path;
    g_rename.hitName = A.cur->name(A.cur->e[A.view[r]]);
}

// La riga che quella voce ha adesso nella lista di App; -1 se la pressione non era su una voce, o se non c'è più
static int renameHitRow() {
    if (g_rename.hitName.empty() || !A.cur || A.cur->path != g_rename.hitDir) return -1;
    return viewIndexOfName(g_rename.hitName, true);
}

// La riga del secondo clic di un doppio clic, che era sulla riga r: se il primo ha confermato un nome, quella della
// voce premuta allora, non quella scivolata qui
static int renameDblRow(int r) { return g_rename.clicked ? renameHitRow() : r; }

// Il menu del destro dopo una pressione che ha confermato un nome è della voce premuta, anche se si è spostata: r,
// la riga sotto il mouse, diventa la sua. false: niente menu (è quella rinominata, il clic conferma il nome e basta,
// o non c'è più)
static bool renameMenuRow(int& r) {
    if (!g_rename.clicked) return true;
    // Sulla riga rinominata il destro è la conferma, come Invio: niente avviso. Su una voce dentro di lei
    // (nell'anteprima) il menu chiesto non si apre, e lo si dice
    const std::wstring hit = joinPath(g_rename.hitDir, g_rename.hitName.c_str());
    if (samePath(hit, g_rename.last.from) || samePath(hit, g_rename.last.to)) return false;
    if (renameRefuses(renameClicked(hit))) return false;
    r = renameHitRow();
    return r >= 0 || g_rename.hitName.empty();
}

static bool renameDroppedShowing() { return g_rename.dropped && A.note.text == kRenameBad; }

// Il nome perso, o la rinomina confermata dal clic e non riuscita: «Rinomina in corso» ne coprirebbe il motivo (il
// secondo clic di un doppio clic)
static bool renameSaid() { return renameDroppedShowing() || g_rename.failed; }

static void beginRename(bool afterNew) {
    if (!A.cur || A.cur->isDrives || A.sel < 0 || A.sel >= (int)A.view.size() || zipReadOnly()) return;
    // La casella c'è solo se ha i tasti (DESIGN §8): partita da sola, dopo Nuova cartella o Nuovo file, con un menu
    // o un pannello aperto, nell'altro riquadro o con un'altra casella, non si apre e la voce resta selezionata
    if (afterNew && renameNoKeys()) return;
    uint32_t ei = A.view[A.sel];
    const Entry& e = A.cur->e[ei];
    std::wstring n(A.cur->name(e), e.nameLen);
    // La casella si aprirebbe col nome di prima, e confermarlo chiederebbe di rinominare ciò che non c'è più
    if (renameActive() && renameRefuses(renameBlocks(joinPath(A.cur->path, n.c_str())))) return;
    int stop = (int)n.size();
    if (!(e.attr & FILE_ATTRIBUTE_DIRECTORY)) { // come Explorer: selezionato il nome senza estensione
        size_t d = n.find_last_of(L'.');
        if (d != std::wstring::npos && d > 0) stop = (int)d;
    }
    A.renameField.set(n, 0, stop);
    g_clipBoxGen = g_clipGen;
    A.renaming = true;
    cursorChoose(); // anche se poi Esc la lascia com'è: si è agito sulla voce
    // Non se intanto si è passati a un'altra app (la voce arriva solo con la rilettura): lì la voce
    // può essere stata scritta, come con la casella aperta (WM_ACTIVATEAPP)
    A.renameMerge = afterNew && GetForegroundWindow() == A.hwnd;
    previewKeysFor(g_inPane > 0); // i tasti vanno alla lista che rinomina (anche una rinomina partita da sola, dopo Nuova cartella)
    A.renameEntry = (int)ei;
    selOnly(A.sel);
    ensureVisible(); // una voce più alta della lista: il fondo, con la casella sul nome
    A.dirty = true;
}

// La cartella della lista è cambiata senza un clic con la casella del nome ancora aperta: il nome è perso, e lo si
// dice (DESIGN §8). Si chiama a cambio fatto (in coda a onListing), dopo gli altri avvisi della stessa occasione,
// che così copre
static void renameLostNotice() {
    notice(L"Nome non applicato: la cartella è cambiata", false);
}

// Il nome che la casella darebbe alla voce: senza gli spazi e i punti in fondo, che Windows toglierebbe in silenzio
static std::wstring renameTyped(const TextField& f) {
    std::wstring n = f.text;
    while (!n.empty() && (n.back() == L' ' || n.back() == L'.')) n.pop_back();
    return n;
}

// L'unica uscita dalla casella del nome (DESIGN §8): il nome valido si applica, quello non valido si perde con un
// avviso. enter: con Invio i tasti restano suoi, e con un nome non valido resta anche la casella. false: nome perso
static bool endRename(bool commit, bool enter = false) {
    if (!A.renaming) return true;
    A.renaming = false;
    A.dirty = true;
    if (!commit || !A.cur || A.renameEntry < 0 || A.renameEntry >= (int)A.cur->e.size()) return true;
    std::wstring oldName = A.cur->name(A.cur->e[A.renameEntry]);
    std::wstring nn = renameTyped(A.renameField);
    if (nn.empty() || nn == oldName) return true;
    if (nn.find_first_of(L"\\/:*?\"<>|") != std::wstring::npos) {
        A.renaming = enter; // si resta nella casella per correggere
        notice(enter ? L"Un nome non può contenere \\ / : * ? \" < > |" : kRenameBad, false);
        g_rename.dropped = !enter;
        return enter;
    }
    fsStart(FS_RENAME, joinPath(A.cur->path, oldName.c_str()), joinPath(A.cur->path, nn.c_str()), nn, A.renameMerge);
    return true;
}

// Si fa altro: la casella del nome, della lista o dell'anteprima, si chiude (endRename). false: il nome è perso
static bool renameCommitAll() {
    bool ok = endRename(true);
    if (ListPane* p = pvPane(); p && p->renaming) { PaneScope ps(p); ok = endRename(true) && ok; }
    return ok;
}

// Una pressione o un tasto nuovi (appInput), o una cartella che arriva senza un gesto in [z]f (onCopyData,
// WM_APP_OPENTAB): ciò che il clic di prima ha confermato o perso non vale più
static void renameForget() {
    g_rename.clicked = g_rename.dropped = g_rename.failed = false;
    g_rename.hitDir.clear();
    g_rename.hitName.clear();
}

// La pressione fuori dalla casella la chiude: se ha confermato un nome lo si ricorda (renameClicked, renameBlocks)
// e, con hit, anche la voce sotto il mouse (appInput)
static void renameCommitPress(int x, int y, bool hit) {
    const size_t before = g_rename.running.size();
    renameCommitAll();
    if (g_rename.running.size() > before) {
        g_rename.clicked = true;
        if (hit) renameHitSet(x, y);
    }
}
