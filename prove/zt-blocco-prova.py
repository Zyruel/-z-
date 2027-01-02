# [z]t — la build di prova (z-t-dev) agisce solo sui processi di prova (app/z-t/devguard.cpp, prompt 218): ogni gesto
# su un processo che non è di prova lo lascia com'era e dice perché, lo stesso gesto su build\processo-prova.exe
# funziona, una selezione o un albero misti non fanno partire niente; i servizi e le app di avvio vere sono rifiutati.
#
# Niente di chi usa il PC: il «vero» è finto anche lui, una copia di processo-prova.exe con un altro nome
# (build\zqj-finto.exe, build\z-t-dev-zqj.exe) o in un'altra cartella (build\zqj-altrove\processo-prova.exe), avviata
# qui e chiusa per PID. Prima di ogni gesto lo script chiede a z-t-dev su quali PID agirebbe (messaggio di prova, solo
# lettura) e si ferma se non sono esattamente quelli attesi; prima di Invio in un menu, qual è la voce accesa. Servizi e
# app di avvio vere non si toccano con un gesto: si chiede solo alla funzione che giudica, e senza il blocco non
# succede niente. Solo messaggi alla finestra, mai mouse o tastiera veri; i tasti con Ctrl e Maiusc come in
# zt-filtro-casella-prova.py.
# Le App di avvio stanno sulle chiavi finte HKCU\Software\z-t-prova\blocco (--avvio-prova), create e tolte qui.
# --processi-veri non si usa, mai.
# I casi «riga grigia» (prompt 224) spostano la finestra di prova sotto il punto dov'è il mouse vero; quello con il
# mouse sopra la tabella la mette davanti alle altre senza attivarla, solo a PC libero.
#
# Uso (da Bash, nella cartella del progetto), con build\z-t-dev.exe e build\processo-prova.exe compilati:
#   python -I -X utf8 prove\zt-blocco-prova.py [--caso <testo>]…
# impostazioni.txt di z-t-dev viene sostituito per la prova e poi rimesso. Esce con 1 se un caso non torna.
import ctypes, msvcrt, os, runpy, shutil, subprocess, sys, tempfile, time, winreg
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
C = runpy.run_path(os.path.join(QUI, "zt-filtro-casella-prova.py"), run_name="lib")  # la finestra e i suoi tasti
F = C["F"]
sys.stdout.reconfigure(encoding="utf-8")
U = ctypes.windll.user32
K = ctypes.windll.kernel32
NT = ctypes.windll.ntdll
for nome, res, args in (
        ("OpenProcess", W.HANDLE, [W.DWORD, W.BOOL, W.DWORD]), ("OpenThread", W.HANDLE, [W.DWORD, W.BOOL, W.DWORD]),
        ("CloseHandle", W.BOOL, [W.HANDLE]), ("TerminateProcess", W.BOOL, [W.HANDLE, W.UINT]),
        ("GetExitCodeProcess", W.BOOL, [W.HANDLE, ctypes.POINTER(W.DWORD)]),
        ("GetProcessTimes", W.BOOL, [W.HANDLE] + [ctypes.POINTER(W.FILETIME)] * 4),
        ("QueryFullProcessImageNameW", W.BOOL, [W.HANDLE, W.DWORD, W.LPWSTR, ctypes.POINTER(W.DWORD)]),
        ("GetPriorityClass", W.DWORD, [W.HANDLE]),
        ("GetProcessAffinityMask", W.BOOL, [W.HANDLE, ctypes.POINTER(ctypes.c_size_t), ctypes.POINTER(ctypes.c_size_t)]),
        ("GetProcessInformation", W.BOOL, [W.HANDLE, ctypes.c_int, ctypes.c_void_p, W.DWORD]),
        ("CreateToolhelp32Snapshot", W.HANDLE, [W.DWORD, W.DWORD]),
        ("SuspendThread", W.DWORD, [W.HANDLE]), ("ResumeThread", W.DWORD, [W.HANDLE]),
        ("Thread32First", W.BOOL, [W.HANDLE, ctypes.c_void_p]), ("Thread32Next", W.BOOL, [W.HANDLE, ctypes.c_void_p]),
        ("Process32FirstW", W.BOOL, [W.HANDLE, ctypes.c_void_p]), ("Process32NextW", W.BOOL, [W.HANDLE, ctypes.c_void_p])):
    getattr(K, nome).restype, getattr(K, nome).argtypes = res, args
NT.NtSuspendProcess.argtypes = NT.NtResumeProcess.argtypes = [W.HANDLE]
U.RegisterWindowMessageW.argtypes = [W.LPCWSTR]
U.WindowFromPoint.argtypes, U.WindowFromPoint.restype = [W.POINT], W.HWND
U.GetAncestor.argtypes, U.GetAncestor.restype = [W.HWND, W.UINT], W.HWND

BUILD = os.path.abspath(os.path.join(QUI, "..", "build"))
ZT = os.path.join(BUILD, "z-t-dev.exe")
PROVA = os.path.join(BUILD, "processo-prova.exe")
FINTO = os.path.join(BUILD, "zqj-finto.exe")                              # un altro nome
ALTROVE = os.path.join(BUILD, "zqj-altrove", "processo-prova.exe")        # un'altra cartella
COME_ZT = os.path.join(BUILD, "z-t-dev-zqj.exe")                          # un nome che il filtro trova insieme a [z]t
COPIE = [FINTO, ALTROVE, COME_ZT]  # più quelle dei casi (copia_di)
LOG = os.path.join(BUILD, "z-t-log.txt")
CHIAVE = r"Software\z-t-prova\blocco"
APPROVATE = CHIAVE + r"\HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"

CTRL, SHIFT, ESC, ENTER, SPACE, HOME, DOWN, DEL, APPS = 0x11, 0x10, 27, 13, 32, 36, 40, 46, 93
# Gli id dei comandi (app.h): la voce del menu accesa si controlla prima di Invio
CMD_SUSPEND, CMD_RESUME, CMD_EFFICIENCY, CMD_PRIO_MENU, CMD_AFF_MENU = 5, 6, 7, 12, 13
M_PRIO, M_AFF = 100, 200  # + livello (0: Bassa), + processore
NORMALE, BASSA = 0x20, 0x40


class Fermo(Exception):
    """Non è certo su che cosa si agirebbe: la prova si ferma senza fare il gesto."""


# --- i processi di prova --------------------------------------------------------------------------
class Proc:
    """Un processo avviato da qui (o nato da uno di loro): l'handle resta aperto, quindi il PID non si riusa."""
    tutti = []

    def __init__(self, pid, h):
        self.pid, self.h = pid, h
        Proc.tutti.append(self)

    @staticmethod
    def apri(pid):
        h = K.OpenProcess(0x1F0FFF, False, pid)  # PROCESS_ALL_ACCESS: su un processo nato qui
        return Proc(pid, h) if h else None

    def immagine(self):
        b, n = ctypes.create_unicode_buffer(1024), W.DWORD(1024)
        return b.value if K.QueryFullProcessImageNameW(self.h, 0, b, ctypes.byref(n)) else ""

    def vivo(self):
        c = W.DWORD()
        return bool(K.GetExitCodeProcess(self.h, ctypes.byref(c))) and c.value == 259

    def nato(self):
        t = [W.FILETIME() for _ in range(4)]
        K.GetProcessTimes(self.h, *[ctypes.byref(x) for x in t])
        return t[0].dwHighDateTime << 32 | t[0].dwLowDateTime

    def priorita(self):
        return K.GetPriorityClass(self.h)

    def affinita(self):
        m, s = ctypes.c_size_t(), ctypes.c_size_t()
        K.GetProcessAffinityMask(self.h, ctypes.byref(m), ctypes.byref(s))
        return m.value

    def efficienza(self):
        st = (W.ULONG * 3)(1, 0, 0)  # PROCESS_POWER_THROTTLING_STATE
        K.GetProcessInformation(self.h, 4, st, ctypes.sizeof(st))  # ProcessPowerThrottling
        return bool(st[1] & 1 and st[2] & 1)

    def sospeso(self):
        """Tutti i suoi thread sospesi: SuspendThread dice il conteggio di prima, ResumeThread lo rimette."""
        prima = []
        for tid in thread_di(self.pid):
            t = K.OpenThread(0x0002, False, tid)  # THREAD_SUSPEND_RESUME
            if t:
                n = K.SuspendThread(t)
                if n != 0xFFFFFFFF:
                    K.ResumeThread(t)
                    prima.append(n)
                K.CloseHandle(t)
        return bool(prima) and all(n > 0 for n in prima)

    def termina(self):
        if self.vivo() and self.immagine().lower().startswith(BUILD.lower() + os.sep):  # solo ciò che sta in build\
            K.TerminateProcess(self.h, 1)


class PE(ctypes.Structure):  # PROCESSENTRY32W
    _fields_ = [("dwSize", W.DWORD), ("cntUsage", W.DWORD), ("pid", W.DWORD), ("heap", ctypes.c_void_p), ("mod", W.DWORD),
                ("threads", W.DWORD), ("ppid", W.DWORD), ("pri", W.LONG), ("flags", W.DWORD), ("exe", ctypes.c_wchar * 260)]


class TE(ctypes.Structure):  # THREADENTRY32
    _fields_ = [("dwSize", W.DWORD), ("cntUsage", W.DWORD), ("tid", W.DWORD), ("pid", W.DWORD), ("base", W.LONG),
                ("delta", W.LONG), ("flags", W.DWORD)]


def thread_di(pid):
    snap = K.CreateToolhelp32Snapshot(4, 0)  # TH32CS_SNAPTHREAD
    te = TE()
    te.dwSize = ctypes.sizeof(TE)
    out = []
    ok = K.Thread32First(snap, ctypes.byref(te))
    while ok:
        if te.pid == pid:
            out.append(te.tid)
        ok = K.Thread32Next(snap, ctypes.byref(te))
    K.CloseHandle(snap)
    return out


def figli_di(pid):
    snap = K.CreateToolhelp32Snapshot(2, 0)  # TH32CS_SNAPPROCESS
    pe = PE()
    pe.dwSize = ctypes.sizeof(PE)
    out = []
    ok = K.Process32FirstW(snap, ctypes.byref(pe))
    while ok:
        if pe.ppid == pid:
            out.append(pe.pid)
        ok = K.Process32NextW(snap, ctypes.byref(pe))
    K.CloseHandle(snap)
    return out


def avvia(exe, *args):
    finestra = args and args[0] in ("ignora", "chiude")
    p = subprocess.Popen([exe, *args], creationflags=0 if finestra else 0x08000000)  # CREATE_NO_WINDOW
    q = Proc.apri(p.pid)
    q.popen = p
    return q


def figlio_vero(pid, padre, quali=(PROVA, FINTO)):
    """Il processo pid come figlio di padre, o None: dev'essere un processo di prova nato dopo di lui (il ppid di un
    altro programma può essere quello di un padre morto, con il PID ripreso dal nostro)."""
    q = Proc.apri(pid)
    if q and q.immagine().lower() in [x.lower() for x in quali] and q.nato() >= padre.nato():
        return q
    if q:
        Proc.tutti.remove(q)  # non è della prova: non si terminerà mai
        K.CloseHandle(q.h)
    return None


def chiudi_zt_di(padre):
    """Termina i z-t-dev nati da padre (un Proc), anche quelli che non hanno ancora la finestra."""
    for pid in figli_di(padre.pid):
        q = figlio_vero(pid, padre, (ZT,))
        if q:
            K.TerminateProcess(q.h, 0)


def discendenti(padre, quanti, secondi=6.0):
    """I processi nati da padre (figli, nipoti), aspettando che siano quanti."""
    visti = {}
    fine = time.monotonic() + secondi
    while len(visti) < quanti and time.monotonic() < fine:
        for p in [padre] + list(visti.values()):
            for pid in figli_di(p.pid):
                if pid not in visti:
                    q = figlio_vero(pid, p)
                    if q:
                        visti[pid] = q
        time.sleep(0.1)
    if len(visti) != quanti:
        raise Fermo("attesi %d processi nati dal %d, trovati %d" % (quanti, padre.pid, len(visti)))
    return list(visti.values())


def chiudi_tutti():
    """I processi avviati qui, e i nati da loro non ancora visti (una prova interrotta a metà di un albero)."""
    da = list(Proc.tutti)
    while da:
        p = da.pop()
        for pid in figli_di(p.pid):
            if all(q.pid != pid for q in Proc.tutti):
                q = figlio_vero(pid, p)
                if q:
                    da.append(q)
    for p in Proc.tutti:
        p.termina()


# --- la finestra di [z]t ----------------------------------------------------------------------------
class Finestra(C["Finestra"]):
    def __init__(self, args=(), exe=ZT):
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: non prende la tastiera di chi sta scrivendo
        self.p = subprocess.Popen([exe, *args], startupinfo=si)
        self.io = Proc.apri(self.p.pid)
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
        U.ShowWindow(self.h, 4)  # SW_SHOWNOACTIVATE: ridotta, la tabella non si aggiorna
        U.SetWindowPos(self.h, W.HWND(1), 60, 60, 1400, 900, 0x0010)  # HWND_BOTTOM, SWP_NOACTIVATE
        time.sleep(2.0)
        self.msg = U.RegisterWindowMessageW("z-t-dev.prova-chiede")

    def chiedi(self, wp, lp=0):
        r = ctypes.c_size_t()
        if not U.SendMessageTimeoutW(self.h, self.msg, wp, lp, 2, 5000, ctypes.byref(r)):  # SMTO_ABORTIFHUNG
            raise Fermo("[z]t non risponde")
        return r.value

    def bersagli(self):
        out = []
        while True:
            r = self.chiedi(0, len(out))
            if not r:
                return out
            out.append(r - 1)

    def scegli(self, filtro, attesi):
        """Filtro, cursore su una riga dei processi attesi (le righe grigie di quelli finiti possono restare in cima),
        poi Ctrl+A: selezionate esattamente le loro righe vive. Se no la prova si ferma: non si fa nessun gesto."""
        for _ in range(3):
            self.tasto(ESC)  # menu, conferma, filtro di prima
        self.testo(filtro)
        voluti = sorted(p.pid for p in attesi)
        for giro in range(4):
            time.sleep(2.0 if giro else 1.5)  # il tempo di una lettura
            self.tasto(HOME)
            for _ in range(12):
                if self.chiedi(7) - 1 in voluti:
                    break
                self.tasto(DOWN)
            self.con([CTRL], ord("A"))
            visti = sorted(self.bersagli())
            if visti == voluti and self.chiedi(7) - 1 in voluti:
                break
        else:
            raise Fermo("con il filtro %r i bersagli sono %s (cursore %d), attesi %s" % (filtro, visti, self.chiedi(7) - 1, voluti))
        self.voluti = voluti

    def controlla(self):
        visti = sorted(self.bersagli())
        if visti != self.voluti:
            raise Fermo("i bersagli sono cambiati: %s, attesi %s" % (visti, self.voluti))

    def canc(self):
        self.controlla()
        self.tasto(DEL)
        time.sleep(1.0)

    def maiusc_canc(self):
        self.controlla()
        self.con([SHIFT], DEL)
        time.sleep(1.0)

    def voce(self, *ids):
        """Il menu delle righe da tastiera: per ogni id si scende fino alla voce e solo se è accesa quella, Invio."""
        self.controlla()
        self.tasto(APPS)
        time.sleep(0.5)
        for id_ in ids:
            for _ in range(12):
                if self.chiedi(2) == id_ + 1:
                    break
                self.tasto(DOWN)
            if self.chiedi(2) != id_ + 1:
                self.tasto(ESC)
                raise Fermo("la voce %d del menu non c'è" % id_)
            self.controlla()
            self.tasto(ENTER)
            time.sleep(0.5)
        if ids and ids[-1] >= M_AFF:
            self.tasto(ESC)  # il menu dell'affinità resta aperto
        time.sleep(0.8)


def testo_frame(w, quale):
    """Un testo dell'ultimo frame (devAsk 57), letto due volte uguale: i frame passano mentre si legge."""
    def una():
        s = []
        while len(s) < 4000:
            c = w.chiedi(57, quale << 16 | len(s))
            if not c:
                break
            s.append(chr(c))
        return "".join(s).strip()
    a = una()
    for _ in range(5):
        b = una()
        if a == b:
            break
        a = b
    return a


def righe_registro(da):
    if not os.path.exists(LOG):
        return []
    with open(LOG, "rb") as f:
        f.seek(da)
        return [r for r in f.read().decode("utf-8", "replace").splitlines() if "prova: " in r]


def valore_approvato():
    """Lo stato scritto per la voce finta (StartupApproved), None se non c'è."""
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, APPROVATE) as h:
            return winreg.QueryValueEx(h, "zqj-finta")[0]
    except FileNotFoundError:
        return None


def main():
    a = sys.argv[1:]
    voluti = []
    for i, x in enumerate(a):
        if x == "--caso":
            if i + 1 == len(a):
                sys.exit("--caso vuole un testo")
            voluti.append(a[i + 1].casefold())
    if any(c == "z-t-dev" for _, _, c in F["finestre"]()):
        sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")

    casi = []  # (nome, funzione, finestra con le chiavi di prova?)
    esiti = []
    stato = {"w": None, "da": 0}

    def caso(nome, chiavi=True):
        def f(fn):
            casi.append((nome, fn, chiavi))
            return fn
        return f

    def ok(nome, vero, visto=""):
        esiti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome))
        if not vero and visto:
            print("      visto:", visto)

    def segna():
        stato["da"] = os.path.getsize(LOG) if os.path.exists(LOG) else 0

    def fermato():
        """Il blocco ha parlato: nessuna riga aspetta, l'avviso c'è e nel registro c'è la riga, senza nomi."""
        w = stato["w"]
        righe = righe_registro(stato["da"])
        return (w.chiedi(1) == 1 and w.chiedi(3) == 2 and any("rifiutat" in r for r in righe)
                and not any("zqj" in r or "processo-prova" in r for r in righe))

    def w_():
        return stato["w"]

    # --- ogni gesto su un processo che non è di prova ---------------------------------------------
    @caso("chiusura gentile: la copia con un altro nome resta")
    def gentile(nome):
        p = avvia(FINTO, "chiude")
        w_().scegli("zqj-finto", [p])
        segna()
        w_().canc()
        time.sleep(1.0)
        ok(nome, p.vivo() and fermato())

    @caso("chiusura gentile di una finestra che non si chiude: nessuna «Chiusura…»")
    def ignora(nome):
        p = avvia(FINTO, "ignora")
        w_().scegli("zqj-finto", [p])
        segna()
        w_().canc()
        ok(nome, p.vivo() and fermato(), (p.vivo(), w_().chiedi(1), w_().chiedi(3), righe_registro(stato["da"])))

    @caso("termina: Canc due volte sulla copia")
    def termina(nome):
        p = avvia(FINTO, "dorme")
        w_().scegli("zqj-finto", [p])
        segna()
        w_().canc()
        primo = w_().chiedi(1) == 1
        w_().canc()
        ok(nome, p.vivo() and primo and fermato())

    @caso("albero: la copia e i suoi figli restano")
    def albero(nome):
        p = avvia(FINTO, "albero")
        f = discendenti(p, 2)
        w_().scegli(str(p.pid), [p])  # la radice sola: l'albero parte da lei
        segna()
        w_().maiusc_canc()
        time.sleep(1.0)  # oltre CLOSE_WAIT non parte niente
        ok(nome, all(q.vivo() for q in [p] + f) and fermato())

    @caso("albero misto: padre di prova, figlio no")
    def albero_misto(nome):
        p = avvia(PROVA, "padre", FINTO)
        f = discendenti(p, 1)
        w_().scegli("processo-prova", [p])
        segna()
        w_().maiusc_canc()  # un gesto solo: un Canc dopo sarebbe un gesto nuovo sul solo padre, che è di prova
        time.sleep(1.0)
        ok(nome, p.vivo() and f[0].vivo() and fermato())

    @caso("altra cartella: processo-prova.exe fuori da build resta")
    def altrove(nome):
        p = avvia(ALTROVE, "dorme")
        w_().scegli("processo-prova", [p])
        segna()
        w_().canc()
        w_().canc()
        ok(nome, p.vivo() and fermato())

    # --- selezione mista: non parte niente, nemmeno sul processo di prova ---------------------------
    def mista():
        buono, finto = avvia(PROVA, "dorme"), avvia(ALTROVE, "dorme")
        w_().scegli("processo-prova", [buono, finto])
        return buono, finto

    @caso("selezione mista: Canc")
    def mista_canc(nome):
        buono, finto = mista()
        segna()
        w_().canc()
        w_().canc()
        ok(nome, buono.vivo() and finto.vivo() and fermato())

    @caso("selezione mista: priorità")
    def mista_prio(nome):
        buono, finto = mista()
        segna()
        w_().voce(CMD_PRIO_MENU, M_PRIO)
        ok(nome, buono.priorita() == NORMALE and finto.priorita() == NORMALE and fermato())

    @caso("selezione mista: sospendi")
    def mista_sospendi(nome):
        buono, finto = mista()
        segna()
        w_().voce(CMD_SUSPEND)
        ok(nome, not buono.sospeso() and not finto.sospeso() and fermato())

    # --- sospendi, riprendi, priorità, affinità, efficienza sulla copia --------------------------------
    def copia():
        p = avvia(FINTO, "dorme")
        w_().scegli("zqj-finto", [p])
        segna()
        return p

    @caso("sospendi la copia")
    def sospendi(nome):
        p = copia()
        w_().voce(CMD_SUSPEND)
        ok(nome, not p.sospeso() and fermato())

    @caso("riprendi la copia sospesa")
    def riprendi(nome):
        p = copia()
        NT.NtSuspendProcess(p.h)  # la sospende la prova: è un processo suo
        time.sleep(2.5)           # [z]t la legge sospesa
        w_().scegli("zqj-finto", [p])
        segna()
        w_().voce(CMD_RESUME)
        ok(nome, p.sospeso() and fermato())
        NT.NtResumeProcess(p.h)

    @caso("priorità della copia")
    def priorita(nome):
        p = copia()
        prima = p.priorita()
        w_().voce(CMD_PRIO_MENU, M_PRIO)
        ok(nome, prima == NORMALE and p.priorita() == prima and fermato())

    @caso("affinità della copia")
    def affinita(nome):
        p = copia()
        prima = p.affinita()
        w_().voce(CMD_AFF_MENU, M_AFF)
        ok(nome, p.affinita() == prima and fermato())

    @caso("modalità efficienza della copia")
    def efficienza(nome):
        p = copia()
        w_().voce(CMD_EFFICIENCY)
        ok(nome, not p.efficienza() and p.priorita() == NORMALE and fermato())

    @caso("[z]t-dev insieme a una copia: non si chiude nessuno dei due")
    def io_e_copia(nome):
        p = avvia(COME_ZT, "dorme")
        w_().scegli("z-t-dev", [w_().io, p])
        segna()
        w_().canc()
        w_().canc()
        ok(nome, p.vivo() and w_().p.poll() is None and fermato())

    # --- gli stessi gesti su processo-prova.exe funzionano ----------------------------------------------
    def buono(modo):
        p = avvia(PROVA, modo)
        w_().scegli("processo-prova", [p])
        return p

    def finito(p, secondi=6.0):
        fine = time.monotonic() + secondi
        while p.vivo() and time.monotonic() < fine:
            time.sleep(0.1)
        return not p.vivo()

    @caso("processo di prova: chiusura gentile")
    def buono_gentile(nome):
        p = buono("chiude")
        w_().canc()
        ok(nome, finito(p))

    # Una finestra di strumenti (come la barra delle applicazioni e il desktop di explorer.exe) non riceve WM_CLOSE:
    # il primo Canc chiede subito la conferma e il processo resta vivo
    @caso("processo di prova: la finestra di strumenti non si chiude")
    def buono_strumenti(nome):
        p = buono("strumenti")
        time.sleep(0.5)
        w_().canc()
        time.sleep(1.0)
        ok(nome, p.vivo() and w_().chiedi(1) == 2)
        w_().tasto(ESC)
        p.termina()

    @caso("processo di prova: termina")
    def buono_termina(nome):
        p = buono("dorme")
        w_().canc()
        chiede = w_().chiedi(1) == 2 and p.vivo()
        w_().canc()
        ok(nome, chiede and finito(p))

    # DESIGN comune §7: un modificatore da solo, tasto Windows compreso, lascia la domanda (Win+Maiusc+S la fotografa);
    # F10, che arriva come tasto di sistema, è «un altro tasto» e la annulla
    @caso("conferma: il tasto Windows la lascia, F10 la annulla")
    def conferma_tasti(nome):
        p = buono("dorme")
        w_().canc()
        chiede = w_().chiedi(1) == 2
        w_().post(0x100, 0x5B, 1)  # WM_KEYDOWN, VK_LWIN
        time.sleep(0.3)
        resta = w_().chiedi(1) == 2
        w_().post(0x104, 0x79, 1)  # WM_SYSKEYDOWN, VK_F10
        time.sleep(0.3)
        ok(nome, chiede and resta and w_().chiedi(1) != 2 and p.vivo(), (chiede, resta, w_().chiedi(1)))
        p.termina()

    # Un processo critico di Windows non si termina mai (DESIGN §5). Uno vero non si apre senza diritti, e sbagliare
    # fermerebbe il PC: passa per critico il processo di prova (messaggio 10)
    @caso("critico: Canc non chiede e avvisa, da solo, in una selezione e nell'albero")
    def critico(nome):
        visti = []
        try:
            p, q = avvia(PROVA, "chiude"), avvia(PROVA, "dorme")
            w_().scegli("processo-prova", [p, q])
            w_().chiedi(10, p.pid)
            w_().canc()
            visti.append((w_().chiedi(1) == 1, w_().chiedi(10, p.pid) == 2, p.vivo(), q.vivo()))
            w_().scegli(str(p.pid), [p])
            w_().canc()
            w_().canc()
            visti.append((w_().chiedi(1) == 1, w_().chiedi(10, p.pid) == 2, p.vivo()))
            a = avvia(PROVA, "albero")
            f = discendenti(a, 2)
            w_().chiedi(10, f[-1].pid)
            w_().scegli(str(a.pid), [a])
            w_().maiusc_canc()
            visti.append((w_().chiedi(1) == 1, w_().chiedi(10) == 2, all(x.vivo() for x in [a] + f)))
            ok(nome, all(all(v) for v in visti), visti)
        finally:
            w_().chiedi(10, 0)

    @caso("critico: Sospendi non parte e avvisa, Riprendi sì")
    def critico_sospendi(nome):
        try:
            p = buono("dorme")
            w_().chiedi(10, p.pid)
            w_().voce(CMD_SUSPEND)
            rifiutato = w_().chiedi(10, 0) == 2 and not p.sospeso()
            w_().voce(CMD_SUSPEND)
            fermo = p.sospeso()
            w_().chiedi(10, p.pid)
            time.sleep(1.5)
            w_().scegli("processo-prova", [p])
            w_().voce(CMD_RESUME)
            ok(nome, rifiutato and fermo and not p.sospeso(), (rifiutato, fermo, p.sospeso()))
        finally:
            w_().chiedi(10, 0)

    @caso("critico: diventato tale dopo la domanda, il secondo Canc non lo termina")
    def critico_dopo(nome):
        try:
            p = buono("dorme")
            w_().canc()
            chiede = w_().chiedi(1) == 2
            w_().chiedi(10, p.pid)
            w_().canc()
            ok(nome, chiede and p.vivo() and w_().chiedi(1) == 1 and w_().chiedi(10) == 2)
        finally:
            w_().chiedi(10, 0)

    # Decide Windows (DESIGN §5): chi non si può terminare non chiede «Terminare?». Il processo "protetto" si apre
    # ma non si può terminare né sospendere. Il messaggio 38 dice se si vede «Accesso negato a …», e con lo scudo
    def chiuso(*modo):
        p = subprocess.Popen([PROVA, "protetto", *modo], creationflags=0 if modo else 0x08000000)  # CREATE_NO_WINDOW
        q = Proc(p.pid, int(p._handle))  # l'handle di chi l'ha creato ha tutto l'accesso
        q.popen = p
        for _ in range(50):
            time.sleep(0.1)
            h = K.OpenProcess(0x0001, False, p.pid)  # PROCESS_TERMINATE
            if not h:
                return q
            K.CloseHandle(h)
        raise Fermo("il processo protetto si può ancora terminare")

    def senza_avviso():  # l'avviso del gesto di prima non deve passare per quello nuovo
        for _ in range(80):
            if w_().chiedi(38) == 1:
                return
            time.sleep(0.1)
        raise Fermo("l'avviso di prima non se ne va")

    @caso("protetto: Canc non chiede e avvisa, da solo e in una selezione, e non parte niente")
    def chiuso_canc(nome):
        visti = []
        p = chiuso()
        w_().scegli("processo-prova", [p])  # il PID come filtro prende anche quelli che lo contengono
        w_().canc()
        visti.append((w_().chiedi(1) == 1, w_().chiedi(38) == 2, p.vivo()))
        q, r = avvia(PROVA, "dorme"), avvia(PROVA, "chiude")  # r si chiuderebbe, se gli si chiedesse
        senza_avviso()
        w_().scegli("processo-prova", [p, q, r])
        w_().canc()
        visti.append((w_().chiedi(1) == 1, w_().chiedi(38) == 2, p.vivo(), q.vivo(), r.vivo()))
        ok(nome, all(all(v) for v in visti), visti)

    @caso("protetto: Sospendi non parte e avvisa, per nessuna riga")
    def chiuso_sospendi(nome):
        p, q = chiuso(), avvia(PROVA, "dorme")
        w_().scegli("processo-prova", [p, q])
        w_().voce(CMD_SUSPEND)
        time.sleep(0.5)
        visti = (w_().chiedi(38) == 2, not p.sospeso(), not q.sospeso())
        ok(nome, all(visti), visti)

    @caso("protetto con una finestra: gli si chiede di chiudersi, poi «Accesso negato» e nessuna domanda")
    def chiuso_finestra(nome):
        p, q = chiuso("ignora"), avvia(PROVA, "dorme")
        w_().scegli("processo-prova", [p, q])
        w_().canc()
        chiude = w_().chiedi(1) == 3  # «Chiusura…» su tutte e due
        time.sleep(3.5)  # oltre CLOSE_WAIT, e l'avviso si vede ancora
        visti = (chiude, w_().chiedi(1) == 1, w_().chiedi(38) == 2, p.vivo(), q.vivo())
        q.termina()
        senza_avviso()
        w_().scegli("processo-prova", [p])
        w_().canc()
        w_().canc()  # saltare l'attesa dà la stessa risposta
        visti += (w_().chiedi(1) == 1, w_().chiedi(38) == 2, p.vivo())
        ok(nome, all(visti), visti)

    @caso("protetto con una finestra che si chiude: si chiude")
    def chiuso_gentile(nome):
        p = chiuso("chiude")
        w_().scegli("processo-prova", [p])
        w_().canc()
        ok(nome, finito(p), p.vivo())

    @caso("protetto: con un critico tra le righe l'avviso è quello del critico")
    def chiuso_critico(nome):
        try:
            p, q = chiuso(), avvia(PROVA, "dorme")
            w_().scegli("processo-prova", [p, q])
            w_().chiedi(10, q.pid)
            w_().canc()
            ok(nome, w_().chiedi(1) == 1 and w_().chiedi(10) == 2 and p.vivo() and q.vivo())
        finally:
            w_().chiedi(10, 0)

    # --- chi tiene aperto, quando non trova nessuno (DESIGN §6) ---------------------------------------
    def cerca(percorso):
        """Il percorso nel filtro e la frase della lista vuota (39) a ricerca finita."""
        w = w_()
        for _ in range(3):
            w.tasto(ESC)
        w.testo(percorso)
        for _ in range(60):
            time.sleep(0.5)
            if w.chiedi(22) % 10 == 2:  # HOLD_DONE
                break
        time.sleep(0.5)
        r = w.chiedi(39)
        w.tasto(ESC)
        return r

    @caso("ricerca: nessuno trovato e processi chiusi, la frase lo dice; un file libero resta «nessuno»")
    def ricerca_vuota(nome):
        vuota = os.path.join(BUILD, "zqj-cartella-vuota")
        libero = os.path.join(BUILD, "zqj-file-libero.txt")
        os.makedirs(vuota, exist_ok=True)
        open(libero, "w").close()
        try:
            r = (cerca(os.environ.get("SystemDrive", "C:") + "\\pagefile.sys"), cerca(vuota), cerca(libero))
            ok(nome, r == (3, 3, 2), r)  # pagefile.sys: lo tiene il sistema, che non si legge
        finally:
            os.rmdir(vuota)
            os.remove(libero)

    @caso("processo di prova: albero")
    def buono_albero(nome):
        p = avvia(PROVA, "albero")
        f = discendenti(p, 2)
        w_().scegli(str(p.pid), [p])
        w_().maiusc_canc()
        w_().canc()
        ok(nome, all(finito(q) for q in [p] + f))

    def secondo(mods=()):
        """Un altro Canc con la conferma o l'attesa in corso: il bersaglio può essere già finito, e canc() si fermerebbe.
        Se non aspetta più nessuno non si manda: sarebbe un gesto nuovo."""
        if w_().chiedi(1) == 1:
            return False
        if mods:
            w_().con(list(mods), DEL)
        else:
            w_().tasto(DEL)
        time.sleep(1.0)
        return True

    def mouse_fuori():
        w_().post(0x200, 0, 10 | 500 << 16)  # un WM_MOUSEMOVE sulla barra laterale, come quello di Windows quando
        time.sleep(0.3)                      # una finestra si chiude

    def solo(p, altri):
        """Tutti in vista e scelto solo p. Non col filtro sul PID: 6164 trova anche 26164. La freccia tiene anche
        fermo l'ordine (FREEZE_KEYS)."""
        w = w_()
        w.scegli("processo-prova", [p] + altri)
        w.tasto(HOME)
        for _ in range(12):  # sopra possono restare le righe grigie del caso di prima
            if w.bersagli() == [p.pid]:
                return
            w.tasto(DOWN)
        raise Fermo("il cursore non è sul padre")

    @caso("albero con finestra: il mouse durante l'attesa non annulla i figli, poi si chiede e si termina")
    def famiglia(nome):
        p = avvia(PROVA, "famiglia", "chiude")
        f = discendenti(p, 1)
        solo(p, f)
        w_().con([SHIFT], DEL)
        mouse_fuori()
        time.sleep(2.7)  # oltre CLOSE_WAIT
        chiede = w_().chiedi(1) == 2  # il figlio; il padre si è chiuso da solo
        vivo = f[0].vivo()
        secondo([SHIFT])
        ok(nome, finito(p) and chiede and vivo and finito(f[0]), (chiede, vivo, f[0].vivo()))

    @caso("albero con finestra che non si chiude: il secondo Canc salta l'attesa per tutti, il terzo termina")
    def famiglia_ignora(nome):
        p = avvia(PROVA, "famiglia", "ignora")
        f = discendenti(p, 1)
        solo(p, f)
        w_().con([SHIFT], DEL)
        due = w_().chiedi(1) == 3
        secondo([SHIFT])
        vivi = p.vivo() and f[0].vivo() and w_().chiedi(1) == 3
        secondo([SHIFT])
        ok(nome, due and vivi and finito(p) and finito(f[0]), (due, vivi, p.vivo(), f[0].vivo()))

    @caso("selezione con e senza finestre: il mouse durante l'attesa non annulla nessuno")
    def con_e_senza(nome):
        a, b = avvia(PROVA, "ignora"), avvia(PROVA, "dorme")
        w_().scegli("processo-prova", [a, b])
        w_().tasto(DEL)
        mouse_fuori()
        time.sleep(2.7)
        chiede = w_().chiedi(1) == 3
        secondo()
        ok(nome, chiede and finito(a) and finito(b), (chiede, a.vivo(), b.vivo()))

    @caso("albero con finestra: il mouse sul padre finito lascia la domanda, su un'altra riga la annulla")
    def famiglia_finito(nome):
        p = avvia(PROVA, "famiglia", "chiude")
        f = discendenti(p, 1)
        altro = avvia(PROVA, "dorme")
        solo(p, f + [altro])
        w_().con([SHIFT], DEL)
        finito(p)
        w_().con([SHIFT], DEL)  # salta l'attesa: il padre è già finito e non chiede
        solo_figlio = w_().chiedi(1) == 2
        sul_padre, su_altro = w_().chiedi(11, p.pid), w_().chiedi(11, altro.pid)
        ok(nome, solo_figlio and sul_padre == 2 and su_altro == 1 and f[0].vivo() and altro.vivo(), (solo_figlio, sul_padre, su_altro))

    @caso("albero con finestra: Esc durante l'attesa annulla tutti")
    def famiglia_esc(nome):
        p = avvia(PROVA, "famiglia", "ignora")
        f = discendenti(p, 1)
        solo(p, f)
        w_().con([SHIFT], DEL)
        due = w_().chiedi(1) == 3  # l'attesa è partita davvero
        w_().tasto(ESC)
        time.sleep(2.7)
        ok(nome, due and w_().chiedi(1) == 1 and p.vivo() and f[0].vivo())

    def famiglia_nascosta(modo):
        """Il padre solo in vista (filtro sul suo PID) e scelto, il figlio no. Un PID che sta dentro quello di un altro
        processo mostrerebbe anche lui: allora si riprova con un'altra famiglia."""
        for _ in range(4):
            p = avvia(PROVA, "famiglia", modo)
            f = discendenti(p, 1)
            try:
                w_().scegli(str(p.pid), [p])
                return p, f[0]
            except Fermo:
                p.termina()
                f[0].termina()
        raise Fermo("nessuna famiglia con il figlio nascosto")

    @caso("figlio nascosto: un avviso dice quanti chiedono, e il secondo gesto li termina")
    def nascosto_avviso(nome):
        p, f = famiglia_nascosta("ignora")
        w_().con([SHIFT], DEL)
        prima = w_().chiedi(12)
        time.sleep(2.5)  # oltre CLOSE_WAIT, con l'avviso ancora in vista
        chiede, avviso = w_().chiedi(1) == 3, w_().chiedi(12)
        secondo([SHIFT])
        ok(nome, prima == 1 and chiede and avviso == 2 and finito(p) and finito(f), (prima, chiede, avviso, p.vivo(), f.vivo()))

    @caso("figlio nascosto: se il padre se ne va dalla lista la domanda si annulla, con un avviso")
    def nascosto_annulla(nome):
        p, f = famiglia_nascosta("chiude")
        w_().con([SHIFT], DEL)
        avviso, fine = 1, time.monotonic() + 9  # CLOSE_WAIT, l'ordine fermo dopo i tasti (3 s) e una lettura
        while avviso != 3 and time.monotonic() < fine:
            time.sleep(0.2)
            avviso = w_().chiedi(12)
        nessuna = w_().chiedi(1) == 1
        ok(nome, finito(p) and avviso == 3 and nessuna and f.vivo(), (p.vivo(), avviso, nessuna, f.vivo()))

    def copia_di(nome_exe):
        """Un processo con un nome a scelta: per il blocco non è di prova, quindi un Canc su di lui è rifiutato e si vede."""
        exe = os.path.join(BUILD, nome_exe)
        COPIE.append(exe)
        shutil.copyfile(PROVA, exe)
        return avvia(exe, "dorme")

    @caso("figlio nascosto: annullata la domanda, un Canc non tocca il processo estraneo finché non si fa altro")
    def nascosto_estraneo(nome):
        p, f = famiglia_nascosta("chiude")
        x = copia_di("zqj-%d.exe" % p.pid)  # il filtro sul PID del padre lo trova per nome
        w = w_()
        w.con([SHIFT], DEL)
        avviso, fine = 1, time.monotonic() + 9
        while avviso != 3 and time.monotonic() < fine:
            time.sleep(0.2)
            avviso = w.chiedi(12)
        cursore = w.chiedi(7) - 1
        w.tasto(DEL)
        time.sleep(0.3)
        niente = w.chiedi(1) == 1 and w.chiedi(12) == 3  # né gesto né rifiuto: l'avviso è ancora quello
        w.tasto(HOME)
        w.tasto(DEL)  # il cursore l'ha mosso chi usa la tastiera: il gesto riparte, e qui lo ferma il blocco
        time.sleep(0.3)
        ok(nome, avviso == 3 and cursore == x.pid and niente and w.chiedi(3) == 2 and f.vivo() and x.vivo(),
           (avviso, cursore, x.pid, niente, w.chiedi(3), f.vivo(), x.vivo()))

    @caso("avviso di quanti chiedono: dura quanto la domanda e se ne va con lei")
    def avviso_dura(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        w = w_()
        w.scegli("processo-prova", [a, b])
        w.tasto(DEL)
        time.sleep(3.5)  # oltre i 2,5 s di un avviso
        dura = w.chiedi(12) == 2
        w.chiedi(11, 0)  # il mouse su nessuna riga
        via = w.chiedi(12) == 1 and w.chiedi(1) == 1
        w.tasto(DEL)
        time.sleep(0.3)
        torna = w.chiedi(12) == 2
        w.tasto(ESC)
        ok(nome, dura and via and torna and w.chiedi(12) == 1 and a.vivo() and b.vivo(), (dura, via, torna, w.chiedi(12)))

    @caso("cursore mai mosso: dopo Canc segue il suo processo, anche se un altro sale in cima")
    def cursore_mai_mosso(nome):
        stato["w"].chiudi()
        w = stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1"])  # nessuna freccia ancora
        a = avvia(PROVA, "dorme")
        time.sleep(1.5)  # letto prima di scrivere: la prima riga scelta è quella che c'è mentre si scrive
        w.testo("processo-prova")
        time.sleep(2.5)
        if w.bersagli() != [a.pid]:
            raise Fermo("la prima riga non è il processo di prova")
        w.tasto(DEL)
        time.sleep(0.3)
        chiede = w.chiedi(1) == 2
        w.tasto(ESC)  # senza domanda: qui il cursore non lo riporta actCursorCheck
        copia_di("a-processo-prova.exe")
        time.sleep(3.0)
        ok(nome, chiede and w.chiedi(7) - 1 == a.pid, (chiede, w.chiedi(7) - 1, a.pid))

    @caso("figlio in vista: sparito il padre il cursore va sul figlio che chiede, e Canc termina solo lui")
    def cursore_sul_figlio(nome):
        altri = [avvia(PROVA, "dorme") for _ in range(4)]
        for _ in range(8):
            p = avvia(PROVA, "famiglia", "chiude")
            f = discendenti(p, 1)
            # A nomi uguali l'ordine è per PID: il figlio non dev'essere dove il cursore cadrebbe da solo
            fila = sorted(x.pid for x in altri + [p] + f)
            i = fila.index(p.pid)
            fila.remove(p.pid)
            if fila[min(i, len(fila) - 1)] != f[0].pid:
                break
            p.termina()
            f[0].termina()
        else:
            raise Fermo("il figlio è sempre accanto al padre")
        solo(p, f + altri)
        w_().con([SHIFT], DEL)
        time.sleep(6.0)  # CLOSE_WAIT, l'ordine fermo dopo i tasti e una lettura: la riga del padre non c'è più
        chiede, cursore = w_().chiedi(1) == 2, w_().chiedi(7) - 1
        secondo()
        ok(nome, chiede and cursore == f[0].pid and finito(f[0]) and all(x.vivo() for x in altri),
           (chiede, cursore, f[0].pid, f[0].vivo(), [x.vivo() for x in altri]))

    @caso("cursore su una riga tolta dalla scelta con Ctrl: la domanda resta, e il cursore dov'è")
    def cursore_fuori(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        w = w_()
        w.scegli("processo-prova", [a, b])
        for y in range(400, 60, -10):  # l'ultima riga: dal vuoto sotto la tabella verso l'alto, mai fino all'intestazione
            w.clic(400, y)
            if len(w.bersagli()) == 1:
                break
        else:
            raise Fermo("nessuna riga sotto il clic")
        cursore = w.bersagli()[0]
        scelto, altro = (b, a) if cursore == a.pid else (a, b)
        w.con([CTRL], ord("A"))
        w.clic(400, y, 8)  # MK_CONTROL
        if w.bersagli() != [scelto.pid] or w.chiedi(7) - 1 != cursore:
            raise Fermo("scelta e cursore non sono su due righe diverse")
        w.tasto(DEL)
        time.sleep(2.0)  # una lettura
        chiede, dopo = w.chiedi(1) == 2, w.chiedi(7) - 1
        secondo()
        ok(nome, chiede and dopo == cursore and finito(scelto) and altro.vivo(), (chiede, dopo, cursore, scelto.vivo(), altro.vivo()))

    @caso("processo di prova: sospendi e riprendi")
    def buono_sospendi(nome):
        p = buono("dorme")
        w_().voce(CMD_SUSPEND)
        fermo = p.sospeso()
        time.sleep(1.5)
        w_().scegli("processo-prova", [p])
        w_().voce(CMD_RESUME)
        ok(nome, fermo and not p.sospeso())

    @caso("processo di prova: priorità, affinità, efficienza")
    def buono_prio(nome):
        p = buono("dorme")
        w_().voce(CMD_PRIO_MENU, M_PRIO)
        bassa = p.priorita() == BASSA
        prima = p.affinita()
        w_().voce(CMD_AFF_MENU, M_AFF)
        una_meno = p.affinita() == prima & ~1
        w_().voce(CMD_EFFICIENCY)
        ok(nome, bassa and una_meno and p.efficienza())

    # --- App di avvio e servizi -------------------------------------------------------------------------
    @caso("App di avvio sulle chiavi di prova: Spazio spegne la voce finta")
    def avvio_finte(nome):
        w = w_()
        for _ in range(3):
            w.tasto(ESC)
        w.con([CTRL], ord("3"))
        time.sleep(1.5)
        w.tasto(HOME)
        time.sleep(0.5)
        if w.chiedi(6) != 2:  # nelle chiavi di prova c'è solo la voce finta: se la riga non è quella, niente Spazio
            raise Fermo("la riga delle App di avvio non è la sola voce finta")
        w.tasto(SPACE)
        time.sleep(1.5)
        ok(nome, valore_approvato() is not None)
        w.con([CTRL], ord("1"))
        time.sleep(1.0)

    # Senza il controllo in runSet l'avviso sarebbe «Accesso negato» (il thread) o la voce finta cambierebbe: nessun
    # gesto qui può arrivare alle chiavi vere, perché z-t-dev ha --avvio-prova
    @caso("App di avvio: se chi giudica dice no, Spazio non scrive")
    def avvio_no(nome):
        w = w_()
        for _ in range(3):
            w.tasto(ESC)
        w.con([CTRL], ord("3"))
        time.sleep(1.5)
        w.tasto(HOME)
        time.sleep(0.5)
        if w.chiedi(6) != 2:
            raise Fermo("la riga delle App di avvio non è la sola voce finta")
        prima = valore_approvato()
        segna()
        w.chiedi(8, 1)
        try:
            w.tasto(SPACE)
            time.sleep(1.5)
            ok(nome, valore_approvato() == prima and fermato())
        finally:
            w.chiedi(8, 0)
        w.con([CTRL], ord("1"))
        time.sleep(1.0)

    # --- la riga grigia di un processo finito (prompt 224) -----------------------------------------
    # L'ordine è fermo col mouse sulla tabella (DESIGN §4), e le righe finite restano in grigio. Il mouse vero sotto
    # un'altra finestra, in un punto che cade sulla tabella, non è sulla tabella: la finestra di prova si sposta lì
    # sotto (mai il mouse), si fa un gesto da tastiera che la rimette in pari col mouse, e la riga deve andarsene
    def sotto_il_mouse(w):
        """La finestra di prova con la tabella sotto il mouse vero, coperta dalle altre. False se sopra non c'è niente."""
        pt, o, r = W.POINT(), W.POINT(0, 0), W.RECT()
        U.GetCursorPos(ctypes.byref(pt))
        U.ClientToScreen(w.h, ctypes.byref(o))
        U.GetWindowRect(w.h, ctypes.byref(r))
        U.SetWindowPos(w.h, W.HWND(1), pt.x - 600 - (o.x - r.left), pt.y - 400 - (o.y - r.top), 0, 0, 0x0011)  # NOSIZE
        time.sleep(0.5)
        return U.GetAncestor(U.WindowFromPoint(pt), 2) != w.h  # GA_ROOT

    def grigia(nome, gesto):
        w = w_()
        p = avvia(PROVA, "dorme")
        w.scegli("processo-prova", [p])
        try:
            if not sotto_il_mouse(w):
                ok(nome, False, "non provata: sopra la finestra di prova, dov'è il mouse, non c'è un'altra finestra")
                return
            gesto(w)
            p.termina()
            time.sleep(6.0)  # oltre FREEZE_KEYS (3 s) dall'ultima freccia, e due letture
            n = w.chiedi(9) - 1
            ok(nome, n == 0, "%d righe in grigio" % n)
        finally:
            U.SetWindowPos(w.h, W.HWND(1), 60, 60, 0, 0, 0x0011)

    def menu_e_esc(w):
        w.tasto(APPS)
        time.sleep(0.5)
        w.tasto(ESC)
        time.sleep(0.5)

    def altra_parte(w):
        w.con([CTRL], ord("2"))
        time.sleep(1.0)
        w.con([CTRL], ord("1"))
        time.sleep(1.0)

    def bordo_rilasciato(w):
        """Il bordo della barra laterale preso e rilasciato senza spostarlo, con il rilascio che cade sulla tabella
        (come sopra una finestra che la copre). La pausa lascia arrivare il WM_MOUSELEAVE durante il gesto."""
        w.post(0x201, 1, C["lp"](210, 400))
        w.post(0x200, 1, C["lp"](210, 400))
        time.sleep(0.5)
        w.post(0x202, 0, C["lp"](600, 400))
        time.sleep(0.5)

    @caso("riga grigia: dopo un bordo rilasciato sopra un'altra finestra, se ne va")
    def grigia_bordo(nome):
        grigia(nome, bordo_rilasciato)

    @caso("riga grigia: dopo un menu, col mouse sotto un'altra finestra, se ne va")
    def grigia_menu(nome):
        grigia(nome, menu_e_esc)

    @caso("riga grigia: dopo un cambio di parte, col mouse sotto un'altra finestra, se ne va")
    def grigia_parte(nome):
        grigia(nome, altra_parte)

    # Il rovescio: col mouse davvero sulla tabella l'ordine resta fermo e la riga in grigio (DESIGN §4). La finestra
    # va sopra le altre senza attivarsi, quindi solo a PC libero (fermo da 20 s e senza un'app a schermo intero,
    # chiesto subito prima); il mouse non si muove
    def schermo_libero():
        stato_ = ctypes.c_int()
        ctypes.windll.shell32.SHQueryUserNotificationState(ctypes.byref(stato_))
        return F["libero_s"]() >= 20 and stato_.value not in (2, 3, 4)  # schermo intero, gioco D3D, presentazione

    @caso("riga grigia: col mouse sopra la tabella resta, l'ordine è fermo")
    def grigia_resta(nome):
        w = w_()
        p = avvia(PROVA, "dorme")
        w.scegli("processo-prova", [p])
        try:
            sotto_il_mouse(w)
            if not schermo_libero():
                ok(nome, False, "non provata: il PC è in uso (tasti o mouse da meno di 20 s, o un'app a schermo intero)")
                return
            U.SetWindowPos(w.h, W.HWND(-1), 0, 0, 0, 0, 0x0013)  # HWND_TOPMOST, NOSIZE | NOMOVE | NOACTIVATE
            time.sleep(0.5)
            menu_e_esc(w)
            p.termina()
            time.sleep(6.0)
            n = w.chiedi(9) - 1
            ok(nome, n == 1, "%d righe in grigio" % n)
        finally:
            U.SetWindowPos(w.h, W.HWND(-2), 0, 0, 0, 0, 0x0013)  # HWND_NOTOPMOST
            U.SetWindowPos(w.h, W.HWND(1), 60, 60, 0, 0, 0x0011)

    # --- tastiera e mouse sulla lista (prompt 229) ------------------------------------------------
    def acceso():
        v = valore_approvato()
        return v is None or v[0] == 2

    @caso("interruttore: un doppio clic lo rimette com'era, senza avvisi")
    def interruttore_doppio(nome):
        w = w_()
        for _ in range(3):
            w.tasto(ESC)
        w.con([CTRL], ord("3"))
        time.sleep(1.5)
        w.tasto(HOME)
        if w.chiedi(6) != 2:
            raise Fermo("la riga delle App di avvio non è la sola voce finta")
        punto = w.chiedi(14, 0)
        if not punto:
            raise Fermo("l'interruttore non si trova")
        prima = acceso()
        time.sleep(5.0)  # oltre l'ordine fermo e gli avvisi dei casi di prima
        for m, b in ((0x200, 0), (0x201, 1), (0x202, 0), (0x203, 1), (0x202, 0)):  # tutti insieme: l'esito arriva dopo
            w.post(m, b, punto)
        time.sleep(2.0)
        ok(nome, acceso() == prima and w.chiedi(3, 1) == 1, (prima, acceso(), w.chiedi(3, 1)))
        w.con([CTRL], ord("1"))
        time.sleep(1.0)

    @caso("app di avvio: un valore senza comando non è una voce")
    def avvio_vuoto(nome):
        w = w_()
        for _ in range(3):
            w.tasto(ESC)
        nomi = ("zqj-vuota", "zqj-virgolette", "zqj-piena")  # la terza si vede: dice che la rilettura è arrivata

        def righe(basta):
            fine = time.monotonic() + 8
            while not basta(w.chiedi(30) - 1) and time.monotonic() < fine:
                time.sleep(0.1)
            return w.chiedi(30) - 1

        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, CHIAVE + C["RUN"][len(C["CHIAVE"]):], 0, winreg.KEY_SET_VALUE) as h:
            for n, v in zip(nomi, ("", '""', r"C:\zqj\non-esiste.exe")):
                winreg.SetValueEx(h, n, 0, winreg.REG_SZ, v)
            try:
                w.con([CTRL], ord("3"))
                time.sleep(0.5)  # la parte è cambiata: le righe non sono più quelle dei processi
                visti = righe(lambda n: n > 1)
            finally:
                for n in nomi:
                    winreg.DeleteValue(h, n)
        w.con([CTRL], ord("1"))
        time.sleep(1.0)
        w.con([CTRL], ord("3"))  # riletta senza i valori di questo caso
        time.sleep(0.5)
        dopo = righe(lambda n: n == 1)
        w.con([CTRL], ord("1"))
        time.sleep(1.0)
        ok(nome, visti == 2 and dopo == 1, (visti, dopo))

    @caso("Apri percorso su Registry: Windows dà un nome e non un file, si avvisa e basta")
    def percorso_nome(nome):
        w = w_()
        for _ in range(3):
            w.tasto(ESC)
        w.testo("Registry")
        time.sleep(2.0)
        w.tasto(HOME)
        riga = subprocess.run(["tasklist", "/fo", "csv", "/nh", "/fi", "imagename eq Registry"], capture_output=True, text=True, errors="replace").stdout
        pid = int(riga.split('","')[1]) if '","' in riga else 0
        if not pid or w.chiedi(7) - 1 != pid:
            raise Fermo("il cursore non è su Registry")
        w.con([CTRL], ENTER)
        time.sleep(0.3)
        testo = "".join(iter(lambda c=iter(range(200)): chr(w.chiedi(28, next(c))), "\0"))
        w.tasto(ESC)
        ok(nome, testo == "Nessun percorso per Registry", testo)

    @caso("Canc: se la riga se ne va da sola, il secondo Canc non chiede alla riga accanto")
    def canc_accanto(nome):
        a, b = avvia(PROVA, "chiude"), avvia(PROVA, "ignora")
        w = w_()
        solo(a, [b])
        time.sleep(5.0)  # oltre FREEZE_KEYS: la riga finita se ne va alla lettura dopo
        if w.bersagli() != [a.pid]:
            raise Fermo("il Canc non andrebbe alla sola riga che si chiude")
        w.tasto(DEL)
        fine = time.monotonic() + 6
        while w.chiedi(7) - 1 != b.pid and time.monotonic() < fine:
            time.sleep(0.02)
        if w.chiedi(7) - 1 != b.pid:
            raise Fermo("il cursore non è arrivato sulla riga accanto")
        w.tasto(DEL)  # il Canc dato per saltare l'attesa
        time.sleep(0.3)
        ignorato = w.chiedi(1) == 1 and b.vivo()
        time.sleep(1.2)
        if w.chiedi(7) - 1 != b.pid:
            raise Fermo("il cursore non è sulla riga accanto")
        w.tasto(DEL)
        time.sleep(1.0)
        ancora = w.chiedi(1) == 1 and b.vivo()
        w.tasto(HOME)
        time.sleep(0.4)
        w.tasto(DEL)
        time.sleep(1.0)
        ok(nome, ignorato and ancora and w.chiedi(1) == 2 and b.vivo(), (ignorato, ancora, w.chiedi(1), b.vivo()))
        w.tasto(ESC)

    @caso("Canc su due righe: tolta la domanda col mouse, la riga finita che se ne va non ferma il Canc sull'altra")
    def canc_dopo_mouse(nome):
        time.sleep(5.0)  # le righe grigie del caso prima se ne vanno: qui se ne conta una sola
        a, b = avvia(PROVA, "chiude"), avvia(PROVA, "ignora")
        w = w_()
        w.scegli("processo-prova", [a, b])
        w.tasto(HOME)
        for _ in range(12):
            if w.chiedi(7) - 1 == b.pid:
                break
            w.tasto(DOWN)
        w.con([CTRL], ord("A"))  # la freccia tiene fermo l'ordine: a, finita, resta in grigio
        if sorted(w.bersagli()) != sorted((a.pid, b.pid)) or w.chiedi(7) - 1 != b.pid:
            raise Fermo("il Canc non andrebbe alle due righe, col cursore su quella che resta")
        w.tasto(DEL)
        fine = time.monotonic() + 2.8
        while w.chiedi(11, b.pid) != 2 and time.monotonic() < fine:
            time.sleep(0.02)
        grigie = w.chiedi(9)
        via = w.chiedi(11, 0) if grigie == 2 else 0  # il mouse esce: la domanda si annulla
        if grigie != 2 or via != 1:
            raise Fermo("la riga finita non è in grigio, o la domanda non si annulla: grigie+1 %s, annullata %s, a %s, b %s, conferma %s" % (grigie, via, a.vivo(), b.vivo(), w.chiedi(1)))
        fine = time.monotonic() + 5
        while w.chiedi(9) != 1 and time.monotonic() < fine:
            time.sleep(0.02)
        w.tasto(DEL)
        time.sleep(0.3)
        ok(nome, w.chiedi(9) == 1 and w.chiedi(1) == 2 and b.vivo(), (w.chiedi(9), w.chiedi(1), b.vivo()))
        w.tasto(ESC)

    @caso("Chiudi l'albero: tolta la domanda col mouse, sul figlio dov'è andato il cursore Canc non agisce")
    def canc_figlio_dopo_mouse(nome):
        p = avvia(PROVA, "famiglia", "chiude")
        f = discendenti(p, 1)[0]
        solo(p, [f])
        time.sleep(5.0)  # oltre FREEZE_KEYS: il padre finito se ne va subito
        w = w_()
        w.con([SHIFT], DEL)
        fine = time.monotonic() + 5
        while not (w.chiedi(11, f.pid) == 2 and w.chiedi(7) - 1 == f.pid) and time.monotonic() < fine:
            time.sleep(0.02)
        if w.chiedi(7) - 1 != f.pid or w.chiedi(11, 0) != 1:
            raise Fermo("il cursore non è sul figlio, o la domanda non si annulla")
        time.sleep(1.2)  # una lettura
        niente = niente_scelto()
        ok(nome, niente and f.vivo(), (niente, w.chiedi(1), f.vivo()))
        w.tasto(ESC)

    def scrivi_impostazioni(testo):
        with open(os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt"), "w", encoding="utf-8", newline="\r\n") as f:
            f.write(testo)

    def accanto(modo, va_bene):
        """Un processo di prova in più, con un PID che lo mette nell'elenco (a pari CPU ordinato per PID) dove serve."""
        for _ in range(40):
            c = avvia(PROVA, modo)
            if va_bene(c.pid):
                return c
            c.termina()
        raise Fermo("nessun PID nel posto che serve")

    @caso("Canc su due righe: finite una dopo l'altra, il Canc dopo non chiede a una riga non scelta")
    def canc_due(nome):
        due_righe(nome, False)

    @caso("Canc su due righe: finita l'ultima prima di una lettura, il Canc dopo non chiede a una riga non scelta")
    def canc_due_subito(nome):
        due_righe(nome, True)

    def due_righe(nome, subito):
        a, b = avvia(PROVA, "chiude"), avvia(PROVA, "dorme")
        w = w_()
        w.scegli("processo-prova", [a, b])
        for _ in range(2):  # il cursore su quella che si chiude per prima, la scelta su tutte e due
            if w.chiedi(7) - 1 != a.pid:
                w.tasto(DOWN)
        w.con([CTRL], ord("A"))
        # Finita a, il cursore passa alla riga dopo (o all'ultima): dev'essere c, non b
        c = accanto("ignora", lambda p: (a.pid < p < b.pid) if a.pid < b.pid else p > b.pid)
        time.sleep(5.0)  # oltre FREEZE_KEYS
        if sorted(w.bersagli()) != sorted((a.pid, b.pid)) or w.chiedi(7) - 1 != a.pid:
            raise Fermo("il Canc non andrebbe alle due righe scelte, col cursore sulla prima che si chiude")
        w.tasto(DEL)
        fine = time.monotonic() + 1.9  # entro CLOSE_WAIT
        while w.chiedi(7) - 1 == a.pid and time.monotonic() < fine:
            time.sleep(0.02)
        if w.chiedi(7) - 1 != c.pid or w.chiedi(1) != 2:
            raise Fermo("il cursore non è passato alla riga non scelta mentre l'altra aspetta")
        b.termina()
        if subito:
            w.tasto(DEL)  # salta l'attesa: b è già finita, anche se la lettura non l'ha vista
            if w.chiedi(1) != 1:
                raise Fermo("una riga aspetta ancora")
        fine = time.monotonic() + 4
        while w.bersagli() and time.monotonic() < fine:  # finite le due scelte, non resta nessun bersaglio
            time.sleep(0.02)
        if w.bersagli() or w.chiedi(7) - 1 != c.pid:
            raise Fermo("la seconda riga non se n'è andata: bersagli %s, cursore %d, atteso %d" % (w.bersagli(), w.chiedi(7) - 1, c.pid))
        niente = niente_scelto()  # il Canc dato per saltare l'attesa
        ok(nome, niente and c.vivo(), (niente, w.chiedi(1), c.vivo(), avviso()))
        w.tasto(ESC)

    @caso("Canc su una riga scelta dopo: la riga finita prima se ne va e non lo ferma")
    def canc_scelto_dopo(nome):
        a, b = avvia(PROVA, "chiude"), avvia(PROVA, "ignora")
        w = w_()
        solo(a, [b])  # la freccia tiene fermo l'ordine: la riga finita resta in grigio
        w.tasto(DEL)
        time.sleep(1.2)
        w.tasto(HOME)
        for _ in range(12):
            if w.chiedi(7) - 1 == b.pid:
                break
            w.tasto(DOWN)
        grigia = w.chiedi(9) > 1
        fine = time.monotonic() + 6
        while w.chiedi(9) > 1 and time.monotonic() < fine:  # la riga grigia se ne va
            time.sleep(0.02)
        if not grigia or w.chiedi(9) != 1 or w.bersagli() != [b.pid]:
            raise Fermo("la riga finita non se n'è andata, o il cursore non è sull'altra")
        w.tasto(DEL)
        time.sleep(0.3)
        ok(nome, w.chiedi(1) == 2 and b.vivo(), (w.chiedi(1), b.vivo()))
        w.tasto(ESC)

    @caso("filtro di una colonna che nasconde la riga del cursore: il cursore va alla prima, come in [z]f")
    def filtro_nasconde(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        c = accanto("ignora", lambda p: p > max(a.pid, b.pid))  # l'ultima: dallo stesso posto si finirebbe sulla seconda
        stato["w"].chiudi()
        scrivi_impostazioni(C["IMPOSTAZIONI"].replace("colonne=pid\n", "colonne=pid,tipo\n", 1))
        w = stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1"])
        scrivi_impostazioni(C["IMPOSTAZIONI"])  # per le finestre dopo
        w.scegli("processo-prova", [a, b, c])
        for _ in range(12):
            if w.chiedi(7) - 1 == c.pid:
                break
            w.tasto(DOWN)
        x = w.chiedi(14, 3)
        if w.chiedi(7) - 1 != c.pid or not x:
            raise Fermo("il cursore non è sulla terza riga, o la colonna Tipo non si vede")
        w.post(0x200, 0, x)  # l'imbuto compare col mouse sulla colonna
        time.sleep(0.3)
        w.clic(x & 0xFFFF, x >> 16)
        for voce in range(1, 4):  # un valore alla volta: resta solo quello dei due «dorme»
            for _ in range(voce if voce == 1 else 1):
                w.tasto(DOWN)
            w.tasto(ENTER)
            time.sleep(0.3)
            righe = w.chiedi(7) - 1
            if righe in (a.pid, b.pid):
                break
            w.tasto(ENTER)  # non era lui: si toglie
            time.sleep(0.3)
        w.tasto(ESC)  # il menu del filtro resta aperto dopo la spunta: Canc andrebbe a lui
        niente = niente_scelto()
        ok(nome, righe == min(a.pid, b.pid) and niente, (righe, a.pid, b.pid, c.pid, niente, w.chiedi(1), avviso()))
        for _ in range(4):
            w.tasto(ESC)

    @caso("Esc nel filtro: il cursore resta sul suo processo")
    def esc_cursore(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        w = w_()
        w.scegli("processo-prova", [a, b])
        w.tasto(HOME)
        w.tasto(DOWN)
        su = w.chiedi(7) - 1
        w.tasto(ESC)
        time.sleep(1.0)
        dopo = w.chiedi(7) - 1
        w.testo("processo-prova")
        time.sleep(1.0)
        scritto = w.chiedi(7) - 1
        # Con l'ordine fermo dai tasti i due non stanno per forza in ordine di PID: la prima è quella che si vede
        prima = next((p for p in (w.chiedi(50, i) - 1 for i in range(8)) if p in (a.pid, b.pid)), 0)
        ok(nome, su in (a.pid, b.pid) and dopo == su and scritto == prima, (su, dopo, scritto, prima))
        w.tasto(ESC)

    @caso("Esc nel filtro col cursore mai mosso: resta sul processo che aveva")
    def esc_mai_mosso(nome):
        stato["w"].chiudi()
        w = stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1"])  # nessuna freccia né clic ancora
        a = avvia(PROVA, "dorme")
        w.testo("processo-prova")
        time.sleep(2.5)
        su = w.chiedi(7) - 1
        w.tasto(ESC)
        time.sleep(2.0)  # oltre una lettura: il cursore non deve tornare in cima
        ok(nome, su == a.pid and w.chiedi(7) - 1 == a.pid, (a.pid, su, w.chiedi(7) - 1))

    @caso("cursore del mouse: la mano sul totale e il bordo valgono al primo movimento, le voci hanno la freccia")
    def cursore_mouse(nome):
        w = w_()
        for _ in range(3):
            w.tasto(ESC)
        w.post(0x200, 0, C["lp"](700, 400))  # il mouse in mezzo alla lista: l'hover non è sulla barra
        time.sleep(0.3)
        totale, voce = w.chiedi(14, 1), w.chiedi(14, 2)
        if not totale or not voce:
            raise Fermo("la barra laterale non si trova")
        sul_totale, sulla_voce = w.chiedi(13, totale), w.chiedi(13, voce)
        bordo = next((x for x in range(150, 260) if w.chiedi(13, C["lp"](x, 400)) == 3), None)
        ok(nome, sul_totale == 2 and sulla_voce == 1 and bordo is not None, (sul_totale, sulla_voce, bordo))

    # --- pannello di dettaglio, tooltip e caricamento (prompt 230) -------------------------------
    def con_pannello(args=(), impostazioni=None, **ambiente):
        """La finestra con il pannello di dettaglio (o le impostazioni date) e le variabili d'ambiente per la build
        di prova; poi il file delle impostazioni torna com'era."""
        stato["w"].chiudi()
        scrivi_impostazioni(impostazioni or C["IMPOSTAZIONI"].replace("dettaglio=0", "dettaglio=1"))
        os.environ.update(ambiente)
        try:
            w = stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1", *args])
        finally:
            for k in ambiente:
                os.environ.pop(k, None)
            scrivi_impostazioni(C["IMPOSTAZIONI"])
        return w

    def nega_la_lettura(p):
        """Il processo di prova non si apre più per leggerlo (PROCESS_QUERY_*): è un processo nostro, e l'handle della
        prova, aperto prima, resta."""
        A = ctypes.windll.advapi32
        A.ConvertStringSecurityDescriptorToSecurityDescriptorW.argtypes = [W.LPCWSTR, W.DWORD, ctypes.POINTER(ctypes.c_void_p), ctypes.c_void_p]
        A.SetKernelObjectSecurity.argtypes = [W.HANDLE, W.DWORD, ctypes.c_void_p]
        sd = ctypes.c_void_p()
        if not (A.ConvertStringSecurityDescriptorToSecurityDescriptorW("D:(D;;0x1400;;;WD)(A;;0x1FFFFF;;;WD)", 1, ctypes.byref(sd), None)
                and A.SetKernelObjectSecurity(p.h, 4, sd)):
            raise Fermo("il processo di prova non si chiude alla lettura")

    def aspetta(fn, secondi=6.0):
        fine = time.monotonic() + secondi
        while True:
            v = fn()
            if v or time.monotonic() > fine:
                return v
            time.sleep(0.2)

    @caso("tooltip di un processo che non si apre: dice «Accesso negato»")
    def tooltip_negato(nome):
        aperto, chiuso = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        nega_la_lettura(chiuso)
        time.sleep(1.5)  # una lettura
        w = w_()
        visti = aspetta(lambda: w.chiedi(15, chiuso.pid))
        ok(nome, visti == 2 and aspetta(lambda: w.chiedi(15, aperto.pid)) == 1, (visti, w.chiedi(15, aperto.pid)))

    @caso("bordo del pannello: segue il mouse senza salti, Esc annulla, il doppio clic rimette la larghezza")
    def bordo_pannello(nome):
        w = con_pannello()
        punto = w.chiedi(16, 0)
        if not punto:
            raise Fermo("il pannello di dettaglio non si vede")
        x, y = punto & 0xFFFF, punto >> 16
        prima = w.chiedi(16, 1)

        def trascina(dx, esc=False):
            p = w.chiedi(16, 0)
            x, y = p & 0xFFFF, p >> 16
            w.post(0x200, 0, p)
            w.post(0x201, 1, p)
            w.post(0x200, 1, C["lp"](x + dx, y))
            time.sleep(0.4)
            if esc:
                w.tasto(ESC)
            w.post(0x202, 0, C["lp"](x + dx, y))
            time.sleep(0.4)
            return w.chiedi(16, 1)

        largo = trascina(-60)
        annullato = trascina(-40, esc=True)
        p = w.chiedi(16, 0)
        for m, b in ((0x201, 1), (0x202, 0), (0x203, 1), (0x202, 0)):
            w.post(m, b, p)
        time.sleep(0.5)
        rimesso = w.chiedi(16, 1)
        ok(nome, prima == 320 and largo == 380 and annullato == 380 and rimesso == 320, (prima, largo, annullato, rimesso))

    @caso("pannello di dettaglio: le righe troncate dicono il testo intero nel tooltip")
    def troncati(nome):
        lunga = " ".join(["parametro"] * 200)
        p = avvia(PROVA, "dorme", lunga)
        w = con_pannello()
        w.scegli("processo-prova", [p])
        time.sleep(1.5)

        def lunghi():
            n = w.chiedi(17, 0)
            return [w.chiedi(18, w.chiedi(17, i + 1)) for i in range(n)]

        lette = aspetta(lambda: [v for v in lunghi() if v > len(lunga)])
        # Una riga di comando che a capo non sta nella finestra in altezza: il tooltip si ferma prima
        enorme = " ".join(["parametro"] * 390)
        p.termina()
        q = avvia(PROVA, "dorme", enorme)
        w.scegli("processo-prova", [q])
        time.sleep(1.5)
        ferma = aspetta(lambda: [v for v in lunghi() if 1000 < v < len(enorme)])
        ok(nome, bool(lette) and bool(ferma), (w.chiedi(17, 0), lette, lunghi()))

    @caso("App di avvio e Servizi dicono «caricamento…» finché la prima lettura non è arrivata")
    def caricamento(nome):
        w = con_pannello(impostazioni=C["IMPOSTAZIONI"], ZF_LENTO="7000")
        w.con([CTRL], ord("2"))
        time.sleep(0.6)
        servizi = w.chiedi(19)
        w.con([CTRL], ord("3"))
        time.sleep(0.6)
        avvio = w.chiedi(19)
        dopo = aspetta(lambda: w.chiedi(19) == 1, 12.0)
        ok(nome, servizi == 2 and avvio == 2 and dopo, (servizi, avvio, dopo))
        w.con([CTRL], ord("1"))
        time.sleep(1.0)

    # --- letture, cache e riapertura (prompt 231) -------------------------------------------------
    @caso("contatori della GPU che non si aprono: lo dice il registro")
    def gpu_guasta(nome):
        da = os.path.getsize(LOG) if os.path.exists(LOG) else 0
        con_pannello(args=["--parte=prestazioni"], ZF_PDH_GUASTO="1")

        def scritto():
            with open(LOG, "rb") as f:
                f.seek(da)
                return "GPU: contatori non aperti" in f.read().decode("utf-8", "replace")

        ok(nome, aspetta(scritto, 10.0))

    @caso("dischi e rete che non si leggono più: I/O e Rete tornano «non ancora»")
    def totali_fermi(nome):
        w = con_pannello()
        letti = aspetta(lambda: w.chiedi(21) == 4, 10.0)
        w.chiedi(20, 1)
        try:
            time.sleep(3.0)  # qualche giro senza valore: resta quello di prima
            tenuti = w.chiedi(21) == 4
            vuoti = aspetta(lambda: w.chiedi(21) == 1, 16.0) and w.chiedi(23) == 1  # totali e grafici
        finally:
            w.chiedi(20, 0)
        tornati = aspetta(lambda: w.chiedi(21) == 4, 10.0)
        ok(nome, letti and tenuti and vuoti and tornati, (letti, tenuti, vuoti, tornati))

    @caso("«Cerco chi lo tiene aperto…»: l'anello dura almeno un giro")
    def anello(nome):
        w = con_pannello(impostazioni=C["IMPOSTAZIONI"].replace("animazioni=0", "animazioni=1"))
        w.testo(PROVA)
        inizio = None
        fine = time.monotonic() + 6
        while time.monotonic() < fine:
            v = w.chiedi(22)
            if inizio is None and v == 11:
                inizio = time.monotonic()
            elif inizio is not None and v != 11:
                break
            time.sleep(0.01)
        durata = 0 if inizio is None else time.monotonic() - inizio
        # SPIN_PERIOD è 0,9 s (con animazioni=0 l'anello non ha un minimo). La ricerca da sola deve durare molto meno,
        # o il caso passerebbe anche senza l'attesa
        cercato = w.chiedi(24) - 1
        ok(nome, durata >= 0.8 and w.chiedi(22) == 12 and cercato < 500, (round(durata, 3), w.chiedi(22), cercato))
        w.tasto(ESC)

    # --- un handle che non risponde (prompt 232) ---------------------------------------------------
    # "blocca" tiene una cartella letta da un ReadDirectoryChangesW sincrono: chi ne chiede il nome aspetta finché
    # il processo vive. Il processo si chiude comunque alla fine del caso (il giro qui sotto), e con lui la domanda
    def bloccante():
        """La cartella bloccata e il processo che la blocca, con il tempo di entrare nella lettura."""
        d = tempfile.mkdtemp(prefix="zt-blocca-", dir=vuota_dir)
        p = avvia(PROVA, "blocca", d)
        time.sleep(0.5)
        return d, p

    @caso("un handle che non risponde: il dettaglio arriva lo stesso e dice che ne manca uno")
    def nome_dettaglio(nome):
        _, p = bloccante()
        w = con_pannello(impostazioni=C["IMPOSTAZIONI"].replace("dettaglio=0", "dettaglio=1\nfile_aperti=1"))
        w.scegli("processo-prova", [p])
        aspetta(lambda: w.chiedi(25) != 0, 8.0)
        v = w.chiedi(25)
        ok(nome, v & 1 and v & 2 and v >> 2 >= 1, v)  # letti, ne manca uno, gli altri (la cartella di lavoro) ci sono
        # Il thread non è fermo: il dettaglio di un altro processo arriva
        q = avvia(FINTO, "dorme")
        time.sleep(1.5)
        w.scegli("zqj-finto", [q])
        aspetta(lambda: w.chiedi(25) != 0, 8.0)
        v = w.chiedi(25)
        ok("un handle che non risponde: il dettaglio di un altro processo arriva, senza mancanze", v & 1 and not v & 2, v)
        # [z]t stesso ha la copia su cui il thread è fermo: il suo dettaglio non la richiede
        prima = w.chiedi(27)
        w.scegli("z-t-dev", [w.io])
        aspetta(lambda: w.chiedi(25) != 0, 8.0)
        v = w.chiedi(25)
        ok("un handle che non risponde: il dettaglio di [z]t non richiede la sua copia", v & 2 and w.chiedi(27) == prima, (v, prima, w.chiedi(27)))

    @caso("file aperti: un percorso oltre 1024 caratteri c'è nell'elenco")
    def nome_lungo(nome):
        radice = tempfile.mkdtemp(prefix="zt-lungo-", dir=vuota_dir)
        d = "\\\\?\\" + os.path.join(os.path.abspath(radice), *["c" * 200] * 6)
        os.makedirs(d)
        try:
            with open(os.path.join(d, "lungo.txt"), "w") as f:
                h = msvcrt.get_osfhandle(f.fileno())
                os.set_handle_inheritable(h, True)
                si = subprocess.STARTUPINFO(lpAttributeList={"handle_list": [h]})
                visti = []
                w = con_pannello(impostazioni=C["IMPOSTAZIONI"].replace("dettaglio=0", "dettaglio=1\nfile_aperti=1"))
                for extra in ({}, {"startupinfo": si}):  # senza il file, poi con il file ereditato
                    popen = subprocess.Popen([PROVA, "dorme"], creationflags=0x08000000, **extra)
                    p = Proc.apri(popen.pid)
                    p.popen = popen
                    w.scegli("processo-prova", [p])  # non il PID nel filtro: 660 trova anche 23660
                    aspetta(lambda: w.chiedi(25) != 0, 8.0)
                    visti.append(w.chiedi(25))
                    p.termina()
                    popen.wait(10)  # finché non è finito tiene il file, e la cartella non si toglie
            ok(nome, visti[0] & 1 and visti[1] == visti[0] + 4, visti)
        finally:
            shutil.rmtree("\\\\?\\" + os.path.abspath(radice))

    @caso("un handle che non risponde: chi tiene aperto la cartella arriva, e la finestra si chiude")
    def nome_cerca(nome):
        d, _ = bloccante()
        popen = subprocess.Popen([PROVA, "dorme"], cwd=d, creationflags=0x08000000)
        q = Proc.apri(popen.pid)  # finisce col caso, come gli altri; la sua cartella di lavoro è il suo handle
        q.popen = popen
        time.sleep(0.5)
        w = con_pannello()
        fermi = []  # gli handle fermi dopo ogni giro: il secondo non richiede quello, e non se ne aggiunge un altro
        for giro in ("primo", "secondo"):
            w.tasto(ESC)
            w.tasto(ESC)
            aspetta(lambda: w.chiedi(26) < 1000, 12.0)  # l'avviso del giro prima non conta
            w.testo(d)
            aspetta(lambda: w.chiedi(22) == 12, 8.0)
            stato_ricerca, v = w.chiedi(22), w.chiedi(26)
            ok("un handle che non risponde: la ricerca (%s giro) trova chi ha la cartella e dice che ce ne possono essere altri" % giro,
               stato_ricerca == 12 and v == 1002, (stato_ricerca, v, w.chiedi(24)))
            fermi.append(w.chiedi(27) - 1)
        ok("un handle che non risponde: cercato di nuovo non si richiede", fermi[0] >= 1 and fermi[1] == fermi[0], fermi)
        U.PostMessageW(w.h, 0x0010, 0, 0)  # WM_CLOSE, con il thread abbandonato ancora fermo
        ok(nome, aspetta(lambda: w.p.poll() is not None, 8.0))

    # --- un'azione tocca solo la riga scelta (prompt 236) ------------------------------------------
    def avviso():
        return "".join(iter(lambda c=iter(range(200)): chr(w_().chiedi(28, next(c))), "\0"))

    def fresca(args=(), exe=ZT):
        """Una finestra nuova, senza frecce né clic ancora."""
        stato["w"].chiudi()
        stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1", *args], exe)
        return stato["w"]

    def niente_scelto():
        """Canc non chiede a nessuno, non chiude e dice di scegliere."""
        w = w_()
        w.tasto(DEL)
        time.sleep(0.4)
        return w.chiedi(1) == 1 and "Scegli" in avviso()

    @caso("bersaglio: cursore mai mosso, Canc non fa niente e avvisa")
    def b_mai_mosso(nome):
        a = avvia(PROVA, "dorme")
        w = fresca(["--filtro=processo-prova"])  # il filtro arriva dall'esterno: nessuno l'ha scritto
        time.sleep(2.0)
        niente = niente_scelto()
        ok(nome, niente and a.vivo() and w.chiedi(53) == 1, (niente, w.chiedi(1), w.chiedi(53), a.vivo()))

    @caso("bersaglio: la riga scelta finisce, Canc sulla vicina non fa niente, una freccia la sceglie")
    def b_finita(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        w = w_()
        solo(a, [b])
        a.termina()
        time.sleep(6.0)  # oltre FREEZE_KEYS e due letture
        if w.chiedi(7) - 1 != b.pid:
            raise Fermo("il cursore non è sulla vicina")
        niente = niente_scelto() and b.vivo()
        time.sleep(1.5)  # il blocco non scade
        dopo = niente_scelto() and b.vivo()
        w.tasto(HOME)
        time.sleep(0.4)
        w.tasto(DEL)
        time.sleep(0.4)
        ok(nome, niente and dopo and w.chiedi(1) == 2 and b.vivo(), (niente, dopo, w.chiedi(1), b.vivo()))
        w.tasto(ESC)

    @caso("bersaglio: un clic sul gruppo chiude la riga scelta, la riga dopo non è scelta")
    def b_gruppo(nome):
        stato["w"].chiudi()
        scrivi_impostazioni(C["IMPOSTAZIONI"].replace("gruppo=nessuno", "gruppo=app", 1))
        w = stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1"])
        scrivi_impostazioni(C["IMPOSTAZIONI"])
        x, y = copia_di("zqj-a.exe"), copia_di("zqj-b.exe")
        w.scegli("zqj-", [x, y])
        w.tasto(HOME)
        time.sleep(0.4)
        if w.bersagli() != [x.pid]:
            raise Fermo("il cursore non è sulla riga del primo gruppo")
        pt = w.chiedi(32, 0)
        if not pt:
            raise Fermo("l'intestazione del primo gruppo non si vede")
        w.clic(pt & 0xFFFF, pt >> 16)
        time.sleep(0.4)
        cursore, quanti = w.chiedi(7) - 1, w.chiedi(53) - 1
        niente = niente_scelto()
        ok(nome, cursore == y.pid and quanti == 0 and niente and x.vivo() and y.vivo(), (cursore, y.pid, quanti, niente))

    @caso("bersaglio: scritto il filtro, la prima riga è scelta e l'ordine resta fermo")
    def b_filtro(nome):
        a = avvia(PROVA, "dorme")
        w = fresca()
        w.testo("processo-prova")
        time.sleep(1.2)
        if w.bersagli() != [a.pid]:
            raise Fermo("la prima riga non è il processo di prova")
        primo = copia_di("a-processo-prova.exe")  # per nome sta in cima
        time.sleep(1.3)  # dentro FREEZE_KEYS dalla scrittura
        fermo = w.chiedi(50, 0) - 1 == a.pid and w.bersagli() == [a.pid]
        time.sleep(3.5)  # l'ordine si sblocca, il cursore segue il suo processo
        segue = w.chiedi(50, 0) - 1 == primo.pid and w.bersagli() == [a.pid]
        w.tasto(DEL)
        time.sleep(0.4)
        ok(nome, fermo and segue and w.chiedi(1) == 2 and a.vivo(), (fermo, segue, w.chiedi(1)))
        w.tasto(ESC)

    @caso("bersaglio: riordino con un clic sull'intestazione, la riga scelta resta scelta")
    def b_riordino(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        w = w_()
        solo(a, [b])
        pt = w.chiedi(44, 0)
        w.clic(pt & 0xFFFF, pt >> 16)
        time.sleep(0.4)
        ok(nome, w.bersagli() == [a.pid] and w.chiedi(7) - 1 == a.pid, (w.bersagli(), a.pid, b.pid))
        w.clic(pt & 0xFFFF, pt >> 16)  # l'ordine di prima

    @caso("bersaglio: Ctrl+clic toglie l'ultima scelta, Canc non fa niente")
    def b_ctrl(nome):
        a = avvia(PROVA, "dorme")
        w = fresca(["--filtro=processo-prova"])  # nessuna riga scelta: il clic deve cadere sulla riga
        time.sleep(1.5)
        for y in range(400, 60, -10):  # da sotto: la prima riga che si incontra, non l'intestazione
            w.clic(400, y)
            if w.bersagli() == [a.pid]:
                break
        else:
            raise Fermo("nessuna riga sotto il clic")
        time.sleep(0.5)
        w.clic(400, y, 8)  # MK_CONTROL
        niente = niente_scelto()
        ok(nome, niente and a.vivo(), (niente, w.chiedi(53), w.chiedi(1)))

    @caso("bersaglio: cambio di parte, ogni tabella tiene la sua scelta e il cursore mai mosso resta in cima")
    def b_parti(nome):
        a = avvia(PROVA, "dorme")
        w = fresca(["--filtro=processo-prova"])
        w.con([CTRL], ord("2"))
        time.sleep(1.5)
        w.tasto(DOWN)
        w.con([CTRL], ord("1"))
        primo = copia_di("a-processo-prova.exe")
        time.sleep(5.0)  # oltre FREEZE_KEYS dalla freccia e una lettura
        in_cima = w.chiedi(7) - 1 == primo.pid
        w.tasto(HOME)
        w.con([CTRL], ord("2"))
        time.sleep(1.0)
        w.con([CTRL], ord("1"))
        time.sleep(0.5)
        scelta = w.bersagli() == [primo.pid]
        ok(nome, in_cima and scelta, (in_cima, w.chiedi(7) - 1, primo.pid, a.pid, scelta))

    @caso("bersaglio: Servizi e App di avvio mai mossi non hanno righe per le azioni")
    def b_altre_parti(nome):
        w = fresca()
        w.con([CTRL], ord("2"))
        time.sleep(2.0)
        servizi_vuoto = w.chiedi(53) == 1
        w.tasto(DOWN)
        time.sleep(0.4)
        servizi_scelto = w.chiedi(53) == 2
        try:
            winreg.DeleteValue(winreg.OpenKey(winreg.HKEY_CURRENT_USER, APPROVATE, 0, winreg.KEY_SET_VALUE), "zqj-finta")
        except FileNotFoundError:
            pass
        w.con([CTRL], ord("3"))
        time.sleep(1.5)
        avvio_vuoto = w.chiedi(53) == 1
        if w.chiedi(6) != 2 and not avvio_vuoto:
            raise Fermo("la riga delle App di avvio non è la sola voce finta")
        w.tasto(SPACE)  # con chiavi di prova: senza la correzione scrive solo la voce finta
        time.sleep(1.0)
        non_scritta = valore_approvato() is None and "Scegli" in avviso()
        w.tasto(HOME)
        time.sleep(0.4)
        w.tasto(SPACE)
        time.sleep(1.0)
        scritta = valore_approvato() is not None
        ok(nome, servizi_vuoto and servizi_scelto and avvio_vuoto and non_scritta and scritta,
           (servizi_vuoto, servizi_scelto, avvio_vuoto, non_scritta, scritta))

    @caso("bersaglio: il collegamento al padre nel pannello sceglie la riga d'arrivo")
    def b_collegamento(nome):
        p = avvia(PROVA, "albero")
        f = discendenti(p, 2)
        stato["w"].chiudi()
        scrivi_impostazioni(C["IMPOSTAZIONI"].replace("dettaglio=0", "dettaglio=1", 1))
        w = stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1"])
        scrivi_impostazioni(C["IMPOSTAZIONI"])
        figlio = f[0]
        w.scegli("processo-prova", [p] + f)
        w.tasto(HOME)
        for _ in range(8):
            if w.chiedi(7) - 1 == figlio.pid:
                break
            w.tasto(DOWN)
        time.sleep(1.5)
        pt = w.chiedi(54, 0)
        if not pt:
            raise Fermo("nessun collegamento a un processo nel pannello")
        w.clic(pt & 0xFFFF, pt >> 16)
        time.sleep(0.5)
        arrivo = w.chiedi(7) - 1
        ok(nome, arrivo != figlio.pid and w.bersagli() == [arrivo], (arrivo, figlio.pid, w.bersagli()))

    @caso("bersaglio: un PID scritto nel filtro toglie le righe scelte, e il bersaglio è la prima che si vede")
    def b_pid(nome):
        a, c = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        b = accanto("dorme", lambda p: str(p) not in str(a.pid) and str(p) not in str(c.pid))
        time.sleep(0.5)
        w = fresca()
        w.scegli("processo-prova", [a, b, c])
        w.tasto(ESC)
        w.testo(str(b.pid))
        time.sleep(0.5)
        prima, visti = w.chiedi(50, 0) - 1, w.bersagli()
        ok(nome, visti == [prima] and a.pid not in visti and c.pid not in visti, (a.pid, b.pid, c.pid, prima, visti))

    @caso("bersaglio: «Vai al processo» dai Servizi sceglie la riga d'arrivo")
    def b_vai(nome):
        CMD_GOTO = 19  # CMD_GOTO_PROC (app.h)
        w = fresca()
        w.con([CTRL], ord("2"))
        time.sleep(2.0)
        # Solo lettura, sui servizi veri: si scende fino a uno con un processo e si va da lui, nient'altro
        for _ in range(60):
            w.tasto(DOWN)
            w.tasto(APPS)
            time.sleep(0.2)
            for _ in range(8):
                if w.chiedi(2) == CMD_GOTO + 1:
                    break
                w.tasto(DOWN)
            if w.chiedi(2) == CMD_GOTO + 1:
                w.tasto(ENTER)
                break
            w.tasto(ESC)
        else:
            raise Fermo("nessun servizio con un processo nelle prime righe")
        time.sleep(0.8)
        arrivo = w.chiedi(7) - 1
        ok(nome, arrivo > 0 and w.bersagli() == [arrivo], (arrivo, w.bersagli()))

    @caso("bersaglio: il clic sul percorso del pannello apre il processo mostrato, non quello del cursore di adesso")
    def b_percorso(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        stato["w"].chiudi()
        scrivi_impostazioni(C["IMPOSTAZIONI"].replace("dettaglio=0", "dettaglio=1", 1))
        w = stato["w"] = Finestra(["--avvio-prova=blocco", "--scala=1"])
        scrivi_impostazioni(C["IMPOSTAZIONI"])
        w.scegli("processo-prova", [a, b])
        w.tasto(HOME)
        time.sleep(1.5)
        mostrato = w.chiedi(7) - 1
        righe = [w.chiedi(50, i) - 1 for i in range(8)]
        altro = b if mostrato == a.pid else a
        aperto = w.chiedi(55, righe.index(altro.pid)) - 1
        ok(nome, mostrato in (a.pid, b.pid) and aperto == mostrato and w.chiedi(7) - 1 == altro.pid,
           (mostrato, aperto, altro.pid, w.chiedi(7) - 1))

    @caso("bersaglio: Maiusc+freccia e Maiusc+clic scelgono le righe fino a quella d'arrivo")
    def b_maiusc(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        w = fresca(["--filtro=processo-prova"])  # nessuna riga scelta finché non si clicca
        time.sleep(1.5)
        punti = {}
        for y in range(400, 60, -10):
            w.clic(400, y)
            visti = w.bersagli()
            if len(visti) == 1 and visti[0] not in punti:
                punti[visti[0]] = y
            if len(punti) == 2:
                break
        if set(punti) != {a.pid, b.pid}:
            raise Fermo("le due righe sotto il clic non si trovano: %s" % punti)
        sotto, sopra = sorted(punti, key=punti.get, reverse=True)
        time.sleep(0.6)
        w.clic(400, punti[sotto])
        w.con([SHIFT], 38)  # freccia su
        time.sleep(0.4)
        tasti = sorted(w.bersagli())
        w.tasto(38)
        time.sleep(0.6)
        w.clic(400, punti[sotto])
        time.sleep(0.6)
        uno = w.bersagli()
        w.clic(400, punti[sopra], 4)  # MK_SHIFT
        time.sleep(0.4)
        clic = sorted(w.bersagli())
        due = sorted((a.pid, b.pid))
        ok(nome, tasti == due and uno == [sotto] and clic == due, (due, tasti, uno, clic))

    @caso("bersaglio: chi tiene aperto, la prima riga trovata è scelta")
    def b_cercati(nome):
        cartella = os.path.join(BUILD, "zqj-blocca")
        os.makedirs(cartella, exist_ok=True)
        popen = subprocess.Popen([PROVA, "dorme"], cwd=cartella, creationflags=0x08000000)
        a = Proc.apri(popen.pid)  # la cartella di lavoro è il suo handle
        a.popen = popen
        time.sleep(0.5)
        w = fresca()
        w.testo(cartella)
        fine = time.monotonic() + 15
        while w.chiedi(53) != 2 and time.monotonic() < fine:
            time.sleep(0.2)
        bersagli = w.bersagli()
        w.tasto(DEL)
        time.sleep(0.4)
        ok(nome, bersagli == [a.pid] and w.chiedi(1) == 2 and a.vivo(), (bersagli, a.pid, w.chiedi(1)))
        w.tasto(ESC)

    # --- l'identità e l'esito per tutto il gesto --------------------------------------------------
    def apribile(pid):
        h = K.OpenProcess(0x1000, False, pid)
        if h:
            K.CloseHandle(h)
        return bool(h)

    @caso("gesto: l'handle del processo resta aperto finché la domanda c'è (il PID non si riusa)")
    def g_handle(nome):
        w = w_()
        p = avvia(PROVA, "ignora")
        w.scegli("processo-prova", [p])
        w.tasto(DEL)
        time.sleep(3.0)  # oltre CLOSE_WAIT: «Terminare?»
        if w.chiedi(1) != 2:
            raise Fermo("la domanda non c'è")
        w.chiedi(52, 1)
        try:
            p.termina()
            time.sleep(0.3)
            K.CloseHandle(p.h)
            p.popen._handle.Close()
            Proc.tutti.remove(p)
            time.sleep(0.3)
            tenuto = apribile(p.pid)
            w.tasto(ESC)  # la domanda si annulla: gli handle si lasciano
            time.sleep(0.5)
            lasciato = not apribile(p.pid)
        finally:
            w.chiedi(52, 0)
        ok(nome, tenuto and lasciato, (tenuto, lasciato))

    @caso("gesto: un processo finito di cui qualcuno tiene un handle «non c'è più», non «Accesso negato»")
    def g_finito(nome):
        w = w_()
        a = avvia(PROVA, "dorme")
        w.scegli("processo-prova", [a])
        w.chiedi(51, 1)
        w.chiedi(52, 1)
        try:
            a.termina()  # l'handle della prova resta: Windows lo apre ancora
            time.sleep(0.3)
            w.tasto(DEL)
            time.sleep(0.5)
            t1 = avviso()
            if w.chiedi(1) == 2:
                w.tasto(DEL)
                time.sleep(0.5)
            t2 = avviso()
        finally:
            w.chiedi(52, 0)
            w.chiedi(51, 0)
        ok(nome, "Accesso negato" not in t1 + t2 and "non c'è più" in t1 + t2, (t1, t2))

    @caso("gesto: l'albero si ricalcola a «Terminare?» e al secondo Canc")
    def g_albero(nome):
        w = w_()
        p = avvia(PROVA, "tardi")
        w.scegli("processo-prova", [p])
        nasci = os.path.join(BUILD, "processo-prova.nasci")
        w.controlla()
        w.con([SHIFT], DEL)
        open(nasci, "w").close()  # subito: il figlio nasce dopo il gesto e prima di «Terminare?»
        primo = discendenti(p, 1)[0]
        time.sleep(3.0)  # CLOSE_WAIT e una lettura
        domande = w.chiedi(1) - 1
        open(nasci, "w").close()
        figli = discendenti(p, 2)
        time.sleep(1.5)
        w.tasto(DEL)
        ok(nome, domande == 2 and finito(p) and all(finito(q) for q in figli), (domande, p.vivo(), [q.vivo() for q in figli]))
        if os.path.exists(nasci):
            os.remove(nasci)

    @caso("gesto: [z]t nell'albero si chiude per ultimo")
    def g_se_stesso(nome):
        zt = os.path.join(BUILD, "zqj-processo-prova-zt.exe")
        COPIE.append(zt)
        shutil.copyfile(ZT, zt)
        w = fresca(exe=zt)
        a = avvia(PROVA, "ignora")
        w.scegli("processo-prova", [a, w.io])
        w.canc()
        time.sleep(3.0)
        aperto = w.p.poll() is None
        chiede = aperto and w.chiedi(1) == 3
        if chiede:
            w.tasto(DEL)
        ok(nome, aperto and chiede and finito(a) and finito(w.io), (aperto, chiede, a.vivo(), w.io.vivo()))

    @caso("gesto: finestra disattivata e dialogo suo non si toccano, subito «Terminare?»")
    def g_modale(nome):
        w = w_()
        p = avvia(PROVA, "modale")
        time.sleep(0.5)
        w.scegli("processo-prova", [p])
        w.canc()
        time.sleep(1.0)
        ok(nome, p.vivo() and w.chiedi(1) == 2, (p.vivo(), w.chiedi(1), avviso()))
        w.tasto(ESC)

    @caso("gesto: la finestra di proprietà di una invisibile si chiude con le buone")
    def g_proprietaria(nome):
        w = w_()
        p = avvia(PROVA, "proprietaria")
        time.sleep(0.5)
        w.scegli("processo-prova", [p])
        w.canc()
        ok(nome, finito(p))

    @caso("esito: Riprendi su un processo sospeso due volte dice che è ancora sospeso")
    def e_sospeso(nome):
        w = w_()
        p = avvia(PROVA, "dorme")
        NT.NtSuspendProcess(p.h)
        NT.NtSuspendProcess(p.h)
        time.sleep(1.5)
        w.scegli("processo-prova", [p])
        w.voce(CMD_RESUME)
        t1, fermo = avviso(), p.sospeso()
        time.sleep(1.5)
        w.scegli("processo-prova", [p])
        w.voce(CMD_RESUME)
        t2 = avviso()
        ok(nome, "ancora sospeso" in t1 and fermo and "ripreso" in t2 and not p.sospeso(), (t1, fermo, t2, p.sospeso()))

    @caso("esito: affinità riuscita solo in parte, si dice quante e quali no")
    def e_parziale(nome):
        w = w_()
        a, b = avvia(PROVA, "protetto"), avvia(PROVA, "dorme")
        time.sleep(0.5)
        w.scegli("processo-prova", [a, b])
        w.voce(CMD_AFF_MENU, M_AFF)
        t = avviso()
        ok(nome, "cambiata" in t and "accesso negato" in t.lower(), t)

    @caso("esito: errori diversi insieme si contano per tipo")
    def e_tipi(nome):
        w = w_()
        a, b = avvia(PROVA, "protetto"), avvia(PROVA, "dorme")
        time.sleep(0.5)
        w.scegli("processo-prova", [a, b])
        w.chiedi(51, 1)
        w.chiedi(52, 1)
        try:
            b.termina()
            time.sleep(0.3)
            w.voce(CMD_PRIO_MENU, M_PRIO)
            t = avviso()
        finally:
            w.chiedi(52, 0)
            w.chiedi(51, 0)
        ok(nome, "accesso negato" in t.lower() and "non c'è più" in t, t)

    @caso("gesto: un figlio nato in «Chiusura…», col padre finito prima dell'attesa, riceve «Terminare?»")
    def g_erede(nome):
        w = w_()
        p = avvia(PROVA, "erede")
        w.scegli("processo-prova", [p])
        w.controlla()
        w.con([SHIFT], DEL)
        figli = discendenti(p, 1)
        time.sleep(3.5)  # il padre è finito, una lettura, e CLOSE_WAIT
        chiede, vivo = w.chiedi(1), figli[0].vivo()
        if chiede == 2:
            w.tasto(DEL)
        ok(nome, chiede == 2 and vivo and finito(figli[0]), (chiede, vivo, figli[0].vivo()))

    @caso("bersaglio: scrivendo, la sola riga selezionata passa al primo risultato")
    def b_scritto_selezione(nome):
        avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        time.sleep(0.5)
        w = fresca()
        w.testo("processo")
        time.sleep(1.5)
        w.tasto(HOME)
        w.tasto(DOWN)  # cursore e selezione sulla seconda riga
        seconda = w.bersagli()
        w.testo("-prova")  # le righe restano quelle, il cursore va alla prima
        time.sleep(0.4)
        prima, visti = w.chiedi(50, 0) - 1, w.bersagli()
        ok(nome, visti == [prima] and visti != seconda, (seconda, prima, visti))

    @caso("bersaglio: scrivendo, un primo risultato già finito non è quello scelto")
    def b_scritto_finito(nome):
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        time.sleep(0.5)
        w = fresca()
        w.testo("processo")
        time.sleep(0.4)
        cima = w.chiedi(50, 0) - 1
        primo, altro = (a, b) if cima == a.pid else (b, a)
        primo.termina()
        time.sleep(1.5)  # la lettura lo segna finito, con l'ordine ancora fermo dai tasti
        w.testo("-")
        time.sleep(0.4)
        grigia, visti = w.chiedi(50, 0) - 1 == primo.pid, w.bersagli()
        ok(nome, grigia and visti == [altro.pid], (primo.pid, altro.pid, grigia, visti))

    @caso("esito: la riga che guida è finita, l'affinità non dice «Accesso negato» e cambia le altre")
    def e_guida_finita(nome):
        w = w_()
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        time.sleep(0.5)
        w.scegli("processo-prova", [a, b])
        guida, altra = (a, b) if w.chiedi(7) - 1 == a.pid else (b, a)
        prima = altra.affinita()
        w.chiedi(51, 1)
        w.chiedi(52, 1)
        visto = ""
        try:
            guida.termina()
            time.sleep(0.3)
            try:
                w.voce(CMD_AFF_MENU, M_AFF)
            except Fermo as e:  # senza la correzione il menu dei processori non si apre nemmeno
                visto = str(e)
            t = avviso()
        finally:
            w.chiedi(52, 0)
            w.chiedi(51, 0)
        ok(nome, "Accesso negato" not in t and "non c'è più" in t and "cambiata" in t and altra.affinita() != prima, (t, visto, prima, altra.affinita()))

    @caso("esito: Canc sulla riga scelta che è finita lo dice")
    def e_scelta_finita(nome):
        w = w_()
        a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
        time.sleep(0.5)
        solo(a, [b])
        a.termina()
        time.sleep(1.8)  # una lettura, entro FREEZE_KEYS dalla freccia: la riga finita resta in grigio
        if w.chiedi(7):  # 0: il cursore è su una riga finita
            raise Fermo("il cursore non è sulla riga finita")
        prima = avviso()
        w.tasto(DEL)
        time.sleep(0.4)
        dopo = avviso()
        ok(nome, "non c'è più" not in prima and "non c'è più" in dopo and b.vivo(), (prima, dopo, b.vivo()))

    # --- impostazioni.txt all'avvio (settingsRead e l'esito a settingsLoaded) ------------------------
    IMP = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")

    def avvio_con(contenuto, blocca=False):
        """Una finestra nuova con impostazioni.txt fatto così (None: non c'è); blocca: tenuto senza condivisione
        finché la finestra non c'è, come fa un antivirus. Poi Ctrl+«+», un'impostazione che si salva."""
        stato["w"].chiudi()
        stato["w"] = None
        if contenuto is None:
            if os.path.exists(IMP):
                os.remove(IMP)
        else:
            scrivi_impostazioni(contenuto)
        K.CreateFileW.restype = W.HANDLE
        h = K.CreateFileW(IMP, 0x80000000, 0, None, 3, 0, None) if blocca else None
        try:
            stato["w"] = w = Finestra(["--avvio-prova=blocco"])
            visto = avviso()
        finally:
            if h:
                K.CloseHandle(W.HANDLE(h))
        w.con([CTRL], 0xBB)
        time.sleep(1.0)
        letto = open(IMP, encoding="utf-8").read() if os.path.exists(IMP) else ""
        return visto, letto

    @caso("impostazioni: un file bloccato all'avvio resta com'è, e lo dice")
    def i_bloccato(nome):
        testo = C["IMPOSTAZIONI"].replace("gruppo=nessuno", "gruppo=app", 1)
        visto, letto = avvio_con(testo, blocca=True)
        scrivi_impostazioni(C["IMPOSTAZIONI"])
        ok(nome, letto == testo and "non lette" in visto, (visto, letto[:120]))

    @caso("impostazioni: un file assente si crea, uno letto si salva con i suoi valori")
    def i_letto(nome):
        _, nuovo = avvio_con(None)
        testo = C["IMPOSTAZIONI"].replace("gruppo=nessuno", "gruppo=app", 1)
        visto, letto = avvio_con(testo)
        scrivi_impostazioni(C["IMPOSTAZIONI"])
        ok(nome, "dimensione=" in nuovo and "gruppo=app" in letto and letto != testo and "non lette" not in visto,
           (nuovo[:80], visto, letto[:120]))

    @caso("versione nuova: gli avvisi dicono dov'è la riga della versione in [z]t, non «dalle opzioni»")
    def posto_versione(nome):
        w, v, posto = fresca(), "[z]t 9.9.9", " da ⚙ in basso a sinistra"
        visti = [(w.chiedi(84, st), avviso())[1] for st in (3, 6, 4)]  # UP_READY, UP_ADMIN, UP_MANUAL (core/update.cpp)
        ok(nome, visti == [v + " è pronto: parte subito" + posto + ", o al prossimo avvio",
                           v + " è pronto: si mette" + posto + ", con il consenso di amministratore",
                           "C'è " + v + ": si scarica" + posto + " (questa è una build di prova)"], visti)

    @caso("[z]t-dev chiude sé stesso")
    def se_stesso(nome):
        w = w_()
        w.scegli("z-t-dev", [w.io])
        w.canc()
        ok(nome, finito(w.io))

    @caso("servizi: la funzione che giudica rifiuta", chiavi=False)
    def servizi(nome):
        segna()
        risposta = w_().chiedi(4)
        time.sleep(0.5)
        ok(nome, risposta == 2 and fermato())

    @caso("app di avvio vere (senza --avvio-prova): la funzione che giudica rifiuta", chiavi=False)
    def avvio_vere(nome):
        segna()
        risposte = [w_().chiedi(5, s) for s in range(5)]  # le cinque sorgenti di run.cpp
        time.sleep(0.5)
        ok(nome, risposte == [2] * 5 and fermato())

    @caso("app di avvio con --avvio-prova: la funzione che giudica consente")
    def avvio_prova(nome):
        risposte = [w_().chiedi(5, s) for s in range(5)]
        ok(nome, risposte == [1] * 5, risposte)

    scelti = [c for c in casi if not voluti or any(v in c[0].casefold() for v in voluti)]
    if not scelti:
        sys.exit("nessun caso contiene %s. I casi:\n  %s" % (" né ".join('"%s"' % v for v in voluti), "\n  ".join(c[0] for c in casi)))
    # la finestra con le chiavi di prova prima; «[z]t chiude sé stesso» per ultimo, poi quella senza chiavi
    scelti.sort(key=lambda c: (not c[2], c[1].__name__ == "se_stesso"))

    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    vuota_dir = tempfile.mkdtemp(prefix="zt-blocco-")
    try:
        os.makedirs(os.path.dirname(ALTROVE), exist_ok=True)
        for c in COPIE:
            shutil.copyfile(PROVA, c)
        open(imp, "w", encoding="utf-8", newline="\r\n").write(C["IMPOSTAZIONI"])
        C["chiavi_finte"](vuota_dir, CHIAVE)
        chiavi = None
        for nome, fn, con_chiavi in scelti:
            if stato["w"] is None or chiavi != con_chiavi or stato["w"].p.poll() is not None:
                if stato["w"]:
                    stato["w"].chiudi()
                chiavi = con_chiavi
                # --scala=1: i punti dei clic sono in pixel a scala 100%, su qualunque schermo
                stato["w"] = Finestra((["--avvio-prova=blocco"] if con_chiavi else []) + ["--scala=1"])
            try:
                fn(nome)
            except Fermo as e:
                ok(nome, False)
                print("      FERMO:", e)
            finally:
                for p in Proc.tutti:
                    if p.pid != stato["w"].p.pid:
                        p.termina()
                time.sleep(0.3)
    finally:
        if stato["w"]:
            stato["w"].chiudi()
        chiudi_tutti()
        time.sleep(0.5)
        for c in COPIE:
            for _ in range(20):
                try:
                    if os.path.exists(c):
                        os.remove(c)
                    break
                except PermissionError:
                    time.sleep(0.2)
            if os.path.exists(c):
                print("ATTENZIONE, copia non rimossa:", c)
        shutil.rmtree(os.path.dirname(ALTROVE), ignore_errors=True)
        if prima is None:
            if os.path.exists(imp):
                os.remove(imp)
        else:
            open(imp, "wb").write(prima)
        C["togli_chiave"](CHIAVE)
        try:
            winreg.DeleteKey(winreg.HKEY_CURRENT_USER, r"Software\z-t-prova")  # solo se è rimasta vuota
        except OSError:
            pass
        shutil.rmtree(vuota_dir, ignore_errors=True)
        rimasti = [p.pid for p in Proc.tutti if p.vivo()]
        if rimasti:
            print("ATTENZIONE, processi della prova ancora vivi:", rimasti)
    print("%d casi su %d, %d falliti" % (len(esiti), len(casi), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
