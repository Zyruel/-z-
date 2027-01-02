// [z]f — operazioni sui file e cronologia per annullare (Ctrl+Z) e ripetere (Ctrl+Y).
//
// Spostamenti, copie ed eliminazioni nel Cestino fatti da [z]f passano da IFileOperation, il
// motore di copia di Explorer: avanzamento, conflitti e permessi sono le finestre della shell.
// Si lavora su un thread; un IFileOperationProgressSink dà l'esito di ogni elemento: il nome finale
// dopo "Mantieni entrambi", gli elementi saltati e, per l'eliminazione, l'elemento esatto nel
// Cestino. Per questo annullare sa sempre cosa rimettere a posto, senza cercare né indovinare.
//
// La cronologia è una pila di operazioni; ogni operazione è un elenco di elementi e ogni elemento
// dice cosa gli è successo (spostato, creato, nel Cestino, ripristinato, cartella rimossa).
// Annullare esegue l'inverso di ogni elemento e registra a sua volta cosa è successo davvero:
// quella è l'operazione da ripetere, e il suo inverso è di nuovo un'operazione da annullare.
// Prima di toccare un elemento il thread controlla che il disco sia come l'avevamo lasciato; se
// no lo salta e lo dice. Non si sostituisce mai niente.
//
// Rinomina, nuova cartella e nuovo file restano operazioni dirette (MoveFileExW, CreateDirectoryW,
// CreateFileW): l'esito lo dà già la chiamata. Il thread dell'interfaccia prepara il lavoro e mostra l'avviso, basta.

#ifndef COPYENGINE_S_USER_IGNORED
#define COPYENGINE_S_USER_IGNORED ((HRESULT)0x00270005L)
#endif
#ifndef COPYENGINE_E_USER_CANCELLED
#define COPYENGINE_E_USER_CANCELLED ((HRESULT)0x80270000L)
#endif

constexpr int UNDO_MAX = 100;            // operazioni ricordate
constexpr size_t UNDO_FILE_MAX = 900000; // annulla.txt: oltre, le operazioni più vecchie non si salvano
constexpr int NEW_NAME_TRIES = 1000;      // nuova cartella o file: numeri " (k)" provati sul thread se il nome è stato preso

// --- aiuti sui percorsi (anche per drag.cpp) ---------------------------------------------
// La cartella che contiene p, "" se non c'è (la radice di un'unità sta in Questo PC): il conto è di parentOf
// (app.cpp), in un posto solo
static std::wstring parentPath(const std::wstring& p) {
    std::wstring parent, child;
    return parentOf(p, parent, child) ? parent : L"";
}
// child è dentro dir (a qualsiasi profondità)
static bool insidePath(const std::wstring& child, const std::wstring& dir) {
    size_t n = dir.size();
    while (n > 0 && dir[n - 1] == L'\\') n--;
    return child.size() > n + 1 && child[n] == L'\\' && _wcsnicmp(child.c_str(), dir.c_str(), n) == 0;
}
static bool pathIsOrInside(const std::wstring& p, const std::wstring& of) { return samePath(p, of) || insidePath(p, of); }
// Radice del volume: "C:" oppure "\\server\condivisione"
static std::wstring volumeOf(const std::wstring& p) {
    if (p.size() >= 2 && p[1] == L':') return p.substr(0, 2);
    if (p.size() > 2 && p[0] == L'\\' && p[1] == L'\\') {
        size_t a = p.find(L'\\', 2);
        size_t b = a == std::wstring::npos ? std::wstring::npos : p.find(L'\\', a + 1);
        return p.substr(0, b);
    }
    return p;
}
static bool pathExists(const std::wstring& p) {
    return GetFileAttributesW(longPath(p).c_str()) != INVALID_FILE_ATTRIBUTES;
}
static const wchar_t* leafOf(const std::wstring& p) {
    size_t k = p.find_last_of(L'\\');
    return k == std::wstring::npos ? p.c_str() : p.c_str() + k + 1;
}
// Nome della cartella che contiene p, per gli avvisi scritti sul thread ("C:\" resta "C:\")
static std::wstring parentName(const std::wstring& p) {
    std::wstring d = parentPath(p);
    const wchar_t* l = leafOf(d);
    return *l ? std::wstring(l) : d;
}
// Dimensione e data di modifica: per riconoscere un file cambiato dopo la copia
static bool statPath(const std::wstring& p, uint64_t& size, uint64_t& mtime, bool& dir) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(longPath(p).c_str(), GetFileExInfoStandard, &d)) return false;
    size = ((uint64_t)d.nFileSizeHigh << 32) | d.nFileSizeLow;
    mtime = ((uint64_t)d.ftLastWriteTime.dwHighDateTime << 32) | d.ftLastWriteTime.dwLowDateTime;
    dir = (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    return true;
}

// Percorsi (CF_HDROP) di un oggetto dati: trascinamento e appunti. DROPFILES si legge direttamente,
// in un passaggio: DragQueryFileW(h, i) riparte dall'inizio dell'elenco a ogni chiamata, e con
// 20.300 voci l'ingresso di un trascinamento costava 10,4 s sul thread UI (misurato).
static void hdropPaths(IDataObject* o, std::vector<std::wstring>& out) {
    FORMATETC fe = { CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM m = {};
    if (FAILED(o->GetData(&fe, &m))) return;
    SIZE_T cap = GlobalSize(m.hGlobal);
    const DROPFILES* df = (const DROPFILES*)GlobalLock(m.hGlobal);
    if (df && cap > sizeof(DROPFILES) && df->pFiles >= sizeof(DROPFILES) && df->pFiles < cap) {
        const uint8_t* end = (const uint8_t*)df + cap; // i limiti contano: i dati vengono da un altro programma
        if (df->fWide) {
            const wchar_t* p = (const wchar_t*)((const uint8_t*)df + df->pFiles);
            const wchar_t* e = (const wchar_t*)end;
            while (p < e && *p) {
                const wchar_t* s = p;
                while (p < e && *p) p++;
                out.emplace_back(s, (size_t)(p - s));
                p++;
            }
        } else { // vecchi programmi: nomi ANSI
            const char* p = (const char*)df + df->pFiles;
            const char* e = (const char*)end;
            while (p < e && *p) {
                const char* s = p;
                while (p < e && *p) p++;
                int n = MultiByteToWideChar(CP_ACP, 0, s, (int)(p - s), nullptr, 0);
                std::wstring w((size_t)n, L'\0');
                if (n) MultiByteToWideChar(CP_ACP, 0, s, (int)(p - s), &w[0], n);
                out.push_back(std::move(w));
                p++;
            }
        }
    }
    if (df) GlobalUnlock(m.hGlobal);
    ReleaseStgMedium(&m);
}

static const wchar_t* errWhy(DWORD err) {
    return err == ERROR_ALREADY_EXISTS || err == ERROR_FILE_EXISTS ? L"esiste già un elemento con questo nome"
         : err == ERROR_SHARING_VIOLATION                          ? L"il file è in uso"
         : err == ERROR_ACCESS_DENIED                              ? L"accesso negato"
         : err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND ? L"non esiste più"
         : err == ERROR_BAD_NETPATH || err == ERROR_BAD_NET_NAME   ? L"percorso di rete non trovato"
         : err == ERROR_NOT_READY                                  ? L"dispositivo non pronto"
         : err == ERROR_NO_ASSOCIATION                             ? L"nessun programma per aprirlo"
         : err == ERROR_BAD_EXE_FORMAT                             ? L"non è un programma valido"
                                                                   : L"errore";
}

// Perché la cartella o un file dei dati non si è potuto usare. USER_UNKNOWN non è un codice di Windows: il numero non
// direbbe niente
static std::wstring dataWhy(DWORD err) {
    if (err == USER_UNKNOWN) return kUserUnknown;
    return std::wstring(err == DATA_ELSEWHERE ? L"la cartella dei dati porta in un altro posto" : errWhy(err)) + L" (codice " + std::to_wstring(err) + L")";
}

// --- cronologia ------------------------------------------------------------------------------
// I numeri finiscono in annulla.txt: uno nuovo si aggiunge in fondo
enum UndoWhat { UW_MOVE, UW_COPY, UW_DELETE, UW_RENAME, UW_MKDIR, UW_LINK, UW_MKFILE, UW_COUNT };
// Cosa è successo a un elemento. a: dove deve tornare; b: dov'è adesso.
enum ItemKind : uint8_t {
    IK_MOVED,    // spostato o rinominato da a a b
    IK_CREATED,  // creato in b (copia, cartella o file nuovi, collegamento); size e mtime per riconoscerlo
    IK_RECYCLED, // nel Cestino: era in a, ora è b ($R… in $Recycle.Bin)
    IK_RESTORED, // ripristinato dal Cestino in b; size e mtime come IK_CREATED
    IK_RMDIR,    // cartella (IF_DIR) o file nuovi e vuoti, a, rimossi: ripeterlo li ricrea
};
enum : uint8_t {
    IF_DIR = 1,      // è una cartella
    IF_REPLACED = 2, // al suo posto c'era già un elemento con lo stesso nome (sostituito o unito)
    IF_EMPTYOK = 4,  // cartella o file nuovi: se ancora vuoti (e il file non toccato) si tolgono invece di metterli nel Cestino
};

// Crea una cartella o un file vuoto (CREATE_NEW: un file comparso intanto con lo stesso nome non si
// sovrascrive). Del file, dimensione e data per l'annullamento: si riconosce se poi viene scritto.
// 0 se riuscito, altrimenti il codice di Windows. Solo su un thread
static DWORD newEmpty(const std::wstring& p, bool dir, uint64_t& size, uint64_t& mtime) {
#ifdef ZF_DEV
    if (!devAllowed(p)) return ERROR_ACCESS_DENIED;
#endif
    if (dir) return CreateDirectoryW(longPath(p).c_str(), nullptr) ? 0 : GetLastError();
    HANDLE h = CreateFileW(longPath(p).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError();
    CloseHandle(h);
    bool d;
    statPath(p, size, mtime, d);
    return 0;
}
struct UndoItem { uint8_t kind = 0, flags = 0; std::wstring a, b; uint64_t size = 0, mtime = 0; };
struct UndoOp { int what = 0; std::vector<UndoItem> items; };

struct UndoState {
    std::vector<UndoOp> undo, redo;
    int running = 0;   // operazioni sui file in corso: il loro esito non è ancora nella cronologia
    bool busy = false; // annullamento o ripetizione in corso
    uint32_t pushes = 0; // operazioni registrate finora: un annullamento sa se nel frattempo ne è arrivata una
    std::vector<std::wstring> renaming; // le voci che l'annullamento o la ripetizione in corso sta rinominando
};
static thread_local UndoState* t_uh = nullptr; // della finestra (base.h, ZF_WIN; winStateNew)
#define UH ZF_WIN(t_uh, "UH")

static void undoSave();

static void undoTrim(std::vector<UndoOp>& st) {
    if (st.size() > (size_t)UNDO_MAX) st.erase(st.begin(), st.begin() + (st.size() - UNDO_MAX));
}

// Registra un'operazione appena fatta. Costa lo spostamento dei vettori: microsecondi. Con l'opzione
// "Annullamento anche dopo il riavvio" anche la preparazione di annulla.txt, al massimo UNDO_FILE_MAX byte (F12).
static void undoPush(UndoOp&& op, bool merge = false) {
    if (op.items.empty()) return;
    double t0 = nowMs();
    UH.redo.clear();
    UH.pushes++;
    // Nuova cartella (o nuovo file) e la rinomina partita da sola subito dopo: una voce sola, come la
    // vede l'utente. Non una rinomina chiesta più tardi: intanto il file può essere stato scritto, e
    // annullare la creazione non riuscirebbe più (né, unita, la rinomina)
    if (merge && op.what == UW_RENAME && op.items.size() == 1 && !UH.undo.empty()) {
        UndoOp& top = UH.undo.back();
        if ((top.what == UW_MKDIR || top.what == UW_MKFILE) && top.items.size() == 1 && top.items[0].kind == IK_CREATED &&
            samePath(top.items[0].b, op.items[0].a)) {
            top.items[0].b = op.items[0].b;
            undoSave();
            A.undoRecMs = nowMs() - t0; // con annulla.txt (opzione) comprende la preparazione del file
            return;
        }
    }
    UH.undo.push_back(std::move(op));
    undoTrim(UH.undo);
    undoSave();
    A.undoRecMs = nowMs() - t0;
}

// Voce di menu: "Annulla spostamento", "Ripeti copia"…; senza niente, "Annulla"/"Ripeti" disattivate
static const wchar_t* undoLabel(bool redo) {
    static const wchar_t* u[UW_COUNT] = { L"Annulla spostamento", L"Annulla copia", L"Annulla eliminazione",
                                          L"Annulla rinomina", L"Annulla nuova cartella", L"Annulla collegamento",
                                          L"Annulla nuovo file" };
    static const wchar_t* r[UW_COUNT] = { L"Ripeti spostamento", L"Ripeti copia", L"Ripeti eliminazione",
                                          L"Ripeti rinomina", L"Ripeti nuova cartella", L"Ripeti collegamento",
                                          L"Ripeti nuovo file" };
    const std::vector<UndoOp>& st = redo ? UH.redo : UH.undo;
    if (st.empty()) return redo ? L"Ripeti" : L"Annulla";
    return (redo ? r : u)[st.back().what];
}
static bool undoCan(bool redo) { return !(redo ? UH.redo : UH.undo).empty(); }
static void undoCounts(int& undo, int& redo) { undo = (int)UH.undo.size(); redo = (int)UH.redo.size(); }

// --- annulla.txt (solo con l'opzione "Annullamento anche dopo il riavvio") ----------------
// Righe: "u<TAB>cosa" o "r<TAB>cosa" apre un'operazione (da annullare / da ripetere, dalla più
// vecchia); "i<TAB>tipo<TAB>flag<TAB>dimensione<TAB>data<TAB>a<TAB>b" è un suo elemento.
// I nomi dei file non possono contenere tabulazioni.
static void undoSave() {
    // Prima della lettura (opzione accesa nei primi istanti) si riscriverebbe il file con le sole
    // operazioni nuove: ci pensa undoLoaded. Non letto, resta com'è: la cronologia di prima è ancora lì
    if (!A.undoPersist || !A.sideFastDone || A.undoUnread) return;
    std::vector<std::string> ops; // dalla più recente, finché il file resta piccolo
    size_t total = 0;
    // Il controllo del limite va fatto elemento per elemento: costruire prima tutta un'operazione
    // enorme (Ctrl+A e sposta 50.000 file) costava megabyte di stringhe a ogni salvataggio successivo,
    // sul thread UI. Così il lavoro resta sotto UNDO_FILE_MAX qualunque sia la cronologia.
    auto add = [&](const UndoOp& op, char tag) {
        std::string s;
        s += tag; s += '\t'; s += std::to_string(op.what); s += "\r\n";
        for (const UndoItem& it : op.items) {
            s += "i\t" + std::to_string(it.kind) + '\t' + std::to_string(it.flags) + '\t' + std::to_string(it.size) + '\t' +
                 std::to_string(it.mtime) + '\t' + toUtf8(it.a) + '\t' + toUtf8(it.b) + "\r\n";
            if (total + s.size() > UNDO_FILE_MAX) return false;
        }
        if (total + s.size() > UNDO_FILE_MAX) return false;
        total += s.size();
        ops.push_back(std::move(s));
        return true;
    };
    // Ordine nel file: ripetibili dalla più vecchia, poi annullabili dalla più vecchia
    std::vector<std::string> redoPart, undoPart;
    for (int i = (int)UH.undo.size() - 1; i >= 0; i--) if (!add(UH.undo[i], 'u')) break;
    undoPart.swap(ops);
    for (int i = (int)UH.redo.size() - 1; i >= 0; i--) if (!add(UH.redo[i], 'r')) break;
    redoPart.swap(ops);
    std::string d;
    for (int i = (int)redoPart.size() - 1; i >= 0; i--) d += redoPart[i];
    for (int i = (int)undoPart.size() - 1; i >= 0; i--) d += undoPart[i];
    saveDataAsync(L"annulla.txt", std::move(d));
}

// annulla.txt letto all'avvio dal thread veloce della barra laterale. Le operazioni fatte prima del
// suo arrivo restano le più recenti. Senza impostazioni.txt (A.setBad) l'opzione sembra spenta anche se
// nel file è accesa: accenderla qui non deve riscrivere la cronologia che c'è. Con l'opzione davvero spenta
// annulla.txt non ha niente da tenere (undoPersistToggle lo svuota): letto o no, accendendola si scrive
static void undoLoaded(const std::vector<std::wstring>& lines, bool read) {
    A.undoUnread = A.setBad || (A.undoPersist && !read);
    if (!A.undoPersist) return;
    if (!read) { dataUnread(L"annullamenti"); return; }
    std::vector<UndoOp> und, red;
    std::vector<UndoOp>* cur = nullptr;
    for (const std::wstring& l : lines) {
        std::vector<std::wstring> f;
        size_t i = 0;
        while (true) {
            size_t t = l.find(L'\t', i);
            f.push_back(l.substr(i, t == std::wstring::npos ? std::wstring::npos : t - i));
            if (t == std::wstring::npos) break;
            i = t + 1;
        }
        if ((f[0] == L"u" || f[0] == L"r") && f.size() == 2) {
            int w = _wtoi(f[1].c_str());
            if (w < 0 || w >= UW_COUNT) { cur = nullptr; continue; }
            cur = f[0] == L"u" ? &und : &red;
            cur->push_back(UndoOp{ w, {} });
        } else if (f[0] == L"i" && f.size() == 7 && cur) {
            UndoItem it;
            int k = _wtoi(f[1].c_str());
            if (k < IK_MOVED || k > IK_RMDIR) continue;
            it.kind = (uint8_t)k;
            it.flags = (uint8_t)_wtoi(f[2].c_str());
            it.size = _wcstoui64(f[3].c_str(), nullptr, 10);
            it.mtime = _wcstoui64(f[4].c_str(), nullptr, 10);
            it.a = f[5];
            it.b = f[6];
            cur->back().items.push_back(std::move(it));
        }
    }
    bool fresh = UH.undo.empty() && UH.redo.empty(); // un'operazione fatta prima ha già cancellato i "Ripeti"
    for (UndoOp& o : UH.undo) und.push_back(std::move(o));
    UH.undo.swap(und);
    undoTrim(UH.undo);
    if (fresh) UH.redo.swap(red);
    else undoSave(); // le operazioni di prima non sono ancora nel file
}

// Opzione "Annullamento anche dopo il riavvio": spenta, il file si svuota. Con le impostazioni non lette
// no, e nemmeno prima che arrivino: nel file l'opzione può essere accesa, e la cronologia ancora da leggere. Lì sembra
// spenta senza esserlo, e accesa e rispenta può essere una prova: meglio un file che resta (riaccendendola si riscrive)
// della cronologia persa
static void undoPersistToggle() {
    A.undoPersist = !A.undoPersist;
    settingsSave();
    if (A.undoPersist && A.undoUnread) dataUnread(L"annullamenti"); // accesa, ma qui la cronologia non si salva: lo si dice
    else if (A.undoPersist) undoSave();
    else if (A.setRead && !A.setBad) {
        A.undoUnread = false; // svuotato: da qui il file è quello che si scrive
        saveDataAsync(L"annulla.txt", std::string());
    }
}

// --- IFileOperation con l'esito di ogni elemento ---------------------------------------------
struct FoItem {
    std::wstring path, dir, name; // dir, name: destinazione (name vuoto = lo stesso)
#ifdef ZF_DEV
    bool fromBin = false;         // un ripristino: l'origine sta nel Cestino, conta il posto dove torna (devguard.cpp)
#endif
};
struct FoOut { bool done = false; std::wstring path; }; // path: dov'è ora; per l'eliminazione, nel Cestino ("" = definitiva)
enum { FK_COPY, FK_MOVE, FK_RECYCLE };

static std::wstring itemPath(IShellItem* it) {
    std::wstring r;
    PWSTR p = nullptr;
    if (it && SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) r = p;
    CoTaskMemFree(p);
    return r;
}

struct OpSink : IFileOperationProgressSink {
    LONG refs = 1;
    std::unordered_map<std::wstring, int> keys; // elementi chiesti (percorso in minuscolo): il resto è il loro contenuto
    std::vector<FoOut> out;
    explicit OpSink(size_t n) : out(n) {}
    virtual ~OpSink() {}
    void note(IShellItem* item, HRESULT hr, IShellItem* created, bool del) {
        if (FAILED(hr) || hr == COPYENGINE_S_USER_IGNORED) return; // errore, o saltato nella finestra dei conflitti
        auto f = keys.find(pathKey(itemPath(item)));
        if (f == keys.end()) return;
        FoOut& o = out[f->second];
        o.path = itemPath(created);
        o.done = del || !o.path.empty();
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** p) override {
        if (riid == IID_IUnknown || riid == __uuidof(IFileOperationProgressSink)) { *p = this; AddRef(); return S_OK; }
        *p = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override {
        LONG r = InterlockedDecrement(&refs);
        if (!r) delete this;
        return (ULONG)r;
    }
    HRESULT STDMETHODCALLTYPE StartOperations() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE FinishOperations(HRESULT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PreRenameItem(DWORD, IShellItem*, LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PostRenameItem(DWORD, IShellItem*, LPCWSTR, HRESULT, IShellItem*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PreMoveItem(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PostMoveItem(DWORD, IShellItem* it, IShellItem*, LPCWSTR, HRESULT hr, IShellItem* nw) override {
        note(it, hr, nw, false);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE PreCopyItem(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PostCopyItem(DWORD, IShellItem* it, IShellItem*, LPCWSTR, HRESULT hr, IShellItem* nw) override {
        note(it, hr, nw, false);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE PreDeleteItem(DWORD, IShellItem*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PostDeleteItem(DWORD, IShellItem* it, HRESULT hr, IShellItem* nw) override {
        note(it, hr, nw, true);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE PreNewItem(DWORD, IShellItem*, LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PostNewItem(DWORD, IShellItem*, LPCWSTR, LPCWSTR, DWORD, HRESULT, IShellItem*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE UpdateProgress(UINT, UINT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE ResetTimer() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PauseTimer() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE ResumeTimer() override { return S_OK; }
};

// Nel Cestino come Explorer. Mai FOF_NOCONFIRMATION: con quel flag la shell non avvisa più nemmeno quando
// elimina per sempre (provato il 20/12/2026 con \\localhost\c$: nessuna finestra, il file sparisce), e dove il
// Cestino non c'è (rete, o un'unità senza) o il file è troppo grande l'eliminazione sarebbe definitiva senza che
// l'utente l'abbia visto. Così la shell chiede «eliminare definitivamente?» (FOF_WANTNUKEWARNING) solo per quelle; la
// conferma «Sposta nel Cestino?» per le altre la decide da sé l'impostazione di Windows (di norma spenta: nessuna
// finestra, provato)
static DWORD recycleFlags() {
    return FOF_ALLOWUNDO | FOFX_RECYCLEONDELETE | FOF_WANTNUKEWARNING;
}

// Esegue le operazioni (tutte dello stesso tipo) e restituisce l'esito di ogni elemento. Sul thread.
// FK_RECYCLE: un «No» alla conferma «eliminare definitivamente?» lascia l'elemento dov'è (aborted); un «Sì» lo
// elimina e l'esito lo dice (FoOut::path vuoto: niente da rimettere a posto)
static std::vector<FoOut> foRun(HWND hwnd, int kind, const std::vector<FoItem>& items, HRESULT& hr, bool& aborted) {
    std::vector<FoOut> out(items.size());
    hr = E_FAIL;
    aborted = false;
#ifdef ZF_DEV
    // Build di prova (devguard.cpp): prima di dare qualcosa alla shell si guarda tutto ciò che cambierebbe, origine
    // (tranne per una copia) e destinazione. Un solo no, e non parte niente
    for (const FoItem& it : items) {
        bool ok = kind == FK_COPY || it.fromBin || devAllowed(it.path);
        if (ok && kind != FK_RECYCLE)
            ok = devAllowed(joinPath(it.dir, it.name.empty() ? leafOf(it.path) : it.name.c_str()), true);
        if (!ok) { hr = E_ACCESSDENIED; return out; }
    }
#endif
    IFileOperation* fo = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&fo)))) return out;
    fo->SetOwnerWindow(hwnd);
    DWORD flags = kind == FK_RECYCLE ? recycleFlags() : FOF_ALLOWUNDO | FOF_NOCONFIRMMKDIR;
#ifdef ZF_DEV
    // Con «pagina.htm» Windows porta anche la cartella «pagina_files», di cui qui nessuno guarda la destinazione
    if (kind != FK_RECYCLE && !g_devRealFiles) flags |= FOF_NO_CONNECTED_ELEMENTS;
#endif
    fo->SetOperationFlags(flags);
    OpSink* sink = new OpSink(items.size());
    std::unordered_map<std::wstring, IShellItem*> dirs;
    int queued = 0;
    for (size_t i = 0; i < items.size(); i++) {
        IShellItem* si = nullptr;
        if (FAILED(SHCreateItemFromParsingName(items[i].path.c_str(), nullptr, IID_PPV_ARGS(&si)))) continue;
        sink->keys[pathKey(itemPath(si))] = (int)i; // il percorso come lo scrive la shell, per riconoscerlo dopo
        HRESULT q = E_FAIL;
        if (kind == FK_RECYCLE) {
            q = fo->DeleteItem(si, nullptr);
        } else {
            IShellItem*& d = dirs[pathKey(items[i].dir)];
            if (!d) SHCreateItemFromParsingName(items[i].dir.c_str(), nullptr, IID_PPV_ARGS(&d));
            const wchar_t* nn = items[i].name.empty() ? nullptr : items[i].name.c_str();
            if (d) q = kind == FK_MOVE ? fo->MoveItem(si, d, nn, nullptr) : fo->CopyItem(si, d, nn, nullptr);
        }
        if (SUCCEEDED(q)) queued++;
        si->Release();
    }
    if (queued) {
        DWORD cookie = 0;
        bool adv = SUCCEEDED(fo->Advise(sink, &cookie));
        hr = fo->PerformOperations();
        BOOL ab = FALSE;
        fo->GetAnyOperationsAborted(&ab);
        aborted = ab != FALSE || hr == COPYENGINE_E_USER_CANCELLED || hr == HRESULT_FROM_WIN32(ERROR_CANCELLED) || hr == E_ABORT;
        if (adv) fo->Unadvise(cookie);
    }
    for (auto& d : dirs) if (d.second) d.second->Release();
    fo->Release();
    out.swap(sink->out);
    sink->Release();
    // Un'eliminazione annullata nella finestra "File in uso" arriva al sink con un esito positivo:
    // conta il disco, non la shell. Se l'elemento è ancora al suo posto, non è stato eliminato.
    if (kind == FK_RECYCLE && queued)
        for (size_t i = 0; i < items.size(); i++)
            if (out[i].done && pathExists(items[i].path)) { out[i].done = false; out[i].path.clear(); }
    // Uno spostamento che la shell non ha raccontato: se l'originale non c'è più ed è arrivato, è fatto
    if (kind == FK_MOVE && queued)
        for (size_t i = 0; i < items.size(); i++) {
            if (out[i].done) continue;
            std::wstring to = joinPath(items[i].dir, items[i].name.empty() ? leafOf(items[i].path) : items[i].name.c_str());
            if (!pathExists(items[i].path) && pathExists(to)) { out[i].done = true; out[i].path = to; }
        }
    return out;
}

// --- lavori sul thread ---------------------------------------------------------------------
enum { J_COPY, J_MOVE, J_PASTE, J_RECYCLE, J_INVERT, J_SYNC };
struct FileJob {
    HWND hwnd = nullptr;
    uint32_t pane = 0;              // il riquadro che l'ha chiesto (paneActiveId): l'esito e gli avvisi vanno lì
    int kind = 0;
    std::vector<std::wstring> src;  // elementi su cui agire (J_PASTE: letti dagli appunti sul thread)
    std::wstring dest, destName;    // cartella di destinazione e il suo nome per l'avviso
    bool notify = false;            // la destinazione non è la cartella aperta: l'esito non si vede
    bool redo = false;              // J_INVERT: ripetere invece di annullare
    bool move = false;              // J_PASTE: gli appunti vengono da Taglia
    bool shell = false, shellOk = false; // J_PASTE: elementi senza percorso, incollati dalla shell; riuscito
    bool aborted = false;
    HRESULT hr = S_OK;
    UndoOp op;                      // J_INVERT: da invertire; alla fine, per tutti: cosa è successo
    UndoOp left;                    // J_INVERT: elementi non riusciti per un motivo che può passare (da riprovare)
    int asked = 0, done = 0;        // elementi chiesti, fatti davvero
    std::vector<std::wstring> fails; // perché qualche elemento non è stato fatto (annulla, ripeti)
    std::wstring copyHere;          // la prima copia fatta nella cartella dell'originale ("nome (2)")…
    int copiesHere = 0;             // …e quante (in un Incolla misto le altre arrivano col loro nome)
    std::wstring selMark;           // copia: dove guardava l'utente alla partenza (selMark), per il cursore
    DelAsk del;                     // J_RECYCLE: chi elimina (delAsk), per selMark
    uint32_t delSince = 0;          // copia: A.delAsks alla partenza
    double namesMs = 0;             // copia nella stessa cartella: tempo dei nomi liberi (copyFreeName)
    int named = 0;                  // e quanti
    uint32_t pushMark = 0;          // J_INVERT: UH.pushes alla partenza
    std::vector<SyncItem> sync;     // J_SYNC: le voci da copiare in dest
    int syncSame = 0;               // J_SYNC: le voci già uguali, non portate al lavoro (per l'avviso)
    int syncHeld = 0;               // J_SYNC: le voci tenute fuori perché non si sa o non si unisce (cartelle comuni, non verificate): l'avviso le dice
    int syncKept = 0;               // J_SYNC: le sostituzioni a cui l'utente ha detto «No» alla conferma della shell (la vecchia resta): l'avviso le dice
    bool syncByContent = false;     // J_SYNC: il confronto decide "diverso" dal contenuto (cmpSameFile): lo stesso criterio al ricontrollo
    uint32_t destPane = 0;          // J_SYNC: il riquadro della cartella di destinazione
    int replaced = 0, binless = 0;  // J_SYNC: quelle sostituite, e tra queste le eliminate per sempre (senza Cestino)
    bool made = false;              // J_SYNC: la cartella di destinazione mancava e l'ha creata la copia
    double syncMs[4] = {};          // J_SYNC, F12: il ricontrollo del disco, la copia accanto, il Cestino della vecchia, la rinomina
    std::shared_ptr<WinLive> live;  // J_SYNC: la finestra che l'ha chiesto, per smettere quando si chiude (WinLive::gone)
    double ms = 0;
#ifdef ZF_DEV
    bool devNo = false;             // la build di prova ha rifiutato qualcosa (devguard.cpp)
#endif
};
ZF_WORK(WM_APP_FILEOP, FileJob)

// I nomi liberi per le copie nella stessa cartella (copyFreeName, sotto).
// Da ui::COPY_NAMES_DIR_READ copie in su i nomi della cartella si leggono una volta sola per lavoro
// (DirNames): chiederli al disco uno per uno sono due richieste per copia prima della finestra di
// avanzamento, e in rete ognuna è un giro SMB (5.000 file via VPN: minuti senza niente a schermo).
// Sotto la soglia si chiede nome per nome
struct DirNames {
    bool ok = false;                              // letta; se no si chiede al disco nome per nome
    std::unordered_set<std::wstring> used, dirs;  // in minuscolo: tutti i nomi (con quelli che arrivano), le cartelle
};
static void dirNamesRead(const std::wstring& dir, DirNames& d) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(longPath(joinPath(dir, L"*")).c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch,
                                nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring n = pathKey(fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) d.dirs.insert(n);
        d.used.insert(std::move(n));
    } while (FindNextFileW(h, &fd));
    d.ok = GetLastError() == ERROR_NO_MORE_FILES; // interrotta (rete caduta): incompleta, si chiede nome per nome
    FindClose(h);
}
// Nome della copia di src nella sua stessa cartella, dove la shell rifiuterebbe ("origine e
// destinazione coincidono"): il primo libero tra "nome (2)", "nome (3)"…, prima dell'estensione
// per un file. Un " (N)" già in fondo al nome si continua, come fa Windows: "relazione (2).docx"
// diventa "relazione (3).docx" (scelta di Zyruel, "come Windows"). Sul thread.
// names.used comprende i nomi che in questo lavoro arrivano nella cartella e sul disco non ci sono
// ancora; il nome scelto ci si aggiunge
static std::wstring copyFreeName(const std::wstring& src, DirNames& names) {
    std::wstring dir = parentPath(src), leaf = leafOf(src);
    bool isDir;
    if (names.ok) isDir = names.dirs.count(pathKey(leaf)) > 0;
    else {
        DWORD at = GetFileAttributesW(longPath(src).c_str());
        isDir = at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_DIRECTORY);
    }
    size_t dot = isDir ? std::wstring::npos : leaf.find_last_of(L'.');
    if (dot == 0) dot = std::wstring::npos; // ".gitignore": tutto nome, niente estensione
    std::wstring stem = dot == std::wstring::npos ? leaf : leaf.substr(0, dot);
    std::wstring ext = dot == std::wstring::npos ? L"" : leaf.substr(dot);
    unsigned n = 2;
    if (stem.size() >= 4 && stem.back() == L')') {
        size_t open = stem.find_last_of(L'(');
        size_t k = open + 1;
        while (k < stem.size() - 1 && stem[k] >= L'0' && stem[k] <= L'9') k++; // non iswdigit: accetta altre cifre Unicode
        if (open != std::wstring::npos && open >= 2 && stem[open - 1] == L' ' && k == stem.size() - 1 && k > open + 1 && k - open <= 9) {
            n = std::max(2u, (unsigned)_wtoi(stem.c_str() + open + 1) + 1); // "x (0)" e "x (1)" diventano "x (2)"
            stem.resize(open - 1);
        }
    }
    for (;; n++) {
        std::wstring name = stem + L" (" + std::to_wstring(n) + L")" + ext;
        std::wstring key = pathKey(name);
        if (names.used.count(key) || (!names.ok && pathExists(joinPath(dir, name.c_str())))) continue;
        names.used.insert(std::move(key));
        return name;
    }
}

// Copia o spostamento verso j->dest
static void runTransfer(FileJob* j, bool move) {
    std::vector<FoItem> items;
    std::vector<char> existed;
    // Copia nella stessa cartella: da COPY_NAMES_DIR_READ copie in su i nomi della cartella, una
    // lettura sola. In un Incolla misto (appunti di una ricerca) gli elementi da altre cartelle
    // arrivano col loro nome: una copia "nome (2)" non deve prenderlo, o la shell li metterebbe in
    // conflitto tra loro
    DirNames names;
    int hereN = 0;
    if (!move)
        for (const std::wstring& s : j->src) hereN += samePath(parentPath(s), j->dest);
    if (hereN) {
        double t0 = nowMs(); // F12: nomi letti prima della finestra di avanzamento (rete!)
        if (hereN >= ui::COPY_NAMES_DIR_READ) dirNamesRead(j->dest, names);
        for (const std::wstring& o : j->src)
            if (!samePath(parentPath(o), j->dest)) names.used.insert(pathKey(leafOf(o)));
        j->namesMs = nowMs() - t0;
    }
    for (const std::wstring& s : j->src) {
        bool here = samePath(parentPath(s), j->dest);
        if (move && here) continue; // già lì: niente da fare (incolla dopo Taglia)
        if (here) {
            double t0 = nowMs();
            items.push_back(FoItem{ s, j->dest, copyFreeName(s, names) });
            j->namesMs += nowMs() - t0;
            j->named++;
            existed.push_back(false);
            continue;
        }
        items.push_back(FoItem{ s, j->dest, L"" });
        existed.push_back(pathExists(joinPath(j->dest, leafOf(s))));
    }
    j->asked = (int)items.size();
    j->op.what = move ? UW_MOVE : UW_COPY;
    if (items.empty()) return;
    std::vector<FoOut> out = foRun(j->hwnd, move ? FK_MOVE : FK_COPY, items, j->hr, j->aborted);
    for (size_t i = 0; i < items.size(); i++) {
        if (!out[i].done) continue;
        j->done++;
        UndoItem it;
        it.kind = move ? IK_MOVED : IK_CREATED;
        if (move) it.a = items[i].path;
        it.b = out[i].path;
        bool dir = false;
        statPath(it.b, it.size, it.mtime, dir);
        if (dir) it.flags |= IF_DIR;
        // Stesso nome di un elemento che c'era già: l'ha sostituito o ci si è unito
        if (existed[i] && samePath(it.b, joinPath(j->dest, leafOf(items[i].path)))) it.flags |= IF_REPLACED;
        if (!items[i].name.empty()) { if (j->copyHere.empty()) j->copyHere = it.b; j->copiesHere++; }
        j->op.items.push_back(std::move(it));
    }
}

static void runRecycle(FileJob* j) {
    std::vector<FoItem> items;
    for (const std::wstring& s : j->src) items.push_back(FoItem{ s, L"", L"" });
    j->asked = (int)items.size();
    j->op.what = UW_DELETE;
    std::vector<FoOut> out = foRun(j->hwnd, FK_RECYCLE, items, j->hr, j->aborted);
    for (size_t i = 0; i < items.size(); i++) {
        if (!out[i].done) continue;
        j->done++;
        if (out[i].path.empty()) continue; // eliminato definitivamente (la shell l'ha chiesto): non si annulla
        UndoItem it;
        it.kind = IK_RECYCLED;
        it.a = items[i].path;
        it.b = out[i].path;
        j->op.items.push_back(std::move(it));
    }
}

// Crea la cartella e le sue madri che mancano (la copia del confronto verso una cartella che non c'è ancora:
// il riquadro di fronte mostra "manca"). Sul thread
static bool dirsCreate(const std::wstring& p) {
    if (p.size() < 3 || pathExists(p)) return pathExists(p);
    std::wstring up = parentPath(p);
    if (up.size() < p.size() && !dirsCreate(up)) return false;
#ifdef ZF_DEV
    if (!devAllowed(p)) return false;
#endif
    return CreateDirectoryW(longPath(p).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
}

// Il nome accanto alla vecchia con cui si copia la nuova prima di sostituirla (runSync): ne serve uno libero,
// altrimenti la shell chiederebbe un conflitto. Vuoto se non lo trova
static std::wstring syncTempName(const std::wstring& dest, const wchar_t* leaf) {
    for (int n = 0; n < 100; n++) {
        std::wstring nm = std::wstring(leaf) + L".z-nuovo" + (n ? std::to_wstring(n) : std::wstring());
        if (!pathExists(joinPath(dest, nm.c_str()))) return nm;
    }
    return L"";
}

// Copia → e Copia ← del confronto: le voci in j->sync vanno in j->dest. Una "solo qui" va nella riga vuota di
// fronte, una cartella con tutto il suo contenuto. Un file "diverso" prende il posto di quello di fronte in tre
// tempi (CMP_COPY_RECYCLES_OLD): la nuova si copia accanto con un nome temporaneo (syncTempName), solo a copia
// riuscita la vecchia va nel Cestino (se il Cestino non c'è o il file è troppo grande, la shell chiede
// «eliminare definitivamente?» e con «No» la vecchia resta) e il nome temporaneo diventa quello vero. Così una copia che
// fallisce o si annulla (origine in uso, disco pieno, un Annulla nella shell) non toglie niente: prima si
// eliminava la vecchia e poi si copiava, e dove il Cestino non c'è (rete) la vecchia andava persa. L'operazione ha
// per ogni sostituzione due voci, la vecchia nel Cestino (IK_RECYCLED) e la nuova (IK_CREATED) allo stesso
// percorso, e runInvert le annulla in coppia. Niente conferme nostre né nomi nuovi: quello che non si può fare (un
// file di fronte a una cartella con lo stesso nome, un nome comparso intanto) si salta e si dice. La data di
// modifica la conserva la copia della shell: per questo, dopo, le due voci risultano uguali
static void runSync(FileJob* j) {
    j->op.what = UW_COPY;
    // La copia conserva la data: una coppia riscritta con la stessa dimensione e la stessa data avrebbe ancora la
    // chiave di prima, quindi a fine lavoro (anche se la copia fallisce a metà) si tolgono dagli esiti ricordati
    // le coppie che si sono guardate per copiarle; le altre restano
    std::vector<uint64_t> verdictKeys;
    struct VerdictsDrop { std::vector<uint64_t>& k; ~VerdictsDrop() { cmpVerdictDrop(k); } } verdictsDrop{ verdictKeys };
    std::unique_ptr<CmpIo> io; // i 2 MB di lettura, presi alla prima coppia che li vuole e non a ogni voce
    // La finestra si è chiusa: la rilettura del disco, che per file grandi o di rete dura, smette e non si copia più
    // niente (nessuno aspetta l'esito). Prima della copia non c'è altro modo di annullare: la shell non è ancora partita
    auto stop = [j] { return j->live && InterlockedCompareExchange(&j->live->gone, 0, 0) != 0; };
    const double tStart = nowMs();
    std::vector<FoItem> copies;
    std::vector<char> over;      // per ogni copia: sostituisce una voce che c'è, senza averla messa nel Cestino
    struct Swap { size_t ci; std::wstring to, tmp; }; // una sostituzione: la sua copia, il percorso vero e quello temporaneo
    std::vector<Swap> swaps;
    auto fail = [&](const wchar_t* leaf, const wchar_t* why) { j->fails.push_back(std::wstring(leaf) + why); };
    for (const SyncItem& s : j->sync) {
        if (stop()) return;
        const wchar_t* leaf = leafOf(s.src);
        std::wstring to = joinPath(j->dest, leaf);
        DWORD sa = GetFileAttributesW(longPath(s.src).c_str()), ta = GetFileAttributesW(longPath(to).c_str());
        if (sa == INVALID_FILE_ATTRIBUTES) { fail(leaf, L" non esiste più"); continue; }
        bool sDir = (sa & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (ta == INVALID_FILE_ATTRIBUTES) {
            DWORD e = GetLastError(); // accesso negato o rete caduta non è "non c'è": la shell chiederebbe un conflitto
            if (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND) { fail(leaf, L": di fronte non si può leggere"); continue; }
            // di fronte non c'è: la copia crea
            copies.push_back(FoItem{ s.src, j->dest, L"" });
            over.push_back(0);
            continue;
        }
        bool tDir = (ta & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (sDir != tDir) { // un file e una cartella con lo stesso nome non stanno insieme: niente nomi nuovi, niente finestre
            fail(leaf, tDir ? L": di fronte c'è una cartella con lo stesso nome" : L": di fronte c'è un file con lo stesso nome");
            continue;
        }
        if (sDir) {
            if (!CMP_COPY_MERGES_DIRS) { j->syncSame++; continue; }
            copies.push_back(FoItem{ s.src, j->dest, L"" });
            over.push_back(1);
            continue;
        }
        if (s.state != CMP_DIFF) { fail(leaf, L": di fronte c'è già un file con lo stesso nome"); continue; } // comparso dopo il confronto
        { // il disco com'è ora: se intanto è diventato uguale (la stessa copia due volte) non si sostituisce niente
            uint64_t ss = 0, sm = 0, ts = 0, tm = 0;
            bool d1 = false, d2 = false;
            if (statPath(s.src, ss, sm, d1) && statPath(to, ts, tm, d2)) {
                uint8_t v = cmpSameFile(ss, sm, ts, tm, j->syncByContent);
                // Per contenuto la dimensione uguale non dice niente: si legge (l'esito del confronto è già in
                // memoria, cmpVerdictGet, se non è cambiato niente: di solito non si rilegge, in tutti e due i versi).
                // Illeggibile: si copia come prima, la copia dirà l'errore
                if (v == CMF_READ) {
                    verdictKeys.push_back(cmpVerdictKey(s.src, ss, sm, to, ts, tm));
                    if (!io) io.reset(new CmpIo());
                    const uint8_t r = cmpFilesEqual(*io, s.src, ss, sm, to, ts, tm, stop);
                    if (r == CMR_STOP) return;
                    if (r == CMR_SAME) v = CMF_SAME;
                }
                if (v == CMF_SAME) {
                    j->syncSame++;
                    continue;
                }
            }
        }
        if (CMP_COPY_RECYCLES_OLD) {
            std::wstring tmp = syncTempName(j->dest, leaf);
            if (tmp.empty()) { fail(leaf, L": non sostituito"); continue; }
            swaps.push_back(Swap{ copies.size(), to, joinPath(j->dest, tmp.c_str()) });
            copies.push_back(FoItem{ s.src, j->dest, tmp });
            over.push_back(0);
        } else {
            copies.push_back(FoItem{ s.src, j->dest, L"" });
            over.push_back(1);
        }
    }
    j->syncMs[0] = nowMs() - tStart; // le voci guardate (stat, e il contenuto riletto se serve)
    j->asked = (int)copies.size();
    if (copies.empty()) return;
    // La cartella di destinazione "manca": la crea la prima copia utile, non prima (niente cartella vuota se le
    // voci erano tutte sparite o già uguali). L'annullamento non la toglie: potrebbe contenere altro
    if (!pathExists(j->dest)) {
        if (!dirsCreate(j->dest)) { fail(leafOf(j->dest), L": la cartella non si può creare"); return; }
        j->made = true;
    }
    std::vector<int> swapAt(copies.size(), -1);
    for (size_t s = 0; s < swaps.size(); s++) swapAt[swaps[s].ci] = (int)s;
    // Il nome temporaneo che la copia ha lasciato (a metà, o una copia riuscita da non tenere): è nostro, si toglie
    auto dropTemp = [&](const Swap& w) {
#ifdef ZF_DEV
        if (!devAllowed(w.tmp)) return;
#endif
        if (pathExists(w.tmp)) DeleteFileW(longPath(w.tmp).c_str());
    };
    bool aborted = false;
    const double tCopy = nowMs();
    std::vector<FoOut> out = foRun(j->hwnd, FK_COPY, copies, j->hr, aborted);
    j->syncMs[1] = nowMs() - tCopy;
    j->aborted = aborted;
    std::vector<size_t> ready; // le sostituzioni la cui nuova è copiata accanto: restano la vecchia nel Cestino e il nome
    int dropped = 0;           // quelle copiate ma lasciate perdere perché la shell è stata annullata
    for (size_t k = 0; k < copies.size(); k++) {
        const wchar_t* leaf = leafOf(copies[k].path);
        if (swapAt[k] >= 0) {
            const Swap& w = swaps[swapAt[k]];
            if (!out[k].done) { // la vecchia non è stata toccata
                dropTemp(w);
                if (!aborted) fail(leaf, L": non copiato");
            } else if (aborted) {
                dropTemp(w);
                dropped++;
            } else {
                ready.push_back(k);
            }
            continue;
        }
        if (!out[k].done) { if (!aborted) fail(leaf, L": non copiato"); continue; }
        j->done++;
        UndoItem it;
        it.kind = IK_CREATED;
        it.b = out[k].path;
        bool dir = false;
        statPath(it.b, it.size, it.mtime, dir);
        if (dir) it.flags |= IF_DIR;
        if (over[k]) { // unito senza il Cestino: la shell non rimette a posto, e l'annullamento lo rifiuta
            it.flags |= IF_REPLACED;
            if (!dir) { j->replaced++; j->binless++; }
        }
        j->op.items.push_back(std::move(it));
    }
    if (dropped > 0) j->fails.push_back(L"copia interrotta: " + std::to_wstring(dropped) + (dropped == 1 ? L" non sostituita" : L" non sostituite") + L", le vecchie sono al loro posto");
    if (ready.empty()) return;
    // Ora la vecchia va nel Cestino, e solo se ci va il nome temporaneo prende il suo posto
    std::vector<FoItem> recycles;
    for (size_t k : ready) recycles.push_back(FoItem{ swaps[swapAt[k]].to, L"", L"" });
    HRESULT hr2 = E_FAIL;
    bool abort2 = false;
    const double tBin = nowMs();
    std::vector<FoOut> rout = foRun(j->hwnd, FK_RECYCLE, recycles, hr2, abort2);
    j->syncMs[2] = nowMs() - tBin;
    double renameMs = 0;
    for (size_t r = 0; r < ready.size(); r++) {
        const Swap& w = swaps[swapAt[ready[r]]];
        const wchar_t* leaf = leafOf(w.to);
        if (!rout[r].done) { // file in uso, permessi, annullato: la vecchia resta, la nuova no
            dropTemp(w);
            if (abort2) j->syncKept++; // «No» alla conferma: non è un errore, ma l'avviso deve dire che la vecchia è rimasta
            else fail(leaf, L": non sostituito");
            continue;
        }
        bool noBin = rout[r].path.empty(); // senza Cestino (rete, o troppo grande): eliminata per sempre, non si annulla
        if (!noBin) {
            UndoItem old;
            old.kind = IK_RECYCLED;
            old.a = w.to;
            old.b = rout[r].path;
            j->op.items.push_back(std::move(old));
        }
#ifdef ZF_DEV
        if (!devAllowed(w.tmp) || !devAllowed(w.to, true)) continue;
#endif
        const double tMove = nowMs();
        const BOOL moved = MoveFileExW(longPath(w.tmp).c_str(), longPath(w.to).c_str(), 0);
        renameMs += nowMs() - tMove;
        if (!moved) { // un nome comparso nel frattempo: niente sostituzione cieca
            fail(leaf, noBin ? L": la vecchia è stata eliminata, la nuova resta come " : L": la vecchia è nel Cestino, la nuova resta come ");
            j->fails.back() += leafOf(w.tmp);
            continue;
        }
        j->done++;
        UndoItem it;
        it.kind = IK_CREATED;
        it.b = w.to;
        bool dir = false;
        statPath(it.b, it.size, it.mtime, dir);
        if (noBin) it.flags |= IF_REPLACED;
        j->replaced++;
        if (noBin) j->binless++;
        j->op.items.push_back(std::move(it));
    }
    j->syncMs[3] = renameMs;
}

// Incolla: gli appunti si leggono qui, perché il proprietario (Explorer, un'altra app) può tardare
static void runPaste(FileJob* j) {
    DWORD seq = GetClipboardSequenceNumber();
    IDataObject* d = nullptr;
    if (FAILED(OleGetClipboard(&d)) || !d) return;
    hdropPaths(d, j->src);
    FORMATETC fe = { (CLIPFORMAT)RegisterClipboardFormatW(CFSTR_PREFERREDDROPEFFECT), nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM m = {};
    if (SUCCEEDED(d->GetData(&fe, &m))) {
        DWORD* e = (DWORD*)GlobalLock(m.hGlobal);
        if (e) j->move = (*e & DROPEFFECT_MOVE) && !(*e & DROPEFFECT_COPY); // Taglia: solo "sposta"
        GlobalUnlock(m.hGlobal);
        ReleaseStgMedium(&m);
    }
    // Senza percorsi (dentro uno zip, telefoni, allegati): come un rilascio, li estrae la shell.
    // Quanti siano non si sa e non si annulla, come il rilascio da uno zip. Dopo Taglia gli
    // appunti restano: Drop dice S_OK anche se l'utente annulla, e svuotarli perderebbe il Taglia.
    if (j->src.empty()) {
        j->shell = true;
        j->shellOk = shellDropInto(j->hwnd, d, j->dest, j->move ? DROPEFFECT_MOVE : DROPEFFECT_COPY, POINTL{}, j->hr);
        d->Release();
        return;
    }
    d->Release();
    runTransfer(j, j->move);
    // Come Explorer: dopo Taglia e Incolla gli appunti si svuotano (se nessuno li ha cambiati intanto)
    if (j->move && j->done > 0 && GetClipboardSequenceNumber() == seq && OpenClipboard(nullptr)) {
        EmptyClipboard();
        CloseClipboard();
    }
}

// Ripristinato un elemento del Cestino ($R…): via anche i suoi dati ($I…, percorso d'origine e data),
// altrimenti il Cestino mostrerebbe ancora una voce vuota
static void recycleInfoDelete(const std::wstring& r) {
    const wchar_t* l = leafOf(r);
    if (wcsncmp(l, L"$R", 2) != 0) return;
    DeleteFileW(longPath(joinPath(parentPath(r), (L"$I" + std::wstring(l + 2)).c_str())).c_str());
}

// Annulla o ripete: l'inverso di ogni elemento, dopo aver controllato che il disco sia come l'avevamo
// lasciato. Quello che riesce è la nuova operazione (da ripetere, o da annullare di nuovo).
// Quello che non riesce per un motivo che può passare (file in uso, annullato nella finestra della
// shell, permessi) resta da annullare: buttarlo vorrebbe dire non poterlo più rimettere a posto.
// Quello che non potrà mai riuscire (modificato dopo, sparito, sostituito) si lascia andare,
// altrimenti resterebbe in cima alla pila e la cronologia più vecchia diventerebbe irraggiungibile.
static void runInvert(FileJob* j) {
    UndoOp in = std::move(j->op);
    j->op = UndoOp{ in.what, {} };
    j->left = UndoOp{ in.what, {} };
    j->asked = (int)in.items.size();
    auto fail = [&](std::wstring s) { j->fails.push_back(std::move(s)); };
    auto keep = [&](const UndoItem& it) { j->left.items.push_back(it); };
    auto gone = [&](const std::wstring& p) { return std::wstring(leafOf(p)) + L" non esiste più"; };
    // Il posto dove l'elemento torna: la cartella deve esserci, il nome deve essere libero
    auto placeFree = [&](const std::wstring& to) {
        std::wstring dir = parentPath(to);
        if (!pathExists(dir)) { fail(L"la cartella " + std::wstring(leafOf(dir)) + L" non esiste più"); return false; }
        if (pathExists(to)) { fail(L"in " + parentName(to) + L" c'è già un elemento chiamato " + leafOf(to)); return false; }
        return true;
    };
    std::vector<FoItem> moves, recycles;
    std::vector<int> moveRestore; // per ogni spostamento con la shell: 1 se è un ripristino dal Cestino
    std::vector<const UndoItem*> moveSrc, recycleSrc; // l'elemento d'origine, da tenere se la shell non ce la fa
    // Due passaggi: prima si tolgono le voci create o ripristinate (nel Cestino), poi si rimettono quelle
    // spostate, nel Cestino o da ricreare. Una sostituzione ha le due voci allo stesso percorso (la vecchia nel
    // Cestino, la nuova creata: Copia → del confronto, runSync) e la vecchia può tornare solo dopo che la nuova
    // se n'è andata; per le altre operazioni l'ordine non conta
    // Una sostituzione la cui vecchia non è più nel Cestino (svuotato): non si toglie nemmeno la nuova, o la
    // cartella resterebbe senza né l'una né l'altra. Le precondizioni della vecchia si guardano qui, prima del
    // primo passaggio, che la nuova la manda via
    std::unordered_set<std::wstring> orphan;
    for (const UndoItem& r : in.items)
        if (r.kind == IK_RECYCLED && !pathExists(r.b)) orphan.insert(pathKey(r.a));
    HRESULT hr;
    bool aborted;
    for (int phase = 0; phase < 2; phase++) {
        for (const UndoItem& it : in.items) {
            if ((it.kind == IK_CREATED || it.kind == IK_RESTORED) != (phase == 0)) continue;
            if (phase == 0 && orphan.count(pathKey(it.b))) { fail(std::wstring(leafOf(it.b)) + L": la versione di prima non è più nel Cestino"); continue; }
            switch (it.kind) {
            case IK_MOVED:
            case IK_RECYCLED: {
                bool restore = it.kind == IK_RECYCLED;
                if (!pathExists(it.b)) { fail(restore ? std::wstring(leafOf(it.a)) + L" non è più nel Cestino" : gone(it.b)); break; }
                if (!restore && (it.flags & IF_REPLACED) && (it.flags & IF_DIR)) {
                    fail(std::wstring(leafOf(it.b)) + L" era stata unita a una cartella che c'era già");
                    break;
                }
                // Cambiate solo le maiuscole, il posto "occupato" è l'elemento stesso (in una cartella che le
                // distingue lo ferma MoveFileExW, che non sostituisce)
                const bool caseOnly = !restore && parentPath(it.a) == parentPath(it.b) && sameNoCase(leafOf(it.a), leafOf(it.b));
                if (!caseOnly && !placeFree(it.a)) {
                    // La nuova copia di una sostituzione non è stata tolta per un motivo che può passare (file in
                    // uso): resta da annullare, e la vecchia con lei, o al secondo Ctrl+Z la cartella resterebbe senza
                    // (annullando è la nuova rimasta, IK_CREATED; ripetendo è la vecchia, IK_RESTORED)
                    if (restore) {
                        for (const UndoItem& h : j->left.items)
                            if ((h.kind == IK_CREATED || h.kind == IK_RESTORED) && _wcsicmp(h.b.c_str(), it.a.c_str()) == 0) { keep(it); break; }
                    }
                    break;
                }
#ifdef ZF_DEV
                // Il Cestino è fuori dalla cartella delle prove: di un ripristino conta il posto dove torna, se ciò che
                // si toglie sta davvero nel Cestino
                const bool fromBin = restore && devBinItem(it.b);
                if ((!fromBin && !devAllowed(it.b)) || !devAllowed(it.a, true)) {
                    fail(std::wstring(leafOf(it.a)) + L": rifiutato");
                    keep(it);
                    break;
                }
#endif
                // Sullo stesso volume è un cambio di nome: immediato e senza sostituire niente.
                // Altrimenti (o se serve un permesso, o un file è in uso) lo fa la shell, con le sue finestre.
                if (MoveFileExW(longPath(it.b).c_str(), longPath(it.a).c_str(), 0)) {
                    if (restore) recycleInfoDelete(it.b);
                    j->done++;
                    UndoItem r;
                    r.kind = restore ? IK_RESTORED : IK_MOVED;
                    r.flags = it.flags & IF_DIR;
                    if (!restore) r.a = it.b;
                    r.b = it.a;
                    bool dir = false;
                    if (restore) statPath(r.b, r.size, r.mtime, dir); // per riconoscerlo se cambia
                    j->op.items.push_back(std::move(r));
                } else {
                    DWORD e = GetLastError();
                    if (e == ERROR_ALREADY_EXISTS || e == ERROR_FILE_EXISTS) { fail(L"in " + parentName(it.a) + L" c'è già un elemento chiamato " + leafOf(it.a)); break; }
                    // Di sole maiuscole niente shell, come la rinomina: sorgente e destinazione per lei sono la stessa
                    if (caseOnly) { fail(std::wstring(leafOf(it.b)) + L": " + errWhy(e)); keep(it); break; }
                    moves.push_back(FoItem{ it.b, parentPath(it.a), leafOf(it.a) });
#ifdef ZF_DEV
                    moves.back().fromBin = fromBin;
#endif
                    moveRestore.push_back(restore);
                    moveSrc.push_back(&it);
                }
                break;
            }
            case IK_CREATED:
            case IK_RESTORED: {
                if (!pathExists(it.b)) { fail(gone(it.b)); break; }
                if (it.kind == IK_CREATED && (it.flags & IF_REPLACED)) {
                    fail(std::wstring(leafOf(it.b)) + L" aveva sostituito un elemento che c'era già");
                    break;
                }
                uint64_t sz = 0, mt = 0;
                bool dir = false;
                statPath(it.b, sz, mt, dir);
                // Un file cambiato dopo essere stato copiato (o ripristinato) è lavoro dell'utente: non si tocca
                // Anche un elemento nuovo che al suo posto ha ora uno dell'altro tipo (file tolto, cartella
                // con lo stesso nome): non è più il nostro
                bool otherType = (it.flags & IF_EMPTYOK) && dir != ((it.flags & IF_DIR) != 0);
                if (otherType || (!dir && (sz != it.size || mt != it.mtime))) {
                    fail(std::wstring(leafOf(it.b)) + L" è stato modificato dopo");
                    break;
                }
#ifdef ZF_DEV
                if (!devAllowed(it.b)) { fail(std::wstring(leafOf(it.b)) + L": rifiutato"); keep(it); break; }
#endif
                // Cartella o file nuovi ancora vuoti: via direttamente. Il Cestino non serve (non c'è niente
                // da recuperare) e in rete non c'è: la shell chiederebbe l'eliminazione definitiva
                if ((it.flags & IF_EMPTYOK) && (dir ? RemoveDirectoryW(longPath(it.b).c_str()) : DeleteFileW(longPath(it.b).c_str()))) {
                    j->done++;
                    UndoItem r;
                    r.kind = IK_RMDIR;
                    r.flags = it.flags;
                    r.a = it.b;
                    j->op.items.push_back(std::move(r));
                    break;
                }
                recycles.push_back(FoItem{ it.b, L"", L"" });
                recycleSrc.push_back(&it);
                break;
            }
            case IK_RMDIR: {
                if (!placeFree(it.a)) break;
                UndoItem r;
                DWORD e = newEmpty(it.a, (it.flags & IF_DIR) != 0, r.size, r.mtime);
                if (!e) {
                    j->done++;
                    r.kind = IK_CREATED;
                    r.flags = (it.flags & IF_DIR) | IF_EMPTYOK;
                    r.b = it.a;
                    j->op.items.push_back(std::move(r));
                } else {
                    fail(std::wstring(leafOf(it.a)) + L": " + errWhy(e) + L" (codice " + std::to_wstring(e) + L")");
                    // Nome preso (ALREADY_EXISTS per una cartella, FILE_EXISTS per un file) o cartella
                    // sparita non passano; permessi, rete sì
                    if (e != ERROR_ALREADY_EXISTS && e != ERROR_FILE_EXISTS && e != ERROR_PATH_NOT_FOUND) keep(it);
                }
                break;
            }
            }
        }
        if (phase == 0 && !recycles.empty()) {
            std::vector<FoOut> out = foRun(j->hwnd, FK_RECYCLE, recycles, hr, aborted);
            for (size_t k = 0; k < recycles.size(); k++) {
                if (!out[k].done) { fail(std::wstring(leafOf(recycles[k].path)) + (aborted ? L": interrotto" : L": non eliminato")); keep(*recycleSrc[k]); continue; }
                j->done++;
                if (out[k].path.empty()) continue; // senza Cestino: eliminato per sempre, non si ripete
                UndoItem r;
                r.kind = IK_RECYCLED;
                r.a = recycles[k].path;
                r.b = out[k].path;
                j->op.items.push_back(std::move(r));
            }
        }
    } // i due passaggi
    if (!moves.empty()) {
        std::vector<FoOut> out = foRun(j->hwnd, FK_MOVE, moves, hr, aborted);
        for (size_t k = 0; k < moves.size(); k++) {
            if (!out[k].done) { fail(moves[k].name + (aborted ? L": interrotto" : L": non spostato")); keep(*moveSrc[k]); continue; }
            j->done++;
            UndoItem r;
            r.b = out[k].path;
            if (moveRestore[k]) {
                recycleInfoDelete(moves[k].path);
                r.kind = IK_RESTORED;
                bool dir = false;
                statPath(r.b, r.size, r.mtime, dir);
            } else {
                r.kind = IK_MOVED;
                r.a = moves[k].path;
            }
            j->op.items.push_back(std::move(r));
        }
    }
}

static void fileJobRun(std::unique_ptr<FileJob> own) {
    FileJob* j = own.get();
    double t0 = nowMs();
    HRESULT ci = OleInitialize(nullptr); // STA, e gli appunti OLE per Incolla
    switch (j->kind) {
    case J_COPY:    runTransfer(j, false); break;
    case J_MOVE:    runTransfer(j, true); break;
    case J_PASTE:   runPaste(j); break;
    case J_RECYCLE: runRecycle(j); break;
    case J_INVERT:  runInvert(j); break;
    case J_SYNC:    runSync(j); break;
    }
    if (SUCCEEDED(ci)) OleUninitialize();
    j->ms = nowMs() - t0;
#ifdef ZF_DEV
    j->devNo = t_devRefused;
#endif
    workPost<WM_APP_FILEOP>(j->hwnd, own.release());
}

// Che cosa si annulla o si ripete, per gli avvisi (UndoWhat)
static const wchar_t* const kUndoNoun[UW_COUNT] = { L"lo spostamento", L"la copia", L"l'eliminazione", L"la rinomina",
                                                    L"la creazione", L"il collegamento", L"la creazione" };

// L'avviso di un lavoro che non parte: che cosa e dove (DESIGN §7, "Avvisi"), come dicono gli esiti
static std::wstring fileJobFailText(const FileJob* j) {
    switch (j->kind) {
    case J_COPY:
    case J_SYNC:  return L"Impossibile copiare in " + j->destName;
    case J_MOVE:  return L"Impossibile spostare in " + j->destName;
    case J_PASTE: return L"Impossibile incollare in " + j->destName;
    case J_RECYCLE:
        return L"Impossibile spostare nel Cestino " +
               (j->src.size() == 1 ? std::wstring(leafOf(j->src[0])) : std::to_wstring(j->src.size()) + L" elementi");
    default: return std::wstring(j->redo ? L"Impossibile ripetere " : L"Impossibile annullare ") + kUndoNoun[j->op.what];
    }
}

// Non partito: j resta a chi chiama, false. Il riquadro è quello attivo, se chi chiama non ne ha dato
// un altro (fileTransfer: quello del rilascio)
static bool fileJobStart(std::unique_ptr<FileJob>& j) {
    j->hwnd = A.hwnd;
    j->live = WIN_LIVE;
    if (!j->pane) j->pane = paneActiveId();
    int kind = j->kind;
    const std::wstring failText = fileJobFailText(j.get()); // prima di workStart: dopo, GetLastError deve restare quello
    if (!workStart<fileJobRun>(j)) { workStartFailed(failText.c_str()); return false; }
    if (kind == J_INVERT) UH.busy = true;
    else UH.running++;
    return true;
}

// --- comandi (thread dell'interfaccia) -----------------------------------------------------
// L'impronta di selezione e cursore nella lista di A: quante voci, la somma di un numero per nome (non dipende
// dall'ordine, che una ricarica può cambiare) e il nome del cursore. Con kinds (il menu della lista) anche che
// cos'è ogni voce: una cartella o un file, e se "Copia →" del confronto la copierebbe, e con quale stato
static std::wstring selPrint(bool kinds) {
    const bool cmp = kinds && cmpHere();
    auto kind = [kinds, cmp](uint32_t ei) -> uint64_t {
        if (!kinds) return 0;
        const uint64_t dir = A.cur->e[ei].attr & FILE_ATTRIBUTE_DIRECTORY ? 1 : 0;
        return cmp && cmpCopyKind(A.cur, ei) == CMPC_ITEM ? dir + 2 * cmpOf(A.cur, ei) : dir;
    };
    int n = 0;
    size_t h = 0;
    for (uint32_t ei : A.view) {
        if (!A.selFlags[ei]) continue;
        const size_t name = std::hash<std::wstring_view>{}(std::wstring_view(A.cur->lowerName(A.cur->e[ei])));
        h += kinds ? (size_t)dsHashEnd(name + kind(ei)) : name;
        n++;
    }
    std::wstring m = std::to_wstring(n) + L"." + std::to_wstring(h) + L"|";
    if (A.sel >= 0 && A.sel < (int)A.view.size()) {
        const uint32_t ei = A.view[A.sel];
        m += A.cur->lowerName(A.cur->e[ei]);
        if (kinds) m += L'|' + std::to_wstring(kind(ei));
    }
    return m;
}

// La lista che mostra dir, per selMark e delAsk: l'anteprima da scambiare con PaneScope, o nullptr se A va già bene
// (preview: è un'anteprima)
static ListPane* selPane(const std::wstring& dir, bool& preview) {
    ListPane* pp = g_inPane ? nullptr : previewPaneFor(dir);
    preview = g_inPane || pp;
    return pp;
}

// La lista di A (lista o anteprima, e scheda) e la sua cartella
static std::wstring selListId(bool preview) { return (preview ? L"v|" : L"l|") + std::to_wstring(A.tabs[(size_t)A.tab].id) + L"|"; }
static std::wstring selDirKey(bool preview) { return selListId(preview) + dirKey(A.cur->path); }

// Le eliminazioni contano per la lista che le chiede, e per la cartella: quelle di un'altra lista (l'altro riquadro) o
// di un'altra cartella non toccano il segno di quella della copia
static DelAsk delAsk(const std::wstring& dir) {
    bool preview;
    PaneScope ps(selPane(dir, preview));
    DelAsk ask;
    ask.n = ++A.delAsks;
    if (A.cur && samePath(dir, A.cur->path)) ask.key = selDirKey(preview);
    return ask;
}

static void delDone(const DelAsk& ask) {
    if (ask.key.empty()) return;
    uint32_t& last = A.deletes[ask.key];
    if (ask.n > last) last = ask.n;
}

// Dove guarda l'utente nella cartella dir, nella lista o nell'anteprima che la mostra: scheda e selPrint
// (una selezione cambiata e riportata allo stesso numero non passa per uguale). Se è uguale alla partenza e all'esito di una copia, lì
// l'utente non ha fatto niente e il cursore può andare sulla copia. Vuoto se dir non si vede.
// Con la tastiera nell'anteprima (Ctrl+V lì) A è già l'anteprima (PaneScope). Il segno dice anche
// quale lista: la principale e l'anteprima possono mostrare la stessa cartella una dopo l'altra, e
// due segni uguali per caso porterebbero il cursore in quella che l'utente non usava.
// A.loading (ListNav) non si scambia col PaneScope: è della principale, e conta solo per lei.
// since: A.delAsks alla partenza della copia; contano le eliminazioni chieste dopo e avvenute
static std::wstring selMark(const std::wstring& dir, uint32_t since) {
    bool pane;
    ListPane* pp = selPane(dir, pane);
    if (!pane && (!A.cur || A.loading)) return L"";
    PaneScope ps(pp);
    if (!A.cur || !samePath(dir, A.cur->path)) return L"";
    // Per Destinazione il cursore mai mosso e la voce selezionata (anche su un'altra riga) l'utente non li ha scelti, e
    // cursorToView li sposta, li toglie e li rimette da sé: di suo ci sono solo il filtro per nome, ciò che ha eliminato
    // qui (la selezione passata alla voce dopo, con Canc, è sua) e i gesti che cambiano la selezione lasciando fermo il
    // cursore (TabList::selGestures). Quante voci sono selezionate quindi non conta. Con un filtro di colonna o un
    // gruppo chiuso, e negli altri ordini, vale l'impronta intera
    const bool untouched = !cursorHeld(A) && cursorUntouched() && !A.colFilter.any() && A.groupClosed.empty();
    const std::wstring id = selListId(pane);
    if (!untouched) return id + selPrint(false);
    const auto d = A.deletes.find(selDirKey(pane));
    const bool deleted = d != A.deletes.end() && d->second > since;
    return id + L"nato|" + std::to_wstring(A.selGestures) + (deleted ? L"|eliminato|" : L"||") + A.filter;
}

// Stessa lista e stessa scheda, il resto del segno a parte: l'utente lì ha cambiato solo cursore o
// selezione, e la copia non prende il cursore ma, se è nascosta, dice ancora dov'è
static bool selMarkSameList(const std::wstring& a, const std::wstring& b) {
    size_t n = a.find(L'|', 2);
    return n != std::wstring::npos && b.size() > n && a.compare(0, n + 1, b, 0, n + 1) == 0;
}

// Rilascio di file veri: copia o sposta con l'esito di ogni elemento. pane: il riquadro del rilascio
// (dropToShell, che chiama da dentro il suo PaneOn)
static bool fileTransfer(bool move, const std::vector<std::wstring>& src, const std::wstring& dest, const std::wstring& destName, bool notify, uint32_t pane) {
    if (!oleReady()) return false;
    auto j = std::make_unique<FileJob>();
    j->pane = pane;
    j->kind = move ? J_MOVE : J_COPY;
    j->src = src;
    j->dest = dest;
    j->destName = destName;
    j->notify = notify;
    j->delSince = A.delAsks;
    if (!move) j->selMark = selMark(dest, j->delSince);
    return fileJobStart(j);
}

// Copia → e Copia ← del confronto (compare.cpp, DESIGN §10): items in dir, la cartella dell'altro riquadro
// (destName: il suo nome per l'avviso, destPane il suo riquadro, che alla fine si rilegge se l'osservatore non
// basta); same: le voci già uguali che chi chiama non ha portato; pane: il riquadro che l'ha chiesto, dove va
// l'avviso. Non partito: false
// Una copia del confronto alla volta per finestra (il tasto tenuto premuto la ripeterebbe); ogni finestra ha il suo
// thread UI, quindi il contatore è suo
static thread_local int g_syncRunning = 0;
static bool syncCopyStart(std::vector<SyncItem> items, int same, int held, bool byContent, const std::wstring& dir, const std::wstring& destName,
                          uint32_t pane, uint32_t destPane) {
    if (!oleReady()) { notice(L"Impossibile copiare in " + destName, false); return false; }
    auto j = std::make_unique<FileJob>();
    j->pane = pane;
    j->destPane = destPane;
    j->kind = J_SYNC;
    j->sync = std::move(items);
    j->syncSame = same;
    j->syncHeld = held;
    j->syncByContent = byContent;
    j->dest = dir;
    j->destName = destName;
    if (!fileJobStart(j)) return false;
    g_syncRunning++;
    return true;
}

// Ctrl+V, Incolla: i file degli appunti nella cartella aperta, o in dest ("Incolla" su una cartella
// nel menu completo; l'avviso dice dove sono finiti, perché non si vedono)
static void pasteFiles(const std::wstring& dest) {
    if (!A.cur || A.cur->isDrives || A.cur->path.empty() || zipReadOnly() || !oleReady()) return;
    if (renameRefuses(renameBlocks(dest.empty() ? A.cur->path : dest))) return; // i file finirebbero nel nome di prima
    auto j = std::make_unique<FileJob>();
    j->kind = J_PASTE;
    j->dest = dest.empty() ? A.cur->path : dest;
    j->destName = tabTitleFor(j->dest);
    j->delSince = A.delAsks;
    j->selMark = selMark(j->dest, j->delSince); // Taglia o Copia si sa solo sul thread: serve solo a una copia
    fileJobStart(j);
}

// Canc, "Sposta nel Cestino" del menu: nel Cestino. Shift+Canc (permanent) resta alla shell: è
// definitivo e lo chiede lei.
static void deleteSelected(bool permanent) {
    if (!A.cur || zipReadOnly()) return;
    if (selCount(nullptr) == 0 && !cursorActs()) return;
    if (A.cur->isDrives || permanent || !oleReady()) { shellVerb("delete", permanent); return; } // lo chiede anche lui
    if (renameRefuses(renameBlocksHere(true))) return;
    std::vector<std::wstring> src;
    for (uint32_t ei : selectedEntries()) src.push_back(joinPath(A.cur->path, A.cur->name(A.cur->e[ei])));
    recyclePaths(std::move(src));
}

// Questi percorsi nel Cestino (anche "Elimina" del menu completo della shell, col suo thread)
static void recyclePaths(std::vector<std::wstring> src) {
    if (src.empty() || !oleReady()) return;
    auto j = std::make_unique<FileJob>();
    j->kind = J_RECYCLE;
    j->del = delAsk(parentPath(src[0])); // si conta se avviene (onFileJob)
    j->src = std::move(src);
    fileJobStart(j);
}

// Ctrl+Z (redo = false), Ctrl+Y · Ctrl+Shift+Z (redo = true)
static void undoRun(bool redo) {
    if (UH.busy) { notice(redo ? L"Ripetizione in corso" : L"Annullamento in corso", true); return; }
    if (UH.running) {
        notice(redo ? L"Operazione sui file in corso: si potrà ripetere quando finisce"
                    : L"Operazione sui file in corso: si potrà annullare quando finisce", true);
        return;
    }
    std::vector<UndoOp>& st = redo ? UH.redo : UH.undo;
    if (st.empty()) { notice(redo ? L"Niente da ripetere" : L"Niente da annullare", true); return; }
    if (!oleReady()) return;
    auto j = std::make_unique<FileJob>();
    j->kind = J_INVERT;
    j->redo = redo;
    j->pushMark = UH.pushes;
    j->op = std::move(st.back());
    st.pop_back();
    for (const UndoItem& it : j->op.items)
        if (it.kind == IK_MOVED && samePath(parentPath(it.a), parentPath(it.b))) UH.renaming.push_back(it.b);
    if (!fileJobStart(j)) { UH.renaming.clear(); st.push_back(std::move(j->op)); }
}

// p, o una cartella sopra, la sta rinominando un Annulla o un Ripeti
static bool undoRenames(const std::wstring& p) {
    for (const std::wstring& r : UH.renaming)
        if (pathIsOrInside(p, r)) return true;
    return false;
}

// --- avvisi --------------------------------------------------------------------------------
// La shell dice che l'utente ha annullato: lo sa già, niente avviso
static bool hrCancelled(HRESULT hr) { return hr == HRESULT_FROM_WIN32(ERROR_CANCELLED) || hr == E_ABORT; }

// Esito di un rilascio o di un incolla in un'altra cartella: solo quello che è arrivato davvero
static void transferNotice(DWORD fx, bool ok, bool cancelled, bool notify, int done, size_t asked, const std::wstring& name) {
    wchar_t b[300];
    b[0] = 0;
    const wchar_t* what = fx == DROPEFFECT_MOVE ? L"spostare" : fx == DROPEFFECT_COPY ? L"copiare" : L"collegare";
    if (!ok) {
        if (!cancelled) _snwprintf(b, 299, L"Impossibile %s in %s", what, name.c_str()); // annullato: l'utente lo sa già
    } else if (notify && done > 0) {
        int fi = fx == DROPEFFECT_MOVE ? 0 : fx == DROPEFFECT_COPY ? 1 : 2;
        static const wchar_t* one[3]  = { L"Spostato in %s", L"Copiato in %s", L"Collegamento creato in %s" };
        static const wchar_t* oneOf[3] = { L"1 elemento spostato in %s", L"1 elemento copiato in %s", L"1 collegamento creato in %s" };
        static const wchar_t* many[3] = { L"%d elementi spostati in %s", L"%d elementi copiati in %s", L"%d collegamenti creati in %s" };
        if (done > 1) _snwprintf(b, 299, many[fi], done, name.c_str());
        else _snwprintf(b, 299, asked == 1 ? one[fi] : oneOf[fi], name.c_str());
    }
    b[299] = 0;
    if (b[0]) notice(b, ok);
}

// Esito di Copia → o Copia ←: quello che è arrivato, le sostituzioni (e se non si annullano), quello che è
// già uguale e quello che non si è potuto fare. Niente se l'utente ha annullato nella shell e non c'è altro
static void syncNotice(const FileJob* j) {
    std::wstring t;
    if (j->done > 0) {
        t = (j->done == 1 ? std::wstring(L"1 elemento copiato in ") : std::to_wstring(j->done) + L" elementi copiati in ") + j->destName;
        if (j->replaced > 0) {
            t += L" (" + std::to_wstring(j->replaced) + (j->replaced == 1 ? L" sostituito" : L" sostituiti");
            if (j->binless > 0) t += L", " + std::to_wstring(j->binless) + L" senza Cestino: non si annulla";
            t += L")";
        }
    }
    if (j->syncSame > 0) {
        std::wstring same = std::to_wstring(j->syncSame) + (j->syncSame == 1 ? L" già uguale" : L" già uguali");
        t += t.empty() ? L"Niente da copiare: " + same : L"; " + same;
    }
    if (j->syncHeld > 0) { // cartelle comuni e righe non verificate: senza dirlo sembrerebbero copiate
        std::wstring held = std::to_wstring(j->syncHeld) + (j->syncHeld == 1 ? L" saltata" : L" saltate");
        t += t.empty() ? L"Niente da copiare: " + held : L"; " + held;
    }
    if (j->syncKept > 0) { // la vecchia è rimasta: senza dirlo, con altro copiato, non si saprebbe
        std::wstring kept = std::to_wstring(j->syncKept) + (j->syncKept == 1 ? L" non sostituito" : L" non sostituiti");
        t += t.empty() ? kept : L"; " + kept;
    }
    if (!j->fails.empty()) {
        t += (t.empty() ? L"" : L"; ") + j->fails[0];
        if (j->fails.size() > 1) t += L" (e altri " + std::to_wstring(j->fails.size() - 1) + L")";
    }
    if (t.empty()) {
        if (!j->aborted && !hrCancelled(j->hr) && j->done == 0 && j->asked > 0) t = j->destName.empty() ? L"Nessun elemento copiato" : L"Nessun elemento copiato in " + j->destName;
        else return;
    }
    notice(t, j->fails.empty()); // anche una copia riuscita in parte è un errore: ciò che non si è potuto fare lo dice
}

// Le sostituzioni di un'operazione: coppie "la vecchia nel Cestino, la nuova allo stesso percorso" (runSync, e
// il loro risultato dopo un annullamento). Per l'avviso, che non le conta due volte
static int swapCount(const UndoOp& op) {
    std::unordered_set<std::wstring> binned;
    for (const UndoItem& it : op.items) if (it.kind == IK_RECYCLED) binned.insert(pathKey(it.a));
    int n = 0;
    for (const UndoItem& it : op.items)
        if ((it.kind == IK_RESTORED || it.kind == IK_CREATED) && binned.count(pathKey(it.b))) n++;
    return n;
}

// Esito di un annullamento o di una ripetizione: cosa è stato fatto, dove, e cosa no
static void invertNotice(const FileJob* j) {
    static const bool fem[UW_COUNT] = { false, true, true, true, true, false, true };
    int w = j->op.what;
    std::wstring head = std::wstring(j->redo ? (fem[w] ? L"Ripetuta " : L"Ripetuto ") : (fem[w] ? L"Annullata " : L"Annullato ")) + kUndoNoun[w];
    std::wstring why;
    if (!j->fails.empty()) {
        why = j->fails[0];
        if (j->fails.size() > 1) why += L" (e altri " + std::to_wstring(j->fails.size() - 1) + L")";
        if (!j->left.items.empty()) why += L"; si può riprovare";
    }
    if (j->done == 0) {
        std::wstring t = fileJobFailText(j); // lo stesso di un annullamento che non parte
        notice(why.empty() ? t : t + L": " + why, false);
        return;
    }
    if (j->done < j->asked) {
        notice(head + L" solo in parte (" + std::to_wstring(j->done) + L" su " + std::to_wstring(j->asked) + L")" +
               (why.empty() ? L"" : L": " + why), false);
        return;
    }
    // Tutto fatto. Dove sono finiti gli elementi: il primo basta (vengono da una cartella sola)
    const UndoItem* first = j->op.items.empty() ? nullptr : &j->op.items[0];
    bool gone = first && (first->kind == IK_RMDIR || first->kind == IK_RECYCLED); // a: dov'era
    std::wstring name = first ? std::wstring(leafOf(gone ? first->a : first->b)) : L"";
    std::wstring where = first ? tabTitleFor(parentPath(gone ? first->a : first->b)) : L""; // dov'è, o dov'era
    // Una copia del confronto che aveva sostituito dei file: la versione di prima è tornata (annullando) o
    // quella nuova (ripetendo). Le sostituzioni valgono una voce, non due; il resto dell'operazione le segue
    if (int sw = w == UW_COPY ? swapCount(j->op) : 0) {
        int others = j->done - 2 * sw; // le voci senza sostituzione (la copia di una "solo qui")
        std::wstring nm;
        for (const UndoItem& it : j->op.items) if (it.kind == IK_RESTORED) { nm = leafOf(it.b); break; }
        std::wstring t = head;
        if (sw == 1 && others <= 0) t += L" di " + nm + L" in " + where + (j->redo ? L": versione nuova rimessa" : L": versione di prima rimessa");
        else { // corto: nella barra di un riquadro stretto il resto si taglia
            std::wstring s = std::to_wstring(sw) + (j->redo ? (sw == 1 ? L" sostituito" : L" sostituiti") : (sw == 1 ? L" ripristinato" : L" ripristinati"));
            std::wstring o = others > 0 ? std::to_wstring(others) + (j->redo ? (others == 1 ? L" copiato, " : L" copiati, ") : (others == 1 ? L" tolto, " : L" tolti, ")) : std::wstring();
            t += L" in " + where + L": " + o + s;
        }
        notice(t, true);
        return;
    }
    int n = j->done;
    bool inBin = n == (int)j->op.items.size(); // senza Cestino (rete) l'eliminazione è definitiva
    for (const UndoItem& it : j->op.items) if (it.kind != IK_RECYCLED) inBin = false;
    std::wstring nEl = std::to_wstring(n) + L" elementi";
    // Una parte nel Cestino e il resto eliminato per sempre (più grande del Cestino, dopo la
    // conferma della shell): le voci sono solo quelle nel Cestino, e "di nuovo in" sarebbe falso
    int binned = 0;
    for (const UndoItem& it : j->op.items) if (it.kind == IK_RECYCLED) binned++;
    std::wstring mixed = binned && n > (int)j->op.items.size() ? L" eliminati, " + std::to_wstring(binned) + L" nel Cestino" : L"";
    std::wstring t;
    switch (w) {
    case UW_MOVE:
    case UW_DELETE:
    case UW_COPY:
        if (inBin) t = n == 1 ? head + L" di " + name + L": nel Cestino" : head + L": " + nEl + L" nel Cestino";
        else if (!mixed.empty()) t = head + L": " + nEl + mixed;
        else if (!first) t = n == 1 ? head + L": elemento eliminato" : head + L": " + nEl + L" eliminati";
        else t = n == 1 ? head + L" di " + name + L": di nuovo in " + where : head + L": " + nEl + L" di nuovo in " + where;
        break;
    case UW_RENAME:
        t = head + L": di nuovo " + name;
        break;
    case UW_MKDIR:
    case UW_MKFILE: {
        // Annullata o ripetuta, la creazione dice anche in quale cartella: può essere un'altra.
        // Senza voce (first nullo) la shell l'ha eliminata per sempre, dopo la sua conferma: senza
        // Cestino (rete), una cartella non più vuota
        if (!first) { t = head + (w == UW_MKDIR ? L": cartella eliminata definitivamente" : L": file eliminato definitivamente"); break; }
        t = head + L" di " + name + L" in " + where;
        if (first->kind == IK_RECYCLED) t += w == UW_MKDIR ? L": nel Cestino perché non era vuota" : L": nel Cestino";
        break;
    }
    case UW_LINK:
        if (inBin) t = n == 1 ? head + L" " + name + L": nel Cestino" : head + L": " + std::to_wstring(n) + L" collegamenti nel Cestino";
        else if (!mixed.empty()) t = head + L": " + std::to_wstring(n) + L" collegamenti" + mixed;
        else t = n == 1 ? head + L" " + name + L": di nuovo in " + where : head + L": " + std::to_wstring(n) + L" collegamenti di nuovo in " + where;
        break;
    }
    notice(t, true);
}

// --- chiusura con operazioni in corso --------------------------------------------------------
// closeBlocked: qualcosa che impedisce di uscire adesso (operazioni sui file, menu della shell, scambio dell'exe).
// Non è una domanda pura: se l'unico ostacolo è lo scambio e una compagna resta, PRENOTA l'uscita (winsLeaveClaim) e
// risponde false. Chi riceve false deve distruggere la finestra subito (A.leaving finisce in WM_DESTROY, winsLeft)
static bool closeBlocked() {
    return UH.running || UH.busy || shellMenuBusy() || // anche un comando della shell dal suo menu
           (updSwapRunning() && !winsLeaveClaim()); // per ultima: la prenotazione si fa solo se non c'è altro che trattiene, e la chiusura segue
}

// Uscire ucciderebbe i thread a metà di PerformOperations: copie parziali, e l'operazione non
// arriverebbe nella cronologia. La finestra sparisce subito (l'utente ha chiesto di chiudere) e
// il processo esce quando l'ultima operazione è finita. La finestra di avanzamento di Windows
// resta visibile: un proprietario nascosto (non ridotto a icona) non nasconde le sue finestre.
//
// Lo stesso per lo scambio dell'exe di un aggiornamento col consenso di Windows (core/update.cpp, updSwapRunning):
// uscire a metà lascerebbe l'exe rinominato e il nuovo non arrivato, un programma che non parte più. Chi chiude
// l'ultima finestra aspetta anche quello, e il consenso può restare aperto a lungo come la finestra di avanzamento
// della shell (DESIGN §7, «Versione e aggiornamento»). Solo l'ultima: con altre finestre il processo resta, e questa
// si chiude. Lo stato dello scambio è del processo: con --new-window un altro processo non lo sa (uscire non rompe
// l'exe, che quello scambia da sé, ma il suo scambio non lo aspetta chi chiude la finestra di qui).
static bool closeDeferred() {
    if (!closeBlocked()) return false;
    if (!A.closePending) winHidden(true); // per schede.txt la sessione finisce con l'ultima finestra che si vedeva
    A.closePending = true;
    // Chiusa dall'utente: la rilettura dei file di una Copia → o ← in corso (runSync) e il lavoro del confronto
    // (cmpDeepRun) smettono, nessuno aspetta l'esito. Il DestroyWindow arriva solo a lavoro finito (closeIfIdle), troppo
    // tardi per fermarli
    if (WIN_LIVE) InterlockedExchange(&WIN_LIVE->gone, 1);
    ShowWindow(A.hwnd, SW_HIDE);
    fdRelease(); // nascosta: i dialoghi tornano alle altre finestre di [z]f
    return true;
}

// Dopo ogni operazione finita: se la finestra aspettava di chiudersi ed è l'ultima, si chiude. Fuori da
// ogni PaneOn (lo chiamano i gestori degli esiti, in input.cpp, e onShellMenu): la chiusura salva schede.txt, che deve
// vedere attivo il riquadro attivo vero
static void closeIfIdle() {
    if (A.closePending && !closeBlocked()) DestroyWindow(A.hwnd);
}

// Lo scambio dell'exe di un aggiornamento è finito, riuscito o no (core/update.cpp, updSwapEnded: un messaggio per
// finestra): una finestra chiusa che aspettava per uscire richiude. Dopo un riavvio riuscito il motore manda
// WM_CLOSE a tutte (updRestartAll) e poi questo richiamo: closeIfIdle guarda solo le finestre in attesa
// (A.closePending), e anche una in attesa col riavvio già chiesto (UI.restartOnExit, caso raro: un riavvio chiesto da
// un altro processo mentre questo aspetta il suo scambio) deve richiudersi come le altre, altrimenti resterebbe
// nascosta per sempre
static void appUpdateSwapEnded() {
    closeIfIdle();
}

// Un'operazione finita (Nuova cartella, Annulla, copia "nome (2)") ha appena chiesto la sua
// voce attesa alla lista. Se la lettura che la lista ha già la contiene (la rilettura dell'osservatore
// è arrivata prima dell'esito) vale subito; se no la porta quella rilettura, già partita o in arrivo:
// chiederne un'altra da qui leggeva la cartella due volte. Vale solo il nome scritto uguale: la
// lettura può essere quella di prima, e in una cartella che distingue le maiuscole l'altro nome è un
// altro file. true: serve una rilettura chiesta da qui, dove l'osservatore non c'è o non basta (rete,
// osservatore perso). In locale si conta sulla notifica dell'osservatore, come Incolla: su un'unità
// che non avvisa la voce arriva con F5
static bool listSelectNow() {
    // Si sta aprendo una cartella: A.cur è la lettura che sta per andarsene. La voce resta in attesa
    // (una rilettura qui non partirebbe); se arriva la stessa cartella la applica onListing (keepAfter),
    // se non si apre la porta la rilettura di quella in cui si resta (refreshAgain, anche in rete o
    // senza osservatore, dove la notifica non arriva). Anche changeLast, come una notifica: se arriva
    // la stessa cartella onListing la rilegge (late), perché la lettura può essere partita prima
    // dell'operazione
    if (A.loading) { A.refreshAgain = true; A.changeLast = nowMs(); return false; }
    if (selectAfterApply(A.selectAfterRefresh, A.renameAfterRefresh, A.selectAfterNote, A.selectAfterQuiet, true))
        A.dirty = true;
    return !A.watching || slowPath(A.cur->path);
}
// L'anteprima mostra la cartella path e continua a mostrarla: l'esito di un lavoro lì si vede, e
// "N elementi copiati in …" non serve (DESIGN §7, "Avvisi")
static bool pvShowsStill(const std::wstring& path) { return previewPaneFor(path) && !pvLeaving(); }

// Lo stesso per l'anteprima pp (PV.selectAfter)
static bool pvSelectNow(ListPane* pp) {
    // La lista dell'anteprima sta per sparire: cursore o rinomina ci comparirebbero per un istante
    // (previewRefresh qui non rileggerebbe; pvPaneSet dimentica la voce)
    if (pvLeaving()) return false;
    bool found;
    {
        PaneScope ps(pp);
        found = selectAfterApply(PV.selectAfter, PV.renameAfter, PV.selectNote, PV.selectQuiet, true);
    }
    if (found) A.dirty = true;
    return !previewWatching() || !samePath(PV.watch.path, pp->cur->path);
}

// Fine di un lavoro (WM_APP_FILEOP)
static void onFileJob(FileJob* j) {
    // Annulla o Ripeti di una rinomina: il nome tornato vale subito, come dopo la rinomina
    bool renamed = false; // renameApply ha già chiesto le riletture che servono: non se ne chiede un'altra
    if (j->kind == J_INVERT)
        for (const UndoItem& it : j->op.items)
            if (it.kind == IK_MOVED && samePath(parentPath(it.a), parentPath(it.b))) {
                renameApply(it.a, it.b, true);
                renamed = true;
            }
    // L'esito è del riquadro che ha chiesto il lavoro, anche se intanto si è passati a un altro (DESIGN
    // §7, "Avvisi dei riquadri"); se è stato chiuso resta il riquadro attivo
    PaneOn on(paneIndex(j->pane));
    A.changeAt = nowMs();
    if (j->kind == J_RECYCLE && j->done) delDone(j->del); // annullata o non riuscita non conta
    // Le dimensioni delle cartelle toccate (e di quelle che le contengono) vanno ricontate. Con
    // migliaia di voci, una per una costava 76 ms sul thread UI (20.000 file spostati): si dimentica
    // tutto, e i totali si rifanno in background
    if (j->src.size() + 2 * j->op.items.size() > 256) {
        dirSizeForgetAll();
    } else {
        for (const std::wstring& s : j->src) dirSizeForget(s);
        dirSizeForget(j->dest);
        for (const UndoItem& it : j->op.items) { dirSizeForget(it.a); dirSizeForget(it.b); }
    }
    // Nell'anteprima di una cartella in rete non c'è l'osservatore: si rilegge qui (in locale lo fa
    // lui, e rileggere anche qui la leggerebbe due volte). Le stesse cartelle che previewWatch salta
    ListPane* pp = previewPaneFor(j->dest);
    if (!pp && !j->src.empty()) pp = previewPaneFor(parentPath(j->src[0]));
    // Annulla e ripeti non hanno src né dest: valgono le cartelle dei loro elementi, e il cursore va
    // sull'elemento tornato, come nella lista: subito se la rilettura dell'osservatore l'ha già
    // portato, se no con la prossima (il ritorno dell'elemento è un cambiamento che l'osservatore vede)
    bool pvSelect = false;
    if (j->kind == J_INVERT && pvPane()) {
        for (const UndoItem& it : j->op.items) {
            if (it.kind == IK_RECYCLED || it.kind == IK_RMDIR || it.b.empty() || !previewPaneFor(parentPath(it.b))) continue;
            PV.selectAfter = leafOf(it.b);
            PV.selectNote.clear();
            PV.renameAfter = false; // la rinomina di una Nuova cartella in attesa non va all'elemento tornato
            pp = pvPane();
            pvSelect = true;
            break;
        }
        for (size_t i = 0; !pp && i < j->op.items.size(); i++) {
            const UndoItem& it = j->op.items[i];
            if (!it.b.empty()) pp = previewPaneFor(parentPath(it.b));
            if (!pp && !it.a.empty()) pp = previewPaneFor(parentPath(it.a));
        }
    }
    // Una copia nella cartella dell'originale ha un nome nuovo ("nome (2)") che l'utente non ha
    // scelto: il cursore ci va, come dopo Nuova cartella, ma solo se intanto lì non ha cambiato
    // cursore o selezione (DESIGN §7, "Avvisi": l'esito di un lavoro non porta via). Se un filtro o
    // un gruppo chiuso la nasconde lo dice un avviso (listReload), anche se il cursore non ci va
    // perché intanto, nella stessa lista, si è cambiata selezione (un filtro scritto durante la
    // copia, un gruppo chiuso): così si sa sempre dov'è. Una Nuova cartella che aspetta
    // ancora la sua rilettura per la rinomina resta sua: la copia non le prende cursore e rinomina.
    // In locale, come per Annulla, la rilettura dell'osservatore può essere arrivata prima di
    // selectAfter: allora la voce vale subito (listSelectNow, pvSelectNow), senza rileggere
    if (j->named) { A.copyNamesMs = j->namesMs; A.copyNamesN = j->named; } // anche se annullata: il tempo è speso
    if (!j->copyHere.empty()) {
        std::wstring dir = parentPath(j->copyHere);
        ListPane* cp = previewPaneFor(dir);
        bool renamePending = cp ? PV.renameAfter : A.renameAfterRefresh;
        std::wstring markNow = renamePending || j->selMark.empty() ? L"" : selMark(dir, j->delSince);
        bool same = !markNow.empty() && markNow == j->selMark;
        if (same || (!markNow.empty() && selMarkSameList(markNow, j->selMark))) {
            std::wstring leaf = leafOf(j->copyHere);
            std::wstring note = j->copiesHere > 1 ? L"Copie create, la prima è " + leaf : L"Copia creata: " + leaf;
            if (cp) {
                PV.selectAfter = leaf;
                PV.selectNote = note;
                PV.selectQuiet = !same;
                pp = cp;
                pvSelect = true; // una rilettura sola qui sotto, anche in rete
            } else {
                A.selectAfterRefresh = leaf;
                A.selectAfterNote = note;
                A.selectAfterQuiet = !same;
                if (listSelectNow()) requestRefresh();
            }
        }
    }
    if (pp && ((pvSelect && pvSelectNow(pp)) || slowPath(pp->cur->path)) && !(renamed && PV.refreshGen == PV.gen))
        previewRefresh();
    if (j->kind == J_INVERT) {
        UH.busy = false;
        UH.renaming.clear();
        A.undoMs = j->ms;
        invertNotice(j);
        // Un percorso di rete di Windows tornato dal Cestino (o rimandato con Ripeti): la barra
        // laterale lo mostra (o lo toglie) subito, non al prossimo ritorno su [z]f
        if (std::wstring np = netPlacesDir(); !np.empty())
            for (const UndoItem& it : j->op.items)
                if ((!it.a.empty() && insidePath(it.a, np)) || (!it.b.empty() && insidePath(it.b, np))) { sideLoad(); break; }
        // Il cursore sull'elemento tornato nella cartella aperta
        for (const UndoItem& it : j->op.items) {
            if (it.kind == IK_RECYCLED || it.kind == IK_RMDIR || !A.cur || !samePath(parentPath(it.b), A.cur->path)) continue;
            A.selectAfterRefresh = leafOf(it.b);
            A.selectAfterNote.clear();
            A.renameAfterRefresh = false; // la rinomina di una Nuova cartella in attesa non va all'elemento tornato
            if (listSelectNow() && !(renamed && A.refreshInFlight)) requestRefresh();
            break;
        }
        // Un annullamento va tra i Ripeti solo se nel frattempo non è stata fatta un'operazione
        // nuova: quella ha già svuotato i Ripeti, e questo verrebbe ripetuto sopra di lei. Le
        // operazioni nuove non aspettano l'annullamento: niente da far aspettare all'utente.
        if (!j->op.items.empty() && (j->redo || UH.pushes == j->pushMark)) {
            std::vector<UndoOp>& st = j->redo ? UH.undo : UH.redo;
            st.push_back(std::move(j->op));
            undoTrim(st);
        }
        if (!j->left.items.empty()) { // da riprovare: torna in cima alla pila da cui veniva
            std::vector<UndoOp>& st = j->redo ? UH.redo : UH.undo;
            st.push_back(std::move(j->left));
        }
        undoSave();
    } else {
        UH.running--;
        A.fileOpMs = j->ms;
        if (j->kind == J_SYNC) {
            g_syncRunning--;
            if (j->syncMs[1] > 0) { // F12 tiene l'ultima copia vera: una Copia → senza niente da copiare (tutto uguale) non la cancella
                for (int k = 0; k < 4; k++) A.syncMs[k] = j->syncMs[k];
                A.syncReplaced = j->replaced;
            }
            syncNotice(j);
            // Il riquadro di fronte si riempie da sé con l'osservatore (in locale); dove non c'è (rete) o la
            // cartella mancava e l'ha creata la copia, si rilegge qui, e il confronto si rifà all'arrivo
            if (int kd = paneIndex(j->destPane); kd >= 0 && (j->done > 0 || j->made)) {
                PaneOn d(kd);
                if (A.cur && !A.cur->isDrives && !g_inPane && (A.cur->missing || !A.watching || slowPath(A.cur->path))) requestRefresh();
            }
        } else if (j->kind != J_RECYCLE) {
            DWORD fx = (j->kind == J_MOVE || (j->kind == J_PASTE && j->move)) ? DROPEFFECT_MOVE : DROPEFFECT_COPY;
            bool ok = j->done > 0 || (SUCCEEDED(j->hr) && j->asked > 0);
            // La destinazione non si vede (un rilascio altrove, o nel frattempo si è cambiata cartella).
            // Non se la mostra l'anteprima (un incolla o un rilascio lì): l'esito si vede, e l'avviso
            // della copia nascosta dal filtro (pvSelectNow, qui sopra) resta
            bool notify = (j->notify || (A.cur && !samePath(j->dest, A.cur->path))) && !pvShowsStill(j->dest) && !paneShowsFolder(j->dest);
            if (j->shell) transferNotice(fx, j->shellOk, hrCancelled(j->hr), notify, -1, 0, j->destName);
            else if (j->asked > 0) transferNotice(fx, ok, j->aborted, notify, j->done, (size_t)j->asked, j->destName);
        } else if (std::wstring np = netPlacesDir(); j->done > 0 && j->src.size() == 1 && !np.empty() && insidePath(j->src[0], np)) {
            // Un percorso di rete di Windows (dal menu della barra laterale): la sua voce sparisce
            // alla rilettura, e non c'è una lista aperta che mostri dov'è andato. Senza Cestino la
            // shell l'ha eliminato per sempre, dopo la sua conferma: niente da annullare, e l'avviso
            // lo dice (scelta di Zyruel, DESIGN §7)
            notice(j->op.items.empty() ? L"Percorso di rete eliminato definitivamente" : L"Percorso di rete nel Cestino", true);
            sideLoad();
        }
        undoPush(std::move(j->op));
    }
#ifdef ZF_DEV
    if (j->devNo) notice(kDevRefused, false); // al posto dell'esito: è il perché
#endif
    delete j;
    A.dirty = true;
}

// --- rinomina, nuova cartella, nuovo file: chiamate dirette, l'esito è certo ----------------
// merge: la rinomina partita da sola dopo una creazione, che con lei diventa una voce sola (undoPush)
struct FsJob {
    HWND hwnd; int op; std::wstring a, b, name; bool merge = false; uint64_t size = 0, mtime = 0; uint32_t pane = 0; /* il riquadro che l'ha chiesto */
#ifdef ZF_DEV
    bool devNo = false; // la build di prova ha rifiutato (devguard.cpp)
#endif
};
ZF_WORK(WM_APP_FSDONE, FsJob) // wParam: l'errore di Windows, 0 se riuscito

// "Nuovo file (2).txt" → "Nuovo file", ".txt" (l'estensione solo per i file)
static void newNameSplit(const std::wstring& name, bool dir, std::wstring& base, std::wstring& ext) {
    size_t d = dir ? std::wstring::npos : name.find_last_of(L'.');
    base = d == std::wstring::npos || d == 0 ? name : name.substr(0, d);
    ext = base.size() == name.size() ? L"" : name.substr(base.size());
    size_t o = base.rfind(L" (");
    if (o != std::wstring::npos && base.back() == L')' && o + 3 < base.size() &&
        base.find_first_not_of(L"0123456789", o + 2) == base.size() - 1)
        base.resize(o);
}

static void fsRun(std::unique_ptr<FsJob> own) {
    FsJob* j = own.get();
    double t0 = nowMs();
    DWORD err;
    if (j->op == FS_RENAME) {
#ifdef ZF_DEV
        if (!devAllowed(j->a) || !devAllowed(j->b)) err = ERROR_ACCESS_DENIED;
        else
#endif
        err = MoveFileExW(longPath(j->a).c_str(), longPath(j->b).c_str(), 0) ? 0 : GetLastError();
    } else {
        // Il nome libero è stato scelto sulla lettura che la lista aveva: due comandi di fila prima
        // della rilettura scelgono lo stesso, e il secondo prende il numero dopo
        bool dir = j->op == FS_MKDIR;
        std::wstring base, ext;
        newNameSplit(j->name, dir, base, ext);
        std::wstring dirPath = parentPath(j->a);
        err = newEmpty(j->a, dir, j->size, j->mtime);
        for (int k = 2; (err == ERROR_ALREADY_EXISTS || err == ERROR_FILE_EXISTS) && k < NEW_NAME_TRIES; k++) {
            j->name = base + L" (" + std::to_wstring(k) + L")" + ext;
            j->a = joinPath(dirPath, j->name.c_str());
            err = newEmpty(j->a, dir, j->size, j->mtime);
        }
    }
    double ms = nowMs() - t0;
#ifdef ZF_DEV
    j->devNo = t_devRefused;
#endif
    if (ms > ui::LOG_FS) hitchLog(j->op == FS_RENAME ? "rinomina lenta" : j->op == FS_MKDIR ? "cartella nuova lenta" : "file nuovo lento", err, ms);
    workPost<WM_APP_FSDONE>(j->hwnd, own.release(), err);
}

// L'avviso di un'operazione non riuscita o non partita: cosa e dove (DESIGN §7, "Avvisi"), perché intanto
// si può essere passati a un'altra cartella
static std::wstring fsFailText(const FsJob* j) {
    return j->op == FS_RENAME ? L"Impossibile rinominare " + std::wstring(leafOf(j->a)) + L" in " + j->name + L", in " + tabTitleFor(parentPath(j->a))
                              : (j->op == FS_MKFILE ? L"Impossibile creare il file " : L"Impossibile creare la cartella ") + j->name +
                                    L" in " + tabTitleFor(parentPath(j->a));
}

static void fsStart(int op, const std::wstring& a, const std::wstring& b, const std::wstring& name, bool merge) {
    std::unique_ptr<FsJob> j(new FsJob{ A.hwnd, op, a, b, name, merge });
    j->pane = paneActiveId();
    const std::wstring failText = fsFailText(j.get()); // prima di workStart: dopo, GetLastError deve restare quello
    if (!workStart<fsRun>(j)) { workStartFailed(failText.c_str()); return; }
    UH.running++;
    if (op == FS_RENAME) renameStarted(a, b);
}

// A rinomina riuscita il nome nuovo vale subito (DESIGN §8): ogni lista, scheda e anteprima della finestra che
// mostra la voce, o una cartella dentro di lei, lo prende senza aspettare la rilettura. Una lettura partita prima può
// avere il nome di prima: si scarta e se ne chiede un'altra. ok falso (rinomina non riuscita): ripartono solo le
// letture che aspettavano questa cartella (tabActivate)
static void renameApply(const std::wstring& from, const std::wstring& to, bool ok) {
    const std::wstring dir = parentPath(from), oldName = leafOf(from), newName = leafOf(to);
    // In una cartella che distingue le maiuscole «A» accanto ad «a» è un'altra: con un omonimo in vista si cambia
    // solo il percorso scritto uguale
    bool twin = false;
    std::wstring low = oldName;
    CharLowerBuffW(low.data(), (DWORD)low.size());
    auto findTwin = [&](const Listing* l) {
        if (!l || !samePath(l->path, dir)) return;
        for (size_t i = 0; i < l->e.size() && !twin; i++)
            twin = low == l->lowerName(l->e[i]) && oldName != l->name(l->e[i]) && newName != l->name(l->e[i]);
    };
    for (int k = 0; ok && k < (int)A.panes.size(); k++) {
        PaneOn on(k);
        findTwin(A.cur);
        for (const TabState& t : A.tabs) findTwin(t.cur);
        if (const ListPane* p = pvPane()) findTwin(p->cur);
    }
    auto under = [&](const std::wstring& p) { return pathIsOrInside(p, from) && (!twin || !p.compare(0, from.size(), from)); };
    auto rebase = [&](std::wstring& p) { p = to + p.substr(from.size()); };
    // La casella del nome aperta sulla voce (ci arrivano Annulla e Ripeti: una rinomina nuova la chiude). La voce
    // resta com'è e la chiude la rilettura, col suo avviso: rinominata sotto la casella, confermare il testo di
    // prima disferebbe l'annullamento
    auto boxed = [&](const Listing* l, bool renaming, int entry, TextField& f) {
        if (!renaming || entry < 0 || entry >= (int)l->e.size() || oldName != l->name(l->e[(size_t)entry])) return false;
        // Cambiate solo le maiuscole la rilettura ritrova la voce e la casella resta: il testo non toccato è il nuovo,
        // lungo uguale, e la selezione resta dov'è (il nome senza estensione)
        if (f.text == oldName && sameNoCase(oldName, newName)) f.text = newName;
        return true;
    };
    // La lista della cartella prende la voce nuova, una dentro di lei il percorso nuovo
    auto moveList = [&](Listing* l) {
        if (!l) return false;
        if (samePath(l->path, dir)) return listingRename(l, oldName.c_str(), newName.c_str());
        if (!under(l->path)) return false;
        const size_t before = l->path.size();
        rebase(l->path);
        if (l->zipLen) l->zipLen = (uint32_t)(l->zipLen + l->path.size() - before);
        return true;
    };
    for (int k = 0; k < (int)A.panes.size(); k++) {
        PaneOn on(k);
        // La lettura dell'anteprima partita prima della rinomina: lo si guarda qui, perché sotto ne può partire una
        // nuova, che non va chiesta due volte
        const uint64_t pvGenWas = PV.gen;
        const bool pvOld = PV.stale || PV.refreshGen == PV.gen;
        if (ok) {
            for (TabState& t : A.tabs) { // anche ogni scheda non ancora letta
                moveList(t.cur);
                if (!t.pending) continue;
                if (under(t.pendingPath)) rebase(t.pendingPath);
                else if (samePath(t.pendingPath, dir) && t.pendingSelect == oldName) t.pendingSelect = newName;
                if (under(t.pendingMoved)) rebase(t.pendingMoved);
            }
            if (A.cur) {
                const bool here = samePath(A.cur->path, dir), inside = under(A.cur->path);
                bool reread = false, moved = here;
                // La finestra del confronto non segue una cartella di partenza rinominata: si chiude (watch.cpp), e
                // non si rilegge un percorso che non c'è più
                if (here) {
                    if (!boxed(A.cur, A.renaming, A.renameEntry, A.renameField)) moveList(A.cur);
                    // Anche se la lista aveva già il nome nuovo: senza osservatore può essere di una voce tolta da fuori
                    reread = !A.watching || slowPath(A.cur->path) || A.cur->path != dir;
                    if (A.selectAfterRefresh == oldName) A.selectAfterRefresh = newName;
                } else if (inside && (!A.cmpWin || cmpWinStays(to + A.cur->path.substr(from.size())))) {
                    moved = moveList(A.cur);
                    updateTitle();
                    if (A.watching && pathIsOrInside(A.watchPath, from)) startWatch(A.cur->path, A.cur);
                }
                if (moved && cmpHere()) { // l'esito in volo è dei nomi di prima
                    cmpGenNew();
                    reread = true;
                }
                if (moved && A.refreshInFlight) { // partita prima: il suo esito si scarta (onListing)
                    A.gen = workGen();
                    A.refreshInFlight = false;
                    reread = true;
                }
                if (reread) {
                    A.changeAt = nowMs();
                    if (A.changePending && !A.loading) watchTimerStop(); // la notifica di questa rinomina: una basta
                    requestRefresh();
                }
            }
            if (under(A.movedTo)) rebase(A.movedTo);
        }
        // Un'apertura in corso: di una cartella che ha cambiato percorso, o partita forse prima della rinomina
        // Senza badare alle maiuscole, come chi l'ha messa ad aspettare (tabActivate): under decide solo il percorso
        if (A.loading && (pathIsOrInside(A.loadPath, from) || (ok && samePath(A.loadPath, dir)))) {
            std::wstring p = A.loadPath, sel = A.pendingSelect;
            if (ok && under(p)) rebase(p);
            else if (ok && sel == oldName) sel = newName;
            if (renameInFlight(p)) { // si rinomina di nuovo: navigate lo direbbe senza un gesto
                A.loadPath = p; // la riapre quella rinomina, col nome che avrà allora
                A.pendingSelect = sel;
                A.gen = workGen(); // una lettura ancora in volo non vale più
            } else {
                if (A.loadAsk) A.askPath = p; // un file di rete da fuori: la lettura nuova lo chiede ancora
                const int side = A.pair.on ? pairSideOf(pairHereId()) : -1;
                const bool follow = side >= 0 && A.pair.following[side]; // era del collegamento, e lo resta
                if (follow) g_pairFollow++;
                navigate(p, A.pendingHistory, sel);
                if (follow) g_pairFollow--;
            }
        }
        if (!ok) continue;
        if (ListPane* p = pvPane()) {
            const bool here = samePath(p->cur->path, dir);
            if (here && PV.selectAfter == oldName) PV.selectAfter = newName;
            if (!(here && boxed(p->cur, p->renaming, p->renameEntry, p->renameField))) {
                const bool changed = moveList(p->cur);
                if (!here) { if (changed) previewWatch(p->cur); }
                // Scritta con altre maiuscole può essere un'altra cartella (dove contano): si rilegge
                else if (!previewWatching() || !samePath(PV.watch.path, p->cur->path) || p->cur->path != dir) previewRefresh();
            }
        }
        if (!PV.want) continue;
        const bool moved = under(PV.item.path);
        auto follow = [&](PvItem& it) {
            if (!under(it.path)) return;
            if (samePath(it.path, from)) {
                it.name = newName;
                it.icon = iconSource(it.name.c_str(), it.attr, it.drive, false);
            }
            rebase(it.path);
        };
        follow(PV.item);
        follow(PV.shown);
        // Una richiesta col percorso di prima, o partita prima della rinomina nella cartella che si legge: un'altra
        if (moved || (samePath(PV.item.path, dir) && pvOld && PV.gen == pvGenWas)) {
            PV.refreshAgain = false;
            pvRequest(!PV.stale);
            if (!PV.stale) {
                PV.refreshGen = PV.gen;
                A.prevRefreshStart = nowMs();
            }
        }
    }
    if (ok) renameHitMoved(from, to);
    sessionTouch();
    A.dirty = true;
}

static void onFsDone(DWORD err, FsJob* j) {
    UH.running--;
    if (j->op == FS_RENAME) {
        renameFinished(j->a, !err);
        renameApply(j->a, j->b, !err);
    }
    PaneOn on(paneIndex(j->pane)); // l'esito è del riquadro che ha chiesto l'operazione
    if (err) {
        notice(fsFailText(j) + L": " + errWhy(err) + L" (codice " + std::to_wstring(err) + L")", false);
    } else {
        UndoOp op;
        UndoItem it;
        if (j->op == FS_RENAME) {
            op.what = UW_RENAME;
            it.kind = IK_MOVED;
            it.a = j->a;
            it.b = j->b;
        } else if (j->op == FS_MKFILE) {
            op.what = UW_MKFILE;
            it.kind = IK_CREATED;
            it.flags = IF_EMPTYOK;
            it.b = j->a;
            it.size = j->size;
            it.mtime = j->mtime;
        } else {
            op.what = UW_MKDIR;
            it.kind = IK_CREATED;
            it.flags = IF_DIR | IF_EMPTYOK;
            it.b = j->a;
        }
        op.items.push_back(std::move(it));
        undoPush(std::move(op), j->merge);
        // Il cursore va sulla voce creata, nella lista o nell'anteprima in cui è successo: subito se
        // l'osservatore l'ha già portata, se no con la sua rilettura (listSelectNow, pvSelectNow). Una rinominata
        // c'è già (renameApply), e il cursore è dov'era
        const std::wstring dir = parentPath(j->a);
        ListPane* pp = j->op == FS_RENAME ? nullptr : previewPaneFor(dir);
        if (pp) {
            PV.selectAfter = j->name;
            PV.renameAfter = true;
            PV.selectNote.clear();
            if (pvSelectNow(pp)) previewRefresh();
        } else if (j->op != FS_RENAME && A.cur && samePath(dir, A.cur->path)) {
            A.selectAfterRefresh = j->name;
            A.renameAfterRefresh = true;
            A.selectAfterNote.clear();
            if (listSelectNow()) {
                A.changeAt = nowMs();
                requestRefresh();
            }
        }
    }
#ifdef ZF_DEV
    if (j->devNo) notice(kDevRefused, false); // al posto dell'errore di Windows: è il perché
#endif
    delete j;
    A.dirty = true;
}
