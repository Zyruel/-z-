# [z]t — una colonna di numeri si vede con il numero e l'unità interi, o non si vede (DESIGN [z]t §4; il minimo per
# colonna del motore, TableLayout::colMin). Per ogni tabella (Processi, Servizi, App di avvio), scala (100, 125, 175%) e
# carattere (il più piccolo, il predefinito, il più grande), con la barra laterale aperta e chiusa, e nei Processi anche
# il pannello di dettaglio (nelle altre parti non c'è), la finestra si stringe dalla larghezza massima alla minima e si riallarga. A ogni larghezza:
#   - nelle colonne di numeri e date che si vedono ci stanno il testo più lungo possibile e quelli veri della vista;
#   - le colonne che si vedono sono quelle attese, calcolate qui: cedono nell'ordine di [z]t, con un filtro per ultime;
#   - insieme non superano lo spazio che lasciano al Nome; riallargando tornano uguali.
# Poi i casi: la colonna ordinata, filtrata, raggruppata o stretta a mano, il bordo trascinato e col doppio clic, il
# menu delle colonne.
#
# Solo messaggi alla finestra di prova: niente mouse né tastiera veri, nessuna azione sui processi.
# Uso (da Bash, nella cartella del progetto), con build\z-t-dev.exe compilato e nessuna sua finestra aperta:
#   python -I -X utf8 prove\zt-colonne-prova.py [--caso <testo>]… [--scala <1|1.25|1.75>]…
# impostazioni.txt di z-t-dev viene sostituito per la prova e poi rimesso. Esce con 1 se un caso non torna.
import ctypes, math, os, runpy, subprocess, sys, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")  # la finestra, i tasti, le domande
F, U, ZT, lp = B["F"], B["U"], B["ZT"], B["C"]["lp"]
sys.stdout.reconfigure(encoding="utf-8")

LARGA = 1900
CTRL, ALT, ESC, ENTER, DOWN = 0x11, 0x12, 27, 13, 40
COL_MIN, PAD_X, WIN_MIN, WIN_H = 48, 12, 420, 760
SCALE, CARATTERI = (1.0, 1.25, 1.75), (10, 13, 24)
# Le domande alla build di prova (input.cpp, devAsk)
SPAZIO, LUNGO, VERI, NOTA, PUNTO, STATO = 40, 41, 42, 43, 44, 45

# Le tabelle: colonna -> (chiave, 1 un numero o una data, allineata a destra), e l'ordine in cui cedono. Scritti qui e
# non letti dal programma: se cambiano in app.h la prova lo dice
PROCESSI = dict(
    parte=1, chiave="colonne",
    colonne={1: ("pid", 1, 1), 2: ("cpu", 1, 1), 3: ("memoria", 1, 1), 4: ("io", 1, 1), 5: ("descrizione", 0, 0), 6: ("utente", 0, 0),
             7: ("comando", 0, 0), 8: ("percorso", 0, 0), 9: ("avviato", 1, 0), 10: ("thread", 1, 1), 11: ("handle", 1, 1),
             12: ("priorita", 0, 0), 13: ("commit", 1, 1), 14: ("connessioni", 1, 1), 15: ("servizi", 0, 0), 16: ("tipo", 0, 0)},
    cede=[7, 8, 15, 5, 9, 6, 16, 12, 14, 11, 10, 13, 1, 4, 3, 2])
SERVIZI = dict(
    parte=2, chiave="servizi_colonne",
    colonne={1: ("servizio_stato", 0, 0), 2: ("servizio_avvio", 0, 0), 3: ("servizio_pid", 1, 1), 4: ("servizio_breve", 0, 0),
             5: ("servizio_descrizione", 0, 0), 6: ("servizio_account", 0, 0), 7: ("servizio_percorso", 0, 0)},
    cede=[7, 5, 6, 4, 3, 2, 1])
AVVIO = dict(
    parte=3, chiave="avvio_colonne",
    colonne={1: ("avvio_editore", 0, 0), 2: ("avvio_dove", 0, 0), 3: ("avvio_stato", 0, 0), 4: ("avvio_comando", 0, 0)},
    cede=[4, 1, 2, 3])
PID, CPU, MEM, IO, TIPO = 1, 2, 3, 4, 16
SOLITE = {PID, CPU, MEM, IO, TIPO}  # quelle di predefinito più Tipo: il caso del difetto


class Finestra(B["Finestra"]):
    def __init__(self, scala, righe):
        scrivi(righe)
        si = subprocess.STARTUPINFO()
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE
        self.scala, self.ultimo_clic = scala, 0
        self.p = subprocess.Popen([ZT, "--avvio-prova=colonne", "--scala=%g" % scala], startupinfo=si)
        self.h = None
        for _ in range(100):
            time.sleep(0.05)
            mie = [t for t in F["finestre"](("z-t-dev",)) if t[1] == self.p.pid]
            if mie:
                self.h = mie[0][0]
                break
        if not self.h:
            self.p.kill()
            sys.exit("la finestra di prova non è partita")
        self.msg = U.RegisterWindowMessageW("z-t-dev.prova-chiede")
        U.ShowWindow(self.h, 4)  # SW_SHOWNOACTIVATE
        try:
            self.larga(1400)
            if not self.aspetta(lambda: self.chiedi(30) > 20):  # le righe della vista + 1
                raise B["Fermo"]("i processi non sono arrivati")
        except B["Fermo"]:
            self.chiudi()
            raise

    def aspetta(self, fn, secondi=8.0):
        fine = time.monotonic() + secondi
        while True:
            v = fn()
            if v or time.monotonic() > fine:
                return v
            time.sleep(0.05)

    def larga(self, w):
        """La finestra larga w px a scala 100%, sotto le altre. WM_SIZE è mandato: al ritorno la disposizione è fatta."""
        U.SetWindowPos(self.h, W.HWND(1), 40, 40, int(w * self.scala), int(WIN_H * self.scala), 0x0010)
        r = W.RECT()
        U.GetWindowRect(self.h, ctypes.byref(r))
        if r.right - r.left != int(w * self.scala):  # limitata da Windows: la prova misurerebbe sempre la stessa
            raise B["Fermo"]("la finestra è larga %d, non %d" % (r.right - r.left, int(w * self.scala)))

    def spazi(self, t):
        """Lo spazio per il testo di ogni colonna che si vede, in px veri."""
        return {c: s - 1 for c in t["colonne"] if (s := self.chiedi(SPAZIO, c))}

    def stato(self, i):
        return self.chiedi(STATO, i) - 100000  # può essere negativo

    def clic_in(self, p, destro=False):
        if not p:
            raise B["Fermo"]("il punto da cliccare non si vede")
        (self.destro if destro else self.clic)(p & 0xFFFF, p >> 16)
        time.sleep(0.1)


IMP = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")


def scrivi(righe):
    """Le impostazioni della prova: quelle comuni di zt-filtro-casella-prova.py con le righe date al posto delle loro."""
    nuove = dict(r.split("=", 1) for r in B["C"]["IMPOSTAZIONI"].strip().splitlines())
    nuove.update(righe)
    with open(IMP, "w", encoding="utf-8", newline="\r\n") as f:
        f.write("".join("%s=%s\n" % kv for kv in nuove.items()))


def colonne(t, quali=None):
    return {t["chiave"]: ",".join(t["colonne"][c][0] for c in (quali or t["colonne"]))}


def minimi(w, t, scelte=None):
    """Il minimo di ogni colonna in px veri: COL_MIN per i testi; per i numeri il testo più lungo possibile, misurato
    dal programma con le sue funzioni di scrittura, più il margine (due per le date, allineate a sinistra). scelte: le
    larghezze a mano (px a scala 100%), che valgono se sono più strette."""
    m, base = {}, math.floor(COL_MIN * w.scala)
    for c, (_, numero, destra) in t["colonne"].items():
        m[c] = base
        if numero:
            if (lungo := w.chiedi(LUNGO, c) - 1) <= 0:
                raise B["Fermo"]("la colonna %d non dice il suo testo più lungo" % c)
            m[c] = max(base, lungo + math.floor(PAD_X * w.scala) * (1 if destra else 2))
            if c in (scelte or {}):
                m[c] = min(m[c], max(base, math.floor(scelte[c] * w.scala)))
    return m


def attese(t, m, volute, spazio, filtrate=()):
    """Le colonne che devono restare: via nell'ordine in cui cedono, prima quelle senza filtro."""
    resta = set(volute)
    for giro in (False, True):
        for c in t["cede"]:
            if sum(m[x] for x in resta) <= spazio:
                break
            if c in resta and (giro or c not in filtrate):
                resta.discard(c)
    return resta


def guarda(w, t, m, volute, errori, dove, filtrate=(), a_mano=()):
    """I controlli a una larghezza; dà le colonne che si vedono con il loro spazio."""
    s = w.spazi(t)
    spazio = w.stato(0)
    if set(s) != (a := attese(t, m, volute, spazio, filtrate)):
        errori.append("%s: si vedono %s, attese %s (spazio %d)" % (dove, nomi(t, s), nomi(t, a), spazio))
    if s and w.stato(1) > spazio:
        errori.append("%s: le colonne sono larghe %d, lo spazio è %d" % (dove, w.stato(1), spazio))
    for c in s:
        if not t["colonne"][c][1] or c in a_mano:
            continue
        for che, q in (("il più lungo", LUNGO), ("della vista", VERI)):
            if (largo := w.chiedi(q, c) - 1) > s[c]:
                errori.append("%s: %s troncata, %s è largo %d e ha %d" % (dove, t["colonne"][c][0], che, largo, s[c]))
    return s


def nomi(t, cc):
    return ",".join(t["colonne"][c][0] for c in t["cede"] if c in cc) or "nessuna"


def strisciata(w, t, volute, errori, dove, passi=9, **k):
    """Dalla finestra larga alla minima e ritorno."""
    m = minimi(w, t, k.pop("scelte", None))
    largo = LARGA if len(volute) > 8 else 1300
    misure = [largo - (largo - WIN_MIN) * i / (passi - 1) for i in range(passi)]
    viste, spazi = [], []
    for x in misure:
        w.larga(x)
        viste.append(guarda(w, t, m, volute, errori, "%s, %d px" % (dove, x), **k))
        spazi.append(w.stato(0))
    for a, b, sa, sb in zip(viste, viste[1:], spazi, spazi[1:]):
        if sb <= sa and not set(b) <= set(a):  # se il pannello si chiude per la finestra stretta lo spazio cresce: può tornarne una
            errori.append("%s: stringendo ne è comparsa una, %s dopo %s" % (dove, nomi(t, b), nomi(t, a)))
    for x, prima in zip(misure[::-2], viste[::-2]):
        w.larga(x)
        if w.spazi(t) != prima:
            errori.append("%s, %d px: riallargando non torna com'era" % (dove, x))


def main():
    a, voluti, scale = sys.argv[1:], [], []
    while a:
        x = a.pop(0)
        if x not in ("--caso", "--scala") or not a:
            sys.exit(__doc__ or "uso: [--caso <testo>]… [--scala <n>]…")
        (voluti if x == "--caso" else scale).append(a.pop(0))
    scale = [float(x) for x in scale] or list(SCALE)
    if [t for t in F["finestre"](("z-t-dev",))]:
        sys.exit("c'è già una finestra di z-t-dev aperta: un'altra prova è in corso")
    casi, esiti = [], []

    def caso(nome):
        return lambda fn: casi.append((nome, fn))

    def ok(nome, errori):
        esiti.append(not errori)
        print(("ok    " if not errori else "MALE  ") + nome, flush=True)
        for e in errori[:6]:
            print("      " + e)
        if len(errori) > 6:
            print("      … e altri %d" % (len(errori) - 6))

    for scala in scale:
        for px in CARATTERI:
            def matrice(nome, scala=scala, px=px):
                errori = []
                for t, volute in ((PROCESSI, SOLITE), (PROCESSI, set(PROCESSI["colonne"]))):
                    righe = {"dimensione": px, "dettaglio": 1, **colonne(t, volute), **colonne(SERVIZI), **colonne(AVVIO)}
                    w = Finestra(scala, righe)
                    try:
                        for pannello, barra in ((1, 1), (1, 0), (0, 0), (0, 1)):
                            w.larga(LARGA)  # con tutte le colonne il pannello vuole più posto
                            if (w.stato(5) > 0) != bool(pannello):
                                w.con([ALT], ord("P"))
                            if w.stato(4) != barra:
                                w.con([CTRL], ord("B"))
                            if (w.stato(5), w.stato(4)) != (pannello, barra):
                                errori.append("pannello e barra non si sono messi a %d e %d" % (pannello, barra))
                            dove = "processi %d colonne, pannello %d, barra %d" % (len(volute), pannello, barra)
                            strisciata(w, t, volute, errori, dove)
                        if t is PROCESSI and volute is not SOLITE:
                            for altra in (SERVIZI, AVVIO):
                                w.con([CTRL], ord("0") + altra["parte"])
                                if altra is SERVIZI and not w.aspetta(lambda: w.chiedi(30) > 20):
                                    errori.append("i servizi non sono arrivati")
                                strisciata(w, altra, set(altra["colonne"]), errori, altra["chiave"] + ", barra 1")
                                w.con([CTRL], ord("B"))
                                strisciata(w, altra, set(altra["colonne"]), errori, altra["chiave"] + ", barra 0")
                                w.con([CTRL], ord("B"))
                    finally:
                        w.chiudi()
                ok(nome, errori)
            casi.append(("tutte le tabelle a %g%%, carattere %d: numeri interi o nascosti" % (scala * 100, px), matrice))

    def con_finestra(nome, righe, fn):
        for scala in scale:
            errori = []
            w = Finestra(scala, righe)
            try:
                fn(w, errori)
            except B["Fermo"] as e:
                errori.append("FERMO: %s" % e)
            finally:
                w.chiudi()
            ok("%s (%g%%)" % (nome, scala * 100), errori)

    def stringi_finche(w, c):
        """La prima larghezza, dalla grande alla piccola, a cui la colonna c non si vede."""
        for x in range(1300, WIN_MIN - 1, -20):
            w.larga(x)
            if not w.chiedi(SPAZIO, c):
                return x
        raise B["Fermo"]("la colonna %d si vede a ogni larghezza" % c)

    @caso("la colonna ordinata che si nasconde: l'ordine resta, la freccia va al Nome e torna")
    def ordinata(nome):
        def fn(w, errori):
            if (w.stato(2), w.stato(3)) != (MEM, MEM):
                errori.append("all'inizio freccia %d e ordine %d" % (w.stato(2), w.stato(3)))
            stringi_finche(w, MEM)
            if (w.stato(2), w.stato(3)) != (0, MEM):
                errori.append("nascosta: freccia %d e ordine %d" % (w.stato(2), w.stato(3)))
            w.larga(1300)
            if (w.stato(2), w.stato(3)) != (MEM, MEM):
                errori.append("tornata: freccia %d e ordine %d" % (w.stato(2), w.stato(3)))
        con_finestra(nome, {"dimensione": 24, "ordine": "memoria", "ordine_decrescente": 1, **colonne(PROCESSI, SOLITE)}, fn)

    @caso("la colonna filtrata cede per ultima, e tolto il filtro come le altre")
    def filtrata(nome):
        def fn(w, errori):
            w.larga(1300)
            w.aspetta(lambda: w.chiedi(14, 3))
            w.clic_in(w.chiedi(33, TIPO))
            w.tasto(DOWN)
            w.tasto(DOWN)
            w.tasto(ENTER)  # il primo valore dopo «Tutti»
            w.tasto(ESC)
            strisciata(w, PROCESSI, SOLITE, errori, "con il filtro su Tipo", filtrate={TIPO})
            stretta = next((x for x in range(1300, WIN_MIN - 1, -20) if (w.larga(x), set(w.spazi(PROCESSI)) == {TIPO})[1]), None)
            if stretta is None:
                errori.append("Tipo non resta mai da sola")
            w.tasto(ESC)  # toglie il filtro: la colonna cede subito, senza ridimensionare
            m = minimi(w, PROCESSI)
            guarda(w, PROCESSI, m, SOLITE, errori, "tolto il filtro")
            if stretta is not None and w.chiedi(SPAZIO, TIPO):
                errori.append("tolto il filtro Tipo resta")
        con_finestra(nome, colonne(PROCESSI, SOLITE), fn)

    @caso("raggruppata: i totali dei gruppi interi, i gruppi restano con la loro colonna nascosta")
    def raggruppata(nome):
        def fn(w, errori):
            w.aspetta(lambda: w.stato(6) > 0)
            gruppi = w.stato(6)
            strisciata(w, PROCESSI, SOLITE, errori, "gruppo Tipo")
            stringi_finche(w, TIPO)
            if not gruppi or w.stato(6) != gruppi:
                errori.append("i gruppi erano %d, ora %d" % (gruppi, w.stato(6)))
        con_finestra(nome, {"gruppo": "tipo", **colonne(PROCESSI, SOLITE)}, fn)

    @caso("stretta a mano: la scelta resta, e non fa nascondere prima le altre")
    def a_mano(nome):
        scelte = {MEM: 50, IO: 200}
        def fn(w, errori):
            w.larga(1300)
            if (largo := w.chiedi(SPAZIO, MEM) - 1) > 50 * w.scala:
                errori.append("Memoria a 50 px ne mostra %d" % largo)
            strisciata(w, PROCESSI, SOLITE, errori, "Memoria a 50, I/O a 200", scelte=scelte, a_mano={MEM})
        con_finestra(nome, {"colonna_memoria": 50, "colonna_io": 200, **colonne(PROCESSI, SOLITE)}, fn)

    @caso("il bordo trascinato: si stringe sotto il minimo e resta, Esc rimette la larghezza di prima")
    def trascinata(nome):
        def fn(w, errori):
            w.larga(1300)
            def trascina(dx, esc=False):
                p = w.chiedi(PUNTO, MEM)
                x, y = p & 0xFFFF, p >> 16
                w.post(0x200, 0, p)
                w.post(0x201, 1, p)
                w.post(0x200, 1, lp(x + dx, y))
                time.sleep(0.1)
                if esc:
                    w.tasto(ESC)
                w.post(0x202, 0, lp(x + dx, y))
                time.sleep(0.2)
                return w.chiedi(SPAZIO, MEM)
            prima = w.chiedi(SPAZIO, MEM)
            if trascina(int(25 * w.scala), esc=True) != prima:
                errori.append("dopo Esc non torna com'era")
            dopo = trascina(int(25 * w.scala))
            if not dopo or dopo != prima - int(25 * w.scala):
                errori.append("prima %d, stretta di %d dà %d" % (prima, int(25 * w.scala), dopo))
            strisciata(w, PROCESSI, SOLITE, errori, "Memoria trascinata", a_mano={MEM}, scelte={MEM: (dopo - 1 + math.floor(PAD_X * w.scala)) / w.scala})
        con_finestra(nome, colonne(PROCESSI, SOLITE), fn)

    @caso("chiuso e riaperto: una colonna e il pannello di dettaglio trascinati hanno gli stessi pixel")
    def riaperta(nome):
        misure = lambda w: (w.chiedi(SPAZIO, MEM), w.chiedi(16, 1))  # la colonna Memoria, il pannello
        for scala in scale:
            errori, righe, attesa = [], {"dettaglio": 1, **colonne(PROCESSI, SOLITE)}, None
            for giro in range(3):
                w = Finestra(scala, righe)
                try:
                    w.larga(1700)
                    if attesa and misure(w) != attesa:
                        errori.append("riaperto: %s, erano %s" % (misure(w), attesa))
                    for p, dx in ((w.chiedi(PUNTO, MEM), 11), (w.chiedi(16, 0), -7)):
                        x, y = p & 0xFFFF, p >> 16
                        w.post(0x200, 0, p)
                        w.post(0x201, 1, p)
                        w.post(0x200, 1, lp(x + dx, y))
                        time.sleep(0.1)
                        w.post(0x202, 0, lp(x + dx, y))
                        time.sleep(0.3)
                    prima, attesa = attesa, misure(w)
                    if attesa == prima or not all(attesa):
                        errori.append("il trascinamento non ha cambiato niente: %s" % (attesa,))
                except B["Fermo"] as e:
                    errori.append("FERMO: %s" % e)
                finally:
                    w.chiudi()
                with open(IMP, encoding="utf-8") as f:
                    righe = dict(r.split("=", 1) for r in f.read().splitlines() if "=" in r)
            ok("%s (%g%%)" % (nome, scala * 100), errori)

    @caso("trascinata proprio sulla larghezza predefinita: segue il mouse anche lì, e riapre uguale")
    def sulla_predefinita(nome):
        for scala in scale:
            errori, righe = [], {"dimensione": 24, "colonna_memoria": 90, **colonne(PROCESSI, SOLITE)}  # il numero chiede più della predefinita
            w = Finestra(scala, righe)
            try:
                w.larga(1900)
                p = w.chiedi(PUNTO, MEM)
                x, y = p & 0xFFFF, p >> 16
                w.post(0x200, 0, p)
                w.post(0x201, 1, p)
                visti = []
                for dx in range(0, int(45 * scala)):
                    w.post(0x200, 1, lp(x + dx, y))
                    time.sleep(0.03)
                    visti.append(w.chiedi(SPAZIO, MEM))
                salti = [(i, a, b) for i, (a, b) in enumerate(zip(visti, visti[1:])) if b != a - 1 and b > 1 and b != visti[-1]]
                if salti or len(set(visti)) < 20 * scala:
                    errori.append("non segue il mouse: %s, da %s a %s" % (salti[:4], visti[0], visti[-1]))
            except B["Fermo"] as e:
                errori.append("FERMO: %s" % e)
            finally:
                w.chiudi()
            ok("%s (%g%%)" % (nome, scala * 100), errori)

    @caso("il bordo trascinato torna indietro anche se intanto è ricomparsa un'altra colonna")
    def ricomparsa(nome):
        def fn(w, errori):
            stringi_finche(w, PID)
            prima, p = w.chiedi(SPAZIO, MEM), w.chiedi(PUNTO, MEM)
            x, y = p & 0xFFFF, p >> 16
            w.post(0x200, 0, p)
            w.post(0x201, 1, p)
            w.post(0x200, 1, lp(x + int(40 * w.scala), y))
            time.sleep(0.1)
            if not w.chiedi(SPAZIO, PID):
                errori.append("stringendo Memoria il PID non ricompare: il caso non prova niente")
            w.post(0x200, 1, lp(x + 1, y))  # non al punto di partenza, che rimette la scelta di prima
            time.sleep(0.1)
            if (dopo := w.chiedi(SPAZIO, MEM)) != prima - 1 or w.chiedi(SPAZIO, PID):
                errori.append("Memoria era %d, tornando indietro di tutto meno un pixel è %d" % (prima, dopo))
            w.tasto(ESC)
            w.post(0x202, 0, lp(x + 1, y))
            time.sleep(0.1)
            if w.chiedi(SPAZIO, MEM) != prima:
                errori.append("dopo Esc non torna com'era")
        con_finestra(nome, colonne(PROCESSI, SOLITE), fn)

    @caso("il doppio clic sul bordo: un numero ha sempre il posto del suo testo più lungo, anche coi gruppi")
    def doppio_clic(nome):
        volute = SOLITE | {9, 14}  # anche Avviato, una data a sinistra, e Connessioni, quasi sempre vuota
        def fn(w, errori):
            if not w.aspetta(lambda: w.stato(6) > 0):
                errori.append("i gruppi non sono arrivati")
            w.larga(LARGA)
            for c in (IO, MEM, CPU, 14, 9):
                p = w.chiedi(PUNTO, c)
                w.lontano()
                w.doppio(p & 0xFFFF, p >> 16)
            strisciata(w, PROCESSI, volute, errori, "dopo il doppio clic")
            piccolo = w.chiedi(LUNGO, MEM)
            for _ in range(24 - 13):
                w.con([CTRL], 0xBB)  # Ctrl + : il carattere cresce
            if w.chiedi(LUNGO, MEM) < piccolo * 1.5:
                errori.append("il carattere non è cresciuto")
            strisciata(w, PROCESSI, volute, errori, "dopo il doppio clic, col carattere più grande")
        con_finestra(nome, {"gruppo": "tipo", **{"colonna_" + PROCESSI["colonne"][c][0]: 48 for c in (IO, MEM, CPU, 14, 9)},
                            **colonne(PROCESSI, volute)}, fn)

    @caso("il menu delle colonne: «non ci sta» su ciò che non si vedrebbe, e solo lì")
    def menu(nome):
        def fn(w, errori):
            m = minimi(w, PROCESSI)
            for x in (1900, 1100, 800, 600, WIN_MIN):
                w.larga(x)
                spazio = w.stato(0)
                w.clic_in(w.chiedi(PUNTO, 0), destro=True)
                if not w.chiedi(NOTA, PID):
                    raise B["Fermo"]("il menu delle colonne non si è aperto")
                for c in PROCESSI["colonne"]:
                    attesa = c not in attese(PROCESSI, m, SOLITE | {c}, spazio)
                    if (w.chiedi(NOTA, c) == 2) != attesa:
                        errori.append("%d px: %s, nota %s, attesa %s" % (x, PROCESSI["colonne"][c][0], not attesa, attesa))
                w.tasto(ESC)
        con_finestra(nome, colonne(PROCESSI, SOLITE), fn)

    @caso("resta solo il Nome: niente bordi né colonne, il menu dice «non ci sta» sui numeri")
    def solo_nome(nome):
        def fn(w, errori):
            w.larga(WIN_MIN)
            s = w.spazi(PROCESSI)
            spazio = w.stato(0)
            if spazio < min(v for c, v in minimi(w, PROCESSI).items() if c in (PID, CPU, MEM, IO)) and s:
                errori.append("con %d px si vedono %s" % (spazio, nomi(PROCESSI, s)))
            if not s:
                w.clic_in(w.chiedi(PUNTO, 0), destro=True)
                senza = [c for c in (PID, CPU, MEM, IO) if w.chiedi(NOTA, c) != 2]
                if senza:
                    errori.append("senza la nota: %s" % nomi(PROCESSI, senza))
                w.tasto(ESC)
            else:
                errori.append("alla larghezza minima si vedono ancora %s" % nomi(PROCESSI, s))
        con_finestra(nome, {"dimensione": 24, **colonne(PROCESSI, {PID, CPU, MEM, IO})}, fn)

    scelti = [c for c in casi if not voluti or any(v.casefold() in c[0].casefold() for v in voluti)]
    if not scelti:
        sys.exit("nessun caso contiene il testo. I casi:\n  " + "\n  ".join(c[0] for c in casi))
    os.makedirs(os.path.dirname(IMP), exist_ok=True)
    prima = open(IMP, "rb").read() if os.path.exists(IMP) else None
    t0 = time.monotonic()
    try:
        for nome, fn in scelti:
            try:
                fn(nome)
            except B["Fermo"] as e:
                ok(nome, ["FERMO: %s" % e])
    finally:
        if prima is None:
            if os.path.exists(IMP):
                os.remove(IMP)
        else:
            with open(IMP, "wb") as f:
                f.write(prima)
    print("%d prove, %d fallite, %.0f s" % (len(esiti), esiti.count(False), time.monotonic() - t0))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
