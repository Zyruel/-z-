# [z] — le protezioni di build.bat provate con un ambiente finto (Issue 29, prompt 210): ciò che chi lancia ha nel
# PATH, nelle variabili e nella radice del progetto non deve entrare nell'exe. Da rifare a ogni cambio di build.bat
# e a ogni aggiornamento di Visual Studio.
#
#   python -I -X utf8 prove/build-ambiente.py [--caso <testo>]… [--build <build.bat>]
#
# Lavora in un progetto finto in una cartella temporanea (con spazi, "!" e parentesi nel nome): una copia di
# build.bat e di core\shader.hlsl, un'app e due programmi di poche righe. Gli eseguibili di build\ non si toccano.
# L'ambiente finto è solo dei processi avviati qui (niente setx, niente registro di Windows). Le trappole sono
# script .bat con il nome degli strumenti, nel PATH e nella radice: chi parte lascia il suo nome in un file.
# Che cosa è entrato nell'ambiente di compilazione si legge con un build_zig.bat finto, che "build.bat motore"
# chiama con lo stesso ambiente di cl (tranne il PATH, ridato per zig) e che scrive le sue variabili.
# --caso <testo> (ripetibile): solo i casi il cui nome contiene il testo. --build: un altro build.bat (una copia con
# una protezione tolta, per vedere che la prova fallisce). Esce con 1 se un caso non torna.
# Non si provano qui: uno strumento o una cartella di INCLUDE e LIB fuori da Program Files (vorrebbe un Visual Studio
# spostato) e la prova d'avvio di "build.bat motore avvio".
import os, re, shutil, subprocess, sys, tempfile

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, QUI)
from finti import Esiti, casi_voluti  # il conto dei casi e --caso

RADICE = os.path.dirname(QUI)
CMD = os.path.join(os.environ["SystemRoot"], "System32", "cmd.exe")
TEMPO_S = 300  # oltre, una compilazione è bloccata
MARCA = "zf-trappola"  # in ogni valore finto: nell'ambiente di compilazione non ne deve restare uno
ERRORE = re.compile(r"\berror [A-Z]+\d+")  # un errore di cl, link o rc nell'uscita
TRAPPOLE = ("cl", "link", "rc", "fxc", "vswhere", "reg", "findstr", "where", "powershell", "cmd")
# Ciò che build.bat svuota o rifà per nome…
VARIABILI = ("CL", "_CL_", "LINK", "_LINK_", "INCLUDE", "EXTERNAL_INCLUDE", "LIB", "LIBPATH", "CD", "ERRORLEVEL",
             "SystemRoot", "windir", "ProgramFiles", "ProgramFiles(x86)", "ProgramW6432")
# …e per inizio del nome (gli script di vcvars64): un nome inventato per ognuno, che vcvars64 non riscrive
INIZI = ("VC", "VS", "Windows", "UniversalCRT", "UCRT", "NETFX", "Framework", "ExtensionSdkDir", "IFCPATH", "TEST_",
         "DevEnvDir", "CommandPromptType", "__", "_VC", "_NETFX", "_WINSDK")

APP = r'''#include <windows.h>
#ifdef ZF_SHADERS_FXC
#include "shader_vs.h"
#include "shader_ps.h"
#else
#error niente shader precompilati
#endif
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) { return g_vs[0] + g_ps[0]; }
'''
PROGRAMMA = "#include <windows.h>\nint wmain() { return 0; }\n"
MOTORE = "#include <windows.h>\nint WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) { return 0; }\n"
FINTO_ZIG = "@echo off\r\nset > ambiente.txt\r\nexit /b 0\r\n"


def scrivi(f, testo):
    os.makedirs(os.path.dirname(f), exist_ok=True)
    with open(f, "w", encoding="utf-8", newline="") as g:
        g.write(testo)


class Progetto:
    def __init__(self, base, build):
        self.base = base
        self.dir = os.path.join(base, "progetto !(prova) x")
        self.trappole = os.path.join(base, MARCA)
        self.eseguiti = os.path.join(base, "eseguiti.txt")
        os.makedirs(os.path.join(self.dir, "core"))
        os.makedirs(self.trappole)
        shutil.copy(build, os.path.join(self.dir, "build.bat"))
        shutil.copy(os.path.join(RADICE, "core", "shader.hlsl"), os.path.join(self.dir, "core"))
        scrivi(self.f("app", "z-a", "z-a.cpp"), APP)
        scrivi(self.f("app", "z-a", "z-a.rc"), 'STRINGTABLE\nBEGIN\n1 "z"\nEND\n')
        scrivi(self.f("prove", "x.cpp"), PROGRAMMA)
        scrivi(self.f("prove", "motore-minimo.cpp"), MOTORE)
        scrivi(self.f("strumenti", "firma.cpp"), PROGRAMMA)
        scrivi(self.f("build_zig.bat"), FINTO_ZIG)
        for nome in TRAPPOLE + ("zig",):
            scrivi(os.path.join(self.trappole, nome + ".bat"), self.trappola(nome + " (PATH)"))

    def f(self, *parti):
        return os.path.join(self.dir, *parti)

    def trappola(self, nome):
        return '@echo off\r\n>>"%s" echo %s\r\nexit /b 1\r\n' % (self.eseguiti, nome)

    def piantate(self, si):
        """Le trappole nella radice del progetto, messe o tolte."""
        for nome in TRAPPOLE:
            if si:
                scrivi(self.f(nome + ".bat"), self.trappola(nome + " (radice)"))
            elif os.path.exists(self.f(nome + ".bat")):
                os.remove(self.f(nome + ".bat"))

    def ambiente(self, cambi=()):
        """Quello di chi lancia la prova, con le trappole in testa al PATH e i cambi."""
        # NoDefaultCurrentDirectoryInExePath di chi lancia (certi terminali la mettono) toglierebbe la cartella
        # corrente dalla ricerca dei comandi al posto di build.bat, e le trappole nella radice non partirebbero mai
        a = {k: v for k, v in os.environ.items()
             if not k.upper().startswith("ZF_") and k.upper() != "NODEFAULTCURRENTDIRECTORYINEXEPATH"}
        # un solo PATH, qualunque maiuscola abbia: con due chiavi il figlio ne prenderebbe una a caso
        percorso = next((a.pop(k) for k in list(a) if k.upper() == "PATH"), "")
        a["PATH"] = self.trappole + ";" + percorso
        for k, v in dict(cambi).items():
            for altra in [x for x in a if x.upper() == k.upper()]:
                del a[altra]
            a[k] = v
        return a

    def avvia(self, argomenti, ambiente=None):
        return subprocess.Popen([CMD, "/d", "/c", ".\\build.bat"] + argomenti, cwd=self.dir, env=ambiente or self.ambiente(),
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)

    def fine(self, p):
        try:
            testo = p.communicate(timeout=TEMPO_S)[0]
        except subprocess.TimeoutExpired:
            # per PID, con ciò che ha avviato: chiuso il solo cmd, un cl o un link bloccato terrebbe aperta l'uscita
            subprocess.run([os.path.join(os.path.dirname(CMD), "taskkill.exe"), "/T", "/F", "/PID", str(p.pid)],
                           capture_output=True)
            testo = p.communicate(timeout=30)[0] + b"\nbloccato: chiuso dopo il tempo massimo"
        return p.returncode, testo.decode("cp850", "replace")

    def build(self, *argomenti, cambi=()):
        return self.fine(self.avvia(list(argomenti), self.ambiente(cambi)))

    def presi(self):
        """Le trappole partite, e il conto riparte."""
        if not os.path.exists(self.eseguiti):
            return []
        with open(self.eseguiti, encoding="utf-8", errors="replace") as f:
            nomi = sorted(set(f.read().split("\n")) - {""})
        os.remove(self.eseguiti)
        return [n.strip() for n in nomi]

    def c_e(self, *parti):
        return os.path.exists(self.f(*parti))

    def togli_exe(self):
        shutil.rmtree(self.f("build"), ignore_errors=True)


def coda(testo):
    return "\n".join("        " + r for r in testo.strip().splitlines()[-8:])


# --- i casi: ognuno torna l'elenco dei difetti (vuoto: va) -----------------------------------------
def ambiente_finto(P):
    """PATH, variabili e radice finti insieme, con build.bat motore: compila, nessuna trappola parte e di ciò che
    è finto non resta niente nell'ambiente di compilazione."""
    cambi = {v: os.path.join(P.trappole, v) for v in VARIABILI}
    # opzioni innocue: se restano, la compilazione va e le si vede nell'ambiente
    cambi.update({"CL": "/D" + MARCA.replace("-", "_"), "_CL_": "/D" + MARCA.replace("-", "_"),
                  "LINK": "/IGNORE:4099 " + MARCA, "_LINK_": "/IGNORE:4099 " + MARCA})
    cambi.update({i + "zfTrappola": MARCA for i in INIZI})
    # un PATH che, copiato con %PATH%, eseguirebbe ciò che ha scritto
    percorso = P.ambiente()["PATH"] + ';zf"&echo PATH-eseguito>>"%s"&"' % P.eseguiti
    cambi["PATH"] = percorso
    P.togli_exe()
    P.piantate(True)
    try:
        uscita, testo = P.build("motore", cambi=cambi)
    finally:
        P.piantate(False)
    difetti = ["partita la trappola " + n for n in P.presi()]
    if uscita or not P.c_e("build", "motore-minimo.exe"):
        difetti.append("build.bat motore esce con %d:\n%s" % (uscita, coda(testo)))
    if not P.c_e("ambiente.txt"):
        difetti.append("build_zig.bat non è partito: l'ambiente non si è potuto leggere")
    else:
        with open(P.f("ambiente.txt"), encoding="cp850", errors="replace") as f:
            righe = f.read().splitlines()
        os.remove(P.f("ambiente.txt"))
        for r in righe:
            nome, _, valore = r.partition("=")
            # PATH torna apposta per zig, e PATH0 è dove build.bat lo tiene
            if nome.upper() not in ("PATH", "PATH0") and (MARCA in valore or MARCA.replace("-", "_") in valore):
                difetti.append("resta nell'ambiente di compilazione: " + r)
    return difetti


def app_con_trappole(P):
    """build.bat <app> e <app> dev con le trappole: compilano, con gli shader precompilati."""
    P.togli_exe()
    P.piantate(True)
    difetti = []
    try:
        for modo, exe in ((None, "z-a.exe"), ("dev", "z-a-dev.exe")):
            uscita, testo = P.build(*(["z-a"] + ([modo] if modo else [])))
            if uscita or not P.c_e("build", exe):
                difetti.append("build.bat z-a %s esce con %d:\n%s" % (modo or "", uscita, coda(testo)))
    finally:
        P.piantate(False)
    return difetti + ["partita la trappola " + n for n in P.presi()]


def comspec(P):
    """Un ComSpec che non è il cmd di Windows: build.bat si ferma prima di compilare."""
    P.togli_exe()
    uscita, testo = P.build("z-a", cambi={"ComSpec": os.path.join(P.trappole, "zf-cmd.exe")})
    difetti = []
    if not uscita or "COMSPEC" not in testo:
        difetti.append("non si ferma sul ComSpec (uscita %d):\n%s" % (uscita, coda(testo)))
    if P.c_e("build", "z-a.exe"):
        difetti.append("l'exe c'è lo stesso")
    return difetti + ["partita la trappola " + n for n in P.presi()]


def librerie(P):
    """Una *.lib nella radice del progetto: link la prenderebbe prima di quella del Windows SDK."""
    P.togli_exe()
    scrivi(P.f("user32.lib"), "")
    try:
        uscita, testo = P.build("z-a")
    finally:
        os.remove(P.f("user32.lib"))
    difetti = []
    if not uscita or "librerie" not in testo:
        difetti.append("non si ferma sulla libreria nella radice (uscita %d):\n%s" % (uscita, coda(testo)))
    if P.c_e("build", "z-a.exe"):
        difetti.append("l'exe c'è lo stesso")
    return difetti


def cartella_generata(P):
    """Un'intestazione lasciata in build\\gen (che è tra le /I): la cartella si rifà a ogni compilazione, e se non
    si può svuotare build.bat si ferma."""
    P.togli_exe()
    difetti = []
    scrivi(P.f("build", "gen", "z-a", "occupato.h"), "")
    with open(P.f("build", "gen", "z-a", "occupato.h"), "rb"):  # aperto: rd non lo toglie
        uscita, testo = P.build("z-a")
    if not uscita or "non si puo' svuotare" not in testo or P.c_e("build", "z-a.exe"):
        difetti.append("con build\\gen\\z-a occupata non si ferma (uscita %d):\n%s" % (uscita, coda(testo)))
    for gen, argomenti in (("prova", ["prova", "prove\\x.cpp"]), ("z-a", ["z-a"]), ("z-a-dev", ["z-a", "dev"])):
        scrivi(P.f("build", "gen", gen, "windows.h"), "#error intestazione piantata\n")
        uscita, testo = P.build(*argomenti)
        if uscita or P.c_e("build", "gen", gen, "windows.h"):
            difetti.append("build\\gen\\%s non si rifà (uscita %d):\n%s" % (gen, uscita, coda(testo)))
    return difetti


def release_e_dev(P):
    """Release e dev insieme: ognuna la sua cartella, tutti e due gli exe (l'app non compila senza shader)."""
    P.togli_exe()
    partiti = [P.avvia(["z-a"]), P.avvia(["z-a", "dev"])]
    difetti = []
    for p, exe in zip(partiti, ("z-a.exe", "z-a-dev.exe")):
        uscita, testo = P.fine(p)
        if uscita or not P.c_e("build", exe):
            difetti.append("%s: uscita %d\n%s" % (exe, uscita, coda(testo)))
    # con una cartella sola a volte passerebbe lo stesso (dipende da chi arriva prima): si guarda che siano due
    difetti += ["manca la cartella build\\gen\\" + g for g in ("z-a", "z-a-dev") if not P.c_e("build", "gen", g)]
    return difetti


def due_release(P):
    """Due release insieme nella stessa cartella scrivono gli stessi file (build\\gen\\<app> e l'exe), e build.bat
    non promette che riescano: chi fallisce lo dice, e chi esce con 0 non ha errori; nessuna riesce senza shader
    (l'app non compila senza ZF_SHADERS_FXC e senza le intestazioni); se riescono tutte e due l'exe c'è. Se una
    fallisce l'exe può mancare anche con l'altra riuscita (il link che non riesce a scriverlo lo toglie): conta
    che una compilazione da sola, subito dopo, riesca e lo scriva."""
    difetti = []
    for giro in range(3):
        P.togli_exe()
        esiti = [P.fine(p) for p in [P.avvia(["z-a"]), P.avvia(["z-a"])]]
        guai = []
        for uscita, testo in esiti:
            if uscita and "Compilazione fallita" not in testo:
                guai.append("una esce con %d senza dire che è fallita" % uscita)
            if not uscita and ERRORE.search(testo):
                guai.append("una esce con 0 dopo un errore")
        if any(u for u, _ in esiti):
            if P.c_e("build", "z-a.exe"):
                os.remove(P.f("build", "z-a.exe"))  # per vedere che è la compilazione da sola a scriverlo
            esiti.append(P.build("z-a"))
            if esiti[-1][0] or not P.c_e("build", "z-a.exe"):
                guai.append("la terza, da sola subito dopo, non scrive l'exe")
        elif not P.c_e("build", "z-a.exe"):
            guai.append("riescono tutte e due e l'exe non c'è")
        if guai:
            # tutte le uscite: quella che spiega il difetto può essere l'altra
            uscite = "".join("\n      uscita %d:\n%s" % (u, coda(t)) for u, t in esiti)
            difetti.append("giro %d: %s%s" % (giro + 1, "; ".join(guai), uscite))
    return difetti


def argomenti(P):
    """firma e prova solo come prima parola, e la terza può essere solo map."""
    difetti = []
    for a, exe in ((["z-a", "firma"], "firma.exe"), (["z-a", "dev", "altro"], "z-a-dev.exe")):
        P.togli_exe()
        uscita, testo = P.build(*a)
        if not uscita or "Uso:" not in testo or P.c_e("build", exe):
            difetti.append("build.bat %s non dà l'uso (uscita %d):\n%s" % (" ".join(a), uscita, coda(testo)))
    return difetti


CASI = (("ambiente-finto", ambiente_finto), ("app-con-trappole", app_con_trappole), ("comspec", comspec),
        ("librerie", librerie), ("cartella-generata", cartella_generata), ("release-e-dev", release_e_dev),
        ("due-release", due_release), ("argomenti", argomenti))


def main():
    a = sys.argv[1:]
    voluti = casi_voluti(a)
    build = os.path.join(RADICE, "build.bat")
    while a:
        if a[0] == "--caso":
            a = a[2:]
        elif a[0] == "--build" and len(a) > 1:
            build = os.path.abspath(a[1])
            a = a[2:]
        else:
            sys.exit("opzione sconosciuta: %s (l'uso è in cima al file)" % a[0])
    scelti = [c for c in CASI if not voluti or any(v in c[0] for v in voluti)]
    if not scelti:
        sys.exit("nessun caso contiene %s. I casi: %s" % (" né ".join(voluti), ", ".join(c[0] for c in CASI)))
    esiti = Esiti()
    base = tempfile.mkdtemp(prefix="z-ambiente-")
    try:
        P = Progetto(base, build)
        for nome, caso in scelti:
            difetti = caso(P)
            esiti.ok(nome, not difetti)
            for d in difetti:
                print("      " + d)
    finally:
        shutil.rmtree(base, ignore_errors=True)
    esiti.chiudi()


if __name__ == "__main__":
    main()
