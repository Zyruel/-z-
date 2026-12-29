# [z]f — prove con più finestre dello stesso processo (Ctrl+N), senza lo strumento dello schermo.
# Uso:  python -I prove\finestre-prova.py <prova> [argomenti] [--exe <file.exe>] [--forza]
#   apri [n]            avvia z-f-dev con n finestre (predefinito 2) affiancate sulla cartella di
#                       prova e le lascia aperte: stampa PID e HWND, per le prove a schermo
#   rimetti             i dati di z-f-dev salvati da "apri", a finestre chiuse
#   impostazioni        un'opzione di [z]f cambiata in una finestra arriva all'altra (Ctrl+più,
#                       Ctrl+0); una della finestra no (Ctrl+B barra laterale, Alt+P anteprima)
#   tre [ordine]        tre finestre: Alt+Su in una cambia solo quella; poi le chiude nell'ordine
#                       dato (predefinito 012; 0 è la prima, sul thread principale) e il processo
#                       deve finire
#   giri [n]            n aperture e chiusure (predefinito 20): memoria con una e due finestre e
#                       dopo i giri, mediana di "finestra nuova: contenuto" nel registro
#   menu                il menu della shell (Shift+F10) aperto nella seconda: la prima risponde e
#                       scorre; una terza finestra chiusa toglie la sua finestra del menu
#   profili             profili.txt bloccato da un altro programma: un profilo creato in ognuna
#                       delle due finestre, la seconda chiusa, il file sbloccato: i profili si
#                       scrivono col processo vivo
#   scorri [s]          memoria con 1, 2 e 3 finestre, poi due che scorrono insieme per s secondi
#                       (predefinito 6): frame e attese del contesto D3D nel registro alla chiusura
#                       di ogni finestra (solo ZF_DEV; prompt 036, un device per tutte)
#   persa               GPU persa simulata (ZF_GPU_PERSA) con due finestre: una perdita, un
#                       ripristino per ognuna, tutte e due ridisegnano (solo ZF_DEV)
#   esterno [separate]  una cartella consegnata da fuori (una seconda riga di comando, come un doppio
#                       clic) con due finestre: va nella finestra più in alto, anche cambiando quale,
#                       e anche con la prima chiusa. Con "separate" (finestre_separate=1) apre invece
#                       una finestra nuova ogni volta
#   nascosta [scheda]   schede.txt: la copia di 6000 file nella prima di due finestre, tutte e due
#                       chiuse, poi una cartella da fuori (finestre_separate=1): il file torna "aperto="
#                       con la sola finestra nuova, e alla fine pulito. Con "scheda" senza
#                       finestre_separate: la principale nascosta torna visibile (sessionReshown)
#   crash               schede.txt dopo un crash vero (processo ucciso per PID con due finestre): il
#                       file resta con "aperto=" e le due finestre, il processo nuovo le riapre
#   bloccato            come crash, ma con schede.txt aperto da un altro programma all'avvio: le due
#                       finestre tornano lo stesso quando si sblocca
#   riavvio [icona]     il riavvio dopo un aggiornamento (messaggio z-f-dev.riavvio) con due finestre:
#                       il processo finisce e ne parte uno, le due finestre tornano al loro posto.
#                       Con "icona" la seconda è ridotta a icona e deve tornare ridotta. Con "uno"
#                       la sola principale, senza tastiera: processo nuovo, riga di comando, posto
#   aggiornamento       il controllo degli aggiornamenti chiesto dalla seconda di due finestre, chiusa
#                       prima dell'esito: la prima deve poterne chiedere un altro (server di prova
#                       interno, messaggio z-f-dev.controlla; senza tastiera)
# Alla fine di ogni prova: le righe nuove del registro (build\z-f-log.txt, accanto all'exe).
#
# Perché: nelle prove del prompt 038 due sessioni di fila hanno riscritto nello scratchpad gli
# stessi aiuti (avviare z-f-dev, Ctrl+N, posare le finestre, tasti e mouse, cattura e confronto dei
# pixel, memoria, chiusura per HWND) e una decina di script sopra, persi a fine sessione.
#
# Da un altro script (scratchpad), gli aiuti senza la riga di comando:
#   import runpy; zf = runpy.run_path(r"<progetto>\prove\finestre-prova.py")
#   p = zf["Prova"](); w1 = p.avvia(); w2 = p.nuova(w1); ...; p.chiudi_tutte()
#
# Sicurezza (skill /prova, sezioni 2 e 4):
# - i tasti sono veri (SendInput) e vanno alla finestra davanti: la prova parte solo se il PC è
#   fermo da 20 s e prima di ogni tasto (anche l'Alt che porta davanti una finestra) controlla che
#   davanti ci sia una finestra sua, se no si ferma e chiude le sue finestre. La rotellina va con
#   PostMessage (come rotella.py, qui per HWND). Il mouse vero solo per i gesti che lo vogliono
#   (prompt 137): clic(x, y), trascina(da, a, mod=(CTRL,), esc_a=…) e un Explorer aperto da qui con
#   explorer(cartella, seleziona=…), chiuso con chiudi_esplora(); si parte e si rilascia solo su
#   finestre della prova (z-f-dev avviato qui, Explorer aperto qui), i modificatori si rilasciano
#   sempre e giu() dice se qualcosa è rimasto premuto. Una voce di [z]f si trascina solo se è già
#   selezionata: prima clic(), poi trascina();
# - le prove senza tasti né mouse ("aggiornamento" e "riavvio uno") non hanno bisogno del fuoco: le
#   finestre partono in fondo, senza attivarsi (ZF_DIETRO, solo build di prova; i processi avviati da
#   loro lo ereditano) e non coprono chi usa il PC. Le altre restano davanti perché mandano tasti veri
#   (Ctrl+N, Alt+Su, Ctrl+A/C/V…), che vanno alla finestra in primo piano: anche quelle che li usano
#   solo per aprire la seconda finestra ("giri", "scorri", "persa", "crash", "bloccato");
# - si chiudono solo le finestre del processo avviato qui (WM_CLOSE per HWND), mai per nome;
# - solo una build con ZF_DEV (dati in %APPDATA%\z-f-dev, mai quelli di Zyruel);
# - parte solo se non ci sono altri z-f-dev aperti (dati e messaggi tra finestre sono di tutto
#   z-f-dev) e rimette i file di %APPDATA%\z-f-dev com'erano prima, a processo finito; diversamente
#   da dati-dev.sh toglie anche i .txt nuovi (profili.txt creato dalla prova);
# - --forza salta la pausa di 20 s e il controllo degli altri z-f-dev aperti (Zyruel lo sa e non
#   tocca niente; i tasti di una prova contano come uso del PC per la prova dopo).
# Con "apri" i dati si salvano all'avvio e si rimettono, a finestre chiuse, con "rimetti".
import ctypes, os, re, shutil, socket, subprocess, sys, threading, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")  # i messaggi di sys.exit
u =ctypes.windll.user32
g = ctypes.windll.gdi32
k = ctypes.windll.kernel32
u.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))  # pixel veri, come la finestra di [z]f
k.CreateFileW.restype = ctypes.c_void_p
u.SendMessageTimeoutW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM, W.UINT, W.UINT, ctypes.POINTER(ctypes.c_size_t)]
u.WindowFromPoint.argtypes = [W.POINT]  # una HWND a 64 bit non va troncata: restype dichiarati
u.WindowFromPoint.restype = W.HWND
u.GetAncestor.argtypes = [W.HWND, W.UINT]
u.GetAncestor.restype = W.HWND
u.GetForegroundWindow.restype = W.HWND
u.GetWindow.argtypes = [W.HWND, W.UINT]
u.GetWindow.restype = W.HWND

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEMP = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova")
CARTELLA = os.path.join(TEMP, "finestre")       # file finti, rifatta a ogni avvio
COPIA_DATI = os.path.join(TEMP, "dati-finestre-prova")
DATI = os.path.join(os.environ["APPDATA"], "z-f-dev")
CLASSE = "z-f-dev"
CTRL, SHIFT, ALT = 0x11, 0x10, 0x12
MOUSE_MOVE, MOUSE_SU, MOUSE_GIU, MOUSE_ASSOLUTO, MOUSE_SCHERMO_INTERO = 0x0001, 0x0004, 0x0002, 0x8000, 0x4000
VK_RETURN, VK_ESCAPE, VK_END, VK_HOME, VK_LEFT, VK_UP, VK_F10 = 0x0D, 0x1B, 0x23, 0x24, 0x25, 0x26, 0x79
WM_CLOSE, WM_MOUSEWHEEL = 0x0010, 0x020A
LIBERO_S = 20
BLOCCO_S = float(os.environ.get("ZF_BLOCCO_S", "0.07"))  # quanto tiene bloccato schede.txt la prova "bloccato"


class KI(ctypes.Structure):
    _fields_ = [("wVk", W.WORD), ("wScan", W.WORD), ("dwFlags", W.DWORD), ("time", W.DWORD), ("dwExtraInfo", ctypes.c_size_t)]


class MI(ctypes.Structure):
    _fields_ = [("dx", W.LONG), ("dy", W.LONG), ("mouseData", W.DWORD), ("dwFlags", W.DWORD), ("time", W.DWORD), ("dwExtraInfo", ctypes.c_size_t)]


class INP(ctypes.Structure):
    class _U(ctypes.Union):
        _fields_ = [("ki", KI), ("mi", MI), ("pad", ctypes.c_byte * 32)]
    _anonymous_ = ("u",)
    _fields_ = [("type", W.DWORD), ("u", _U)]


class LII(ctypes.Structure):
    _fields_ = [("cbSize", W.UINT), ("dwTime", W.DWORD)]


class Ferma(Exception):
    pass


def libero_s():
    l = LII(); l.cbSize = ctypes.sizeof(LII)
    u.GetLastInputInfo(ctypes.byref(l))
    return ((k.GetTickCount() - l.dwTime) & 0xFFFFFFFF) / 1000


def processi(nome):
    r = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + nome, "/FO", "CSV", "/NH"], capture_output=True, text=True, errors="replace")  # tasklist scrive in OEM: "Nessuna attività" rompe -X utf8
    return [int(m) for m in re.findall(r'^"[^"]*","(\d+)"', r.stdout, re.M)]


def area_lavoro():
    r = W.RECT()
    u.SystemParametersInfoW(0x0030, 0, ctypes.byref(r), 0)  # SPI_GETWORKAREA, monitor principale
    return r.left, r.top, r.right, r.bottom


def prepara_cartella():
    """La cartella di prova: solo file di testo, così l'osservatore resta fermo (la cartella di
    cartella.sh dà da sola 2 notifiche e 1 ricarica), e abbastanza da far scorrere la lista"""
    if os.path.isdir(CARTELLA):
        shutil.rmtree(CARTELLA)
    for sotto in ("sotto", "altra", "terza"):  # "esterno": una cartella diversa a ogni consegna
        os.makedirs(os.path.join(CARTELLA, sotto))
    for i in range(1, 201):
        with open(os.path.join(CARTELLA, "file-%03d.txt" % i), "w", encoding="utf-8") as f:
            f.write("riga %d\n" % i)
    return CARTELLA


class Prova:
    def __init__(self, exe=None):
        self.exe = exe or os.path.join(ROOT, "build", "z-f-dev.exe")
        self.registro = os.path.join(os.path.dirname(self.exe), "z-f-log.txt")
        self.proc = None
        self.pid = 0
        self.esplora = set()  # le finestre di Explorer aperte da qui con explorer(): le sole che si toccano
        self.esplora_proc = set()  # i PID di explorer.exe nati con quelle finestre
        self.inizio_registro = os.path.getsize(self.registro) if os.path.exists(self.registro) else 0
        self.dietro = False  # le finestre restano in fondo (ZF_DIETRO): posa() non le porta davanti

    # --- finestre ---
    def finestre(self):
        out = []

        @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
        def cerca(h, _):
            q = W.DWORD()
            u.GetWindowThreadProcessId(h, ctypes.byref(q))
            c = ctypes.create_unicode_buffer(32)
            u.GetClassNameW(h, c, 32)
            if q.value == self.pid and c.value == CLASSE and u.IsWindowVisible(h):
                out.append(h)
            return True
        u.EnumWindows(cerca, 0)
        return out

    def finestre_di_classe(self, classe):
        """Anche quelle nascoste (la finestra di un thread del menu della shell)"""
        n = [0]

        @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
        def cerca(h, _):
            q = W.DWORD()
            u.GetWindowThreadProcessId(h, ctypes.byref(q))
            c = ctypes.create_unicode_buffer(32)
            u.GetClassNameW(h, c, 32)
            if q.value == self.pid and c.value == classe:
                n[0] += 1
            return True
        u.EnumWindows(cerca, 0)
        return n[0]

    def avvia(self, cartella=None, principale=False, altri=()):
        """Il processo con la prima finestra (--new-window: separato dalle finestre di Zyruel). Con
        principale è il processo che riceve le cartelle aperte da fuori (senza --new-window: la
        prova parte solo senza altri z-f-dev aperti, quindi non consegna a nessuno). altri: argomenti
        in più (--aggiorna-da=…)"""
        if cartella and os.path.isabs(cartella) and not os.path.exists(cartella):
            raise Ferma("la cartella di prova non c'è più: %s (al suo posto si aprirebbe quella dell'utente)" % cartella)
        args =[self.exe] + ([] if principale else ["--new-window"]) + list(altri) + ([cartella] if cartella else [])
        self.proc = subprocess.Popen(args, cwd=ROOT)
        self.pid = self.proc.pid
        for _ in range(100):
            time.sleep(0.05)
            if self.finestre():
                break
        else:
            raise Ferma("la prima finestra non compare")
        time.sleep(1.5)  # contenuto, icone, barra laterale
        return self.finestre()[0]

    def nuova(self, da):
        """Ctrl+N nella finestra da; la finestra nuova"""
        vecchie = set(self.finestre())
        self.davanti(da)
        self.tasto(ord("N"), CTRL)
        for _ in range(80):
            time.sleep(0.05)
            n = [h for h in self.finestre() if h not in vecchie]
            if n:
                time.sleep(1.2)
                return n[0]
        raise Ferma("Ctrl+N: nessuna finestra nuova")

    def posa(self, h, i, n):
        """La finestra i di n, affiancate nell'area di lavoro del monitor principale"""
        l, t, r, b = area_lavoro()
        w = (r - l) // n
        u.ShowWindow(h, 4 if self.dietro else 1)  # SW_SHOWNOACTIVATE o SW_SHOWNORMAL (che la porterebbe davanti)
        u.SetWindowPos(h, 0, l + w * i, t, w - 8, min(b - t, 1000), 0x14)  # SWP_NOZORDER | SWP_NOACTIVATE
        time.sleep(0.3)

    def in_fondo(self, h):
        """h è in fondo, dove la mette ZF_DIETRO: sotto di lei, nell'ordine Z, solo il desktop e le finestre
        di questa prova. Una finestra mostrata senza ZF_DIETRO va invece subito sotto quella in primo piano,
        sopra le finestre nascoste di Windows"""
        sotto = h
        while True:
            sotto = u.GetWindow(sotto, 2)  # GW_HWNDNEXT
            if not sotto:
                return True
            c = ctypes.create_unicode_buffer(32)
            u.GetClassNameW(sotto, c, 32)
            # una finestra ridotta a icona è "visibile" e va in fondo quando la riducono: non conta
            if (u.IsWindowVisible(sotto) and not u.IsIconic(sotto) and c.value not in ("Progman", "WorkerW")
                    and not self._della_prova(sotto)):
                return False

    def _davanti_senza_tasti(self, h):
        """Con il PC fermo da ore Windows non lascia attivare una finestra di un altro processo, e davanti resta
        l'app di Claude (o un'altra): la finestra va davanti senza mandare tasti a nessuno (SetForegroundWindow
        col thread di input di chi sta davanti). Solo se nessuno usa il PC (LIBERO_S)"""
        fg = u.GetForegroundWindow()
        if fg == h:
            return
        if libero_s() < LIBERO_S:
            raise Ferma("davanti c'è un'altra finestra e il PC non è fermo da %d s: qualcuno lo usa" % LIBERO_S)
        t_fg = u.GetWindowThreadProcessId(fg, None)
        t_me = ctypes.windll.kernel32.GetCurrentThreadId()
        u.AttachThreadInput(t_me, t_fg, True)
        u.SetForegroundWindow(h)
        u.BringWindowToTop(h)
        u.AttachThreadInput(t_me, t_fg, False)
        time.sleep(0.4)
        if u.GetForegroundWindow() != h:
            raise Ferma("la finestra non è venuta davanti")

    def davanti(self, h):
        # Davanti non c'è una finestra della prova: niente tasti (l'Alt aprirebbe la barra dei menu a un'app di Zyruel)
        if not self._della_prova(u.GetForegroundWindow()):
            return self._davanti_senza_tasti(h)
        # Alt premuto e rilasciato: Windows lascia passare SetForegroundWindow da un altro processo.
        # Prima il controllo: con un'app di Zyruel davanti, l'Alt le aprirebbe la barra dei menu
        self._nostra_davanti()
        for _ in range(3):  # il blocco del cambio di finestra di Windows a volte rifiuta il primo (18/12, da Explorer a z-f-dev)
            self._nostra_davanti()  # a ogni giro: se è venuta davanti un'app di Zyruel, l'Alt non va a lei
            self._key(ALT, False); self._key(ALT, True)
            u.SetForegroundWindow(h)
            time.sleep(0.3)
            if u.GetForegroundWindow() == h:
                return
        raise Ferma("la finestra non è venuta davanti")

    def chiudi(self, h):
        u.PostMessageW(h, WM_CLOSE, 0, 0)

    def attendi_n(self, n, s=4):
        for _ in range(int(s / 0.05)):
            if len(self.finestre()) == n:
                return True
            time.sleep(0.05)
        return False

    def vivo(self):
        """Il processo di adesso è ancora in vita (dopo un riavvio non è più quello avviato qui)"""
        if self.pid == self.proc.pid:
            return self.proc.poll() is None
        return self.pid in processi(os.path.basename(self.exe))

    def fine(self, attesa=5):
        """True se il processo è finito da solo dopo la chiusura delle finestre"""
        if self.pid != self.proc.pid:
            t0 = time.time()
            while time.time() - t0 < attesa:
                if not self.vivo():
                    return True
                time.sleep(0.2)
            return False
        try:
            self.proc.wait(attesa)
            return True
        except subprocess.TimeoutExpired:
            return False

    def consegna(self, cartella):
        """Una cartella aperta da fuori, come un doppio clic: una seconda riga di comando che la dà
        al processo principale e finisce subito"""
        subprocess.run([self.exe, cartella], cwd=ROOT, timeout=15)

    def chiudi_tutte(self):
        self.chiudi_esplora()
        if not self.proc or not self.vivo():
            return
        for h in self.finestre():
            self.chiudi(h)
        if not self.fine(8):
            print("il processo %d non finisce: lo chiudo per PID" % self.pid)
            subprocess.run(["taskkill", "/PID", str(self.pid)], capture_output=True)
            if not self.fine(5):
                subprocess.run(["taskkill", "/F", "/PID", str(self.pid)], capture_output=True)

    # --- tastiera (vera) e rotellina (messaggio) ---
    def _key(self, vk, up):
        i = INP(); i.type = 1; i.ki = KI(vk, 0, 2 if up else 0, 0, 0)
        u.SendInput(1, ctypes.byref(i), ctypes.sizeof(INP))

    def _della_prova(self, h):
        """h (o la sua finestra radice) è di z-f-dev avviato qui, o un Explorer aperto da qui: per
        PID non basta, explorer.exe è anche il desktop e la barra delle applicazioni di Zyruel"""
        if not h:
            return False
        r = u.GetAncestor(h, 2) or h  # GA_ROOT
        q = W.DWORD()
        u.GetWindowThreadProcessId(r, ctypes.byref(q))
        return q.value == self.pid or r in self.esplora

    def _nostra_davanti(self):
        if not self._della_prova(u.GetForegroundWindow()):
            raise Ferma("davanti non c'è una finestra della prova (qualcuno usa il PC?)")

    def tasto(self, vk, *mod):
        self._nostra_davanti()
        for m in mod: self._key(m, False)
        self._key(vk, False); time.sleep(0.03); self._key(vk, True)
        for m in reversed(mod): self._key(m, True)
        time.sleep(0.05)

    def scrivi(self, testo):
        self._nostra_davanti()
        for ch in testo:
            for up in (0, 2):
                i = INP(); i.type = 1; i.ki = KI(0, ord(ch), 4 | up, 0, 0)  # KEYEVENTF_UNICODE
                u.SendInput(1, ctypes.byref(i), ctypes.sizeof(INP))
        time.sleep(0.05)

    # --- mouse vero (SendInput) ---
    # Un modificatore tenuto mentre il mouse è premuto va mandato come lo manda la tastiera: il
    # tasto sinistro con il suo scan code. Con il solo VK_MENU (_key) l'OLE non vede l'Alt premuto
    # prima del pulsante: il trascinamento diventa uno spostamento, non un collegamento (18/12)
    _MOD = {CTRL: (0xA2, 0x1D), SHIFT: (0xA0, 0x2A), ALT: (0xA4, 0x38)}

    def _mod(self, vk, up):
        v, scan = self._MOD[vk]
        i = INP(); i.type = 1; i.ki = KI(v, scan, 2 if up else 0, 0, 0)
        u.SendInput(1, ctypes.byref(i), ctypes.sizeof(INP))

    def _mouse(self, flag, x=None, y=None):
        """Un evento del mouse vero; con x e y (pixel dello schermo) il cursore va lì"""
        i = INP(); i.type = 0
        dx = dy = 0
        if x is not None:
            vx, vy, vw, vh = (u.GetSystemMetrics(n) for n in (76, 77, 78, 79))  # il desktop virtuale
            dx = int((x - vx) * 65535 / (vw - 1) + 0.5)
            dy = int((y - vy) * 65535 / (vh - 1) + 0.5)
            flag |= MOUSE_MOVE | MOUSE_ASSOLUTO | MOUSE_SCHERMO_INTERO
        i.mi = MI(dx, dy, 0, flag, 0, 0)
        u.SendInput(1, ctypes.byref(i), ctypes.sizeof(INP))

    def sotto_mouse(self, x, y):
        """La finestra radice sotto il punto è della prova: prima di premere o rilasciare il mouse,
        che sul desktop o in un'altra app farebbe un danno a Zyruel"""
        return self._della_prova(u.WindowFromPoint(W.POINT(int(x), int(y))))

    def clic(self, x, y, mod=()):
        """Un clic sinistro vero in (x, y), con i tasti di mod: una voce di [z]f si trascina solo se
        è già selezionata (altrimenti parte il rettangolo di selezione), quindi prima si clicca"""
        self._nostra_davanti()
        if not self.sotto_mouse(x, y):
            raise Ferma("il punto %s non è su una finestra della prova" % ((x, y),))
        premuti = []
        try:
            self._mouse(0, x, y)
            time.sleep(0.15)
            for m in mod:
                self._mod(m, False); premuti.append(m)
            self._mouse(MOUSE_GIU); premuti.append(0x01)
            time.sleep(0.05)
            self._mouse(MOUSE_SU); premuti.remove(0x01)
        finally:
            if 0x01 in premuti:
                self._mouse(MOUSE_SU)
            for m in reversed(premuti):
                if m != 0x01:
                    self._mod(m, True)
            time.sleep(0.7)  # oltre GetDoubleClickTime (500 ms): la pressione dopo non è un doppio clic
        resto = self.giu()
        if resto:
            raise Ferma("dopo il clic restano premuti: %s" % ", ".join(resto))

    @staticmethod
    def giu():
        """Ctrl, Alt, Maiusc e il pulsante sinistro ancora premuti (per nome): dopo ogni gesto deve
        essere vuoto. Un Ctrl rimasto giù tocca il PC di Zyruel"""
        return [n for vk, n in ((CTRL, "Ctrl"), (ALT, "Alt"), (SHIFT, "Maiusc"), (0x01, "pulsante sinistro"))
                if u.GetAsyncKeyState(vk) & 0x8000]

    @staticmethod
    def cursore():
        """L'handle del cursore di sistema di adesso (u.LoadCursorW(0, 32648) è IDC_NO, il divieto):
        i cursori di sistema hanno lo stesso handle in ogni processo, quindi si legge anche da qui"""
        class CI(ctypes.Structure):
            _fields_ = [("cbSize", W.DWORD), ("flags", W.DWORD), ("hCursor", ctypes.c_void_p), ("pt", W.POINT)]
        c = CI(); c.cbSize = ctypes.sizeof(CI)
        u.GetCursorInfo(ctypes.byref(c))
        return c.hCursor

    def trascina(self, da, a, mod=(), passi=20, esc_a=None, attesa=0.4, prima_su=None):
        """Un trascinamento col mouse vero da da a a (pixel dello schermo): i tasti di mod giù, il
        pulsante giù, il cursore a passi (l'OLE parte oltre la soglia di trascinamento e vuole il
        movimento vero), una pausa sul bersaglio, il pulsante su, i tasti su. Con esc_a un Esc vero
        a quel passo (1…passi), a pulsante premuto; con prima_su una funzione chiamata sul bersaglio
        un attimo prima di rilasciare (il cursore, una foto). I tasti si rilasciano sempre, anche dopo un
        errore: se qualcosa resta giù, Ferma. Parte solo con davanti una finestra della prova, e
        solo da e verso finestre della prova"""
        self._nostra_davanti()
        for p in (da, a):
            if not self.sotto_mouse(*p):
                raise Ferma("il punto %s non è su una finestra della prova" % (p,))
        premuti = []
        try:
            self._mouse(0, *da)
            time.sleep(0.15)
            for m in mod:
                self._mod(m, False); premuti.append(m)
            time.sleep(0.05)
            self._mouse(MOUSE_GIU); premuti.append(0x01)
            time.sleep(0.1)
            for n in range(1, passi + 1):
                self._mouse(0, da[0] + (a[0] - da[0]) * n // passi, da[1] + (a[1] - da[1]) * n // passi)
                time.sleep(0.03)
                if n == esc_a:
                    self._key(VK_ESCAPE, False); time.sleep(0.03); self._key(VK_ESCAPE, True)
                    time.sleep(0.05)
            time.sleep(attesa)
            if prima_su:
                prima_su()  # a pulsante ancora premuto sul bersaglio: il cursore, uno schermo
            self._mouse(MOUSE_SU); premuti.remove(0x01)
        finally:
            if 0x01 in premuti:
                self._mouse(MOUSE_SU)
            for m in reversed(premuti):
                if m != 0x01:
                    self._mod(m, True)
            time.sleep(0.1)
        resto = self.giu()
        if resto:
            raise Ferma("dopo il trascinamento restano premuti: %s" % ", ".join(resto))

    # --- Explorer, solo quello aperto da qui ---
    @staticmethod
    def _finestre_di_classe(classe):
        out = []

        @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
        def cerca(h, _):
            c = ctypes.create_unicode_buffer(64)
            u.GetClassNameW(h, c, 64)
            if c.value == classe and u.IsWindowVisible(h):
                out.append(h)
            return True
        u.EnumWindows(cerca, 0)
        return out

    @staticmethod
    def _titolo(h):
        t = ctypes.create_unicode_buffer(256)
        u.GetWindowTextW(h, t, 256)
        return t.value

    def explorer(self, cartella, seleziona=None, attesa=8):
        """Una finestra di Explorer sulla cartella (con seleziona, il file da tenere selezionato):
        la sua HWND, una CabinetWClass che prima non c'era. Si chiude con chiudi_esplora(), che
        manda WM_CLOSE solo a queste. Se al suo posto si apre un [z]f (con "[z]f al posto di
        Explorer" attivo) Ferma: non è una finestra della prova e non si tocca"""
        prima = set(self._finestre_di_classe("CabinetWClass"))
        zf_prima = set(self._finestre_di_classe("z-f")) | set(self._finestre_di_classe("z-f-dev"))
        proc_prima = set(processi("explorer.exe"))
        subprocess.Popen(["explorer.exe", "/select," + seleziona if seleziona else cartella])
        t0 = time.time()
        while time.time() - t0 < attesa:
            time.sleep(0.1)
            # la finestra è la nostra se il titolo porta il nome della cartella: una finestra aperta
            # nel frattempo da Zyruel non si adotta (né si chiude)
            nome = os.path.basename((os.path.dirname(seleziona) if seleziona else cartella).rstrip("\\/")).lower()
            nuove = [h for h in self._finestre_di_classe("CabinetWClass") if h not in prima
                     and nome in self._titolo(h).lower()]
            if nuove:
                self.esplora.add(nuove[0])
                # a volte la finestra è di un explorer.exe nuovo (18/12: 183 MB, senza finestre
                # dopo la chiusura): solo se è il processo di questa finestra e prima non c'era,
                # si chiude per PID con chiudi_esplora
                q = W.DWORD(); u.GetWindowThreadProcessId(nuove[0], ctypes.byref(q))
                if q.value not in proc_prima:
                    self.esplora_proc.add(q.value)
                time.sleep(1.0)  # elenco e icone
                return nuove[0]
        zf = (set(self._finestre_di_classe("z-f")) | set(self._finestre_di_classe("z-f-dev"))) - zf_prima
        if zf:
            raise Ferma("si è aperto un [z]f al posto di Explorer (\"[z]f al posto di Explorer\" è attivo): non è una finestra della prova, non la tocco")
        raise Ferma("Explorer non apre la finestra entro %d s" % attesa)

    def chiudi_esplora(self):
        for h in list(self.esplora):
            if u.IsWindow(h):
                u.PostMessageW(h, WM_CLOSE, 0, 0)
        for _ in range(40):
            if not any(u.IsWindow(h) for h in self.esplora):
                break
            time.sleep(0.1)
        self.esplora = {h for h in self.esplora if u.IsWindow(h)}
        if self.esplora:
            print("Explorer: %d finestre non si sono chiuse" % len(self.esplora))
        else:  # senza finestre aperte da qui, l'explorer.exe nato con loro non serve più
            for pid in self.esplora_proc:
                subprocess.run(["taskkill", "/F", "/PID", str(pid)], capture_output=True)  # senza finestre non c'è WM_CLOSE da mandare
            self.esplora_proc = set()

    def rotella(self, h, scatti, fx=None, fy=None):
        """WM_MOUSEWHEEL al centro della finestra, come rotella.py: niente mouse vero. Con fx, fy (frazioni dell'area
        interna: per esempio 0.25 e 0.5 nel riquadro sinistro di una finestra a due riquadri) nel punto scelto"""
        if fx is not None and fy is not None:
            r = W.RECT(); u.GetClientRect(h, ctypes.byref(r))
            o = W.POINT(0, 0); u.ClientToScreen(h, ctypes.byref(o))
            x, y = o.x + int(r.right * fx), o.y + int(r.bottom * fy)
        else:
            r = W.RECT(); u.GetWindowRect(h, ctypes.byref(r))
            x, y = (r.left + r.right) // 2, (r.top + r.bottom) // 2
        u.PostMessageW(h, WM_MOUSEWHEEL, (ctypes.c_uint16(scatti * 120).value << 16), (y << 16) | (x & 0xFFFF))

    def risponde(self, h):
        """ms per una risposta a WM_NULL (None se non risponde entro 1 s)"""
        t0 = time.perf_counter()
        r = ctypes.c_size_t()
        ok = u.SendMessageTimeoutW(h, 0, 0, 0, 2, 1000, ctypes.byref(r))  # SMTO_ABORTIFHUNG
        return (time.perf_counter() - t0) * 1000 if ok else None

    # --- pixel, memoria, registro ---
    def cattura(self, h):
        # Solo l'area interna: GetWindowRect comprende i bordi invisibili di DWM, dove si vede ciò
        # che sta sotto e cambierebbe il confronto
        r = W.RECT(); u.GetClientRect(h, ctypes.byref(r))
        o = W.POINT(0, 0); u.ClientToScreen(h, ctypes.byref(o))
        w, hh = r.right, r.bottom
        sdc = u.GetDC(0); mdc = g.CreateCompatibleDC(sdc); bmp = g.CreateCompatibleBitmap(sdc, w, hh)
        g.SelectObject(mdc, bmp); g.BitBlt(mdc, 0, 0, w, hh, sdc, o.x, o.y, 0x00CC0020)
        buf = ctypes.create_string_buffer(w * hh * 4)

        class BIH(ctypes.Structure):
            _fields_ = [("biSize", W.DWORD), ("biWidth", W.LONG), ("biHeight", W.LONG), ("biPlanes", W.WORD),
                        ("biBitCount", W.WORD), ("biCompression", W.DWORD), ("biSizeImage", W.DWORD),
                        ("a", W.LONG), ("b", W.LONG), ("c", W.DWORD), ("d", W.DWORD)]
        bi = BIH(); bi.biSize = ctypes.sizeof(BIH); bi.biWidth = w; bi.biHeight = -hh; bi.biPlanes = 1; bi.biBitCount = 32
        g.GetDIBits(mdc, bmp, 0, hh, buf, ctypes.byref(bi), 0)
        g.DeleteObject(bmp); g.DeleteDC(mdc); u.ReleaseDC(0, sdc)
        return buf.raw

    @staticmethod
    def diversi(a, b):
        if len(a) != len(b):
            return -1
        if a == b:  # il caso più comune, subito: il conto pixel per pixel in Python costa secondi
            return 0
        return sum(1 for i in range(0, len(a), 4) if a[i:i + 3] != b[i:i + 3])

    def png(self, h, file):
        """La finestra in un PNG coi pixel veri (prove\\cattura.ps1)"""
        r = W.RECT(); u.GetWindowRect(h, ctypes.byref(r))
        larg = u.GetSystemMetrics(0)
        subprocess.run(["powershell", "-NoProfile", "-File", os.path.join(ROOT, "prove", "cattura.ps1"),
                        str(r.left), str(r.top), str(r.right - r.left), str(r.bottom - r.top), file, str(larg)],
                       capture_output=True)
        return file

    def memoria(self, nome):
        r = subprocess.run(["powershell", "-NoProfile", "-File", os.path.join(ROOT, "prove", "memoria.ps1"),
                            "-Ids", str(self.pid), "-Label", nome], capture_output=True, text=True)
        print(r.stdout.strip())

    def righe_registro(self):
        if not os.path.exists(self.registro):
            return []
        with open(self.registro, "rb") as f:
            f.seek(self.inizio_registro)
            return f.read().decode("utf-8", "replace").splitlines()


# --- dati di z-f-dev: salvati prima e rimessi a processo finito ---
def salva_dati():
    if os.path.isdir(COPIA_DATI):
        shutil.rmtree(COPIA_DATI)
    os.makedirs(COPIA_DATI)
    if os.path.isdir(DATI):
        for n in os.listdir(DATI):
            if n.endswith(".txt"):
                shutil.copy2(os.path.join(DATI, n), COPIA_DATI)


def rimetti_dati():
    if not os.path.isdir(DATI):
        return
    for n in os.listdir(DATI):
        if n.endswith(".txt") and not os.path.exists(os.path.join(COPIA_DATI, n)):
            os.remove(os.path.join(DATI, n))  # scritto dalla prova
    for n in os.listdir(COPIA_DATI):
        shutil.copy2(os.path.join(COPIA_DATI, n), DATI)


def esito(nome, ok, dettaglio=""):
    print("%-48s %s  %s" % (nome, "OK" if ok else "NO", dettaglio))
    return ok


# --- le prove ---
def prova_apri(p, args):
    n = int(args[0]) if args else 2
    w = [p.avvia(CARTELLA)]
    p.posa(w[0], 0, n)
    for i in range(1, n):
        w.append(p.nuova(w[0]))
        p.posa(w[i], i, n)
    print("PID %d, finestre (HWND): %s" % (p.pid, " ".join(str(h) for h in w)))
    # taskkill senza /F chiude una finestra per volta (4/12: due finestre, due taskkill)
    print("si chiudono con taskkill //PID %d, una volta per finestra; poi i dati di z-f-dev con:" % p.pid)
    print("python -I prove/finestre-prova.py rimetti")
    return True


def prova_rimetti(p, args):
    if not os.path.isdir(COPIA_DATI):
        raise Ferma("nessuna copia dei dati: la fa \"apri\" all'avvio")
    rimetti_dati()
    return esito("dati di z-f-dev rimessi", True)


def prova_impostazioni(p, args):
    w1 = p.avvia(CARTELLA)
    p.posa(w1, 0, 2)
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    time.sleep(0.8)
    ok = True
    casi = [("Ctrl+più (testo, di [z]f)", (0xBB, CTRL), True),
            ("Ctrl+0 (testo, di [z]f)", (ord("0"), CTRL), True),
            ("Ctrl+B (barra laterale, della finestra)", (ord("B"), CTRL), False),
            ("Ctrl+B di nuovo", (ord("B"), CTRL), False),
            ("Alt+P (anteprima, della finestra)", (ord("P"), ALT), False),
            ("Alt+P di nuovo", (ord("P"), ALT), False)]
    for nome, (vk, mod), attesa in casi:
        p.davanti(w1)
        time.sleep(0.4)
        prima = p.cattura(w2)
        p.tasto(vk, mod)
        time.sleep(0.8)
        d = p.diversi(prima, p.cattura(w2))
        ok &= esito(nome, (d > 0) == attesa, "pixel cambiati nella seconda: %d" % d)
    p.chiudi(w2); time.sleep(0.8); p.chiudi(w1)
    return esito("processo finito", p.fine()) and ok


def prova_tre(p, args):
    ordine = [int(c) for c in (args[0] if args else "012")]
    if sorted(ordine) != [0, 1, 2]:
        raise Ferma("ordine: le cifre 0, 1 e 2, una volta ciascuna (per esempio 201)")
    w = [p.avvia(CARTELLA)]
    p.posa(w[0], 0, 3)
    for i in (1, 2):
        w.append(p.nuova(w[0]))
        p.posa(w[i], i, 3)
    time.sleep(1)
    ok = True
    for i in range(3):
        p.davanti(w[i])
        prima = [p.cattura(h) for h in w]
        p.tasto(VK_UP, ALT)  # la cartella sopra
        time.sleep(0.8)
        d = [p.diversi(a, b) for a, b in zip(prima, [p.cattura(h) for h in w])]
        ok &= esito("Alt+Su nella %d cambia solo quella" % i, d[i] > 0 and all(d[j] == 0 for j in range(3) if j != i),
                    "pixel cambiati %s" % d)
        p.tasto(VK_LEFT, ALT)  # indietro
        time.sleep(0.6)
    for n, i in enumerate(ordine):
        p.chiudi(w[i])
        restano = 2 - n
        if restano:
            ok &= esito("chiusa la %d: restano %d finestre" % (i, restano), p.attendi_n(restano) and p.proc.poll() is None)
    return esito("chiusa l'ultima: processo finito", p.fine()) and ok


def prova_giri(p, args):
    n = int(args[0]) if args else 20
    w1 = p.avvia(CARTELLA)
    p.posa(w1, 0, 2)
    time.sleep(4)
    p.memoria("una finestra")
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    time.sleep(4)
    p.memoria("due finestre")
    p.chiudi(w2)
    if not p.attendi_n(1):
        raise Ferma("la seconda non si chiude")
    time.sleep(2)
    p.memoria("chiusa la seconda")
    for i in range(n):
        w = p.nuova(w1)
        time.sleep(0.8)
        p.chiudi(w)
        if not p.attendi_n(1):
            raise Ferma("giro %d: la finestra non si chiude" % i)
        time.sleep(0.3)
    time.sleep(3)
    p.memoria("dopo %d giri" % n)
    p.chiudi(w1)
    ok = esito("processo finito", p.fine())
    v = sorted(float(m.replace(",", ".")) for m in
               re.findall(r"finestra nuova: contenuto\s+0x[0-9A-Fa-f]+\s+([\d.,]+) ms","\n".join(p.righe_registro())))
    if v:
        print("finestra nuova, contenuto: %d volte, mediana %.1f ms, min %.1f, max %.1f" % (len(v), v[len(v) // 2], v[0], v[-1]))
    else:
        print("finestra nuova, contenuto: nessuna riga nel registro")
    return ok


def prova_menu(p, args):
    w1 = p.avvia(CARTELLA)
    p.posa(w1, 0, 2)
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    ok = True
    menu0 = p.finestre_di_classe("z-f-menu-shell")
    p.davanti(w2)
    p.tasto(VK_HOME)            # la prima voce
    p.tasto(VK_F10, SHIFT)      # il menu della shell
    time.sleep(1.5)
    menu1 = p.finestre_di_classe("z-f-menu-shell")
    ms = p.risponde(w1)
    ok &= esito("menu aperto nella seconda: la prima risponde", ms is not None, "%.1f ms" % ms if ms is not None else "")
    prima = p.cattura(w1)
    p.rotella(w1, -5)
    time.sleep(0.8)
    d = p.diversi(prima, p.cattura(w1))
    ok &= esito("rotellina sulla prima, menu aperto nella seconda", d > 0, "pixel cambiati %d" % d)
    # Due Esc: il menu (di Windows, su un thread del processo: davanti c'è la sua finestra) e il resto
    p.tasto(VK_ESCAPE); time.sleep(0.3)
    p.tasto(VK_ESCAPE); time.sleep(0.3)
    print("finestre del menu della shell: %d all'inizio, %d col menu aperto" % (menu0, menu1))
    for giro in range(3):
        w3 = p.nuova(w1)
        p.posa(w3, 1, 2)
        p.davanti(w3)
        p.tasto(VK_HOME)
        p.tasto(VK_F10, SHIFT)
        time.sleep(1.2)
        aperti = p.finestre_di_classe("z-f-menu-shell")
        p.tasto(VK_ESCAPE); time.sleep(0.3)
        p.tasto(VK_ESCAPE); time.sleep(0.3)
        p.chiudi(w3)
        p.attendi_n(2)
        time.sleep(1.5)
        dopo = p.finestre_di_classe("z-f-menu-shell")
        ok &= esito("giro %d: chiusa la terza, la sua finestra del menu sparisce" % giro, dopo < aperti,
                    "col menu %d, dopo %d" % (aperti, dopo))
    p.memoria("dopo tre terze")
    p.chiudi(w2); time.sleep(0.8); p.chiudi(w1)
    return esito("processo finito", p.fine()) and ok


def prova_profili(p, args):
    w1 = p.avvia(CARTELLA)
    p.posa(w1, 0, 2)
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    f = os.path.join(DATI, "profili.txt")
    if not os.path.exists(f):
        open(f, "w", encoding="utf-8").close()
    h = k.CreateFileW(f, 0x80000000, 0, None, 3, 0, None)  # in lettura, senza condivisione
    if h in (None, ctypes.c_void_p(-1).value):
        raise Ferma("profili.txt non si blocca")
    try:
        nomi = ("ProvaUno", "ProvaDue")
        for w, nome in zip((w1, w2), nomi):
            p.davanti(w)
            p.tasto(ord("P"), CTRL, SHIFT)  # la tendina dei profili
            time.sleep(0.5)
            p.tasto(VK_END)                 # "Crea profilo…"
            p.tasto(VK_RETURN)
            p.scrivi(nome)
            p.tasto(VK_RETURN)
            time.sleep(0.8)
        time.sleep(2)
        p.chiudi(w2)
        p.attendi_n(1)
        time.sleep(1)
    finally:
        k.CloseHandle(ctypes.c_void_p(h))
    t0 = time.time()
    scritti = False
    while time.time() - t0 < 60:
        testo = open(f, encoding="utf-8", errors="replace").read()
        if all(n in testo for n in nomi):
            scritti = True
            break
        time.sleep(0.2)
    ok = esito("sbloccato il file, i due profili si scrivono", scritti,
               "dopo %.1f s, processo vivo: %s" % (time.time() - t0, p.proc.poll() is None) if scritti else "non in 60 s")
    p.chiudi(w1)
    return esito("processo finito", p.fine()) and ok


def prova_scorri(p, args):
    """Memoria con 1, 2 e 3 finestre (prompt 036, device comune), poi le prime due che scorrono
    insieme per s secondi: i frame e le attese del contesto li scrive nel registro ogni finestra
    che chiude (devFrameStats, solo ZF_DEV)"""
    s = float(args[0]) if args else 6
    w = [p.avvia(CARTELLA)]
    p.posa(w[0], 0, 3)
    time.sleep(4)
    p.memoria("una finestra")
    for i in (1, 2):
        w.append(p.nuova(w[0]))
        p.posa(w[i], i, 3)
        time.sleep(4)
        p.memoria("%d finestre" % (i + 1))
    p.chiudi(w[2])
    if not p.attendi_n(2):
        raise Ferma("la terza non si chiude")
    t0, k = time.time(), 0
    while time.time() - t0 < s:  # rotellina alle due, in un senso e nell'altro: scorrimento morbido in tutte e due
        verso = -3 if (k // 10) % 2 == 0 else 3
        p.rotella(w[0], verso)
        p.rotella(w[1], verso)
        k += 1
        time.sleep(0.05)
    time.sleep(1)
    p.memoria("due, dopo lo scorrimento")
    p.chiudi(w[1])
    p.attendi_n(1)
    p.chiudi(w[0])
    return esito("processo finito", p.fine())


def prova_persa(p, args):
    """GPU persa simulata (ZF_GPU_PERSA, solo ZF_DEV) con due finestre: un ripristino per tutte e due,
    poi tutte e due ridisegnano. La rotellina va verso il basso: in cima alla lista verso l'alto non
    cambierebbe niente"""
    os.environ["ZF_GPU_PERSA"] = "9000"  # ms dalla nascita della prima: dopo Ctrl+N e la posa
    w = [p.avvia(CARTELLA)]
    w.append(p.nuova(w[0]))
    p.posa(w[0], 0, 2); p.posa(w[1], 1, 2)
    p.memoria("prima della perdita")
    time.sleep(6)
    for _ in range(20):  # la prima disegna dopo i 9 s e perde il device
        p.rotella(w[0], -3); time.sleep(0.05)
    time.sleep(1)
    ok = True
    for i, h in enumerate(w):
        a = p.cattura(h); p.rotella(h, 5 if i == 0 else -5); time.sleep(0.8)
        ok &= esito("la %d ridisegna dopo il ripristino" % i, p.diversi(a, p.cattura(h)) > 0)
    p.memoria("dopo il ripristino")
    r = "\n".join(p.righe_registro())
    ok &= esito("una GPU persa, due ripristinate", r.count("GPU persa") == 1 and r.count("GPU ripristinata") == 2)
    p.chiudi(w[1]); p.attendi_n(1); p.chiudi(w[0])
    return esito("processo finito", p.fine()) and ok


def imposta_dati(riga):
    """Una riga di impostazioni.txt di z-f-dev prima dell'avvio (quelle di prima restano; i dati si
    rimettono a fine prova)"""
    f = os.path.join(DATI, "impostazioni.txt")
    chiave = riga.split("=")[0] + "="
    righe = []
    if os.path.exists(f):
        with open(f, encoding="utf-8") as t:
            righe = [r.rstrip("\r\n") for r in t if not r.startswith(chiave)]
    os.makedirs(DATI, exist_ok=True)
    with open(f, "w", encoding="utf-8", newline="") as t:
        t.write("\r\n".join(righe + [riga]) + "\r\n")


def prova_esterno(p, args):
    """Cartelle consegnate da fuori a un processo con due finestre (DESIGN §7): senza
    finestre_separate diventano una scheda della finestra più in alto, con "separate" una finestra
    nuova. La scheda si riconosce dai pixel (la fila di schede cambia), la finestra nuova dal conto"""
    separata = "separate" in args
    imposta_dati("finestre_separate=" + ("1" if separata else "0"))
    w1 = p.avvia(CARTELLA, principale=True)
    p.posa(w1, 0, 2)
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    ok = True
    consegne = [("nella seconda, davanti", w2, "sotto"), ("nella prima, davanti", w1, "altra")]
    for nome, davanti, sotto in consegne:
        p.davanti(davanti)
        time.sleep(0.4)
        n0 = len(p.finestre())
        prima = [p.cattura(h) for h in (w1, w2)]
        p.consegna(os.path.join(CARTELLA, sotto))
        time.sleep(1.5)
        if separata:
            ok &= esito("consegna %s: una finestra nuova" % nome, len(p.finestre()) == n0 + 1, "finestre %d → %d" % (n0, len(p.finestre())))
        else:
            d = [p.diversi(a, p.cattura(h)) for a, h in zip(prima, (w1, w2))]
            alta, altra = (1, 0) if davanti == w2 else (0, 1)
            ok &= esito("consegna %s: una scheda nella finestra più in alto" % nome,
                        len(p.finestre()) == n0 and d[alta] > 0 and d[altra] == 0, "pixel cambiati %s" % d)
    # Chiusa la prima (quella sul thread principale): le cartelle arrivano lo stesso a una finestra
    n_prima = len(p.finestre())  # prima di chiudere: la chiusura può essere già avvenuta al conto dopo
    p.chiudi(w1)
    if not p.attendi_n(n_prima - 1):
        raise Ferma("la prima finestra non si chiude")
    time.sleep(1)
    n0 = len(p.finestre())
    prima = p.cattura(w2)
    p.consegna(os.path.join(CARTELLA, "terza"))
    time.sleep(1.5)
    if separata:
        ok &= esito("consegna con la prima chiusa: una finestra nuova", len(p.finestre()) == n0 + 1, "finestre %d → %d" % (n0, len(p.finestre())))
    else:
        d = p.diversi(prima, p.cattura(w2))
        ok &= esito("consegna con la prima chiusa: una scheda nella seconda", len(p.finestre()) == n0 and d > 0, "pixel cambiati %d" % d)
    ok &= esito("il processo è vivo", p.vivo())
    return ok


def prova_riavvio(p, args):
    """Il riavvio dopo un aggiornamento (update.cpp: restartBegin): il messaggio registrato
    z-f-dev.riavvio chiude tutte le finestre del processo, e il processo nuovo, avviato dall'ultimo, le
    riapre dov'erano. Il PID cambia: da qui le finestre si cercano per il PID nuovo"""
    if "uno" in args:
        return prova_riavvio_uno(p)
    icona = "icona" in args
    w1 = p.avvia(CARTELLA, principale=True)
    p.posa(w1, 0, 2)
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    posti = []
    for h in (w1, w2):
        r = W.RECT(); u.GetWindowRect(h, ctypes.byref(r))
        posti.append((r.left, r.top, r.right, r.bottom))
    if icona:
        u.ShowWindow(w2, 6)  # SW_MINIMIZE
        time.sleep(0.8)
    vecchio = p.pid
    msg = u.RegisterWindowMessageW(CLASSE + ".riavvio")
    for h in (w1, w2):  # come updRestartAll: il gestore chiude solo la finestra che lo riceve
        u.PostMessageW(h, msg, 0, 0)
    ok = esito("il processo vecchio finisce", p.fine(15))
    nuovo = []
    for _ in range(100):  # il processo nuovo parte dopo l'uscita del vecchio
        nuovo = [q for q in processi(os.path.basename(p.exe)) if q != vecchio]
        if nuovo:
            break
        time.sleep(0.1)
    if not esito("un processo nuovo", len(nuovo) == 1, "PID %s" % nuovo):
        return False
    p.pid = nuovo[0]
    if not esito("le due finestre tornano", p.attendi_n(2, 12), "finestre %d" % len(p.finestre())):
        return False
    time.sleep(2)  # la seconda si apre dopo il primo frame e il passaggio alla GPU della prima
    nuove = p.finestre()
    rit = []
    for h in nuove:
        r = W.RECT(); u.GetWindowRect(h, ctypes.byref(r))
        rit.append((r.left, r.top, r.right, r.bottom, bool(u.IsIconic(h))))
    normali = sorted(x[:4] for x in rit if not x[4])
    attese = sorted(posti[:1] if icona else posti)
    ok &= esito("posizioni com'erano", normali == attese, "prima %s, dopo %s" % (attese, normali))
    if icona:
        ok &= esito("la seconda è ridotta a icona", sum(1 for x in rit if x[4]) == 1)
    return ok


def riga_di_comando(pid):
    r = subprocess.run(["powershell", "-NoProfile", "-Command",
                        "(Get-CimInstance Win32_Process -Filter 'ProcessId=%d').CommandLine" % pid],
                       capture_output=True, text=True, errors="replace")
    return r.stdout.strip()


def prova_riavvio_uno(p):
    """Il riavvio con la sola finestra principale, senza tastiera (prompt 084: "riavvio" vuole Ctrl+N e
    la finestra davanti, e col PC fermo da ore si ferma): processo nuovo con --riavvio=<pid vecchio> e
    --finestra=<posto>, la finestra torna dov'era"""
    w1 = p.avvia(CARTELLA, principale=True)
    p.posa(w1, 0, 2)
    ok = esito("la finestra è in fondo", p.in_fondo(w1))
    r = W.RECT(); u.GetWindowRect(w1, ctypes.byref(r))
    posto = (r.left, r.top, r.right, r.bottom)
    vecchio = p.pid
    u.PostMessageW(w1, u.RegisterWindowMessageW(CLASSE + ".riavvio"), 0, 0)
    ok &= esito("il processo vecchio finisce", p.fine(15))
    nuovo = []
    for _ in range(100):
        nuovo = [q for q in processi(os.path.basename(p.exe)) if q != vecchio]
        if nuovo:
            break
        time.sleep(0.1)
    if not esito("un processo nuovo", len(nuovo) == 1, "PID %s" % nuovo):
        return False
    p.pid = nuovo[0]
    cmd = riga_di_comando(p.pid)
    ok &= esito("riga di comando del riavvio", ("--riavvio=%d" % vecchio) in cmd and "--finestra=" in cmd, cmd)
    if not esito("la finestra torna", p.attendi_n(1, 12), "finestre %d" % len(p.finestre())):
        return False
    time.sleep(1)
    r = W.RECT(); u.GetWindowRect(p.finestre()[0], ctypes.byref(r))
    dopo = (r.left, r.top, r.right, r.bottom)
    ok &= esito("posto com'era", dopo == posto, "prima %s, dopo %s" % (posto, dopo))
    ok &= esito("tornata, è in fondo", p.in_fondo(p.finestre()[0]))
    return ok


def server_aggiornamenti(lenti, attesa):
    """Un server che fa da GitHub senza nessuna Release (releases.json vuoto: "è l'ultima versione",
    niente da scaricare). Conta le richieste; quelle col numero in lenti (1 è la prima) rispondono
    dopo attesa secondi. Restituisce la porta e lo stato (n richieste, r risposte)"""
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    s.listen(8)
    stato = {"n": 0, "r": 0}

    def rispondi(c, n):
        try:
            req = b""
            while b"\r\n\r\n" not in req:
                d = c.recv(4096)
                if not d:
                    return
                req += d
            if n in lenti:
                time.sleep(attesa)
            c.sendall(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\n[]")
            c.shutdown(socket.SHUT_WR)  # chiusura pulita contro il reset; il corpo è di 2 byte, dove il 12030 quasi non viene (con un corpo grande sì: prove\aggiornamenti-prova.py chiude con SO_LINGER)
            c.settimeout(5)
            while c.recv(4096):
                pass
        except OSError:
            pass
        finally:
            c.close()
            stato["r"] += 1

    def ciclo():
        while True:
            c, _ = s.accept()
            stato["n"] += 1
            threading.Thread(target=rispondi, args=(c, stato["n"]), daemon=True).start()
    threading.Thread(target=ciclo, daemon=True).start()
    return s.getsockname()[1], stato


def attendi(cond, s):
    for _ in range(int(s / 0.05)):
        if cond():
            return True
        time.sleep(0.05)
    return cond()


def prova_aggiornamento(p, args):
    """Lo stato dell'aggiornamento è del processo (core/update.cpp, U): chiusa la finestra che ha chiesto
    il controllo prima dell'esito, le altre devono poterne chiedere un altro (prompt 084). Due finestre
    senza tastiera (la seconda da fuori, con finestre_separate=1); il controllo lo chiede il messaggio
    z-f-dev.controlla (solo ZF_DEV), come il clic sull'icona; il server di prova risponde in ritardo al
    controllo della seconda, che si chiude subito"""
    imposta_dati("finestre_separate=1")
    porta, srv = server_aggiornamenti({2}, 4)
    controlla = u.RegisterWindowMessageW(CLASSE + ".controlla")
    # Ogni argomento "--" fa un processo a sé (main.cpp): --principale lo rifà principale, come nel riavvio
    w1 = p.avvia(CARTELLA, principale=True, altri=["--principale", "--aggiorna-da=http://127.0.0.1:%d" % porta])
    p.posa(w1, 0, 2)
    ok_fondo = esito("la prima è in fondo", p.in_fondo(w1))
    # Il controllo automatico della prima, 2 s dopo il primo frame (UPD_DELAY_TEST)
    if not esito("controllo automatico della prima", attendi(lambda: srv["r"] >= 1, 10), "richieste %d" % srv["n"]):
        return False
    time.sleep(0.5)  # l'esito arriva alla finestra (onUpdate)
    p.consegna(os.path.join(CARTELLA, "sotto"))
    if not p.attendi_n(2, 6):
        raise Ferma("la seconda finestra non compare")
    w2 = [h for h in p.finestre() if h != w1][0]
    p.posa(w2, 1, 2)
    ok_fondo &= esito("la seconda è in fondo", p.in_fondo(w2))
    time.sleep(1)
    u.PostMessageW(w2, controlla, 0, 0)
    if not esito("controllo chiesto dalla seconda", attendi(lambda: srv["n"] >= 2, 4), "richieste %d" % srv["n"]):
        return False
    p.chiudi(w2)  # prima dell'esito: il server lo tiene 4 s
    if not p.attendi_n(1, 4):
        raise Ferma("la seconda finestra non si chiude")
    attendi(lambda: srv["r"] >= 2, 8)
    time.sleep(0.5)
    u.PostMessageW(w1, controlla, 0, 0)
    ok = esito("dopo, la prima può controllare di nuovo", attendi(lambda: srv["n"] >= 3, 4), "richieste %d" % srv["n"])
    ok &= esito("il processo è vivo", p.vivo())
    return ok and ok_fondo


def sessione_file():
    f = os.path.join(DATI, "schede.txt")
    if not os.path.exists(f):
        return []
    with open(f, encoding="utf-8") as t:
        return [r.rstrip("\r\n") for r in t if r.strip()]


def prova_nascosta(p, args):
    """schede.txt con una finestra nuova mentre un'altra, chiusa, aspetta una copia (closeDeferred):
    la prima chiusa, la seconda chiusa, poi una cartella da fuori con finestre_separate=1. Il file
    deve tornare quello di un processo vivo ("aperto=") e senza la finestra già distrutta.
    L'operazione lenta è una copia di 6000 file nella cartella stessa (Ctrl+C, Ctrl+V: nome libero "(2)"): niente
    nel Cestino vero, e le copie spariscono con la cartella"""
    riappare = "scheda" in args  # senza finestre_separate la cartella va alla principale, nascosta: torna visibile
    imposta_dati("finestre_separate=" + ("0" if riappare else "1"))
    imposta_dati("riapri_schede=1")
    grande = os.path.join(CARTELLA, "grande")
    os.makedirs(grande)
    for i in range(1, 6001):
        with open(os.path.join(grande, "g-%05d.txt" % i), "w", encoding="utf-8") as f:
            f.write("riga %d\n" % i)
    w1 = p.avvia(grande, principale=True)
    p.posa(w1, 0, 2)
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    ok = True
    time.sleep(1.5)  # il file con le due finestre
    p.davanti(w1)
    p.tasto(ord("A"), CTRL)
    time.sleep(0.3)
    p.tasto(ord("C"), CTRL)
    time.sleep(0.3)
    p.tasto(ord("V"), CTRL)  # la copia di 6000 file, qualche secondo
    time.sleep(0.5)
    p.chiudi(w1)
    ok &= esito("la prima si nasconde, il processo vive", p.attendi_n(1) and p.vivo())
    p.chiudi(w2)
    ok &= esito("la seconda chiude, il processo vive (l'attesa della copia)", p.attendi_n(0) and p.vivo())
    time.sleep(0.4)
    prima = sessione_file()
    p.consegna(os.path.join(CARTELLA, "sotto"))
    ok &= esito("la cartella da fuori apre una finestra" + (" (la principale torna visibile)" if riappare else " nuova"), p.attendi_n(1), "finestre %d" % len(p.finestre()))
    time.sleep(2.5)  # SESSION_SAVE_DELAY e la scrittura
    dopo = sessione_file()
    vive = p.vivo()
    righe_win = [r for r in dopo if not r.startswith(("aperto=", "riaperto="))]
    print("schede.txt prima della consegna:", prima[:1], len(prima))
    print("schede.txt dopo la consegna:", dopo)
    ok &= esito("il processo vive ancora (la prima aspetta o ha finito)", vive)
    ok &= esito("il file dice \"aperto=\"", bool(dopo) and dopo[0].startswith("aperto="), dopo[:1])
    n_win = 1 + sum(1 for r in righe_win if r.startswith("finestra="))  # la prima non ha l'intestazione
    ok &= esito("il file ha una finestra sola (la nuova)", bool(righe_win) and n_win == 1, "finestre nel file %d" % n_win)
    w3 = p.finestre()
    if w3:
        p.chiudi(w3[0])
    ok &= esito("chiusa l'ultima, il processo finisce", p.fine(60))
    time.sleep(0.5)
    fin = sessione_file()
    print("schede.txt alla fine:", fin)
    ok &= esito("alla fine: senza \"aperto=\" e con una finestra",
                bool(fin) and not fin[0].startswith(("aperto=", "riaperto=")) and not any(r.startswith("finestra=") for r in fin))
    return ok


def uccidi(p):
    """Una fine senza chiusura, come un crash: per PID, mai per nome"""
    subprocess.run(["taskkill", "/F", "/PID", str(p.pid)], capture_output=True)
    return p.fine(5)


def crea_crash(p):
    """Un processo con due finestre ucciso: lascia in schede.txt lo stato di un crash (aperto=, due
    finestre). Dà le righe del file e le posizioni delle finestre"""
    w1 = p.avvia(CARTELLA, principale=True)
    p.posa(w1, 0, 2)
    w2 = p.nuova(w1)
    p.posa(w2, 1, 2)
    time.sleep(1.5)  # SESSION_SAVE_DELAY
    prima = sessione_file()
    ucciso = uccidi(p)
    return prima, ucciso


def prova_crash(p, args):
    """schede.txt dopo un crash vero (taskkill /F con due finestre): il file resta con "aperto=" del
    processo morto e le due finestre; il processo nuovo le riapre e dice l'avviso"""
    imposta_dati("riapri_schede=1")
    imposta_dati("finestre_separate=0")
    prima, ucciso = crea_crash(p)
    ok = esito("il processo ucciso finisce", ucciso)
    dopo = sessione_file()
    print("schede.txt dopo il crash:", dopo)
    ok &= esito("il file resta com'era", dopo == prima and bool(dopo))
    ok &= esito("dice \"aperto=\" (processo morto)", bool(dopo) and dopo[0].startswith("aperto="), dopo[:1])
    n_win = 1 + sum(1 for r in dopo if r.startswith("finestra="))
    ok &= esito("le due finestre sono nel file", n_win == 2, "finestre nel file %d" % n_win)
    p.avvia(None, principale=True)
    ok &= esito("le due finestre tornano", p.attendi_n(2, 12), "finestre %d" % len(p.finestre()))
    time.sleep(2)
    nuovo = sessione_file()
    print("schede.txt dopo il riavvio:", nuovo)
    ok &= esito("il file ha le due finestre e un processo vivo", bool(nuovo) and nuovo[0].startswith(("aperto=", "riaperto=")) and
                1 + sum(1 for r in nuovo if r.startswith("finestra=")) == 2)
    return ok


def blocca(file):
    """Il file aperto da "un altro programma": senza condivisione, nessuno lo legge né lo scrive"""
    h = k.CreateFileW(file, 0x80000000 | 0x40000000, 0, None, 3, 0x80, None)  # GENERIC_READ|WRITE, nessuna condivisione, OPEN_EXISTING
    if h in (None, ctypes.c_void_p(-1).value):
        raise Ferma("schede.txt non si blocca (%d)" % k.GetLastError())
    return h


def prova_bloccato(p, args):
    """Un schede.txt aperto da un altro programma all'avvio non fa perdere la sessione: dopo un crash con
    due finestre il file è bloccato, il processo nuovo parte, il file si sblocca poco dopo: le due
    finestre devono tornare lo stesso e il file non deve restare vuoto"""
    imposta_dati("riapri_schede=1")
    imposta_dati("finestre_separate=0")
    prima, ucciso = crea_crash(p)
    ok = esito("il processo ucciso finisce", ucciso and bool(prima) and prima[0].startswith("aperto="))
    f = os.path.join(DATI, "schede.txt")
    h = blocca(f)
    # La lettura all'avvio riprova SAVE_TRIES volte a SAVE_RETRY (100 ms in tutto, come per un antivirus
    # che tiene il file un attimo): si sblocca a metà di quei tentativi, non dopo. Un blocco più lungo
    # fa perdere la sessione (docs/z-f/da-sistemare.md)
    sblocco = threading.Timer(BLOCCO_S, k.CloseHandle, (ctypes.c_void_p(h),))
    try:
        sblocco.start()
        p.avvia(None, principale=True)
    finally:
        sblocco.join()
    ok &= esito("le due finestre tornano", p.attendi_n(2, 12), "finestre %d" % len(p.finestre()))
    ok &= esito("il registro dice che ha riletto", any("schede.txt non si apre" in r for r in p.righe_registro()))
    time.sleep(2)
    nuovo = sessione_file()
    print("schede.txt dopo lo sblocco:", nuovo)
    ok &= esito("il file non è vuoto e ha le due finestre", bool(nuovo) and
                1 + sum(1 for r in nuovo if r.startswith("finestra=")) == 2)
    return ok


PROVE = {"apri": prova_apri, "rimetti": prova_rimetti, "impostazioni": prova_impostazioni, "tre": prova_tre, "giri": prova_giri,
         "menu": prova_menu, "profili": prova_profili, "scorri": prova_scorri, "persa": prova_persa,
         "esterno": prova_esterno, "riavvio": prova_riavvio, "nascosta": prova_nascosta,
         "crash": prova_crash, "bloccato": prova_bloccato, "aggiornamento": prova_aggiornamento}


def main():
    args = sys.argv[1:]
    forza = "--forza" in args
    if forza: args.remove("--forza")
    exe = None
    if "--exe" in args:
        i = args.index("--exe"); exe = os.path.abspath(args[i + 1]); del args[i:i + 2]
    if not args or args[0] not in PROVE:
        sys.exit("uso: finestre-prova.py %s [argomenti] [--exe <file.exe>] [--forza]" % "|".join(PROVE))
    nome, resto = args[0], args[1:]
    p = Prova(exe)
    # Una build senza ZF_DEV userebbe i dati e la classe di Zyruel: il nome ZF_ID ("z-f-dev", in
    # UTF-16) c'è solo nelle build di prova (4/12: in build\z-f.exe e in una zig senza-dev no)
    aperti = []
    if nome != "rimetti":
        if not os.path.exists(p.exe):
            sys.exit("non c'è %s: prima cmd //c '.\\build.bat z-f dev'" % p.exe)
        with open(p.exe, "rb") as f:
            if CLASSE.encode("utf-16-le") not in f.read():
                sys.exit("%s non è una build con ZF_DEV: userebbe i dati veri in %%APPDATA%%\\z-f" % p.exe)
    nomi = {"z-f-dev.exe", os.path.basename(p.exe).lower()}
    for n in nomi:
        aperti += processi(n)
    # "esterno", "riavvio", "nascosta", "aggiornamento"… avviano il processo che riceve le cartelle da fuori:
    # con un altro z-f-dev aperto la prima consegna finirebbe nella finestra di Zyruel, anche con --forza
    principali = ("rimetti", "esterno", "riavvio", "nascosta", "crash", "bloccato", "aggiornamento")
    if aperti and (nome in principali or not forza):
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID%s"
                 % (" ".join(map(str, aperti)), "" if nome in principali else " o --forza"))
    if nome == "rimetti":
        sys.exit(0 if prova_rimetti(p, resto) else 1)
    if not forza:
        s = libero_s()
        if s < LIBERO_S:
            sys.exit("il PC è fermo da %.0f s (servono %d): qualcuno lo usa, i tasti finirebbero a lui" % (s, LIBERO_S))
    try:
        prepara_cartella()
    except OSError as e:  # aperta da una finestra lasciata da "apri"
        sys.exit("la cartella di prova non si rifà (%s): chiudi per PID le finestre che la mostrano" % e)
    tieni = nome == "apri"
    if nome == "aggiornamento" or (nome == "riavvio" and "uno" in resto):  # senza tasti né mouse (commento in testa)
        os.environ["ZF_DIETRO"] = "1"
        p.dietro = True
    salva_dati()
    ok = False
    try:
        ok = PROVE[nome](p, resto)
    except Ferma as e:
        print("fermata:", e)
    finally:
        if not tieni:
            p.chiudi_tutte()
            rimetti_dati()
    righe = p.righe_registro()
    if righe and not tieni:
        print("registro (%s), righe nuove:" % p.registro)
        for r in righe:
            print("  " + r)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
