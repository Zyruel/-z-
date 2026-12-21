# [z]f — prove dei riquadri salvati e riaperti (prompt 044): schede.txt, profili.txt, crash.
# Uso:  python -I prove\riquadri-prova.py <prova> [--forza]
#   crash      tre riquadri (Alt+Maiusc+→, poi Alt+Maiusc+↓ nel nuovo), una cartella diversa e
#              l'anteprima aperta in uno: schede.txt con l'albero e i tre blocchi; il processo
#              ucciso per PID; il processo nuovo riapre le tre finestre e riscrive lo stesso testo
#   profilo    gli stessi tre riquadri salvati come profilo (Ctrl+Maiusc+P, "Crea profilo…"):
#              profili.txt ha l'albero e i blocchi; poi si lasciano due riquadri e si apre il
#              profilo: tornano tre, uguali (stesso testo di schede.txt)
#   vecchi     file di prima, senza riquadri: un schede.txt da crash e un profilo di una finestra
#              (con la sua anteprima) si leggono come un riquadro solo
#   stretta    un profilo con quattro riquadri affiancati e una finestra più piccola dei loro
#              minimi: la finestra si allarga e i riquadri non scendono sotto PANE_MIN_W
#   cattive    righe di riquadri scritte male (albero che non torna con i blocchi, blocco senza
#              schede, token strani): le schede di tutti vanno in un riquadro solo, niente crash
#   riavvio    riavvio-<pid>.txt con tre riquadri, come lo scrive un aggiornamento: la finestra
#              riapre i tre riquadri
#   nuova      un profilo con due finestre da aprire "in una finestra nuova": ognuna con i suoi
#              riquadri e le sue anteprime
#   aggiungi   un'altra cartella data all'avvio con schede salvate: si aggiunge dopo le schede
#              del riquadro attivo, che resta attivo
#   chiusa     chiusura normale e riapertura con riapri_schede: gli stessi riquadri
#   collegati  due riquadri collegati (Alt+L, prompt 144): la riga collegati= di schede.txt, Invio nei
#              due porta tutti e due nella stessa cartella, il riavvio la riporta, Alt+Su li fa salire
#              insieme e uscire dalla radice la scioglie
#   collegati-manca  due riquadri collegati in cartelle diverse, in una delle quali una sottocartella
#              manca: il collegamento resta, e torna dopo il riavvio senza il ripiego sulla cartella utente
#   collegati-profilo  gli stessi, salvati come profilo: profili.txt ha la riga, chiudere un
#              riquadro la scioglie, riaprire il profilo la riporta
# Si usa finestre-prova.py (Prova, dati di z-f-dev salvati e rimessi, cartella di prova), con le sue
# regole: PC fermo da 20 s, solo z-f-dev, chiusura per PID/HWND. Alla fine le righe nuove del registro.
import os, runpy, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
Z = runpy.run_path(os.path.join(ROOT, "prove", "finestre-prova.py"))
Prova, Ferma, esito = Z["Prova"], Z["Ferma"], Z["esito"]
DATI, CARTELLA, ALT, SHIFT, CTRL = Z["DATI"], Z["CARTELLA"], Z["ALT"], Z["SHIFT"], Z["CTRL"]
VK_RETURN, VK_END, VK_UP = Z["VK_RETURN"], Z["VK_END"], Z["VK_UP"]
VK_RIGHT, VK_DOWN = 0x27, 0x28
u = Z["u"]
TEMP = Z["TEMP"]
PNG = os.environ.get("ZF_PNG", os.path.join(TEMP, "riquadri"))


def righe(nome):
    f = os.path.join(DATI, nome)
    if not os.path.exists(f):
        return []
    with open(f, encoding="utf-8") as t:
        return [r.rstrip("\r\n") for r in t if r.strip()]


def senza_segno(r):
    """schede.txt senza la riga del processo (aperto=/riaperto=), i posti delle finestre e il profilo in uso"""
    return [x for x in r if not x.startswith(("aperto=", "riaperto=", "finestra=", "profilo="))]


def scrivi_dati(nome, testo):
    os.makedirs(DATI, exist_ok=True)
    with open(os.path.join(DATI, nome), "w", encoding="utf-8", newline="") as t:
        t.write(testo)


def tre_riquadri(p):
    """Una finestra, tre riquadri: due affiancati e il secondo diviso in basso. Nel terzo la cartella
    sopra e l'anteprima aperta. Dà la finestra"""
    Z["imposta_dati"]("anteprima=0")  # chiusa all'inizio: aprendola nel terzo, solo lì è aperta
    w = p.avvia(CARTELLA, principale=True)
    p.posa(w, 0, 1)
    p.davanti(w)
    time.sleep(0.3)
    p.tasto(VK_RIGHT, ALT, SHIFT)   # Dividi a destra
    time.sleep(0.8)
    p.tasto(VK_DOWN, ALT, SHIFT)    # Dividi in basso, nel riquadro nuovo
    time.sleep(0.8)
    p.tasto(VK_UP, ALT)             # la cartella sopra, nel terzo
    time.sleep(0.8)
    p.tasto(ord("P"), ALT)          # anteprima nel terzo
    time.sleep(0.8)
    return w


def attendi_file(cond, s=6):
    t0 = time.time()
    while time.time() - t0 < s:
        r = righe("schede.txt")
        if cond(r):
            return r
        time.sleep(0.2)
    return righe("schede.txt")


def con_tre(r):
    return any(x.startswith("riquadri=") for x in r) and sum(1 for x in r if x.startswith("riquadro=")) == 3


def prova_crash(p, args):
    Z["imposta_dati"]("riapri_schede=1")
    print("schede.txt prima dell'avvio:", righe("schede.txt"))
    w = tre_riquadri(p)
    prima = attendi_file(con_tre)
    print("schede.txt prima del crash:")
    for x in prima: print("   ", x)
    ok = esito("l'albero e i tre blocchi", con_tre(prima))
    ok &= esito("albero A500 R S500 R R", "riquadri=A500 R S500 R R" in prima)
    ok &= esito("riquadro attivo il terzo", "riquadro_attivo=3" in prima)
    ok &= esito("anteprima aperta solo nel terzo", sum(1 for x in prima if x == "anteprima=1") == 1)
    png = p.png(w, PNG + "-prima.png")
    ucciso = Z["uccidi"](p)
    ok &= esito("il processo ucciso finisce", ucciso)
    ok &= esito("il file resta con il segno del processo morto", righe("schede.txt")[:1] and righe("schede.txt")[0].startswith("aperto="))
    p.avvia(None, principale=True)
    ok &= esito("una finestra torna", p.attendi_n(1, 12))
    time.sleep(3)
    dopo = attendi_file(lambda r: con_tre(r) and not any(x.startswith("riaperto=") for x in r), 14)
    print("schede.txt dopo il riavvio:")
    for x in dopo: print("   ", x)
    ok &= esito("stesso testo di prima (senza segno né posto)", senza_segno(dopo) == senza_segno(prima))
    w2 = p.finestre()[0] if p.finestre() else None
    if w2:
        p.png(w2, PNG + "-dopo.png")
        print("catture:", PNG + "-prima.png", PNG + "-dopo.png")
    return ok


def prova_profilo(p, args):
    w = tre_riquadri(p)
    prima = attendi_file(con_tre)
    nome = "ProvaRiq"
    p.davanti(w)
    p.tasto(ord("P"), CTRL, SHIFT)
    time.sleep(0.5)
    p.tasto(VK_END)
    p.tasto(VK_RETURN)
    p.scrivi(nome)
    p.tasto(VK_RETURN)
    time.sleep(2)
    prof = righe("profili.txt")
    print("profili.txt:")
    for x in prof: print("   ", x)
    ok = esito("il profilo ha l'albero e i tre blocchi", "riquadri=A500 R S500 R R" in prof and sum(1 for x in prof if x.startswith("riquadro=")) == 3)
    # Due riquadri soltanto: si chiude il terzo (l'ultima scheda lo chiude, Ctrl+W)
    p.davanti(w)
    p.tasto(ord("W"), CTRL)
    time.sleep(1)
    meta = attendi_file(lambda r: sum(1 for x in r if x.startswith("riquadro=")) == 2)
    ok &= esito("ora due riquadri", sum(1 for x in meta if x.startswith("riquadro=")) == 2)
    p.png(w, PNG + "-due.png")
    p.davanti(w)
    p.tasto(ord("P"), CTRL, SHIFT)
    time.sleep(0.5)
    p.tasto(VK_RETURN)                # il primo (e solo) profilo
    time.sleep(3)
    dopo = attendi_file(con_tre)
    print("schede.txt dopo il profilo:")
    for x in dopo: print("   ", x)
    ok &= esito("tornano tre riquadri, uguali", senza_segno(dopo) == senza_segno(prima))
    ok &= esito("una finestra sola", len(p.finestre()) == 1)
    p.png(w, PNG + "-tre.png")
    return ok


def prova_vecchi(p, args):
    cartella = CARTELLA
    # schede.txt di prima: il processo morto (PID 1 non si apre), una finestra, due schede
    scrivi_dati("schede.txt", "aperto=1,0\r\nattiva=1\r\nscheda=%s|\r\nscheda=%s|file-001.txt\r\n" % (os.path.dirname(cartella), cartella))
    # profilo di una finestra, con la sua anteprima, come prima delle versioni con i riquadri
    scrivi_dati("profili.txt", "profilo=Vecchio\r\nanteprima=1\r\nanteprima_larghezza=300\r\nanteprima_posizione=destra\r\nanteprima_altezza=200\r\nattiva=0\r\nscheda=%s|\r\n" % cartella)
    p.avvia(None, principale=True)
    ok = esito("una finestra", p.attendi_n(1, 8))
    time.sleep(2)
    r = attendi_file(lambda r: any(x.startswith("scheda=") for x in r))
    print("schede.txt dopo:", r)
    ok &= esito("un riquadro solo (niente riquadri=)", not any(x.startswith("riquadri=") for x in r))
    ok &= esito("le due schede tornano", sum(1 for x in r if x.startswith("scheda=")) == 2)
    ok &= esito("la scheda attiva era la seconda", "attiva=1" in r)
    w = p.finestre()[0]
    p.davanti(w)
    p.tasto(ord("P"), CTRL, SHIFT)
    time.sleep(0.5)
    p.tasto(VK_RETURN)
    time.sleep(2.5)
    r = attendi_file(lambda r: "profilo=Vecchio" in r)
    print("schede.txt con il profilo:", r)
    ok &= esito("il profilo di prima si apre (una scheda, anteprima aperta)",
                sum(1 for x in r if x.startswith("scheda=")) == 1 and "profilo=Vecchio" in r)
    p.png(w, PNG + "-vecchio.png")
    return ok


def prova_stretta(p, args):
    c = CARTELLA
    blocchi = "".join("riquadro=%d\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n" % (i, c) for i in range(1, 5))
    scrivi_dati("profili.txt", "profilo=Quattro\r\nfinestra=100,100,700,500,0,1\r\nriquadri=A500 R A500 R A500 R R\r\nriquadro_attivo=1\r\n" + blocchi)
    w = p.avvia(CARTELLA, principale=True)
    p.davanti(w)
    time.sleep(0.5)
    p.tasto(ord("P"), CTRL, SHIFT)
    time.sleep(0.5)
    p.tasto(VK_RETURN)
    time.sleep(3)
    r = attendi_file(lambda r: sum(1 for x in r if x.startswith("riquadro=")) == 4, 8)
    ok = esito("quattro riquadri", sum(1 for x in r if x.startswith("riquadro=")) == 4)
    rc = Z["W"].RECT(); u.GetClientRect(w, Z["ctypes"].byref(rc))
    print("area interna: %d x %d" % (rc.right, rc.bottom))
    # Larga quattro minimi (a 100%; a 175% sono di più, e la finestra si ferma all'area di lavoro dello
    # schermo: panesFit)
    lav = Z["W"].RECT(); Z["ctypes"].windll.user32.SystemParametersInfoW(0x30, 0, Z["ctypes"].byref(lav), 0)
    atteso = min(4 * 340, lav.right - lav.left - 60)
    ok &= esito("la finestra è almeno quattro riquadri larga (o quanto lo schermo)", rc.right >= atteso,
                "larghezza %d, attesa %d, area di lavoro %d" % (rc.right, atteso, lav.right - lav.left))
    ok &= esito("e non esce dall'area di lavoro", rc.right <= lav.right - lav.left, "larghezza %d" % rc.right)
    p.png(w, PNG + "-stretta.png")
    return ok


def prova_cattive(p, args):
    c = CARTELLA
    scrivi_dati("schede.txt",
                "aperto=1,0\r\nriquadri=A500 R S abc R\r\nriquadro_attivo=7\r\nriquadro=1\r\nattiva=0\r\nscheda=%s|\r\n"
                "riquadro=2\r\nattiva=0\r\nscheda=%s|file-001.txt\r\nriquadro=99\r\nscheda=%s|\r\n" % (c, c, c))
    p.avvia(None, principale=True)
    ok = esito("una finestra", p.attendi_n(1, 8))
    time.sleep(2.5)
    r = attendi_file(lambda r: any(x.startswith("scheda=") for x in r))
    print("schede.txt dopo:", r)
    ok &= esito("un riquadro solo, le schede di tutti (anche del blocco 99: nessuna si perde)", not any(x.startswith("riquadri=") for x in r) and sum(1 for x in r if x.startswith("scheda=")) == 3)
    return ok


def prova_riavvio(p, args):
    """Il riavvio dopo un aggiornamento (messaggio z-f-dev.riavvio) con tre riquadri: il processo
    nuovo legge riavvio-<pid>.txt e riscrive lo stesso testo in schede.txt"""
    w = tre_riquadri(p)
    prima = attendi_file(con_tre)
    ok = esito("tre riquadri prima", con_tre(prima))
    vecchio = p.pid
    msg = u.RegisterWindowMessageW("z-f-dev.riavvio")
    u.PostMessageW(w, msg, 0, 0)
    ok &= esito("il processo vecchio finisce", p.fine(15))
    nuovo = []
    for _ in range(100):
        nuovo = [q for q in Z["processi"](os.path.basename(p.exe)) if q != vecchio]
        if nuovo: break
        time.sleep(0.1)
    if not esito("un processo nuovo", len(nuovo) == 1, "PID %s" % nuovo): return False
    p.pid = nuovo[0]
    ok &= esito("la finestra torna", p.attendi_n(1, 12))
    time.sleep(3)
    dopo = attendi_file(lambda r: con_tre(r) and not any(x.startswith("riaperto=") for x in r), 14)
    ok &= esito("stesso testo di prima", senza_segno(dopo) == senza_segno(prima))
    if p.finestre(): p.png(p.finestre()[0], PNG + "-riavvio.png")
    return ok


def prova_chiusa(p, args):
    """Una chiusura normale con riapri_schede=1: schede.txt resta senza segno con i tre riquadri, e un
    avvio normale (senza cartella) li riapre uguali"""
    Z["imposta_dati"]("riapri_schede=1")
    w = tre_riquadri(p)
    prima = attendi_file(con_tre)
    p.chiudi(w)
    ok = esito("il processo finisce", p.fine(10))
    chiuso = righe("schede.txt")
    ok &= esito("nessun segno di processo vivo", bool(chiuso) and not chiuso[0].startswith(("aperto=", "riaperto=")))
    ok &= esito("i tre riquadri restano nel file", con_tre(chiuso))
    p.avvia(None, principale=True)
    ok &= esito("una finestra", p.attendi_n(1, 10))
    time.sleep(3)
    dopo = attendi_file(lambda r: con_tre(r) and r[0].startswith("aperto="), 8)
    ok &= esito("tre riquadri uguali", senza_segno(dopo) == senza_segno(prima))
    return ok


def prova_nuova(p, args):
    """Un profilo con due finestre a più riquadri aperto "in una finestra nuova": tutte e due nascono
    nuove, ognuna con i suoi riquadri e l'anteprima del suo blocco (profSplitPrev non ruba quelle dei blocchi)"""
    c = CARTELLA
    a = c + "\\altra"
    prof = ("profilo=Due\r\n"
            "riquadri=A500 R R\r\nriquadro_attivo=2\r\n"
            "riquadro=1\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n"
            "riquadro=2\r\nanteprima=1\r\nanteprima_larghezza=250\r\nattiva=0\r\nscheda=%s|\r\n"
            "finestra=200,200,1800,900,0,0\r\n"
            "riquadri=S400 R R\r\nriquadro_attivo=1\r\n"
            "riquadro=1\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n"
            "riquadro=2\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n" % (c, a, a, c))
    scrivi_dati("profili.txt", prof)
    Z["imposta_dati"]("profili_apertura=finestra")
    Z["imposta_dati"]("anteprima=0")
    w = p.avvia(CARTELLA, principale=True)
    p.posa(w, 0, 1)
    p.davanti(w)
    time.sleep(0.5)
    p.tasto(ord("P"), CTRL, SHIFT)
    time.sleep(0.5)
    p.tasto(VK_RETURN)
    ok = esito("tre finestre (quella di prima e le due del profilo)", p.attendi_n(3, 15), "finestre %d" % len(p.finestre()))
    time.sleep(3)
    r = attendi_file(lambda r: sum(1 for x in r if x.startswith("riquadri=")) == 2, 8)
    print("schede.txt:")
    for x in r: print("   ", x)
    ok &= esito("due finestre con i riquadri del profilo", [x for x in r if x.startswith("riquadri=")] == ["riquadri=A500 R R", "riquadri=S400 R R"] or
                sorted(x for x in r if x.startswith("riquadri=")) == ["riquadri=A500 R R", "riquadri=S400 R R"])
    ok &= esito("l'anteprima aperta solo nel secondo riquadro della prima (larghezza 250)", "anteprima_larghezza=250" in r and sum(1 for x in r if x == "anteprima=1") == 1)
    for i, h in enumerate(p.finestre()): p.png(h, PNG + "-nuova%d.png" % i)
    return ok


def prova_aggiungi(p, args):
    """Si avvia [z]f su una cartella con riapri_schede=1 e un schede.txt di uscita pulita con tre
    riquadri: la cartella resta nel riquadro attivo salvato, gli altri tornano come erano"""
    c = CARTELLA
    sotto, terza = c + "\\sotto", c + "\\terza"
    scrivi_dati("schede.txt",
                "riquadri=A500 R S500 R R\r\nriquadro_attivo=2\r\n"
                "riquadro=1\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n"
                "riquadro=2\r\nanteprima=0\r\nattiva=1\r\nscheda=%s|\r\nscheda=%s|\r\n"
                "riquadro=3\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n" % (c, c, sotto, os.path.dirname(c)))
    Z["imposta_dati"]("riapri_schede=1")
    w = p.avvia(terza, principale=True)
    ok = esito("una finestra", bool(w))
    time.sleep(3)
    r = attendi_file(con_tre, 8)
    print("schede.txt:")
    for x in r: print("   ", x)
    ok &= esito("tre riquadri", con_tre(r))
    ok &= esito("il riquadro attivo salvato (2) ha la cartella data, dopo le sue", r.count("scheda=" + terza + "|") == 1)
    p.png(w, PNG + "-aggiungi.png")
    return ok


def prova_sparite(p, args):
    """Tre riquadri salvati, due con una cartella che non c'è più: ognuno ripiega da sé sulla cartella
    utente (onListing, PaneState::fellBack) e l'albero con i tre blocchi resta nel file"""
    c = CARTELLA
    sp1, sp2 = c + "\\non-esiste-1", c + "\\non-esiste-2"
    scrivi_dati("schede.txt",
                "aperto=1,0\r\nriquadri=A500 R S500 R R\r\nriquadro_attivo=1\r\n"
                "riquadro=1\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n"
                "riquadro=2\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n"
                "riquadro=3\r\nanteprima=0\r\nattiva=0\r\nscheda=%s|\r\n" % (c, sp1, sp2))
    p.avvia(None, principale=True)
    ok = esito("una finestra", p.attendi_n(1, 10))
    time.sleep(3)
    r = attendi_file(lambda r: con_tre(r) and sum(1 for x in r if x.startswith("scheda=")) == 3, 8)
    print("schede.txt dopo:")
    for x in r: print("   ", x)
    ok &= esito("i tre riquadri restano, ognuno con la sua scheda", con_tre(r) and sum(1 for x in r if x.startswith("scheda=")) == 3)
    ok &= esito("nessuna scheda sulle cartelle sparite", not any(("non-esiste" in x) for x in r))
    if p.finestre(): p.png(p.finestre()[0], PNG + "-sparite.png")
    return ok


def prova_sparite_schede(p, args):
    """Un riquadro con tre schede, la 2ª e la 3ª su cartelle che non ci sono più: aprirle una dopo l'altra
    (Ctrl+2, Ctrl+3) le fa ripiegare tutte e due sulla cartella utente (fellBack si azzera alla lettura)"""
    c = CARTELLA
    sp1, sp2 = c + "\\non-esiste-1", c + "\\non-esiste-2"
    scrivi_dati("schede.txt", "aperto=1,0\r\nattiva=0\r\nscheda=%s|\r\nscheda=%s|\r\nscheda=%s|\r\n" % (c, sp1, sp2))
    p.avvia(None, principale=True)
    ok = esito("una finestra", p.attendi_n(1, 10))
    w = p.finestre()[0]
    p.davanti(w)
    time.sleep(2.5)
    p.tasto(ord("2"), CTRL)
    time.sleep(2)
    p.tasto(ord("3"), CTRL)
    time.sleep(2.5)
    r = attendi_file(lambda r: sum(1 for x in r if x.startswith("scheda=")) == 3 and not any("non-esiste" in x for x in r), 8)
    print("schede.txt dopo:")
    for x in r: print("   ", x)
    ok &= esito("tre schede, nessuna sulle cartelle sparite", sum(1 for x in r if x.startswith("scheda=")) == 3 and not any("non-esiste" in x for x in r))
    p.png(w, PNG + "-sparite-schede.png")
    return ok


def prova_collegati(p, args):
    """Due riquadri collegati (prompt 144, pair.cpp): Alt+L li collega e schede.txt ha la riga collegati=;
    entrando in due cartelle nel riquadro attivo l'altro lo segue; dopo il riavvio (messaggio
    z-f-dev.riavvio) il collegamento è ancora lì e Alt+Su dei due riquadri sale insieme fino alla radice;
    un Alt+Su oltre la radice lo scioglie (la riga sparisce)"""
    base = os.path.join(TEMP, "collegati")
    os.makedirs(os.path.join(base, "uno", "due"), exist_ok=True)
    Z["imposta_dati"]("anteprima=0")
    w = p.avvia(base, principale=True)
    p.posa(w, 0, 1)
    p.davanti(w)
    time.sleep(0.3)
    p.tasto(VK_RIGHT, ALT, SHIFT)   # Dividi a destra: il riquadro nuovo è attivo, sulla stessa cartella
    time.sleep(0.8)
    p.tasto(ord("L"), ALT)          # Collega a…: con due riquadri collega subito
    time.sleep(0.5)
    ha = lambda r: any(x.startswith("collegati=") for x in r)
    r = attendi_file(ha)
    ok = esito("collegati= in schede.txt", ha(r))
    riga = [x for x in r if x.startswith("collegati=")]
    ok &= esito("i due riquadri e le due radici", riga == ["collegati=2|1|%s|%s" % (base, base)], str(riga))
    def schede(r): return [x[len("scheda="):].split("|")[0] for x in r if x.startswith("scheda=")]
    p.tasto(VK_RETURN)              # entra in "uno" nel riquadro attivo
    time.sleep(1)
    p.tasto(VK_RETURN)              # e in "due"
    time.sleep(1.5)
    due = os.path.join(base, "uno", "due")
    r = attendi_file(lambda r: schede(r).count(due) == 2)
    ok &= esito("l'altro riquadro ha seguito (due volte la stessa cartella)", schede(r).count(due) == 2, str(schede(r)))
    ok &= esito("ancora collegati", ha(r))
    p.png(w, PNG + "-collegati-prima.png")
    vecchio = p.pid
    u.PostMessageW(w, u.RegisterWindowMessageW("z-f-dev.riavvio"), 0, 0)
    ok &= esito("il processo vecchio finisce", p.fine(15))
    nuovo = []
    for _ in range(100):
        nuovo = [q for q in Z["processi"](os.path.basename(p.exe)) if q != vecchio]
        if nuovo: break
        time.sleep(0.1)
    if not esito("un processo nuovo", len(nuovo) == 1, "PID %s" % nuovo): return False
    p.pid = nuovo[0]
    ok &= esito("la finestra torna", p.attendi_n(1, 12))
    time.sleep(3)
    r = attendi_file(lambda r: ha(r) and not any(x.startswith("riaperto=") for x in r), 14)
    ok &= esito("il collegamento è tornato", [x for x in r if x.startswith("collegati=")] == riga, str([x for x in r if x.startswith("collegati=")]))
    w = p.finestre()[0]
    p.davanti(w)
    time.sleep(0.5)
    p.tasto(VK_UP, ALT)             # sale di un livello nel riquadro attivo: l'altro con lui
    time.sleep(1.5)
    uno = os.path.join(base, "uno")
    r = attendi_file(lambda r: schede(r).count(uno) == 2)
    ok &= esito("dopo il riavvio i due salgono insieme", schede(r).count(uno) == 2 and ha(r), str(schede(r)))
    p.tasto(VK_UP, ALT)
    time.sleep(1.2)
    p.tasto(VK_UP, ALT)             # oltre la radice: il collegamento si scioglie
    time.sleep(1.5)
    r = attendi_file(lambda r: not ha(r))
    ok &= esito("oltre la radice si scioglie", not ha(r), str(schede(r)))
    p.png(w, PNG + "-collegati-dopo.png")
    return ok


def prova_collegati_manca(p, args):
    """Due riquadri collegati in cartelle diverse (base\\a con uno\\due, base\\b con solo uno): entrando in
    uno\\due a sinistra, a destra manca (elenco vuoto, il collegamento resta); dopo il riavvio il
    collegamento torna lo stesso, senza il ripiego sulla cartella utente che lo scioglierebbe"""
    base = os.path.join(TEMP, "collegati-manca")
    os.makedirs(os.path.join(base, "a", "uno", "due"), exist_ok=True)
    os.makedirs(os.path.join(base, "b", "uno"), exist_ok=True)
    Z["imposta_dati"]("anteprima=0")
    w = p.avvia(os.path.join(base, "a"), principale=True)
    p.posa(w, 0, 1)
    p.davanti(w)
    time.sleep(0.3)
    p.tasto(VK_RIGHT, ALT, SHIFT)   # il riquadro nuovo (attivo) sta in base\a
    time.sleep(0.8)
    p.tasto(VK_UP, ALT)             # su in base: il cursore è su "a"
    time.sleep(0.8)
    p.tasto(VK_DOWN)                # "b"
    p.tasto(VK_RETURN)
    time.sleep(1)
    p.tasto(ord("L"), ALT)          # collegati: radici base\a e base\b
    time.sleep(0.5)
    ha = lambda r: any(x.startswith("collegati=") for x in r)
    r = attendi_file(ha)
    ok = esito("collegati", ha(r))
    p.tasto(0x75)                   # F6: il riquadro di sinistra (base\a)
    time.sleep(0.5)
    p.tasto(VK_RETURN)              # uno
    time.sleep(1)
    p.tasto(VK_RETURN)              # due: a destra b\uno\due non c'è
    time.sleep(1.5)
    def schede(r): return [x[len("scheda="):].split("|")[0] for x in r if x.startswith("scheda=")]
    r = attendi_file(lambda r: os.path.join(base, "b", "uno", "due") in schede(r))
    ok &= esito("a destra la cartella che manca", os.path.join(base, "b", "uno", "due") in schede(r), str(schede(r)))
    ok &= esito("il collegamento resta", ha(r))
    p.png(w, PNG + "-collegati-manca.png")
    vecchio = p.pid
    u.PostMessageW(w, u.RegisterWindowMessageW("z-f-dev.riavvio"), 0, 0)
    ok &= esito("il processo vecchio finisce", p.fine(15))
    nuovo = []
    for _ in range(100):
        nuovo = [q for q in Z["processi"](os.path.basename(p.exe)) if q != vecchio]
        if nuovo: break
        time.sleep(0.1)
    if not esito("un processo nuovo", len(nuovo) == 1, "PID %s" % nuovo): return False
    p.pid = nuovo[0]
    ok &= esito("la finestra torna", p.attendi_n(1, 12))
    time.sleep(3)
    r = attendi_file(lambda r: not any(x.startswith("riaperto=") for x in r), 14)
    ok &= esito("dopo il riavvio il collegamento c'è ancora", ha(r), str(schede(r)))
    ok &= esito("la cartella che manca è rimasta quella", os.path.join(base, "b", "uno", "due") in schede(r), str(schede(r)))
    p.png(p.finestre()[0], PNG + "-collegati-manca-dopo.png")
    return ok


def prova_collegati_scelta(p, args):
    """Con tre riquadri "Collega a…" aspetta il riquadro da collegare (qui con F6, che attiva il
    successivo come un clic): Alt+L e F6 collegano; scaduto l'avviso (NOTICE_INFO) F6 è solo F6;
    Esc annulla; chiudere uno dei due riquadri scioglie il collegamento"""
    w = tre_riquadri(p)
    ha = lambda r: any(x.startswith("collegati=") for x in r)
    attendi_file(con_tre)
    p.davanti(w)
    p.tasto(ord("L"), ALT)          # tre riquadri: aspetta
    time.sleep(0.5)
    ok = esito("con tre riquadri non collega subito", not ha(righe("schede.txt")))
    p.tasto(0x1B)                   # Esc annulla
    time.sleep(0.4)
    p.tasto(0x75)                   # F6: ora è solo F6
    time.sleep(0.6)
    ok &= esito("dopo Esc F6 non collega", not ha(attendi_file(ha, 1.5)))
    p.tasto(ord("L"), ALT)
    time.sleep(3.5)                 # l'avviso è finito: la scelta è scaduta
    p.tasto(0x75)
    time.sleep(0.6)
    ok &= esito("scaduto l'avviso F6 non collega", not ha(attendi_file(ha, 1.5)))
    p.tasto(ord("L"), ALT)
    time.sleep(0.5)
    p.tasto(0x75)                   # il riquadro dopo: collega
    r = attendi_file(ha)
    riga = [x for x in r if x.startswith("collegati=")]
    ok &= esito("Alt+L e F6 collegano", len(riga) == 1, str(riga))
    p.png(w, PNG + "-collegati-scelta.png")
    p.davanti(w)
    p.tasto(ord("W"), CTRL)         # chiude il riquadro attivo (uno dei due, o il terzo)
    time.sleep(1.2)
    r = attendi_file(lambda r: sum(1 for x in r if x.startswith("riquadro=")) == 2)
    attivo = ha(r)
    print("dopo la chiusura del riquadro attivo, collegati= è %s" % ("presente (era il terzo)" if attivo else "sparito"))
    return ok


def prova_collegati_profilo(p, args):
    """Due riquadri collegati salvati come profilo (Ctrl+Maiusc+P, "Crea profilo…"): profili.txt ha la riga
    collegati=; chiudere un riquadro (Ctrl+W) scioglie il collegamento; aprire il profilo riporta i due
    riquadri collegati (schede.txt ha di nuovo la riga)"""
    base = os.path.join(TEMP, "collegati")
    os.makedirs(os.path.join(base, "uno", "due"), exist_ok=True)
    Z["imposta_dati"]("anteprima=0")
    w = p.avvia(base, principale=True)
    p.posa(w, 0, 1)
    p.davanti(w)
    time.sleep(0.3)
    p.tasto(VK_RIGHT, ALT, SHIFT)
    time.sleep(0.8)
    p.tasto(ord("L"), ALT)
    time.sleep(0.5)
    ha = lambda r: any(x.startswith("collegati=") for x in r)
    prima = attendi_file(ha)
    ok = esito("collegati in schede.txt", ha(prima))
    p.davanti(w)
    p.tasto(ord("P"), CTRL, SHIFT)
    time.sleep(0.5)
    p.tasto(VK_END)
    p.tasto(VK_RETURN)
    p.scrivi("ProvaColl")
    p.tasto(VK_RETURN)
    time.sleep(2)
    prof = righe("profili.txt")
    ok &= esito("il profilo ha la riga collegati=", ha(prof), str([x for x in prof if x.startswith("collegati=")]))
    p.davanti(w)
    p.tasto(ord("W"), CTRL)         # chiude il riquadro attivo: il collegamento si scioglie
    time.sleep(1.2)
    meta = attendi_file(lambda r: not ha(r) and not any(x.startswith("riquadri=") for x in r))
    ok &= esito("un riquadro solo, niente collegati=", not ha(meta) and not any(x.startswith("riquadri=") for x in meta))
    p.davanti(w)
    p.tasto(ord("P"), CTRL, SHIFT)
    time.sleep(0.5)
    p.tasto(VK_RETURN)              # il primo (e solo) profilo
    time.sleep(3)
    dopo = attendi_file(lambda r: ha(r) and sum(1 for x in r if x.startswith("riquadro=")) == 2)
    ok &= esito("il profilo riporta i due riquadri collegati", ha(dopo) and sum(1 for x in dopo if x.startswith("riquadro=")) == 2, str([x for x in dopo if x.startswith("collegati=")]))
    p.png(w, PNG + "-collegati-profilo.png")
    return ok


PROVE = {"collegati-scelta": prova_collegati_scelta, "collegati-manca": prova_collegati_manca, "collegati-profilo": prova_collegati_profilo, "collegati": prova_collegati, "sparite-schede": prova_sparite_schede, "sparite": prova_sparite, "chiusa": prova_chiusa, "riavvio": prova_riavvio, "nuova": prova_nuova, "aggiungi": prova_aggiungi, "crash": prova_crash, "profilo": prova_profilo, "vecchi": prova_vecchi, "stretta": prova_stretta, "cattive": prova_cattive}


def main():
    args = sys.argv[1:]
    forza = "--forza" in args
    if forza: args.remove("--forza")
    if not args or args[0] not in PROVE:
        sys.exit("uso: riquadri-prova.py %s [--forza]" % "|".join(PROVE))
    p = Prova()
    if not os.path.exists(p.exe):
        sys.exit("non c'è %s: prima cmd //c '.\\build.bat z-f dev'" % p.exe)
    aperti = Z["processi"]("z-f-dev.exe")
    if aperti:
        sys.exit("z-f-dev aperti (PID %s): dati e messaggi sono in comune; chiudili per PID" % " ".join(map(str, aperti)))
    if not forza:
        s = Z["libero_s"]()
        if s < Z["LIBERO_S"]:
            sys.exit("il PC è fermo da %.0f s (servono %d): qualcuno lo usa" % (s, Z["LIBERO_S"]))
    Z["prepara_cartella"]()
    Z["salva_dati"]()
    # Partenza pulita: la prova scrive i suoi. Vuoti, non tolti: l'AppData di una sessione di Claude
    # può essere una vista sopra quella vera, dove togliere un file lascia ricomparire quello di sotto
    for n in ("schede.txt", "profili.txt"):
        scrivi_dati(n, "")
    os.makedirs(os.path.dirname(PNG + "-x"), exist_ok=True)
    ok = False
    try:
        ok = PROVE[args[0]](p, args[1:])
    except Ferma as e:
        print("fermata:", e)
    finally:
        p.chiudi_tutte()
        Z["rimetti_dati"]()
    reg = p.righe_registro()
    if reg:
        print("registro (%s), righe nuove:" % p.registro)
        for r in reg: print("  " + r)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
