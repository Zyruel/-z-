# [z]f — prove del confronto tra due cartelle (prompt 145): stato di ogni voce, righe allineate, gesti, Copia →.
# Solo messaggi alla finestra (ProvaMsg): niente tasti né mouse veri, la finestra resta dietro le altre, quindi vanno
# anche col PC in uso. La finestra del confronto si apre come dall'utente: «Confronta con…» (Alt+C, «Vai a», il percorso
# di b, Invio); dal 162 non c'è più «Collega a…» (Alt+L) né un confronto che si accende e si spegne in una finestra
# normale.
# Uso:  python -I -X utf8 prove\confronto-prova.py <prova>
#   stato     due cartelle finte (a e b, con uguale, dimensione e data diverse, solo da una parte, una
#             sottocartella in tutte e due): la finestra del confronto. Foto di tutta la finestra
#             (ZF_PNG-stato.png) con lo stato e la tinta; a un cambiamento sul disco (un file nuovo in b)
#             lo stato si rifà senza che si tocchi niente
#   Le altre: l'elenco PROVE in fondo, con in testa a ognuna che cosa prova. cursore, gesti e copia-differenze (FINTE)
#   compilano la copia con gli appunti finti (finti.py) e controllano da sé: il registro finto dice che cosa è
#   selezionato (Ctrl+C) e gli avvisi, il disco che cosa è cambiato; gesti usa il Cestino vero, su file finti che
#   Ctrl+Z rimette. Le altre fanno foto da guardare. Quelle con coordinate fisse (COORDINATE) vogliono l'area interna
#   984 × 672 a 96 DPI (ferma_se_altre_coordinate).
# Regole di finestre-prova.py: solo z-f-dev, chiusura per PID/HWND, dati salvati e rimessi.
# A fine prova le righe nuove del registro (build\z-f-log.txt).
import contextlib, ctypes, os, runpy, shutil, subprocess, sys, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
Z = runpy.run_path(os.path.join(ROOT, "prove", "finestre-prova.py"))
Prova, Ferma, esito = Z["Prova"], Z["Ferma"], Z["esito"]
ALT, SHIFT, CTRL = Z["ALT"], Z["SHIFT"], Z["CTRL"]
MODIFICATORI = (0x10, 0x11, 0x12, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0x5B, 0x5C)  # come in finti.py
VK_RETURN, VK_UP = Z["VK_RETURN"], Z["VK_UP"]
VK_RIGHT, VK_DOWN = 0x27, 0x28
VK_END, VK_HOME = 0x23, 0x24
VK_ESC, VK_F2, VK_F6, VK_F12, VK_DEL, VK_PGDN = 0x1B, 0x71, 0x75, 0x7B, 0x2E, 0x22
TEMP = Z["TEMP"]
FP = os.path.join(ROOT, "prove", "finestra-prova.py")
PNG = os.environ.get("ZF_PNG", os.path.join(TEMP, "confronto"))
NOME = ""   # la prova in corso (main): due_riquadri lo guarda
# Le prove con coordinate fisse (x, y dell'area interna della finestra del confronto: 984 × 672 a 96 DPI, senza barra
# laterale né schede, con la colonna di mezzo; la riga i della lista sta a y = 111 + 26 i, l'intestazione a y = 85).
# Il riquadro sinistro sta a x 4…456, il destro a x 518…970
COORDINATE = {"cursore", "gesti", "copia-differenze", "gruppi", "allineate", "misura-vista"}
FINTE = {"cursore", "gesti", "copia-differenze"}   # con la copia di finti.py
AREA = (984, 672)
SINISTRA, DESTRA, VUOTA = 100, 570, 800
REGISTRO = ""  # il registro della copia finta (FINTE)


def riga(i):
    return 111 + 26 * i


# --- tasti e mouse a messaggi ---------------------------------------------------------------------
# DLL proprie (WinDLL), non ctypes.windll: gli argtypes di finestre-prova.py e di finti.py si pesterebbero.
_u, _g, _k = ctypes.WinDLL("user32"), ctypes.WinDLL("gdi32"), ctypes.WinDLL("kernel32")
_u.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
_u.SendMessageTimeoutW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM, W.UINT, W.UINT, ctypes.POINTER(ctypes.c_size_t)]
_u.MapVirtualKeyW.argtypes = [W.UINT, W.UINT]
_u.MapVirtualKeyW.restype = W.UINT
_u.RegisterWindowMessageW.argtypes = [W.LPCWSTR]
_u.RegisterWindowMessageW.restype = W.UINT
_u.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.c_void_p]
_u.AttachThreadInput.argtypes = [W.DWORD, W.DWORD, W.BOOL]
_u.SetWindowPos.argtypes = [W.HWND, W.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, W.UINT]
_u.GetClientRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
_u.GetDC.argtypes = [W.HWND]
_u.GetDC.restype = W.HDC
_u.ReleaseDC.argtypes = [W.HWND, W.HDC]
_u.PrintWindow.argtypes = [W.HWND, W.HDC, W.UINT]
_g.CreateCompatibleDC.argtypes = [W.HDC]
_g.CreateCompatibleDC.restype = W.HDC
_g.CreateCompatibleBitmap.argtypes = [W.HDC, ctypes.c_int, ctypes.c_int]
_g.CreateCompatibleBitmap.restype = W.HBITMAP
_g.SelectObject.argtypes = [W.HDC, W.HGDIOBJ]
_g.GetDIBits.argtypes = [W.HDC, W.HBITMAP, W.UINT, W.UINT, ctypes.c_void_p, ctypes.c_void_p, W.UINT]
_g.DeleteObject.argtypes = [W.HGDIOBJ]
_g.DeleteDC.argtypes = [W.HDC]


def lp(x, y):
    return (y & 0xFFFF) << 16 | (x & 0xFFFF)


class ProvaMsg(Prova):
    """Come Prova, ma a soli messaggi: la finestra parte ridotta senza attivarsi, va sotto le altre e ci resta. La usa
    anche confronto-messaggi-prova.py (e chi usa lui)."""
    w = None   # dove vanno tasti, testo e mouse: l'ultima finestra data a davanti()
    letto = 0.0  # l'ultimo messaggio messo in coda

    def avvia(self, cartella=None, principale=True, altri=()):
        si = subprocess.STARTUPINFO()
        si.dwFlags |= 1          # STARTF_USESHOWWINDOW
        si.wShowWindow = 7       # SW_SHOWMINNOACTIVE
        args = [self.exe] + ([] if principale else ["--new-window"]) + list(altri) + ([cartella] if cartella else [])
        # ZF_DIETRO: anche la finestra del confronto, aperta da dentro, va in fondo senza attivarsi (con --exe di una
        # build senza la variabile compare ancora sopra le altre)
        self.proc = subprocess.Popen(args, cwd=ROOT, startupinfo=si, env=dict(os.environ, ZF_DIETRO="1"))
        self.pid = self.proc.pid
        for _ in range(200):
            time.sleep(0.05)
            if self.finestre():
                break
        else:
            raise Ferma("la prima finestra non compare")
        time.sleep(1.0)
        # com'era (non ridotta), sotto tutte le altre, senza attivarsi
        subprocess.run([sys.executable, "-I", "-X", "utf8", FP, str(self.pid), "dietro"], capture_output=True)
        time.sleep(1.5)
        return self.finestre()[0]

    def davanti(self, h):
        self.w = h   # non va davanti a niente: da qui i messaggi vanno a lei

    def posa(self, h, i, n):
        """Come Prova.posa, ma in fondo e senza attivarsi."""
        l, t, r, b = Z["area_lavoro"]()
        largo = (r - l) // n
        _u.SetWindowPos(h, 1, l + largo * i, t, largo - 8, min(b - t, 1000), 0x10)  # HWND_BOTTOM, SWP_NOACTIVATE
        time.sleep(0.3)

    def _coda(self, m, wp, lpar):
        _u.PostMessageW(self.w, m, wp, lpar)
        self.letto = time.monotonic()

    def _manda(self, m, wp, lpar):
        """SendMessage con un tetto: senza, un messaggio non letto passerebbe per fatto."""
        r = ctypes.c_size_t()
        if not _u.SendMessageTimeoutW(self.w, m, wp, lpar, 2, 3000, ctypes.byref(r)):
            raise Ferma("il messaggio %#x non è stato letto entro 3 s" % m)
        return r.value

    @contextlib.contextmanager
    def premuti(self, mods):
        """Nel blocco lo stato di tastiera del thread della finestra ha premuti questi tasti (PostMessage non lo
        cambia); i messaggi in coda da prima hanno il tempo di essere letti senza."""
        time.sleep(max(0, self.letto + 0.3 - time.monotonic()))
        tid, me = _u.GetWindowThreadProcessId(self.w, None), _k.GetCurrentThreadId()
        if not _u.AttachThreadInput(me, tid, True):
            raise Ferma("AttachThreadInput non riuscita")
        prima, stato = (ctypes.c_ubyte * 256)(), (ctypes.c_ubyte * 256)()
        _u.GetKeyboardState(prima)
        ctypes.memmove(stato, prima, 256)
        for m in MODIFICATORI:   # nessun altro premuto, nemmeno dalla tastiera vera: finti.Finestra.premuti
            stato[m] &= 0x7F
        for m in mods:
            stato[m] = 0x80
            if m == ALT:
                stato[0xA4] = 0x80  # VK_LMENU
        _u.SetKeyboardState(stato)
        finti = sys.modules.get("finti")  # c'è solo con la copia finta: lì i modificatori li dice la prova
        if finti:
            finti.mods_finti(self.w, mods)
        try:
            yield
        finally:
            if finti:
                finti.mods_finti(self.w, ())
            _u.SetKeyboardState(prima)
            _u.AttachThreadInput(me, tid, False)

    def tasto(self, vk, *mod):
        sc = _u.MapVirtualKeyW(vk, 4)
        base = 1 | (sc & 0xFF) << 16 | (1 << 24 if (sc & 0xFF00) in (0xE000, 0xE100) else 0)
        if not mod:
            # o la finestra lo legge col modificatore che chi usa il PC tiene premuto: finti.senza_modificatori_veri
            fine = time.monotonic() + 30
            while any(_u.GetAsyncKeyState(m) & 0x8000 for m in MODIFICATORI):
                if time.monotonic() > fine:
                    raise Ferma("un modificatore resta premuto sulla tastiera vera da 30 s")
                time.sleep(0.01)
            self._coda(0x100, vk, base)
            self._coda(0x101, vk, base | 0xC0000000)
        elif mod == (ALT,):  # WM_SYSKEYDOWN mandato: non passa da TranslateMessage, che ne farebbe un WM_CHAR
            with self.premuti(mod):
                self._manda(0x104, vk, base | 1 << 29)
                self._manda(0x105, vk, base | 0xE0000000)
            self._coda(0, 0, 0)
        else:  # con Ctrl e Alt insieme Windows manda WM_KEYDOWN, non WM_SYSKEYDOWN
            with self.premuti(mod):
                self._manda(0x100, vk, base)
            self._coda(0, 0, 0)  # WM_NULL: il ciclo torna e disegna
        time.sleep(0.05)

    def scrivi(self, testo):
        b = testo.encode("utf-16-le")  # un WM_CHAR per unità UTF-16
        for i in range(0, len(b), 2):
            self._coda(0x102, b[i] | b[i + 1] << 8, 0)
        time.sleep(0.05)

    def clicca(self, x, y, mod=()):
        mk = (4 if SHIFT in mod else 0) | (8 if CTRL in mod else 0)
        self._coda(0x200, mk, lp(x, y))
        self._coda(0x201, 1 | mk, lp(x, y))
        self._coda(0x202, mk, lp(x, y))
        time.sleep(0.7)   # oltre il tempo del doppio clic: il clic dopo non ne è il secondo

    def destro(self, x, y):
        self._coda(0x200, 0, lp(x, y))
        self._coda(0x204, 2, lp(x, y))
        self._coda(0x205, 0, lp(x, y))
        time.sleep(0.8)

    def trascina_in(self, da, a, passi=8):
        """Preme in da, si sposta a passi in a, rilascia: il rettangolo di selezione. Un trascinamento di file (OLE)
        vuole il mouse vero."""
        self._coda(0x200, 0, lp(*da))
        self._coda(0x201, 1, lp(*da))
        for n in range(1, passi + 1):
            self._coda(0x200, 1, lp(da[0] + (a[0] - da[0]) * n // passi, da[1] + (a[1] - da[1]) * n // passi))
            time.sleep(0.05)
        self._coda(0x202, 0, lp(*a))
        time.sleep(0.7)

    def sonda(self, x, y, tasti):
        """Il file di ZF_PROVA_RILASCIO tenuto sopra il punto x, y come da un'altra app, senza rilasciarlo (solo build
        di prova, drag.cpp dropProbe). Dà l'effetto + 1: 1 niente, 2 copia, 3 sposta."""
        return self._manda(_u.RegisterWindowMessageW("z-f-dev.prova-rilascio"), tasti, lp(x, y))

    def cattura(self, h):
        """L'area interna con PrintWindow (BGRA): Prova.cattura copia lo schermo, dove la finestra sta sotto le altre."""
        r = W.RECT()
        _u.GetClientRect(h, ctypes.byref(r))
        w, hh = r.right, r.bottom
        dc = _u.GetDC(None)
        mdc = _g.CreateCompatibleDC(dc)
        bmp = _g.CreateCompatibleBitmap(dc, w, hh)
        _g.SelectObject(mdc, bmp)
        ok = _u.PrintWindow(h, mdc, 1 | 2)  # PW_CLIENTONLY | PW_RENDERFULLCONTENT (la swapchain di Direct3D)
        bi = (ctypes.c_uint32 * 11)(40, w, (-hh) & 0xFFFFFFFF, 1 | 32 << 16)
        buf = ctypes.create_string_buffer(w * hh * 4)
        _g.GetDIBits(mdc, bmp, 0, hh, buf, bi, 0)
        _g.DeleteObject(bmp)
        _g.DeleteDC(mdc)
        _u.ReleaseDC(None, dc)
        if not ok or not buf.raw.strip(b"\0"):
            raise Ferma("cattura vuota (PrintWindow)")
        return buf.raw

    def png(self, h, file):
        raw = self.cattura(h)
        r = W.RECT()
        _u.GetClientRect(h, ctypes.byref(r))
        os.makedirs(os.path.dirname(file), exist_ok=True)
        png_grezzo(file, r.right, r.bottom, raw)
        return file


def png_grezzo(file, w, h, raw):
    """Un PNG dai pixel BGRA di una cattura, senza librerie (zlib e struct)"""
    import struct, zlib
    rgb = bytearray(w * h * 3)
    rgb[0::3], rgb[1::3], rgb[2::3] = raw[2::4], raw[1::4], raw[0::4]
    righe = b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))
    def chunk(t, d):
        c = struct.pack(">I", len(d)) + t + d
        return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(file, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(righe, 1)) + chunk(b"IEND", b""))


def scrivi(path, byte, n, t):
    """Un file di n byte, con la data di modifica t (secondi da epoch)"""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(byte * n)
    os.utime(path, (t, t))


def cartelle():
    """base\\a e base\\b: gli stessi nomi con qualche differenza. Dà base"""
    base = os.path.join(TEMP, "confronto-dati")
    t = time.time() - 86400 * 3
    for lato in ("a", "b"):
        d = os.path.join(base, lato)
        for n in os.listdir(d) if os.path.isdir(d) else []:
            q = os.path.join(d, n)
            if os.path.isfile(q): os.remove(q)
    scrivi(os.path.join(base, "a", "uguale.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "uguale.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "a", "dimensione.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "dimensione.txt"), b"x", 250, t)
    scrivi(os.path.join(base, "a", "data.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "data.txt"), b"x", 100, t + 600)
    scrivi(os.path.join(base, "a", "data-vicina.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "data-vicina.txt"), b"x", 100, t + 1)
    scrivi(os.path.join(base, "a", "solo-in-a.txt"), b"x", 10, t)
    scrivi(os.path.join(base, "b", "solo-in-b.txt"), b"x", 10, t)
    for lato in ("a", "b"):
        os.makedirs(os.path.join(base, lato, "sotto"), exist_ok=True)
    os.makedirs(os.path.join(base, "a", "solo-cartella-a"), exist_ok=True)
    return base


def ferma_se_altre_coordinate(w, nome):
    """Le prove di COORDINATE hanno le coordinate dell'area interna della finestra del confronto a 96 DPI, 984 × 672 (la
    riga i della lista sta a 111 + 26 i). Con un'altra scala (il monitor a 175%, ZF_SCALA) o un'altra misura i clic
    cadono su altre righe. Qui si ferma, dicendo che cosa non va (prompt 155, 168)"""
    u, ct = Z["u"], Z["ctypes"]
    u.GetDpiForWindow.argtypes = [W.HWND]
    dpi = u.GetDpiForWindow(w)
    r = Z["W"].RECT()
    u.GetClientRect(w, ct.byref(r))
    if os.environ.get("ZF_SCALA") or dpi != 96 or (r.right, r.bottom) != AREA:
        raise Ferma("%s: le coordinate sono di un'area interna %d × %d a 96 DPI e senza ZF_SCALA; questa è a %d DPI, %d × %d%s"
                    % (nome, AREA[0], AREA[1], dpi, r.right, r.bottom, ", con ZF_SCALA" if os.environ.get("ZF_SCALA") else ""))


def due_riquadri(p, base):
    """La finestra del confronto su base\\a (sinistra) e base\\b (destra): una finestra normale in base\\a, Alt+C
    («Confronta con…»: «Vai a» per scegliere l'altra cartella), il percorso di b e Invio. La finestra nuova nasce
    col confronto acceso (DESIGN §7, «Confrontare»), senza barra laterale, anteprima né schede. Dà la sua finestra,
    messa a tutta l'area di lavoro come la prima (p.posa), tranne le prove con coordinate fisse (COORDINATE), che la
    tengono della sua misura (AREA). Il riquadro attivo è il destro"""
    fissa = NOME in COORDINATE
    Z["imposta_dati"]("anteprima=0")
    scala = os.environ.get("ZF_SCALA")   # per esempio 1: la prova a 100% (--scala di core/avvio.cpp)
    w0 = p.avvia(os.path.join(base, "a"), principale=True, altri=(["--scala=" + scala] if scala else []))
    if not fissa: p.posa(w0, 0, 1)
    p.davanti(w0)
    time.sleep(0.3)
    prima = set(p.finestre())
    p.tasto(ord("C"), ALT)          # «Confronta con…»: «Vai a» con lo scopo del confronto
    time.sleep(1.0)
    p.scrivi(os.path.join(base, "b"))
    time.sleep(0.8)
    p.tasto(VK_RETURN)
    for _ in range(40):
        time.sleep(0.25)
        nuove = [h for h in p.finestre() if h not in prima]
        if nuove: break
    else:
        raise Ferma("la finestra del confronto non compare")
    w = nuove[0]
    if not fissa: p.posa(w, 0, 1)
    p.davanti(w)
    time.sleep(1.5)
    p.tasto(VK_F6)                  # il riquadro destro attivo, come le prove lo contano (la finestra nasce col sinistro)
    time.sleep(0.5)
    if fissa:
        ferma_se_altre_coordinate(w, NOME)
    return w


def copiati(p):
    """Che cosa è selezionato nel riquadro attivo: i nomi che Ctrl+C mette negli appunti finti, [] se non copia niente."""
    from finti import registro_voci
    prima = len(registro_voci(REGISTRO, "appunti"))
    p.tasto(ord("C"), CTRL)
    time.sleep(0.6)
    nuove = registro_voci(REGISTRO, "appunti")[prima:]
    return nuove[-1].split(" | ") if nuove else []


def solo_finti(p, base):
    """Prima di un tasto che cambia il disco (Canc, F2, Ctrl+V, Copia →): la selezione del riquadro attivo deve stare
    nelle cartelle finte di base, altrimenti la prova si ferma. Un clic finito altrove (la barra laterale, un'altra
    finestra) lo manderebbe su file veri. Dà i nomi selezionati, come copiati."""
    file = os.environ["ZF_FINTI_INCOLLA"]
    prima = open(file, "rb").read() if os.path.exists(file) else None
    s = copiati(p)
    if not s:
        raise Ferma("niente di selezionato: non si sa dove andrebbe il tasto")
    with open(file, encoding="utf-8-sig") as f:
        primo = f.read().strip()
    if prima is not None:   # ciò che Ctrl+V incollerà resta quello copiato prima
        with open(file, "wb") as f:
            f.write(prima)
    if not os.path.normcase(primo).startswith(os.path.normcase(base) + os.sep):
        raise Ferma("la selezione non è nelle cartelle di prova: %r, %r" % (s, primo))
    return s


def casi(p, w):
    """I casi di una prova che controlla da sé: ok() li stampa, e quello che non torna salva la foto."""
    from finti import Esiti
    return Esiti(lambda _, n: print("       foto:", p.png(w, PNG + "-fallito-%s-%d.png" % (NOME, n))))


def prova_stato(p, args):
    base = cartelle()
    w = due_riquadri(p, base)
    p.png(w, PNG + "-stato.png")
    ok = esito("foto con il confronto acceso (da guardare: " + PNG + "-stato.png)", True)
    scrivi(os.path.join(base, "b", "arrivato-ora.txt"), b"x", 5, time.time())
    time.sleep(3)                   # l'osservatore rilegge b: lo stato si rifà
    p.png(w, PNG + "-stato-dopo.png")
    return ok


def prova_allineate(p, args):
    """Le righe unite (prompt 146b): con il confronto acceso i due riquadri vanno in Dettagli e restano lì
    (Ctrl+Maiusc+3, Elenco, dà solo un avviso); ordine per Dimensione, cambio del riquadro attivo, filtro
    sul nome. Le foto sono da guardare"""
    base = cartelle()
    w = due_riquadri(p, base)
    time.sleep(1.5)
    p.png(w, PNG + "-allineate-acceso.png")      # tutti e due in Dettagli
    p.tasto(ord("3"), CTRL, SHIFT)               # con il confronto: solo l'avviso
    time.sleep(0.6)
    p.png(w, PNG + "-allineate-avviso.png")
    p.clicca(880, 85)                            # il titolo Dimensione del riquadro destro (attivo)
    time.sleep(0.8)
    p.png(w, PNG + "-allineate-dimensione.png")
    p.clicca(SINISTRA, 600)                      # il riquadro sinistro diventa quello attivo: le righe non si spostano
    time.sleep(0.8)
    p.png(w, PNG + "-allineate-sinistro.png")
    p.clicca(SINISTRA, 659)                      # il campo del filtro in fondo (del sinistro, attivo): i nomi con "solo"
    p.scrivi("solo")
    time.sleep(0.8)
    p.png(w, PNG + "-allineate-filtro.png")
    p.tasto(VK_ESC)                              # Esc svuota il filtro
    time.sleep(0.6)
    return True


def prova_misura(p, args):
    """Due cartelle da 100.000 voci (confronto-100k\\a e \\b: le crea lo script dello scratchpad del prompt
    145, ~110.000 in b): Alt+C e il pannello F12 con la riga «confronto» (thread, copia, voci). Foto da
    guardare; il tempo del thread si legge in F12, non qui"""
    base = os.path.join(TEMP, "confronto-100k")
    if not os.path.isdir(os.path.join(base, "a")) or not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(4)                   # le due letture di 100.000 voci
    time.sleep(2.5)
    p.tasto(VK_F12)
    time.sleep(1.0)
    p.png(w, PNG + "-misura.png")
    return True


def prova_misura_vista(p, args):
    """Il costo della vista allineata (prompt 146b) con 100.000 voci per lato: dopo Alt+C, F12 e una foto per
    ogni cambio (la riga «vista allineata» di F12 dà ms e righe dell'ultima ricostruzione): il titolo Nome
    del riquadro destro (si inverte), il titolo Dimensione, il cambio di riquadro attivo (clic a sinistra),
    il filtro sul nome. Le foto sono da guardare; il registro non deve avere «vista allineata lenta»"""
    base = os.path.join(TEMP, "confronto-100k")
    if not os.path.isdir(os.path.join(base, "a")) or not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(4)
    time.sleep(3)
    p.tasto(VK_F12)
    time.sleep(1.0)
    p.png(w, PNG + "-vista-0-acceso.png")
    p.clicca(DESTRA, 85)                         # Nome del riquadro destro: si inverte
    time.sleep(1.5)
    p.png(w, PNG + "-vista-1-nome.png")
    p.clicca(880, 85)                            # Dimensione
    time.sleep(1.5)
    p.png(w, PNG + "-vista-2-dimensione.png")
    p.clicca(SINISTRA, 400)                      # il riquadro sinistro diventa attivo: le righe non si spostano
    time.sleep(1.5)
    p.png(w, PNG + "-vista-3-cambio.png")
    p.clicca(SINISTRA, 659)                      # il filtro del sinistro (attivo)
    p.scrivi("9999")
    time.sleep(1.5)
    p.png(w, PNG + "-vista-4-filtro.png")
    return True


def prova_misura_scorri(p, args):
    """Lo scorrimento comune con 100.000 voci per lato e le righe vuote (prompt 146c): dopo Alt+C e F12, la rotellina
    nel riquadro destro (attivo) e nel sinistro, Pag↓ ripetuto, Fine e Home. In F12 si legge il frame (mediana,
    90%, 99%) di quello scorrimento; il registro a fine prova dà i percentili. Foto da guardare"""
    base = os.path.join(TEMP, "confronto-100k")
    if not os.path.isdir(os.path.join(base, "a")) or not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(4)
    time.sleep(3)
    p.tasto(VK_F12)
    time.sleep(1.0)
    for i in range(10):
        rotella_in(p, w, 0.75, 0.5, -10)         # destro, attivo
    for i in range(10):
        rotella_in(p, w, 0.25, 0.5, -10)         # sinistro, non attivo
    p.png(w, PNG + "-scorri-1-rotella.png")
    for i in range(30):
        p.tasto(VK_PGDN)
    time.sleep(0.8)
    p.png(w, PNG + "-scorri-2-pagina.png")
    p.tasto(VK_END)
    time.sleep(1.0)
    p.png(w, PNG + "-scorri-3-fine.png")
    p.tasto(VK_HOME)
    time.sleep(1.0)
    p.png(w, PNG + "-scorri-4-inizio.png")
    return True


def cartelle_lunghe(n=120):
    """base\\a e base\\b con n nomi f000…: i multipli di 3 solo in a, quelli di 3k+1 solo in b, gli altri in tutte
    e due (uguali): righe vuote alternate nei due riquadri, abbastanza da far scorrere. Una sottocartella vuota in
    tutte e due. Dà base"""
    base = os.path.join(TEMP, "confronto-lunghe")
    t = time.time() - 86400 * 3
    for lato in ("a", "b"):
        d = os.path.join(base, lato)
        if os.path.isdir(d): shutil.rmtree(d)
        os.makedirs(os.path.join(d, "sotto"))
    for i in range(n):
        nome = "f%03d.txt" % i
        if i % 3 != 1: scrivi(os.path.join(base, "a", nome), b"x", 100 + i, t)
        if i % 3 != 0: scrivi(os.path.join(base, "b", nome), b"x", 100 + i, t)
    return base


def rotella_in(p, w, fx, fy, scatti):
    """Una rotellina (WM_MOUSEWHEEL, senza mouse vero) sul punto della finestra a frazione fx, fy della sua area
    interna: nel riquadro sinistro fx 0.25, nel destro 0.75"""
    p.rotella(w, scatti, fx, fy)
    time.sleep(0.8)


def prova_vuote(p, args):
    """Righe vuote «manca» e scorrimento comune (prompt 146c): due cartelle con nomi alternati, Alt+C, foto; la
    rotellina nel riquadro destro (attivo) e poi nel sinistro (non attivo), Pag↓, Fine, Home. Le foto sono da
    guardare: i due riquadri stanno sempre alla stessa riga"""
    base = cartelle_lunghe()
    w = due_riquadri(p, base)
    time.sleep(1.5)
    p.png(w, PNG + "-vuote-0.png")
    rotella_in(p, w, 0.75, 0.5, -5)              # destro, attivo: giù di 5 scatti
    p.png(w, PNG + "-vuote-1-rotella-destro.png")
    rotella_in(p, w, 0.25, 0.5, -5)              # sinistro, non attivo: scorre anche lui (e l'altro con lui)
    p.png(w, PNG + "-vuote-2-rotella-sinistro.png")
    p.tasto(VK_PGDN)
    time.sleep(0.8)
    p.png(w, PNG + "-vuote-3-pagina.png")
    p.tasto(VK_END)
    time.sleep(0.8)
    p.png(w, PNG + "-vuote-4-fine.png")
    p.tasto(VK_HOME)
    time.sleep(0.8)
    p.png(w, PNG + "-vuote-5-inizio.png")
    return True


def raggruppa(p, x, colonna_y):
    """Tasto destro sull'intestazione in x, «Raggruppa per…», la colonna alla y del suo menu"""
    p.destro(x, 85)
    p.clicca(x + 70, 268)           # «Raggruppa per…» (misurato con il tasto destro in x 700)
    p.clicca(x + 52, colonna_y)
    time.sleep(1.0)


Y_PER_STATO = 233   # «Stato» nel menu dei gruppi
Y_PER_TIPO = 129    # «Tipo»


def cartelle_cursore():
    """base\\a e base\\b per il cursore: per Tipo, «z.aaa» (solo in b) sta tra «x.aaa» (stesso gruppo) e «y.bbb»
    (il gruppo dopo), a pari distanza. Dà base"""
    base = os.path.join(TEMP, "confronto-cursore")
    if os.path.isdir(base): shutil.rmtree(base)
    t = time.time() - 86400 * 3
    for lato in ("a", "b"):
        os.makedirs(os.path.join(base, lato, "sotto"))
        for nome in ("m.aaa", "x.aaa", "y.bbb"):
            scrivi(os.path.join(base, lato, nome), b"x", 100, t)
    scrivi(os.path.join(base, "b", "z.aaa"), b"x", 100, t)
    return base


def prova_cursore(p, args):
    """Il cursore che passa all'altro riquadro e l'ancora (DESIGN §7, «Cursore passando all'altro riquadro»; prompt 153).
    Gruppi per Tipo, cursore del destro su z.aaa: con F6 a sinistra (dove la sua riga è vuota) va a x.aaa, del suo
    gruppo, e non a y.bbb, pari distanza ma del gruppo dopo; con F6 l'ancora va con lui (Maiusc+↓ prende x.aaa e y.bbb).
    Col mouse l'ancora resta: il primo Maiusc+clic in un riquadro non attivo lo attiva soltanto, il secondo estende
    dall'ultima voce cliccata lì (m.aaa). Coordinate: COORDINATE"""
    base = cartelle_cursore()
    w = due_riquadri(p, base)
    time.sleep(1.5)
    raggruppa(p, 700, Y_PER_TIPO)               # destro (attivo): i gruppi sono della coppia, anche il sinistro li ha
    p.png(w, PNG + "-cursore-0-gruppi.png")
    esiti = casi(p, w)
    M, X, Z_, Y = riga_cursore(1), riga_cursore(2), riga_cursore(3), riga_cursore(4)
    p.tasto(VK_F6)                              # a sinistra
    time.sleep(0.8)
    p.clicca(SINISTRA, M)
    esiti.ok("cursore: clic su m.aaa a sinistra (si parte da lì)", copiati(p) == ["m.aaa"])
    p.tasto(VK_F6)                              # a destra
    time.sleep(0.8)
    p.clicca(DESTRA, Z_)
    esiti.ok("cursore: clic su z.aaa a destra", copiati(p) == ["z.aaa"])
    p.png(w, PNG + "-cursore-1-destro.png")
    p.tasto(VK_F6)                              # a sinistra, il cursore segue
    time.sleep(0.8)
    p.png(w, PNG + "-cursore-2-sinistro.png")
    p.tasto(VK_DOWN, SHIFT)
    time.sleep(0.6)
    p.png(w, PNG + "-cursore-3-maiusc-giu.png")
    scelti = copiati(p)
    esiti.ok("cursore: F6 dalla riga senza voce va a quella del suo gruppo, e l'ancora con lui (%s)",
             scelti == ["x.aaa", "y.bbb"], scelti)
    p.clicca(SINISTRA, M)                       # l'ancora del sinistro è m.aaa
    p.tasto(VK_F6)                              # a destra
    time.sleep(0.8)
    p.clicca(DESTRA, Y)
    p.clicca(SINISTRA, Y, (SHIFT,))             # il sinistro non è attivo: lo attiva e basta
    scelti = copiati(p)
    esiti.ok("cursore: il primo Maiusc+clic in un riquadro non attivo non cambia la selezione (%s)", scelti == ["m.aaa"], scelti)
    p.clicca(SINISTRA, Y, (SHIFT,))
    time.sleep(0.3)
    p.png(w, PNG + "-cursore-4-maiusc-clic.png")
    scelti = copiati(p)
    esiti.ok("cursore: il secondo estende da dove si era cliccato lì (%s)", scelti == ["m.aaa", "x.aaa", "y.bbb"], scelti)
    return all(esiti.visti)


def riga_cursore(i):
    """La y delle voci di cartelle_cursore() raggruppate per Tipo (misurata sulla foto: le intestazioni dei gruppi e lo
    stacco prima di ognuna spostano le righe); i = 1 m, 2 x, 3 z, 4 y"""
    return {1: 197, 2: 223, 3: 249, 4: 309}[i]


def prova_rilettura(p, args):
    """Lo sfarfallio alla rilettura (prompt 153, punto 4): con il confronto acceso un file nuovo (e poi tolto) in b fa
    rileggere la cartella; fra la lista nuova e l'esito del confronto un riquadro è nella vista normale (senza righe
    vuote) e l'altro in quella allineata? Un fotogramma solo, che la foto non prende: lo dice il registro della build
    di prova («confronto: fotogramma senza righe», cmpFrameCheck), ed è l'esito della prova (True se nessuna riga
    nuova dopo l'avvio del confronto). Con «100k» le cartelle sono confronto-100k\\a e \\b, dove il fotogramma c'era
    a ogni rilettura. In più si fotografa la finestra di continuo (circa ogni 30 ms) per 2 s dopo ogni modifica e si
    salvano in PNG-rilettura-N-K.png i fotogrammi diversi da quello di prima e da quello di dopo: sono da guardare,
    non decidono (lo stato «in calcolo» di una cartella ne dà uno anche senza sfarfallio)"""
    grande = "100k" in args   # confronto-100k\\a e \\b: la rilettura dura abbastanza perché una finestra intermedia si veda
    base = os.path.join(TEMP, "confronto-100k") if grande else cartelle()
    if grande and not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(6.0 if grande else 2.0)
    r = Z["W"].RECT(); Z["u"].GetClientRect(w, Z["ctypes"].byref(r))
    larg, alt = r.right, r.bottom
    tot = 0
    segno = "fotogramma senza righe"
    prima_log = sum(segno in r for r in p.righe_registro())   # quelli dell'avvio del confronto non contano
    for giro in range(4 if grande else 6):
        nome = os.path.join(base, "b", "rilettura-%d.txt" % giro)
        prima = p.cattura(w)
        t0 = time.time()
        if giro % 2 == 0: scrivi(nome, b"x", 5, time.time())
        else: os.remove(os.path.join(base, "b", "rilettura-%d.txt" % (giro - 1)))
        visti = []
        while time.time() - t0 < 2.0:
            c = p.cattura(w)
            if not visti or c != visti[-1][1]: visti.append((time.time() - t0, c))
        dopo = visti[-1][1]
        # I fotogrammi tra il primo cambiamento e l'ultimo: quelli che non sono né prima né dopo
        mezzo = [(t, c) for t, c in visti if c != prima and c != dopo]
        print("giro %d: %d fotogrammi diversi, %d intermedi" % (giro, len(visti), len(mezzo)))
        for k, (t, c) in enumerate(mezzo):
            png_grezzo(PNG + "-rilettura-%d-%d.png" % (giro, k), larg, alt, c)
            print("   intermedio a %.0f ms" % (t * 1000))
        tot += len(mezzo)
        time.sleep(0.5)
    print("foto intermedie in tutto (da guardare):", tot)
    time.sleep(1.0)   # il registro lo scrive un thread
    senza = sum(segno in r for r in p.righe_registro()) - prima_log
    print("fotogrammi senza righe unite dopo l'avvio del confronto (registro): %d" % senza)
    return senza == 0


def prova_gesti(p, args):
    """I gesti accanto alle righe vuote (prompt 146c), con le cartelle di cartelle_lunghe: l'ordine è uno per i due
    lati (riga 0 «sotto», riga i + 1 il file f00i), e il riquadro che non ha la voce ha la riga vuota. Il registro
    finto dice che cosa è selezionato, il disco che cosa è cambiato. Il trascinamento di un file sull'altro riquadro
    vuole il mouse vero (OLE): qui solo che cosa farebbe il rilascio (p.sonda); il gesto vero è in
    prove\\da-verificare.md. Coordinate: COORDINATE"""
    base = cartelle_lunghe()
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    t = time.time() - 86400 * 3
    scrivi(os.path.join(a, "sotto", "dentro-a.txt"), b"x", 5, t)
    scrivi(os.path.join(b, "sotto", "dentro-b.txt"), b"x", 5, t)
    os.environ["ZF_PROVA_RILASCIO"] = os.path.join(a, "f000.txt")
    w = due_riquadri(p, base)
    time.sleep(1.5)
    esiti = casi(p, w)
    esiste = lambda lato, nome: os.path.exists(os.path.join(base, lato, nome))
    # 1. destro (attivo): f002
    p.clicca(DESTRA, riga(3))
    s = copiati(p)
    esiti.ok("gesti: clic nel destro (%s)", s == ["f002.txt"], s)
    p.png(w, PNG + "-gesti-1-destro.png")
    # 2. Fine: l'ultima voce (f119); due righe sopra, a destra, f117 manca: il clic lì non toglie la selezione
    p.tasto(VK_END)
    time.sleep(0.8)
    p.png(w, PNG + "-gesti-2-fine.png")
    p.clicca(VUOTA, riga(Y_FINE - 2))
    time.sleep(0.8)
    p.png(w, PNG + "-gesti-3-clic-vuota.png")
    s = copiati(p)
    esiti.ok("gesti: il clic su una riga vuota non toglie la selezione (%s)", s == ["f119.txt"], s)
    # 3. il rettangolo parte dalla riga vuota di f117 e sale fino a quella di f113: prende le voci del destro
    p.trascina_in((VUOTA, riga(Y_FINE - 2)), (VUOTA, riga(Y_FINE - 6)))
    p.png(w, PNG + "-gesti-4-rettangolo.png")
    s = copiati(p)
    esiti.ok("gesti: il rettangolo parte da una riga vuota (%s)", s == ["f113.txt", "f115.txt", "f116.txt"], s)
    # 4. il tasto destro su una riga vuota: il menu della cartella, senza toccare la selezione
    prima = p.cattura(w)
    p.destro(VUOTA, riga(Y_FINE - 2))
    p.png(w, PNG + "-gesti-5-destro-vuota.png")
    aperto = p.diversi(prima, p.cattura(w))
    p.tasto(VK_ESC)
    time.sleep(0.6)
    s = copiati(p)
    esiti.ok("gesti: il destro su una riga vuota apre un menu e lascia la selezione (%s)",
             aperto > 5000 and s == ["f113.txt", "f115.txt", "f116.txt"], "%d punti, %s" % (aperto, s))
    # 5. Incolla: f001 (solo in b) copiata dal destro e incollata nel sinistro (F6)
    p.tasto(VK_HOME)
    time.sleep(0.6)
    p.clicca(DESTRA, riga(2))
    s = copiati(p)
    p.tasto(VK_F6)
    time.sleep(0.8)
    p.png(w, PNG + "-gesti-6-f6.png")
    mancava = not esiste("a", "f001.txt")
    solo_finti(p, base)
    p.tasto(ord("V"), CTRL)
    time.sleep(5)                                    # la copia finta aspetta 2,5 s prima di partire
    p.png(w, PNG + "-gesti-7-incolla.png")
    esiti.ok("gesti: Ctrl+V nel riquadro di sinistra copia lì", s == ["f001.txt"] and mancava and esiste("a", "f001.txt"))
    # 6. il rilascio di a\f000.txt: sulla riga vuota di destra va in b, su quella di sinistra (f004) resta in a
    s = (p.sonda(VUOTA, riga(1), 1), p.sonda(VUOTA, riga(1), 1 | 8), p.sonda(300, riga(5), 1))
    esiti.ok("gesti: sopra una riga vuota il rilascio va nella cartella di quel lato (%s)", s == (3, 2, 1),
             "sposta, copia, niente = %s" % (s,))
    # 7. Canc su f001 a sinistra: nel Cestino (vero, il file è finto), e Ctrl+Z lo rimette
    p.clicca(SINISTRA, riga(2))
    s = solo_finti(p, base)
    # Le righe in vista delle due liste prima di Canc, con f001 selezionata: dopo Ctrl+Z devono essere le stesse
    # (il file torna alla sua riga, selezionato, e le liste non scorrono)
    righe = lambda: p.cattura(w)[AREA[0] * 4 * (riga(0) - 13):AREA[0] * 4 * (riga(19) + 13)]
    prima = righe()
    p.tasto(VK_DEL)
    time.sleep(2.5)
    p.png(w, PNG + "-gesti-9-canc.png")
    via = not esiste("a", "f001.txt") and esiste("b", "f001.txt")
    p.tasto(ord("Z"), CTRL)
    time.sleep(2.5)
    p.png(w, PNG + "-gesti-10-annulla.png")
    esiti.ok("gesti: Canc accanto a una riga vuota, e Ctrl+Z", s == ["f001.txt"] and via and esiste("a", "f001.txt"))
    punti = p.diversi(prima, righe())
    s = copiati(p)
    esiti.ok("gesti: dopo Ctrl+Z le liste restano dov'erano, con la voce tornata selezionata (%s)",
             punti == 0 and s == ["f001.txt"], "%d punti diversi, %s" % (punti, s))
    # 8. F2 su f002 a sinistra: rinominata, e Ctrl+Z
    p.tasto(VK_HOME)
    time.sleep(0.8)
    p.clicca(SINISTRA, riga(3))
    s = solo_finti(p, base)
    p.tasto(VK_F2)
    time.sleep(0.5)
    p.scrivi("q")
    p.tasto(VK_RETURN)
    time.sleep(2.5)
    p.png(w, PNG + "-gesti-11-rinomina.png")
    fatta = esiste("a", "q.txt") and not esiste("a", "f002.txt")
    p.tasto(ord("Z"), CTRL)
    time.sleep(2.5)
    dopo = (esiste("a", "f002.txt"), esiste("a", "q.txt"))
    esiti.ok("gesti: F2 nel confronto, e Ctrl+Z (%s)", s == ["f002.txt"] and fatta and dopo == (True, False),
             "scelto %s, rinominato %s, dopo Ctrl+Z f002/q: %s" % (s, fatta, dopo))
    # 9. scrivere "f09" filtra: le righe vuote seguono il filtro, e Ctrl+A prende le voci del lato
    p.scrivi("f09")
    time.sleep(1.2)
    p.png(w, PNG + "-gesti-12-ricerca.png")
    p.tasto(ord("A"), CTRL)
    time.sleep(0.5)
    s = copiati(p)
    esiti.ok("gesti: il filtro nel confronto (%s)",
             s == ["f%03d.txt" % i for i in (90, 92, 93, 95, 96, 98, 99)], s)
    p.tasto(VK_ESC)
    time.sleep(0.6)
    p.tasto(VK_ESC)
    # 10. Invio su sotto (riga 0): i due riquadri entrano nella cartella
    p.tasto(VK_HOME)
    time.sleep(0.5)
    p.tasto(VK_RETURN)
    time.sleep(2.0)
    p.png(w, PNG + "-gesti-13-invio.png")
    p.tasto(ord("A"), CTRL)
    time.sleep(0.5)
    sx = copiati(p)
    p.tasto(VK_F6)
    time.sleep(0.8)
    p.tasto(ord("A"), CTRL)
    time.sleep(0.5)
    dx = copiati(p)
    esiti.ok("gesti: Invio su una cartella entra nei due lati (%s)",
             sx == ["dentro-a.txt"] and dx == ["dentro-b.txt"], "%s / %s" % (sx, dx))
    return all(esiti.visti)


Y_FINE = 20   # dopo Fine, la riga di f119 (l'ultima): f117, due sopra, manca a destra


def prova_gruppi(p, args):
    """Gruppi per Stato con le righe vuote (prompt 146c): rotellina, Pag↓, Fine e Home nei gruppi. Le foto sono da
    guardare. Coordinate: COORDINATE"""
    base = cartelle_lunghe()
    w = due_riquadri(p, base)
    time.sleep(1.5)
    raggruppa(p, 700, Y_PER_STATO)
    time.sleep(1.0)
    p.png(w, PNG + "-gruppi-0-per-stato.png")
    rotella_in(p, w, 0.75, 0.5, -5)
    p.png(w, PNG + "-gruppi-1-rotella.png")
    p.tasto(VK_PGDN)
    time.sleep(0.8)
    p.png(w, PNG + "-gruppi-2-pagina.png")
    p.tasto(VK_END)
    time.sleep(0.8)
    p.png(w, PNG + "-gruppi-3-fine.png")
    p.tasto(VK_HOME)
    time.sleep(0.8)
    p.png(w, PNG + "-gruppi-4-inizio.png")
    return True


def cartelle_contenuto():
    """base\\a e base\\b per il confronto per contenuto e le cartelle con differenze (prompt 148). Dà base.
    Stato atteso per dimensione o data / per contenuto:
      uguale.bin       uguale / uguale          copia-data.bin    diverso / uguale (data +10 min, stessi byte)
      contenuto.bin    uguale / diverso (stessa dimensione e data, un byte cambiato)
      dimensione.bin   diverso / diverso        solo-in-a.txt, solo-in-b.txt   solo qui
      sotto-uguale     uguale / uguale          sotto-data        con differenze / uguale
      sotto-diversa    uguale / con differenze  sotto-manca       con differenze / con differenze"""
    base = os.path.join(TEMP, "confronto-contenuto-dati")
    for lato in ("a", "b"):
        d = os.path.join(base, lato)
        if os.path.isdir(d): shutil.rmtree(d)
    t = time.time() - 86400 * 3
    def due(rel, ba, bb, ta=t, tb=t):
        scrivi(os.path.join(base, "a", rel), ba, 5000, ta)
        scrivi(os.path.join(base, "b", rel), bb, 5000, tb)
    due("uguale.bin", b"x", b"x")
    due("copia-data.bin", b"x", b"x", t, t + 600)
    due("contenuto.bin", b"x", b"y")
    scrivi(os.path.join(base, "a", "dimensione.bin"), b"x", 5000, t)
    scrivi(os.path.join(base, "b", "dimensione.bin"), b"x", 5001, t)
    scrivi(os.path.join(base, "a", "solo-in-a.txt"), b"x", 10, t)
    scrivi(os.path.join(base, "b", "solo-in-b.txt"), b"x", 10, t)
    due(os.path.join("sotto-uguale", "1.bin"), b"x", b"x")
    due(os.path.join("sotto-uguale", "2.bin"), b"z", b"z")
    due(os.path.join("sotto-data", "1.bin"), b"x", b"x", t, t + 600)
    due(os.path.join("sotto-diversa", "1.bin"), b"x", b"x")
    due(os.path.join("sotto-diversa", "2.bin"), b"x", b"y")
    due(os.path.join("sotto-manca", "1.bin"), b"x", b"x")
    scrivi(os.path.join(base, "a", "sotto-manca", "2.bin"), b"x", 7, t)
    return base


def prova_contenuto(p, args, per_contenuto=True, rete=False):
    """Il confronto per contenuto (impostazione confronto_contenuto=1) o per dimensione e data (predefinito) con le
    cartelle con differenze. Foto subito (le righe «in calcolo» se si fa in tempo) e dopo 3 s con i risultati; con F12
    aperto anche la riga «contenuto e cartelle». Da guardare: gli stati attesi sono in cartelle_contenuto"""
    base = cartelle_contenuto()
    Z["imposta_dati"]("confronto_contenuto=" + ("1" if per_contenuto else "0"))
    # rete: le stesse cartelle da \\localhost\C$ (SMB sul PC): per [z]f sono di rete (slowPath), come una condivisione vera
    w = due_riquadri(p, ("\\\\localhost\\" + base[0] + "$" + base[2:]) if rete else base)
    tag = ("-rete" if rete else "") + ("-contenuto" if per_contenuto else "-differenze")
    time.sleep(0.15)
    p.png(w, PNG + tag + "-subito.png")
    time.sleep(3)
    p.png(w, PNG + tag + ".png")
    p.tasto(VK_F12)                 # i tempi, con la riga «contenuto e cartelle»
    time.sleep(0.8)
    p.png(w, PNG + tag + "-f12.png")
    p.tasto(VK_F12)
    # Un file cambia sul disco: lo stato si rifà (la memoria degli esiti risparmia gli altri)
    scrivi(os.path.join(base, "b", "contenuto.bin"), b"x", 5000, time.time() - 86400 * 3)
    time.sleep(4)
    p.png(w, PNG + tag + "-dopo.png")
    return esito("foto " + tag + " (da guardare: " + PNG + tag + ".png)", True)


def prova_differenze(p, args):
    return prova_contenuto(p, args, False)


def prova_rete_contenuto(p, args):
    """Come «contenuto», ma da una condivisione (rete): la visita dentro le cartelle parte solo per contenuto"""
    return prova_contenuto(p, args, True, True)


def prova_rete_differenze(p, args):
    """Come «differenze», ma da una condivisione (rete): senza «per contenuto» le cartelle comuni dicono «non verificata»
    subito, senza visitarle (guardia delle unità lente, DESIGN §10)"""
    return prova_contenuto(p, args, False, True)


def prova_contenuto_grande(p, args):
    """10.000 file da 4 KB per lato, in 20 sottocartelle, con le date diverse e due soli contenuti diversi: per contenuto
    le 20 cartelle sono «in calcolo» e poi, a lotti, «uguale» o «con differenze»; F12 dà la riga «contenuto e cartelle»."""
    base = os.path.join(TEMP, "confronto-grande-dati")
    n = int(args[0]) if args else 10000
    if not (os.path.isdir(os.path.join(base, "a")) and len(os.listdir(os.path.join(base, "a"))) == 20):
        for lato in ("a", "b"):
            d = os.path.join(base, lato)
            if os.path.isdir(d): shutil.rmtree(d)
        t = time.time() - 86400 * 3
        for i in range(n):
            sub = "d%02d" % (i % 20)
            for lato, dt in (("a", 0), ("b", 600)):
                scrivi(os.path.join(base, lato, sub, "f%d.dat" % i), bytes([i % 251]) * 4096, 1, t + dt)
        for lato, byte in (("a", b"x"), ("b", b"y")):   # due diversi, stessa dimensione
            for i in (7, n - 3):
                scrivi(os.path.join(base, lato, "d%02d" % (i % 20), "f%d.dat" % i), byte, 4096, t)
    Z["imposta_dati"]("confronto_contenuto=1")
    w = due_riquadri(p, base)
    time.sleep(1.0)
    p.png(w, PNG + "-grande-1s.png")
    time.sleep(6)
    p.png(w, PNG + "-grande.png")
    p.tasto(VK_F12)
    time.sleep(0.8)
    p.png(w, PNG + "-grande-f12.png")
    p.tasto(VK_F12)
    return esito("foto con 10.000 file (da guardare: " + PNG + "-grande.png)", True)


def prova_copia_differenze(p, args):
    """Copia → (Ctrl+Alt+→) con il confronto per contenuto acceso, a risultati pronti: una cartella «con differenze»
    (sotto-manca) non parte e l'avviso lo dice; con anche un file diverso, parte quello e l'avviso dice che la cartella
    è saltata (prompt 148). Il registro finto dà l'avviso, il disco che cosa è arrivato; le foto sono subito dopo il
    tasto. Coordinate: COORDINATE"""
    from finti import registro_voci
    base = cartelle_contenuto()
    Z["imposta_dati"]("confronto_contenuto=1")
    w = due_riquadri(p, base)
    time.sleep(2.5)
    esiti = casi(p, w)
    avvisi = lambda: registro_voci(REGISTRO, "avviso")
    in_b = lambda *nome: os.path.join(base, "b", *nome)
    leggi = lambda f: open(f, "rb").read()
    p.tasto(VK_F6)                           # a sinistra
    time.sleep(0.8)
    p.clicca(SINISTRA, riga(2))              # sotto-manca (con differenze)
    s = solo_finti(p, base)
    esiti.ok("copia-differenze: la cartella scelta (%s)", s == ["sotto-manca"], s)
    prima = len(avvisi())
    p.tasto(VK_RIGHT, CTRL, ALT)             # Ctrl+Alt+→
    p.png(w, PNG + "-copia-cartella.png")
    time.sleep(2.0)
    s = avvisi()[prima:]
    esiti.ok("copia-differenze: la sola cartella comune non parte, e l'avviso lo dice (%s)",
             s == ["Niente da copiare: cartelle comuni o righe non verificate"] and not os.path.exists(in_b("sotto-manca", "2.bin"))
             and leggi(in_b("contenuto.bin")) == b"y" * 5000, s)
    p.clicca(SINISTRA, riga(4), (CTRL,))     # più contenuto.bin (diverso per contenuto)
    s = solo_finti(p, base)
    esiti.ok("copia-differenze: cartella e file scelti (%s)", s == ["sotto-manca", "contenuto.bin"], s)
    prima = len(avvisi())
    p.tasto(VK_RIGHT, CTRL, ALT)
    time.sleep(3.0)
    p.png(w, PNG + "-copia-mista.png")
    s = avvisi()[prima:]
    esiti.ok("copia-differenze: il file parte, la cartella è saltata (%s)",
             len(s) == 1 and s[0].startswith("1 elemento copiato in b (1 sostituito") and s[0].endswith("; 1 saltata")
             and leggi(in_b("contenuto.bin")) == b"x" * 5000 and not os.path.exists(in_b("sotto-manca", "2.bin")), s)
    return all(esiti.visti)


def prova_contenuto_100k(p, args):
    """100.000 file della stessa dimensione per lato (c100k\\a e \\b, date diverse: per contenuto sono tutti «in
    calcolo»), senza sottocartelle: quanto costa sul thread UI preparare i lavori (F12, riga «visita»: preparazione) e
    se l'interfaccia resta viva. Le cartelle le crea `python prove\\confronto-prova.py` no: uno script a parte
    (n file «file-con-nome-lungo-numero-NNNNNN.dat» da 64 byte, date a+0 e b+600 s) in TEMP\\c100k"""
    base = os.path.join(TEMP, "c100k")
    if not os.path.isdir(os.path.join(base, "a")): return esito("mancano le cartelle " + base, False)
    Z["imposta_dati"]("confronto_contenuto=1")
    w = due_riquadri(p, base)
    time.sleep(0.5)
    p.png(w, PNG + "-100k-subito.png")
    for i in range(6):               # l'interfaccia risponde mentre il thread legge: la rotellina scorre la lista
        p.tasto(VK_PGDN)
        time.sleep(0.5)
    p.tasto(VK_F12)
    time.sleep(0.8)
    p.png(w, PNG + "-100k-f12.png")
    p.tasto(VK_F12)
    return esito("foto 100.000 file (da guardare: " + PNG + "-100k-f12.png)", True)


PROVE = {"rilettura": prova_rilettura, "cursore": prova_cursore, "copia-differenze": prova_copia_differenze, "contenuto-100k": prova_contenuto_100k, "rete-contenuto": prova_rete_contenuto, "rete-differenze": prova_rete_differenze, "contenuto-grande": prova_contenuto_grande, "contenuto": prova_contenuto, "differenze": prova_differenze, "scorri": prova_misura_scorri, "vuote": prova_vuote, "gesti": prova_gesti, "gruppi": prova_gruppi, "stato": prova_stato, "allineate": prova_allineate, "misura": prova_misura,
         "misura-vista": prova_misura_vista}


def copia_finta():
    """La copia di finti.py per le prove di FINTE: gli appunti dicono i nomi (e sono il file che Ctrl+V incolla), gli
    avvisi vanno nel registro; il Cestino è quello vero. Dà l'exe"""
    global REGISTRO
    sys.path.insert(0, os.path.join(ROOT, "prove"))
    import finti
    appunti = ("app/z-f/shell.cpp", "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n    return true;\n",
               'static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n'
               '    std::wstring t;\n'
               '    for (const std::wstring& s : paths) t += (t.empty() ? L"" : L" | ") + s.substr(s.find_last_of(L\'\\\\\') + 1);\n'
               '    fintiScrivi(L"appunti", t);\n'
               '    if (wchar_t f[MAX_PATH]; GetEnvironmentVariableW(L"ZF_FINTI_INCOLLA", f, MAX_PATH))\n'
               '        if (FILE* g = _wfsopen(f, L"w, ccs=UTF-8", 0x40)) { fputws(paths[0].c_str(), g); fclose(g); }\n'
               '    return true;\n')
    exe = finti.compila_finti((appunti,) + finti.INCOLLA + finti.AVVISO, senza=("static void recyclePaths(",))
    cartella = os.path.dirname(exe)
    REGISTRO = finti.registro_finto(cartella)
    if os.path.exists(REGISTRO):
        os.remove(REGISTRO)
    os.environ["ZF_FINTI_INCOLLA"] = os.path.join(cartella, "incolla-finto.txt")
    return exe


def main():
    args = sys.argv[1:]
    if not args or args[0] not in PROVE:
        sys.exit("uso: confronto-prova.py %s" % "|".join(PROVE))
    def libero():
        aperti = Z["processi"]("z-f-dev.exe")
        if aperti:
            sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    libero()   # prima della copia finta: rifarla toglierebbe i file di un'altra prova
    exe = copia_finta() if args[0] in FINTE else None
    libero()   # la compilazione dura: intanto può essere partita un'altra prova
    p = ProvaMsg(exe)
    if not os.path.exists(p.exe):
        sys.exit("non c'è %s: prima cmd //c '.\\build.bat z-f dev'" % p.exe)
    Z["prepara_cartella"]()
    Z["salva_dati"]()
    # Ctrl+Z deve annullare solo ciò che fa la prova, mai la cronologia salvata da un lancio di prima
    Z["imposta_dati"]("annulla_dopo_riavvio=0")
    # Partenza pulita: vuoti, non tolti (l'AppData di una sessione di Claude può essere una vista sopra quella vera)
    os.makedirs(Z["DATI"], exist_ok=True)
    for n in ("schede.txt", "profili.txt"):
        with open(os.path.join(Z["DATI"], n), "w", encoding="utf-8", newline="") as t:
            t.write("")
    os.makedirs(os.path.dirname(PNG + "-x"), exist_ok=True)
    global NOME
    NOME = args[0]
    ok = False
    try:
        ok = PROVE[args[0]](p, args[1:])
    except Ferma as e:
        print("fermata:", e)
    finally:
        p.chiudi_tutte()
        Z["rimetti_dati"]()
    reg = p.righe_registro()
    if reg:
        print("registro (%s), righe nuove:" % p.registro)
        for r in reg: print("  " + r)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
