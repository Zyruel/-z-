# [z]f — prova a schermo di Copia → e Copia ← del confronto: le voci selezionate di un riquadro
# vanno nell'altro, le "diverse" sostituiscono (la vecchia nel Cestino), si annulla e si ripete, la cartella che
# manca di fronte la crea la copia, un file di fronte a una cartella con lo stesso nome si salta. Senza lo
# strumento dello schermo: tasti veri alla finestra di prova (finestra-prova.py) e il disco guardato dal
# programma; le foto sono da guardare (avvisi, righe che tornano "uguali").
# Uso:  python -I -X utf8 prove\confronto-azioni-prova.py <prova> [--forza]
#   prepara    solo le cartelle di prova (a e b), senza aprire niente
#   copia     Copia ← dal riquadro destro (b) al sinistro (a), annulla, ripeti, annulla; poi Copia →
#              dal sinistro, annulla
#   mancante   la cartella di fronte non c'è ("manca"): la crea Copia →
# Regole di finestra-prova.py: PC fermo da 20 s, solo z-f-dev, chiusura per PID/HWND, dati salvati e rimessi.
import os, runpy, shutil, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C = runpy.run_path(os.path.join(ROOT, "prove", "confronto-prova.py"), run_name="confronto")
Z = C["Z"]
Prova, Ferma, esito = Z["Prova"], Z["Ferma"], Z["esito"]
ALT, SHIFT, CTRL = Z["ALT"], Z["SHIFT"], Z["CTRL"]
VK_LEFT, VK_RIGHT, VK_RETURN, VK_HOME = 0x25, 0x27, 0x0D, 0x24
VK_F6 = 0x75
TEMP = Z["TEMP"]
PNG = os.environ.get("ZF_PNG", os.path.join(TEMP, "confronto-azioni"))
scrivi = C["scrivi"]
T = time.time() - 86400 * 3


def cartelle():
    """base\\a e base\\b, rifatte: uguale, diverse (dimensione, data), solo da una parte, una cartella solo in a
    (con un file dentro), un nome che è cartella in a e file in b, una sottocartella uguale. Dà base"""
    base = os.path.join(TEMP, "confronto-azioni-dati")
    if os.path.isdir(base):
        assert os.path.basename(base) == "confronto-azioni-dati"
        shutil.rmtree(base)
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    scrivi(os.path.join(a, "uguale.txt"), b"x", 100, T)
    scrivi(os.path.join(b, "uguale.txt"), b"x", 100, T)
    scrivi(os.path.join(a, "dimensione.txt"), b"x", 100, T)
    scrivi(os.path.join(b, "dimensione.txt"), b"y", 250, T + 30)
    scrivi(os.path.join(a, "data.txt"), b"x", 100, T)
    scrivi(os.path.join(b, "data.txt"), b"y", 100, T + 600)
    scrivi(os.path.join(a, "solo-in-a.txt"), b"x", 10, T)
    scrivi(os.path.join(b, "solo-in-b.txt"), b"x", 10, T + 5)
    scrivi(os.path.join(a, "cartella-a", "dentro.txt"), b"x", 7, T)
    os.makedirs(os.path.join(a, "conflitto"), exist_ok=True)
    scrivi(os.path.join(b, "conflitto"), b"x", 4, T)
    for lato in (a, b):
        os.makedirs(os.path.join(lato, "sotto"), exist_ok=True)
    return base


def info(p):
    """(dimensione, data di modifica) o None"""
    try:
        s = os.stat(p)
        return (s.st_size, round(s.st_mtime))
    except OSError:
        return None


def vicini(x, y):
    return x is not None and y is not None and x[0] == y[0] and abs(x[1] - y[1]) <= 2


def prova_copia(p, args):
    base = cartelle()
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    w = C["due_riquadri"](p, base)
    p.tasto(ord("C"), ALT)                 # Confronta
    time.sleep(1.5)
    p.png(w, PNG + "-0-prima.png")
    ok = True
    ib0 = info(os.path.join(b, "dimensione.txt"))
    ib1 = info(os.path.join(b, "data.txt"))
    # --- Copia ←: il riquadro destro (b, attivo) nel sinistro (a)
    p.tasto(ord("A"), CTRL)                # tutto il riquadro destro
    time.sleep(0.3)
    p.tasto(VK_LEFT, CTRL, ALT)
    time.sleep(2.5)
    p.png(w, PNG + "-1-copia-sinistra.png")
    ok &= esito("Copia ←: solo-in-b.txt è arrivato in a", os.path.isfile(os.path.join(a, "solo-in-b.txt")))
    ok &= esito("Copia ←: dimensione.txt di a è quello di b, con la sua data di modifica",
                vicini(info(os.path.join(a, "dimensione.txt")), ib0), str(info(os.path.join(a, "dimensione.txt"))) + " " + str(ib0))
    ok &= esito("Copia ←: data.txt di a ha la data di b", vicini(info(os.path.join(a, "data.txt")), ib1))
    ok &= esito("Copia ←: «conflitto» (file in b) non prende il posto della cartella di a", os.path.isdir(os.path.join(a, "conflitto")))
    ok &= esito("Copia ←: niente nomi nuovi", sorted(os.listdir(a)) == sorted(["uguale.txt", "dimensione.txt", "data.txt", "solo-in-a.txt", "solo-in-b.txt", "cartella-a", "conflitto", "sotto"]),
                str(sorted(os.listdir(a))))
    ok &= esito("Copia ←: b non è cambiata", info(os.path.join(b, "dimensione.txt")) == ib0)
    # --- Annulla
    p.tasto(ord("Z"), CTRL)
    time.sleep(2.5)
    p.png(w, PNG + "-2-annulla.png")
    ok &= esito("Annulla: solo-in-b.txt non è più in a", not os.path.exists(os.path.join(a, "solo-in-b.txt")))
    ok &= esito("Annulla: dimensione.txt di a è tornato com'era", info(os.path.join(a, "dimensione.txt")) == (100, round(T)),
                str(info(os.path.join(a, "dimensione.txt"))))
    ok &= esito("Annulla: data.txt di a è tornato com'era", info(os.path.join(a, "data.txt")) == (100, round(T)))
    # --- Ripeti
    p.tasto(ord("Y"), CTRL)
    time.sleep(2.5)
    p.png(w, PNG + "-3-ripeti.png")
    ok &= esito("Ripeti: solo-in-b.txt è di nuovo in a", os.path.isfile(os.path.join(a, "solo-in-b.txt")))
    ok &= esito("Ripeti: dimensione.txt di a è quello di b", vicini(info(os.path.join(a, "dimensione.txt")), ib0))
    p.tasto(ord("Z"), CTRL)                # e di nuovo annullata: partenza pulita
    time.sleep(2.5)
    ok &= esito("Annulla dopo Ripeti: dimensione.txt di a è tornato com'era", info(os.path.join(a, "dimensione.txt")) == (100, round(T)))
    ok &= esito("Annulla dopo Ripeti: solo-in-b.txt non è in a", not os.path.exists(os.path.join(a, "solo-in-b.txt")))
    # --- Copia →: dal riquadro sinistro (a) al destro (b)
    p.tasto(VK_F6)                         # l'altro riquadro: il sinistro
    time.sleep(0.6)
    p.tasto(ord("A"), CTRL)
    time.sleep(0.3)
    ia0 = info(os.path.join(a, "dimensione.txt"))
    p.tasto(VK_RIGHT, CTRL, ALT)
    time.sleep(2.5)
    p.png(w, PNG + "-4-copia-destra.png")
    ok &= esito("Copia →: solo-in-a.txt è arrivato in b", os.path.isfile(os.path.join(b, "solo-in-a.txt")))
    ok &= esito("Copia →: la cartella solo-in-a ha preso tutto il suo contenuto", os.path.isfile(os.path.join(b, "cartella-a", "dentro.txt")))
    ok &= esito("Copia →: dimensione.txt di b è quello di a", vicini(info(os.path.join(b, "dimensione.txt")), ia0), str(info(os.path.join(b, "dimensione.txt"))))
    ok &= esito("Copia →: «conflitto» (cartella in a) non prende il posto del file di b", os.path.isfile(os.path.join(b, "conflitto")))
    p.tasto(ord("Z"), CTRL)
    time.sleep(2.5)
    p.png(w, PNG + "-5-annulla-destra.png")
    ok &= esito("Annulla: b com'era", info(os.path.join(b, "dimensione.txt")) == ib0 and not os.path.exists(os.path.join(b, "solo-in-a.txt")),
                str(sorted(os.listdir(b))))
    ok &= esito("Annulla: la cartella copiata è tornata nel Cestino", not os.path.exists(os.path.join(b, "cartella-a")))
    return ok


def prova_mancante(p, args):
    base = cartelle()
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    w = C["due_riquadri"](p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    p.tasto(VK_F6)                         # il riquadro sinistro
    time.sleep(0.6)
    p.tasto(VK_HOME)                       # la prima voce: la prima cartella, "cartella-a"
    time.sleep(0.3)
    p.tasto(VK_RETURN)                     # ci entra: di fronte b\cartella-a non c'è
    time.sleep(2.0)
    p.png(w, PNG + "-6-manca.png")
    ok = esito("la cartella di fronte non c'è ancora", not os.path.exists(os.path.join(b, "cartella-a")))
    p.tasto(ord("A"), CTRL)
    time.sleep(0.3)
    p.tasto(VK_RIGHT, CTRL, ALT)
    time.sleep(2.5)
    p.png(w, PNG + "-7-creata.png")
    ok &= esito("Copia →: la cartella è stata creata, col file", os.path.isfile(os.path.join(b, "cartella-a", "dentro.txt")))
    return ok


PROVE = {"copia": prova_copia, "mancante": prova_mancante}


def main():
    args = sys.argv[1:]
    forza = "--forza" in args
    if forza: args.remove("--forza")
    if args and args[0] == "prepara":      # solo le cartelle finte, per le prove a messaggi (finestra-prova.py, PC in uso)
        print(cartelle())
        sys.exit(0)
    if not args or args[0] not in PROVE:
        sys.exit("uso: confronto-azioni-prova.py prepara|%s [--forza]" % "|".join(PROVE))
    p = Prova()
    if not os.path.exists(p.exe):
        sys.exit("non c'è %s: prima cmd //c '.\\build.bat z-f dev'" % p.exe)
    aperti = Z["processi"]("z-f-dev.exe")
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    if not forza:
        s = Z["libero_s"]()
        if s < Z["LIBERO_S"]:
            sys.exit("il PC è fermo da %.0f s (servono %d): qualcuno lo usa" % (s, Z["LIBERO_S"]))
    Z["prepara_cartella"]()
    Z["salva_dati"]()
    os.makedirs(Z["DATI"], exist_ok=True)
    for n in ("schede.txt", "profili.txt"):
        with open(os.path.join(Z["DATI"], n), "w", encoding="utf-8", newline="") as t:
            t.write("")
    os.makedirs(os.path.dirname(PNG + "-x"), exist_ok=True)
    ok = False
    try:
        ok = PROVE[args[0]](p, args[1:])
    except Ferma as e:
        print("fermata:", e)
        import traceback
        traceback.print_exc()   # dove: tasto, davanti o clic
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
