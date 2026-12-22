"""Il conto delle dimensioni delle cartelle (dirsize.cpp) su un albero molto profondo: il picco di
memoria privata e di handle del processo (prompt 112).

    python -I -X utf8 prove/dirsize-profondo.py [livelli] [--exe build\\z-f-dev.exe] [--max-mb N] [--tieni]

Crea sotto %LOCALAPPDATA%\\Temp\\z-f-prova\\profondo112 una cartella 'profondo' con <livelli> (3000)
sottocartelle 'a' una dentro l'altra e una cartella 'altra', apre una finestra di prova ridotta a
icona (--new-window, non prende la tastiera) su profondo112, aspetta che finisca l'avvio, preme F5
(le sottocartelle dirette tornano da contare) e misura ogni 20 ms la memoria privata e gli handle.
Esce con 1 se il picco supera di --max-mb (predefinito 40) quella di prima di F5. La finestra si
chiude per PID e l'albero si toglie, salvo --tieni.
Prima del 112: +180 MB e +2700 handle con 3000 livelli (un FindFirstFileEx con buffer grande per
ogni livello della pila di dsWalk)."""
import ctypes, os, shutil, subprocess, sys, time
from ctypes import wintypes

sys.stdout.reconfigure(encoding="utf-8")
args = sys.argv[1:]
def opt(nome, predefinito):
    if nome in args:
        i = args.index(nome); v = args[i + 1]; del args[i:i + 2]; return v
    return predefinito
exe = opt("--exe", r"build\z-f-dev.exe")
max_mb = float(opt("--max-mb", "40"))
tieni = "--tieni" in args
if tieni: args.remove("--tieni")
livelli = int(args[0]) if args else 3000

qui = os.path.dirname(os.path.abspath(__file__))
prova = os.path.join(qui, "finestra-prova.py")
if not os.path.isabs(exe):
    exe = os.path.join(os.path.dirname(qui), exe)  # relativo alla radice della copia di lavoro, da dove si lancia
base = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "profondo112")
L = "\\\\?\\"

class PMC(ctypes.Structure):
    _fields_ = [("cb", wintypes.DWORD), ("PageFaultCount", wintypes.DWORD), ("PeakWorkingSetSize", ctypes.c_size_t),
                ("WorkingSetSize", ctypes.c_size_t), ("QuotaPeakPagedPoolUsage", ctypes.c_size_t),
                ("QuotaPagedPoolUsage", ctypes.c_size_t), ("QuotaPeakNonPagedPoolUsage", ctypes.c_size_t),
                ("QuotaNonPagedPoolUsage", ctypes.c_size_t), ("PagefileUsage", ctypes.c_size_t),
                ("PeakPagefileUsage", ctypes.c_size_t), ("PrivateUsage", ctypes.c_size_t)]
k32 = ctypes.WinDLL("kernel32", use_last_error=True)
psapi = ctypes.WinDLL("psapi", use_last_error=True)
k32.OpenProcess.restype = wintypes.HANDLE
psapi.GetProcessMemoryInfo.argtypes = [wintypes.HANDLE, ctypes.POINTER(PMC), wintypes.DWORD]
k32.GetProcessHandleCount.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]

def leggi(h):
    m = PMC(); m.cb = ctypes.sizeof(m)
    psapi.GetProcessMemoryInfo(h, ctypes.byref(m), m.cb)
    n = wintypes.DWORD()
    k32.GetProcessHandleCount(h, ctypes.byref(n))
    return m.PrivateUsage / 1048576, m.WorkingSetSize / 1048576, n.value

def crea():
    shutil.rmtree(L + base, ignore_errors=True)
    p = os.path.join(base, "profondo")
    os.makedirs(L + p)
    for i in range(livelli):
        p += "\\a"
        os.mkdir(L + p)
        if i % 500 == 0:
            with open(L + p + "\\f.txt", "w") as f: f.write("x" * 100)
    with open(L + p + "\\fondo.txt", "w") as f: f.write("fondo")
    os.makedirs(os.path.join(base, "altra"), exist_ok=True)

def esci(codice, pid=None):
    if pid: subprocess.run(["taskkill", "/PID", str(pid)], capture_output=True)
    if not tieni: shutil.rmtree(L + base, ignore_errors=True)
    sys.exit(codice)

crea()
si = subprocess.STARTUPINFO(); si.dwFlags = subprocess.STARTF_USESHOWWINDOW; si.wShowWindow = 7  # ridotta, senza attivarsi
proc = subprocess.Popen([exe, "--new-window", base], startupinfo=si)
pid = proc.pid
try:
    time.sleep(3)
    subprocess.run([sys.executable, "-I", "-X", "utf8", prova, str(pid), "dietro"], capture_output=True)
    time.sleep(5)  # l'avvio e il primo conto di 'profondo' sono finiti
    h = k32.OpenProcess(0x1000 | 0x0400, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION | QUERY_INFORMATION
    if not h:
        print("processo non aperto"); esci(2, pid)
    p0, w0, h0 = leggi(h)
    print(f"prima di F5: privata {p0:.1f} MB, working set {w0:.1f} MB, handle {h0}")
    picco_p, picco_h = p0, h0
    t_f5 = time.time() + 1.0
    premuto = False
    fine = time.time() + 12
    while time.time() < fine:
        if not premuto and time.time() >= t_f5:
            subprocess.Popen([sys.executable, "-I", "-X", "utf8", prova, str(pid), "tasto", "0x74"],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            premuto = True
        p, w, n = leggi(h)
        picco_p, picco_h = max(picco_p, p), max(picco_h, n)
        time.sleep(0.02)
    salita = picco_p - p0
    print(f"picco con F5: privata {picco_p:.1f} MB (+{salita:.1f}), handle {picco_h} (+{picco_h - h0}), livelli {livelli}")
    ok = salita <= max_mb
    print("PASSA" if ok else f"FALLISCE: oltre {max_mb:.0f} MB")
    esci(0 if ok else 1, pid)
except SystemExit:
    raise
except BaseException:
    subprocess.run(["taskkill", "/PID", str(pid)], capture_output=True)
    raise
