"""[z]f — manda alla finestra nascosta del processo con l'icona (z-f-dev.exe --icona) i messaggi che
manderebbe Explorer, senza muovere mouse né tastiera: prova il processo dell'icona (prompt 056) a PC
libero. Il clic vero sull'icona (la consegna di NIN_SELECT e WM_CONTEXTMENU da parte di Windows) non
si può simulare: sta in prove\\solo-zyruel.md.
Uso (da Bash, nella cartella del progetto; prima prove\\libero.ps1: il menu prende il fuoco):
  (build/z-f-dev.exe --icona &)
  python -I -X utf8 prove/icona-prova.py clic X Y [n]   n clic sinistri di fila (doppio clic: 2)
  python -I -X utf8 prove/icona-prova.py destro X Y     clic destro (WM_CONTEXTMENU)
  python -I -X utf8 prove/icona-prova.py chiudi         "Chiudi" del menu: l'icona e il processo finiscono
  python -I -X utf8 prove/icona-prova.py taskbar        TaskbarCreated (Explorer riavviato)
  python -I -X utf8 prove/icona-prova.py uipi [exe]     UIPI senza amministratore (exe: build\\motore-minimo.exe, già compilato)
uipi: un processo elevato non riceve i messaggi di uno meno protetto, e core/tray.cpp li ammette con
ChangeWindowMessageFilterEx (prompt 151). Qui si prova lo stesso meccanismo al contrario: una copia del programma
minimo con l'etichetta di integrità BASSA (icacls) gira a integrità bassa, e i suoi messaggi a una finestra normale
sono bloccati come lo sarebbero quelli di un processo normale verso una finestra elevata. L'icona (--icona) è del
processo normale; la copia bassa fa --chiudi-icona (trayQuit). Senza il filtro la finestra resta e trayQuit aspetta
3 s (provato con la build di prima del 151); col filtro la finestra sparisce e il mutex si libera. Non copre un
processo davvero elevato né TaskbarCreated: restano a mano (prove\\solo-zyruel.md).
«Chiudi» che non toglie l'icona (prompt 155, iconStop; 215): con la variabile ZF_PROVA_ICONA_RESTA=1 nell'ambiente
del processo del menu (solo build di prova) iconStop non manda il messaggio, come se la finestra dell'icona lo
rifiutasse (UIPI), e «Chiudi» dà l'avviso a comparsa «Icona non tolta: c'è ancora (accesa con più diritti?)», senza
aprire finestre. `resta [exe]` fa tutto, senza menu a schermo (ZF_PROVA_MENU_CHIUDI: la scelta è già «Chiudi»), con [z]f spento
(processo di solo menu) e acceso: c'è l'avviso, nessuna finestra in più, e il processo resta finché l'avviso si
vede, anche chiusa la finestra.
X e Y sono le coordinate dello schermo dove si apre il menu. Un clic lontano dal cursore vero il motore
lo prende per Invio sull'icona (trayKeyGesture: il menu con la prima voce evidenziata); per un clic del
mouse X Y sono la posizione del cursore. Il risultato si legge dall'elenco dei
processi (con [z]f spento un solo z-f-dev.exe --menu= in più, anche con più clic) e da build\\z-f-log.txt
("menu a comparsa: primo frame", codice 0 processo solo menu, 1 menu nel [z]f acceso; la finestra del
menu ha la classe z-f-dev-popup).
"""
import ctypes, sys
from ctypes import wintypes

u = ctypes.windll.user32
u.FindWindowW.restype = wintypes.HWND
u.FindWindowW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR]
u.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
u.RegisterWindowMessageW.argtypes = [wintypes.LPCWSTR]

if len(sys.argv) < 2 or sys.argv[1] not in ("clic", "destro", "chiudi", "taskbar", "uipi", "resta") or \
        (sys.argv[1] in ("clic", "destro") and len(sys.argv) < 4):
    print(__doc__)
    sys.exit(1)

if sys.argv[1] == "resta":
    import os, runpy, subprocess, time
    ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    Z = runpy.run_path(os.path.join(ROOT, "prove", "finestre-prova.py"), run_name="finestre")
    exe = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "build", "z-f-dev.exe"))
    if Z["processi"]("z-f-dev.exe"):
        sys.exit("z-f-dev aperti: chiudili per PID")

    def finestre(pid):
        """Le finestre del processo che si vedono: (classe, hwnd)"""
        out = []
        @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
        def una(h, _):
            p = wintypes.DWORD()
            u.GetWindowThreadProcessId(h, ctypes.byref(p))
            if p.value == pid and u.IsWindowVisible(h):
                c = ctypes.create_unicode_buffer(128)
                u.GetClassNameW(h, c, 128)
                out.append((c.value, h))
            return True
        u.EnumWindows(una, 0)
        return out

    def attendi(cosa, s=8):
        t = time.time()
        while time.time() - t < s:
            v = cosa()
            if v:
                return v
            time.sleep(0.05)
        return None

    def avviso(pid):
        return any(c == "z-f-dev-popup-avviso" for c, _ in finestre(pid))

    env = dict(os.environ, ZF_PROVA_ICONA_RESTA="1", ZF_PROVA_MENU_CHIUDI="1", ZF_DIETRO="1")
    Z["salva_dati"]()
    os.makedirs(Z["DATI"], exist_ok=True)
    ok = True
    try:
        icona = subprocess.Popen([exe, "--icona"], env=env)
        if not attendi(lambda: u.FindWindowW("z-f-dev-icona", None)):
            sys.exit("l'icona non compare")
        # 1. [z]f spento: il menu è un processo suo, che senza finestre deve restare finché l'avviso si vede
        menu = subprocess.Popen([exe, "--menu=900,500"], env=env)
        attendi(lambda: avviso(menu.pid))
        time.sleep(1.0)
        ok &= Z["esito"]("spento: l'avviso a comparsa c'è, nel processo del menu", avviso(menu.pid), str(finestre(menu.pid)))
        altri = [p for p in Z["processi"]("z-f-dev.exe") if p not in (icona.pid, menu.pid)]
        ok &= Z["esito"]("spento: nessuna finestra di [z]f né un processo in più",
                         not altri and not any(c == "z-f-dev" for c, _ in finestre(menu.pid)), str(altri))
        try:
            menu.wait(timeout=15)
        except subprocess.TimeoutExpired:
            pass
        ok &= Z["esito"]("spento: il processo del menu finisce da sé, dopo l'avviso", menu.poll() is not None)
        # 2. [z]f acceso: il menu è un thread suo; la finestra chiusa intanto non porta via l'avviso
        si = subprocess.STARTUPINFO()
        si.dwFlags |= 1
        si.wShowWindow = 7  # SW_SHOWMINNOACTIVE
        app = subprocess.Popen([exe, "--new-window"], env=env, startupinfo=si, cwd=ROOT)
        h = attendi(lambda: next((w for c, w in finestre(app.pid) if c == "z-f-dev"), None))
        if not h:
            sys.exit("la finestra di [z]f non compare")
        time.sleep(1.5)
        u.PostMessageW(h, u.RegisterWindowMessageW("z-f-dev.menu"), 0, (500 << 16) | 900)
        attendi(lambda: avviso(app.pid))
        ok &= Z["esito"]("acceso: l'avviso a comparsa c'è, nel processo di [z]f", avviso(app.pid), str(finestre(app.pid)))
        ok &= Z["esito"]("acceso: nessun processo in più", not [p for p in Z["processi"]("z-f-dev.exe") if p not in (icona.pid, app.pid)])
        u.PostMessageW(h, 0x10, 0, 0)  # WM_CLOSE: l'unica finestra
        time.sleep(1.0)
        ok &= Z["esito"]("acceso: chiusa la finestra l'avviso resta", app.poll() is None and avviso(app.pid))
        try:
            app.wait(timeout=15)
        except subprocess.TimeoutExpired:
            pass
        ok &= Z["esito"]("acceso: poi il processo finisce da sé", app.poll() is not None)
    finally:
        for p in Z["processi"]("z-f-dev.exe"):  # solo quelli nati qui (prima non ce n'erano)
            subprocess.run(["taskkill", "/PID", str(p), "/F"], capture_output=True)
        Z["rimetti_dati"]()
    sys.exit(0 if ok else 1)

if sys.argv[1] == "uipi":
    import os, re, shutil, subprocess, tempfile, time
    exe = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "build", "motore-minimo.exe"))
    basso = os.path.join(tempfile.gettempdir(), "z-icona-uipi")  # nessuna cancellazione: la cartella si riusa
    os.makedirs(basso, exist_ok=True)
    subprocess.run(["icacls", basso, "/setintegritylevel", "(OI)(CI)L"], capture_output=True, check=True)
    copia = os.path.join(basso, "motore-minimo.exe")
    shutil.copy(exe, copia)
    log = os.path.join(basso, "z-motore-minimo-log.txt")
    if os.path.exists(log):
        os.remove(log)
    icona = subprocess.Popen([exe, "--icona"])  # integrità normale: ha la finestra dell'icona
    time.sleep(2)
    chiudi = subprocess.Popen([copia, "--chiudi-icona"], cwd=basso)  # integrità bassa (l'etichetta del file)
    try:
        chiudi.wait(timeout=15)
    except subprocess.TimeoutExpired:
        chiudi.kill()
    time.sleep(1)
    icona.kill()
    righe = open(log, encoding="utf-8", errors="replace").read().splitlines() if os.path.exists(log) else []
    for r in righe:
        print(re.sub(r"^[\d:.]+(?: \[\d+\])?  ", "", r))  # via l'ora e, dal 214, il PID
    ok = any("finestra rimasta" in r and "0x0000" in r for r in righe) and any("mutex libero" in r and "0x0001" in r for r in righe)
    print("OK: la chiusura da un processo a integrità bassa arriva (UIPI)" if ok else "NO: la finestra dell'icona è rimasta o il mutex è preso (UIPI blocca il messaggio?)")
    sys.exit(0 if ok else 1)

h = u.FindWindowW("z-f-dev-icona", None)  # classe dell'icona (kTrayClass, core/tray.cpp) con ZF_ID della build di prova
print("finestra dell'icona:", hex(h) if h else "NON TROVATA")
if not h:
    sys.exit(1)

WM_APP = 0x8000
NIN_SELECT = 0x400
WM_CONTEXTMENU = 0x7B
cmd = sys.argv[1]
if cmd in ("clic", "destro"):
    x, y = int(sys.argv[2]), int(sys.argv[3])
    n = int(sys.argv[4]) if len(sys.argv) > 4 else 1
    ev = NIN_SELECT if cmd == "clic" else WM_CONTEXTMENU
    wp = (x & 0xFFFF) | ((y & 0xFFFF) << 16)  # versione 4: x e y dello schermo in wParam
    lp = ev | (1 << 16)                       # l'evento, e l'id dell'icona
    for _ in range(n):
        print("post", cmd, x, y, u.PostMessageW(h, WM_APP + 1, wp, lp))
elif cmd == "chiudi":
    print("post chiudi", u.PostMessageW(h, u.RegisterWindowMessageW("z-f-dev.icona-chiudi"), 0, 0))
elif cmd == "taskbar":
    print("post TaskbarCreated", u.PostMessageW(h, u.RegisterWindowMessageW("TaskbarCreated"), 0, 0))
else:
    print(__doc__)
    sys.exit(1)
