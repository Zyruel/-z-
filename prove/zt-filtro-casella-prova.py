# [z]t — la casella del campo del filtro (DESIGN comune §7, "campo del filtro"; prompt 178 e 187), a soli messaggi:
# niente mouse né tastiera veri, niente appunti (Ctrl+C, X e V no). La finestra z-t-dev parte ridotta, va sotto
# tutte le altre senza attivarsi e si chiude per PID. Ogni caso confronta i pixel del campo con quelli dello
# stesso testo scritto dalla lista (o della lista), quindi non ha immagini salvate.
# I tasti con Ctrl, Maiusc o Alt: lo stato della tastiera del solo thread della finestra di prova
# (AttachThreadInput + SetKeyboardState), non quello della tastiera vera.
#
# [z]t agisce sui processi: la lista qui è filtrata sui soli processo-prova.exe avviati da questo script (mai
# quelli di chi usa il PC, che si terminano per PID solo alla fine), e prima di ogni Canc sotto la terza riga non
# deve esserci niente e il contatore in fondo dev'essere uno di quelli presi con i soli processi di prova, o nessuno:
# se no lo script si ferma senza mandarlo. Lo Spazio sulle App di avvio solo con una voce sola in lista.
# Niente Invio. Il file trascinato (WM_DROPFILES) è l'exe dei processi di prova, che tengono aperto solo loro. Il
# menu di sistema di Windows non si apre (comparirebbe sullo schermo di chi usa il PC): si mandano i suoi messaggi.
# Le App di avvio stanno sulle chiavi finte HKCU\Software\z-t-prova\casella (--avvio-prova), create e tolte qui
# (D-025).
#
# Uso (da Bash, nella cartella del progetto), con build\z-t-dev.exe e build\processo-prova.exe compilati:
#   python -I -X utf8 prove\zt-filtro-casella-prova.py [--exe <file>] [--caso <testo>]… [--foto]
# impostazioni.txt di z-t-dev viene sostituito per la prova e poi rimesso. Esce con 1 se un caso non torna; con
# --foto salva le foto dei casi falliti in build\casella-zt-<numero>.png.
# --caso <testo> (ripetibile, mentre si corregge) fa girare solo i blocchi che hanno un caso il cui nome
# contiene il testo (maiuscole e minuscole uguali): pochi secondi, e il riepilogo dice «N casi su M».
# Un blocco è un pezzo che riparte da vuota(), con uno o più casi che si passano lo stato (l'ultimo, sui
# processi ancora vivi, non ne ha bisogno). Una foto si prende in due modi: vedi() per ciò che deve cambiare e
# per i testi di riferimento (appena due di fila sono uguali), resta() per ciò che non deve cambiare, per ogni
# «prima» di un confronto e per i controlli che precedono un Canc o uno Spazio (l'attesa intera).
import ast, ctypes, inspect, os, runpy, shutil, struct, subprocess, sys, tempfile, textwrap, time, winreg
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
F = runpy.run_path(os.path.join(QUI, "finestra-prova.py"), run_name="lib")  # cattura, cattura_ferma, png, lp, finestre
sys.stdout.reconfigure(encoding="utf-8")
U = ctypes.windll.user32
K = ctypes.windll.kernel32
U.AttachThreadInput.argtypes = [W.DWORD, W.DWORD, W.BOOL]
U.SetKeyboardState.argtypes = [ctypes.c_void_p]
U.GetKeyboardState.argtypes = [ctypes.c_void_p]
K.GlobalAlloc.argtypes = [W.UINT, ctypes.c_size_t]
K.GlobalAlloc.restype = W.HGLOBAL
K.GlobalLock.argtypes = [W.HGLOBAL]
K.GlobalLock.restype = ctypes.c_void_p
K.GlobalUnlock.argtypes = [W.HGLOBAL]
lp = F["lp"]

CTRL, SHIFT, ALT = 0x11, 0x10, 0x12
ALTGR = 0xA5  # VK_RMENU: AltGr è Ctrl più l'Alt destro, e arriva come WM_KEYDOWN
BACK, ESC, SPACE, PGDN, END, HOME, LEFT, UP, RIGHT, DOWN, DEL = 8, 27, 32, 34, 35, 36, 37, 38, 39, 40, 46
APPS, PIU = 93, 0xBB  # il tasto del menu; VK_OEM_PLUS
PREMUTI = (0x201, 0x203, 0x204, 0x207)  # i messaggi di un tasto del mouse premuto: da lì conta il doppio clic
# Coordinate dell'area interna 1384 x 892 a 96 DPI, con le impostazioni scritte qui sotto
MISURA = (1400, 900)
CAMPO = (215, 866, 513, 892)    # il campo del filtro
INIZIO = (215, 866, 276, 892)   # il suo inizio: imbuto e "Filtra" (dopo c'è il numero delle righe, che cambia)
LISTA = (211, 62, 1360, 400)    # le righe
SOTTO = (212, 142, 1370, 860)   # dalla quarta riga in giù: vuota quando si vedono al più i tre processi di prova
SECONDA = (212, 90, 1370, 860)  # dalla seconda riga in giù: vuota nelle App di avvio con la sola voce finta
CONTA = (1150, 866, 1342, 892)  # il contatore in fondo
Y_CAMPO = 879
X_PAROLA = 252                  # sopra la prima parola del testo
X_CROCE = 502                   # la × alla fine del campo
VUOTO = (800, 879)              # barra in fondo tra filtro e contatore: niente da cliccare, la casella perde la tastiera
IMPOSTAZIONI = """dimensione=13
carattere=Segoe UI
tema=scuro
animazioni=0
barra_laterale=1
barra_laterale_larghezza=210
dettaglio=0
ordine=nome
ordine_decrescente=0
colonne=pid
gruppo=nessuno
avvio_ordine=nome
avvio_colonne=avvio_stato
aggiornamenti=0
"""
CHIAVE = r"Software\z-t-prova\casella"
RUN = CHIAVE + r"\HKCU\Software\Microsoft\Windows\CurrentVersion\Run"
APPROVATE = CHIAVE + r"\HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"


def togli_chiave(path):
    """La chiave di prova e ciò che contiene. Solo sotto z-t-prova."""
    assert path.startswith(r"Software\z-t-prova")
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, path, 0, winreg.KEY_READ) as h:
            figli = [winreg.EnumKey(h, i) for i in range(winreg.QueryInfoKey(h)[0])]
    except FileNotFoundError:
        return
    for f in figli:
        togli_chiave(path + "\\" + f)
    winreg.DeleteKey(winreg.HKEY_CURRENT_USER, path)


def chiavi_finte(cartella, chiave=CHIAVE):
    """Le chiavi finte di --avvio-prova, con la sola voce zqj-finta (le usa anche zt-blocco-prova.py, con la sua)."""
    togli_chiave(chiave)
    with winreg.CreateKey(winreg.HKEY_CURRENT_USER, chiave) as h:
        winreg.SetValueEx(h, "cartella_utente", 0, winreg.REG_SZ, cartella)
        winreg.SetValueEx(h, "cartella_tutti", 0, winreg.REG_SZ, cartella)
    with winreg.CreateKey(winreg.HKEY_CURRENT_USER, chiave + RUN[len(CHIAVE):]) as h:
        winreg.SetValueEx(h, "zqj-finta", 0, winreg.REG_SZ, r"C:\zqj\non-esiste.exe")


def approvata():
    """C'è il valore che accendere o spegnere la voce finta scrive?"""
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, APPROVATE) as h:
            winreg.QueryValueEx(h, "zqj-finta")
        return True
    except FileNotFoundError:
        return False


class Finestra:
    ultimo_clic = 0.0  # quando è partito l'ultimo tasto del mouse premuto (time.monotonic)

    def __init__(self, exe):
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: non prende la tastiera di chi sta scrivendo
        # ZF_DIETRO: il file trascinato non porta davanti la finestra
        self.p = subprocess.Popen([exe, "--avvio-prova=casella", "--filtro=processo-prova"], startupinfo=si,
                                  env={**os.environ, "ZF_DIETRO": "1"})
        self.h = None
        for _ in range(100):
            time.sleep(0.1)
            mie = [t for t in F["finestre"](("z-t-dev",)) if t[1] == self.p.pid]
            if mie:
                self.h = mie[0][0]
                break
        if not self.h:
            self.chiudi()
            sys.exit("la finestra di prova non è partita")
        time.sleep(0.5)
        U.ShowWindow(self.h, 4)  # SW_SHOWNOACTIVATE
        U.SetWindowPos(self.h, W.HWND(1), 60, 60, MISURA[0], MISURA[1], 0x0010)  # HWND_BOTTOM, SWP_NOACTIVATE
        time.sleep(2.5)
        r = W.RECT()
        U.GetClientRect(self.h, ctypes.byref(r))
        if (r.right, r.bottom) != (MISURA[0] - 16, MISURA[1] - 8) or U.GetDpiForWindow(self.h) != 96:
            self.chiudi()
            sys.exit("area interna %d x %d a %d DPI: le coordinate sono per 1384 x 892 a 96" % (r.right, r.bottom, U.GetDpiForWindow(self.h)))

    def chiudi(self):
        if self.h and self.p.poll() is None:
            U.PostMessageW(self.h, 0x10, 0, 0)
        try:
            self.p.wait(5)
        except subprocess.TimeoutExpired:
            self.p.kill()  # per PID: è il processo avviato qui

    def post(self, m, wp, lpar):
        U.PostMessageW(self.h, m, wp, lpar)
        if m in PREMUTI:
            self.ultimo_clic = time.monotonic()

    def clic(self, x, y, mk=0):
        self.post(0x200, 0, lp(x, y))
        self.post(0x201, 1 | mk, lp(x, y))
        self.post(0x202, 0, lp(x, y))
        time.sleep(0.15)

    def lontano(self):
        """Il clic dopo non è il secondo di un doppio clic: aspetta ciò che manca, dall'ultimo mandato, al tempo
        del doppio clic di Windows più 0,1 s."""
        time.sleep(max(0, self.ultimo_clic + U.GetDoubleClickTime() / 1000 + 0.1 - time.monotonic()))

    def doppio(self, x, y):
        self.clic(x, y)
        self.post(0x203, 1, lp(x, y))
        self.post(0x202, 0, lp(x, y))
        time.sleep(0.15)

    def destro(self, x, y):
        self.post(0x200, 0, lp(x, y))
        self.post(0x204, 2, lp(x, y))
        self.post(0x205, 0, lp(x, y))
        time.sleep(0.4)

    def testo(self, t):
        b = t.encode("utf-16-le")  # un WM_CHAR per unità UTF-16, come Windows per un'emoji
        for i in range(0, len(b), 2):
            self.post(0x102, b[i] | b[i + 1] << 8, 0)
        time.sleep(0.2)

    def tasto(self, vk):
        sc = U.MapVirtualKeyW(vk, 4)
        base = 1 | (sc & 0xFF) << 16 | (1 << 24 if (sc & 0xFF00) in (0xE000, 0xE100) else 0)
        self.post(0x100, vk, base)
        self.post(0x101, vk, base | 0xC0000000)
        time.sleep(0.15)

    def con(self, mods, vk):
        """Un tasto con i modificatori: mandato (SendMessage) mentre lo stato di tastiera del thread li ha premuti."""
        time.sleep(0.3)  # i messaggi in coda prima: quello mandato li scavalcherebbe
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
            alt = ALT in mods
            U.SendMessageTimeoutW(self.h, 0x104 if alt else 0x100, vk, 1 | (1 << 29 if alt else 0), 2, 3000,
                                  ctypes.byref(ctypes.c_size_t()))
        finally:
            U.SetKeyboardState(prima)
            U.AttachThreadInput(me, tid, False)
        self.post(0, 0, 0)  # WM_NULL: il ciclo torna e disegna
        time.sleep(0.25)

    def trascina_file(self, percorso):
        """Un file trascinato sulla finestra, senza mouse: WM_DROPFILES con un HDROP fatto qui (Windows lo porta
        nel processo della finestra)."""
        dati = struct.pack("<IiiII", 20, 0, 0, 0, 1) + (percorso + "\0\0").encode("utf-16-le")  # DROPFILES, largo
        g = K.GlobalAlloc(0x42, len(dati))  # GHND
        ctypes.memmove(K.GlobalLock(g), dati, len(dati))
        K.GlobalUnlock(g)
        self.post(0x233, g, 0)

    def vedi(self, zona):
        """I pixel di una zona dell'area interna, per ciò che deve cambiare e per i testi di riferimento."""
        return ritaglio(F["cattura_ferma"](self.h), zona)

    def resta(self, zona):
        """Gli stessi pixel dopo l'attesa intera: per ciò che non deve cambiare (un risultato in ritardo
        passerebbe a torto), per il «prima» di un confronto (preso presto, farebbe passare a torto un «è
        cambiato») e per i controlli di sicurezza prima di un Canc o di uno Spazio."""
        return ritaglio(F["cattura"](self.h, False, 450), zona)

    def foto(self, out):
        raw, w, hh = F["cattura"](self.h, False, 100)
        F["png"](out, w, hh, raw)


def ritaglio(cattura, zona):
    raw, w, hh = cattura
    x0, y0, x1, y1 = zona
    return b"".join(raw[(y * w + x0) * 4:(y * w + x1) * 4] for y in range(y0, y1))


def letti(f):
    """I nomi dei casi (il primo argomento di ok), i testi di riferimento (rif["…"]) e i nomi usati da un
    blocco, letti dal suo sorgente: così stanno in un posto solo e si sanno prima di farlo girare."""
    casi, testi, usati = [], set(), set()
    for n in ast.walk(ast.parse(textwrap.dedent(inspect.getsource(f)))):
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "ok":
            casi.append((n.lineno, n.args[0].value))
        elif isinstance(n, ast.Subscript) and isinstance(n.value, ast.Name) and n.value.id == "rif":
            testi.add(n.slice.value)
        elif isinstance(n, ast.Name):
            usati.add(n.id)
    return [nome for _, nome in sorted(casi)], testi, usati


def main():
    a = sys.argv[1:]
    exe = os.path.join(QUI, "..", "build", "z-t-dev.exe")
    if "--exe" in a:
        exe = a[a.index("--exe") + 1]
    foto = "--foto" in a
    voluti = []  # i testi di --caso
    for i, x in enumerate(a):
        if x == "--caso":
            if i + 1 == len(a):
                sys.exit("--caso vuole un testo")
            voluti.append(a[i + 1].casefold())

    w = None
    processi = []
    esiti = []
    blocchi = []  # (funzione, nomi dei casi, testi di riferimento, nomi usati), nell'ordine in cui girano
    tutti = []    # i nomi di tutti i casi
    rif = {}      # testo -> il campo com'è con quel testo scritto dalla lista, senza casella
    vuoto = vuoto_casella = None  # l'inizio del campo vuoto, senza e con la tastiera
    sicuri = []   # i contatori con cui un Canc si può mandare: si vedono solo i processi di prova, o nessuno

    def blocco(f):
        casi, testi, usati = letti(f)
        blocchi.append((f, casi, testi, usati))
        tutti.extend(casi)
        return f

    def ok(nome, vero):
        esiti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome))
        if not vero and foto:
            w.foto(os.path.join(QUI, "..", "build", "casella-zt-%d.png" % (tutti.index(nome) + 1)))

    def vivi():
        return sum(p.poll() is None for p in processi)

    def vuota():
        """Filtro vuoto, tastiera alla lista, cursore sulla prima riga."""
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

    def campo(x=470):
        w.lontano()
        w.clic(x, Y_CAMPO)

    def e_vuoto():
        return w.vedi(INIZIO) == vuoto

    def solo_fondo(zona):
        px = w.resta(zona)
        return px == px[:4] * (len(px) // 4)

    def al_piu_tre():
        """Sotto la terza riga c'è solo il fondo: la lista non è quella di tutto il PC."""
        return solo_fondo(SOTTO)

    def una_voce():
        """Prima di uno Spazio sulle App di avvio: in lista c'è al più la voce finta, non quelle del PC."""
        if not solo_fondo(SECONDA):
            raise RuntimeError("Spazio non mandato: le App di avvio non sono quelle di prova")

    def conta_sicuro():
        if not al_piu_tre():
            raise RuntimeError("si vedono più di tre righe: il filtro sui processi di prova non c'è")
        return w.resta(CONTA)

    def canc(mods=()):
        if not al_piu_tre() or w.resta(CONTA) not in sicuri:
            raise RuntimeError("Canc non mandato: non è certo che si vedano solo i processi di prova, o nessuno")
        if mods:
            w.con(list(mods), DEL)
        else:
            w.tasto(DEL)

    # 1. scritto dalla lista le frecce muovono le righe
    @blocco
    def frecce_dalla_lista():
        vuota(); w.testo("processo-prova"); l0 = w.resta(LISTA); w.tasto(DOWN)
        ok("dalla lista: Giù muove il cursore, il filtro resta", w.vedi(LISTA) != l0 and w.resta(CAMPO) == rif["processo-prova"])

    # 2. dopo un clic sul campo il cursore si sposta nel testo, non nella lista
    @blocco
    def home_nel_testo():
        vuota(); w.testo("processo-prova"); w.tasto(DOWN); l0 = w.resta(LISTA); campo()
        c1 = w.resta(CAMPO)  # la casella col cursore in fondo
        w.tasto(HOME)
        ok("clic sul campo: Home sposta il cursore nel testo", w.vedi(CAMPO) != c1)
        ok("casella: Home non muove la lista", w.resta(LISTA) == l0)
        w.testo("c"); fuori()
        ok("casella: Home poi c scrive all'inizio", w.vedi(CAMPO) == rif["cprocesso-prova"])

    @blocco
    def frecce_nel_testo():
        vuota(); w.testo("cqab"); campo(); w.tasto(LEFT); w.tasto(LEFT); w.testo("x"); fuori()
        ok("casella: le frecce muovono il cursore (cqxab)", w.vedi(CAMPO) == rif["cqxab"])

    @blocco
    def canc_e_backspace():
        vuota(); w.testo("qabc"); campo(); w.tasto(HOME); w.tasto(RIGHT); canc(); w.tasto(END); w.tasto(BACK)
        w.testo("c"); fuori()
        ok("casella: Canc e Backspace (qabc, via a e c, poi c = qbc)", w.vedi(CAMPO) == rif["qbc"])

    # 3. Canc nella casella cancella testo e non arriva ai processi, nemmeno con Maiusc o Ctrl
    # le righe si guardano prima di uscire dalla casella: il clic annullerebbe la domanda "Terminare?"
    @blocco
    def canc_nella_casella():
        vuota(); w.testo("processo-prova"); l0 = w.resta(LISTA); campo(); w.tasto(HOME); canc(); time.sleep(0.8)
        l1 = w.resta(LISTA); fuori()
        ok("casella: Canc cancella una lettera e non chiede di terminare niente",
           w.vedi(CAMPO) == rif["rocesso-prova"] and l1 == l0 and vivi() == 3)

    @blocco
    def maiusc_canc_nella_casella():
        vuota(); w.testo("processo-prova"); l0 = w.resta(LISTA); campo(); w.tasto(HOME); canc((SHIFT,)); time.sleep(0.8)
        l1 = w.resta(LISTA); fuori()
        ok("casella: Maiusc+Canc cancella una lettera, non chiude l'albero",
           w.vedi(CAMPO) == rif["rocesso-prova"] and l1 == l0 and vivi() == 3)

    @blocco
    def ctrl_canc_nella_casella():
        vuota(); w.testo("processo-prova"); campo(); w.tasto(HOME); canc((CTRL,)); time.sleep(0.5); fuori()
        ok("casella: Ctrl+Canc cancella la parola (prova)", w.vedi(CAMPO) == rif["prova"] and vivi() == 3)

    # 4. Su, Giù, PagGiù restano alla lista, i caratteri alla casella
    @blocco
    def giu_dalla_casella():
        vuota(); w.testo("processo-prova"); campo(); w.tasto(HOME); l0 = w.resta(LISTA); w.tasto(DOWN)
        l1 = w.resta(LISTA); w.tasto(PGDN); l2 = w.vedi(LISTA); w.testo("c"); fuori()
        ok("casella: Giù e PagGiù muovono la lista, poi c va al cursore", l1 != l0 and l2 != l1 and w.vedi(CAMPO) == rif["cprocesso-prova"])

    # 5. Esc vuota il filtro e torna alla lista
    @blocco
    def esc():
        vuota(); w.testo("qab"); campo(); w.tasto(ESC)
        ok("casella: Esc vuota il filtro", e_vuoto())
        w.testo("qab"); w.tasto(HOME); w.testo("c")
        ok("dopo Esc i tasti sono della lista: c va in fondo (qabc)", w.vedi(CAMPO) == rif["qabc"])

    # 6. un clic altrove lascia il filtro e ridà la tastiera; destro e centrale come il sinistro
    @blocco
    def clic_fuori():
        vuota(); w.testo("qab"); campo(); fuori()
        ok("clic fuori: il filtro resta, la casella no", w.resta(CAMPO) == rif["qab"])
        campo(); w.tasto(HOME); w.lontano(); w.destro(*VUOTO); w.testo("c")  # nella barra in fondo non c'è menu
        ok("clic destro fuori: poi c va in fondo (qabc)", w.vedi(CAMPO) == rif["qabc"])

    @blocco
    def centrale_fuori():
        vuota(); w.testo("qab"); campo(); w.tasto(HOME); w.lontano()
        w.post(0x207, 16, lp(*VUOTO)); w.post(0x208, 0, lp(*VUOTO)); w.testo("c")
        ok("clic centrale fuori: poi c va in fondo (qabc)", w.vedi(CAMPO) == rif["qabc"])

    # 7. la × vuota il filtro senza togliere la tastiera
    @blocco
    def la_x():
        vuota(); w.testo("qab"); campo(); campo(X_CROCE)
        v = w.vedi(INIZIO) == vuoto_casella
        w.testo("qc"); w.tasto(LEFT); w.testo("a"); fuori()
        ok("la × vuota e la casella resta (qac)", v and w.vedi(CAMPO) == rif["qac"])

    # 8. selezione: doppio clic, Maiusc+clic, trascinamento, Ctrl+A
    @blocco
    def doppio_clic():
        vuota(); w.testo("qabc"); campo(); w.lontano(); w.doppio(X_PAROLA, Y_CAMPO); w.testo("z"); fuori()
        ok("doppio clic: la parola (z)", w.vedi(CAMPO) == rif["z"])

    @blocco
    def maiusc_clic():
        vuota(); w.testo("qabc"); campo(247); w.lontano(); w.clic(470, Y_CAMPO, 4); w.testo("q"); fuori()
        ok("Maiusc+clic: fino in fondo (q)", w.vedi(CAMPO) == rif["q"])

    @blocco
    def trascinamento():
        vuota(); w.testo("qabc"); w.lontano()
        w.post(0x201, 1, lp(247, Y_CAMPO)); w.post(0x200, 1, lp(480, Y_CAMPO - 200)); w.post(0x202, 0, lp(480, Y_CAMPO - 200))
        time.sleep(0.2); w.testo("q"); fuori()
        ok("trascinamento anche fuori dal campo: seleziona (q)", w.vedi(CAMPO) == rif["q"])

    @blocco
    def esc_nel_trascinamento():
        vuota(); w.testo("qab"); w.lontano()
        w.post(0x201, 1, lp(247, Y_CAMPO)); w.post(0x200, 1, lp(480, Y_CAMPO)); w.tasto(ESC); w.post(0x202, 0, lp(480, Y_CAMPO))
        time.sleep(0.2); fuori()
        ok("Esc durante il trascinamento: finisce il gesto, il filtro resta", w.resta(CAMPO) == rif["qab"])

    @blocco
    def tasto_gia_lasciato():
        vuota(); w.testo("processo-prova"); campo(); w.lontano()
        w.post(0x201, 1, lp(247, Y_CAMPO)); w.post(0x200, 0, lp(300, Y_CAMPO)); time.sleep(0.2)
        l0 = w.resta(LISTA); w.tasto(DOWN)
        ok("il tasto del mouse già lasciato: il gesto finisce, Giù muove la lista", w.vedi(LISTA) != l0)
        w.post(0x202, 0, lp(300, Y_CAMPO))

    @blocco
    def mouse_preso():
        vuota(); w.testo("processo-prova"); campo(); w.lontano()
        w.post(0x201, 1, lp(247, Y_CAMPO)); w.post(0x215, 0, 0); time.sleep(0.2)  # WM_CAPTURECHANGED
        l0 = w.resta(LISTA); w.tasto(DOWN)
        ok("il mouse preso da un'altra finestra: il gesto finisce, Giù muove la lista", w.vedi(LISTA) != l0)
        w.post(0x202, 0, lp(247, Y_CAMPO))

    @blocco
    def ctrl_a():
        vuota(); w.testo("processo-prova"); l0 = w.resta(LISTA); campo(); w.con([CTRL], ord("A"))
        ferma = w.resta(LISTA) == l0
        w.testo("q"); fuori()
        ok("Ctrl+A: il testo, non la lista (q)", ferma and w.vedi(CAMPO) == rif["q"])

    @blocco
    def ctrl_sinistra():
        vuota(); w.testo("qab cd"); campo(); w.con([CTRL], LEFT); w.testo("x"); fuori()
        ok("Ctrl+←: la parola (qab xcd)", w.vedi(CAMPO) == rif["qab xcd"])

    @blocco
    def maiusc_sinistra():
        vuota(); w.testo("qabc"); campo(); w.con([SHIFT], LEFT); w.testo("z"); fuori()
        ok("Maiusc+←: seleziona (qabz)", w.vedi(CAMPO) == rif["qabz"])

    # il destro fuori da un menu aperto ne apre un altro: è un clic altrove
    # Il secondo menu è quello delle colonne (destro sull'intestazione): nessuna azione sui processi
    @blocco
    def destro_col_menu():
        vuota(); w.testo("processo-prova"); campo(); w.tasto(HOME); l0 = w.resta(LISTA); w.tasto(APPS); time.sleep(0.6)
        l1 = w.resta(LISTA); w.lontano(); w.destro(700, 48); l2 = w.vedi(LISTA); w.tasto(ESC); w.testo("c")
        ok("menu aperto, destro altrove: poi c va in fondo",
           l1 != l0 and l2 not in (l0, l1) and w.vedi(CAMPO) == rif["processo-provac"])

    # un doppio clic fuori dal menu lo chiude e basta: il secondo clic non toglie la casella
    @blocco
    def doppio_col_menu():
        vuota(); w.testo("processo-prova"); campo(); w.tasto(HOME); l0 = w.resta(LISTA); w.tasto(APPS); time.sleep(0.6)
        l1 = w.vedi(LISTA); w.lontano(); w.doppio(*VUOTO); w.testo("c"); fuori()
        ok("menu aperto, doppio clic altrove: la casella resta, c va al cursore",
           l1 != l0 and w.vedi(CAMPO) == rif["cprocesso-prova"])

    # …e le scorciatoie dell'app passano anche dalla casella
    @blocco
    def ctrl_b():
        vuota(); w.testo("qab"); campo(); l0 = w.resta(LISTA); w.con([CTRL], ord("B")); time.sleep(0.5)
        spostata = w.vedi(LISTA) != l0
        w.con([CTRL], ord("B")); time.sleep(0.5); w.tasto(HOME); w.testo("c"); fuori()
        ok("Ctrl+B dalla casella mostra e nasconde la barra, la casella resta (cqab)", spostata and w.vedi(CAMPO) == rif["cqab"])

    # 9. Backspace dalla lista toglie un'emoji intera
    @blocco
    def emoji_dalla_lista():
        vuota(); w.testo("\U0001F600")
        scritta = w.resta(INIZIO) != vuoto  # l'atteso è il campo di prima: senza, passerebbe anche a emoji mai scritta
        w.tasto(BACK)
        ok("dalla lista: Backspace toglie l'emoji intera", scritta and w.resta(INIZIO) == vuoto)

    @blocco
    def emoji_nella_casella():
        vuota(); w.testo("qab\U0001F600"); campo(); w.tasto(BACK); fuori()
        ok("casella: Backspace toglie l'emoji intera", w.vedi(CAMPO) == rif["qab"])

    # AltGr scrive: AltGr+A (ą in polacco) non è Ctrl+A, AltGr+2 non è Ctrl+2, né dalla lista né dalla casella
    @blocco
    def altgr_dalla_lista():
        vuota(); w.testo("processo-prova"); l0 = w.resta(LISTA); w.con([ALTGR], ord("A")); w.con([ALTGR], ord("2"))
        w.con([ALTGR], PIU)
        ok("dalla lista: AltGr non fa da Ctrl", w.resta(LISTA) == l0 and w.resta(CAMPO) == rif["processo-prova"])

    @blocco
    def altgr_nella_casella():
        vuota(); w.testo("qab"); campo(); c0 = w.resta(CAMPO); w.con([ALTGR], ord("A")); w.con([ALTGR], ord("2"))
        ferma = w.resta(CAMPO) == c0
        w.testo("q"); fuori()
        ok("casella: AltGr non fa da Ctrl, la lettera va in fondo (qabq)", ferma and w.vedi(CAMPO) == rif["qabq"])

    # 10. cambiando parte la casella si toglie: ognuna ha il suo filtro
    @blocco
    def cambio_di_parte():
        vuota(); w.testo("qab"); campo(); w.tasto(HOME)
        w.con([CTRL], ord("2")); time.sleep(1.0)
        servizi = e_vuoto()
        w.testo("c")
        w.con([CTRL], ord("1")); time.sleep(1.0)
        fermo = w.resta(CAMPO) == rif["qab"]
        w.testo("c")
        ok("Ctrl+2 e Ctrl+1: la casella non c'è più, c va in fondo (qabc)", servizi and fermo and w.vedi(CAMPO) == rif["qabc"])
        w.con([CTRL], ord("2")); time.sleep(0.8); w.tasto(ESC); w.con([CTRL], ord("1")); time.sleep(0.8)  # via il filtro dei Servizi

    @blocco
    def prestazioni_e_ritorno():
        vuota(); w.testo("qab"); campo(); w.tasto(HOME)
        w.con([CTRL], ord("4")); time.sleep(1.2)
        w.con([CTRL], ord("1")); time.sleep(1.0)
        w.testo("c")
        ok("Prestazioni e ritorno: la casella non c'è più (qabc)", w.vedi(CAMPO) == rif["qabc"])

    # 11. App di avvio (chiavi finte): Spazio nella casella è uno spazio, non l'interruttore
    @blocco
    def app_di_avvio():
        vuota(); w.con([CTRL], ord("3")); time.sleep(1.5)
        una_voce()
        campo(); c1, l0 = w.resta(CAMPO), w.resta(LISTA); w.tasto(SPACE); time.sleep(0.8)
        # lo spazio è nel filtro: nessuna voce lo ha. resta(): la voce non deve spegnersi, neanche in ritardo
        scritto = w.resta(CAMPO) != c1 and w.resta(LISTA) != l0
        ok("App di avvio, casella: Spazio scrive uno spazio e non spegne la voce", scritto and not approvata())
        w.tasto(ESC); fuori(); w.tasto(HOME)
        una_voce()
        w.tasto(SPACE); time.sleep(1.0)
        ok("App di avvio, lista: Spazio spegne la voce finta (la prova di prima poteva fallire)", approvata())
        w.con([CTRL], ord("1")); time.sleep(1.0)

    # 12. un file trascinato scrive il suo percorso nel filtro e la tastiera torna alla lista (prompt 187). Il file
    # è l'exe dei processi di prova: lo tengono aperto solo loro, quindi Canc non può arrivare ad altri
    def lascia():
        w.trascina_file(os.path.abspath(finto))  # un file trascinato ha il percorso intero, senza «..»
        time.sleep(1.5)  # la ricerca di chi lo tiene aperto, su un thread

    def tre_di_prova():
        """Dopo un trascinamento il filtro non è più sul nome ma su chi tiene aperto l'exe: prima di un Canc ci devono
        essere tutti e tre i processi di prova vivi e il contatore di tre righe (con un estraneo sarebbero quattro)."""
        if vivi() != 3 or w.resta(CONTA) not in sicuri[:2]:
            raise RuntimeError("Canc non mandato: dopo il trascinamento non si vedono i tre processi di prova")

    @blocco
    def file_trascinato():
        vuota(); w.testo("processo-prova"); lascia()
        prima, campo_lista = w.resta(LISTA), w.resta(CAMPO)
        ok("file trascinato: il suo percorso è nel filtro", campo_lista != rif["processo-prova"])
        tre_di_prova(); canc()
        domanda = w.resta(LISTA)
        ok("file trascinato: Canc chiede di chiudere («Terminare?»)", domanda != prima and vivi() == 3)
        w.tasto(ESC)  # via la domanda
        vuota(); w.testo("processo-prova"); campo(); lascia()
        lista, fld = w.resta(LISTA), w.resta(CAMPO)
        tre_di_prova(); canc()
        ok("clic nel campo, file trascinato: Canc chiede di chiudere", lista == prima and w.resta(LISTA) == domanda and vivi() == 3)
        ok("clic nel campo, file trascinato: il percorso resta nel filtro, senza casella", fld == campo_lista)
        w.tasto(ESC)

    # 13. col menu di sistema di Windows (Alt+Spazio, destro sul titolo) ciò che si scrive va al menu: il campo non
    # ha il cursore, come col menu del motore (il riferimento), e chiuso il menu torna (prompt 187)
    def col_menu_di_windows():
        """Il campo col cursore, col menu del motore, col menu di sistema e dopo."""
        con = w.resta(CAMPO)
        w.tasto(APPS); time.sleep(0.6)
        senza = w.resta(CAMPO)
        w.tasto(ESC)
        # WM_ENTERMENULOOP mandato (SendMessage), non in coda, e la foto subito: il frame senza cursore dev'essere
        # quello del gestore, come nel ciclo del menu vero, dove il nostro non gira. Qui invece gira, e una lettura o la
        # foto stessa a volte lo svegliano: una foto sola passerebbe anche senza il disegno del gestore. Cinque volte, e
        # vale la prima diversa
        sistema = senza
        for _ in range(5):
            U.SendMessageTimeoutW(w.h, 0x211, 0, 0, 2, 3000, ctypes.byref(ctypes.c_size_t()))
            foto_menu = ritaglio(F["cattura"](w.h, False, 20), CAMPO)
            U.SendMessageTimeoutW(w.h, 0x212, 0, 0, 2, 3000, ctypes.byref(ctypes.c_size_t()))  # WM_EXITMENULOOP
            w.post(0, 0, 0)  # WM_NULL: il ciclo torna e disegna, come chiuso il menu vero
            if sistema == senza:
                sistema = foto_menu
            time.sleep(0.2)
        return con, senza, sistema, w.resta(CAMPO)

    @blocco
    def cursore_menu_di_windows():
        vuota(); w.testo("processo-prova")
        con, senza, sistema, dopo = col_menu_di_windows()
        ok("menu di sistema, filtro scritto dalla lista: niente cursore dopo il testo", senza != con and sistema == senza)
        ok("menu di sistema chiuso: il cursore dopo il testo torna", dopo == con)
        campo()
        con, senza, sistema, dopo = col_menu_di_windows()
        ok("menu di sistema, casella: niente cursore", senza != con and sistema == senza)
        torna = dopo == con
        w.tasto(HOME); w.testo("c"); fuori()
        ok("menu di sistema chiuso: il cursore torna e la casella ha ancora la tastiera", torna and w.vedi(CAMPO) == rif["cprocesso-prova"])

    @blocco
    def processi_vivi():
        ok("i processi di prova sono ancora tutti vivi", vivi() == 3)

    scelti = [b for b in blocchi if not voluti or any(v in n.casefold() for v in voluti for n in b[1])]
    if not scelti:
        sys.exit("nessun caso contiene %s. I casi:\n  %s" % (" né ".join('"%s"' % v for v in voluti), "\n  ".join(tutti)))
    finto = os.path.join(QUI, "..", "build", "processo-prova.exe")
    if any(c == "z-t-dev" for _, _, c in F["finestre"]()):
        sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    vuota_dir = tempfile.mkdtemp(prefix="zt-casella-")
    try:
        open(imp, "w", encoding="utf-8", newline="\r\n").write(IMPOSTAZIONI)
        chiavi_finte(vuota_dir)
        for _ in range(3):
            processi.append(subprocess.Popen([finto, "dorme"], creationflags=0x08000000))  # CREATE_NO_WINDOW
        w = Finestra(os.path.abspath(exe))
        usati = set().union(*(b[3] for b in scelti))  # solo ciò che serve ai blocchi scelti si prepara
        if "canc" in usati:  # per primo: all'avvio il filtro è processo-prova
            sicuri.append(conta_sicuro())  # "3 processi"
            w.tasto(HOME); w.tasto(DOWN); w.tasto(UP)
            sicuri.append(conta_sicuro())  # "3 processi · 1 selezionato"
            dalla_lista("zqj-nessuno")
            sicuri.append(conta_sicuro())  # "0 processi"
        for t in sorted(set().union(*(b[2] for b in scelti))):
            rif[t] = dalla_lista(t)
        if usati & {"e_vuoto", "vuoto", "vuoto_casella"}:
            vuota()
            vuoto = w.vedi(INIZIO)
            campo()
            vuoto_casella = w.vedi(INIZIO)  # vuoto e con la tastiera: il cursore, e il suggerimento spostato dopo di lui
            fuori()
        for f, _, _, _ in scelti:
            f()
    finally:
        if w:
            w.chiudi()
        for p in processi:
            if p.poll() is None:
                p.kill()  # per PID: avviati qui
        if prima is None:
            if os.path.exists(imp):
                os.remove(imp)
        else:
            open(imp, "wb").write(prima)
        togli_chiave(CHIAVE)
        try:
            winreg.DeleteKey(winreg.HKEY_CURRENT_USER, r"Software\z-t-prova")  # solo se è rimasta vuota
        except OSError:
            pass
        shutil.rmtree(vuota_dir, ignore_errors=True)
    quanti = "%d casi su %d" % (len(esiti), len(tutti)) if voluti else "%d casi" % len(esiti)
    print("%s, %d falliti" % (quanti, esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
