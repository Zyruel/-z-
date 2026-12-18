# [z] — prova degli aggiornamenti da una cartella (core/update.cpp, ZF_UPD_SOURCE; prompt 124).
#
#   python -I -X utf8 prove\aggiornamento-cartella.py <cartella di lavoro>
#
# La cartella di lavoro è vuota o nuova (lo scratchpad): ci vanno le chiavi di prova, le cartelle di
# aggiornamenti e una cartella per ogni caso. Le chiavi sono di prova: LOCALAPPDATA punta alla cartella
# di lavoro quando si lancia build\firma.exe, quindi la chiave vera di chi pubblica non si tocca.
# .githooks\pre-push blocca chiavi, .sig ed .exe: niente di tutto questo entra nel repository.
#
# Compila il programma minimo con /DPROVA_AGGIORNA (ZF_UPD_SOURCE e ZF_UPD_KEY da
# build\aggiornamento-prova.h, niente ZF_REPO) in build\motore-minimo-aggiorna.exe, poi per ogni caso
# ne lancia una COPIA (lo scambio la sostituisce) con --prova-aggiorna e legge l'esito dal registro:
#   fonte-ok       la cartella di ZF_UPD_SOURCE, firma giusta: pronto, l'exe è quello nuovo, la copia di
#                  prima è z-motore-minimo.old.exe, winhttp.dll mai caricata
#   firma-sbagliata  firmata con un'altra chiave: errore «la firma dell'exe non è valida», l'exe resta com'era
#   aggiorna-da    --aggiorna-da=<cartella> al posto di ZF_UPD_SOURCE (che qui ha la firma sbagliata): pronto
#   senza-firma    l'exe c'è, la firma no: «a mano» (stato 4), l'exe resta com'era
#   senza-indirizzi releases.json senza browser_download_url (da una cartella non serve): pronto
#   manca          la cartella non c'è: errore «manca releases.json», nessun exe cambiato
#   server         --aggiorna-da=http://127.0.0.1:<porta> (prove\aggiornamenti-prova.py, lo stesso indice):
#                  pronto, e qui winhttp.dll è caricata (la prova che negli altri casi non lo è davvero)
# Esce con 1 se un caso non dà l'esito atteso.
import hashlib, os, re, shutil, socket, subprocess, sys, time

sys.stdout.reconfigure(encoding="utf-8")
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
BUILD = os.path.join(ROOT, "build")
EXE = os.path.join(BUILD, "motore-minimo-aggiorna.exe")
FIRMA = os.path.join(BUILD, "firma.exe")
FILE, TAG, VER = "z-motore-minimo", "z-motore-minimo-v", "0.0.1"
PORT = 8767

if len(sys.argv) != 2:
    sys.exit("Uso: python -I -X utf8 prove\\aggiornamento-cartella.py <cartella di lavoro>")
W = os.path.abspath(sys.argv[1])
os.makedirs(W, exist_ok=True)
fails = []


def sha(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()


def sh(cmd, env=None):
    r = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return r.returncode, r.stdout + r.stderr


def env_chiave(nome):
    e = dict(os.environ)
    e["LOCALAPPDATA"] = os.path.join(W, "chiave-" + nome)
    os.makedirs(e["LOCALAPPDATA"], exist_ok=True)
    return e


def check(ok, testo):
    print(("  ok   " if ok else "  NO   ") + testo, flush=True)
    if not ok:
        fails.append(testo)


# --- le chiavi di prova e il programma minimo -------------------------------------------------------
if not os.path.exists(FIRMA):
    code, out = sh(["cmd", "/c", ".\\build.bat", "firma"])
    if code:
        sys.exit("build.bat firma non riuscito:\n" + out)
pub = {}
for k in ("a", "b"):
    e = env_chiave(k)
    if not os.path.exists(os.path.join(e["LOCALAPPDATA"], "z-f-firma", "chiave.bin")):
        code, out = sh([FIRMA, "nuova"], e)
        if code:
            sys.exit("firma nuova non riuscita:\n" + out)
    code, out = sh([FIRMA, "pubblica", "id"], e)
    if code or "ZF_UPD_KEY" not in out:
        sys.exit("firma pubblica id non riuscita:\n" + out)
    pub[k] = out
SORGENTE = os.path.join(W, "sorgente")
open(os.path.join(BUILD, "aggiornamento-prova.h"), "w", encoding="utf-8").write(
    '#define ZF_UPD_SOURCE L"%s"\n%s' % (SORGENTE.replace("\\", "\\\\"), pub["a"]))
code, out = sh(["cmd", "/c", ".\\build.bat", "prova", "prove\\motore-minimo.cpp", "/Ibuild", "/DPROVA_AGGIORNA",
                "/Fe:" + EXE, "/link", "/SUBSYSTEM:WINDOWS", "delayimp.lib", "/DELAYLOAD:winhttp.dll"])  # winhttp a caricamento ritardato, come nelle app (build.bat)
# D9025: /Fe: della riga di comando scavalca quello di build.bat prova (build\\), voluto
avvisi = [r for r in out.splitlines() if ": warning " in r and "D9025" not in r]
print("compilazione:", "ok" if code == 0 and not avvisi else "NO")
if code or avvisi:
    sys.exit(out)

# --- le cartelle di aggiornamenti ---------------------------------------------------------------------
sys.path.insert(0, os.path.join(ROOT, "strumenti"))
from releases import releases as releases_of, write as releases_write


def cartella(dove, chiave, con_firma=True, senza_indirizzi=False):
    """Una cartella con la versione nuova (l'exe del programma minimo con qualche byte in più, per
    un'impronta diversa), firmata con la chiave data, e il suo releases.json."""
    shutil.rmtree(dove, ignore_errors=True)
    os.makedirs(dove)
    exe = os.path.join(dove, "%s-%s.exe" % (FILE, VER))
    shutil.copy(EXE, exe)
    with open(exe, "ab") as f:
        f.write(b"versione nuova " + dove.encode())
    if con_firma:
        code, out = sh([FIRMA, exe], env_chiave(chiave))
        assert code == 0, out
    out = releases_of(dove, FILE, TAG)
    if senza_indirizzi:  # da una cartella i nomi bastano: l'indirizzo dei file non serve
        for r in out:
            for a in r["assets"]:
                del a["browser_download_url"]
    releases_write(dove, out)
    return exe


def caso(nome, args, atteso, nuovo=None, winhttp=0, errore=None):
    """Lancia una copia del programma minimo e legge il registro: stato (atteso), errore, winhttp.dll;
    nuovo: l'exe della cartella, se l'aggiornamento deve averlo messo al posto della copia."""
    print(nome)
    run = os.path.join(W, "caso-" + nome)
    shutil.rmtree(run, ignore_errors=True)
    os.makedirs(run)
    copia = os.path.join(run, FILE + ".exe")
    shutil.copy(EXE, copia)
    prima = sha(copia)
    e = dict(os.environ)
    e["APPDATA"] = os.path.join(run, "appdata")  # impostazioni.txt (UI.updLast) non va nei dati veri
    os.makedirs(e["APPDATA"])
    p = subprocess.Popen([copia, "--prova-aggiorna"] + args, cwd=run, env=e)
    try:
        p.wait(timeout=90)
    except subprocess.TimeoutExpired:
        p.kill()
        check(False, "il programma non si è chiuso da solo in 90 s")
    log = open(os.path.join(run, FILE + "-log.txt"), encoding="utf-8", errors="replace").read() if os.path.exists(
        os.path.join(run, FILE + "-log.txt")) else ""
    m = re.search(r"prova aggiornamento: stato 0x([0-9a-f]+)", log)
    stato = int(m.group(1), 16) if m else None
    check(stato == atteso, "stato %s (atteso %d: 2 aggiornato, 3 pronto, 4 a mano, 5 errore)" % (stato, atteso))
    m = re.search(r"prova aggiornamento: winhttp.dll caricata 0x([0-9a-f]+)", log)
    check(m is not None and int(m.group(1), 16) == winhttp, "winhttp.dll %s" % ("caricata" if winhttp else "mai caricata"))
    if errore:
        check(errore in log, "il registro dice «%s»" % errore)
    old = os.path.join(run, FILE + ".old.exe")
    if nuovo:
        check(sha(copia) == sha(nuovo), "l'exe è quello della cartella")
        check(os.path.exists(old) and sha(old) == prima, "la copia di prima è z-motore-minimo.old.exe")
    else:
        check(sha(copia) == prima and not os.path.exists(old) and not os.path.exists(copia + ".nuovo"),
              "l'exe è rimasto com'era, niente .old.exe né .nuovo")


# --- i casi ---------------------------------------------------------------------------------------------
exe_a = cartella(SORGENTE, "a")
caso("fonte-ok", [], 3, nuovo=exe_a)
cartella(SORGENTE, "b")  # la sorgente di ZF_UPD_SOURCE ora ha la firma di un'altra chiave
caso("firma-sbagliata", [], 5, errore="la firma dell'exe non è valida")
ALTRA = os.path.join(W, "altra")
exe_altra = cartella(ALTRA, "a")
caso("aggiorna-da", ["--aggiorna-da=" + ALTRA], 3, nuovo=exe_altra)
SENZA = os.path.join(W, "senza-firma")
cartella(SENZA, "a", con_firma=False)
caso("senza-firma", ["--aggiorna-da=" + SENZA], 4, errore="la cartella non ha l'exe firmato")
caso("manca", ["--aggiorna-da=" + os.path.join(W, "non-esiste")], 5, errore="manca releases.json")
SENZA_URL = os.path.join(W, "senza-indirizzi")
exe_senza_url = cartella(SENZA_URL, "a", senza_indirizzi=True)
caso("senza-indirizzi", ["--aggiorna-da=" + SENZA_URL], 3, nuovo=exe_senza_url)
# Il server di prova serve la cartella ALTRA (il suo releases.json ha i nomi, non gli indirizzi: lo riscrive il server)
srv = subprocess.Popen([sys.executable, "-I", "-X", "utf8", os.path.join(ROOT, "prove", "aggiornamenti-prova.py"), ALTRA,
                        str(PORT), "--tag=" + TAG, "--file=" + FILE], cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
try:
    for _ in range(50):
        try:
            socket.create_connection(("127.0.0.1", PORT), timeout=0.2).close()
            break
        except OSError:
            time.sleep(0.1)
    caso("server", ["--aggiorna-da=http://127.0.0.1:%d" % PORT], 3, nuovo=exe_altra, winhttp=1)
finally:
    srv.kill()

print("\n" + ("Tutti i casi: esito atteso." if not fails else "%d controlli falliti." % len(fails)))
sys.exit(1 if fails else 0)
