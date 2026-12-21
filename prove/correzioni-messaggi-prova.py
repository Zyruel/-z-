# [z]f — prove del prompt 158 fatte SOLO con messaggi alla finestra (nessun tasto e nessun mouse veri, la finestra resta
# dietro alle altre): «Collega a…» con tre riquadri e il clic sulla fila delle schede, Esc su un file premuto dopo una
# ricarica della cartella. Si appoggia a confronto-messaggi-prova.py (ProvaMsg, fp, alt, foto) e a confronto-azioni-prova.py.
# Uso:  python -I -X utf8 prove\correzioni-messaggi-prova.py <prova> [--exe <file.exe>]
#   collega-vedi      tre riquadri (sinistro con due schede, destro alto con due, destro basso), Alt+L: la foto con l'avviso
#   collega-schede    «Collega a…» aspetta il riquadro da collegare; un clic sul titolo di una scheda di un riquadro non attivo:
#                     cosa succede (schede.txt alla chiusura: collegati=, la scheda attiva del riquadro)
#   collega-contenuto lo stesso con un clic sul contenuto del riquadro (voce): collega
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


def schede_txt():
    try:
        with open(os.path.join(DATI, "schede.txt"), encoding="utf-8") as f:
            return [r.rstrip("\r\n") for r in f if r.strip()]
    except OSError:
        return []


def apri3(p, base):
    tre_riquadri(base)
    w = p.avvia(None, principale=True)
    time.sleep(1.5)
    return w


def prova_collega_vedi(p, args):
    base = A["cartelle"]()
    apri3(p, base)
    foto(p, "collega-0")
    alt(p, "L")
    time.sleep(0.4)
    print(foto(p, "collega-1"))
    print(fp(p.pid, "misura"))
    return True


def chiudi_e_leggi(p):
    p.chiudi_tutte()                    # la sessione si scrive alla chiusura (riapri_schede=1)
    return schede_txt()


def esiti_collega(r, cosa):
    """schede.txt alla chiusura: il riquadro 2 è stato collegato al riquadro 1 e la sua scheda attiva è rimasta la prima (il
    clic è stato solo attivazione: non ha cambiato scheda, e quindi non ha sciolto il collegamento appena fatto)"""
    coll = [x for x in r if x.startswith("collegati=")]
    blocco, att = None, {}
    for x in r:
        if x.startswith("riquadro="): blocco = x
        elif x.startswith("attiva=") and blocco: att[blocco] = x
    ok = esito("%s: i due riquadri sono collegati" % cosa, len(coll) == 1 and coll[0].startswith("collegati=1|2|"), str(coll))
    ok &= esito("%s: la scheda attiva del riquadro 2 è la prima" % cosa, att.get("riquadro=2") == "attiva=0", str(att))
    return ok


def prova_collega_schede(p, args):
    """Con tre riquadri: Alt+L nel sinistro, poi un clic sul titolo della seconda scheda del riquadro destro in alto (non
    attivo). Dal 157 il primo clic su un riquadro non attivo è sola attivazione, anche sulla fila delle schede"""
    base = A["cartelle"]()
    apri3(p, base)
    alt(p, "L")
    time.sleep(0.4)
    x, y = (int(args[0]), int(args[1])) if len(args) >= 2 else (900, 14)
    fp(p.pid, "clic", x, y)
    time.sleep(0.2)
    foto(p, "collega-schede-dopo")
    time.sleep(0.8)
    r = chiudi_e_leggi(p)
    return esiti_collega(r, "clic sul titolo di una scheda del riquadro non attivo")


def prova_collega_contenuto(p, args):
    base = A["cartelle"]()
    apri3(p, base)
    alt(p, "L")
    time.sleep(0.4)
    x, y = (int(args[0]), int(args[1])) if len(args) >= 2 else (900, 200)
    fp(p.pid, "clic", x, y)
    time.sleep(0.2)
    foto(p, "collega-contenuto-dopo")
    time.sleep(0.8)
    r = chiudi_e_leggi(p)
    return esiti_collega(r, "clic sul contenuto del riquadro non attivo")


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


PROVE = {"collega-vedi": prova_collega_vedi, "collega-schede": prova_collega_schede, "collega-contenuto": prova_collega_contenuto, "esc-ricarica": prova_esc_ricarica}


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
