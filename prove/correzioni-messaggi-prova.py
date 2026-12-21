# [z]f — prove del prompt 158 fatte SOLO con messaggi alla finestra (nessun tasto e nessun mouse veri, la finestra resta
# dietro alle altre): Esc su un file premuto dopo una ricarica della cartella, in una finestra con tre riquadri. Si appoggia
# a confronto-messaggi-prova.py (ProvaMsg, fp, alt, foto) e a confronto-azioni-prova.py. Le prove di «Collega a…» (collega-vedi,
# collega-schede, collega-contenuto) sono tolte con la funzione (162).
# Uso:  python -I -X utf8 prove\correzioni-messaggi-prova.py <prova> [--exe <file.exe>]
#   esc-ricarica      un file premuto, la cartella si ricarica (un file nuovo), Esc: il cursore torna sulla voce
# --exe: un altro z-f-dev.exe (la build di prima, per il caso che fallisce): build\prima\z-f-dev.exe
import os, runpy, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
M = runpy.run_path(os.path.join(ROOT, "prove", "confronto-messaggi-prova.py"), run_name="messaggi")
Z, A = M["Z"], M["A"]
ProvaMsg, fp, alt, foto, uguali = M["ProvaMsg"], M["fp"], M["alt"], M["foto"], M["uguali"]
Ferma, esito = Z["Ferma"], Z["esito"]
DATI = Z["DATI"]


def tre_riquadri(base):
    """schede.txt: a sinistra «a» (due schede: a e b), a destra in alto «b» (due schede: b e a\\sotto), a destra in basso
    la base; il sinistro attivo, riapri_schede=1, niente anteprima"""
    a, b = os.path.join(base, "a"), os.path.join(base, "b")
    Z["imposta_dati"]("riapri_schede=1")
    Z["imposta_dati"]("anteprima=0")
    t = ("riquadri=A500 R S500 R R\r\nriquadro_attivo=1\r\n"
         "riquadro=1\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\nscheda=%s|\r\n"
         "riquadro=2\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\nscheda=%s|\r\n"
         "riquadro=3\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n" % (a, b, b, os.path.join(a, "sotto"), base))
    with open(os.path.join(DATI, "schede.txt"), "w", encoding="utf-8", newline="") as f:
        f.write(t)


def apri3(p, base):
    tre_riquadri(base)
    w = p.avvia(None, principale=True)
    time.sleep(1.5)
    return w


def fotor(p, nome, rit):
    """La foto di un ritaglio (x y larghezza altezza dell'area interna): le righe della lista, senza la barra in fondo"""
    f = M["PNG"] + "-" + nome + ".png"
    fp(p.pid, "foto", f, "--ritaglio", *rit)
    return f


def prova_esc_ricarica(p, args):
    """Un file già selezionato si preme (WM_LBUTTONDOWN, senza rilasciare) e la cartella si ricarica a tasto premuto: Esc rimette
    il cursore dov'era prima della pressione (dimensione.txt). Con «touch» la ricarica è un file toccato (stesse righe, stessi
    indici), con «nuovo» un file nuovo in cima all'ordine (zzz non sposta le righe sopra: si guarda il ritaglio delle prime
    sette); senza la correzione dragCursorRestore non ritrova la voce, perché Listing::id è cambiato"""
    modo = args[0] if args else "touch"
    base = A["cartelle"]()
    apri3(p, base)
    a = os.path.join(base, "a")
    RIT = (255, 98, 360, 180)           # le sette righe del riquadro sinistro, da cartella-a a uguale.txt
    fp(p.pid, "clic", 300, 189)         # data.txt: selezionato
    time.sleep(0.5)
    fp(p.pid, "clic", 300, 215, "ctrl")   # dimensione.txt: selezionato anche lui, il cursore è lì
    time.sleep(0.5)
    fp(p.pid, "muovi", 300, 189)        # il mouse dove si preme: stesso hover prima e dopo
    time.sleep(0.8)
    prima = fotor(p, "esc-prima", RIT)
    fp(p.pid, "msg", "0x201", "1", hex(189 << 16 | 300))   # WM_LBUTTONDOWN su data.txt (già selezionato: il cursore va lì)
    time.sleep(0.6)
    spostato = fotor(p, "esc-premuto", RIT)
    ok = esito("premuto: il cursore è su data.txt (la finestra è cambiata)", not uguali(prima, spostato))
    if modo == "nuovo":
        with open(os.path.join(a, "zzz-nuovo.txt"), "wb") as f:
            f.write(b"x")
    elif modo == "fermo":               # il riferimento: nessuna ricarica, Esc rimette il cursore (era già così)
        pass
    else:
        f = os.path.join(a, "solo-in-a.txt")
        t = os.stat(f).st_mtime + 120   # due minuti dopo: la colonna Data mostra giorno e mese, la foto resta uguale
        os.utime(f, (t, t))
    time.sleep(2.5)                     # l'osservatore rilegge la cartella: un Listing nuovo
    fp(p.pid, "tasto", "0x1B")          # Esc: annulla il gesto
    time.sleep(0.6)
    fp(p.pid, "msg", "0x202", "0", hex(189 << 16 | 300))   # WM_LBUTTONUP: niente clic rimandato
    time.sleep(0.8)
    dopo = fotor(p, "esc-dopo", RIT)
    ok &= esito("Esc dopo la ricarica (%s): il cursore è tornato su dimensione.txt (stessa foto di prima della pressione)" % modo, uguali(prima, dopo), prima + " " + dopo)
    return ok


PROVE = {"esc-ricarica": prova_esc_ricarica}


def main():
    args = sys.argv[1:]
    exe = None
    if "--exe" in args:
        i = args.index("--exe")
        exe = os.path.abspath(args[i + 1])
        del args[i:i + 2]
    if not args or args[0] not in PROVE:
        sys.exit("uso: correzioni-messaggi-prova.py %s [x y] [--exe file.exe]" % "|".join(PROVE))
    p = ProvaMsg(exe)
    if not os.path.exists(p.exe):
        sys.exit("non c'è %s" % p.exe)
    aperti = Z["processi"]("z-f-dev.exe")
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    Z["salva_dati"]()
    os.makedirs(DATI, exist_ok=True)
    ok = False
    try:
        ok = PROVE[args[0]](p, args[1:])
    except Ferma as e:
        print("fermata:", e)
        import traceback
        traceback.print_exc()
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
