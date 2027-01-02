# [z]f — un file dei dati bloccato all'avvio (un antivirus, un'altra finestra che lo sostituisce) non si riscrive con i
# valori predefiniti; una larghezza trascinata riapre con gli stessi pixel; l'avvio non aspetta Windows per sapere chi
# sta usando il PC, e la cartella delle impostazioni si apre senza fermare la finestra.
# I dati sono in una cartella finta (APPDATA cambiata prima dell'avvio): né quelli di z-f né quelli di z-f-dev.
# La prova tiene aperto il file senza condividerlo, lascia leggere alla finestra, lo lascia e poi fa il gesto che salva:
# col file ancora bloccato la scrittura fallirebbe da sola, e il caso passerebbe anche con il difetto.
#
#   python -I -X utf8 prove/a-parte.py prove/dati-non-letti-prova.py [--caso <testo>] [--exe <z-f-dev.exe>]
# Circa 3 minuti. Le foto in build\dati-non-letti\.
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
BORDO_TIPO = (1141, 156, -1)  # il bordo sinistro di Tipo nell'intestazione, a 175%, e il verso che la allarga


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


def righe(s):
    return [r for r in (s or "").splitlines() if r]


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
        w.con((Z.CTRL,), 0xBC)
        time.sleep(0.5)
        w.post(0x20A, (-360 & 0xFFFF) << 16, w.sullo_schermo(700, 400))  # tre scatti in giù: l'opzione è sotto
        time.sleep(0.5)
        for _ in range(volte):
            w.lontano()
            w.clic(*INTERRUTTORE_ANNULLA)
            time.sleep(0.4)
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
    # dopo un aggiornamento: riavvio-<pid>.txt non si legge
    Z.scrivi_dati("riavvio-999999.txt", "%s\n" % alfa)
    w = apri(["riavvio-999999.txt"], altri=("--scala=1", "--principale", "--riavvio=999999"), cartella=beta)
    foto(w, "riavvio")
    w.chiudi()
    ok("riavvio bloccato: la sessione di prima resta", leggi("schede.txt") == salvata)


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


CASI = {"impostazioni": caso_impostazioni, "preferiti": caso_preferiti, "viste": caso_viste, "recenti": caso_recenti,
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
