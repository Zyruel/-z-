# [z]f — un file dei dati bloccato all'avvio (un antivirus, un'altra finestra che lo sostituisce) non si riscrive con i
# valori predefiniti; una larghezza trascinata riapre con gli stessi pixel; l'avvio non aspetta Windows per sapere chi
# sta usando il PC, e la cartella delle impostazioni si apre senza fermare la finestra.
# Anche: chiusa prima di aver letto le schede, riavvio dopo un aggiornamento, avviso unico dell'avvio, opzioni del
# registro con un altro account (il registro non si tocca mai).
# I dati sono in una cartella finta (APPDATA cambiata prima dell'avvio): né quelli di z-f né quelli di z-f-dev.
# La prova tiene aperto il file senza condividerlo, lascia leggere alla finestra, lo lascia e poi fa il gesto che salva:
# col file ancora bloccato la scrittura fallirebbe da sola, e il caso passerebbe anche con il difetto.
#
#   python -I -X utf8 prove/a-parte.py prove/dati-non-letti-prova.py [--caso <testo>] [--exe <z-f-dev.exe>]
# Circa 5 minuti. Le foto in build\dati-non-letti\.
import ctypes, os, shutil, subprocess, sys, tempfile, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, QUI)
FINTA = tempfile.mkdtemp(prefix="z-f-dati-")
os.environ["APPDATA"] = FINTA  # prima di finti: DATI la legge all'importazione, e z-f-dev la eredita
import finti as Z

K = ctypes.WinDLL("kernel32", use_last_error=True)
K.CreateFileW.restype = W.HANDLE
K.CreateFileW.argtypes = [W.LPCWSTR, W.DWORD, W.DWORD, W.LPVOID, W.DWORD, W.DWORD, W.HANDLE]
K.CloseHandle.argtypes = [W.HANDLE]

EXE = os.path.join(QUI, "..", "build", "z-f-dev.exe")
if "--exe" in sys.argv:
    EXE = sys.argv[sys.argv.index("--exe") + 1]
EXE = os.path.abspath(EXE)
FOTO = os.path.join(QUI, "..", "build", "dati-non-letti")
LISTA = os.path.join(Z.PROVE_DIR, "dati-non-letti")  # i file finti
SCALA = 1.75
PREFERITI = "%s\tI miei lavori\n" % os.path.join(LISTA, "alfa")
VISTE = "%s\telenco\n" % os.path.join(LISTA, "alfa").lower()
RECENTI = "%s\t7\t133800000000000000\n" % os.path.join(LISTA, "beta")
ANNULLA = "u\t0\ni\t0\t0\t5\t133800000000000000\t%s\t%s\n" % (os.path.join(LISTA, "x.txt"), os.path.join(LISTA, "y.txt"))
TUTTI = {"preferiti.txt": PREFERITI, "viste.txt": VISTE, "recenti.txt": RECENTI, "annulla.txt": ANNULLA}
CTRL_ROTELLA = 0x0008
INTERRUTTORE_ANNULLA = (971, 646)  # «Annullamento anche dopo il riavvio», con le opzioni scorse di tre scatti, a 100%
CARTELLA_OPZIONI = (919, 789)  # «Cartella delle impostazioni», a 100%
INTERRUTTORE_EXPLORER = (971, 598)  # «[z]f al posto di Explorer», con le opzioni appena aperte, a 100%
SPIEGAZIONE = (390, 612, 1000, 636)  # la riga sotto
BARRA = (520, 868, 1200, 890)  # l'avviso, nella barra di stato
SCHEDE = (214, 0, 900, 34)  # la fila delle schede
PROFILO = (36, 2, 210, 32)  # il pulsante dei profili col nome di quello in uso
BARRA_LATERALE = (0, 60, 200, 800)
ANTEPRIMA = (920, 60, 1190, 800)  # larga 300, a destra
BORDO_TIPO =(1141, 156, -1)  # il bordo sinistro di Tipo nell'intestazione, a 175%, e il verso che la allarga


def leggi(nome):
    f = os.path.join(Z.DATI, nome)
    if not os.path.exists(f):
        return None
    with open(f, "rb") as g:
        return g.read().decode("utf-8-sig")


def prepara(impostazioni="", **altri):
    """La cartella dei dati da capo, con questi file."""
    shutil.rmtree(Z.DATI, ignore_errors=True)
    os.makedirs(Z.DATI)
    Z.scrivi_dati("impostazioni.txt", Z.IMPOSTAZIONI + impostazioni)
    for n, t in {**TUTTI, **altri}.items():
        if t is not None:
            Z.scrivi_dati(n, t)


class Bloccati:
    """I file di questi nomi aperti senza condividerli: chi prova a leggerli ha ERROR_SHARING_VIOLATION."""

    def __init__(self, *nomi):
        self.h = []
        for n in nomi:
            h = K.CreateFileW(os.path.join(Z.DATI, n), 0x80000000, 0, None, 3, 0, None)
            if h in (None, W.HANDLE(-1).value):
                sys.exit("il file %s non si blocca: %d" % (n, ctypes.get_last_error()))
            self.h.append(h)

    def lascia(self):
        for h in self.h:
            K.CloseHandle(h)
        self.h = []


def apri(bloccati=(), altri=("--scala=1",), cartella=LISTA):
    """Una finestra con questi file bloccati finché l'avvio non li ha letti (le prove di lettura durano mezzo secondo)."""
    b = Bloccati(*bloccati)
    w = Z.Finestra()
    w.apri(EXE, cartella, altri)
    b.lascia()
    return w


def foto(w, nome):
    os.makedirs(FOTO, exist_ok=True)
    w.foto(os.path.join(FOTO, nome + ".png"))


def rotella_ctrl(w, x, y):
    w.post(0x20A, 120 << 16 | CTRL_ROTELLA, w.sullo_schermo(x, y))


def finestre(w):
    """Le finestre visibili del processo di w."""
    trovate = []

    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def una(h, _):
        pid = W.DWORD()
        Z.U.GetWindowThreadProcessId(W.HWND(h), ctypes.byref(pid))
        if pid.value == w.p.pid and Z.U.IsWindowVisible(W.HWND(h)):
            trovate.append(h)
        return True
    Z.U.EnumWindows(una, 0)
    return trovate


def aggiornato(w):
    w.post(0x8000 + 54, 0, 0)  # WM_APP_UPDCLEAN: «Aggiornato a …»


def righe(s):
    return [r for r in (s or "").splitlines() if r]


def interruttore_annulla(w, volte=1):
    w.con((Z.CTRL,), 0xBC)
    time.sleep(0.5)
    w.post(0x20A, (-360 & 0xFFFF) << 16, w.sullo_schermo(700, 400))  # tre scatti in giù: l'opzione è sotto
    time.sleep(0.5)
    for _ in range(volte):
        w.lontano()
        w.clic(*INTERRUTTORE_ANNULLA)
        time.sleep(0.4)


def caso_impostazioni(ok):
    prepara("chiave_di_domani=7\n")
    prima = leggi("impostazioni.txt")
    w = apri(["impostazioni.txt"])
    foto(w, "impostazioni")
    w.con((Z.ALT,), ord("P"))  # l'anteprima si chiude: settingsSave
    time.sleep(0.6)
    w.chiudi()
    ok("impostazioni bloccate: un'opzione cambiata non riscrive il file", leggi("impostazioni.txt") == prima)
    # L'opzione che nel file è accesa sembra spenta: accesa e rispenta qui, la cronologia di prima resta
    prepara("annulla_dopo_riavvio=1\n")
    prima = leggi("annulla.txt")
    for volte in (1, 2):
        w = apri(["impostazioni.txt"])
        interruttore_annulla(w, volte)
        foto(w, "impostazioni-annulla-%d" % volte)
        w.chiudi()
        if leggi("annulla.txt") != prima:
            break
    ok("impostazioni bloccate: l'opzione della cronologia, accesa o spenta, non tocca annulla.txt", leggi("annulla.txt") == prima)
    prepara("chiave_di_domani=7\n")
    w = apri()
    w.con((Z.ALT,), ord("P"))
    time.sleep(0.6)
    w.chiudi()
    ora = leggi("impostazioni.txt")
    ok("impostazioni lette: l'opzione si salva", "anteprima=0" in ora.splitlines())
    ok("impostazioni lette: la chiave che non si conosce resta", "chiave_di_domani=7" in ora.splitlines())


def preferiti():
    return [r.split("\t")[0] for r in righe(leggi("preferiti.txt"))]


def caso_preferiti(ok):
    prepara()
    prima = leggi("preferiti.txt")
    w = apri(["preferiti.txt"])
    foto(w, "preferiti")
    time.sleep(5)  # SIDE_RELOAD: prima non si rileggono
    w.post(0x1C, 1, 0)  # WM_ACTIVATEAPP: il ritorno sulla finestra
    time.sleep(1.5)
    foto(w, "preferiti-riletti")
    w.chiudi()
    # Riletto si salva, con il nome che dà Windows al posto di «I miei lavori»: è il segno che la lettura c'è stata
    ok("preferiti riletti al ritorno: c'è quello di prima", leggi("preferiti.txt") != prima and preferiti() == [LISTA + "\\alfa"])
    prepara()
    w = apri(["preferiti.txt"])
    w.con((Z.CTRL,), ord("D"))  # aggiunge la cartella aperta
    time.sleep(1)
    w.chiudi()
    ok("preferiti bloccati, poi un'aggiunta: quelli di prima più quello nuovo", preferiti() == [LISTA + "\\alfa", LISTA])
    prepara(**{"preferiti.txt": None})
    w = apri()
    time.sleep(1)
    w.chiudi()
    ok("preferiti assenti: primo avvio, le cartelle predefinite", len(righe(leggi("preferiti.txt"))) >= 3)
    prepara(**{"preferiti.txt": ""})
    w = apri()
    time.sleep(1)
    w.chiudi()
    ok("preferiti vuoti: restano vuoti", leggi("preferiti.txt") == "")


def caso_viste(ok):
    prepara()
    prima = leggi("viste.txt")
    w = apri(["viste.txt"])
    foto(w, "viste")
    rotella_ctrl(w, 600, 400)
    time.sleep(0.8)
    w.chiudi()
    ok("viste bloccate: un cambio di vista non riscrive il file", leggi("viste.txt") == prima)
    prepara()
    w = apri()
    rotella_ctrl(w, 600, 400)
    time.sleep(0.8)
    w.chiudi()
    ora = righe(leggi("viste.txt"))
    ok("viste lette: si aggiunge la nuova e resta quella di prima", len(ora) == 2 and prima.strip() in ora)


def caso_recenti(ok):
    prepara()
    prima = leggi("recenti.txt")
    w = apri(["recenti.txt"])
    foto(w, "recenti")
    w.chiudi()
    ok("recenti bloccati: la cartella aperta non riscrive il file", leggi("recenti.txt") == prima)
    w = apri()
    w.chiudi()
    ok("recenti letti: la cartella aperta si aggiunge", len(righe(leggi("recenti.txt"))) == 2)


def rinomina(w, nome):
    """La prima voce dopo le due cartelle, un file, con un nome nuovo: un'operazione che entra nella cronologia."""
    w.deve(LISTA)
    w.vuota()
    w.tasto(Z.DOWN)
    w.tasto(Z.DOWN)
    w.tasto(Z.F2)
    time.sleep(0.4)
    w.testo(nome)
    w.tasto(Z.ENTER)
    time.sleep(1)


def caso_annulla(ok):
    prepara("annulla_dopo_riavvio=1\n")
    prima = leggi("annulla.txt")
    w = apri(["annulla.txt"])
    foto(w, "annulla")
    rinomina(w, "uno")
    fatta = os.path.exists(os.path.join(LISTA, "uno.txt"))
    w.chiudi()
    ok("annulla bloccato: la rinomina di prova è avvenuta", fatta)
    ok("annulla bloccato: un'operazione non riscrive la cronologia", leggi("annulla.txt") == prima)
    prepara("annulla_dopo_riavvio=1\n")
    w = apri()
    rinomina(w, "due")
    w.chiudi()
    ora = leggi("annulla.txt")
    ok("annulla letto: l'operazione nuova si aggiunge a quella di prima", ora.startswith(prima) and len(ora) > len(prima))


def caso_piu(ok):
    prepara("annulla_dopo_riavvio=1\n")
    prima = {n: leggi(n) for n in TUTTI}
    w = apri(list(TUTTI) + ["impostazioni.txt"])
    foto(w, "tutti")
    rotella_ctrl(w, 600, 400)
    time.sleep(0.8)
    w.chiudi()
    ok("tutti bloccati: nessuno si riscrive", {n: leggi(n) for n in TUTTI} == prima)


def caso_schede(ok):
    """La finestra principale di un processo (--principale), con la sessione di prima in schede.txt."""
    alfa, beta = os.path.join(LISTA, "alfa"), os.path.join(LISTA, "beta")
    prepara()
    w = apri(altri=("--scala=1", "--principale"), cartella=alfa)
    w.chiudi()
    salvata = leggi("schede.txt")
    ok("schede: la sessione si salva", alfa.lower() in (salvata or "").lower())
    imp = leggi("impostazioni.txt").replace("riapri_schede=0", "riapri_schede=1")
    Z.scrivi_dati("impostazioni.txt", imp.replace("\r\n", "\n"))
    w = apri(["impostazioni.txt"], altri=("--scala=1", "--principale"), cartella=beta)
    foto(w, "schede-senza-impostazioni")
    w.chiudi()
    ok("schede con le impostazioni bloccate: quelle di prima si riaprono e restano salvate", alfa.lower() in (leggi("schede.txt") or "").lower())
    Z.scrivi_dati("schede.txt", salvata.replace("\r\n", "\n"))
    w = apri(["schede.txt"], altri=("--scala=1", "--principale"), cartella=beta)
    foto(w, "schede")
    w.chiudi()
    ok("schede bloccate: la sessione di prima resta", leggi("schede.txt") == salvata)


def trascina_e_riapri(ok, nome, chiave, impostazioni, x, y, verso):
    """Il bordo in (x, y), a 175%, spostato di 21, 22, 23 e 24 pixel: la finestra riaperta è uguale."""
    diversi = []
    for d in (21, 22, 23, 24):
        prepara("barra_laterale=0\n" + impostazioni)
        w = apri(altri=("--scala=%s" % SCALA,))
        w._mouse(Z.gesti.trascina, (x, y), (x + verso * d, y), 3)
        w.post(0x200, 0, Z.lp(5, 5))
        w.post(0x2A3, 0, 0)  # WM_MOUSELEAVE: niente sotto il mouse
        time.sleep(0.8)
        prima = w.resta((0, 70, 1384, 800))
        foto(w, "%s-%d-prima" % (chiave, d))
        w.chiudi()
        valore = [r for r in righe(leggi("impostazioni.txt")) if r.startswith(chiave + "=")]
        w = apri(altri=("--scala=%s" % SCALA,))
        dopo = w.resta((0, 70, 1384, 800))
        foto(w, "%s-%d-dopo" % (chiave, d))
        w.chiudi()
        print("       %d px: %s, %s" % (d, valore, "uguale" if prima == dopo else "diversa"))
        if prima != dopo:
            diversi.append(d)
        if "%s=300" % chiave in valore:
            sys.exit("il bordo non si è mosso: il caso non direbbe niente")
    ok(nome, not diversi)


def caso_bordi(ok):
    x = Z.MISURA[0] - 16 - int(300 * SCALA)
    trascina_e_riapri(ok, "bordo dell'anteprima trascinato a 175%: riapre con gli stessi pixel", "anteprima_larghezza", "", x, 400, -1)
    # Un collegamento, per la colonna Destinazione, che cede lo spazio a Tipo allargata
    subprocess.run(["powershell", "-NoProfile", "-Command", "$l = (New-Object -ComObject WScript.Shell).CreateShortcut('%s'); "
                    "$l.TargetPath = '%s'; $l.Save()" % (os.path.join(LISTA, "zeta.lnk"), os.path.join(LISTA, "alfa"))], check=True)
    trascina_e_riapri(ok, "colonna allargata a 175%, Destinazione cede: riapre con gli stessi pixel", "colonna_destinazione",
                      "anteprima=0\ncolonne=tipo,destinazione\ncolonna_destinazione=300\n", *BORDO_TIPO)


def caso_utente(ok):
    prepara()
    os.environ["ZF_PROVA_UTENTE_ATTESA"] = "4000"  # un dominio lontano
    t0 = time.monotonic()
    w = Z.Finestra()
    w.apri(EXE, LISTA, ("--scala=1",))
    nata = time.monotonic() - t0
    peggio = 0
    while time.monotonic() - t0 < 5:  # la finestra risponde sempre mentre si aspetta di sapere chi è
        t = time.monotonic()
        Z.U.SendMessageTimeoutW(w.h, 0, 0, 0, 2, 3000, ctypes.byref(ctypes.c_size_t()))
        peggio = max(peggio, time.monotonic() - t)
        time.sleep(0.02)
    foto(w, "utente-lento")
    w.con((Z.ALT,), ord("P"))
    time.sleep(0.6)
    w.chiudi()
    del os.environ["ZF_PROVA_UTENTE_ATTESA"]
    print("       finestra dopo %.2f s, risposta peggiore %.0f ms" % (nata, peggio * 1000))
    ok("chi usa il PC, saputo dopo 4 s: la finestra risponde sempre", peggio < 0.1)
    ok("chi usa il PC, saputo dopo 4 s: poi si salva", "anteprima=0" in leggi("impostazioni.txt").splitlines())
    prepara()
    prima = {n: leggi(n) for n in list(TUTTI) + ["impostazioni.txt"]}
    os.environ["ZF_PROVA_UTENTE"] = "nessuno"
    w = apri()
    foto(w, "utente-nessuno")
    w.con((Z.ALT,), ord("P"))
    time.sleep(0.6)
    w.chiudi()
    ok("chi usa il PC non si sa: nessun file si riscrive", {n: leggi(n) for n in prima} == prima)
    prepara()
    os.environ["ZF_PROVA_UTENTE"] = "diritti"
    w = apri()
    w.con((Z.ALT,), ord("P"))
    time.sleep(0.6)
    w.chiudi()
    del os.environ["ZF_PROVA_UTENTE"]
    ok("con i diritti, stesso account: si legge e si salva", "anteprima=0" in leggi("impostazioni.txt").splitlines())


def opzioni_cartella(w):
    """«Cartella delle impostazioni», in fondo alle opzioni."""
    w.con((Z.CTRL,), 0xBC)  # Ctrl+,
    time.sleep(0.5)
    w.clic(*CARTELLA_OPZIONI)


def caso_cartella(ok):
    prepara()
    os.environ["ZF_PROVA_UTENTE_ATTESA"] = "5000"
    w = apri()
    opzioni_cartella(w)
    time.sleep(0.05)  # il clic è in coda: un messaggio mandato subito lo scavalcherebbe
    t = time.monotonic()
    Z.U.SendMessageTimeoutW(w.h, 0, 0, 0, 2, 6000, ctypes.byref(ctypes.c_size_t()))
    ferma = time.monotonic() - t
    time.sleep(5)
    dove = w.cartella()
    w.chiudi()
    del os.environ["ZF_PROVA_UTENTE_ATTESA"]
    print("       finestra ferma %.0f ms" % (ferma * 1000))
    ok("cartella delle impostazioni, prima di sapere chi usa il PC: la finestra non si ferma", ferma < 0.1)
    ok("cartella delle impostazioni: si apre in una scheda", os.path.normcase(dove) == os.path.normcase(Z.DATI))
    os.environ["ZF_PROVA_UTENTE"] = "nessuno"
    w = apri()
    opzioni_cartella(w)
    time.sleep(1)
    foto(w, "cartella-nessuno")
    dove = w.cartella()
    w.chiudi()
    del os.environ["ZF_PROVA_UTENTE"]
    ok("cartella delle impostazioni, chi usa il PC non si sa: resta la cartella aperta", os.path.normcase(dove) == os.path.normcase(LISTA))


PRINCIPALE = ("--scala=1", "--principale")
ALFA, BETA = os.path.join(LISTA, "alfa"), os.path.join(LISTA, "beta")
SESSIONE = "attiva=0\nscheda=%s|\n" % ALFA
PID = "999999"  # il processo che si è riavviato: nessuno


def caso_chiusa(ok):
    """Chiusa (o Windows che si spegne) prima di aver letto schede.txt: Windows dice chi usa il PC dopo 3 s."""
    for come in ("chiusa", "Windows si spegne"):
        prepara("riapri_schede=1\n", **{"schede.txt": SESSIONE})
        prima = leggi("schede.txt")
        os.environ["ZF_PROVA_UTENTE_ATTESA"] = "3000"
        w = apri(altri=PRINCIPALE, cartella=BETA)
        del os.environ["ZF_PROVA_UTENTE_ATTESA"]
        if come != "chiusa":
            Z.U.SendMessageTimeoutW(w.h, 0x16, 1, 0, 2, 6000, ctypes.byref(ctypes.c_size_t()))  # WM_ENDSESSION
            w.p.kill()  # come fa Windows: niente WM_DESTROY
            w.p.wait(5)
        else:
            w.chiudi()
        ok("%s prima di leggere le schede: quelle di prima restano" % come, leggi("schede.txt") == prima)
    prepara("riapri_schede=1\n", **{"schede.txt": SESSIONE})
    w = apri(altri=PRINCIPALE, cartella=BETA)
    Z.U.SendMessageTimeoutW(w.h, 0x16, 1, 0, 2, 6000, ctypes.byref(ctypes.c_size_t()))
    w.p.kill()
    w.p.wait(5)
    ora = leggi("schede.txt")
    ok("Windows si spegne dopo la lettura: schede di prima e nuova, senza il segno", ALFA in ora and BETA in ora and "aperto=" not in ora)


def caso_riavvio(ok):
    """Il processo nuovo dopo un aggiornamento, con riavvio-<pid>.txt che manca o è bloccato."""
    nome = "riavvio-%s.txt" % PID
    riavvio = PRINCIPALE + ("--riavvio=" + PID,)
    for caso in ("manca", "è bloccato"):
        prepara(**{"schede.txt": "aperto=%s,1\n%s" % (PID, SESSIONE), nome: SESSIONE if caso != "manca" else None})
        w = apri([nome] if caso != "manca" else [], altri=riavvio, cartella=BETA)
        foto(w, "riavvio-principale-" + caso.split()[-1])
        if caso != "manca":
            time.sleep(5)  # SIDE_RELOAD
            w.post(0x1C, 1, 0)  # WM_ACTIVATEAPP
            time.sleep(1)
        w.chiudi()
        ora = leggi("schede.txt")
        ok("riavvio, il file %s: la finestra principale riapre le schede da schede.txt" % caso, ALFA in ora and BETA in ora)
        if caso != "manca":
            ok("riavvio, il file è bloccato: la finestra principale poi lo toglie", leggi(nome) is None)
    altra = ("--scala=1", "--riavvio=" + PID)
    prepara(**{nome: SESSIONE})
    w = apri([nome], altri=altra, cartella=BETA)
    foto(w, "riavvio-altro")
    schede = w.resta(SCHEDE)
    ok("riavvio, file bloccato, un altro processo: il file resta", leggi(nome) is not None)
    time.sleep(5)  # SIDE_RELOAD
    w.post(0x1C, 1, 0)  # WM_ACTIVATEAPP
    time.sleep(1.5)
    foto(w, "riavvio-altro-riletto")
    ok("riavvio, un altro processo: tornando sulla finestra le schede si riaprono", w.resta(SCHEDE) != schede and leggi(nome) is None)
    w.chiudi()
    prepara()
    w = apri(altri=("--scala=1",), cartella=BETA)
    vuota = w.resta(BARRA)
    aggiornato(w)
    time.sleep(0.3)
    informata = w.resta(BARRA)  # dopo un riavvio compare comunque: non basta che la barra non sia vuota
    w.chiudi()
    w = apri(altri=altra, cartella=BETA)
    foto(w, "riavvio-altro-manca")
    ok("riavvio, il file non c'è, un altro processo: lo si dice", informata != vuota and w.resta(BARRA) not in (vuota, informata))
    w.chiudi()


def caso_riavvio_tardi(ok):
    """Le schede del riavvio rilette tornando sulla finestra: se ne aggiungono le schede, il resto è già dell'utente."""
    nome = "riavvio-%s.txt" % PID
    altra = ("--scala=1", "--riavvio=" + PID)
    prepara(**{nome: SESSIONE + "profilo=Casa\nanteprima=0\nbarra_laterale=0\n"})
    for divisa in (False, True):
        Z.scrivi_dati(nome, SESSIONE + "profilo=Casa\nanteprima=0\nbarra_laterale=0\n")
        w = apri([nome], altri=altra, cartella=BETA)
        if divisa:
            w.con((Z.ALT, Z.SHIFT), 0x27)
            time.sleep(0.6)
        w.lontano()
        lati, schede = (w.resta(BARRA_LATERALE), w.resta(ANTEPRIMA)), w.resta(SCHEDE)
        profilo = w.resta(PROFILO)
        quante = len(finestre(w))
        time.sleep(5)  # SIDE_RELOAD
        w.post(0x1C, 1, 0)  # WM_ACTIVATEAPP
        time.sleep(2)
        foto(w, "riavvio-tardi-" + ("divisa" if divisa else "sola"))
        ok("riavvio riletto tardi%s: il file si è letto" % (", finestra divisa" if divisa else ""), leggi(nome) is None)
        if divisa:
            ok("riavvio riletto tardi, finestra divisa: le schede restano le sue", w.resta(SCHEDE) == schede)
            ok("riavvio riletto tardi, finestra divisa: il profilo resta il suo", w.resta(PROFILO) == profilo)
            ok("riavvio riletto tardi, finestra divisa: le schede in una finestra nuova", len(finestre(w)) == quante + 1)
        else:
            ok("riavvio riletto tardi: le schede si aggiungono", w.resta(SCHEDE) != schede)
            ok("riavvio riletto tardi: anteprima e barra laterale restano", (w.resta(BARRA_LATERALE), w.resta(ANTEPRIMA)) == lati)
        for h in finestre(w):
            if h != w.h:
                Z.U.PostMessageW(W.HWND(h), 0x10, 0, 0)
        w.chiudi()


def caso_avviso(ok):
    """L'avviso degli errori dell'avvio li dice tutti, e resta finché è vero."""
    def barra(bloccati, altri=PRINCIPALE, nome=None, dopo=None, **dati):
        prepara(**{"schede.txt": SESSIONE, "profili.txt": "profilo=Uno\n" + SESSIONE, **dati})
        w = apri(bloccati, altri=altri, cartella=BETA)
        if dopo:
            dopo(w)
        r = w.resta(BARRA)
        if nome:
            foto(w, "avviso-" + nome)
        w.chiudi()
        return r
    niente = barra([])
    imp, sch = barra(["impostazioni.txt"]), barra(["schede.txt"], nome="schede")
    tutte = barra(["impostazioni.txt", "schede.txt"], nome="schede-impostazioni")
    ok("schede e impostazioni bloccate: l'avviso non è quello di una sola", niente != imp != sch != niente and tutte not in (niente, imp, sch))
    uno = ("--scala=1", "--profilo=Uno")
    imp = barra(["impostazioni.txt"], altri=uno)
    ok("profili e impostazioni bloccati: l'avviso non è quello delle impostazioni",
       barra(["impostazioni.txt", "profili.txt"], altri=uno, nome="profilo-impostazioni") not in (niente, imp))
    ok("«Aggiornato a …» si vede, senza errori", barra([], dopo=aggiornato, nome="aggiornato") != niente)
    ok("«Aggiornato a …» non copre l'errore delle schede", barra(["schede.txt"], dopo=aggiornato, nome="schede-aggiornato") == sch)

    def gesto(w):
        w.tasto(Z.DOWN)
        w.tasto(Z.HOME)
        aggiornato(w)
    ok("dopo un tasto un'informazione si vede", barra(["schede.txt"], dopo=gesto) != sch)
    # I preferiti riletti subito (un'unità collegata): l'avviso se ne va prima di scadere
    ok("preferiti bloccati: lo si dice", barra(["preferiti.txt"], nome="preferiti") not in (niente, barra(["viste.txt"])))

    def riletti(w):
        # WM_DEVICECHANGE, DBT_DEVICEARRIVAL di un volume senza lettera. Mandato, non in coda, e con la struttura: se no
        # Windows lo rifiuta tra due processi
        volume = (W.DWORD * 5)(20, 2)
        letto = Z.U.SendMessageTimeoutW(w.h, 0x219, 0x8000, ctypes.addressof(volume), 2, 3000, ctypes.byref(ctypes.c_size_t()))
        ok("WM_DEVICECHANGE arriva alla finestra", letto != 0)
        time.sleep(0.5)
    ok("preferiti riletti: l'avviso non resta", barra(["preferiti.txt"], dopo=riletti, nome="preferiti-riletti") == niente)


def caso_annulla_spento(ok):
    prepara()  # l'opzione è spenta
    w = apri(["annulla.txt"])
    interruttore_annulla(w)
    foto(w, "annulla-acceso")
    w.tasto(Z.ESC)
    rinomina(w, "tre")
    w.chiudi()
    ok("annulla bloccato con l'opzione spenta, poi accesa: le operazioni si salvano", "tre.txt" in (leggi("annulla.txt") or ""))
    # Accesa e rispenta mentre le impostazioni, dove è accesa, non sono ancora arrivate
    prepara("annulla_dopo_riavvio=1\n")
    prima = leggi("annulla.txt")
    os.environ["ZF_PROVA_UTENTE_ATTESA"] = "8000"
    w = apri()
    del os.environ["ZF_PROVA_UTENTE_ATTESA"]
    interruttore_annulla(w, 2)
    foto(w, "annulla-prima-delle-impostazioni")
    time.sleep(5)
    w.chiudi()
    ok("annulla acceso e rispento prima delle impostazioni: la cronologia resta", leggi("annulla.txt") == prima)


def caso_griglia(ok):
    """Le righe «griglia» di prima valgono la misura scritta in impostazioni.txt: senza, non si riscrivono."""
    vecchie = {"viste.txt": "%s\tgriglia\n" % ALFA.lower()}
    prepara("griglia_dimensione=2\n", **vecchie)
    prima = leggi("viste.txt")
    w = apri(["impostazioni.txt"])
    ok("righe griglia, impostazioni bloccate: l'avvio non le riscrive", leggi("viste.txt") == prima)
    rotella_ctrl(w, 600, 400)
    time.sleep(0.8)
    foto(w, "griglia")
    w.chiudi()
    ok("righe griglia, impostazioni bloccate: nemmeno un cambio di vista", leggi("viste.txt") == prima)
    prepara("griglia_dimensione=2\n", **vecchie)
    w = apri()
    w.chiudi()
    ok("righe griglia, impostazioni lette: si riscrivono", "icone" in leggi("viste.txt"))


def caso_registro(ok):
    """«[z]f al posto di Explorer» con un altro account. Nella build di prova l'interruttore non scrive mai nel registro
    (kDefaultLocked): il clic si può dare. Quello dell'icona no, scriverebbe."""
    def opzioni(chi, attesa=""):
        prepara()
        os.environ.update(ZF_PROVA_UTENTE=chi, ZF_PROVA_UTENTE_ATTESA=attesa)
        w = apri()
        os.environ.pop("ZF_PROVA_UTENTE"), os.environ.pop("ZF_PROVA_UTENTE_ATTESA")
        w.con((Z.CTRL,), 0xBC)
        time.sleep(0.3)
        w.lontano()
        return w
    w = opzioni("")
    solito = w.resta(SPIEGAZIONE)
    w.chiudi()
    visti = []
    for chi in ("altro", "nessuno"):
        w = opzioni(chi)
        riga = w.resta(SPIEGAZIONE)
        w.clic(*INTERRUTTORE_EXPLORER)
        time.sleep(0.3)
        foto(w, "registro-" + chi)
        w.chiudi()
        visti.append(riga)
        ok("[z]f al posto di Explorer, %s: l'opzione dice perché non si può" % chi, riga != solito)
    ok("[z]f al posto di Explorer: un altro account e nessuno hanno due perché", visti[0] != visti[1])
    w = opzioni("", "4000")
    riga = w.resta(SPIEGAZIONE)
    foto(w, "registro-attesa")
    time.sleep(3)
    ok("[z]f al posto di Explorer, non si sa ancora chi: lo si dice, poi torna come sempre", riga != solito and w.resta(SPIEGAZIONE) == solito)
    w.chiudi()


CASI = {"chiusa": caso_chiusa, "riavvio": caso_riavvio, "riavvio tardi": caso_riavvio_tardi, "avviso": caso_avviso, "annulla spento": caso_annulla_spento,
        "griglia": caso_griglia, "registro": caso_registro, "impostazioni": caso_impostazioni, "preferiti": caso_preferiti, "viste": caso_viste, "recenti": caso_recenti,
        "annulla": caso_annulla, "più file": caso_piu, "schede": caso_schede, "bordi": caso_bordi, "utente": caso_utente, "cartella": caso_cartella}


def main():
    voluti = Z.casi_voluti(sys.argv)
    esiti = Z.Esiti()
    try:
        for nome, caso in CASI.items():
            if voluti and not any(v in nome for v in voluti):
                continue
            shutil.rmtree(LISTA, ignore_errors=True)
            for c in ("alfa", "beta"):
                os.makedirs(os.path.join(LISTA, c))
            for n in range(6):
                with open(os.path.join(LISTA, "file %d.txt" % n), "w") as f:
                    f.write("prova")
            print("-- " + nome, flush=True)
            caso(esiti.ok)
    finally:
        shutil.rmtree(FINTA, ignore_errors=True)
        shutil.rmtree(LISTA, ignore_errors=True)
    esiti.chiudi()


if __name__ == "__main__":
    main()
