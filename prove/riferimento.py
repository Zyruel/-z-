# [z] — foto di riferimento: una foto della finestra di prova confrontata, pixel per pixel, con una
# salvata prima. Un cambio di aspetto (a 100%, 175% o 200%) si vede in un numero, non a occhio.
# Solo libreria standard (Pillow con `python -I` non si carica: /prova, sezione 4.1). La cattura è quella
# di finestra-prova.py (messaggi e PrintWindow: niente mouse né tastiera veri, niente permesso dello schermo).
#
# Uso (da Bash, nella cartella del progetto):
#   python -I -X utf8 prove/riferimento.py salva <pid> <nome> [--ritaglio x y w h] [--scala n] [--attesa ms] [--hwnd 0x…]
#       fa la foto dell'area interna (o del suo ritaglio: x y w h della cattura, come `foto --ritaglio`) e la mette
#       in prove/riferimento/<scala>/<nome>.png, con il ritaglio scritto dentro il file
#   python -I -X utf8 prove/riferimento.py confronta <pid> <nome> [--ritaglio x y w h] [--scala n] [--attesa ms] [--hwnd 0x…]
#       fa la foto, la confronta con quella salvata (stesso ritaglio, se non lo si dà) e dice quanti pixel
#       sono diversi e il rettangolo che li contiene; scrive build\riferimento-<scala>-<nome>.png con le
#       differenze in rosso sul fondo attenuato. Esce con 0 se sono 0 pixel, 1 se ce ne sono, 2 se la misura è
#       diversa o manca il riferimento, 3 per un errore (PID senza finestra, mouse sulla finestra, uso sbagliato)
# <scala> è il nome della cartella: la scala dell'interfaccia in percento (100, 175, 200). Si ricava dal DPI
# della finestra; con prove\dev.bat --scala=1.75 il DPI resta quello del PC, quindi la scala si dà con --scala 1.75
# (senza, la foto va nella serie sbagliata: 100 se il PC è a 96 DPI).
# Soglia: 0 pixel diversi (deciso da Zyruel il 18/12/2026, prompt 136). Cosa fa cambiare una foto senza che il
# codice sia cambiato (i ritagli si scelgono fuori da qui):
#   - il mouse vero sulla finestra (hover, tooltip): si rifiuta; la finestra si sposta con prove\sposta.ps1, a una
#     misura sempre uguale (1800 x 1200, per esempio), perché larghezza e altezza spostano i riquadri;
#   - il cursore del testo che lampeggia in una casella con la tastiera (non si fotografa);
#   - i dati di z-f-dev in %APPDATA%\z-f-dev: preferiti e unità della barra laterale (nomi, spazio libero),
#     colonne, larghezze, ordinamento, tema «Come Windows» (cioè il tema del PC), carattere;
#   - la cartella di prova: la sola uguale a se stessa è quella di `cartella.sh --fissa` (creazione e modifica;
#     la data di accesso la cambia chi legge i file, quindi una colonna Accesso non è un buon ritaglio);
#   - la scheda video (con prove\warp.bat è un'altra serie) e la versione di Windows.
import os, re, runpy, struct, sys, types, zlib

QUI = os.path.dirname(os.path.abspath(__file__))
PROGETTO = os.path.dirname(QUI)
RIF = os.path.join(QUI, "riferimento")
# finestra-prova.py come libreria, come fanno gli altri script di prove/ (runpy: il trattino nel nome non permette l'import)
FP = types.SimpleNamespace(**runpy.run_path(os.path.join(QUI, "finestra-prova.py"), run_name="finestra_prova"))


def uso():
    r = []
    for riga in open(__file__, encoding="utf-8"):
        if not riga.startswith("#"):
            break
        r.append(riga[2:].rstrip())
    return "\n".join(r)


def png_scrivi(percorso, w, hh, righe, testo=None):
    """PNG RGB a 8 bit senza filtri (quello che sa rileggere png_leggi); `testo` è un pezzo tEXt facoltativo
    (parola chiave «ritaglio», un NUL, i valori)."""
    dati = b"\x89PNG\r\n\x1a\n" + FP.pezzo(b"IHDR", struct.pack(">IIBBBBB", w, hh, 8, 2, 0, 0, 0))
    if testo:
        dati += FP.pezzo(b"tEXt", b"ritaglio\0" + testo.encode("latin-1"))
    dati += FP.pezzo(b"IDAT", zlib.compress(b"".join(b"\0" + r for r in righe), 9)) + FP.pezzo(b"IEND", b"")
    os.makedirs(os.path.dirname(percorso), exist_ok=True)
    with open(percorso, "wb") as f:
        f.write(dati)


def png_leggi(percorso):
    """(larghezza, altezza, righe RGB, ritaglio salvato o None) di un PNG scritto da png_scrivi; altro non lo legge."""
    d = open(percorso, "rb").read()
    if d[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit("%s non è un PNG" % percorso)
    i, idat, rit, w, hh = 8, b"", None, 0, 0
    while i < len(d):
        n, t = struct.unpack(">I4s", d[i:i + 8])
        c = d[i + 8:i + 8 + n]
        if t == b"IHDR":
            w, hh, prof, tipo, _, _, inter = struct.unpack(">IIBBBBB", c)
            if (prof, tipo, inter) != (8, 2, 0):
                sys.exit("%s: non è un PNG RGB a 8 bit senza interlaccio come li scrive questo script" % percorso)
        elif t == b"IDAT":
            idat += c
        elif t == b"tEXt" and c.startswith(b"ritaglio\0"):
            rit = tuple(int(v) for v in c[9:].decode("latin-1").split(","))
        i += 12 + n
    piatto = zlib.decompress(idat)
    righe = []
    for y in range(hh):
        r = piatto[y * (w * 3 + 1):(y + 1) * (w * 3 + 1)]
        if r[0] != 0:
            sys.exit("%s: righe filtrate, non è un file di questo script" % percorso)
        righe.append(r[1:])
    return w, hh, righe, rit


def mouse_sulla_finestra(h):
    """Il mouse vero sopra la finestra dà hover e tooltip nella foto: non si tocca il mouse di Zyruel, si sposta
    la finestra (prove\\sposta.ps1)."""
    p, r = FP.W.POINT(), FP.W.RECT()
    FP.U.GetCursorPos(FP.ctypes.byref(p))
    FP.U.GetWindowRect(h, FP.ctypes.byref(r))
    return r.left <= p.x < r.right and r.top <= p.y < r.bottom


def cattura_rgb(h, rit, attesa):
    """La foto dell'area interna, o del ritaglio rit, come righe RGB; il ritaglio effettivo (tenuto dentro la cattura)."""
    if mouse_sulla_finestra(h):
        sys.exit("il mouse è sopra la finestra: l'hover e il tooltip finirebbero nella foto. Si sposta la finestra, "
                 "non il mouse: powershell -NoProfile -File prove/sposta.ps1 <pid> <x> <y> <larghezza> <altezza>")
    raw, w, hh = FP.cattura(h, False, attesa)
    x, y, rw, rh = rit if rit else (0, 0, w, hh)
    x, y = max(0, min(x, w - 1)), max(0, min(y, hh - 1))
    rw, rh = max(1, min(rw, w - x)), max(1, min(rh, hh - y))
    return rw, rh, [r[x * 3:(x + rw) * 3] for r in FP.rgb_righe(raw, w, hh)[y:y + rh]], (x, y, rw, rh)


def attenua(riga):
    """Un pixel uguale nella foto delle differenze: attenuato, per vedere dove sono quelli diversi."""
    return bytes(c // 3 + 170 for c in riga)


def main():
    a = sys.argv[1:]

    def opzione(nome, n=1):
        if nome not in a:
            return None
        i = a.index(nome)
        v = a[i + 1:i + 1 + n]
        if len(v) != n:
            sys.exit(uso())
        del a[i:i + 1 + n]
        return v
    hwnd = opzione("--hwnd")
    rit = opzione("--ritaglio", 4)
    scala = opzione("--scala")
    attesa = opzione("--attesa")
    if len(a) != 3 or a[0] not in ("salva", "confronta"):
        sys.exit(uso())
    cmd, nome = a[0], a[2]
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]*", nome):
        sys.exit("nome non valido: \"%s\" (lettere minuscole, cifre e trattini)" % nome)
    try:
        pid = int(a[1])
        rit = tuple(int(v) for v in rit) if rit else None
        attesa = int(attesa[0]) if attesa else 600
        h_arg = int(hwnd[0], 0) if hwnd else None
        s = float(scala[0].replace(",", ".")) if scala else None
    except ValueError:
        sys.exit(uso())
    h = FP.finestra(pid, h_arg)
    if s is None:
        s = FP.U.GetDpiForWindow(h) / 96.0
    cartella = os.path.join(RIF, str(int(round(s * 100))))
    file = os.path.join(cartella, nome + ".png")
    relativo = os.path.relpath(file, PROGETTO)

    if cmd == "salva":
        w, hh, righe, eff = cattura_rgb(h, rit, attesa)
        png_scrivi(file, w, hh, righe, "%d,%d,%d,%d" % eff)
        print("salvata %s (%d x %d, ritaglio %d,%d,%d,%d, %d byte)" % (relativo, w, hh, *eff, os.path.getsize(file)))
        return 0

    if not os.path.exists(file):
        print("manca il riferimento %s: `salva` prima" % relativo)
        return 2
    rw, rh, vecchie, salvato = png_leggi(file)
    w, hh, nuove, eff = cattura_rgb(h, rit or salvato, attesa)
    if (w, hh) != (rw, rh):
        print("misura diversa: riferimento %d x %d, foto %d x %d (il ritaglio %s)" % (rw, rh, w, hh, eff))
        return 2
    if nuove == vecchie:
        print("uguale: 0 pixel diversi su %d (%s, ritaglio %d,%d,%d,%d)" % (w * hh, relativo, *eff))
        return 0
    diverse, x0, y0, x1, y1 = 0, w, hh, -1, -1
    diff = []
    for y in range(hh):
        n, v = nuove[y], vecchie[y]
        if n == v:
            diff.append(attenua(n))
            continue
        riga = bytearray(w * 3)
        for x in range(w):
            p = x * 3
            if n[p:p + 3] == v[p:p + 3]:
                riga[p:p + 3] = attenua(n[p:p + 3])
            else:
                riga[p:p + 3] = b"\xff\x00\x00"
                diverse += 1
                x0, x1, y0, y1 = min(x0, x), max(x1, x), min(y0, y), max(y1, y)
        diff.append(bytes(riga))
    fuori = os.path.join(PROGETTO, "build", "riferimento-%s-%s.png" % (os.path.basename(cartella), nome))
    png_scrivi(fuori, w, hh, diff)
    print("DIVERSA: %d pixel diversi su %d (%.2f%%), dentro il rettangolo x %d y %d, %d x %d (nel ritaglio)"
          % (diverse, w * hh, 100.0 * diverse / (w * hh), x0, y0, x1 - x0 + 1, y1 - y0 + 1))
    print("differenze in rosso:", os.path.relpath(fuori, PROGETTO))
    return 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except SystemExit as e:
        if isinstance(e.code, str):  # un errore (sys.exit("testo")): 3, così 1 vuol dire solo «aspetto cambiato»
            print(e.code, file=sys.stderr)
            sys.exit(3)
        raise
