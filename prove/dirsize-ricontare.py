"""Un file che cambia nella cartella aperta fa ricontare le sottocartelle? (dirsize.cpp, prompt 112)

    python -I -X utf8 prove/dirsize-ricontare.py [secondi, predefinito 130] [--exe build\\z-f-dev.exe]

Crea %LOCALAPPDATA%\\Temp\\z-f-prova\\W112 (5 sottocartelle da 400 file e tick.txt), avvia una finestra
di prova ridotta a icona (--new-window), tocca tick.txt ogni 5 s per <secondi>, e con F12 aperto
fotografa il pannello in quattro momenti (PNG nella stessa cartella, da guardare con Read, riga
"dimensione cartelle (thread)": "N cartelle"):
  ricontare-inizio     dopo l'apertura: 5 cartelle
  ricontare-fine       dopo i tick: deve restare 5 (con la correzione del 112; prima 15 in 130 s)
  ricontare-ingresso   dopo Invio su S0 e Alt+Sinistra: un ingresso e' una richiesta, 10
  ricontare-f5         dopo F5: 15
La finestra si chiude per PID; W112 resta (si rifa da capo a ogni lancio)."""
import os, shutil, subprocess, sys, time

sys.stdout.reconfigure(encoding="utf-8")
args = sys.argv[1:]
exe = r"build\z-f-dev.exe"
if "--exe" in args:
    i = args.index("--exe"); exe = args[i + 1]; del args[i:i + 2]
secondi = int(args[0]) if args else 130
zf = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
prova = os.path.join(zf, "prove", "finestra-prova.py")
out = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova")
base = os.path.join(out, "W112")
shutil.rmtree(base, ignore_errors=True)
for s in range(5):
    d = os.path.join(base, f"S{s}")
    os.makedirs(d)
    for i in range(400):
        with open(os.path.join(d, f"f{i}.txt"), "w") as f:
            f.write("x" * 500)
open(os.path.join(base, "tick.txt"), "w").write("0")

def fp(pid, *a):
    return subprocess.run([sys.executable, "-I", "-X", "utf8", prova, str(pid), *a],
                          capture_output=True, text=True, cwd=zf).stdout

def foto(pid, nome):
    fp(pid, "muovi", "420", "320")  # F12 si aggiorna solo con un frame
    time.sleep(0.5)
    fp(pid, "foto", os.path.join(out, nome))

si = subprocess.STARTUPINFO()
si.dwFlags = subprocess.STARTF_USESHOWWINDOW
si.wShowWindow = 7  # ridotta, senza attivarsi: non prende la tastiera
p = subprocess.Popen([os.path.join(zf, exe) if not os.path.isabs(exe) else exe, "--new-window", base], startupinfo=si)
try:
    time.sleep(3)
    fp(p.pid, "dietro")
    time.sleep(3)
    fp(p.pid, "tasto", "0x7B")  # F12
    time.sleep(0.5)
    foto(p.pid, "ricontare-inizio.png")
    t0 = time.time(); n = 0
    while time.time() - t0 < secondi:
        n += 1
        open(os.path.join(base, "tick.txt"), "w").write(str(n))
        time.sleep(5)
    foto(p.pid, "ricontare-fine.png")
    fp(p.pid, "tasto", "0x7B"); time.sleep(0.5)          # F12 chiude: i tasti vanno alla lista
    fp(p.pid, "tasto", "0x0D"); time.sleep(2)            # Invio su S0
    fp(p.pid, "tasto", "0x25", "alt"); time.sleep(3)     # Alt+Sinistra: indietro, a W112
    fp(p.pid, "tasto", "0x7B"); time.sleep(0.5)
    foto(p.pid, "ricontare-ingresso.png")
    fp(p.pid, "tasto", "0x74"); time.sleep(3)            # F5
    foto(p.pid, "ricontare-f5.png")
    print("fatto,", n, "tick; PNG in", out)
finally:
    subprocess.run(["taskkill", "/PID", str(p.pid)], capture_output=True)
