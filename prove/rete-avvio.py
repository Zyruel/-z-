# [z]f — il tempo alla finestra con un percorso dato sulla riga di comando (prompt 154): la finestra deve
# comparire subito anche se il percorso è di rete e non risponde (principi 3 e 6: il thread dell'interfaccia
# non aspetta niente). Ogni caso è un processo z-f-dev suo, avviato con --new-window <argomento>.
#
# Uso (da Bash, nella cartella del progetto; da PowerShell lo stesso con `python -I -X utf8`):
#   python -I -X utf8 prove/rete-avvio.py [--giri N] [--attesa S] [--forza] [--exe <file.exe>] [caso ...]
# Casi (senza nome: tutti tranne "risponde" e "file-rete"):
#   cartella    una cartella locale con file finti                      (la lista subito)
#   file        un file locale: la finestra sulla sua cartella, voce selezionata
#   select      /select,<file locale>, come explorer.exe
#   nonesiste   un percorso locale che non c'è
#   muta        \\192.0.2.1\prova: TEST-NET-1 (RFC 5737), non risponde mai e non è di nessuno
#   risponde    \\localhost\C$: la rete di questo PC, che risponde (serve la condivisione amministrativa)
#   file-rete   \\localhost\C$\Windows\win.ini: un file su una rete che risponde (la finestra passa alla
#               cartella sopra: nel registro «avvio: è un file?» con codice 1)
# Non coperti: lettera di rete o ottica, \\?\C:\…, \\?\UNC\…, .lnk e zip su rete (a mano, da-verificare.md).
# Per ogni caso: i ms dalla partenza alla finestra visibile (mediana e massimo su --giri, predefinito 1),
# la risposta della finestra a WM_NULL per --attesa secondi (predefinito 3; con "muta" 25 per vedere
# anche l'avviso quando la rete arriva al timeout), le righe nuove di build\z-f-log.txt con "avvio:" e
# "contenuto". Esito: la finestra entro 200 ms (soglia del prompt 154) e mai senza risposta.
# Sicurezza: come finestre-prova.py (solo z-f-dev avviati qui, chiusi per HWND e poi per PID, i dati di
# z-f-dev rimessi, parte solo con il PC fermo da 20 s o con --forza). Niente tasti né mouse.
import os, runpy, statistics, subprocess, sys, time

sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
QUI = os.path.dirname(os.path.abspath(__file__))
FZ = runpy.run_path(os.path.join(QUI, "finestre-prova.py"))
Prova, Ferma = FZ["Prova"], FZ["Ferma"]
SOGLIA_MS = 200
RETE_MUTA = r"\\192.0.2.1\prova"


def casi(cartella):
    file = os.path.join(cartella, sorted(os.listdir(cartella))[3])
    return {
        "cartella": [cartella],
        "file": [file],
        "select": ["/select," + file],
        "nonesiste": [r"C:\z-f-prova-non-esiste\sotto"],
        "muta": [RETE_MUTA],
        "risponde": [r"\\localhost\C$"],
        # un file su una rete che risponde (la condivisione amministrativa della unità di sistema): la
        # lettura non lo apre come cartella, chiede gli attributi e la lista passa alla cartella sopra
        "file-rete": [r"\\localhost\%s$\Windows\win.ini" % os.environ.get("SystemDrive", "C:")[0]],
    }


def un_giro(exe, argomenti, attesa):
    p = Prova(exe)
    t0 = time.perf_counter()
    p.proc = subprocess.Popen([exe, "--new-window"] + argomenti, cwd=FZ["ROOT"],
                              env=dict(os.environ, ZF_DIETRO="1"))  # non prende il fuoco a chi usa il PC
    p.pid = p.proc.pid
    try:
        h = 0
        ms = None
        while time.perf_counter() - t0 < 60:
            f = p.finestre()
            if f:
                h, ms = f[0], (time.perf_counter() - t0) * 1000
                break
            time.sleep(0.003)
        if not h:
            raise Ferma("la finestra non compare entro 60 s")
        pings, t1 = [], time.time()
        while time.time() - t1 < attesa:
            pings.append(p.risponde(h))
            time.sleep(0.25)
        nulli = sum(1 for v in pings if v is None)
        peggiore = max([v for v in pings if v is not None] or [0])
        righe = [r for r in p.righe_registro() if "avvio:" in r or "contenuto" in r or "finestra nuova" in r]
        return ms, nulli, peggiore, righe
    finally:
        p.chiudi_tutte()


def main():
    a = sys.argv[1:]
    giri, attesa, forza, exe = 1, None, False, os.path.join(FZ["ROOT"], "build", "z-f-dev.exe")
    nomi = []
    while a:
        x = a.pop(0)
        if x == "--giri":
            giri = int(a.pop(0))
        elif x == "--attesa":
            attesa = float(a.pop(0))
        elif x == "--forza":
            forza = True
        elif x == "--exe":
            exe = a.pop(0)
        else:
            nomi.append(x)
    FZ["prepara_cartella"]()
    tutti = casi(FZ["CARTELLA"])
    nomi = nomi or [n for n in tutti if n not in ("risponde", "file-rete")]
    aperti = sorted(set(FZ["processi"]("z-f-dev.exe") + FZ["processi"](os.path.basename(exe))))
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    s = FZ["libero_s"]()
    if not forza and s < FZ["LIBERO_S"]:
        sys.exit("il PC è fermo da %.0f s (servono %d): qualcuno lo sta usando (--forza per partire lo stesso)" % (s, FZ["LIBERO_S"]))
    FZ["salva_dati"]()
    tutto_ok = True
    try:
        for n in nomi:
            att = attesa if attesa is not None else (25 if n == "muta" else 3)
            misure, righe, nulli_tot, peggiore = [], [], 0, 0
            for _ in range(giri):
                ms, nulli, pg, righe = un_giro(exe, tutti[n], att)
                misure.append(ms)
                nulli_tot += nulli
                peggiore = max(peggiore, pg)
                time.sleep(1)
            med, mx = statistics.median(misure), max(misure)
            ok = mx < SOGLIA_MS and nulli_tot == 0
            if n == "file-rete":   # la domanda è partita dalla lettura e ha detto «file» (codice 1 nella riga)
                ok = ok and any("è un file?" in r and "0x0001" in r for r in righe)
            tutto_ok &= ok
            print("%-10s finestra: mediana %7.0f ms, massimo %7.0f ms (%d giri); senza risposta %d, peggiore %.0f ms  %s"
                  % (n, med, mx, giri, nulli_tot, peggiore, "OK" if ok else "NO"))
            for r in righe:
                print("    " + r)
    finally:
        FZ["rimetti_dati"]()
    sys.exit(0 if tutto_ok else 1)


if __name__ == "__main__":
    main()
