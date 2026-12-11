# [z]t — prove delle azioni sui processi (prompt 073), senza toccare il PC di chi lo usa: la finestra di
# build\z-t-dev.exe si pilota con messaggi (PostMessage) e si cattura con PrintWindow, anche se è dietro
# ad altre finestre. I processi su cui si agisce sono solo quelli di prove\processo-prova.cpp
# (build\processo-prova.exe), avviati da qui: mai quelli di chi usa il PC.
#
# Uso (da Bash, nella cartella del progetto), un comando alla volta; lo stato sta nei processi:
#   python -I -X utf8 prove\zt-prova.py avvia              avvia z-t-dev.exe, e i processi di prova (dorme, ignora, chiude, albero)
#   python -I -X utf8 prove\zt-prova.py filtro <testo>     scrive il filtro (WM_CHAR)
#   python -I -X utf8 prove\zt-prova.py tasto <vk> [alt|ripeti]   un tasto (WM_KEYDOWN; ripeti: tenuto premuto, con le ripetizioni; i modificatori solo per GetKeyState: vedi sotto)
#   python -I -X utf8 prove\zt-prova.py destro <x> <y>     il tasto destro (WM_CONTEXTMENU) nel punto x y dell'area interna
#   python -I -X utf8 prove\zt-prova.py clic <x> <y> [ctrl]   un clic sinistro nel punto
#   python -I -X utf8 prove\zt-prova.py trascina <x0> <y0> <x1> <y1>   preme in (x0, y0), si sposta in (x1, y1), rilascia
#   python -I -X utf8 prove\zt-prova.py muovi <x> <y>     il mouse nel punto, fermo (il tooltip compare dopo mezzo secondo)
#   python -I -X utf8 prove\zt-prova.py msg <msg> <wp> <lp>   un messaggio qualsiasi (tasto destro 0x204 e 0x205, WM_CONTEXTMENU 0x7B con lp 0xFFFFFFFF: Maiusc+F10)
#   python -I -X utf8 prove\zt-prova.py doppio <x> <y>     un doppio clic sinistro nel punto
#   python -I -X utf8 prove\zt-prova.py foto <file.png>    cattura la finestra di prova
#   python -I -X utf8 prove\zt-prova.py vivi               i processi di prova ancora vivi, con PID e nome della finestra
#   python -I -X utf8 prove\zt-prova.py fine               chiude z-t-dev.exe (per PID) e termina i processi di prova
# I tasti con Ctrl, Shift o Alt dipendono da GetKeyState, che PostMessage non cambia: si provano dal menu.
import ctypes, subprocess, sys, time, os, struct, zlib
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
U = ctypes.windll.user32
G = ctypes.windll.gdi32
K = ctypes.windll.kernel32
U.FindWindowW.restype = W.HWND
U.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.POINTER(W.DWORD)]
U.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
K.OpenProcess.restype = W.HANDLE  # senza, l'handle si tronca a 32 bit
K.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
K.CloseHandle.argtypes = [W.HANDLE]
K.TerminateProcess.argtypes = [W.HANDLE, W.UINT]
K.GetExitCodeProcess.argtypes = [W.HANDLE, ctypes.POINTER(W.DWORD)]
K.QueryFullProcessImageNameW.argtypes = [W.HANDLE, W.DWORD, W.LPWSTR, ctypes.POINTER(W.DWORD)]

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZT = os.path.join(ROOT, "build", "z-t-dev.exe")
PP = os.path.join(ROOT, "build", "processo-prova.exe")
STATE = os.path.join(ROOT, "build", "zt-prova-stato.txt")  # i PID che questa prova ha avviato
STOP = os.path.join(ROOT, "build", "processo-prova.fine")   # il file che dice ai processi di prova di finire
ZT_STATE = os.path.join(ROOT, "build", "zt-prova-zt.txt")    # il PID del z-t-dev che questa prova ha avviato
COMANDI = ("avvia", "vivi", "fine", "filtro", "tasto", "trascina", "destro", "clic", "muovi", "doppio", "msg", "foto")

WM_CHAR, WM_KEYDOWN, WM_KEYUP, WM_LBUTTONDOWN, WM_LBUTTONUP, WM_CONTEXTMENU = 0x102, 0x100, 0x101, 0x201, 0x202, 0x7B


def zt_window_any():
    """Una finestra z-t-dev qualsiasi: anche quella di chi usa il PC. Solo per rifiutare l'avvio."""
    return U.FindWindowW("z-t-dev", None)


def pid_of(h):
    p = W.DWORD()
    U.GetWindowThreadProcessId(h, ctypes.byref(p))
    return p.value


def zt_window():
    """La finestra del z-t-dev avviato da questa prova (per PID), mai un'altra."""
    h = zt_window_any()
    if not h or not os.path.exists(ZT_STATE):
        return None
    return h if pid_of(h) == int(open(ZT_STATE, encoding="utf-8").read().strip() or 0) else None


def origin(h):
    """L'angolo dell'area interna rispetto all'angolo della finestra, e la sua misura."""
    r, pt, c = W.RECT(), W.POINT(0, 0), W.RECT()
    U.GetWindowRect(h, ctypes.byref(r))
    U.ClientToScreen(h, ctypes.byref(pt))
    U.GetClientRect(h, ctypes.byref(c))
    return pt.x - r.left, pt.y - r.top, c.right, c.bottom


def foto(h, out):
    r = W.RECT()
    U.GetWindowRect(h, ctypes.byref(r))
    w, hh = r.right - r.left, r.bottom - r.top
    dc = U.GetDC(None)
    mdc = G.CreateCompatibleDC(dc)
    bmp = G.CreateCompatibleBitmap(dc, w, hh)
    G.SelectObject(mdc, bmp)
    U.PrintWindow(h, mdc, 2)  # PW_RENDERFULLCONTENT: la swapchain di Direct3D
    bi = struct.pack("<IiiHHIIiiII", 40, w, -hh, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * hh * 4)
    G.GetDIBits(mdc, bmp, 0, hh, buf, bi, 0)
    rows = []
    raw = buf.raw
    for y in range(hh):
        line = raw[y * w * 4:(y + 1) * w * 4]
        rgb = bytearray(w * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = line[2::4], line[1::4], line[0::4]
        rows.append(b"\0" + bytes(rgb))
    def chunk(t, d):
        c = struct.pack(">I", len(d)) + t + d
        return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, hh, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(b"".join(rows), 6)) + chunk(b"IEND", b"")
    with open(out, "wb") as f:
        f.write(png)
    G.DeleteObject(bmp); G.DeleteDC(mdc); U.ReleaseDC(None, dc)
    print(out, w, "x", hh)


def lparam(x, y):
    return (y << 16) | (x & 0xFFFF)


class PE(ctypes.Structure):  # PROCESSENTRY32W
    _fields_ = [("dwSize", W.DWORD), ("cntUsage", W.DWORD), ("pid", W.DWORD), ("heap", ctypes.c_void_p), ("mod", W.DWORD),
                ("threads", W.DWORD), ("ppid", W.DWORD), ("pri", W.LONG), ("flags", W.DWORD), ("exe", ctypes.c_wchar * 260)]


def discendenti(pids):
    """I PID dei processi nati da questi (figli, nipoti…): Toolhelp, per padre, senza nomi."""
    K.CreateToolhelp32Snapshot.restype = W.HANDLE
    snap = K.CreateToolhelp32Snapshot(2, 0)  # TH32CS_SNAPPROCESS
    pe = PE()
    pe.dwSize = ctypes.sizeof(PE)
    par = {}
    ok = K.Process32FirstW(snap, ctypes.byref(pe))
    while ok:
        par[pe.pid] = (pe.ppid, pe.exe)
        ok = K.Process32NextW(snap, ctypes.byref(pe))
    K.CloseHandle(snap)
    out, todo = set(), set(pids)
    while todo:
        n = {p for p, (pp, exe) in par.items() if pp in todo and p not in out and exe.lower() == "processo-prova.exe"}  # il nome solo per non prendere un PID riusato
        out |= n
        todo = n
    return sorted(out)


def uso():
    """L'intestazione del file (i commenti in cima) come testo d'uso."""
    righe = []
    for r in open(__file__, encoding="utf-8"):
        if not r.startswith("#"):
            break
        righe.append(r[2:].rstrip())
    return "\n".join(righe)


def e_di_prova(h):
    """Il processo aperto h è un processo-prova.exe? Un PID che Windows ha riusato per un programma di chi
    usa il PC non si deve mai terminare."""
    buf = ctypes.create_unicode_buffer(1024)
    n = W.DWORD(1024)
    if not K.QueryFullProcessImageNameW(h, 0, buf, ctypes.byref(n)):
        return False
    return os.path.basename(buf.value).lower() == "processo-prova.exe"


def vivi():
    out = []
    if not os.path.exists(STATE):
        return out
    for line in open(STATE, encoding="utf-8").read().split():
        pid = int(line)
        h = K.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
        if not h:
            continue
        code = W.DWORD()
        K.GetExitCodeProcess(h, ctypes.byref(code))
        if code.value == 259 and e_di_prova(h):
            out.append(pid)
        K.CloseHandle(h)
    return out


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(uso())
    cmd = a[0]
    if cmd not in COMANDI:
        sys.exit(uso())
    if cmd == "avvia":
        if zt_window_any():
            sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
        pids = []
        for mode in ("dorme", "ignora", "chiude", "albero", "protetto"):
            p = subprocess.Popen([PP, mode], creationflags=0x08000000 if mode in ("dorme", "albero", "protetto") else 0)  # CREATE_NO_WINDOW
            pids.append(p.pid)
        time.sleep(0.5)
        # anche il figlio e il nipote dell'albero: si trovano dal nome più tardi (vivi)
        zt = subprocess.Popen([ZT])
        open(ZT_STATE, "w", encoding="utf-8").write(str(zt.pid))  # da qui in poi i comandi guardano solo questa finestra
        for _ in range(60):
            if zt_window():
                break
            time.sleep(0.1)
        h = zt_window()
        print("finestra", hex(h or 0), "pid", pid_of(h) if h else None, "prova:", pids)
        open(STATE, "w", encoding="utf-8").write(" ".join(map(str, pids)))
        return
    h = zt_window()
    if cmd == "vivi":
        print("vivi:", vivi())
        return
    if cmd == "fine":
        if h:
            U.PostMessageW(h, 0x10, 0, 0)  # WM_CLOSE: [z]t si chiude da solo
        mine = vivi()
        todo = mine + discendenti(mine)
        open(STOP, "w").close()  # il processo "protetto" non si può terminare: finisce quando c'è questo file
        time.sleep(1.2)
        for pid in todo:  # per PID, mai per nome
            ph = K.OpenProcess(0x1001, False, pid)  # PROCESS_TERMINATE e QUERY_LIMITED_INFORMATION
            if ph:
                if e_di_prova(ph):  # di nuovo: in questo secondo un PID finito può essere stato riusato
                    K.TerminateProcess(ph, 1)
                K.CloseHandle(ph)
        time.sleep(0.3)
        os.remove(STOP)
        left = vivi()
        if not left:
            for f in (STATE, ZT_STATE):
                if os.path.exists(f):
                    os.remove(f)  # i PID finiti si riusano: non devono restare scritti
        print("fine; ancora vivi:", left)
        return
    if not h:
        sys.exit("z-t-dev non è aperto: avvia")
    ox, oy, cw, ch = origin(h)
    if cmd == "filtro":
        for c in a[1]:
            U.PostMessageW(h, WM_CHAR, ord(c), 0)
    elif cmd == "tasto":
        vk = int(a[1], 0)
        alt = len(a) > 2 and a[2] == "alt"  # Alt+tasto arriva come WM_SYSKEYDOWN
        ctx = 1 << 29  # il bit "Alt premuto" di lParam: senza, TranslateMessage fa un WM_CHAR e non un WM_SYSCHAR
        U.PostMessageW(h, 0x104 if alt else WM_KEYDOWN, vk, ctx if alt else 0)
        if len(a) > 2 and a[2] == "ripeti":  # il tasto tenuto premuto: tre ripetizioni automatiche (bit 30 di lParam)
            for _ in range(3):
                U.PostMessageW(h, WM_KEYDOWN, vk, 1 << 30)
        U.PostMessageW(h, 0x105 if alt else WM_KEYUP, vk, ctx if alt else 0)
    elif cmd == "trascina":  # x0 y0 x1 y1: preme in (x0, y0), si sposta in (x1, y1), rilascia
        x0, y0, x1, y1 = (int(v) for v in a[1:5])
        U.PostMessageW(h, 0x200, 0, lparam(x0, y0))
        U.PostMessageW(h, WM_LBUTTONDOWN, 1, lparam(x0, y0))
        time.sleep(0.1)
        U.PostMessageW(h, 0x200, 1, lparam(x1, y1))
        time.sleep(0.1)
        U.PostMessageW(h, WM_LBUTTONUP, 0, lparam(x1, y1))
    elif cmd == "destro":
        x, y = int(a[1]), int(a[2])
        pt = W.POINT(x, y)
        U.ClientToScreen(h, ctypes.byref(pt))
        U.PostMessageW(h, 0x200, 0, lparam(x, y))  # WM_MOUSEMOVE
        U.PostMessageW(h, WM_CONTEXTMENU, h, lparam(pt.x, pt.y))
    elif cmd == "clic":
        x, y = int(a[1]), int(a[2])
        mk = 1 | (8 if len(a) > 3 and a[3] == "ctrl" else 0)  # MK_LBUTTON, MK_CONTROL: dal parametro, non da GetKeyState
        U.PostMessageW(h, 0x200, 0, lparam(x, y))
        U.PostMessageW(h, WM_LBUTTONDOWN, mk, lparam(x, y))
        U.PostMessageW(h, WM_LBUTTONUP, 0, lparam(x, y))
    elif cmd == "msg":  # un messaggio qualsiasi: <messaggio> <wparam> <lparam>, in esadecimale o decimale (es. 0x204 2 0x1f402bc)
        U.PostMessageW(h, int(a[1], 0), int(a[2], 0), int(a[3], 0))
    elif cmd == "muovi":  # il mouse nel punto, fermo (per i tooltip)
        U.PostMessageW(h, 0x200, 0, lparam(int(a[1]), int(a[2])))
    elif cmd == "doppio":  # un doppio clic sinistro: WM_LBUTTONDOWN, WM_LBUTTONUP, WM_LBUTTONDBLCLK, WM_LBUTTONUP
        x, y = int(a[1]), int(a[2])
        U.PostMessageW(h, 0x200, 0, lparam(x, y))
        for m in (WM_LBUTTONDOWN, WM_LBUTTONUP, 0x203, WM_LBUTTONUP):
            U.PostMessageW(h, m, 1 if m != WM_LBUTTONUP else 0, lparam(x, y))
    elif cmd == "foto":
        time.sleep(0.4)
        foto(h, a[1])
        print("area interna: origine", ox, oy, "misura", cw, ch)
    else:
        sys.exit(uso())


main()
