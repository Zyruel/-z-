# [z]f — la cartella aperta, rinominata o spostata da fuori: dove va la lista (app/z-f/watch.cpp, WM_APP_DIRMOVED).
# Casi con una giunzione (mklink /J) e con cartelle normali; legge il titolo della finestra di prova
# (z-f-dev, ridotta a icona: nessun mouse e nessuna tastiera) e dice ok / ERRORE per ogni caso.
# Uso (da Bash, nella cartella del progetto, con le finestre di prova chiuse; build\z-f-dev.exe già compilato):
#   bash prove/dati-dev.sh salva giunzione      (la finestra scrive recenti.txt di z-f-dev)
#   python -I -X utf8 prove/giunzione-prova.py [unita]
#   bash prove/dati-dev.sh rimetti giunzione
# Con [unita] (una lettera, per esempio Z) la prova si fa su quell'unità collegata: la stessa cartella
# di prova vista dalla condivisione (`net use Z: \\127.0.0.1\C$`, senza amministratore). Vale solo se
# %LOCALAPPDATA% sta su C: e l'unità è la radice di C$ (lo script lo controlla).
# Esce con 1 se un caso fallisce. Le cartelle stanno in %LOCALAPPDATA%\Temp\z-f-prova\giunzione-prova e si
# tolgono alla fine (le giunzioni prima, con rmdir: non si seguono). Finestra chiusa per PID.
import ctypes, os, shutil, subprocess, sys, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
U = ctypes.windll.user32
U.GetWindowTextW.argtypes = [W.HWND, W.LPWSTR, ctypes.c_int]
U.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.POINTER(W.DWORD)]
ENUM = ctypes.WINFUNCTYPE(ctypes.c_bool, W.HWND, W.LPARAM)

progetto = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
exe = os.path.join(progetto, "build", "z-f-dev.exe")
radice = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "giunzione-prova")
unita = (sys.argv[1][0].upper() + ":") if len(sys.argv) > 1 else None


def vista(p):
    """Il percorso come lo vede la finestra: sull'unità collegata, con la sua lettera."""
    if not unita:
        return p
    return unita + "\\" + p[3:]


def titolo(pid):
    t = []

    def cb(h, _):
        p = W.DWORD()
        U.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid:
            b = ctypes.create_unicode_buffer(1024)
            U.GetWindowTextW(h, b, 1024)
            if b.value.startswith("[z]f"):
                t.append(b.value)
        return True

    U.EnumWindows(ENUM(cb), 0)
    return t[0] if t else ""


def aspetta(pid, atteso, secondi):
    """Il titolo atteso entro i secondi, altrimenti l'ultimo letto."""
    fine = time.time() + secondi
    t = ""
    while time.time() < fine:
        t = titolo(pid)
        if t == "[z]f — " + atteso:
            return True, t
        time.sleep(0.1)
    return False, t


def giunzione(nome, destinazione):
    r = subprocess.run(["cmd", "/c", "mklink", "/J", nome, destinazione], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr


def apri(percorso):
    si = subprocess.STARTUPINFO()
    si.dwFlags = subprocess.STARTF_USESHOWWINDOW
    si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: non prende la tastiera di chi scrive
    p = subprocess.Popen([exe, "--new-window", percorso], startupinfo=si)
    ok, t = aspetta(p.pid, percorso, 8)
    return p, ok, t


def rinomina(da, a):
    # `ren` e non os.rename: accetta anche le sole maiuscole. Dal percorso visto dalla finestra: con
    # l'unità collegata la rinomina passa dalla condivisione, come da un altro PC
    r = subprocess.run(["cmd", "/c", "ren", vista(da), os.path.basename(a)], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr


esiti = []


def caso(nome, aperta, azione, atteso):
    """aperta: percorso su cui si apre la finestra; azione(): il cambio da fuori; atteso: il titolo dopo."""
    p, ok, t = apri(vista(aperta))
    try:
        if not ok:
            esiti.append((nome, False, "la finestra non si apre su " + vista(aperta) + ": " + t))
            return
        time.sleep(1.5)  # l'osservatore è pronto dopo le letture
        azione()
        ok, t = aspetta(p.pid, vista(atteso), 5)
        esiti.append((nome, ok, "" if ok else "atteso " + vista(atteso) + ", titolo: " + t))
    finally:
        p.terminate()
        p.wait()


def main():
    if not os.path.exists(exe):
        sys.exit("manca " + exe)
    if unita and not radice.upper().startswith("C:\\"):
        sys.exit("con l'unità collegata la cartella di prova deve stare su C: (qui è " + radice + ")")
    if os.path.exists(radice):
        sys.exit("c'è già " + radice + ": una prova a metà? toglila a mano (le giunzioni prima, con rmdir)")
    os.makedirs(radice)
    try:
        j = lambda *a: os.path.join(radice, *a)
        for d in ("base", "altro", "base\\accanto", "normale", "dentro"):
            os.makedirs(j(d))
        os.makedirs(j("altro", "dest"))
        os.makedirs(j("altro", "Nome"))
        os.makedirs(j("base", "accanto", "sotto"))
        os.makedirs(j("normale", "uno"))
        os.makedirs(j("dentro", "uno"))

        # 1. Giunzione verso una cartella di un'altra cartella (il caso già provato il 4/12)
        giunzione(j("base", "g1"), j("altro", "dest"))
        caso("1 giunzione, destinazione altrove, rinominata", j("base", "g1"), lambda: rinomina(j("base", "g1"), j("base", "g2")), j("base", "g2"))

        # 2. Il difetto: la destinazione sta nella stessa cartella della giunzione
        giunzione(j("base", "g3"), j("base", "accanto"))
        caso("2 giunzione, destinazione accanto, rinominata", j("base", "g3"), lambda: rinomina(j("base", "g3"), j("base", "g4")), j("base", "g4"))

        # 3. Giunzione rinominata col nome della sua destinazione (altrove): resta nella cartella sopra
        giunzione(j("base", "g5"), j("altro", "Nome"))
        caso("3 giunzione rinominata col nome della destinazione", j("base", "g5"), lambda: rinomina(j("base", "g5"), j("base", "Nome")), j("base", "Nome"))

        # 4. Cartella normale rinominata: segue il nome nuovo
        caso("4 cartella normale rinominata", j("normale", "uno"), lambda: rinomina(j("normale", "uno"), j("normale", "due")), j("normale", "due"))

        # 5. Cartella normale, solo le maiuscole: resta sul suo percorso (con le maiuscole nuove)
        caso("5 cartella normale, solo maiuscole", j("normale", "due"), lambda: rinomina(j("normale", "due"), j("normale", "DUE")), j("normale", "DUE"))

        # 6. Cartella normale spostata in un'altra cartella: la lista va dov'è adesso
        caso("6 cartella normale spostata", j("normale", "DUE"), lambda: os.rename(vista(j("normale", "DUE")), vista(j("altro", "DUE"))), j("altro", "DUE"))

        # 7. Cartella dentro una giunzione rinominata: resta sul percorso con la giunzione
        giunzione(j("dentro", "g6"), j("altro", "dest"))
        os.makedirs(j("altro", "dest", "figlia"))
        caso("7 cartella dentro una giunzione, rinominata", j("dentro", "g6", "figlia"), lambda: rinomina(j("altro", "dest", "figlia"), j("altro", "dest", "figlia2")), j("dentro", "g6", "figlia2"))

        # 8. Come il 2, con due rinomine di fila: la seconda parte da un nome già seguito
        giunzione(j("base", "g7"), j("base", "accanto"))
        def due():
            rinomina(j("base", "g7"), j("base", "g8"))
            time.sleep(1.5)
            rinomina(j("base", "g8"), j("base", "g9"))
        caso("8 giunzione, destinazione accanto, rinominata due volte", j("base", "g7"), due, j("base", "g9"))
    finally:
        # le giunzioni prima, senza seguirle: rmdir toglie solo il collegamento. Stanno una cartella
        # sotto la radice (base, dentro), mai più in basso
        for sopra in os.listdir(radice):
            for n in os.listdir(os.path.join(radice, sopra)):
                p = os.path.join(radice, sopra, n)
                if os.lstat(p).st_file_attributes & 0x400:  # FILE_ATTRIBUTE_REPARSE_POINT
                    os.rmdir(p)
        shutil.rmtree(radice)
    for nome, ok, dettaglio in esiti:
        print(("ok      " if ok else "ERRORE  ") + nome + ("" if ok else " — " + dettaglio))
    sys.exit(0 if all(e[1] for e in esiti) else 1)


main()
