# [z] — tutte le prove del programma minimo (prove\motore-minimo.cpp) con un comando solo (prompt 210).
#
#   python -I -X utf8 prove/motore-prove.py [--senza-primo-piano] [--caso <testo>]… [--senza-compilare | --exe <file>] [--righe]
#
# Compila il programma minimo (build.bat motore: MSVC e zig senza avvisi), lancia una prova alla volta, legge le
# righe nuove del registro accanto all'exe ed esce con 1 se una prova non va: una riga a 0 o con un numero diverso
# da quello atteso, meno righe di prima, nessuna riga, un'uscita diversa da 0 o un processo che non finisce in
# tempo (lo chiude, con quelli che ha avviato). Le finestre partono ridotte a icona e vanno sotto le altre
# (finestra-prova.py «dietro»), tranne quelle delle prove che vogliono il primo piano.
# --senza-primo-piano: salta le prove che passano davanti alle altre finestre o prendono la tastiera (popup,
#   avviso, avvio, immagine, icona, solo-icona): non con Zyruel al PC a schermo intero (/prova). Dice quali salta.
# --caso <testo> (ripetibile): solo le prove il cui nome contiene il testo. --senza-compilare: l'exe che c'è.
# --exe <file>: un altro exe del programma minimo (il registro è quello accanto a lui). --righe: tutte le righe.
# Fuori di qui: --prova-aggiorna, --prova-admin e --prova-pulizia, che vogliono una fonte firmata
# (prove\aggiornamento-cartella.py). Una prova nuova nel sorgente che non è nell'elenco qui sotto fa uscire con 1.
# APPDATA dei processi di prova è una cartella temporanea: in %APPDATA% non si scrive niente.
import ctypes, os, re, shutil, stat, subprocess, sys, tempfile, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, QUI)
from finti import F, Esiti, casi_voluti  # finestra-prova.py, il conto dei casi e --caso

RADICE = os.path.dirname(QUI)
SORGENTE = os.path.join(QUI, "motore-minimo.cpp")
FINESTRA = os.path.join(QUI, "finestra-prova.py")
CLASSE, ID, REGISTRO = "z-motore-minimo", "z-motore-minimo", "z-motore-minimo-log.txt"
TEMPO_S = 90  # oltre, la prova è bloccata: la più lunga (filtro) ne usa pochi
# Il PID ([00412]) c'è dal prompt 214; le righe di prima non lo hanno e si leggono lo stesso
RIGA = re.compile(r"^\d\d:\d\d:\d\d\.\d{3}(?: \[(\d+)\])?  (.*?)\s+(0x[0-9A-F]+|\d+)\s+-?\d+\.\d\d ms$")
CAMPIONI = ("12:00:00.000  prova prova: senza  0x0001     0.00 ms",
            "12:00:00.000 [00412]  prova prova: senza  0x0001     0.00 ms")

# Come parte una prova: ridotta a icona e poi dietro le altre; davanti (una finestra normale, che si attiva);
# senza finestra
DIETRO, DAVANTI, SENZA = "dietro", "davanti", "senza"


def prova(nome, argomenti, parte, prefissi, almeno=0, attesi=None, liberi=(), ignora=(), primo_piano=False, salto=1):
    """prefissi: le righe del registro che sono di questa prova. almeno: quante, come minimo, delle righe senza un
    valore atteso, tutte a 1. attesi: nome -> i valori, nell'ordine. liberi: righe che ci devono essere, con
    qualunque valore (misure). ignora: inizi di righe che possono esserci o no. primo_piano: va sopra le altre
    finestre. salto: di quante righe di almeno prende il posto una riga «saltata»."""
    return dict(nome=nome, argomenti=argomenti, parte=parte, prefissi=prefissi, almeno=almeno, attesi=attesi or {},
                liberi=liberi, ignora=ignora, primo_piano=primo_piano or parte == DAVANTI, salto=salto)


def con(prefisso, valori):
    return {prefisso + ": " + n: v for n, v in valori.items()}


# I numeri di `almeno` sono le righe di oggi: un caso nuovo le fa crescere (si può alzare il numero), uno che si
# ferma a metà no
PROVE = (
    prova("testi", ["--prova-testi"], DIETRO, ("prova testi:",), almeno=25),
    prova("tooltip", ["--prova-tooltip"], DIETRO, ("prova tooltip:",), almeno=12),
    prova("colonne", ["--prova-colonne"], DIETRO, ("prova colonne:",), almeno=47),
    prova("filtro", ["--prova-filtro"], DIETRO, ("prova filtro:",), almeno=87),
    prova("animazione", ["--prova-animazione"], DIETRO, ("prova animazione:",), almeno=5),
    prova("menu", ["--prova-menu=300"], DIETRO, ("prova menu:",), attesi=con("prova menu", {
        "modificatori che lasciano aperto": [5], "modificatore tenuto premuto lascia la conferma": [1],
        "tasto tenuto premuto lascia la conferma": [1], "modificatori che lasciano la conferma": [5],
        "tasti che annullano la conferma": [2], "opzioni sotto il mouse": [1], "opzioni dopo il layout": [0]}),
        liberi=tuple("prova menu: " + n for n in ("apertura", "tasto", "tasto 90%", "tasto max", "frame", "frame 90%",
                                                   "frame max", "in fondo", "in fondo max"))),
    prova("scambio", ["--prova-scambio"], DIETRO, ("prova scambio:",), attesi=con("prova scambio", {
        "un controllo non è uno scambio": [0], "in corso (round 1)": [1], "richiami dopo il round 1": [1],
        "richiami della seconda finestra dopo il round 1": [1], "scambio ancora in corso": [0, 0],
        "in corso (round 2)": [1], "richiami dopo il round 2": [2], "richiami della seconda finestra dopo il round 2": [2]})),
    prova("chiusura", ["--prova-chiusura"], DIETRO, ("prova chiusura:",),
          attesi=con("prova chiusura", {"pronta": [0]}),
          liberi=("prova chiusura: DestroyWindow", "prova chiusura: coreStateFree")),
    prova("chiusura-gpu-persa", ["--prova-chiusura", "--gpu-persa"], DIETRO, ("prova chiusura:",),
          attesi=con("prova chiusura", {"pronta": [1]}),
          liberi=("prova chiusura: DestroyWindow", "prova chiusura: coreStateFree")),
    prova("scrittura-vuota", ["--prova-scrittura-vuota"], SENZA, ("prova rete:", "prova vuota:"), attesi={
        "prova rete: codici sbagliati": [0], "prova vuota: make": [0], "prova vuota: done(false)": [3],
        "prova vuota: done(true)": [1], "prova vuota: righe non scritto": [3], "prova vuota: righe due fallite": [1],
        "prova vuota: righe fallita saltata fallita": [2], "prova vuota: make saltati": [1]}),
    prova("letture", ["--prova-letture"], SENZA, ("prova letture:",), almeno=47),
    prova("misure", ["--prova-misure"], SENZA, ("prova misure:",), almeno=16, attesi=con("prova misure", dict(
        {"%d%%, %s" % (s, n): [0] for s in (100, 125, 150, 175, 200, 300)
         for n in ("colonne sbagliate", "barra laterale sbagliata", "riscritte diverse")},
        **{"minima e predefinita, cambiate": [0], "da 100% a 300% ogni 5, sbagliate": [0]}))),
    prova("dati", ["--prova-dati"], SENZA, ("prova dati:",), almeno=250,
          attesi={"prova dati: in tutto, controlli che non vanno": [0]},
          liberi=("prova dati: collegamenti, collegamento simbolico provato (0: Windows non lo lascia creare)",)),
    prova("icona-mutex", ["--prova-icona-mutex"], SENZA, ("prova icona (mutex):",), almeno=10),
    prova("icone-menu", ["--prova-icone-menu"], DIETRO, ("prova icone menu:",), almeno=5),
    prova("popup", ["--prova-popup"], DAVANTI, ("prova popup:",), almeno=18),
    prova("avviso", ["--prova-avviso"], DIETRO, ("prova avviso:",), primo_piano=True, attesi=con("prova avviso", {
        "fuoco": [1], "attivabile": [0], "bordo basso fermo": [1], "scomparso": [1], "righe prima dei clic": [5],
        "occupato prima di chiederlo": [0], "occupato appena chiesto": [1], "occupato a schermo": [1],
        "occupato dopo la scomparsa": [0],
        "righe dopo il primo clic": [4], "righe dopo il clic sullo stesso punto": [4],
        "righe dopo il terzo clic veloce": [3], "righe dopo il clic in fondo": [2],
        "righe dopo il clic in un altro punto": [1]}),
        liberi=tuple("prova avviso: " + n for n in ("dal bordo destro", "dal bordo basso", "altezza", "altezza con due",
                                                    "altezza dopo il clic"))),
    prova("avvio", ["--prova-avvio"], DAVANTI, ("prova avvio:",),
          attesi={"prova avvio: icona grande, stato (2 = pronta)": [2]},
          liberi=("prova avvio: primo frame", "prova avvio: frame", "prova avvio: frame 90%", "prova avvio: icona grande, lato")),
    prova("immagine", ["--prova-avvio", "--prova-immagine=4"], DAVANTI, ("prova immagine:",),
          liberi=("prova immagine: lavoro GPU", "prova immagine: lavoro GPU 90%")),
    prova("icona", ["--prova-icona"], DAVANTI, ("prova icona:",), almeno=10, liberi=("prova icona: lato",),
          salto=4),  # col mouse sull'icona una riga sola per tastiera e tasto Menu, che ne danno quattro
    prova("solo-icona", ["--solo-icona"], SENZA, ("prova icona (processo):",), primo_piano=True,
          attesi=con("prova icona (processo)", {
              "pronta": [1], "nell'area di notifica": [1], "secondo avvio, uscito": [1], "tasto destro, menu": [1],
              "chiusa da un altro processo": [1], "finestra rimasta": [0], "mutex libero": [1]}),
          liberi=tuple("prova icona (processo): " + n for n in ("moduli prima", "moduli dopo", "memoria privata (KB)")),
          ignora=("prova icona (processo): modulo nuovo ",)),
)
# Il menu a comparsa che Windows non lascia passare davanti si chiude e lo scrive: chi lancia non ha il diritto
# di prendere il primo piano (un programma di un altro è davanti), e la prova non direbbe niente
NEGATO = "menu a comparsa: primo piano negato"
# La prova che guarda il registro a modo suo (due avvii)
SCRITTURA = "scrittura"
# Argomenti del sorgente che non sono una prova di PROVE: di un'altra prova o di aggiornamento-cartella.py
ALTRI = {"--prova-scrittura", "--prova-aggiorna", "--prova-admin", "--prova-pulizia", "--solo-popup", "--chiudi-icona"}


# --- i processi ------------------------------------------------------------------------------------
# Ogni prova sta in un job: chiude lei e i processi che ha avviato (l'icona ne avvia), e solo quelli; il job
# si chiude da sé, con ciò che contiene, anche se è questo script a essere chiuso da fuori
K = ctypes.windll.kernel32
K.CreateJobObjectW.restype = W.HANDLE
K.CreateJobObjectW.argtypes = [ctypes.c_void_p, W.LPCWSTR]
K.SetInformationJobObject.argtypes = [W.HANDLE, ctypes.c_int, ctypes.c_void_p, W.DWORD]
K.AssignProcessToJobObject.argtypes = [W.HANDLE, W.HANDLE]
K.QueryInformationJobObject.argtypes = [W.HANDLE, ctypes.c_int, ctypes.c_void_p, W.DWORD, ctypes.c_void_p]
K.TerminateJobObject.argtypes = [W.HANDLE, W.UINT]
K.CloseHandle.argtypes = [W.HANDLE]


class Conti(ctypes.Structure):  # JOBOBJECT_BASIC_ACCOUNTING_INFORMATION
    _fields_ = [("tempi", W.LARGE_INTEGER * 4), ("guasti", W.DWORD), ("tutti", W.DWORD), ("attivi", W.DWORD),
                ("chiusi", W.DWORD)]


class Limiti(ctypes.Structure):  # JOBOBJECT_EXTENDED_LIMIT_INFORMATION: serve solo il campo dei flag
    _fields_ = [("tempi", W.LARGE_INTEGER * 2), ("flag", W.DWORD), ("memoria", ctypes.c_size_t * 2),
                ("processi", W.DWORD), ("affinita", ctypes.c_size_t), ("classi", W.DWORD * 2),
                ("io", ctypes.c_ulonglong * 6), ("tetti", ctypes.c_size_t * 4)]


def job_nuovo():
    job = K.CreateJobObjectW(None, None)
    limiti = Limiti(flag=0x2000)  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    if not job or not K.SetInformationJobObject(job, 9, ctypes.byref(limiti), ctypes.sizeof(limiti)):
        sys.exit("il job delle prove non si crea: senza, un processo bloccato resterebbe acceso")
    return job


def vivi(job):
    c = Conti()
    if not K.QueryInformationJobObject(job, 1, ctypes.byref(c), ctypes.sizeof(c), None):
        return 0
    return c.attivi


def lancia(exe, argomenti, parte, ambiente, basta=lambda: False):
    """Lancia l'exe e aspetta che finisca, con i suoi figli. Torna (uscita, problema, PID): problema è None, o il
    testo di un blocco (il processo è stato chiuso). basta(): inutile aspettare oltre, si chiude subito."""
    si = subprocess.STARTUPINFO()
    if parte == DIETRO:
        si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE
    job = job_nuovo()
    p = subprocess.Popen([exe] + argomenti, startupinfo=si, env=ambiente, cwd=os.path.dirname(exe))
    fine = time.monotonic() + TEMPO_S
    try:
        if not K.AssignProcessToJobObject(job, int(p._handle)) and p.poll() is None:
            return None, "il processo non entra nel job: chiuso (PID %d)" % p.pid, p.pid
        if parte == DIETRO:
            while p.poll() is None and time.monotonic() < fine:
                if any(pid == p.pid for _, pid, _ in F["finestre"]((CLASSE,))):
                    time.sleep(0.3)
                    try:  # spostare la finestra di un programma bloccato può aspettare senza fine
                        subprocess.run([sys.executable, "-I", "-X", "utf8", FINESTRA, str(p.pid), "dietro"],
                                       capture_output=True, timeout=10)
                    except subprocess.TimeoutExpired:
                        pass  # la prova va avanti, e se non finisce la chiude il tempo massimo
                    break
                time.sleep(0.05)
        while (p.poll() is None or vivi(job)) and time.monotonic() < fine:
            time.sleep(0.05)
            if basta():
                return None, None, p.pid
        if p.poll() is None or vivi(job):
            return None, "non è finita in %d s: chiusa (PID %d)" % (TEMPO_S, p.pid), p.pid
        return p.returncode, None, p.pid
    finally:
        K.TerminateJobObject(job, 1)  # niente resta acceso, anche con Ctrl+C
        K.CloseHandle(job)
        p.kill()  # per chi non è entrato nel job
        p.wait()


# --- il registro -----------------------------------------------------------------------------------
def misura(f):
    return os.path.getsize(f) if os.path.exists(f) else 0


def letto(f, da):
    """Le righe del registro scritte dopo la posizione da, riconosciute da RIGA."""
    if not os.path.exists(f):
        return []
    with open(f, "rb") as g:
        g.seek(da)
        testo = g.read().decode("utf-8", "replace")
    return [m for m in (RIGA.match(r) for r in testo.splitlines()) if m]


def righe_nuove(f, da):
    """(nome, valore) delle righe del registro scritte dopo la posizione da."""
    return [(m.group(2), int(m.group(3), 0 if m.group(3).startswith("0x") else 10)) for m in letto(f, da)]


def difetto_pid(f, da, lanciati):
    """Il difetto del PID, o "": ogni riga lo porta, e almeno una è di un processo lanciato qui."""
    visti = [m.group(1) and int(m.group(1)) for m in letto(f, da)]
    if None in visti:
        return "righe del registro senza PID"
    if visti and not set(lanciati) & set(visti):
        return "nessuna riga col PID lanciato %s (nel registro %s)" % (lanciati, sorted(set(visti)))
    return ""


def controlla(p, righe):
    """I difetti delle righe di una prova, le righe che dicono di aver saltato qualcosa e quante sono le sue."""
    if any(n == NEGATO for n, _ in righe):
        return ["non provata: Windows ha negato il primo piano (davanti c'è un programma di un altro). Si lancia da un "
                "terminale in primo piano, o si salta con --senza-primo-piano"], [], 0
    mie = [(n, v) for n, v in righe if n.startswith(p["prefissi"]) and not (p["ignora"] and n.startswith(p["ignora"]))]
    if not mie:
        return ["nessuna riga nel registro"], [], 0
    difetti, saltate, visti, senza = [], [], {}, 0
    for n, v in mie:
        visti.setdefault(n, []).append(v)
        if "saltat" in n and v == 0:  # il mouse vero sul menu o sull'icona: non è un difetto, ma si dice
            saltate.append(n)
        elif n in p["attesi"] or n in p["liberi"]:
            pass
        elif p["almeno"]:
            senza += 1
            if v != 1:
                difetti.append("«%s» vale %d" % (n, v))
        else:
            difetti.append("riga non prevista «%s» (%d)" % (n, v))
    for n, attesi in p["attesi"].items():
        if visti.get(n, []) != attesi:
            difetti.append("«%s»: attesi %s, nel registro %s" % (n, attesi, visti.get(n, [])))
    difetti += ["manca «%s»" % n for n in p["liberi"] if n not in visti]
    # le saltate abbassano il minimo di ciò che valgono, non lo tolgono: una prova ferma a metà si vede lo stesso
    if senza + len(saltate) * p["salto"] < p["almeno"]:
        difetti.append("%d righe, ne aspettavo almeno %d" % (senza, p["almeno"]))
    return difetti, saltate, len(mie)


def scrittura(exe, registro, ambiente, dati):
    """--prova-scrittura due volte: con impostazioni.txt in sola lettura il registro ha «non scritto» con il codice
    5 (accesso negato) e il file resta com'era; scrivibile, nessuna riga e il file è quello nuovo."""
    cartella = os.path.join(dati, ID)
    os.makedirs(cartella, exist_ok=True)
    f = os.path.join(cartella, "impostazioni.txt")
    difetti, righe, quante, lanciati = [], [], 0, []
    inizio = misura(registro)
    for sola_lettura in (True, False):
        with open(f, "wb") as g:
            g.write(b"prova=0\r\n")
        if sola_lettura:
            os.chmod(f, stat.S_IREAD)
        da = misura(registro)
        uscita, blocco, pid = lancia(exe, ["--prova-scrittura"], SENZA, ambiente)
        lanciati.append(pid)
        os.chmod(f, stat.S_IREAD | stat.S_IWRITE)
        nuove = righe_nuove(registro, da)
        righe += nuove
        codici = [v for n, v in nuove if n == "impostazioni.txt non scritto"]
        quante += len(codici)
        with open(f, "rb") as g:
            contenuto = g.read()
        come = "in sola lettura" if sola_lettura else "scrivibile"
        if blocco or uscita:
            difetti.append("%s: %s" % (come, blocco or "uscita %d" % uscita))
        if codici != ([5] if sola_lettura else []):
            difetti.append("%s: «impostazioni.txt non scritto» %s" % (come, codici))
        if contenuto != (b"prova=0\r\n" if sola_lettura else b"prova=1\r\n"):
            difetti.append("%s: il file è %r" % (come, contenuto))
    d = difetto_pid(registro, inizio, lanciati)
    if d:
        difetti.append(d)
    return difetti, righe, quante


def nuove_nel_sorgente():
    """Le prove del sorgente che qui non ci sono: «tutte» vuol dire che una nuova non resta fuori in silenzio."""
    with open(SORGENTE, encoding="utf-8") as f:
        nel = set(re.findall(r'__wargv\[i\], L"(--(?:prova|solo|chiudi)-[a-z-]+)', f.read()))
    note = {a.split("=")[0] for p in PROVE for a in p["argomenti"]} | ALTRI
    return sorted(nel - note), len(nel)


def compila():
    r = subprocess.run(["cmd", "/c", ".\\build.bat", "motore"], cwd=RADICE)
    if r.returncode:
        sys.exit("il programma minimo non si compila senza avvisi (build.bat motore)")


def main():
    a = sys.argv[1:]
    voluti = casi_voluti(a)
    exe = None
    resto = list(a)
    while "--caso" in resto:
        i = resto.index("--caso")
        del resto[i:i + 2]
    if "--exe" in resto:
        i = resto.index("--exe")
        if i + 1 == len(resto):
            sys.exit("--exe vuole un file")
        exe = os.path.abspath(resto[i + 1])
        del resto[i:i + 2]
    sconosciute = [x for x in resto if x not in ("--senza-primo-piano", "--senza-compilare", "--righe")]
    if sconosciute:
        sys.exit("opzione sconosciuta: %s (l'uso è in cima al file)" % " ".join(sconosciute))
    nomi = [p["nome"] for p in PROVE] + [SCRITTURA]
    scelti = [n for n in nomi if not voluti or any(v in n for v in voluti)]
    if not scelti:
        sys.exit("nessuna prova contiene %s. Le prove: %s" % (" né ".join(voluti), ", ".join(nomi)))
    aperte = F["finestre"]((CLASSE,))
    if aperte:
        sys.exit("c'è già il programma minimo aperto (PID %s): si chiude per PID" % ", ".join(str(t[1]) for t in aperte))
    if not exe:
        exe = os.path.join(RADICE, "build", "motore-minimo.exe")
        if "--senza-compilare" not in a:
            compila()
    if not os.path.exists(exe):
        sys.exit("non c'è " + exe)
    registro = os.path.join(os.path.dirname(exe), REGISTRO)

    esiti = Esiti()
    nuove, quante = nuove_nel_sorgente()
    if not voluti:
        esiti.ok("le prove del sorgente sono tutte qui%s", not nuove and quante > 0, ": mancano " + " ".join(nuove) if nuove else "")
    esiti.ok("il registro: righe con e senza PID si leggono%s",
             all(m and m.group(2) == "prova prova: senza" for m in map(RIGA.match, CAMPIONI)), "")
    dati = tempfile.mkdtemp(prefix="z-motore-prove-")
    ambiente = {k: v for k, v in os.environ.items() if not k.startswith("ZF_")}
    ambiente["APPDATA"] = dati
    saltate_tutte = []
    try:
        for p in PROVE + (None,):
            nome = p["nome"] if p else SCRITTURA
            if nome not in scelti:
                continue
            if p and p["primo_piano"] and "--senza-primo-piano" in a:
                saltate_tutte.append(nome)
                continue
            t = time.monotonic()
            if p:
                da = misura(registro)
                # i casi del menu a comparsa aspettano ognuno il suo: senza primo piano due minuti per niente
                uscita, blocco, pid = lancia(exe, p["argomenti"], p["parte"], ambiente,
                                        (lambda: any(n == NEGATO for n, _ in righe_nuove(registro, da)))
                                        if nome == "popup" else (lambda: False))
                righe = righe_nuove(registro, da)
                difetti, saltate, mie = controlla(p, righe)
                d = difetto_pid(registro, da, [pid])
                if d:
                    difetti.append(d)
                if blocco or uscita:
                    difetti.insert(0, blocco or "uscita %d" % uscita)
            else:
                difetti, righe, mie = scrittura(exe, registro, ambiente, dati)
                saltate = []
            esiti.ok("%s (righe: %d, %.1f s)" % (nome, mie, time.monotonic() - t), not difetti)
            for d in difetti:
                print("      " + d)
            for s in saltate:
                print("      non provato: " + s)
            if "--righe" in a:
                for n, v in righe:
                    print("      | %s = %d" % (n, v))
    finally:
        shutil.rmtree(dati, ignore_errors=True)
    if saltate_tutte:
        print("saltate (--senza-primo-piano): " + ", ".join(saltate_tutte))
    esiti.chiudi()


if __name__ == "__main__":
    main()
