# [z]f — prove del confronto (Copia → e ←, primo clic su un riquadro non attivo, gruppi per Stato) fatte SOLO con messaggi
# alla finestra: nessun tasto e nessun mouse veri, la finestra resta dietro alle altre. Per quando Zyruel usa il PC
# (le prove di confronto-azioni-prova.py e confronto-prova.py mandano tasti veri e vogliono la finestra davanti).
# Come: una finestra in base\a, Alt+C («Confronta con…») col messaggio WM_SYSKEYDOWN (finestra-prova.py tasto <vk> alt), il
# percorso di base\b in «Vai a» e Invio: si apre la finestra del confronto (apri), a cui vanno i comandi (--hwnd), i clic con finestra-prova.py, la copia dal menu della lista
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
#   doppio-clic [stesso-ordine]   il doppio clic su una cartella del riquadro non attivo la apre (verifica: il titolo della finestra)
#   gruppi-stato          i gruppi per Stato in ordine: Diversi, Solo a sinistra, Solo a destra, Non verificate, Uguali (foto; l'ordine
#                         dei valori è provato da confronto-stato-prova.cpp)
#   chiude-rinomina       una delle due cartelle di partenza rinominata da fuori: la finestra del confronto si chiude (con un avviso a
#                         comparsa del motore, che nessuna foto della finestra vede: la verifica è che la finestra non c'è più)
#   zip-rifiutato         «Vai a» del confronto con una cartella chiamata x.zip: non si apre nessuna finestra, e un avviso lo dice (foto)
#   lotto-gesto [premuto] [fine]  ordine per Stato col contenuto in calcolo (rallentato, ZF_CONTENUTO_LENTO) e un tasto
#                         tenuto (rettangolo, o premuto su un nome): le righe non si muovono finché è premuto, al rilascio sì;
#                         «fine»: il lavoro finisce col tasto premuto
#   lotto-gesto doppio [destro]   clic brevi col sinistro (o col destro, nella barra in fondo: niente menu), uno entro un doppio
#                         clic dall'altro: le righe non si muovono, dopo sì
#   lotto-totali          gruppi per Dimensione coi totali delle cartelle in arrivo (rallentati, ZF_TOTALE_LENTO) e un tasto
#                         tenuto: le righe non si muovono finché è premuto, al rilascio sì
#   cache-altro-lato      la cache delle dimensioni piena (ZF_CACHE_PIENA): i totali delle cartelle restano nei due lati, al
#                         ritorno sulla finestra del confronto nata dietro (WM_ACTIVATE) (foto)
#   collegamenti-al-ritorno  lo stesso per le destinazioni dei collegamenti (F12: letti) (215)
#   barra-salvata         la finestra del confronto salva le impostazioni («Per contenuto»): barra_laterale resta com'era (215)
#   contenuto-salvato [spento]  la finestra aperta con «Per contenuto» salvato acceso (o spento), senza toccare
#                         l'interruttore: stessi byte e data diversa, stessa dimensione e data e byte diversi (glifi e F12)
#   ricalcolo [vecchie] [grandi|tante] [contenuto]  quante volte riparte il lavoro lungo su 50 (o 2000) sottocartelle
#                         appena create o già elencate, senza rallentamento (dal registro di z-f-dev)
#   ferma [naviga] [lenta] [fallita] [rete]  con una visita per contenuto in corso (rallentata, ZF_CONFRONTO_FILE_LENTO) si chiude la finestra del
#                         confronto (o si entra in una sottocartella): il lavoro si ferma subito; «lenta»: la cartella dove si entra
#                         arriva dopo 2,5 s (ZF_LETTURA_LENTA) e il lavoro di prima si ferma comunque alla partenza (prompt 211);
#                         «fallita»: la cartella dove si entra non si apre (giunzione morta) e il lavoro riparte;
#                         «rete» via \\localhost\C$, 32 letture
#   riapre [finito]       la finestra del confronto chiusa mentre la conferma della shell la tiene in attesa, e riaperta
#                         dall'avviso del launcher: il confronto fermato riparte e finisce; a calcolo finito non riparte
#   avanzamento [cartelle|file|senza|cambi|ridotta|chiamata|vedi]  il confronto dice a che punto è (182): conteggi nella barra in fondo, anello
#                         sulla riga in lettura, ⋯ su quelle in coda; «cambi»: entrare in una cartella, l'interruttore e la
#                         chiusura a metà; «chiamata»: l'anello su una cartella ferma in una sola chiamata del disco
#                         (ZF_CARTELLA_LENTA, 211); «ridotta»: nessun frame continuo a finestra ridotta, nascosta o con le righe
#                         in lettura fuori vista; «vedi [scala=1.75] [chiaro] [stretta=X]»: solo la foto avz-foto-*.png.
#                         Ritardi: ZF_CONFRONTO_FILE_LENTO, ZF_CONTENUTO_FILE_LENTO, ZF_CARTELLA_LENTA
#   vedi                  solo la foto della finestra del confronto
# --exe: un altro z-f-dev.exe (la build di prima, per il caso che fallisce): build\prima\z-f-dev.exe
import ctypes, os, re, runpy, shutil, subprocess, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
Z = runpy.run_path(os.path.join(ROOT, "prove", "finestre-prova.py"), run_name="finestre")
A = runpy.run_path(os.path.join(ROOT, "prove", "confronto-azioni-prova.py"), run_name="azioni")
R = runpy.run_path(os.path.join(ROOT, "prove", "riferimento.py"), run_name="riferimento")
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
        # ZF_DIETRO: anche la finestra del confronto, aperta da dentro, va in fondo senza attivarsi (con --exe di una
        # build senza la variabile compare ancora sopra le altre)
        self.proc = subprocess.Popen(args, cwd=ROOT, startupinfo=si, env=dict(os.environ, ZF_DIETRO="1"))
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


ALTRI = []    # opzioni in più per la finestra di apri() (--scala=…)
HWND = None   # la finestra del confronto aperta da apri(): i comandi di fp vanno a lei (le altre prove di questo file e quelle che lo usano passano il loro --hwnd)


def fp(pid, *a):
    """Un comando di finestra-prova.py; dà l'uscita. Dopo apri() con --hwnd della finestra del confronto, se non ne ha già uno"""
    a = [str(x) for x in a]
    if HWND and "--hwnd" not in a and a and a[0] != "elenco":
        a += ["--hwnd", hex(HWND)]
    r = subprocess.run([sys.executable, "-I", "-X", "utf8", FP, str(pid)] + a, capture_output=True, text=True, encoding="utf-8")
    return (r.stdout or "") + (r.stderr or "")


def alt(p, lettera):
    fp(p.pid, "tasto", hex(ord(lettera)), "alt")
    time.sleep(0.6)


def foto(p, nome):
    f = PNG + "-" + nome + ".png"
    os.makedirs(os.path.dirname(f), exist_ok=True)
    fp(p.pid, "foto", f)
    return f


def apri(p, base, unc=None):
    """La finestra del confronto su base\\a e base\\b (o la sua forma di rete): una finestra normale in a, Alt+C («Confronta con…»),
    il percorso di b in «Vai a», Invio; i comandi di fp vanno alla finestra nuova (HWND), che nasce col confronto acceso.
    Dà la finestra. Dal 162 (non c'è più «Collega a…»)"""
    global HWND
    HWND = None
    Z["imposta_dati"]("anteprima=0")
    b = unc or base
    p.avvia(os.path.join(b, "a"), principale=True, altri=ALTRI)
    time.sleep(0.5)
    prima = set(p.finestre())
    alt(p, "C")
    time.sleep(0.6)
    fp(p.pid, "testo", os.path.join(b, "b"))
    time.sleep(0.8)
    fp(p.pid, "tasto", "0x0D")
    for _ in range(40):
        time.sleep(0.25)
        nuove = [h for h in p.finestre() if h not in prima]
        if nuove: break
    else:
        raise Ferma("la finestra del confronto non compare")
    HWND = nuove[0]
    time.sleep(1.5)
    fp(p.pid, "dietro")                 # sotto le altre, senza attivarsi
    time.sleep(2.0)
    fp(p.pid, "tasto", "0x75")          # F6: il riquadro destro attivo, com'erano le prove con i riquadri collegati (la finestra nasce col sinistro)
    time.sleep(0.8)
    return HWND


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
    fp(p.pid, "clic", 600, 241)
    time.sleep(0.4)
    fp(p.pid, "destro", 600, 241)
    time.sleep(0.8)
    print(foto(p, "menu"))
    return True


ELENCO = ["uguale.txt", "dimensione.txt", "data.txt", "solo-in-a.txt", "solo-in-b.txt", "cartella-a", "conflitto", "sotto"]
MENU_COPIA_SX = (90, 192)    # «Copia ← nell'altro riquadro» (sezione sua, tra Copia percorso e Rinomina) rispetto al punto del clic destro su un file del riquadro destro (misurato il 21/12/2026: clic in (600, 241), voce in (690, 433)). Coordinate della finestra del confronto (162): da rimisurare se la finestra cambia


def copia_sinistra(p, riga_y=241):
    """Copia ← per la voce del riquadro destro alla riga riga_y (241: dimensione.txt): clic, clic destro, la voce di menu (messaggi)"""
    x = 600
    fp(p.pid, "clic", x, riga_y)
    time.sleep(0.4)
    fp(p.pid, "destro", x, riga_y)
    time.sleep(0.8)
    fp(p.pid, "clic", x + MENU_COPIA_SX[0], riga_y + MENU_COPIA_SX[1])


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
    copia_sinistra(p, 215)   # data.txt nel riquadro destro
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
    fp(p.pid, "clic", 600, 241)       # dimensione.txt nel riquadro destro (b)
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
    fp(p.pid, "clic", 600, 241)       # dimensione.txt nel riquadro destro (b)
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
    print(fp(p.pid, "clic", 345, 85))
    time.sleep(0.8)
    foto(p, "dbg-2-clic")
    return True


def prova_gruppi_stato(p, args):
    """I gruppi per Stato seguono l'ordine dell'ordinamento per Stato: Diversi, Solo a sinistra, Solo a destra, Non verificate, Uguali (la rete dà
    una cartella «non verificata»: base come condivisione di rete). Esplora il menu dell'intestazione"""
    base = A["cartelle"]()
    unc = "\\\\localhost\\" + base[0] + "$" + base[2:]
    w = apri(p, base, unc)
    fp(p.pid, "destro", 880, 85)       # l'intestazione del riquadro destro
    time.sleep(0.8)
    fp(p.pid, "clic", 815, 269)         # «Raggruppa per…»
    time.sleep(0.8)
    fp(p.pid, "clic", 782, 233)         # Stato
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
    fp(p.pid, "clic", 345, 85)          # Dimensione (non sull'imbuto, a sinistra dell'etichetta): ordina tutti e due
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
    for nome, (x, y) in (("voce", (80, 215)), ("intestazione", (345, 85)), ("voce-2", (80, 267))):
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
    fp(p.pid, "doppio", 80, 111)        # «cartella-a» nel riquadro sinistro non attivo (una cartella: un file si aprirebbe nella sua app)
    time.sleep(1.2)
    foto(p, "doppio-clic-2-dopo")
    # La finestra del confronto non scrive schede.txt (non ha schede da riaprire): il riquadro aperto lo dice il titolo della
    # finestra (la cartella del riquadro attivo, che il doppio clic ha attivato) e la foto
    titolo = ctypes.create_unicode_buffer(260)
    ctypes.windll.user32.GetWindowTextW(w, titolo, 260)
    print("  titolo:", titolo.value)
    return esito("doppio clic: il riquadro sinistro ha aperto cartella-a", "cartella-a" in titolo.value, titolo.value)


def prova_chiude_rinomina(p, args):
    """Una cartella di partenza rinominata da fuori mentre la finestra del confronto è aperta (DESIGN §7, «Una cartella di
    partenza che sparisce»): l'osservatore porta la lista fuori dalla radice e la finestra si chiude, con un avviso a
    comparsa (popupNoticeShow) che sopravvive a lei. Qui si guarda che la finestra non ci sia più e che il processo viva
    ancora (le altre finestre non si toccano)"""
    base = A["cartelle"]()
    w = apri(p, base)
    prima = p.finestre()
    ok = esito("la finestra del confronto è aperta", w in prima, str(prima))
    b = os.path.join(base, "b")
    nuovo = os.path.join(base, "b-rinominata")
    os.rename(b, nuovo)
    for _ in range(40):
        time.sleep(0.25)
        if w not in p.finestre(): break
    dopo = p.finestre()
    ok &= esito("rinominata b da fuori: la finestra del confronto si chiude", w not in dopo, str(dopo))
    ok &= esito("e la finestra di partenza resta", len(dopo) == len(prima) - 1, str(dopo))
    return ok


def prova_zip_rifiutato(p, args):
    """«Vai a» per il confronto con il percorso di una cartella chiamata x.zip: si rifiuta con un avviso (zipPathLike guarda il nome),
    non si apre nessuna finestra"""
    base = A["cartelle"]()
    zipdir = os.path.join(base, "x.zip")
    os.makedirs(zipdir, exist_ok=True)
    global HWND
    HWND = None
    Z["imposta_dati"]("anteprima=0")
    p.avvia(os.path.join(base, "a"), principale=True)
    time.sleep(0.5)
    prima = set(p.finestre())
    alt(p, "C")
    time.sleep(0.6)
    fp(p.pid, "testo", zipdir)
    time.sleep(0.8)
    fp(p.pid, "tasto", "0x0D")
    time.sleep(1.2)
    f = foto(p, "zip-rifiutato")
    print("foto:", f)
    nuove = [h for h in p.finestre() if h not in prima]
    return esito("una cartella .zip non apre la finestra del confronto", not nuove, str(nuove))


def cartelle_in(base):
    """base\\a e base\\b vuote (rifatte)"""
    if os.path.isdir(base):
        assert os.path.basename(base).startswith("confronto-")
        shutil.rmtree(base)
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    os.makedirs(a)
    os.makedirs(b)
    return a, b


def ritaglio(p, nome, x, y, w, h):
    """Una foto del solo rettangolo (coordinate dell'area interna), da confrontare con uguali()"""
    f = PNG + "-" + nome + ".png"
    fp(p.pid, "foto", f, "--attesa", 100, "--ritaglio", x, y, w, h)
    return f


def stesse_scritte(f1, f2):
    """Le due foto hanno il testo negli stessi punti: si guarda solo ciò che è chiaro, così la tinta di una riga il cui stato
    è appena arrivato (cambia lo sfondo, non la riga) non conta. Qualche pixel di bordo può cambiare con lo sfondo; una riga
    diversa nello stesso posto (anche solo l'ultima cifra del nome, su venti righe) ne cambia centinaia"""
    def chiari(f):
        w, _, righe, _ = R["png_leggi"](f)
        return [r[i] + r[i + 1] + r[i + 2] > 330 for r in righe for i in range(0, 3 * w, 3)]
    return sum(a != b for a, b in zip(chiari(f1), chiari(f2))) <= 40


def mouse(p, msg, x, y, wp=1):
    """Un messaggio del mouse alla finestra del confronto (WM_LBUTTONDOWN 0x201, MOVE 0x200, UP 0x202; wp 1: sinistro premuto)"""
    fp(p.pid, "msg", hex(msg), wp, (y << 16) | x)


NOMI_DX = (540, 100, 160, 520)      # la colonna Nome del riquadro destro (area interna 984 × 672 a 96 DPI)
MEZZO = (462, 100, 60, 520)         # la colonna di mezzo (i glifi dello stato)


def prova_lotto_gesto(p, args):
    """Righe per Stato con il contenuto in calcolo e un gesto in corso: con «rettangolo» (predefinito) si preme su una riga
    fuori da icona e nome e si trascina, con «premuto» si preme sul nome e si resta fermi («fine»: si tiene finché il
    lavoro è finito). Finché il tasto è premuto le
    righe non si muovono (la colonna Nome resta identica), gli stati intanto arrivano (la colonna di mezzo cambia sul posto), al
    rilascio la vista si rifà (171). 3000 file per lato da 4 KB, uno su tre diverso nell'ultimo byte; il thread del contenuto è
    rallentato (ZF_CONTENUTO_LENTO, solo z-f-dev), così il lavoro dura e arriva a lotti"""
    base = os.path.join(TEMP, "confronto-lotto-dati")
    a, b = cartelle_in(base)
    t = time.time() - 86400 * 3
    for i in range(3000):
        for lato, dt in ((a, 0), (b, 600)):
            f = os.path.join(lato, "f%04d.bin" % i)
            A["scrivi"](f, b"x", 4096, t + dt)
            if dt and i % 3 == 0:
                with open(f, "r+b") as h:
                    h.seek(4095)
                    h.write(b"y")
                os.utime(f, (t + dt, t + dt))
    os.environ["ZF_CONTENUTO_LENTO"] = "250"   # la finestra la eredita
    Z["imposta_dati"]("confronto_contenuto=0")
    apri(p, base)
    fp(p.pid, "clic", 478, 85)          # la colonna di mezzo, a sinistra dell'imbuto: ordina per Stato
    time.sleep(1.0)
    for _ in range(40):                 # Pag giù: intorno alla riga 800, che il thread decide mentre il tasto è premuto
        fp(p.pid, "tasto", "0x22")
    time.sleep(0.6)
    foto(p, "lotto-0-ordine")
    fp(p.pid, "clic", 810, 658)         # «Per contenuto» (l'etichetta: la pillola si sposta con la larghezza dei conteggi): parte il thread
    time.sleep(0.6)
    if "doppio" in args:
        return lotto_doppio(p, "destro" in args)
    if "premuto" in args:
        mouse(p, 0x201, 570, 215)       # sul nome di una voce, senza muoversi
    else:
        mouse(p, 0x201, 800, 215)       # fuori da icona e nome: parte il rettangolo
        mouse(p, 0x200, 800, 300)
    time.sleep(0.3)
    n1, m1 = ritaglio(p, "lotto-1-nomi", *NOMI_DX), ritaglio(p, "lotto-1-mezzo", *MEZZO)
    foto(p, "lotto-1")
    time.sleep(8.0 if "fine" in args else 2.0)  # «fine»: il lavoro finisce col tasto premuto, e la vista la rifà solo il timer
    n2, m2 = ritaglio(p, "lotto-2-nomi", *NOMI_DX), ritaglio(p, "lotto-2-mezzo", *MEZZO)
    foto(p, "lotto-2")
    mouse(p, 0x202, 800 if "premuto" not in args else 570, 300 if "premuto" not in args else 215, 0)
    time.sleep(1.0)
    n3 = ritaglio(p, "lotto-3-nomi", *NOMI_DX)
    foto(p, "lotto-3")
    ok = esito("col tasto premuto il thread lavorava (la colonna di mezzo o le righe cambiano)", not uguali(m1, m2) or not uguali(n1, n2), m1 + " " + m2)
    ok &= esito("col tasto premuto le righe non si muovono", stesse_scritte(n1, n2), n1 + " " + n2)
    ok &= esito("al rilascio la vista si rifà", not stesse_scritte(n2, n3), n2 + " " + n3)
    return ok


def lotto_doppio(p, destro=False):
    """«doppio»: clic brevi, ognuno entro il tempo di un doppio clic (500 ms) dal precedente. I lotti arrivano tra un clic e
    l'altro, e il secondo clic di un doppio clic deve trovare la stessa riga: le righe non si muovono; dopo, la vista si rifà.
    «destro»: lo stesso col tasto destro (il menu guarda al rilascio che cosa c'è sotto il mouse), nella barra in fondo del
    riquadro destro, dove non apre niente"""
    def clic():
        if destro:
            mouse(p, 0x204, 720, 658, 2)
            mouse(p, 0x205, 720, 658, 0)
            return
        mouse(p, 0x201, 800, 215)       # fuori da icona e nome: niente rinomina al clic lento
        mouse(p, 0x202, 800, 215, 0)
    m1 = ritaglio(p, "doppio-1-mezzo", *MEZZO)
    clic()
    n1 = ritaglio(p, "doppio-1-nomi", *NOMI_DX)
    for _ in range(8):
        clic()
        time.sleep(0.15)
    clic()
    n2 = ritaglio(p, "doppio-2-nomi", *NOMI_DX)
    m2 = ritaglio(p, "doppio-2-mezzo", *MEZZO)
    time.sleep(1.0)
    n3 = ritaglio(p, "doppio-3-nomi", *NOMI_DX)
    ok = esito("tra un clic e l'altro il thread lavorava", not uguali(m1, m2) or not uguali(n1, n2), m1 + " " + m2)
    ok &= esito("entro un doppio clic dall'ultima pressione le righe non si muovono", stesse_scritte(n1, n2), n1 + " " + n2)
    ok &= esito("passato quel tempo la vista si rifà", not stesse_scritte(n2, n3), n2 + " " + n3)
    return ok


DIM_DX = (840, 100, 80, 520)        # la colonna Dimensione del riquadro destro


def prova_lotto_totali(p, args):
    """Gruppi per Dimensione col conto delle cartelle in corso: una cartella contata passa da «Cartelle» alla sua fascia e la
    vista si rifà (timer 18), ma non sotto un gesto (171): nel confronto rifarla applicherebbe anche gli stati tenuti fermi.
    60 cartelle solo in b: una riga sta nella fascia del più grande dei due lati, quindi con le cartelle anche in a, contate
    prima, i totali di b non sposterebbero niente. Ogni conto è rallentato (ZF_TOTALE_LENTO, solo z-f-dev)"""
    base = os.path.join(TEMP, "confronto-totali-dati")
    a, b = cartelle_in(base)
    for i in range(60):
        A["scrivi"](os.path.join(b, "cartella-%02d" % i, "f.bin"), b"x", 200000 * (1 + i % 3), time.time() - 86400)
        # Aperte subito: NTFS corregge la data di una cartella appena scritta al primo accesso, e farlo durante il conto
        # rileggerebbe b col tasto premuto (una cartella riletta sposta le righe comunque)
        os.listdir(os.path.join(b, "cartella-%02d" % i))
    os.environ["ZF_TOTALE_LENTO"] = "500"   # la finestra la eredita
    w = apri(p, base)
    # La coda dei totali è di una finestra sola, e il confronto la prende da quella di partenza solo se è in primo piano
    # (dipende da che cosa sta facendo il PC): chiusa quella, F6 due volte la richiede
    for h in p.finestre():
        if h != w:
            ctypes.windll.user32.PostMessageW(h, 0x10, 0, 0)
    time.sleep(1.0)
    for _ in range(2):
        fp(p.pid, "tasto", "0x75")
        time.sleep(0.5)
    fp(p.pid, "destro", 860, 85)        # intestazione del riquadro destro
    time.sleep(0.8)
    fp(p.pid, "clic", 797, 268)         # «Raggruppa per…»
    time.sleep(0.8)
    fp(p.pid, "clic", 781, 207)         # «Dimensione»
    time.sleep(1.0)
    fp(p.pid, "tasto", "0x24")          # Inizio: in vista le cartelle non ancora contate, in cima al gruppo «Cartelle»
    time.sleep(0.6)
    foto(p, "totali-0")
    mouse(p, 0x201, 800, 215)           # fuori da icona e nome: parte il rettangolo
    mouse(p, 0x200, 800, 300)
    time.sleep(0.3)
    n1, d1 = ritaglio(p, "totali-1-nomi", *NOMI_DX), ritaglio(p, "totali-1-dim", *DIM_DX)
    foto(p, "totali-1")
    time.sleep(3.0)
    n2, d2 = ritaglio(p, "totali-2-nomi", *NOMI_DX), ritaglio(p, "totali-2-dim", *DIM_DX)
    foto(p, "totali-2")
    mouse(p, 0x202, 800, 300, 0)
    time.sleep(1.0)
    n3 = ritaglio(p, "totali-3-nomi", *NOMI_DX)
    foto(p, "totali-3")
    ok = esito("col tasto premuto i totali arrivano (la colonna Dimensione cambia)", not uguali(d1, d2), d1 + " " + d2)
    ok &= esito("col tasto premuto le righe non si muovono", stesse_scritte(n1, n2), n1 + " " + n2)
    ok &= esito("al rilascio la vista si rifà", not stesse_scritte(n2, n3), n2 + " " + n3)
    return ok


def torna(p):
    """Il ritorno alla finestra del confronto senza portarla davanti: WM_ACTIVATE (WA_ACTIVE), come quando la si clicca;
    il bit «ridotta a icona» (parola alta) evita che DefWindowProc le dia la tastiera. Nel ritorno vero il primo piano può
    essere ancora di un'altra finestra quando il messaggio arriva (215, misurato)"""
    fp(p.pid, "msg", "0x6", 0x10001, 0)
    time.sleep(2.0)


def prova_cache_altro_lato(p, args):
    """La cache delle dimensioni delle cartelle piena (ZF_CACHE_PIENA, solo z-f-dev): i totali delle cartelle restano in tutti
    e due i lati del confronto (171). La colonna Dimensione, a sinistra (riquadro non attivo) come a destra, ha le scritte.
    La finestra del confronto nasce dietro e la coda è della finestra di partenza: conta quando si torna da lei (DESIGN §7,
    215)"""
    base = os.path.join(TEMP, "confronto-cache-dati")
    a, b = cartelle_in(base)
    for lato in (a, b):
        for i in range(4):
            A["scrivi"](os.path.join(lato, "cartella-%d" % i, "f.bin"), b"x", 1000 * (i + 1), time.time() - 86400)
    os.environ["ZF_CACHE_PIENA"] = "1"   # la finestra la eredita
    apri(p, base)
    torna(p)
    print("foto:", foto(p, "cache-altro-lato"))
    # le celle delle quattro cartelle nella colonna Dimensione dei due lati (84 punti chiari o più: c'è un totale)
    ok = True
    for lato, x in (("sinistra", 322), ("destra", 836)):
        f = ritaglio(p, "cache-" + lato, x, 100, 80, 100)
        w, _, righe, _ = R["png_leggi"](f)
        n = sum(r[i] + r[i + 1] + r[i + 2] > 330 for r in righe for i in range(0, 3 * w, 3))
        ok &= esito("a %s i totali delle cartelle restano" % lato, n >= 80, "%d punti chiari" % n)
    return ok


def prova_collegamenti_al_ritorno(p, args):
    """Come cache-altro-lato per le destinazioni dei collegamenti (215): un collegamento in ogni cartella, la finestra del
    confronto nasce dietro e al ritorno legge anche il suo. Si conta con F12: letti dal disco, nel processo"""
    base = os.path.join(TEMP, "confronto-collegamenti-dati")
    a, b = cartelle_in(base)
    A["scrivi"](os.path.join(base, "meta.txt"), b"x", 10, time.time() - 86400)
    for lato in (a, b):
        r = subprocess.run(["powershell", "-NoProfile", "-Command",
                            "$s=(New-Object -ComObject WScript.Shell).CreateShortcut('%s'); $s.TargetPath='%s'; $s.Save()"
                            % (os.path.join(lato, "meta.lnk"), os.path.join(base, "meta.txt"))],
                           capture_output=True, text=True, encoding="cp850", errors="replace")
        if r.returncode:
            raise Ferma("il collegamento non si crea: " + r.stderr)
    apri(p, base)
    def letti():
        righe = [x for x in fp(p.pid, "statistiche").splitlines() if "collegamenti (thread)" in x]
        m = re.search(r"(\d+) letti", righe[-1]) if righe else None
        return int(m.group(1)) if m else 0
    prima = letti()
    torna(p)
    dopo = letti()
    foto(p, "collegamenti-al-ritorno")
    print("  letti in secondo piano: %d, al ritorno: %d" % (prima, dopo))
    return esito("al ritorno si leggono i collegamenti dei due lati", dopo == 2, "%d letti" % dopo)


def prova_barra_salvata(p, args):
    """La finestra del confronto tiene chiusa la barra laterale, ma quando salva le impostazioni (qui l'interruttore
    «Per contenuto») scrive com'era: aperta resta aperta, chiusa resta chiusa (215)"""
    base = A["cartelle"]()
    f = os.path.join(DATI, "impostazioni.txt")
    ok = True
    for com in ("1", "0"):
        Z["imposta_dati"]("barra_laterale=" + com)
        apri(p, base)
        prima = open(f, encoding="utf-8").read()
        fp(p.pid, "clic", 887, 659)     # l'interruttore, nella barra in fondo del riquadro destro (area 984 × 672)
        time.sleep(1.5)
        dopo = open(f, encoding="utf-8").read()
        righe = [r for r in dopo.splitlines() if r.startswith("barra_laterale=")]
        ok &= esito("la finestra del confronto ha salvato (barra %s)" % com, dopo != prima)
        ok &= esito("barra_laterale resta %s" % com, righe == ["barra_laterale=" + com], str(righe))
        p.chiudi_tutte()
        time.sleep(1.0)
    return ok


def prova_contenuto_salvato(p, args):
    """La finestra del confronto aperta con «Per contenuto» salvato, senza toccare l'interruttore (201): acceso (predefinito),
    stessi byte e data diversa = uguali, stessa dimensione e data e byte diversi = diversi, e F12 dice che i file sono stati
    letti; con «spento» il contrario e niente di letto. Il glifo di ogni riga si confronta con quello di due file identici
    («uguale.txt»): la prima riga (0.txt) è quella del cursore e non si guarda"""
    spento = "spento" in args
    base = os.path.join(TEMP, "confronto-salvato-dati")
    a, b = cartelle_in(base)
    t = time.time() - 86400 * 3
    for nome, ya, yb, dt in (("0.txt", b"x", b"x", 0), ("byte.txt", b"x", b"y", 0), ("data.txt", b"x", b"x", 600), ("uguale.txt", b"x", b"x", 0)):
        A["scrivi"](os.path.join(a, nome), ya, 100, t)
        A["scrivi"](os.path.join(b, nome), yb, 100, t + dt)
    Z["imposta_dati"]("confronto_contenuto=%d" % (0 if spento else 1))
    apri(p, base)
    time.sleep(1.5)
    foto(p, "salvato-spento" if spento else "salvato")

    def glifo(nome, y):
        f = ritaglio(p, "salvato-" + nome, 462, y - 13, 60, 26)
        w, _, righe, _ = R["png_leggi"](f)
        return [r[i] + r[i + 1] + r[i + 2] > 330 for r in righe for i in range(0, 3 * w, 3)]
    byte, data, uguale = glifo("byte", 137), glifo("data", 163), glifo("uguale", 189)
    diversi = lambda x, y: sum(i != j for i, j in zip(x, y)) > 4
    stats = fp(p.pid, "statistiche")
    letti = [r for r in stats.splitlines() if "contenuto e cartelle" in r]
    print("  F12:", letti or "nessuna riga «contenuto e cartelle»")
    if spento:
        ok = esito("spento: stessi byte e data diversa risultano diversi", diversi(data, uguale))
        ok &= esito("spento: stessa dimensione e data e byte diversi risultano uguali", not diversi(byte, uguale))
        ok &= esito("spento: nessun file letto", not letti, str(letti))
    else:
        ok = esito("salvato acceso: stessi byte e data diversa sono uguali", not diversi(data, uguale))
        ok &= esito("salvato acceso: stessa dimensione e data e byte diversi sono diversi", diversi(byte, uguale))
        ok &= esito("salvato acceso: F12 dice i 4 file letti, nessuno in calcolo",
                    bool(letti) and " 4 file" in letti[0] and " 0 in calcolo" in letti[0], str(letti))
    return ok


def prova_ricalcolo(p, args):
    """Quante volte il lavoro lungo del confronto riparte (201): su cartelle appena create (predefinito) o su un albero già
    elencato una volta («vecchie»: NTFS ha già corretto gli orari), 50 sottocartelle per lato (2000 con «tante») con un
    file, con anche 40 sottocartelle di 5 file dentro ognuna («grandi», con 50), per data o col contenuto («contenuto»).
    Dal registro (z-f-dev): lavori partiti, superati e finiti, cartelle fatte, tempo dal primo all'ultimo; senza
    ZF_CONTENUTO_LENTO. Riesce se l'ultimo lavoro finisce e, senza «tante», i lavori partiti sono al più due (il primo e
    una rilettura per gli orari)"""
    vecchie, grandi, contenuto = "vecchie" in args, "grandi" in args, "contenuto" in args
    quante = 2000 if "tante" in args else 50
    base = os.path.join(TEMP, "confronto-ricalcolo-dati")
    a, b = cartelle_in(base)
    t = time.time() - 86400 * 3
    for lato in (a, b):
        for i in range(quante):
            d = os.path.join(lato, "cartella-%02d" % i)
            if grandi:
                for j in range(40):
                    for n in range(5):
                        A["scrivi"](os.path.join(d, "sub-%02d" % j, "f%d.txt" % n), b"x", 100, t)
    # Il file di ogni sottocartella per ultimo: l'orario di ognuna è appena cambiato e NTFS non l'ha ancora riportato
    # nell'elenco di quella sopra (con molti file l'antivirus, intanto, le apre e lo riporta)
    for lato in (a, b):
        for i in range(quante):
            A["scrivi"](os.path.join(lato, "cartella-%02d" % i, "f.txt"), b"x", 100, t)
    if contenuto:  # anche dei file accanto alle cartelle: il loro contenuto si legge prima della visita
        for lato in (a, b):
            for i in range(20):
                A["scrivi"](os.path.join(lato, "file-%02d.txt" % i), b"x", 100, t)
    if vecchie:
        for radice, _, _ in os.walk(base):
            os.listdir(radice)
        time.sleep(3.0)
    Z["imposta_dati"]("confronto_contenuto=%d" % (1 if contenuto else 0))
    apri(p, base)

    def lavori():
        return [r for r in p.righe_registro() if "confronto: lavoro " in r]

    def quali(righe, come):
        return [i for i, r in enumerate(righe) if "lavoro " + come in r]
    prima, fermo = -1, time.time()
    fine = time.time() + 90
    while time.time() < fine:
        righe = lavori()
        if len(righe) != prima:
            prima, fermo = len(righe), time.time()
        # un lavoro in corso non scrive niente: si aspetta che ognuno dei partiti abbia detto com'è finito
        elif time.time() - fermo > 4.0 and righe and len(quali(righe, "finito") + quali(righe, "superato")) >= len(quali(righe, "partito")):
            break
        time.sleep(0.5)
    righe = lavori()
    for r in righe:
        print("  " + r)

    def secondi(r):
        h, m, s = r.split()[0].split(":")
        return int(h) * 3600 + int(m) * 60 + float(s)
    finiti = [r for r in righe if "lavoro finito" in r]
    superati = [r for r in righe if "lavoro superato" in r]
    partiti = [r for r in righe if "lavoro partito" in r]
    cartelle = sum(int(r.split()[-3]) for r in finiti + superati)
    durata = (secondi(righe[-1]) - secondi(righe[0])) * 1000 if righe else 0
    print("  partiti %d · superati %d · finiti %d · cartelle visitate %d · dal primo all'ultimo %.0f ms"
          % (len(partiti), len(superati), len(finiti), cartelle, durata))
    for r in p.righe_registro():
        if "cartelle toccate" in r:
            print("  " + r)
    for r in fp(p.pid, "statistiche").splitlines():
        if any(k in r for k in ("aggiornamento automatico", "contenuto e cartelle", "visita")):
            print("  " + r)
    foto(p, "ricalcolo")
    # il «superato» di un lavoro vecchio può arrivare dopo il «finito» di quello nuovo: conta che dopo l'ultimo
    # partito ci sia un finito
    ok = esito("il calcolo finisce (l'ultimo lavoro partito arriva in fondo)",
               bool(partiti) and bool(finiti) and quali(righe, "finito")[-1] > quali(righe, "partito")[-1], str(righe[-3:]))
    if quante == 50:
        ok &= esito("il calcolo non riparte a ogni sottocartella (al più 2 lavori)", 0 < len(partiti) <= 2, "%d partiti" % len(partiti))
    return ok


def prova_ferma(p, args):
    """Il confronto per contenuto si ferma subito (181): con una visita in corso, rallentata (ZF_CONFRONTO_FILE_LENTO, solo z-f-dev),
    si chiude la finestra del confronto («chiude», predefinito) o si entra in una sottocartella («naviga»), e il lavoro di prima
    deve dire «superato» entro un secondo e mezzo. «rete»: le cartelle come \\\\localhost\\C$, con 32 letture insieme"""
    base = os.path.join(TEMP, "confronto-ferma-dati")
    a, b = cartelle_in(base)
    t = time.time() - 86400 * 3
    for lato in (a, b):
        for i in range(6000):
            A["scrivi"](os.path.join(lato, "sub", "f%04d.txt" % i), b"x", 100, t)
    if "fallita" in args:   # «zz»: una giunzione che non porta da nessuna parte, in tutte e due: entrarci non riesce
        for lato in (a, b):
            dest = os.path.join(lato, "zz-dest")
            os.makedirs(dest)
            subprocess.run(["cmd", "/c", "mklink", "/J", os.path.join(lato, "zz"), dest], check=True, capture_output=True)
            os.rmdir(dest)
    os.environ["ZF_CONFRONTO_FILE_LENTO"] = "100"   # la finestra la eredita: 6000 coppie, 19 s con 32 letture, 38 s con 16
    if "lenta" in args:
        os.environ["ZF_LETTURA_LENTA"] = "2500"     # ogni lettura di una cartella arriva dopo 2,5 s (come una rete lenta)
    Z["imposta_dati"]("confronto_contenuto=1")
    unc = None
    if "rete" in args:
        d, r = os.path.splitdrive(os.path.abspath(base))
        unc = "\\\\localhost\\%s$%s" % (d[0], r)
    w = apri(p, base, unc)

    def righe(quali):
        return [r for r in p.righe_registro() if quali in r]
    if "lenta" in args:   # le prime letture sono lente: il lavoro parte dopo
        t1 = time.time()
        while time.time() - t1 < 20 and not righe("lavoro partito"):
            time.sleep(0.1)

    def chiusi():   # i lavori arrivati in fondo o superati (all'apertura una rilettura può già averne superato uno)
        return len(righe("lavoro finito")) + len(righe("lavoro superato"))
    ok = esito("ferma: un lavoro è in corso (partito e non ancora finito)", len(righe("lavoro partito")) == chiusi() + 1,
               "%d partiti, %d chiusi" % (len(righe("lavoro partito")), chiusi()))
    prima, superati, partiti_prima = chiusi(), len(righe("lavoro superato")), len(righe("lavoro partito"))
    insieme = righe("letture insieme")
    voluti = 32 if "rete" in args else 16
    ok &= esito("ferma: %d letture insieme" % voluti, bool(insieme) and int(insieme[-1].split()[-3]) == voluti, str(insieme[-1:]))
    t0 = time.time()
    if "fallita" in args:
        fp(p.pid, "tasto", "0x28")          # Giù: su «zz»
        time.sleep(0.3)
        fp(p.pid, "tasto", "0x0D")          # Invio: la cartella non si apre
    elif "naviga" in args:
        fp(p.pid, "tasto", "0x0D")          # Invio su «sub», l'unica voce: i due riquadri ci entrano
    else:
        fp(p.pid, "msg", "0x10", 0, 0)      # WM_CLOSE alla finestra del confronto (HWND, da apri)
    while time.time() - t0 < 60 and chiusi() == prima:
        time.sleep(0.05)
    dt = time.time() - t0
    for r in righe("confronto: lavoro "):
        print("  " + r)
    print("  dal comando alla fine del lavoro: %.0f ms (compreso il tempo di lanciare il messaggio)" % (dt * 1000))
    ok &= esito("ferma: il lavoro di prima è «superato» entro 1,5 s", len(righe("lavoro superato")) > superati and dt < 1.5, "%.2f s" % dt)
    if "fallita" in args:   # la cartella non si è aperta: le righe non restano «in calcolo», il lavoro riparte
        t1 = time.time()
        while time.time() - t1 < 15 and (len(righe("lavoro partito")) == partiti_prima or len(righe("lavoro partito")) != chiusi() + 1):
            time.sleep(0.1)
        # un lavoro nuovo è partito e sta andando (partiti = chiusi + 1): quello fermato alla partenza non è l'ultimo
        ok &= esito("ferma: la cartella che non si apre: il lavoro riparte (non restano righe «in calcolo»)",
                    len(righe("lavoro partito")) > partiti_prima and len(righe("lavoro partito")) == chiusi() + 1,
                    "%d partiti (prima %d), %d chiusi" % (len(righe("lavoro partito")), partiti_prima, chiusi()))
    if "naviga" not in args and "fallita" not in args:
        ok &= esito("ferma: la finestra del confronto non c'è più, quella principale sì", w not in p.finestre() and len(p.finestre()) == 1, str(p.finestre()))
    return ok


RIGHE_MEZZO = (476, 98, 32)          # la colonna di mezzo: x, y della prima riga, larghezza (righe alte 26)
BARRA_DX = (516, 645, 250, 26)       # la barra in fondo del riquadro destro, a sinistra dell'interruttore
SCRITTA_DX = (712, 648, 60, 22)      # lì dentro (sotto la linea della barra), dove c'è solo la scritta dell'avanzamento: a confronto finito è fondo


def riga_mezzo(p, nome, n):
    """Il ritaglio del glifo della riga n (da 0) della colonna di mezzo"""
    x, y, w = RIGHE_MEZZO
    return ritaglio(p, nome, x, y + 26 * n, w, 26)


def segni_in(f):
    """Quanti punti di un ritaglio non sono il fondo (il primo punto): glifi e anello, anche quelli tenui"""
    w, _, righe, _ = R["png_leggi"](f)
    fondo = sum(righe[0][0:3])
    return sum(abs(sum(r[i:i + 3]) - fondo) > 30 for r in righe for i in range(0, 3 * w, 3))


def cpu_al_secondo(pid, secondi=4.0):
    """I millisecondi di CPU al secondo del processo pid (nucleo e utente): a riposo circa 0, con un anello che gira decine"""
    from ctypes import wintypes as W
    K = ctypes.WinDLL("kernel32")
    K.OpenProcess.restype = W.HANDLE
    K.GetProcessTimes.argtypes = [W.HANDLE] + [ctypes.POINTER(W.FILETIME)] * 4
    K.CloseHandle.argtypes = [W.HANDLE]
    h = K.OpenProcess(0x1000, False, pid)   # PROCESS_QUERY_LIMITED_INFORMATION

    def ms():
        t = [W.FILETIME() for _ in range(4)]
        K.GetProcessTimes(h, *[ctypes.byref(x) for x in t])
        return sum(x.dwHighDateTime << 32 | x.dwLowDateTime for x in t[2:]) / 1e4

    a = ms()
    time.sleep(secondi)
    d = (ms() - a) / secondi
    K.CloseHandle(h)
    return d


def cartelle_grandi(base, sotto, file_per_sotto):
    """base\\a e base\\b con `sotto` cartelle «sub-N» di `file_per_sotto` file uguali (o, con sotto = 0, i file sciolti)"""
    a, b = cartelle_in(base)
    t = time.time() - 86400 * 3
    for lato in (a, b):
        for d in ([os.path.join(lato, "sub-%d" % k) for k in range(1, sotto + 1)] or [lato]):
            for i in range(file_per_sotto):
                A["scrivi"](os.path.join(d, "f%04d.bin" % i), b"x", 100, t)


def prova_avanzamento(p, args):
    """Il confronto dice a che punto è (182): conteggi nella barra in fondo, anello sulla riga in lettura, ⋯ su quelle in coda.
    «cartelle» (predefinito): tre cartelle grandi col contenuto, una in lettura e due in coda; il conteggio dei file sale
    prima che la cartella finisca; alla fine testo e anello spariscono. «file»: 4000 file sciolti, «N di M file». «senza»: il
    confronto per data e dimensione, solo le cartelle. «cambi»: entrare in una cartella, l'interruttore e la chiusura a metà
    lavoro non lasciano numeri né anelli. «ridotta»: a finestra ridotta o nascosta, o con le righe in lettura fuori vista,
    nessun frame continuo (CPU del processo). Ritardi solo di z-f-dev (ZF_CONFRONTO_FILE_LENTO, ZF_CONTENUTO_FILE_LENTO,
    ZF_CARTELLA_LENTA); il registro dice conteggi e righe in lettura (ZF_LOG_AVANZAMENTO)"""
    caso = next((a for a in args if a in ("cartelle", "file", "senza", "chiamata", "cambi", "ridotta", "vedi")), "cartelle")
    base = os.path.join(TEMP, "confronto-avanzamento-dati")
    os.environ["ZF_LOG_AVANZAMENTO"] = "1"

    def righe(quali):
        return [r for r in p.righe_registro() if quali in r]

    def numeri(quali):   # il codice delle righe «confronto: avanzamento, …»
        return [int(r.split()[-3]) for r in righe(quali)]

    def finito(attesa):
        t0 = time.time()
        while time.time() - t0 < attesa:
            if righe("lavoro finito") and len(righe("lavoro partito")) <= len(righe("lavoro finito")) + len(righe("lavoro superato")):
                return True
            time.sleep(0.3)
        return False

    if caso == "file":
        cartelle_grandi(base, 0, 64)
        os.environ["ZF_CONTENUTO_FILE_LENTO"] = "6000"  # ben oltre LOADING_AFTER (150 ms); 64 file con 16 letture: quattro giri da 6 s
        Z["imposta_dati"]("confronto_contenuto=1")
        apri(p, base)
        f1 = foto(p, "avz-file-1")     # primo o secondo giro: tra le righe in vista c'è chi si legge e chi aspetta
        lette = max(numeri("avanzamento, coppie") or [0])
        r0a = riga_mezzo(p, "avz-file-r0a", lette + 1)
        time.sleep(0.25)
        r0b = riga_mezzo(p, "avz-file-r0b", lette + 1)
        n1 = ritaglio(p, "avz-file-barra1", *BARRA_DX)
        time.sleep(6.5)
        n2 = ritaglio(p, "avz-file-barra2", *BARRA_DX)
        foto(p, "avz-file-2")
        coppie = numeri("avanzamento, coppie")
        ok = esito("file: il conteggio sale", len(coppie) >= 2 and coppie[-1] > coppie[0] and coppie[-1] < 64, str(coppie[:3] + coppie[-3:]))
        ok &= esito("file: la scritta nella barra cambia", not uguali(n1, n2), n1 + " " + n2)
        lett = numeri("avanzamento, in lettura")
        ok &= esito("file: righe in lettura, al più una per thread (16)", bool(lett) and 0 < max(lett) <= 16, str(lett[-5:]))
        ok &= esito("file: l'anello sulla riga gira (due foto diverse)", not uguali(r0a, r0b), r0a + " " + r0b)
        ok &= esito("file: finisce", finito(90))
        time.sleep(1.5)
        foto(p, "avz-file-3")
        r = riga_mezzo(p, "avz-file-r0c", 1)
        ok &= esito("file: finito, la riga non ha più anello né glifo", segni_in(r) < 4, "%d punti" % segni_in(r))
        return ok

    if caso == "senza":
        a, b = cartelle_in(base)
        for lato in (a, b):
            for k in range(1, 4):
                for j in range(100):   # 100 visite da 150 ms: 15 s a cartella
                    os.makedirs(os.path.join(lato, "sub-%d" % k, "d%02d" % j))
        os.environ["ZF_CARTELLA_LENTA"] = "150"
        Z["imposta_dati"]("confronto_contenuto=0")
        apri(p, base)
        f = foto(p, "avz-senza-1")
        r0a = riga_mezzo(p, "avz-senza-r0a", 0)
        r1a = riga_mezzo(p, "avz-senza-r1a", 1)
        time.sleep(0.25)
        r0b = riga_mezzo(p, "avz-senza-r0b", 0)
        r1b = riga_mezzo(p, "avz-senza-r1b", 1)
        foto(p, "avz-senza-2")
        ok = esito("senza contenuto: l'anello sulla cartella in visita gira", not uguali(r0a, r0b), r0a + " " + r0b)
        ok &= esito("senza contenuto: la cartella in coda resta ferma (⋯)", uguali(r1a, r1b) and segni_in(r1a) >= 4, r1a + " " + r1b)
        lett = numeri("avanzamento, in lettura")
        ok &= esito("senza contenuto: una sola riga in lettura", bool(lett) and max(lett) == 1, str(lett[-5:]))
        ok &= esito("senza contenuto: finisce", finito(90))
        time.sleep(1.5)
        foto(p, "avz-senza-3")
        r = riga_mezzo(p, "avz-senza-r0c", 1)
        ok &= esito("senza contenuto: finito, niente anello", segni_in(r) < 4, "%d punti" % segni_in(r))
        return ok

    if caso == "chiamata":
        # una cartella ferma in una sola chiamata (un disco che si sveglia, una condivisione lenta mentre elenca): nessun
        # tick del thread dal suo interno, e l'anello doveva comparire lo stesso dopo LOADING_AFTER (prompt 211).
        # ZF_CARTELLA_LENTA=8000 allunga la visita di ogni cartella: apri() torna quando la prima è ancora ferma lì
        a, b = cartelle_in(base)
        for lato in (a, b):
            for k in (1, 2):
                os.makedirs(os.path.join(lato, "sub-%d" % k))
        os.environ["ZF_CARTELLA_LENTA"] = "8000"
        Z["imposta_dati"]("confronto_contenuto=0")
        apri(p, base)
        foto(p, "avz-chiamata-1")
        r0a = riga_mezzo(p, "avz-chiamata-r0a", 0)
        r1a = riga_mezzo(p, "avz-chiamata-r1a", 1)
        time.sleep(0.25)
        r0b = riga_mezzo(p, "avz-chiamata-r0b", 0)
        r1b = riga_mezzo(p, "avz-chiamata-r1b", 1)
        ok = esito("chiamata: l'anello sulla cartella ferma in una sola chiamata gira", not uguali(r0a, r0b), r0a + " " + r0b)
        ok &= esito("chiamata: quella in coda resta ferma (⋯)", uguali(r1a, r1b) and segni_in(r1a) >= 4, r1a + " " + r1b)
        ok &= esito("chiamata: finisce", finito(60))
        time.sleep(1.5)
        r = riga_mezzo(p, "avz-chiamata-r0c", 1)
        ok &= esito("chiamata: finito, niente anello", segni_in(r) < 4, "%d punti" % segni_in(r))
        return ok

    if caso == "cambi":
        cartelle_grandi(base, 3, 2000)
        os.environ["ZF_CONFRONTO_FILE_LENTO"] = "100"
        os.environ["ZF_CONTENUTO_FILE_LENTO"] = "6000"
        os.environ["ZF_LETTURA_LENTA"] = "2500"   # entrando, la cartella nuova arriva dopo: il lavoro di prima intanto continua
        Z["imposta_dati"]("confronto_contenuto=1")
        w = apri(p, base)
        time.sleep(3.0)
        prima = numeri("avanzamento, coppie")
        fp(p.pid, "tasto", "0x28")          # Giù: sub-2, in coda (non ancora letta)
        time.sleep(0.3)
        ra = riga_mezzo(p, "avz-cambi-anello", 0)
        time.sleep(0.25)
        rb = riga_mezzo(p, "avz-cambi-anello-2", 0)
        ok = esito("cambi: prima, l'anello su sub-1 gira", not uguali(ra, rb), ra + " " + rb)
        fp(p.pid, "tasto", "0x0D")          # Invio: i due riquadri ci entrano, 2000 file da leggere da capo
        time.sleep(0.6)
        foto(p, "avz-cambi-0")              # la cartella nuova non c'è ancora: il lavoro di prima va avanti, senza numeri né anelli
        fa = riga_mezzo(p, "avz-cambi-attesa", 0)
        na = ritaglio(p, "avz-cambi-barra-attesa", *BARRA_DX)
        time.sleep(0.3)
        fb = riga_mezzo(p, "avz-cambi-attesa-2", 0)
        nb = ritaglio(p, "avz-cambi-barra-attesa-2", *BARRA_DX)
        ok &= esito("cambi: mentre la cartella nuova si legge, niente anello che gira", uguali(fa, fb), fa + " " + fb)
        ok &= esito("cambi: e la barra in fondo non conta", uguali(na, nb), na + " " + nb)
        time.sleep(3.0)
        foto(p, "avz-cambi-1")
        dopo = numeri("avanzamento, coppie")[len(prima):]
        ok &= esito("cambi: entrati, i conteggi ripartono", bool(prima) and bool(dopo) and min(dopo) < prima[-1], "%s | %s" % (prima[-3:], dopo[:3] + dopo[-3:]))
        r = riga_mezzo(p, "avz-cambi-r0", 0)
        ok &= esito("cambi: dentro, righe in lettura con l'anello", segni_in(r) >= 4, "%d punti" % segni_in(r))
        partiti = len(righe("lavoro partito"))
        fp(p.pid, "clic", 810, 658)         # «Per contenuto» spento: il lavoro si ferma, le righe non sono più in calcolo
        time.sleep(1.5)
        foto(p, "avz-cambi-2")
        r = riga_mezzo(p, "avz-cambi-r1", 1)
        ok &= esito("cambi: interruttore spento, niente anello né ⋯ (file uguali per data)", segni_in(r) < 4, "%d punti" % segni_in(r))
        fp(p.pid, "clic", 810, 658)         # riacceso
        time.sleep(1.5)
        foto(p, "avz-cambi-3")
        ok &= esito("cambi: riacceso, riparte", len(righe("lavoro partito")) > partiti, str(len(righe("lavoro partito"))))
        fp(p.pid, "msg", "0x10", 0, 0)      # chiusura a metà lavoro
        time.sleep(1.5)
        ok &= esito("cambi: chiusa a metà, la finestra principale resta", w not in p.finestre() and len(p.finestre()) == 1, str(p.finestre()))
        return ok

    if caso == "ridotta":
        cartelle_grandi(base, 0, 200)
        os.environ["ZF_CONTENUTO_FILE_LENTO"] = "60000"  # i primi 16 file si leggono per un minuto: l'anello resta sulle prime righe
        Z["imposta_dati"]("confronto_contenuto=1")
        w = apri(p, base)
        time.sleep(1.0)
        U = ctypes.WinDLL("user32")
        U.ShowWindow.argtypes = [ctypes.c_void_p, ctypes.c_int]
        c = cpu_al_secondo(p.pid)
        ok = esito("ridotta: a finestra visibile l'anello gira", c > 15, "%.1f ms di CPU al secondo" % c)
        U.ShowWindow(w, 7)                               # SW_SHOWMINNOACTIVE
        time.sleep(1.0)
        c = cpu_al_secondo(p.pid)
        ok &= esito("ridotta: a finestra ridotta nessun frame continuo", c < 10, "%.1f ms/s" % c)
        U.ShowWindow(w, 4)                               # SW_SHOWNOACTIVATE
        time.sleep(1.0)
        c = cpu_al_secondo(p.pid)
        ok &= esito("ridotta: ripristinata, l'anello torna a girare", c > 15, "%.1f ms/s" % c)
        U.ShowWindow(w, 0)                               # SW_HIDE: come la chiusura in attesa di una copia (closeDeferred)
        time.sleep(1.0)
        c = cpu_al_secondo(p.pid)
        ok &= esito("ridotta: a finestra nascosta nessun frame continuo", c < 10, "%.1f ms/s" % c)
        U.ShowWindow(w, 8)                               # SW_SHOWNA
        time.sleep(1.0)
        fp(p.pid, "tasto", "0x23")                       # Fine: in vista solo righe in coda
        time.sleep(1.5)
        foto(p, "avz-ridotta-fine")
        c = cpu_al_secondo(p.pid)
        ok &= esito("ridotta: righe in lettura fuori vista, nessun frame continuo", c < 10, "%.1f ms/s" % c)
        return ok

    if caso == "vedi":
        # Per le foto: «scala=1.75», «chiaro», «stretta=620» (il divisore dei lati trascinato lì), «file» a parte sopra
        opz = dict(a.split("=", 1) for a in args if "=" in a)
        if "scala" in opz:
            ALTRI.append("--scala=" + opz["scala"])
        nome = "avz-foto-%s-%s%s" % (opz.get("scala", "1"), "chiaro" if "chiaro" in args else "scuro", "-stretta" if "stretta" in opz else "")
        cartelle_grandi(base, 3, 3000)
        os.environ["ZF_CONFRONTO_FILE_LENTO"] = "100"
        Z["imposta_dati"]("confronto_contenuto=1")
        Z["imposta_dati"]("tema=" + ("chiaro" if "chiaro" in args else "scuro"))
        w = apri(p, base)
        k = float(opz.get("scala", "1"))
        if k > 1:
            ctypes.windll.user32.SetProcessDPIAware()
            ctypes.windll.user32.SetWindowPos(w, 0, 0, 0, int(1000 * k), int(680 * k), 0x16)   # SWP_NOMOVE | NOZORDER | NOACTIVATE
            time.sleep(1.0)
        if "stretta" in opz:
            x = int(opz["stretta"])
            fp(p.pid, "trascina", int(492 * k), int(400 * k), x, int(400 * k))
            time.sleep(0.8)
        time.sleep(0.5)
        foto(p, nome)
        return True

    cartelle_grandi(base, 3, 3000)
    os.environ["ZF_CONFRONTO_FILE_LENTO"] = "100"   # 3000 coppie con 16 letture: 19 s per cartella
    Z["imposta_dati"]("confronto_contenuto=1")
    apri(p, base)
    time.sleep(1.0)
    foto(p, "avz-1")
    r0a, r1a = riga_mezzo(p, "avz-r0a", 0), riga_mezzo(p, "avz-r1a", 1)
    n1 = ritaglio(p, "avz-barra1", *BARRA_DX)
    time.sleep(0.25)
    r0b, r1b = riga_mezzo(p, "avz-r0b", 0), riga_mezzo(p, "avz-r1b", 1)
    time.sleep(3.0)
    n2 = ritaglio(p, "avz-barra2", *BARRA_DX)
    s2 = ritaglio(p, "avz-scritta2", *SCRITTA_DX)
    foto(p, "avz-2")
    coppie = numeri("avanzamento, coppie")
    ok = esito("cartelle: il conteggio sale dentro la prima cartella (meno di 3000)", len(coppie) >= 2 and coppie[-1] > coppie[0] and coppie[-1] < 3000,
               str(coppie[:3] + coppie[-3:]))
    ok &= esito("cartelle: la scritta nella barra cambia", not uguali(n1, n2), n1 + " " + n2)
    ok &= esito("cartelle: l'anello sulla prima cartella gira", not uguali(r0a, r0b), r0a + " " + r0b)
    ok &= esito("cartelle: la seconda in coda resta ferma (⋯)", uguali(r1a, r1b) and segni_in(r1a) >= 4, r1a + " " + r1b)
    lett = numeri("avanzamento, in lettura")
    ok &= esito("cartelle: una sola riga in lettura", bool(lett) and max(lett) == 1, str(lett[-5:]))
    ok &= esito("cartelle: finisce", finito(120))
    time.sleep(1.5)
    foto(p, "avz-3")
    s3 = ritaglio(p, "avz-scritta3", *SCRITTA_DX)
    ok &= esito("cartelle: finito, la scritta nella barra va via", segni_in(s2) >= 4 > segni_in(s3), "%d, poi %d punti" % (segni_in(s2), segni_in(s3)))
    for n in range(3):
        r = riga_mezzo(p, "avz-fine-r%d" % n, n)
        ok &= esito("cartelle: finito, riga %d senza anello né glifo" % n, segni_in(r) < 4, "%d punti" % segni_in(r))
    return ok


def avviso_del_launcher(h, testo):
    """Lo stesso WM_COPYDATA di un avviso del launcher (ZF_COPYDATA_NOTICE, main.cpp): una finestra chiusa in attesa torna visibile"""
    from ctypes import wintypes as W

    class CDS(ctypes.Structure):
        _fields_ = [("dwData", ctypes.c_size_t), ("cbData", W.DWORD), ("lpData", ctypes.c_void_p)]
    buf = ctypes.create_unicode_buffer(testo)
    cds = CDS(0x7A67, ctypes.sizeof(buf), ctypes.cast(buf, ctypes.c_void_p))
    U = ctypes.WinDLL("user32")
    U.SendMessageTimeoutW.argtypes = [W.HWND, W.UINT, W.WPARAM, ctypes.c_void_p, W.UINT, W.UINT, ctypes.c_void_p]
    U.SendMessageTimeoutW(h, 0x4A, 0, ctypes.byref(cds), 2, 3000, ctypes.byref(ctypes.c_size_t()))


def prova_riapre(p, args):
    """La finestra del confronto chiusa mentre un'operazione sui file la tiene in attesa, e riaperta dall'avviso del launcher
    (closePendingUndo). Le cartelle come \\\\localhost\\C$ (senza Cestino): con Canc su un file la conferma della shell tiene
    aperta l'operazione. Con la visita in corso (rallentata) il confronto si ferma e riparte, e finisce; «finito»: a calcolo
    finito non riparte"""
    finito = "finito" in args
    base = os.path.join(TEMP, "confronto-riapre-dati")
    a, b = cartelle_in(base)
    t = time.time() - 86400 * 3
    for lato in (a, b):
        for i in range(20 if finito else 6000):
            A["scrivi"](os.path.join(lato, "sub", "f%04d.txt" % i), b"x", 100, t)
        A["scrivi"](os.path.join(lato, "x.txt"), b"x", 100, t)
    if not finito:
        os.environ["ZF_CONFRONTO_FILE_LENTO"] = "100"   # 6000 coppie, 19 s con 32 letture: ancora in corso alla chiusura
    Z["imposta_dati"]("confronto_contenuto=1")
    d, r = os.path.splitdrive(os.path.abspath(base))
    w = apri(p, base, "\\\\localhost\\%s$%s" % (d[0], r))

    def righe(quali):
        return [r for r in p.righe_registro() if quali in r]

    def in_corso():
        return len(righe("lavoro partito")) > len(righe("lavoro finito")) + len(righe("lavoro superato"))
    fp(p.pid, "tasto", "0x23")          # Fine: x.txt, l'ultima riga del riquadro destro
    time.sleep(0.4)
    fp(p.pid, "tasto", "0x2E")          # Canc: la conferma della shell
    time.sleep(3.0)
    ok = esito("riapre: la shell chiede la conferma", bool(dialoghi(p.pid)), "nessuna finestra della shell")
    ok &= esito("riapre: alla chiusura il lavoro è %s" % ("finito" if finito else "in corso"), in_corso() != finito, str(righe("confronto: lavoro ")))
    fp(p.pid, "msg", "0x10", 0, 0)      # WM_CLOSE alla finestra del confronto
    time.sleep(1.5)
    ok &= esito("riapre: la finestra è nascosta in attesa, non chiusa", w not in p.finestre() and bool(ctypes.windll.user32.IsWindow(w)))
    partiti = len(righe("lavoro partito"))
    avviso_del_launcher(w, "prova")
    time.sleep(2.0)
    ok &= esito("riapre: la finestra torna", w in p.finestre(), str(p.finestre()))
    fp(p.pid, "dietro")
    nuovi = len(righe("lavoro partito")) - partiti
    for _ in range(4):
        for h, cl, tit, fi in dialoghi(p.pid):
            premi(h, "no")
        time.sleep(1.5)
        if not dialoghi(p.pid): break
    ok &= esito("riapre: x.txt c'è ancora («No»)", os.path.exists(os.path.join(b, "x.txt")))
    if finito:
        ok &= esito("riapre: il confronto già finito non riparte", nuovi == 0, "%d lavori nuovi" % nuovi)
    else:
        ok &= esito("riapre: il confronto fermato a metà riparte", nuovi >= 1, "%d lavori nuovi" % nuovi)
        t0 = time.time()
        while time.time() - t0 < 60 and in_corso():
            time.sleep(0.5)
        ultimo = righe("confronto: lavoro ")
        ok &= esito("riapre: e arriva in fondo", not in_corso() and bool(ultimo) and "lavoro finito" in ultimo[-1], str(ultimo[-3:]))
    return ok


PROVE = {"avanzamento": prova_avanzamento, "riapre": prova_riapre,"ferma": prova_ferma,"contenuto-salvato": prova_contenuto_salvato, "ricalcolo": prova_ricalcolo, "lotto-gesto": prova_lotto_gesto, "lotto-totali": prova_lotto_totali, "cache-altro-lato": prova_cache_altro_lato, "collegamenti-al-ritorno": prova_collegamenti_al_ritorno, "barra-salvata": prova_barra_salvata, "chiude-rinomina": prova_chiude_rinomina, "zip-rifiutato": prova_zip_rifiutato, "doppio-clic": prova_doppio_clic, "gruppi-stato": prova_gruppi_stato, "debug": prova_debug, "primo-clic": prova_primo_clic, "rete-elimina": prova_rete_elimina, "locale-elimina": prova_locale_elimina, "vedi": prova_vedi, "menu": prova_menu, "rete-conferma": prova_rete_conferma, "locale": prova_locale, "grande": prova_grande}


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
