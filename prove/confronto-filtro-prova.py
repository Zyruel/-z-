# [z]f — prova a messaggi della finestra del confronto: il menu della lista con «Copia → nell'altro riquadro» in una sezione
# sua, e il filtro dello Stato con «Solo a sinistra» e «Solo a destra» (21/12/2026, beta.16). Nessun tasto e nessun mouse veri,
# la finestra resta dietro alle altre (come confronto-ordine-prova.py, di cui usa i dati: a e b con righe da un lato solo).
# Uso:  python -I -X utf8 prove\confronto-filtro-prova.py <prova> [--exe <file.exe>]
#   foto     la finestra del confronto, senza altro (per trovare le coordinate)
#   menu     il menu della lista sulla riga di un file del riquadro sinistro: foto, e la voce di copia tra due separatori
#   filtro   il menu del filtro dello Stato (imbuto della colonna di mezzo): foto con «Tutti», «Solo a sinistra», «Solo a
#            destra» e i loro conteggi; poi «Solo a sinistra» scelto: le sole righe di sinistra, in tutti e due i lati
#   gruppi   la lista raggruppata per Stato: i titoli «Solo a sinistra» e «Solo a destra»
# Le foto restano in ZF_PNG-filtro-*.png (o %TEMP%\filtro-*.png): `foto`, `filtro` e `gruppi` sono da guardare (l'ESITO dice solo
# che la finestra si è aperta e i comandi sono andati); `menu` verifica anche che la copia arrivi (ddd.txt in b).
# Coordinate per una finestra di 984 x 672 a 100%.
import os, runpy, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
O = runpy.run_path(os.path.join(ROOT, "prove", "confronto-ordine-prova.py"), run_name="ordine")
M = runpy.run_path(os.path.join(ROOT, "prove", "confronto-messaggi-prova.py"), run_name="messaggi")
Z, ProvaMsg, fp = M["Z"], M["ProvaMsg"], M["fp"]
Ferma, TEMP = Z["Ferma"], Z["TEMP"]
dati = O["dati"]
PNG = os.environ.get("ZF_PNG", os.path.join(TEMP, "filtro"))


class Finestra:
    def __init__(self, p):
        self.p, self.pid, self.ok = p, p.pid, True
        base = dati()
        p.avvia(os.path.join(base, "a"))
        self.pid = p.pid
        time.sleep(0.5)
        prima = set(p.finestre())
        fp(self.pid, "tasto", "0x43", "alt")      # Alt+C: «Vai a» per scegliere con quale cartella confrontare
        time.sleep(1.0)
        fp(self.pid, "testo", os.path.join(base, "b"))
        time.sleep(1.0)
        fp(self.pid, "tasto", "0x0D")
        for _ in range(40):
            time.sleep(0.25)
            nuove = [h for h in p.finestre() if h not in prima]
            if nuove: break
        else:
            raise Ferma("la finestra del confronto non compare")
        time.sleep(1.5)
        self.H = ("--hwnd", hex(nuove[0]))
        fp(self.pid, "dietro", *self.H)
        time.sleep(0.5)

    def foto(self, nome):
        f = "%s-%s.png" % (PNG, nome)
        os.makedirs(os.path.dirname(f), exist_ok=True)
        fp(self.pid, "foto", f, *self.H)
        print("foto:", f)
        return f

    def cmd(self, *a):
        r = fp(self.pid, *a, *self.H)
        time.sleep(0.8)
        return r

    def esito(self, nome, v):
        print("%s  %s" % ("ok    " if v else "FALLITA", nome))
        self.ok = self.ok and v


def prova_foto(w):
    w.foto("finestra")
    print(w.cmd("misura"))


def prova_menu(w):
    w.cmd("clic", 100, 215)                    # ddd.txt, solo a sinistra
    w.cmd("destro", 100, 215)
    w.foto("menu")
    w.cmd("clic", 200, 407)                    # «Copia → nell'altro riquadro»: ddd.txt arriva in b (la copia è un lavoro dei file)
    time.sleep(2.0)
    w.esito("la voce di copia del menu copia ddd.txt in b", os.path.isfile(os.path.join(TEMP, "confronto-ordine-dati", "b", "ddd.txt")))


def prova_filtro(w):
    w.cmd("muovi", 492, 85)
    w.cmd("clic", 492, 85)                     # l'imbuto della colonna di mezzo: il menu del filtro dello Stato
    w.foto("prima")
    w.cmd("clic", 568, 168)                    # «Solo a sinistra»: il menu resta aperto, la lista cambia subito
    w.foto("sinistra")
    w.cmd("clic", 568, 194)                    # anche «Solo a destra»
    w.foto("entrambi")
    w.cmd("clic", 568, 168)                    # tolto «Solo a sinistra»: resta solo la destra
    w.foto("destra")


def prova_gruppi(w):
    w.cmd("destro", 492, 85)                   # la colonna di mezzo: col tasto destro, solo i gruppi
    w.foto("gruppi-menu")
    w.cmd("clic", 560, 233)                    # Stato
    w.foto("gruppi")


PROVE = {"foto": prova_foto, "menu": prova_menu, "filtro": prova_filtro, "gruppi": prova_gruppi}


def main():
    args = sys.argv[1:]
    exe = None
    if "--exe" in args:
        i = args.index("--exe")
        exe = os.path.abspath(args[i + 1])
        del args[i:i + 2]
    if not args or args[0] not in PROVE:
        sys.exit("uso: confronto-filtro-prova.py %s [--exe file.exe]" % "|".join(PROVE))
    p = ProvaMsg(exe)
    if not os.path.exists(p.exe):
        sys.exit("non c'è %s" % p.exe)
    aperti = Z["processi"]("z-f-dev.exe")
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    Z["salva_dati"]()
    os.makedirs(Z["DATI"], exist_ok=True)
    ok = False
    try:
        w = Finestra(p)
        PROVE[args[0]](w)
        ok = w.ok
    except Ferma as e:
        print("fermata:", e)
    finally:
        p.chiudi_tutte()
        Z["rimetti_dati"]()
    reg = p.righe_registro()
    if reg:
        print("registro (%s), righe nuove:" % p.registro)
        for r in reg: print("  " + r)
    print("ESITO:", "tutto bene" if ok else "qualcosa non va")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
