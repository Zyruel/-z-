# [z]f — la casella del campo del filtro (DESIGN comune §7, "campo del filtro"; prompt 177), a soli messaggi:
# niente mouse né tastiera veri, niente appunti veri (Ctrl+C, X e V no, salvo --finti, sotto). La finestra
# z-f-dev parte ridotta, va sotto tutte le altre senza attivarsi, disabilitata (non prende la tastiera di chi
# usa il PC), e si chiude per PID. I casi del campo confrontano i suoi pixel con quelli dello stesso testo scritto
# dalla lista (o della lista, per la selezione), quindi non hanno immagini salvate; quelli della rinomina guardano
# anche i file sul disco, il registro finto e il titolo della finestra.
# La finestra di prova, la copia finta e le funzioni comuni con le altre prove stanno in finti.py.
#
# Uso (da Bash, nella cartella del progetto, con build\z-f-dev.exe compilato):
#   bash prove/dati-dev.sh salva casella
#   python -I -X utf8 prove/filtro-casella-prova.py [--exe <file> | --finti] [--caso <testo>]…
#   bash prove/dati-dev.sh rimetti casella
# Esce con 1 se un caso non torna. Un caso che non torna salva la foto e lo stato in build\casella-<numero>.png e
# .txt; quando il cursore del campo o della casella del nome non si trova, o la prova si ferma, in
# build\casella-cursore.* o build\casella-fermata.* (finti.py, salva_stato), con le foto di ciò che confrontava.
# --caso <testo> (ripetibile, mentre si corregge) fa girare solo i blocchi che hanno un caso il cui nome
# contiene il testo (maiuscole e minuscole uguali): pochi secondi, e il riepilogo dice «N casi su M».
# Un blocco è un pezzo che riparte da vuota() o da una finestra riaperta, con uno o più casi che si passano lo
# stato. Una foto, in un caso, si prende in due modi: vedi() per ciò che deve cambiare e per i testi di riferimento
# (appena due di fila sono uguali), resta() per ciò che non deve cambiare e per ogni «prima» di un confronto
# (l'attesa intera).
# Tra un messaggio in coda e il seguente non si aspetta: arrivano in ordine. Si aspetta (aspetta_letti) prima di
# una foto di vedi() e prima di premere i modificatori, perché lì i messaggi devono essere già stati letti.
# L'app disegna solo a coda vuota, quindi tra due messaggi di fila può non esserci un frame: ciò che un caso vuole
# disegnato nel mezzo (il bersaglio di un clic che cambia coi messaggi di prima, un difetto che nasce disegnando)
# chiede una foto o un'attesa lì.
# Scrive impostazioni.txt, preferiti.txt e profili.txt di z-f-dev e li rimette.
# Con --finti compila la copia con gli appunti finti (finti.py) e aggiunge i casi di Ctrl+V e Ctrl+X che arrivano a
# menu aperto, quelli del cursore del campo coi due menu di Windows, quelli che leggono gli avvisi della rinomina e
# quelli della sua regola (prompt 202: la casella del nome è aperta solo finché ha i tasti). Ctrl+V e Ctrl+X si
# mandano solo a quella copia.
import ctypes, os, shutil, subprocess, sys, time

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, QUI)
import finti as FINTI_PY
from finti import (ALT, ALTGR, APPS, AVVISO, BACK, CAMPO, CTRL, DEL, DOWN, END, ENTER, ESC, F2, F6, FINTI_DIR, HOME,
                   IMPOSTAZIONI, LEFT, LETTI_PRIMA_DI_MANDARE, LISTA, PROVE_DIR, RIGHT, SHIFT, TAB, U, UP, VUOTO, W,
                   Esiti, F, Finestra, casi_voluti, compila_finti, disegnato, in_fondo, lascia_andare,
                   letti, lp, registro_azzera, registro_finto, registro_letto, registro_righe, registro_voci, ritaglio,
                   salva_dati, salva_stato, scegli, scrivi_dati, fermati)

# Le coordinate dell'area interna che sono solo di questa prova (le comuni sono in finti.py)
CAMPO_PV = (1088, 866, 1204, 892) # quello dell'anteprima di una cartella
NOME = (288, 103, 386, 119)       # dentro la casella del nome sulla prima riga della lista (anche col riquadro diviso)
NOME2 = (288, 129, 386, 145)      # e sulla seconda
NOME_PV = (1119, 103, 1165, 119)  # e su quella dell'anteprima
SCHEDE = (256, 4, 760, 36)        # la fila delle schede, con una, due o tre
ANTEPRIMA = (1088, 98, 1384, 860) # le righe della cartella nell'anteprima
PAROLA = (1110, 115)              # un punto sulla sua prima parola, «alfa»
Y_CAMPO = 879


def cartelle():
    radice = os.path.join(PROVE_DIR, "casella")
    shutil.rmtree(radice, ignore_errors=True)
    os.makedirs(os.path.join(radice, "sotto"))
    for n in ("ab.txt", "abc.txt", "ab cd.txt", "cab.txt", "cxab.txt", "xab.txt", "yx.txt", "zz.txt"):
        open(os.path.join(radice, n), "w").close()
    with open(os.path.join(radice, "zz.txt"), "w") as t:  # con del testo: l'anteprima lo mostra
        t.write("alfa beta gamma\n")
    for i in range(1, 13):
        open(os.path.join(radice, "file-%02d.txt" % i), "w").close()
    for n in ("uno.txt", "due.txt", "yx.txt", "abx.txt"):
        open(os.path.join(radice, "sotto", n), "w").close()
    fuori = os.path.join(PROVE_DIR, "casella-fuori.txt")  # ciò che «un'altra app» trascina (dropProbe, drag.cpp)
    open(fuori, "w").close()
    os.environ["ZF_PROVA_RILASCIO"] = fuori
    return radice


# Solo per questa prova. Nel registro tutti gli avvisi (si conta quale resta per ultimo). Una cartella col nome
# «lento» arriva 2,5 s dopo essere stata letta: è l'esito in ritardo di «Vai a», di un preferito o di «Ricollega…».
# Il tasto laterale sopra la barra del titolo (WM_APPCOMMAND) legge il punto da wParam (coordinate dello schermo) e
# non dal mouse vero, e una cartella aperta da fuori non porta la finestra davanti. Non in FINTI: menu-lista-prova.py
# conta tutte le righe del registro
AVVISI = AVVISO + (
    ("app/z-f/listing.cpp", "    workPost<WM_APP_LISTING>(r->hwnd, l);\n",
     '    if (!r->refresh && r->path.find(L"lento") != std::wstring::npos) Sleep(2500);\n'
     '    fintiFerma();\n'
     '    workPost<WM_APP_LISTING>(r->hwnd, l);\n'),
    # con il file rilettura.flag accanto al registro le letture delle cartelle (lista e anteprima), fatte, aspettano che
    # sparisca o cambi: la lista tiene ciò che ha, e una lettura partita prima di una rinomina arriva dopo
    ("app/z-f/listing.cpp", "static void listRun(std::unique_ptr<ListRequest> r) {\n",
     'static void fintiFerma() {\n'
     '    wchar_t p[MAX_PATH];\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_LOG", p, MAX_PATH)) return;\n'
     '    std::wstring f = p;\n'
     '    f = f.substr(0, f.find_last_of(L\'\\\\\') + 1) + L"rilettura.flag";\n'
     '    auto leggi = [&] {\n'
     '        FILE* g = _wfsopen(f.c_str(), L"rb", 0x40);\n'
     '        if (!g) return std::string("-");\n'
     '        char b[16];\n'
     '        std::string s(b, fread(b, 1, sizeof b, g));\n'
     '        fclose(g);\n'
     '        return s;\n'
     '    };\n'
     '    const std::string mio = leggi();\n'
     '    for (int i = 0; i < 2000 && mio != "-" && leggi() == mio; i++) Sleep(10);\n'
     '}\n'
     'static void listRun(std::unique_ptr<ListRequest> r) {\n'),
    ("app/z-f/preview.cpp", "    workPost<WM_APP_PREVIEW>(r->hwnd, o);\n",
     '    if (o->kind == PV_DIR) fintiFerma();\n'
     '    workPost<WM_APP_PREVIEW>(r->hwnd, o);\n'),
    # con il file occupati.flag gli appunti di un Ctrl+V non si aprono (dopo il cambio di FINTI in core/text.cpp)
    ("core/text.cpp", '    fintiAspetta(); c->text = L"cab";',
     '    fintiAspetta(); c->text = L"cab";\n'
     '    wchar_t fp[MAX_PATH];\n'
     '    if (GetEnvironmentVariableW(L"ZF_FINTI_LOG", fp, MAX_PATH)) {\n'
     '        std::wstring ff = fp;\n'
     '        ff = ff.substr(0, ff.find_last_of(L\'\\\\\') + 1) + L"occupati.flag";\n'
     '        if (GetFileAttributesW(ff.c_str()) != INVALID_FILE_ATTRIBUTES) { c->opened = false; c->err = 5; c->text.clear(); }\n'
     '    }\n'),
    ("app/z-f/input.cpp", "!gotoIsOpen() && !A.menu.open) {\n        POINT c;\n        GetCursorPos(&c);\n",
     "!gotoIsOpen() && !A.menu.open) {\n        POINT c;\n"
     "        c = POINT{ (short)LOWORD(wp), (short)HIWORD(wp) };\n"),
    # il wParam, che l'app non legge, arriva a msgAppCommand solo nella copia
    ("app/z-f/input.cpp", "static bool msgAppCommand(HWND hwnd, LPARAM lp) {",
     "static bool msgAppCommand(HWND hwnd, WPARAM wp, LPARAM lp) {"),
    ("app/z-f/input.cpp", "msgAppCommand(hwnd, lp)", "msgAppCommand(hwnd, wp, lp)"),
    ("app/z-f/tabs.cpp", "        if (!devDietro()) SetForegroundWindow(A.hwnd);\n    }\n    if (path.empty()",
     "    }\n    if (path.empty()"),
    # con «tardi» nel nome l'esito di una rinomina arriva 3 s dopo lo spostamento: la rilettura lo precede
    ("app/z-f/fileops.cpp", "        err = MoveFileExW(longPath(j->a).c_str(), longPath(j->b).c_str(), 0) ? 0 : GetLastError();\n",
     "        err = MoveFileExW(longPath(j->a).c_str(), longPath(j->b).c_str(), 0) ? 0 : GetLastError();\n"
     '        if (j->b.find(L"tardi") != std::wstring::npos) Sleep(3000);\n'),
    # e quello di un annullamento o di una ripetizione che tocca un nome con «tardi»
    ("app/z-f/fileops.cpp", "    j->ms = nowMs() - t0;\n",
     '    j->ms = nowMs() - t0;\n'
     '    if (j->kind == J_INVERT)\n'
     '        for (const UndoItem& u : j->op.items)\n'
     '            if (u.a.find(L"tardi") != std::wstring::npos || u.b.find(L"tardi") != std::wstring::npos) { Sleep(3000); break; }\n'),
    # con un file «lenta.flag» nella cartella, le sottocartelle di «›» arrivano 2 s dopo
    ("app/z-f/crumbs.cpp", "    res->ok = readSubfolders(r->path, res->names, res->hidden);\n",
     '    if (GetFileAttributesW((r->path + L"\\\\lenta.flag").c_str()) != INVALID_FILE_ATTRIBUTES) Sleep(2000);\n'
     "    res->ok = readSubfolders(r->path, res->names, res->hidden);\n"),
    # quante caselle del nome sono aperte, in tutti i riquadri (WM_USER + 77)
    ("app/z-f/input.cpp", "    if (msg == g_msgSeparate && msg) {",
     "    if (msg == WM_USER + 77) {\n"
     "        int n = A.renaming + PV.pane.renaming;\n"
     "        for (int k = 0; k < (int)A.panes.size(); k++)\n"
     "            if (k != A.pane) n += A.panes[(size_t)k].st.renaming + (A.panes[(size_t)k].pv && A.panes[(size_t)k].pv->pane.renaming);\n"
     "        return n;\n"
     "    }\n"
     "    if (msg == g_msgSeparate && msg) {"),
    ("core/popup.cpp", "[[maybe_unused]] static bool popupNoticeShow(PopupNoticeReq req) {\n",
     '[[maybe_unused]] static bool popupNoticeShow(PopupNoticeReq req) {\n'
     '    fintiScrivi(L"avviso", req.text);\n'
     '    return true;\n'),
)

# Solo per i casi del prompt 211 (i comandi che danno il percorso alla shell mentre una voce si rinomina, e «Rinomina»
# del menu completo di Windows): «Apri con», il menu completo e quel che resta dei comandi della shell scrivono nel
# registro e non partono (niente OpenWith.exe vero); con il file rinomina-menu.flag accanto al registro il menu completo
# sceglie da sé «Rinomina», dopo i suoi 4 secondi finti
COMANDI = (
    ("app/z-f/shell.cpp", "    SmReq* r = new SmReq;\n    r->main = A.hwnd;\n    r->verb = verb;\n    r->folder = A.cur->path;\n",
     '    fintiScrivi(L"verbo", std::wstring(verb, verb + strlen(verb)) + L" " + A.cur->name(A.cur->e[items[0]]));\n'
     '    return;\n'
     "    SmReq* r = new SmReq;\n    r->main = A.hwnd;\n    r->verb = verb;\n    r->folder = A.cur->path;\n"),
    ("app/z-f/shell.cpp", '    smSend(r, L"Il menu di Windows è ancora occupato");\n',
     '    fintiScrivi(L"menu-completo", r->folder);\n'
     '    smSend(r, L"Il menu di Windows è ancora occupato");\n'),
    ("app/z-f/shell.cpp", "static void smRun(HWND w, SmCtx& ctx, SmReq* r) {\n",
     "static UINT fintiScelta(IContextMenu* cm, HMENU m) {\n"
     "    wchar_t p[MAX_PATH];\n"
     "    if (!GetEnvironmentVariableW(L\"ZF_FINTI_LOG\", p, MAX_PATH)) return 0u;\n"
     "    std::wstring f = p;\n"
     "    f = f.substr(0, f.find_last_of(L'\\\\') + 1) + L\"rinomina-menu.flag\";\n"
     "    if (GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES) return 0u;\n"
     "    for (int i = 0; i < GetMenuItemCount(m); i++) {\n"
     "        const UINT id = GetMenuItemID(m, i);\n"
     "        wchar_t v[64] = L\"\";\n"
     "        if (id && id != (UINT)-1 && SUCCEEDED(cm->GetCommandString(id - 1, GCS_VERBW, nullptr, (LPSTR)v, 64)) && !_wcsicmp(v, L\"rename\")) return id;\n"
     "    }\n"
     "    return 0u;\n"
     "}\n"
     "static void smRun(HWND w, SmCtx& ctx, SmReq* r) {\n"),
    ("app/z-f/shell.cpp", "(Sleep(4000), 0u)", "(Sleep(4000), fintiScelta(cm, m))"),
    # Dalla revisione del 211: con «fermo» nel nome la rinomina aspetta lascia_andare(), senza tempi da indovinare
    ("app/z-f/fileops.cpp", '    if (j->b.find(L"lento") != std::wstring::npos) Sleep(3000); // menu-lista-prova.py\n',
     '    if (j->b.find(L"lento") != std::wstring::npos) Sleep(3000); // menu-lista-prova.py\n'
     '    if (j->b.find(L"fermo") != std::wstring::npos) fintiAspetta();\n'),
    # il testo incollato in una casella (del nome, di «Vai a», delle opzioni, di un profilo): lo schermo da solo non lo
    # dice, perché i risultati di «Vai a» e le righe dei profili possono arrivare dopo
    ("app/z-f/input.cpp", "    if (TextField* f = clipField(target)) {\n        f->insert(t);\n",
     '    if (TextField* f = clipField(target)) {\n        f->insert(t);\n        fintiScrivi(L"incollato", t);\n'),
    # ciò che i comandi farebbero si scrive nel registro e non parte: appunti, trascinamento, Proprietà della cartella,
    # terminale, «Confronta con…», «Esegui», Incolla (che c'è solo col file incolla.flag accanto al registro)
    ("app/z-f/shell.cpp", "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n    return true;\n",
     "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n"
     "    fintiScrivi(L\"appunti\", paths[0].substr(paths[0].find_last_of(L'\\\\') + 1));\n"
     "    return true;\n"),
    ("app/z-f/drag.cpp", "static void dragRun(IDataObject* obj, DWORD allowed) {\n",
     'static void dragRun(IDataObject* obj, DWORD allowed) {\n    fintiScrivi(L"trascina", L"");\n'
     '    obj->Release();\n    return;\n'),
    ("app/z-f/shell.cpp", "    if (path.empty()) return;\n    SmReq* r = new SmReq;\n",
     '    if (path.empty()) return;\n    fintiScrivi(L"proprieta-cartella", path);\n    return;\n    SmReq* r = new SmReq;\n'),
    ("app/z-f/shell.cpp", "static void terminalRun(std::unique_ptr<TerminalJob> j) {\n",
     'static void terminalRun(std::unique_ptr<TerminalJob> j) {\n    fintiScrivi(L"terminale", j->dir);\n    return;\n'),
    ("app/z-f/shell.cpp", "static bool clipHasFiles() {\n    return false;\n",
     "static bool clipHasFiles() {\n"
     "    wchar_t p[MAX_PATH];\n"
     "    if (!GetEnvironmentVariableW(L\"ZF_FINTI_LOG\", p, MAX_PATH)) return false;\n"
     "    std::wstring f = p;\n"
     "    f = f.substr(0, f.find_last_of(L'\\\\') + 1) + L\"incolla.flag\";\n"
     "    return GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES;\n"),
    ("app/z-f/fileops.cpp", "    auto j = std::make_unique<FileJob>();\n    j->kind = J_PASTE;\n",
     '    fintiScrivi(L"incolla", dest.empty() ? A.cur->path : dest);\n    return;\n'
     "    auto j = std::make_unique<FileJob>();\n    j->kind = J_PASTE;\n"),
    # col file verifica.flag accanto al registro la verifica di «Esegui» aspetta che la prova lo tolga (al più 3 s)
    ("app/z-f/goto.cpp", "        r->found = runAnalyze(r->text, r->cwd, r->prog, r->params, r->slow);\n",
     "        wchar_t fp[MAX_PATH];\n"
     "        if (GetEnvironmentVariableW(L\"ZF_FINTI_LOG\", fp, MAX_PATH)) {\n"
     "            std::wstring ff = fp;\n"
     "            ff = ff.substr(0, ff.find_last_of(L'\\\\') + 1) + L\"verifica.flag\";\n"
     "            for (int i = 0; i < 300 && GetFileAttributesW(ff.c_str()) != INVALID_FILE_ATTRIBUTES; i++) Sleep(10);\n"
     "        }\n"
     "        r->found = runAnalyze(r->text, r->cwd, r->prog, r->params, r->slow);\n"),
    ("app/z-f/goto.cpp", "static void gotoOpenCompare(const std::wstring& from) {\n",
     'static void gotoOpenCompare(const std::wstring& from) {\n    fintiScrivi(L"confronta-con", from);\n    return;\n'),
    ("app/z-f/goto.cpp", "    std::unique_ptr<GoRun> r(new GoRun);\n    r->hwnd = A.hwnd;\n    r->launch = true;\n",
     '    fintiScrivi(L"esegui", X.cwd);\n    return true;\n'
     "    std::unique_ptr<GoRun> r(new GoRun);\n    r->hwnd = A.hwnd;\n    r->launch = true;\n"),
)

# Le zone e i punti dei casi della rinomina (con la barra laterale aperta e, in preferiti.txt, la sola «sotto»)
PERCORSO = (256, 40, 1290, 66)   # la riga del percorso, fino a ☆
LATO = (0, 40, 250, 860)         # la barra laterale
FRECCIA_INDIETRO, FRECCIA_AVANTI, FRECCIA_SU = (271, 52), (303, 52), (335, 52)
SEGMENTO = (866, 53)             # «z-f-prova» nel percorso
CHEVRON = (963, 53)              # la «›» dopo la cartella
VUOTO_PERCORSO = (1100, 53)
PROFILI, BARRA_BTN = (50, 18), (17, 18)
RIGA_SOTTO_TIPO = (720, 111)      # la riga di «sotto», sul tipo: fuori dalla casella del nome
PREFERITO = (64, 80)
OPZIONI_BTN = (16, 879)
ANTEPRIMA_BTN = (1363, 52)       # ◨
SOTTO_ICONA = (300, 111)         # la riga di «sotto» nella lista
RIGA_PV_TIPO = (1340, 111)       # la prima riga della cartella nell'anteprima, fuori dalla casella del nome
SCHEDA_1, CHIUDI_2, PIU = (350, 19), (682, 19), (711, 19)  # con due schede
CHIUDI_DESTRA = (1029, 19)       # la × della scheda del riquadro di destra, con due riquadri
DESTINAZIONE = (1000, 137)       # la destinazione del collegamento, nella sua cartella di prova
TESTA_SECONDO_GRUPPO = (400, 163)  # con i gruppi per tipo: l'intestazione dei file di testo, sotto quella di «sotto»


def appunti(w, blocco, ok, vuota, campo, fuori, rif, registro):
    """I blocchi di Ctrl+V e Ctrl+X il cui esito arriva a menu aperto. Solo sulla copia di --finti."""
    V, X = ord("V"), ord("X")
    # la finestra senza la barra in fondo: lì l'avviso del taglio di prima scade da sé, e «è cambiato» passerebbe a torto
    SOPRA = (0, 0, 1384, 860)

    def attendi():
        w.aspetta_letti(LETTI_PRIMA_DI_MANDARE)  # i gesti di prima, letti col testo ancora in arrivo
        lascia_andare()  # il testo (o il "non riuscito") finto arriva ora
        time.sleep(0.3)

    def azzera():
        registro_azzera(registro)

    @blocco
    def incolla_dalla_lista():
        vuota(); w.con([CTRL], V); attendi()
        ok("finti: Ctrl+V dalla lista filtra (cab)", w.vedi(CAMPO) == rif["cab"])

    @blocco
    def incolla_nella_casella():
        vuota(); w.testo("ab"); campo(); w.con([CTRL], ord("A")); w.con([CTRL], V); attendi(); fuori()
        ok("finti: Ctrl+V nella casella sostituisce la selezione (cab)", w.vedi(CAMPO) == rif["cab"])

    @blocco
    def menu_scarta_la_casella():
        vuota(); w.testo("ab"); campo(); w.con([CTRL], V); w.tasto(APPS); attendi(); w.tasto(ESC); fuori()
        ok("menu aperto: l'incolla nella casella si scarta", w.resta(CAMPO) == rif["ab"])

    @blocco
    def menu_scarta_il_cestino():
        # il guaio: il menu è su zz.txt, il testo arriva, e "Sposta nel Cestino" (7 volte Giù) va su un altro file
        vuota(); w.tasto(END); w.con([CTRL], V); w.tasto(APPS); attendi(); azzera()
        for _ in range(7):
            w.tasto(DOWN)
        w.tasto(ENTER); time.sleep(0.5)
        fatto = registro_righe(registro)
        ok("menu aperto su zz.txt, incolla dalla lista: nel Cestino zz.txt (%s), il filtro non cambia",
           fatto == ["cestino zz.txt"] and w.resta(CAMPO) == rif[""], ", ".join(fatto))

    @blocco
    def menu_del_destro():
        # se il testo entrasse, il menu si chiuderebbe da sé (la sua voce non passa il filtro) ed Esc vuoterebbe il
        # filtro, con lo stesso campo alla fine: si guardano il menu e la lista prima di Esc
        vuota(); w.con([CTRL], V); w.destro(300, 200); m0 = w.resta(LISTA); attendi()
        fermo = w.resta(LISTA) == m0
        w.tasto(ESC)
        ok("menu dal tasto destro: l'incolla dalla lista si scarta", fermo and w.resta(CAMPO) == rif[""])

    @blocco
    def menu_chiuso_prima():
        vuota(); w.con([CTRL], V); w.tasto(APPS); w.tasto(ESC); attendi()
        ok("menu chiuso prima che il testo arrivi: entra (cab)", w.vedi(CAMPO) == rif["cab"])

    # il taglio non riuscito: il testo torna; il menu resta, o si chiude se il filtro nasconde la voce del cursore
    @blocco
    def taglio_voce_che_resta():
        vuota(); w.testo("ab"); campo(); w.con([CTRL], ord("A")); sel = w.resta(CAMPO)
        w.con([CTRL], X); w.tasto(DOWN); w.tasto(APPS); attendi()  # "ab.txt", che il testo rimesso lascia
        w.tasto(ESC)  # chiude il menu ancora aperto (chiuso da sé, Esc vuoterebbe il filtro); a menu aperto il campo non ha il cursore
        ok("taglio non riuscito a menu aperto: il testo torna, il menu su una voce che resta non si chiude",
           w.resta(CAMPO) == sel)

    @blocco
    def taglio_voce_nascosta():
        vuota(); w.testo("cx"); campo(); w.con([CTRL], ord("A")); sel = w.resta(CAMPO)
        w.con([CTRL], X); w.tasto(DOWN); w.tasto(APPS); attendi()
        tornato = w.vedi(CAMPO) == sel
        w.tasto(ESC)
        ok("...e se il testo tornato nasconde la voce, il menu si chiude (Esc vuota il filtro)",
           tornato and w.vedi(CAMPO) == rif[""])

    # la casella dell'anteprima (cursore della lista su "sotto")
    @blocco
    def appunti_anteprima():
        vuota(); time.sleep(1.0); w.lontano(); w.clic(1145, Y_CAMPO); w.testo("yx"); w.con([CTRL], ord("A"))
        sel = w.resta(CAMPO_PV)
        w.con([CTRL], V); w.tasto(APPS); attendi(); w.tasto(ESC)
        ok("anteprima, menu aperto: l'incolla si scarta", w.resta(CAMPO_PV) == sel)
        w.con([CTRL], ord("A")); w.con([CTRL], X)
        w.tasto(APPS); attendi()  # il cursore resta su "yx.txt", che il testo rimesso lascia
        w.tasto(ESC)
        ok("anteprima, taglio non riuscito: il testo torna, il menu su una voce che resta non si chiude",
           w.resta(CAMPO_PV) == sel)
        fuori()

    # la tendina dei profili: la sua casella del nome riceve, il filtro no
    @blocco
    def tendina_riceve():
        vuota(); w.con([CTRL, SHIFT], ord("P")); time.sleep(0.5); w.tasto(UP); w.tasto(ENTER)
        p0 = w.resta(SOPRA); w.con([CTRL], V); attendi()
        ok("tendina dei profili: Ctrl+V nella casella del nome arriva", w.vedi(SOPRA) != p0)
        w.tasto(ESC); w.tasto(ESC)

    @blocco
    def tendina_scarta():
        vuota(); w.testo("ab"); campo(); w.con([CTRL], V); w.con([CTRL, SHIFT], ord("P")); attendi(); w.tasto(ESC); fuori()
        ok("tendina dei profili aperta: l'incolla nel filtro si scarta", w.resta(CAMPO) == rif["ab"])


def main():
    a = sys.argv[1:]
    exe = os.path.join(QUI, "..", "build", "z-f-dev.exe")
    if "--exe" in a:
        exe = a[a.index("--exe") + 1]
    finti = "--finti" in a
    registro = registro_finto(os.path.join(FINTI_DIR, "build"), via=True) if finti else ""
    voluti = casi_voluti(a)

    w = Finestra()
    w.ridotta, w.pronte = 0.1, {}  # nessun caso conta sull'avvio ridotto a icona
    esiti = Esiti(lambda nome, _: salva_stato(w, "casella-%d" % (tutti.index(nome) + 1), "caso non riuscito: " + nome))
    FINTI_PY.SALVA = lambda perche: salva_stato(w, "casella-fermata", perche)
    ok = esiti.ok
    blocchi = []  # (funzione, nomi dei casi, testi di riferimento), nell'ordine in cui girano
    tutti = []    # i nomi di tutti i casi
    rif = {}      # testo -> il campo com'è con quel testo scritto dalla lista, senza casella

    def blocco(f):
        casi, testi = letti(f)
        blocchi.append((f, casi, testi))
        tutti.extend(casi)
        return f

    vuota = w.vuota

    def dalla_lista(t, zona=CAMPO):
        vuota()
        w.testo(t)
        return w.vedi(zona)

    def fuori():
        w.lontano()
        w.clic(*VUOTO)

    def campo(x=500):
        w.lontano()
        w.clic(x, Y_CAMPO)

    # 1. scritto dalla lista le frecce muovono le voci
    @blocco
    def frecce_dalla_lista():
        vuota(); w.testo("ab")
        l0 = w.resta(LISTA); w.tasto(DOWN)
        ok("dalla lista: Giù muove la voce, il filtro resta", w.vedi(LISTA) != l0 and w.resta(CAMPO) == rif["ab"])

    # 2. dopo un clic sul campo il cursore si sposta nel testo, non nella lista
    @blocco
    def home_nel_testo():
        vuota(); w.testo("ab"); l0 = w.resta(LISTA); campo()
        w.tasto(HOME)
        ok("clic sul campo: Home sposta il cursore nel testo", w.vedi(CAMPO) != rif["ab"])
        ok("casella: Home non muove la lista", w.resta(LISTA) == l0)
        w.testo("c"); fuori()
        ok("casella: Home poi c scrive all'inizio (cab)", w.vedi(CAMPO) == rif["cab"])

    @blocco
    def frecce_nel_testo():
        vuota(); w.testo("cab"); campo(); w.tasto(LEFT); w.tasto(LEFT); w.aspetta_letti(); w.testo("x"); fuori()
        ok("casella: le frecce muovono il cursore (cxab)", w.vedi(CAMPO) == rif["cxab"])

    @blocco
    def canc_e_backspace():
        vuota(); w.testo("abc"); campo(); w.tasto(HOME); w.aspetta_letti(); w.tasto(DEL); w.tasto(END); w.tasto(BACK)
        w.testo("c"); fuori()
        ok("casella: Canc e Backspace (abc, via a e c, poi c = bc)", w.vedi(CAMPO) == dalla_lista("bc"))

    # 3. Su e Giù restano alla lista, i caratteri alla casella
    @blocco
    def giu_dalla_casella():
        vuota(); w.testo("ab"); campo(); w.tasto(HOME); l0 = w.resta(LISTA); w.tasto(DOWN)
        l1 = w.vedi(LISTA); w.testo("c"); fuori()
        ok("casella: Giù muove la lista, poi c va al cursore (cab)", l1 != l0 and w.vedi(CAMPO) == rif["cab"])

    # 4. Esc vuota il filtro e torna alla lista
    @blocco
    def esc():
        vuota(); w.testo("ab"); campo(); w.tasto(ESC)
        ok("casella: Esc vuota il filtro e la toglie", w.vedi(CAMPO) == rif[""])
        w.tasto(END); l0 = w.resta(LISTA); w.tasto(HOME)
        ok("dopo Esc i tasti sono della lista", w.vedi(LISTA) != l0)

    # 5. un clic altrove lascia il filtro e ridà la tastiera; destro e centrale come il sinistro
    @blocco
    def clic_fuori():
        vuota(); w.testo("ab"); campo(); fuori()
        ok("clic fuori: il filtro resta, la casella no", w.resta(CAMPO) == rif["ab"])
        campo(); w.tasto(HOME); w.lontano(); w.destro(*VUOTO); w.testo("c")  # nella barra di stato non c'è menu
        ok("clic destro fuori: poi c va in fondo (abc)", w.vedi(CAMPO) == rif["abc"])

    @blocco
    def centrale_fuori():
        vuota(); w.testo("ab"); campo(); w.tasto(HOME); w.lontano()
        w.post(0x207, 16, lp(*VUOTO)); w.post(0x208, 0, lp(*VUOTO)); w.testo("c")
        ok("clic centrale fuori: poi c va in fondo (abc)", w.vedi(CAMPO) == rif["abc"])

    # 6. la × vuota il filtro senza togliere la tastiera
    @blocco
    def la_x():
        vuota(); w.testo("ab"); campo(); campo(540)  # la × è alla fine del campo
        c0 = w.resta(CAMPO)
        w.testo("c"); w.tasto(LEFT); w.aspetta_letti(); w.testo("a"); fuori()
        ok("la × vuota e la casella resta (ac)", c0 != rif[""] and w.vedi(CAMPO) == rif["ac"])

    # 7. selezione: doppio clic, Maiusc+clic, trascinamento, Ctrl+A
    @blocco
    def doppio_clic():
        vuota(); w.testo("abc"); w.lontano(); campo(); w.lontano(); w.doppio(293, Y_CAMPO); w.aspetta_letti()
        w.testo("z"); fuori()
        ok("doppio clic: la parola (z)", w.vedi(CAMPO) == rif["z"])

    @blocco
    def maiusc_clic():
        vuota(); w.testo("abc"); campo(289); w.lontano(); w.clic(500, Y_CAMPO, 4); w.testo("q"); fuori()
        ok("Maiusc+clic: fino in fondo (q)", w.vedi(CAMPO) == rif["q"])

    @blocco
    def trascinamento():
        vuota(); w.testo("abc"); w.lontano()
        w.post(0x201, 1, lp(289, Y_CAMPO)); w.post(0x200, 1, lp(520, Y_CAMPO - 200)); w.post(0x202, 0, lp(520, Y_CAMPO - 200))
        w.aspetta_letti(); w.testo("q"); fuori()
        ok("trascinamento anche fuori dal campo: seleziona (q)", w.vedi(CAMPO) == rif["q"])

    @blocco
    def esc_nel_trascinamento():
        vuota(); w.testo("ab"); w.lontano()
        w.post(0x201, 1, lp(289, Y_CAMPO)); w.post(0x200, 1, lp(520, Y_CAMPO)); w.tasto(ESC)
        # il mouse torna indietro a tasto ancora premuto. A gesto finito la selezione resta tutta: → va in fondo e q
        # segue (abq). Con Esc ignorato la selezione seguirebbe il mouse (aqb), col filtro vuotato resterebbe q
        w.post(0x200, 1, lp(289, Y_CAMPO)); w.post(0x202, 0, lp(289, Y_CAMPO))
        w.tasto(RIGHT); w.testo("q"); fuori()
        ok("Esc durante il trascinamento: finisce il gesto, il filtro resta", w.vedi(CAMPO) == rif["abq"])

    @blocco
    def ctrl_a():
        vuota(); w.testo("abc"); campo(); l0 = w.resta(LISTA); w.con([CTRL], ord("A"))
        sel = w.resta(LISTA) == l0
        w.testo("q"); fuori()
        ok("Ctrl+A: il testo, non la lista (q)", sel and w.vedi(CAMPO) == rif["q"])

    @blocco
    def ctrl_sinistra():
        vuota(); w.testo("ab cd"); campo(); w.con([CTRL], LEFT); w.aspetta_letti(); w.testo("x"); fuori()
        ok("Ctrl+←: la parola (ab xcd)", w.vedi(CAMPO) == rif["ab xcd"])

    @blocco
    def maiusc_sinistra():
        vuota(); w.testo("abc"); campo(); w.con([SHIFT], LEFT); w.aspetta_letti(); w.testo("z"); fuori()
        ok("Maiusc+←: seleziona (abz)", w.vedi(CAMPO) == rif["abz"])

    # il destro fuori da un menu aperto ne apre un altro: è un clic altrove
    @blocco
    def destro_col_menu():
        vuota(); w.testo("ab"); campo(); w.tasto(HOME); w.tasto(APPS)
        w.lontano(); w.destro(700, 600); w.tasto(ESC); w.testo("c")
        ok("menu aperto, destro altrove: poi c va in fondo (abc)", w.vedi(CAMPO) == rif["abc"])

    # 8. una rinomina prende la tastiera: la casella la perde
    @blocco
    def f2():
        vuota(); w.testo("ab"); campo(); w.tasto(HOME); w.tasto(F2); w.tasto(ESC); w.testo("c")
        ok("F2 poi Esc: c va in fondo (abc)", w.vedi(CAMPO) == rif["abc"])

    # 9. Backspace dalla lista toglie un'emoji intera
    @blocco
    def emoji_dalla_lista():
        vuota(); w.testo("\U0001F600")
        scritta = w.resta(CAMPO) != rif[""]  # l'atteso alla fine è il campo vuoto: senza, passerebbe anche a emoji mai scritta
        w.tasto(BACK)
        ok("dalla lista: Backspace toglie l'emoji intera", scritta and w.resta(CAMPO) == rif[""])

    @blocco
    def emoji_nella_casella():
        vuota(); w.testo("ab\U0001F600"); campo(); w.tasto(BACK); fuori()
        ok("casella: Backspace toglie l'emoji intera", w.vedi(CAMPO) == rif["ab"])

    # AltGr scrive: AltGr+A (ą in polacco) non è Ctrl+A, né dalla lista né dalla casella
    @blocco
    def altgr_dalla_lista():
        vuota(); w.testo("ab"); l0 = w.resta(LISTA); w.con([ALTGR], ord("A"))
        ok("dalla lista: AltGr+A non seleziona tutto", w.resta(LISTA) == l0)

    @blocco
    def altgr_nella_casella():
        vuota(); w.testo("ab"); campo(); l0 = w.resta(LISTA); w.con([ALTGR], ord("A"))
        ferma = w.resta(LISTA) == l0
        w.testo("q"); fuori()
        ok("casella: AltGr+A non seleziona tutto, la lettera va in fondo (abq)", ferma and w.vedi(CAMPO) == rif["abq"])

    @blocco
    def altgr_chiude_il_menu():
        vuota(); chiuso = w.resta(LISTA); w.tasto(APPS); aperto = w.resta(LISTA); w.con([ALTGR], ord("A"))
        ok("menu aperto: AltGr+A lo chiude, come una lettera", aperto != chiuso and w.resta(LISTA) != aperto)

    # le ripetizioni del tasto Menu tenuto: il menu aperto resta
    @blocco
    def menu_tenuto():
        vuota(); chiuso = w.resta(LISTA)
        w.post(0x100, APPS, 1 | 1 << 24); time.sleep(0.4)
        aperto = w.resta(LISTA)
        w.post(0x100, APPS, 1 | 1 << 24 | 1 << 30); time.sleep(0.4)
        ok("tasto Menu tenuto: la ripetizione non chiude il menu", aperto != chiuso and w.resta(LISTA) == aperto)
        w.tasto(ESC)

    # il menu si apre alla pressione e basta: al rilascio del tasto vero Windows manda anche un WM_CONTEXTMENU, che lo
    # riaprirebbe sulla prima voce. Un WM_KEYUP mandato non lo fa nascere: la prova lo manda lei
    def rilascia_menu():
        w.post(0x101, APPS, 1 | 1 << 24 | 0xC0000000)
        w.post(0x7B, w.h, -1)

    @blocco
    def menu_una_volta():
        vuota(); chiuso = w.resta(LISTA)
        w.post(0x100, APPS, 1 | 1 << 24); time.sleep(0.4)
        primo = w.resta(LISTA)
        w.tasto(DOWN); secondo = w.resta(LISTA)
        rilascia_menu()
        ok("tasto Menu rilasciato: il menu resta com'era, non si riapre",
           primo != chiuso and secondo != primo and w.resta(LISTA) == secondo)
        w.post(0x100, APPS, 1 | 1 << 24); rilascia_menu()
        ok("tasto Menu a menu aperto: lo chiude, e al rilascio non si riapre", w.resta(LISTA) == chiuso)
        w.tasto(ESC)

    # il cursore del campo nascosto quando i tasti vanno altrove (DESIGN comune §7, "campo del filtro"; prompt 186)
    def colonne(pix, zona):
        larga = zona[2] - zona[0]
        return [b"".join(pix[(y * larga + x) * 4:(y * larga + x) * 4 + 4] for y in range(zona[3] - zona[1]))
                for x in range(larga)]

    def dove_cursore(zona=CAMPO):
        """Le colonne del cursore nel campo dove ora vanno i tasti: la differenza con lo stesso campo a menu aperto,
        che non lo disegna."""
        senza_menu = F["cattura"](w.h, False, 450)  # intera: se non torna si salva
        w.tasto(APPS)
        col_menu = F["cattura"](w.h, False, 450)
        w.tasto(ESC)
        a, b = colonne(ritaglio(senza_menu, zona), zona), colonne(ritaglio(col_menu, zona), zona)
        c = [x for x in range(len(a)) if a[x] != b[x]]
        if not c or c[-1] - c[0] > 3:  # il lancio si ferma qui, senza un caso fallito da fotografare
            perche = "il cursore del campo non si trova: colonne %r" % c
            salva_stato(w, "casella-cursore", perche, (("senza-menu", senza_menu, None), ("col-menu", col_menu, None)))
            sys.exit(perche)
        return c

    def senza_cursore(c, zona=CAMPO):
        """Il campo col suo testo e senza cursore: le colonne del cursore come il fondo poco più in là. Vale anche
        sotto il velo di un pannello, dove i colori non sono quelli di prima."""
        col = colonne(w.resta(zona), zona)
        fondo = col[c[-1] + 4]
        return all(col[x] == fondo for x in c) and any(col[x] != fondo for x in range(2, c[0]))

    def anteprima():
        """La lista non filtrata, col cursore su "sotto" e la sua anteprima riletta."""
        vuota()
        w.assesta("anteprima", 1.0)

    def rinomina_rimasta():
        """F2 sulla voce del cursore, un nome non valido e Invio: la casella resta aperta."""
        w.tasto(F2); w.testo("<"); w.tasto(ENTER); time.sleep(0.5)

    def casella_nome(zona=NOME):
        """La casella del nome com'è col cursore e senza (la finestra non ha la tastiera). Senza è la
        stessa foto con la colonna del cursore presa da quella col cursore un posto più indietro."""
        con = w.resta(zona)
        w.tasto(LEFT)
        dietro = w.resta(zona)
        w.tasto(RIGHT)
        larga = zona[2] - zona[0]
        a, b = colonne(con, zona), colonne(dietro, zona)
        diverse = [x for x in range(larga) if a[x] != b[x]]
        qui = [x for x in diverse if x > (diverse[0] + diverse[-1]) / 2]
        if not qui or qui[-1] - qui[0] > 1:  # il lancio si ferma qui, senza un caso fallito da fotografare
            perche = "il cursore della casella del nome non si trova: colonne %r" % diverse
            salva_stato(w, "casella-cursore", perche, (("cursore", con, zona), ("un-posto-dietro", dietro, zona)))
            sys.exit(perche)
        senza = bytearray(con)
        for x in qui:
            for y in range(zona[3] - zona[1]):
                i = (y * larga + x) * 4
                senza[i:i + 4] = dietro[i:i + 4]
        return con, bytes(senza)

    @blocco
    def cursore_pannelli():
        vuota(); w.testo("ab"); c = dove_cursore()
        w.con([CTRL], 0xBC)  # le opzioni
        ok("opzioni aperte: il campo non ha il cursore", senza_cursore(c))
        w.tasto(ESC)
        ok("opzioni chiuse: il cursore torna", w.vedi(CAMPO) == rif["ab"])
        w.con([CTRL], ord("P"))  # «Vai a», a ricerca vuota: Esc la chiude
        ok("«Vai a» aperto: il campo non ha il cursore", senza_cursore(c))
        w.tasto(ESC)
        ok("«Vai a» chiuso: il cursore torna", w.vedi(CAMPO) == rif["ab"])

    @blocco
    def cursore_casella_e_pannello():
        vuota(); w.testo("ab"); campo(); c = dove_cursore()
        w.con([CTRL], 0xBC)
        ok("casella, opzioni aperte: il campo non ha il cursore", senza_cursore(c))
        w.tasto(ESC); w.tasto(HOME); w.con([CTRL], 0xBC); w.tasto(ESC); w.testo("c"); fuori()
        ok("il pannello non toglie la tastiera al campo: c va all'inizio (cab)", w.vedi(CAMPO) == rif["cab"])

    @blocco
    def cursore_rinomina():
        vuota(); w.testo("ab"); c = dove_cursore(); w.tasto(F2); time.sleep(0.3)
        ok("durante una rinomina il campo non ha il cursore", senza_cursore(c))
        w.tasto(ESC)
        ok("finita la rinomina il cursore torna", w.vedi(CAMPO) == rif["ab"])

    # la finestra che perde la tastiera (Alt+Tab) non è «fare altro»: la casella resta, senza cursore
    @blocco
    def cursore_altra_applicazione_con_rinomina():
        vuota(); w.tasto(F2); w.testo("x"); con, senza = casella_nome()
        w.post(0x8, 0, 0); time.sleep(0.3)  # WM_KILLFOCUS: un'altra applicazione davanti
        ok("con un'altra applicazione davanti la casella del nome resta, senza cursore", w.vedi(NOME) == senza)
        w.post(0x7, 0, 0)  # WM_SETFOCUS
        ok("tornando nella finestra il cursore torna nella casella del nome", w.vedi(NOME) == con)
        w.tasto(ESC)

    @blocco
    def cursore_menu_di_windows():
        vuota(); w.testo("ab"); c = dove_cursore()
        w.post(0x211, 0, 0); time.sleep(0.3)  # WM_ENTERMENULOOP: il menu di sistema, senza aprirlo davvero
        ok("menu di sistema aperto: il campo non ha il cursore", senza_cursore(c))
        w.post(0x212, 0, 0)
        ok("menu di sistema chiuso: il cursore torna", w.vedi(CAMPO) == rif["ab"])

    # la cartella di prova sul disco
    def sul_disco(*nome):
        return os.path.join(PROVE_DIR, "casella", *nome)

    def arriva(f):
        """Il file o la cartella compare entro 3 s: la rinomina la fa un thread."""
        for _ in range(30):
            if os.path.exists(f):
                return True
            time.sleep(0.1)
        return False

    def rimetti(nuovo, vecchio):
        """Il nome di prima; a finestra aperta si aspetta che rilegga (chiusa, da riapri(), non serve)."""
        if os.path.exists(nuovo):
            os.rename(nuovo, vecchio)
            if w.h:
                time.sleep(1.0)

    if finti:
        @blocco
        def cursore_menu_a_comparsa():
            vuota(); w.testo("ab"); c = dove_cursore()
            w.post(U.RegisterWindowMessageW("z-f-dev.menu"), 0, lp(100, 100)); time.sleep(0.8)
            ok("finti: menu a comparsa aperto (il launcher): il campo non ha il cursore", senza_cursore(c))
            time.sleep(4.0)
            ok("finti: menu a comparsa chiuso: il cursore torna", w.vedi(CAMPO) == rif["ab"])

        @blocco
        def cursore_menu_completo():
            vuota(); w.testo("ab"); c = dove_cursore()
            # Maiusc+F10: il menu completo, che la shell prepara con calma
            with w.premuti([SHIFT]):
                U.SendMessageTimeoutW(w.h, 0x104, 0x79, 1, 2, 3000, ctypes.byref(ctypes.c_size_t()))
            w.post(0, 0, 0)
            fine = time.monotonic() + 8
            aperto = senza_cursore(c)
            while not aperto and time.monotonic() < fine:
                aperto = senza_cursore(c)
            ok("finti: menu completo di Windows aperto: il campo non ha il cursore", aperto)
            time.sleep(4.5)
            ok("finti: menu completo di Windows chiuso: il cursore torna", w.vedi(CAMPO) == rif["ab"])

    # l'altra lista: "o" lascia solo "sotto", che resta nell'anteprima
    @blocco
    def cursore_altra_lista():
        vuota(); time.sleep(0.5); w.testo("o"); time.sleep(1.0); c = dove_cursore()
        w.con([], TAB)
        ok("tasti all'anteprima: il campo della lista non ha il cursore", senza_cursore(c))
        w.testo("yx"); cpv = dove_cursore(CAMPO_PV); w.con([], TAB)
        ok("tasti alla lista: il campo dell'anteprima non ha il cursore", senza_cursore(cpv, CAMPO_PV))
        w.con([], TAB); w.tasto(BACK); w.tasto(BACK); w.con([], TAB)

    if finti:
        appunti(w, blocco, ok, vuota, campo, fuori, rif, registro)

    # 10. il pannello F12 sopra il campo non c'è qui; cambio di scheda con Ctrl+Tab
    @blocco
    def schede():
        vuota()
        w.con([CTRL], ord("T")); time.sleep(0.8)
        w.con([CTRL], TAB); time.sleep(0.8)
        w.testo("ab"); campo(); w.tasto(HOME)
        w.con([CTRL], TAB); time.sleep(0.8)
        ok("cambio di scheda: il campo dell'altra non è una casella", w.vedi(CAMPO) == rif[""])
        w.con([CTRL], TAB); time.sleep(0.8)
        w.testo("c")
        ok("tornando la casella non c'è più: c va in fondo (abc)", w.vedi(CAMPO) == rif["abc"])
        vuota(); w.con([CTRL], ord("W")); time.sleep(0.8)

    # 11. l'anteprima di una cartella ha la sua casella (il cursore della lista sta su "sotto")
    @blocco
    def casella_anteprima():
        vuota(); time.sleep(1.0)
        pv0 = w.resta(CAMPO_PV)
        w.con([], TAB); w.testo("yx"); rpv = w.vedi(CAMPO_PV)
        # lo stesso campo senza cursore (a menu aperto): com'è quando i tasti sono alla lista
        w.tasto(APPS); senza = w.vedi(CAMPO_PV); w.tasto(ESC); w.tasto(ESC); w.con([], TAB)
        w.lontano(); w.clic(1145, Y_CAMPO)
        l0 = w.resta(LISTA)  # dopo il clic: coi tasti all'anteprima il cursore della lista si disegna diverso
        w.testo("x"); w.tasto(LEFT); w.aspetta_letti(); w.testo("y")
        ok("anteprima: la casella, la lista principale ferma", w.resta(LISTA) == l0 and w.resta(CAMPO) == rif[""])
        fuori()
        ok("anteprima: la sinistra scrive prima della x (yx)", w.vedi(CAMPO_PV) == senza and senza != pv0 and senza != rpv)
        w.lontano(); w.clic(1145, Y_CAMPO); w.tasto(HOME); campo()
        w.testo("ab"); fuori()
        ok("dall'anteprima al campo della lista: ab va nella lista", w.vedi(CAMPO) == rif["ab"])

    @blocco
    def tab_toglie_la_casella():
        anteprima(); r_q = dalla_pv(w, "yxq")
        anteprima(); dalla_pv(w, "yx"); w.con([], TAB)
        w.lontano(); w.clic(1145, Y_CAMPO); w.tasto(HOME); w.con([], TAB); w.con([], TAB); w.testo("q")
        ok("Tab toglie la casella dell'anteprima: q va in fondo", disegnato(r_q) and w.vedi(CAMPO_PV) == r_q)

    def riapri(*a_finestra_chiusa, cartella=None, impostazioni=IMPOSTAZIONI):
        """La finestra da capo nella cartella di prova (o in cartella), con le impostazioni di partenza (o quelle
        date): dopo un gesto che è passato. Con delle funzioni le chiama mentre la finestra è chiusa: i file rimessi
        a posto li trova all'apertura."""
        w.chiudi()
        w.h = None
        for f in a_finestra_chiusa:
            f()
        scrivi_dati("impostazioni.txt", impostazioni)  # dopo la chiusura, che può salvarle
        w.apri(os.path.abspath(exe), cartella or sul_disco())

    def ctrl_clic(x, y):
        w.post(0x200, 8, lp(x, y))
        w.post(0x201, 9, lp(x, y))
        w.post(0x202, 8, lp(x, y))  # MK_CONTROL anche al rilascio: è lì che un preferito si apre

    def centrale(x, y):
        w.post(0x200, 0, lp(x, y))
        w.post(0x207, 0x10, lp(x, y))
        w.post(0x208, 0, lp(x, y))

    def sulla_riga_due():
        """Il cursore sulla seconda riga (un file): «sotto», in cima, resta libera da cliccare."""
        anteprima(); w.tasto(DOWN); w.assesta("riga due", 0.5)

    def in_sotto():
        """In «sotto» col cursore su abx.txt: ← e ↑ hanno dove andare."""
        anteprima(); w.tasto(ENTER); w.assesta("sotto", 0.8)

    def con_avanti():
        """Di nuovo su, dopo essere stati in «sotto» e tornati indietro: → ha dove andare."""
        anteprima(); w.tasto(ENTER); w.assesta("sotto", 0.8); w.con([ALT], LEFT); w.assesta("tornati", 0.8)

    def due_schede():
        """Due schede sulla cartella di prova, la seconda attiva col cursore su un file."""
        anteprima(); w.con([CTRL], ord("T")); w.assesta("due schede", 0.8); sulla_riga_due()

    def rilascio(punto, tasto=1):
        """L'effetto del file di fuori tenuto sopra punto (0 nessuno, 1 copia, 2 sposta, 4 collega), più 1."""
        r = ctypes.c_size_t()
        u = ctypes.windll.user32
        u.SendMessageTimeoutW(w.h, u.RegisterWindowMessageW("z-f-dev.prova-rilascio"), tasto, lp(*punto), 2, 3000,
                              ctypes.byref(r))
        return r.value

    @blocco
    def trascinare_sulla_voce_in_rinomina():
        anteprima()
        prima = rilascio(RIGA_SOTTO_TIPO), rilascio(RIGA_SOTTO_TIPO, 2)
        w.tasto(F2); w.testo("x"); w.aspetta_letti()
        casella = rilascio(RIGA_SOTTO_TIPO), rilascio(RIGA_SOTTO_TIPO, 2)
        altra = rilascio((720, 137))
        ok("trascinare sulla cartella con la casella del nome aperta: divieto, col sinistro e col destro (sulle altre "
           "righe no)", prima == (3, 3) and casella == (1, 1) and altra == 3, "%s %s %s" % (prima, casella, altra))
        riapri()

    @blocco
    def centrale_sulla_voce_in_rinomina():
        anteprima(); schede = w.resta(SCHEDE); w.tasto(F2); w.testo("nuovo4"); w.aspetta_letti()
        w.lontano(); centrale(*RIGA_SOTTO_TIPO); time.sleep(1.0)
        nuovo = sul_disco("nuovo4")
        ok("un nome valido: il clic centrale sulla riga della cartella che si rinomina non apre una scheda col nome di prima",
           arriva(nuovo) and w.resta(SCHEDE) == schede)
        riapri(lambda: rimetti(nuovo, sul_disco("sotto")))

    # su ciò che si sta rinominando (o dentro) una scheda nascerebbe col nome di prima, da qualunque parte la si
    # chieda (revisione del 198)
    @blocco
    def centrale_sul_preferito_della_voce_in_rinomina():
        anteprima(); schede = w.resta(SCHEDE); w.tasto(F2); w.testo("nuovo5"); w.aspetta_letti()
        w.lontano(); centrale(*PREFERITO); time.sleep(1.0)
        nuovo = sul_disco("nuovo5")
        ok("un nome valido: il clic centrale sul preferito della cartella che si rinomina non apre una scheda",
           arriva(nuovo) and w.resta(SCHEDE) == schede)
        riapri(lambda: rimetti(nuovo, sul_disco("sotto")))

    @blocco
    def centrale_col_nome_non_cambiato():
        anteprima(); schede = w.resta(SCHEDE); w.tasto(F2); w.aspetta_letti()
        w.lontano(); centrale(*RIGA_SOTTO_TIPO); time.sleep(1.0)
        ok("F2 senza scrivere: il clic centrale sulla riga della cartella apre la scheda", w.resta(SCHEDE) != schede)
        riapri()

    @blocco
    def centrale_sulla_voce_in_rinomina_nell_anteprima():
        dentro = sul_disco("sotto", "dentro")
        os.makedirs(dentro, exist_ok=True)
        time.sleep(1.0)
        anteprima(); schede = w.resta(SCHEDE)
        w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.testo("nuovo7"); w.aspetta_letti()
        w.lontano(); centrale(*RIGA_PV_TIPO); time.sleep(1.0)
        ok("nell'anteprima, un nome valido: il clic centrale sulla riga della cartella che si rinomina non apre una scheda",
           arriva(sul_disco("sotto", "nuovo7")) and w.resta(SCHEDE) == schede)
        riapri(lambda: rimetti(sul_disco("sotto", "nuovo7"), dentro))
        anteprima(); schede = w.resta(SCHEDE)
        w.con([], TAB); w.tasto(HOME); rinomina_rimasta()
        w.lontano(); centrale(*RIGA_PV_TIPO); time.sleep(1.0)
        ok("nell'anteprima, un nome non valido: il clic centrale lo annulla e apre la scheda", w.resta(SCHEDE) != schede)
        riapri(lambda: os.rmdir(dentro))

    @blocco
    def centrale_sulla_destinazione_dentro_la_voce_in_rinomina():
        link = sul_disco() + "-dentro"
        shutil.rmtree(link, ignore_errors=True)
        os.makedirs(os.path.join(link, "dentro"))
        open(os.path.join(link, "dentro", "uno.txt"), "w").close()
        collega(os.path.join(link, "z.lnk"), os.path.join(link, "dentro", "uno.txt"))
        apri_con_destinazione(link)
        w.post(0x200, 0, lp(*VUOTO)); schede = w.resta(SCHEDE)
        w.tasto(F2); w.testo("nuovo6"); w.aspetta_letti()
        w.lontano(); centrale(*DESTINAZIONE); time.sleep(1.0)
        nuovo = os.path.join(link, "nuovo6")
        ok("un nome valido: il clic centrale su una destinazione dentro la cartella che si rinomina non apre una scheda",
           arriva(nuovo) and w.resta(SCHEDE) == schede)
        riapri()

    if finti:
        def quanti(testo):
            return registro_letto(registro).count("avviso " + testo)

        def azzera():
            registro_azzera(registro)

        # la voce in rinomina rinominata o eliminata da fuori
        SPARITA = "Nome non applicato: la voce non c'è più"

        def scrivi_sulla_riga_due():
            sulla_riga_due(); w.tasto(F2); w.testo("x"); w.aspetta_letti()
            return w.resta(NOME2)

        @blocco
        def voce_rinominata_da_fuori():
            casella = scrivi_sulla_riga_due(); azzera()
            os.rename(sul_disco("ab cd.txt"), sul_disco("ab cd-fuori.txt")); time.sleep(1.5)
            ok("finti: la voce in rinomina rinominata da fuori: l'avviso", quanti(SPARITA) == 1 and w.resta(NOME2) != casella)
            rimetti(sul_disco("ab cd-fuori.txt"), sul_disco("ab cd.txt"))

        @blocco
        def voce_eliminata_da_fuori():
            scrivi_sulla_riga_due(); azzera()
            os.remove(sul_disco("ab cd.txt")); time.sleep(1.5)
            ok("finti: la voce in rinomina eliminata da fuori: l'avviso", quanti(SPARITA) == 1)
            open(sul_disco("ab cd.txt"), "w").close(); time.sleep(1.0)

        @blocco
        def voce_dell_anteprima_rinominata_da_fuori():
            anteprima(); w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.testo("x"); w.aspetta_letti(); azzera()
            os.rename(sul_disco("sotto", "abx.txt"), sul_disco("sotto", "abx-fuori.txt")); time.sleep(1.5)
            ok("finti: nell'anteprima, la voce in rinomina rinominata da fuori: l'avviso", quanti(SPARITA) == 1)
            rimetti(sul_disco("sotto", "abx-fuori.txt"), sul_disco("sotto", "abx.txt"))

        @blocco
        def voce_oltre_il_taglio_della_rilettura():
            tanti = sul_disco() + "-tanti"
            shutil.rmtree(tanti, ignore_errors=True)
            os.makedirs(os.path.join(tanti, "dentro"))
            for i in range(4999):  # l'anteprima legge 5000 voci: con due in più l'ultima resta fuori
                open(os.path.join(tanti, "dentro", "f%04d" % i), "w").close()
            riapri(cartella=tanti)
            time.sleep(1.5)
            w.con([], TAB); w.tasto(END); w.tasto(F2); w.testo("x"); w.aspetta_letti(); azzera()
            for n in ("0000", "0001"):
                open(os.path.join(tanti, "dentro", n), "w").close()
            time.sleep(2.0)
            ok("finti: la voce in rinomina oltre il punto dove la rilettura si ferma: non si dice che non c'è",
               quanti(SPARITA) == 0 and quanti("Nome non applicato: l'anteprima è cambiata") == 1)
            riapri()
            shutil.rmtree(tanti, ignore_errors=True)

        @blocco
        def voce_che_resta_senza_avviso():
            casella = scrivi_sulla_riga_due(); righe = w.resta(LISTA); azzera()
            open(sul_disco("zzz-nuovo.txt"), "w").close(); time.sleep(1.5)
            ok("finti: la cartella riletta con la voce ancora lì: la casella resta, senza avviso",
               w.resta(LISTA) != righe and w.resta(NOME2) == casella and quanti(SPARITA) == 0)
            w.tasto(ESC); azzera()
            os.rename(sul_disco("ab cd.txt"), sul_disco("ab cd-fuori.txt")); time.sleep(1.5)
            ok("finti: annullata, poi la voce rinominata da fuori: nessun avviso", quanti(SPARITA) == 0)
            rimetti(sul_disco("ab cd-fuori.txt"), sul_disco("ab cd.txt"))
            os.remove(sul_disco("zzz-nuovo.txt")); time.sleep(1.0)

        # la casella nell'anteprima e un cambio da fuori: la stessa cartella riletta non avvisa e la casella resta;
        # l'anteprima che passa ad altro, o si chiude, la toglie con un avviso
        @blocco
        def anteprima_cambiata_da_fuori():
            anteprima(); w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.testo("x"); w.aspetta_letti()
            casella, righe = w.resta(NOME_PV), w.resta(ANTEPRIMA); azzera()
            nuovo = sul_disco("sotto", "zzz-nuovo.txt")
            open(nuovo, "w").close(); time.sleep(1.5)
            ok("finti: la cartella dell'anteprima riletta: la casella resta, senza avviso",
               w.resta(ANTEPRIMA) != righe and w.resta(NOME_PV) == casella and quanti("Nome non") == 0)
            w.tasto(ESC); os.remove(nuovo); time.sleep(1.0)
            anteprima(); w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.testo("x"); w.aspetta_letti(); azzera()
            os.rename(sul_disco("sotto"), sul_disco("sotto-mossa")); time.sleep(1.5)
            ok("finti: la cartella dell'anteprima cambiata da fuori: la casella va via con un avviso",
               aperte() == 0 and quanti("Nome non applicato") == 1)
            riapri()
            os.rename(sul_disco("sotto-mossa"), sul_disco("sotto"))

        @blocco
        def anteprima_senza_spazio():
            anteprima(); w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.testo("x"); w.aspetta_letti(); azzera()
            in_fondo(w.h, 620); time.sleep(1.5)
            ok("finti: la finestra ristretta da fuori finché l'anteprima non ci sta: un avviso",
               aperte() == 0 and quanti("Nome non applicato: l'anteprima è chiusa") == 1)
            riapri()

        @blocco
        def confermata_dall_utente_senza_avviso():
            sulla_riga_due(); w.tasto(F2); w.testo("nuovo3"); azzera(); w.tasto(ENTER)
            nuovo = sul_disco("nuovo3.txt")
            fatta = arriva(nuovo)
            time.sleep(1.0)  # la rilettura
            ok("finti: confermata con Invio: nessun avviso", fatta and quanti(SPARITA) == 0)
            rimetti(nuovo, sul_disco("ab cd.txt"))

        # I comandi che danno il percorso alla shell, mentre la voce si rinomina e ha ancora il nome di prima (prompt 211).
        # Un «lento» nel nuovo nome fa aspettare la rinomina 3 s prima di spostare (finti.py)
        def rinomina_lenta():
            sulla_riga_due(); w.tasto(F2); w.testo("lento"); w.aspetta_letti(); w.tasto(ENTER); w.aspetta_letti()

        def menu_completo():
            """Maiusc+F10: il menu completo di Windows, che la copia finta tiene «aperto» 4 secondi."""
            with w.premuti([SHIFT]):
                U.SendMessageTimeoutW(w.h, 0x104, 0x79, 1, 2, 3000, ctypes.byref(ctypes.c_size_t()))
            w.post(0, 0, 0)

        @blocco
        def apri_con_con_la_voce_in_rinomina():
            sulla_riga_due(); azzera(); w.tasto(APPS); w.tasto(DOWN); w.tasto(ENTER); time.sleep(0.5)
            ok("finti: «Apri con» senza rinomine: parte, sulla voce", registro_voci(registro, "verbo") == ["openas ab cd.txt"])
            riapri()
            rinomina_lenta(); azzera(); w.tasto(APPS); w.tasto(DOWN); w.tasto(ENTER); time.sleep(0.5)
            parti, detto_una = registro_voci(registro, "verbo"), quanti(IN_CORSO)
            time.sleep(3.5)
            ok("finti: «Apri con» sulla voce che si sta rinominando: non parte col nome di prima, e lo dice",
               parti == [] and detto_una == 1, "%s; avvisi %d" % (", ".join(parti), detto_una))
            riapri(lambda: rimetti(sul_disco("lento.txt"), sul_disco("ab cd.txt")))

        @blocco
        def menu_completo_con_la_voce_in_rinomina():
            sulla_riga_due(); azzera(); menu_completo(); time.sleep(0.8)
            ok("finti: il menu completo senza rinomine: parte", len(registro_voci(registro, "menu-completo")) == 1)
            time.sleep(4.5)
            riapri()
            rinomina_lenta(); azzera(); menu_completo(); time.sleep(0.8)
            parte, detto_una = registro_voci(registro, "menu-completo"), quanti(IN_CORSO)
            time.sleep(3.5)
            ok("finti: il menu completo sulla voce che si sta rinominando: non parte col nome di prima, e lo dice",
               parte == [] and detto_una == 1)
            riapri(lambda: rimetti(sul_disco("lento.txt"), sul_disco("ab cd.txt")))

        # «Rinomina» del menu completo di Windows: la voce è sparita (nascosta da un filtro o cambiata da fuori) quando il
        # comando arriva, e senza un avviso non si saprebbe perché non succede niente (prompt 211)
        @blocco
        def rinomina_del_menu_completo_su_una_voce_sparita():
            flag = os.path.join(os.path.dirname(registro), "rinomina-menu.flag")
            open(flag, "w").close()
            try:
                sulla_riga_due(); azzera(); menu_completo(); time.sleep(4.8)
                ok("finti: «Rinomina» del menu completo con la voce ancora lì: la casella si apre, senza avviso",
                   aperte() == 1 and quanti("Impossibile rinominare") == 0)
                w.tasto(ESC); riapri()
                sulla_riga_due(); azzera(); menu_completo(); time.sleep(0.8)
                os.rename(sul_disco("ab cd.txt"), sul_disco("ab cd-fuori.txt")); time.sleep(4.5)
                ok("finti: «Rinomina» del menu completo su una voce sparita nel frattempo: un avviso col nome",
                   quanti("Impossibile rinominare ab cd.txt: la voce non c'è più") == 1 and aperte() == 0)
            finally:
                os.remove(flag)
                riapri(lambda: rimetti(sul_disco("ab cd-fuori.txt"), sul_disco("ab cd.txt")))

        @blocco
        def rinomina_del_menu_completo_in_un_gruppo_chiuso():
            # la voce c'è e passa i filtri, ma il suo gruppo è chiuso: il perché è quello, non il filtro (revisione del 211)
            flag = os.path.join(os.path.dirname(registro), "rinomina-menu.flag")
            viste = salva_dati("viste.txt")
            try:
                riapri(lambda: scrivi_dati("viste.txt", sul_disco().lower() + "\tdettagli\ttipo\n"))
                w.tasto(HOME); w.tasto(DOWN); w.aspetta_letti()  # la prima voce del secondo gruppo, "ab cd.txt"
                open(flag, "w").close()
                azzera(); menu_completo(); time.sleep(0.8)
                w.lontano(); w.clic(*TESTA_SECONDO_GRUPPO); time.sleep(4.5)
                ok("finti: «Rinomina» del menu completo su una voce in un gruppo chiuso: l'avviso dice del gruppo",
                   quanti("Impossibile rinominare ab cd.txt: è in un gruppo chiuso") == 1 and aperte() == 0)
            finally:
                if os.path.exists(flag):
                    os.remove(flag)
                riapri(viste)

        # Una cartella con la distinzione delle maiuscole: «a.txt» e «A.txt» sono due file, e il nome scritto uguale
        # vince su quello che differisce solo per le maiuscole (revisione del 211)
        def due_casse(*nomi):
            """La cartella di prova con la distinzione, rifatta, con dentro un file per nome che contiene il suo nome."""
            d = os.path.join(PROVE_DIR, "casella-casse")
            shutil.rmtree(d, ignore_errors=True)
            os.makedirs(d)
            subprocess.run(["fsutil", "file", "setCaseSensitiveInfo", d, "enable"], check=True, capture_output=True)
            for n in nomi:
                with open(os.path.join(d, n), "w") as t:
                    t.write(n)
            return d

        def contiene(f):
            if not arriva(f):
                return None
            with open(f) as t:
                return t.read()

        @blocco
        def select_tra_due_nomi_che_differiscono_per_le_maiuscole():
            presi = []
            for n in ("a.txt", "A.txt"):
                d = due_casse("A.txt", "a.txt")
                riapri(cartella="/select," + os.path.join(d, n))
                w.tasto(F2); w.testo("c"); w.aspetta_letti(); w.tasto(ENTER)
                presi.append(contiene(os.path.join(d, "c.txt")))
                time.sleep(0.8)
            ok("finti: /select tra «a.txt» e «A.txt»: la voce è quella col nome scritto uguale (F2 rinomina lei)",
               presi == ["a.txt", "A.txt"], str(presi))
            riapri()

        @blocco
        def cursore_sul_nome_nuovo_tra_due_maiuscole():
            d = due_casse("A.txt", "b.txt")
            riapri(cartella=d)
            w.tasto(END); w.tasto(F2); w.testo("a"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            w.tasto(F2); w.testo("c"); w.aspetta_letti(); w.tasto(ENTER)
            preso = contiene(os.path.join(d, "c.txt"))
            ok("finti: rinominato in «a.txt» dove c'è «A.txt»: il cursore va sulla voce rinominata, non sull'altra",
               preso == "b.txt" and os.path.exists(os.path.join(d, "A.txt")), str(preso))
            riapri()

        @blocco
        def cursore_dopo_una_rinomina_di_sole_maiuscole():
            riapri()
            w.tasto(END); w.tasto(F2); w.testo("ZZ"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            nomi = os.listdir(sul_disco())
            w.tasto(F2); w.testo("c"); w.aspetta_letti(); w.tasto(ENTER)
            ok("finti: rinominata solo nelle maiuscole: il cursore resta sulla voce (F2 rinomina lei)",
               "ZZ.txt" in nomi and arriva(sul_disco("c.txt")) and not os.path.exists(sul_disco("zz.txt")))
            time.sleep(0.8)
            riapri(lambda: rimetti(sul_disco("c.txt"), sul_disco("zz.txt")))

        @blocco
        def rinomina_del_menu_completo_con_un_omonimo_per_le_maiuscole():
            flag = os.path.join(os.path.dirname(registro), "rinomina-menu.flag")
            d = due_casse("A.txt", "a.txt")
            try:
                riapri(cartella=d)
                w.tasto(HOME); w.tasto(DOWN); azzera(); w.tasto(APPS); w.tasto(DOWN); w.tasto(ENTER); time.sleep(0.5)
                nome = (registro_voci(registro, "verbo") or ["openas ?"])[0][len("openas "):]  # la seconda voce
                open(flag, "w").close()
                azzera(); menu_completo(); time.sleep(0.8)
                os.remove(os.path.join(d, nome)); time.sleep(4.5)
                ok("finti: «Rinomina» del menu completo su una voce sparita con un omonimo per le maiuscole: un avviso, "
                   "non la casella sull'altro",
                   quanti("Impossibile rinominare %s: la voce non c'è più" % nome) == 1 and aperte() == 0, nome)
            finally:
                if os.path.exists(flag):
                    os.remove(flag)
                riapri()

        # Gli altri comandi che partono dal nome di prima (revisione del 211): la rinomina col «fermo» nel nome dura finché
        # la prova non la lascia andare
        IN_CORSO = "Rinomina in corso"

        def fatti():
            """Ciò che i comandi hanno fatto: il registro senza gli avvisi e i menu chiusi."""
            return [r for r in registro_righe(registro) if not r.startswith("avviso ") and r != "menu chiuso"]

        def rinomina_ferma():
            w.tasto(F2); w.testo("r-fermo"); w.aspetta_letti(); w.tasto(ENTER); w.aspetta_letti()

        def trascina_riga_due():
            w.lontano()
            w.post(0x200, 0, lp(300, 137)); w.post(0x201, 1, lp(300, 137))
            w.post(0x200, 1, lp(360, 220)); w.post(0x202, 0, lp(360, 220))

        def comandi_sui_file():
            """Copia, Taglia, Maiusc+Canc, Proprietà, Copia percorso, Canc e il trascinamento della voce selezionata."""
            w.con([CTRL], ord("C")); w.con([CTRL], ord("X")); w.con([SHIFT], DEL); w.con([ALT], ENTER)
            w.con([CTRL, SHIFT], ord("C")); time.sleep(0.6)  # «testo» lo scrive un thread: la riga dopo si perderebbe
            w.tasto(DEL); trascina_riga_due(); time.sleep(1.0)

        @blocco
        def comandi_sulla_voce_in_rinomina():
            sulla_riga_due(); azzera(); comandi_sui_file()
            senza = fatti()
            ok("finti: Copia, Taglia, Elimina, Proprietà, Copia percorso e trascinamento senza rinomine: partono (%s)",
               len(senza) == 7, "; ".join(senza))
            riapri()
            sulla_riga_due(); rinomina_ferma(); azzera(); comandi_sui_file()
            fatto, avvisi = fatti(), quanti(IN_CORSO)
            ok("finti: gli stessi sulla voce che si sta rinominando: nessuno parte col nome di prima (%s)", not fatto,
               "; ".join(fatto))
            ok("finti: ...e ognuno, il trascinamento compreso, lo dice (%s avvisi)", avvisi == 7, avvisi)
            w.tasto(F2)
            ok("finti: F2 sulla voce che si sta rinominando: la casella non si riapre sul nome di prima", aperte() == 0)
            # il trascinamento col destro rifiutato: il rilascio non apre il menu di ciò che sta sotto
            w.tasto(ESC); w.lontano(); w.post(0x200, 0, lp(*VUOTO)); prima = w.resta(LISTA)
            w.post(0x200, 0, lp(300, 137)); w.post(0x204, 2, lp(300, 137))
            w.post(0x200, 2, lp(500, 215)); w.post(0x205, 0, lp(500, 215))
            time.sleep(0.8); w.post(0x200, 0, lp(*VUOTO))
            ok("finti: ...e trascinata col destro, al rilascio non si apre il menu di un'altra voce", w.resta(LISTA) == prima)
            # il destro premuto durante il trascinamento col sinistro, poi rifiutato: nemmeno il suo rilascio apre niente
            w.lontano(); w.post(0x201, 1, lp(300, 137)); w.post(0x204, 3, lp(300, 137))
            w.post(0x200, 3, lp(500, 215)); w.post(0x205, 1, lp(500, 215)); w.post(0x202, 0, lp(500, 215))
            time.sleep(0.8); w.post(0x200, 0, lp(*VUOTO))
            ok("finti: ...e il destro premuto mentre si trascina col sinistro non apre un menu", w.resta(LISTA) == prima)
            w.tasto(ESC); lascia_andare(); arriva(sul_disco("r-fermo.txt"))
            riapri(lambda: rimetti(sul_disco("r-fermo.txt"), sul_disco("ab cd.txt")))

        def in_sotto_a_destra(ferma):
            """Due riquadri, a destra (attivo) dentro «sotto»; con ferma, a sinistra «sotto» si sta rinominando."""
            anteprima(); w.con([ALT, SHIFT], RIGHT); w.assesta("due riquadri", 1.5)
            w.tasto(HOME); w.tasto(ENTER); w.assesta("sotto a destra", 1.0)
            if ferma:
                w.tasto(F6); w.assesta("riquadro sinistro", 0.5); w.tasto(HOME); rinomina_ferma(); w.tasto(F6)
                w.assesta("riquadro destro", 0.5)

        def menu_sfondo(su):
            """Il menu dello sfondo del riquadro di destra, e la su-esima voce dal fondo."""
            w.lontano(); w.destro(900, 600)
            for _ in range(su):
                w.tasto(UP)
            w.tasto(ENTER); time.sleep(0.5)

        def nella_cartella(*nome):
            return os.path.exists(sul_disco(*nome))

        def comandi_sulla_cartella():
            """I comandi sulla cartella aperta (e sulla voce del cursore dentro di lei): che cosa è partito, per nome."""
            flag = os.path.join(os.path.dirname(registro), "incolla.flag")
            open(flag, "w").close()
            note = set(w.mie())
            try:
                azzera()
                w.con([CTRL, SHIFT], ord("C")); time.sleep(0.6)
                w.con([CTRL], ord("C")); w.tasto(DEL); w.con([ALT], ENTER)
                w.con([CTRL], ord("V")); w.con([ALT], ord("C")); w.con([CTRL], ord("D")); time.sleep(0.8)
                menu_sfondo(3)  # «Apri terminale qui»
                menu_sfondo(2)  # «Proprietà» della cartella
                w.con([CTRL], ord("N")); nuova = w.altra_finestra(note)
                if nuova:
                    U.PostMessageW(nuova, 0x10, 0, 0); time.sleep(0.8)
                for k in "NF":  # la cosa nuova si apre in rinomina: Esc la lascia col suo nome
                    w.con([CTRL, SHIFT], ord(k)); time.sleep(1.2); w.tasto(ESC); time.sleep(0.3)
            finally:
                os.remove(flag)
            partiti = [r.split(" ")[0] for r in fatti()]
            if any(r.startswith("avviso ") and "preferiti" in r for r in registro_righe(registro)):
                partiti.append("preferito")
            if nuova:
                partiti.append("finestra")
            return partiti

        def nuovi_in(*cartella):
            return [n for n in ("Nuova cartella", "Nuovo file.txt") if nella_cartella(*cartella, n)]

        def togli_nuovi():
            for n in ("Nuova cartella", "Nuovo file.txt"):
                p = sul_disco("sotto", n)
                if os.path.isdir(p):
                    os.rmdir(p)
                elif os.path.exists(p):
                    os.remove(p)

        SULLA_CARTELLA = ["testo", "appunti", "cestino", "verbo", "incolla", "confronta-con", "terminale",
                          "proprieta-cartella", "preferito", "finestra"]

        @blocco
        def comandi_sulla_cartella_in_rinomina():
            in_sotto_a_destra(False)
            partiti, creati = comandi_sulla_cartella(), nuovi_in("sotto")
            ok("finti: i comandi sulla cartella aperta senza rinomine: partono tutti, Nuova cartella e Nuovo file compresi (%s)",
               sorted(partiti) == sorted(SULLA_CARTELLA) and len(creati) == 2, "; ".join(partiti + creati))
            riapri(togli_nuovi, lambda: scrivi_dati("preferiti.txt", sul_disco("sotto") + "\n"))
            in_sotto_a_destra(True)
            partiti = comandi_sulla_cartella()
            n = quanti(IN_CORSO)
            ok("finti: ...e ognuno dei dodici lo dice (%s avvisi)", n == 12, n)
            altri = [p for p in partiti if p not in ("terminale", "finestra")]
            ok("finti: gli stessi con la cartella aperta in rinomina dall'altro riquadro: nessuno parte (%s)", not altri,
               "; ".join(altri))
            ok("finti: il terminale sulla cartella che si sta rinominando non parte", "terminale" not in partiti)
            ok("finti: «Nuova finestra» sulla cartella che si sta rinominando non si apre", "finestra" not in partiti)
            lascia_andare(); arriva(sul_disco("r-fermo")); time.sleep(1.0)
            creati = nuovi_in("r-fermo")
            ok("finti: Nuova cartella e Nuovo file nella cartella che si sta rinominando non si creano (%s)", not creati,
               "; ".join(creati))

            def rimetti_sotto():
                rimetti(sul_disco("r-fermo"), sul_disco("sotto"))
                togli_nuovi()
                scrivi_dati("preferiti.txt", sul_disco("sotto") + "\n")
            riapri(rimetti_sotto)

        @blocco
        def esegui_nella_cartella_in_rinomina():
            def esegui():
                azzera(); w.con([CTRL], ord("P")); w.testo("where x"); time.sleep(1.5); w.tasto(ENTER); time.sleep(0.8)
                partiti = [r.split(" ")[0] for r in fatti()]
                w.con([CTRL], ord("A")); w.con([CTRL], ord("C")); time.sleep(0.6)
                restato = "testo where x" in registro_righe(registro)
                return partiti, restato
            in_sotto_a_destra(False)
            partiti, restato = esegui()
            ok("finti: «Esegui» di «Vai a» senza rinomine: parte (%s)", partiti == ["esegui"] and not restato, "; ".join(partiti))
            w.tasto(ESC); w.tasto(ESC)
            riapri()
            in_sotto_a_destra(True)
            partiti, restato = esegui()
            ok("finti: «Esegui» nella cartella che si sta rinominando: non parte, e lo dice (%s)",
               not partiti and quanti(IN_CORSO) == 1, "; ".join(partiti))
            ok("finti: ...e «Vai a» resta aperto col testo scritto, per riprovare", restato)
            lascia_andare(); arriva(sul_disco("r-fermo")); time.sleep(1.5)
            azzera(); w.tasto(ENTER); time.sleep(1.5)
            dove = registro_voci(registro, "esegui")
            ok("finti: ...e a rinomina finita lo stesso Invio parte nella cartella col nome nuovo (%s)",
               dove == [sul_disco("r-fermo")], "; ".join(dove))
            w.tasto(ESC); w.tasto(ESC)
            riapri(lambda: rimetti(sul_disco("r-fermo"), sul_disco("sotto")))

        @blocco
        def esegui_in_attesa_e_rinomina_finita():
            # Invio prima dell'esito, e la rinomina finisce durante l'attesa (al più GOTO_RUN_WAIT_MAX, 1,5 s)
            flag = os.path.join(os.path.dirname(registro), "verifica.flag")
            in_sotto_a_destra(True)
            open(flag, "w").close()
            try:
                azzera(); w.con([CTRL], ord("P")); w.testo("where x"); w.aspetta_letti(); w.tasto(ENTER); w.aspetta_letti()
                lascia_andare(); arriva(sul_disco("r-fermo")); time.sleep(0.4)
            finally:
                os.remove(flag)
            time.sleep(1.0)
            dove = registro_voci(registro, "esegui")
            ok("finti: Invio in attesa della verifica e la rinomina finisce: parte nella cartella col nome nuovo (%s)",
               dove == [sul_disco("r-fermo")], "; ".join(dove))
            w.tasto(ESC); w.tasto(ESC)
            riapri(lambda: rimetti(sul_disco("r-fermo"), sul_disco("sotto")))

        DUE = os.path.join(PROVE_DIR, "casella-due")

        def due_cartelle():
            shutil.rmtree(DUE, ignore_errors=True)
            for n in ("primo", "secondo"):
                os.makedirs(os.path.join(DUE, n))
            open(os.path.join(DUE, "primo", "solo.txt"), "w").close()

        def confronta_le_due():
            """Le due cartelle selezionate e «Confronta» dal menu: la finestra del confronto, o None."""
            note = set(w.mie())
            w.con([CTRL], ord("A")); w.tasto(APPS); w.tasto(DOWN); w.tasto(ENTER)
            return w.altra_finestra(note)

        @blocco
        def confronto_con_la_cartella_in_rinomina():
            riapri(due_cartelle, cartella=DUE)
            w.tasto(HOME); rinomina_ferma(); azzera()
            nuova = confronta_le_due()
            ok("finti: «Confronta» con una delle due cartelle che si sta rinominando: la finestra non si apre, e lo dice",
               not nuova and quanti(IN_CORSO) == 1)
            if nuova:
                U.PostMessageW(nuova, 0x10, 0, 0)
            w.tasto(ESC); lascia_andare(); arriva(os.path.join(DUE, "r-fermo"))
            riapri()

        @blocco
        def copia_del_confronto_con_la_voce_in_rinomina():
            def scelta(nome):
                """La lista del confronto è arrivata e la voce scelta è primo\\nome: lo dice «Copia percorso». Prima di
                allora HOME non sceglie niente, e Copia → direbbe «Niente di selezionato»."""
                fine = time.monotonic() + 10
                while percorso_copiato() != [os.path.join(DUE, "primo", nome)]:
                    if time.monotonic() > fine:
                        fermati("nel confronto la voce scelta non è %s dopo 10 s" % nome)
                    w.tasto(HOME)

            riapri(due_cartelle, cartella=DUE)
            nuova = confronta_le_due()
            ok("finti: «Confronta» senza rinomine: la finestra si apre", bool(nuova))
            if not nuova:
                riapri()
                return
            prima_h, w.h = w.h, nuova
            try:
                in_fondo(w.h); U.EnableWindow(w.h, False)
                w.tasto(HOME); scelta("solo.txt"); rinomina_ferma(); azzera()
                w.con([CTRL, ALT], RIGHT); time.sleep(1.5)
                copiati = os.listdir(os.path.join(DUE, "secondo"))
                ok("finti: Copia → della voce che si sta rinominando: non copia il nome di prima, e lo dice (%s)",
                   copiati == [] and quanti(IN_CORSO) == 1, copiati)
                lascia_andare(); arriva(os.path.join(DUE, "primo", "r-fermo.txt"))
                scelta("r-fermo.txt")
                w.con([CTRL, ALT], RIGHT)
                ok("finti: ...e a rinomina finita copia col nome nuovo", arriva(os.path.join(DUE, "secondo", "r-fermo.txt")))
                time.sleep(1.0)
                U.PostMessageW(w.h, 0x10, 0, 0); time.sleep(1.0)
            finally:
                w.h = prima_h
            riapri()

        # «Apri percorso file» (linkReveal), dal menu di un collegamento e da quello di un preferito-file
        PERC = os.path.join(PROVE_DIR, "casella-perc")

        def cartella_perc():
            shutil.rmtree(PERC, ignore_errors=True)
            os.makedirs(os.path.join(PERC, "dentro"))
            open(os.path.join(PERC, "a.txt"), "w").close()
            collega(os.path.join(PERC, "z.lnk"), os.path.join(PERC, "dentro"))

        def percorso_dal_collegamento():
            w.lontano(); w.tasto(APPS); w.tasto(DOWN); w.tasto(DOWN); w.tasto(ENTER)

        def percorso_dal_preferito():
            w.lontano(); w.destro(*PREFERITO); w.tasto(DOWN); w.tasto(DOWN); w.tasto(ENTER)

        def apri_percorso(gesto, riga, ferma):
            """La cartella di prova, la voce alla riga (0 la cartella, 1 a.txt) in rinomina se ferma, il cursore su z.lnk
            e il gesto: vero se la lista è cambiata (il cursore è andato sulla destinazione)."""
            def prepara():
                cartella_perc()
                scrivi_dati("preferiti.txt", os.path.join(PERC, "a.txt") + "\t\tfile\n")
            riapri(prepara, cartella=PERC, impostazioni=IMPOSTAZIONI.replace(
                "colonne=tipo,data,dimensione", "colonne=destinazione,tipo").replace("anteprima=1", "anteprima=0"))
            time.sleep(1.0)
            if ferma:
                w.tasto(HOME)
                for _ in range(riga):
                    w.tasto(DOWN)
                rinomina_ferma()
            w.tasto(END); w.post(0x200, 0, lp(*VUOTO)); prima = w.resta(LISTA)
            azzera(); gesto(); time.sleep(1.0); w.post(0x200, 0, lp(*VUOTO))
            cambiata = w.resta(LISTA) != prima
            if ferma:
                lascia_andare()
            return cambiata

        @blocco
        def apri_percorso_file_con_la_destinazione_in_rinomina():
            try:
                ok("finti: «Apri percorso file» di un collegamento senza rinomine: va sulla destinazione",
                   apri_percorso(percorso_dal_collegamento, 0, False))
                ok("finti: «Apri percorso file» verso la cartella che si sta rinominando: non va, e lo dice",
                   not apri_percorso(percorso_dal_collegamento, 0, True) and quanti(IN_CORSO) == 1)
                ok("finti: «Apri percorso file» di un preferito senza rinomine: va sul suo file",
                   apri_percorso(percorso_dal_preferito, 1, False))
                ok("finti: «Apri percorso file» del preferito il cui file si sta rinominando: non va, e lo dice",
                   not apri_percorso(percorso_dal_preferito, 1, True) and quanti(IN_CORSO) == 1)
            finally:
                riapri(lambda: scrivi_dati("preferiti.txt", sul_disco("sotto") + "\n"))

        # Un Ctrl+V il cui testo arriva quando la casella che l'ha chiesto è chiusa e un'altra, allo stesso indirizzo, è
        # aperta (la copia tiene il testo finché la prova non lo lascia andare)
        def tardi(apri, chiudi, riapri_casella):
            """(entrato, scartato): il testo entra nella casella che l'ha chiesto, e non in quella aperta dopo."""
            apri(); w.aspetta_letti(); azzera()
            w.con([CTRL], ord("V")); w.aspetta_letti(); lascia_andare(); time.sleep(0.5)
            entrato = registro_voci(registro, "incollato") == ["cab"]
            chiudi(); w.assesta("tardi chiusa", 0.8)
            apri(); w.con([CTRL], ord("V")); chiudi(); w.assesta("tardi richiusa", 0.8)
            riapri_casella(); time.sleep(0.8); azzera()
            lascia_andare(); time.sleep(0.8)
            return entrato, not registro_voci(registro, "incollato") and quanti(TARDI) == 1

        TARDI = "Testo non incollato: la casella è cambiata"

        @blocco
        def incolla_tardivo_sostituito_o_senza_appunti():
            # la richiesta di prima la sostituisce quella nella casella nuova: niente avviso per lei
            sulla_riga_due(); azzera()
            w.con([CTRL], ord("V")); w.aspetta_letti(); w.tasto(F2); w.con([CTRL], ord("V")); w.aspetta_letti()
            # le copie finte che aspettano sono due, e un via solo a volte le libera entrambe
            lascia_andare(); time.sleep(0.3)
            via = os.environ["ZF_FINTI_VIA"]
            open(via, "w").close(); time.sleep(0.8)
            if os.path.exists(via):
                os.remove(via)
            ok("finti: un Incolla sostituito da uno nella casella nuova non avvisa, e quello nuovo entra",
               registro_voci(registro, "incollato") == ["cab"] and quanti(TARDI) == 0)
            w.tasto(ESC); riapri()
            flag = os.path.join(os.path.dirname(registro), "occupati.flag")
            open(flag, "w").close()
            try:
                sulla_riga_due(); azzera()
                w.con([CTRL], ord("V")); w.aspetta_letti(); w.tasto(F2); w.aspetta_letti(); lascia_andare(); time.sleep(0.8)
                ok("finti: con gli appunti che non si aprono resta il loro avviso (%s)",
                   quanti(TARDI) == 0 and quanti("Impossibile incollare") == 1, ultimo_avviso())
            finally:
                os.remove(flag)
            w.tasto(ESC); riapri()

        @blocco
        def incolla_tardivo_nella_rinomina():
            sulla_riga_due()
            entrato, scartato = tardi(lambda: w.tasto(F2), lambda: w.tasto(ESC), lambda: (w.tasto(DOWN), w.tasto(F2)))
            ok("finti: un Incolla arrivato tardi non entra nella casella del nome aperta dopo (entrato %s, scartato %s)",
               entrato and scartato, (entrato, scartato))
            w.tasto(ESC); riapri()
            anteprima(); w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.con([CTRL], ord("V")); w.tasto(ESC); w.con([], TAB)
            w.tasto(DOWN); w.tasto(F2); time.sleep(0.8); azzera()
            lascia_andare(); time.sleep(0.8)
            ok("finti: ...né quello chiesto nella casella dell'anteprima in quella della lista, e lo dice",
               not registro_voci(registro, "incollato") and quanti(TARDI) == 1 and aperte() == 1)
            w.tasto(ESC); riapri()
            sulla_riga_due(); w.con([CTRL], ord("V")); w.aspetta_letti(); w.tasto(F2); time.sleep(0.8); azzera()
            lascia_andare(); time.sleep(0.8)
            ok("finti: ...e quello chiesto nella lista non filtra sotto la casella aperta dopo, e lo dice",
               quanti(TARDI) == 1 and aperte() == 1)
            w.tasto(ESC); riapri()
            # un nome appena perso col clic fuori tiene il suo avviso
            sulla_riga_due(); w.con([CTRL], ord("V")); w.aspetta_letti(); w.tasto(F2); w.testo("a?b"); w.aspetta_letti()
            azzera(); w.clic(*RIGA2_TIPO); time.sleep(0.5); lascia_andare(); time.sleep(0.8)
            ok("finti: ...e non copre il nome appena perso (%s)",
               quanti(TARDI) == 0 and ultimo_avviso().startswith("Nome non applicato"), ultimo_avviso())
            w.tasto(ESC); riapri()

        @blocco
        def incolla_tardivo_nei_pannelli():
            anteprima()
            entrato, scartato = tardi(lambda: (w.con([CTRL], ord("P")), w.testo("zz")),
                                      lambda: (w.tasto(ESC), w.tasto(ESC)), lambda: (w.con([CTRL], ord("P")), w.testo("zz")))
            ok("finti: ...né in «Vai a» richiuso e riaperto (entrato %s, scartato %s)", entrato and scartato,
               (entrato, scartato))
            w.tasto(ESC); w.tasto(ESC); riapri()
            anteprima()
            entrato, scartato = tardi(lambda: w.con([CTRL], 0xBC), lambda: (w.tasto(ESC), w.tasto(ESC)),
                                      lambda: w.con([CTRL], 0xBC))
            ok("finti: ...né nella ricerca delle opzioni riaperte (entrato %s, scartato %s)", entrato and scartato,
               (entrato, scartato))
            w.tasto(ESC); riapri()
            anteprima()

            def nome_profilo():
                w.con([CTRL, SHIFT], ord("P")); time.sleep(0.5); w.tasto(UP); w.tasto(ENTER); time.sleep(0.3)  # «Salva profilo», in fondo
            entrato, scartato = tardi(nome_profilo, lambda: (w.tasto(ESC), w.tasto(ESC)), nome_profilo)
            ok("finti: ...né nel nome di un profilo richiuso e riaperto (entrato %s, scartato %s)", entrato and scartato,
               (entrato, scartato))
            w.tasto(ESC); w.tasto(ESC); riapri()

        # la cartella cambia senza un clic con la casella della lista aperta (prompt 200)
        CAMBIATA = "Nome non applicato: la cartella è cambiata"
        AVV = (256, 866, 600, 892)  # dove la barra in fondo mostra l'avviso

        def ultimo_avviso():
            righe = registro_voci(registro, "avviso")
            return righe[-1] if righe else ""

        def detto(avviso=CAMBIATA):
            """L'avviso del nome perso, una volta sola e sopra ogni altro della stessa occasione."""
            return quanti(avviso) == 1 and ultimo_avviso().startswith(avviso)

        def barra_avviso():
            w.post(0x200, 0, lp(*VUOTO))
            return w.resta(AVV)

        def apri_da_fuori(percorso):
            """La cartella (o il file di rete) di un secondo avvio: lo stesso WM_COPYDATA che manda lui."""
            class CDS(ctypes.Structure):
                _fields_ = [("dwData", ctypes.c_size_t), ("cbData", W.DWORD), ("lpData", ctypes.c_void_p)]
            buf = ctypes.create_unicode_buffer("|" + percorso)
            cds = CDS(0x7A66, ctypes.sizeof(buf), ctypes.cast(buf, ctypes.c_void_p))
            w.aspetta_letti(LETTI_PRIMA_DI_MANDARE)
            U.SendMessageTimeoutW(w.h, 0x4A, 0, ctypes.addressof(cds), 2, 3000, ctypes.byref(ctypes.c_size_t()))
            time.sleep(1.5)

        def sparisce():
            """La cartella aperta, «sotto», finisce in una cartella finta col nome del Cestino (per l'osservatore è
            eliminata, in un colpo solo); torna la barra dopo l'arrivo di quella sopra, poi rimette a posto."""
            via = sul_disco() + "-via"
            shutil.rmtree(via, ignore_errors=True)
            os.makedirs(os.path.join(via, "$Recycle.Bin"))
            os.rename(sul_disco("sotto"), os.path.join(via, "$Recycle.Bin", "sotto"))
            time.sleep(1.5)
            barra = barra_avviso()
            os.rename(os.path.join(via, "$Recycle.Bin", "sotto"), sul_disco("sotto"))
            shutil.rmtree(via, ignore_errors=True)
            return barra

        @blocco
        def cartella_sparita_col_nome_aperto():
            in_sotto(); senza = sparisce(); riapri()
            in_sotto(); w.tasto(F2); w.testo("x"); w.aspetta_letti(); azzera()
            con = sparisce()
            ok("finti: la cartella aperta sparisce con la casella aperta: l'avviso del nome, non quello di lei (%s)",
               detto() and con != senza, ultimo_avviso())
            riapri()

        @blocco
        def cartella_spostata_col_nome_aperto():
            in_sotto(); w.tasto(F2); w.testo("x"); casella = w.resta(NOME); azzera()
            os.rename(sul_disco("sotto"), sul_disco("sotto-mossa")); time.sleep(1.5)
            ok("finti: la cartella aperta solo spostata: la casella resta, senza avviso del nome (%s)",
               w.resta(NOME) == casella and quanti(CAMBIATA) == 0, ultimo_avviso())
            w.tasto(ESC)
            os.rename(sul_disco("sotto-mossa"), sul_disco("sotto")); time.sleep(1.0)
            riapri()

        def verso_lento():
            """In «sotto», Invio su una cartella che arriva tardi, poi F2 su un file della lista che si sta lasciando."""
            os.makedirs(sul_disco("sotto", "lento"), exist_ok=True)
            time.sleep(1.0)
            in_sotto(); w.tasto(ENTER); time.sleep(0.3)
            w.tasto(DOWN); w.tasto(F2); w.testo("x"); w.aspetta_letti(); azzera()

        @blocco
        def lettura_in_ritardo_col_nome_aperto():
            verso_lento(); time.sleep(3.5)
            ok("finti: una cartella che arriva tardi con la casella aperta: l'avviso del nome (%s)", detto(), ultimo_avviso())
            riapri()
            os.rmdir(sul_disco("sotto", "lento"))

        @blocco
        def spostata_mentre_si_apre_col_nome_aperto():
            verso_lento()
            os.rename(sul_disco("sotto"), sul_disco("sotto-mossa")); time.sleep(3.5)
            ok("finti: la cartella spostata mentre se ne apre una: vince l'avviso del nome, non «Cartella spostata» (%s)",
               detto(), ultimo_avviso())
            riapri()
            os.rename(sul_disco("sotto-mossa"), sul_disco("sotto")); time.sleep(1.0)
            os.rmdir(sul_disco("sotto", "lento"))

        @blocco
        def aperta_da_fuori_col_nome_aperto():
            sulla_riga_due(); apri_da_fuori(sul_disco("sotto")); pulita = barra_avviso(); riapri()
            sulla_riga_due(); rinomina_rimasta(); azzera()
            apri_da_fuori(sul_disco("sotto"))
            ok("finti: una cartella da fuori, in una scheda nuova: l'avviso del nome, che resta quando arriva (%s)",
               detto(NONVALIDO) and barra_avviso() != pulita, ultimo_avviso())
            riapri()

        @blocco
        def file_da_fuori_col_nome_aperto():
            # come un file di rete: la lettura dice che è un file e la scheda va nella cartella che lo contiene
            file = sul_disco("sotto", "uno.txt")
            sulla_riga_due(); apri_da_fuori(file); pulita = barra_avviso(); riapri()
            sulla_riga_due(); rinomina_rimasta(); azzera()
            apri_da_fuori(file)
            ok("finti: un file da fuori: l'avviso del nome resta anche dopo la seconda lettura (%s)",
               detto(NONVALIDO) and barra_avviso() != pulita, ultimo_avviso())
            riapri()

        @blocco
        def scheda_gia_aperta_col_nome_aperto():
            due_schede(); rinomina_rimasta(); azzera()
            apri_da_fuori(sul_disco())
            ok("finti: una cartella da fuori già aperta in un'altra scheda: l'avviso del nome (%s)", detto(NONVALIDO), ultimo_avviso())
            riapri()

        @blocco
        def nome_valido_aperta_da_fuori():
            sulla_riga_due(); w.tasto(F2); w.testo("nuovo8"); w.aspetta_letti(); azzera()
            apri_da_fuori(sul_disco("sotto"))
            nuovo = sul_disco("nuovo8.txt")
            ok("finti: un nome valido si conferma da sé, senza avviso del nome perso", arriva(nuovo) and quanti(CAMBIATA) == 0)
            riapri(lambda: rimetti(nuovo, sul_disco("ab cd.txt")))

        @blocco
        def lettura_lasciata_col_nome_perso():
            # la scheda nuova si lascia prima che la sua cartella arrivi: l'avviso da tenere era per quella, non per la
            # prossima che si apre in questa
            os.makedirs(sul_disco("sotto", "lento"), exist_ok=True)
            time.sleep(1.0)

            def altro_avviso_poi_dentro():
                """Un avviso qualunque (F6 con un riquadro solo), poi in «sotto»: la barra a cartella arrivata."""
                w.tasto(F6); w.tasto(ENTER); time.sleep(0.8)
                return barra_avviso()

            def prima_scheda():
                w.con([CTRL], ord("1")); time.sleep(0.5)

            due_schede(); prima_scheda(); pulita = altro_avviso_poi_dentro(); riapri()
            due_schede(); rinomina_rimasta(); azzera()
            apri_da_fuori(sul_disco("sotto", "lento"))
            prima_scheda()
            con = altro_avviso_poi_dentro()
            ok("finti: la scheda lasciata prima che arrivi non tiene l'avviso per la cartella dopo",
               quanti(NONVALIDO) == 1 and quanti("Un riquadro solo") == 1 and con == pulita)
            riapri()
            os.rmdir(sul_disco("sotto", "lento"))

        # il clic sullo spazio vuoto delle schede dell'altro riquadro, e il tasto laterale lì sopra (prompt 200)
        STRISCIA = (256, 4, 1384, 36)  # le schede dei due riquadri: quello attivo si riconosce

        def laterale(x, y):
            """Il tasto Indietro del mouse sopra la barra del titolo: il punto, nella copia, sta in wParam."""
            w.post(0x319, w.sullo_schermo(x, y), 0x8001 << 16)

        def due_riquadri():
            """Due riquadri, quello di sinistra attivo col cursore sulla seconda riga."""
            anteprima(); w.con([ALT, SHIFT], RIGHT); w.assesta("due riquadri", 1.5)
            w.tasto(F6); w.assesta("riquadro sinistro", 0.5)
            vuota(); w.tasto(DOWN); w.assesta("riquadri, riga due", 0.3)

    def nc_clic(x, y):
        """Il clic sullo spazio vuoto della barra del titolo (WM_NCLBUTTONDOWN su HTCAPTION). Il rilascio in coda
        chiude subito il ciclo di spostamento di Windows."""
        w.post(0xA1, 2, w.sullo_schermo(x, y))
        w.post(0x202, 0, lp(x, y))

    # La regola (prompt 202): la casella del nome è aperta solo finché ha i tasti. Ogni strada che li porta via, con un
    # nome valido e uno no: la casella si chiude, l'azione avviene, il nome si applica o si annulla con un avviso
    if finti:
        NONVALIDO = "Nome non applicato: non può contenere"
        TESTATA = (256, 70, 1080, 96)        # l'intestazione della lista
        RIGHE_VUOTE = (890, 660, 1080, 860)  # sotto le voci: lì compare il menu del destro
        RIGA2_TIPO, RIGA3_TIPO = (720, 137), (720, 163)

        def aperte():
            """Quante caselle del nome sono aperte (lo dice la copia)."""
            w.aspetta_letti(LETTI_PRIMA_DI_MANDARE)
            return w.chiedi(0x400 + 77)

        def aperti_col_programma():
            return registro_letto(registro).count("apre ")

        def voce(*vecchio):
            """La voce in rinomina e il suo nome nuovo (F2 lascia l'estensione)."""
            f = sul_disco(*vecchio)
            return f, os.path.join(os.path.dirname(f), "r-nuovo" + os.path.splitext(f)[1])

        def riga_due():
            sulla_riga_due()
            return voce("ab cd.txt")

        def dentro_sotto():
            in_sotto()
            return voce("sotto", "abx.txt")

        def con_due_schede():
            due_schede()
            return voce("ab cd.txt")

        def con_due_riquadri():
            due_riquadri()
            return voce("ab cd.txt")

        def sul_testo():
            anteprima(); w.tasto(END); time.sleep(0.8)
            return voce("zz.txt")

        def nella_cartella_dell_anteprima():
            anteprima(); w.con([], TAB); w.tasto(HOME)
            return voce("sotto", "abx.txt")

        def strada(gesto, zona=None, da=riga_due, attesa=1.0):
            """Con un nome valido e uno no: "" se la casella si chiude, l'azione cambia la zona e il nome è a posto;
            altrimenti che cosa non va, e con quale nome."""
            male = []
            for valido in (True, False):
                vecchio, nuovo = da()
                w.tasto(F2); w.testo("r-nuovo" if valido else "<"); w.aspetta_letti(); azzera()
                w.post(0x200, 0, lp(*VUOTO)); prima = w.resta(zona) if zona else None
                w.lontano(); gesto()
                # al più l'attesa: basta l'esito del nome, che è il segno del gesto passato (le zone si guardano con
                # resta); con un'attesa più lunga chiesta (un menu che resta aperto) si aspetta tutta
                fine = time.monotonic() + attesa
                while time.monotonic() < fine and (attesa > 1.0 or not (os.path.exists(nuovo) if valido else quanti(NONVALIDO))):
                    time.sleep(0.05)
                quale = "valido" if valido else "non valido"
                if aperte():
                    male.append(quale + ": casella aperta")
                w.post(0x200, 0, lp(*VUOTO))
                if zona and w.resta(zona) == prima:
                    male.append(quale + ": niente azione")
                if valido:
                    a_posto = arriva(nuovo) and quanti(NONVALIDO) == 0
                else:
                    a_posto = quanti(NONVALIDO) == 1 and os.path.exists(vecchio)
                if not a_posto:
                    male.append(quale + ": nome")
                if male and male[-1].startswith(quale + ":"):  # lo stato di adesso: a fine caso è passato un altro nome
                    # il numero (i casi già passati) serve solo a non riscrivere il file di un'altra strada
                    salva_stato(w, "casella-strada-%d-%s" % (len(esiti.visti) + 1, quale.replace(" ", "-")), ", ".join(male),
                                (("prima", prima, zona),) if zona else ())
                riapri(lambda: rimetti(nuovo, vecchio))
            return ", ".join(male)

        def nc_centrale(x, y):
            w.post(0xA7, 2, w.sullo_schermo(x, y))  # WM_NCMBUTTONDOWN su HTCAPTION
            w.post(0xA8, 2, w.sullo_schermo(x, y))

        @blocco
        def regola_clic_nella_lista():
            male = strada(lambda: w.clic(700, 750))
            ok("regola: clic nel vuoto della lista (%s)", not male, male)
            male = strada(lambda: w.clic(*RIGA3_TIPO))
            ok("regola: clic su un'altra riga (%s)", not male, male)
            male = strada(lambda: w.clic(310, 85), TESTATA)
            ok("regola: clic sull'intestazione, e ordina (%s)", not male, male)
            male = strada(lambda: w.doppio(*RIGA_SOTTO_TIPO), PERCORSO)
            ok("regola: doppio clic su un'altra cartella, e ci entra (%s)", not male, male)
            male = strada(lambda: centrale(*SOTTO_ICONA), SCHEDE)
            ok("regola: clic centrale su un'altra cartella, e apre la scheda (%s)", not male, male)
            male = strada(lambda: w.destro(900, 700), RIGHE_VUOTE)
            ok("regola: clic destro altrove, e apre il menu (%s)", not male, male)

        @blocco
        def regola_filtro_e_anteprima():
            male = strada(lambda: (w.clic(500, Y_CAMPO), w.testo("ab")), CAMPO)
            ok("regola: clic sul campo del filtro, e ciò che si scrive va lì (%s)", not male, male)
            male = strada(lambda: w.clic(*PAROLA), da=sul_testo)
            ok("regola: clic nel testo dell'anteprima (%s)", not male, male)
            male = strada(lambda: w.clic(*RIGA2_TIPO), da=nella_cartella_dell_anteprima)
            ok("regola: casella nell'anteprima, clic nella lista (%s)", not male, male)
            male = strada(lambda: w.clic(*ANTEPRIMA_BTN), ANTEPRIMA)
            ok("regola: ◨, e l'anteprima si chiude (%s)", not male, male)

        @blocco
        def regola_dove_si_va():
            male = strada(lambda: w.clic(*FRECCIA_SU), PERCORSO, dentro_sotto)
            ok("regola: ↑ sale (%s)", not male, male)
            male = strada(lambda: w.clic(*FRECCIA_INDIETRO), PERCORSO, dentro_sotto)
            ok("regola: ← torna indietro (%s)", not male, male)
            male = strada(lambda: w.post(0x319, w.h, 1 << 16), PERCORSO, dentro_sotto)
            ok("regola: il tasto Indietro della tastiera (%s)", not male, male)
            male = strada(lambda: w.post(0x20B, 1 << 16 | 0x20, lp(600, 400)), PERCORSO, dentro_sotto)
            ok("regola: il tasto laterale Indietro (%s)", not male, male)
            male = strada(lambda: w.clic(*PREFERITO), PERCORSO)
            ok("regola: un preferito si apre (%s)", not male, male)
            male = strada(lambda: ctrl_clic(*PREFERITO), SCHEDE)
            ok("regola: Ctrl+clic su un preferito apre la scheda (%s)", not male, male)
            male = strada(lambda: w.clic(*SEGMENTO), PERCORSO)
            ok("regola: un segmento del percorso ci va (%s)", not male, male)

        @blocco
        def regola_pannelli_e_menu():
            male = strada(lambda: w.clic(*VUOTO_PERCORSO), LISTA)  # il suo pannello copre le prime righe
            ok("regola: «Vai a» si apre (%s)", not male, male)
            male = strada(lambda: w.clic(*OPZIONI_BTN), LATO)
            ok("regola: ⚙ apre le opzioni (%s)", not male, male)
            male = strada(lambda: w.clic(*PROFILI), LATO)
            ok("regola: il pulsante dei profili apre la tendina (%s)", not male, male)
            male = strada(lambda: w.clic(*BARRA_BTN), LATO)
            ok("regola: ▯ chiude la barra laterale (%s)", not male, male)
            male = strada(lambda: (w.post(0x211, 0, 0), w.post(0x212, 0, 0)))
            ok("regola: il menu di sistema (%s)", not male, male)
            male = strada(lambda: w.post(U.RegisterWindowMessageW("z-f-dev.menu"), 0, lp(100, 100)), attesa=4.5)
            ok("regola: il menu del launcher (%s)", not male, male)

        @blocco
        def regola_schede():
            male = strada(lambda: w.clic(*PIU), SCHEDE, con_due_schede)
            ok("regola: il + apre una scheda (%s)", not male, male)
            male = strada(lambda: w.clic(*SCHEDA_1), SCHEDE, con_due_schede)
            ok("regola: un'altra scheda si attiva (%s)", not male, male)
            male = strada(lambda: w.clic(*CHIUDI_2), SCHEDE, con_due_schede)
            ok("regola: la × chiude la scheda (%s)", not male, male)
            male = strada(lambda: apri_da_fuori(sul_disco("sotto")), PERCORSO)
            ok("regola: una cartella aperta da fuori (%s)", not male, male)

        @blocco
        def regola_riquadri():
            male = strada(lambda: w.clic(1150, 500), STRISCIA, con_due_riquadri)
            ok("regola: clic nell'altro riquadro, e lo attiva (%s)", not male, male)
            male = strada(lambda: nc_clic(1150, 19), STRISCIA, con_due_riquadri)
            ok("regola: clic sul vuoto delle schede dell'altro, e lo attiva (%s)", not male, male)
            male = strada(lambda: nc_centrale(1150, 19), STRISCIA, con_due_riquadri)
            ok("regola: clic centrale sul vuoto delle schede dell'altro, e lo attiva (%s)", not male, male)
            male = strada(lambda: laterale(1150, 19), STRISCIA, con_due_riquadri)
            ok("regola: tasto laterale sopra le schede dell'altro, e lo attiva (%s)", not male, male)
            male = strada(lambda: w.clic(*CHIUDI_DESTRA), STRISCIA, con_due_riquadri)
            ok("regola: la × chiude l'altro riquadro (%s)", not male, male)

        @blocco
        def regola_chiusura():
            # con «lento» nel nome la rinomina della copia dura 3 s: la finestra deve aspettarla prima di uscire
            vecchio, nuovo = sul_disco("ab cd.txt"), sul_disco("r-lento.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("r-lento"); w.aspetta_letti(); azzera()
            w.post(0x10, 0, 0)
            try:
                w.p.wait(15)
            except subprocess.TimeoutExpired:
                pass
            ok("regola: chiudendo la finestra un nome valido si applica prima che il processo esca",
               w.p.poll() is not None and os.path.exists(nuovo) and quanti(NONVALIDO) == 0)
            riapri(lambda: rimetti(nuovo, vecchio))
            sulla_riga_due(); w.tasto(F2); w.testo("<"); w.aspetta_letti(); azzera()
            w.post(0x10, 0, 0)
            try:
                w.p.wait(15)
            except subprocess.TimeoutExpired:
                pass
            ok("regola: chiudendo la finestra un nome non valido si annulla, con l'avviso a comparsa",
               w.p.poll() is not None and os.path.exists(vecchio) and quanti(NONVALIDO) == 2)  # nella barra e a comparsa
            riapri()

        @blocco
        def regola_invio_ed_esc():
            sulla_riga_due(); w.tasto(F2); w.testo("<"); w.aspetta_letti(); azzera(); w.tasto(ENTER); time.sleep(0.5)
            ok("regola: Invio con un nome non valido lascia la casella", aperte() == 1 and quanti("Un nome non pu") == 1)
            w.tasto(ESC); time.sleep(0.3)
            ok("regola: ...ed Esc la annulla",
               aperte() == 0 and os.path.exists(sul_disco("ab cd.txt")) and quanti(NONVALIDO) == 0)

        # ciò che si sta rinominando, o dentro di lei, non si apre col nome di prima: il clic conferma il nome e basta.
        # Con «lento» nel nome la rinomina è ancora in corso quando arriva il gesto
        def non_apre(gesto, da=anteprima, vecchio=("sotto",), nome="r-lento", zone=(PERCORSO, SCHEDE), avvisi=1):
            """F2 sulla voce, un nome valido e il gesto che l'aprirebbe: "" se il nome si applica e basta. avvisi: quante
            volte deve uscire «Rinomina in corso» (0: il clic è solo la conferma del nome)."""
            f = sul_disco(*vecchio)
            nuovo = os.path.join(os.path.dirname(f), nome + os.path.splitext(f)[1])
            da(); w.deve(os.path.dirname(f))  # la voce sta nella cartella aperta: F2 non va su quella sopra
            w.tasto(F2); w.testo(nome); w.aspetta_letti(); azzera()
            w.post(0x200, 0, lp(*VUOTO)); prima = w.resta_zone(*zone)
            w.lontano(); gesto(); time.sleep(4.0)
            male = []
            if aperte():
                male.append("casella aperta")
            w.post(0x200, 0, lp(*VUOTO))
            if w.resta_zone(*zone) != prima:
                male.append("si è aperto")
            if quanti("") != avvisi or quanti(IN_CORSO) != avvisi or aperti_col_programma():  # nemmeno un tentativo di aprire
                male.append("tentato di aprire, o %d avvisi invece di %d" % (quanti(""), avvisi))
            if not arriva(nuovo):
                male.append("nome")
            riapri(lambda: rimetti(nuovo, f))
            return ", ".join(male)

        def doppio_dopo_il_nome():
            w.clic(*RIGA_SOTTO_TIPO); time.sleep(0.3)  # il nome è già applicato e la cartella riletta
            w.post(0x203, 1, lp(*RIGA_SOTTO_TIPO)); w.post(0x202, 0, lp(*RIGA_SOTTO_TIPO))

        def scheda_dentro():
            """Due schede: la prima in «sotto», la seconda attiva sopra, col cursore su di lei."""
            anteprima(); w.tasto(ENTER); time.sleep(0.8)
            w.con([CTRL], ord("T")); time.sleep(0.8); w.con([ALT], UP); time.sleep(0.8)

        @blocco
        def non_apre_la_voce_in_rinomina():
            male = non_apre(lambda: w.doppio(*RIGA_SOTTO_TIPO))
            ok("regola: doppio clic sulla cartella in rinomina, non ci entra (%s)", not male, male)
            male = non_apre(doppio_dopo_il_nome, nome="r-nuovo", zone=(PERCORSO,), avvisi=0)
            ok("regola: ...anche col secondo clic a nome già cambiato, senza avviso (%s)", not male, male)
            male = non_apre(lambda: w.clic(*PREFERITO))
            ok("regola: il preferito della cartella in rinomina non si apre (%s)", not male, male)
            male = non_apre(lambda: w.clic(*SCHEDA_1), scheda_dentro, zone=(PERCORSO,))  # la scheda prende il nome nuovo
            ok("regola: una scheda dentro la cartella in rinomina non si attiva (%s)", not male, male)
            menu = ((720, 140, 900, 400),)
            male = non_apre(lambda: w.destro(*RIGA_SOTTO_TIPO), zone=menu, avvisi=0)
            ok("regola: il destro sulla cartella in rinomina conferma e basta, senza menu né avviso (%s)", not male, male)
            male = non_apre(lambda: w.destro(*RIGA_SOTTO_TIPO), nome="r-nuovo", zone=menu, avvisi=0)
            ok("regola: ...anche se la rinomina finisce subito (%s)", not male, male)
            male = non_apre(lambda: w.clic(*RIGA_SOTTO_TIPO), zone=(PERCORSO,), avvisi=0)
            ok("regola: un clic sulla cartella in rinomina conferma e basta, senza avviso (%s)", not male, male)
            male = non_apre(lambda: w.doppio(*RIGA_PV_TIPO))
            ok("regola: un file dentro di lei, dall'anteprima, non si apre (%s)", not male, male)
            male = non_apre(lambda: w.doppio(*RIGA2_TIPO), sulla_riga_due, ("ab cd.txt",))
            ok("regola: doppio clic sul file in rinomina, non si apre (%s)", not male, male)

        @blocco
        def non_apre_con_avanti():
            con_avanti(); w.tasto(F2); w.testo("r-lento"); w.aspetta_letti(); azzera()
            w.post(0x200, 0, lp(*VUOTO)); percorso = w.resta(PERCORSO)
            w.lontano(); w.clic(*FRECCIA_AVANTI); time.sleep(4.0)
            w.post(0x200, 0, lp(*VUOTO))
            fermo = aperte() == 0 and w.resta(PERCORSO) == percorso and quanti("") == quanti(IN_CORSO) == 1
            ok("regola: → verso la cartella in rinomina non ci va, e lo dice", fermo and arriva(sul_disco("r-lento")))
            rimetti(sul_disco("r-lento"), sul_disco("sotto"))
            w.lontano(); w.clic(*FRECCIA_AVANTI); time.sleep(1.0)
            w.post(0x200, 0, lp(*VUOTO))
            ok("regola: ...e la cronologia resta: a nome tornato → ci va", w.resta(PERCORSO) != percorso)
            riapri()

        @blocco
        def non_apre_la_destinazione():
            link = sul_disco() + "-link"
            shutil.rmtree(link, ignore_errors=True)
            os.makedirs(os.path.join(link, "dentro"))
            open(os.path.join(link, "dentro", "uno.txt"), "w").close()
            collega(os.path.join(link, "z.lnk"), os.path.join(link, "dentro", "uno.txt"))
            apri_con_destinazione(link)
            w.post(0x200, 0, lp(*VUOTO)); percorso = w.resta(PERCORSO)
            w.tasto(F2); w.testo("r-lento"); w.aspetta_letti(); azzera()
            w.lontano(); w.clic(*DESTINAZIONE); time.sleep(4.0)
            w.post(0x200, 0, lp(*VUOTO))
            ok("regola: la destinazione dentro la cartella in rinomina non si apre, e lo dice",
               aperte() == 0 and w.resta(PERCORSO) == percorso and quanti("") == quanti(IN_CORSO) == 1
               and arriva(os.path.join(link, "r-lento")))
            riapri()

        def titolo():
            t = ctypes.create_unicode_buffer(600)
            U.GetWindowTextW(w.h, t, 600)
            return t.value

        @blocco
        def regola_scheda_in_attesa():
            # una scheda di sfondo mai attivata sulla cartella che si rinomina, portata davanti dallo stesso clic
            anteprima(); w.lontano(); centrale(*SOTTO_ICONA); time.sleep(0.8)
            w.tasto(F2); w.testo("r-lento"); w.aspetta_letti(); azzera()
            w.lontano(); w.clic(459, 19); time.sleep(7.0)  # la × della prima scheda; con «lento» anche la lettura tarda
            visto = titolo()
            ok("regola: la scheda in attesa sulla cartella rinominata si apre col nome nuovo (%s)",
               aperte() == 0 and visto.endswith("r-lento") and quanti("") == 0, "%s; avvisi: %d" % (visto, quanti("")))
            riapri(lambda: rimetti(sul_disco("r-lento"), sul_disco("sotto")))

        @blocco
        def regola_rilascio_dopo_il_nome():
            anteprima(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            prima = titolo()
            w.lontano(); w.post(0x200, 0, lp(*PREFERITO)); w.post(0x201, 1, lp(*PREFERITO)); time.sleep(0.8)
            w.post(0x202, 0, lp(*PREFERITO)); time.sleep(1.0)
            ok("regola: il preferito rilasciato a nome già cambiato non si apre, e lo dice",
               titolo() == prima and quanti("") == quanti(IN_CORSO) == 1 and arriva(sul_disco("r-nuovo")), titolo())
            riapri(lambda: rimetti(sul_disco("r-nuovo"), sul_disco("sotto")))

        @blocco
        def regola_modificatore_tra_pressione_e_rilascio():
            # Ctrl tenuto: la sua ripetizione arriva a tasto del mouse giù, e non fa dimenticare il nome confermato
            anteprima(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            prima = titolo()
            w.lontano(); w.post(0x200, 0, lp(*PREFERITO)); w.post(0x201, 1, lp(*PREFERITO)); time.sleep(0.8)
            w.post(0x100, CTRL, 1 | 1 << 30); w.post(0x202, 0, lp(*PREFERITO)); time.sleep(1.0)
            ok("regola: la ripetizione di Ctrl a tasto giù, il preferito rinominato non si apre",
               titolo() == prima and quanti("") == quanti(IN_CORSO) == 1 and arriva(sul_disco("r-nuovo")), titolo())
            riapri(lambda: rimetti(sul_disco("r-nuovo"), sul_disco("sotto")))

        @blocco
        def regola_il_cursore_resta_sul_clic():
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            w.lontano(); w.clic(*RIGA3_TIPO); time.sleep(1.5)  # la terza riga è ab.txt
            w.tasto(F2); w.testo("scelto"); w.tasto(ENTER)
            ok("regola: il clic su un'altra riga resta, a nome applicato il cursore non torna indietro",
               arriva(sul_disco("scelto.txt")) and os.path.exists(sul_disco("r-nuovo.txt"))
               and not os.path.exists(sul_disco("ab.txt")))
            riapri(lambda: rimetti(sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")),
                   lambda: rimetti(sul_disco("scelto.txt"), sul_disco("ab.txt")))

        @blocco
        def regola_il_cursore_resta_sul_clic_nel_vuoto():
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            w.lontano(); w.clic(700, 760); time.sleep(1.5)  # nella lista, sotto le voci; alla seconda riga sale ab.txt
            w.tasto(F2); w.testo("scelto"); w.tasto(ENTER)
            ok("regola: dopo un clic nel vuoto il cursore resta dov'è, non segue il nome applicato",
               arriva(sul_disco("scelto.txt")) and os.path.exists(sul_disco("r-nuovo.txt"))
               and not os.path.exists(sul_disco("ab.txt")))
            # se non passa, «scelto» è il nome nuovo di quella rinominata per prima
            riapri(lambda: rimetti(sul_disco("scelto.txt"),
                                   sul_disco("ab cd.txt" if os.path.exists(sul_disco("ab.txt")) else "ab.txt")),
                   lambda: rimetti(sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")))

        @blocco
        def regola_il_cursore_segue_con_invio():
            # la rilettura arriva prima dell'esito: il nome di prima non c'è più, e la selezione non va alla vicina
            sulla_riga_due(); w.tasto(F2); w.testo("r-tardi"); w.tasto(ENTER); time.sleep(4.5)
            w.tasto(F2); w.testo("scelto"); w.tasto(ENTER)
            ok("regola: con Invio il cursore segue la voce anche se la rilettura arriva prima dell'esito",
               arriva(sul_disco("scelto.txt")) and not os.path.exists(sul_disco("r-tardi.txt")))
            riapri(lambda: rimetti(sul_disco("scelto.txt"), sul_disco("ab cd.txt")))

        @blocco
        def regola_chiusura_col_clic():
            sulla_riga_due(); w.tasto(F2); w.testo("<"); w.aspetta_letti(); azzera()
            p = w.sullo_schermo(1360, 17)
            w.lontano(); w.post(0xA1, 20, p); w.post(0xA2, 20, p)  # la × della finestra
            try:
                w.p.wait(15)
            except subprocess.TimeoutExpired:
                pass
            ok("regola: chiudendo con la × un nome non valido, l'avviso a comparsa c'è",
               w.p.poll() is not None and quanti(NONVALIDO) == 2)  # quello del riquadro e quello a comparsa
            riapri()

        @blocco
        def regola_fine_della_sessione():
            sulla_riga_due(); w.tasto(F2); w.testo("r-spegni"); w.aspetta_letti(); azzera()
            w.post(0x16, 1, 0)  # WM_ENDSESSION: Windows si spegne (la finestra di prova resta viva, qui)
            ok("regola: allo spegnimento di Windows un nome valido si applica",
               arriva(sul_disco("r-spegni.txt")))
            riapri(lambda: rimetti(sul_disco("r-spegni.txt"), sul_disco("ab cd.txt")))

        @blocco
        def regola_il_menu_del_percorso_che_arriva_dopo():
            # F2 premuto mentre il menu di «›» aspetta la sua lettura: il menu che arriva prende i tasti
            flag = sul_disco("lenta.flag")
            open(flag, "w").close()
            riapri()
            w.lontano(); w.clic(*CHEVRON); w.tasto(F2); time.sleep(3.5)
            ok("regola: il menu di «›» arrivato dopo F2 non lascia la casella aperta senza tasti", aperte() == 0)
            os.remove(flag)
            riapri()

        @blocco
        def regola_la_lista_si_riordina_sotto_il_mouse():
            # «ab cd.txt», rinominato, va in fondo: tra la pressione e il rilascio sotto il mouse, sulla terza riga,
            # al posto di ab.txt arriva abc.txt. L'azione resta di ab.txt, la voce premuta
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            w.lontano(); w.post(0x200, 0, lp(*RIGA3_TIPO)); w.post(0x204, 2, lp(*RIGA3_TIPO)); time.sleep(0.8)
            w.post(0x205, 0, lp(*RIGA3_TIPO)); time.sleep(0.8)
            w.tasto(ESC); w.tasto(DEL); time.sleep(0.8)
            visto = registro_voci(registro, "cestino")
            ok("regola: il destro resta della voce premuta, anche se la lista si riordina (%s)", visto == ["ab.txt"], visto)
            riapri(lambda: rimetti(sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")))
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            w.lontano(); w.clic(*RIGA3_TIPO); time.sleep(0.8)
            w.post(0x203, 1, lp(*RIGA3_TIPO)); w.post(0x202, 0, lp(*RIGA3_TIPO)); time.sleep(0.8)
            visto = registro_voci(registro, "apre")
            ok("regola: il doppio clic apre la voce del primo clic, anche se la lista si riordina (%s)",
               visto == ["ab.txt"], visto)
            riapri(lambda: rimetti(sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")))

        # Prompt 213: a rinomina riuscita il nome nuovo vale subito (DESIGN §8). Con rilettura.flag le riletture non
        # arrivano: si vede ciò che la lista ha da sé
        FERMA = os.path.join(os.path.dirname(registro), "rilettura.flag")

        def ferma(n="1"):
            with open(FERMA + ".tmp", "w") as t:
                t.write(n)
            for _ in range(50):
                try:
                    os.replace(FERMA + ".tmp", FERMA)
                    return
                except PermissionError:  # la copia lo sta leggendo
                    time.sleep(0.02)
            sys.exit("rilettura.flag resta occupato")

        def lascia():
            for _ in range(50):
                try:
                    if os.path.exists(FERMA):
                        os.remove(FERMA)
                    return
                except PermissionError:
                    time.sleep(0.02)
            sys.exit("rilettura.flag resta occupato")

        def rinomina_ora(nome, nuovo):
            """F2 sulla voce del cursore, nome e Invio, con le riletture ferme: vero se sul disco c'è."""
            ferma()
            w.tasto(F2); w.testo(nome); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo)
            time.sleep(0.8)  # l'esito alla finestra
            return fatta

        def dicono():
            """Copia, Copia percorso, Proprietà, Invio, Canc e la casella di F2 sulla voce del cursore: che cosa
            ognuno ha usato."""
            azzera()
            w.con([CTRL], ord("C")); w.con([CTRL, SHIFT], ord("C")); time.sleep(0.5)
            w.con([ALT], ENTER); w.tasto(ENTER); w.tasto(DEL); time.sleep(0.8)
            w.tasto(F2); w.aspetta_letti(); w.con([CTRL], ord("C")); time.sleep(0.5); w.tasto(ESC); time.sleep(0.3)
            return sorted(fatti())

        def usano(f):
            n = os.path.basename(f)
            return sorted(["appunti " + n, "testo " + f, "verbo properties " + n, "apre " + n, "cestino " + n,
                           "testo " + os.path.splitext(n)[0]])

        def copiata():
            """Il nome che Copia usa per la voce del cursore."""
            azzera(); w.con([CTRL], ord("C")); time.sleep(0.5)
            return registro_voci(registro, "appunti")

        def percorso_copiato():
            azzera(); w.con([CTRL, SHIFT], ord("C")); time.sleep(0.6)
            return registro_voci(registro, "testo")

        @blocco
        def nome_nuovo_subito_nella_lista():
            nuovo = sul_disco("r-nome-molto-piu-lungo.txt")
            sulla_riga_due()
            fatta = rinomina_ora("r-nome-molto-piu-lungo", nuovo)
            visti = dicono()
            ok("finti: nella lista, prima della rilettura, Copia, Copia percorso, Proprietà, Invio, Canc e F2 usano il "
               "nome nuovo (%s)", fatta and visti == usano(nuovo), visti)
            lascia(); time.sleep(1.5)
            visto = copiata()
            ok("finti: ...e con la rilettura il cursore resta sulla voce (%s)", visto == [os.path.basename(nuovo)], visto)
            riapri(lambda: rimetti(nuovo, sul_disco("ab cd.txt")))

        @blocco
        def nome_nuovo_con_un_altra_estensione():
            nuovo = sul_disco("r-nuovo.md")
            sulla_riga_due()
            ferma(); w.tasto(F2); w.con([CTRL], ord("A")); w.testo("r-nuovo.md"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo); time.sleep(0.8); azzera()
            w.tasto(ENTER); time.sleep(0.5)
            visto = registro_voci(registro, "apre")
            ok("finti: cambiata l'estensione, Invio apre il file col nome nuovo (%s)", fatta and visto == ["r-nuovo.md"], visto)
            lascia(); riapri(lambda: rimetti(nuovo, sul_disco("ab cd.txt")))

        @blocco
        def nome_nuovo_subito_nell_anteprima():
            nuovo = sul_disco("sotto", "r-nuovo.txt")
            anteprima(); w.con([], TAB); w.tasto(HOME)
            fatta = rinomina_ora("r-nuovo", nuovo)
            visti = dicono()
            ok("finti: nell'anteprima, prima della rilettura, i comandi usano il nome nuovo (%s)",
               fatta and visti == usano(nuovo), visti)
            lascia(); riapri(lambda: rimetti(nuovo, sul_disco("sotto", "abx.txt")))

        @blocco
        def nome_nuovo_subito_nell_altro_riquadro():
            nuovo = sul_disco("r-nuovo.txt")
            due_riquadri(); w.tasto(F6); w.assesta("destro", 0.5); w.tasto(HOME); w.tasto(DOWN); w.tasto(F6)
            w.assesta("sinistro", 0.5)
            fatta = rinomina_ora("r-nuovo", nuovo)
            w.tasto(F6); time.sleep(0.5)
            visti = dicono()
            ok("finti: nell'altro riquadro sulla stessa cartella i comandi usano il nome nuovo (%s)",
               fatta and visti == usano(nuovo), visti)
            lascia(); riapri(lambda: rimetti(nuovo, sul_disco("ab cd.txt")))

        @blocco
        def nome_nuovo_subito_nell_altra_scheda():
            nuovo = sul_disco("r-nuovo.txt")
            due_schede(); w.con([CTRL], TAB); w.assesta("prima scheda", 0.8); w.tasto(HOME); w.tasto(DOWN)
            w.con([CTRL], TAB); w.assesta("seconda scheda", 0.8)
            fatta = rinomina_ora("r-nuovo", nuovo)
            w.con([CTRL], TAB); time.sleep(0.8)
            visto = copiata()
            ok("finti: un'altra scheda sulla stessa cartella ha il nome nuovo prima di rileggere (%s)",
               fatta and visto == ["r-nuovo.txt"], visto)
            lascia(); riapri(lambda: rimetti(nuovo, sul_disco("ab cd.txt")))

        @blocco
        def lettura_partita_prima_della_rinomina():
            nuovo, extra = sul_disco("r-nuovo.txt"), sul_disco("zzz-prima.txt")
            sulla_riga_due()
            ferma("1"); open(extra, "w").close(); time.sleep(1.5)  # la rilettura è partita e aspetta
            w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo); time.sleep(0.8)
            ferma("2"); time.sleep(1.5)  # arriva quella di prima; le altre aspettano
            visto = copiata()
            ok("finti: una rilettura partita prima della rinomina non riporta il nome di prima (%s)",
               fatta and visto == ["r-nuovo.txt"], visto)
            lascia(); riapri(lambda: rimetti(nuovo, sul_disco("ab cd.txt")), lambda: os.remove(extra))

        @blocco
        def lettura_partita_prima_nell_anteprima():
            nuovo, extra = sul_disco("sotto", "r-nuovo.txt"), sul_disco("sotto", "zzz-prima.txt")
            anteprima(); w.con([], TAB); w.tasto(HOME)
            ferma("1"); open(extra, "w").close(); time.sleep(1.5)
            w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo); time.sleep(0.8)
            ferma("2"); time.sleep(1.5)
            visto = copiata()
            ok("finti: ...né nell'anteprima (%s)", fatta and visto == ["r-nuovo.txt"], visto)
            lascia(); riapri(lambda: rimetti(nuovo, sul_disco("sotto", "abx.txt")), lambda: os.remove(extra))

        @blocco
        def sottocartella_della_cartella_rinominata_altrove():
            os.makedirs(sul_disco("sotto", "dentro"), exist_ok=True)
            time.sleep(0.5)
            nuovo = sul_disco("r-nuovo")
            # a destra il cursore su un file: l'anteprima di «dentro» lo osserverebbe, e Windows rifiuterebbe di
            # rinominare la cartella che la contiene
            in_sotto_a_destra(False); w.tasto(END); w.assesta("un file a destra", 1.0)
            w.tasto(F6); w.assesta("riquadro sinistro", 0.5); w.tasto(HOME)
            fatta = rinomina_ora("r-nuovo", nuovo)
            w.tasto(F6); w.tasto(HOME); w.tasto(ENTER); time.sleep(0.5); lascia(); time.sleep(2.0)
            visto = titolo()
            ok("finti: aprire una sottocartella della cartella rinominata dall'altro riquadro: col nome nuovo (%s)",
               fatta and visto.endswith(os.path.join("r-nuovo", "dentro")), visto)
            riapri(lambda: rimetti(nuovo, sul_disco("sotto")), lambda: os.rmdir(sul_disco("sotto", "dentro")))

        @blocco
        def anteprima_della_cartella_rinominata():
            nuovo = sul_disco("r-nuovo")
            anteprima()
            fatta = rinomina_ora("r-nuovo", nuovo)
            w.con([], TAB); w.tasto(HOME)
            visto = percorso_copiato()
            ok("finti: l'anteprima della cartella appena rinominata ha il percorso nuovo (%s)",
               fatta and visto == [os.path.join(nuovo, "abx.txt")], visto)
            lascia(); time.sleep(1.5)
            visto = percorso_copiato()
            ok("finti: ...e riletta resta lì (%s)", visto == [os.path.join(nuovo, "abx.txt")], visto)
            riapri(lambda: rimetti(nuovo, sul_disco("sotto")))

        @blocco
        def scheda_dentro_la_cartella_rinominata():
            nuovo = sul_disco("r-nuovo")
            scheda_dentro()
            fatta = rinomina_ora("r-nuovo", nuovo)
            w.con([CTRL], TAB); time.sleep(0.8); w.tasto(HOME)
            visto = percorso_copiato()
            ok("finti: una scheda dentro la cartella rinominata ha il percorso nuovo (%s)",
               fatta and visto == [os.path.join(nuovo, "abx.txt")], visto)
            lascia(); riapri(lambda: rimetti(nuovo, sul_disco("sotto")))

        @blocco
        def rinomina_non_riuscita_tiene_il_nome():
            sulla_riga_due(); ferma(); azzera()
            w.tasto(F2); w.testo("ab"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.0)  # ab.txt c'è già
            errore = quanti("Impossibile rinominare")
            visto = copiata()
            ok("finti: una rinomina non riuscita tiene il nome di prima (%s)", errore == 1 and visto == ["ab cd.txt"], visto)
            lascia(); riapri()

        @blocco
        def doppio_clic_dopo_una_rinomina_non_riuscita():
            sulla_riga_due(); azzera()
            w.tasto(F2); w.testo("ab"); w.aspetta_letti(); w.clic(*RIGA2_TIPO); time.sleep(0.3)  # il fallimento è già qui
            w.post(0x203, 1, lp(*RIGA2_TIPO)); w.post(0x202, 0, lp(*RIGA2_TIPO)); time.sleep(0.8)
            ok("finti: il doppio clic dopo una rinomina non riuscita lascia il suo motivo (%s)",
               quanti(IN_CORSO) == 0 and ultimo_avviso().startswith("Impossibile rinominare") and not aperti_col_programma(),
               ultimo_avviso())
            riapri()

        @blocco
        def omonimo_per_le_maiuscole_non_cambia():
            d = due_casse("A.txt", "a.txt")
            riapri(cartella=d); w.tasto(HOME); w.tasto(DOWN)
            prima = copiata()
            fatta = rinomina_ora("b", os.path.join(d, "b.txt"))
            visto = copiata()
            w.tasto(HOME); altro = copiata()
            ok("finti: rinominato «a.txt», il nome cambia e «A.txt» accanto no (%s)",
               fatta and prima == ["a.txt"] and visto == ["b.txt"] and altro == ["A.txt"], str((prima, visto, altro)))
            lascia(); riapri()

        @blocco
        def sole_maiuscole_subito():
            sulla_riga_due(); w.tasto(DOWN)
            ferma(); w.tasto(F2); w.testo("AB"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.0)
            visto = copiata()
            ok("finti: cambiate solo le maiuscole, il nome nuovo vale subito (%s)", visto == ["AB.txt"], visto)
            lascia(); riapri(lambda: os.rename(sul_disco("AB.txt"), sul_disco("ab.txt")))

        @blocco
        def due_rinomine_di_fila():
            uno, due = sul_disco("r-uno.txt"), sul_disco("r-due.txt")
            sulla_riga_due()
            fatta = rinomina_ora("r-uno", uno)
            w.tasto(F2); w.testo("r-due"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(due) and fatta; time.sleep(0.8)
            visto = copiata()
            ok("finti: due rinomine di fila prima della rilettura (%s)", fatta and visto == ["r-due.txt"], visto)
            lascia(); riapri(lambda: rimetti(due, sul_disco("ab cd.txt")), lambda: rimetti(uno, sul_disco("ab cd.txt")))

        @blocco
        def annulla_la_rinomina():
            nuovo, vecchio = sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo); time.sleep(1.5)
            ferma(); w.con([CTRL], ord("Z"))
            fatta = arriva(vecchio) and fatta; time.sleep(0.8)
            visto = copiata()
            ok("finti: annullata la rinomina, il nome tornato vale subito (%s)", fatta and visto == ["ab cd.txt"], visto)
            lascia(); riapri(lambda: rimetti(nuovo, vecchio))

        @blocco
        def annulla_con_la_casella_aperta():
            nuovo, vecchio = sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo); time.sleep(1.5)
            w.con([CTRL], ord("Z")); w.tasto(F2)  # la casella si apre prima che l'annullamento torni
            fatta = arriva(vecchio) and fatta; time.sleep(1.5)
            w.tasto(ENTER); time.sleep(1.5)
            ok("finti: annullata con la casella del nome aperta, Invio non disfa l'annullamento",
               fatta and os.path.exists(vecchio) and not os.path.exists(nuovo))
            w.tasto(ESC); riapri(lambda: rimetti(nuovo, vecchio))

        def nomi():
            """I nomi nella cartella di prova scritti come sul disco (exists non distingue le maiuscole)."""
            return os.listdir(sul_disco())

        @blocco
        def annulla_le_sole_maiuscole():
            vecchio = sul_disco("ab cd.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("AB CD"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            fatta = "AB CD.txt" in nomi(); azzera()
            w.con([CTRL], ord("Z")); time.sleep(1.5)
            ok("finti: annullata una rinomina di sole maiuscole, il nome di prima torna (%s)",
               fatta and "ab cd.txt" in nomi(), ultimo_avviso())
            riapri(lambda: os.rename(vecchio, vecchio))

        @blocco
        def annulla_le_sole_maiuscole_col_file_in_uso():
            vecchio = sul_disco("ab cd.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("AB CD"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            fatta = "AB CD.txt" in nomi()
            with open(vecchio):  # aperto così non si può rinominare
                azzera(); w.con([CTRL], ord("Z")); time.sleep(1.5)
                detto = ultimo_avviso()
            ok("finti: ...col file in uso lo dice, senza passare dalla shell (%s)",
               fatta and detto.startswith("Impossibile annullare") and "in uso" in detto, detto)
            w.con([CTRL], ord("Z")); time.sleep(1.5)
            ok("finti: ...e resta da annullare: liberato il file, torna il nome di prima (%s)",
               "ab cd.txt" in nomi(), ultimo_avviso())
            riapri(lambda: os.rename(vecchio, vecchio))

        @blocco
        def annulla_le_sole_maiuscole_con_la_casella_aperta():
            vecchio = sul_disco("ab cd.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("AB CD"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            w.con([CTRL], ord("Z")); w.tasto(F2)  # la casella si apre prima che l'annullamento torni
            time.sleep(1.5); w.testo("q"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            ok("finti: annullate le sole maiuscole con la casella aperta, resta selezionato il nome senza estensione (%s)",
               "q.txt" in nomi(), [n for n in nomi() if n.casefold().startswith(("q", "ab cd"))])
            riapri(lambda: rimetti(sul_disco("q.txt"), vecchio), lambda: rimetti(sul_disco("q"), vecchio),
                   lambda: os.rename(vecchio, vecchio))

        @blocco
        def file_nuovo_col_nome_di_prima():
            # «tardi»: l'esito arriva 3 s dopo lo spostamento; intanto da fuori nasce un file col nome di prima e la
            # cartella si rilegge
            vecchio, nuovo = sul_disco("ab cd.txt"), sul_disco("r-tardi.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("r-tardi"); w.aspetta_letti(); w.tasto(ENTER)
            for _ in range(3000):  # fitto: deve nascere prima della rilettura dello spostamento (WATCH_BATCH)
                if os.path.exists(nuovo):
                    break
                time.sleep(0.001)
            fatta = os.path.exists(nuovo)
            open(vecchio, "w").close(); time.sleep(1.2)
            durante = copiata()
            ok("finti: un file nuovo col nome di prima non prende il cursore (%s)",
               fatta and durante == ["r-tardi.txt"], durante)
            time.sleep(3.0)  # l'esito
            w.testo("r-tardi"); w.aspetta_letti(); azzera(); w.con([CTRL], ord("A"))
            w.con([CTRL, SHIFT], ord("C")); time.sleep(0.8)
            volte = registro_letto(registro).count(nuovo)
            ok("finti: ...né, a esito arrivato, il nome nuovo due volte nella lista (%s)", volte == 1, volte)
            riapri(lambda: os.remove(vecchio), lambda: rimetti(nuovo, vecchio))

        @blocco
        def cartella_rinominata_nessun_avviso_di_spostamento():
            # la notifica dello spostamento arriva all'altro riquadro prima dell'esito della rinomina («tardi»)
            nuovo = sul_disco("r-tardi")
            in_sotto_a_destra(False); w.tasto(END); w.assesta("un file a destra", 1.0)
            w.tasto(F6); w.assesta("riquadro sinistro", 0.5); w.tasto(HOME); azzera()
            w.tasto(F2); w.testo("r-tardi"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo); time.sleep(4.5)
            n = quanti("Cartella spostata")
            w.tasto(F6); w.tasto(HOME); visto = percorso_copiato()
            ok("finti: rinominata la cartella aperta nell'altro riquadro, lì niente «Cartella spostata in» (%s)",
               fatta and n == 0 and visto == [os.path.join(nuovo, "abx.txt")], str((n, visto)))
            riapri(lambda: rimetti(nuovo, sul_disco("sotto")))

        @blocco
        def cartella_annullata_nessun_avviso_di_spostamento():
            nuovo, vecchio = sul_disco("r-tardi"), sul_disco("sotto")
            in_sotto_a_destra(False); w.tasto(END); w.assesta("un file a destra", 1.0)
            w.tasto(F6); w.assesta("riquadro sinistro", 0.5); w.tasto(HOME)
            w.tasto(F2); w.testo("r-tardi"); w.aspetta_letti(); w.tasto(ENTER)
            fatta = arriva(nuovo); time.sleep(4.5); azzera()
            w.con([CTRL], ord("Z"))
            fatta = arriva(vecchio) and fatta; time.sleep(4.5)
            n = quanti("Cartella spostata")
            ok("finti: annullata quella rinomina, di nuovo niente «Cartella spostata in» nell'altro riquadro (%s)",
               fatta and n == 0, n)
            riapri(lambda: rimetti(nuovo, vecchio))

        @blocco
        def nome_chiesto_preso_da_un_file_nuovo():
            # «lento»: lo spostamento parte dopo 3 s; intanto da fuori nasce un file col nome chiesto, e non riesce
            altro = sul_disco("r-lento.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("r-lento"); w.aspetta_letti(); w.tasto(ENTER)
            time.sleep(0.5)
            with open(altro, "w") as f:
                f.write("di un altro")
            time.sleep(4.5)  # la rilettura, poi l'esito
            visto = copiata()
            ok("finti: un file nuovo col nome chiesto, la rinomina non riesce e il cursore resta sulla voce (%s)",
               visto == ["ab cd.txt"], visto)
            riapri(lambda: os.remove(altro))

        @blocco
        def annulla_le_sole_maiuscole_accentate():
            vecchio, prima = sul_disco("ab cd.txt"), sul_disco("è uno.txt")
            sulla_riga_due(); w.tasto(F2); w.testo("è uno"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            w.tasto(F2); w.testo("È uno"); w.aspetta_letti(); w.tasto(ENTER); time.sleep(1.5)
            fatta = "È uno.txt" in nomi(); azzera()
            w.con([CTRL], ord("Z")); time.sleep(1.5)
            ok("finti: annullate le sole maiuscole di una lettera accentata (%s)",
               fatta and "è uno.txt" in nomi(), ultimo_avviso())
            riapri(lambda: rimetti(prima, vecchio))

        # Ogni gesto fermato dalla rinomina lo dice, una volta per gesto (le altre strade: non_apre, comandi_sulla_…)
        def lo_dice(gesto):
            """Il gesto, con la cartella che si sta rinominando: quante volte esce «Rinomina in corso»."""
            azzera(); gesto(); time.sleep(0.8)
            return quanti(IN_CORSO)

        def chiudi_fermo():
            w.tasto(ESC); lascia_andare(); arriva(sul_disco("r-fermo"))
            riapri(lambda: rimetti(sul_disco("r-fermo"), sul_disco("sotto")))

        @blocco
        def invio_e_clic_centrale_lo_dicono():
            anteprima(); rinomina_ferma()
            n = lo_dice(lambda: w.tasto(ENTER))
            ok("finti: Invio sulla cartella che si sta rinominando lo dice (%s)", n == 1, n)
            n = lo_dice(lambda: centrale(*RIGA_SOTTO_TIPO))
            ok("finti: il clic centrale sulla cartella che si sta rinominando lo dice (%s)", n == 1, n)
            chiudi_fermo()

        @blocco
        def indietro_lo_dice():
            anteprima(); w.tasto(ENTER); w.assesta("sotto", 0.8); w.con([ALT], UP); w.assesta("su", 0.8)
            rinomina_ferma()
            n = lo_dice(lambda: w.con([ALT], LEFT))
            ok("finti: ← verso la cartella che si sta rinominando lo dice (%s)", n == 1, n)
            chiudi_fermo()

        @blocco
        def nuova_scheda_e_dividi_lo_dicono():
            in_sotto_a_destra(True)
            n = lo_dice(lambda: w.con([CTRL], ord("T")))
            ok("finti: Ctrl+T sulla cartella che si sta rinominando lo dice (%s)", n == 1, n)
            n = lo_dice(lambda: w.con([ALT, SHIFT], DOWN))  # in basso: a destra il riquadro è già stretto
            ok("finti: Dividi sulla cartella che si sta rinominando lo dice (%s)", n == 1, ultimo_avviso())
            chiudi_fermo()

        @blocco
        def nome_non_valido_resta_col_gesto_fermato():
            anteprima(); rinomina_ferma(); w.tasto(DOWN); w.tasto(F2); w.testo("<"); w.aspetta_letti()
            n = lo_dice(lambda: w.clic(*PREFERITO))
            ok("finti: il gesto fermato non copre l'avviso del nome non valido che ha dato lui (%s)",
               n == 0 and ultimo_avviso().startswith(NONVALIDO), ultimo_avviso())
            chiudi_fermo()

        PROFILI_TXT = os.path.join(os.environ["APPDATA"], "z-f-dev", "profili.txt")

        def salva_profilo(nome):
            w.con([CTRL, SHIFT], ord("P")); time.sleep(0.5); w.tasto(UP); w.tasto(ENTER); time.sleep(0.3)
            w.testo(nome); w.tasto(ENTER); time.sleep(1.0)

        def salvato(nome):
            return os.path.exists(PROFILI_TXT) and nome in open(PROFILI_TXT, encoding="utf-8-sig").read()

        def senza_profili():
            if os.path.exists(PROFILI_TXT):
                os.remove(PROFILI_TXT)

        @blocco
        def profilo_con_la_cartella_in_rinomina():
            senza_profili()
            scheda_dentro(); salva_profilo("prova213a")
            ok("finti: il profilo senza rinomine si salva", salvato("prova213a"))
            riapri(senza_profili)
            scheda_dentro(); rinomina_ferma(); azzera(); salva_profilo("prova213b")
            ok("finti: il profilo con una scheda nella cartella che si sta rinominando non si salva, e lo dice (%s)",
               not salvato("prova213b") and quanti(IN_CORSO) == 1, quanti(IN_CORSO))
            chiudi_fermo()

        @blocco
        def profilo_con_la_rinomina_di_un_altra_finestra():
            # la rinomina è di un'altra finestra: il salvataggio di questa lo sa lo stesso
            senza_profili()
            anteprima(); w.tasto(ENTER); w.assesta("sotto", 0.8)
            note = set(w.mie())
            w.con([CTRL], ord("N")); nuova = w.altra_finestra(note)
            visto = "nessuna finestra nuova"
            if nuova:
                prima_h, w.h = w.h, nuova
                in_fondo(w.h); U.EnableWindow(w.h, False); time.sleep(1.5)
                w.con([ALT], UP); time.sleep(1.0); rinomina_ferma(); time.sleep(0.3)
                altra, w.h = w.h, prima_h
                azzera(); salva_profilo("prova213c")
                visto = (salvato("prova213c"), quanti(IN_CORSO))
                lascia_andare(); arriva(sul_disco("r-fermo")); time.sleep(0.5)
                U.PostMessageW(altra, 0x10, 0, 0); time.sleep(1.0)
            ok("finti: il profilo non si salva nemmeno se la rinomina è di un'altra finestra (%s)", visto == (False, 1), str(visto))
            riapri(lambda: rimetti(sul_disco("r-fermo"), sul_disco("sotto")), senza_profili)

    # 12. cambio di riquadro con F6. Lascia due riquadri
    @blocco
    def riquadri():
        vuota(); w.con([ALT, SHIFT], RIGHT); time.sleep(1.5)
        # il campo del riquadro di sinistra, anche stretto, e niente a destra: lì compare l'avviso del riquadro,
        # che può venire dal blocco di prima e scadere in mezzo al caso
        meta = (256, 866, 386, 892)
        w.tasto(F6); time.sleep(0.5)
        vuota(); w.testo("abc"); r_abc = w.vedi(meta)
        vuota(); w.testo("xabc"); r_xabc = w.vedi(meta)
        vuota(); w.testo("ab")
        w.tasto(F6); time.sleep(0.5); r_fermo = w.vedi(meta)  # il campo "ab" del riquadro non attivo
        w.tasto(F6); time.sleep(0.5)
        w.lontano(); w.clic(340, Y_CAMPO); w.tasto(HOME)
        w.tasto(F6); time.sleep(0.5)
        ok("cambio di riquadro: il campo lasciato non ha la casella", w.vedi(meta) == r_fermo)
        w.lontano(); w.clic(340, Y_CAMPO); w.tasto(HOME); w.testo("c")
        ok("primo clic sul campo di un riquadro non attivo: lo attiva e basta (abc)", w.vedi(meta) == r_abc)
        w.lontano(); w.clic(340, Y_CAMPO); w.tasto(HOME); w.aspetta_letti(); w.testo("x")
        fuori()
        ok("il secondo clic dà la casella: Home poi x va all'inizio (xabc)", r_xabc != r_abc and w.vedi(meta) == r_xabc)
        vuota(); w.testo("ab"); c = dove_cursore(meta); w.tasto(F6); time.sleep(0.5)
        ok("riquadro non attivo: il suo campo non ha il cursore", senza_cursore(c, meta))

    def collega(lnk, destinazione):
        subprocess.run(["powershell", "-NoProfile", "-Command",
                        "$l=(New-Object -ComObject WScript.Shell).CreateShortcut($env:ZL); $l.TargetPath=$env:ZT; $l.Save()"],
                       check=True, capture_output=True, env=dict(os.environ, ZL=lnk, ZT=destinazione))

    def apri_con_destinazione(cartella):
        """La finestra da capo in cartella, con la colonna Destinazione e senza anteprima, il cursore sulla prima voce."""
        riapri(cartella=cartella, impostazioni=IMPOSTAZIONI.replace(
            "colonne=tipo,data,dimensione", "colonne=destinazione,tipo").replace("anteprima=1", "anteprima=0"))
        time.sleep(1.0)
        w.tasto(HOME)

    scelti = scegli(blocchi, voluti, tutti)
    if finti:
        exe = compila_finti(AVVISI + COMANDI)  # dopo la scelta: un --caso scritto male non aspetta la compilazione

    rimetti_dati = salva_dati("impostazioni.txt", "preferiti.txt", "profili.txt")
    scrivi_dati("impostazioni.txt", IMPOSTAZIONI)
    try:
        radice = cartelle()
        scrivi_dati("preferiti.txt", os.path.join(radice, "sotto") + "\n")  # i punti dei casi della rinomina
        w.apri(os.path.abspath(exe), radice)
        serve = set().union(*(testi for _, _, testi in scelti))  # solo i riferimenti dei blocchi scelti
        for t in sorted(serve - {""}):
            rif[t] = dalla_lista(t)
        if "" in serve:
            vuota()
            rif[""] = w.vedi(CAMPO)
        for f, _, _ in scelti:
            f()
    finally:
        w.chiudi()
        rimetti_dati()
    esiti.chiudi(tutti if voluti else None)


def dalla_pv(w, t):
    """Il campo dell'anteprima con t scritto dalla sua lista: parte con la tastiera alla lista principale e la
    lascia all'anteprima (Tab). Backspace e non Esc, che a filtro vuoto ridà la tastiera alla lista."""
    w.con([], TAB)
    for _ in range(4):
        w.tasto(BACK)
    w.testo(t)
    return w.vedi(CAMPO_PV)


if __name__ == "__main__":
    main()
