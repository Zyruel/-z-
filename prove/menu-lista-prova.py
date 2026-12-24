# [z]f — il menu della lista si chiude se cambia ciò su cui le sue voci agirebbero (DESIGN §7, "Menu
# contestuale"), a soli messaggi: niente mouse, tastiera né appunti veri. Usa la copia temporanea con appunti e
# Cestino finti di filtro-casella-prova.py (--finti), che compila da sé: "Sposta nel Cestino" e "Copia percorso"
# scrivono solo in un registro, e una rinomina verso un nome con "lento" aspetta 3 secondi. I cambi "da fuori"
# li fa il programma nella sua cartella di prova (z-f-prova\menu). Apre anche una finestra del confronto, che
# chiude; le finestre si chiudono per PID.
#
#   bash prove/dati-dev.sh salva menu
#   python -I -X utf8 prove/menu-lista-prova.py
#   bash prove/dati-dev.sh rimetti menu
# Esce con 1 se un caso non torna.
import os, runpy, shutil, sys, time

QUI = os.path.dirname(os.path.abspath(__file__))
P = runpy.run_path(os.path.join(QUI, "filtro-casella-prova.py"), run_name="filtro")
U, F, W, lp = P["U"], P["F"], P["W"], P["lp"]
CTRL, SHIFT = P["CTRL"], P["SHIFT"]
ENTER, TAB, ESC, END, HOME, DOWN, DEL, F2, APPS = (P[n] for n in ("ENTER", "TAB", "ESC", "END", "HOME", "DOWN", "DEL", "F2", "APPS"))
CAMPO, VUOTO = P["CAMPO"], P["VUOTO"]
RADICE = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "menu")
CARTELLE = ("cmp-a", "cmp-b", "sotto")
FILE = ["a.txt", "yx.txt", "zz.txt"] + ["file-%02d.txt" % i for i in range(1, 6)] + [
    os.path.join("sotto", n) for n in ("due.txt", "uno.txt", "yx.txt")] + [
    os.path.join("cmp-a", "comune.txt"), os.path.join("cmp-a", "solo.txt"), os.path.join("cmp-b", "comune.txt")]
CESTINO, COPIA_PERCORSO, COPIA_ALTRO = 7, 5, 6  # quante volte Giù nel menu di un file


def p(*nome):
    return os.path.join(RADICE, *nome)


def ripristina():
    """La cartella di prova com'era all'inizio; aspetta la rilettura."""
    for base, dirs, files in os.walk(RADICE, topdown=False):
        for n in files:
            if os.path.relpath(os.path.join(base, n), RADICE) not in FILE:
                os.remove(os.path.join(base, n))
        for n in dirs:
            if os.path.relpath(os.path.join(base, n), RADICE) not in CARTELLE:
                os.rmdir(os.path.join(base, n))
    for d in CARTELLE:
        os.makedirs(p(d), exist_ok=True)
    for n in FILE:
        if not os.path.exists(p(n)):
            open(p(n), "w").close()
    time.sleep(1.5)


def main():
    shutil.rmtree(RADICE, ignore_errors=True)
    os.makedirs(RADICE)
    ripristina()
    exe = P["compila_finti"]()
    registro = os.path.join(os.path.dirname(exe), "appunti-finti.txt")
    os.environ["ZF_FINTI_LOG"] = registro  # lo eredita la finestra di prova
    imp = os.path.join(os.environ["APPDATA"], "z-f-dev", "impostazioni.txt")
    os.makedirs(os.path.dirname(imp), exist_ok=True)
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    open(imp, "w", encoding="utf-8", newline="\r\n").write(P["IMPOSTAZIONI"])
    w = P["Finestra"]()
    esiti = []
    try:
        w.apri(os.path.abspath(exe), RADICE)

        def ok(nome, vero):
            esiti.append(bool(vero))
            print("%s  %s" % ("ok  " if vero else "NO  ", nome), flush=True)

        def tutte():
            return open(registro, encoding="utf-8-sig").read().split("\n")[:-1] if os.path.exists(registro) else []

        def agite():
            """Cestino, appunti e file aperti: ciò che un tasto ha fatto."""
            return [r for r in tutte() if r != "menu chiuso"]

        def righe():
            return [r for r in agite() if not r.startswith("apre ")]

        def chiuso_da_se(f):
            """Cambia i file e torna appena il menu si chiude da sé (riga «menu chiuso» della copia finta): un tasto
            mandato subito dopo arriva nell'attimo in cui Invio e Canc non fanno niente."""
            f()
            for _ in range(500):  # anche una cartella che arriva dopo 2,5 s (ZF_LETTURA_LENTA), con margine
                if "menu chiuso" in tutte():
                    return True
                time.sleep(0.01)
            return False

        def azzera():
            if os.path.exists(registro):
                os.remove(registro)

        def vuota():
            """Filtro vuoto, tastiera alla lista, cursore sulla prima voce."""
            w.tasto(ESC)
            w.lontano()
            w.clic(*VUOTO)
            w.tasto(ESC)
            w.tasto(HOME)

        def scegli(n):
            """La voce n del menu aperto da tastiera; a menu chiuso i tasti muovono il cursore e aprono (finto).
            Si parte da Inizio: con i messaggi mandati l'evidenziazione a volte si azzera (nessun mouse vero sopra)."""
            w.tasto(HOME)
            for _ in range(n):
                w.tasto(DOWN)
            w.tasto(ENTER)
            time.sleep(0.8)

        def su_zz():
            ripristina(); azzera(); vuota(); w.tasto(END); w.tasto(APPS); time.sleep(0.3)

        def cambia(f):
            f()
            time.sleep(1.8)  # la notifica e la rilettura

        su_zz(); scegli(CESTINO)
        ok("senza cambi: nel Cestino zz.txt (%s)" % ", ".join(righe()), righe() == ["cestino zz.txt"])
        su_zz(); cambia(lambda: os.rename(p("zz.txt"), p("zq.txt"))); scegli(CESTINO)
        ok("la voce rinominata da fuori: il menu si chiude, niente nel Cestino (%s)" % ", ".join(righe()), righe() == [])
        su_zz()
        cambia(lambda: (os.remove(p("file-03.txt")), open(p("aaa.txt"), "w").close()))
        scegli(CESTINO)
        ok("altri file cambiati: il menu resta, nel Cestino zz.txt (%s)" % ", ".join(righe()), righe() == ["cestino zz.txt"])
        su_zz(); cambia(lambda: open(p("zz.txt"), "w").write("altro contenuto")); scegli(CESTINO)
        ok("la voce scritta da fuori: il menu resta (%s)" % ", ".join(righe()), righe() == ["cestino zz.txt"])

        # con un filtro si vede se il menu è chiuso senza scegliere niente: Esc allora vuota il filtro
        ripristina(); vuota()
        rif = {}
        for t in ("zz", "file"):
            vuota(); w.testo(t); rif[t] = w.vedi(CAMPO)
        vuota()
        rif[""] = w.vedi(CAMPO)

        def aperto(t):
            """True: il menu era aperto (Esc chiude lui e il filtro resta)."""
            w.tasto(ESC)
            campo = w.resta(CAMPO)  # a menu aperto il campo non cambia: una foto presa prima di Esc passerebbe a torto
            if campo not in (rif[t], rif[""]):
                raise SystemExit("il campo non è né col filtro né vuoto")
            return campo == rif[t]

        vuota(); w.testo("zz"); w.tasto(APPS)
        cambia(lambda: (os.remove(p("zz.txt")), os.mkdir(p("zz.txt"))))
        ok("il file diventato una cartella con lo stesso nome: il menu si chiude", not aperto("zz"))

        ripristina(); vuota(); w.testo("file"); w.destro(400, 700)
        cambia(lambda: open(p("file-09.txt"), "w").close())
        ok("menu dello sfondo, file nuovi nella cartella: resta", aperto("file"))

        # Annulla: una rinomina che finisce a menu aperto cambia ciò che Annulla disferebbe
        ripristina(); vuota(); w.tasto(END); w.tasto(F2); time.sleep(0.3); w.testo("zy"); w.tasto(ENTER); time.sleep(1.8)
        ok("finti: la prima rinomina è fatta", os.path.exists(p("zy.txt")))
        w.tasto(F2); time.sleep(0.3); w.testo("lento"); w.tasto(ENTER); w.testo("file"); w.destro(400, 700)
        w.aspetta_letti()  # il menu dev'essere già aperto, o la guardia è vera comunque
        aperto_prima = not os.path.exists(p("lento.txt"))
        time.sleep(4.0)
        ok("menu dello sfondo, un'operazione finisce (Annulla cambia): si chiude",
           aperto_prima and os.path.exists(p("lento.txt")) and not aperto("file"))

        # il tasto Menu ancora giù quando il menu si chiude: al rilascio non si riapre
        su_zz(); w.tasto(ESC)
        base = 1 | (U.MapVirtualKeyW(APPS, 4) & 0xFF) << 16 | 1 << 24
        with w.premuti([APPS]):
            w.post(0x100, APPS, base)
            time.sleep(0.4)
            cambia(lambda: os.rename(p("zz.txt"), p("zq.txt")))
            w.post(0x101, APPS, base | 0xC0000000)
            w.post(0x7B, w.h, -1)  # il WM_CONTEXTMENU del rilascio
            time.sleep(0.5)
        scegli(CESTINO)
        ok("tasto Menu tenuto: al rilascio il menu non si riapre (%s)" % ", ".join(righe()), righe() == [])

        # appena chiuso da sé, Invio e Canc non fanno niente per un attimo (ui::MENU_AIM_HOLD): chi stava per
        # scegliere una voce non colpisce un file che non aveva davanti
        rinomina = lambda: os.rename(p("zz.txt"), p("zq.txt"))
        su_zz(); chiuso = chiuso_da_se(rinomina); w.tasto(DEL); time.sleep(0.5)
        ok("menu chiuso da sé: Canc subito dopo non fa niente (%s)" % ", ".join(agite()), chiuso and agite() == [])
        time.sleep(0.6); w.tasto(DEL); time.sleep(0.5)
        ok("passato l'attimo Canc agisce (%s)" % ", ".join(agite()), len(agite()) == 1 and agite()[0].startswith("cestino "))
        su_zz(); chiuso = chiuso_da_se(rinomina); w.tasto(ENTER); time.sleep(0.5)
        ok("menu chiuso da sé: Invio subito dopo non apre niente (%s)" % ", ".join(agite()), chiuso and agite() == [])
        time.sleep(0.6); w.tasto(ENTER); time.sleep(0.5)
        ok("passato l'attimo Invio apre (%s)" % ", ".join(agite()), len(agite()) == 1 and agite()[0].startswith("apre "))
        su_zz(); chiuso = chiuso_da_se(rinomina)
        base_del = 1 | (U.MapVirtualKeyW(DEL, 4) & 0xFF) << 16 | 1 << 24
        w.post(0x100, DEL, base_del); time.sleep(0.8)
        w.post(0x100, DEL, base_del | 1 << 30); w.post(0x101, DEL, base_del | 0xC0000000); time.sleep(0.5)
        ok("il Canc premuto nell'attimo e tenuto non agisce nemmeno dopo (%s)" % ", ".join(agite()), chiuso and agite() == [])
        su_zz(); w.tasto(ESC); w.tasto(DEL); time.sleep(0.5)
        ok("chiuso da chi lo usa: Canc agisce subito (%s)" % ", ".join(agite()), agite() == ["cestino zz.txt"])
        # la cartella del menu sparita: si risale, e il cursore è su un'altra voce della cartella sopra
        ripristina(); os.mkdir(p("vuota")); time.sleep(1.5); vuota()
        w.tasto(END); w.tasto(HOME); w.testo("vuota"); w.tasto(ENTER); time.sleep(1.5)
        w.destro(400, 700); azzera()
        chiuso_da_se(lambda: os.rmdir(p("vuota"))); w.tasto(DEL); time.sleep(0.5)
        ok("la cartella sparita a menu aperto: Canc subito dopo non fa niente (%s)" % ", ".join(agite()), agite() == [])
        time.sleep(1.0)

        # un Invio già giù quando il menu si chiude da sé: la sua prima ripetizione arriva dopo l'attimo (ritardo
        # della tastiera) e non agisce
        su_zz()
        base_invio = 1 | (U.MapVirtualKeyW(ENTER, 4) & 0xFF) << 16
        with w.premuti([ENTER]):
            chiuso = chiuso_da_se(rinomina)
            time.sleep(0.8)
            w.post(0x100, ENTER, base_invio | 1 << 30); w.post(0x101, ENTER, base_invio | 0xC0000000); time.sleep(0.5)
        ok("Invio già giù alla chiusura: la ripetizione non apre niente (%s)" % ", ".join(agite()), chiuso and agite() == [])

        # la lista dell'anteprima (cursore della lista su "sotto", tasti all'anteprima, cursore su yx.txt)
        def su_anteprima():
            ripristina(); azzera(); vuota(); w.tasto(DOWN); w.tasto(DOWN); time.sleep(1.0)
            w.tasto(TAB); w.tasto(END); w.tasto(APPS); time.sleep(0.3)

        su_anteprima(); cambia(lambda: open(p("sotto", "aaa.txt"), "w").close()); scegli(CESTINO)
        ok("anteprima, altri file cambiati: resta, nel Cestino yx.txt (%s)" % ", ".join(righe()), righe() == ["cestino yx.txt"])
        w.tasto(TAB)
        su_anteprima(); cambia(lambda: os.rename(p("sotto", "yx.txt"), p("sotto", "yz.txt"))); scegli(CESTINO)
        ok("anteprima, la voce rinominata da fuori: si chiude (%s)" % ", ".join(righe()), righe() == [])
        w.tasto(TAB)

        # la finestra del confronto: la voce "solo qui" che prende un corrispondente di fronte, con "Copia →" nel menu
        ripristina(); azzera(); vuota(); w.con([SHIFT], DOWN); w.tasto(APPS); w.tasto(DOWN); w.tasto(ENTER)
        principale = w.h
        cmp = None
        for _ in range(60):
            time.sleep(0.1)
            altre = [t for t in F["finestre"](("z-f-dev",)) if t[1] == w.p.pid and t[0] != principale]
            if altre:
                cmp = altre[0][0]
                break
        ok("si apre la finestra del confronto", cmp)
        if cmp:
            time.sleep(1.0)
            U.SetWindowPos(cmp, W.HWND(1), 60, 60, P["MISURA"][0], P["MISURA"][1], 0x0010)
            time.sleep(1.5)
            w.h = cmp
            try:
                w.tasto(END); w.tasto(APPS)
                cambia(lambda: open(p("cmp-b", "altro.txt"), "w").close())
                scegli(COPIA_PERCORSO)
                ok("confronto, un file nuovo dall'altra parte: il menu resta (%s)" % ", ".join(righe()),
                   len(righe()) == 1 and righe()[0].endswith("cmp-a\\solo.txt"))
                azzera(); w.tasto(END); w.tasto(APPS)
                cambia(lambda: open(p("cmp-b", "solo.txt"), "w").write("diverso"))
                scegli(COPIA_PERCORSO)
                ok("confronto, compare la voce di fronte che Copia sostituirebbe: si chiude (%s)" % ", ".join(righe()),
                   righe() == [])
                ripristina(); azzera(); prima_c = os.path.exists(p("cmp-b", "solo.txt"))
                w.tasto(END); w.tasto(APPS); scegli(COPIA_ALTRO); time.sleep(2.0)
                ok("confronto, «Copia →» dal menu copia la voce «solo qui»",
                   not prima_c and os.path.exists(p("cmp-b", "solo.txt")))
            finally:
                U.PostMessageW(cmp, 0x10, 0, 0)
                w.h = principale
                time.sleep(1.0)

        # un menu aperto sulla lista di prima mentre la cartella nuova si legge: all'arrivo si chiude da sé. In una
        # finestra sua, con ogni lettura lenta
        w.chiudi()
        ripristina(); azzera()
        os.environ["ZF_LETTURA_LENTA"] = "2500"
        w = P["Finestra"]()
        try:
            w.apri(os.path.abspath(exe), RADICE)
        finally:
            del os.environ["ZF_LETTURA_LENTA"]
        time.sleep(3.0)
        vuota(); w.tasto(DOWN); w.tasto(DOWN); time.sleep(3.0)  # su "sotto", e la sua anteprima letta
        azzera(); w.tasto(ENTER); w.tasto(APPS)
        chiuso = chiuso_da_se(lambda: None); w.tasto(DEL); time.sleep(0.8)
        ok("la cartella arriva a menu aperto: Canc subito dopo non fa niente (%s)" % ", ".join(agite()),
           chiuso and agite() == [])
        # all'arrivo si chiude da sé anche un menu che non è dei file (qui quello delle colonne): il Canc mandato
        # per lui non va alla lista nuova
        w.con([P["ALT"]], 0x26); time.sleep(3.5)  # Alt+↑: di nuovo sopra, il cursore su "sotto"
        azzera(); w.tasto(ENTER); w.destro(400, 84)
        chiuso = chiuso_da_se(lambda: None); w.tasto(DEL); time.sleep(0.8)
        ok("la cartella arriva col menu delle colonne aperto: Canc subito dopo non fa niente (%s)" % ", ".join(agite()),
           chiuso and agite() == [])
        # la lettura di un riquadro non attivo non cambia i file del menu di quello attivo: il menu resta
        w.con([P["ALT"]], 0x26); time.sleep(3.5)
        w.con([P["ALT"], SHIFT], 0x27); time.sleep(3.5)  # divide a destra: attivo il riquadro nuovo
        w.tasto(HOME); w.tasto(DOWN); w.tasto(DOWN); time.sleep(3.0)
        w.tasto(ENTER); w.tasto(P["F6"]); w.tasto(END); azzera(); w.tasto(APPS)
        time.sleep(3.5)
        scegli(CESTINO)
        ok("la lettura arriva nell'altro riquadro: il menu resta (%s)" % ", ".join(agite()), agite() == ["cestino zz.txt"])
    finally:
        w.chiudi()
        if prima is None:
            os.remove(imp)
        else:
            open(imp, "wb").write(prima)
    print("%d casi, %d falliti" % (len(esiti), esiti.count(False)))
    sys.exit(1 if False in esiti or not esiti else 0)


main()
