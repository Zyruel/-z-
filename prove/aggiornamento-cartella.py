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
#                  pronto, e qui winhttp.dll è caricata (la prova che negli altri casi non lo è davvero).
#                  Passa 10 giri su 10 (--solo=server --giri=10). Il 12030 al download, che una volta su 3-4 lo
#                  faceva fallire, veniva dalla chiusura del server di prova (vedi il suo commento), non dall'app
#                  né da UPD_TRIES
#   cartella-protetta  la copia sta in una cartella dove l'utente non scrive (icacls: solo lettura per gli Utenti,
#                  come Program Files; prompt 141): stato 6 (pronto ma serve il consenso di amministratore),
#                  l'exe è rimasto com'era, niente .old né .nuovo accanto, e l'exe nuovo, identico a quello della
#                  cartella, aspetta nella cartella dei dati. Il registro accanto all'exe non si scrive: l'esito
#                  si legge da prova-aggiorna.txt nella cartella dei dati
#   consenso       solo con --consenso, e solo con qualcuno che clicchi il consenso di Windows: lo stesso caso con
#                  --prova-admin, che fa il clic. Atteso stato 3, l'exe nuovo al suo posto, la copia di prima nella
#                  cartella dei dati; un secondo avvio toglie la copia di prima e l'exe pronto
# Esce con 1 se un caso non dà l'esito atteso.
import hashlib, os, re, shutil, socket, subprocess, sys, time

sys.stdout.reconfigure(encoding="utf-8")
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
BUILD = os.path.join(ROOT, "build")
EXE = os.path.join(BUILD, "motore-minimo-aggiorna.exe")
FIRMA = os.path.join(BUILD, "firma.exe")
FILE, TAG, VER = "z-motore-minimo", "z-motore-minimo-v", "0.0.1"
PORT = 8767

ARGOMENTI = list(sys.argv)
CONSENSO = "--consenso" in sys.argv
RIFIUTO = "--rifiuto" in sys.argv
for opz in ("--consenso", "--rifiuto"):
    if opz in sys.argv:
        sys.argv.remove(opz)
# --solo=<caso>: solo quel caso (gli altri non partono); --giri=N: il caso «server» ripetuto N volte, con un solo
# server (un esito «NO» di quel caso non vale finché non è stabile in 10 giri: prompt 152)
SOLO = next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--solo=")), None)
GIRI_TESTO = next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--giri=")), "1")
sys.argv = [a for a in sys.argv if not a.startswith(("--solo=", "--giri="))]
if not GIRI_TESTO.isdigit() or int(GIRI_TESTO) < 1:  # 0 giri non farebbe partire il caso e la prova direbbe «esito atteso»
    sys.exit("--giri=%s: un numero da 1 in su" % GIRI_TESTO)
GIRI = int(GIRI_TESTO)
# I nomi dei casi di caso(), uno per uno: un caso nuovo si aggiunge anche qui, o --solo lo dice sconosciuto
CASI = ("fonte-ok", "firma-sbagliata", "aggiorna-da", "senza-firma", "cartella-protetta", "manca", "nome-di-rete-sbagliato",
        "server-spento", "senza-indirizzi", "server", "consenso", "rifiuto")
if SOLO and SOLO not in CASI:  # un nome sbagliato non farebbe partire niente e la prova direbbe «esito atteso»
    sys.exit("--solo=%s: caso sconosciuto (%s)" % (SOLO, ", ".join(CASI)))
if SOLO in ("consenso", "rifiuto") and ("--" + SOLO) not in ARGOMENTI:  # il consenso di Windows si clicca a mano: parte solo con la sua opzione
    sys.exit("--solo=%s vuole anche --%s" % (SOLO, SOLO))
if len(sys.argv) != 2:
    sys.exit("Uso: python -I -X utf8 prove\\aggiornamento-cartella.py <cartella di lavoro> [--consenso | --rifiuto] [--solo=<caso>] [--giri=N]")
W = os.path.abspath(sys.argv[1])
os.makedirs(W, exist_ok=True)
fails = []
eseguiti = []  # i casi che sono partiti: con --solo, zero vuol dire che la prova non ha provato niente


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


def sblocca(cartella):
    """La cartella protetta dalla prova di prima torna scrivibile (icacls /reset: i permessi ereditati; si è
    i proprietari, non servono diritti di amministratore), così rmtree può toglierla."""
    if os.path.isdir(cartella):
        subprocess.run(["icacls", cartella, "/reset", "/t", "/q"], capture_output=True)


def caso(nome, args, atteso, nuovo=None, winhttp=0, errore=None, protetta=False, timeout=90, avviso=None):
    """Lancia una copia del programma minimo e legge il registro: stato (atteso), errore, winhttp.dll;
    nuovo: l'exe della cartella, se l'aggiornamento deve averlo messo al posto della copia.
    protetta: la copia sta in una cartella senza scrittura per l'utente (Program Files); lo stato si legge
    da prova-aggiorna.txt nella cartella dei dati, perché il registro accanto all'exe non si scrive."""
    if SOLO and nome != SOLO:
        return
    eseguiti.append(nome)
    print(nome)
    run = os.path.join(W, "caso-" + nome)
    sblocca(os.path.join(run, "protetta"))
    shutil.rmtree(run, ignore_errors=True)
    os.makedirs(run)
    dove = os.path.join(run, "protetta") if protetta else run
    os.makedirs(dove, exist_ok=True)
    copia = os.path.join(dove, FILE + ".exe")
    shutil.copy(EXE, copia)
    prima = sha(copia)
    if protetta:  # Amministratori e SYSTEM tutto, Utenti solo lettura: come Program Files
        r = subprocess.run(["icacls", dove, "/inheritance:r", "/grant:r", "*S-1-5-32-544:(OI)(CI)F", "*S-1-5-18:(OI)(CI)F",
                            "*S-1-5-32-545:(OI)(CI)RX"], capture_output=True, text=True)
        check(r.returncode == 0, "cartella resa non scrivibile con icacls")
        try:
            open(os.path.join(dove, "x.txt"), "w").close()
            check(False, "la cartella protetta è ancora scrivibile")
        except PermissionError:
            pass
    e = dict(os.environ)
    e["APPDATA"] = os.path.join(run, "appdata")  # impostazioni.txt (UI.updLast) non va nei dati veri
    os.makedirs(e["APPDATA"])
    dati = os.path.join(e["APPDATA"], FILE)
    p = subprocess.Popen([copia, "--prova-aggiorna"] + args, cwd=run, env=e)
    try:
        p.wait(timeout=timeout)
    except subprocess.TimeoutExpired:
        p.kill()
        check(False, "il programma non si è chiuso da solo in %d s" % timeout)
    registro = os.path.join(dati, "prova-aggiorna.txt") if protetta else os.path.join(run, FILE + "-log.txt")
    log = open(registro, encoding="utf-8", errors="replace").read() if os.path.exists(registro) else ""
    m = re.search(r"prova aggiornamento: stato 0x([0-9a-f]+)", log)
    stato = int(m.group(1), 16) if m else None
    check(stato == atteso, "stato %s (atteso %d: 2 aggiornato, 3 pronto, 4 a mano, 5 errore, 6 pronto ma serve il consenso)" % (stato, atteso))
    if stato != atteso:  # il perché sta nel registro: senza queste righe un NO non dice che cosa è andato storto
        for riga in log.splitlines():
            if "aggiornamento" in riga:
                print("       registro: " + riga.strip(), flush=True)
    m = re.search(r"prova aggiornamento: winhttp.dll caricata 0x([0-9a-f]+)", log)
    check(m is not None and int(m.group(1), 16) == winhttp, "winhttp.dll %s" % ("caricata" if winhttp else "mai caricata"))
    if errore:
        check(errore in log, "il registro dice «%s»" % errore)
    if avviso:  # il programma minimo scrive gli avvisi di --prova-aggiorna in prova-avvisi.txt
        f = os.path.join(dati, "prova-avvisi.txt")
        testo = open(f, encoding="utf-8", errors="replace").read() if os.path.exists(f) else ""
        check(avviso in testo, "l'avviso dice «%s» (avvisi: %s)" % (avviso, testo.strip().replace("\n", " | ")))
    old = os.path.join(run, FILE + ".old.exe")
    if protetta and atteso == 6:  # pronto, ma serve il consenso: niente è cambiato accanto all'exe
        check(sha(copia) == prima and sorted(os.listdir(dove)) == [FILE + ".exe"], "l'exe è rimasto com'era, niente .old né .nuovo accanto")
        pronti = [f for f in os.listdir(dati) if f.startswith(FILE + ".nuovo-")] if os.path.isdir(dati) else []
        check(len(pronti) == 1 and sha(os.path.join(dati, pronti[0])) == sha(nuovo), "l'exe nuovo aspetta nella cartella dei dati, identico a quello della cartella")
    elif protetta:  # dopo il consenso: l'exe nuovo al suo posto, la copia di prima nella cartella dei dati
        check(sha(copia) == sha(nuovo), "l'exe è quello della cartella")
        vecchie = [f for f in os.listdir(dati) if f.startswith(FILE + ".old")]
        check(len(vecchie) == 1 and sha(os.path.join(dati, vecchie[0])) == prima, "la copia di prima è nella cartella dei dati")
        check(sorted(os.listdir(dove)) == [FILE + ".exe"], "accanto all'exe c'è solo l'exe")
    elif nuovo:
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
caso("cartella-protetta", ["--aggiorna-da=" + ALTRA], 6, nuovo=exe_altra, protetta=True)
sblocca(os.path.join(W, "caso-cartella-protetta", "protetta"))
caso("manca", ["--aggiorna-da=" + os.path.join(W, "non-esiste")], 5, errore="manca releases.json")
# Una condivisione di rete: un nome che Windows non risolve dà «percorso di rete non trovato» subito (nome scritto
# male: «manca»); un indirizzo che non risponde (192.0.2.1: TEST-NET-1, non instradato) lo dà dopo decine di
# secondi (21 il 18/12): è un server spento, e l'avviso lo dice (fileGet, prompt 151). Windows ripete subito una
# risposta già data per lo stesso indirizzo, per qualche minuto: il secondo giro può dare «manca» (non è un errore)
caso("nome-di-rete-sbagliato", ["--aggiorna-da=\\\\zf-prova-non-esiste\\prova"], 5, errore="manca releases.json")
caso("server-spento", ["--aggiorna-da=\\\\192.0.2.1\\prova"], 5, errore="non risponde", timeout=120)
SENZA_URL = os.path.join(W, "senza-indirizzi")
exe_senza_url = cartella(SENZA_URL, "a", senza_indirizzi=True)
caso("senza-indirizzi", ["--aggiorna-da=" + SENZA_URL], 3, nuovo=exe_senza_url)
# Il server di prova serve la cartella ALTRA (il suo releases.json ha i nomi, non gli indirizzi: lo riscrive il server)
srv_log = open(os.path.join(W, "server.txt"), "w", encoding="utf-8")  # le richieste, per capire un NO
srv = subprocess.Popen([sys.executable, "-I", "-X", "utf8", os.path.join(ROOT, "prove", "aggiornamenti-prova.py"), ALTRA,
                        str(PORT), "--tag=" + TAG, "--file=" + FILE], cwd=ROOT,
                       stdout=srv_log, stderr=subprocess.STDOUT)
try:
    for _ in range(50):
        try:
            socket.create_connection(("127.0.0.1", PORT), timeout=0.2).close()
            break
        except OSError:
            time.sleep(0.1)
    for _ in range(GIRI):
        caso("server", ["--aggiorna-da=http://127.0.0.1:%d" % PORT], 3, nuovo=exe_altra, winhttp=1)
finally:
    srv.kill()
    srv_log.close()

if CONSENSO and SOLO in (None, "consenso"):
    # Il consenso di Windows lo clicca chi è al PC (Claude non lo accetta): una volta
    print("\n>>> Tra poco compare il consenso di Windows (UAC): va cliccato «Sì». <<<", flush=True)
    caso("consenso", ["--aggiorna-da=" + ALTRA, "--prova-admin"], 3, nuovo=exe_altra, protetta=True, timeout=180)
    run = os.path.join(W, "caso-consenso")
    dati = os.path.join(run, "appdata", FILE)
    e = dict(os.environ)
    e["APPDATA"] = os.path.join(run, "appdata")
    print("consenso: il nuovo avvio toglie la copia di prima e l'exe pronto")
    subprocess.run([os.path.join(run, "protetta", FILE + ".exe"), "--prova-pulizia"], cwd=run, env=e, timeout=60)
    avanzi = [f for f in os.listdir(dati) if f.startswith(FILE + ".old") or f.startswith(FILE + ".nuovo")]
    check(not avanzi, "nella cartella dei dati non resta né la copia di prima né l'exe pronto %s" % avanzi)
    sblocca(os.path.join(run, "protetta"))

if RIFIUTO and SOLO in (None, "rifiuto"):
    print("\n>>> Tra poco compare il consenso di Windows (UAC): va RIFIUTATO («No»). <<<", flush=True)
    caso("rifiuto", ["--aggiorna-da=" + ALTRA, "--prova-admin"], 6, nuovo=exe_altra, protetta=True, timeout=180, avviso="Aggiornamento annullato")
    sblocca(os.path.join(W, "caso-rifiuto", "protetta"))

if SOLO and not eseguiti:
    sys.exit("--solo=%s: nessun caso è partito" % SOLO)
print("\n" + ("Tutti i casi: esito atteso." if not fails else "%d controlli falliti." % len(fails)))
sys.exit(1 if fails else 0)
