# [z]f — le funzioni di appoggio delle prove a messaggi (filtro-casella, destinazione-vaia, menu-lista e
# confronto): la finestra di prova, i dati di z-f-dev, il conto dei casi e la loro scelta con --caso, la copia
# temporanea con appunti e Cestino finti e il suo registro. Le prove importano questo modulo: con `python -I` la loro
# cartella non è in sys.path, quindi la aggiungono prima.
# I tasti con Ctrl, Maiusc o Alt: lo stato della tastiera del solo thread della finestra di prova
# (AttachThreadInput + SetKeyboardState), non quello della tastiera vera. Windows può non tenere premuto lì un tasto
# (sul PC di prova restano i modificatori e Invio; non le lettere, le frecce, Canc o il tasto Menu): premuti si ferma,
# o il caso passerebbe o fallirebbe a torto. La finestra di prova legge però anche Maiusc, Ctrl e Alt che chi usa il PC
# tiene premuti: un tasto mandato senza aspetta che non ce ne sia nessuno (senza_modificatori_veri). La copia finta
# invece legge quelli che le dice la prova (mods_finti), non la tastiera.
# Prima di un gesto che cambia i file la cartella aperta deve stare dentro quella delle prove, e con lei il posto dove
# il gesto scrive: un tasto (controlla_gesto), la scelta di una voce quando un menu può essere aperto (controlla_scelta),
# un rilascio finto (rilascio). Il posto d'arrivo di Copia → e di un rilascio lo dice la copia finta (destinazioni):
# con una build vera non si sa, e il gesto non parte. Lo prova fermata-prova.py.
# La copia finta (compila_finti, con MSVC) è una copia temporanea di app\ e core\ con i cambi di FINTI. Gli appunti
# veri non si leggono né si scrivono: il testo da incollare è "cab" e arriva tardi, il taglio non riesce; nella copia
# non si apre nessun file e "Sposta nel Cestino" scrive solo i nomi nel registro. I due menu di Windows (il completo e
# quello del launcher) non compaiono, restano «aperti» 4 secondi, e il registro segna ogni menu nostro chiuso da sé.
# Una prova che non torna o si ferma salva da sé ciò che serve a dirne il perché (salva_stato): la foto, il fuoco, i
# registri e, nella copia finta, i tasti letti (con Ctrl, Maiusc, Alt, il gesto in corso e i modificatori che la
# tastiera vera ha premuti in quel momento, ZF_FINTI_TASTI).
import ast, contextlib, ctypes, hashlib, inspect, os, runpy, shutil, subprocess, sys, textwrap, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
F = runpy.run_path(os.path.join(QUI, "finestra-prova.py"))  # cattura, cattura_ferma, png, lp, finestre
import gesti  # i gesti a messaggi (in sys.path da finestra-prova.py), anche di confronto-prova.py
from gesti import ALT, ALTGR, CTRL, SHIFT, lp_tasto
sys.stdout.reconfigure(encoding="utf-8")
U = ctypes.windll.user32  # con gli argtypes che ci mette finestra-prova.py; anche le suite la importano da qui
K = ctypes.windll.kernel32
U.SetPropW.argtypes = [W.HWND, W.LPCWSTR, W.HANDLE]
lp = F["lp"]

ENTER = 13
BACK, TAB, ESC, END, HOME, LEFT, UP, RIGHT, DOWN, DEL, F2, F6 = 8, 9, 27, 35, 36, 37, 38, 39, 40, 46, 113, 117
SPACE, F10 = 32, 121
APPS = 93  # il tasto del menu
PREMUTI = (0x201, 0x203, 0x204, 0x207)  # i messaggi di un tasto del mouse premuto: da lì conta il doppio clic
RILASCIA = 0x10000  # nei tasti di un rilascio finto (drag.cpp, DROP_PROBE_RELEASE): senza, il file passa solo sopra
# Coordinate dell'area interna 1384 x 892 a 96 DPI, con le impostazioni scritte qui sotto
MISURA = (1400, 900)
CAMPO = (256, 866, 556, 892)      # il campo del filtro della lista
LISTA = (256, 98, 1080, 860)      # le righe della lista
VUOTO = (700, 879)                # barra di stato tra filtro e contatori: niente da cliccare, la casella perde la tastiera
LETTI = 0.15                      # quanto si dà alla finestra, dall'ultimo messaggio in coda, per averlo letto
LETTI_PRIMA_DI_MANDARE = 0.3      # di più prima di un messaggio mandato: se non li ha letti, l'ordine cambia
PROVE_DIR = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova")  # le cartelle di prova; il nome lo cerca anche FINTI_DI_QUI (destinazione)
FINTI_DIR = os.path.join(PROVE_DIR, "finti")  # la copia finta
SALVATE = os.path.join(QUI, "..", "build")    # dove finiscono le foto e gli stati delle prove che non tornano
SALVA = None                                  # la suite ci mette (perché) -> salva, per le uscite che non sono un caso
IMPOSTAZIONI = """dimensione=13
carattere=Segoe UI
tema=scuro
animazioni=0
barra_laterale=1
barra_laterale_larghezza=252
barra_tempi=0
colonne=tipo,data,dimensione
estensioni=1
anteprima=1
anteprima_larghezza=300
anteprima_posizione=destra
anteprima_vista=dettagli
dimensione_cartelle=0
riapri_schede=0
finestre_separate=0
aggiornamenti=0
"""
DATI = os.path.join(os.environ["APPDATA"], "z-f-dev")  # i file della build di prova


def in_fondo(h, larga=MISURA[0], alta=MISURA[1]):
    """La finestra sotto tutte le altre, con quella misura, senza attivarsi."""
    U.SetWindowPos(h, W.HWND(1), 60, 60, larga, alta, 0x0010)  # HWND_BOTTOM, SWP_NOACTIVATE


def fermati(perche):
    """La prova si ferma dove non c'è un caso da fotografare: prima salva ciò che serve a dirne il perché."""
    if SALVA:
        SALVA(perche)
    sys.exit(perche)


def senza_modificatori_veri(massimo=30.0):
    """gesti.attendi_modificatori_veri, fermando la prova se un modificatore resta premuto."""
    if not gesti.attendi_modificatori_veri(massimo):
        fermati("un modificatore resta premuto sulla tastiera vera da %d s: i tasti della prova lo leggerebbero" % massimo)


class GUITHREADINFO(ctypes.Structure):
    _fields_ = [("cbSize", W.DWORD), ("flags", W.DWORD), ("hwndActive", W.HWND), ("hwndFocus", W.HWND),
                ("hwndCapture", W.HWND), ("hwndMenuOwner", W.HWND), ("hwndMoveSize", W.HWND), ("hwndCaret", W.HWND),
                ("rcCaret", W.RECT)]


def stato_finestra(w):
    """Ciò che la finestra di prova ha in questo momento e la foto non dice: fuoco, cattura del mouse, menu."""
    if not w.h:
        return "nessuna finestra"
    g = GUITHREADINFO()
    g.cbSize = ctypes.sizeof(g)
    tid = U.GetWindowThreadProcessId(w.h, None)
    if not U.GetGUIThreadInfo(tid, ctypes.byref(g)):
        return "GetGUIThreadInfo non riuscita"
    return ("finestra %s, viva %s, visibile %s, ridotta %s, abilitata %s\n"
            "nel thread: attiva %s, fuoco %s, cattura %s, menu di %s, spostamento %s" % (
                w.h, bool(U.IsWindow(w.h)), bool(U.IsWindowVisible(w.h)), bool(U.IsIconic(w.h)), bool(U.IsWindowEnabled(w.h)),
                g.hwndActive, g.hwndFocus, g.hwndCapture, g.hwndMenuOwner, g.hwndMoveSize))


def ultime_righe(f, quante):
    if not f or not os.path.exists(f):
        return ""
    with open(f, "rb") as g:
        return "\n".join(g.read().decode("utf-8-sig", "replace").splitlines()[-quante:])


def salva_stato(w, nome, perche, ritagli=()):
    """build\\<nome>.png con la finestra com'è e build\\<nome>.txt con il perché, il fuoco, le ultime righe del registro
    finto, dei tasti letti dalla copia finta e del registro di [z]f. ritagli: (nome, pixel, zona) in più, per ciò che la
    foto di adesso non ha (un riferimento, lo schermo di prima del gesto): o i pixel di una zona, o una cattura intera."""
    os.makedirs(SALVATE, exist_ok=True)
    base = os.path.join(SALVATE, nome)
    note = [perche, stato_finestra(w)]
    try:
        w.foto(base + ".png")
    except (SystemExit, OSError) as e:
        note.append("foto non riuscita: %s" % e)
    for n, pix, zona in ritagli:
        if zona is None:
            F["png"](base + "-" + n + ".png", pix[1], pix[2], pix[0])
        else:
            F["png"](base + "-" + n + ".png", zona[2] - zona[0], zona[3] - zona[1], pix)
    note.append("registro finto:\n" + ultime_righe(os.environ.get("ZF_FINTI_LOG"), 60))
    note.append("tasti letti dalla copia finta:\n" + ultime_righe(os.environ.get("ZF_FINTI_TASTI"), 60))
    if w.exe:
        note.append("z-f-log.txt:\n" + ultime_righe(os.path.join(os.path.dirname(w.exe), "z-f-log.txt"), 40))
    with open(base + ".txt", "w", encoding="utf-8") as g:
        g.write("\n\n".join(note) + "\n")
    print("       salvato in build\\%s.png e .txt" % nome, flush=True)


def dentro_prove(p):
    """p sta dentro la cartella delle prove, non è lei: nel 217 un F2 dato lì ha rinominato una cartella di prova."""
    return os.path.isabs(p) and os.path.normcase(os.path.abspath(p)).startswith(os.path.normcase(PROVE_DIR) + os.sep)


def mods_finti(h, mods):
    """I modificatori che la copia finta legge al posto di quelli della tastiera (fintiGetKeyState, in FINTI): 1 Ctrl,
    2 Maiusc, 4 Alt, 8 AltGr. La proprietà va sulla finestra h e su tutte le altre di prova del suo processo, che può
    averne più di una per thread. Una build vera non la guarda."""
    v = 0x10000 | sum(b for m, b in ((CTRL, 1), (SHIFT, 2), (ALT, 4), (ALTGR, 8)) if m in mods)
    pid = W.DWORD()
    U.GetWindowThreadProcessId(h, ctypes.byref(pid))
    for x in {h, *(t[0] for t in F["finestre"](("z-f-dev",)) if t[1] == pid.value)}:
        U.SetPropW(x, "ZF_FINTI_MODS", v)


DESTRA_COPIA, SINISTRA_COPIA, TUTTE_LE_COPIE, ARRIVO_RILASCIO = 0, 1, 2, 3  # che cosa chiede destinazioni()


def destinazioni(h, che, punto=(0, 0)):
    """Dove scriverebbe un gesto della finestra h: lo dice la copia finta (WM_USER + 79, in FINTI), con le cartelle in
    destinazioni.txt accanto al registro. che: Copia → (il riquadro di destra del confronto), Copia ← (quello di
    sinistra), tutti e due, o il rilascio in punto (area interna). [] se non va da nessuna parte; None se non si sa (una
    build vera, o niente registro finto)."""
    log = os.environ.get("ZF_FINTI_LOG")
    r = ctypes.c_size_t()
    if not log or not U.SendMessageTimeoutW(h, 0x400 + 79, che, lp(*punto), 2, 3000, ctypes.byref(r)) or not r.value:
        return None
    with open(os.path.join(os.path.dirname(log), "destinazioni.txt"), encoding="utf-8-sig") as f:
        righe = f.read().split("\n")[:-1]
    return righe if len(righe) == r.value - 1 else None


class Finestra:
    ammessa = staticmethod(dentro_prove)  # dove un tasto che cambia i file si può dare; blocco-prova.py la allarga
    mods_fissi = False  # dentro premuti(): i modificatori della copia finta sono già quelli del blocco
    menu = False        # un menu della lista può essere aperto: la scelta dopo è un gesto (controlla_scelta)
    p = h = None
    exe = ""
    ultimo_clic = 0.0  # quando è partito l'ultimo tasto del mouse premuto (time.monotonic)
    ultimo_post = 0.0  # e l'ultimo messaggio in coda, di qualsiasi tipo
    ridotta = 0.5      # quanto resta ridotta a icona prima di essere mostrata: la lista si legge senza altezza
    pronte = None      # con un dict (lo dà la suite), gli schermi già a cose fatte di assesta()

    def apri(self, exe, cartella, altri=()):
        """altri: argomenti d'avvio in più, prima della cartella."""
        # Se la cartella non c'è, [z]f apre quella dell'utente e i tasti dopo vanno sui suoi file: il 29/12/2026 una
        # suite aveva rinominato la propria cartella di prova, e 16 rinomine lì le ha fermate solo devguard.cpp
        if os.path.isabs(cartella) and not os.path.exists(cartella):
            sys.exit("FERMO: la cartella di prova non c'è più: %s" % cartella)
        si =subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: non prende la tastiera di chi sta scrivendo
        self.h = None
        self.exe = exe
        self.ultimo_clic = self.ultimo_post = 0.0  # un processo nuovo non ha visto i clic di prima
        self.menu = False
        # ZF_DIETRO: anche le finestre aperte da dentro (il confronto, "Nuova finestra") vanno in fondo senza attivarsi
        self.p = subprocess.Popen([exe, "--new-window", *altri, cartella], startupinfo=si, env=dict(os.environ, ZF_DIETRO="1"),
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(500):
            time.sleep(0.02)
            mie = self.mie()
            if mie:
                self.h = mie[0]
                break
        if not self.h:
            self.chiudi()
            sys.exit("la finestra di prova non è partita")
        time.sleep(self.ridotta)
        U.ShowWindow(self.h, 4)  # SW_SHOWNOACTIVATE
        in_fondo(self.h)
        # disabilitata: i messaggi le arrivano lo stesso, ma senza ZF_DIETRO (--exe di un'altra build) l'app a ogni
        # clic chiama SetFocus e va in primo piano: ciò che si scrive al PC finirebbe lì
        U.EnableWindow(self.h, False)
        r = W.RECT()
        U.GetClientRect(self.h, ctypes.byref(r))
        if (r.right, r.bottom) != (MISURA[0] - 16, MISURA[1] - 8) or U.GetDpiForWindow(self.h) != 96:
            self.chiudi()
            sys.exit("area interna %d x %d a %d DPI: le coordinate sono per 1384 x 892 a 96" % (r.right, r.bottom, U.GetDpiForWindow(self.h)))
        self.assesta(("apri", cartella), 1.5)

    def mie(self):
        """Le finestre di prova del processo avviato qui, dall'alto."""
        return [t[0] for t in F["finestre"](("z-f-dev",)) if t[1] == self.p.pid]

    def altra_finestra(self, note):
        """La prima finestra del processo che non è tra quelle note (una finestra del confronto); None se in 6 s non
        compare."""
        for _ in range(60):
            time.sleep(0.1)
            nuove = [h for h in self.mie() if h not in note]
            if nuove:
                return nuove[0]
        return None

    def chiedi(self, msg, se_muta=0):
        """La risposta della copia finta a un messaggio mandato, se_muta se non arriva entro 3 s."""
        r = ctypes.c_size_t()
        if not U.SendMessageTimeoutW(self.h, msg, 0, 0, 2, 3000, ctypes.byref(r)):
            return se_muta
        return r.value

    def sullo_schermo(self, x, y):
        """Il punto dell'area interna in coordinate dello schermo, per i messaggi che le vogliono così."""
        p = W.POINT(x, y)
        U.ClientToScreen(self.h, ctypes.byref(p))
        return lp(p.x, p.y)

    def impronta(self, passo_ms):
        return hashlib.sha1(F["cattura"](self.h, False, passo_ms)[0]).digest()

    def assesta(self, chiave, massimo):
        """Aspetta che la finestra abbia finito dopo un passaggio (l'avvio, una cartella, una scheda, un riquadro):
        `massimo` secondi, meno se lo schermo è già, per due foto di fila, uno di quelli che per la stessa chiave si
        sono visti almeno due volte dopo l'attesa intera (una sola potrebbe essere il PC carico, a cose non fatte).
        Uno schermo diverso, anche di un punto, aspetta tutto: la prova non va avanti prima su uno schermo che non
        ha visto a cose fatte. Solo dove si aspetta ciò che si vede: non dove l'attesa lascia arrivare un esito in
        ritardo."""
        if self.pronte is None:
            time.sleep(massimo)
            return
        visti = self.pronte.setdefault(chiave, {})  # schermo -> quante volte dopo l'attesa intera
        fine = time.monotonic() + massimo
        if any(n > 1 for n in visti.values()):
            self.aspetta_letti()
            prima = None
            while time.monotonic() < fine:
                ora = self.impronta(40)
                if ora == prima and visti.get(ora, 0) > 1:
                    return
                prima = ora
        time.sleep(max(0, fine - time.monotonic()))
        ora = self.impronta(0)
        visti[ora] = visti.get(ora, 0) + 1

    def chiudi(self):
        if not self.p:
            return
        if self.h and self.p.poll() is None:
            U.PostMessageW(self.h, 0x10, 0, 0)
        try:
            self.p.wait(5)
        except subprocess.TimeoutExpired:
            self.p.kill()  # per PID: è il processo avviato qui

    def cartella(self):
        """La cartella aperta secondo il titolo («[z]f — percorso», quella del riquadro attivo, anche nella finestra del
        confronto); "" se il titolo non ne dice una (Questo PC compreso)."""
        self.aspetta_letti()  # i gesti di prima, che possono cambiarla
        b = ctypes.create_unicode_buffer(700)
        U.GetWindowTextW(self.h, b, 700)
        p = b.value[len("[z]f — "):] if b.value.startswith("[z]f — ") else ""
        return p if os.path.isabs(p) else ""

    def deve(self, cartella):
        """La preparazione è riuscita: la finestra mostra proprio questa cartella."""
        ora = self.cartella()
        if os.path.normcase(ora) != os.path.normcase(cartella):
            fermati("FERMO: la preparazione non è riuscita: la finestra mostra %r, non %s" % (ora, cartella))

    def controlla_qui(self, gesto):
        """La cartella aperta (quella del riquadro attivo, dal titolo) è di prova: se un passo di preparazione non è
        riuscito, il gesto andrebbe sui file di qualcun altro."""
        p = self.cartella()
        if not p or not self.ammessa(p):
            fermati("FERMO: %s con la finestra in %r, fuori dalle cartelle di prova" % (gesto, p))

    def destinazioni(self, che, punto=(0, 0)):
        self.aspetta_letti()
        return destinazioni(self.h, che, punto)

    def controlla_arrivo(self, che, gesto, punto=(0, 0)):
        """Anche il posto dove il gesto scrive, che dal titolo non si vede, è di prova."""
        dove = self.destinazioni(che, punto)
        if dove is None:
            fermati("FERMO: %s: non si sa la cartella d'arrivo (la dice la copia finta)" % gesto)
        for d in dove:
            if not d or not self.ammessa(d):
                fermati("FERMO: %s scriverebbe in %r, fuori dalle cartelle di prova" % (gesto, d))

    def controlla_scelta(self, m, vk):
        """Con un menu che può essere aperto, Invio, Spazio o un tasto del mouse premuto scelgono una voce, che può
        eliminare o rinominare: dalla finestra non si sa quale, quindi valgono i controlli di un gesto che cambia i
        file (nel confronto anche l'arrivo di Copia → e ←, se la copia finta lo dice)."""
        if not self.menu or not (m in (0x201, 0x203, 0x204) or (m in (0x100, 0x104) and vk in (ENTER, SPACE))):
            return
        self.controlla_qui("la scelta di una voce di menu")
        for d in self.destinazioni(TUTTE_LE_COPIE) or ():
            if d and not self.ammessa(d):
                fermati("FERMO: la scelta di una voce di menu con l'altro riquadro in %r, fuori dalle cartelle di prova" % d)

    def segna_menu(self, m, vk, maiusc=False):
        """Dopo un messaggio: il tasto Menu, il clic destro e Maiusc+F10 possono aprire un menu; un clic sinistro,
        Invio ed Esc lo chiudono."""
        tasto = m in (0x100, 0x104)
        if m in (0x205, 0x7B) or (tasto and (vk == APPS or (vk == F10 and maiusc))):
            self.menu = True
        elif m == 0x202 or (tasto and vk in (ENTER, ESC)):
            self.menu = False

    def controlla_gesto(self, mods, vk):
        """Prima di un tasto che cambia i file (F2, Canc, Ctrl+V, Ctrl+Z, Ctrl+Y, Ctrl+Maiusc+N e F, Copia → e ←) la
        cartella aperta è di prova, e per Copia → e ← anche quella d'arrivo, nell'altro riquadro."""
        ctrl = CTRL in mods
        copia = ctrl and ALT in mods and vk in (LEFT, RIGHT)
        if not (vk == DEL or (vk == F2 and not mods) or (ctrl and vk in (ord("V"), ord("Z"), ord("Y")))
                or (ctrl and SHIFT in mods and vk in (ord("N"), ord("F"))) or copia):
            return
        gesto = "il tasto %d coi modificatori %s" % (vk, mods)
        self.controlla_qui(gesto)
        if copia:
            self.controlla_arrivo(DESTRA_COPIA if vk == RIGHT else SINISTRA_COPIA, gesto)

    def post(self, m, wp, lpar):
        self.controlla_scelta(m, wp)
        if not self.mods_fissi:
            mods_finti(self.h, ())
        U.PostMessageW(self.h, m, wp, lpar)
        self.ultimo_post = time.monotonic()
        if m in PREMUTI:
            self.ultimo_clic = self.ultimo_post
        self.segna_menu(m, wp)

    def aspetta_letti(self, quanto=LETTI):
        """Aspetta che la finestra abbia letto i messaggi in coda: `quanto` dall'ultimo messo in coda. Un messaggio
        mandato li scavalca (un SendMessage di WM_NULL non dice che sono stati letti), e due foto di una finestra
        che non li ha ancora letti sono uguali."""
        time.sleep(max(0, self.ultimo_post + quanto - time.monotonic()))

    def _posta(self, h, m, wp, lpar):
        """post() con la forma che vogliono i gesti di gesti.py."""
        self.post(m, wp, lpar)

    def _mouse(self, gesto, *a):
        """Un gesto del mouse di gesti.py, con la fermata prima di tutta la sequenza: tra il movimento e la
        pressione niente attese (ciò che compare sotto il mouse resta per un frame)."""
        self.controlla_scelta(0x201, 0)
        self.menu = False  # già controllata: post() non la rifà in mezzo; l'ultimo messaggio della sequenza lo rimette
        gesto(self.h, *a, post=self._posta)

    def clic(self, x, y, mk=0):
        self._mouse(gesti.clic, x, y, mk)

    def lontano(self):
        """Il clic dopo non è il secondo di un doppio clic: aspetta ciò che manca, dall'ultimo mandato, al tempo
        del doppio clic di Windows più 0,1 s."""
        time.sleep(max(0, self.ultimo_clic + U.GetDoubleClickTime() / 1000 + 0.1 - time.monotonic()))

    def doppio(self, x, y):
        self._mouse(gesti.doppio, x, y)

    def destro(self, x, y):
        self._mouse(gesti.destro, x, y)

    def rilascio(self, x, y, tasti):
        """Il file di ZF_PROVA_RILASCIO tenuto sopra il punto x, y come da un'altra app, o rilasciato lì (tasti con
        RILASCIA; drag.cpp, dropProbe). Dà l'effetto + 1: 1 niente, 2 copia, 3 sposta, 5 collega."""
        self.aspetta_letti()
        if tasti & RILASCIA:  # cambia i file: il sorgente, la cartella aperta e il posto d'arrivo sono di prova
            sorgente = os.environ.get("ZF_PROVA_RILASCIO", "")
            if sorgente.startswith("@"):
                with open(sorgente[1:], encoding="utf-8-sig") as f:
                    sorgente = f.readline().rstrip("\r\n")
            if sorgente and not self.ammessa(sorgente):
                fermati("FERMO: un rilascio del file %r, fuori dalle cartelle di prova" % sorgente)
            self.controlla_qui("un rilascio")
            self.controlla_arrivo(ARRIVO_RILASCIO, "un rilascio", (x, y))
        r = ctypes.c_size_t()
        if not U.SendMessageTimeoutW(self.h, U.RegisterWindowMessageW("z-f-dev.prova-rilascio"), tasti, lp(x, y), 2, 5000,
                                     ctypes.byref(r)):
            fermati("la finestra non risponde a prova-rilascio")
        return r.value

    def testo(self, t):
        gesti.testo(self.h, t, post=self._posta)

    def tasto(self, vk):
        senza_modificatori_veri()  # prima del controllo: può durare, e la cartella intanto cambiare
        self.controlla_gesto((), vk)
        gesti.tasto(self.h, vk, post=self._posta)

    def vuota(self):
        """Filtro vuoto, tastiera alla lista, cursore sulla prima voce."""
        self.tasto(ESC)
        self.lontano()
        self.clic(*VUOTO)
        self.tasto(ESC)
        self.tasto(HOME)

    @contextlib.contextmanager
    def premuti(self, mods):
        """gesti.premuti (lo stato di tastiera del thread della finestra ha premuti mods, controllato) e gli stessi
        modificatori alla copia finta; i messaggi in coda da prima sono già stati letti."""
        # o si leggerebbero coi modificatori premuti, o quello mandato nel blocco li scavalcherebbe
        self.aspetta_letti(LETTI_PRIMA_DI_MANDARE)
        with gesti.premuti(self.h, mods, fermati):
            mods_finti(self.h, mods)
            self.mods_fissi = True
            try:
                yield
            finally:
                self.mods_fissi = False
                mods_finti(self.h, ())

    def con(self, mods, vk):
        """Un tasto con i modificatori: mandato (SendMessage) mentre lo stato di tastiera del thread li ha premuti."""
        self.aspetta_letti(LETTI_PRIMA_DI_MANDARE)  # premuti() aspetta tanto: il controllo viene dopo, non prima
        self.controlla_gesto(mods, vk)
        alt = ALT in mods
        m = 0x104 if alt else 0x100
        self.controlla_scelta(m, vk)
        with self.premuti(mods):
            letto = U.SendMessageTimeoutW(self.h, m, vk, 1 | (1 << 29 if alt else 0), 2, 3000,
                                          ctypes.byref(ctypes.c_size_t()))
        if not letto:  # lo leggerebbe dopo, coi modificatori già rilasciati, e il caso direbbe altro
            fermati("il tasto %d coi modificatori %s non è stato letto entro 3 s" % (vk, mods))
        self.post(0, 0, 0)  # WM_NULL: il ciclo torna e disegna
        self.segna_menu(m, vk, SHIFT in mods)

    def vedi(self, zona):
        """I pixel di una zona dell'area interna, per ciò che deve cambiare e per i testi di riferimento."""
        self.aspetta_letti()
        return ritaglio(F["cattura_ferma"](self.h), zona)

    def resta(self, zona):
        """Gli stessi pixel dopo l'attesa intera: per ciò che non deve cambiare (un risultato in ritardo
        passerebbe a torto) e per il «prima» di un confronto: preso presto, farebbe passare a torto un «è
        cambiato» e fallire a torto un «non è cambiato»."""
        return ritaglio(F["cattura"](self.h, False, 450), zona)

    def resta_zone(self, *zone):
        """Più zone come resta(), ritagliate dalla stessa foto: un'attesa sola."""
        foto = F["cattura"](self.h, False, 450)
        return [ritaglio(foto, z) for z in zone]

    def foto(self, out):
        raw, w, hh = F["cattura"](self.h, False, 100)
        F["png"](out, w, hh, raw)


def ritaglio(cattura, zona):
    raw, w, hh = cattura
    x0, y0, x1, y1 = zona
    return b"".join(raw[(y * w + x0) * 4:(y * w + x1) * 4] for y in range(y0, y1))


def salva_dati(*nomi):
    """Tiene com'erano i file di z-f-dev con questi nomi, che la prova riscrive; torna la funzione che li rimette
    (quelli che non c'erano si tolgono), da chiamare a finestre di prova chiuse: chiudendosi li salvano."""
    os.makedirs(DATI, exist_ok=True)
    prima = {}
    for n in nomi:
        f = os.path.join(DATI, n)
        prima[f] = None
        if os.path.exists(f):
            with open(f, "rb") as g:
                prima[f] = g.read()

    def rimetti():
        for f, b in prima.items():
            if b is not None:
                with open(f, "wb") as g:
                    g.write(b)
            elif os.path.exists(f):
                os.remove(f)
    return rimetti


def scrivi_dati(nome, testo):
    """Un file di z-f-dev, come lo scrive l'app."""
    with open(os.path.join(DATI, nome), "w", encoding="utf-8", newline="\r\n") as f:
        f.write(testo)


class Esiti:
    """I casi di una suite: ok() li stampa e li conta, chiudi() ne fa il riepilogo. Le suite chiamano ok per nome
    (ok = esiti.ok): letti() lo cerca così nel sorgente dei blocchi."""

    def __init__(self, al_fallito=None):
        self.visti = []
        self.al_fallito = al_fallito  # (nome, numero del caso che gira): di solito la foto

    def ok(self, nome, vero, nota=""):
        self.visti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome % nota if "%s" in nome else nome), flush=True)
        if not vero and self.al_fallito:
            self.al_fallito(nome, len(self.visti))

    def chiudi(self, tutti=None):
        """La riga finale, ed esce: 1 se un caso non torna o non ne è girato nessuno. tutti: i nomi di tutti i casi,
        quando se n'è fatta una parte (--caso)."""
        quanti = "%d casi su %d" % (len(self.visti), len(tutti)) if tutti else "%d casi" % len(self.visti)
        print("%s, %d falliti" % (quanti, self.visti.count(False)))
        sys.exit(0 if self.visti and all(self.visti) else 1)


def letti(f, chiamate=("ok",)):
    """I nomi dei casi (il primo argomento di ok, o delle altre `chiamate`) e i testi di riferimento (rif["…"]) di
    un blocco, letti dal suo sorgente: così stanno in un posto solo e si sanno prima di farlo girare."""
    casi, testi = [], set()
    for n in ast.walk(ast.parse(textwrap.dedent(inspect.getsource(f)))):
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in chiamate:
            casi.append((n.lineno, n.args[0].value))
        elif isinstance(n, ast.Subscript) and isinstance(n.value, ast.Name) and n.value.id == "rif":
            testi.add(n.slice.value)
    return [nome for _, nome in sorted(casi)], testi


def casi_voluti(argomenti):
    """I testi di --caso (ripetibile)."""
    voluti = []
    for i, x in enumerate(argomenti):
        if x == "--caso":
            if i + 1 == len(argomenti):
                sys.exit("--caso vuole un testo")
            voluti.append(argomenti[i + 1].casefold())
    return voluti


def scegli(blocchi, voluti, tutti):
    """I blocchi (funzione, nomi dei casi, …) con un caso che contiene uno dei testi; senza testi, tutti."""
    scelti = [b for b in blocchi if not voluti or any(v in n.casefold() for v in voluti for n in b[1])]
    if not scelti:
        nomi = "\n  ".join(n.replace(" (%s)", "") for n in tutti)  # il %s è il posto di ciò che il caso ha visto
        sys.exit("nessun caso contiene %s. I casi:\n  %s" % (" né ".join('"%s"' % v for v in voluti), nomi))
    return scelti


# --- la copia finta -------------------------------------------------------------------------------
# Che cosa cambia nella copia temporanea: (file, testo di oggi, testo della copia). Ognuno deve esserci una
# volta sola: se il codice cambia, la prova si ferma invece di toccare gli appunti veri
FINTI = (
    # I modificatori di un tasto della prova li dice la prova (Finestra.mods_finti), non la tastiera: chi scrive al PC
    # azzera quelli messi nello stato del thread, e un Ctrl+V arrivava come V (216)
    ("app/z-f/z-f.cpp", "// include di sistema, tempo, registro dei rallentamenti, messaggi del motore\n",
     "// include di sistema, tempo, registro dei rallentamenti, messaggi del motore\n"
     "static SHORT fintiGetKeyState(int vk) {\n"
     "    UINT_PTR m = 0;\n"
     "    EnumThreadWindows(GetCurrentThreadId(), [](HWND h, LPARAM p) -> BOOL {\n"
     '        if (HANDLE v = GetPropW(h, L"ZF_FINTI_MODS")) { *(UINT_PTR*)p = (UINT_PTR)v; return FALSE; }\n'
     "        return TRUE;\n"
     "    }, (LPARAM)&m);\n"
     "    if (!m) return GetKeyState(vk);\n"
     "    int bit;\n"
     "    switch (vk) {\n"
     "    case VK_CONTROL: case VK_LCONTROL: bit = 1 | 8; break;\n"
     "    case VK_SHIFT: case VK_LSHIFT: bit = 2; break;\n"
     "    case VK_MENU: bit = 4 | 8; break;\n"
     "    case VK_LMENU: bit = 4; break;\n"
     "    case VK_RMENU: bit = 8; break;\n"
     "    case VK_RCONTROL: case VK_RSHIFT: case VK_LWIN: case VK_RWIN: bit = 0; break;\n"
     "    default: return GetKeyState(vk);\n"
     "    }\n"
     "    return (m & bit) ? (SHORT)0x8000 : 0;\n"
     "}\n"
     "#define GetKeyState fintiGetKeyState\n"),
    # L'esito finto del testo (e del taglio, sotto) arriva quando la prova lo lascia andare: crea il file di
    # ZF_FINTI_VIA, che qui si toglie (al più dopo 30 s). Senza la variabile (menu-lista-prova.py) dopo 2,5 s
    ("core/text.cpp", "static void clipTextRun(std::unique_ptr<ClipText> c) {\n    c->text = clipGetText(nullptr, c->opened, c->err, c->holder);",
     'static void fintiAspetta() {\n'
     '    wchar_t p[MAX_PATH];\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_VIA", p, MAX_PATH)) { Sleep(2500); return; }\n'
     '    for (int i = 0; i < 1500 && !DeleteFileW(p); i++) Sleep(20);\n'
     '}\n'
     # i tasti letti da [z]f, in un file a parte: il registro serve ai casi, questo solo a chi guarda un fallimento
     # «vera»: i modificatori che la tastiera vera ha premuti in quel momento, per dire da dove viene uno che la prova
     # non ha mandato (chi usa il PC intanto)
     'static void fintiTasto(unsigned vk, bool ctrl, bool shift, bool gesto) {\n'
     '    wchar_t p[MAX_PATH];\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_TASTI", p, MAX_PATH)) return;\n'
     '    if (FILE* f = _wfsopen(p, L"a, ccs=UTF-8", 0x40)) {\n'
     '        auto vera = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; };\n'
     '        fwprintf(f, L"%llu tasto %u%s%s%s%s [vera:%s%s%s]\\n", GetTickCount64(), vk, ctrl ? L" ctrl" : L"",\n'
     '                 shift ? L" maiusc" : L"", GetKeyState(VK_MENU) < 0 ? L" alt" : L"", gesto ? L" (gesto in corso)" : L"",\n'
     '                 vera(VK_CONTROL) ? L" ctrl" : L"", vera(VK_SHIFT) ? L" maiusc" : L"", vera(VK_MENU) ? L" alt" : L"");\n'
     '        fclose(f);\n'
     '    }\n'
     '}\n'
     'static void clipTextRun(std::unique_ptr<ClipText> c) {\n'
     '    fintiAspetta(); c->text = L"cab";'),
    ("app/z-f/input.cpp", "    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;\n"
     "    profConfirmDrop();",
     "    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;\n"
     "    fintiTasto((unsigned)vk, ctrl, shift, gestureBusy());\n"
     "    profConfirmDrop();"),
    # Maiusc+F10 non passa da onKey: il menu completo si chiede qui
    ("app/z-f/input.cpp", "static bool msgSysKeyDown(HWND hwnd, WPARAM wp, LPARAM lp) {\n",
     "static bool msgSysKeyDown(HWND hwnd, WPARAM wp, LPARAM lp) {\n"
     "    if (wp == VK_F10) fintiTasto((unsigned)wp, GetKeyState(VK_CONTROL) < 0, GetKeyState(VK_SHIFT) < 0, gestureBusy());\n"),
    ("core/text.cpp", "static void clipSetRun(std::unique_ptr<ClipSet> c) {\n    double t0 = nowMs();\n",
     'static void fintiScrivi(const wchar_t* che, const std::wstring& t) {\n'
     '    wchar_t p[MAX_PATH];\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_LOG", p, MAX_PATH)) return;\n'
     # condiviso (0x40, _SH_DENYNO): le prove lo rileggono di continuo, e un lettore aperto farebbe perdere la riga
     '    FILE* f = _wfsopen(p, L"a, ccs=UTF-8", 0x40);\n'
     '    if (!f) return;\n'
     '    fwprintf(f, L"%s %s\\n", che, t.c_str()); fclose(f);\n'
     '}\n'
     'static void clipSetRun(std::unique_ptr<ClipSet> c) {\n'
     '    if (c->target) { fintiAspetta(); c->err = 5; } else c->ok = true;\n'
     '    fintiScrivi(L"testo", c->text);\n'
     '    HWND to = c->hwnd;\n'
     '    workPost<WM_APP_CLIPSET>(to, c.release());\n'
     '    return;\n'
     '    double t0 = nowMs();\n'),
    ("app/z-f/shell.cpp", "static bool clipHasFiles() {\n", "static bool clipHasFiles() {\n    return false;\n"),
    ("app/z-f/shell.cpp", "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n",
     "static bool clipSetPaths(const std::vector<std::wstring>& paths, bool cut) {\n    return true;\n"),
    ("app/z-f/shell.cpp", "static void shellOpenStart(const std::wstring& path) {\n",
     'static void shellOpenStart(const std::wstring& path) {\n    fintiScrivi(L"apre", path.substr(path.find_last_of(L\'\\\\\') + 1));\n'
     '    return;\n'),
    # I menu di Windows non compaiono: restano «aperti» per 4 secondi, per il cursore del filtro
    ("app/z-f/launcher.cpp", "popupMenuRun(req)", "(Sleep(4000), 0)"),
    ("app/z-f/shell.cpp", "if (m && current() && GetForegroundWindow() == r->main) {", "if (m && current()) {"),
    ("app/z-f/shell.cpp", "        SetForegroundWindow(w);\n", ""),
    ("app/z-f/shell.cpp", "(UINT)TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, r->pt.x, r->pt.y, w, nullptr)",
     "(Sleep(4000), 0u)"),
    # menu-lista-prova.py: il momento in cui il menu si chiude da sé
    ("app/z-f/menu.cpp", "static void menuAimClose() {\n", 'static void menuAimClose() {\n    fintiScrivi(L"menu", L"chiuso");\n'),
    # La finestra del confronto (menu-lista-prova.py) non è disabilitata e può prendere il fuoco: quando lo perde
    # (chi usa il PC) il menu si chiuderebbe in mezzo a un caso, che qui non prova il fuoco
    ("app/z-f/input.cpp", "    case WM_KILLFOCUS:\n        tipHide();\n        menuClose();\n",
     "    case WM_KILLFOCUS:\n        tipHide();\n"),
    ("app/z-f/fileops.cpp", "static void fsRun(std::unique_ptr<FsJob> own) {\n    FsJob* j = own.get();\n",
     'static void fsRun(std::unique_ptr<FsJob> own) {\n    FsJob* j = own.get();\n'
     '    if (j->b.find(L"lento") != std::wstring::npos) Sleep(3000); // menu-lista-prova.py\n'),
    ("app/z-f/fileops.cpp", "static void recyclePaths(std::vector<std::wstring> src) {\n",
     'static void recyclePaths(std::vector<std::wstring> src) {\n'
     '    for (const std::wstring& s : src) fintiScrivi(L"cestino", s.substr(s.find_last_of(L\'\\\\\') + 1));\n'
     '    return;\n'),
    # la fermata delle prove (destinazioni): dove arriverebbero Copia → (wp 0, il riquadro di destra), Copia ← (1),
    # tutti e due (2) o un rilascio nel punto lp (3), nel file destinazioni.txt; torna il numero di righe più 1. Il
    # posto del rilascio lo decide la stessa funzione del rilascio vero, che poi si rimette a niente
    ("app/z-f/input.cpp", "    if (msg == g_msgSeparate && msg) {",
     "    if (msg == WM_USER + 79) {\n"
     "        std::vector<std::wstring> dove;\n"
     "        if (wp == 3) {\n"
     "            dropTargetAt((int)(short)LOWORD(lp), (int)(short)HIWORD(lp));\n"
     "            if (DD.kind != DT_NONE && DD.kind != DT_FAVGAP) dove.push_back(DD.path);\n"
     "            DD.kind = DT_NONE; DD.index = -1; DD.pane = 0; DD.targetPreview = false; DD.path.clear(); DD.name.clear();\n"
     "        } else if (A.pair.on && A.pair.compare) {\n"
     "            for (int s = 0; s < 2; s++) {\n"
     "                if (wp != 2 && s != (wp == 0 ? 1 : 0)) continue;\n"
     "                const int k = paneIndex(A.pair.pane[s]);\n"
     "                const Listing* l = k >= 0 ? paneSt(k).cur : nullptr;\n"
     "                dove.push_back(l ? l->path : std::wstring());\n"
     "            }\n"
     "        }\n"
     "        wchar_t p[MAX_PATH];\n"
     '        if (!GetEnvironmentVariableW(L"ZF_FINTI_LOG", p, MAX_PATH)) return 0;\n'
     "        std::wstring f = p;\n"
     "        f = f.substr(0, f.find_last_of(L'\\\\') + 1) + L\"destinazioni.txt\";\n"
     '        FILE* g = _wfsopen(f.c_str(), L"w, ccs=UTF-8", 0x40);\n'
     "        if (!g) return 0;\n"
     '        for (const std::wstring& d : dove) fwprintf(g, L"%s\\n", d.c_str());\n'
     "        fclose(g);\n"
     "        return (LRESULT)dove.size() + 1;\n"
     "    }\n"
     "    if (msg == g_msgSeparate && msg) {"),
)


# Incolla (Ctrl+V) senza gli appunti veri, per le suite che lo chiedono (dopo FINTI): il file il cui percorso sta nel
# file di ZF_FINTI_INCOLLA (senza la variabile non c'è niente da incollare), quando la prova lo lascia andare
INCOLLA = (
    ("app/z-f/shell.cpp", "static bool clipHasFiles() {\n    return false;\n",
     'static bool clipHasFiles() {\n    return GetEnvironmentVariableW(L"ZF_FINTI_INCOLLA", nullptr, 0) != 0;\n'),
    ("app/z-f/fileops.cpp", '    if (FAILED(OleGetClipboard(&d)) || !d) return;\n    hdropPaths(d, j->src);\n',
     '    wchar_t fp[MAX_PATH], s[MAX_PATH] = {};\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_INCOLLA", fp, MAX_PATH)) return;\n'
     '    if (FILE* f = _wfsopen(fp, L"r, ccs=UTF-8", 0x40)) { fgetws(s, MAX_PATH, f); fclose(f); }\n'
     '    if (!s[0]) return;\n'
     '    fintiAspetta();\n'
     '    j->src = { s };\n'
     '    runTransfer(j, false);\n'
     '    return;\n'
     '    hdropPaths(d, j->src);\n'),
)
# Gli avvisi nel registro finto (registro_voci(registro, "avviso")): l'avviso dura poco e la foto non lo aspetta
AVVISO = (
    ("app/z-f/shell.cpp", "static void notice(const std::wstring& text, bool info, uint32_t icon) {\n",
     'static void notice(const std::wstring& text, bool info, uint32_t icon) {\n'
     '    fintiScrivi(L"avviso", text);\n'),
)


def compila_finti(altri=(), senza=()):
    """altri: cambi in più, come quelli di FINTI, della suite che li chiede. senza: un pezzo del testo dei cambi di FINTI
    che la suite non vuole (ciò che lì è finto, per lei è vero)."""
    shutil.rmtree(FINTI_DIR, ignore_errors=True)
    for d in ("app", "core"):
        shutil.copytree(os.path.join(QUI, "..", d), os.path.join(FINTI_DIR, d))
    shutil.copy(os.path.join(QUI, "..", "build.bat"), FINTI_DIR)
    tenuti = tuple(c for c in FINTI if not any(s in c[1] for s in senza))
    if len(tenuti) != len(FINTI) - len(senza):
        sys.exit("copia finta: ogni testo di senza deve togliere un cambio solo: %r" % (senza,))
    for nome, vecchio, nuovo in tenuti + tuple(altri):
        f = os.path.join(FINTI_DIR, nome)
        t = open(f, encoding="utf-8", newline="").read()
        crlf = "\r\n" in t
        t = t.replace("\r\n", "\n")
        if t.count(vecchio) != 1:
            sys.exit("copia finta: in %s non c'è (una volta) %r" % (nome, vecchio))
        t = t.replace(vecchio, nuovo)
        open(f, "w", encoding="utf-8", newline="\r\n" if crlf else "\n").write(t)
    r = subprocess.run(["cmd", "/c", ".\\build.bat", "z-f", "dev"], cwd=FINTI_DIR, capture_output=True)
    exe = os.path.join(FINTI_DIR, "build", "z-f-dev.exe")
    if r.returncode or not os.path.exists(exe):
        sys.exit("copia finta: compilazione fallita\n" + r.stdout.decode("cp850", "replace")[-3000:])
    return exe


def registro_finto(cartella, via=False):
    """Il registro della copia finta nella cartella del suo exe, detto alle finestre avviate da qui (lo ereditano).
    Con via anche il file che lascia_andare() crea: senza, la copia aspetta 2,5 s e va avanti da sé."""
    registro = os.path.join(cartella, "appunti-finti.txt")
    os.environ["ZF_FINTI_LOG"] = registro
    os.environ["ZF_FINTI_TASTI"] = os.path.join(cartella, "tasti-finti.txt")
    if via:
        os.environ["ZF_FINTI_VIA"] = os.path.join(cartella, "via-finto")
    return registro


def lascia_andare():
    """La copia finta che aspetta (il testo incollato, il taglio non riuscito, la copia di
    destinazione-vaia-prova.py) va avanti: crea il file di ZF_FINTI_VIA, che lei toglie."""
    via = os.environ["ZF_FINTI_VIA"]
    open(via, "w").close()
    for _ in range(250):
        if not os.path.exists(via):
            return
        time.sleep(0.02)
    os.remove(via)
    # un caso che guarda che non succeda niente passerebbe senza che l'esito sia mai arrivato
    fermati("nessuna copia finta aspettava di essere lasciata andare")


def registro_letto(registro):
    """Il registro della copia finta, tutto; vuoto se non c'è ancora."""
    return open(registro, encoding="utf-8-sig").read() if os.path.exists(registro) else ""


def registro_righe(registro):
    return registro_letto(registro).split("\n")[:-1]


def registro_agite(registro):
    """Ciò che i tasti hanno fatto (Cestino, appunti, comandi della shell, file aperti), senza i menu chiusi da sé."""
    return [r for r in registro_righe(registro) if r != "menu chiuso"]


def registro_voci(registro, che):
    """I testi delle righe di un tipo («apre», «cestino», «avviso»)."""
    return [r[len(che) + 1:] for r in registro_righe(registro) if r.startswith(che + " ")]


def registro_azzera(registro):
    for _ in range(50):  # l'app può star scrivendo la sua riga, e Windows non toglie un file aperto
        try:
            if os.path.exists(registro):
                os.remove(registro)
            return
        except PermissionError:
            time.sleep(0.1)
    sys.exit("il registro finto resta occupato: " + registro)


def disegnato(pix):
    """La zona ha più di due colori: due zone vuote sarebbero uguali qualunque cosa succeda (un'icona che non
    c'è; il campo dell'anteprima, che senza una cartella non c'è)."""
    return len({pix[i:i + 4] for i in range(0, len(pix), 4)}) > 2
