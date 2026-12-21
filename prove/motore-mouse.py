# [z] — mouse e tastiera veri (SendInput) per il programma minimo del motore (build\motore-minimo.exe), prompt 170.
# Uso:  python -I -X utf8 prove\motore-mouse.py <comando> [argomenti]
#   finestre <pid>              le finestre del processo: HWND, classe, rettangolo, visibile, stili estesi
#   davanti                     titolo, classe e PID della finestra in primo piano, secondi di inattività, posizione del mouse
#   attiva <pid>                porta davanti la finestra principale del PID (SetForegroundWindow con il trucco di Alt)
#   mouse <x> <y>               sposta il mouse (pixel dello schermo)
#   clic [sx|dx|doppio]         un clic nel punto dove sta il mouse (doppio: due clic a 60 ms)
#   clicdue <x> <y1> <y2> [ms]  due clic in due punti, a ms l'uno dall'altro (120)
#   tasto <combo> [ms]          ctrl+n, ctrl+shift+p, ctrl+b, esc, ctrl+comma ... (SendInput con i codici di scansione); ms = quanto tenuto
#   altnum <cifre>              Alt tenuto, le cifre dal tastierino, Alt rilasciato (Alt+0200)
#   testo <testo>               caratteri come KEYEVENTF_UNICODE
# Perché: i messaggi (finestra-prova.py) non possono mandare Ctrl, Alt, il tastierino, né il mouse vero (hover, GetCursorPos).
# Si usa solo a PC fermo (prove\libero.ps1) e con una finestra di prova nostra davanti.
import ctypes, sys, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
u = ctypes.windll.user32
k = ctypes.windll.kernel32
u.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
u.GetForegroundWindow.restype = W.HWND
u.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.POINTER(W.DWORD)]

class MI(ctypes.Structure):
    _fields_ = [("dx", W.LONG), ("dy", W.LONG), ("d", W.DWORD), ("f", W.DWORD), ("t", W.DWORD), ("x", ctypes.c_size_t)]
class KI(ctypes.Structure):
    _fields_ = [("vk", W.WORD), ("sc", W.WORD), ("f", W.DWORD), ("t", W.DWORD), ("x", ctypes.c_size_t)]
class HI(ctypes.Structure):
    _fields_ = [("a", W.DWORD), ("b", W.WORD), ("c", W.WORD)]
class IU(ctypes.Union):
    _fields_ = [("mi", MI), ("ki", KI), ("hi", HI)]
class INPUT(ctypes.Structure):
    _fields_ = [("type", W.DWORD), ("u", IU)]

def invia(i):
    n = u.SendInput(1, ctypes.byref(i), ctypes.sizeof(INPUT))
    if n != 1:
        sys.exit("SendInput rifiutato")

def mouse_ev(flags, dx=0, dy=0):
    i = INPUT(0); i.u.mi = MI(dx, dy, 0, flags, 0, 0); invia(i)

VK = {"ctrl": 0x11, "shift": 0x10, "alt": 0x12, "esc": 0x1B, "enter": 0x0D, "comma": 0xBC, "tab": 0x09, "down": 0x28, "up": 0x26,
      "end": 0x23, "home": 0x24, "f10": 0x79, "f12": 0x7B}
for c in "abcdefghijklmnopqrstuvwxyz": VK[c] = ord(c.upper())
for c in "0123456789": VK[c] = ord(c)
EXT = {0x28, 0x26, 0x23, 0x24}

def key_ev(vk, giu, numpad=False):
    sc = u.MapVirtualKeyW(vk, 0)
    f = (0 if giu else 2) | (1 if (vk in EXT) else 0) | 8 * 0
    i = INPUT(1); i.u.ki = KI(vk, sc, f, 0, 0); invia(i)

def combo(s, ms=0):
    parti = [VK[p] for p in s.lower().split("+")]
    for v in parti: key_ev(v, True); time.sleep(0.02)
    if ms: time.sleep(ms / 1000)
    for v in reversed(parti): key_ev(v, False); time.sleep(0.02)

def davanti():
    h = u.GetForegroundWindow()
    t = ctypes.create_unicode_buffer(256); u.GetWindowTextW(h, t, 256)
    c = ctypes.create_unicode_buffer(256); u.GetClassNameW(h, c, 256)
    p = W.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p))
    class L(ctypes.Structure): _fields_ = [("s", W.UINT), ("t", W.DWORD)]
    l = L(); l.s = 8; u.GetLastInputInfo(ctypes.byref(l))
    pt = W.POINT(); u.GetCursorPos(ctypes.byref(pt))
    return h, t.value, c.value, p.value, ((k.GetTickCount() - l.t) & 0xffffffff) / 1000, pt.x, pt.y

def finestre_di(pid):
    out = []
    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(h, _):
        p = W.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid: out.append(h)
        return True
    u.EnumWindows(cb, 0)
    return out

def info(h):
    c = ctypes.create_unicode_buffer(128); u.GetClassNameW(h, c, 128)
    r = W.RECT(); u.GetWindowRect(h, ctypes.byref(r))
    ex = u.GetWindowLongW(h, -20) & 0xffffffff
    return c.value, (r.left, r.top, r.right, r.bottom), bool(u.IsWindowVisible(h)), ex

a = sys.argv[1:]
if not a: sys.exit(__doc__)
cmd = a[0]
if cmd == "finestre":
    for h in finestre_di(int(a[1])):
        c, r, v, ex = info(h)
        print("hwnd 0x%X  %-34s rect %s  %dx%d  visibile %s  ex 0x%08X%s" % (h, c, r, r[2]-r[0], r[3]-r[1], v, ex,
              " NOACTIVATE" if ex & 0x08000000 else ""))
elif cmd == "davanti":
    h, t, c, p, idle, x, y = davanti()
    print("davanti: 0x%X %r classe %s pid %d | inattivo %.1f s | mouse %d %d" % (h, t, c, p, idle, x, y))
elif cmd == "attiva":
    pid = int(a[1])
    for h in finestre_di(pid):
        c, r, v, ex = info(h)
        if v and c.startswith("z-motore") and not (ex & 0x08000000) and (r[2]-r[0]) > 300:
            u.keybd_event(0x12, 0, 0, 0); u.keybd_event(0x12, 0, 2, 0)  # un Alt: Windows lascia cambiare il fuoco
            u.ShowWindow(h, 9); u.SetForegroundWindow(h); time.sleep(0.3)
            print("attivata 0x%X %s" % (h, c)); break
    else: sys.exit("finestra non trovata")
elif cmd == "mouse":
    u.SetCursorPos(int(a[1]), int(a[2]))
elif cmd == "clic":
    m = a[1] if len(a) > 1 else "sx"
    dn, up = (2, 4) if m != "dx" else (8, 16)
    for _ in range(2 if m == "doppio" else 1):
        mouse_ev(dn); time.sleep(0.03); mouse_ev(up); time.sleep(0.06 if m == "doppio" else 0)
elif cmd == "clicdue":  # clicdue x y1 y2 [ms]: due clic sinistri in punti diversi, a ms l'uno dall'altro (predefinito 120)
    x, y1, y2 = int(a[1]), int(a[2]), int(a[3]); ms = int(a[4]) if len(a) > 4 else 120
    u.SetCursorPos(x, y1); time.sleep(0.15); mouse_ev(2); mouse_ev(4)
    time.sleep(ms / 1000); u.SetCursorPos(x, y2); mouse_ev(2); mouse_ev(4)
elif cmd == "tasto":
    combo(a[1], int(a[2]) if len(a) > 2 else 0)
elif cmd == "altnum":
    # tastierino: VK_NUMPAD0..9 = 0x60..0x69; Alt tenuto
    key_ev(0x12, True); time.sleep(0.05)
    for ch in a[1]:
        v = 0x60 + int(ch)
        sc = u.MapVirtualKeyW(v, 0)
        for fl in (0, 2):
            i = INPUT(1); i.u.ki = KI(v, sc, fl, 0, 0); invia(i); time.sleep(0.04)
    key_ev(0x12, False)
elif cmd == "testo":
    for ch in a[1]:
        for fl in (4, 6):
            i = INPUT(1); i.u.ki = KI(0, ord(ch), fl, 0, 0); invia(i)
        time.sleep(0.03)
else:
    sys.exit(__doc__)
