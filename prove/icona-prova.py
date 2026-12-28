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
«Chiudi» che non toglie l'icona (prompt 155, iconStop): con la variabile ZF_PROVA_ICONA_RESTA=1 nell'ambiente di
`--icona` (solo build di prova) la finestra dell'icona resta come se rifiutasse il messaggio (UIPI), e «Chiudi» del
menu dà l'avviso «Icona non tolta: c'è ancora (accesa con più diritti?)» in una finestra nuova (`--avviso=`):
`destro X Y`, poi `finestra-prova.py <pid del menu> --classe popup clic` sull'ultima voce, e la foto della finestra
che compare (l'avviso dura 4 s). Il processo dell'icona e quella finestra si chiudono per PID.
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

if len(sys.argv) < 2 or sys.argv[1] not in ("clic", "destro", "chiudi", "taskbar", "uipi") or \
        (sys.argv[1] in ("clic", "destro") and len(sys.argv) < 4):
    print(__doc__)
    sys.exit(1)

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
