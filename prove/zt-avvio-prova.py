# [z]t — le App di avvio (app/z-t/run.cpp) lette da chiavi e cartelle finte: una sorgente che non si legge non vale
# «non c'è niente», un exe su un server spento non ferma l'elenco, l'exe giusto del comando, il verso dello Spazio, le
# app in pacchetto (chiavi e manifesti finti; quelle vere solo lette, e se ne stampano solo i numeri), e le voci di chi
# sta usando il PC quando [z]t gira con un altro account: con --utente-prova=altro l'account di [z]t vale come quello di
# un altro, e HKEY_CURRENT_USER di z-t-dev è la chiave finta AMMINISTRATORE, che non si deve mai vedere. Lo stesso per
# impostazioni.txt e il tema: la %APPDATA% dell'amministratore è una cartella temporanea.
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
CAMPI = ("nome", "editore", "dove", "stato", "comando", "exe")
IN_PACCHETTO = "App in pacchetto"
PACCHETTI = CHIAVE + r"\HKCU\Software\Classes\Local Settings\Software\Microsoft\Windows\CurrentVersion\AppModel\SystemAppData"
REPOSITORY = PACCHETTI.replace("SystemAppData", r"Repository\Packages")
AMMINISTRATORE = r"Software\z-t-prova\amministratore"
WM_ACTIVATE = 0x0006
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


def manifesto(task, app="", exe="app.exe", nome="Zqj App", editore="Zqj Editore", altro="", pre="desktop", dtd=""):
    """AppxManifest.xml con le attività di avvio task: (TaskId, DisplayName, exe), dichiarate con desktop: o uap5:.
    Ha anche un tipo di file, che nei manifesti veri porta un altro DisplayName."""
    est = '<uap:Extension Category="windows.fileTypeAssociation"><uap:FileTypeAssociation Name="zqj"><uap:DisplayName>Documento Zqj</uap:DisplayName></uap:FileTypeAssociation></uap:Extension>'
    est += "".join('<%s:Extension Category="windows.startupTask"%s EntryPoint="Windows.FullTrustApplication">'
                   '<%s:StartupTask TaskId="%s" Enabled="true" DisplayName="%s"/></%s:Extension>'
                   % (pre, ' Executable="%s"' % e if e else "", pre, i, n, pre) for i, n, e in task)
    return ('<?xml version="1.0" encoding="utf-8"?>\n' + dtd +
            '<Package xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10"'
            ' xmlns:uap="http://schemas.microsoft.com/appx/manifest/uap/windows10"'
            ' xmlns:uap5="http://schemas.microsoft.com/appx/manifest/uap/windows10/5"'
            ' xmlns:desktop="http://schemas.microsoft.com/appx/manifest/desktop/windows10">\n'
            '<Identity Name="Zqj" Publisher="CN=Zqj" Version="1.0.0.0"/>\n'
            '<Properties><DisplayName>%s</DisplayName><PublisherDisplayName>%s</PublisherDisplayName></Properties>\n'
            '<Applications>%s<Application Id="App" Executable="%s"><Extensions>%s</Extensions>'
            '<uap:VisualElements DisplayName="%s"/></Application></Applications></Package>' % (nome, editore, altro, exe, est, app))


def nome_di(sid):
    """"DOMINIO\\nome" di un account di Windows, nella lingua del PC."""
    p, n, d = ctypes.c_void_p(), ctypes.create_unicode_buffer(256), ctypes.create_unicode_buffer(256)
    ln, ld, uso = W.DWORD(256), W.DWORD(256), W.DWORD()
    if not A.ConvertStringSidToSidW(W.LPCWSTR(sid), ctypes.byref(p)) or \
       not A.LookupAccountSidW(None, p, n, ctypes.byref(ln), d, ctypes.byref(ld), ctypes.byref(uso)):
        raise Fermo("l'account %s non ha un nome" % sid)
    return d.value + "\\" + n.value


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
    def __init__(self, *args, vere=False):
        """vere: le App di avvio vere di questo PC. Solo lette: z-t-dev rifiuta di cambiarle (devguard.cpp)."""
        super().__init__([*([] if vere else ["--avvio-prova=avvio"]), "--scala=1", *args])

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

    def tooltip(self, riga):
        out = ""
        while len(out) < 900:
            r = self.chiedi(48, riga << 24 | len(out))
            if not r:
                return out
            out += chr(r)
        return out

    def menu(self, scegli=None):
        """Le voci del menu della riga del cursore; con scegli si preme quella."""
        self.tasto(B["APPS"])
        return self.menu_aperto(scegli)

    def menu_aperto(self, scegli=None):
        voci = []
        for i in range(12):
            t = ""
            while r := self.chiedi(49, i << 16 | len(t)):
                t += chr(r)
            if t:
                voci.append(t)
        for _ in range(len(voci) + 1 if scegli in voci else 0):  # + 1: aperto col mouse, all'inizio nessuna voce è accesa
            t = ""
            while r := self.chiedi(34, len(t)):
                t += chr(r)
            if t == scegli:
                self.tasto(B["ENTER"])
                return voci
            self.tasto(B["DOWN"])
        self.tasto(ESC)
        return voci

    def vai(self, nome):
        """Il cursore sulla riga con questo nome."""
        nomi = [self.campo(i, NOME) for i in range(self.chiedi(30) - 1)]
        if nome not in nomi:
            raise Fermo("la riga %s non c'è: %s" % (nome, nomi))
        self.tasto(HOME)
        for _ in range(nomi.index(nome)):
            self.tasto(B["DOWN"])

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
        fondo = lambda: tuple(B["testo_frame"](w, i) for i in (2, 3))  # il conteggio e il suggerimento del filtro
        vuoto = fondo()
        w.rileggi()
        una = fondo()
        ok("lista vuota: niente suggerimento del filtro; con una voce lo stesso numero del conteggio",
           vuoto == ("0 app di avvio", "") and una == ("1 app di avvio", "Filtra 1 elemento…"), (vuoto, una))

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

    # --- le app in pacchetto ---------------------------------------------------------------------------
    def pacchetto(famiglia, stati, testo=None, pieno=None):
        """Le attività stati ({TaskId: State, o None}) di una famiglia finta; testo: il suo manifesto (None: non installata)."""
        for t, s in stati.items():
            k = PACCHETTI + "\\" + famiglia + "\\" + t
            if s is None:
                winreg.CloseKey(winreg.CreateKey(winreg.HKEY_CURRENT_USER, k))
            else:
                valore(k, "State", s, winreg.REG_DWORD if isinstance(s, int) else winreg.REG_SZ)
        if testo is not None:
            d = os.path.join(st["dir"], "pacchetti", famiglia, pieno or famiglia.replace("_", "_1.0.0.0_x64__"))
            os.makedirs(d, exist_ok=True)
            open(os.path.join(d, "AppxManifest.xml"), "w", encoding="utf-8").write(testo)
            shutil.copy(PROVA, os.path.join(d, "app.exe"))

    def stato_di(famiglia, task):
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, PACCHETTI + "\\" + famiglia + "\\" + task) as h:
            return winreg.QueryValueEx(h, "State")[0]

    @caso("pacchetti: lo stato, per ogni valore di State")
    def pk_stati(nome):
        stati = {"T0": 0, "T1": 1, "T2": 2, "T3": 3, "T4": 4, "T7": 7, "Ttesto": "due", "Tsenza": None}
        pacchetto("Zqj.Stati_abc", stati, manifesto([(t, "N-" + t, "") for t in stati]))
        w = apri("--parte=avvio")
        viste = {k.split("\\")[-1]: v for k, v in w.righe(NOME, DOVE, STATO).items()}
        attesi = {"T0": "Spenta", "T1": "Spenta", "T2": "Accesa", "T3": "Spenta", "T4": "Accesa", "T7": "Non letta", "Ttesto": "Non letta"}
        ok(nome, viste == {t: ("N-" + t, IN_PACCHETTO, s) for t, s in attesi.items()} and w.chiedi(47, 3) == 3, (viste, w.chiedi(47, 3)))
        righe = {w.campo(i, NOME): w.tooltip(i) for i in range(w.chiedi(30) - 1)}
        ok("pacchetti: il tooltip dice chi ha deciso, il pacchetto e l'attività",
           "Spenta dall'utente" in righe.get("N-T1", "") and all("criterio" in righe.get(r, "") for r in ("N-T3", "N-T4")) and
           all("Impostazioni" not in righe.get(r, "") for r in ("N-T3", "N-T4")) and
           "criterio" not in righe.get("N-T2", "") and all(x in righe.get("N-T2", "") for x in ("Zqj.Stati_abc", "T2", "Impostazioni di Windows")), righe)
        p = w.chiedi(33, STATO)
        w.clic(p & 0xFFFF, p >> 16)
        voci = w.menu_aperto("Non letta")
        time.sleep(0.4)
        if w.chiedi(49, 0):  # il menu è ancora aperto; chiuso, Esc toglierebbe il filtro
            w.tasto(ESC)
        ok("pacchetti: «Non letta» è un valore del filtro su Stato", "Non letta" in voci and
           sorted(w.righe(NOME).values()) == ["N-T7", "N-Ttesto"], (voci, w.righe(NOME)))

    @caso("pacchetti: lo Spazio su una decisa da un criterio non manda alle Impostazioni, dove non si cambia")
    def pk_criterio(nome):
        pacchetto("Zqj.K_abc", {"T": 4}, manifesto([("T", "zqj-0", "")]))
        w = apri("--parte=avvio")
        w.tasto(HOME)
        w.tasto(SPACE)
        time.sleep(0.5)
        ok(nome, "criterio" in w.avviso() and "Impostazioni" not in w.avviso() and stato_di("Zqj.K_abc", "T") == 4, w.avviso())

    @caso("pacchetti: nome, editore, comando ed exe, e ciò che manca")
    def pk_nomi(nome):
        f = lambda n: "Zqj.%s_abc" % n
        pacchetto(f("Due"), {"Uno": 2, "Altro": 0, "Vecchia": 2}, manifesto([("uno", "Attività è «1» &amp; 2", "sub\\avvio.exe"), ("Altro", "", "")], app="Zqj Visibile"))
        pacchetto(f("Pacc"), {"Tp": 2}, manifesto([("Tp", "ms-resource:Nome", "")], app="ms-resource:App", editore="ms-resource:Ed"))
        pacchetto(f("Nudo"), {"Tn": 2}, manifesto([("Tn", "ms-resource:Nome", "")], app="", nome="ms-resource:Zqj"))
        pacchetto(f("Rotto"), {"Tr": 2}, "<Package><Applications>")
        pacchetto(f("Uap"), {"Tu": 2}, manifesto([("Tu", "Con uap5", "")], pre="uap5"))
        pacchetto(f("Dtd"), {"Td": 2}, manifesto([("Td", "&x;", "")], dtd='<!DOCTYPE Package [<!ENTITY x "espansa">]>\n'))
        pacchetto(f("Via"), {"Tv": 2})
        pacchetto(f("Coppia"), {"Tc": 2}, manifesto([]), pieno="Zqj.Coppia_1.0.0.0_neutral_split_abc")
        pacchetto(f("Coppia"), {"Tc": 2}, manifesto([("Tc", "Della coppia", "")]), pieno="Zqj.Coppia_1.0.0.0_x64__abc")
        pacchetto(f("Prima"), {"Ta": 2}, manifesto([("Ta", "", "")], app="Giusta", altro='<Application Id="Z" Executable="z.exe"><uap:VisualElements DisplayName="Sbagliata"/></Application>'))
        w = apri("--parte=avvio")
        viste = {k.split("\\")[-1]: v for k, v in w.righe(NOME, EDITORE).items()}
        ok(nome, viste == {"Uno": ("Attività è «1» & 2", "Zqj Editore"), "Altro": ("Zqj Visibile", "Zqj Editore"), "Tp": ("Zqj App", ""),
                           "Tn": ("Tn", "Zqj Editore"), "Tr": ("Tr", ""), "Tu": ("Con uap5", "Zqj Editore"), "Td": ("Td", ""), "Tc": ("Della coppia", "Zqj Editore"), "Ta": ("Giusta", "Zqj Editore")}, viste)
        c = {k.split("\\")[-1]: v for k, v in w.righe(COMANDO, EXE).items()}
        ok("pacchetti: il comando è quello dell'attività, l'icona quella dell'app", c.get("Uno", ("", ""))[0].endswith("\\sub\\avvio.exe") and
           c["Uno"][1].endswith("\\app.exe") and c["Altro"][0].endswith("\\app.exe") and c["Tr"] == ("", ""), c)
        w.testo("zqj.due")
        time.sleep(0.4)
        per_famiglia = w.chiedi(30) - 1
        w.tasto(ESC)
        w.testo("altro")
        time.sleep(0.4)
        ok("pacchetti: il filtro trova nome e attività, non la famiglia", per_famiglia == 0 and list(w.righe(NOME).values()) == ["Zqj Visibile"],
           (per_famiglia, w.righe(NOME)))

    @caso("pacchetti: lo Spazio cambia solo le voci classiche, con un avviso solo; il verso lo dà una di loro")
    def pk_spazio(nome):
        pacchetto("Zqj.S_abc", {"T": 2}, manifesto([("T", "zqj-0pacchetto", "")]))
        valore(RUN_U, "zqj-1mia", r"C:\zqj\b.exe")
        valore(APP_U, "zqj-1mia", SPENTA)
        w = apri("--parte=avvio")
        w.tasto(HOME)
        w.tasto(SPACE)
        time.sleep(0.6)
        solo, testo = w.righe(STATO), w.avviso()
        ok("pacchetti: lo Spazio su una sola non cambia niente e lo dice", stato_di("Zqj.S_abc", "T") == 2 and solo.get(r"Zqj.S_abc\T") == "Accesa" and
           testo == "Le app in pacchetto si cambiano dalle Impostazioni di Windows", (solo, testo))
        w.con([CTRL], ord("A"))
        stati, avvisi = [], []
        for _ in range(3):
            w.tasto(SPACE)
            time.sleep(0.8)
            stati.append(w.righe(STATO)["zqj-1mia"])
            avvisi.append(w.avviso())
        ok(nome, stati == ["Accesa", "Spenta", "Accesa"] and "pacchetto" in avvisi[1] and stato_di("Zqj.S_abc", "T") == 2 and
           w.righe(STATO)[r"Zqj.S_abc\T"] == "Accesa", (stati, avvisi))
        if ctypes.windll.shell32.IsUserAnAdmin():
            raise Fermo("il resto si fa senza diritti")
        valore(RUN_T, "zqj-2tutti", r"C:\zqj\a.exe")
        w.rileggi()
        w.tasto(HOME)
        w.con([CTRL], ord("A"))
        w.tasto(SPACE)  # il verso lo dà la sola che si cambia, adesso accesa: le altre due chiedono due cose diverse
        time.sleep(0.8)
        ok("pacchetti: con una di tutti gli utenti l'avviso è uno, quello dei diritti", "diritti" in w.avviso() and
           w.righe(STATO) == {r"Zqj.S_abc\T": "Accesa", "zqj-1mia": "Spenta", "zqj-2tutti": "Accesa"}, (w.avviso(), w.righe(STATO)))

    @caso("pacchetti: il clic sull'interruttore non cambia niente e lo dice; dove lo stato non si legge non c'è interruttore")
    def pk_clic(nome):
        pacchetto("Zqj.C_abc", {"T": 2}, manifesto([("T", "zqj-0", "")]))
        w = apri("--parte=avvio")
        p = w.chiedi(14, 0)
        w.clic(p & 0xFFFF, p >> 16)
        time.sleep(0.5)
        uno = (w.avviso(), stato_di("Zqj.C_abc", "T"), w.righe(STATO))
        valore(PACCHETTI + r"\Zqj.C_abc\T", "State", 9, winreg.REG_DWORD)
        time.sleep(4.5)
        w.rileggi()
        w.clic(p & 0xFFFF, p >> 16)
        time.sleep(0.5)
        ok(nome, uno == ("Le app in pacchetto si cambiano dalle Impostazioni di Windows", 2, {r"Zqj.C_abc\T": "Accesa"}) and not w.avviso() and
           w.righe(STATO) == {r"Zqj.C_abc\T": "Non letta"}, (uno, w.avviso(), w.righe(STATO)))

    @caso("pacchetti: il menu porta alle Impostazioni, e al ritorno l'elenco si rilegge, ogni volta")
    def pk_menu(nome):
        pacchetto("Zqj.M_abc", {"T": 2}, manifesto([("T", "zqj-0pacchetto", "")]))
        valore(RUN_U, "zqj-1mia", r"C:\zqj\b.exe")
        w = apri("--parte=avvio")
        w.vai("zqj-1mia")
        classica = w.menu()
        w.con([CTRL], ord("A"))
        insieme = w.menu()
        w.vai("zqj-0pacchetto")
        sola = w.menu()
        imp, acc = "Apri le impostazioni di avvio", ("Accendi", "Spegni")
        ok("pacchetti: il menu ha Accendi e Spegni solo per le voci che si cambiano qui", "Spegni" in classica and imp not in classica and
           "Spegni" in insieme and imp in insieme and imp in sola and not any(a in sola for a in acc), (classica, insieme, sola))

        def torna():
            w.post(WM_ACTIVATE, 0, 0)
            w.post(WM_ACTIVATE, 1, 0)
            time.sleep(1.0)
            return w.righe(STATO).get(r"Zqj.M_abc\T")
        stati = []
        valore(PACCHETTI + r"\Zqj.M_abc\T", "State", 1, winreg.REG_DWORD)
        stati.append(torna())  # senza il comando niente rilettura: costa a ogni Alt+Tab
        w.menu(imp)
        time.sleep(0.5)
        for s in (1, 2):
            valore(PACCHETTI + r"\Zqj.M_abc\T", "State", s, winreg.REG_DWORD)
            stati.append(torna())
        ok(nome, stati == ["Accesa", "Spenta", "Accesa"], stati)
        w.parte(1)
        prima = w.chiedi(47, 3) - 1
        valore(PACCHETTI + r"\Zqj.M_abc\T", "State", 1, winreg.REG_DWORD)
        torna()
        ok("pacchetti: al ritorno su un'altra parte si aggiorna il numero delle accese nella barra", (prima, w.chiedi(47, 3) - 1) == (2, 1),
           (prima, w.chiedi(47, 3) - 1))

    @caso("pacchetti: le chiavi che non si leggono; un'app tolta; un'app aggiornata resta la stessa riga")
    def pk_errori(nome):
        pacchetto("Zqj.E_abc", {"T": 2}, manifesto([("T", "Zqj prima", "")]))
        pacchetto("Zqj.F_abc", {"T": 2}, manifesto([("T", "Zqj altra", "")]))
        valore(RUN_U, "zqj-1mia", r"C:\zqj\b.exe")
        w = apri("--parte=avvio")
        prima = w.righe(NOME)
        with Negata(PACCHETTI + r"\Zqj.E_abc\T"):
            w.rileggi()
            una, testo = w.righe(NOME), w.avviso()
        ok(nome, len(prima) == 3 and una == prima and IN_PACCHETTO in testo and "errore 5" in testo, (prima, una, testo))
        pacchetto("Zqj.G_abc", {"T": 2}, manifesto([("T", "Zqj terza", "")]))
        w.rileggi()
        shutil.rmtree(os.path.join(st["dir"], "pacchetti", "Zqj.G_abc"))
        with Negata(PACCHETTI + r"\Zqj.E_abc\T"):
            w.rileggi()
            resta = w.righe(NOME)
        ok("pacchetti: un'app tolta se ne va anche se un'altra non si legge", resta == prima, resta)
        shutil.rmtree(os.path.join(st["dir"], "pacchetti", "Zqj.E_abc"))
        pacchetto("Zqj.E_abc", {"T": 0}, manifesto([("T", "Zqj dopo", "")]), pieno="Zqj.E_2.0.0.0_x64__abc")
        shutil.rmtree(os.path.join(st["dir"], "pacchetti", "Zqj.F_abc"))
        w.rileggi()
        ok("pacchetti: aggiornata, la stessa riga; tolta, se ne va", w.righe(NOME, STATO) == {r"Zqj.E_abc\T": ("Zqj dopo", "Spenta"),
           "zqj-1mia": ("zqj-1mia", "Accesa")}, w.righe(NOME, STATO))

    @caso("pacchetti veri, solo letti: ognuno ha un nome suo")
    def pk_veri(nome):
        st["w"] = w = Avvio(vere=True)
        w.parte(3)
        aspetta(lambda: w.chiedi(47, 0) == 2)
        time.sleep(1.0)
        v = {k: x for k, x in w.righe(NOME, EDITORE, DOVE, EXE).items() if x[2] == IN_PACCHETTO}
        n = (len(v), sum(not x[1] for x in v.values()), sum(not x[3] for x in v.values()))
        print("      in pacchetto %d, senza editore %d, senza exe %d" % n)
        if not v:  # un PC senza app in pacchetto all'avvio: niente da guardare
            print("  --  saltato:", nome)
            return
        ok(nome, all(x[0] and "ms-resource" not in x[0] + x[1] for x in v.values()))

    # --- i diritti presi da un altro account (S10) -----------------------------------------------------
    def altro(*args, chi="altro", vere=False, **ambiente):
        """z-t-dev come se chi usa il PC avesse un altro account; ambiente: le variabili di [z]t, che non devono valere."""
        prima = {k: os.environ.get(k) for k in ambiente}
        os.environ.update(ambiente)
        try:
            st["w"] = w = Avvio("--parte=avvio", "--utente-prova=" + chi, *args, vere=vere)
        finally:
            for k, v in prima.items():
                if v is None:
                    del os.environ[k]
                else:
                    os.environ[k] = v
        time.sleep(0.5)
        return w

    @caso("altro account: le voci e il loro stato sono di chi usa il PC, e accendere o spegnere scrive lì")
    def altro_registro(nome):
        valore(RUN_U, "zqj-mia", r"C:\zqj\a.exe")
        valore(APP_U, "zqj-mia", SPENTA)
        valore(RUN_T, "zqj-tutti", r"C:\zqj\b.exe")
        valore(AMMINISTRATORE + "\\" + RUN_U, "zqj-amministratore", r"C:\zqj\c.exe")
        valore(AMMINISTRATORE + "\\" + APP_U, "zqj-mia", ACCESA)
        open(os.path.join(st["dir"], "utente", "zqj.bat"), "w").close()
        w = altro()
        viste = w.righe(STATO)
        chiave = next((w.tooltip(i) for i in range(w.chiedi(30) - 1) if w.campo(i, VOCE) == "zqj-mia"), "")
        ok("altro account: nel tooltip la chiave è la sua, con il SID", r"HKU\S-1-" in chiave and "HKCU" not in chiave.replace(CHIAVE + r"\HKCU", ""), chiave)
        w.vai("zqj-mia")
        w.tasto(SPACE)
        time.sleep(0.8)
        ok(nome, viste == {"zqj-mia": "Spenta", "zqj-tutti": "Accesa", "zqj.bat": "Accesa"} and approvata(APP_U, "zqj-mia") == 2 and
           w.righe(STATO)["zqj-mia"] == "Accesa" and not w.avviso(), (viste, approvata(APP_U, "zqj-mia"), w.righe(STATO), w.avviso()))

    @caso("altro account: le variabili dei comandi e il PATH sono di chi usa il PC, mai di [z]t")
    def altro_variabili(nome):
        vera, falsa = os.path.join(st["dir"], "vera"), os.path.join(st["dir"], "falsa")
        sotto = os.path.relpath(vera, os.path.realpath(os.environ["LOCALAPPDATA"]))
        if sotto.startswith(".."):
            raise Fermo("la cartella temporanea non sta in LOCALAPPDATA")
        for d in (vera, os.path.join(falsa, sotto), falsa):
            os.makedirs(d, exist_ok=True)
            shutil.copyfile(PROVA, os.path.join(d, "zqj-a.exe"))
        locale = r"%LOCALAPPDATA%" + "\\" + sotto + r"\zqj-a.exe"
        temp = r"%TEMP%" + "\\" + os.path.basename(st["dir"]) + r"\vera\zqj-a.exe"
        valore(RUN_U, "a-locale", locale)
        valore(RUN_T, "b-di-tutti", '"%s" /x' % locale)
        valore(RUN_U, "c-temp", temp)  # una variabile scritta con dentro un'altra (%USERPROFILE%)
        valore(RUN_U, "d-solo-di-zt", r"%ZQJ_MIA%\zqj-a.exe")
        valore(RUN_U, "e-path-di-zt", "zqj-a.exe")
        valore(RUN_U, "f-sistema", r"%SystemRoot%\System32\cmd.exe")
        valore(CHIAVE + r"\HKCU\Environment", "Zqj_Path", r"%ZQJ_STRUMENTI%\vera", winreg.REG_EXPAND_SZ)  # prima della variabile che ha dentro
        valore(CHIAVE + r"\HKCU\Environment", "Zqj_Strumenti", st["dir"])
        nel_path = os.path.join(st["dir"], "nel-path")
        os.makedirs(nel_path)
        shutil.copyfile(PROVA, os.path.join(nel_path, "zqj-b.exe"))
        valore(CHIAVE + r"\HKCU\Environment", "Path", r"%ZQJ_STRUMENTI%\nel-path", winreg.REG_EXPAND_SZ)
        valore(RUN_U, "i-nel-suo-path", "zqj-b.exe")
        valore(RUN_U, "h-una-nell-altra", r"%ZQJ_PATH%\zqj-a.exe")
        valore(RUN_U, "g-percento", r"%LOCALAPPDATA%" + "\\" + sotto + r"\100%\%ZQJ%zqj.exe")
        w = altro(LOCALAPPDATA=falsa, TEMP=falsa, ZQJ_MIA=vera, PATH=falsa + ";" + os.environ["PATH"])
        aspetta(lambda: w.chiedi(47, 2) == 1, 10.0)  # fuori da System32 cerca un altro thread
        time.sleep(0.5)
        viste = {k: os.path.normcase(v) for k, v in w.righe(EXE).items()}
        vero = os.path.normcase(os.path.join(vera, "zqj-a.exe"))
        ok(nome, viste == {"a-locale": vero, "b-di-tutti": vero, "c-temp": vero, "h-una-nell-altra": vero, "d-solo-di-zt": "", "e-path-di-zt": "", "g-percento": "",
                           "i-nel-suo-path": os.path.normcase(os.path.join(nel_path, "zqj-b.exe")),
                           "f-sistema": os.path.normcase(os.path.join(os.environ["SystemRoot"], "System32", "cmd.exe"))}, viste)

    @caso("altro account: un collegamento porta dove dice il suo file, non nel profilo di [z]t")
    def altro_collegamenti(nome):
        d = os.path.join(st["dir"], "utente")
        profilo = os.path.basename(os.environ["USERPROFILE"])
        dentro = os.path.join(os.path.realpath(st["dir"]), "zqj-a.exe")
        shutil.copyfile(PROVA, dentro)
        cmd = os.path.join(os.environ["SystemRoot"], "System32", "cmd.exe")
        mete = {"a-di-lui": dentro, "b-variabile": "%TEMP%\\" + os.path.basename(st["dir"]) + r"\zqj-a.exe", "c-sistema": cmd, "d-rotto": dentro,
                "e-corto": dentro, "f-blocco": dentro}
        for n, m in mete.items():
            subprocess.run(["powershell", "-NoProfile", "-Command", "$s=(New-Object -ComObject WScript.Shell).CreateShortcut($env:ZQJ_L);"
                            "$s.TargetPath=$env:ZQJ_M;$s.Arguments='/x';$s.Save()"], check=True,
                           env={**os.environ, "ZQJ_L": os.path.join(d, n + ".lnk"), "ZQJ_M": m})
        finto = "q" * len(profilo)

        def dati(n, fn):
            p = os.path.join(d, n + ".lnk")
            b = open(p, "rb").read()
            open(p, "wb").write(fn(b))
        # LinkInfo col profilo di un altro: l'elenco degli ID resta riferito al profilo di chi legge
        dati("a-di-lui", lambda b: b.replace(("\\" + profilo + "\\").encode("mbcs"), ("\\" + finto + "\\").encode("mbcs")))

        def rompi(b):  # LinkInfo con una posizione fuori dal file
            at = 0x4C + 2 + int.from_bytes(b[0x4C:0x4E], "little")
            return b[:at + 0x10] + b"\xff\xff\xff\x7f" + b[at + 0x14:]
        dati("d-rotto", rompi)
        dati("e-corto", lambda b: b[:0x60])
        # Il blocco della destinazione con le variabili, più corto di come dev'essere: non si legge oltre
        dati("f-blocco", lambda b: b[:-4] + (16).to_bytes(4, "little") + b"\x01\0\0\xa0" + b"C:\\zqj.." + b"\0\0\0\0")
        w = altro(TEMP=r"C:\zqj-falsa")
        viste = {k[:-4]: v for k, v in w.righe(COMANDO).items()}
        atteso = dentro.replace("\\" + profilo + "\\", "\\" + finto + "\\")
        ok(nome, viste.get("a-di-lui", "").lower() == ('"%s" /x' % atteso).lower() and os.path.normcase(viste.get("b-variabile", "")) == os.path.normcase('"%s" /x' % dentro) and
           viste.get("c-sistema", "").lower() == ('"%s" /x' % cmd).lower() and viste.get("d-rotto", "").endswith("d-rotto.lnk") and
           viste.get("e-corto", "").endswith("e-corto.lnk") and viste.get("f-blocco", "").lower() == ('"%s" /x' % dentro).lower(), viste)

    @caso("altro account: le app in pacchetto installate per chi usa il PC; senza l'elenco lo dice")
    def altro_pacchetti(nome):
        sua, solo, tolta = ("Zqj.%s_8wekyb3d8bbwe" % n for n in ("Sua", "Solo", "Tolta"))  # Windows controlla la forma del codice
        for f, t in ((sua, "Zqj sua"), (solo, "Zqj solo di zt"), (tolta, "")):
            pacchetto(f, {"T": 2}, manifesto([("T", t, "")]) if t else None)
        pieno = lambda f: f.replace("_", "_1.0.0.0_x64__")
        for f in (sua, tolta):  # solo: una cartella c'è, ma non tra i suoi pacchetti
            valore(REPOSITORY + "\\" + pieno(f), "PackageRootFolder", "x")
        w = altro()
        viste, testo = w.righe(NOME), w.avviso()
        ok(nome, viste == {sua + r"\T": "Zqj sua"} and not testo, (viste, testo))
        C["togli_chiave"](REPOSITORY)
        w.rileggi()
        ok("altro account: senza l'elenco dei pacchetti le righe restano, e si dice", w.righe(NOME) == viste and IN_PACCHETTO in w.avviso(),
           (w.righe(NOME), w.avviso()))

    # --- di chi sono impostazioni.txt e il tema (core/utente.cpp) ---------------------------------------
    def dell_amministratore(testo):
        """Una %APPDATA% finta, quella dell'amministratore, con il suo impostazioni.txt."""
        d = os.path.join(st["dir"], "amministratore")
        os.makedirs(os.path.join(d, "z-t-dev"))
        with open(os.path.join(d, "z-t-dev", "impostazioni.txt"), "w", encoding="utf-8", newline="\r\n") as f:
            f.write(testo)
        return d

    def contenuto(d):
        """{nome: byte} dei file dei dati nella %APPDATA% d."""
        d = os.path.join(d, "z-t-dev")
        return {n: open(os.path.join(d, n), "rb").read() for n in os.listdir(d)}

    def carattere(d):
        return next(r for r in contenuto(d)["impostazioni.txt"].decode("utf-8").splitlines() if r.startswith("dimensione="))

    VERA = os.environ["APPDATA"]  # quella della build di prova: dentro si tocca solo z-t-dev
    barra = lambda w: w.chiedi(45, 4) - 100000  # 1 se la barra laterale si vede

    def spostati():
        """Un file nuovo di questa %APPDATA% finisce altrove? Succede a chi è avviato da un'app in pacchetto (Claude): per
        [z]t con un altro account è come una cartella spostata, e non ci scrive."""
        p = os.path.join(VERA, "z-t-dev-prova-%d.tmp" % os.getpid())
        open(p, "w").close()
        try:
            return os.path.normcase(os.path.realpath(p)) != os.path.normcase(p)
        finally:
            os.remove(p)

    @caso("altro account: impostazioni lette e salvate nella cartella di chi usa il PC, mai in quella dell'amministratore")
    def altro_impostazioni(nome):
        testo = C["IMPOSTAZIONI"].replace("barra_laterale=1", "barra_laterale=0")
        with open(imp, "w", encoding="utf-8", newline="\r\n") as f:
            f.write(testo)
        sua = dell_amministratore(C["IMPOSTAZIONI"].replace("dimensione=13", "dimensione=20"))
        orfano = os.path.join("z-t-dev", "riavvio-999999.txt")  # di un [z]t riavviato dopo un aggiornamento: si toglie
        for d in (VERA, sua):
            open(os.path.join(d, orfano), "w").close()
        prima = contenuto(sua)
        try:
            w = altro("--riavvio=999999", APPDATA=sua)
            vista = barra(w)
            w.con([CTRL], 0xBB)  # Ctrl + : il carattere cresce, e si salva
            time.sleep(1.0)
            salvata = spostati() or carattere(VERA) == "dimensione=14"
            ok(nome, vista == 0 and salvata and contenuto(sua) == prima, (vista, carattere(VERA), list(contenuto(sua))))
            if spostati():
                print("  --  non provato da qui: il salvataggio. Windows mette altrove i file nuovi di questa AppData, e [z]t li rifiuta")
            ok("altro account: il file del riavvio si toglie da lì", not os.path.exists(os.path.join(VERA, orfano)))
        finally:
            if os.path.exists(os.path.join(VERA, orfano)):
                os.remove(os.path.join(VERA, orfano))

    @caso("utente non riconosciuto: impostazioni predefinite, e nessun file toccato")
    def ignoto_impostazioni(nome):
        with open(imp, "w", encoding="utf-8", newline="\r\n") as f:
            f.write(C["IMPOSTAZIONI"].replace("barra_laterale=1", "barra_laterale=0"))
        sua = dell_amministratore(C["IMPOSTAZIONI"].replace("barra_laterale=1", "barra_laterale=0"))
        prima = (contenuto(VERA), contenuto(sua))
        w = altro(chi="nessuno", APPDATA=sua)
        vista = barra(w)
        w.con([CTRL], 0xBB)
        time.sleep(1.0)
        w.chiudi()
        ok(nome, vista == 1 and (contenuto(VERA), contenuto(sua)) == prima, (vista, list(contenuto(VERA)), list(contenuto(sua))))

    @caso("chi usa il PC si riconosce solo dopo: le sue voci tornano, le impostazioni non lette restano com'erano")
    def riconosciuto_dopo(nome):
        valore(RUN_U, "zqj-mia", r"C:\zqj\a.exe")
        prima = contenuto(VERA)
        w = altro(chi="nessuno")
        ignoto = w.righe(STATO)
        w.chiedi(83, 0)  # DEVU_NO
        w.rileggi()
        viste = w.righe(STATO)
        w.con([CTRL], 0xBB)
        time.sleep(1.0)
        w.chiudi()
        ok(nome, ignoto == {} and viste == {"zqj-mia": "Accesa"} and contenuto(VERA) == prima, (ignoto, viste, list(contenuto(VERA))))

    @caso("tema «come Windows»: con un altro account quello di chi usa il PC, e scuro se non si sa chi è")
    def altro_tema(nome):
        TEMI = r"Software\Microsoft\Windows\CurrentVersion\Themes\Personalize"
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, TEMI) as h:  # solo letta
                chiaro = winreg.QueryValueEx(h, "AppsUseLightTheme")[0] != 0
        except FileNotFoundError:
            chiaro = False
        testo = C["IMPOSTAZIONI"].replace("tema=scuro", "tema=sistema")
        visti = []
        for chi, amministratore in (("altro", not chiaro), ("altro", chiaro), ("nessuno", True)):
            valore(AMMINISTRATORE + "\\" + TEMI, "AppsUseLightTheme", int(amministratore), winreg.REG_DWORD)
            with open(imp, "w", encoding="utf-8", newline="\r\n") as f:
                f.write(testo)
            w = altro(chi=chi)
            visti.append(max(w.vedi((700, 500, 701, 501))[:3]) > 128)  # un punto del fondo della lista, senza righe
            w.chiudi()
        ok(nome, visti == [chiaro, chiaro, False], (chiaro, visti))

    SUE = "quelle dell'utente, perché Windows non dice chi sta usando il PC"

    @caso("utente non riconosciuto: le sue voci non si mostrano e si dice, quelle di tutti restano")
    def ignoto(nome):
        valore(RUN_U, "zqj-mia", r"C:\zqj\a.exe")
        valore(RUN_T, "zqj-tutti", r"%LOCALAPPDATA%\zqj-a.exe")
        open(os.path.join(st["dir"], "utente", "zqj.bat"), "w").close()
        open(os.path.join(st["dir"], "tutti", "zqj-t.bat"), "w").close()
        pacchetto("Zqj.I_abc", {"T": 2}, manifesto([("T", "Zqj pacchetto", "")]))
        shutil.copyfile(PROVA, os.path.join(st["dir"], "zqj-a.exe"))
        for chi in ("nessuno", r"ZQJ\non-esiste"):
            w = altro(chi=chi, LOCALAPPDATA=st["dir"])
            viste, testo = w.righe(STATO, EXE), w.avviso()
            ok("%s (%s)" % (nome, "Windows non risponde" if chi == "nessuno" else "il nome non si risolve"),
               set(viste) == {"zqj-tutti", "zqj-t.bat"} and viste["zqj-tutti"] == ("Accesa", "") and SUE in testo, (viste, testo))
            w.chiudi()
            st["w"] = None

    @caso("utente che non si riconosce più: la riga non cambia, e si dice")
    def ignoto_scrive(nome):
        valore(RUN_U, "zqj-mia", r"C:\zqj\a.exe")
        w = apri("--parte=avvio")
        w.chiedi(83, 2)  # DEVU_NONE
        w.vai("zqj-mia")
        w.tasto(SPACE)
        time.sleep(1.0)
        ok(nome, w.righe(STATO) == {"zqj-mia": "Accesa"} and approvata(APP_U, "zqj-mia") is None and "chi sta usando il PC" in w.avviso(),
           (w.righe(STATO), w.avviso()))

    @caso("utente riconosciuto, ma il suo registro non si apre: «non lette», con l'errore")
    def altro_negato(nome):
        if ctypes.windll.shell32.IsUserAnAdmin():
            raise Fermo("la prova si fa senza diritti")
        valore(RUN_U, "zqj-mia", r"C:\zqj\a.exe")
        valore(RUN_T, "zqj-tutti", r"C:\zqj\b.exe")
        w = altro(chi=nome_di("S-1-5-19"))  # il servizio locale: un account vero, con il registro chiuso a chi non ha i diritti
        ok(nome, w.righe(STATO) == {"zqj-tutti": "Accesa"} and all(x in w.avviso() for x in ("Registro dell'utente", "Cartella dell'utente", IN_PACCHETTO, "errore 5")),
           (w.righe(STATO), w.avviso()))

    @caso("la cartella dell'utente su un'unità che [z]t non vede: non vale «non c'è niente»")
    def unita_manca(nome):
        libera = next(c for c in "QRSTUVWXYZ" if not ctypes.windll.kernel32.GetLogicalDrives() >> (ord(c) - 65) & 1)
        valore(CHIAVE, "cartella_utente", libera + r":\zqj")
        w = apri("--parte=avvio")
        ok(nome, "Cartella dell'utente" in w.avviso(), w.avviso())

    @caso("altro account, sulle voci vere, solo lette: le stesse righe che vede chi usa il PC")
    def altro_vere(nome):
        campi = (NOME, EDITORE, DOVE, STATO, COMANDO, EXE)
        st["w"] = w = Avvio("--parte=avvio", vere=True)
        fermo = lambda: aspetta(lambda: w.chiedi(47, 0) == 2 and w.chiedi(47, 2) == 1, 20.0) and time.sleep(1.0)
        fermo()
        sue = w.righe(*campi)
        w.chiudi()
        st["w"] = None
        w = altro(vere=True)
        fermo()
        viste = w.righe(*campi)
        diversi = [(CAMPI[c], a[2]) for k, a in sue.items() if k in viste for c in campi if a[c] != viste[k][c]]
        print("      righe %d, in pacchetto %d, campi diversi %s" % (len(sue), sum(v[2] == IN_PACCHETTO for v in sue.values()), diversi))
        ok(nome, sue and set(sue) == set(viste) and not diversi and not w.avviso(), (len(sue), len(viste), w.avviso()))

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
            C["togli_chiave"](AMMINISTRATORE)
            for v in ("utente", "tutti", "pacchetti"):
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
        C["togli_chiave"](AMMINISTRATORE)
        try:
            winreg.DeleteKey(winreg.HKEY_CURRENT_USER, r"Software\z-t-prova")  # solo se è rimasta vuota
        except OSError:
            pass
    print("%d esiti, %d falliti" % (len(esiti), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
