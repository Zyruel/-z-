# [z]t — le prove con i diritti di amministratore (prompt 233, prove/da-verificare.md «[z]t: le prove con i diritti»).
# Zyruel risponde alle richieste di Windows, il resto lo fa questo script, avviato con i diritti.
#
# Fa solo ciò che è scritto qui, nell'ordine di PROVE; non legge comandi da nessuna parte (nessun file, pipe o
# porta da cui eseguire qualcosa) e finisce da sé (al più MASSIMO_S). Niente attività pianificate né altri modi di
# avere i diritti dopo.
#   * Crea sette servizi finti z-t-prova-* (eseguibile: build\processo-prova.exe, avvio solo su richiesta) e li
#     toglie sempre alla fine, anche se qualcosa va storto. Se ne trova uno che non ha creato, si ferma.
#   * Non tocca servizi, app di avvio o registro veri.
#   * Chiude solo i processi che ha avviato (per PID), più il z-t-dev riaperto coi diritti da zt-diritti-riavvio.py.
#   * Su csrss.exe, con z-t-dev.exe, un solo Canc e solo dopo aver visto che il blocco di prova rifiuta, coi
#     diritti, un processo che non è di prova.
#   * Sposta e mette davanti la finestra di prova sotto il puntatore vero (che non muove) per le voci col mouse:
#     per questo aspetta che il PC sia fermo da 5 s.
# L'esito va in build\diritti-prova.txt, le foto in build\diritti-*.png.
#
# Argomenti (solo all'avvio, scelgono tra le prove scritte qui): --solo <nome>[,<nome>] le prove di PROVE; --riavvio
# aspetta lo z-t-dev riaperto; --csrss aggiunge il solo Canc su csrss.exe (mai due volte la stessa prova senza motivo);
# --togli non prova niente: rimuove i servizi finti rimasti, solo quelli con l'eseguibile in build\.
#
# Uso (da PowerShell, nella cartella del progetto; la richiesta di Windows nomina «Python»), sul desktop di a-parte.py:
#   Start-Process C:\Python314\python.exe -Verb RunAs -WindowStyle Hidden -ArgumentList '-I','-X','utf8',"$PWD\prove\a-parte.py","$PWD\prove\zt-diritti-prova.py"
# Le voci col mouse vero lì non si provano: per quelle si lancia senza a-parte.py, con il PC libero.
# Alla fine scrive «PRONTO_RIAVVIO» e aspetta lo z-t-dev coi diritti di zt-diritti-riavvio.py (al più 20 min).
import atexit, ctypes, os, runpy, shutil, subprocess, sys, threading, time, winreg
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.abspath(os.path.join(QUI, "..", "build"))
ESITO = os.path.join(BUILD, "diritti-prova.txt")
MASSIMO_S = 32 * 60
ATTESA_RIAVVIO_S = 20 * 60

P = runpy.run_path(os.path.join(QUI, "zt-diritti-premessa.py"), run_name="lib")  # elevato()
elevato = P["elevato"]
B = C = F = None  # caricati in main (zt-blocco-prova.py)
U = ctypes.windll.user32
A = ctypes.windll.advapi32

CSRSS = False  # --csrss: il solo Canc su csrss.exe
PREFISSO = "z-t-prova-"
NOMI = [PREFISSO + n for n in ("a1", "a2", "a3", "base", "figlio", "spento", "fuori")]
A1, A2, A3, BASE, FIGLIO, SPENTO, ALTROVE_N = NOMI
CTRL, ESC, ENTER, HOME, DOWN, DEL, APPS = 0x11, 27, 13, 36, 40, 46, 93
CMD_START, CMD_STOP, CMD_RESTART = 16, 17, 18
SC_STATE, SC_START, SC_PID, SC_KEY = 1, 2, 3, 4
SVC_DEMAND, SVC_DISABLED = 3, 4
STOPPED, START_PENDING, STOP_PENDING, RUNNING = 1, 2, 3, 4

esiti = []
creati = []
foto_n = [0]


def ok(nome, vero, visto=""):
    esiti.append((nome, bool(vero)))
    print("%s  %s%s" % ("ok " if vero else "NO ", nome, "" if vero and not visto else "   [%s]" % (visto,)))


def nota(t):
    print("     " + t)


# --- i servizi ------------------------------------------------------------------------------------------
for f, res, args in (("OpenSCManagerW", W.HANDLE, [W.LPCWSTR, W.LPCWSTR, W.DWORD]),
                     ("OpenServiceW", W.HANDLE, [W.HANDLE, W.LPCWSTR, W.DWORD]),
                     ("CreateServiceW", W.HANDLE, [W.HANDLE, W.LPCWSTR, W.LPCWSTR, W.DWORD, W.DWORD, W.DWORD, W.DWORD, W.LPCWSTR,
                                                   W.LPCWSTR, ctypes.c_void_p, ctypes.c_void_p, W.LPCWSTR, W.LPCWSTR]),
                     ("ChangeServiceConfigW", W.BOOL, [W.HANDLE, W.DWORD, W.DWORD, W.DWORD, W.LPCWSTR, W.LPCWSTR, ctypes.c_void_p,
                                                       ctypes.c_void_p, W.LPCWSTR, W.LPCWSTR, W.LPCWSTR]),
                     ("DeleteService", W.BOOL, [W.HANDLE]), ("CloseServiceHandle", W.BOOL, [W.HANDLE]),
                     ("StartServiceW", W.BOOL, [W.HANDLE, W.DWORD, ctypes.c_void_p]),
                     ("ControlService", W.BOOL, [W.HANDLE, W.DWORD, ctypes.c_void_p]),
                     ("QueryServiceStatusEx", W.BOOL, [W.HANDLE, ctypes.c_int, ctypes.c_void_p, W.DWORD, ctypes.POINTER(W.DWORD)])):
    getattr(A, f).restype, getattr(A, f).argtypes = res, args


class SSP(ctypes.Structure):
    _fields_ = [(n, W.DWORD) for n in ("type", "state", "controls", "exit", "svcexit", "check", "wait", "pid", "flags")]


class Svc:
    """Un servizio finto, aperto e poi chiuso. Il nome deve essere nella lista di quelli dello script."""
    def __init__(self, nome, diritti=0xF01FF):
        assert nome in NOMI
        self.m = A.OpenSCManagerW(None, None, 1)
        self.h = A.OpenServiceW(self.m, nome, diritti)

    def __enter__(self):
        return self

    def __exit__(self, *a):
        for h in (self.h, self.m):
            if h:
                A.CloseServiceHandle(h)

    def stato(self):
        s, n = SSP(), W.DWORD()
        A.QueryServiceStatusEx(self.h, 0, ctypes.byref(s), ctypes.sizeof(s), ctypes.byref(n))
        return s.state, s.pid


def aspetta(nome, voluto, secondi=15):
    with Svc(nome) as s:
        fine = time.monotonic() + secondi
        while time.monotonic() < fine:
            st, pid = s.stato()
            if st == voluto:
                return pid
            time.sleep(0.2)
    return None


def avvia_svc(nome):
    with Svc(nome) as s:
        A.StartServiceW(s.h, 0, None)
    return aspetta(nome, RUNNING)


def ferma_svc(nome):
    with Svc(nome) as s:
        buf = (W.DWORD * 7)()
        A.ControlService(s.h, 1, buf)
    return aspetta(nome, STOPPED)


def servizi_trovati():
    out = subprocess.run(["sc.exe", "query", "type=", "service", "state=", "all", "bufsize=", "400000"], capture_output=True).stdout
    return [r.split(b":", 1)[1].strip().decode("ascii", "replace") for r in out.splitlines()
            if r.startswith(b"SERVICE_NAME:") and r.split(b":", 1)[1].strip().startswith(PREFISSO.encode())]


bloccati = []


def blocca(percorso):
    """Il file aperto con la sola condivisione in lettura: si esegue, ma non si scrive né si cancella."""
    k = ctypes.windll.kernel32
    k.CreateFileW.restype = W.HANDLE
    k.CreateFileW.argtypes = [W.LPCWSTR, W.DWORD, W.DWORD, ctypes.c_void_p, W.DWORD, W.DWORD, W.HANDLE]
    h = k.CreateFileW(percorso, 0x80000000, 1, None, 3, 0, None)
    if h == W.HANDLE(-1).value:
        sys.exit("NO  %s non si blocca" % percorso)
    bloccati.append(h)


def togli_rimasti():
    """--togli: i servizi finti lasciati da uno script chiuso da fuori, solo se il loro eseguibile è in build\\."""
    for nome in NOMI:
        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SYSTEM\CurrentControlSet\Services" + "\\" + nome) as k:
                exe = winreg.QueryValueEx(k, "ImagePath")[0]
        except OSError:
            continue
        if exe.lower().startswith('"' + BUILD.lower() + os.sep):
            creati.append(nome)
    togli_servizi()


def crea_servizi():
    rimasti = servizi_trovati()
    if rimasti:
        sys.exit("NO  ci sono già servizi %s: non li ho creati io, mi fermo" % rimasti)
    altrove = os.path.join(BUILD, "zqj-altrove", "processo-prova.exe")
    os.makedirs(os.path.dirname(altrove), exist_ok=True)
    shutil.copyfile(B["PROVA"], altrove)
    for p in (B["PROVA"], altrove):  # i servizi girano come SYSTEM: finché ci sono, nessuno riscrive il loro eseguibile
        blocca(p)
    m = A.OpenSCManagerW(None, None, 3)
    for nome in NOMI:
        exe = altrove if nome == ALTROVE_N else B["PROVA"]
        dip = BASE + "\0\0" if nome == FIGLIO else None
        buf = ctypes.create_unicode_buffer(dip) if dip else None
        tipo = SVC_DISABLED if nome == SPENTO else SVC_DEMAND
        h = A.CreateServiceW(m, nome, nome, 0xF01FF, 0x10, tipo, 1, '"%s" servizio %s' % (exe, nome), None, None, buf, None, None)
        if not h:
            sys.exit("NO  servizio %s non creato (errore %d)" % (nome, ctypes.GetLastError()))
        creati.append(nome)
        A.CloseServiceHandle(h)
    A.CloseServiceHandle(m)
    print("ok  creati %d servizi finti" % len(creati))


def togli_servizi():
    for nome in list(creati)[::-1]:  # chi dipende prima
        try:
            with Svc(nome) as s:
                if not s.h:
                    creati.remove(nome)
                    continue
                st, _ = s.stato()
                if st != STOPPED:
                    A.ControlService(s.h, 1, (W.DWORD * 7)())
                    aspetta(nome, STOPPED)
                if A.DeleteService(s.h):
                    creati.remove(nome)
        except Exception as e:  # si va avanti con gli altri
            print("     %s non tolto: %r" % (nome, e))
    while bloccati:
        ctypes.windll.kernel32.CloseHandle(W.HANDLE(bloccati.pop()))
    shutil.rmtree(os.path.join(BUILD, "zqj-altrove"), ignore_errors=True)


# --- la finestra di [z]t ------------------------------------------------------------------------------
def testo_da(w, wp, lp_base=0, massimo=200):
    s = ""
    for i in range(massimo):
        r = w.chiedi(wp, lp_base + i)
        if not r:
            break
        s += chr(r)
    return s


def cella(w, c):
    return testo_da(w, 29, c << 16)


def avviso(w):
    return testo_da(w, 28)


def righe(w):
    return w.chiedi(30) - 1


def foto(w, nome):
    foto_n[0] += 1
    p = os.path.join(BUILD, "diritti-%02d-%s.png" % (foto_n[0], nome))
    raw, wd, hh = F["cattura"](w.h, False, 450)
    F["png"](p, wd, hh, raw)
    return p


def filtra(w, t):
    for _ in range(3):
        w.tasto(ESC)
    w.testo(t)
    time.sleep(1.8)


def parte(w, n):
    w.con([CTRL], ord(str(n)))
    time.sleep(1.5)


def nomi_vista(w):
    """I nomi brevi delle righe della vista (Servizi), dalla prima, con il cursore."""
    w.tasto(HOME)
    out = []
    for i in range(righe(w)):
        out.append(cella(w, SC_KEY))
        w.tasto(DOWN)
    return out


def scegli_svc(w, filtro, attesi, tutti=True):
    """Il filtro lascia esattamente i servizi attesi, tutti finti; con tutti=True li seleziona (Ctrl+A). Se no,
    la prova si ferma senza il gesto."""
    for _ in range(3):
        filtra(w, filtro)
        visti = nomi_vista(w)
        if sorted(visti) == sorted(attesi):
            break
        time.sleep(1.5)
    else:
        raise B["Fermo"]("con %r la vista è %s, attesi %s" % (filtro, visti, attesi))
    assert all(n.startswith(PREFISSO) for n in visti), visti
    w.tasto(HOME)
    if tutti and len(attesi) > 1:
        w.con([CTRL], ord("A"))


def cursore_su(w, nome):
    """Il cursore sul servizio nome, nella vista di adesso (niente Esc: svuoterebbe il filtro)."""
    w.tasto(HOME)
    for _ in range(30):
        if cella(w, SC_KEY) == nome:
            return
        w.tasto(DOWN)
    raise B["Fermo"]("il cursore non arriva a %s" % nome)


def voce(w, cmd, solo, intanto=None):
    """Il menu delle righe, la voce cmd accesa e Invio; prima si controlla che le righe scelte siano tutte finte.
    intanto() gira a menu aperto, prima di Invio."""
    assert cella(w, SC_KEY).startswith(PREFISSO), cella(w, SC_KEY)
    assert not solo or all(n.startswith(PREFISSO) for n in solo)
    w.tasto(APPS)
    time.sleep(0.5)
    for _ in range(12):
        if w.chiedi(2) == cmd + 1:
            break
        w.tasto(DOWN)
    if w.chiedi(2) != cmd + 1:
        w.tasto(ESC)
        raise B["Fermo"]("la voce %d del menu non c'è" % cmd)
    if intanto:
        intanto()
        assert cella(w, SC_KEY).startswith(PREFISSO), cella(w, SC_KEY)
    w.tasto(ENTER)


def sequenza(w, secondi, avvisi=None):
    """Gli stati diversi, di seguito, che la riga del cursore mostra per secondi; in avvisi quelli che compaiono."""
    visti = []
    fine = time.monotonic() + secondi
    while time.monotonic() < fine:
        s = cella(w, SC_STATE)
        if not visti or visti[-1] != s:
            visti.append(s)
        if avvisi is not None:
            avvisi.add(avviso(w))
        time.sleep(0.05)
    return visti


def impostazioni(testo):
    d = os.path.join(os.environ["APPDATA"], "z-t-dev")
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, "impostazioni.txt"), "w", encoding="utf-8", newline="\r\n") as f:
        f.write(testo)


class Puntatore:
    """La finestra di prova sotto il puntatore vero, che non si muove: il punto (cx, cy) dell'area interna finisce
    sotto di lui, davanti alle altre finestre ma senza attivarla. Alla fine torna dietro."""
    def __init__(self, w, cx, cy):
        self.w, self.cx, self.cy = w, cx, cy

    def __enter__(self):
        fine = time.monotonic() + 300
        stato = ctypes.c_int()
        while True:  # la finestra va sopra le altre: a PC fermo e senza un'app a schermo intero
            ctypes.windll.shell32.SHQueryUserNotificationState(ctypes.byref(stato))
            if F["libero_s"]() >= 5 and stato.value not in (2, 3, 4):  # schermo intero, gioco D3D, presentazione
                break
            if time.monotonic() > fine:
                raise B["Fermo"]("il PC è rimasto in uso (o con un'app a schermo intero)")
            time.sleep(1)
        pt, o, r = W.POINT(), W.POINT(0, 0), W.RECT()
        U.GetCursorPos(ctypes.byref(pt))
        U.ClientToScreen(self.w.h, ctypes.byref(o))
        U.GetWindowRect(self.w.h, ctypes.byref(r))
        U.SetWindowPos(self.w.h, W.HWND(-1), pt.x - self.cx - (o.x - r.left), pt.y - self.cy - (o.y - r.top), 0, 0, 0x0011)
        time.sleep(0.8)
        self.pt = (pt.x, pt.y)
        self.w.post(0x200, 0, F["lp"](self.cx, self.cy))
        time.sleep(0.5)
        return self

    def fermo(self):
        pt = W.POINT()
        U.GetCursorPos(ctypes.byref(pt))
        return (pt.x, pt.y) == self.pt

    def via(self):
        """La finestra lontano dal puntatore (lui non si muove): il mouse esce dalla tabella."""
        x = self.pt[0] + 150 if self.pt[0] < 1500 else self.pt[0] - 1600
        U.SetWindowPos(self.w.h, W.HWND(-2), x, self.pt[1] + 150 if self.pt[1] < 800 else self.pt[1] - 1100, 0, 0, 0x0011)

    def __exit__(self, *a):
        U.SetWindowPos(self.w.h, W.HWND(-2), 0, 0, 0, 0, 0x0013)
        U.SetWindowPos(self.w.h, W.HWND(1), 60, 60, 0, 0, 0x0011)


# --- le prove -------------------------------------------------------------------------------------------
def aspetta_avviso(w, pezzo, secondi=8):
    fine = time.monotonic() + secondi
    while time.monotonic() < fine:
        a = avviso(w)
        if pezzo in a:
            return a
        time.sleep(0.1)
    return avviso(w)


def prova_blocco(w):
    """Con i diritti il blocco rifiuta i servizi veri e uno finto con un altro eseguibile."""
    time.sleep(2)
    ok("blocco: i servizi veri sono rifiutati anche con i diritti", w.chiedi(4) == 2)
    parte(w, 2)
    scegli_svc(w, ALTROVE_N, [ALTROVE_N])
    voce(w, CMD_START, None)
    time.sleep(1.0)
    a = avviso(w)
    with Svc(ALTROVE_N) as s:
        ok("blocco: nome di prova, eseguibile in un'altra cartella: Avvia rifiutato", "Build di prova" in a and s.stato()[0] == STOPPED, a)


def prova_ferma_avvia_riavvia(w):
    avvia_svc(A1)
    parte(w, 2)
    scegli_svc(w, A1, [A1])
    a = set()
    voce(w, CMD_STOP, None)
    v = sequenza(w, 5, a)
    ok("Ferma: «Arresto…» subito, poi «Fermo», avviso «… fermato»",
       "Arresto…" in v and v[-1] == "Fermo" and A1 + " fermato" in a, (v, a))
    a = set()
    voce(w, CMD_START, None)
    v = sequenza(w, 6, a)
    pid = aspetta(A1, RUNNING)
    ok("Avvia: «Avvio…» poi «Avviato», avviso «… avviato»", "Avvio…" in v and v[-1] == "Avviato" and A1 + " avviato" in a, (v, a))
    voce(w, CMD_RESTART, None)
    v = sequenza(w, 9)
    nuovo = aspetta(A1, RUNNING)
    i = v.index("Arresto…") if "Arresto…" in v else -1
    ok("Riavvia: «Arresto…» poi «Avvio…» e «Avviato», con un PID nuovo",
       i >= 0 and "Avvio…" in v[i:] and v[-1] == "Avviato" and nuovo and nuovo != pid, (v, pid, nuovo, avviso(w)))


def prova_dipendenti(w):
    avvia_svc(BASE)
    avvia_svc(FIGLIO)
    time.sleep(1.5)
    parte(w, 2)
    scegli_svc(w, BASE, [BASE])
    voce(w, CMD_STOP, None)
    time.sleep(2.0)
    a = avviso(w)
    with Svc(BASE) as s:
        ok("Ferma un servizio da cui altri dipendono: l'avviso dice perché, la riga torna com'era",
           "dipendono da lui" in a and cella(w, SC_STATE) == "Avviato" and s.stato()[0] == RUNNING, (a, cella(w, SC_STATE)))


def prova_disabilitato(w):
    ferma_svc(SPENTO)
    parte(w, 2)
    scegli_svc(w, SPENTO, [SPENTO])
    prima = cella(w, SC_START)
    voce(w, CMD_START, None)
    time.sleep(1.5)
    a = avviso(w)
    with Svc(SPENTO) as s:
        ok("Avvia un Disabilitato: «… è disabilitato: non si avvia», tipo di avvio invariato",
           "è disabilitato: non si avvia" in a and prima == "Disabilitato" and cella(w, SC_START) == "Disabilitato" and s.stato()[0] == STOPPED,
           (a, prima, cella(w, SC_START)))


def prova_piu_righe(w):
    tre = [A1, A2, A3]
    avvia_svc(A1)
    ferma_svc(A2)
    ferma_svc(A3)
    time.sleep(1.5)
    pid = aspetta(A1, RUNNING)
    parte(w, 2)
    scegli_svc(w, PREFISSO + "a", tre)
    voce(w, CMD_START, tre)
    a = aspetta_avviso(w, "servizi")
    r = [aspetta(n, RUNNING) for n in tre]
    ok("più righe: Avvia agisce solo sulle ferme, l'avviso le conta", a == "2 servizi avviati" and all(r) and r[0] == pid, (a, pid, r))
    ferma_svc(A1)
    time.sleep(1.5)
    scegli_svc(w, PREFISSO + "a", tre)
    voce(w, CMD_STOP, tre)
    a = aspetta_avviso(w, "servizi")
    r = [aspetta(n, STOPPED) is not None for n in tre]
    ok("più righe: Ferma agisce solo sulle avviate, l'avviso le conta", a == "2 servizi fermati" and all(r), (a, r))


def prova_filtro_e_gruppi(w):
    for n in (A1, A2, A3, BASE, FIGLIO):
        avvia_svc(n)
    # «spento» avviato e poi disabilitato: un secondo gruppo per Avvio, senza mai un avvio automatico
    with Svc(SPENTO) as s:
        A.ChangeServiceConfigW(s.h, 0x10, SVC_DEMAND, 0xFFFFFFFF, None, None, None, None, None, None, None)
    avvia_svc(SPENTO)
    with Svc(SPENTO) as s:
        A.ChangeServiceConfigW(s.h, 0x10, SVC_DISABLED, 0xFFFFFFFF, None, None, None, None, None, None, None)
    parte(w, 2)
    filtra(w, "z-t-prova")
    # l'imbuto di Stato: si sceglie «Avviato»
    p = w.chiedi(33, SC_STATE)
    w.clic(p & 0xFFFF, p >> 16)
    time.sleep(0.8)
    for _ in range(10):
        w.tasto(DOWN)
        if testo_da(w, 34) == "Avviato":
            break
    w.tasto(ENTER)
    time.sleep(0.5)
    w.tasto(ESC)
    time.sleep(1.5)
    n0 = righe(w)
    nomi = nomi_vista(w)
    nota("con il filtro Stato e i gruppi per Avvio: %d righe %s" % (n0, nomi))
    if sorted(nomi) != sorted([A1, A2, A3, BASE, FIGLIO, SPENTO]):
        raise B["Fermo"]("il filtro Stato non è quello atteso")
    cursore_su(w, A2)
    with Puntatore(w, 700, 600) as m:
        foto(w, "gruppi-prima")
        voce(w, CMD_STOP, None)
        aspetta(A2, STOPPED)
        time.sleep(3.0)
        resta = righe(w)
        stato_riga = cella(w, SC_STATE)
        foto(w, "gruppi-fermato")
        g = w.chiedi(32, 1)
        if not g:
            raise B["Fermo"]("il secondo gruppo non si vede")
        w.clic(g & 0xFFFF, g >> 16)
        time.sleep(1.5)
        chiuso = righe(w)
        foto(w, "gruppi-chiuso")
        w.lontano()
        w.clic(g & 0xFFFF, g >> 16)
        time.sleep(1.5)
        aperto = righe(w)
        nota("mouse fermo: %s" % m.fermo())
        m.via()
        time.sleep(6.0)
        fuori = righe(w)
        foto(w, "gruppi-fuori")
    ok("filtro Stato e gruppi per Avvio, mouse sulla tabella: la riga fermata resta, si chiude solo quel gruppo, fuori sparisce",
       resta == 6 and stato_riga == "Fermo" and chiuso == 5 and aperto == 6 and fuori == 5, (resta, stato_riga, chiuso, aperto, fuori))


def prova_pid(w):
    avvia_svc(A1)
    parte(w, 2)
    scegli_svc(w, A1, [A1])
    time.sleep(1.0)
    p = w.chiedi(31)
    x, y = p & 0xFFFF, p >> 16
    with Puntatore(w, x, y) as m:
        prima = (w.chiedi(13, F["lp"](x, y)), cella(w, SC_PID))
        foto(w, "pid-prima")
        ferma_svc(A1)
        time.sleep(3.0)
        dopo = (w.chiedi(13, F["lp"](x, y)), cella(w, SC_PID), cella(w, SC_STATE))
        foto(w, "pid-dopo")
        nota("mouse fermo: %s" % m.fermo())
    ok("servizio fermato col mouse fermo sul suo PID: mano e sottolineatura spariscono (foto pid-prima e pid-dopo)",
       prima[0] == 2 and prima[1] and dopo[0] == 1 and not dopo[1] and dopo[2] == "Fermo", (prima, dopo))


def prova_impostazioni(w):
    parte(w, 1)
    time.sleep(1.0)
    ok("z-t-dev coi diritti legge le impostazioni di %APPDATA% dell'utente (pannello di dettaglio acceso)", w.chiedi(16, 1) > 0, w.chiedi(16, 1))


def privilegio_di_debug(pid):
    """Il privilegio di debug nel token del processo pid: «acceso», «spento», «assente» o l'errore."""
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.OpenProcess.restype = W.HANDLE
    k.CloseHandle.argtypes = [W.HANDLE]
    A.OpenProcessToken.argtypes = [W.HANDLE, W.DWORD, ctypes.POINTER(W.HANDLE)]
    A.GetTokenInformation.argtypes = [W.HANDLE, ctypes.c_int, ctypes.c_void_p, W.DWORD, ctypes.POINTER(W.DWORD)]

    class LA(ctypes.Structure):  # LUID_AND_ATTRIBUTES
        _fields_ = [("lo", W.DWORD), ("hi", W.LONG), ("attr", W.DWORD)]

    voluto, tok, need = LA(), W.HANDLE(), W.DWORD()
    buf = ctypes.create_string_buffer(4096)
    h = k.OpenProcess(0x1000, False, pid)
    try:
        if not (h and A.OpenProcessToken(h, 8, ctypes.byref(tok)) and A.GetTokenInformation(tok, 3, buf, len(buf), ctypes.byref(need))
                and A.LookupPrivilegeValueW(None, "SeDebugPrivilege", ctypes.byref(voluto))):
            return "errore"
        for e in (LA * W.DWORD.from_buffer(buf).value).from_buffer(buf, 4):  # TokenPrivileges
            if e.lo == voluto.lo and e.hi == voluto.hi:
                return "acceso" if e.attr & 2 else "spento"
        return "assente"
    finally:
        if tok:
            k.CloseHandle(tok)
        if h:
            k.CloseHandle(h)


def prova_privilegio(w):
    """[z]t coi diritti accende il privilegio di debug; e quanti processi restano chiusi anche così (in un processo a
    parte, che accende il suo: quello di questo script resta spento, e le altre prove di z-t-dev non lo ereditano)."""
    stato = privilegio_di_debug(w.p.pid)
    ok("z-t-dev coi diritti ha il privilegio di debug acceso", stato == "acceso", stato)
    esito = os.path.join(BUILD, "diritti-parziale.txt")
    if os.path.exists(esito):
        os.remove(esito)  # se il conteggio fallisce non si leggono i numeri di un altro lancio
    subprocess.run([sys.executable, "-I", "-X", "utf8", os.path.join(QUI, "zt-diritti-parziale.py"), esito], timeout=60, check=True)
    for riga in open(esito, encoding="utf-8").read().splitlines():
        nota(riga)


def prova_diagnosi(w):
    """Solo lettura: che cosa Windows lascia aprire con i diritti senza il privilegio di debug (il token di questo
    script; [z]t il suo lo accende: prova_privilegio)."""
    out = subprocess.run(["whoami.exe", "/priv"], capture_output=True, text=True, errors="replace").stdout
    nota("whoami /priv: %s" % [" ".join(r.split()) for r in out.splitlines() if "SeDebugPrivilege" in r])
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.OpenProcess.restype = W.HANDLE
    k.CloseHandle.argtypes = [W.HANDLE]
    servizio = avvia_svc(A1)
    for nome, pid in (("csrss", pid_di_nome("csrss.exe")[0]), ("winlogon", pid_di_nome("winlogon.exe")[0]), ("servizio finto", servizio)):
        r = []
        for diritti in (0x1000, 0x400 | 0x10, 0x40 | 0x1000):  # limitati; informazioni e memoria; duplicare handle
            h = k.OpenProcess(diritti, False, pid)
            r.append("0x%X:%s" % (diritti, "sì" if h else "errore %d" % ctypes.get_last_error()))
            if h:
                k.CloseHandle(h)
        nota("OpenProcess %s (%d): %s" % (nome, pid, ", ".join(r)))


def pid_di_nome(nome):
    return [int(r.split()[1]) for r in subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + nome, "/NH"], capture_output=True, text=True,
                                                      errors="replace").stdout.splitlines() if r.lower().startswith(nome.lower())]


def prova_chi_tiene_aperto(w):
    pid1 = avvia_svc(A1)  # un processo di SYSTEM, cioè di un altro utente
    logon = pid_di_nome("winlogon.exe")
    for percorso, nome in ((r"C:\Windows\System32\ntdll.dll", "una DLL di sistema"), (r"C:\Windows\System32", "una cartella di sistema")):
        parte(w, 1)
        filtra(w, percorso)
        fine = time.monotonic() + 60
        while w.chiedi(22) % 10 != 2 and time.monotonic() < fine:
            time.sleep(0.5)
        a = avviso(w)
        time.sleep(1.5)
        a = a + " | " + avviso(w)
        dentro = (w.chiedi(35, pid1) == 2, any(w.chiedi(35, p) == 2 for p in logon), w.chiedi(26) % 1000 - 1)
        foto(w, "chi-tiene-" + ("dll" if "dll" in percorso else "cartella"))
        nota("%s: la ricerca è durata %d ms" % (nome, w.chiedi(24) - 1))
        ok("%s: trova anche i processi degli altri utenti, senza l'avviso dei diritti" % nome,
           dentro[0] and "Senza diritti" not in a, "servizio finto di SYSTEM %s, winlogon %s, %d processi, avviso %r" % (dentro + (a,)))
    for _ in range(3):
        w.tasto(ESC)


def finestre_explorer():
    out = {}
    CB = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)

    def f(h, _):
        c, t = ctypes.create_unicode_buffer(64), ctypes.create_unicode_buffer(256)
        U.GetClassNameW(h, c, 64)
        if c.value == "CabinetWClass" and U.IsWindowVisible(h):
            U.GetWindowTextW(h, t, 256)
            out[h] = t.value
        return True
    U.EnumWindows(CB(f), 0)
    return out


def tutte_le_finestre():
    out = {}
    CB = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)

    def f(h, _):
        if U.IsWindowVisible(h):
            c, t = ctypes.create_unicode_buffer(64), ctypes.create_unicode_buffer(128)
            U.GetClassNameW(h, c, 64)
            U.GetWindowTextW(h, t, 128)
            out[h] = (c.value, t.value)
        return True
    U.EnumWindows(CB(f), 0)
    return out


def prova_apri_percorso(w):
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Classes\Directory\shell") as k:
            pred = winreg.QueryValueEx(k, "")[0]
    except OSError:
        pred = ""
    nota("[z]f predefinito su Directory\\shell: %s" % (pred == "z-f"))
    p = B["avvia"](B["PROVA"], "dorme")
    parte(w, 1)
    w.scegli(str(p.pid), [p])
    prima = finestre_explorer()
    nota("finestre di Esplora file prima: %s" % list(prima.values()))
    tutte_prima = tutte_le_finestre()
    w.con([CTRL], ENTER)
    nuove = {}
    fine = time.monotonic() + 25
    while not nuove and time.monotonic() < fine:
        time.sleep(0.5)
        nuove = {h: t for h, t in finestre_explorer().items() if h not in prima or prima[h] != t}
    a = avviso(w)
    altre = {h: v for h, v in tutte_le_finestre().items() if h not in tutte_prima}
    nota("finestre nuove di ogni tipo: %s" % list(altre.values()))
    con_diritti = []
    for h, v in altre.items():
        proprietario = W.DWORD()
        U.GetWindowThreadProcessId(h, ctypes.byref(proprietario))
        if elevato(proprietario.value):
            con_diritti.append(v)
    ok("Apri percorso coi diritti apre Esplora file (%s)" % ("con [z]f predefinito" if pred == "z-f" else "[z]f non è il predefinito"),
       any("build" in t.lower() for t in nuove.values()) and not con_diritti, (list(nuove.values()), con_diritti, a))
    for h, t in nuove.items():
        if h not in prima and "build" in t.lower():
            U.PostMessageW(h, 0x10, 0, 0)  # solo la finestra nata adesso
    p.termina()


def prova_admin_e_critico(w):
    parte(w, 1)
    p = B["avvia"](B["PROVA"], "chiude")
    w.scegli(str(p.pid), [p])
    w.canc()
    time.sleep(1.0)
    ok("Canc su un programma innocuo aperto come amministratore: si chiude, niente «Accesso negato»",
       not p.vivo() and "negato" not in avviso(w), avviso(w))
    # il blocco, coi diritti, su un processo che non è di prova: senza, niente csrss
    q = B["avvia"](B["FINTO"], "dorme")
    w.scegli("zqj-finto", [q])
    w.canc()
    w.canc()
    time.sleep(1.0)
    a = avviso(w)
    rifiuta = q.vivo() and "Build di prova" in a
    ok("il blocco, coi diritti, rifiuta un processo non di prova", rifiuta, a)
    q.termina()
    if not rifiuta:
        ok("csrss.exe: non provata (il blocco non ha rifiutato)", False)
        return
    if not CSRSS:
        nota("csrss.exe: non chiesta (--csrss)")
        return
    assert os.path.basename(B["ZT"]).lower() == "z-t-dev.exe"
    csrss = pid_di_nome("csrss.exe")
    for _ in range(3):
        w.tasto(ESC)
    w.testo("csrss")
    time.sleep(2.0)
    w.tasto(HOME)
    time.sleep(2.0)
    b = w.bersagli()
    cur = w.chiedi(7) - 1
    if not (len(b) == 1 and b[0] in csrss and cur == b[0]):
        ok("csrss.exe: non provata (bersagli %s, cursore %d, csrss %s)" % (b, cur, csrss), False)
        return
    foto(w, "csrss-prima")
    w.tasto(DEL)  # uno solo
    time.sleep(1.5)
    chiede = w.chiedi(1) != 1
    a = avviso(w)
    foto(w, "csrss-dopo")
    if chiede:
        w.tasto(ESC)
    w.tasto(ESC)
    ok("Canc su csrss.exe: «è indispensabile a Windows» e nessuna domanda (un solo Canc)", not chiede and "indispensabil" in a, (a, chiede))


# --- il riavvio coi diritti, chiesto dal z-t-dev senza diritti (zt-diritti-riavvio.py) ---------------------
def finestra_con_diritti(secondi):
    fine = time.monotonic() + secondi
    while time.monotonic() < fine:
        for h, pid, _ in F["finestre"](("z-t-dev",)):
            if elevato(pid):
                return h, pid
        time.sleep(0.5)
    return None, None


def prova_riavvio():
    print("PRONTO_RIAVVIO")
    h, pid = finestra_con_diritti(ATTESA_RIAVVIO_S)
    if not h:
        ok("riavvio come amministratore: nessun z-t-dev coi diritti è arrivato", False)
        return
    Base = B["Finestra"]
    w = object.__new__(Base)
    w.h, w.msg = h, U.RegisterWindowMessageW("z-t-dev.prova-chiede")
    img = B["Proc"](pid, ctypes.windll.kernel32.OpenProcess(0x101000, False, pid))  # solo leggere e aspettare
    B["Proc"].tutti.remove(img)
    try:
        nostro = img.immagine().lower() == B["ZT"].lower()
        ok("il z-t-dev riaperto è il nostro di build\\", nostro, img.immagine())
        if not nostro:
            h = None  # di un'altra copia: niente tasti e niente chiusura
            return
        U.SetWindowPos(h, W.HWND(1), 60, 60, 1400, 900, 0x0010)
        time.sleep(2.5)
        foto(w, "riaperto")
        time.sleep(2.0)
        nome = cella(w, SC_KEY)
        filtro = testo_da(w, 37)
        ok("riaperto sui Servizi con lo stesso filtro", nome.startswith(PREFISSO + "a") and filtro == PREFISSO + "a", (nome, filtro))
        ok("nessuna finestra vecchia", [t[1] for t in F["finestre"](("z-t-dev",))] == [pid], [t[1] for t in F["finestre"](("z-t-dev",))])
        ok("legge le impostazioni dell'utente (%APPDATA%: pannello di dettaglio acceso)", w.chiedi(16, 1) > 0)
        # il file trascinato da un programma senza diritti (lo manda zt-diritti-riavvio.py)
        fine = time.monotonic() + 40
        while time.monotonic() < fine and testo_da(w, 37, 0, 600).lower() != B["PROVA"].lower():
            time.sleep(0.5)
        ok("un file trascinato da un programma senza diritti arriva (WM_DROPFILES)", testo_da(w, 37, 0, 600).lower() == B["PROVA"].lower(),
           testo_da(w, 37, 0, 600))
        # un trascinamento vero di Zyruel, facoltativo: build\zqj-trascina-me.txt da Esplora file
        fine = time.monotonic() + 120
        while time.monotonic() < fine and not testo_da(w, 37, 0, 600).lower().endswith("zqj-trascina-me.txt"):
            time.sleep(0.3)
        if testo_da(w, 37, 0, 600).lower().endswith("zqj-trascina-me.txt"):
            davanti = U.GetForegroundWindow() == h
            ok("trascinamento vero da Esplora file: arriva e [z]t è davanti", davanti, "davanti: %s" % davanti)
        else:
            nota("trascinamento vero non fatto")
        for _ in range(3):
            w.tasto(ESC)
        parte(w, 1)
        p = B["avvia"](B["PROVA"], "dorme")
        w.scegli(str(p.pid), [p])
        w.canc()
        w.canc()
        time.sleep(1.0)
        ok("con i diritti (riaperto) Canc su un programma aperto come amministratore funziona", not p.vivo())
    finally:
        if h:
            U.PostMessageW(h, 0x10, 0, 0)
            ctypes.windll.kernel32.WaitForSingleObject(img.h, 8000)


def configura(nome, tipo=0xFFFFFFFF, come=None):
    """Il tipo di avvio di un servizio finto, o i suoi tempi (processo-prova.cpp, modo servizio)."""
    with Svc(nome) as s:
        riga = '"%s" servizio %s %s' % (B["PROVA"], nome, come) if come is not None else None
        if not A.ChangeServiceConfigW(s.h, 0xFFFFFFFF, tipo, 0xFFFFFFFF, riga, None, None, None, None, None, None):
            raise B["Fermo"]("%s non configurato" % nome)


def eliminazione(nome):
    """DeleteFlag e Start nella chiave del servizio finto, None se non ci sono: da lì [z]t sa che Windows lo sta eliminando."""
    assert nome in NOMI
    visti = []
    for v in ("DeleteFlag", "Start"):
        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SYSTEM\CurrentControlSet\Services" + "\\" + nome) as k:
                visti.append(winreg.QueryValueEx(k, v)[0])
        except OSError:
            visti.append(None)
    return tuple(visti)


def prova_eliminazione_e_passaggi(w):
    """Dentro prova_azioni_finite: figlio già in eliminazione prima del gesto, a2 in avvio o in arresto a menu aperto."""
    # già in eliminazione prima del gesto: figlio, avviato dalla prova di sopra. L'handle aperto lo fa restare da fermo
    prima = eliminazione(FIGLIO)
    pid = aspetta(FIGLIO, RUNNING)
    with Svc(FIGLIO) as s:
        A.DeleteService(s.h)
        chiave = eliminazione(FIGLIO)
        nota("DeleteFlag e Start di figlio: prima %s, dopo DeleteService %s" % (prima, chiave))
        time.sleep(1.5)
        scegli_svc(w, FIGLIO, [FIGLIO])
        nota("la colonna Avvio di figlio dice «%s»" % cella(w, SC_START))
        voce(w, CMD_RESTART, None)
        a = aspetta_avviso(w, "eliminando")
        time.sleep(1.0)
        ok("Riavvia un servizio già in eliminazione: non si ferma, e dice perché",
           a == FIGLIO + " non riavviato: Windows lo sta eliminando" and s.stato() == (RUNNING, pid), (a, s.stato(), pid))
        voce(w, CMD_STOP, None)
        f = aspetta_avviso(w, "fermato")
        time.sleep(1.5)
        voce(w, CMD_START, None)
        a = aspetta_avviso(w, "eliminando")
        ok("Ferma e poi Avvia un servizio già in eliminazione: si ferma, e Avvia dice perché non parte",
           f == FIGLIO + " fermato" and a == FIGLIO + " non avviato: Windows lo sta eliminando" and s.stato()[0] == STOPPED, (f, a, s.stato()))
    # in avvio o in arresto da fuori, a menu aperto (dal 236)
    configura(A2, come="avvio=6000 arresto=6000")
    scegli_svc(w, A2, [A2])
    visti = []
    for cmd, riga, arriva in ((CMD_START, "Avvio…", RUNNING), (CMD_STOP, "Arresto…", STOPPED)):
        def intanto():
            with Svc(A2) as s:
                if cmd == CMD_START:
                    A.StartServiceW(s.h, 0, None)
                else:
                    A.ControlService(s.h, 1, (W.DWORD * 7)())
            fine = time.monotonic() + 4
            while cella(w, SC_STATE) != riga and time.monotonic() < fine:
                time.sleep(0.1)
        voce(w, cmd, None, intanto)
        a = aspetta_avviso(w, "È in corso", 3)
        visti.append((a, cella(w, SC_STATE)))
        aspetta(A2, arriva)
        time.sleep(1.5)
    ok("Avvia e Ferma su un servizio già in avvio o in arresto: lo dicono",
       visti == [("È in corso un avvio o un arresto", "Avvio…"), ("È in corso un avvio o un arresto", "Arresto…")], visti)


def prova_azioni_finite(w):
    """Prompt 237: i casi di prove/zt-servizi-prova.py che contano, sul gestore dei servizi vero."""
    parte(w, 2)
    # cade appena avviato
    configura(A1, come="avvio=300 cade=100")
    scegli_svc(w, A1, [A1])
    voce(w, CMD_START, None)
    a = aspetta_avviso(w, "1067")
    ok("Avvia un servizio che cade subito: l'avviso lo dice, con l'errore", "si è fermato" in a and "1067" in a, a)
    # Riavvia un Disabilitato avviato
    configura(SPENTO, SVC_DEMAND)
    pid = avvia_svc(SPENTO)
    configura(SPENTO, SVC_DISABLED)
    time.sleep(1.5)
    scegli_svc(w, SPENTO, [SPENTO])
    voce(w, CMD_RESTART, None)
    a = aspetta_avviso(w, "disabilitato")
    time.sleep(1.0)
    with Svc(SPENTO) as s:
        ok("Riavvia un Disabilitato: non si tocca, e lo dice", "disabilitato" in a and s.stato() == (RUNNING, pid), (a, s.stato(), pid))
    # la base e chi dipende da lei, scelti insieme
    avvia_svc(BASE)
    avvia_svc(FIGLIO)
    time.sleep(1.5)
    filtra(w, PREFISSO)
    visti = []
    for cmd, parola, stato in ((CMD_STOP, "fermati", STOPPED), (CMD_START, "avviati", RUNNING), (CMD_RESTART, "riavviati", RUNNING)):
        cursore_su(w, BASE)
        w.con([0x10], DOWN)  # Maiusc: fino a figlio, la riga dopo
        if cella(w, SC_KEY) != FIGLIO:
            raise B["Fermo"]("la riga dopo la base non è figlio")
        voce(w, cmd, [BASE, FIGLIO])
        a = aspetta_avviso(w, "2 servizi " + parola, 20)
        with Svc(BASE) as x, Svc(FIGLIO) as y:
            visti.append((a == "2 servizi " + parola and x.stato()[0] == stato == y.stato()[0], a))
    ok("Ferma, Avvia e Riavvia una base con chi dipende da lei, scelti insieme", all(v[0] for v in visti), visti)
    # tolto da Windows mentre si ferma
    avvia_svc(A3)
    time.sleep(1.5)
    scegli_svc(w, A3, [A3])
    with Svc(A3) as s:
        voce(w, CMD_RESTART, None)
        aspetta(A3, STOP_PENDING, 3)
        A.DeleteService(s.h)
        a = aspetta_avviso(w, "rimasto fermo", 10)
        chiave = eliminazione(A3)
    ok("Riavvia un servizio tolto mentre si ferma: «è rimasto fermo», e perché", a == A3 + " è rimasto fermo: Windows lo sta eliminando", (a, chiave))
    prova_eliminazione_e_passaggi(w)
    w.chiudi()
    # un arresto lento, coi tempi massimi divisi per 10: l'avviso a 2 s
    configura(A1, come="avvio=300 arresto=5000")
    configura(A2, come="avvio=300 arresto=3000")
    pid1, pid2 = avvia_svc(A1), avvia_svc(A2)
    os.environ["ZF_FRETTA"] = "10"
    try:
        w2 = B["Finestra"](["--scala=1"])
    finally:
        del os.environ["ZF_FRETTA"]
    try:
        parte(w2, 2)
        scegli_svc(w2, A1, [A1])
        voce(w2, CMD_RESTART, None)
        a = aspetta_avviso(w2, "appena è fermo")
        b = aspetta_avviso(w2, "riavviato")
        nuovo = aspetta(A1, RUNNING)
        ok("Riavvia con un arresto lento: lo dice, aspetta e riavvia", "appena è fermo" in a and b == A1 + " riavviato" and nuovo not in (None, pid1), (a, b))
        # chiuso a metà di un riavvio
        scegli_svc(w2, A2, [A2])
        voce(w2, CMD_RESTART, None)
        aspetta(A2, STOP_PENDING, 3)
        U.PostMessageW(w2.h, 0x10, 0, 0)
        time.sleep(0.5)
        nascosta, vivo = not U.IsWindowVisible(w2.h), w2.p.poll() is None
        try:
            w2.p.wait(10)
        except subprocess.TimeoutExpired:
            pass
        nuovo = aspetta(A2, RUNNING, 2)
        ok("[z]t chiuso a metà di un riavvio: la finestra sparisce, il servizio riparte, poi [z]t esce",
           nascosta and vivo and w2.p.poll() is not None and nuovo not in (None, pid2), (nascosta, vivo, w2.p.poll(), nuovo))
    finally:
        w2.chiudi()


# prova_azioni_finite per ultima: toglie a3 e cambia i tempi di a1 e a2
PROVE = [prova_blocco, prova_ferma_avvia_riavvia, prova_dipendenti, prova_disabilitato, prova_piu_righe, prova_filtro_e_gruppi,
         prova_pid, prova_impostazioni, prova_privilegio, prova_diagnosi, prova_chi_tiene_aperto, prova_apri_percorso, prova_admin_e_critico,
         prova_azioni_finite]


def main():
    global B, C, F, CSRSS
    # --togli in coda: il registro della corsa interrotta dice dove si era fermata
    sys.stdout = sys.stderr = open(ESITO, "a" if "--togli" in sys.argv else "w", encoding="utf-8", buffering=1)
    if not elevato():
        sys.exit("NO  lo script non ha i diritti")
    a = sys.argv[1:]
    if "--togli" in a:
        togli_rimasti()
        print("servizi rimasti: %s\nFINE" % (servizi_trovati() or "nessuno"))
        return
    solo = a[a.index("--solo") + 1].split(",") if "--solo" in a else [p.__name__ for p in PROVE]
    scelte = [p for p in PROVE if p.__name__ in solo]
    CSRSS = "--csrss" in a
    B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")
    C, F = B["C"], B["F"]
    if any(c == "z-t-dev" for _, _, c in F["finestre"]()):
        sys.exit("NO  z-t-dev è già aperto: non si tocca")
    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    stato = {"w": None}

    def pulisci():
        togli_servizi()  # per primi: se il resto fallisce, non restano
        try:
            if stato["w"]:
                stato["w"].chiudi()
                stato["w"] = None
            B["chiudi_tutti"]()
        except Exception as e:
            print("     chiusura: %r" % (e,))
        if prima is not None:
            open(imp, "wb").write(prima)
        elif os.path.exists(imp):
            os.remove(imp)
        for f in ("zqj-finto.exe", "zqj-trascina-me.txt"):
            try:
                os.remove(os.path.join(BUILD, f))
            except OSError:
                pass

    def scaduto():
        print("NO  tempo massimo")
        try:
            pulisci()
        finally:
            os._exit(1)

    t = threading.Timer(MASSIMO_S, scaduto)
    t.daemon = True
    t.start()
    atexit.register(togli_servizi)
    try:
        shutil.copyfile(B["PROVA"], B["FINTO"])
        open(os.path.join(BUILD, "zqj-trascina-me.txt"), "w").write("prova\n")
        crea_servizi()
        for prova in scelte:
            testo = C["IMPOSTAZIONI"]
            if prova is prova_filtro_e_gruppi:
                testo += "servizi_gruppo=avvio\n"
            if prova is prova_impostazioni:
                testo = testo.replace("dettaglio=0", "dettaglio=1")
            impostazioni(testo)
            w = stato["w"] = B["Finestra"](["--scala=1"])
            try:
                prova(w)
            except Exception as e:
                ok(prova.__name__, False, "%s: %s" % (type(e).__name__, e))
            finally:
                w.chiudi()
                stato["w"] = None
                for q in B["Proc"].tutti:
                    q.termina()
                for n in NOMI:
                    ferma_svc(n)
        if "--riavvio" in a:
            impostazioni(C["IMPOSTAZIONI"])
            for n in (A1, A2, A3):
                avvia_svc(n)
            prova_riavvio()
    except SystemExit as e:
        print(e)
    except Exception as e:
        print("NO  %s: %s" % (type(e).__name__, e))
    finally:
        pulisci()
        print("servizi rimasti: %s" % (servizi_trovati() or "nessuno"))
        print("%d prove, %d fallite" % (len(esiti), sum(1 for _, v in esiti if not v)))
        print("FINE")


if __name__ == "__main__":
    main()
