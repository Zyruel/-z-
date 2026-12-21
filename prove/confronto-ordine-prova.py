# [z]f — prova a messaggi della finestra del confronto: l'ordine delle righe è uno solo per i due riquadri (prompt 163).
# Nessun tasto e nessun mouse veri, la finestra resta dietro alle altre (come confronto-messaggi-prova.py).
# Uso:  python -I -X utf8 prove\confronto-ordine-prova.py [--exe <file.exe>]
# Come: due cartelle finte (a e b: stessi nomi con dimensione e data diverse, qualche file da un lato solo), Alt+C e il
# percorso di b in «Vai a» aprono la finestra del confronto. Poi, per ogni ordine (Dimensione, Data modifica):
#   - il clic sull'intestazione ordina; due foto, col riquadro sinistro attivo e col destro attivo, hanno le righe
#     sotto la prima (quella col cursore) identiche pixel per pixel: cambiare il riquadro attivo non sposta niente;
#   - il filtro per testo scritto nel riquadro attivo vale anche per l'altro, che non lascia righe vuote;
#   - le foto restano in ZF_PNG-ordine-*.png (o %TEMP%\ordine-*.png) per guardare l'ordine (il più recente o il più
#     grande dei due lati) a occhio: è nei commenti di dati(), con i valori.
# L'ordine giusto si legge dalle foto: la prova automatica dice solo che non cambia con il riquadro attivo.
import os, runpy, struct, sys, time, zlib
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
M = runpy.run_path(os.path.join(ROOT, "prove", "confronto-messaggi-prova.py"), run_name="messaggi")
Z, ProvaMsg, fp = M["Z"], M["ProvaMsg"], M["fp"]
Ferma, TEMP = Z["Ferma"], Z["TEMP"]
PNG = os.environ.get("ZF_PNG", os.path.join(TEMP, "ordine"))
Y0 = 124   # sotto la prima riga (il cursore: il suo segno cambia con il riquadro attivo)
Y1 = 640


def dati():
    """base\\a e base\\b. Per ogni nome (dimensione, giorni dalla data base) in a e in b; ordine atteso:
         Dimensione decrescente (la più grande dei due lati): eee 70000, bbb 900, ccc 500, ggg 300, aaa 100, ddd 5, fff 1
         Data modifica decrescente (la più recente):           fff +20, ccc +9, eee +7, bbb +5, ddd +3, ggg +2, aaa 0"""
    base = os.path.join(TEMP, "confronto-ordine-dati")
    t = time.time() - 86400 * 40
    righe = {"aaa.txt": ((100, 0), (100, 0)), "bbb.txt": ((10, 5), (900, 1)), "ccc.txt": ((500, 1), (20, 9)),
             "ddd.txt": ((5, 3), None), "eee.txt": (None, (70000, 7)), "fff.txt": ((1, 20), None), "ggg.txt": ((300, 2), (300, 2))}
    for lato in ("a", "b"):
        d = os.path.join(base, lato)
        os.makedirs(os.path.join(d, "sotto"), exist_ok=True)
        for n in os.listdir(d):
            if os.path.isfile(os.path.join(d, n)): os.remove(os.path.join(d, n))
    for n, due in righe.items():
        for lato, v in zip(("a", "b"), due):
            if v is None: continue
            p = os.path.join(base, lato, n)
            with open(p, "wb") as f: f.write(b"x" * v[0])
            os.utime(p, (t + 86400 * v[1], t + 86400 * v[1]))
    return base


def leggi(p):
    """Un PNG a 8 bit (come lo scrive finestra-prova.py): larghezza, altezza, byte per pixel, righe"""
    d = open(p, "rb").read()
    i, idat = 8, b""
    while i < len(d):
        n, tipo = struct.unpack(">I4s", d[i:i + 8])
        c = d[i + 8:i + 8 + n]
        if tipo == b"IHDR": w, h, _, ct = struct.unpack(">IIBB", c[:10])
        if tipo == b"IDAT": idat += c
        i += 12 + n
    raw = zlib.decompress(idat)
    bpp = 4 if ct == 6 else 3
    stride, k, prev, out = w * bpp, 0, bytearray(w * bpp), []
    for _ in range(h):
        f = raw[k]
        line = bytearray(raw[k + 1:k + 1 + stride])
        k += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c2 = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + ((a + b) >> 1)) & 255
            elif f == 4:
                p_ = a + b - c2
                pa, pb, pc = abs(p_ - a), abs(p_ - b), abs(p_ - c2)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else (b if pb <= pc else c2))) & 255
        out.append(bytes(line))
        prev = line
    return out


def uguali(a, b, y0=Y0, y1=Y1):
    return all(a[y] == b[y] for y in range(y0, y1))


def vuota(a, y0=140, y1=Y1):
    """La lista non ha righe (sotto «Nessun risultato per il filtro»): ogni riga di pixel è come la prima (sfondo, e il filo tra i due riquadri)"""
    return all(a[y] == a[y0] for y in range(y0, y1))


def prova_ordine(p):
    base = dati()
    w = p.avvia(os.path.join(base, "a"))
    pid = p.pid
    time.sleep(0.5)
    prima = set(p.finestre())
    fp(pid, "tasto", "0x43", "alt")              # Alt+C: «Vai a» per scegliere con quale cartella confrontare
    time.sleep(1.0)
    fp(pid, "testo", os.path.join(base, "b"))
    time.sleep(1.0)
    fp(pid, "tasto", "0x0D")
    for _ in range(40):
        time.sleep(0.25)
        nuove = [h for h in p.finestre() if h not in prima]
        if nuove: break
    else:
        raise Ferma("la finestra del confronto non compare")
    time.sleep(1.5)
    H = ("--hwnd", hex(nuove[0]))
    fp(pid, "dietro", *H)
    time.sleep(0.5)
    ok = True

    def foto(nome):
        f = "%s-%s.png" % (PNG, nome)
        os.makedirs(os.path.dirname(f), exist_ok=True)
        fp(pid, "foto", f, *H)
        return f

    def clic(x, y):
        fp(pid, "clic", x, y, *H)
        time.sleep(0.8)

    def esito(nome, v):
        nonlocal ok
        print("%s  %s" % ("ok    " if v else "FALLITA", nome))
        ok = ok and v

    prec = None
    for nome, x in (("dimensione", 360), ("data", 212)):
        clic(100, 500)                             # il riquadro sinistro diventa attivo: il primo clic su un riquadro non attivo lo attiva e basta
        clic(x, 85)                                # l'intestazione del riquadro sinistro (attivo): ordina anche il destro
        a = leggi(foto(nome + "-sinistro"))
        if prec is not None:
            # senza questo la prova passava anche con l'ordine rimasto quello di prima (21/12/2026)
            esito("%s: l'ordine è cambiato rispetto al precedente" % nome, not uguali(a, prec))
        prec = a
        clic(800, 500)                             # il riquadro destro diventa attivo
        b = leggi(foto(nome + "-destro"))
        clic(100, 500)                             # e di nuovo il sinistro
        c = leggi(foto(nome + "-sinistro2"))
        esito("%s: attivo il destro, le righe non si spostano" % nome, uguali(a, b))
        esito("%s: attivo di nuovo il sinistro, le righe non si spostano" % nome, uguali(b, c))
    # il filtro per testo scritto nel riquadro attivo (il sinistro) vale per tutta la coppia: «zzz» non c'è da nessuna parte
    fp(pid, "testo", "zzz", *H)
    time.sleep(0.8)
    esito("filtro «zzz»: nessuna riga, in tutti e due i riquadri", vuota(leggi(foto("filtro"))))
    for _ in range(3): fp(pid, "tasto", "0x08", *H)
    time.sleep(0.8)
    d = leggi(foto("filtro-tolto"))
    esito("filtro tolto: le righe tornano", not vuota(d))
    return ok


def main():
    args = sys.argv[1:]
    exe = None
    if "--exe" in args:
        i = args.index("--exe")
        exe = os.path.abspath(args[i + 1])
    p = ProvaMsg(exe)
    if not os.path.exists(p.exe):
        sys.exit("non c'è %s" % p.exe)
    aperti = Z["processi"]("z-f-dev.exe")
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    Z["salva_dati"]()
    os.makedirs(Z["DATI"], exist_ok=True)
    ok = False
    try:
        ok = prova_ordine(p)
    except Ferma as e:
        print("fermata:", e)
    finally:
        p.chiudi_tutte()
        Z["rimetti_dati"]()
    reg = p.righe_registro()
    if reg:
        print("registro (%s), righe nuove:" % p.registro)
        for r in reg: print("  " + r)
    print("ESITO:", "tutto bene" if ok else "qualcosa non va")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
