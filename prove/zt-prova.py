# [z]t — prove delle azioni sui processi (prompt 073), senza toccare il PC di chi lo usa: la finestra di
# build\z-t-dev.exe si pilota con messaggi (PostMessage) e si cattura con PrintWindow, anche se è dietro
# ad altre finestre. I processi su cui si agisce sono solo quelli di prove\processo-prova.cpp
# (build\processo-prova.exe), avviati da qui: mai quelli di chi usa il PC.
# I comandi della finestra sono quelli di prove\finestra-prova.py, lo stesso script di [z]f (/prova, sezione 4):
# qui restano solo i processi di prova, `avvia`, `vivi` e `fine`, e il PID di z-t-dev che questa prova ha avviato.
#
# Uso (da Bash, nella cartella del progetto), un comando alla volta; lo stato sta nei processi:
#   python -I -X utf8 prove\zt-prova.py avvia              avvia z-t-dev.exe (ridotta e poi dietro: non prende la tastiera), e i processi di prova (dorme, ignora, chiude, albero)
#   python -I -X utf8 prove\zt-prova.py vivi               i processi di prova ancora vivi, con PID
#   python -I -X utf8 prove\zt-prova.py fine               chiude z-t-dev.exe (per PID) e termina i processi di prova
#   python -I -X utf8 prove\zt-prova.py filtro <testo>     come `testo` di finestra-prova.py (il nome di prima)
#   python -I -X utf8 prove\zt-prova.py <comando> …        ogni altro comando di finestra-prova.py, sul z-t-dev di `avvia`:
#                                                          foto, clic, doppio, destro, muovi, trascina, tasto, testo, msg, misura, dietro
# I tasti con Ctrl o Maiusc dipendono da GetKeyState: si provano dal menu (i limiti: /prova, sezione 4.2).
import ctypes, os, runpy, subprocess, sys, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
K = ctypes.windll.kernel32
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
FP = runpy.run_path(os.path.join(ROOT, "prove", "finestra-prova.py"), run_name="lib")  # i comandi della finestra (da `dev`: git merge dev)
FP_ARGV0 = os.path.join(ROOT, "prove", "finestra-prova.py")
COMANDI = ("avvia", "vivi", "fine")
SW_SHOWMINNOACTIVE = 7


def zt_pid():
    """Il PID del z-t-dev avviato da questa prova (mai quello di chi usa il PC), o 0."""
    if not os.path.exists(ZT_STATE):
        return 0
    return int(open(ZT_STATE, encoding="utf-8").read().strip() or 0)


def zt_window():
    """La finestra di quel z-t-dev, se c'è e si lascia toccare (finestra-prova.py rifiuta le finestre vere)."""
    pid = zt_pid()
    for h, p, c in FP["finestre"]():
        if p == pid and c == "z-t-dev":
            return h
    return None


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
    if cmd == "avvia":
        if any(c == "z-t-dev" for _, _, c in FP["finestre"]()):
            sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
        pids = []
        for mode in ("dorme", "ignora", "chiude", "albero", "protetto"):
            p = subprocess.Popen([PP, mode], creationflags=0x08000000 if mode in ("dorme", "albero", "protetto") else 0)  # CREATE_NO_WINDOW
            pids.append(p.pid)
        time.sleep(0.5)
        # anche il figlio e il nipote dell'albero: si trovano dal nome più tardi (vivi)
        si = subprocess.STARTUPINFO()  # ridotta e senza attivarsi: non prende la tastiera di chi sta scrivendo
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = SW_SHOWMINNOACTIVE
        zt = subprocess.Popen([ZT], startupinfo=si)
        open(ZT_STATE, "w", encoding="utf-8").write(str(zt.pid))  # da qui in poi i comandi guardano solo questa finestra
        for _ in range(60):
            if zt_window():
                break
            time.sleep(0.1)
        h = zt_window()
        open(STATE, "w", encoding="utf-8").write(" ".join(map(str, pids)))
        if h:  # ridotta non ha area interna e PrintWindow non cattura: dietro la rimette com'era, sotto le altre
            sys.argv = [FP_ARGV0, str(zt.pid), "dietro"]
            FP["main"]()
        print("finestra", hex(h or 0), "pid", zt.pid, "prova:", pids)
        return
    if cmd == "vivi":
        print("vivi:", vivi())
        return
    if cmd == "fine":
        h = zt_window()
        if h:
            FP["U"].PostMessageW(h, 0x10, 0, 0)  # WM_CLOSE: [z]t si chiude da solo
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
    # ogni altro comando è di finestra-prova.py, sul z-t-dev che questa prova ha avviato
    if cmd == "filtro":
        cmd = "testo"
    if cmd not in FP["COMANDI"] or not zt_pid():
        sys.exit(uso() if cmd not in FP["COMANDI"] else "z-t-dev non è aperto: avvia")
    sys.argv = [FP_ARGV0, str(zt_pid()), cmd] + a[1:]
    FP["main"]()


main()
