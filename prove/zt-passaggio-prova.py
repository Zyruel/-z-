# [z]t — «Riavvia come amministratore», il passaggio dal [z]t di prima a quello con i diritti (main.cpp takeOver,
# azioni.cpp elevateRun): se l'altro non parte questo resta aperto, se parte resta solo lui. La richiesta di Windows non si apre: z-t-dev avvia l'altro
# senza diritti (domanda 82), e l'altro account si imita negando al nuovo il processo e il mutex del vecchio.
#
# Uso (da Bash, nella cartella del progetto), con build\z-t-dev.exe compilato; circa un minuto
# (--com-era: con un exe di prima, che si chiudeva da solo appena l'altro era partito):
#   python -I -X utf8 prove\a-parte.py prove\zt-passaggio-prova.py [--caso <testo>]… [--com-era]
# impostazioni.txt di z-t-dev viene sostituito per la prova e poi rimesso. Esce con 1 se un caso non torna.
import ctypes, os, runpy, subprocess, sys, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")
C, F, Finestra, U, ZT = B["C"], B["F"], B["Finestra"], B["U"], B["ZT"]
K, A, N = ctypes.WinDLL("kernel32", use_last_error=True), ctypes.windll.advapi32, ctypes.windll.ntdll
K.OpenProcess.restype = K.OpenMutexW.restype = W.HANDLE
K.CloseHandle.argtypes = [W.HANDLE]
A.ConvertStringSecurityDescriptorToSecurityDescriptorW.argtypes = [W.LPCWSTR, W.DWORD, ctypes.c_void_p, ctypes.c_void_p]
A.SetKernelObjectSecurity.argtypes = [W.HANDLE, W.DWORD, ctypes.c_void_p]
N.NtSuspendProcess.argtypes = N.NtResumeProcess.argtypes = [W.HANDLE]
WM_CLOSE = 0x0010


def aperte():
    """I PID delle finestre di z-t-dev."""
    return {t[1] for t in F["finestre"](("z-t-dev",))}


def aspetta(fn, secondi=8.0):
    fine = time.monotonic() + secondi
    while True:
        v = fn()
        if v or time.monotonic() > fine:
            return v
        time.sleep(0.1)


def nega(h):
    """Nessuno apre più l'oggetto: come quelli di un account per un altro. Chi lo possiede può cambiarlo."""
    sd = ctypes.c_void_p()
    assert h and A.ConvertStringSecurityDescriptorToSecurityDescriptorW("D:(D;;GA;;;WD)", 1, ctypes.byref(sd), None)
    assert A.SetKernelObjectSecurity(h, 4, sd)
    K.CloseHandle(h)


def main():
    a = sys.argv[1:]
    voluti = [a[i + 1].casefold() for i, x in enumerate(a) if x == "--caso" and i + 1 < len(a)]
    if aperte():
        sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
    casi, esiti, nuovi = [], [], []

    def caso(nome):
        return lambda fn: casi.append((nome, fn))

    def ok(nome, vero, visto=""):
        esiti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome), flush=True)
        if not vero and visto != "":
            print("      visto:", visto)

    def nuovo(pid, *args):
        """Un z-t-dev avviato come lo avvia elevateRun."""
        p = subprocess.Popen([ZT, "--dopo=%d" % pid, "--scala=1", *args])
        nuovi.append(p)
        return p

    def chiudi_nati(w):
        """Chiude tutto ciò che è nato nel caso, anche ciò che non ha ancora la finestra (aspetta il vecchio)."""
        if w:
            B["chiudi_zt_di"](w.io)  # dallo scudo
        for p in nuovi + ([w.p] if w else []):
            if p.poll() is None:
                p.kill()
            p.wait()
        nuovi.clear()

    def scudo(w):
        p = w.chiedi(36)
        w.clic(p & 0xFFFF, p >> 16)

    def solo_altro(w, secondi=8.0):
        """Il PID del solo z-t-dev rimasto, se non è quello di w; None se non ci si arriva."""
        fatto = aspetta(lambda: w.p.poll() is not None and len(aperte()) == 1 and aperte() != {w.p.pid}, secondi)
        rimasti = aperte()
        time.sleep(1.5)  # e resta aperto
        return rimasti.pop() if fatto and aperte() == rimasti else None

    @caso("di un altro account: il nuovo non può aprire il vecchio, lo aspetta lo stesso e resta solo lui")
    def negato(nome):
        w = st["w"] = Finestra(["--scala=1"])
        nega(K.OpenProcess(0x60000, False, w.p.pid))  # READ_CONTROL | WRITE_DAC
        nega(K.OpenMutexW(0x60000, False, "Local\\z-t-dev-istanza"))
        assert not K.OpenProcess(0x100000, False, w.p.pid) and ctypes.get_last_error() == 5, "il processo si apre ancora"
        p = nuovo(w.p.pid)
        if st["vecchio"]:  # com'era: il vecchio si chiudeva da solo appena il nuovo era partito
            time.sleep(0.5)  # più lento dell'avvio del nuovo: se no il caso non c'è
            w.post(WM_CLOSE, 0, 0)
        ok(nome, solo_altro(w) == p.pid, (w.p.poll(), p.poll(), aperte()))

    @caso("dallo scudo: si apre l'altro, sulla stessa parte e con lo stesso filtro, e questo si chiude")
    def intero(nome):
        w = st["w"] = Finestra(["--scala=1", "--parte=servizi", "--filtro=zqj prova"])
        w.chiedi(82, 1)
        scudo(w)
        pid = solo_altro(w)
        visto = ""
        if pid:
            w.h = next(t[0] for t in F["finestre"](("z-t-dev",)) if t[1] == pid)
            while r := w.chiedi(37, len(visto)):
                visto += chr(r)
        ok(nome, pid and visto == "zqj prova" and w.chiedi(7) == 0, (pid, visto))

    @caso("l'altro non parte: questo resta aperto, lo dice, e si può riprovare")
    def caduto(nome):
        w = st["w"] = Finestra(["--scala=1"])
        w.chiedi(82, 2)
        testo = lambda: "".join(iter_testo(w))
        for giro in (1, 2):
            scudo(w)
            aspetta(lambda: "prima di aprirsi" in testo())
            ok("%s (%d)" % (nome, giro), "prima di aprirsi" in testo() and w.p.poll() is None and aperte() == {w.p.pid}, (testo(), w.p.poll()))
            aspetta(lambda: not testo())
        w.chiedi(82, 1)
        scudo(w)
        ok(nome + ": poi riesce", solo_altro(w), (w.p.poll(), aperte()))

    @caso("il vecchio è fermo oltre l'attesa: il nuovo si apre lo stesso, e quando riparte resta solo il nuovo")
    def lento(nome):
        w = st["w"] = Finestra(["--scala=1"])
        h = K.OpenProcess(0x800, False, w.p.pid)  # PROCESS_SUSPEND_RESUME
        N.NtSuspendProcess(h)
        try:
            p = nuovo(w.p.pid)
            insieme = aspetta(lambda: p.pid in aperte(), 12.0)
            q = nuovo(w.p.pid)
            esce = aspetta(lambda: q.poll() is not None, 9.0)
            ok(nome + ": un altro ancora trova quello nuovo ed esce", esce and q.pid not in aperte(), (q.poll(), aperte()))
        finally:
            N.NtResumeProcess(h)
            K.CloseHandle(h)
        ok(nome, insieme and solo_altro(w) == p.pid, (insieme, p.poll(), aperte()))

    @caso("il vecchio tarda, di un altro account: finito lui, un altro avvio trova il nuovo ed esce")
    def lento_negato(nome):
        w = st["w"] = Finestra(["--scala=1"])
        h = K.OpenProcess(0x800, False, w.p.pid)
        nega(K.OpenProcess(0x60000, False, w.p.pid))
        nega(K.OpenMutexW(0x60000, False, "Local\\z-t-dev-istanza"))
        N.NtSuspendProcess(h)
        try:
            p = nuovo(w.p.pid)
            insieme = aspetta(lambda: p.pid in aperte(), 12.0)
        finally:
            N.NtResumeProcess(h)
            K.CloseHandle(h)
        solo = solo_altro(w)
        time.sleep(2.0)  # una lettura
        terzo = subprocess.Popen([ZT, "--scala=1"])
        nuovi.append(terzo)
        esce = aspetta(lambda: terzo.poll() is not None)
        ok(nome, insieme and solo == p.pid and esce and aperte() == {p.pid}, (insieme, solo, esce, aperte()))

    @caso("il vecchio ha già chiuso la finestra ma non ha finito: il nuovo lo aspetta")
    def senza_finestra(nome):
        v = subprocess.Popen([sys.executable, "-I", "-c", "import time; time.sleep(3)"])
        p = nuovo(v.pid)
        visto = aspetta(lambda: p.pid in aperte())
        ok(nome, visto and v.poll() is not None, (visto, v.poll()))
        v.wait()

    @caso("--dopo con un processo che non c'è o non è [z]t: si apre e basta; con [z]t già aperto esce")
    def altro_pid(nome):
        finito = subprocess.Popen([os.path.join(os.environ["SystemRoot"], "System32", "where.exe"), "cmd"], stdout=subprocess.DEVNULL)
        finito.wait()
        t0 = time.monotonic()
        w = st["w"] = Finestra(["--scala=1", "--dopo=%d" % finito.pid])
        p = nuovo(os.getpid())
        esce = aspetta(lambda: p.poll() is not None)
        ok(nome, esce and aperte() == {w.p.pid} and w.p.poll() is None, (round(time.monotonic() - t0, 1), esce, aperte()))

    def iter_testo(w):
        i = 0
        while r := w.chiedi(28, i):
            yield chr(r)
            i += 1

    scelti = [c for c in casi if not voluti or any(v in c[0].casefold() for v in voluti)]
    if not scelti:
        sys.exit("nessun caso. I casi:\n  " + "\n  ".join(c[0] for c in casi))
    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    st = {"w": None, "vecchio": "--com-era" in a}  # --com-era: per vedere il caso fallire con un exe di prima
    try:
        for nome, fn in scelti:
            open(imp, "w", encoding="utf-8", newline="\r\n").write(C["IMPOSTAZIONI"])
            try:
                fn(nome)
            except (B["Fermo"], AssertionError) as e:
                ok(nome, False, e)
            finally:
                chiudi_nati(st["w"])
                st["w"] = None
                aspetta(lambda: not aperte())
    finally:
        if prima is None:
            if os.path.exists(imp):
                os.remove(imp)
        else:
            open(imp, "wb").write(prima)
    print("%d esiti, %d falliti" % (len(esiti), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
