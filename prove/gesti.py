# [z] — i gesti a messaggi e la cattura delle prove, in un posto solo: li usano finestra-prova.py, confronto-prova.py e
# finti.py. Ha DLL sue (ctypes.WinDLL): gli argtypes che uno script mette su ctypes.windll, che è uno per processo, non
# cambiano queste funzioni, né al contrario. Niente tastiera né mouse veri: PostMessage, SendMessage e PrintWindow.
# Ai gesti si può dare un post diverso (finti.Finestra controlla prima di mandare).
# Si importa con la cartella prove\ in sys.path (con `python -I` non c'è da sé).
import contextlib, ctypes, struct, time, zlib
from ctypes import wintypes as W

U = ctypes.WinDLL("user32")
G = ctypes.WinDLL("gdi32")
K = ctypes.WinDLL("kernel32")
U.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
U.SendMessageTimeoutW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM, W.UINT, W.UINT, ctypes.POINTER(ctypes.c_size_t)]
U.SendMessageTimeoutW.restype = ctypes.c_ssize_t  # LRESULT
U.MapVirtualKeyW.argtypes = [W.UINT, W.UINT]
U.MapVirtualKeyW.restype = W.UINT
U.RegisterWindowMessageW.argtypes = [W.LPCWSTR]
U.RegisterWindowMessageW.restype = W.UINT
U.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.POINTER(W.DWORD)]
U.AttachThreadInput.argtypes = [W.DWORD, W.DWORD, W.BOOL]
U.GetKeyboardState.argtypes = [ctypes.c_void_p]
U.SetKeyboardState.argtypes = [ctypes.c_void_p]
U.IsIconic.argtypes = [W.HWND]
U.GetClientRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
U.GetWindowRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
U.GetDC.argtypes = [W.HWND]
U.GetDC.restype = W.HDC
U.ReleaseDC.argtypes = [W.HWND, W.HDC]
U.SetWindowPos.argtypes = [W.HWND, W.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, W.UINT]
U.PrintWindow.argtypes = [W.HWND, W.HDC, W.UINT]
G.CreateCompatibleDC.argtypes = [W.HDC]
G.CreateCompatibleDC.restype = W.HDC
G.CreateCompatibleBitmap.argtypes = [W.HDC, ctypes.c_int, ctypes.c_int]
G.CreateCompatibleBitmap.restype = W.HBITMAP
G.SelectObject.argtypes = [W.HDC, W.HGDIOBJ]
G.GetDIBits.argtypes = [W.HDC, W.HBITMAP, W.UINT, W.UINT, ctypes.c_void_p, ctypes.c_void_p, W.UINT]
G.DeleteObject.argtypes = [W.HGDIOBJ]
G.DeleteDC.argtypes = [W.HDC]

CTRL, SHIFT, ALT = 0x11, 0x10, 0x12
ALTGR = 0xA5  # VK_RMENU: AltGr è Ctrl più l'Alt destro, e arriva come WM_KEYDOWN
MODIFICATORI = (0x10, 0x11, 0x12, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0x5B, 0x5C)  # Maiusc, Ctrl, Alt, i due lati, Win
WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP, WM_LBUTTONDBLCLK = 0x200, 0x201, 0x202, 0x203
WM_RBUTTONDOWN, WM_RBUTTONUP = 0x204, 0x205
WM_KEYDOWN, WM_KEYUP, WM_CHAR, WM_SYSKEYDOWN, WM_SYSKEYUP = 0x100, 0x101, 0x102, 0x104, 0x105
MK_LBUTTON, MK_RBUTTON, MK_SHIFT, MK_CONTROL = 1, 2, 4, 8


def lp(x, y):
    return ((y & 0xFFFF) << 16) | (x & 0xFFFF)


def lp_tasto(vk, esteso=False):
    """Il lParam di WM_KEYDOWN di un tasto (una ripetizione, lo scan code di Windows); WM_KEYUP ha anche 0xC0000000.
    esteso: il tasto della tastiera estesa, dove Windows dà lo scan code di quello del tastierino (Canc)."""
    sc = U.MapVirtualKeyW(vk, 4)  # MAPVK_VK_TO_VSC_EX: 0xE0xx per i tasti estesi
    return 1 | (sc & 0xFF) << 16 | (1 << 24 if esteso or (sc & 0xFF00) in (0xE000, 0xE100) else 0)


def attendi_modificatori_veri(massimo=30.0):
    """Aspetta che sulla tastiera vera non sia premuto Maiusc, Ctrl, Alt o Win: la finestra di prova, anche dietro le
    altre, li leggerebbe insieme a un tasto mandato senza (F2 diventa Maiusc+F2). Falso se dopo `massimo` secondi
    qualcuno lo è ancora."""
    fine = time.monotonic() + massimo
    while any(U.GetAsyncKeyState(m) & 0x8000 for m in MODIFICATORI):
        if time.monotonic() > fine:
            return False
        time.sleep(0.01)
    return True


def post(h, m, wp, lpar):
    U.PostMessageW(h, m, wp, lpar)


def manda(h, m, wp, lpar, ms=3000):
    """SendMessage con un tetto (SMTO_ABORTIFHUNG): (letto, risposta). Senza il tetto un messaggio non letto passerebbe
    per fatto."""
    r = ctypes.c_size_t()
    ok = U.SendMessageTimeoutW(h, m, wp, lpar, 2, ms, ctypes.byref(r))
    return bool(ok), r.value


def clic(h, x, y, mk=0, post=post):
    """mk: MK_SHIFT e MK_CONTROL, i modificatori dal parametro del messaggio e non da GetKeyState."""
    post(h, WM_MOUSEMOVE, mk, lp(x, y))  # di seguito, senza pause: l'hover e l'imbuto compaiono sotto il mouse solo per il tempo di un frame
    post(h, WM_LBUTTONDOWN, MK_LBUTTON | mk, lp(x, y))
    post(h, WM_LBUTTONUP, mk, lp(x, y))


def doppio(h, x, y, post=post):
    """Come Windows: DOWN, UP, DBLCLK, UP."""
    post(h, WM_MOUSEMOVE, 0, lp(x, y))
    for m in (WM_LBUTTONDOWN, WM_LBUTTONUP, WM_LBUTTONDBLCLK, WM_LBUTTONUP):
        post(h, m, 0 if m == WM_LBUTTONUP else MK_LBUTTON, lp(x, y))


def destro(h, x, y, post=post):
    """DOWN e UP: DefWindowProc ne ricava WM_CONTEXTMENU, e un menu aperto altrove si chiude come col mouse vero."""
    post(h, WM_MOUSEMOVE, 0, lp(x, y))
    post(h, WM_RBUTTONDOWN, MK_RBUTTON, lp(x, y))
    post(h, WM_RBUTTONUP, 0, lp(x, y))


def trascina(h, da, a, passi=1, pausa=0.1, post=post):
    """Preme in da, si sposta a passi in a, rilascia: il rettangolo di selezione o una scheda. Un trascinamento di file
    (OLE) vuole il mouse vero."""
    post(h, WM_MOUSEMOVE, 0, lp(*da))
    post(h, WM_LBUTTONDOWN, MK_LBUTTON, lp(*da))
    for n in range(1, passi + 1):
        time.sleep(pausa)
        post(h, WM_MOUSEMOVE, MK_LBUTTON, lp(da[0] + (a[0] - da[0]) * n // passi, da[1] + (a[1] - da[1]) * n // passi))
    time.sleep(pausa)
    post(h, WM_LBUTTONUP, 0, lp(*a))


def testo(h, t, post=post):
    b = t.encode("utf-16-le")  # un WM_CHAR per unità UTF-16, come Windows per un'emoji
    for i in range(0, len(b), 2):
        post(h, WM_CHAR, b[i] | b[i + 1] << 8, 0)


def tasto(h, vk, ripeti=0, post=post):
    """WM_KEYDOWN e WM_KEYUP in coda, con lParam come una tastiera vera; ripeti: le ripetizioni automatiche del tasto
    tenuto (bit 30). Il rilascio ha i bit 30 e 31: con lParam 0 TranslateMessage lo prenderebbe per un tasto ancora
    premuto e ne farebbe un secondo WM_CHAR."""
    base = lp_tasto(vk)
    post(h, WM_KEYDOWN, vk, base)
    for _ in range(ripeti):
        post(h, WM_KEYDOWN, vk, base | 1 << 30)
    post(h, WM_KEYUP, vk, base | 0xC0000000)


def tasto_alt(h, vk, ms=3000):
    """Alt+tasto: WM_SYSKEYDOWN e UP con il bit "Alt premuto" di lParam, mandati (non in coda), così non passano da
    TranslateMessage: con GetKeyState(VK_MENU) falso ne farebbe un WM_CHAR, e la lettera finirebbe nel filtro. Poi un
    WM_NULL in coda: un messaggio mandato non fa tornare il ciclo, e il frame nuovo non si disegnerebbe. Vero se letti
    tutti e due."""
    base = lp_tasto(vk) | 1 << 29
    giu = manda(h, WM_SYSKEYDOWN, vk, base, ms)[0]
    su = manda(h, WM_SYSKEYUP, vk, base | 0xC0000000, ms)[0]
    post(h, 0, 0, 0)
    return giu and su


@contextlib.contextmanager
def premuti(h, mods, ferma):
    """Nel blocco lo stato di tastiera del thread di h ha premuti mods, e di Maiusc, Ctrl, Alt e Win nessun altro (lo
    stato di partenza può avere quelli della tastiera vera, se chi usa il PC ne tiene premuto uno): PostMessage non lo
    cambia. ferma(perché) deve sollevare un'eccezione: se Windows non tiene premuto un tasto di mods, il caso passerebbe
    o fallirebbe a torto. I messaggi in coda vanno fatti leggere prima."""
    tid, me = U.GetWindowThreadProcessId(h, None), K.GetCurrentThreadId()
    if not U.AttachThreadInput(me, tid, True):
        ferma("AttachThreadInput non riuscita")
    prima, stato = (ctypes.c_ubyte * 256)(), (ctypes.c_ubyte * 256)()
    U.GetKeyboardState(prima)
    ctypes.memmove(stato, prima, 256)
    for m in MODIFICATORI:
        stato[m] &= 0x7F
    for m in mods:
        stato[m] = 0x80
        if m == ALT:
            stato[0xA4] = 0x80  # VK_LMENU
        if m == ALTGR:
            stato[CTRL] = stato[ALT] = 0x80
    U.SetKeyboardState(stato)
    try:
        letto = (ctypes.c_ubyte * 256)()
        U.GetKeyboardState(letto)
        persi = [m for m in mods if not letto[m] & 0x80]
        if persi:
            ferma("lo stato della tastiera non tiene premuto il tasto %s: il caso non direbbe niente" % persi)
        yield
    finally:
        U.SetKeyboardState(prima)
        U.AttachThreadInput(me, tid, False)


# --- la cattura -----------------------------------------------------------------------------------
class CatturaVuota(SystemExit):
    """PrintWindow non ha dato niente: finestra ridotta o mai disegnata. Non presa, esce con il messaggio."""


def cattura(h, intera, attesa_ms):
    """I byte BGRA della finestra e la sua misura (w, hh). PW_RENDERFULLCONTENT: la swapchain di Direct3D. Senza
    PW_CLIENTONLY la finestra ha anche i bordi trasparenti di DWM: la x di un punto è quella dell'area interna più
    l'origine che dà `misura` di finestra-prova.py."""
    if U.IsIconic(h):
        print("attenzione: la finestra è ridotta a icona, la cattura può essere vuota")
    time.sleep(attesa_ms / 1000.0)  # il frame dopo l'ultimo messaggio
    r = W.RECT()
    U.GetWindowRect(h, ctypes.byref(r)) if intera else U.GetClientRect(h, ctypes.byref(r))
    w, hh = (r.right - r.left, r.bottom - r.top) if intera else (r.right, r.bottom)
    dc = U.GetDC(None)
    mdc = G.CreateCompatibleDC(dc)
    bmp = G.CreateCompatibleBitmap(dc, w, hh)
    G.SelectObject(mdc, bmp)
    ok = U.PrintWindow(h, mdc, 2 if intera else 1 | 2)
    bi = struct.pack("<IiiHHIIiiII", 40, w, -hh, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * hh * 4)
    G.GetDIBits(mdc, bmp, 0, hh, buf, bi, 0)
    raw = buf.raw
    G.DeleteObject(bmp)
    G.DeleteDC(mdc)
    U.ReleaseDC(None, dc)
    if not ok or not raw.strip(b"\0"):
        raise CatturaVuota("cattura vuota (PrintWindow %s): la finestra è ridotta a icona o non ha ancora disegnato"
                           % ("riuscita" if ok else "fallita"))
    return raw, w, hh


def cattura_ferma(h, passo_ms=40, massimo_ms=450):
    """La cattura dell'area interna di una prova che aspetta un cambiamento, senza l'attesa intera: foto ogni
    passo_ms finché due di fila sono uguali, l'ultima al più tardi dopo massimo_ms. Non per chi controlla che
    niente cambi: un risultato in ritardo dà due foto uguali di prima, e il controllo passerebbe a torto."""
    fine = time.perf_counter() + massimo_ms / 1000.0
    ultima = cattura(h, False, passo_ms)
    while True:
        resta_ms = (fine - time.perf_counter()) * 1000
        if resta_ms <= 0:
            return ultima
        prima, ultima = ultima, cattura(h, False, min(passo_ms, resta_ms))
        if ultima == prima:
            return ultima


def rgb_righe(raw, w, hh):
    """Le righe RGB (bytes) dai byte BGRA di GetDIBits: l'alfa non conta (la usa anche prove/riferimento.py)."""
    righe = []
    for y in range(hh):
        linea = raw[y * w * 4:(y + 1) * w * 4]
        rgb = bytearray(w * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = linea[2::4], linea[1::4], linea[0::4]
        righe.append(bytes(rgb))
    return righe


def pezzo(t, d):
    """Un pezzo di PNG: lunghezza, tipo, dati, CRC."""
    return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)


def png(out, w, hh, raw, livello=6):
    """Il PNG (RGB) dai byte BGRA di GetDIBits, senza librerie; livello: di zlib (1 per chi ne scrive molti)."""
    righe = [b"\0" + r for r in rgb_righe(raw, w, hh)]
    dati = b"\x89PNG\r\n\x1a\n" + pezzo(b"IHDR", struct.pack(">IIBBBBB", w, hh, 8, 2, 0, 0, 0)) \
        + pezzo(b"IDAT", zlib.compress(b"".join(righe), livello)) + pezzo(b"IEND", b"")
    with open(out, "wb") as f:
        f.write(dati)
