# [z]t — le App di avvio (app/z-t/run.cpp) lette da chiavi e cartelle finte: una sorgente che non si legge non vale
# «non c'è niente», un exe su un server spento non ferma l'elenco, l'exe giusto del comando, il verso dello Spazio.
#
# Niente di chi usa il PC: z-t-dev parte con --avvio-prova=avvio, quindi legge e scrive solo sotto
# HKCU\Software\z-t-prova\avvio, creata e tolta qui, e in cartelle temporanee. Solo messaggi alla finestra.
#
# Uso (da Bash, nella cartella del progetto), con build\z-t-dev.exe e build\processo-prova.exe compilati:
#   python -I -X utf8 prove\zt-avvio-prova.py [--caso <testo>]…
# impostazioni.txt di z-t-dev viene sostituito per la prova e poi rimesso. Esce con 1 se un caso non torna.
import ctypes, os, runpy, shutil, subprocess, sys, tempfile, time, winreg
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")  # la finestra di prova e le sue domande
C, F, Finestra, Fermo = B["C"], B["F"], B["Finestra"], B["Fermo"]
U, PROVA = B["U"], B["PROVA"]
CTRL, ESC, SPACE, HOME = B["CTRL"], B["ESC"], B["SPACE"], B["HOME"]
CHIAVE = r"Software\z-t-prova\avvio"
CV = r"\Software\Microsoft\Windows\CurrentVersion"
RUN_U, RUN_T = CHIAVE + r"\HKCU" + CV + r"\Run", CHIAVE + r"\HKLM" + CV + r"\Run"
RUN_32 = CHIAVE + r"\HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Run"
APP_U, APP_T = (CHIAVE + "\\" + r + CV + r"\Explorer\StartupApproved\Run" for r in ("HKCU", "HKLM"))
# TEST-NET-1 (RFC 5737): nessun PC ha questi indirizzi. Ogni prova ne prende due suoi, perché Windows ricorda per un
# po' chi non risponde e la seconda volta l'errore arriva subito
SPENTI = [r"\\192.0.2.%d\zqj\spento.exe" % (1 + (int(time.time()) + i) % 250) for i in (0, 1)]
NOME, EDITORE, DOVE, STATO, COMANDO, EXE, VOCE = range(7)  # RC_*, poi i due campi in più della domanda 46
ACCESA, SPENTA = b"\x02" + bytes(11), b"\x03" + bytes(11)

A = ctypes.windll.advapi32
A.ConvertStringSecurityDescriptorToSecurityDescriptorW.argtypes = [W.LPCWSTR, W.DWORD, ctypes.POINTER(ctypes.c_void_p), ctypes.c_void_p]
A.RegSetKeySecurity.argtypes = [W.HKEY, W.DWORD, ctypes.c_void_p]


def valore(chiave, nome, dato, tipo=None):
    with winreg.CreateKey(winreg.HKEY_CURRENT_USER, chiave) as h:
        winreg.SetValueEx(h, nome, 0, tipo or (winreg.REG_BINARY if isinstance(dato, bytes) else winreg.REG_SZ), dato)


def togli(chiave, nome):
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, chiave, 0, winreg.KEY_SET_VALUE) as h:
        winreg.DeleteValue(h, nome)


def approvata(chiave, nome):
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, chiave) as h:
            return winreg.QueryValueEx(h, nome)[0][0]
    except FileNotFoundError:
        return None


class Negata:
    """La chiave di prova non si legge (KEY_QUERY_VALUE negato a tutti) finché si è dentro il with."""
    def __init__(self, chiave):
        assert chiave.startswith(CHIAVE)
        self.chiave = chiave

    def metti(self, sddl):
        sd = ctypes.c_void_p()
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, self.chiave, 0, 0x40000) as h:  # WRITE_DAC
            if not A.ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl, 1, ctypes.byref(sd), None) or \
               A.RegSetKeySecurity(W.HKEY(int(h)), 4, sd):
                raise Fermo("permessi della chiave di prova non cambiati")

    def __enter__(self):
        self.metti("D:(D;;0x1;;;WD)(A;;KA;;;WD)")

    def __exit__(self, *_):
        self.metti("D:(A;;KA;;;WD)")


class Avvio(Finestra):
    def __init__(self, *args):
        super().__init__(["--avvio-prova=avvio", "--scala=1", *args])

    def parte(self, n):
        self.con([CTRL], ord(str(n)))
        time.sleep(0.4)

    def rileggi(self, secondi=1.0):
        """Le App di avvio si rileggono a ogni apertura della parte."""
        self.parte(1)
        self.parte(3)
        time.sleep(secondi)

    def campo(self, riga, c):
        out = ""
        while len(out) < 400:
            r = self.chiedi(46, riga << 24 | c << 16 | len(out))
            if not r:
                return out
            out += chr(r)
        return out

    def righe(self, *campi):
        """{voce: campo, o campi}, nella vista di adesso."""
        n = self.chiedi(30) - 1
        return {self.campo(i, VOCE): self.campo(i, campi[0]) if len(campi) == 1 else tuple(self.campo(i, c) for c in campi)
                for i in range(n)}

    def avviso(self):
        out = ""
        while len(out) < 300:
            r = self.chiedi(28, len(out))
            if not r:
                return out
            out += chr(r)
        return out


def aspetta(fn, secondi=6.0):
    fine = time.monotonic() + secondi
    while True:
        v = fn()
        if v or time.monotonic() > fine:
            return v
        time.sleep(0.1)


def main():
    a = sys.argv[1:]
    voluti = [a[i + 1].casefold() for i, x in enumerate(a) if x == "--caso" and i + 1 < len(a)]
    if any(c == "z-t-dev" for _, _, c in F["finestre"]()):
        sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
    casi, esiti = [], []
    st = {"w": None, "dir": None}

    def caso(nome):
        def f(fn):
            casi.append((nome, fn))
            return fn
        return f

    def ok(nome, vero, visto=""):
        esiti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome), flush=True)
        if not vero and visto != "":
            print("      visto:", visto)

    def apri(*args):
        st["w"] = Avvio(*args)
        return st["w"]

    # --- una sorgente che non si legge (S11) ---------------------------------------------------------
    @caso("StartupApproved che non si legge: la voce spenta non appare accesa, e si dice")
    def approvate_negate(nome):
        valore(RUN_U, "zqj-spenta", r"C:\zqj\a.exe")
        valore(RUN_T, "zqj-altra", r"C:\zqj\b.exe")
        valore(APP_U, "zqj-spenta", SPENTA)
        with Negata(APP_U):
            w = apri("--parte=avvio")
            viste, testo = w.righe(STATO), w.avviso()
            time.sleep(4.5)  # l'avviso scade
            w.rileggi()
            ancora = w.righe(STATO)
            ok("un errore già detto non si ridice a ogni rilettura", not w.avviso(), w.avviso())
        w.rileggi()
        dopo = w.righe(STATO)
        ok(nome, viste == ancora == {"zqj-altra": "Accesa"} and "Registro dell'utente" in testo and "errore 5" in testo
           and dopo == {"zqj-altra": "Accesa", "zqj-spenta": "Spenta"}, (viste, testo, ancora, dopo))

    @caso("Run che non si legge più: le righe di prima restano, con il loro stato, e si dice")
    def run_negata(nome):
        valore(RUN_U, "zqj-spenta", r"C:\zqj\a.exe")
        valore(RUN_T, "zqj-altra", r"C:\zqj\b.exe")
        valore(APP_U, "zqj-spenta", SPENTA)
        w = apri("--parte=avvio")
        prima = w.righe(STATO)
        with Negata(RUN_U):
            togli(RUN_T, "zqj-altra")  # la sorgente che si legge resta vera: una voce tolta se ne va
            w.rileggi()
            viste, testo = w.righe(STATO), w.avviso()
            w.rileggi()
            viste2 = w.righe(STATO)
        ok(nome, prima == {"zqj-altra": "Accesa", "zqj-spenta": "Spenta"} and viste == viste2 == {"zqj-spenta": "Spenta"}
           and "Registro dell'utente" in testo, (prima, viste, viste2, testo))

    @caso("cartella Esecuzione automatica che non si legge: le righe di prima restano, e si dice")
    def cartella_negata(nome):
        d = os.path.join(st["dir"], "utente")
        open(os.path.join(d, "zqj.bat"), "w").close()
        w = apri("--parte=avvio")
        prima = w.righe(STATO)
        nega = lambda come: subprocess.run(["icacls", d, *come], capture_output=True, check=True)
        nega(["/deny", "*S-1-1-0:(RD)"])
        try:
            w.rileggi()
            viste, testo = w.righe(STATO), w.avviso()
        finally:
            nega(["/remove:d", "*S-1-1-0"])
        ok(nome, prima == viste == {"zqj.bat": "Accesa"} and "Cartella dell'utente" in testo, (prima, viste, testo))

    @caso("una chiave o una cartella che non c'è: nessun avviso, e le voci di prima se ne vanno")
    def manca(nome):
        valore(RUN_U, "zqj-una", r"C:\zqj\a.exe")
        valore(RUN_T, "zqj-altra", r"C:\zqj\b.exe")
        open(os.path.join(st["dir"], "utente", "zqj.bat"), "w").close()
        w = apri("--parte=avvio")
        prima = w.righe(STATO)
        winreg.DeleteKey(winreg.HKEY_CURRENT_USER, RUN_U)
        shutil.rmtree(os.path.join(st["dir"], "utente"))
        w.rileggi()
        ok(nome, len(prima) == 3 and w.righe(STATO) == {"zqj-altra": "Accesa"} and not w.avviso(), (prima, w.righe(STATO), w.avviso()))

    @caso("lista vuota: dice «non lette» se una sorgente non si legge, «Nessuna app di avvio» se no")
    def vuota(nome):
        w = apri("--parte=avvio")
        niente = (w.chiedi(30), w.chiedi(47, 0), w.chiedi(47, 1))
        valore(RUN_U, "zqj-una", r"C:\zqj\a.exe")
        with Negata(RUN_U):
            w.rileggi()
            negata = (w.chiedi(30), w.chiedi(47, 0), w.chiedi(47, 1))
        ok(nome, niente == (1, 2, 1) and negata == (1, 2, 2), (niente, negata))

    @caso("collegamenti della cartella: a un exe, a una cartella, a un file che non c'è")
    def collegamenti(nome):
        d = os.path.join(st["dir"], "utente")
        mete = {"zqj-exe": os.path.join(os.environ["SystemRoot"], "System32", "cmd.exe"), "zqj-cartella": st["dir"],
                "zqj-manca": os.path.join(st["dir"], "manca.exe")}
        for n, m in mete.items():  # i percorsi nell'ambiente, mai nel testo del comando
            subprocess.run(["powershell", "-NoProfile", "-Command", "$s=(New-Object -ComObject WScript.Shell).CreateShortcut($env:ZQJ_L);"
                            "$s.TargetPath=$env:ZQJ_M;$s.Save()"], check=True,
                           env={**os.environ, "ZQJ_L": os.path.join(d, n + ".lnk"), "ZQJ_M": m})
        w = apri("--parte=avvio")
        viste = w.righe(NOME, EXE)
        exe = {k: os.path.normcase(v[1]) for k, v in viste.items()}
        ok(nome, exe == {"zqj-exe.lnk": os.path.normcase(mete["zqj-exe"]), "zqj-cartella.lnk": os.path.normcase(mete["zqj-cartella"]), "zqj-manca.lnk": ""}
           and viste["zqj-manca.lnk"][0] == "zqj-manca" and viste["zqj-exe.lnk"][0] != "zqj-exe", viste)

    # --- un exe su un server spento (S12) -------------------------------------------------------------
    @caso("exe su un server spento: le altre voci ci sono subito, con il loro nome")
    def server_spento(nome):
        valore(RUN_U, "zqj-0lenta", SPENTI[0])
        valore(RUN_U, "zqj-1lenta", SPENTI[1] + " /a b c")
        valore(RUN_U, "zqj-locale", '"%s"' % os.path.join(os.environ["SystemRoot"], "System32", "cmd.exe"))
        w = apri()
        t0 = time.monotonic()
        w.parte(3)
        pieno = aspetta(lambda: w.chiedi(30) - 1 == 3 and w.chiedi(47, 0) == 2, 2.0)
        viste = w.righe(NOME, EXE)
        ok(nome, pieno and viste["zqj-0lenta"] == ("zqj-0lenta", "") and viste["zqj-locale"][1].lower().endswith("cmd.exe")
           and viste["zqj-locale"][0] != "zqj-locale", (pieno, viste, round(time.monotonic() - t0, 1)))
        # Mentre il server non risponde la parte si rilegge e l'interruttore scrive
        valore(RUN_U, "zqj-nuova", r"C:\zqj\n.exe")
        w.rileggi()
        ok("exe su un server spento: intanto l'elenco si rilegge", "zqj-nuova" in w.righe(STATO), w.righe(STATO))
        w.tasto(HOME)
        w.tasto(SPACE)
        time.sleep(0.8)
        ok("exe su un server spento: intanto lo Spazio scrive", approvata(APP_U, "zqj-locale") == 3, approvata(APP_U, "zqj-locale"))  # «Processore dei comandi…» è la prima
        ok("exe su un server spento: la ricerca è ancora in corso", w.chiedi(47, 2) == 2)  # se no il caso non prova niente
        valore(RUN_U, "zqj-1lenta", "cmd")  # intanto cambia comando: la risposta vecchia non vale
        w.rileggi()
        ok("exe su un server spento: la ricerca finisce, e le righe restano", aspetta(lambda: w.chiedi(47, 2) == 1, 90.0) and
           len(w.righe(STATO)) == 4, w.righe(STATO))
        v = w.righe(NOME, EXE)
        ok("exe su un server spento: un comando cambiato intanto tiene il suo exe", v["zqj-1lenta"] == (v["zqj-locale"][0], v["zqj-1lenta"][1]) and
           v["zqj-1lenta"][1].lower().endswith("cmd.exe"), v)

    @caso("exe in rete che risponde: la riga prende il suo nome; se prima non c'era, alla rilettura")
    def server_acceso(nome):
        d = r"\\localhost\%s$%s" % (st["dir"][0], st["dir"][2:])  # la cartella di prova, vista come quella di un altro PC
        if not os.path.exists(d):
            raise Fermo("la condivisione amministrativa di questo PC non si apre")
        cmd = os.path.join(os.environ["SystemRoot"], "System32", "cmd.exe")
        shutil.copyfile(cmd, os.path.join(st["dir"], "zqj c'è.exe"))
        valore(RUN_U, "zqj-0c", os.path.join(d, "zqj c'è.exe") + " /a")
        valore(RUN_U, "zqj-1dopo", os.path.join(d, "dopo.exe"))
        w = apri("--parte=avvio")
        fermo = lambda: aspetta(lambda: w.chiedi(47, 2) == 1, 10.0)
        fermo()
        viste = w.righe(NOME, EXE)
        shutil.copyfile(cmd, os.path.join(st["dir"], "dopo.exe"))
        w.rileggi()
        fermo()
        dopo = w.righe(NOME, EXE)
        ok(nome, viste["zqj-0c"][0] != "zqj-0c" and viste["zqj-0c"][1] == os.path.join(d, "zqj c'è.exe") and viste["zqj-1dopo"] == ("zqj-1dopo", "")
           and dopo["zqj-1dopo"] == (viste["zqj-0c"][0], os.path.join(d, "dopo.exe")) and dopo["zqj-0c"] == viste["zqj-0c"], (viste, dopo))

    @caso("cartella Esecuzione automatica su un server: risponde, si legge; spento, le righe restano e il resto arriva subito")
    def cartella_rete(nome):
        d = os.path.join(st["dir"], "utente")
        rete = r"\\localhost\%s$%s" % (d[0], d[2:])
        if not os.path.exists(rete):
            raise Fermo("la condivisione amministrativa di questo PC non si apre")
        open(os.path.join(d, "zqj.bat"), "w").close()
        valore(CHIAVE, "cartella_utente", rete)
        valore(RUN_U, "zqj-una", r"C:\zqj\a.exe")
        w = apri("--parte=avvio")
        lette = w.righe(STATO)
        valore(CHIAVE, "cartella_utente", os.path.dirname(SPENTI[0].replace("192.0.2.", "198.51.100.")))  # TEST-NET-2
        valore(RUN_U, "zqj-nuova", r"C:\zqj\b.exe")
        w.rileggi()
        intanto = w.righe(STATO)
        testo = aspetta(w.avviso, 60.0)
        ok(nome, lette == {"zqj.bat": "Accesa", "zqj-una": "Accesa"} and intanto == w.righe(STATO) == {**lette, "zqj-nuova": "Accesa"}
           and "Cartella dell'utente" in testo, (lette, intanto, testo, w.righe(STATO)))

    # --- l'exe del comando (S13) ------------------------------------------------------------------------
    @caso("l'exe del comando: quello che Windows avvia")
    def exe_del_comando(nome):
        d = os.path.join(st["dir"], "Con Spazi")
        os.makedirs(os.path.join(d, "falso.exe"))  # una cartella che si chiama come un exe
        for p in ("prova.exe", "altro nome.exe", r"falso.exe\vero.exe"):
            shutil.copyfile(PROVA, os.path.join(d, p))
        s32 = os.path.join(os.environ["SystemRoot"], "System32")
        attesi = {
            "a-parola": (r"cmd /c " + os.path.join(d, "prova.exe"), os.path.join(s32, "cmd.exe")),
            "b-parola-exe": (r"rundll32.exe C:\zqj\x.dll,Avvia C:\zqj\y.exe", os.path.join(s32, "rundll32.exe")),
            "c-spazi": (os.path.join(d, "prova.exe") + " /a \"b c\"", os.path.join(d, "prova.exe")),
            "d-spazi-nome": (os.path.join(d, "altro nome.exe") + " -x", os.path.join(d, "altro nome.exe")),
            "e-cartella-exe": (os.path.join(d, r"falso.exe\vero.exe") + " -x", os.path.join(d, r"falso.exe\vero.exe")),
            "f-senza-exe": (os.path.join(d, "prova") + " -x", os.path.join(d, "prova.exe")),
            "g-virgolette": ('"%s" -x' % os.path.join(d, "prova.exe"), os.path.join(d, "prova.exe")),
            "h-virgolette-senza": ('"%s" -x' % os.path.join(d, "altro nome"), os.path.join(d, "altro nome.exe")),
            "i-non-c-e": (r"C:\zqj dir\manca.exe " + os.path.join(d, "prova.exe"), ""),
            "l-variabile": (r"%SystemRoot%\System32\cmd.exe /k", os.path.join(s32, "cmd.exe")),
        }
        for v, (cmd, _) in attesi.items():
            valore(RUN_U, v, cmd)
        pf, pf86 = os.environ["ProgramFiles"], os.environ["ProgramFiles(x86)"]
        ie = r"\Internet Explorer\iexplore.exe"
        if not (os.path.exists(pf + ie) and os.path.exists(pf86 + ie)):
            raise Fermo("manca l'exe presente nelle due cartelle dei programmi")
        valore(RUN_32, "m-32bit", "%ProgramFiles%" + ie, winreg.REG_EXPAND_SZ)
        valore(RUN_T, "n-64bit", "%ProgramFiles%" + ie, winreg.REG_EXPAND_SZ)
        attesi["m-32bit"], attesi["n-64bit"] = ("", pf86 + ie), ("", pf + ie)
        w = apri("--parte=avvio")
        aspetta(lambda: w.chiedi(30) - 1 == len(attesi), 3.0)
        time.sleep(1.0)
        viste = w.righe(EXE)
        for v, (cmd, exe) in attesi.items():
            ok("%s: %s" % (nome, v), viste.get(v, "?").lower() == exe.lower(), (viste.get(v), exe))

    # --- il verso dello Spazio (S14) --------------------------------------------------------------------
    @caso("Spazio col cursore su una voce di tutti, senza diritti: il verso lo dà una voce che si può cambiare")
    def spazio(nome):
        if ctypes.windll.shell32.IsUserAnAdmin():
            raise Fermo("la prova si fa senza diritti")
        valore(RUN_T, "zqj-0tutti", r"C:\zqj\a.exe")
        valore(APP_T, "zqj-0tutti", SPENTA)
        valore(RUN_U, "zqj-1mia", r"C:\zqj\b.exe")
        w = apri("--parte=avvio")
        w.tasto(HOME)
        w.con([CTRL], ord("A"))
        stati = []
        for _ in range(3):
            w.tasto(SPACE)
            time.sleep(0.8)
            stati.append(w.righe(STATO)["zqj-1mia"])
        ok(nome, stati == ["Spenta", "Accesa", "Spenta"] and approvata(APP_U, "zqj-1mia") == 3 and approvata(APP_T, "zqj-0tutti") == 3, stati)

    scelti = [c for c in casi if not voluti or any(v in c[0].casefold() for v in voluti)]
    if not scelti:
        sys.exit("nessun caso. I casi:\n  " + "\n  ".join(c[0] for c in casi))
    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    try:
        for nome, fn in scelti:
            open(imp, "w", encoding="utf-8", newline="\r\n").write(
                C["IMPOSTAZIONI"].replace("avvio_colonne=avvio_stato", "avvio_colonne=avvio_dove,avvio_stato"))
            st["dir"] = tempfile.mkdtemp(prefix="zt-avvio-")
            C["togli_chiave"](CHIAVE)
            for v in ("utente", "tutti"):
                os.makedirs(os.path.join(st["dir"], v))
                valore(CHIAVE, "cartella_" + v, os.path.join(st["dir"], v))
            try:
                fn(nome)
            except Fermo as e:
                ok(nome, False)
                print("      FERMO:", e)
            finally:
                if st["w"]:
                    st["w"].chiudi()
                    st["w"] = None
                shutil.rmtree(st["dir"], ignore_errors=True)
    finally:
        if prima is None:
            if os.path.exists(imp):
                os.remove(imp)
        else:
            open(imp, "wb").write(prima)
        C["togli_chiave"](CHIAVE)
        try:
            winreg.DeleteKey(winreg.HKEY_CURRENT_USER, r"Software\z-t-prova")  # solo se è rimasta vuota
        except OSError:
            pass
    print("%d esiti, %d falliti" % (len(esiti), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
