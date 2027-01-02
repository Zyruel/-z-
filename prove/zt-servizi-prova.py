# [z]t — Avvia, Ferma e Riavvia finiscono, o dicono dove si sono fermati (app/z-t/servizi-azioni.cpp, prompt 237), senza
# diritti di amministratore: z-t-dev parte con --servizi-finti, cioè con un gestore dei servizi in memoria
# (app/z-t/devservizi.cpp) descritto da un file scritto qui. Nessun servizio di Windows si tocca. I gesti sono quelli veri (menu,
# tasti), coi messaggi alla finestra; che cosa [z]t ha chiesto ai servizi, e in quale ordine, lo dice <file>.log.
# Gli stessi casi sul gestore vero, coi diritti: prove\zt-diritti-prova.py.
#
# Le attese lunghe (20 s, 2 minuti) si accorciano con ZF_FRETTA, che divide i tempi massimi di [z]t.
#
# Uso (da Bash, nella cartella del progetto), con build\z-t-dev.exe e build\processo-prova.exe compilati:
#   python -I -X utf8 prove/a-parte.py prove/zt-servizi-prova.py [--caso <testo>]…
# impostazioni.txt di z-t-dev viene sostituito per la prova e poi rimesso. Esce con 1 se un caso non torna.
import ctypes, os, runpy, shutil, subprocess, sys, tempfile, time

QUI = os.path.dirname(os.path.abspath(__file__))
B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")  # la finestra di prova e le sue domande
D = runpy.run_path(os.path.join(QUI, "zt-diritti-prova.py"), run_name="lib")  # la tabella dei Servizi e il suo menu
D["voce"].__globals__.update(B=B, C=B["C"], F=B["F"])
C, F, U, Fermo = B["C"], B["F"], B["U"], B["Fermo"]
ZT, PROVA, LOG = B["ZT"], B["PROVA"], B["LOG"]
CTRL, ESC, HOME, DOWN, APPS, ENTER = B["CTRL"], B["ESC"], B["HOME"], B["DOWN"], B["APPS"], B["ENTER"]
START, STOP, RESTART, GOTO = D["CMD_START"], D["CMD_STOP"], D["CMD_RESTART"], D["CMD_RESTART"] + 1
STATO, AVVIO, CHIAVE = D["SC_STATE"], D["SC_START"], D["SC_KEY"]
cella, avviso, voce, righe, filtra = D["cella"], D["avviso"], D["voce"], D["righe"], D["filtra"]
P = "z-t-prova-"


def aspetta(f, secondi=8.0):
    fine = time.monotonic() + secondi
    while time.monotonic() < fine:
        v = f()
        if v:
            return v
        time.sleep(0.05)
    return f()


class Servizi(B["Finestra"]):
    """z-t-dev sui Servizi finti: nome=dict(chiave=valore) di app/z-t/devservizi.cpp, senza il prefisso."""
    def __init__(self, dir_, quali, fretta=None, args=()):
        self.file = os.path.join(dir_, "servizi.txt")
        self.quali = {}
        self.scrivi(**quali)
        if fretta:
            os.environ["ZF_FRETTA"] = str(fretta)
        try:
            self.avvia(["--avvio-prova=servizi", "--scala=1", "--servizi-finti=" + self.file, "--parte=servizi", *args])
        finally:
            os.environ.pop("ZF_FRETTA", None)
        if not aspetta(lambda: righe(self) == len(self.quali)):
            raise Fermo("la tabella ha %d righe, attese %d" % (righe(self), len(self.quali)))

    def avvia(self, args):
        """Come Finestra di zt-blocco-prova.py, senza le sue attese fisse: qui si aspetta la tabella."""
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE
        self.p = subprocess.Popen([ZT, *args], startupinfo=si)
        self.io = B["Proc"].apri(self.p.pid)
        self.h = None
        if not aspetta(lambda: any(t[1] == self.p.pid for t in F["finestre"](("z-t-dev",))), 10):
            self.chiudi()
            raise Fermo("la finestra di prova non è partita")
        self.h = next(t[0] for t in F["finestre"](("z-t-dev",)) if t[1] == self.p.pid)
        U.ShowWindow(self.h, 4)  # SW_SHOWNOACTIVATE: ridotta, la tabella non si aggiorna
        U.SetWindowPos(self.h, B["W"].HWND(1), 60, 60, 1400, 900, 0x0010)  # HWND_BOTTOM, SWP_NOACTIVATE
        self.msg = U.RegisterWindowMessageW("z-t-dev.prova-chiede")

    def scrivi(self, **quali):
        self.quali = quali
        with open(self.file, "w", encoding="ascii") as f:
            for n, k in quali.items():
                k = dict(k)
                if "dip" in k:
                    k["dip"] = ",".join(P + d for d in k["dip"].split(","))
                f.write("|".join(["nome=" + P + n] + ["%s=%s" % x for x in k.items()]) + "\n")

    def rileggi(self, **quali):
        self.scrivi(**quali)
        if self.chiedi(60) != 1:
            raise Fermo("z-t-dev non è sui servizi finti")

    def chiesto(self):
        """Ciò che [z]t ha chiesto ai servizi, nell'ordine: «ferma a1»."""
        p = self.file + ".log"
        return open(p, encoding="utf-8").read().replace(P, "").split("\n")[:-1] if os.path.exists(p) else []

    def su(self, nome):
        """Il cursore sul servizio, e solo lui scelto."""
        D["cursore_su"](self, P + nome)

    def tutte(self):
        self.tasto(HOME)
        self.con([CTRL], ord("A"))

    def stato(self, nome):
        self.su(nome)
        return cella(self, STATO)

    def fai(self, cmd, *nomi):
        """Il menu sul solo servizio dato, o su tutte le righe."""
        if nomi:
            self.su(*nomi)
        else:
            self.tutte()
        voce(self, cmd, None)

    def menu_poi(self, cmd, cosa):
        """Il menu aperto sulla voce cmd; poi cosa() cambia i servizi, con la tabella ferma; poi Invio."""
        self.tasto(APPS)
        time.sleep(0.4)
        for _ in range(12):
            if self.chiedi(2) == cmd + 1:
                break
            self.tasto(DOWN)
        if self.chiedi(2) != cmd + 1:
            raise Fermo("la voce %d del menu non c'è" % cmd)
        self.chiedi(52, 2)
        cosa()
        self.tasto(ENTER)
        self.chiedi(52, 0)

    def avvisi(self, secondi, basta=lambda a: False):
        """Gli avvisi diversi che compaiono, con quando: [(s, testo)]. Finisce prima se basta(testo)."""
        t0, out = time.monotonic(), []
        while time.monotonic() - t0 < secondi:
            a = avviso(self)
            if a and (not out or out[-1][1] != a):
                out.append((time.monotonic() - t0, a))
                if basta(a):
                    break
            time.sleep(0.02)
        return out

    def esito(self, secondi=10.0):
        """Il primo avviso, e quando."""
        v = self.avvisi(secondi, lambda a: True)
        return v[0] if v else (secondi, "")


def main():
    a = sys.argv[1:]
    voluti = [a[i + 1].casefold() for i, x in enumerate(a) if x == "--caso" and i + 1 < len(a)]
    if any(c == "z-t-dev" for _, _, c in F["finestre"]()):
        sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
    casi, esiti, st = [], [], {"w": None, "dir": None}

    def caso(nome):
        def f(fn):
            casi.append((nome, fn))
            return fn
        return f

    def ok(nome, vero, visto=""):
        esiti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome))
        if not vero:
            print("      visto:", visto)
        sys.stdout.flush()

    def apri(fretta=None, args=(), **quali):
        st["w"] = Servizi(st["dir"], quali, fretta, args)
        return st["w"]

    # --- l'esito quando è vero --------------------------------------------------------------------------
    @caso("Avvia: «avviato» solo quando è avviato")
    def avvia_vero(nome):
        w = apri(a1=dict(avvio=2000))
        w.fai(START, "a1")
        t0, testo = w.esito()
        ok(nome, t0 >= 1.7 and testo == P + "a1 avviato" and aspetta(lambda: cella(w, STATO) == "Avviato", 2), (t0, testo, cella(w, STATO)))

    @caso("Ferma: «fermato» solo quando è fermo, e intanto «Arresto…»")
    def ferma_vero(nome):
        w = apri(a1=dict(stato="avviato", arresto=2000))
        w.fai(STOP, "a1")
        intanto = aspetta(lambda: cella(w, STATO) == "Arresto…", 1)
        t0, testo = w.esito()
        ok(nome, intanto and t0 >= 1.5 and testo == P + "a1 fermato" and aspetta(lambda: cella(w, STATO) == "Fermo", 2), (intanto, t0, testo))

    @caso("Riavvia: Arresto…, Avvio…, Avviato, e «riavviato» alla fine")
    def riavvia_vero(nome):
        w = apri(a1=dict(stato="avviato", arresto=1500, avvio=1500))
        w.fai(RESTART, "a1")
        visti, testo, fine = [], "", time.monotonic() + 8
        quando = 0
        while time.monotonic() < fine:
            s, n = cella(w, STATO), avviso(w)
            if not visti or visti[-1] != s:
                visti.append(s)
            if n and not testo:
                testo, quando = n, time.monotonic() - fine + 8
            if testo and s == "Avviato":
                break
            time.sleep(0.02)
        if visti and visti[0] == "Avviato":
            visti.pop(0)
        ok(nome, visti == ["Arresto…", "Avvio…", "Avviato"] and testo == P + "a1 riavviato" and quando >= 2.7, (visti, testo, quando))

    @caso("Avvia un servizio che cade subito: non «avviato», e dice l'errore")
    def cade(nome):
        visti = []
        for dopo in (0, 250):
            w = apri(a1=dict(avvio=300, cade=dopo, esce=1067))
            w.fai(START, "a1")
            t0, testo = w.esito()
            visti.append(("fermato" in testo and "1067" in testo and "avviato" in testo, testo, aspetta(lambda: cella(w, STATO) == "Fermo", 3)))
            w.chiudi()
        ok(nome, all(v[0] and v[2] for v in visti), visti)

    # --- Riavvia non lascia fermo in silenzio -------------------------------------------------------------
    @caso("Riavvia un Disabilitato: non si tocca, e lo dice")
    def riavvia_disabilitato(nome):
        w = apri(a1=dict(stato="avviato", tipo="disabilitato"))
        w.fai(RESTART, "a1")
        _, testo = w.esito()
        ok(nome, w.chiesto() == [] and "disabilitato" in testo and aspetta(lambda: cella(w, STATO) == "Avviato", 2), (w.chiesto(), testo, cella(w, STATO)))

    @caso("Riavvia: diventato Disabilitato mentre si ferma, l'avviso dice che è rimasto fermo")
    def riavvia_poi_disabilitato(nome):
        w = apri(a1=dict(stato="avviato", arresto=800, poi="disabilitato"))
        w.fai(RESTART, "a1")
        _, testo = w.esito()
        ok(nome, "è rimasto fermo" in testo and "disabilitato" in testo and aspetta(lambda: cella(w, STATO) == "Fermo", 1), (testo, cella(w, STATO)))

    @caso("Riavvia: tolto da Windows mentre si ferma, l'avviso dice che è rimasto fermo")
    def riavvia_tolto(nome):
        w = apri(a1=dict(stato="avviato", arresto=800))
        w.fai(RESTART, "a1")
        time.sleep(0.1)
        w.rileggi(a1=dict(arresto=800, sparisce=1))
        _, testo = w.esito()
        ok(nome, testo == P + "a1 è rimasto fermo: Windows lo sta eliminando" and w.chiesto() == ["ferma a1", "avvia a1"]
           and aspetta(lambda: cella(w, STATO) == "Fermo", 1), (testo, w.chiesto(), cella(w, STATO)))

    @caso("già in eliminazione: Riavvia non lo ferma, Avvia dice perché, Ferma lo ferma; un Disabilitato resta «disabilitato»")
    def eliminato_prima(nome):
        w = apri(a1=dict(stato="avviato", sparisce=1), a2=dict(sparisce=1), a3=dict(tipo="disabilitato"))
        visti = []
        for cmd, s, atteso, stato in ((RESTART, "a1", "a1 non riavviato: Windows lo sta eliminando", "Avviato"),
                                      (START, "a2", "a2 non avviato: Windows lo sta eliminando", "Fermo"),
                                      (START, "a3", "a3 è disabilitato: non si avvia", "Fermo"),
                                      (STOP, "a1", "a1 fermato", "Fermo")):
            aspetta(lambda: not avviso(w), 6)
            w.fai(cmd, s)
            t = w.esito()[1]
            visti.append((t == P + atteso and aspetta(lambda: cella(w, STATO) == stato, 2), t, cella(w, STATO)))
        ok(nome, all(v[0] for v in visti) and w.chiesto() == ["avvia a2", "avvia a3", "ferma a1"], (visti, w.chiesto()))

    @caso("Riavvia: riparte e cade, l'avviso dice che è rimasto fermo")
    def riavvia_cade(nome):
        w = apri(a1=dict(stato="avviato", arresto=600))
        w.fai(RESTART, "a1")
        time.sleep(0.1)
        w.rileggi(a1=dict(arresto=600, avvio=100, cade=100, esce=1067))  # adesso cade
        _, testo = w.esito()
        ok(nome, "è rimasto fermo" in testo and "1067" in testo and aspetta(lambda: cella(w, STATO) == "Fermo", 2), (testo, cella(w, STATO)))

    @caso("Riavvia con un arresto lento: lo dice, continua ad aspettare e riavvia")
    def riavvia_lento(nome):
        w = apri(10, a1=dict(stato="avviato", arresto=4000))  # il primo avviso a 2 s, la resa a 12
        w.fai(RESTART, "a1")
        v = w.avvisi(9, lambda a: "riavviato" in a and "appena" not in a)
        ok(nome, len(v) >= 2 and "lo riavvia appena è fermo" in v[0][1] and v[0][0] < 3.5 and v[-1][1] == P + "a1 riavviato"
           and w.chiesto() == ["ferma a1", "avvia a1"], (v, w.chiesto()))

    @caso("Riavvia con un arresto che non finisce: dice che va avviato a mano")
    def riavvia_mai(nome):
        w = apri(20, a1=dict(stato="avviato", arresto=60000))  # 1 s, 6 s
        w.fai(RESTART, "a1")
        v = w.avvisi(10, lambda a: "a mano" in a)
        ok(nome, v and "a mano" in v[-1][1] and w.chiesto() == ["ferma a1"] and aspetta(lambda: cella(w, STATO) == "Arresto…", 1), (v, w.chiesto(), cella(w, STATO)))

    @caso("Ferma e Riavvia un servizio che ignora l'arresto: «non si è fermato», e resta Avviato")
    def sordo(nome):
        visti = []
        for cmd in (STOP, RESTART):
            w = apri(20, a1=dict(stato="avviato", sordo=1))
            w.fai(cmd, "a1")
            v = w.avvisi(9, lambda a: "non si è fermato" in a)
            visti.append((bool(v) and "non si è fermato" in v[-1][1] and aspetta(lambda: cella(w, STATO) == "Avviato", 1), v))
            w.chiudi()
        ok(nome, all(x[0] for x in visti), visti)

    @caso("ripartito da solo appena fermo: Ferma lo dice, per Riavvia è riavviato")
    def torna(nome):
        visti = []
        for cmd, atteso in ((STOP, P + "a1 si è fermato ed è ripartito da solo"), (RESTART, P + "a1 riavviato")):
            w = apri(a1=dict(stato="avviato", arresto=600, torna=1, pid=4000))
            w.fai(cmd, "a1")
            t = w.esito()[1]
            # il registro continua dal giro prima: un arresto per giro, mai un avvio
            visti.append((t == atteso and aspetta(lambda: cella(w, STATO) == "Avviato", 2) and w.chiesto() == ["ferma a1"] * (len(visti) + 1), t, w.chiesto()))
            w.chiudi()
        ok(nome, all(v[0] for v in visti), visti)

    @caso("Ferma con un arresto lento: «si sta ancora fermando», e la riga resta «Arresto…»")
    def ferma_lento(nome):
        w = apri(10, a1=dict(stato="avviato", arresto=6000))
        w.fai(STOP, "a1")
        t0, testo = w.esito()
        ok(nome, "si sta ancora fermando" in testo and 1.5 < t0 < 4 and cella(w, STATO) == "Arresto…", (t0, testo, cella(w, STATO)))

    @caso("Avvia con un avvio lento: «è ancora in avvio», e la riga resta «Avvio…»")
    def avvia_lento(nome):
        w = apri(10, a1=dict(avvio=6000))
        w.fai(START, "a1")
        t0, testo = w.esito()
        ok(nome, "è ancora in avvio" in testo and 1.5 < t0 < 4 and cella(w, STATO) == "Avvio…", (t0, testo, cella(w, STATO)))

    @caso("rifiuti: non accetta l'arresto, accesso negato; restano avviati")
    def rifiuti(nome):
        w = apri(a1=dict(stato="avviato", rifiuta=1), a2=dict(stato="avviato", nega=1))
        visti = []
        for cmd in (STOP, RESTART):
            for s, parola in (("a1", "non accetta l'arresto"), ("a2", "Accesso negato")):
                aspetta(lambda: not avviso(w), 6)
                w.fai(cmd, s)
                _, t = w.esito()
                visti.append((parola in t and aspetta(lambda: cella(w, STATO) == "Avviato", 2), t))
        ok(nome, all(v[0] for v in visti) and "avvia a1" not in w.chiesto(), (visti, w.chiesto()))

    # --- lo stato di partenza -----------------------------------------------------------------------------
    @caso("in pausa: Ferma lo ferma, Riavvia lo riavvia, Avvia dice che è in pausa")
    def pausa(nome):
        w = apri(a1=dict(stato="pausa"), a2=dict(stato="pausa"), a3=dict(stato="fermo"))
        w.fai(STOP, "a1")
        uno = w.esito()[1]
        aspetta(lambda: not avviso(w), 6)
        w.fai(RESTART, "a2")
        due = w.esito()[1]
        aspetta(lambda: not avviso(w), 6)
        w.su("a3")
        w.menu_poi(START, lambda: w.rileggi(a1=dict(), a2=dict(), a3=dict(stato="pausa", forza=1)))
        tre = w.esito()[1]
        ok(nome, uno == P + "a1 fermato" and due == P + "a2 riavviato" and "in pausa" in tre, (uno, due, tre))

    @caso("stato che cambia a menu aperto: si aspetta la fine del passaggio, poi si agisce")
    def intermedio(nome):
        w = apri(a1=dict(stato="fermo", arresto=1500), a2=dict(stato="avviato", avvio=1500))
        w.su("a1")
        w.menu_poi(START, lambda: w.rileggi(a1=dict(stato="smette", arresto=1500, forza=1), a2=dict(avvio=1500)))
        uno = w.esito()[1]
        s1 = aspetta(lambda: cella(w, STATO) == "Avviato", 2)
        aspetta(lambda: not avviso(w), 6)
        w.su("a2")
        w.menu_poi(STOP, lambda: w.rileggi(a1=dict(), a2=dict(stato="parte", avvio=1500, forza=1)))
        due = w.esito()[1]
        s2 = aspetta(lambda: cella(w, STATO) == "Fermo", 2)
        ok(nome, uno == P + "a1 avviato" and s1 and due == P + "a2 fermato" and s2, (uno, s1, due, s2))

    @caso("in avvio o in arresto a menu aperto, e la tabella lo sa: l'avviso lo dice e non si chiede niente")
    def in_corso(nome):
        w = apri(a1=dict(stato="fermo"))
        w.su("a1")
        visti = []
        for cmd, stato, riga in ((START, "parte", "Avvio…"), (STOP, "smette", "Arresto…")):
            if cmd == STOP:
                w.rileggi(a1=dict(stato="avviato", forza=1))
                aspetta(lambda: cella(w, STATO) == "Avviato", 3)
                aspetta(lambda: not avviso(w), 6)

            def cambia():
                w.chiedi(52, 0)
                w.rileggi(a1=dict(stato=stato, avvio=4000, arresto=4000, forza=1))
                aspetta(lambda: cella(w, STATO) == riga, 3)
            w.menu_poi(cmd, cambia)
            visti.append((w.esito(3)[1], cella(w, STATO) == riga))
        ok(nome, visti == [("È in corso un avvio o un arresto", True)] * 2 and w.chiesto() == [], (visti, w.chiesto()))

    @caso("tolto a menu aperto: «non c'è più»")
    def tolto(nome):
        w = apri(a1=dict(stato="avviato"), a2=dict())
        w.su("a1")
        w.menu_poi(STOP, lambda: w.rileggi(a2=dict()))
        testo = w.esito()[1]
        ok(nome, testo == P + "a1 non c'è più", testo)

    # --- più righe ------------------------------------------------------------------------------------------
    CATENA = dict(b1=dict(), b2=dict(dip="b1"), b3=dict(dip="b2"))

    def catena(stato, **altro):
        return {n: dict(k, stato=stato, arresto=300, avvio=300, **altro) for n, k in CATENA.items()}

    @caso("dipendenti scelti: in arresto prima loro, in avvio dopo")
    def dipendenti(nome):
        w = apri(**catena("avviato"))
        w.fai(STOP)
        uno, log1 = w.esito()[1], w.chiesto()
        aspetta(lambda: not avviso(w) and cella(w, STATO) == "Fermo", 6)
        w.fai(START)
        due, log2 = w.esito()[1], w.chiesto()[len(log1):]
        aspetta(lambda: not avviso(w) and cella(w, STATO) == "Avviato", 6)
        w.fai(RESTART)
        tre, log3 = w.esito()[1], w.chiesto()[len(log1) + len(log2):]
        giu, su = ["ferma b3", "ferma b2", "ferma b1"], ["avvia b1", "avvia b2", "avvia b3"]
        ok(nome, log1 == giu and log2 == su and log3 == giu + su and uno == "3 servizi fermati" and due == "3 servizi avviati" and tre == "3 servizi riavviati",
           (uno, log1, due, log2, tre, log3))

    @caso("dipendenti non scelti: Ferma e Riavvia non cambiano niente e dicono perché")
    def non_scelti(nome):
        w = apri(**catena("avviato"))
        w.fai(STOP, "b1")
        uno = w.esito()[1]
        aspetta(lambda: not avviso(w), 6)
        w.fai(RESTART, "b1")
        due = w.esito()[1]
        stati = [w.stato(n) for n in CATENA]
        ok(nome, "dipendono da lui" in uno and "dipendono da lui" in due and stati == ["Avviato"] * 3 and not any("avvia" in x for x in w.chiesto()),
           (uno, due, stati, w.chiesto()))

    @caso("Riavvia una catena con un dipendente Disabilitato: lui e la sua base restano avviati")
    def catena_disabilitata(nome):
        q = catena("avviato")
        q["b2"]["tipo"] = "disabilitato"
        w = apri(**q)
        w.fai(RESTART)
        testo = w.esito()[1]
        time.sleep(1.2)
        stati = [w.stato(n) for n in CATENA]
        ok(nome, stati == ["Avviato"] * 3 and "ferma b2" not in w.chiesto() and "disabilitato" in testo and "dipendono da lui" in testo and "b3 riavviato" in testo,
           (testo, stati, w.chiesto()))

    @caso("dipendenze in cerchio: l'azione non resta appesa, e dice perché non riesce")
    def cerchio(nome):
        w = apri(a1=dict(stato="avviato", dip="a2"), a2=dict(stato="avviato", dip="a1"))
        w.fai(RESTART)
        t, testo = w.esito()
        ok(nome, testo and t < 4 and "dipendono da lui" in testo and not any("avvia" in x for x in w.chiesto()), (t, testo, w.chiesto()))

    @caso("più righe con esiti diversi: l'avviso dice chi è riuscito e chi no, con ogni motivo")
    def diversi(nome):
        w = apri(a1=dict(), a2=dict(tipo="disabilitato"), a3=dict(cade=0, esce=1067), a4=dict(tipo="disabilitato"))
        w.fai(START)
        testo = w.esito()[1]
        ok(nome, P + "a1 avviato" in testo and "2 servizi non avviati" in testo and "disabilitato" in testo and "1067" in testo, testo)

    @caso("più righe: uno lento non ferma gli altri, e la sua riga è la sola ad aspettare")
    def uno_lento(nome):
        w = apri(a1=dict(stato="avviato", arresto=5000), a2=dict(stato="avviato", arresto=200))
        w.fai(STOP)
        t0 = time.monotonic()
        w.su("a2")
        due = aspetta(lambda: cella(w, STATO) == "Fermo", 3)
        quando = time.monotonic() - t0
        uno = w.stato("a1")
        ok(nome, due and quando < 2.5 and uno == "Arresto…" and w.esito()[1] == "2 servizi fermati", (due, quando, uno, avviso(w)))

    # --- [z]t chiuso a metà ----------------------------------------------------------------------------------
    def chiusura(w, secondi):
        """Chiede la chiusura: (la finestra si nasconde, [z]t è ancora vivo mezzo secondo dopo, quanto dura in tutto)."""
        t0 = time.monotonic()
        U.PostMessageW(w.h, 0x10, 0, 0)
        time.sleep(0.5)
        nascosta, vivo = not U.IsWindowVisible(w.h), w.p.poll() is None
        aspetta(lambda: w.p.poll() is not None, secondi)
        return nascosta, vivo, time.monotonic() - t0 if w.p.poll() is not None else None

    @caso("chiusura durante un riavvio: la finestra sparisce, il servizio riparte, poi [z]t esce")
    def chiuso_riavvia(nome):
        w = apri(a1=dict(stato="avviato", arresto=2000, avvio=500))
        w.fai(RESTART, "a1")
        time.sleep(0.3)
        n, vivo, t = chiusura(w, 8)
        ok(nome, n and vivo and t and 1.5 < t < 5 and w.chiesto() == ["ferma a1", "avvia a1"], (n, vivo, t, w.chiesto()))

    @caso("chiusura durante il riavvio di più servizi: quelli non ancora fermati non si fermano più")
    def chiuso_catena(nome):
        q = catena("avviato")
        del q["b3"]
        q["b2"]["arresto"] = 1500
        w = apri(**q)
        w.fai(RESTART)
        time.sleep(0.3)
        n, vivo, t = chiusura(w, 12)
        ok(nome, n and vivo and t and w.chiesto() == ["ferma b2", "avvia b2"], (n, vivo, t, w.chiesto()))

    @caso("chiusura durante un riavvio che non riesce: un avviso a comparsa, poi [z]t esce")
    def chiuso_fallito(nome):
        w = apri(a1=dict(stato="avviato", arresto=1200, poi="disabilitato"))
        w.fai(RESTART, "a1")
        da = os.path.getsize(LOG) if os.path.exists(LOG) else 0
        n, vivo, t = chiusura(w, 12)
        with open(LOG, "rb") as f:
            f.seek(da)
            reg = f.read().decode("utf-8", "replace")
        ok(nome, n and vivo and t and t > 3.5 and "chiuso con un'azione sui servizi non riuscita" in reg, (n, vivo, t, reg[-400:]))

    @caso("chiusura durante un arresto che non finisce: [z]t esce lo stesso, entro il massimo")
    def chiuso_massimo(nome):
        w = apri(20, a1=dict(stato="avviato", arresto=60000))  # 3 s, più i 4 dell'avviso a comparsa
        w.fai(RESTART, "a1")
        n, vivo, t = chiusura(w, 15)
        ok(nome, n and vivo and t and 2 < t < 10, (n, vivo, t))

    @caso("chiusura oltre il massimo: l'avviso conta anche chi era già rimasto fermo")
    def chiuso_massimo_fallito(nome):
        w = apri(20, a1=dict(stato="avviato", arresto=200, poi="disabilitato"), a2=dict(stato="avviato", arresto=60000))
        w.fai(RESTART)
        da = os.path.getsize(LOG) if os.path.exists(LOG) else 0
        n, vivo, t = chiusura(w, 15)
        with open(LOG, "rb") as f:
            f.seek(da)
            reg = [r for r in f.read().decode("utf-8", "replace").splitlines() if "chiuso con un'azione" in r]
        ok(nome, n and vivo and t and len(reg) == 1 and "2" in reg[0].split("(servizi)")[-1].split(), (n, vivo, t, reg))

    @caso("riaperto mentre aspetta di chiudersi: la finestra torna e resta")
    def riaperto(nome):
        w = apri(a1=dict(stato="avviato", arresto=3000))
        w.fai(RESTART, "a1")
        U.PostMessageW(w.h, 0x10, 0, 0)
        time.sleep(0.5)
        nascosta = not U.IsWindowVisible(w.h)
        altro = subprocess.Popen([ZT, "--avvio-prova=servizi", "--scala=1"])
        try:
            uscito = aspetta(lambda: altro.poll() is not None, 8)
        finally:
            if altro.poll() is None:
                altro.kill()  # avviato qui
        torna = aspetta(lambda: U.IsWindowVisible(w.h), 3)
        testo = aspetta(lambda: avviso(w), 6)
        time.sleep(1.0)
        ok(nome, nascosta and uscito and torna and w.p.poll() is None and testo == P + "a1 riavviato", (nascosta, uscito, torna, w.p.poll(), testo))

    @caso("riaperto dopo che il [z]t con i diritti l'ha chiuso: la fine dell'altro non vale «non è partito»")
    def riaperto_diritti(nome):
        w = apri(a1=dict(stato="avviato", arresto=14000))
        w.fai(RESTART, "a1")
        w.chiedi(82, 1)  # senza la richiesta di Windows
        p = w.chiedi(36)
        try:
            w.clic(p & 0xFFFF, p >> 16)
            nuovi = lambda: {t[1] for t in F["finestre"](("z-t-dev",))} - {w.p.pid}
            nascosta = aspetta(lambda: not U.IsWindowVisible(w.h), 5)
            altro = aspetta(nuovi, 9)  # ELEVATE_WAIT, poi si apre lo stesso
            U.ShowWindowAsync(w.h, 4)
            torna = aspetta(lambda: U.IsWindowVisible(w.h), 3)
            # Una richiesta nuova, con il thread di quella di prima che aspetta ancora: la sua fine non la tocca
            w.chiedi(82, 3)
            w.clic(p & 0xFFFF, p >> 16)
            B["chiudi_zt_di"](w.io)
            aspetta(lambda: not nuovi(), 3)
            detto = aspetta(lambda: "prima di aprirsi" in avviso(w), 1.5)
            w.clic(p & 0xFFFF, p >> 16)
            ancora = aspetta(lambda: "sta già partendo" in avviso(w), 1)
            ok(nome, nascosta and altro and torna and w.p.poll() is None and not detto, (nascosta, altro, torna, w.p.poll(), avviso(w)))
            ok(nome + ": la richiesta nuova resta la sua", ancora and aspetta(lambda: "non concessi" in avviso(w), 5), (ancora, avviso(w)))
        finally:
            B["chiudi_zt_di"](w.io)  # se il caso si è fermato prima

    # --- la configurazione letta scade -------------------------------------------------------------------------
    @caso("configurazione cambiata con la parte aperta: la riga la segue")
    def configurazione(nome):
        q = {"a%02d" % i: dict() for i in range(1, 26)}
        w = apri(**q)
        w.su("a25")
        prima = aspetta(lambda: cella(w, AVVIO), 5)
        q["a25"] = dict(tipo="disabilitato")
        w.rileggi(**q)
        dopo = aspetta(lambda: cella(w, AVVIO) == "Disabilitato", 6)
        ok(nome, prima == "Manuale" and dopo, (prima, cella(w, AVVIO)))

    @caso("tolto e ricreato con un altro avvio: la configurazione è quella nuova, subito")
    def ricreato(nome):
        q = {"a%02d" % i: dict() for i in range(1, 80)}
        w = apri(**q)
        w.su("a05")
        prima = aspetta(lambda: cella(w, AVVIO), 5)
        meno = dict(q)
        del meno["a05"]
        w.rileggi(**meno)
        aspetta(lambda: w.chiedi(53) == 1, 5)
        time.sleep(1.2)
        q["a05"] = dict(tipo="disabilitato", stato="avviato")
        w.rileggi(**q)
        aspetta(lambda: righe(w) >= 79, 4)
        time.sleep(1.2)
        filtra(w, "a05")
        w.tasto(HOME)
        dopo = aspetta(lambda: cella(w, AVVIO) == "Disabilitato", 1)
        ok(nome, prima == "Manuale" and dopo, (prima, cella(w, AVVIO), cella(w, CHIAVE)))

    # --- Vai al processo ---------------------------------------------------------------------------------------
    def vai(w):
        w.su("a1")
        voce(w, GOTO, None)
        time.sleep(0.4)
        return avviso(w)

    @caso("Vai al processo: ci va, e se non si vede dice il motivo vero")
    def vai_al_processo(nome):
        p = B["avvia"](PROVA, "dorme")
        w = apri(a1=dict(stato="avviato", pid=p.pid))
        testo = vai(w)
        ok(nome + ": c'è", w.chiedi(7) - 1 == p.pid and not testo, (w.chiedi(7) - 1, p.pid, testo))
        # il filtro
        w.testo("zqj-niente")
        time.sleep(0.5)
        w.con([CTRL], ord("2"))
        time.sleep(0.8)
        testo = vai(w)
        ok(nome + ": il filtro", testo == "Il filtro nasconde processo-prova.exe", testo)
        # finito
        w.tasto(ESC)
        p.termina()
        time.sleep(2.5)
        w.con([CTRL], ord("2"))
        time.sleep(0.8)
        testo = vai(w)
        ok(nome + ": finito", "non c'è più" in testo, testo)
        # non ancora letto
        w.con([CTRL], ord("2"))
        time.sleep(0.8)
        w.chiedi(52, 1)
        q = B["avvia"](PROVA, "dorme")
        w.rileggi(a1=dict(stato="avviato", pid=q.pid, forza=1))
        aspetta(lambda: cella(w, D["SC_PID"]) == str(q.pid), 4)
        testo = vai(w)
        w.chiedi(52, 0)
        ok(nome + ": non ancora letto", "non è ancora" in testo, testo)

    @caso("gruppo chiuso: Vai al processo e il collegamento al padre dicono il gruppo, non il filtro")
    def gruppo_chiuso(nome):
        padre = B["avvia"](PROVA, "padre", COPIA)
        figlio = B["discendenti_copia"](padre)
        scrivi(C["IMPOSTAZIONI"].replace("gruppo=nessuno", "gruppo=app").replace("dettaglio=0", "dettaglio=1"))
        w = apri(a1=dict(stato="avviato", pid=padre.pid))
        w.con([CTRL], ord("1"))
        time.sleep(0.8)
        w.testo("processo-prova")
        time.sleep(1.5)
        for g in range(2):  # si chiude il gruppo che nasconde il padre
            x = w.chiedi(32, g)
            w.lontano()
            w.clic(x & 0xFFFF, x >> 16)
            time.sleep(0.8)
            if w.chiedi(35, padre.pid) == 1:
                break
            w.lontano()
            w.clic(x & 0xFFFF, x >> 16)
            time.sleep(0.8)
        if w.chiedi(35, padre.pid) != 1 or w.chiedi(35, figlio.pid) != 2:
            raise Fermo("il gruppo del padre non è chiuso, o lo è anche quello del figlio: %d righe" % righe(w))
        w.tasto(HOME)
        link = aspetta(lambda: w.chiedi(7) - 1 == figlio.pid and w.chiedi(54, 0), 4)
        w.clic(link & 0xFFFF, link >> 16)
        time.sleep(0.4)
        uno = avviso(w)
        w.con([CTRL], ord("2"))
        time.sleep(0.8)
        aspetta(lambda: not avviso(w), 6)
        due = vai(w)
        ok(nome, "gruppo chiuso" in uno and "processo-prova.exe" in uno and due == uno, (uno, due))

    # --- il cambio di parte ----------------------------------------------------------------------------------------
    @caso("cambio di parte: lo scorrimento torna com'era, anche col cursore fuori vista")
    def scorrimento(nome):
        w = apri(**{"a%02d" % i: dict() for i in range(1, 80)})
        w.tasto(HOME)
        pt = W_POINT(700, 500)
        U.ClientToScreen(w.h, ctypes.byref(pt))
        for _ in range(4):
            w.post(0x20A, (-120 & 0xFFFF) << 16, F["lp"](pt.x, pt.y))
            time.sleep(0.1)
        time.sleep(0.8)
        prima = w.chiedi(61) - 1
        w.con([CTRL], ord("1"))
        time.sleep(1.5)
        w.con([CTRL], ord("2"))
        time.sleep(0.8)
        ok(nome, prima > 0 and w.chiedi(61) - 1 == prima, (prima, w.chiedi(61) - 1))

    W_POINT = B["W"].POINT
    COPIA = os.path.join(B["BUILD"], "processo-prova-zqj.exe")  # un altro nome, che il filtro trova insieme al padre

    def discendenti_copia(padre):
        fine = time.monotonic() + 6
        while time.monotonic() < fine:
            for pid in B["figli_di"](padre.pid):
                q = B["Proc"].apri(pid)
                if q and q.immagine().lower() == COPIA.lower():
                    return q
            time.sleep(0.1)
        raise Fermo("il figlio non è nato")
    B["discendenti_copia"] = discendenti_copia

    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")

    def scrivi(testo):
        open(imp, "w", encoding="utf-8", newline="\r\n").write(testo)

    scelti = [c for c in casi if not voluti or any(v in c[0].casefold() for v in voluti)]
    if not scelti:
        sys.exit("nessun caso. I casi:\n  " + "\n  ".join(c[0] for c in casi))
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    try:
        shutil.copyfile(PROVA, COPIA)
        for nome, fn in scelti:
            scrivi(C["IMPOSTAZIONI"] + "servizi_colonne=servizio_stato,servizio_avvio,servizio_pid,servizio_breve\n")
            st["dir"] = tempfile.mkdtemp(prefix="zt-servizi-")
            try:
                fn(nome)
            except Fermo as e:
                ok(nome, False, "FERMO: %s" % e)
            finally:
                if st["w"]:
                    st["w"].chiudi()
                    st["w"] = None
                B["chiudi_tutti"]()
                shutil.rmtree(st["dir"], ignore_errors=True)
    finally:
        time.sleep(0.3)
        for _ in range(20):
            try:
                os.remove(COPIA)
                break
            except FileNotFoundError:
                break
            except OSError:
                time.sleep(0.2)
        if prima is None:
            if os.path.exists(imp):
                os.remove(imp)
        else:
            open(imp, "wb").write(prima)
    print("%d esiti, %d falliti" % (len(esiti), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
