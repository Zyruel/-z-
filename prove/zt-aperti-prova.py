# [z]t — «chi tiene aperto» e il pannello non dicono «nessuno», «non esiste» o «0» se non lo sanno (prompt 239, DESIGN
# di [z]t §6): ogni tipo di percorso, chi lo tiene, gli esiti, la ricerca che riparte, il processo finito nel pannello,
# le letture lente e quelle superate.
#
# File e cartelle sono finti, creati qui in una cartella temporanea e tenuti aperti da processo-prova.exe (o da una sua
# copia). Le letture si guastano dentro la finestra di prova (devAsk 56, DEVO_* in app/z-t/nomi.cpp). L'unità subst usa una
# lettera libera e si toglie sempre. Niente rete vera: un server e un'unità che non esistono, e le domande di [z]t sui
# soli testi (devAsk 59). Nessun conto di tutto il PC: si guardano solo i processi avviati qui.
#
# Uso (una suite di [z]t alla volta, con build\z-t-dev.exe e build\processo-prova.exe compilati):
#   python -I -X utf8 prove/a-parte.py prove/zt-aperti-prova.py [--caso <testo>]… [--exe <file>]
# --exe: un'altra build di prova, per vedere i casi fallire senza la correzione. impostazioni.txt di z-t-dev si
# sostituisce per la prova e poi torna com'era. Esce con 1 se un caso non torna.
import ctypes, os, runpy, shutil, subprocess, sys, tempfile, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")
C, Proc, PROVA, Fermo = B["C"], B["Proc"], B["PROVA"], B["Fermo"]
U, K = ctypes.windll.user32, ctypes.windll.kernel32
K.DefineDosDeviceW.argtypes = [W.DWORD, W.LPCWSTR, W.LPCWSTR]
K.QueryDosDeviceW.argtypes = [W.LPCWSTR, W.LPWSTR, W.DWORD]
K.GetShortPathNameW.argtypes = [W.LPCWSTR, W.LPWSTR, W.DWORD]
ESC, HOME, DEL = 27, 36, 46
NOME, SVC, TCP, LENTO, RICERCA, PERCORSO = (1 << i for i in range(6))  # DEVO_* (nomi.cpp)
OCCUPATA, FATTA, MANCA, FALLITA, LONTANO = 1, 2, 3, 4, 5                # HOLD_* (app.h)
LISTA, PANNELLO, CONTEGGIO = 0, 1, 2                                     # i testi di devAsk 57
SERVIZI, PROCESSI = 2, 0
BASE = C["IMPOSTAZIONI"]
DETTAGLIO = BASE.replace("dettaglio=0", "dettaglio=1\nfile_aperti=1")
CHIUSI = BASE.replace("dettaglio=0", "dettaglio=1\nfile_aperti=0")

casi, esiti = [], []
radice = ""  # la cartella temporanea della prova


def caso(nome, impostazioni=BASE):
    def f(fn):
        casi.append((nome, fn, impostazioni))
        return fn
    return f


def ok(nome, vero, visto=""):
    esiti.append(bool(vero))
    print("%s  %s" % ("ok  " if vero else "NO  ", nome), flush=True)
    if visto != "":
        print("      visto:", visto, flush=True)


def aspetta(fn, secondi):
    fine = time.monotonic() + secondi
    while True:
        v = fn()
        if v or time.monotonic() > fine:
            return v
        time.sleep(0.05)


def lungo(p):
    return p if p.startswith("\\\\") else "\\\\?\\" + p


def cartella(*nomi):
    p = os.path.join(radice, *nomi)
    os.makedirs(lungo(p), exist_ok=True)
    return p


def file(*nomi):
    p = os.path.join(cartella(*nomi[:-1]), nomi[-1])
    open(lungo(p), "w").close()
    return p


def avvia(modo, *args, exe=PROVA, cwd=None):
    """Un processo di prova, quando è già nel suo lavoro (il percorso aperto, la DLL caricata)."""
    popen = subprocess.Popen([exe, modo, *args], creationflags=0x08000000, cwd=cwd)
    h = K.OpenProcess(0x1F0FFF, False, popen.pid) or K.OpenProcess(0x101001, False, popen.pid)
    p = Proc(popen.pid, h)
    p.popen = popen
    time.sleep(0.4)
    if popen.poll() is not None:
        raise Fermo("il processo di prova %r non è partito (%r)" % ((modo, *args), popen.returncode))
    return p


def copia(nome, *cartelle):
    p = os.path.join(cartella(*cartelle), nome)
    shutil.copyfile(PROVA, lungo(p))
    return p


def testo(w, quale):
    """Un testo dell'ultimo frame (devAsk 57), letto due volte uguale: i frame passano mentre si legge."""
    def una():
        s = []
        while len(s) < 4000:
            c = w.chiedi(57, quale << 16 | len(s))
            if not c:
                break
            s.append(chr(c))
        return "".join(s).strip()
    a = una()
    for _ in range(5):
        b = una()
        if a == b:
            break
        a = b
    return a


def avviso(w):
    return "".join(iter(lambda c=iter(range(300)): chr(w.chiedi(28, next(c))), "\0"))


def vuota(w):
    for _ in range(3):
        w.tasto(ESC)


def finita(w, secondi=8):
    """La ricerca è finita: il suo esito (HOLD_*)."""
    aspetta(lambda: w.chiedi(22) % 10 != OCCUPATA, secondi)
    time.sleep(0.15)  # il frame dopo l'esito
    return w.chiedi(22) % 10


def cerca(w, percorso, secondi=8):
    vuota(w)
    w.testo(percorso)
    return finita(w, secondi)


def trovato(w, p):
    return w.chiedi(58, p.pid) == 2


def letto(w, nome):
    """Il file è nell'elenco dei file aperti del pannello (e non solo nella riga di comando)."""
    t = testo(w, PANNELLO).splitlines()
    return any(x.endswith("\\" + nome) for x in t[next((i for i, x in enumerate(t) if x.startswith("File aperti")), len(t)):])


def nessuno(frase):
    """La frase dice, senza riserve, che non lo tiene nessuno."""
    return frase in ("Nessun processo lo tiene aperto", "Nessun processo di questo PC lo tiene aperto")


# --- chi lo tiene (P1, P10) ------------------------------------------------------------------------------
@caso("cartella: un programma in esecuzione lì dentro (P1)")
def dir_exe(w, nome):
    p = avvia("dorme", exe=copia("zqj-dentro.exe", "programma", "bin"))
    e = cerca(w, os.path.join(radice, "programma"))
    visto = aspetta(lambda: w.chiedi(35, p.pid) == 2, 3)
    ok(nome, e == FATTA and trovato(w, p) and visto, (e, w.chiedi(58, p.pid), testo(w, LISTA)))


@caso("cartella: una DLL caricata da lì (P1)")
def dir_dll(w, nome):
    d = os.path.join(cartella("libreria"), "zqj.dll")
    shutil.copyfile(os.path.join(os.environ["SystemRoot"], "System32", "version.dll"), d)
    p = avvia("carica", d)
    e = cerca(w, os.path.join(radice, "libreria"))
    a = trovato(w, p)
    e2 = cerca(w, d)
    ok(nome, e == FATTA and a and e2 == FATTA and trovato(w, p), (e, a, e2, w.chiedi(58, p.pid)))


@caso("cartella: un processo che non si apre, con l'exe lì dentro (P1)")
def dir_muto(w, nome):
    p = avvia("muto", exe=copia("zqj-muto.exe", "muto"))
    e = cerca(w, os.path.join(radice, "muto"))
    ok(nome, e == FATTA and trovato(w, p), (e, w.chiedi(58, p.pid), testo(w, LISTA)))


@caso("cartella: un file aperto, la cartella di lavoro; «dir» non trova chi sta in «dir2»")
def dir_handle(w, nome):
    f = file("dir", "x.txt")
    a, b = avvia("tiene", f), avvia("dorme", cwd=cartella("dir"))
    c = avvia("tiene", file("dir2", "x.txt"))
    d = avvia("dorme", exe=copia("zqj-due.exe", "dir2"))
    cerca(w, os.path.join(radice, "dir"))
    visti = [trovato(w, x) for x in (a, b, c, d)]
    cerca(w, radice[:3])  # la radice del disco: tutti e quattro
    tutti = [trovato(w, x) for x in (a, b, c, d)]
    ok(nome, visti == [True, True, False, False] and all(tutti), (visti, tutti))


@caso("una DLL di sistema e un file del sistema")
def sistema(w, nome):
    p = avvia("dorme")
    e = cerca(w, os.path.join(os.environ["SystemRoot"], "System32", "kernel32.dll"))
    a = trovato(w, p)
    cerca(w, radice[:3] + "pagefile.sys")
    f = testo(w, LISTA)
    ok(nome, e == FATTA and a and "Windows lascia leggere" in f, (e, a, f))


@caso("[z]t stesso: la cartella del suo exe, e la sua cartella di lavoro (P10)")
def se_stesso(w, nome):
    cerca(w, os.path.dirname(w.exe))
    a = trovato(w, w.io)
    cerca(w, os.getcwd())
    ok(nome, a and trovato(w, w.io), (a, w.chiedi(58, w.io.pid)))


# --- il percorso (P3, P4, P5, P14, P15, P16) --------------------------------------------------------------
@caso("oltre 260 caratteri: il file, la cartella, e uno che manca (P3)")
def lunghi(w, nome):
    nomi = ("lungo", *["d" * 90] * 3)
    f = file(*nomi, "x.txt")
    p = avvia("tiene", lungo(f))
    visti = []
    for s in (f, os.path.dirname(f), os.path.join(radice, "lungo"), lungo(f)):
        visti.append((cerca(w, s), trovato(w, p)))
    e = cerca(w, f + "-manca")
    ok(nome, all(v == (FATTA, True) for v in visti) and e == MANCA, (visti, e, testo(w, LISTA)))


@caso("tra virgolette, con «/», con la «\\» in fondo, con gli spazi, con «\\\\?\\» e con «..» (P14)")
def scritture(w, nome):
    f = file("scritto", "con spazio.txt")
    p = avvia("tiene", f)
    d = os.path.dirname(f)
    modi = ['"%s"' % f, f.replace("\\", "/"), d + "\\", '"%s\\"' % d, " %s " % f, lungo(f), d + "\\..\\scritto\\con spazio.txt", '"' + f]
    visti = [(cerca(w, s), trovato(w, p)) for s in modi]
    ok(nome, all(v == (FATTA, True) for v in visti), visti)


@caso("subst: il file, la cartella, la radice e un exe; tolta, l'unità non si raggiunge (P4)")
def unita(w, nome):
    b = ctypes.create_unicode_buffer(1024)
    libera = next(c + ":" for c in "QRSTUVWXYJKLMNOP" if not K.QueryDosDeviceW(c + ":", b, 1024) and not os.path.exists(c + ":\\"))
    f = file("unita", "sotto", "x.txt")
    d = os.path.join(radice, "unita")
    if not K.DefineDosDeviceW(0, libera, d):
        raise Fermo("l'unità di prova non si crea")
    try:
        p, q = avvia("tiene", f), avvia("dorme", exe=copia("zqj-unita.exe", "unita", "sotto"))
        visti = [(cerca(w, libera + s), trovato(w, p), trovato(w, q)) for s in ("\\sotto\\x.txt", "\\sotto", "\\")]
        e = cerca(w, libera + "\\manca.txt")
    finally:
        K.DefineDosDeviceW(6, libera, d)  # DDD_REMOVE_DEFINITION | DDD_EXACT_MATCH_ON_REMOVE
    via = cerca(w, libera + "\\sotto\\x.txt")
    frase = testo(w, LISTA)
    ok(nome, visti == [(FATTA, True, False), (FATTA, True, True), (FATTA, True, True)] and e == MANCA and via == LONTANO
       and libera in frase and "non esiste" not in frase, (visti, e, via, frase))
    if K.QueryDosDeviceW(libera, b, 1024):
        print("ATTENZIONE, l'unità di prova è rimasta:", libera)


@caso("nome corto 8.3: il file e un exe lanciato così")
def corto(w, nome):
    f = file("cartella dal nome lungo", "documento dal nome lungo.txt")
    b = ctypes.create_unicode_buffer(1024)
    K.GetShortPathNameW(f, b, 1024)
    if "~" not in os.path.basename(b.value):
        print("--    %s: non provata, il disco non ha i nomi corti" % nome)
        return
    p = avvia("tiene", f)
    e = cerca(w, b.value)
    a = trovato(w, p)
    x = copia("zqj-nome-molto-lungo.exe", "cartella dal nome lungo")
    K.GetShortPathNameW(x, b, 1024)
    q = avvia("dorme", exe=b.value)
    cerca(w, os.path.dirname(f))
    ok(nome, e == FATTA and a and trovato(w, p) and trovato(w, q), (e, a, w.chiedi(58, p.pid), w.chiedi(58, q.pid)))


@caso("una giunzione: chi tiene il file dall'altra parte; rotta, il percorso non si raggiunge")
def giunzione(w, nome):
    f = file("vera", "x.txt")
    g = os.path.join(radice, "giunta")
    subprocess.run(["cmd", "/c", "mklink", "/J", g, os.path.dirname(f)], capture_output=True, creationflags=0x08000000)
    p = avvia("tiene", f)
    visti = [(cerca(w, s), trovato(w, p)) for s in (g, g + "\\x.txt")]
    p.termina()
    p.popen.wait(5)
    shutil.rmtree(os.path.dirname(f))
    e = cerca(w, g + "\\x.txt")
    frase = testo(w, LISTA)
    os.rmdir(g)
    ok(nome, visti == [(FATTA, True)] * 2 and e == LONTANO and "non esiste" not in frase, (visti, e, frase))


@caso("non esiste, e non si raggiunge: un file che manca, un'unità che non c'è, un server che non c'è (P4, P5)")
def esiste(w, nome):
    b = ctypes.create_unicode_buffer(1024)
    libera = next(c + ":" for c in "QRSTUVWXYJKLMNOP" if not K.QueryDosDeviceW(c + ":", b, 1024))
    visti = []
    for s in (os.path.join(radice, "manca.txt"), os.path.join(radice, "manca", "x.txt"), os.path.join(radice, "nome*no"),
              libera + "\\x.txt", "\\\\zqj-non-esiste\\dati\\x.txt", "\\\\zqj-non-esiste"):
        visti.append((cerca(w, s, 40), testo(w, LISTA)))
    ok(nome, [v[0] for v in visti] == [MANCA] * 3 + [LONTANO] * 3 and all("non esiste" in v[1] for v in visti[:3])
       and all("non si raggiunge" in v[1] for v in visti[3:]), visti)


@caso("il percorso non si apre: cercato lo stesso, e senza trovare nessuno non dice «nessuno» (P15)")
def non_apre(w, nome):
    f = file("chiuso", "x.txt")
    w.chiedi(56, PERCORSO)
    p = avvia("tiene", f)
    a = (cerca(w, os.path.dirname(f)), trovato(w, p))
    p.termina()
    p.popen.wait(5)
    cerca(w, os.path.dirname(f))
    frase = testo(w, LISTA)
    ok(nome, a == (FATTA, True) and frase and not nessuno(frase), (a, frase))


@caso("i confronti dei nomi: rete, altro nome del server, pipe, prefissi, radici (P6, P14)")
def nomi(w, nome):
    v = w.chiedi(59, 1)  # 100 + i casi che non tornano, in holdSelfTest (aperti.cpp)
    ok(nome, v == 100, v)


# --- la frase nasce dall'esito (P2, P7, P13) ---------------------------------------------------------------
@caso("un nome che Windows non dà: la ricerca non dice «nessuno» e avvisa (P7)")
def senza_nome(w, nome):
    p = avvia("tiene", file("guasto", "zqj-guasto.txt"))
    w.chiedi(56, NOME)
    cerca(w, os.path.join(radice, "guasto"))
    frase, avv = testo(w, LISTA), avviso(w)
    ok(nome, not trovato(w, p) and not nessuno(frase) and "non risponde" in avv, (frase, avv))


@caso("trovato e non ancora nell'elenco: la frase non dice «nessuno», poi la riga arriva")
def appena_nato(w, nome):
    f = file("nuovo", "x.txt")
    vuota(w)
    w.chiedi(52, 1)  # le letture non si prendono più
    time.sleep(0.3)
    p = avvia("tiene", f)
    e = cerca(w, f)
    frase = testo(w, LISTA)
    conta = testo(w, CONTEGGIO)
    w.chiedi(52, 0)
    arriva = aspetta(lambda: w.chiedi(35, p.pid) == 2, 4)
    ok(nome, e == FATTA and frase and "Ness" not in frase and not conta.startswith("0 ") and arriva, (e, frase, conta, bool(arriva)))


@caso("trovato e chiuso con Canc: la ricerca riparte da sola e dice «nessuno» (P2)")
def riparte(w, nome):
    f = file("riparte", "x.txt")
    p = avvia("tiene", f)
    cerca(w, f)
    aspetta(lambda: w.bersagli() == [p.pid], 4)
    if w.bersagli() != [p.pid]:
        raise Fermo("la riga trovata non è la scelta: %s" % w.bersagli())
    frasi = set()
    w.tasto(DEL)
    time.sleep(0.3)
    w.tasto(DEL)  # la conferma
    prima = w.chiedi(24)
    fine = time.monotonic() + 5
    while time.monotonic() < fine:
        frasi.add((w.chiedi(22) % 10, testo(w, LISTA)))
    ok(nome, not p.vivo() and testo(w, LISTA) == "Nessun processo lo tiene aperto" and any(s == OCCUPATA for s, _ in frasi), (sorted(frasi), prima))


@caso("ripartita, trova un altro: si vede, non è scelto, e chiuso anche lui riparte ancora (P2)")
def riparte_altro(w, nome):
    d = cartella("altro")
    p = avvia("tiene", file("altro", "x.txt"))
    cerca(w, d)
    aspetta(lambda: w.bersagli() == [p.pid], 4)
    q = avvia("tiene", file("altro", "y.txt"))  # dopo la ricerca: non compare
    time.sleep(1.5)
    solo = w.chiedi(35, q.pid) == 1
    if w.bersagli() != [p.pid]:
        raise Fermo("la riga trovata non è la scelta: %s" % w.bersagli())
    w.tasto(DEL)
    time.sleep(0.3)
    w.tasto(DEL)
    arriva = aspetta(lambda: w.chiedi(35, q.pid) == 2, 6)
    bersagli = w.bersagli()
    w.tasto(DEL)  # un Canc di troppo: nessuno ha scelto quella riga
    time.sleep(0.4)
    salvo = w.chiedi(1) == 1 and q.vivo()
    w.tasto(HOME)
    aspetta(lambda: w.bersagli() == [q.pid], 2)
    if w.bersagli() != [q.pid]:
        raise Fermo("la seconda riga non si sceglie: %s" % w.bersagli())
    w.tasto(DEL)
    time.sleep(0.3)
    w.tasto(DEL)
    aspetta(lambda: not q.vivo() and w.chiedi(22) % 10 == FATTA and testo(w, LISTA).startswith("Ness"), 6)
    frase = testo(w, LISTA)
    ok(nome, solo and arriva and not bersagli and salvo and not q.vivo() and frase.startswith("Ness"),
       (solo, bool(arriva), bersagli, salvo, q.vivo(), frase))


@caso("finiti da soli due volte: riparte una volta sola, e poi non dice «nessuno» (P2)")
def una_volta(w, nome):
    d = cartella("due-volte")
    p = avvia("tiene", file("due-volte", "x.txt"))
    cerca(w, d)
    q = avvia("tiene", file("due-volte", "y.txt"))
    p.termina()
    a = aspetta(lambda: trovato(w, q), 6)
    r = avvia("tiene", file("due-volte", "z.txt"))
    q.termina()
    time.sleep(4)
    frase = testo(w, LISTA)
    ok(nome, a and not trovato(w, r) and "finiti" in frase, (bool(a), w.chiedi(58, r.pid), frase))


@caso("con il mouse sulla tabella: finito il trovato, la ricerca riparte lo stesso (P2)")
def riparte_fermo(w, nome):
    f = file("fermo", "x.txt")
    p = avvia("tiene", f)
    cerca(w, f)
    w.chiedi(72, 300 << 16 | 600)  # il mouse sulle righe: ordine fermo
    p.termina()
    visto = aspetta(lambda: w.chiedi(22) % 10 == FATTA and testo(w, LISTA) == "Nessun processo lo tiene aperto", 6)
    righe = w.chiedi(30) - 1
    w.chiedi(72, 0)
    ok(nome, visto and righe == 0, (testo(w, LISTA), righe))


@caso("finito mentre si guarda un'altra parte: tornando la ricerca riparte (P2)")
def altra_parte(w, nome):
    f = file("parte", "x.txt")
    p = avvia("tiene", f)
    cerca(w, f)
    w.chiedi(80, SERVIZI)
    p.termina()
    time.sleep(2.5)
    w.chiedi(80, PROCESSI)
    subito = testo(w, LISTA)
    visto = aspetta(lambda: w.chiedi(22) % 10 == FATTA and testo(w, LISTA) == "Nessun processo lo tiene aperto", 6)
    ok(nome, visto, (subito, testo(w, LISTA)))


@caso("«Chiudi l'albero»: finito il padre trovato, il figlio rimasto non si perde senza dirlo")
def albero(w, nome):
    f = file("albero", "x.txt")
    p = avvia("famiglia", "chiude", f)
    q = B["discendenti"](p, 1)[0]
    cerca(w, f)
    aspetta(lambda: w.bersagli() == [p.pid], 4)
    if w.bersagli() != [p.pid]:
        raise Fermo("la riga trovata non è la scelta: %s" % w.bersagli())
    w.con([B["SHIFT"]], DEL)
    avvisi = set()
    fine = time.monotonic() + 5
    while time.monotonic() < fine:
        avvisi.add(avviso(w))
        time.sleep(0.05)
    frase = testo(w, LISTA)
    ok(nome, not p.vivo() and q.vivo() and any("termina" in a for a in avvisi) and frase == "Nessun processo lo tiene aperto", (p.vivo(), q.vivo(), sorted(avvisi), frase))


@caso("con il menu delle righe aperto la ricerca non riparte; chiuso, sì")
def con_menu(w, nome):
    f = file("menu", "x.txt")
    p = avvia("tiene", f)
    cerca(w, f)
    aspetta(lambda: w.bersagli() == [p.pid], 4)
    w.tasto(B["APPS"])
    time.sleep(0.3)
    aperto = bool(w.chiedi(49, 0))
    p.termina()
    time.sleep(2.5)
    fermo = (w.chiedi(22) % 10, w.chiedi(30) - 1, bool(w.chiedi(49, 0)))
    w.tasto(ESC)
    visto = aspetta(lambda: w.chiedi(22) % 10 == FATTA and testo(w, LISTA) == "Nessun processo lo tiene aperto", 6)
    ok(nome, aperto and fermo == (FATTA, 1, True) and visto, (aperto, fermo, testo(w, LISTA)))


@caso("trovato e vivo, ma un menu tiene ferma la tabella: non dice che è finito")
def vivo_fuori(w, nome):
    f = file("fuori", "x.txt")
    vuota(w)
    w.chiedi(52, 1)
    time.sleep(0.3)
    p = avvia("tiene", f)
    cerca(w, f)
    pt = w.chiedi(44, 0)  # l'intestazione del Nome: il menu delle colonne
    w.destro(pt & 0xFFFF, pt >> 16)
    time.sleep(0.3)
    aperto = bool(w.chiedi(49, 0))
    w.chiedi(52, 0)
    time.sleep(2.2)
    frase = testo(w, LISTA)
    w.tasto(ESC)
    w.chiedi(72, 0)
    arriva = aspetta(lambda: w.chiedi(35, p.pid) == 2, 4)
    ok(nome, aperto and frase.startswith("Trovato") and arriva, (aperto, frase, bool(arriva)))


@caso("la ricerca ripartita da sola non ripete gli avvisi")
def senza_avviso(w, nome):
    d = cartella("zitta")
    p = avvia("tiene", file("zitta", "x.txt"))
    cerca(w, d)
    primo = avviso(w)
    aspetta(lambda: not avviso(w), 12)
    p.termina()
    visti = set()
    fine = time.monotonic() + 5
    while time.monotonic() < fine:
        visti.add(avviso(w))
        time.sleep(0.05)
    frase = testo(w, LISTA)
    ok(nome, "Senza diritti" in primo and visti == {""} and frase.startswith("Nessuno"), (primo, sorted(visti), frase))


@caso("durante la ricerca il pannello non dice «Nessun processo» e in fondo non c'è «0 processi» (P13)", impostazioni=DETTAGLIO)
def durante(w, nome):
    w.chiedi(56, RICERCA)
    vuota(w)
    w.testo(file("durante", "x.txt"))
    aspetta(lambda: w.chiedi(22) == 11, 3)
    time.sleep(0.3)
    visto = (w.chiedi(22), testo(w, LISTA), testo(w, PANNELLO), testo(w, CONTEGGIO))
    w.chiedi(56, 0)
    finita(w, 8)
    ok(nome, visto[0] == 11 and visto[1].startswith("Cerco") and not visto[2] and not visto[3].startswith("0 "), visto)


# --- il pannello (P8, P9, P11, P12) --------------------------------------------------------------------------
@caso("pannello: servizi e connessioni che non si leggono sono «—», non spariscono (P11)", impostazioni=DETTAGLIO)
def non_letti(w, nome):
    p = avvia("dorme")
    w.chiedi(56, SVC | TCP)
    w.scegli("processo-prova", [p])
    aspetta(lambda: "Utente: …" not in testo(w, PANNELLO), 4)
    t = testo(w, PANNELLO).splitlines()
    w.chiedi(56, 0)
    aspetta(lambda: "Servizi: —" not in testo(w, PANNELLO).splitlines(), 8)  # riletti dopo DETAIL_REFRESH
    dopo = testo(w, PANNELLO).splitlines()
    ok(nome, "Servizi: —" in t and "Connessioni: —" in t and not [r for r in dopo if r.startswith(("Servizi", "Connessioni"))], (t, dopo))


@caso("pannello: un processo finito ha «—», non i file di quando era vivo né «…» (P8, P9)", impostazioni=DETTAGLIO)
def finito(w, nome):
    p = avvia("tiene", file("finito", "x.txt"))
    w.scegli("processo-prova", [p])
    vivo = aspetta(lambda: letto(w, "x.txt"), 6)
    w.chiedi(72, 300 << 16 | 600)  # l'ordine fermo tiene la riga grigia
    p.termina()
    aspetta(lambda: w.chiedi(9) > 1, 4)
    time.sleep(0.3)
    t = testo(w, PANNELLO).splitlines()
    w.chiedi(72, 0)
    ok(nome, vivo and "File aperti" in t and t[t.index("File aperti") + 1:] == ["—"] and not any("…" in r for r in t), t)


@caso("pannello: finito prima che il dettaglio arrivi, «—» e non «…» (P9)", impostazioni=DETTAGLIO)
def finito_prima(w, nome):
    p = avvia("dorme", exe=copia("zqj-lento-a.exe", "lento"))
    w.chiedi(56, LENTO)
    w.scegli("zqj-lento-a", [p])
    w.chiedi(72, 300 << 16 | 600)
    p.popen.kill()  # è una copia: termina() chiude solo build\\processo-prova.exe
    aspetta(lambda: w.chiedi(9) > 1, 4)
    time.sleep(0.3)
    t = testo(w, PANNELLO).splitlines()
    w.chiedi(72, 0)
    ok(nome, "Comando: —" in t and not any(r.endswith("…") for r in t), t)


@caso("pannello: un dettaglio lento non ferma quello di un altro processo (P12)", impostazioni=DETTAGLIO)
def lento(w, nome):
    p, q = avvia("dorme", exe=copia("zqj-lento-b.exe", "lento")), avvia("dorme")
    w.scegli("processo-prova", [q])
    if not aspetta(lambda: w.chiedi(25) != 0, 10):  # anche una lettura lenta del caso prima è finita
        raise Fermo("il dettaglio non arriva")
    vuota(w)
    w.chiedi(56, LENTO)
    w.testo("zqj-lento-b")
    aspetta(lambda: w.chiedi(7) - 1 == p.pid, 4)
    time.sleep(0.5)  # il dettaglio lento è partito
    fermo = w.chiedi(25) == 0
    vuota(w)
    r = avvia("dorme")  # mai guardato: niente in cache
    t0 = time.monotonic()
    w.testo(str(r.pid))
    arriva = aspetta(lambda: w.chiedi(7) - 1 == r.pid and w.chiedi(25) != 0, 6)
    ms = time.monotonic() - t0
    ok(nome, fermo and arriva and ms < 3, (fermo, round(ms, 2)))


@caso("pannello: due dettagli lenti in fila, il processo guardato non aspetta quello lasciato", impostazioni=DETTAGLIO)
def lenti(w, nome):
    q = avvia("dorme")
    w.scegli(str(q.pid), [q])  # il cursore lontano dalla fila: il terzo non deve essere già letto
    pid = []
    for cart, f in (("zqj-lento", "zqj-fila-1.exe"), ("zqj-lento", "zqj-fila-2.exe"), ("fila", "zqj-fila-3.exe")):
        pid.append(avvia("dorme", exe=copia(f, cart)).pid)  # lenti i primi due, dalla cartella
    time.sleep(6)  # un dettaglio già letto (il primo della tabella) non vale più
    vuota(w)
    w.chiedi(56, LENTO)
    scelto = lambda n: w.chiedi(7) - 1 == pid[n]
    t0 = time.monotonic()
    w.testo("zqj-fila")
    if not aspetta(lambda: scelto(0), 0.3):
        raise Fermo("il primo della fila non è scelto")
    # il primo parte dopo DETAIL_DELAY (80 ms); il secondo, in coda, 1 s dopo (DETAIL_LATE)
    time.sleep(0.2)
    w.tasto(40)
    secondo = aspetta(lambda: scelto(1), 0.4)
    time.sleep(max(0, t0 + 1.05 - time.monotonic()))  # si passa al terzo appena prima che parta il secondo
    t1 = time.monotonic()
    w.tasto(40)
    arriva = aspetta(lambda: scelto(2) and w.chiedi(25) != 0, 6)
    ms = time.monotonic() - t1
    ok(nome, secondo and arriva and ms < 0.6, (bool(secondo), bool(arriva), round(ms, 2)))


def titolo_file(w):
    """Il clic su «File aperti» nel pannello."""
    pt = aspetta(lambda: w.chiedi(54, -1), 3)
    if not pt:
        raise Fermo("il titolo dei file aperti non si vede")
    w.clic(pt & 0xFFFF, pt >> 16)
    w.chiedi(72, 0)


@caso("pannello: «File aperti» aperto mentre il dettaglio è in lettura, i file arrivano subito dopo", impostazioni=CHIUSI)
def aperti_dopo(w, nome):
    p = avvia("tiene", file("subito", "x.txt"), exe=copia("zqj-lento-e.exe", "lento"))
    w.chiedi(56, LENTO)
    w.scegli("zqj-lento-e", [p])
    w.chiedi(52, 1)  # le letture dei processi non si prendono più: non sono loro a richiedere il dettaglio
    titolo_file(w)
    w.chiedi(56, 0)
    arriva = aspetta(lambda: letto(w, "x.txt"), 9)
    w.chiedi(52, 0)
    titolo_file(w)  # chiusi, come prima
    ok(nome, arriva, bool(arriva))


@caso("pannello: riletto dopo la fine, comando e utente già letti restano", impostazioni=CHIUSI)
def riletto(w, nome):
    p = avvia("dorme")
    w.scegli("processo-prova", [p])
    aspetta(lambda: "Utente: …" not in testo(w, PANNELLO), 4)
    voci = lambda: [r for r in testo(w, PANNELLO).splitlines() if r.startswith(("Comando", "Utente"))]
    prima = voci()
    w.chiedi(52, 1)
    p.termina()
    p.popen.wait(5)
    titolo_file(w)  # senza i file in cache il dettaglio si rilegge, e il processo non c'è più
    aspetta(lambda: testo(w, PANNELLO).endswith("—"), 4)
    dopo, t = voci(), testo(w, PANNELLO).splitlines()
    titolo_file(w)
    w.chiedi(52, 0)
    ok(nome, len(prima) == 2 and "dorme" in prima[0] and dopo == prima and t[-1] == "—", (prima, t))


# --- le ricerche superate (P17) e la chiusura ------------------------------------------------------------------
@caso("una ricerca superata smette (P17)")
def superata(w, nome):
    w.chiedi(56, RICERCA)
    vuota(w)
    w.testo(file("superata", "a.txt"))
    partita = aspetta(lambda: w.chiedi(59) == 2, 3)
    vuota(w)
    smette = aspetta(lambda: w.chiedi(59) == 1, 1.0)
    w.testo(os.path.join(radice, "superata"))
    aspetta(lambda: w.chiedi(59) == 2, 3)
    w.testo("\\a.txt")  # il percorso continua: la prima ricerca smette, resta solo la seconda
    time.sleep(1.2)
    quante = w.chiedi(59) - 1
    w.chiedi(56, 0)
    ok(nome, partita and smette and quante <= 1 and finita(w) == FATTA, (bool(partita), bool(smette), quante))


@caso("la finestra si chiude durante una ricerca")
def chiusura(w, nome):
    w.chiedi(56, RICERCA)
    vuota(w)
    w.testo(radice)
    aspetta(lambda: w.chiedi(22) == 11, 3)
    U.PostMessageW(w.h, 0x0010, 0, 0)  # WM_CLOSE
    ok(nome, aspetta(lambda: w.p.poll() is not None, 3))


def main():
    global radice
    a, voluti, exe = sys.argv[1:], [], B["ZT"]
    for i, x in enumerate(a):
        if x == "--caso":
            voluti.append(a[i + 1].casefold())
        if x == "--exe":
            exe = os.path.abspath(a[i + 1])
    if any(c == "z-t-dev" for _, _, c in B["F"]["finestre"]()):
        sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
    scelti = [c for c in casi if not voluti or any(v in c[0].casefold() for v in voluti)]
    if not scelti:
        sys.exit("nessun caso contiene %s" % voluti)
    scelti.sort(key=lambda c: [BASE, DETTAGLIO, CHIUSI].index(c[2]))  # la stessa finestra, casi vicini
    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    radice = os.path.realpath(tempfile.mkdtemp(prefix="zt-aperti-"))
    w, com = None, None
    try:
        for nome, fn, impostazioni in scelti:
            if w is None or com != impostazioni or w.p.poll() is not None:
                if w:
                    w.chiudi()
                com = impostazioni
                open(imp, "w", encoding="utf-8", newline="\r\n").write(impostazioni)
                w = B["Finestra"](["--scala=1"], exe=exe)
                w.exe = exe
            try:
                fn(w, nome)
            except Fermo as e:
                ok(nome, False, "FERMO: %s" % e)
            finally:
                if w.p.poll() is None:
                    w.chiedi(56, 0)
                    w.chiedi(52, 0)
                    w.chiedi(72, 0)
                for p in Proc.tutti:
                    if p.pid != w.p.pid and p.vivo():
                        K.TerminateProcess(p.h, 1)  # avviato qui: anche da una copia fuori da build\
                time.sleep(0.2)
    finally:
        if w:
            w.chiudi()
        for p in Proc.tutti:
            if p.vivo():
                K.TerminateProcess(p.h, 1)
        time.sleep(0.5)
        shutil.rmtree(lungo(radice), ignore_errors=True)
        if os.path.exists(radice):
            print("ATTENZIONE, cartella di prova rimasta:", os.path.basename(radice))
        if prima is not None:
            open(imp, "wb").write(prima)
        elif os.path.exists(imp):
            os.remove(imp)
    print("%d casi su %d, %d falliti" % (len(esiti), len(casi), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
