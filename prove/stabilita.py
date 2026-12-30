# [z]f — stabilità: una sessione lunga con tutto insieme (prompt 140). Una finestra principale di z-f-dev che
# resta aperta per ore, e intorno un ciclo che apre e chiude finestre e schede, cambia cartella, ricarica,
# filtra, apre "Vai a" e l'anteprima, ridimensiona, riduce e ripristina, entra in una cartella con molti
# file; ogni tanto una GPU persa, una lettura lenta e un indirizzo che non risponde, ognuno in un processo
# z-f-dev suo. Ogni 5 minuti misura memoria privata e working set, handle, thread, GDI e USER, e legge le
# righe nuove di build\z-f-log.txt e lo stato di z-f-crash.txt (entrambi accanto all'exe usato, con --exe quello
# della copia). Alla fine: cicli di avvio e chiusura
# del processo, un crash forzato per PID con la ripresa, e il resoconto.
#
# Uso (da Bash, nella cartella del progetto; da PowerShell lo stesso con `python -I -X utf8`):
#   python -I -X utf8 prove/stabilita.py [--ore 8] [--giri N] [--episodio 25] [--campione 300]
#                                        [--avvii 30] [--senza-finale] [--forza] [--exe <file.exe>]
#   python -I -X utf8 prove/stabilita.py --breve        la prova dello script: 12 giri, un episodio ogni 4,
#                                                       un campione ogni 20 s, 3 avvii (circa 5 minuti)
#   --solo <operazione> [--campione-giri 25] [--attesa 5]   ogni giro fa quella sola operazione (finestra = apri e chiudi
#       senza toccarla, molti, entra, ricarica, filtro, vai-a, tasti, anteprima, misura, riduci; sulla principale
#       ricarica-principale, anteprima-principale, scheda, misura-principale, f12; ferma = niente, per --attesa secondi
#       a giro): per sapere quale operazione fa crescere la memoria (prompt 159). Con --solo gli episodi e il finale sono spenti,
#       a meno che si chiedano (--episodio N).
#   --opzioni "--principale --gpu=warp"   argomenti in più per la principale (un'opzione "--" la fa partire come processo a sé:
#       --principale le dà il ruolo di principale, che riceve le cartelle)
#   Un file build\stabilita\STOP (anche vuoto) ferma il ciclo dopo il giro in corso: segue il finale.
# Scrive in build\stabilita\<data-ora>\: eventi.txt (tutto ciò che succede), campioni.csv (le misure) e
# resoconto.md (riscritto a ogni campione e alla fine), con due criteri: la crescita oltre SOGLIA tra GIRO_BASE e
# GIRI_VALUTA (per le misure con verdetto) e, per la sola memoria privata, la pendenza dal GIRO_PENDENZA oltre
# SOGLIA_PENDENZA. Il resoconto da tenere si riassume poi in
# docs/z-f/ARCHITETTURA.md ("Misure e diagnostica") e i cedimenti vanno in docs/z-f/da-sistemare.md.
#
# Niente tasti né mouse veri e niente cattura: solo PostMessage / SendMessageTimeout (come finestra-prova.py)
# e le finestre nuove con una cartella consegnata da fuori (finestre_separate=1), quindi gira anche con lo
# schermo spento o con il salvaschermo (da verificare con una notte vera: /prova, sezione 3). Le sole
# due cose "viste" sono la verifica delle schede, una cattura all'inizio, e il PC fermo da 20 s alla partenza.
#
# Sicurezza (come finestre-prova.py, che questo file carica):
# - solo finestre z-f-dev avviate qui (build con ZF_DEV, dati in %APPDATA%\z-f-dev, rimessi a fine prova),
#   chiuse con WM_CLOSE per HWND e, se non finiscono, per PID; mai per nome, mai le finestre di Zyruel;
# - parte solo senza altri z-f-dev aperti e con il PC fermo da 20 s (--forza salta la pausa, non il resto);
#   se durante il ciclo qualcuno usa il PC (mouse o tastiera da meno di 3 s) il ciclo aspetta;
# - tiene sveglio il sistema (SetThreadExecutionState) finché gira; a batteria non parte (--forza).
import csv, ctypes, datetime, os, re, runpy, shutil, subprocess, sys, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
QUI = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(QUI)
os.environ["ZF_DIETRO"] = "1"  # ogni finestra di prova in fondo, senza prendere il fuoco
FP = runpy.run_path(os.path.join(QUI, "finestra-prova.py"))   # PostMessage, classi delle finestre
FZ = runpy.run_path(os.path.join(QUI, "finestre-prova.py"))   # Prova, i dati di z-f-dev, la sessione
U = ctypes.windll.user32
K = ctypes.windll.kernel32
Prova, Ferma, DATI = FZ["Prova"], FZ["Ferma"], FZ["DATI"]
TEMP = FZ["TEMP"]
CARTELLA = os.path.join(TEMP, "stabilita-ciclo")   # sotto %LOCALAPPDATA%\Temp\z-f-prova (/prova, sezione 3)
USCITA = os.path.join(ROOT, "build", "stabilita")
CRASH = os.path.join(ROOT, "build", "z-f-crash.txt")   # main() lo rimette accanto all'exe usato: z-f-crash.txt si scrive accanto all'exe (app/z-f/main.cpp)
MEMORIA = os.path.join(QUI, "memoria.ps1")
N_FILE, N_MOLTI = 200, 5000
SOGLIA, GIRO_BASE, GIRI_VALUTA = 0.10, 10, 100   # Deciso con Zyruel (18/12/2026): oltre il 10% dal giro 10 al 100
GIRO_PENDENZA = 50   # dal quale si calcola la pendenza della retta sui campioni (resoconto)
# Secondo criterio, sulla memoria privata: pendenza oltre SOGLIA_PENDENZA MB per giro. Deciso con Zyruel (21/12/2026), che
# ha confermato la soglia e la regola del «non valutabile» (meno di 4 campioni dal giro GIRO_PENDENZA); il motivo è
# proposto da Claude: la notte del 20/12 il criterio sopra non scattò al giro 100 (memoria -17,5% in quella finestra) con
# 0,30 MB per giro e oltre 1 GB a fine notte; 0,10 sta a tre volte il residuo misurato dopo la correzione (0,03) e a un
# terzo del difetto. L'handle non ha il criterio: sale a gradino.
SOGLIA_PENDENZA = 0.10
VK = dict(INVIO=0x0D, ESC=0x1B, FINE=0x23, CASA=0x24, SINISTRA=0x25, SU=0x26, GIU=0x28, PAGGIU=0x22, F4=0x73, F5=0x74, F12=0x7B, P=0x50)
MK_MBUTTON = 0x10
K.OpenProcess.restype = ctypes.c_void_p
K.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
K.CloseHandle.argtypes = [ctypes.c_void_p]
U.GetGuiResources.argtypes = [ctypes.c_void_p, W.DWORD]
U.GetGuiResources.restype = W.DWORD
U.IsWindow.argtypes = [W.HWND]
U.SetWindowPos.argtypes = [W.HWND, W.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, W.UINT]
U.GetWindowRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
U.ShowWindow.argtypes = [W.HWND, ctypes.c_int]
U.GetDpiForWindow.argtypes = [W.HWND]
U.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]

# Le righe normali del registro (/prova, sezione 6) e le misure che [z]f scrive da solo; il resto è anomalo
NOMI_NORMALI = {
    "--- avvio", "primo Present GPU", "frame: mediana", "frame: 90%", "frame: 99%", "contesto: attese 90%",
    "contesto: attese 99%", "contesto: peggiore", "sessione: scritture", "sessione: testo lento", "chiusura: file salvati",
    "chiusura: WM_DESTROY", "chiusura: resto di DestroyWindow", "finestra nuova: contenuto", "finestra chiusa: liberata",
    "profilo: finestre raccolte", "riquadri: riaperti", "menu a comparsa: primo frame", "icona nell'area di notifica: pronta",
    "icona all'avvio di Windows",
}
MESSAGGI_LENTI_NORMALI = {0x8034, 0x0113, 0x0006, 0x0281}
RIGA = re.compile(r"^(\d\d:\d\d:\d\d\.\d+)(?: \[\d+\])?\s{2}(.+?)\s+0x([0-9A-Fa-f]+)\s+([\d.,]+) ms\s*$")  # [PID] dal 214


class S:   # lo stato della sessione
    inizio = time.time()
    cartella_uscita = ""
    eventi = None
    p = None            # la Prova della finestra principale
    main_h = 0
    pids = set()        # i PID avviati qui: a fine prova chiusi uno per uno
    giro = 0
    contesto = "avvio"
    campioni = []
    cedimenti = []      # (ora, cosa): ogni cosa che non doveva succedere
    episodi = []        # (giro, tipo, esito, dettaglio)
    anomalie = {}       # (nome, codice) -> {n, max, prima, contesti}
    attese = {}         # le righe che un episodio provoca di proposito: nome -> volte
    vsync = []          # ms di "attesa vsync lunga" (il debito tecnico noto: solo contate)
    contenuto = []      # (giro, ms) di "finestra nuova: contenuto"
    liberata = []       # (giro, ms) di "finestra chiusa: liberata"
    ping_max = 0.0
    ping_nulle = 0
    riavvii = 0
    finale = []         # le righe di esito del finale
    schede_ok = False
    registro = ""
    registro_pos = 0
    crash_prima = None
    pausa_s = 0.0
    solo = ""           # --solo: l'unica operazione del giro (OP_FINESTRA, OP_PRINCIPALE, "finestra", "molti", "ferma")
    ogni_giri = 0       # --campione-giri: un campione ogni N giri, oltre ai giri 10 e 100 e ai multipli di 100
    attesa = 5.0        # --attesa: i secondi di un giro "ferma"
    opzioni = []        # --opzioni "--principale --gpu=warp": argomenti in più alla riga di comando della principale


def ora():
    return datetime.datetime.now().strftime("%H:%M:%S")


def ev(testo, cedimento=False):
    riga = "%s [%s] %s%s" % (ora(), S.contesto, "CEDIMENTO: " if cedimento else "", testo)
    print(riga, flush=True)
    if S.eventi:
        S.eventi.write(riga + "\n")
        S.eventi.flush()
    if cedimento:
        S.cedimenti.append((ora(), "[%s] %s" % (S.contesto, testo)))


def mediana(v):
    v = sorted(v)
    return v[len(v) // 2] if v else None


# --- il sistema: sveglio, corrente, PC fermo ---
def tieni_sveglio():
    K.SetThreadExecutionState(0x80000001)   # ES_CONTINUOUS | ES_SYSTEM_REQUIRED: niente stand-by da inattività finché gira


def a_batteria():
    class SPS(ctypes.Structure):
        _fields_ = [("ac", ctypes.c_ubyte), ("flag", ctypes.c_ubyte), ("pct", ctypes.c_ubyte), ("sf", ctypes.c_ubyte),
                    ("t", W.DWORD), ("tf", W.DWORD)]
    s = SPS()
    return bool(K.GetSystemPowerStatus(ctypes.byref(s))) and s.ac == 0


def aspetta_pc_libero(soglia=3, riprendi=20):
    """Se qualcuno usa il PC il ciclo aspetta che stia fermo da `riprendi` secondi; False se nel frattempo è arrivato STOP"""
    if FZ["libero_s"]() >= soglia:
        return True
    t0 = time.time()
    ev("qualcuno usa il PC: il ciclo aspetta")
    while FZ["libero_s"]() < riprendi:
        if fermare():
            S.pausa_s += time.time() - t0
            return False
        time.sleep(2)
    S.pausa_s += time.time() - t0
    return True


def fermare():
    return os.path.exists(os.path.join(USCITA, "STOP"))


# --- i messaggi alla finestra (PostMessage, come finestra-prova.py) ---
def scala(h):
    return (U.GetDpiForWindow(h) or 96) / 96.0


def lp(x, y):
    return ((int(y) & 0xFFFF) << 16) | (int(x) & 0xFFFF)


def tasto(h, vk, alt=False, ripeti=1):
    for _ in range(ripeti):
        if alt:  # Alt+tasto: WM_SYSKEYDOWN/UP mandati, non messi in coda (finestra-prova.py, tasto … alt)
            for m in (0x104, 0x105):
                U.SendMessageTimeoutW(h, m, vk, 1 << 29, 2, 2000, ctypes.byref(ctypes.c_size_t()))
            continue
        sc = U.MapVirtualKeyW(vk, 4)
        base = 1 | (sc & 0xFF) << 16 | (1 << 24 if (sc & 0xFF00) in (0xE000, 0xE100) else 0)
        U.PostMessageW(h, 0x100, vk, base)
        U.PostMessageW(h, 0x101, vk, base | 0xC0000000)


def testo(h, t):
    for c in t:
        U.PostMessageW(h, 0x102, ord(c), 0)


def clic(h, x, y):
    s = scala(h)
    FP["gesti"].clic(h, int(x * s), int(y * s))


def doppio(h, x, y):
    s = scala(h)
    x, y = int(x * s), int(y * s)
    U.PostMessageW(h, 0x200, 0, lp(x, y))
    for m in (0x201, 0x202, 0x203, 0x202):
        U.PostMessageW(h, m, 0 if m == 0x202 else 1, lp(x, y))


def medio(h, x, y):
    s = scala(h)
    x, y = int(x * s), int(y * s)
    U.PostMessageW(h, 0x200, 0, lp(x, y))
    U.PostMessageW(h, 0x207, MK_MBUTTON, lp(x, y))
    U.PostMessageW(h, 0x208, 0, lp(x, y))


def rotella(h, scatti, ctrl=False):
    r = W.RECT()
    U.GetWindowRect(h, ctypes.byref(r))
    x, y = (r.left + r.right) // 2, (r.top + r.bottom) // 2
    U.PostMessageW(h, 0x20A, (ctypes.c_uint16(scatti * 120).value << 16) | (8 if ctrl else 0), (y << 16) | (x & 0xFFFF))


def misura_finestra(h, w, a):
    U.SetWindowPos(h, 0, 0, 0, int(w * scala(h)), int(a * scala(h)), 0x16)   # SWP_NOMOVE | NOZORDER | NOACTIVATE


def riga_lista(h, i):
    """Il centro (x, y) della riga i della lista, a 96 DPI (la prima sta a 111, ogni riga è alta 26)"""
    return 330, 111 + 26 * i


def viva(h):
    return bool(h) and bool(U.IsWindow(h))


def risponde(p, h, secondi=30):
    """True se la finestra risponde a WM_NULL entro `secondi` (1 s a tentativo); aggiorna il ping peggiore"""
    t0 = time.time()
    while time.time() - t0 < secondi:
        t1 = time.time()
        ms = p.risponde(h)
        if ms is not None:
            S.ping_max = max(S.ping_max, ms)
            return True
        S.ping_nulle += 1
        # SMTO_ABORTIFHUNG torna subito con una finestra bloccata o chiusa: un tentativo al secondo, non un ciclo a vuoto
        time.sleep(max(0.0, 1.0 - (time.time() - t1)))
    return False


# --- le misure del processo ---
def numero(s):
    if "," in s:
        s = s.replace(".", "").replace(",", ".")   # N1 con la cultura italiana: 1.234,5
    return float(s)


def campione_processo(pid):
    """Le misure di un processo: memoria.ps1 per working set, privata, GPU, thread e handle; GDI e USER da GetGuiResources
    (il pannello F12 non li mostra)"""
    out = {}
    try:
        r = subprocess.run(["powershell", "-NoProfile", "-File", MEMORIA, "-Ids", str(pid)], capture_output=True, text=True, errors="replace", timeout=90)
    except subprocess.TimeoutExpired:   # un PowerShell che si pianta non deve fermare la notte: il campione manca e basta
        return None
    m = re.search(r"WS\s+([\d.,]+) MB\s+privata\s+([\d.,]+) MB\s+GPU ded\s+([\d.,]+) MB\s+GPU cond\s+([\d.,]+) MB\s+thread\s+(\d+)\s+handle\s+(\d+)", r.stdout)
    if not m:
        return None
    out["ws"], out["privata"], out["gpu_ded"], out["gpu_cond"] = (numero(m.group(i)) for i in (1, 2, 3, 4))
    out["thread"], out["handle"] = int(m.group(5)), int(m.group(6))
    h = K.OpenProcess(0x1000, False, pid)   # PROCESS_QUERY_LIMITED_INFORMATION
    out["gdi"] = out["user"] = -1
    if h:
        out["gdi"], out["user"] = U.GetGuiResources(h, 0), U.GetGuiResources(h, 1)
        K.CloseHandle(h)
    return out


COLONNE = ["t_s", "giro", "contesto", "finestre", "ws", "privata", "gpu_ded", "gpu_cond", "thread", "handle", "gdi", "user"]


def campiona(motivo):
    p = S.p
    time.sleep(2)   # le finestre appena chiuse hanno finito di liberare
    c = campione_processo(p.pid)
    if not c:
        ev("campione: il processo %d non risponde alle misure" % p.pid, True)
        return
    c.update(t_s=round(time.time() - S.inizio), giro=S.giro, contesto=motivo, finestre=len(p.finestre()))
    S.campioni.append(c)
    nuovo = not os.path.exists(os.path.join(S.cartella_uscita, "campioni.csv"))
    with open(os.path.join(S.cartella_uscita, "campioni.csv"), "a", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, COLONNE)
        if nuovo:
            w.writeheader()
        w.writerow({k: c[k] for k in COLONNE})
    ev("campione (%s, giro %d): privata %.1f MB, ws %.1f MB, handle %d, thread %d, GDI %d, USER %d" % (
        motivo, S.giro, c["privata"], c["ws"], c["handle"], c["thread"], c["gdi"], c["user"]))
    # le righe di F12 con i numeri di adesso, nel registro (messaggio z-f-dev.statistiche, solo build di prova)
    try:
        msg = U.RegisterWindowMessageW("z-f-dev.statistiche")
        U.PostMessageW(S.main_h, msg, 0, 0)
    except Exception:
        pass
    scrivi_resoconto()


# --- il registro ---
def leggi_registro():
    """Le righe nuove di build\\z-f-log.txt dall'ultima lettura, classificate: normali, vsync, o anomale (con il contesto)"""
    if not os.path.exists(S.registro):
        return
    if os.path.getsize(S.registro) < S.registro_pos:   # accorciato o rifatto da un avvio: si riparte dall'inizio
        S.registro_pos = 0
    with open(S.registro, "rb") as f:
        f.seek(S.registro_pos)
        dati = f.read()
        S.registro_pos = f.tell()
    for riga in dati.decode("utf-8", "replace").splitlines():
        if not riga.strip() or "F12 · " in riga:   # le righe di F12 chieste da campiona(): misure, non anomalie
            continue
        if "page fault nel frame" in riga:   # la riga sotto "frame lento": una cosa sola con lei
            continue
        m = RIGA.match(riga)
        if not m:
            registra_anomalia(riga.strip()[:90], "?", 0.0, riga)
            continue
        t, nome, codice, ms = m.group(1), m.group(2), int(m.group(3), 16), numero(m.group(4))
        if nome == "attesa vsync lunga":
            S.vsync.append(ms)
        elif nome == "finestra nuova: contenuto":
            S.contenuto.append((S.giro, ms))
        elif nome == "finestra chiusa: liberata":
            S.liberata.append((S.giro, ms))
        elif nome == "messaggio lento" and codice in MESSAGGI_LENTI_NORMALI:
            pass
        elif nome in NOMI_NORMALI:
            pass
        else:
            registra_anomalia(nome, "0x%X" % codice, ms, riga)


def dove():
    """Il contesto corrente senza il numero del giro: "giro", "episodio gpu", "finale"…"""
    c = S.contesto.split()
    return " ".join(c[:2]) if c[0] == "episodio" else c[0]


def registra_anomalia(nome, codice, ms, riga):
    if dove() == "episodio gpu" and nome in ("GPU persa", "GPU ripristinata"):   # è ciò che l'episodio provoca
        S.attese[nome] = S.attese.get(nome, 0) + 1
        return
    a = S.anomalie.setdefault((nome, codice), dict(n=0, max=0.0, prima=riga.strip()[:140], contesti={}))
    a["n"] += 1
    a["max"] = max(a["max"], ms)
    a["contesti"][dove()] = a["contesti"].get(dove(), 0) + 1


def nome_crash():
    """Il percorso di z-f-crash.txt come si scrive nei messaggi: relativo al progetto, intero se l'exe è su un altro disco"""
    try:
        return os.path.relpath(CRASH, ROOT)
    except ValueError:   # relpath non sa passare da un disco all'altro
        return CRASH


def stato_crash():
    if not os.path.exists(CRASH):
        return None
    return (os.path.getsize(CRASH), os.path.getmtime(CRASH))


def controlla_crash():
    """z-f-crash.txt si scrive in coda (app/z-f/main.cpp, crashFilter: OPEN_ALWAYS, ogni voce con data e ora, PID e versione,
    tetto kCrashMax oltre il quale riparte da capo): appena cresce se ne tiene una copia delle voci nuove con l'ora; se è
    più corto di prima è ripartito, e le voci nuove sono tutte quelle che ci sono"""
    s = stato_crash()
    if s != S.crash_prima:
        copia = os.path.join(S.cartella_uscita, "crash-%s.txt" % datetime.datetime.now().strftime("%H%M%S"))
        testo_crash = ""
        try:
            da = S.crash_prima[0] if S.crash_prima and s and s[0] >= S.crash_prima[0] else 0
            with open(CRASH, "rb") as f:
                f.seek(da)
                nuove = f.read().decode("utf-8", errors="replace")
            with open(copia, "a", encoding="utf-8", newline="") as f:  # "a": due crash nello stesso secondo, due voci nella stessa copia
                f.write(nuove)
            testo_crash = " ".join(nuove.split())
        except OSError:
            pass
        ev("%s è cambiato (%s → %s): %s" % (nome_crash(), S.crash_prima, s, testo_crash), True)
        S.crash_prima = s


# --- una finestra principale, con il suo stato ---
def avvia_principale(cartella):
    p = Prova(S.exe)
    p.inizio_registro = os.path.getsize(p.registro) if os.path.exists(p.registro) else 0
    h = p.avvia(cartella, principale=True, altri=S.opzioni)
    S.pids.add(p.pid)
    S.p, S.main_h = p, h
    return p, h


def prepara_cartella():
    """La cartella di prova: file di testo, tre sottocartelle in cima all'ordine per nome (a-sotto, b-altra, molti)
    e una con tanti file; sotto %LOCALAPPDATA%\\Temp\\z-f-prova, che il codice toglie alla fine"""
    if os.path.isdir(CARTELLA):
        shutil.rmtree(CARTELLA)
    for sotto in ("a-sotto", "b-altra", "molti"):
        os.makedirs(os.path.join(CARTELLA, sotto))
    for i in range(1, N_FILE + 1):
        with open(os.path.join(CARTELLA, "file-%03d.txt" % i), "w", encoding="utf-8") as f:
            f.write("riga %d\n" % i)
    for d in ("a-sotto", "b-altra"):
        for i in range(1, 6):
            with open(os.path.join(CARTELLA, d, "dentro-%d.txt" % i), "w", encoding="utf-8") as f:
                f.write("dentro\n")
    for i in range(1, N_MOLTI + 1):
        with open(os.path.join(CARTELLA, "molti", "m-%05d.txt" % i), "w", encoding="utf-8") as f:
            f.write("m\n")


def verifica_schede(p, h):
    """Le schede si aprono col + e si chiudono col clic centrale sulla seconda: prima di fidarsi, una cattura della
    riga delle schede prima e dopo (le sole cose viste a schermo). Se la cattura non va, niente schede."""
    try:
        def striscia():
            raw, w, a = FP["cattura"](h, False, 500)
            s = scala(h)
            y0, y1, x0, x1 = int(2 * s), int(36 * s), int(258 * s), int(720 * s)
            return b"".join(raw[(y * w + x0) * 4:(y * w + x1) * 4] for y in range(y0, y1))
        prima = striscia()
        clic(h, 491, 19)
        time.sleep(0.8)
        aperta = striscia()
        medio(h, 580, 19)
        time.sleep(0.8)
        dopo = striscia()
        ok = prima != aperta and dopo == prima
        ev("verifica delle schede: %s" % ("ok, aprono e chiudono" if ok else "NON confermata (aperta: %s, tornata com'era: %s): le schede si saltano" % (prima != aperta, dopo == prima)))
        return ok
    except SystemExit as e:
        ev("verifica delle schede: la cattura non va (%s): le schede si saltano" % e)
        return False


# --- il giro ---
def giro():
    p, m = S.p, S.main_h
    g = S.giro
    S.contesto = "giro %d" % g
    if not aspetta_pc_libero():
        return
    if not p.vivo():
        ev("il processo principale %d è finito (codice %s)" % (p.pid, getattr(p.proc, "returncode", "?")), True)
        riparti("finito da solo")
        p, m = S.p, S.main_h
    if not viva(m):
        fin = p.finestre()
        if not fin:
            ev("la finestra principale non c'è più", True)
            riparti("senza finestre")
            p, m = S.p, S.main_h
        else:
            m = S.main_h = fin[-1]
    if not risponde(p, m, 30):
        ev("la principale non risponde da 30 s", True)
        riparti("bloccata")
        p, m = S.p, S.main_h
    if S.solo:
        giro_solo(p, m, g)
        leggi_registro()
        return
    x = finestra_nuova(p, CARTELLA)
    if x:
        azioni_finestra(p, x, g)
        chiudi_finestra(p, x)
    if g % 6 == 0:   # la cartella con 5000 file.
        # Le cadenze (2, 3, 5, 6, 10) dividono 90: il giro 10 e il giro 100, tra cui si misura la crescita, sono nella stessa fase
        op_molti(p, g)
    azioni_principale(p, m, g)
    leggi_registro()


def finestra_nuova(p, cartella):
    """Una cartella consegnata da fuori con finestre_separate=1: una finestra nuova del processo; la finestra, o 0"""
    vecchie = set(p.finestre())
    p.consegna(cartella)
    for _ in range(160):
        nuove = [h for h in p.finestre() if h not in vecchie]
        if nuove:
            time.sleep(1.0)   # il contenuto
            return nuove[0]
        time.sleep(0.05)
    ev("la consegna non ha aperto una finestra nuova (finestre %d)" % len(p.finestre()), True)
    return 0


def chiudi_finestra(p, x):
    if not risponde(p, x, 10):
        ev("la finestra nuova non risponde", True)
    n0 = len(p.finestre())
    p.chiudi(x)
    if not p.attendi_n(n0 - 1, 6):
        ev("la finestra nuova non si chiude entro 6 s", True)
    time.sleep(0.3)


# Le operazioni, una per una: il giro intero le fa tutte insieme, `--solo <nome>` ne ripete una sola (prompt 159: 0,3 MB per
# giro di memoria privata nella notte del 149, e non si sapeva quale operazione la facesse crescere). Il codice è uno solo.
def op_entra(x, g):
    doppio(x, *riga_lista(x, g % 2)); time.sleep(0.6)   # entra in a-sotto o b-altra
    tasto(x, VK["SINISTRA"], alt=True); time.sleep(0.4)  # indietro


def op_ricarica(x, g):
    tasto(x, VK["F5"]); time.sleep(0.4)


def op_filtro(x, g):
    testo(x, "file-0"); time.sleep(0.3); tasto(x, VK["ESC"]); time.sleep(0.2)


def op_vai_a(x, g):
    tasto(x, VK["F4"]); time.sleep(0.2); testo(x, ("sotto", "altra", "Temp")[g % 3]); time.sleep(0.4); tasto(x, VK["ESC"]); time.sleep(0.2)


def op_tasti(x, g):
    clic(x, *riga_lista(x, 8)); time.sleep(0.3)
    tasto(x, VK["GIU"], ripeti=5); tasto(x, VK["PAGGIU"], ripeti=2); tasto(x, VK["FINE"]); tasto(x, VK["CASA"]); time.sleep(0.2)
    rotella(x, -3); rotella(x, 3); rotella(x, 1, ctrl=True); time.sleep(0.2)


def op_anteprima(x, g):
    tasto(x, VK["P"], alt=True); time.sleep(0.3); tasto(x, VK["P"], alt=True); time.sleep(0.3)


def op_misura(x, g):
    misura_finestra(x, 900, 600); time.sleep(0.3); misura_finestra(x, 1100, 720); time.sleep(0.3)


def op_riduci(x, g):
    U.ShowWindow(x, 7); time.sleep(0.4); U.ShowWindow(x, 4); time.sleep(0.4)   # SW_SHOWMINNOACTIVE, SW_SHOWNOACTIVATE


def op_scheda(m, g):
    if S.schede_ok:
        clic(m, 491, 19); time.sleep(0.7); medio(m, 580, 19); time.sleep(0.5)


def op_misura_principale(m, g):
    misura_finestra(m, 1000, 680); time.sleep(0.3)
    U.ShowWindow(m, 7); time.sleep(0.5); U.ShowWindow(m, 4); time.sleep(0.5)


def op_f12(m, g):
    tasto(m, VK["F12"]); time.sleep(0.4); tasto(m, VK["F12"]); time.sleep(0.2)


def op_molti(p, g):
    """La cartella con 5000 file, in una finestra sua: senza doppi clic, che su un file lo aprirebbero"""
    x = finestra_nuova(p, os.path.join(CARTELLA, "molti"))
    if x:
        time.sleep(1.5)
        rotella(x, -8); rotella(x, 8); tasto(x, VK["FINE"]); tasto(x, VK["CASA"]); time.sleep(0.3)
        chiudi_finestra(p, x)


OP_FINESTRA = (("entra", op_entra), ("ricarica", op_ricarica), ("filtro", op_filtro), ("vai-a", op_vai_a), ("tasti", op_tasti),
               ("anteprima", op_anteprima), ("misura", op_misura), ("riduci", op_riduci))   # l'ordine del giro intero
OP_PRINCIPALE = {"ricarica-principale": op_ricarica, "anteprima-principale": op_anteprima, "scheda": op_scheda,
                 "misura-principale": op_misura_principale, "f12": op_f12}
MUOVONO = ("misura", "riduci", "misura-principale")   # muovono o riducono finestre: se qualcuno usa il PC si aspetta prima
SOLO = ("finestra", "molti", "ferma") + tuple(n for n, _ in OP_FINESTRA) + tuple(OP_PRINCIPALE)


def giro_solo(p, m, g):
    """Il giro di `--solo`: una sola operazione, sempre la stessa. "finestra" apre e chiude una finestra senza toccarla,
    "ferma" non fa niente per `--attesa` secondi (per sapere se conta il tempo o i giri)"""
    nome = S.solo
    if nome == "ferma":
        time.sleep(S.attesa)
    elif nome == "molti":
        op_molti(p, g)
    elif nome in MUOVONO and not aspetta_pc_libero():
        return
    elif nome in OP_PRINCIPALE:
        OP_PRINCIPALE[nome](m, g)
    else:
        x = finestra_nuova(p, CARTELLA)
        if x:
            try:   # una finestra che resta aperta falserebbe proprio la memoria che si misura
                for n, f in OP_FINESTRA:
                    if n == nome:
                        f(x, g)
            finally:
                chiudi_finestra(p, x)


def azioni_finestra(p, x, g):
    """Sulla finestra nuova, aperta sulla radice (le prime due righe sono cartelle): entra e torna, ricarica, filtro,
    Vai a, anteprima, tasti, misura, riduci e ripristina"""
    libero = None   # una sola attesa per misura e riduci
    try:
        for n, f in OP_FINESTRA:
            if n in MUOVONO:
                if libero is None:
                    libero = aspetta_pc_libero()
                if not libero:
                    continue
            f(x, g)
    except Exception as e:
        ev("azioni sulla finestra nuova: %r" % (e,), True)


def azioni_principale(p, m, g):
    """Sulla principale, che resta sulla radice, a rotazione: ricarica, scheda, anteprima, ridimensiona e riduci, F12"""
    try:
        if g % 2 == 0:
            op_ricarica(m, g)
        if g % 3 == 0:
            op_scheda(m, g)
        if g % 5 == 0:
            op_anteprima(m, g)
        if g % 6 == 0 and aspetta_pc_libero():
            op_misura_principale(m, g)
        if g % 10 == 0:
            op_f12(m, g)
    except Exception as e:
        ev("azioni sulla principale: %r" % (e,), True)


def riparti(perche):
    """La principale non c'è o non risponde: la chiude per PID, ne avvia una nuova (stesso modo di una ripresa)"""
    p = S.p
    S.riavvii += 1
    ev("riavvio della principale (%s), riavvii %d" % (perche, S.riavvii))
    if S.riavvii > 5:
        raise Ferma("più di 5 riavvii della principale: la prova si ferma")
    campione_dopo = campione_processo(p.pid) if p.vivo() else None
    if campione_dopo:
        ev("misure prima di chiuderla: privata %.1f MB, handle %d, thread %d, GDI %d, USER %d" % (
            campione_dopo["privata"], campione_dopo["handle"], campione_dopo["thread"], campione_dopo["gdi"], campione_dopo["user"]))
    controlla_crash()
    if p.vivo():
        subprocess.run(["taskkill", "/F", "/PID", str(p.pid)], capture_output=True)
        p.fine(5)
    time.sleep(1)
    avvia_principale(CARTELLA)
    time.sleep(2)


# --- gli episodi: ognuno in un processo suo ---
def episodio(tipo):
    S.contesto = "episodio %s (giro %d)" % (tipo, S.giro)
    env = {"gpu": ("ZF_GPU_PERSA", "3500"), "lenta": ("ZF_LETTURA_LENTA", "1500"), "rete": (None, None)}[tipo]
    pe = Prova(S.exe)
    pe.inizio_registro = os.path.getsize(pe.registro) if os.path.exists(pe.registro) else 0
    esito, dettaglio = True, ""
    vecchio_env = os.environ.get(env[0]) if env[0] else None
    try:
        if env[0]:
            os.environ[env[0]] = env[1]
        try:
            if tipo == "rete":   # la finestra deve comparire subito: si misura quanto ci mette (prova di 19/12: 21,5 s)
                t0 = time.time()
                pe.proc = subprocess.Popen([S.exe, "--new-window", r"\\192.0.2.1\prova"], cwd=ROOT)
                pe.pid = pe.proc.pid
                S.pids.add(pe.pid)
                h = 0
                while not h and time.time() - t0 < 60:
                    time.sleep(0.25)
                    fin = pe.finestre()
                    h = fin[0] if fin else 0
                if not h:
                    raise Ferma("la finestra non compare entro 60 s")
                attesa_finestra = time.time() - t0
            else:
                h = pe.avvia(CARTELLA)
        finally:
            if env[0]:   # com'era prima: una variabile già messa da chi lancia lo script non si perde
                if vecchio_env is None:
                    os.environ.pop(env[0], None)
                else:
                    os.environ[env[0]] = vecchio_env
        S.pids.add(pe.pid)
        if tipo == "gpu":
            for _ in range(30):   # la prima finestra disegna dopo 3,5 s e perde il device: la rotellina fa disegnare
                rotella(h, -3); time.sleep(0.25)
            time.sleep(1.5)
            r = "\n".join(pe.righe_registro())
            n_p, n_r = r.count("GPU persa"), r.count("GPU ripristinata")
            esito = n_p == 1 and n_r == 1 and risponde(pe, h, 5)
            dettaglio = "GPU persa %d, ripristinata %d" % (n_p, n_r)
        elif tipo == "lenta":
            pings = []
            for i in range(3):   # ogni lettura dura 1,5 s in più: la finestra deve rispondere lo stesso
                doppio(h, *riga_lista(h, 0));
                for _ in range(6):
                    ms = pe.risponde(h)
                    pings.append(ms)
                    time.sleep(0.25)
                tasto(h, VK["SINISTRA"], alt=True)
                time.sleep(0.5)
            nulli = sum(1 for v in pings if v is None)
            valori = [v for v in pings if v is not None]
            esito = nulli == 0
            dettaglio = "ping %d, senza risposta %d, peggiore %.0f ms" % (len(pings), nulli, max(valori) if valori else 0)
            S.ping_max = max([S.ping_max] + valori)
        else:   # rete: 192.0.2.1 non risponde (TEST-NET-1)
            pings = []
            t0 = time.time()
            while time.time() - t0 < 25:
                pings.append(pe.risponde(h))
                time.sleep(1)
            nulli = sum(1 for v in pings if v is None)
            valori = [v for v in pings if v is not None]
            esito = nulli == 0 and attesa_finestra < 3
            dettaglio = "finestra dopo %.1f s (deve essere subito), ping %d in 25 s, senza risposta %d, peggiore %.0f ms" % (
                attesa_finestra, len(pings), nulli, max(valori) if valori else 0)
            S.ping_max = max([S.ping_max] + valori)
        for w in pe.finestre():
            pe.chiudi(w)
        fine = pe.fine(10)
        if not fine:
            ev("il processo %d dell'episodio non finisce da solo: per PID" % pe.pid, True)
            pe.chiudi_tutte()
            esito = False
        dettaglio += ", processo finito da solo" if fine else ", il processo NON finiva"
    except Ferma as e:
        esito, dettaglio = False, "fermata: %s" % e
        pe.chiudi_tutte()
    except Exception as e:
        esito, dettaglio = False, "errore: %r" % (e,)
        try:
            pe.chiudi_tutte()
        except Exception:
            pass
    time.sleep(1)
    leggi_registro()
    S.episodi.append((S.giro, tipo, esito, dettaglio))
    ev("episodio %s: %s (%s)" % (tipo, "ok" if esito else "NO", dettaglio), not esito)
    S.contesto = "giro %d" % S.giro


# --- il finale ---
def esito_finale(nome, ok, dettaglio=""):
    S.finale.append((nome, ok, dettaglio))
    ev("%s: %s %s" % (nome, "ok" if ok else "NO", dettaglio), not ok)
    return ok


def finale(n_avvii):
    S.contesto = "finale"
    ev("finale: la principale si chiude, poi %d avvii e chiusure e un crash forzato con la ripresa" % n_avvii)
    p = S.p
    p.chiudi_tutte()
    esito_finale("la principale di tutta la sessione si chiude da sola", not p.vivo())
    time.sleep(1)
    leggi_registro()
    tempi, aperti = [], 0
    S.contesto = "avvii"
    for i in range(n_avvii):
        pa = Prova(S.exe)
        t0 = time.time()
        try:
            h = pa.avvia(CARTELLA, principale=True)
            S.pids.add(pa.pid)
            tempi.append(time.time() - t0)
            time.sleep(0.8)
            ok = risponde(pa, h, 5)
            pa.chiudi_tutte()
            if ok and not pa.vivo():
                aperti += 1
        except Ferma as e:
            ev("avvio %d: %s" % (i, e), True)
            pa.chiudi_tutte()
        time.sleep(0.5)
    leggi_registro()
    esito_finale("%d avvii e chiusure, ognuno con la finestra che risponde e il processo che finisce" % n_avvii, aperti == n_avvii,
                 "%d su %d" % (aperti, n_avvii) + (", finestra in %.1f s (mediana)" % mediana(tempi) if tempi else ""))
    # il crash forzato: due finestre, il processo ucciso per PID, schede.txt com'era, il processo nuovo le riapre
    S.contesto = "crash"
    FZ["imposta_dati"]("riapri_schede=1")
    vecchio = os.path.join(DATI, "schede.txt")   # la sessione di prima non deve contare: i dati veri tornano da rimetti_dati()
    if os.path.exists(vecchio):
        os.remove(vecchio)
    pc = Prova(S.exe)
    pc.inizio_registro = os.path.getsize(pc.registro) if os.path.exists(pc.registro) else 0
    try:
        h1 = pc.avvia(CARTELLA, principale=True)
        S.pids.add(pc.pid)
        pc.consegna(os.path.join(CARTELLA, "a-sotto"))
        esito_finale("il crash: due finestre prima", pc.attendi_n(2, 8), "finestre %d" % len(pc.finestre()))
        time.sleep(1.8)   # SESSION_SAVE_DELAY
        prima = FZ["sessione_file"]()
        ucciso = FZ["uccidi"](pc)
        dopo = FZ["sessione_file"]()
        esito_finale("il processo ucciso per PID finisce", ucciso)
        esito_finale("schede.txt resta com'era, con \"aperto=\" e le due finestre", bool(dopo) and dopo == prima and dopo[0].startswith("aperto=") and
                     1 + sum(1 for r in dopo if r.startswith("finestra=")) == 2, "; ".join(dopo[:3]))
        pn = Prova(S.exe)
        pn.inizio_registro = os.path.getsize(pn.registro) if os.path.exists(pn.registro) else 0
        pn.avvia(None, principale=True)
        S.pids.add(pn.pid)
        esito_finale("il processo nuovo riapre le due finestre", pn.attendi_n(2, 12), "finestre %d" % len(pn.finestre()))
        time.sleep(1.5)
        pn.chiudi_tutte()
    except Ferma as e:
        esito_finale("il crash forzato e la ripresa", False, "fermata: %s" % e)
        pc.chiudi_tutte()
    leggi_registro()
    controlla_crash()


# --- il resoconto ---
def pendenza(campioni, chiave):
    """Retta ai minimi quadrati di una misura sul giro: (per giro, all'ora, numero di campioni); None con meno di 4 campioni o
    giri tutti uguali"""
    if len(campioni) < 4 or campioni[-1]["giro"] == campioni[0]["giro"]:
        return None
    n = len(campioni)
    mx, my = sum(x["giro"] for x in campioni) / n, sum(x[chiave] for x in campioni) / n
    sxx = sum((x["giro"] - mx) ** 2 for x in campioni)
    if not sxx:
        return None
    a = sum((x["giro"] - mx) * (x[chiave] - my) for x in campioni) / sxx
    dt = campioni[-1]["t_s"] - campioni[0]["t_s"]
    giri = campioni[-1]["giro"] - campioni[0]["giro"]
    return a, (a * giri / dt * 3600 if dt > 0 else 0.0), n


def pendenza_oltre(per_giro):
    """Il secondo criterio: la pendenza della memoria privata (MB per giro) supera la soglia"""
    return per_giro > SOGLIA_PENDENZA


def scrivi_resoconto(finito=False):
    righe = []
    durata = time.time() - S.inizio
    exe = S.exe
    righe.append("# Stabilità di [z]f: %s" % datetime.datetime.fromtimestamp(S.inizio).strftime("%d/%m/%Y %H:%M"))
    righe.append("")
    try:
        rev = subprocess.run(["git", "-C", ROOT, "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip()
        sporco = bool(subprocess.run(["git", "-C", ROOT, "status", "--porcelain", "--", "app", "core"], capture_output=True, text=True).stdout.strip())
    except Exception:
        rev, sporco = "?", False
    righe.append("- **Build:** `%s`, scritta il %s; sorgenti a `%s`%s" % (
        os.path.relpath(exe, ROOT), datetime.datetime.fromtimestamp(os.path.getmtime(exe)).strftime("%d/%m %H:%M"), rev, " (con modifiche)" if sporco else ""))
    righe.append("- **Durata:** %s%s, **giri:** %d, in pausa perché qualcuno usava il PC: %.0f s, riavvii della principale: %d" % (
        datetime.timedelta(seconds=int(durata)), "" if finito else " (in corso)", S.giro, S.pausa_s, S.riavvii))
    righe.append("- **Schede** col + e il clic centrale: %s" % ("sì" if S.schede_ok else "no (verifica non riuscita)"))
    if S.solo or S.opzioni:
        righe.append("- **Operazione sola:** %s%s; opzioni della principale: %s" % (S.solo or "no (giro intero)", " (%.0f s a giro)" % S.attesa if S.solo == "ferma" else "", " ".join(S.opzioni) or "—"))
    righe.append("")
    righe.append("## Crescite (a finestre chiuse, dal giro %d al giro %d o all'ultimo campione)" % (GIRO_BASE, GIRI_VALUTA))
    righe.append("")
    base = next((x for x in S.campioni if x["giro"] >= GIRO_BASE), None)
    fine = next((x for x in S.campioni if x["giro"] >= GIRI_VALUTA), None)   # il campione del giro 100: la soglia decisa
    ultimo = S.campioni[-1] if S.campioni else None
    righe.append("| Misura | Giro %d | Minimo | Massimo | Ultimo | Crescita netta | Oltre il %d%% al giro %d | Oltre il %d%% all'ultimo |" % (
        GIRO_BASE, int(SOGLIA * 100), GIRI_VALUTA, int(SOGLIA * 100)))
    righe.append("| --- | --- | --- | --- | --- | --- | --- | --- |")
    for chiave, nome, soglia in (("privata", "Memoria privata (MB)", True), ("handle", "Handle", True), ("gdi", "Oggetti GDI", True), ("user", "Oggetti USER", True),
                                  ("thread", "Thread", True), ("ws", "Working set (MB)", False), ("gpu_ded", "GPU dedicata (MB)", False), ("gpu_cond", "GPU condivisa (MB)", False)):
        if not S.campioni or not base:
            righe.append("| %s | — | — | — | — | — | — | — |" % nome)
            continue
        v = [x[chiave] for x in S.campioni]
        b, u = base[chiave], ultimo[chiave]
        netta = u - b
        perc = (netta / b * 100) if b else 0.0
        def oltre(x):
            return ("**SÌ** (%+.1f%%)" if b and (x - b) / b > SOGLIA else "no (%+.1f%%)") % ((x - b) / b * 100 if b else 0.0)
        if not soglia:
            verdetto = ultimo_v = "(solo lettura)"
        elif not fine:
            verdetto = ultimo_v = "non valutabile (meno di %d giri)" % GIRI_VALUTA
        else:
            verdetto, ultimo_v = oltre(fine[chiave]), oltre(u)
        righe.append("| %s | %.1f | %.1f | %.1f | %.1f | %+.1f (%+.1f%%) | %s | %s |" % (nome, b, min(v), max(v), u, netta, perc, verdetto, ultimo_v))
    righe.append("")
    righe.append("Campioni: %d (ogni %d s o a un giro scelto), CSV in `campioni.csv`." % (len(S.campioni), S.intervallo))
    righe.append("")
    # La pendenza della retta sui campioni dal giro GIRO_PENDENZA ha il verdetto (SOGLIA_PENDENZA, motivo accanto alla
    # costante) per la memoria privata; l'handle resta un'informazione
    for chiave, nome, unita in (("privata", "memoria privata", "MB"), ("handle", "handle", "handle")):
        p = pendenza([x for x in S.campioni if x["giro"] >= GIRO_PENDENZA], chiave)
        if p is not None:
            if chiave == "privata":
                verdetto = ("**SÌ**, oltre" if pendenza_oltre(p[0]) else "no, non oltre") + " la soglia di %.2f MB per giro" % SOGLIA_PENDENZA
            else:
                verdetto = "senza verdetto: sale a gradino"
            righe.append("- Pendenza della %s dal giro %d: **%+.3f %s per giro**, %+.1f %s all'ora (retta sui campioni a finestre chiuse, con i picchi degli episodi se ce ne sono; %d campioni; %s)" % (
                nome, GIRO_PENDENZA, p[0], unita, p[1], unita, p[2], verdetto))
        elif chiave == "privata":
            righe.append("- Pendenza della memoria privata dal giro %d: non valutabile (servono almeno 4 campioni dal giro %d, a giri diversi)" % (GIRO_PENDENZA, GIRO_PENDENZA))
    righe.append("")
    righe.append("## Tempi")
    righe.append("")
    if S.contenuto:
        primi = [ms for g, ms in S.contenuto if g <= 100]
        ultimi = [ms for g, ms in S.contenuto[-100:]]
        righe.append("- Finestra nuova, contenuto: %d volte, mediana %.1f ms (primi giri %.1f, ultimi %.1f), peggiore %.1f ms" % (
            len(S.contenuto), mediana([ms for g, ms in S.contenuto]), mediana(primi) or 0, mediana(ultimi) or 0, max(ms for g, ms in S.contenuto)))
    if S.liberata:
        righe.append("- Finestra chiusa, liberata: %d volte, mediana %.1f ms, peggiore %.1f ms" % (len(S.liberata), mediana([ms for g, ms in S.liberata]), max(ms for g, ms in S.liberata)))
    righe.append("- Risposta a WM_NULL: peggiore %.0f ms, senza risposta entro 1 s: %d" % (S.ping_max, S.ping_nulle))
    righe.append("- `attesa vsync lunga` (debito noto): %d righe, mediana %.0f ms, peggiore %.0f ms" % (len(S.vsync), mediana(S.vsync) or 0, max(S.vsync) if S.vsync else 0))
    righe.append("")
    righe.append("## Episodi (GPU persa, lettura lenta, indirizzo che non risponde)")
    righe.append("")
    if S.episodi:
        righe.append("| Giro | Tipo | Esito | Dettaglio |")
        righe.append("| --- | --- | --- | --- |")
        for g, t, ok, d in S.episodi:
            righe.append("| %d | %s | %s | %s |" % (g, t, "ok" if ok else "**NO**", d))
    else:
        righe.append("Nessuno ancora.")
    righe.append("")
    righe.append("## Righe del registro non normali (`/prova` §6)")
    righe.append("")
    if S.anomalie:
        righe.append("| Riga | Codice | Volte | Peggiore (ms) | Dove | Prima riga |")
        righe.append("| --- | --- | --- | --- | --- | --- |")
        for (nome, cod), a in sorted(S.anomalie.items(), key=lambda kv: -kv[1]["n"]):
            righe.append("| %s | %s | %d | %.2f | %s | `%s` |" % (nome, cod, a["n"], a["max"], ", ".join("%s: %d" % kv for kv in sorted(a["contesti"].items())), a["prima"]))
    else:
        righe.append("Nessuna.")
    if S.attese:
        righe.append("")
        righe.append("Attese, provocate dagli episodi gpu: %s." % ", ".join("%s %d" % kv for kv in sorted(S.attese.items())))
    righe.append("")
    righe.append("## Crash e cedimenti")
    righe.append("")
    c = stato_crash()
    righe.append("- `%s`: %s" % (nome_crash(), "non c'è" if c is None else "c'è (%d byte, %s)" % (c[0], datetime.datetime.fromtimestamp(c[1]).strftime("%d/%m %H:%M"))))
    if S.cedimenti:
        for t, d in S.cedimenti:
            righe.append("- %s %s" % (t, d))
    else:
        righe.append("- Nessun cedimento registrato.")
    righe.append("")
    righe.append("## Finale: avvii, chiusure, crash forzato")
    righe.append("")
    if S.finale:
        for nome, ok, d in S.finale:
            righe.append("- %s: **%s** %s" % (nome, "ok" if ok else "NO", d))
    else:
        righe.append("Non ancora fatto.")
    with open(os.path.join(S.cartella_uscita, "resoconto.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(righe) + "\n")


# --- le prove di partenza e il ciclo ---
def parametro(args, nome, default, tipo=float):
    if nome in args:
        i = args.index(nome)
        v = tipo(args[i + 1])
        del args[i:i + 2]
        return v
    return default


def main():
    global CRASH
    args = sys.argv[1:]
    breve = "--breve" in args
    if breve:
        args.remove("--breve")
    forza = "--forza" in args
    if forza:
        args.remove("--forza")
    senza_finale = "--senza-finale" in args
    if senza_finale:
        args.remove("--senza-finale")
    if "--solo" in args:   # prima di --episodio: con --solo niente episodi e niente finale, a meno che li si chieda
        i = args.index("--solo")
        S.solo = args[i + 1] if i + 1 < len(args) else ""
        del args[i:i + 2]
        if S.solo not in SOLO:
            sys.exit("--solo vuole una di queste: %s" % ", ".join(SOLO))
        senza_finale = True
    exe = None
    if "--exe" in args:
        i = args.index("--exe")
        exe = os.path.abspath(args[i + 1])
        del args[i:i + 2]
    ore = parametro(args, "--ore", 0.0 if breve else 8.0)
    giri_max = int(parametro(args, "--giri", 12 if breve else 0))
    episodio_ogni = int(parametro(args, "--episodio", 0 if S.solo else 4 if breve else 25))
    S.intervallo = int(parametro(args, "--campione", 20 if breve else 300))
    S.ogni_giri = int(parametro(args, "--campione-giri", 0))
    S.attesa = parametro(args, "--attesa", 5.0)
    S.opzioni = parametro(args, "--opzioni", "", str).split()
    n_avvii = int(parametro(args, "--avvii", 3 if breve else 30))
    if args:
        sys.exit(__doc__ or "argomenti non riconosciuti: %s" % args)
    S.exe = exe or os.path.join(ROOT, "build", "z-f-dev.exe")
    CRASH = os.path.join(os.path.dirname(S.exe), "z-f-crash.txt")   # con --exe <copia> il crash di un'altra cartella non si vedrebbe
    if not os.path.exists(S.exe):
        sys.exit("non c'è %s: prima cmd //c '.\\build.bat z-f dev'" % S.exe)
    with open(S.exe, "rb") as f:
        if "z-f-dev".encode("utf-16-le") not in f.read():
            sys.exit("%s non è una build con ZF_DEV: userebbe i dati veri in %%APPDATA%%\\z-f" % S.exe)
    aperti = []
    for n in {"z-f-dev.exe", os.path.basename(S.exe).lower()}:
        aperti += FZ["processi"](n)
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    if not forza:
        if FZ["libero_s"]() < 20:
            sys.exit("il PC è fermo da %.0f s (servono 20): qualcuno lo sta usando (--forza per partire lo stesso)" % FZ["libero_s"]())
        if a_batteria():
            sys.exit("il PC è a batteria: con il piano attuale va in stand-by dopo 10 minuti (--forza per partire lo stesso)")
    stampa = datetime.datetime.now().strftime("%Y%m%d-%H%M")
    S.cartella_uscita = os.path.join(USCITA, stampa)
    os.makedirs(S.cartella_uscita, exist_ok=True)
    if os.path.exists(os.path.join(USCITA, "STOP")):
        os.remove(os.path.join(USCITA, "STOP"))
    S.eventi = open(os.path.join(S.cartella_uscita, "eventi.txt"), "a", encoding="utf-8")
    S.registro = os.path.join(os.path.dirname(S.exe), "z-f-log.txt")
    S.registro_pos = os.path.getsize(S.registro) if os.path.exists(S.registro) else 0
    S.crash_prima = stato_crash()
    tieni_sveglio()
    FZ["salva_dati"]()
    FZ["imposta_dati"]("finestre_separate=1")   # una cartella consegnata da fuori apre una finestra nuova
    FZ["imposta_dati"]("riapri_schede=0")       # con 1 la principale riaprirebbe le schede di prima e le coordinate del + non valgono
    ok = False
    try:
        prepara_cartella()
        ev("avvio: %s, ore %s, giri %s, episodio ogni %d giri, campione ogni %d s, uscita %s" % (
            os.path.relpath(S.exe, ROOT), ore or "—", giri_max or "—", episodio_ogni, S.intervallo, S.cartella_uscita))
        p, h = avvia_principale(CARTELLA)
        time.sleep(3)
        S.schede_ok = verifica_schede(p, h)
        leggi_registro()
        S.contesto = "giro 0"
        campiona("inizio")
        ultimo_campione = time.time()
        fine_t = time.time() + ore * 3600 if ore else None
        tipi = ("gpu", "lenta", "rete")
        errori_di_fila = 0
        while True:
            if fermare():
                ev("fermata chiesta (build\\stabilita\\STOP)")
                break
            if fine_t and time.time() >= fine_t:
                break
            if giri_max and S.giro >= giri_max:
                break
            S.giro += 1
            try:   # un errore inatteso in un giro è un cedimento da scrivere, non la fine della notte; Ferma resta fatale
                giro()
                if episodio_ogni and S.giro % episodio_ogni == 0:
                    episodio(tipi[(S.giro // episodio_ogni - 1) % 3])
                controlla_crash()
                a_giro = S.giro in (GIRO_BASE, GIRI_VALUTA) or S.giro % 100 == 0 or (S.ogni_giri and S.giro % S.ogni_giri == 0)
                if a_giro or time.time() - ultimo_campione >= S.intervallo:
                    S.contesto = "giro %d" % S.giro
                    campiona("giro %d" % S.giro if a_giro else "tempo")
                    ultimo_campione = time.time()
                errori_di_fila = 0
            except Ferma:
                raise
            except Exception as e:
                errori_di_fila += 1
                ev("errore nel giro %d: %r (di fila %d)" % (S.giro, e, errori_di_fila), True)
                if errori_di_fila >= 5:
                    raise Ferma("5 errori di fila nei giri: la prova si ferma")
                time.sleep(5)
            if S.giro % 10 == 0:
                scrivi_resoconto()
        campiona("fine")
        if not senza_finale:
            finale(n_avvii)
        ok = not S.cedimenti
    except Ferma as e:
        ev("fermata: %s" % e, True)
    except KeyboardInterrupt:
        ev("interrotta da tastiera", True)
    finally:
        S.contesto = "chiusura"
        K.SetThreadExecutionState(0x80000000)   # ES_CONTINUOUS: di nuovo come prima
        try:
            if S.p:
                S.p.chiudi_tutte()
        except Exception as e:
            ev("chiusura della principale: %r" % (e,))
        for pid in sorted(S.pids):   # ciò che è rimasto: per PID, mai per nome
            if pid in FZ["processi"](os.path.basename(S.exe)):
                ev("il processo %d è ancora vivo: lo chiudo per PID" % pid, True)
                subprocess.run(["taskkill", "/F", "/PID", str(pid)], capture_output=True)
        time.sleep(1)
        leggi_registro()
        controlla_crash()
        FZ["rimetti_dati"]()
        try:
            if os.path.isdir(CARTELLA):
                shutil.rmtree(CARTELLA)
        except OSError as e:
            ev("la cartella di prova non si toglie (%s): `bash prove/cartella.sh --via stabilita-ciclo`" % e)
        scrivi_resoconto(finito=True)
        ev("resoconto: %s" % os.path.join(S.cartella_uscita, "resoconto.md"))
        if S.eventi:
            S.eventi.close()
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
