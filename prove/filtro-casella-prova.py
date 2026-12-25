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
# di Ctrl+V e Ctrl+X che arrivano a menu aperto o con due rinomine aperte, e quelli che leggono gli avvisi della
# rinomina. Gli appunti veri non si leggono né si
# scrivono: il testo da incollare è "cab" e arriva tardi, il taglio non riesce; nella copia non si apre nessun file e "Sposta nel
# Cestino" scrive solo i nomi in un registro. Ctrl+V e Ctrl+X si mandano solo a quella copia. Lì anche i due
# menu di Windows (il completo e quello del launcher) non compaiono, restano «aperti» 4 secondi, e il registro
# segna ogni menu nostro chiuso da sé (lo aspetta menu-lista-prova.py).
import ast, contextlib, ctypes, inspect, os, runpy, shutil, subprocess, sys, textwrap, time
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

    def apri(self, exe, cartella):
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: non prende la tastiera di chi sta scrivendo
        self.p = subprocess.Popen([exe, "--new-window", cartella], startupinfo=si,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(100):
            time.sleep(0.1)
            mie = [t for t in F["finestre"](("z-f-dev",)) if t[1] == self.p.pid]
            if mie:
                self.h = mie[0][0]
                break
        if not self.h:
            self.chiudi()
            sys.exit("la finestra di prova non è partita")
        time.sleep(0.5)
        U.ShowWindow(self.h, 4)  # SW_SHOWNOACTIVATE
        U.SetWindowPos(self.h, W.HWND(1), 60, 60, MISURA[0], MISURA[1], 0x0010)  # HWND_BOTTOM, SWP_NOACTIVATE
        # disabilitata: i messaggi le arrivano lo stesso, ma l'app a ogni clic chiama SetFocus, e la finestra
        # andava in primo piano; ciò che si scrive al PC finiva lì, e perso il fuoco il cursore del filtro spariva
        U.EnableWindow(self.h, False)
        time.sleep(1.5)
        r = W.RECT()
        U.GetClientRect(self.h, ctypes.byref(r))
        if (r.right, r.bottom) != (MISURA[0] - 16, MISURA[1] - 8) or U.GetDpiForWindow(self.h) != 96:
            self.chiudi()
            sys.exit("area interna %d x %d a %d DPI: le coordinate sono per 1384 x 892 a 96" % (r.right, r.bottom, U.GetDpiForWindow(self.h)))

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


def letti(f):
    """I nomi dei casi (il primo argomento di ok) e i testi di riferimento (rif["…"]) di un blocco, letti dal
    suo sorgente: così stanno in un posto solo e si sanno prima di farlo girare."""
    casi, testi = [], set()
    for n in ast.walk(ast.parse(textwrap.dedent(inspect.getsource(f)))):
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "ok":
            casi.append((n.lineno, n.args[0].value))
        elif isinstance(n, ast.Subscript) and isinstance(n.value, ast.Name) and n.value.id == "rif":
            testi.add(n.slice.value)
    return [nome for _, nome in sorted(casi)], testi


# --- appunti finti (--finti) ----------------------------------------------------------------------
# Che cosa cambia nella copia temporanea: (file, testo di oggi, testo della copia). Ognuno deve esserci una
# volta sola: se il codice cambia, la prova si ferma invece di toccare gli appunti veri
FINTI = (
    ("core/text.cpp", "c->text = clipGetText(nullptr);", 'Sleep(2500); c->text = L"cab";'),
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
     '    if (c->target) { Sleep(2500); c->err = 5; } else c->ok = true;\n'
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
)

# Le zone e i punti dei casi «clic fermi» (con la barra laterale aperta e, in preferiti.txt, la sola «sotto»)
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


def appunti(w, blocco, ok, vuota, campo, fuori, rif, registro):
    """I blocchi di Ctrl+V e Ctrl+X il cui esito arriva a menu aperto. Solo sulla copia di --finti."""
    V, X = ord("V"), ord("X")
    # la finestra senza la barra in fondo: lì l'avviso del taglio di prima scade da sé, e «è cambiato» passerebbe a torto
    SOPRA = (0, 0, 1384, 860)

    def attendi():
        time.sleep(3.2)  # il testo (o il "non riuscito") finto arriva dopo 2,5 s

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
    foto = "--foto" in a
    voluti = []  # i testi di --caso
    for i, x in enumerate(a):
        if x == "--caso":
            if i + 1 == len(a):
                sys.exit("--caso vuole un testo")
            voluti.append(a[i + 1].casefold())

    w = Finestra()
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
        time.sleep(1.0)

    def rinomina_rimasta():
        """F2 sulla voce del cursore e un nome non valido: la casella resta aperta."""
        w.tasto(F2); w.testo("<"); w.tasto(ENTER); time.sleep(0.5)

    def casella_nome(zona=NOME):
        """La casella di rinomina_rimasta com'è col cursore (i tasti sono suoi) e senza (sono altrove). Senza è la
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

    @blocco
    def cursore_menu_di_windows():
        vuota(); w.testo("ab"); c = dove_cursore()
        w.post(0x211, 0, 0); time.sleep(0.3)  # WM_ENTERMENULOOP: il menu di sistema, senza aprirlo davvero
        ok("menu di sistema aperto: il campo non ha il cursore", senza_cursore(c))
        w.post(0x212, 0, 0)
        ok("menu di sistema chiuso: il cursore torna", w.vedi(CAMPO) == rif["ab"])

    # con una rinomina rimasta aperta il cursore va dove vanno i caratteri (prompt 192): nel filtro dell'altra lista
    # o nella casella del nome, mai in tutti e due
    @blocco
    def cursore_rinomina_rimasta():
        anteprima(); dalla_pv(w, "yx"); w.lontano(); w.clic(1145, Y_CAMPO); pv_box = w.vedi(CAMPO_PV); w.tasto(ESC)
        anteprima(); dalla_pv(w, "yx"); w.tasto(APPS); pv_senza = w.vedi(CAMPO_PV); w.tasto(ESC)
        anteprima(); rinomina_rimasta(); con, senza = casella_nome()
        w.lontano(); w.clic(1145, Y_CAMPO); w.testo("yx")
        ok("rinomina rimasta aperta, si scrive nel filtro dell'anteprima: il cursore è nel filtro",
           disegnato(pv_box) and pv_box != pv_senza and w.vedi(CAMPO_PV) == pv_box)
        ok("...e la casella del nome non ce l'ha", w.resta(NOME) == senza)
        fuori()
        ok("i tasti tornati alla lista: il cursore torna nella casella del nome", w.vedi(NOME) == con)
        ok("...e il filtro dell'anteprima non ce l'ha", w.resta(CAMPO_PV) == pv_senza)
        w.tasto(ESC)

    def torna_nella_casella_dell_anteprima():
        """Il clic nella casella del nome dell'anteprima le ridà i tasti, col cursore dopo "<"."""
        w.lontano(); w.clic(1160, 111); w.tasto(HOME); w.tasto(RIGHT)

    @blocco
    def cursore_rinomina_rimasta_anteprima():
        vuota(); w.testo("o"); w.tasto(APPS); o_senza = w.vedi(CAMPO); w.tasto(ESC)
        anteprima(); w.con([], TAB); w.tasto(HOME); rinomina_rimasta(); con, senza = casella_nome(NOME_PV)
        fuori(); w.testo("o")
        ok("rinomina rimasta aperta nell'anteprima, si scrive nella lista: il cursore è nel suo filtro",
           w.vedi(CAMPO) == rif["o"])
        ok("...e la casella del nome nell'anteprima non ce l'ha", w.resta(NOME_PV) == senza)
        torna_nella_casella_dell_anteprima()  # Tab è fermo (prompt 197): ci si torna col clic
        ok("i tasti tornati all'anteprima: il cursore torna nella sua casella", w.vedi(NOME_PV) == con)
        ok("...e il filtro della lista non ce l'ha", w.resta(CAMPO) == o_senza)
        w.tasto(ESC)

    @blocco
    def cursore_rinomina_rimasta_pannelli():
        anteprima(); rinomina_rimasta(); con, senza = casella_nome()
        w.post(0x211, 0, 0); time.sleep(0.3)  # WM_ENTERMENULOOP, come in cursore_menu_di_windows
        ok("menu di sistema: la casella del nome non ha il cursore", w.vedi(NOME) == senza)
        w.post(0x212, 0, 0)
        ok("menu di sistema chiuso: il cursore torna nella casella del nome", w.vedi(NOME) == con)
        w.lontano(); w.clic(1040, Y_CAMPO)  # il controllo della vista: un menu di [z]f, la rinomina resta
        ok("menu di [z]f: la casella del nome non ha il cursore", w.vedi(NOME) == senza)
        w.tasto(ESC)
        ok("menu di [z]f chiuso: il cursore torna nella casella del nome", w.vedi(NOME) == con)
        w.post(0x8, 0, 0); time.sleep(0.3)  # WM_KILLFOCUS: un'altra applicazione davanti
        ok("con un'altra applicazione davanti la casella del nome non ha il cursore", w.vedi(NOME) == senza)
        w.post(0x7, 0, 0)  # WM_SETFOCUS
        ok("tornando nella finestra il cursore torna nella casella del nome", w.vedi(NOME) == con)
        w.tasto(ESC)

    # con la rinomina rimasta aperta il clic nella casella del nome ridà i tasti alla sua lista (prompt 195)
    @blocco
    def clic_nella_casella_del_nome():
        anteprima(); rinomina_rimasta(); con, senza = casella_nome()
        w.lontano(); w.clic(1145, Y_CAMPO); w.testo("yx"); w.aspetta_letti()
        w.lontano(); w.clic(370, 111)  # nella casella, dopo il testo: il cursore va in fondo, com'era
        ok("clic nella casella del nome dopo il filtro dell'anteprima: il cursore torna lì", w.vedi(NOME) == con)
        pv = w.resta(CAMPO_PV); w.testo("z")
        ok("...e ciò che si scrive va nel nome, non nel filtro dell'anteprima",
           w.vedi(NOME) != con and w.resta(CAMPO_PV) == pv)
        w.tasto(ESC)

    @blocco
    def clic_nella_casella_del_nome_anteprima():
        anteprima(); w.con([], TAB); w.tasto(HOME); rinomina_rimasta(); con, senza = casella_nome(NOME_PV)
        campo(); w.testo("o"); w.aspetta_letti()  # "o" lascia "sotto": l'anteprima resta
        w.lontano(); w.clic(1160, 111); w.tasto(HOME); w.tasto(RIGHT)  # il cursore dopo "<", com'era
        ok("con le liste scambiate: il clic nella casella del nome nell'anteprima le ridà i tasti", w.vedi(NOME_PV) == con)
        lista = w.resta(CAMPO); w.testo("z")
        ok("...e ciò che si scrive va nel nome, non nel filtro della lista",
           w.vedi(NOME_PV) != con and w.resta(CAMPO) == lista)
        w.tasto(ESC)

    # con due rinomine aperte il clic nella casella di una conferma quella dell'altra, come ogni clic altrove
    # (revisione del 195). Si guarda il disco della cartella di prova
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
        if os.path.exists(nuovo):
            os.rename(nuovo, vecchio)
            time.sleep(1.0)

    @blocco
    def clic_nella_casella_conferma_l_altra():
        anteprima(); rinomina_rimasta()
        w.lontano(); w.clic(1110, 111); w.tasto(F2); w.testo("nuovo"); w.aspetta_letti()  # abx.txt nell'anteprima
        w.lontano(); w.clic(370, 111)  # nella casella del nome della lista
        nuovo = sul_disco("sotto", "nuovo.txt")
        ok("il clic nella casella del nome della lista conferma la rinomina nell'anteprima", arriva(nuovo))
        w.tasto(ESC); rimetti(nuovo, sul_disco("sotto", "abx.txt"))

    # il contrario no: confermare quella della lista cambierebbe l'anteprima, e la casella cliccata sparirebbe
    @blocco
    def clic_nella_casella_dell_anteprima_non_la_toglie():
        anteprima(); w.con([], TAB); w.tasto(HOME); rinomina_rimasta()
        w.lontano(); w.clic(300, 111); w.tasto(F2); w.testo("sotto2"); w.aspetta_letti()  # "sotto" nella lista
        w.lontano(); w.clic(1160, 111); time.sleep(1.5)  # nella casella del nome dell'anteprima
        w.con([CTRL], ord("A")); w.testo("nuovo.txt"); w.tasto(ENTER)
        nuovo, altro = sul_disco("sotto", "nuovo.txt"), sul_disco("sotto2")
        ok("il clic nella casella del nome nell'anteprima la lascia scrivere: quella della lista resta aperta",
           arriva(nuovo) and not os.path.exists(altro))
        w.tasto(ESC); rimetti(nuovo, sul_disco("sotto", "abx.txt")); rimetti(altro, sul_disco("sotto"))

    # Indietro di mouse e tastiere multimediali con una rinomina aperta: come il clic su ← la conferma; con un
    # nome non valido non cambia cartella, come Alt+← (revisione del 195)
    def indietro_con_rinomina(manda):
        anteprima(); w.tasto(ENTER); time.sleep(0.8)  # in "sotto", col cursore su abx.txt
        w.tasto(F2); w.testo("<"); w.tasto(ENTER); time.sleep(0.5); casella = w.resta(NOME)
        manda(); time.sleep(0.8)
        restata = disegnato(casella) and w.resta(NOME) == casella
        w.tasto(ESC); w.tasto(F2); w.testo("nuovo"); w.aspetta_letti()
        manda()
        nuovo = sul_disco("sotto", "nuovo.txt")
        fatta = arriva(nuovo)
        time.sleep(0.8)
        rimetti(nuovo, sul_disco("sotto", "abx.txt"))
        return restata, fatta

    @blocco
    def tasto_indietro_con_rinomina():
        # WM_APPCOMMAND, APPCOMMAND_BROWSER_BACKWARD (1)
        restata, fatta = indietro_con_rinomina(lambda: w.post(0x319, w.h, 1 << 16))
        ok("tasto Indietro della tastiera, nome non valido: la cartella non cambia", restata)
        ok("tasto Indietro della tastiera: il nome scritto si conferma", fatta)

    @blocco
    def tasto_laterale_con_rinomina():
        # WM_XBUTTONDOWN, XBUTTON1, sulla lista
        restata, fatta = indietro_con_rinomina(lambda: w.post(0x20B, 1 << 16 | 0x20, lp(600, 400)))
        ok("tasto laterale Indietro, nome non valido: la cartella non cambia", restata)
        ok("tasto laterale Indietro: il nome scritto si conferma", fatta)

    # durante una rinomina niente menu, nemmeno dal tasto Menu nell'altra lista
    @blocco
    def tasto_menu_con_rinomina():
        anteprima(); rinomina_rimasta()
        w.lontano(); w.clic(1145, Y_CAMPO); box = w.vedi(CAMPO_PV); lista = w.resta(LISTA)
        w.tasto(APPS)  # un menu aperto toglierebbe il cursore dal campo, o coprirebbe la lista
        ok("rinomina aperta nella lista, tasto Menu nell'anteprima: nessun menu",
           w.resta(CAMPO_PV) == box and w.resta(LISTA) == lista)
        w.tasto(ESC); fuori(); w.tasto(ESC)

    # con la rinomina rimasta aperta nell'anteprima e i tasti nella lista (o nel suo filtro) i comandi della finestra
    # sono fermi, come con quella della lista (prompt 197). Ogni confronto è con lo stato di partenza
    def rinomina_nell_anteprima():
        """F2 e un nome non valido nell'anteprima di "sotto", poi i tasti di nuovo alla lista."""
        w.con([], TAB); w.tasto(HOME); rinomina_rimasta(); fuori()

    def chiudi_la_rinomina_nell_anteprima():
        torna_nella_casella_dell_anteprima(); w.tasto(ESC)

    @blocco
    def comandi_fermi_schede():
        anteprima(); una = w.resta(SCHEDE)
        w.con([CTRL], ord("T")); time.sleep(0.8); rinomina_nell_anteprima()
        casella = w.resta(NOME_PV)
        def fermo(mods, vk):  # le schede com'erano subito prima: un cambio e il suo contrario non si compensano
            prima = w.resta(SCHEDE)
            w.con(mods, vk); time.sleep(0.8)
            return disegnato(casella) and w.resta(SCHEDE) == prima and w.resta(NOME_PV) == casella
        ok("rinomina aperta nell'anteprima, tasti nella lista: Ctrl+1 non cambia scheda", fermo([CTRL], ord("1")))
        ok("...Ctrl+Tab nemmeno", fermo([CTRL], TAB))
        ok("...Ctrl+T non ne apre un'altra", fermo([CTRL], ord("T")))
        ok("...Ctrl+W non la chiude", fermo([CTRL], ord("W")))
        campo()
        ok("...anche coi tasti nel filtro della lista: Ctrl+T", fermo([CTRL], ord("T")))
        fuori(); chiudi_la_rinomina_nell_anteprima()
        for _ in range(3):
            if w.resta(SCHEDE) != una:
                w.con([CTRL], ord("W")); time.sleep(0.8)

    def comando_fermo_in_cartella(manda, annulla):
        """Con la cronologia piena (in "sotto" e di nuovo su), la rinomina nell'anteprima e i tasti nella lista:
        vero se il comando non cambia né la lista né la casella. annulla rimette a posto se è passato."""
        anteprima(); w.tasto(ENTER); time.sleep(0.8); w.con([ALT], UP); time.sleep(0.8)
        rinomina_nell_anteprima()
        lista, casella = w.resta(LISTA), w.resta(NOME_PV)
        manda(); time.sleep(1.0)
        fermo = disegnato(casella) and w.resta(LISTA) == lista and w.resta(NOME_PV) == casella
        if fermo:
            chiudi_la_rinomina_nell_anteprima()
        else:
            annulla(); time.sleep(1.0)
        return fermo

    @blocco
    def comando_fermo_alt_su():
        ok("...Alt+↑ non sale", comando_fermo_in_cartella(lambda: w.con([ALT], UP), lambda: w.con([ALT], LEFT)))

    @blocco
    def comando_fermo_alt_sinistra():
        ok("...Alt+← non torna indietro",
           comando_fermo_in_cartella(lambda: w.con([ALT], LEFT), lambda: w.con([ALT], UP)))

    @blocco
    def comando_fermo_tasto_indietro():
        ok("...il tasto Indietro della tastiera nemmeno",
           comando_fermo_in_cartella(lambda: w.post(0x319, w.h, 1 << 16), lambda: w.con([ALT], UP)))

    @blocco
    def comando_fermo_tasto_laterale():
        ok("...né il tasto laterale del mouse",
           comando_fermo_in_cartella(lambda: w.post(0x20B, 1 << 16 | 0x20, lp(600, 400)), lambda: w.con([ALT], UP)))

    @blocco
    def comando_fermo_alt_p():
        ok("...Alt+P non chiude l'anteprima",
           comando_fermo_in_cartella(lambda: w.con([ALT], ord("P")), lambda: w.con([ALT], ord("P"))))

    @blocco
    def comando_fermo_divisione():
        ok("...Alt+Shift+→ non divide il riquadro",
           comando_fermo_in_cartella(lambda: w.con([ALT, SHIFT], RIGHT), lambda: w.con([CTRL], ord("W"))))

    if finti:
        # la casella dell'anteprima sparisce perché l'anteprima passa a un'altra voce: un avviso dice che il nome
        # non è stato applicato (prompt 197). La stessa cartella riletta non avvisa e la casella resta
        def avvisi():
            t = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            return t.count("avviso Nome non applicato: l'anteprima è cambiata")

        def azzera_registro():
            for _ in range(50):  # l'app può star scrivendo la sua riga, e Windows non toglie un file aperto
                try:
                    if os.path.exists(registro):
                        os.remove(registro)
                    return
                except PermissionError:
                    time.sleep(0.1)
            sys.exit("il registro finto resta occupato: " + registro)

        def avviso_dopo(manda):
            anteprima(); rinomina_nell_anteprima(); azzera_registro()
            prima = avvisi()
            manda(); time.sleep(1.5)
            return prima == 0 and avvisi() == 1

        @blocco
        def avviso_la_cartella_sparisce():
            ok("finti: scritto nel filtro della lista, la cartella sparisce: un avviso dice che il nome non è applicato",
               avviso_dopo(lambda: w.testo("cab")))
            w.tasto(ESC)

        @blocco
        def avviso_lista_vuota():
            ok("finti: il filtro non lascia niente, l'anteprima si svuota: l'avviso",
               avviso_dopo(lambda: w.testo("q")))
            w.tasto(ESC)

        @blocco
        def avviso_un_altra_cartella():
            os.makedirs(sul_disco("tre"), exist_ok=True); time.sleep(1.0)
            ok("finti: Giù su un'altra cartella: l'avviso", avviso_dopo(lambda: w.tasto(DOWN)))
            vuota(); os.rmdir(sul_disco("tre")); time.sleep(1.0)

        @blocco
        def riletta_senza_avviso():
            anteprima(); rinomina_nell_anteprima(); azzera_registro()
            casella, righe = w.resta(NOME_PV), w.resta(ANTEPRIMA)
            nuovo = sul_disco("sotto", "zzz-nuovo.txt")
            open(nuovo, "w").close(); time.sleep(1.5)
            ok("finti: la cartella dell'anteprima riletta: la casella resta, senza avviso",
               w.resta(ANTEPRIMA) != righe and w.resta(NOME_PV) == casella and avvisi() == 0)
            chiudi_la_rinomina_nell_anteprima(); os.remove(nuovo); time.sleep(1.0)

        @blocco
        def confermata_senza_avviso():
            anteprima(); w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.testo("nuovo"); w.aspetta_letti(); azzera_registro()
            w.lontano(); w.clic(600, 137); time.sleep(1.5)  # la seconda riga della lista: il clic conferma
            nuovo = sul_disco("sotto", "nuovo.txt")
            ok("finti: un nome valido confermato col clic nella lista: nessun avviso", arriva(nuovo) and avvisi() == 0)
            rimetti(nuovo, sul_disco("sotto", "abx.txt"))

        # senza testo selezionato nell'anteprima Ctrl+C è della casella del nome (prompt 197)
        @blocco
        def copia_dal_nome_con_rinomina():
            vuota(); w.testo("zz"); time.sleep(1.0); rinomina_rimasta()  # "<.txt"
            w.lontano(); w.clic(*PAROLA); w.aspetta_letti(); azzera_registro()
            w.con([CTRL], ord("A")); w.con([CTRL], ord("C")); time.sleep(3.5)
            scritto = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            ok("finti: con la rinomina aperta e niente scelto nel testo Ctrl+C copia dal nome", "testo <.txt" in scritto)
            w.tasto(ESC)

    # Ctrl+A ed Esc restano della rinomina anche dopo un clic nel testo dell'anteprima (DESIGN §8, prompt 195)
    @blocco
    def ctrl_a_nel_testo_con_rinomina():
        vuota(); w.testo("zz"); time.sleep(1.0)  # resta zz.txt, e l'anteprima ne mostra il testo
        w.tasto(F2); w.con([CTRL], ord("A")); w.testo("<"); w.tasto(ENTER); time.sleep(0.5)
        solo = w.resta(NOME); w.tasto(ESC)  # la casella col solo "<"
        rinomina_rimasta()  # "<.txt"
        w.lontano(); w.clic(*PAROLA); t0 = w.resta(TESTO)
        w.con([CTRL], ord("A")); w.testo("<")
        ok("clic nel testo dell'anteprima, Ctrl+A è della casella del nome", w.vedi(NOME) == solo)
        ok("...e il testo dell'anteprima non si seleziona", disegnato(t0) and w.resta(TESTO) == t0)
        w.tasto(ESC)

    @blocco
    def esc_nel_testo_con_rinomina():
        vuota(); w.testo("zz"); time.sleep(1.0); rinomina_rimasta()
        w.lontano(); w.clic(*PAROLA); w.tasto(ESC); w.testo("q")
        ok("clic nel testo dell'anteprima, Esc annulla la rinomina (q va nel filtro: zzq)", w.vedi(CAMPO) == rif["zzq"])

    if finti:
        @blocco
        def copia_nel_testo_con_rinomina():
            vuota(); w.testo("zz"); time.sleep(1.0); rinomina_rimasta()
            w.lontano(); w.doppio(*PAROLA); w.aspetta_letti()
            if os.path.exists(registro):
                os.remove(registro)
            w.con([CTRL], ord("C")); time.sleep(1.0)
            scritto = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            ok("finti: con la rinomina aperta Ctrl+C copia la parola scelta nel testo", "testo alfa" in scritto)
            w.tasto(ESC)

        @blocco
        def incolla_nel_filtro_con_rinomina():
            anteprima(); dalla_pv(w, "cab"); w.tasto(APPS); senza = w.vedi(CAMPO_PV); w.tasto(ESC)
            anteprima(); dalla_pv(w, ""); anteprima(); rinomina_rimasta()
            w.lontano(); w.clic(1145, Y_CAMPO); w.con([CTRL], ord("V")); time.sleep(3.0); fuori()
            ok("finti: rinomina aperta nella lista, Ctrl+V incolla nel filtro dell'anteprima", w.vedi(CAMPO_PV) == senza)
            w.tasto(ESC); anteprima(); dalla_pv(w, ""); w.con([], TAB)  # il filtro dell'anteprima vuoto, per chi viene dopo

    if finti:
        @blocco
        def cursore_rinomina_menu_a_comparsa():
            anteprima(); rinomina_rimasta(); con, senza = casella_nome()
            w.post(U.RegisterWindowMessageW("z-f-dev.menu"), 0, lp(100, 100)); time.sleep(0.8)
            ok("finti: rinomina rimasta aperta, menu a comparsa: la casella del nome non ha il cursore",
               w.vedi(NOME) == senza)
            time.sleep(4.0)
            ok("finti: menu a comparsa chiuso: il cursore torna nella casella del nome", w.vedi(NOME) == con)
            w.tasto(ESC)

        # la rinomina della lista rimasta aperta, poi F2 nell'anteprima: dentro il suo PaneScope le due caselle hanno
        # lo stesso indirizzo, e il testo incollato (che arriva tardi) va a quella che l'ha chiesto
        @blocco
        def incolla_con_due_rinomine():
            anteprima(); rinomina_rimasta()
            w.lontano(); w.clic(1145, Y_CAMPO); w.tasto(F2); w.testo("cab"); fatta = w.vedi(NOME_PV)
            w.tasto(ESC); w.tasto(F2); w.aspetta_letti(); lista = w.resta(NOME)
            w.con([CTRL], ord("V")); time.sleep(3.0)
            ok("finti: con due rinomine aperte Ctrl+V va nella casella dell'anteprima (cab)", w.vedi(NOME_PV) == fatta)
            ok("finti: ...e la casella della lista non cambia", w.resta(NOME) == lista)
            # i tasti tornati alla lista prima che il testo arrivi (i due nomi non validi: le caselle restano)
            w.tasto(ESC); w.tasto(F2); w.testo("<cab"); fuori(); fatta = w.vedi(NOME_PV); lista = w.resta(NOME)
            campo(1145); w.tasto(ESC); w.tasto(F2); w.testo("<"); w.aspetta_letti()
            w.con([CTRL], ord("V")); fuori(); time.sleep(3.0)
            ok("finti: Ctrl+V e subito la lista: il testo arriva nella casella che l'ha chiesto", w.vedi(NOME_PV) == fatta)
            ok("finti: ...e non in quella della lista", w.resta(NOME) == lista)
            # un Taglia che non riesce, i tasti già alla lista, e lì un Ctrl+V nella sua casella: il testo tagliato
            # torna dove è stato tagliato
            w.tasto(ESC); campo(1145); w.tasto(ESC); fuori(); w.tasto(HOME); rinomina_rimasta()
            campo(1145); w.tasto(F2); w.testo("<cab"); w.aspetta_letti()
            for _ in range(3):  # solo "cab": col "<" che resta, il clic nella lista non chiude la casella
                w.con([SHIFT], LEFT)
            fuori(); fatta = w.vedi(NOME_PV)
            campo(1145); w.con([CTRL], ord("X")); fuori(); w.con([CTRL], ord("V")); time.sleep(3.5)
            ok("finti: Ctrl+X non riuscito, poi la lista e Ctrl+V: il testo torna nella sua casella", w.vedi(NOME_PV) == fatta)
            w.tasto(ESC); campo(1145); w.tasto(ESC); fuori()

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

    # una rinomina rimasta aperta (nome non valido) non toglie la casella al filtro dell'altra lista (prompt 195)
    @blocco
    def rinomina_e_anteprima():
        anteprima(); dalla_pv(w, "zyx"); w.tasto(APPS); zyx = w.vedi(CAMPO_PV); w.tasto(ESC)  # senza cursore
        anteprima(); dalla_pv(w, "yx"); w.con([], TAB)
        rinomina_rimasta()
        w.lontano(); w.clic(1145, Y_CAMPO); w.tasto(HOME); w.testo("z")
        fuori()
        ok("con una rinomina aperta nella lista il filtro dell'anteprima è una casella (zyx)",
           disegnato(zyx) and w.vedi(CAMPO_PV) == zyx)
        w.tasto(ESC)  # la tastiera è tornata alla lista (Tab qui andrebbe alla casella del nome): la rinomina si annulla

    @blocco
    def rinomina_e_filtro_vuoto():
        anteprima(); dalla_pv(w, ""); w.lontano(); w.clic(1145, Y_CAMPO); box = w.vedi(CAMPO_PV)
        fuori(); spento = w.resta(CAMPO_PV)
        anteprima(); rinomina_rimasta()
        w.lontano(); w.clic(1145, Y_CAMPO)
        ok("rinomina aperta, clic sul filtro vuoto dell'altra lista: si vede il cursore",
           box != spento and w.vedi(CAMPO_PV) == box)
        fuori(); w.tasto(ESC)

    @blocco
    def rinomina_anteprima_e_filtro_lista():
        anteprima(); w.con([], TAB); w.tasto(HOME); rinomina_rimasta()
        campo(); w.testo("o"); w.tasto(HOME); w.testo("s"); fuori()  # "so" lascia "sotto"
        ok("con le liste scambiate il filtro della lista è una casella (so)", w.vedi(CAMPO) == rif["so"])
        torna_nella_casella_dell_anteprima(); w.tasto(ESC)

    # con la rinomina della lista rimasta aperta nessun clic lascia la cartella, né apre una scheda (prompt 198).
    # Ogni caso confronta lista, schede, percorso e barra laterale prima e dopo il gesto, col mouse nel vuoto
    def riapri():
        """La finestra da capo nella cartella di prova, con le impostazioni di partenza: dopo un gesto che è passato."""
        w.chiudi()
        w.h = None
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
        anteprima(); w.tasto(DOWN); time.sleep(0.5)

    def in_sotto():
        """In «sotto» col cursore su abx.txt: ← e ↑ hanno dove andare. Torna come si risale."""
        anteprima(); w.tasto(ENTER); time.sleep(0.8)
        return lambda: (w.con([ALT], UP), time.sleep(0.8))

    def con_avanti():
        """Di nuovo su, dopo essere stati in «sotto» e tornati indietro: → ha dove andare."""
        anteprima(); w.tasto(ENTER); time.sleep(0.8); w.con([ALT], LEFT); time.sleep(0.8)

    def due_schede():
        """Due schede sulla cartella di prova, la seconda attiva col cursore su un file."""
        anteprima(); w.con([CTRL], ord("T")); time.sleep(0.8); sulla_riga_due()
        return lambda: (w.con([CTRL], ord("W")), time.sleep(0.8))

    def resta_fermo(gesto, da=None, zona=None):
        """La rinomina rimasta aperta sulla voce del cursore (da: come ci si arriva, e ciò che torna come si
        torna indietro), poi il gesto: vero se la casella c'è ancora e né la lista, né le schede, né il percorso,
        né la barra laterale sono cambiati. zona: dove sta la casella, per un gesto che come ogni clic sceglie anche
        una riga: la lista allora cambia, e di lei conta la casella. Se è cambiato altro la finestra riparte da capo."""
        torna = (da or sulla_riga_due)()
        w.post(0x200, 0, lp(*VUOTO)); senza = w.resta(LISTA)
        rinomina_rimasta()
        prima = stato()
        com_era = casella_nome(zona) if zona else None
        w.lontano(); gesto(); time.sleep(1.0)
        if zona:
            fermo = stato()[1:] == prima[1:] and w.resta(zona) in com_era
        else:
            fermo = stato() == prima
        fermo = fermo and prima[0] != senza
        if fermo:
            w.tasto(ESC)
            if torna:
                torna()
        else:
            riapri()
        return fermo

    @blocco
    def fermo_sulle_frecce():
        ok("clic fermi: ↑ non sale", resta_fermo(lambda: w.clic(*FRECCIA_SU), in_sotto))
        ok("clic fermi: ← non torna indietro", resta_fermo(lambda: w.clic(*FRECCIA_INDIETRO), in_sotto))
        ok("clic fermi: → non va avanti", resta_fermo(lambda: w.clic(*FRECCIA_AVANTI), con_avanti))
        ok("clic fermi: un doppio clic su ↑ nemmeno", resta_fermo(lambda: w.doppio(*FRECCIA_SU), in_sotto))

    @blocco
    def fermo_sul_percorso():
        ok("clic fermi: un segmento del percorso non ci va", resta_fermo(lambda: w.clic(*SEGMENTO)))
        ok("clic fermi: lo spazio vuoto del percorso non apre «Vai a»", resta_fermo(lambda: w.clic(*VUOTO_PERCORSO)))
        ok("clic fermi: la «›» del percorso non apre il menu", resta_fermo(lambda: w.clic(*CHEVRON)))
        ok("clic fermi: il clic centrale sul percorso non apre una scheda", resta_fermo(lambda: centrale(*SEGMENTO)))

    @blocco
    def fermo_sulla_barra_laterale():
        ok("clic fermi: un preferito della barra laterale non si apre", resta_fermo(lambda: w.clic(*PREFERITO), anteprima))
        ok("clic fermi: Ctrl+clic su un preferito non apre una scheda",
           resta_fermo(lambda: ctrl_clic(*PREFERITO), anteprima))
        ok("clic fermi: il clic centrale su un preferito nemmeno", resta_fermo(lambda: centrale(*PREFERITO), anteprima))
        ok("clic fermi: un'unità della barra laterale non si apre", resta_fermo(lambda: w.clic(*UNITA)))
        ok("clic fermi: ⚙ non apre le opzioni", resta_fermo(lambda: w.clic(*OPZIONI_BTN)))
        ok("clic fermi: il pulsante dei profili non apre la tendina", resta_fermo(lambda: w.clic(*PROFILI)))

    @blocco
    def fermo_sulle_voci():
        ok("clic fermi: doppio clic su una cartella non la apre", resta_fermo(lambda: w.doppio(*SOTTO_ICONA), zona=NOME2))
        ok("clic fermi: il clic centrale su una cartella non apre una scheda",
           resta_fermo(lambda: centrale(*SOTTO_ICONA)))
        dentro = sul_disco("sotto", "dentro")
        os.makedirs(dentro, exist_ok=True)
        time.sleep(1.0)
        ok("clic fermi: doppio clic su una cartella dell'anteprima non apre una scheda",
           resta_fermo(lambda: w.doppio(*RIGA_PV), anteprima, zona=NOME))
        os.rmdir(dentro)
        time.sleep(1.0)

    @blocco
    def fermo_sulle_schede():
        ok("clic fermi: un'altra scheda non si attiva", resta_fermo(lambda: w.clic(*SCHEDA_1), due_schede))
        ok("clic fermi: la × non chiude la scheda", resta_fermo(lambda: w.clic(*CHIUDI_2), due_schede))
        ok("clic fermi: un doppio clic sulla × nemmeno", resta_fermo(lambda: w.doppio(*CHIUDI_2), due_schede))
        ok("clic fermi: il + non ne apre una", resta_fermo(lambda: w.clic(*PIU), due_schede))
        ok("clic fermi: il clic centrale non chiude una scheda", resta_fermo(lambda: centrale(*SCHEDA_1), due_schede))

    @blocco
    def fermo_a_barra_chiusa():
        sulla_riga_due(); rinomina_rimasta(); prima = stato()
        w.lontano(); w.clic(*BARRA_BTN); time.sleep(0.8); chiusa = stato()
        w.lontano(); w.clic(*BARRA_BTN); time.sleep(0.8)
        ok("▯ resta com'è: chiude e riapre la barra, la casella resta", chiusa[3] != prima[3] and stato() == prima)
        w.tasto(ESC)

        def barra_chiusa():
            sulla_riga_due(); w.lontano(); w.clic(*BARRA_BTN); time.sleep(0.8)
            return lambda: (w.lontano(), w.clic(*BARRA_BTN), time.sleep(0.8))

        ok("clic fermi: a barra chiusa il gruppo dei preferiti non apre il menu",
           resta_fermo(lambda: w.clic(*GRUPPO_PREFERITI), barra_chiusa))

    @blocco
    def intestazione_con_rinomina():
        sulla_riga_due(); rinomina_rimasta(); prima = stato()
        w.lontano(); w.clic(310, 85); time.sleep(0.8); ordinata = stato()
        w.lontano(); w.clic(310, 85); time.sleep(0.8)
        ok("l'intestazione ordina come prima, la casella resta", ordinata[0] != prima[0] and stato() == prima)
        w.tasto(ESC)

    # un nome valido: il clic conferma e agisce, come oggi
    @blocco
    def valido_su():
        in_sotto(); w.tasto(F2); w.testo("nuovo"); w.aspetta_letti()
        percorso = w.resta(PERCORSO)
        w.lontano(); w.clic(*FRECCIA_SU)
        nuovo = sul_disco("sotto", "nuovo.txt")
        ok("un nome valido: il clic su ↑ conferma e sale", arriva(nuovo) and w.resta(PERCORSO) != percorso)
        rimetti(nuovo, sul_disco("sotto", "abx.txt"))

    @blocco
    def valido_centrale():
        sulla_riga_due(); schede = w.resta(SCHEDE); w.tasto(F2); w.testo("nuovo2"); w.aspetta_letti()
        w.lontano(); centrale(*SOTTO_ICONA)
        nuovo = sul_disco("nuovo2.txt")
        ok("un nome valido: il clic centrale su una cartella conferma e apre la scheda",
           arriva(nuovo) and w.resta(SCHEDE) != schede)
        rimetti(nuovo, sul_disco("ab cd.txt"))
        riapri()

    @blocco
    def centrale_sulla_voce_in_rinomina():
        anteprima(); schede = w.resta(SCHEDE); w.tasto(F2); w.testo("nuovo4"); w.aspetta_letti()
        w.lontano(); centrale(*RIGA_SOTTO_TIPO); time.sleep(1.0)
        nuovo = sul_disco("nuovo4")
        ok("un nome valido: il clic centrale sulla riga della cartella che si rinomina non apre una scheda col nome di prima",
           not os.path.exists(nuovo) and w.resta(SCHEDE) == schede)
        w.tasto(ESC)
        rimetti(nuovo, sul_disco("sotto"))
        riapri()

    # su ciò che si sta rinominando (o dentro) una scheda nascerebbe col nome di prima, da qualunque parte la si
    # chieda (revisione del 198)
    @blocco
    def centrale_sul_preferito_della_voce_in_rinomina():
        anteprima(); schede = w.resta(SCHEDE); w.tasto(F2); w.testo("nuovo5"); w.aspetta_letti()
        w.lontano(); centrale(*PREFERITO); time.sleep(1.0)
        nuovo = sul_disco("nuovo5")
        ok("un nome valido: il clic centrale sul preferito della cartella che si rinomina non apre una scheda",
           not os.path.exists(nuovo) and w.resta(SCHEDE) == schede)
        w.tasto(ESC)
        rimetti(nuovo, sul_disco("sotto"))
        riapri()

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
           w.resta(SCHEDE) == schede)
        w.tasto(ESC)
        riapri()
        anteprima(); schede = w.resta(SCHEDE)
        w.con([], TAB); w.tasto(HOME); rinomina_rimasta()
        w.lontano(); centrale(*RIGA_PV_TIPO); time.sleep(1.0)
        ok("nell'anteprima, un nome non valido non ferma il clic centrale: la scheda si apre", w.resta(SCHEDE) != schede)
        riapri()
        os.rmdir(dentro)
        time.sleep(1.0)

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
           not os.path.exists(nuovo) and w.resta(SCHEDE) == schede)
        w.tasto(ESC)
        riapri()

    # quella rimasta aperta nell'anteprima non ferma i clic: la cartella cambia, e con lei l'anteprima
    @blocco
    def anteprima_non_ferma():
        anteprima(); rinomina_nell_anteprima(); percorso = w.resta(PERCORSO)
        w.lontano(); w.clic(*FRECCIA_SU); time.sleep(1.0)
        ok("rinomina rimasta aperta nell'anteprima: il clic su ↑ sale, come prima", w.resta(PERCORSO) != percorso)
        riapri()

    if finti:
        def quanti(testo):
            t = open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""
            return t.count("avviso " + testo)

        azzera = azzera_registro

        @blocco
        def avviso_nome_non_valido_col_clic():
            in_sotto(); rinomina_rimasta(); azzera()
            w.lontano(); w.clic(*FRECCIA_SU); time.sleep(1.0)
            ok("finti: il clic su ↑ che non agisce ridà l'avviso del nome non valido", quanti("Un nome non pu") == 1)
            riapri()
            sulla_riga_due(); rinomina_rimasta(); azzera()
            w.lontano(); centrale(*SOTTO_ICONA); time.sleep(1.0)
            ok("finti: anche il clic centrale che non agisce", quanti("Un nome non pu") == 1)
            riapri()
            anteprima(); rinomina_rimasta(); azzera(); schede = w.resta(SCHEDE)
            w.lontano(); centrale(*RIGA_SOTTO_TIPO); time.sleep(1.0)
            ok("finti: anche il clic centrale sulla riga della cartella in rinomina, che resta senza scheda",
               quanti("Un nome non pu") == 1 and w.resta(SCHEDE) == schede)
            riapri()

        # l'anteprima chiusa col mouse con la sua rinomina aperta: un avviso dice che il nome non è applicato
        CHIUSA = "Nome non applicato: l'anteprima è chiusa"

        def chiusa_dopo(gesto):
            """Vero se il gesto, con la rinomina rimasta aperta nell'anteprima, dà un solo avviso."""
            anteprima(); rinomina_nell_anteprima(); azzera()
            w.lontano(); gesto(); time.sleep(1.5)
            return quanti(CHIUSA) == 1

        @blocco
        def avviso_anteprima_dal_pulsante():
            ok("finti: ◨ chiude l'anteprima con la sua rinomina aperta: l'avviso", chiusa_dopo(lambda: w.clic(*ANTEPRIMA_BTN)))
            riapri()

        @blocco
        def avviso_anteprima_dalle_opzioni():
            def opzioni():
                w.clic(*OPZIONI_BTN); time.sleep(0.8); w.clic(*OPZIONI_ANTEPRIMA); time.sleep(0.5)

            ok("finti: l'interruttore nelle opzioni: l'avviso", chiusa_dopo(opzioni))
            riapri()

        @blocco
        def avviso_anteprima_dal_profilo():
            with open(os.path.join(os.path.dirname(imp), "profili.txt"), "w", encoding="utf-8", newline="\r\n") as f:
                f.write("profilo=prova\nanteprima=0\nattiva=0\nscheda=%s|\n" % sul_disco("sotto"))

            def applica():
                """Il profilo dalla tendina, poi la barra in fondo com'è: l'avviso, se c'è ancora, è lì."""
                w.clic(*PROFILI); time.sleep(1.0); w.lontano(); w.clic(*PROFILO); time.sleep(1.5)
                w.post(0x200, 0, lp(*VUOTO))
                return w.resta(BARRA)

            anteprima(); pulita = applica(); riapri()
            anteprima(); rinomina_nell_anteprima(); azzera()
            barra = applica()
            ok("finti: un profilo che chiude l'anteprima: l'avviso resta anche dopo il cambio di cartella",
               barra != pulita and quanti(CHIUSA) == 1)
            riapri()

        @blocco
        def avviso_finestra_ristretta():
            def stringi():
                U.SetWindowPos(w.h, W.HWND(1), 60, 60, 620, MISURA[1], 0x0010)

            ok("finti: la finestra ristretta finché l'anteprima non ci sta: l'avviso", chiusa_dopo(stringi))
            riapri()

        @blocco
        def avviso_riquadro_chiuso():
            anteprima(); w.con([ALT, SHIFT], RIGHT); time.sleep(1.5)
            w.con([], TAB); w.tasto(HOME); rinomina_rimasta(); azzera()
            w.lontano(); w.clic(*CHIUDI_DESTRA); time.sleep(1.5)
            ok("finti: il riquadro chiuso con la × con la rinomina nella sua anteprima: l'avviso", quanti(CHIUSA) == 1)
            riapri()

        @blocco
        def confermata_dal_pulsante_senza_avviso():
            anteprima(); w.con([], TAB); w.tasto(HOME); w.tasto(F2); w.testo("nuovo"); w.aspetta_letti(); azzera()
            w.lontano(); w.clic(*ANTEPRIMA_BTN); time.sleep(1.5)
            nuovo = sul_disco("sotto", "nuovo.txt")
            ok("finti: un nome valido e ◨: si conferma, nessun avviso", arriva(nuovo) and quanti(CHIUSA) == 0)
            rimetti(nuovo, sul_disco("sotto", "abx.txt"))
            riapri()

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

        def detto():
            """L'avviso del nome perso, una volta sola e sopra ogni altro della stessa occasione."""
            return quanti(CAMBIATA) == 1 and ultimo_avviso() == CAMBIATA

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
               detto() and barra_avviso() != pulita, ultimo_avviso())
            riapri()

        @blocco
        def file_da_fuori_col_nome_aperto():
            # come un file di rete: la lettura dice che è un file e la scheda va nella cartella che lo contiene
            file = sul_disco("sotto", "uno.txt")
            sulla_riga_due(); apri_da_fuori(file); pulita = barra_avviso(); riapri()
            sulla_riga_due(); rinomina_rimasta(); azzera()
            apri_da_fuori(file)
            ok("finti: un file da fuori: l'avviso del nome resta anche dopo la seconda lettura (%s)",
               detto() and barra_avviso() != pulita, ultimo_avviso())
            riapri()

        @blocco
        def scheda_gia_aperta_col_nome_aperto():
            due_schede(); rinomina_rimasta(); azzera()
            apri_da_fuori(sul_disco())
            ok("finti: una cartella da fuori già aperta in un'altra scheda: l'avviso del nome (%s)", detto(), ultimo_avviso())
            riapri()

        @blocco
        def nome_valido_aperta_da_fuori():
            sulla_riga_due(); w.tasto(F2); w.testo("nuovo8"); w.aspetta_letti(); azzera()
            apri_da_fuori(sul_disco("sotto"))
            nuovo = sul_disco("nuovo8.txt")
            ok("finti: un nome valido si conferma da sé, senza avviso del nome perso", arriva(nuovo) and quanti(CAMBIATA) == 0)
            rimetti(nuovo, sul_disco("ab cd.txt"))
            riapri()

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
               quanti(CAMBIATA) == 1 and quanti("Un riquadro solo") == 1 and con == pulita)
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
            anteprima(); w.con([ALT, SHIFT], RIGHT); time.sleep(1.5); w.tasto(F6); time.sleep(0.5)
            vuota(); w.tasto(DOWN); time.sleep(0.3)

        def altro_fermo(gesto):
            due_riquadri(); rinomina_rimasta(); con, _ = casella_nome(NOME2)
            w.post(0x200, 0, lp(*VUOTO)); striscia = w.resta(STRISCIA); azzera()
            w.lontano(); gesto(1150, 19); time.sleep(0.8)
            fermo = w.resta(STRISCIA) == striscia and w.vedi(NOME2) == con and quanti("Un nome non pu") == 1
            riapri()
            return fermo

        def altro_attivato(gesto):
            due_riquadri(); w.tasto(F2); w.testo("nuovo9"); w.aspetta_letti()
            w.post(0x200, 0, lp(*VUOTO)); striscia = w.resta(STRISCIA)
            w.lontano(); gesto(1150, 19)
            nuovo = sul_disco("nuovo9.txt")
            fatto = arriva(nuovo) and (time.sleep(0.8) or w.resta(STRISCIA) != striscia)
            rimetti(nuovo, sul_disco("ab cd.txt"))
            riapri()
            return fatto

        @blocco
        def vuoto_delle_schede_dell_altro():
            ok("finti: nome non valido, clic sul vuoto delle schede dell'altro: non lo attiva, avviso del nome",
               altro_fermo(nc_clic))
            ok("finti: nome valido, lo stesso clic: conferma e attiva", altro_attivato(nc_clic))

        @blocco
        def tasto_laterale_sulle_schede_dell_altro():
            ok("finti: nome non valido, tasto laterale sopra le schede dell'altro: non lo attiva, avviso del nome",
               altro_fermo(laterale))
            ok("finti: nome valido, lo stesso tasto: conferma e attiva", altro_attivato(laterale))

        @blocco
        def vuoto_delle_schede_con_rinomina_nell_anteprima():
            due_riquadri(); vuota(); w.con([], TAB); w.tasto(HOME); rinomina_rimasta()
            w.post(0x200, 0, lp(*VUOTO)); striscia = w.resta(STRISCIA); azzera()
            w.lontano(); nc_clic(1150, 19); time.sleep(0.8)
            ok("finti: rinomina rimasta aperta nell'anteprima: lo stesso clic non attiva l'altro",
               w.resta(STRISCIA) == striscia and quanti("Un nome non pu") == 1)
            riapri()

    def nc_clic(x, y):
        """Il clic sullo spazio vuoto della barra del titolo (WM_NCLBUTTONDOWN su HTCAPTION). Il rilascio in coda
        chiude subito il ciclo di spostamento di Windows."""
        p = W.POINT(x, y)
        U.ClientToScreen(w.h, ctypes.byref(p))
        w.post(0xA1, 2, lp(p.x, p.y))
        w.post(0x202, 0, lp(x, y))

    # 12. cambio di riquadro con F6. Lascia due riquadri
    @blocco
    def riquadri():
        vuota(); w.con([ALT, SHIFT], RIGHT); time.sleep(1.5)
        # il campo del riquadro di sinistra, anche stretto, e niente a destra: lì compare l'avviso del riquadro,
        # che può venire dal blocco di prima (la rinomina col nome non valido) e scadere in mezzo al caso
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
        # con una rinomina rimasta aperta neanche il clic sullo spazio vuoto delle schede dell'altro lo attiva (prompt
        # 200): la casella resta col suo cursore
        w.tasto(F6); time.sleep(0.5); vuota(); rinomina_rimasta(); con, _ = casella_nome()
        w.lontano(); nc_clic(1150, 19); time.sleep(0.8)
        ok("rinomina rimasta aperta: il clic sul vuoto delle schede dell'altro riquadro non lo attiva", w.vedi(NOME) == con)
        w.tasto(ESC)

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

    # Ultimo: la finestra riparte in un'altra cartella, con un collegamento e la colonna Destinazione
    @blocco
    def fermo_sulla_destinazione():
        link = sul_disco() + "-link"
        shutil.rmtree(link, ignore_errors=True)
        os.makedirs(link)
        open(os.path.join(link, "a.txt"), "w").close()
        collega(os.path.join(link, "z.lnk"), sul_disco("sotto", "uno.txt"))
        for nome, gesto in (("clic", lambda: w.clic(*DESTINAZIONE)), ("clic centrale", lambda: centrale(*DESTINAZIONE))):
            apri_con_destinazione(link)  # da capo ogni volta: un caso passato lascia la finestra in un'altra cartella
            w.post(0x200, 0, lp(*VUOTO)); senza = w.resta(NOME)
            rinomina_rimasta()
            prima, casella = stato(), w.resta(NOME)
            w.lontano(); gesto(); time.sleep(1.0)
            dopo = stato()
            # il clic seleziona la riga come sempre (non lascia la cartella): conta che la casella resti e il resto non cambi
            fermo = dopo[1:] == prima[1:] and w.resta(NOME) == casella and (nome == "clic" or dopo == prima)
            ok("clic fermi: %s sulla destinazione di un collegamento", casella != senza and fermo, nome)

    scelti = [b for b in blocchi if not voluti or any(v in n.casefold() for v in voluti for n in b[1])]
    if not scelti:
        nomi = "\n  ".join(n.replace(" (%s)", "") for n in tutti)  # il %s è il posto di ciò che il caso ha visto
        sys.exit("nessun caso contiene %s. I casi:\n  %s" % (" né ".join('"%s"' % v for v in voluti), nomi))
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
        with open(pref, "w", encoding="utf-8", newline="\r\n") as f:  # i punti dei casi «clic fermi»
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
