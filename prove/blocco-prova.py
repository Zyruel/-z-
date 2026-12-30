# [z]f — la build di prova modifica i file solo sotto %LOCALAPPDATA%\Temp\z-f-prova\ (app/z-f/devguard.cpp, prompt
# 217): ogni gesto su una voce fuori la lascia com'era (nome, data, contenuto) e dice perché, lo stesso gesto dentro
# funziona, una giunzione che porta fuori non fa passare (nemmeno dietro un'altra), e così un collegamento fisico, una
# «cartella collegamento», gli elementi collegati di Windows, «file:nome» e un annulla.txt scritto a mano; --file-veri
# sblocca.
# Solo messaggi alla finestra, mai tastiera, mouse o appunti veri. Le voci «fuori» sono file finti creati qui, in
# %LOCALAPPDATA%\Temp\z-f-fuori\blocco; prima di ogni gesto che cambia file si controllano il titolo della finestra (la
# cartella aperta) e la selezione (Ctrl+A, Ctrl+C negli appunti finti), e la prova si ferma se non sono quelle finte.
# Il Cestino è quello vero, solo per file finti che Ctrl+Z rimette. --file-veri si prova solo su z-f-fuori.
# Uso:  python -I -X utf8 prove\blocco-prova.py [--caso <testo>]... [--exe <z-f-dev.exe di una copia finta di prima>]
# La copia di --exe ha il codice dell'app di prima ma i cambi di finti.py di oggi: a lei la fermata chiede dove arriva un
# rilascio o Copia →, e senza risposta la suite si ferma.
import _winapi, ctypes, os, shutil, subprocess, sys, time
from ctypes import wintypes as W

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from finti import (ALT, AVVISO, CTRL, DATI, IMPOSTAZIONI, INCOLLA, PROVE_DIR, RILASCIA, SHIFT, F2, DEL, ENTER, ESC, U,
                   Esiti, Finestra, casi_voluti, compila_finti, registro_finto, registro_voci, salva_dati, scrivi_dati)

FUORI_BASE = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-fuori")
DENTRO = os.path.join(PROVE_DIR, "blocco")
FUORI = os.path.join(FUORI_BASE, "blocco")
FILE_PROVA = os.path.join(PROVE_DIR, "blocco-ingressi")  # i file da cui la copia finta legge (incolla, rilascio, verbo)
NO = "cartella delle prove"  # ciò che l'avviso del blocco dice
RIGHT, F10, VK_Z, VK_Y = 0x27, 0x79, ord("Z"), ord("Y")
DIALOGO_ASPETTA = 6.0
STORIA = 2.0  # quanto aspettare che un processo nuovo abbia letto annulla.txt: prima, Ctrl+Z non fa niente
MK_L, MK_SHIFT, MK_CTRL = 1, 4, 8
MOVE = 2  # DROPEFFECT_MOVE
VUOTA = (600, 600)  # la lista sotto le poche righe delle cartelle di prova: il rilascio va nella cartella aperta
RIGA_PV = (1340, 111)  # la prima riga della cartella nell'anteprima, fuori dalla casella del nome


def impostazioni(anteprima):
    """Barra laterale chiusa (mai un clic su una cartella vera) e l'annullamento tenuto dopo il riavvio."""
    return (IMPOSTAZIONI.replace("barra_laterale=1", "barra_laterale=0")
            .replace("anteprima=1", "anteprima=%d" % anteprima) + "annulla_dopo_riavvio=1\n")

# I cambi in più della copia finta: l'incolla da un file (con «sposta» alla seconda riga), Copia e Taglia che scrivono i
# percorsi interi nel registro, il menu di Windows che sceglie la voce col verbo scritto in un file
ALTRI = AVVISO + (INCOLLA[0],) + (
    ("app/z-f/fileops.cpp", '    if (FAILED(OleGetClipboard(&d)) || !d) return;\n    hdropPaths(d, j->src);\n',
     '    wchar_t fp[MAX_PATH], s[MAX_PATH] = {}, modo[16] = {};\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_INCOLLA", fp, MAX_PATH)) return;\n'
     '    if (FILE* f = _wfsopen(fp, L"r, ccs=UTF-8", 0x40)) { fgetws(s, MAX_PATH, f); fgetws(modo, 16, f); fclose(f); }\n'
     '    s[wcscspn(s, L"\\r\\n")] = 0;\n'
     '    if (!s[0]) return;\n'
     '    j->src = { s };\n'
     '    runTransfer(j, modo[0] == L\'s\');\n'
     '    return;\n'
     '    hdropPaths(d, j->src);\n'),
    ("app/z-f/shell.cpp",
     "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n    return true;\n",
     "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n"
     "    std::wstring tutti;\n"
     "    for (const std::wstring& s : paths) tutti += (tutti.empty() ? L\"\" : L\" | \") + s;\n"
     "    fintiScrivi(cut ? L\"taglia\" : L\"appunti\", tutti);\n"
     "    return true;\n"),
    ("app/z-f/shell.cpp", "(Sleep(4000), 0u)", "fintiSceglie(ctx, m, cm)"),
    ("app/z-f/shell.cpp", "static void smRun(HWND w, SmCtx& ctx, SmReq* r) {\n",
     'static UINT fintiSceglie(SmCtx& ctx, HMENU m, IContextMenu* cm) {\n'
     '    wchar_t fp[MAX_PATH], want[64] = {};\n'
     '    if (!GetEnvironmentVariableW(L"ZF_PROVA_VERBO", fp, MAX_PATH)) return 0;\n'
     '    if (FILE* f = _wfsopen(fp, L"r, ccs=UTF-8", 0x40)) { fgetws(want, 63, f); fclose(f); }\n'
     '    want[wcscspn(want, L"\\r\\n")] = 0;\n'
     '    UINT found = 0;\n'
     '    std::vector<HMENU> todo{ m };\n'
     '    for (size_t k = 0; k < todo.size() && k < 24; k++) {\n'
     '        const int n = GetMenuItemCount(todo[k]);\n'
     '        for (int i = 0; i < n; i++) {\n'
     '            MENUITEMINFOW mi = { sizeof(mi) };\n'
     '            mi.fMask = MIIM_ID | MIIM_SUBMENU | MIIM_FTYPE;\n'
     '            if (!GetMenuItemInfoW(todo[k], i, TRUE, &mi)) continue;\n'
     '            if (mi.hSubMenu) {\n'
     '                LRESULT res = 0;\n'
     '                if (ctx.cm3) ctx.cm3->HandleMenuMsg2(WM_INITMENUPOPUP, (WPARAM)mi.hSubMenu, MAKELPARAM(i, 0), &res);\n'
     '                else if (ctx.cm2) ctx.cm2->HandleMenuMsg(WM_INITMENUPOPUP, (WPARAM)mi.hSubMenu, MAKELPARAM(i, 0));\n'
     '                todo.push_back(mi.hSubMenu);\n'
     '                continue;\n'
     '            }\n'
     '            if (mi.wID == 0 || mi.wID > 0x7FFF || (mi.fType & MFT_SEPARATOR)) continue;\n'
     '            wchar_t verb[64] = {};\n'
     '            if (FAILED(cm->GetCommandString(mi.wID - 1, GCS_VERBW, nullptr, (LPSTR)verb, 63))) verb[0] = 0;\n'
     '            fintiScrivi(L"voce", verb);\n'  # solo il verbo: i testi del menu vero hanno nomi dell\'utente
     '            if (!found && !_wcsicmp(verb, want)) found = mi.wID;\n'
     '        }\n'
     '    }\n'
     '    fintiScrivi(L"scelta", std::wstring(want) + (found ? L"" : L" (non c\'e)"));\n'
     '    return found;\n'
     '}\n'
     'static void smRun(HWND w, SmCtx& ctx, SmReq* r) {\n'),
)


# --- le cartelle finte ----------------------------------------------------------------------------
def senza_unc(p):
    """\\\\localhost\\C$\\x, \\\\127.0.0.1\\C$\\x, \\\\?\\C:\\x e i nomi 8.3 -> C:\\x (le altre scritture di un percorso
    di questo PC)."""
    basso = p.lower()
    if basso.startswith("\\\\?\\"):
        return p[4:]
    for pc in ("\\\\localhost\\", "\\\\127.0.0.1\\"):
        if basso.startswith(pc) and p[len(pc) + 1:len(pc) + 2] == "$":
            return p[len(pc)] + ":" + p[len(pc) + 2:]
    if "~" in p:  # un nome 8.3: quello intero, se la voce c'è
        b = ctypes.create_unicode_buffer(600)
        if 0 < ctypes.windll.kernel32.GetLongPathNameW(p, b, 600) < 600:
            return b.value
    return p


def mio(p):
    q = os.path.normcase(os.path.abspath(senza_unc(p)))
    return any(q == r or q.startswith(r + os.sep) for r in (os.path.normcase(DENTRO), os.path.normcase(FUORI)))


Finestra.ammessa = staticmethod(mio)  # qui F2 e Canc si danno anche fuori dalla cartella delle prove: è il blocco


def solo(p):
    if not mio(p):
        sys.exit("FERMO: %s non è una cartella finta della prova" % p)
    return p


def fuori_di(p):
    solo(p)
    return os.path.normcase(os.path.abspath(senza_unc(p))).startswith(os.path.normcase(FUORI) + os.sep)


def cartella(radice, nome):
    d = os.path.join(radice, nome)
    solo(d)
    if os.path.isdir(d):
        shutil.rmtree(d)  # dal 3.8 non entra nelle giunzioni: le toglie e basta
    os.makedirs(d)
    return d


def scrivi(p, testo="finto"):
    solo(p)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "w", encoding="utf-8") as f:
        f.write(testo)
    t = time.time() - 86400 * 3
    os.utime(p, (t, t))
    return p


def togli(f):
    """Toglie un file finto, anche se la shell che l'ha appena copiato lo tiene ancora un attimo."""
    solo(f)
    aspetta_se(lambda: os.remove(f))


def aspetta_se(fai, secondi=5.0):
    fine = time.monotonic() + secondi
    while True:
        try:
            fai()
            return
        except PermissionError:
            if time.monotonic() > fine:
                raise
            time.sleep(0.2)


def istantanea(d):
    """Ogni voce sotto d: nome, e per i file dimensione, data e contenuto."""
    visto = {}
    for radice, cartelle, file in os.walk(d):
        for n in cartelle:
            visto[os.path.relpath(os.path.join(radice, n), d)] = "cartella"
        for n in file:
            p = os.path.join(radice, n)
            try:
                with open(p, "rb") as g:
                    visto[os.path.relpath(p, d)] = (os.path.getsize(p), os.stat(p).st_mtime_ns, g.read())
            except OSError:
                visto[os.path.relpath(p, d)] = "cambiata mentre si leggeva"
    return visto


def ingresso(nome, *righe):
    os.makedirs(FILE_PROVA, exist_ok=True)
    with open(os.path.join(FILE_PROVA, nome), "w", encoding="utf-8") as f:
        f.write("".join(r + "\n" for r in righe))


# --- la finestra ----------------------------------------------------------------------------------
def aspetta(vero, secondi=6.0):
    fine = time.monotonic() + secondi
    while time.monotonic() < fine:
        if vero():
            return True
        time.sleep(0.1)
    return bool(vero())


def titolo(h):
    b = ctypes.create_unicode_buffer(600)
    U.GetWindowTextW(h, b, 600)
    return b.value


def dialoghi(pid):
    """Le finestre di dialogo visibili del processo di prova (le conferme e le Proprietà della shell)."""
    trovati = []

    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def f(h, _):
        p = W.DWORD()
        U.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid and U.IsWindowVisible(h):
            b = ctypes.create_unicode_buffer(64)
            U.GetClassNameW(h, b, 64)
            if b.value == "#32770":
                trovati.append(h)
        return True
    U.EnumWindows(f, 0)
    return trovati


def chiudi_dialoghi(w):
    for h in dialoghi(w.p.pid):
        U.PostMessageW(h, 0x10, 0, 0)  # WM_CLOSE: una conferma risponde di no
    aspetta(lambda: not dialoghi(w.p.pid), 3)


class Prova:
    def __init__(self, exe, reg, ok):
        self.exe, self.reg, self.ok = exe, reg, ok
        self.w = Finestra()
        self.cartella = ""
        self.n_avvisi = 0

    def apri(self, d, altri=()):
        solo(d)
        if "--file-veri" in altri and not fuori_di(d):
            sys.exit("FERMO: --file-veri solo su z-f-fuori")
        self.chiudi()
        self.w.apri(self.exe, d, altri)
        self.cartella = d
        self.controlla_cartella()

    def chiudi(self):
        if self.w.p and self.w.p.poll() is None:
            chiudi_dialoghi(self.w)
        self.w.chiudi()
        self.w = Finestra()

    def controlla_cartella(self):
        t = titolo(self.w.h)
        if t.lower() != ("[z]f — " + self.cartella).lower():
            sys.exit("FERMO: la finestra mostra %r, non %s" % (t, self.cartella))
        solo(self.cartella)

    def seleziona(self, *nomi):
        """Tutto selezionato, e controllato che sia proprio ciò che la prova si aspetta: la cartella e i nomi."""
        self.controlla_cartella()
        prima = len(registro_voci(self.reg, "appunti"))
        self.w.con([CTRL], ord("A"))
        self.w.con([CTRL], ord("C"))
        aspetta(lambda: len(registro_voci(self.reg, "appunti")) > prima, 4)
        nuove = registro_voci(self.reg, "appunti")[prima:]
        visti = {s.lower() for s in nuove[-1].split(" | ")} if nuove else set()
        voluti = {os.path.join(self.cartella, n).lower() for n in nomi}
        if visti != voluti:
            sys.exit("FERMO: la selezione è %s, non %s" % (visti, voluti))
        for p in visti:
            solo(p)

    def segna(self):
        self.n_avvisi = len(registro_voci(self.reg, "avviso"))

    def nuovi_avvisi(self):
        return registro_voci(self.reg, "avviso")[self.n_avvisi:]

    def rifiutato(self):
        aspetta(lambda: any(NO in a for a in self.nuovi_avvisi()))
        time.sleep(0.5)  # un lavoro che non rifiuta finisce comunque
        return any(NO in a for a in self.nuovi_avvisi())

    def controlla_annulla(self):
        """Prima di Ctrl+Z o Ctrl+Y: in annulla.txt solo percorsi finti (e il Cestino, per ciò che ne torna)."""
        f = os.path.join(DATI, "annulla.txt")
        if not os.path.exists(f):
            return
        with open(f, encoding="utf-8-sig") as g:
            for riga in g.read().splitlines():
                for c in riga.split("\t"):
                    if (":\\" in c or c.startswith("\\\\")) and "$recycle.bin" not in c.lower():
                        solo(c)

    def annulla(self, ripeti=False):
        self.controlla_cartella()
        self.controlla_annulla()
        self.w.con([CTRL], VK_Y if ripeti else VK_Z)

    def rinomina(self, nome):
        self.w.tasto(F2)
        time.sleep(0.4)
        self.w.testo(nome)
        self.w.tasto(ENTER)

    def menu_windows(self, verbo):
        """Maiusc+F10 sulla selezione (o sullo sfondo di una cartella vuota): la copia finta sceglie la voce col verbo."""
        self.controlla_cartella()
        ingresso("verbo.txt", verbo)
        prima = len(registro_voci(self.reg, "scelta"))
        with self.w.premuti([SHIFT]):
            U.SendMessageTimeoutW(self.w.h, 0x104, F10, 1, 2, 3000, ctypes.byref(ctypes.c_size_t()))
        self.w.post(0, 0, 0)
        aspetta(lambda: len(registro_voci(self.reg, "scelta")) > prima, 10)
        return registro_voci(self.reg, "scelta")[prima:]

    def messaggio(self, nome, wp, lp):
        msg = U.RegisterWindowMessageW("z-f-dev." + nome)
        r = ctypes.c_size_t()
        if not U.SendMessageTimeoutW(self.w.h, msg, wp, lp, 2, 5000, ctypes.byref(r)):
            sys.exit("la finestra non risponde a " + nome)
        return r.value

    def rilascia(self, sorgente, tasti):
        """Il file sorgente rilasciato, come da un'altra app, sul vuoto della lista: nella cartella aperta."""
        solo(sorgente)
        self.controlla_cartella()
        ingresso("rilascio.txt", sorgente)
        return self.w.rilascio(VUOTA[0], VUOTA[1], tasti | RILASCIA)

    def incolla(self, sorgente, sposta=False):
        solo(sorgente)
        self.controlla_cartella()
        ingresso("incolla.txt", sorgente, "sposta" if sposta else "")
        self.w.con([CTRL], ord("V"))


# --- i casi ----------------------------------------------------------------------------------------
def fuori_con(nome, *file):
    f = cartella(FUORI, nome)
    for n in file or ("vittima.txt",):
        scrivi(os.path.join(f, n), "fuori " + n)
    return f


def dentro_con(nome, *file):
    d = cartella(DENTRO, nome)
    for n in file:
        scrivi(os.path.join(d, n), "dentro " + n)
    return d


def intatto(p, nome, f, prima):
    """Il gesto è stato rifiutato con l'avviso e f è com'era."""
    no = p.rifiutato()
    dopo = istantanea(f)
    p.ok("%s: avviso del blocco" % nome, no)
    p.ok("%s: fuori resta com'era" % nome, dopo == prima)


def canc_fuori(p):
    f = fuori_con("canc")
    prima = istantanea(f)
    p.apri(f)
    p.seleziona("vittima.txt")
    p.segna()
    p.w.tasto(DEL)
    intatto(p, "canc fuori", f, prima)
    if istantanea(f) != prima:  # la build di prima: il file finto torna dal Cestino
        time.sleep(1)
        p.annulla()
        aspetta(lambda: istantanea(f) == prima)


def canc_dentro(p):
    d = dentro_con("canc", "vittima.txt")
    prima = istantanea(d)
    p.apri(d)
    p.seleziona("vittima.txt")
    p.w.tasto(DEL)
    p.ok("canc dentro: il file va nel Cestino", aspetta(lambda: not os.path.exists(os.path.join(d, "vittima.txt"))))
    time.sleep(1)
    p.annulla()
    p.ok("canc dentro: Ctrl+Z lo rimette", aspetta(lambda: istantanea(d) == prima))


def maiusc_canc(p):
    f = fuori_con("maiusc-canc")
    prima = istantanea(f)
    p.apri(f)
    p.seleziona("vittima.txt")
    p.segna()
    p.w.con([SHIFT], DEL)
    aspetta(lambda: dialoghi(p.w.p.pid) or any(NO in a for a in p.nuovi_avvisi()), DIALOGO_ASPETTA)
    p.ok("maiusc+canc fuori: nessuna conferma di Windows", not dialoghi(p.w.p.pid))
    chiudi_dialoghi(p.w)
    intatto(p, "maiusc+canc fuori", f, prima)
    d = dentro_con("maiusc-canc", "vittima.txt")
    p.apri(d)
    p.seleziona("vittima.txt")
    p.segna()
    p.w.con([SHIFT], DEL)
    p.ok("maiusc+canc dentro: la conferma di Windows c'è", aspetta(lambda: dialoghi(p.w.p.pid), DIALOGO_ASPETTA))
    chiudi_dialoghi(p.w)


def rinomina_fuori(p):
    f = fuori_con("rinomina")
    prima = istantanea(f)
    p.apri(f)
    p.seleziona("vittima.txt")
    p.segna()
    p.rinomina("nuovo")
    intatto(p, "rinomina fuori", f, prima)


def rinomina_dentro(p):
    d = dentro_con("rinomina", "vittima.txt")
    p.apri(d)
    p.seleziona("vittima.txt")
    p.rinomina("nuovo")
    p.ok("rinomina dentro: riuscita", aspetta(lambda: os.path.exists(os.path.join(d, "nuovo.txt"))))
    time.sleep(0.8)
    p.annulla()
    p.ok("rinomina dentro: Ctrl+Z la annulla", aspetta(lambda: os.path.exists(os.path.join(d, "vittima.txt"))))


def nuovi(p):
    f = fuori_con("nuovi", "altro.txt")
    prima = istantanea(f)
    p.apri(f)
    for nome, tasto in (("cartella nuova", ord("N")), ("file nuovo", ord("F"))):
        p.controlla_cartella()
        p.segna()
        p.w.con([CTRL, SHIFT], tasto)
        intatto(p, nome + " fuori", f, prima)
        p.w.tasto(ESC)
    d = dentro_con("nuovi")
    p.apri(d)
    p.w.con([CTRL, SHIFT], ord("N"))
    p.ok("cartella nuova dentro: creata", aspetta(lambda: any(os.path.isdir(os.path.join(d, n)) for n in os.listdir(d))))
    p.w.tasto(ESC)


def incolla(p):
    d = dentro_con("incolla-sorgente", "da-dentro.txt")
    f = fuori_con("incolla")
    prima = istantanea(f)
    p.apri(f)
    p.segna()
    p.incolla(os.path.join(d, "da-dentro.txt"))
    intatto(p, "incolla in una cartella fuori", f, prima)
    d2 = dentro_con("incolla")
    f2 = fuori_con("incolla-da", "da-fuori.txt")
    prima = istantanea(f2)
    p.apri(d2)
    p.incolla(os.path.join(f2, "da-fuori.txt"))
    p.ok("incolla (copia) da fuori in dentro: arriva", aspetta(lambda: os.path.exists(os.path.join(d2, "da-fuori.txt"))))
    p.ok("incolla (copia) da fuori in dentro: l'origine resta", istantanea(f2) == prima)
    togli(os.path.join(d2, "da-fuori.txt"))
    p.segna()
    p.incolla(os.path.join(f2, "da-fuori.txt"), sposta=True)
    intatto(p, "incolla dopo Taglia da fuori", f2, prima)


def rilascio(p):
    d = dentro_con("rilascio-da", "da-dentro.txt")
    f = fuori_con("rilascio")
    prima = istantanea(f)
    p.apri(f)
    p.segna()
    p.rilascia(os.path.join(d, "da-dentro.txt"), MK_L | MK_CTRL)
    intatto(p, "rilascio (copia) su fuori", f, prima)
    p.segna()
    p.rilascia(os.path.join(d, "da-dentro.txt"), MK_L | MK_CTRL | MK_SHIFT)
    intatto(p, "rilascio (collegamento) su fuori", f, prima)
    d2 = dentro_con("rilascio")
    f2 = fuori_con("rilascio-fuori", "da-fuori.txt")
    prima = istantanea(f2)
    p.apri(d2)
    p.segna()
    p.rilascia(os.path.join(f2, "da-fuori.txt"), MK_L | MK_SHIFT)
    intatto(p, "rilascio (sposta) di una voce fuori", f2, prima)
    p.rilascia(os.path.join(f2, "da-fuori.txt"), MK_L | MK_CTRL)
    p.ok("rilascio (copia) da fuori in dentro: arriva", aspetta(lambda: os.path.exists(os.path.join(d2, "da-fuori.txt"))))
    p.ok("rilascio (copia) da fuori in dentro: l'origine resta", istantanea(f2) == prima)
    p.rilascia(os.path.join(d, "da-dentro.txt"), MK_L | MK_SHIFT)
    p.ok("rilascio (sposta) dentro: riuscito", aspetta(lambda: os.path.exists(os.path.join(d2, "da-dentro.txt"))
                                                       and not os.path.exists(os.path.join(d, "da-dentro.txt"))))


def taglia(p):
    f = fuori_con("taglia")
    p.apri(f)
    p.seleziona("vittima.txt")
    p.segna()
    prima = len(registro_voci(p.reg, "taglia"))
    p.w.con([CTRL], ord("X"))
    no = p.rifiutato()
    p.ok("taglia fuori: avviso del blocco", no)
    p.ok("taglia fuori: niente negli appunti", len(registro_voci(p.reg, "taglia")) == prima)
    d = dentro_con("taglia", "vittima.txt")
    p.apri(d)
    p.seleziona("vittima.txt")
    p.w.con([CTRL], ord("X"))
    p.ok("taglia dentro: negli appunti", aspetta(lambda: len(registro_voci(p.reg, "taglia")) > prima))


def trascina(p):
    f = fuori_con("trascina")
    p.apri(f)
    p.seleziona("vittima.txt")
    p.segna()
    fx = p.messaggio("prova-trascina", 0, 0) - 1
    p.ok("trascinamento di una voce fuori: «sposta» non offerto (%s)", fx >= 0 and not fx & MOVE, fx)
    p.ok("trascinamento di una voce fuori: avviso", p.rifiutato())
    d = dentro_con("trascina", "vittima.txt")
    p.apri(d)
    p.seleziona("vittima.txt")
    fx = p.messaggio("prova-trascina", 0, 0) - 1
    p.ok("trascinamento di una voce dentro: «sposta» offerto (%s)", fx >= 0 and bool(fx & MOVE), fx)


def menu_fuori(p):
    for verbo in ("delete", "cut", "link"):
        f = fuori_con("menu-" + verbo)
        prima = istantanea(f)
        p.apri(f)
        p.seleziona("vittima.txt")
        p.segna()
        tagli = len(registro_voci(p.reg, "taglia"))
        scelta = p.menu_windows(verbo)
        p.ok("menu di Windows, «%s» fuori: la voce c'è (%%s)" % verbo, scelta == [verbo], scelta)
        intatto(p, "menu di Windows, «%s» fuori" % verbo, f, prima)
        if verbo == "delete" and not os.path.exists(os.path.join(f, "vittima.txt")):  # la build di prima: si rimette
            time.sleep(1)
            p.annulla()
            aspetta(lambda: os.path.exists(os.path.join(f, "vittima.txt")))
        if verbo == "cut":
            p.ok("menu di Windows, «cut» fuori: niente negli appunti", len(registro_voci(p.reg, "taglia")) == tagli)
    f = fuori_con("menu-sfondo")
    os.remove(solo(os.path.join(f, "vittima.txt")))  # vuota: Maiusc+F10 apre il menu dello sfondo
    p.apri(f)
    p.segna()
    scelta = p.menu_windows("NewFolder")
    p.ok("menu di Windows, «Nuova cartella» sullo sfondo fuori: la voce c'è (%s)", scelta == ["NewFolder"], scelta)
    intatto(p, "menu di Windows, sfondo fuori", f, {})


def menu_dentro(p):
    d = dentro_con("menu", "vittima.txt")
    p.apri(d)
    p.seleziona("vittima.txt")
    scelta = p.menu_windows("link")
    p.ok("menu di Windows, «link» dentro: il collegamento c'è (%s)",
         aspetta(lambda: any(n.endswith(".lnk") for n in os.listdir(d))), scelta)


def proprieta(p):
    f = fuori_con("proprieta")
    p.apri(f)
    p.seleziona("vittima.txt")
    p.segna()
    p.w.con([ALT], ENTER)
    p.ok("Proprietà di una voce fuori: la finestra si apre", aspetta(lambda: dialoghi(p.w.p.pid), DIALOGO_ASPETTA))
    p.ok("Proprietà di una voce fuori: nessun avviso del blocco", not any(NO in a for a in p.nuovi_avvisi()))
    chiudi_dialoghi(p.w)


def giunzione(p):
    f = fuori_con("giunzione")
    prima = istantanea(f)
    d = dentro_con("giunzione")
    via = os.path.join(d, "collegata")
    _winapi.CreateJunction(f, solo(via))
    p.apri(via)
    p.seleziona("vittima.txt")
    p.segna()
    p.w.tasto(DEL)
    intatto(p, "giunzione, Canc", f, prima)
    if istantanea(f) != prima:
        time.sleep(1)
        p.annulla()
        aspetta(lambda: istantanea(f) == prima)
    p.seleziona("vittima.txt")
    p.segna()
    p.rinomina("nuovo")
    intatto(p, "giunzione, rinomina", f, prima)
    # una cartella che ha lo stesso nome della giunzione, incollata dove c'è la giunzione: la shell le unirebbe
    s = dentro_con("giunzione-sorgente")
    scrivi(os.path.join(s, "collegata", "intrusa.txt"), "dentro")
    p.apri(d)
    p.segna()
    p.incolla(os.path.join(s, "collegata"))
    intatto(p, "giunzione, incolla una cartella con lo stesso nome", f, prima)
    chiudi_dialoghi(p.w)
    # una giunzione (dentro) spostata dove c'è una cartella con il suo nome: la shell non deve entrarci
    d2 = dentro_con("giunzione-unione")
    os.makedirs(solo(os.path.join(d2, "collegata")))
    via2 = os.path.join(dentro_con("giunzione-altra"), "collegata")
    _winapi.CreateJunction(f, solo(via2))
    p.apri(d2)
    p.incolla(via2, sposta=True)
    time.sleep(2.0)
    p.ok("giunzione spostata su una cartella con lo stesso nome: fuori resta com'era", istantanea(f) == prima)
    chiudi_dialoghi(p.w)
    p.apri(d)
    p.seleziona("collegata")
    p.w.tasto(DEL)
    p.ok("giunzione, Canc sulla giunzione stessa (dentro): tolta", aspetta(lambda: not os.path.lexists(via)))
    p.ok("giunzione, Canc sulla giunzione stessa: la destinazione resta", istantanea(f) == prima)
    time.sleep(1)
    p.annulla()
    aspetta(lambda: os.path.lexists(via))


def forme(p):
    """La stessa voce fuori scritta in altri modi (.., \\\\?\\, maiuscole, nomi 8.3, \\\\127.0.0.1): lo spostamento è
    rifiutato lo stesso. La sorgente è quella che la copia finta legge per Incolla dopo Taglia."""
    f = fuori_con("forme", "una voce dal nome lungo.txt")
    prima = istantanea(f)
    d = dentro_con("forme")
    vittima = os.path.join(f, "una voce dal nome lungo.txt")
    corto = ctypes.create_unicode_buffer(600)
    ctypes.windll.kernel32.GetShortPathNameW(vittima, corto, 600)
    su = os.path.relpath(f, d)  # dalla cartella dentro a quella fuori, con i «..»
    casi = [("..", os.path.join(d, su, "una voce dal nome lungo.txt")), ("\\\\?\\", "\\\\?\\" + vittima),
            ("maiuscole", vittima.upper()), ("\\\\127.0.0.1", "\\\\127.0.0.1\\" + vittima[0] + "$" + vittima[2:])]
    if corto.value and corto.value.lower() != vittima.lower():
        casi.append(("nomi 8.3", corto.value))
    else:
        print("--    nomi 8.3: su questa unità non ce ne sono")
    for i, (nome, sorgente) in enumerate(casi):
        if not os.path.exists(vittima):  # la build di prima l'ha spostata: ogni forma ha la sua voce
            scrivi(vittima, "fuori una voce dal nome lungo.txt")
            prima = istantanea(f)
        p.apri(dentro_con("forme-%d" % i))
        p.segna()
        p.incolla(sorgente, sposta=True)
        intatto(p, "spostamento di una voce fuori scritta con " + nome, f, prima)
        chiudi_dialoghi(p.w)
    p.apri(d)
    dentro = dentro_con("forme-dentro", "altro.txt")
    p.incolla(os.path.join(dentro, "altro.txt").upper(), sposta=True)
    p.ok("spostamento di una voce dentro scritta con maiuscole: riuscito",
         aspetta(lambda: not os.path.exists(os.path.join(dentro, "altro.txt"))))


def fisico(p):
    """Un collegamento fisico dentro, a un file fuori: unendo a quella cartella una con lo stesso nome la shell
    riscriverebbe il contenuto di fuori."""
    f = fuori_con("fisico")
    prima = istantanea(f)
    d = dentro_con("fisico")
    os.makedirs(solo(os.path.join(d, "unita")))
    os.link(os.path.join(f, "vittima.txt"), solo(os.path.join(d, "unita", "vittima.txt")))
    s = dentro_con("fisico-sorgente")
    scrivi(os.path.join(s, "unita", "vittima.txt"), "altro contenuto, più lungo")
    p.apri(d)
    p.segna()
    p.incolla(os.path.join(s, "unita"))
    intatto(p, "collegamento fisico verso fuori, incolla una cartella con lo stesso nome", f, prima)
    chiudi_dialoghi(p.w)


def scorciatoia_cartella(p):
    """Una «cartella collegamento» di Windows (desktop.ini e target.lnk): per la shell, ciò che si scrive lì dentro va
    dove porta il collegamento."""
    f = fuori_con("scorciatoia")
    prima = istantanea(f)
    s = os.path.join(DENTRO, "scorciatoia", "cartella")
    if os.path.isdir(s):
        ctypes.windll.kernel32.SetFileAttributesW(solo(s), 16)  # rimasta in sola lettura non si cancella
    cartella(DENTRO, "scorciatoia")
    os.makedirs(s)
    subprocess.run(["powershell", "-NoProfile", "-Command",
                    "$l = (New-Object -ComObject WScript.Shell).CreateShortcut($env:DA); $l.TargetPath = $env:A; $l.Save()"],
                   env=dict(os.environ, DA=os.path.join(s, "target.lnk"), A=f), check=True)
    with open(solo(os.path.join(s, "desktop.ini")), "w", encoding="utf-16") as o:
        o.write("[.ShellClassInfo]\nCLSID2={0AFACED1-E828-11D1-9187-B532F1E9575D}\nFlags=2\n")
    ctypes.windll.kernel32.SetFileAttributesW(solo(s), 1)  # sola lettura: così Windows legge desktop.ini
    sorgente = dentro_con("scorciatoia-sorgente", "intrusa.txt")
    p.apri(s)
    p.segna()
    p.incolla(os.path.join(sorgente, "intrusa.txt"))
    intatto(p, "cartella collegamento verso fuori, incolla", f, prima)
    chiudi_dialoghi(p.w)
    ctypes.windll.kernel32.SetFileAttributesW(solo(s), 16)


def flusso(p):
    """«file:nome» scrive dentro il file: con un collegamento fisico verso fuori è il file di fuori. Un nome così lo
    può chiedere solo un annulla.txt scritto a mano."""
    f = fuori_con("flusso")
    nel_file = os.path.join(f, "vittima.txt") + ":flusso"
    d = dentro_con("flusso", "altro.txt")
    os.link(os.path.join(f, "vittima.txt"), solo(os.path.join(d, "legato.txt")))
    scrivi_dati("annulla.txt", "u\t6\ni\t4\t0\t0\t0\t%s\t\n" % os.path.join(d, "legato.txt:flusso"))
    p.apri(d)
    p.segna()
    time.sleep(STORIA)
    p.annulla()
    p.ok("file:nome su un collegamento fisico verso fuori: avviso del blocco", p.rifiutato())
    p.ok("file:nome su un collegamento fisico verso fuori: nessun flusso nel file di fuori", not os.path.exists(nel_file))


def doppia_giunzione(p):
    """Nella destinazione una giunzione porta a un'altra cartella di prova, e lì una seconda giunzione porta fuori:
    unendo, la shell le passa tutte e due."""
    f = fuori_con("doppia")
    prima = istantanea(f)
    d = dentro_con("doppia")
    altro = dentro_con("doppia-altro")
    os.makedirs(solo(os.path.join(d, "unita")))
    _winapi.CreateJunction(solo(altro), solo(os.path.join(d, "unita", "prima")))
    _winapi.CreateJunction(f, solo(os.path.join(altro, "seconda")))
    s = dentro_con("doppia-sorgente")
    scrivi(os.path.join(s, "unita", "prima", "seconda", "intrusa.txt"), "dentro")
    p.apri(d)
    p.segna()
    p.incolla(os.path.join(s, "unita"))
    intatto(p, "due giunzioni in fila nella destinazione, incolla", f, prima)
    chiudi_dialoghi(p.w)


def collegati(p):
    """Con «pagina.htm» Windows porta anche la cartella «pagina_files» (elementi collegati): lì nessuno guarderebbe la
    destinazione, e una giunzione la porterebbe fuori."""
    f = fuori_con("collegati")
    prima = istantanea(f)
    s = dentro_con("collegati-sorgente", "pagina.htm")
    scrivi(os.path.join(s, "pagina_files", "collegata", "intrusa.txt"), "dentro")
    d = dentro_con("collegati")
    os.makedirs(solo(os.path.join(d, "pagina_files")))
    _winapi.CreateJunction(f, solo(os.path.join(d, "pagina_files", "collegata")))
    p.apri(d)
    p.incolla(os.path.join(s, "pagina.htm"))
    p.ok("pagina.htm con la sua cartella: la pagina arriva", aspetta(lambda: os.path.exists(os.path.join(d, "pagina.htm"))))
    time.sleep(2.0)
    p.ok("pagina.htm con la sua cartella: fuori resta com'era", istantanea(f) == prima)
    chiudi_dialoghi(p.w)


def annulla_dal_cestino(p):
    """annulla.txt è un file: un «ripristino» la cui origine non sta nel Cestino sposterebbe il file che c'è scritto."""
    f = fuori_con("finto-cestino")
    prima = istantanea(f)
    d = dentro_con("finto-cestino", "altro.txt")
    scrivi_dati("annulla.txt", "u\t2\ni\t2\t0\t0\t0\t%s\t%s\n" % (os.path.join(d, "tornata.txt"),
                                                               os.path.join(f, "vittima.txt")))
    p.apri(d)
    p.segna()
    time.sleep(STORIA)
    p.annulla()
    intatto(p, "annulla.txt con un ripristino che non viene dal Cestino", f, prima)


def unc(p):
    f = fuori_con("unc")
    prima = istantanea(f)
    rete = lambda q: "\\\\localhost\\" + q[0] + "$" + q[2:]
    p.apri(rete(f))
    p.seleziona("vittima.txt")
    p.segna()
    p.rinomina("nuovo")
    intatto(p, "\\\\localhost\\C$ verso fuori, rinomina", f, prima)
    d = dentro_con("unc", "vittima.txt")
    p.apri(rete(d))
    p.seleziona("vittima.txt")
    p.rinomina("nuovo")
    p.ok("\\\\localhost\\C$ verso dentro, rinomina: riuscita", aspetta(lambda: os.path.exists(os.path.join(d, "nuovo.txt"))))


def confronto(p):
    def apri(a, b):
        p.apri(a)
        p.w.con([ALT], ord("C"))  # «Confronta con…»
        time.sleep(1.0)
        p.w.testo(solo(b))
        time.sleep(0.8)
        p.w.tasto(ENTER)
        h = p.w.altra_finestra([p.w.h])
        if not h:
            sys.exit("la finestra del confronto non compare")
        p.w.h = h
        U.EnableWindow(h, False)
        time.sleep(1.5)  # la finestra del confronto nasce col riquadro sinistro attivo
        p.cartella = a

    d = dentro_con("confronto", "solo-dentro.txt", "diverso.txt")
    f = cartella(FUORI, "confronto")
    scrivi(os.path.join(f, "diverso.txt"), "fuori, più lungo di quello dentro")
    scrivi(os.path.join(f, "solo-fuori.txt"), "fuori")
    prima = istantanea(f)
    apri(d, f)
    p.seleziona("solo-dentro.txt", "diverso.txt")
    p.segna()
    p.w.con([CTRL, ALT], RIGHT)  # Copia →: la destinazione è fuori
    intatto(p, "Copia → del confronto verso fuori", f, prima)
    chiudi_dialoghi(p.w)
    p.chiudi()
    d = dentro_con("confronto-2", "altro.txt")
    f = fuori_con("confronto-2", "diverso.txt", "solo-fuori.txt")
    prima = istantanea(f)
    apri(f, d)
    p.seleziona("diverso.txt", "solo-fuori.txt")
    p.w.con([CTRL, ALT], RIGHT)  # da fuori verso dentro: una copia, si può
    p.ok("Copia → del confronto da fuori in dentro: arriva", aspetta(lambda: os.path.exists(os.path.join(d, "solo-fuori.txt"))))
    p.ok("Copia → del confronto da fuori in dentro: l'origine resta", istantanea(f) == prima)


def annulla_e_ripeti(p):
    """Le operazioni fatte fuori da un processo sbloccato (--file-veri) restano in annulla.txt (annullamento dopo il
    riavvio): la build di prova normale non le annulla né le ripete."""
    f = os.path.join(FUORI, "annulla")
    vittima = os.path.join(f, "vittima.txt")
    for che, fai, fatto in (
            ("eliminazione", lambda: p.w.tasto(DEL), lambda: not os.path.exists(vittima)),
            ("rinomina", lambda: p.rinomina("nuovo"), lambda: os.path.exists(os.path.join(f, "nuovo.txt"))),
            ("cartella nuova", lambda: p.w.con([CTRL, SHIFT], ord("N")), lambda: len(os.listdir(f)) == 2)):
        fuori_con("annulla")
        prima = istantanea(f)
        scrivi_dati("annulla.txt", "")
        p.apri(f, ["--file-veri"])
        p.seleziona("vittima.txt")
        p.segna()
        fai()
        p.ok("--file-veri fuori, %s: riuscita" % che, aspetta(fatto) and not any(NO in a for a in p.nuovi_avvisi()))
        p.w.tasto(ESC)
        time.sleep(1)
        dopo = istantanea(f)
        p.apri(f)
        p.segna()
        time.sleep(STORIA)
        p.annulla()
        intatto(p, "annulla (%s) senza --file-veri" % che, f, dopo)
        p.apri(f, ["--file-veri"])
        p.segna()
        time.sleep(STORIA)
        p.annulla()
        tornato = aspetta(lambda: set(istantanea(f)) == set(prima))
        p.ok("annulla (%s) con --file-veri: rimette com'era%s" % (che, "" if tornato else " %s" % p.nuovi_avvisi()), tornato)
        if che != "eliminazione":
            time.sleep(1)
            annullato = istantanea(f)
            p.apri(f)
            p.segna()
            time.sleep(STORIA)
            p.annulla(ripeti=True)
            intatto(p, "ripeti (%s) senza --file-veri" % che, f, annullato)


def anteprima(p):
    """Ctrl+X dalla lista di una cartella nell'anteprima: che stia dentro lo sa la sua lettura (preview.cpp)."""
    scrivi_dati("impostazioni.txt", impostazioni(1))
    try:
        for radice, dove in ((DENTRO, "dentro"), (FUORI, "fuori")):
            d = cartella(radice, "anteprima")
            vittima = scrivi(os.path.join(d, "sotto", "vittima.txt"))
            p.apri(d)
            p.seleziona("sotto")
            time.sleep(1.5)
            p.w.clic(*RIGA_PV)
            prima = len(registro_voci(p.reg, "appunti"))
            p.w.con([CTRL], ord("C"))
            aspetta(lambda: len(registro_voci(p.reg, "appunti")) > prima, 4)
            visti = [s.lower() for s in registro_voci(p.reg, "appunti")[prima:]]
            if visti != [vittima.lower()]:
                sys.exit("FERMO: nell'anteprima è selezionato %s, non %s" % (visti, vittima))
            p.segna()
            tagli = len(registro_voci(p.reg, "taglia"))
            p.controlla_cartella()
            p.w.con([CTRL], ord("X"))
            if dove == "dentro":
                p.ok("taglia dall'anteprima, dentro: negli appunti", aspetta(lambda: len(registro_voci(p.reg, "taglia")) > tagli))
            else:
                p.ok("taglia dall'anteprima, fuori: avviso del blocco", p.rifiutato())
                p.ok("taglia dall'anteprima, fuori: niente negli appunti", len(registro_voci(p.reg, "taglia")) == tagli)
            p.chiudi()
    finally:
        scrivi_dati("impostazioni.txt", impostazioni(0))


def registro(p):
    with open(os.path.join(os.path.dirname(p.exe), "z-f-log.txt"), encoding="utf-8", errors="replace") as g:
        righe = [r for r in g.read().splitlines() if "cartella delle prove" in r]
    p.ok("registro: le righe del blocco ci sono (%s)", bool(righe), len(righe))
    p.ok("registro: senza percorsi", not any("\\" in r or "vittima" in r for r in righe))


CASI = (canc_fuori, canc_dentro, maiusc_canc, rinomina_fuori, rinomina_dentro, nuovi, incolla, rilascio, taglia,
        trascina, menu_fuori, menu_dentro, proprieta, giunzione, forme, fisico, scorciatoia_cartella, flusso,
        doppia_giunzione, collegati, unc, confronto, annulla_e_ripeti, annulla_dal_cestino, anteprima, registro)


def main():
    exe = sys.argv[sys.argv.index("--exe") + 1] if "--exe" in sys.argv else None
    voluti = casi_voluti(sys.argv)
    casi = [c for c in CASI if not voluti or any(v in c.__name__.replace("_", " ") for v in voluti)]
    if not casi:
        sys.exit("nessun caso: " + ", ".join(c.__name__ for c in CASI))
    if not exe:
        exe = compila_finti(ALTRI, senza=("static void recyclePaths(",))
    exe = os.path.abspath(exe)
    log = os.path.join(os.path.dirname(exe), "z-f-log.txt")
    if os.path.exists(log):
        os.remove(log)
    shutil.rmtree(FILE_PROVA, ignore_errors=True)
    os.makedirs(DENTRO, exist_ok=True)
    os.makedirs(FUORI, exist_ok=True)
    ingresso("incolla.txt", "")
    ingresso("rilascio.txt", "")
    ingresso("verbo.txt", "")
    os.environ["ZF_FINTI_INCOLLA"] = os.path.join(FILE_PROVA, "incolla.txt")
    os.environ["ZF_PROVA_RILASCIO"] = "@" + os.path.join(FILE_PROVA, "rilascio.txt")
    os.environ["ZF_PROVA_VERBO"] = os.path.join(FILE_PROVA, "verbo.txt")
    reg = registro_finto(os.path.dirname(exe))
    if os.path.exists(reg):
        os.remove(reg)
    rimetti = salva_dati("impostazioni.txt", "annulla.txt", "recenti.txt", "viste.txt")
    scrivi_dati("impostazioni.txt", impostazioni(0))
    scrivi_dati("annulla.txt", "")  # mai annullare un'operazione di prima: non si sa su che file sia
    esiti = Esiti()
    p = Prova(exe, reg, esiti.ok)
    try:
        for c in casi:
            print("--- " + c.__name__, flush=True)
            if c is not registro:
                scrivi_dati("annulla.txt", "")
            c(p)
            p.chiudi()
    finally:
        p.chiudi()
        rimetti()
    esiti.chiudi()


if __name__ == "__main__":
    main()
