# [z]f — il clic rimandato su una voce già selezionata (app/z-f/drag.cpp DD.deferEntry, input.cpp WM_LBUTTONDOWN)
# quando la cartella viene riletta a tasto premuto: il rilascio porta il cursore sulla voce premuta, non su
# quella che ora ha il suo indice di vista (prompt 155, voce 1). Parte solo se non ci sono altri z-f-dev.exe. Messaggi alla finestra di prova (PostMessage):
# niente mouse né tastiera veri, Zyruel può usare il PC.
# Uso (da Bash, nella cartella del progetto, con build\z-f-dev.exe già compilato):
#   python -I -X utf8 prove/clic-rimandato-prova.py
# Casi: premuto su m3.txt (già selezionata), da fuori arriva a-nuova.txt (ordinata prima) e m3.txt viene
# cancellata o no; poi si rilascia. Esce con 1 se un caso fallisce. La finestra si chiude per PID e la cartella
# si toglie. Le foto dei casi vanno in build\clic-rimandato-N.png.
import ctypes, os, runpy, shutil, subprocess, sys, time
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
progetto = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
fp = runpy.run_path(os.path.join(progetto, "prove", "finestra-prova.py"), run_name="libreria")
U = fp["U"]
Z = runpy.run_path(os.path.join(progetto, "prove", "finestre-prova.py"))  # solo i dati di z-f-dev e l'elenco dei processi
exe =os.path.join(progetto, "build", "z-f-dev.exe")
radice = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "clic-rimandato")
WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP = 0x200, 0x201, 0x202
esiti = []
RIGA, PRIMA = 26, 111  # il passo e il centro della prima riga di Dettagli a 96 DPI, finestra a una scheda con la barra laterale


def esito(nome, ok, dettaglio=""):
    esiti.append(ok)
    print(("ok      " if ok else "ERRORE  ") + nome + (" — " + dettaglio if dettaglio else ""))


def prepara():
    assert os.path.basename(radice) == "clic-rimandato"  # si svuota solo questa
    shutil.rmtree(radice, ignore_errors=True)
    os.makedirs(radice)
    for i in range(1, 7):
        with open(os.path.join(radice, "m%d.txt" % i), "w") as f:
            f.write("prova %d\n" % i)


def avvia():
    si = subprocess.STARTUPINFO()
    si.dwFlags = 1  # STARTF_USESHOWWINDOW
    si.wShowWindow = 7  # SW_SHOWMINNOACTIVE: non prende la tastiera di chi sta scrivendo
    p = subprocess.Popen([exe, "--new-window", radice], startupinfo=si, env=dict(os.environ, ZF_DIETRO="1"), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    h = None
    for _ in range(100):
        time.sleep(0.1)
        t = [x for x in fp["finestre"]() if x[1] == p.pid]
        if t:
            h = t[0][0]
            break
    if not h:
        p.kill()
        sys.exit("la finestra di prova non è comparsa")
    time.sleep(0.5)
    if U.IsIconic(h):
        U.ShowWindow(h, 4)  # SW_SHOWNOACTIVATE
    U.SetWindowPos(h, W.HWND(1), 0, 0, 0, 0, 0x0001 | 0x0002 | 0x0010)  # in fondo, senza attivarla
    time.sleep(1.0)
    return p, h


def msg(h, m, wp, x, y):
    U.PostMessageW(h, m, wp, fp["lp"](x, y))


def pixel(raw, w, x, y):
    i = (y * w + x) * 4
    return raw[i + 2], raw[i + 1], raw[i]


def evidenziate(h):
    """Gli indici (0 = prima voce) delle righe col fondo della selezione: un pixel in mezzo alla riga, a destra
    dei nomi, confrontato col fondo della lista vuota in basso."""
    raw, w, hh = fp["cattura"](h, False, 500)
    x, vuoto = int(w * 0.5), pixel(raw, w, int(w * 0.5), int(hh * 0.8))
    k = RIGA * dpi_di(h) / 96.0
    primo = PRIMA * dpi_di(h) / 96.0
    return [i for i in range(8) if pixel(raw, w, x, int(primo + i * k)) != vuoto]


def dpi_di(h):
    return U.GetDpiForWindow(h)


def caso(h, nome, riga, atteso, dopo_pressione):
    """Seleziona la voce della riga (0 = prima), ci preme sopra (selezionata: il clic vale al rilascio), fa
    dopo_pressione(), rilascia."""
    k, primo = dpi_di(h) / 96.0, PRIMA * dpi_di(h) / 96.0
    xn = int(305 * k)
    y3 = int(primo + riga * RIGA * k)
    msg(h, WM_MOUSEMOVE, 0, xn, y3)
    msg(h, WM_LBUTTONDOWN, 1, xn, y3)  # il primo clic la seleziona
    msg(h, WM_LBUTTONUP, 0, xn, y3)
    time.sleep(0.5)
    msg(h, WM_LBUTTONDOWN, 1, xn, y3)  # il secondo, su una voce selezionata, resta rimandato
    time.sleep(0.3)
    dopo_pressione()
    time.sleep(1.5)  # l'osservatore raggruppa le notifiche (WATCH_BATCH) e la rilettura arriva
    msg(h, WM_LBUTTONUP, 0, xn, y3)
    time.sleep(0.3)
    ev = evidenziate(h)
    esito(nome, ev == atteso, "righe evidenziate %s, attese %s" % (ev, atteso))
    return ev


def main():
    altri = Z["processi"]("z-f-dev.exe")
    if altri:  # una finestra di prova di Zyruel o di un'altra sessione: non si tocca e non la si disturba
        sys.exit("ci sono già z-f-dev.exe (PID %s): la prova parte solo senza altre finestre di prova" % altri)
    Z["salva_dati"]()  # --new-window scrive le schede in %APPDATA%\z-f-dev: si rimettono a fine prova
    prepara()
    p, h = avvia()
    try:
        ox, oy, cw, ch = fp["origine"](h)
        print("area interna %d x %d, dpi %d" % (cw, ch, dpi_di(h)))
        nuova = os.path.join(radice, "a-nuova.txt")
        # a-nuova.txt si ordina prima di m1: m3 passa dall'indice 2 al 3
        caso(h, "una voce ordinata prima arriva a tasto premuto: il cursore resta su m3",
             2, [3], lambda: open(nuova, "w").write("nuova\n"))
        fp["foto"](h, os.path.join(progetto, "build", "clic-rimandato-1.png"), False, 100)
        # m3 sparisce: niente da spostare, la selezione sta dove la lascia la ricarica (una riga sola, nessun errore)
        ev = caso(h, "la voce premuta sparisce: una riga evidenziata e la finestra risponde",
                  3, [3], lambda: os.remove(os.path.join(radice, "m3.txt")))
        fp["foto"](h, os.path.join(progetto, "build", "clic-rimandato-2.png"), False, 100)
        esito("la finestra risponde", bool(fp["finestre"]()) and U.IsHungAppWindow(h) == 0)
    finally:
        p.kill()  # il processo l'abbiamo avviato noi: si chiude per il suo PID
        p.wait()
        shutil.rmtree(radice, ignore_errors=True)
        Z["rimetti_dati"]()
    return 0 if all(esiti) else 1


sys.exit(main())
