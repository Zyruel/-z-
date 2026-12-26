# [z]f — la casella del campo del filtro (DESIGN comune §7, "campo del filtro"; prompt 177), a soli messaggi:
# niente mouse né tastiera veri, niente appunti veri (Ctrl+C, X e V no, salvo --finti, sotto). La finestra
# z-f-dev parte ridotta, va sotto tutte le altre senza attivarsi, disabilitata (non prende la tastiera di chi
# usa il PC), e si chiude per PID. Ogni caso confronta i pixel del campo con quelli dello stesso testo scritto
# dalla lista (o della lista, per la selezione), quindi non ha immagini salvate.
# I tasti con Ctrl, Maiusc o Alt: lo stato della tastiera del solo thread della finestra di prova
# (AttachThreadInput + SetKeyboardState), non quello della tastiera vera.
#
# Uso (da Bash, nella cartella del progetto, con build\z-f-dev.exe compilato):
#   bash prove/dati-dev.sh salva casella
#   python -I -X utf8 prove/filtro-casella-prova.py [--exe <file> | --finti] [--caso <testo>]… [--foto]
#   bash prove/dati-dev.sh rimetti casella
# Esce con 1 se un caso non torna; con --foto salva le foto dei casi falliti in build\casella-<numero>.png (e in
# build\casella-cursore.png quella di quando il cursore del campo o della casella del nome non si trova, che ferma
# il lancio).
# --caso <testo> (ripetibile, mentre si corregge) fa girare solo i blocchi che hanno un caso il cui nome
# contiene il testo (maiuscole e minuscole uguali): pochi secondi, e il riepilogo dice «N casi su M».
# Un blocco è un pezzo che riparte da vuota(), con uno o più casi che si passano lo stato. Una foto, in un
# caso, si prende in due modi: vedi() per ciò che deve cambiare e per i testi di riferimento (appena due di
# fila sono uguali), resta() per ciò che non deve cambiare e per ogni «prima» di un confronto (l'attesa intera).
# Tra un messaggio in coda e il seguente non si aspetta: arrivano in ordine. Si aspetta (aspetta_letti) prima di
# una foto di vedi() e prima di premere i modificatori, perché lì i messaggi devono essere già stati letti.
# L'app disegna solo a coda vuota, quindi tra due messaggi di fila può non esserci un frame: ciò che un caso vuole
# disegnato nel mezzo (il bersaglio di un clic che cambia coi messaggi di prima, un difetto che nasce disegnando)
# chiede una foto o un'attesa lì.
# Scrive impostazioni.txt, preferiti.txt e profili.txt di z-f-dev e li rimette.
# Con --finti compila (MSVC) una copia temporanea di app\ e core\ con gli appunti finti e aggiunge i casi
# di Ctrl+V e Ctrl+X che arrivano a menu aperto, quelli che leggono gli avvisi della rinomina e quelli della sua
# regola (prompt 202: la casella del nome è aperta solo finché ha i tasti). Gli appunti veri non si leggono né si
# scrivono: il testo da incollare è "cab" e arriva tardi, il taglio non riesce; nella copia non si apre nessun file e "Sposta nel
# Cestino" scrive solo i nomi in un registro. Ctrl+V e Ctrl+X si mandano solo a quella copia. Lì anche i due
# menu di Windows (il completo e quello del launcher) non compaiono, restano «aperti» 4 secondi, e il registro
# segna ogni menu nostro chiuso da sé (lo aspetta menu-lista-prova.py).
import ast, contextlib, ctypes, hashlib, inspect, os, runpy, shutil, subprocess, sys, textwrap, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
F = runpy.run_path(os.path.join(QUI, "finestra-prova.py"))  # cattura, cattura_ferma, png, lp, finestre
sys.stdout.reconfigure(encoding="utf-8")
U = ctypes.windll.user32
K = ctypes.windll.kernel32
U.AttachThreadInput.argtypes = [W.DWORD, W.DWORD, W.BOOL]
U.SetKeyboardState.argtypes = [ctypes.c_void_p]
U.GetKeyboardState.argtypes = [ctypes.c_void_p]
lp = F["lp"]

CTRL, SHIFT, ALT = 0x11, 0x10, 0x12
ALTGR = 0xA5  # VK_RMENU: AltGr è Ctrl più l'Alt destro, e arriva come WM_KEYDOWN
ENTER = 13
BACK, TAB, ESC, END, HOME, LEFT, UP, RIGHT, DOWN, DEL, F2, F6 = 8, 9, 27, 35, 36, 37, 38, 39, 40, 46, 113, 117
APPS = 93  # il tasto del menu
PREMUTI = (0x201, 0x203, 0x204, 0x207)  # i messaggi di un tasto del mouse premuto: da lì conta il doppio clic
# Coordinate dell'area interna 1384 x 892 a 96 DPI, con le impostazioni scritte qui sotto
MISURA = (1400, 900)
CAMPO = (256, 866, 556, 892)      # il campo del filtro della lista
CAMPO_PV = (1088, 866, 1204, 892) # quello dell'anteprima di una cartella
NOME = (288, 103, 386, 119)       # dentro la casella del nome sulla prima riga della lista (anche col riquadro diviso)
NOME2 = (288, 129, 386, 145)      # e sulla seconda
NOME_PV = (1119, 103, 1165, 119)  # e su quella dell'anteprima
LISTA = (256, 98, 1080, 860)      # le righe della lista
SCHEDE = (256, 4, 760, 36)        # la fila delle schede, con una, due o tre
ANTEPRIMA = (1088, 98, 1384, 860) # le righe della cartella nell'anteprima
TESTO = (1090, 104, 1300, 140)    # la prima riga del testo nell'anteprima (zz.txt)
PAROLA = (1110, 115)              # un punto sulla sua prima parola, «alfa»
Y_CAMPO = 879
VUOTO = (700, 879)                # barra di stato tra filtro e contatori: niente da cliccare, la casella perde la tastiera
LETTI = 0.15                      # quanto si dà alla finestra, dall'ultimo messaggio in coda, per averlo letto
LETTI_PRIMA_DI_MANDARE = 0.3      # di più prima di un messaggio mandato: se non li ha letti, l'ordine cambia
FINTI_DIR = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "finti")  # la copia di --finti
IMPOSTAZIONI = """dimensione=13
carattere=Segoe UI
tema=scuro
animazioni=0
barra_laterale=1
barra_laterale_larghezza=252
barra_tempi=0
colonne=tipo,data,dimensione
estensioni=1
anteprima=1
anteprima_larghezza=300
anteprima_posizione=destra
anteprima_vista=dettagli
dimensione_cartelle=0
riapri_schede=0
finestre_separate=0
aggiornamenti=0
"""


class Finestra:
    p = h = None
    ultimo_clic = 0.0  # quando è partito l'ultimo tasto del mouse premuto (time.monotonic)
    ultimo_post = 0.0  # e l'ultimo messaggio in coda, di qualsiasi tipo
    ridotta = 0.5      # quanto resta ridotta a icona prima di essere mostrata: la lista si legge senza altezza
    pronte = None      # con un dict (lo dà la suite), gli schermi già a cose fatte di assesta()

    def apri(self, exe, cartella):
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: non prende la tastiera di chi sta scrivendo
        self.h = None
        self.ultimo_clic = self.ultimo_post = 0.0  # un processo nuovo non ha visto i clic di prima
        self.p = subprocess.Popen([exe, "--new-window", cartella], startupinfo=si,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(500):
            time.sleep(0.02)
            mie = [t for t in F["finestre"](("z-f-dev",)) if t[1] == self.p.pid]
            if mie:
                self.h = mie[0][0]
                break
        if not self.h:
            self.chiudi()
            sys.exit("la finestra di prova non è partita")
        time.sleep(self.ridotta)
        U.ShowWindow(self.h, 4)  # SW_SHOWNOACTIVATE
        U.SetWindowPos(self.h, W.HWND(1), 60, 60, MISURA[0], MISURA[1], 0x0010)  # HWND_BOTTOM, SWP_NOACTIVATE
        # disabilitata: i messaggi le arrivano lo stesso, ma l'app a ogni clic chiama SetFocus, e la finestra
        # andava in primo piano; ciò che si scrive al PC finiva lì, e perso il fuoco il cursore del filtro spariva
        U.EnableWindow(self.h, False)
        r = W.RECT()
        U.GetClientRect(self.h, ctypes.byref(r))
        if (r.right, r.bottom) != (MISURA[0] - 16, MISURA[1] - 8) or U.GetDpiForWindow(self.h) != 96:
            self.chiudi()
            sys.exit("area interna %d x %d a %d DPI: le coordinate sono per 1384 x 892 a 96" % (r.right, r.bottom, U.GetDpiForWindow(self.h)))
        self.assesta(("apri", cartella), 1.5)

    def impronta(self, passo_ms):
        return hashlib.sha1(F["cattura"](self.h, False, passo_ms)[0]).digest()

    def assesta(self, chiave, massimo):
        """Aspetta che la finestra abbia finito dopo un passaggio (l'avvio, una cartella, una scheda, un riquadro):
        `massimo` secondi, meno se lo schermo è già, per due foto di fila, uno di quelli che per la stessa chiave si
        sono visti almeno due volte dopo l'attesa intera (una sola potrebbe essere il PC carico, a cose non fatte).
        Uno schermo diverso, anche di un punto, aspetta tutto: la prova non va avanti prima su uno schermo che non
        ha visto a cose fatte. Solo dove si aspetta ciò che si vede: non dove l'attesa lascia arrivare un esito in
        ritardo."""
        if self.pronte is None:
            time.sleep(massimo)
            return
        visti = self.pronte.setdefault(chiave, {})  # schermo -> quante volte dopo l'attesa intera
        fine = time.monotonic() + massimo
        if any(n > 1 for n in visti.values()):
            self.aspetta_letti()
            prima = None
            while time.monotonic() < fine:
                ora = self.impronta(40)
                if ora == prima and visti.get(ora, 0) > 1:
                    return
                prima = ora
        time.sleep(max(0, fine - time.monotonic()))
        ora = self.impronta(0)
        visti[ora] = visti.get(ora, 0) + 1

    def cambia(self, gesto, massimo):
        """Il gesto, poi si aspetta che lo schermo sia diverso da prima e fermo (due foto di fila uguali, a un
        decimo di secondo), al più `massimo` secondi: per una cartella che si apre."""
        if self.pronte is None:
            gesto()
            time.sleep(massimo)
            return
        self.aspetta_letti()  # ciò che è già partito disegnato: se no sembrerebbe il cambiamento del gesto
        prima = ultima = self.impronta(40)
        gesto()
        fine = time.monotonic() + massimo
        self.aspetta_letti()
        while time.monotonic() < fine:
            ora = self.impronta(100)
            if ora != prima and ora == ultima:
                return
            ultima = ora

    def chiudi(self):
        if not self.p:
            return
        if self.h and self.p.poll() is None:
            U.PostMessageW(self.h, 0x10, 0, 0)
        try:
            self.p.wait(5)
        except subprocess.TimeoutExpired:
            self.p.kill()  # per PID: è il processo avviato qui

    def post(self, m, wp, lpar):
        U.PostMessageW(self.h, m, wp, lpar)
        self.ultimo_post = time.monotonic()
        if m in PREMUTI:
            self.ultimo_clic = self.ultimo_post

    def aspetta_letti(self, quanto=LETTI):
        """Aspetta che la finestra abbia letto i messaggi in coda: `quanto` dall'ultimo messo in coda. Un messaggio
        mandato li scavalca (un SendMessage di WM_NULL non dice che sono stati letti), e due foto di una finestra
        che non li ha ancora letti sono uguali."""
        time.sleep(max(0, self.ultimo_post + quanto - time.monotonic()))

    def clic(self, x, y, mk=0):
        self.post(0x200, 0, lp(x, y))
        self.post(0x201, 1 | mk, lp(x, y))
        self.post(0x202, 0, lp(x, y))

    def lontano(self):
        """Il clic dopo non è il secondo di un doppio clic: aspetta ciò che manca, dall'ultimo mandato, al tempo
        del doppio clic di Windows più 0,1 s."""
        time.sleep(max(0, self.ultimo_clic + U.GetDoubleClickTime() / 1000 + 0.1 - time.monotonic()))

    def doppio(self, x, y):
        self.clic(x, y)
        self.post(0x203, 1, lp(x, y))
        self.post(0x202, 0, lp(x, y))

    def destro(self, x, y):
        self.post(0x200, 0, lp(x, y))
        self.post(0x204, 2, lp(x, y))
        self.post(0x205, 0, lp(x, y))

    def testo(self, t):
        b = t.encode("utf-16-le")  # un WM_CHAR per unità UTF-16, come Windows per un'emoji
        for i in range(0, len(b), 2):
            self.post(0x102, b[i] | b[i + 1] << 8, 0)

    def tasto(self, vk):
        sc = U.MapVirtualKeyW(vk, 4)
        base = 1 | (sc & 0xFF) << 16 | (1 << 24 if (sc & 0xFF00) in (0xE000, 0xE100) else 0)
        self.post(0x100, vk, base)
        self.post(0x101, vk, base | 0xC0000000)

    @contextlib.contextmanager
    def premuti(self, mods):
        """Nel blocco lo stato di tastiera del thread della finestra ha premuti questi tasti; i messaggi in coda da
        prima sono già stati letti."""
        # o si leggerebbero coi modificatori premuti, o quello mandato nel blocco li scavalcherebbe
        self.aspetta_letti(LETTI_PRIMA_DI_MANDARE)
        tid, me = U.GetWindowThreadProcessId(self.h, None), K.GetCurrentThreadId()
        if not U.AttachThreadInput(me, tid, True):
            sys.exit("AttachThreadInput non riuscita")
        prima, stato = (ctypes.c_ubyte * 256)(), (ctypes.c_ubyte * 256)()
        U.GetKeyboardState(prima)
        ctypes.memmove(stato, prima, 256)
        for m in mods:
            stato[m] = 0x80
            if m == ALT:
                stato[0xA4] = 0x80  # VK_LMENU
            if m == ALTGR:
                stato[CTRL] = stato[ALT] = 0x80
        U.SetKeyboardState(stato)
        try:
            yield
        finally:
            U.SetKeyboardState(prima)
            U.AttachThreadInput(me, tid, False)

    def con(self, mods, vk):
        """Un tasto con i modificatori: mandato (SendMessage) mentre lo stato di tastiera del thread li ha premuti."""
        with self.premuti(mods):
            alt = ALT in mods
            U.SendMessageTimeoutW(self.h, 0x104 if alt else 0x100, vk, 1 | (1 << 29 if alt else 0), 2, 3000,
                                  ctypes.byref(ctypes.c_size_t()))
        self.post(0, 0, 0)  # WM_NULL: il ciclo torna e disegna

    def vedi(self, zona):
        """I pixel di una zona dell'area interna, per ciò che deve cambiare e per i testi di riferimento."""
        self.aspetta_letti()
        return ritaglio(F["cattura_ferma"](self.h), zona)

    def resta(self, zona):
        """Gli stessi pixel dopo l'attesa intera: per ciò che non deve cambiare (un risultato in ritardo
        passerebbe a torto) e per il «prima» di un confronto: preso presto, farebbe passare a torto un «è
        cambiato» e fallire a torto un «non è cambiato»."""
        return ritaglio(F["cattura"](self.h, False, 450), zona)

    def resta_zone(self, *zone):
        """Più zone come resta(), ritagliate dalla stessa foto: un'attesa sola."""
        foto = F["cattura"](self.h, False, 450)
        return [ritaglio(foto, z) for z in zone]

    def foto(self, out):
        raw, w, hh = F["cattura"](self.h, False, 100)
        F["png"](out, w, hh, raw)


def ritaglio(cattura, zona):
    raw, w, hh = cattura
    x0, y0, x1, y1 = zona
    return b"".join(raw[(y * w + x0) * 4:(y * w + x1) * 4] for y in range(y0, y1))


def cartelle():
    radice = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "casella")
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
    return radice


def letti(f, chiamate=("ok",)):
    """I nomi dei casi (il primo argomento di ok, o delle altre `chiamate`) e i testi di riferimento (rif["…"]) di
    un blocco, letti dal suo sorgente: così stanno in un posto solo e si sanno prima di farlo girare."""
    casi, testi = [], set()
    for n in ast.walk(ast.parse(textwrap.dedent(inspect.getsource(f)))):
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in chiamate:
            casi.append((n.lineno, n.args[0].value))
        elif isinstance(n, ast.Subscript) and isinstance(n.value, ast.Name) and n.value.id == "rif":
            testi.add(n.slice.value)
    return [nome for _, nome in sorted(casi)], testi


def casi_voluti(argomenti):
    """I testi di --caso (ripetibile); usata anche da destinazione-vaia-prova.py, come scegli()."""
    voluti = []
    for i, x in enumerate(argomenti):
        if x == "--caso":
            if i + 1 == len(argomenti):
                sys.exit("--caso vuole un testo")
            voluti.append(argomenti[i + 1].casefold())
    return voluti


def scegli(blocchi, voluti, tutti):
    """I blocchi (funzione, nomi dei casi, …) con un caso che contiene uno dei testi; senza testi, tutti."""
    scelti = [b for b in blocchi if not voluti or any(v in n.casefold() for v in voluti for n in b[1])]
    if not scelti:
        nomi = "\n  ".join(n.replace(" (%s)", "") for n in tutti)  # il %s è il posto di ciò che il caso ha visto
        sys.exit("nessun caso contiene %s. I casi:\n  %s" % (" né ".join('"%s"' % v for v in voluti), nomi))
    return scelti


# --- appunti finti (--finti) ----------------------------------------------------------------------
# Che cosa cambia nella copia temporanea: (file, testo di oggi, testo della copia). Ognuno deve esserci una
# volta sola: se il codice cambia, la prova si ferma invece di toccare gli appunti veri
FINTI = (
    # L'esito finto del testo (e del taglio, sotto) arriva quando la prova lo lascia andare: crea il file di
    # ZF_FINTI_VIA, che qui si toglie (al più dopo 30 s). Senza la variabile (menu-lista-prova.py) dopo 2,5 s
    ("core/text.cpp", "static void clipTextRun(std::unique_ptr<ClipText> c) {\n    c->text = clipGetText(nullptr);",
     'static void fintiAspetta() {\n'
     '    wchar_t p[MAX_PATH];\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_VIA", p, MAX_PATH)) { Sleep(2500); return; }\n'
     '    for (int i = 0; i < 1500 && !DeleteFileW(p); i++) Sleep(20);\n'
     '}\n'
     'static void clipTextRun(std::unique_ptr<ClipText> c) {\n'
     '    fintiAspetta(); c->text = L"cab";'),
    ("core/text.cpp", "static void clipSetRun(std::unique_ptr<ClipSet> c) {\n    double t0 = nowMs();\n",
     'static void fintiScrivi(const wchar_t* che, const std::wstring& t) {\n'
     '    wchar_t p[MAX_PATH];\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_LOG", p, MAX_PATH)) return;\n'
     # condiviso (0x40, _SH_DENYNO): le prove lo rileggono di continuo, e un lettore aperto farebbe perdere la riga
     '    FILE* f = _wfsopen(p, L"a, ccs=UTF-8", 0x40);\n'
     '    if (!f) return;\n'
     '    fwprintf(f, L"%s %s\\n", che, t.c_str()); fclose(f);\n'
     '}\n'
     'static void clipSetRun(std::unique_ptr<ClipSet> c) {\n'
     '    if (c->target) { fintiAspetta(); c->err = 5; } else c->ok = true;\n'
     '    fintiScrivi(L"testo", c->text);\n'
     '    HWND to = c->hwnd;\n'
     '    workPost<WM_APP_CLIPSET>(to, c.release());\n'
     '    return;\n'
     '    double t0 = nowMs();\n'),
    ("app/z-f/shell.cpp", "static bool clipHasFiles() {\n", "static bool clipHasFiles() {\n    return false;\n"),
    ("app/z-f/shell.cpp", "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n",
     "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n    return true;\n"),
    ("app/z-f/shell.cpp", "static void shellOpenStart(const std::wstring& path) {\n",
     'static void shellOpenStart(const std::wstring& path) {\n    fintiScrivi(L"apre", path.substr(path.find_last_of(L\'\\\\\') + 1));\n'
     '    return;\n'),
    # I menu di Windows non compaiono: restano «aperti» per 4 secondi, per il cursore del filtro
    ("app/z-f/launcher.cpp", "popupMenuRun(req)", "(Sleep(4000), 0)"),
    ("app/z-f/shell.cpp", "if (m && current() && GetForegroundWindow() == r->main) {", "if (m && current()) {"),
    ("app/z-f/shell.cpp", "        SetForegroundWindow(w);\n", ""),
    ("app/z-f/shell.cpp", "(UINT)TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, r->pt.x, r->pt.y, w, nullptr)",
     "(Sleep(4000), 0u)"),
    # menu-lista-prova.py: il momento in cui il menu si chiude da sé
    ("app/z-f/menu.cpp", "static void menuAimClose() {\n", 'static void menuAimClose() {\n    fintiScrivi(L"menu", L"chiuso");\n'),
    # La finestra del confronto (menu-lista-prova.py) non è disabilitata e può prendere il fuoco: quando lo perde
    # (chi usa il PC) il menu si chiuderebbe in mezzo a un caso, che qui non prova il fuoco
    ("app/z-f/input.cpp", "    case WM_KILLFOCUS:\n        tipHide();\n        menuClose();\n",
     "    case WM_KILLFOCUS:\n        tipHide();\n"),
    ("app/z-f/fileops.cpp", "static void fsRun(std::unique_ptr<FsJob> own) {\n    FsJob* j = own.get();\n",
     'static void fsRun(std::unique_ptr<FsJob> own) {\n    FsJob* j = own.get();\n'
     '    if (j->b.find(L"lento") != std::wstring::npos) Sleep(3000); // menu-lista-prova.py\n'),
    ("app/z-f/fileops.cpp", "static void recyclePaths(std::vector<std::wstring> src) {\n",
     'static void recyclePaths(std::vector<std::wstring> src) {\n'
     '    for (const std::wstring& s : src) fintiScrivi(L"cestino", s.substr(s.find_last_of(L\'\\\\\') + 1));\n'
     '    return;\n'),
)

# Solo per questa prova. Nel registro tutti gli avvisi (si conta quale resta per ultimo). Una cartella col nome
# «lento» arriva 2,5 s dopo essere stata letta: è l'esito in ritardo di «Vai a», di un preferito o di «Ricollega…».
# Il tasto laterale sopra la barra del titolo (WM_APPCOMMAND) legge il punto da wParam (coordinate dello schermo) e
# non dal mouse vero, e una cartella aperta da fuori non porta la finestra davanti. Non in FINTI: menu-lista-prova.py
# conta tutte le righe del registro
AVVISI = (
    ("app/z-f/shell.cpp", "static void notice(const std::wstring& text, bool info, uint32_t icon) {\n",
     'static void notice(const std::wstring& text, bool info, uint32_t icon) {\n'
     '    fintiScrivi(L"avviso", text);\n'),
    ("app/z-f/listing.cpp", "    workPost<WM_APP_LISTING>(r->hwnd, l);\n",
     '    if (!r->refresh && r->path.find(L"lento") != std::wstring::npos) Sleep(2500);\n'
     '    workPost<WM_APP_LISTING>(r->hwnd, l);\n'),
    ("app/z-f/input.cpp", "!gotoIsOpen() && !A.menu.open) {\n            POINT c;\n            GetCursorPos(&c);\n",
     "!gotoIsOpen() && !A.menu.open) {\n            POINT c;\n"
     "            c = POINT{ (short)LOWORD(wp), (short)HIWORD(wp) };\n"),
    ("app/z-f/tabs.cpp", "        SetForegroundWindow(A.hwnd);\n    }\n    if (path.empty()",
     "    }\n    if (path.empty()"),
    # con «tardi» nel nome l'esito di una rinomina arriva 3 s dopo lo spostamento: la rilettura lo precede
    ("app/z-f/fileops.cpp", "        err = MoveFileExW(longPath(j->a).c_str(), longPath(j->b).c_str(), 0) ? 0 : GetLastError();\n",
     "        err = MoveFileExW(longPath(j->a).c_str(), longPath(j->b).c_str(), 0) ? 0 : GetLastError();\n"
     '        if (j->b.find(L"tardi") != std::wstring::npos) Sleep(3000);\n'),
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

# Le zone e i punti dei casi della rinomina (con la barra laterale aperta e, in preferiti.txt, la sola «sotto»)
PERCORSO = (256, 40, 1290, 66)   # la riga del percorso, fino a ☆
LATO = (0, 40, 250, 860)         # la barra laterale
FRECCIA_INDIETRO, FRECCIA_AVANTI, FRECCIA_SU = (271, 52), (303, 52), (335, 52)
SEGMENTO = (866, 53)             # «z-f-prova» nel percorso
CHEVRON = (963, 53)              # la «›» dopo la cartella
VUOTO_PERCORSO = (1100, 53)
PROFILI, BARRA_BTN = (50, 18), (17, 18)
PROFILO = (65, 53)                # il primo profilo nella tendina
RIGA_SOTTO_TIPO = (720, 111)      # la riga di «sotto», sul tipo: fuori dalla casella del nome
BARRA = (256, 866, 1384, 892)     # la barra in fondo ad anteprima chiusa, con l'avviso
PREFERITO, UNITA = (64, 80), (96, 142)
OPZIONI_BTN, OPZIONI_ANTEPRIMA = (16, 879), (971, 364)
GRUPPO_PREFERITI = (16, 90)      # a barra chiusa, nella banda
ANTEPRIMA_BTN = (1363, 52)       # ◨
SOTTO_ICONA = (300, 111)         # la riga di «sotto» nella lista
RIGA_PV = (1110, 111)            # la prima riga della cartella nell'anteprima
RIGA_PV_TIPO = (1340, 111)       # e la stessa, fuori dalla casella del nome
SCHEDA_1, CHIUDI_2, PIU = (350, 19), (682, 19), (711, 19)  # con due schede
CHIUDI_DESTRA = (1029, 19)       # la × della scheda del riquadro di destra, con due riquadri
DESTINAZIONE = (1000, 137)       # la destinazione del collegamento, nella sua cartella di prova


def compila_finti(altri=()):
    """altri: cambi in più, come quelli di FINTI, di chi li chiede (destinazione-vaia-prova.py)."""
    shutil.rmtree(FINTI_DIR, ignore_errors=True)
    for d in ("app", "core"):
        shutil.copytree(os.path.join(QUI, "..", d), os.path.join(FINTI_DIR, d))
    shutil.copy(os.path.join(QUI, "..", "build.bat"), FINTI_DIR)
    for nome, vecchio, nuovo in FINTI + tuple(altri):
        f = os.path.join(FINTI_DIR, nome)
        t = open(f, encoding="utf-8", newline="").read()
        crlf = "\r\n" in t
        t = t.replace("\r\n", "\n")
        if t.count(vecchio) != 1:
            sys.exit("--finti: in %s non c'è (una volta) %r" % (nome, vecchio))
        t = t.replace(vecchio, nuovo)
        open(f, "w", encoding="utf-8", newline="\r\n" if crlf else "\n").write(t)
    r = subprocess.run(["cmd", "/c", ".\\build.bat", "z-f", "dev"], cwd=FINTI_DIR, capture_output=True)
    exe = os.path.join(FINTI_DIR, "build", "z-f-dev.exe")
    if r.returncode or not os.path.exists(exe):
        sys.exit("--finti: compilazione fallita\n" + r.stdout.decode("cp850", "replace")[-3000:])
    return exe


def lascia_andare():
    """La copia finta che aspetta (il testo incollato, il taglio non riuscito, la copia di
    destinazione-vaia-prova.py) va avanti: crea il file di ZF_FINTI_VIA, che lei toglie."""
    via = os.environ["ZF_FINTI_VIA"]
    open(via, "w").close()
    for _ in range(250):
        if not os.path.exists(via):
            return
        time.sleep(0.02)
    os.remove(via)
    # un caso che guarda che non succeda niente passerebbe senza che l'esito sia mai arrivato
    sys.exit("nessuna copia finta aspettava di essere lasciata andare")


def appunti(w, blocco, ok, vuota, campo, fuori, rif, registro):
    """I blocchi di Ctrl+V e Ctrl+X il cui esito arriva a menu aperto. Solo sulla copia di --finti."""
    V, X = ord("V"), ord("X")
    # la finestra senza la barra in fondo: lì l'avviso del taglio di prima scade da sé, e «è cambiato» passerebbe a torto
    SOPRA = (0, 0, 1384, 860)

    def attendi():
        w.aspetta_letti(LETTI_PRIMA_DI_MANDARE)  # i gesti di prima, letti col testo ancora in arrivo
        lascia_andare()  # il testo (o il "non riuscito") finto arriva ora
        time.sleep(0.3)

    def righe():
        return open(registro, encoding="utf-8-sig").read().split("\n")[:-1] if os.path.exists(registro) else []

    def azzera():
        if os.path.exists(registro):
            os.remove(registro)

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
        fatto = righe()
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
    registro = os.path.join(FINTI_DIR, "build", "appunti-finti.txt") if finti else ""
    if finti:
        os.environ["ZF_FINTI_LOG"] = registro  # lo eredita la finestra di prova
        os.environ["ZF_FINTI_VIA"] = os.path.join(FINTI_DIR, "build", "via-finto")
    foto = "--foto" in a
    voluti = casi_voluti(a)

    w = Finestra()
    w.ridotta, w.pronte = 0.1, {}  # nessun caso conta sull'avvio ridotto a icona
    esiti = []
    blocchi = []  # (funzione, nomi dei casi, testi di riferimento), nell'ordine in cui girano
    tutti = []    # i nomi di tutti i casi
    rif = {}      # testo -> il campo com'è con quel testo scritto dalla lista, senza casella

    def blocco(f):
        casi, testi = letti(f)
        blocchi.append((f, casi, testi))
        tutti.extend(casi)
        return f

    def ok(nome, vero, nota=""):
        esiti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome % nota if "%s" in nome else nome))
        if not vero and foto:
            w.foto(os.path.join(QUI, "..", "build", "casella-%d.png" % (tutti.index(nome) + 1)))

    def vuota():
        """Filtro vuoto, tastiera alla lista, cursore sulla prima voce."""
        w.tasto(ESC)
        w.lontano()
        w.clic(*VUOTO)
        w.tasto(ESC)
        w.tasto(HOME)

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

    # le ripetizioni del tasto Menu tenuto: il menu aperto resta
    @blocco
    def menu_tenuto():
        vuota(); chiuso = w.resta(LISTA)
        w.post(0x100, APPS, 1 | 1 << 24); time.sleep(0.4)
        aperto = w.resta(LISTA)
        w.post(0x100, APPS, 1 | 1 << 24 | 1 << 30); time.sleep(0.4)
        ok("tasto Menu tenuto: la ripetizione non chiude il menu", aperto != chiuso and w.resta(LISTA) == aperto)
        w.tasto(ESC)

    # il cursore del campo nascosto quando i tasti vanno altrove (DESIGN comune §7, "campo del filtro"; prompt 186)
    def colonne(pix, zona):
        larga = zona[2] - zona[0]
        return [b"".join(pix[(y * larga + x) * 4:(y * larga + x) * 4 + 4] for y in range(zona[3] - zona[1]))
                for x in range(larga)]

    def dove_cursore(zona=CAMPO):
        """Le colonne del cursore nel campo dove ora vanno i tasti: la differenza con lo stesso campo a menu aperto,
        che non lo disegna."""
        a = colonne(w.resta(zona), zona)
        w.tasto(APPS)
        b = colonne(w.resta(zona), zona)
        w.tasto(ESC)
        c = [x for x in range(len(a)) if a[x] != b[x]]
        if not c or c[-1] - c[0] > 3:
            if foto:  # il lancio si ferma qui, senza un caso fallito da fotografare
                w.foto(os.path.join(QUI, "..", "build", "casella-cursore.png"))
            raise SystemExit("il cursore del campo non si trova: colonne %r" % c)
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
        if not qui or qui[-1] - qui[0] > 1:
            if foto:  # il lancio si ferma qui, senza un caso fallito da fotografare
                w.foto(os.path.join(QUI, "..", "build", "casella-cursore.png"))
            raise SystemExit("il cursore della casella del nome non si trova: colonne %r" % diverse)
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
        return os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "casella", *nome)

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
        def azzera_registro():
            for _ in range(50):  # l'app può star scrivendo la sua riga, e Windows non toglie un file aperto
                try:
                    if os.path.exists(registro):
                        os.remove(registro)
                    return
                except PermissionError:
                    time.sleep(0.1)
            sys.exit("il registro finto resta occupato: " + registro)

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
            # Maiusc+F10 (il suo WM_CONTEXTMENU con Maiusc premuto): il menu completo, che la shell prepara con calma
            with w.premuti([SHIFT]):
                U.SendMessageTimeoutW(w.h, 0x7B, w.h, -1, 2, 3000, ctypes.byref(ctypes.c_size_t()))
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

    def riapri(*a_finestra_chiusa):
        """La finestra da capo nella cartella di prova, con le impostazioni di partenza: dopo un gesto che è passato.
        Con delle funzioni le chiama mentre la finestra è chiusa: i file rimessi a posto li trova all'apertura."""
        w.chiudi()
        w.h = None
        for f in a_finestra_chiusa:
            f()
        open(imp, "w", encoding="utf-8", newline="\r\n").write(IMPOSTAZIONI)  # dopo la chiusura, che può salvarle
        w.apri(os.path.abspath(exe), sul_disco())

    def stato():
        w.post(0x200, 0, lp(*VUOTO))  # il mouse via: né hover né tooltip nelle foto
        return tuple(w.resta(z) for z in (LISTA, SCHEDE, PERCORSO, LATO))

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
        """In «sotto» col cursore su abx.txt: ← e ↑ hanno dove andare. Torna come si risale."""
        anteprima(); w.tasto(ENTER); w.assesta("sotto", 0.8)
        return lambda: (w.con([ALT], UP), time.sleep(0.8))

    def con_avanti():
        """Di nuovo su, dopo essere stati in «sotto» e tornati indietro: → ha dove andare."""
        anteprima(); w.tasto(ENTER); w.assesta("sotto", 0.8); w.con([ALT], LEFT); w.assesta("tornati", 0.8)

    def due_schede():
        """Due schede sulla cartella di prova, la seconda attiva col cursore su un file."""
        anteprima(); w.con([CTRL], ord("T")); w.assesta("due schede", 0.8); sulla_riga_due()
        return lambda: (w.con([CTRL], ord("W")), time.sleep(0.8))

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
            t = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            return t.count("avviso " + testo)

        azzera = azzera_registro

        # l'anteprima chiusa col mouse con la sua rinomina aperta: un avviso dice che il nome non è applicato
        CHIUSA = "Nome non applicato: l'anteprima è chiusa"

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
            w.chiudi()
            w.h = None
            open(imp, "w", encoding="utf-8", newline="\r\n").write(IMPOSTAZIONI)
            w.apri(os.path.abspath(exe), tanti)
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
            U.SetWindowPos(w.h, W.HWND(1), 60, 60, 620, MISURA[1], 0x0010); time.sleep(1.5)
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

        # la cartella cambia senza un clic con la casella della lista aperta (prompt 200)
        CAMBIATA = "Nome non applicato: la cartella è cambiata"
        AVV = (256, 866, 600, 892)  # dove la barra in fondo mostra l'avviso

        def ultimo_avviso():
            t = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            righe = [r[7:] for r in t.split("\n") if r.startswith("avviso ")]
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

        def sullo_schermo(x, y):
            p = W.POINT(x, y)
            U.ClientToScreen(w.h, ctypes.byref(p))
            return lp(p.x, p.y)

        def laterale(x, y):
            """Il tasto Indietro del mouse sopra la barra del titolo: il punto, nella copia, sta in wParam."""
            w.post(0x319, sullo_schermo(x, y), 0x8001 << 16)

        def due_riquadri():
            """Due riquadri, quello di sinistra attivo col cursore sulla seconda riga."""
            anteprima(); w.con([ALT, SHIFT], RIGHT); w.assesta("due riquadri", 1.5)
            w.tasto(F6); w.assesta("riquadro sinistro", 0.5)
            vuota(); w.tasto(DOWN); w.assesta("riquadri, riga due", 0.3)

    def nc_clic(x, y):
        """Il clic sullo spazio vuoto della barra del titolo (WM_NCLBUTTONDOWN su HTCAPTION). Il rilascio in coda
        chiude subito il ciclo di spostamento di Windows."""
        p = W.POINT(x, y)
        U.ClientToScreen(w.h, ctypes.byref(p))
        w.post(0xA1, 2, lp(p.x, p.y))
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
            r = ctypes.c_size_t()
            w.aspetta_letti(LETTI_PRIMA_DI_MANDARE)
            U.SendMessageTimeoutW(w.h, 0x400 + 77, 0, 0, 2, 3000, ctypes.byref(r))
            return r.value

        def aperti_col_programma():
            t = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            return t.count("apre ")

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
                riapri(lambda: rimetti(nuovo, vecchio))
            return ", ".join(male)

        def nc_centrale(x, y):
            p = W.POINT(x, y)
            U.ClientToScreen(w.h, ctypes.byref(p))
            w.post(0xA7, 2, lp(p.x, p.y))  # WM_NCMBUTTONDOWN su HTCAPTION
            w.post(0xA8, 2, lp(p.x, p.y))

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
        def non_apre(gesto, da=anteprima, vecchio=("sotto",), nome="r-lento", zone=(PERCORSO, SCHEDE)):
            """F2 sulla voce, un nome valido e il gesto che l'aprirebbe: "" se il nome si applica e basta."""
            f = sul_disco(*vecchio)
            nuovo = os.path.join(os.path.dirname(f), nome + os.path.splitext(f)[1])
            da(); w.tasto(F2); w.testo(nome); w.aspetta_letti(); azzera()
            w.post(0x200, 0, lp(*VUOTO)); prima = w.resta_zone(*zone)
            w.lontano(); gesto(); time.sleep(4.0)
            male = []
            if aperte():
                male.append("casella aperta")
            w.post(0x200, 0, lp(*VUOTO))
            if w.resta_zone(*zone) != prima:
                male.append("si è aperto")
            if quanti("") or aperti_col_programma():  # nemmeno un tentativo finito in un avviso
                male.append("tentato di aprire")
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
            male = non_apre(doppio_dopo_il_nome, nome="r-nuovo", zone=(PERCORSO,))
            ok("regola: ...anche col secondo clic a nome già cambiato (%s)", not male, male)
            male = non_apre(lambda: w.clic(*PREFERITO))
            ok("regola: il preferito della cartella in rinomina non si apre (%s)", not male, male)
            male = non_apre(lambda: w.clic(*SCHEDA_1), scheda_dentro)
            ok("regola: una scheda dentro la cartella in rinomina non si attiva (%s)", not male, male)
            male = non_apre(lambda: w.destro(*RIGA_SOTTO_TIPO), zone=((720, 140, 900, 400),))
            ok("regola: il destro sulla cartella in rinomina non apre il suo menu (%s)", not male, male)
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
            fermo = aperte() == 0 and w.resta(PERCORSO) == percorso and quanti("") == 0
            ok("regola: → verso la cartella in rinomina non ci va", fermo and arriva(sul_disco("r-lento")))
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
            ok("regola: la destinazione dentro la cartella in rinomina non si apre",
               aperte() == 0 and w.resta(PERCORSO) == percorso and quanti("") == 0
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
            ok("regola: il preferito rilasciato a nome già cambiato non si apre",
               titolo() == prima and quanti("") == 0 and arriva(sul_disco("r-nuovo")), titolo())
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
            p = W.POINT(1360, 17)
            U.ClientToScreen(w.h, ctypes.byref(p))
            w.lontano(); w.post(0xA1, 20, lp(p.x, p.y)); w.post(0xA2, 20, lp(p.x, p.y))  # la × della finestra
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

        def scritto(che):
            """I nomi che la copia ha mandato al programma associato («apre») o al Cestino («cestino»)."""
            t = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            return [r[len(che) + 1:] for r in t.split("\n") if r.startswith(che + " ")]

        @blocco
        def regola_la_lista_si_riordina_sotto_il_mouse():
            # «ab cd.txt», rinominato, va in fondo: tra la pressione e il rilascio sotto il mouse, sulla terza riga,
            # al posto di ab.txt arriva abc.txt. L'azione resta di ab.txt, la voce premuta
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            w.lontano(); w.post(0x200, 0, lp(*RIGA3_TIPO)); w.post(0x204, 2, lp(*RIGA3_TIPO)); time.sleep(0.8)
            w.post(0x205, 0, lp(*RIGA3_TIPO)); time.sleep(0.8)
            w.tasto(ESC); w.tasto(DEL); time.sleep(0.8)
            visto = scritto("cestino")
            ok("regola: il destro resta della voce premuta, anche se la lista si riordina (%s)", visto == ["ab.txt"], visto)
            riapri(lambda: rimetti(sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")))
            sulla_riga_due(); w.tasto(F2); w.testo("r-nuovo"); w.aspetta_letti(); azzera()
            w.lontano(); w.clic(*RIGA3_TIPO); time.sleep(0.8)
            w.post(0x203, 1, lp(*RIGA3_TIPO)); w.post(0x202, 0, lp(*RIGA3_TIPO)); time.sleep(0.8)
            visto = scritto("apre")
            ok("regola: il doppio clic apre la voce del primo clic, anche se la lista si riordina (%s)",
               visto == ["ab.txt"], visto)
            riapri(lambda: rimetti(sul_disco("r-nuovo.txt"), sul_disco("ab cd.txt")))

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
        w.chiudi()
        w.h = None
        open(imp, "w", encoding="utf-8", newline="\r\n").write(  # dopo la chiusura, che può salvarle
            IMPOSTAZIONI.replace("colonne=tipo,data,dimensione", "colonne=destinazione,tipo").replace("anteprima=1", "anteprima=0"))
        w.apri(os.path.abspath(exe), cartella)
        time.sleep(1.0)
        w.tasto(HOME)

    scelti = scegli(blocchi, voluti, tutti)
    if finti:
        exe = compila_finti(AVVISI)  # dopo la scelta: un --caso scritto male non aspetta la compilazione

    imp = os.path.join(os.environ["APPDATA"], "z-f-dev", "impostazioni.txt")
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    pref = os.path.join(os.path.dirname(imp), "preferiti.txt")
    prima = {f: open(f, "rb").read() if os.path.exists(f) else None
             for f in (imp, pref, os.path.join(os.path.dirname(imp), "profili.txt"))}
    open(imp, "w", encoding="utf-8", newline="\r\n").write(IMPOSTAZIONI)
    try:
        radice = cartelle()
        with open(pref, "w", encoding="utf-8", newline="\r\n") as f:  # i punti dei casi della rinomina
            f.write(os.path.join(radice, "sotto") + "\n")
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
        for f, b in prima.items():
            if b is None:
                if os.path.exists(f):
                    os.remove(f)
            else:
                with open(f, "wb") as g:
                    g.write(b)
    quanti = "%d casi su %d" % (len(esiti), len(tutti)) if voluti else "%d casi" % len(esiti)
    print("%s, %d falliti" % (quanti, esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


def disegnato(pix):
    """La zona non è di un colore solo: senza una cartella nell'anteprima il suo campo non c'è, e due zone
    vuote sarebbero uguali qualunque cosa faccia la casella."""
    return len({pix[i:i + 4] for i in range(0, len(pix), 4)}) > 2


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
