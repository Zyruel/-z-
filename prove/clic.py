# [z]f — un clic vero a un tempo preciso dall'arrivo del mouse, nella finestra di prova di un PID.
# Uso:  python -I prove\clic.py <pid> <x> <y> [attesa_ms] [--da <x0> <y0>] [--destro]
#   x y: il punto del clic, in pixel dentro la finestra (dall'angolo in alto a sinistra della parte
#   interna: la x dello screenshot per il suo fattore di scala, meno l'origine, come rotella.py);
#   attesa_ms: quanto dopo l'arrivo del mouse sul punto parte il clic (predefinito 30);
#   --da x0 y0: il punto da cui arriva il mouse (predefinito: dove sta ora), anch'esso nella finestra;
#   --destro: tasto destro invece del sinistro.
# Perché: lo strumento che controlla lo schermo muove il mouse e clicca dopo più dei ~100 ms di una
# dissolvenza (il glifo di un preferito che scivola, DESIGN §7), e i messaggi mandati alla finestra
# con PostMessage non bastano: WM_MOUSEMOVE fa partire TrackMouseEvent, che dà subito WM_MOUSELEAVE
# se il mouse vero è altrove, e il codice che legge GetCursorPos/GetKeyState non vede il clic. Qui
# mouse e clic sono veri (SendInput), quindi la finestra deve essere davanti: se non lo è, lo
# script non fa niente (prima un clic dello strumento sulla barra del titolo).
import ctypes, sys, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
args = sys.argv[1:]
destro = "--destro" in args
if destro: args.remove("--destro")
da = None
if "--da" in args:
    i = args.index("--da")
    da = (int(args[i + 1]), int(args[i + 2]))
    del args[i:i + 3]
if len(args) < 3:
    sys.exit("uso: clic.py <pid> <x> <y> [attesa_ms] [--da <x0> <y0>] [--destro]")
pid, x, y = int(args[0]), int(args[1]), int(args[2])
attesa = int(args[3]) if len(args) > 3 else 30

u = ctypes.windll.user32
u.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))   # pixel veri, come la finestra di [z]f
trovate = []

@ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
def cerca(h, _):
    p = W.DWORD()
    u.GetWindowThreadProcessId(h, ctypes.byref(p))
    nome = ctypes.create_unicode_buffer(16)
    u.GetClassNameW(h, nome, 16)
    if p.value == pid and nome.value in ("z-f", "z-f-dev"):
        trovate.append(h)
    return True

u.EnumWindows(cerca, 0)
if not trovate:
    sys.exit("nessuna finestra di [z]f con PID %d" % pid)
h = trovate[0]
if u.GetForegroundWindow() != h:
    sys.exit("la finestra del PID %d non è davanti: niente clic (prima un clic sulla barra del titolo)" % pid)

def schermo(px, py):
    pt = W.POINT(px, py)
    u.ClientToScreen(h, ctypes.byref(pt))
    return pt.x, pt.y

class MOUSEINPUT(ctypes.Structure):
    _fields_ = [("dx", W.LONG), ("dy", W.LONG), ("mouseData", W.DWORD), ("dwFlags", W.DWORD),
                ("time", W.DWORD), ("dwExtraInfo", ctypes.c_size_t)]
class INPUT(ctypes.Structure):
    _fields_ = [("type", W.DWORD), ("mi", MOUSEINPUT)]   # MOUSEINPUT (32 byte a 64 bit) è il più grande dell'unione: INPUT ne fa 40

MOVE, ABS, VIRT = 0x0001, 0x8000, 0x4000
LDOWN, LUP, RDOWN, RUP = 0x0002, 0x0004, 0x0008, 0x0010
vx, vy = u.GetSystemMetrics(76), u.GetSystemMetrics(77)    # schermo virtuale: anche col secondo monitor
vw, vh = u.GetSystemMetrics(78), u.GetSystemMetrics(79)

def manda(flags, sx=0, sy=0):
    i = INPUT()
    i.type = 0
    if flags & MOVE:   # coordinate assolute 0..65535 sullo schermo virtuale
        i.mi.dx = int(((sx - vx) * 65535 + vw // 2) // max(1, vw - 1))
        i.mi.dy = int(((sy - vy) * 65535 + vh // 2) // max(1, vh - 1))
        flags |= ABS | VIRT
    i.mi.dwFlags = flags
    if u.SendInput(1, ctypes.byref(i), ctypes.sizeof(INPUT)) != 1:
        sys.exit("SendInput rifiutato (UIPI o desktop bloccato)")

# Davanti non basta: con ZF_DIETRO la finestra resta in fondo, e il clic vero andrebbe in quella che la copre
u.WindowFromPoint.restype = W.HWND
u.WindowFromPoint.argtypes = [W.POINT]
sotto = W.DWORD()
u.GetWindowThreadProcessId(W.HWND(u.WindowFromPoint(W.POINT(*schermo(x, y)))), ctypes.byref(sotto))
if sotto.value != pid:
    sys.exit("nel punto c'è la finestra di un altro processo: niente clic (finestra aperta con ZF_DIETRO? cartella.sh --davanti)")

if da:
    manda(MOVE, *schermo(*da))
    time.sleep(0.15)   # la finestra vede il mouse fermo lì, fuori dal punto del clic
sx, sy = schermo(x, y)
manda(MOVE, sx, sy)
t0 = time.perf_counter()
while (time.perf_counter() - t0) * 1000 < attesa:
    pass   # attesa attiva: time.sleep su Windows arrotonda a ~15 ms
giu, su = (RDOWN, RUP) if destro else (LDOWN, LUP)
manda(giu)
manda(su)
dopo = (time.perf_counter() - t0) * 1000
print("clic %s a %.0f ms dall'arrivo in (%d, %d) della finestra, (%d, %d) dello schermo"
      % ("destro" if destro else "sinistro", dopo, x, y, sx, sy))
