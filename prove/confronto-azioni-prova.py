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
import ctypes, os, runpy, shutil, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C = runpy.run_path(os.path.join(ROOT, "prove", "confronto-prova.py"), run_name="confronto")
Z = C["Z"]
Prova, Ferma, esito = Z["Prova"], Z["Ferma"], Z["esito"]
ALT, SHIFT, CTRL = Z["ALT"], Z["SHIFT"], Z["CTRL"]
VK_LEFT, VK_RIGHT, VK_RETURN, VK_HOME, VK_DOWN = 0x25, 0x27, 0x0D, 0x24, 0x28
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


def blocca(path):
    """Apre il file senza condividerlo: chi lo legge dopo (la copia della shell, anche da una condivisione di rete)
    riceve una violazione di condivisione. Dà la maniglia (CloseHandle la rilascia)"""
    import ctypes
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateFileW.restype = ctypes.c_void_p
    k.CreateFileW.argtypes = [ctypes.c_wchar_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p]
    h = k.CreateFileW(path, 0x80000000, 0, None, 3, 0x80, None)
    assert h and h != ctypes.c_void_p(-1).value, "il file non si apre"
    return k, h


def prova_rete(p, args):
    """Senza Cestino (le due cartelle sono viste come condivisione di rete, \\\\localhost\\c$): una «diversa» che non
    si riesce a copiare (l'origine è aperta senza condivisione) non deve far perdere la vecchia, e una che si copia
    la sostituisce, con l'avviso «senza Cestino»"""
    base = cartelle()
    assert base[1:3] == ":\\"
    unc = "\\\\localhost\\" + base[0] + "$" + base[2:]
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    w = C["due_riquadri"](p, unc)
    p.tasto(ord("C"), ALT)
    time.sleep(2.0)
    ok = True
    vecchio = info(os.path.join(a, "dimensione.txt"))
    k, h = blocca(os.path.join(b, "dimensione.txt"))
    try:
        p.tasto(ord("A"), CTRL)            # il riquadro destro (b) è l'attivo
        time.sleep(0.3)
        p.tasto(VK_LEFT, CTRL, ALT)        # Copia ←: dimensione.txt non si può leggere
        time.sleep(3.0)
        p.png(w, PNG + "-8-rete-bloccato.png")   # la shell chiede «File in uso» (Riprova, Ignora, Annulla)
        p.tasto(0x1B)                      # Esc: Annulla
        time.sleep(2.0)
    finally:
        k.CloseHandle(ctypes.c_void_p(h))
    ok &= esito("rete, origine bloccata: la vecchia dimensione.txt di a c'è ancora", info(os.path.join(a, "dimensione.txt")) == vecchio,
                str(info(os.path.join(a, "dimensione.txt"))) + " " + str(vecchio))
    ok &= esito("rete, origine bloccata: niente file temporanei rimasti in a", sorted(os.listdir(a)) == sorted(["uguale.txt", "dimensione.txt", "data.txt", "solo-in-a.txt", "solo-in-b.txt", "cartella-a", "conflitto", "sotto"]),
                str(sorted(os.listdir(a))))
    ok &= esito("rete, Annulla nella shell: data.txt (diversa) non è sostituita", info(os.path.join(a, "data.txt")) == (100, round(T)),
                str(info(os.path.join(a, "data.txt"))))
    # ora libera: la stessa copia sostituisce, senza Cestino
    time.sleep(0.5)
    p.tasto(VK_LEFT, CTRL, ALT)
    time.sleep(3.0)
    p.png(w, PNG + "-9-rete-libero.png")
    ok &= esito("rete: dimensione.txt di a ora è quello di b", vicini(info(os.path.join(a, "dimensione.txt")), info(os.path.join(b, "dimensione.txt"))),
                str(info(os.path.join(a, "dimensione.txt"))))
    ok &= esito("rete: niente file temporanei rimasti in a", sorted(os.listdir(a)) == sorted(["uguale.txt", "dimensione.txt", "data.txt", "solo-in-a.txt", "solo-in-b.txt", "cartella-a", "conflitto", "sotto"]),
                str(sorted(os.listdir(a))))
    return ok


def dialoghi(pid):
    """Le finestre di primo livello visibili del processo che non sono finestre di [z]f: la conferma della shell
    («eliminare definitivamente?») e la sua finestra di avanzamento. Dà [(hwnd, classe, titolo, [(classe, testo)…])]"""
    from ctypes import wintypes as W
    U = ctypes.windll.user32
    out = []
    cb_t = ctypes.WINFUNCTYPE(ctypes.c_bool, W.HWND, W.LPARAM)

    def testo(h):
        b = ctypes.create_unicode_buffer(512)
        U.GetWindowTextW(h, b, 512)
        return b.value

    def classe(h):
        b = ctypes.create_unicode_buffer(256)
        U.GetClassNameW(h, b, 256)
        return b.value

    def figli(h):
        r = []
        def f(c, _):
            r.append((classe(c), testo(c)))
            return True
        U.EnumChildWindows(h, cb_t(f), 0)
        return r

    def top(h, _):
        pp = W.DWORD()
        U.GetWindowThreadProcessId(h, ctypes.byref(pp))
        if pp.value == pid and U.IsWindowVisible(h) and not classe(h).startswith("z-f"):
            out.append((h, classe(h), testo(h), figli(h)))
        return True
    U.EnumWindows(cb_t(top), 0)
    return out


def rispondi(h, parole):
    """Preme il pulsante della finestra h il cui testo (senza &) comincia con una delle parole, con BM_CLICK.
    Dà il testo del pulsante premuto o None"""
    from ctypes import wintypes as W
    U = ctypes.windll.user32
    cb_t = ctypes.WINFUNCTYPE(ctypes.c_bool, W.HWND, W.LPARAM)
    trovato = []

    def f(c, _):
        b = ctypes.create_unicode_buffer(256)
        U.GetClassNameW(c, b, 256)
        if b.value != "Button":   # solo i pulsanti: «Eliminare questi 2 elementi…» è un testo, e comincia con «elimina»
            return True
        U.GetWindowTextW(c, b, 256)
        t = b.value.replace("&", "")
        if any(t.lower().startswith(x) for x in parole):
            trovato.append((c, t))
        return True
    U.EnumChildWindows(h, cb_t(f), 0)
    if not trovato:
        return None
    U.PostMessageW(trovato[0][0], 0xF5, 0, 0)   # BM_CLICK
    return trovato[0][1]


def prova_rete_conferma(p, args):
    """Senza Cestino (rete): la sostituzione di una «diversa» chiede la conferma della shell «eliminare
    definitivamente?», e solo lì. No: la vecchia resta e la nuova no (niente temporanei); Sì: sostituita, con
    l'avviso «senza Cestino». args[0] = la risposta («no» o «si»); senza, solo l'elenco dei dialoghi"""
    base = cartelle()
    assert base[1:3] == ":\\"
    unc = "\\\\localhost\\" + base[0] + "$" + base[2:]
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    w = C["due_riquadri"](p, unc)
    p.tasto(ord("C"), ALT)
    time.sleep(2.0)
    vecchio = info(os.path.join(a, "dimensione.txt"))
    p.tasto(ord("A"), CTRL)
    time.sleep(0.3)
    p.tasto(VK_LEFT, CTRL, ALT)            # Copia ←: dimensione.txt e data.txt sono «diverse» e vanno sostituite
    time.sleep(3.0)
    d = dialoghi(p.pid)
    for h, cl, t, fi in d:
        print("  dialogo %#x classe=%s titolo=%r figli=%s" % (h, cl, t, [x for x in fi if x[1]][:12]))
    p.png(w, PNG + "-14-rete-conferma.png")
    ok = esito("rete: la shell chiede la conferma prima di eliminare per sempre", len(d) > 0, "nessuna finestra della shell")
    risp = args[0] if args else ""
    if d and risp:
        parole = ("no", "annulla") if risp == "no" else ("sì", "si", "elimina", "yes")
        for h, cl, t, fi in d:
            print("  premuto:", rispondi(h, parole))
        time.sleep(3.0)
        # la shell può chiedere una volta per file: finché ci sono dialoghi si risponde
        for _ in range(4):
            d = dialoghi(p.pid)
            if not d: break
            for h, cl, t, fi in d: rispondi(h, parole)
            time.sleep(2.0)
    p.png(w, PNG + "-15-rete-dopo.png")
    nuovo = info(os.path.join(a, "dimensione.txt"))
    if risp == "no":
        ok &= esito("rete, «No»: dimensione.txt di a è ancora la vecchia", nuovo == vecchio, str(nuovo) + " " + str(vecchio))
        ok &= esito("rete, «No»: niente temporanei in a", sorted(os.listdir(a)) == sorted(["uguale.txt", "dimensione.txt", "data.txt", "solo-in-a.txt", "solo-in-b.txt", "cartella-a", "conflitto", "sotto"]), str(sorted(os.listdir(a))))
    elif risp == "si":
        ok &= esito("rete, «Sì»: dimensione.txt di a è quello di b", vicini(nuovo, info(os.path.join(b, "dimensione.txt"))), str(nuovo))
    return ok


def prova_sotto(p, args):
    """I due riquadri uno sopra l'altro (a sopra, b sotto): il verso delle frecce segue la posizione (→ da sopra a
    sotto, ← da sotto a sopra), e la voce del menu della lista dice ↓ e ↑"""
    base = cartelle()
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    Z["imposta_dati"]("anteprima=0")
    w = p.avvia(a, principale=True, altri=[])
    p.posa(w, 0, 1)
    C["porta_davanti"](p, w)
    p.davanti(w)
    time.sleep(0.3)
    p.tasto(VK_DOWN, ALT, SHIFT)           # Dividi in basso: il riquadro nuovo, attivo, è in base\a
    time.sleep(0.8)
    p.tasto(0x26, ALT)                     # su in base
    time.sleep(0.8)
    p.tasto(VK_DOWN)                       # "b"
    p.tasto(VK_RETURN)
    time.sleep(1.2)
    p.tasto(ord("L"), ALT)
    time.sleep(0.6)
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    p.png(w, PNG + "-10-sotto-prima.png")
    ok = True
    p.tasto(ord("A"), CTRL)                # il riquadro di sotto (b, attivo)
    time.sleep(0.3)
    p.tasto(VK_LEFT, CTRL, ALT)            # ←: da sotto a sopra, in a
    time.sleep(2.5)
    p.png(w, PNG + "-11-sotto-copia.png")
    ok &= esito("sotto: Copia ← porta solo-in-b.txt dal riquadro di sotto (b) a quello di sopra (a)", os.path.isfile(os.path.join(a, "solo-in-b.txt")))
    ok &= esito("sotto: b non è cambiata", not os.path.exists(os.path.join(b, "solo-in-a.txt")))
    p.tasto(ord("Z"), CTRL)
    time.sleep(2.5)
    ok &= esito("sotto: Annulla", not os.path.exists(os.path.join(a, "solo-in-b.txt")))
    p.tasto(VK_F6)                         # il riquadro di sopra
    time.sleep(0.6)
    p.tasto(ord("A"), CTRL)
    time.sleep(0.3)
    p.tasto(VK_RIGHT, CTRL, ALT)           # →: da sopra a sotto
    time.sleep(2.5)
    p.png(w, PNG + "-12-sotto-giu.png")
    ok &= esito("sotto: Copia → porta solo-in-a.txt dal riquadro di sopra (a) a quello di sotto (b)", os.path.isfile(os.path.join(b, "solo-in-a.txt")))
    # la voce del menu della lista, con un clic destro (messaggi alla finestra) su una riga del riquadro di sopra: dice ↓
    import subprocess
    fp = lambda *a: subprocess.run([sys.executable, "-I", "-X", "utf8", os.path.join(ROOT, "prove", "finestra-prova.py"), str(p.pid)] + [str(x) for x in a], check=False)
    fp("destro", 600, 190)
    time.sleep(0.8)
    fp("foto", PNG + "-13-sotto-menu.png")
    fp("tasto", "0x1B")
    return ok


PROVE = {"copia": prova_copia, "mancante": prova_mancante, "rete": prova_rete, "rete-conferma": prova_rete_conferma, "sotto": prova_sotto}


def main():
    args = sys.argv[1:]
    forza = "--forza" in args
    if forza: args.remove("--forza")
    if args and args[0] == "prepara":      # solo le cartelle finte, per le prove a messaggi (finestra-prova.py, PC in uso)
        print(cartelle())
        sys.exit(0)
    if not args or args[0] not in PROVE:
        sys.exit("uso: confronto-azioni-prova.py prepara|%s [--forza]" % "|".join(PROVE))
    p = Prova(os.environ.get("ZF_EXE"))   # ZF_EXE: un altro z-f-dev.exe (la build di prima, per il caso che fallisce)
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
