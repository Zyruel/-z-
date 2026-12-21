# [z]f — prove del confronto (Copia → e ←, primo clic su un riquadro non attivo, gruppi per Stato) fatte SOLO con messaggi
# alla finestra: nessun tasto e nessun mouse veri, la finestra resta dietro alle altre. Per quando Zyruel usa il PC
# (le prove di confronto-azioni-prova.py e confronto-prova.py mandano tasti veri e vogliono la finestra davanti).
# Come: due riquadri collegati a base\a e base\b scritti in schede.txt (riapri_schede=1), Alt+C col messaggio
# WM_SYSKEYDOWN (finestra-prova.py tasto <vk> alt), i clic con finestra-prova.py, la copia dal menu della lista
# (clic destro sulla voce, poi la voce «Copia ←/→»), la conferma della shell trovata tra le finestre del processo e
# premuta con BM_CLICK. Il disco lo guarda il programma.
# Uso:  python -I -X utf8 prove\confronto-messaggi-prova.py <prova> [no|si] [--exe <file.exe>]
#   rete-conferma no|si   Copia ← da una condivisione di rete (\\localhost\c$, senza Cestino): la shell chiede
#                         «eliminare definitivamente?» prima di sostituire; no = la vecchia resta, si = sostituita
#   locale                lo stesso su un disco locale: nessuna finestra, la vecchia nel Cestino
#   grande no|si          lo stesso con un file troppo grande per il Cestino (sparso, 2 TB), su un disco locale
#   rete-elimina no|si    Canc su un file di rete: la shell chiede «eliminare definitivamente?»; no = resta, si = sparisce
#   locale-elimina        Canc su un disco locale: nessuna finestra, il file va nel Cestino
#   primo-clic            ordini diversi nei due riquadri: il primo clic sul riquadro non attivo (voce, intestazione)
#                         lo attiva e basta (la finestra dopo il clic è identica a quella dopo F6)
#   doppio-clic [stesso-ordine]   il doppio clic su una cartella del riquadro non attivo la apre (verifica: schede.txt)
#   gruppi-stato          i gruppi per Stato in ordine: Diversi, Solo a sinistra, Solo a destra, Non verificate, Uguali (foto; l'ordine
#                         dei valori è provato da confronto-stato-prova.cpp)
#   vedi                  solo la foto della finestra con le due cartelle collegate e il confronto acceso
# --exe: un altro z-f-dev.exe (la build di prima, per il caso che fallisce): build\prima\z-f-dev.exe
import ctypes, os, runpy, shutil, subprocess, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
Z = runpy.run_path(os.path.join(ROOT, "prove", "finestre-prova.py"), run_name="finestre")
A = runpy.run_path(os.path.join(ROOT, "prove", "confronto-azioni-prova.py"), run_name="azioni")
Prova, Ferma, esito = Z["Prova"], Z["Ferma"], Z["esito"]
TEMP, DATI = Z["TEMP"], Z["DATI"]
PNG = os.environ.get("ZF_PNG", os.path.join(TEMP, "messaggi"))
info, vicini, dialoghi, rispondi = A["info"], A["vicini"], A["dialoghi"], A["rispondi"]
FP = os.path.join(ROOT, "prove", "finestra-prova.py")
PREMI = os.path.join(ROOT, "prove", "premi-shell.ps1")


def premi(h, risp):
    """Risponde alla conferma della shell h: «Sì» o «No». I pulsanti di Windows con BM_CLICK, altrimenti (la conferma
    sta dentro la finestra di avanzamento) quelli di UI Automation. Dà il pulsante premuto o None"""
    t = A["rispondi"](h, ("no", "annulla") if risp == "no" else ("sì", "si", "elimina", "yes"))
    if t: return t
    nome = "No" if risp == "no" else "Sì"
    r = subprocess.run(["powershell", "-NoProfile", "-File", PREMI, str(h), "premi", nome], capture_output=True, text=True, encoding="cp850", errors="replace")
    return nome if r.returncode == 0 else None


def testi(h):
    r = subprocess.run(["powershell", "-NoProfile", "-File", PREMI, str(h), "elenco"], capture_output=True, text=True, encoding="cp850", errors="replace")
    return r.stdout


class ProvaMsg(Prova):
    """Come Prova, ma la finestra parte ridotta senza attivarsi e resta dietro: niente SetForegroundWindow, niente tasti veri"""
    def avvia(self, cartella=None, principale=True, altri=()):
        si = subprocess.STARTUPINFO()
        si.dwFlags |= 1          # STARTF_USESHOWWINDOW
        si.wShowWindow = 7       # SW_SHOWMINNOACTIVE
        args = [self.exe] + ([] if principale else ["--new-window"]) + list(altri) + ([cartella] if cartella else [])
        self.proc = subprocess.Popen(args, cwd=ROOT, startupinfo=si)
        self.pid = self.proc.pid
        for _ in range(200):
            time.sleep(0.05)
            if self.finestre():
                break
        else:
            raise Ferma("la prima finestra non compare")
        time.sleep(1.0)
        fp(self.pid, "dietro")   # com'era (non ridotta), sotto tutte le altre, senza attivarsi
        time.sleep(1.5)
        return self.finestre()[0]


def fp(pid, *a):
    """Un comando di finestra-prova.py; dà l'uscita"""
    r = subprocess.run([sys.executable, "-I", "-X", "utf8", FP, str(pid)] + [str(x) for x in a], capture_output=True, text=True, encoding="utf-8")
    return (r.stdout or "") + (r.stderr or "")


def alt(p, lettera):
    fp(p.pid, "tasto", hex(ord(lettera)), "alt")
    time.sleep(0.6)


def foto(p, nome):
    f = PNG + "-" + nome + ".png"
    os.makedirs(os.path.dirname(f), exist_ok=True)
    fp(p.pid, "foto", f)
    return f


def layout(base, a_dir="a", b_dir="b"):
    """schede.txt con due riquadri affiancati collegati a base\\a e base\\b, il destro attivo, e riapri_schede=1"""
    ra, rb = os.path.join(base, a_dir), os.path.join(base, b_dir)
    Z["imposta_dati"]("riapri_schede=1")
    Z["imposta_dati"]("anteprima=0")
    t = ("riquadri=A500 R R\r\nriquadro_attivo=2\r\nriquadro=1\r\nattiva=0\r\nscheda=%s|\r\nriquadro=2\r\nattiva=0\r\nscheda=%s|\r\n"
         "collegati=1|2|%s|%s\r\n" % (ra, rb, ra, rb))
    with open(os.path.join(DATI, "schede.txt"), "w", encoding="utf-8", newline="") as f:
        f.write(t)


def apri(p, base, unc=None):
    """La finestra con i due riquadri collegati (base o la sua forma di rete) e il confronto acceso. Dà la finestra"""
    layout(unc or base)
    w = p.avvia(None, principale=True)
    time.sleep(1.5)
    alt(p, "C")
    time.sleep(2.0)
    return w


def prova_vedi(p, args):
    base = A["cartelle"]()
    w = apri(p, base)
    f = foto(p, "vedi")
    print("foto:", f)
    print(fp(p.pid, "misura"))
    return True


def prova_menu(p, args):
    """Esplora: il menu della lista sulla voce dimensione.txt del riquadro destro"""
    base = A["cartelle"]()
    w = apri(p, base)
    fp(p.pid, "clic", 700, 189)
    time.sleep(0.4)
    fp(p.pid, "destro", 700, 189)
    time.sleep(0.8)
    print(foto(p, "menu"))
    return True


ELENCO = ["uguale.txt", "dimensione.txt", "data.txt", "solo-in-a.txt", "solo-in-b.txt", "cartella-a", "conflitto", "sotto"]
MENU_COPIA_SX = (500, 355)    # «Copia ← nell'altro riquadro» (sezione sua, tra Copia percorso e Rinomina) del menu aperto su una cartella (senza «Apri con…») in (700, 189); su un file è 26 px più in basso. Le prove che accendono il confronto con Alt+C sono da portare a «Confronta con…» (da-sistemare.md)


def copia_sinistra(p, riga_y=189):
    """Copia ← per la voce del riquadro destro alla riga riga_y: clic, clic destro, la voce di menu (messaggi)"""
    fp(p.pid, "clic", 700, riga_y)
    time.sleep(0.4)
    fp(p.pid, "destro", 700, riga_y)
    time.sleep(0.8)
    fp(p.pid, "clic", MENU_COPIA_SX[0], MENU_COPIA_SX[1] + riga_y - 189)


def prova_rete_conferma(p, args):
    """Senza Cestino (le due cartelle sono viste come condivisione di rete, \\\\localhost\\c$): la sostituzione di una
    «diversa» chiede la conferma della shell «eliminare definitivamente?» prima di eliminare la vecchia, e solo lì.
    args[0]: la risposta, no (la vecchia resta, la nuova no, niente temporanei) o si (sostituita, con l'avviso)"""
    risp = args[0] if args else "no"
    base = A["cartelle"]()
    assert base[1:3] == ":\\"
    unc = "\\\\localhost\\" + base[0] + "$" + base[2:]
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    w = apri(p, base, unc)
    vecchio = info(os.path.join(a, "dimensione.txt"))
    copia_sinistra(p)
    time.sleep(3.0)
    d = dialoghi(p.pid)
    for h, cl, t, fi in d:
        print("  finestra della shell %#x classe=%s titolo=%r figli=%s" % (h, cl, t, [x for x in fi if x[1]][:10]))
    foto(p, "rete-conferma-" + risp)
    ok = esito("rete: la shell chiede la conferma prima di eliminare per sempre", len(d) > 0, "nessuna finestra della shell")
    if d:
        for _ in range(4):
            for h, cl, t, fi in dialoghi(p.pid):
                print("  premuto:", premi(h, risp))
            time.sleep(0.6)
            foto(p, "rete-subito-" + risp)   # l'avviso («N non sostituiti», «senza Cestino») dura poco: subito dopo la risposta
            time.sleep(1.9)
            if not dialoghi(p.pid): break
    foto(p, "rete-dopo-" + risp)
    nuovo = info(os.path.join(a, "dimensione.txt"))
    ok &= esito("rete: niente temporanei (.z-nuovo) in a", not [n for n in os.listdir(a) if ".z-nuovo" in n], str(sorted(os.listdir(a))))
    if risp == "no":
        ok &= esito("rete, «No»: dimensione.txt di a è ancora la vecchia", nuovo == vecchio, str(nuovo) + " " + str(vecchio))
    else:
        ok &= esito("rete, «Sì»: dimensione.txt di a è quello di b", vicini(nuovo, info(os.path.join(b, "dimensione.txt"))), str(nuovo))
    return ok


def prova_locale(p, args):
    """Su un disco locale la sostituzione non chiede niente: nessuna finestra della shell, la vecchia nel Cestino"""
    base = A["cartelle"]()
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    w = apri(p, base)
    vecchio = info(os.path.join(a, "dimensione.txt"))
    copia_sinistra(p)
    time.sleep(3.0)
    d = dialoghi(p.pid)
    for h, cl, t, fi in d:
        print("  finestra della shell %#x classe=%s titolo=%r" % (h, cl, t))
    foto(p, "locale")
    ok = esito("locale: nessuna finestra della shell", not d, str(d))
    ok &= esito("locale: dimensione.txt di a è quello di b", vicini(info(os.path.join(a, "dimensione.txt")), info(os.path.join(b, "dimensione.txt"))), str(info(os.path.join(a, "dimensione.txt"))))
    ok &= esito("locale: niente temporanei (.z-nuovo) in a", not [n for n in os.listdir(a) if ".z-nuovo" in n], str(sorted(os.listdir(a))))
    return ok


def sparso(path, grandezza):
    """Un file sparso (non occupa spazio) lungo grandezza byte: troppo grande per il Cestino del disco"""
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateFileW.restype = ctypes.c_void_p
    k.CreateFileW.argtypes = [ctypes.c_wchar_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p]
    k.DeviceIoControl.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.c_void_p]
    h = k.CreateFileW(path, 0x40000000, 0, None, 2, 0x80, None)   # GENERIC_WRITE, CREATE_ALWAYS
    assert h and h != ctypes.c_void_p(-1).value, "il file non si crea"
    r = ctypes.c_uint32()
    assert k.DeviceIoControl(h, 0x900C4, None, 0, None, 0, ctypes.byref(r), None), "FSCTL_SET_SPARSE"
    k.SetFilePointerEx.argtypes = [ctypes.c_void_p, ctypes.c_int64, ctypes.c_void_p, ctypes.c_uint32]
    assert k.SetFilePointerEx(h, grandezza, None, 0) and k.SetEndOfFile(ctypes.c_void_p(h))
    k.CloseHandle(ctypes.c_void_p(h))


def prova_grande(p, args):
    """Un file troppo grande per il Cestino (sparso, 2 TB) da sostituire su un disco locale: la shell lo scopre e chiede
    «eliminare definitivamente?»; no = resta dov'è. args[0]: no o si"""
    risp = args[0] if args else "no"
    base = A["cartelle"]()
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    f = os.path.join(a, "data.txt")
    sparso(f, 2 * 1024 ** 4)
    vecchio = info(f)
    w = apri(p, base)
    copia_sinistra(p, 163)   # data.txt, la seconda riga del riquadro destro
    time.sleep(3.0)
    d = dialoghi(p.pid)
    for h, cl, t, fi in d:
        print("  finestra della shell %#x classe=%s titolo=%r figli=%s" % (h, cl, t, [x for x in fi if x[1]][:6]))
    foto(p, "grande-" + risp)
    for h, cl, t, fi in d:
        print(testi(h))
    ok = esito("grande: la shell chiede la conferma", len(d) > 0, "nessuna finestra della shell")
    if d:
        for _ in range(4):
            for h, cl, t, fi in dialoghi(p.pid):
                print("  premuto:", premi(h, risp))
            time.sleep(0.6)
            foto(p, "grande-subito-" + risp)
            time.sleep(1.9)
            if not dialoghi(p.pid): break
    nuovo = info(f)
    ok &= esito("grande: niente temporanei (.z-nuovo) in a", not [n for n in os.listdir(a) if ".z-nuovo" in n], str(sorted(os.listdir(a))))
    if risp == "no":
        ok &= esito("grande, «No»: data.txt di a è ancora il grande", nuovo == vecchio, str(nuovo) + " " + str(vecchio))
    else:
        ok &= esito("grande, «Sì»: data.txt di a è quello di b", vicini(nuovo, info(os.path.join(b, "data.txt"))), str(nuovo))
    return ok


def prova_rete_elimina(p, args):
    """Canc su un file di una condivisione di rete (senza Cestino): la shell chiede «eliminare definitivamente?»? (Elimina
    normale, recycleFlags: non è la sostituzione, ma la stessa domanda)"""
    risp = args[0] if args else "no"
    base = A["cartelle"]()
    unc = "\\\\localhost\\" + base[0] + "$" + base[2:]
    a = os.path.join(base, "a")
    w = apri(p, base, unc)
    fp(p.pid, "clic", 700, 189)       # dimensione.txt nel riquadro destro (b)
    time.sleep(0.4)
    fp(p.pid, "tasto", "0x2E")        # Canc
    time.sleep(3.0)
    d = dialoghi(p.pid)
    for h, cl, t, fi in d:
        print("  finestra della shell %#x classe=%s titolo=%r figli=%s" % (h, cl, t, [x for x in fi if x[1]][:6]))
        print(testi(h))
    foto(p, "rete-elimina")
    ok = esito("rete, Canc: la shell chiede la conferma", len(d) > 0, "nessuna finestra della shell")
    for _ in range(4):
        for h, cl, t, fi in dialoghi(p.pid):
            print("  premuto:", premi(h, risp))
        time.sleep(2.5)
        if not dialoghi(p.pid): break
    b = os.path.join(base, "b")
    resta = info(os.path.join(b, "dimensione.txt")) is not None
    ok &= esito("rete, Canc, «%s»: dimensione.txt di b %s" % ("No" if risp == "no" else "Sì", "resta" if risp == "no" else "sparisce"),
                resta == (risp == "no"), str(info(os.path.join(b, "dimensione.txt"))))
    return ok


def prova_locale_elimina(p, args):
    """Canc su un file di un disco locale: nessuna finestra della shell (la conferma del Cestino la decide l'impostazione
    di Windows, di norma spenta) e il file va nel Cestino"""
    base = A["cartelle"]()
    b = os.path.join(base, "b")
    w = apri(p, base)
    fp(p.pid, "clic", 700, 189)       # dimensione.txt nel riquadro destro (b)
    time.sleep(0.4)
    fp(p.pid, "tasto", "0x2E")        # Canc
    time.sleep(3.0)
    d = dialoghi(p.pid)
    for h, cl, t, fi in d:
        print("  finestra della shell %#x classe=%s titolo=%r" % (h, cl, t))
    ok = esito("locale, Canc: nessuna finestra della shell", not d, str(d))
    ok &= esito("locale, Canc: dimensione.txt di b è andato nel Cestino", info(os.path.join(b, "dimensione.txt")) is None)
    return ok


def prova_debug(p, args):
    base = A["cartelle"]()
    w = apri(p, base)
    print(fp(p.pid, "tasto", "0x75"))
    time.sleep(0.8)
    foto(p, "dbg-1-f6")
    print(fp(p.pid, "clic", 470, 85))
    time.sleep(0.8)
    foto(p, "dbg-2-clic")
    return True


def prova_gruppi_stato(p, args):
    """I gruppi per Stato seguono l'ordine dell'ordinamento per Stato: Diversi, Solo a sinistra, Solo a destra, Non verificate, Uguali (la rete dà
    una cartella «non verificata»: base come condivisione di rete). Esplora il menu dell'intestazione"""
    base = A["cartelle"]()
    unc = "\\\\localhost\\" + base[0] + "$" + base[2:]
    w = apri(p, base, unc)
    fp(p.pid, "destro", 900, 85)       # l'intestazione del riquadro destro
    time.sleep(0.8)
    fp(p.pid, "clic", 836, 294)         # «Raggruppa per…»
    time.sleep(0.8)
    fp(p.pid, "clic", 802, 233)         # Stato
    time.sleep(1.0)
    foto(p, "gruppi-3-stato")
    return True


def uguali(f1, f2):
    """Le due foto sono lo stesso file, byte per byte (la cattura è deterministica a finestra ferma)"""
    with open(f1, "rb") as a, open(f2, "rb") as b:
        return a.read() == b.read()


def ordina_dimensione(p):
    """Le righe per Dimensione (dalla più grande): l'ordine è della coppia, uno per i due lati (prompt 163). Si clicca
    sull'intestazione del sinistro, poi il destro torna il riquadro attivo"""
    fp(p.pid, "tasto", "0x75")          # F6: il riquadro sinistro
    time.sleep(0.6)
    fp(p.pid, "clic", 495, 85)          # Dimensione (non sull'imbuto, a sinistra dell'etichetta): ordina tutti e due
    time.sleep(0.6)
    fp(p.pid, "tasto", "0x75")          # F6: di nuovo il destro
    time.sleep(0.8)


def prova_primo_clic(p, args):
    """Le righe per Dimensione (un ordine solo per i due lati): il primo clic sul riquadro non attivo lo attiva e basta,
    qualunque cosa ci sia sotto (una voce, un'intestazione). Il riferimento è l'attivazione con F6 e il mouse fermo nello
    stesso punto (hover uguale): dopo il clic la finestra deve essere identica, byte per byte (la voce non selezionata,
    l'ordine non cambiato). Senza la regola il clic sulla voce seleziona la riga e quello sull'intestazione riordina"""
    base = A["cartelle"]()
    w = apri(p, base)
    ordina_dimensione(p)
    ok = True
    for nome, (x, y) in (("voce", (330, 189)), ("intestazione", (370, 85)), ("voce-2", (330, 241))):
        fp(p.pid, "tasto", "0x75")      # F6: il sinistro, com'è dopo un'attivazione che non tocca altro
        time.sleep(0.6)
        fp(p.pid, "muovi", x, y)
        time.sleep(1.0)
        rif = foto(p, "primo-clic-rif-" + nome)
        fp(p.pid, "tasto", "0x75")      # F6: il destro, di nuovo
        time.sleep(0.6)
        fp(p.pid, "clic", x, y)         # il clic sul sinistro, non attivo
        time.sleep(1.0)
        dopo = foto(p, "primo-clic-clic-" + nome)
        ok &= esito("primo clic (%s): solo attivazione, la finestra è quella di F6" % nome, uguali(rif, dopo), rif + " " + dopo)
        fp(p.pid, "tasto", "0x75")      # F6: il destro, perché la prossima giri come questa
        time.sleep(0.6)
    return ok


def prova_doppio_clic(p, args):
    """Stessa preparazione di primo-clic (righe per Dimensione): il doppio clic su una cartella del riquadro non attivo la apre
    in quel riquadro (la voce è quella del primo clic). La verifica è schede.txt dopo la chiusura: la scheda del riquadro
    sinistro deve essere cartella-a. Con «stesso-ordine» i due riquadri restano per Nome"""
    base = A["cartelle"]()
    w = apri(p, base)
    if "stesso-ordine" not in args:
        ordina_dimensione(p)
    foto(p, "doppio-clic-1-prima")
    fp(p.pid, "doppio", 330, 267)       # «cartella-a» nel riquadro sinistro non attivo (una cartella: un file si aprirebbe nella sua app)
    time.sleep(1.2)
    foto(p, "doppio-clic-2-dopo")
    p.chiudi_tutte()                    # la sessione si scrive alla chiusura (riapri_schede=1)
    try:
        with open(os.path.join(DATI, "schede.txt"), encoding="utf-8") as f:
            righe = [r.strip() for r in f if r.startswith("scheda=")]
    except OSError as e:
        righe = []
        print("schede.txt non si legge:", e)
    print("  schede:", righe)
    return esito("doppio clic: il riquadro sinistro ha aperto cartella-a", len(righe) >= 1 and righe[0].startswith("scheda=") and "cartella-a" in righe[0], str(righe))


PROVE = {"doppio-clic": prova_doppio_clic, "gruppi-stato": prova_gruppi_stato, "debug": prova_debug, "primo-clic": prova_primo_clic, "rete-elimina": prova_rete_elimina, "locale-elimina": prova_locale_elimina, "vedi": prova_vedi, "menu": prova_menu, "rete-conferma": prova_rete_conferma, "locale": prova_locale, "grande": prova_grande}


def main():
    args = sys.argv[1:]
    exe = None
    if "--exe" in args:
        i = args.index("--exe")
        exe = os.path.abspath(args[i + 1])
        del args[i:i + 2]
    if not args or args[0] not in PROVE:
        sys.exit("uso: confronto-messaggi-prova.py %s [no|si] [--exe file.exe]" % "|".join(PROVE))
    p = ProvaMsg(exe)
    if not os.path.exists(p.exe):
        sys.exit("non c'è %s" % p.exe)
    aperti = Z["processi"]("z-f-dev.exe")
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    Z["salva_dati"]()
    os.makedirs(DATI, exist_ok=True)
    ok = False
    try:
        ok = PROVE[args[0]](p, args[1:])
    except Ferma as e:
        print("fermata:", e)
        import traceback
        traceback.print_exc()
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
