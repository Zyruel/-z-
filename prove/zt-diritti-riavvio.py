# [z]t — «Riavvia come amministratore» (prompt 233): la metà senza diritti di zt-diritti-prova.py, che aspetta
# il z-t-dev riaperto. Apre z-t-dev sui Servizi con il filtro, clicca lo scudo (la richiesta di Windows: «No»),
# poi la voce del menu di una riga (la richiesta: «Sì»), e manda un file trascinato al z-t-dev riaperto.
# Le due richieste le risponde Zyruel. Uso (da Bash, nella cartella del progetto), quando build\diritti-prova.txt
# dice PRONTO_RIAVVIO:  python -I -X utf8 prove/zt-diritti-riavvio.py
import ctypes, os, runpy, struct, sys, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
D = runpy.run_path(os.path.join(QUI, "zt-diritti-prova.py"), run_name="lib")
B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")
F, C = B["F"], B["C"]
U = ctypes.windll.user32
sys.stdout.reconfigure(encoding="utf-8")


def aspetta_avviso(w, pezzo, secondi=150):
    fine = time.monotonic() + secondi
    while time.monotonic() < fine:
        a = D["testo_da"](w, 28)
        if pezzo in a:
            return a
        time.sleep(0.3)
    return ""


def main():
    g = D["testo_da"].__globals__
    g["B"], g["C"], g["F"] = B, C, F
    if any(c == "z-t-dev" for _, _, c in F["finestre"]()):
        sys.exit("z-t-dev è già aperto: non si tocca")
    D["impostazioni"](C["IMPOSTAZIONI"].replace("dettaglio=0", "dettaglio=1"))
    w = B["Finestra"](["--scala=1"])
    try:
        D["parte"](w, 2)
        D["filtra"](w, "z-t-prova-a")
        assert D["cella"](w, 4).startswith("z-t-prova-a"), "non ci sono i servizi finti: lo script con i diritti aspetta?"
        p = w.chiedi(36)
        assert p, "lo scudo non si vede"
        w.clic(p & 0xFFFF, p >> 16)
        print("richiesta di Windows aperta (scudo): premi NO", flush=True)
        a = aspetta_avviso(w, "Diritti non concessi")
        print("%s  rifiutando, un avviso lo dice e [z]t resta com'è  [%s]" % ("ok " if a and w.p.poll() is None else "NO ", a))
        time.sleep(2)
        w.tasto(D["APPS"])
        time.sleep(0.5)
        for _ in range(12):
            if w.chiedi(2) == 10 + 1:  # CMD_ELEVATE
                break
            w.tasto(D["DOWN"])
        assert w.chiedi(2) == 11, "nel menu della riga non c'è «Riavvia come amministratore»"
        w.tasto(D["ENTER"])
        print("richiesta di Windows aperta (menu della riga): premi SÌ", flush=True)
        fine = time.monotonic() + 150
        while w.p.poll() is None and time.monotonic() < fine:
            time.sleep(0.5)
        print("%s  accettando, il z-t-dev senza diritti si chiude" % ("ok " if w.p.poll() is not None else "NO "))
        if w.p.poll() is None:
            return
        nuovo = None
        for _ in range(60):
            time.sleep(0.5)
            nuovo = next((h for h, _, c in F["finestre"](("z-t-dev",))), None)
            if nuovo:
                break
        assert nuovo, "il z-t-dev nuovo non compare"
        time.sleep(6)
        # un file trascinato da un programma senza diritti: WM_DROPFILES con un HDROP fatto qui
        K = ctypes.windll.kernel32
        K.GlobalAlloc.restype, K.GlobalAlloc.argtypes = W.HGLOBAL, [W.UINT, ctypes.c_size_t]
        K.GlobalLock.restype, K.GlobalLock.argtypes = ctypes.c_void_p, [W.HGLOBAL]
        dati = struct.pack("<IiiII", 20, 0, 0, 0, 1) + (B["PROVA"] + "\0\0").encode("utf-16-le")
        h = K.GlobalAlloc(0x42, len(dati))
        ctypes.memmove(K.GlobalLock(h), dati, len(dati))
        K.GlobalUnlock(ctypes.c_void_p(h))
        U.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
        print("%s  il file trascinato mandato al z-t-dev coi diritti" % ("ok " if U.PostMessageW(nuovo, 0x233, h, 0) else "NO "))
    finally:
        if w.p.poll() is None:
            w.chiudi()


if __name__ == "__main__":
    main()
