# [z]f — il menu della lista si chiude se cambia ciò su cui le sue voci agirebbero (DESIGN §7, "Menu
# contestuale"), a soli messaggi: niente mouse, tastiera né appunti veri. Usa la copia temporanea con appunti e
# Cestino finti di finti.py, che compila da sé: "Sposta nel Cestino" e "Copia percorso" scrivono solo in un registro,
# e una rinomina verso un nome con "lento" aspetta 3 secondi. I cambi "da fuori" li fa il programma nella sua
# cartella di prova (z-f-prova\menu). Apre anche una finestra del confronto, che chiude; le finestre si chiudono per
# PID.
#
#   bash prove/dati-dev.sh salva menu
#   python -I -X utf8 prove/menu-lista-prova.py
#   bash prove/dati-dev.sh rimetti menu
# Esce con 1 se un caso non torna.
import os, shutil, sys, time

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, QUI)
from finti import (ALT, APPS, CAMPO, DEL, DOWN, END, ENTER, ESC, F2, F6, HOME, IMPOSTAZIONI, PROVE_DIR, RIGHT, SHIFT,
                   TAB, U, UP, Esiti, Finestra, compila_finti, in_fondo, lp_tasto, registro_agite,
                   registro_azzera, registro_finto, registro_righe, salva_dati, scrivi_dati)

RADICE = os.path.join(PROVE_DIR, "menu")
CARTELLE = ("cmp-a", "cmp-b", "sotto")
FILE = ["a.txt", "yx.txt", "zz.txt"] + ["file-%02d.txt" % i for i in range(1, 6)] + [
    os.path.join("sotto", n) for n in ("due.txt", "uno.txt", "yx.txt")] + [
    os.path.join("cmp-a", "comune.txt"), os.path.join("cmp-a", "solo.txt"), os.path.join("cmp-b", "comune.txt")]
CESTINO, COPIA_PERCORSO, COPIA_ALTRO = 7, 5, 6  # quante volte Giù nel menu di un file
# Nella copia finta, oltre a quelli di finti.py: il tasto Menu è «tenuto» anche finché c'è il file di ZF_FINTI_MENU_GIU.
# Lo stato della tastiera scritto dalla prova (Finestra.premuti) può non tenere quel tasto
FINTI_DI_QUI = (
    ("app/z-f/menu.cpp", "    g_menuKeyClosed = GetKeyState(VK_APPS) < 0;\n",
     '    wchar_t giu[MAX_PATH];\n'
     '    g_menuKeyClosed = GetKeyState(VK_APPS) < 0 ||\n'
     '        (GetEnvironmentVariableW(L"ZF_FINTI_MENU_GIU", giu, MAX_PATH) && GetFileAttributesW(giu) != INVALID_FILE_ATTRIBUTES);\n'),
)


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
    exe = compila_finti(FINTI_DI_QUI)
    registro = registro_finto(os.path.dirname(exe))
    tenuto = os.path.join(os.path.dirname(exe), "tasto-menu-giu")
    os.environ["ZF_FINTI_MENU_GIU"] = tenuto  # lo ereditano le finestre di prova
    rimetti_dati = salva_dati("impostazioni.txt")
    scrivi_dati("impostazioni.txt", IMPOSTAZIONI)
    w = Finestra()
    esiti = Esiti()
    ok = esiti.ok
    try:
        w.apri(os.path.abspath(exe), RADICE)

        def agite():
            """Cestino, appunti e file aperti: ciò che un tasto ha fatto."""
            return registro_agite(registro)

        def righe():
            return [r for r in agite() if not r.startswith("apre ")]

        def chiuso_da_se(f):
            """Cambia i file e torna appena il menu si chiude da sé (riga «menu chiuso» della copia finta): un tasto
            mandato subito dopo arriva nell'attimo in cui Invio e Canc non fanno niente."""
            f()
            for _ in range(500):  # anche una cartella che arriva dopo 2,5 s (ZF_LETTURA_LENTA), con margine
                if "menu chiuso" in registro_righe(registro):
                    return True
                time.sleep(0.01)
            return False

        def azzera():
            registro_azzera(registro)

        def scegli(n):
            """La voce n del menu aperto da tastiera; a menu chiuso i tasti muovono il cursore e aprono (finto).
            Si parte da Inizio: con i messaggi mandati l'evidenziazione a volte si azzera (nessun mouse vero
            sopra)."""
            w.tasto(HOME)
            for _ in range(n):
                w.tasto(DOWN)
            w.tasto(ENTER)
            time.sleep(0.8)

        def su_zz():
            ripristina(); azzera(); w.vuota(); w.tasto(END); w.tasto(APPS); time.sleep(0.3)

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
        ripristina(); w.vuota()
        rif = {}
        for t in ("zz", "file"):
            w.vuota(); w.testo(t); rif[t] = w.vedi(CAMPO)
        w.vuota()
        rif[""] = w.vedi(CAMPO)

        def aperto(t):
            """True: il menu era aperto (Esc chiude lui e il filtro resta)."""
            w.tasto(ESC)
            campo = w.resta(CAMPO)  # a menu aperto il campo non cambia: una foto presa prima di Esc passerebbe a torto
            if campo not in (rif[t], rif[""]):
                raise SystemExit("il campo non è né col filtro né vuoto")
            return campo == rif[t]

        w.vuota(); w.testo("zz"); w.tasto(APPS)
        cambia(lambda: (os.remove(p("zz.txt")), os.mkdir(p("zz.txt"))))
        ok("il file diventato una cartella con lo stesso nome: il menu si chiude", not aperto("zz"))

        ripristina(); w.vuota(); w.testo("file"); w.destro(400, 700)
        cambia(lambda: open(p("file-09.txt"), "w").close())
        ok("menu dello sfondo, file nuovi nella cartella: resta", aperto("file"))

        # Annulla: una rinomina che finisce a menu aperto cambia ciò che Annulla disferebbe
        ripristina(); w.vuota(); w.tasto(END); w.tasto(F2); time.sleep(0.3); w.testo("zy"); w.tasto(ENTER); time.sleep(1.8)
        ok("finti: la prima rinomina è fatta", os.path.exists(p("zy.txt")))
        w.tasto(F2); time.sleep(0.3); w.testo("lento"); w.tasto(ENTER); w.testo("file"); w.destro(400, 700)
        w.aspetta_letti()  # il menu dev'essere già aperto, o la guardia è vera comunque
        aperto_prima = not os.path.exists(p("lento.txt"))
        time.sleep(4.0)
        ok("menu dello sfondo, un'operazione finisce (Annulla cambia): si chiude",
           aperto_prima and os.path.exists(p("lento.txt")) and not aperto("file"))

        # il tasto Menu ancora giù quando il menu si chiude: al rilascio non si riapre
        su_zz(); w.tasto(ESC)
        base = lp_tasto(APPS)
        open(tenuto, "w").close()
        w.post(0x100, APPS, base)
        time.sleep(0.4)
        cambia(lambda: os.rename(p("zz.txt"), p("zq.txt")))
        w.post(0x101, APPS, base | 0xC0000000)
        w.post(0x7B, w.h, -1)  # il WM_CONTEXTMENU del rilascio
        time.sleep(0.5)
        os.remove(tenuto)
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
        base_del = lp_tasto(DEL, True)
        w.post(0x100, DEL, base_del); time.sleep(0.8)
        w.post(0x100, DEL, base_del | 1 << 30); w.post(0x101, DEL, base_del | 0xC0000000); time.sleep(0.5)
        ok("il Canc premuto nell'attimo e tenuto non agisce nemmeno dopo (%s)" % ", ".join(agite()), chiuso and agite() == [])
        su_zz(); w.tasto(ESC); w.tasto(DEL); time.sleep(0.5)
        ok("chiuso da chi lo usa: Canc agisce subito (%s)" % ", ".join(agite()), agite() == ["cestino zz.txt"])
        # la cartella del menu sparita: si risale, e il cursore è su un'altra voce della cartella sopra
        ripristina(); os.mkdir(p("vuota")); time.sleep(1.5); w.vuota()
        w.tasto(END); w.tasto(HOME); w.testo("vuota"); w.tasto(ENTER); time.sleep(1.5)
        w.destro(400, 700); azzera()
        chiuso_da_se(lambda: os.rmdir(p("vuota"))); w.tasto(DEL); time.sleep(0.5)
        ok("la cartella sparita a menu aperto: Canc subito dopo non fa niente (%s)" % ", ".join(agite()), agite() == [])
        time.sleep(1.0)

        # un Invio già giù quando il menu si chiude da sé: la sua prima ripetizione arriva dopo l'attimo (ritardo
        # della tastiera) e non agisce
        su_zz()
        base_invio = lp_tasto(ENTER)
        with w.premuti([ENTER]):
            chiuso = chiuso_da_se(rinomina)
            time.sleep(0.8)
            w.post(0x100, ENTER, base_invio | 1 << 30); w.post(0x101, ENTER, base_invio | 0xC0000000); time.sleep(0.5)
        ok("Invio già giù alla chiusura: la ripetizione non apre niente (%s)" % ", ".join(agite()), chiuso and agite() == [])

        # la lista dell'anteprima (cursore della lista su "sotto", tasti all'anteprima, cursore su yx.txt)
        def su_anteprima():
            ripristina(); azzera(); w.vuota(); w.tasto(DOWN); w.tasto(DOWN); time.sleep(1.0)
            w.tasto(TAB); w.tasto(END); w.tasto(APPS); time.sleep(0.3)

        su_anteprima(); cambia(lambda: open(p("sotto", "aaa.txt"), "w").close()); scegli(CESTINO)
        ok("anteprima, altri file cambiati: resta, nel Cestino yx.txt (%s)" % ", ".join(righe()), righe() == ["cestino yx.txt"])
        w.tasto(TAB)
        su_anteprima(); cambia(lambda: os.rename(p("sotto", "yx.txt"), p("sotto", "yz.txt"))); scegli(CESTINO)
        ok("anteprima, la voce rinominata da fuori: si chiude (%s)" % ", ".join(righe()), righe() == [])
        w.tasto(TAB)

        # la finestra del confronto: la voce "solo qui" che prende un corrispondente di fronte, con "Copia →" nel menu
        ripristina(); azzera(); w.vuota(); w.con([SHIFT], DOWN); w.tasto(APPS); w.tasto(DOWN); w.tasto(ENTER)
        principale = w.h
        cmp = w.altra_finestra({principale})
        ok("si apre la finestra del confronto", cmp)
        if cmp:
            time.sleep(1.0)
            in_fondo(cmp)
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
        w = Finestra()
        try:
            w.apri(os.path.abspath(exe), RADICE)
        finally:
            del os.environ["ZF_LETTURA_LENTA"]
        time.sleep(3.0)
        w.vuota(); w.tasto(DOWN); w.tasto(DOWN); time.sleep(3.0)  # su "sotto", e la sua anteprima letta
        azzera(); w.tasto(ENTER); w.tasto(APPS)
        chiuso = chiuso_da_se(lambda: None); w.tasto(DEL); time.sleep(0.8)
        ok("la cartella arriva a menu aperto: Canc subito dopo non fa niente (%s)" % ", ".join(agite()),
           chiuso and agite() == [])
        # all'arrivo si chiude da sé anche un menu che non è dei file (qui quello delle colonne): il Canc mandato
        # per lui non va alla lista nuova
        w.con([ALT], UP); time.sleep(3.5)  # Alt+↑: di nuovo sopra, il cursore su "sotto"
        azzera(); w.tasto(ENTER); w.destro(400, 84)
        chiuso = chiuso_da_se(lambda: None); w.tasto(DEL); time.sleep(0.8)
        ok("la cartella arriva col menu delle colonne aperto: Canc subito dopo non fa niente (%s)" % ", ".join(agite()),
           chiuso and agite() == [])
        # la lettura di un riquadro non attivo non cambia i file del menu di quello attivo: il menu resta
        w.con([ALT], UP); time.sleep(3.5)
        w.con([ALT, SHIFT], RIGHT); time.sleep(3.5)  # divide a destra: attivo il riquadro nuovo
        w.tasto(HOME); w.tasto(DOWN); w.tasto(DOWN); time.sleep(3.0)
        w.tasto(ENTER); w.tasto(F6); w.tasto(END); azzera(); w.tasto(APPS)
        time.sleep(3.5)
        scegli(CESTINO)
        ok("la lettura arriva nell'altro riquadro: il menu resta (%s)" % ", ".join(agite()), agite() == ["cestino zz.txt"])
    finally:
        w.chiudi()
        rimetti_dati()
    esiti.chiudi()


main()
