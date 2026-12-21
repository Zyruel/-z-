# [z]f — prova a schermo del confronto tra due cartelle collegate (prompt 145): stato di ogni voce,
# colonna Stato, tinta di riga. Senza lo strumento dello schermo: messaggi alla finestra (finestre-prova.py).
# Uso:  python -I prove\confronto-prova.py <prova> [--forza]
#   stato     due cartelle finte (a e b, con uguale, dimensione e data diverse, solo da una parte, una
#             sottocartella in tutte e due): finestra divisa, Alt+L, Alt+C. Foto di tutta la finestra
#             (ZF_PNG-stato.png) con la colonna Stato e la tinta. Poi Alt+C spegne: la colonna e la tinta
#             spariscono; riaccesa e a un cambiamento sul disco (un file nuovo in b) lo stato si rifà senza
#             che si tocchi niente
#   scioglie  il confronto se ne va col collegamento (Alt+L spegne tutti e due)
#   Le altre (menu, allineate, schede, misura, misura-vista, vuote, gesti, gruppi, scorri): l'elenco PROVE in fondo,
#   con in testa a ognuna che cosa prova e le coordinate che usa (`gesti` e `gruppi` fermano la prova se la
#   finestra non è larga 2552 px a 96 DPI; le altre no, e alcune scrivono «a 175%»: non rimisurato:
#   docs/z-f/da-sistemare.md)
# Regole di finestre-prova.py: PC fermo da 20 s, solo z-f-dev, chiusura per PID/HWND, dati salvati e rimessi.
# A fine prova le righe nuove del registro (build\z-f-log.txt).
import os, runpy, shutil, sys, time
sys.stdout.reconfigure(encoding="utf-8")
sys.stderr.reconfigure(encoding="utf-8")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
Z = runpy.run_path(os.path.join(ROOT, "prove", "finestre-prova.py"))
Prova, Ferma, esito = Z["Prova"], Z["Ferma"], Z["esito"]
ALT, SHIFT = Z["ALT"], Z["SHIFT"]
VK_RETURN, VK_UP = Z["VK_RETURN"], Z["VK_UP"]
VK_RIGHT, VK_DOWN = 0x27, 0x28
VK_END, VK_HOME = 0x23, 0x24
TEMP = Z["TEMP"]
PNG = os.environ.get("ZF_PNG", os.path.join(TEMP, "confronto"))


def scrivi(path, byte, n, t):
    """Un file di n byte, con la data di modifica t (secondi da epoch)"""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(byte * n)
    os.utime(path, (t, t))


def cartelle():
    """base\\a e base\\b: gli stessi nomi con qualche differenza. Dà base"""
    base = os.path.join(TEMP, "confronto-dati")
    t = time.time() - 86400 * 3
    for lato in ("a", "b"):
        d = os.path.join(base, lato)
        for n in os.listdir(d) if os.path.isdir(d) else []:
            q = os.path.join(d, n)
            if os.path.isfile(q): os.remove(q)
    scrivi(os.path.join(base, "a", "uguale.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "uguale.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "a", "dimensione.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "dimensione.txt"), b"x", 250, t)
    scrivi(os.path.join(base, "a", "data.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "data.txt"), b"x", 100, t + 600)
    scrivi(os.path.join(base, "a", "data-vicina.txt"), b"x", 100, t)
    scrivi(os.path.join(base, "b", "data-vicina.txt"), b"x", 100, t + 1)
    scrivi(os.path.join(base, "a", "solo-in-a.txt"), b"x", 10, t)
    scrivi(os.path.join(base, "b", "solo-in-b.txt"), b"x", 10, t)
    for lato in ("a", "b"):
        os.makedirs(os.path.join(base, lato, "sotto"), exist_ok=True)
    os.makedirs(os.path.join(base, "a", "solo-cartella-a"), exist_ok=True)
    return base


def porta_davanti(p, w):
    """Con il PC fermo da ore (main l'ha controllato) Windows non lascia attivare una finestra di un altro
    processo, e davanti resta l'app di Claude: p.davanti si fermerebbe. Qui la finestra va davanti senza
    mandare tasti a nessuno (SetForegroundWindow col thread di input dell'app che sta davanti)"""
    u, ct = Z["u"], Z["ctypes"]
    fg = u.GetForegroundWindow()
    if fg == w: return
    # Come _nostra_davanti, in un altro modo: prima si guarda che nessuno usi il PC (la finestra davanti non è nostra)
    if Z["libero_s"]() < Z["LIBERO_S"]:
        raise Ferma("davanti c'è un'altra finestra e il PC non è fermo da %d s: qualcuno lo usa" % Z["LIBERO_S"])
    t_fg = u.GetWindowThreadProcessId(fg, None)
    t_me = ct.windll.kernel32.GetCurrentThreadId()
    u.AttachThreadInput(t_me, t_fg, True)
    u.SetForegroundWindow(w)
    u.BringWindowToTop(w)
    u.AttachThreadInput(t_me, t_fg, False)
    time.sleep(0.4)


def ferma_se_altre_coordinate(w, nome):
    """Le prove `gesti` e `gruppi` hanno le coordinate di una finestra larga 2552 px (l'area di lavoro di 2560 px
    meno 8, come `Prova.posa`) a 96 DPI, con la scala dell'interfaccia di sempre: la riga i sta a 111 + 26 i
    (misurato il 19/12/2026 in una foto a 96 DPI). Con un'altra scala (il monitor a 175%, ZF_SCALA) o un'altra
    misura i clic cadono su altre righe e la prova passerebbe lo stesso (le foto sono da guardare). Qui si ferma,
    dicendo che cosa non va (prompt 155)"""
    u, ct, W = Z["u"], Z["ctypes"], Z["W"]
    u.GetDpiForWindow.argtypes = [W.HWND]
    dpi = u.GetDpiForWindow(w)
    r = W.RECT()
    u.GetWindowRect(w, ct.byref(r))
    if os.environ.get("ZF_SCALA") or dpi != 96 or abs((r.right - r.left) - 2552) > 8:
        raise Ferma("%s: le coordinate sono di una finestra larga 2552 px a 96 DPI e senza ZF_SCALA; questa è a %d DPI, larga %d px%s"
                    % (nome, dpi, r.right - r.left, ", con ZF_SCALA" if os.environ.get("ZF_SCALA") else ""))


def due_riquadri(p, base):
    """Una finestra con due riquadri affiancati, il sinistro in base\\a e il destro in base\\b, collegati.
    Dà la finestra"""
    Z["imposta_dati"]("anteprima=0")
    scala = os.environ.get("ZF_SCALA")   # per esempio 1: la prova a 100% (--scala di core/avvio.cpp)
    w = p.avvia(os.path.join(base, "a"), principale=True, altri=(["--scala=" + scala] if scala else []))
    p.posa(w, 0, 1)
    porta_davanti(p, w)
    p.davanti(w)
    time.sleep(0.3)
    p.tasto(VK_RIGHT, ALT, SHIFT)   # Dividi a destra: il riquadro nuovo, attivo, è in base\a
    time.sleep(0.8)
    p.tasto(VK_UP, ALT)             # su in base: il cursore è su "a"
    time.sleep(0.8)
    p.tasto(VK_DOWN)                # "b"
    p.tasto(VK_RETURN)
    time.sleep(1.2)
    p.tasto(ord("L"), ALT)          # collega: radici base\a e base\b
    time.sleep(0.6)
    return w


def prova_stato(p, args):
    base = cartelle()
    w = due_riquadri(p, base)
    p.png(w, PNG + "-stato-prima.png")
    p.tasto(ord("C"), ALT)          # Confronta
    time.sleep(1.5)
    f1 = p.png(w, PNG + "-stato.png")
    ok = esito("foto con il confronto acceso (da guardare: " + PNG + "-stato.png)", bool(f1))
    p.tasto(ord("C"), ALT)          # spento
    time.sleep(0.8)
    p.png(w, PNG + "-stato-spento.png")
    p.tasto(ord("C"), ALT)          # di nuovo acceso
    time.sleep(1.2)
    scrivi(os.path.join(base, "b", "arrivato-ora.txt"), b"x", 5, time.time())
    time.sleep(3)                   # l'osservatore rilegge b: lo stato si rifà
    p.png(w, PNG + "-stato-dopo.png")
    return ok


def prova_scioglie(p, args):
    base = cartelle()
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(1.2)
    p.tasto(ord("L"), ALT)          # scollega: il confronto se ne va con il collegamento
    time.sleep(1)
    p.png(w, PNG + "-scioglie.png")
    return esito("foto dopo lo scollegamento (da guardare: " + PNG + "-scioglie.png)", True)


def clic_destro(p, x, y):
    """Un clic destro vero in (x, y) dello schermo (p.clic è solo sinistro)"""
    p._nostra_davanti()
    if not p.sotto_mouse(x, y):
        raise Ferma("il punto %s non è su una finestra della prova" % ((x, y),))
    p._mouse(0, x, y)
    time.sleep(0.2)
    p._mouse(0x0008)   # tasto destro giù
    time.sleep(0.05)
    p._mouse(0x0010)   # e su
    time.sleep(0.6)


def prova_menu(p, args):
    """Con il confronto acceso: il clic sul titolo Stato ordina (le differenze prima), il tasto destro
    sull'intestazione mostra Stato spuntata e spenta, e passando sull'intestazione compare l'imbuto del
    filtro. Le foto sono da guardare. Le coordinate sono quelle di una finestra a tutto schermo a 175%
    (foto di 2552 px): se la finestra è altrove si cambiano qui"""
    base = cartelle()
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    stato = (2437, 85)              # il titolo Stato del riquadro destro (attivo)
    p.clic(sx + stato[0], sy + stato[1])
    time.sleep(0.8)
    p.png(w, PNG + "-menu-ordine.png")
    clic_destro(p, sx + 2100, sy + 85)
    p.png(w, PNG + "-menu-colonne.png")
    p.clic(sx + 2187, sy + 295)     # "Raggruppa per…": il menu dei gruppi, con Stato tra le colonne
    p.png(w, PNG + "-menu-gruppi.png")
    p.tasto(0x1B)                   # Esc chiude il menu
    time.sleep(0.4)
    p.clic(sx + 2473, sy + 85)      # l'imbuto di Stato: i valori col conteggio
    p.png(w, PNG + "-menu-imbuto.png")
    p.tasto(0x1B)
    time.sleep(0.4)
    # Raggruppa per Stato: tasto destro sull'intestazione, "Raggruppa per…", "Stato"
    clic_destro(p, sx + 2100, sy + 85)
    p.clic(sx + 2187, sy + 295)
    p.clic(sx + 2153, sy + 233)
    p.png(w, PNG + "-menu-per-gruppi.png")
    # E il filtro "solo differenze": l'imbuto, "Diversi" (il menu del filtro resta aperto a ogni scelta)
    p.clic(sx + 2473, sy + 85)
    p.clic(sx + 2372, sy + 142)
    p.clic(sx + 2377, sy + 168)
    p.tasto(0x1B)
    time.sleep(0.4)
    p.png(w, PNG + "-menu-solo-differenze.png")
    # Una rilettura col filtro acceso: la lista non si svuota (lo stato di prima resta fino al nuovo) e
    # il cursore resta dov'era; il file nuovo compare tra i «solo qui»
    scrivi(os.path.join(base, "b", "arrivato-ora.txt"), b"x", 5, time.time())
    time.sleep(3)
    p.png(w, PNG + "-menu-solo-differenze-dopo.png")
    return True


def prova_allineate(p, args):
    """Le righe unite (prompt 146b): con il confronto acceso i due riquadri vanno in Dettagli e restano lì
    (Ctrl+Maiusc+3, Elenco, dà solo un avviso); ordine per Dimensione, cambio del riquadro attivo, filtro
    sul nome e gruppi per Stato; poi Alt+C spegne e la vista di prima torna. Le foto sono da guardare. Le
    coordinate sono quelle di una finestra a tutto schermo a 175% (foto di 2552 px)"""
    base = cartelle()
    w = due_riquadri(p, base)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    p.tasto(ord("3"), Z["CTRL"], SHIFT)         # Elenco: prima del confronto vale
    time.sleep(0.6)
    p.png(w, PNG + "-allineate-elenco.png")
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    p.png(w, PNG + "-allineate-acceso.png")      # tutti e due in Dettagli
    p.tasto(ord("3"), Z["CTRL"], SHIFT)         # con il confronto: solo l'avviso
    time.sleep(0.6)
    p.png(w, PNG + "-allineate-avviso.png")
    p.clic(sx + 2310, sy + 85)                   # il titolo Dimensione del riquadro destro (attivo)
    time.sleep(0.8)
    p.png(w, PNG + "-allineate-dimensione.png")
    p.clic(sx + 800, sy + 600)                   # il riquadro sinistro diventa quello attivo: le righe non si spostano
    time.sleep(0.8)
    p.png(w, PNG + "-allineate-sinistro.png")
    p.clic(sx + 350, sy + 979)                   # il campo del filtro in fondo: i nomi con "solo"
    p.scrivi("solo")
    time.sleep(0.8)
    p.png(w, PNG + "-allineate-filtro.png")
    p.tasto(0x1B)                                # Esc svuota il filtro
    time.sleep(0.6)
    p.tasto(ord("C"), ALT)                       # spento: la vista di prima (Elenco) torna
    time.sleep(1.0)
    p.png(w, PNG + "-allineate-spento.png")
    return True


def prova_schede(p, args):
    """Il confronto acceso e un cambio di scheda nel riquadro attivo: il collegamento si rompe e la scheda lasciata
    non deve restare in Dettagli con la mappa dei posti. Il riquadro destro sta in Elenco prima; Alt+C, Ctrl+T
    (scheda nuova, attiva), Ctrl+1 (la prima): torna in Elenco, senza righe vuote. Foto da guardare"""
    base = cartelle()
    w = due_riquadri(p, base)
    p.tasto(ord("3"), Z["CTRL"], SHIFT)         # Elenco, nel riquadro destro (attivo)
    time.sleep(0.6)
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    p.png(w, PNG + "-schede-acceso.png")
    p.tasto(ord("T"), Z["CTRL"])                # scheda nuova: il collegamento si rompe, il confronto si spegne
    time.sleep(1.2)
    p.png(w, PNG + "-schede-nuova.png")
    p.tasto(ord("1"), Z["CTRL"])                # la prima scheda del riquadro
    time.sleep(1.2)
    p.png(w, PNG + "-schede-prima.png")
    return True


def prova_misura(p, args):
    """Due cartelle da 100.000 voci (confronto-100k\\a e \\b: le crea lo script dello scratchpad del prompt
    145, ~110.000 in b): Alt+C e il pannello F12 con la riga «confronto» (thread, copia, voci). Foto da
    guardare; il tempo del thread si legge in F12, non qui"""
    base = os.path.join(TEMP, "confronto-100k")
    if not os.path.isdir(os.path.join(base, "a")) or not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(4)                   # le due letture di 100.000 voci
    p.tasto(ord("C"), ALT)
    time.sleep(2.5)
    p.tasto(0x7B)                   # F12
    time.sleep(1.0)
    p.png(w, PNG + "-misura.png")
    p.tasto(ord("C"), ALT)          # spento e riacceso: una seconda misura
    time.sleep(1.0)
    p.tasto(ord("C"), ALT)
    time.sleep(2.5)
    p.png(w, PNG + "-misura2.png")
    return True


def prova_misura_vista(p, args):
    """Il costo della vista allineata (prompt 146b) con 100.000 voci per lato: dopo Alt+C, F12 e una foto per
    ogni cambio (la riga «vista allineata» di F12 dà ms e righe dell'ultima ricostruzione): il titolo Nome
    del riquadro destro (si inverte), il titolo Dimensione, il cambio di riquadro attivo (clic a sinistra),
    il filtro sul nome. Le foto sono da guardare; il registro non deve avere «vista allineata lenta»"""
    base = os.path.join(TEMP, "confronto-100k")
    if not os.path.isdir(os.path.join(base, "a")) or not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(4)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    p.tasto(ord("C"), ALT)
    time.sleep(3)
    p.tasto(0x7B)                                # F12
    time.sleep(1.0)
    p.png(w, PNG + "-vista-0-acceso.png")
    p.clic(sx + 1456, sy + 85)                   # Nome del riquadro destro: si inverte
    time.sleep(1.5)
    p.png(w, PNG + "-vista-1-nome.png")
    p.clic(sx + 2310, sy + 85)                   # Dimensione
    time.sleep(1.5)
    p.png(w, PNG + "-vista-2-dimensione.png")
    p.clic(sx + 800, sy + 400)                   # il riquadro sinistro diventa attivo: le righe non si spostano
    time.sleep(1.5)
    p.png(w, PNG + "-vista-3-cambio.png")
    p.clic(sx + 350, sy + 979)
    p.scrivi("9999")
    time.sleep(1.5)
    p.png(w, PNG + "-vista-4-filtro.png")
    return True


def prova_misura_filtro_stato(p, args):
    """Il costo del menu del filtro di Stato con 100.000 voci per lato (prompt 153): dopo Alt+C e F12, l'imbuto di Stato
    del riquadro destro (la riga «menu filtro» di F12 dà i ms). Le foto sono da guardare; senza «menu del filtro lento»
    nel registro"""
    base = os.path.join(TEMP, "confronto-100k")
    if not os.path.isdir(os.path.join(base, "a")) or not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(4)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    p.tasto(ord("C"), ALT)
    time.sleep(3)
    p.tasto(0x7B)                                # F12
    time.sleep(1.0)
    for i in range(3):                           # tre aperture: la prima è fredda
        p.clic(sx + 2443, sy + 85)               # l'imbuto di Stato (senza segno d'ordine)
        time.sleep(1.0)
        p.png(w, PNG + "-filtro-stato-%d.png" % i)
        p.tasto(0x1B)
        time.sleep(0.5)
    return True


def prova_misura_scorri(p, args):
    """Lo scorrimento comune con 100.000 voci per lato e le righe vuote (prompt 146c): dopo Alt+C e F12, la rotellina
    nel riquadro destro (attivo) e nel sinistro, Pag↓ ripetuto, Fine e Home. In F12 si legge il frame (mediana,
    90%, 99%) di quello scorrimento; il registro a fine prova dà i percentili. Foto da guardare"""
    base = os.path.join(TEMP, "confronto-100k")
    if not os.path.isdir(os.path.join(base, "a")) or not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    time.sleep(4)
    p.tasto(ord("C"), ALT)
    time.sleep(3)
    p.tasto(0x7B)                                # F12
    time.sleep(1.0)
    for i in range(10):
        rotella_in(p, w, 0.75, 0.5, -10)         # destro, attivo
    for i in range(10):
        rotella_in(p, w, 0.25, 0.5, -10)         # sinistro, non attivo
    p.png(w, PNG + "-scorri-1-rotella.png")
    for i in range(30):
        p.tasto(0x22)                            # Pag↓
    time.sleep(0.8)
    p.png(w, PNG + "-scorri-2-pagina.png")
    p.tasto(VK_END)
    time.sleep(1.0)
    p.png(w, PNG + "-scorri-3-fine.png")
    p.tasto(VK_HOME)
    time.sleep(1.0)
    p.png(w, PNG + "-scorri-4-inizio.png")
    return True


def cartelle_lunghe(n=120):
    """base\\a e base\\b con n nomi f000…: i multipli di 3 solo in a, quelli di 3k+1 solo in b, gli altri in tutte
    e due (uguali): righe vuote alternate nei due riquadri, abbastanza da far scorrere. Una sottocartella in
    tutte e due. Dà base"""
    base = os.path.join(TEMP, "confronto-lunghe")
    t = time.time() - 86400 * 3
    for lato in ("a", "b"):
        d = os.path.join(base, lato)
        if os.path.isdir(d):
            for nome in os.listdir(d):
                q = os.path.join(d, nome)
                if os.path.isfile(q): os.remove(q)
        os.makedirs(os.path.join(d, "sotto"), exist_ok=True)
    for i in range(n):
        nome = "f%03d.txt" % i
        if i % 3 != 1: scrivi(os.path.join(base, "a", nome), b"x", 100 + i, t)
        if i % 3 != 0: scrivi(os.path.join(base, "b", nome), b"x", 100 + i, t)
    return base


def rotella_in(p, w, fx, fy, scatti):
    """Una rotellina (WM_MOUSEWHEEL, senza mouse vero) sul punto della finestra a frazione fx, fy della sua area
    interna: nel riquadro sinistro fx 0.25, nel destro 0.75"""
    r = Z["W"].RECT(); Z["u"].GetClientRect(w, Z["ctypes"].byref(r))
    o = Z["W"].POINT(0, 0); Z["u"].ClientToScreen(w, Z["ctypes"].byref(o))
    x, y = o.x + int(r.right * fx), o.y + int(r.bottom * fy)
    Z["u"].PostMessageW(w, 0x020A, (Z["ctypes"].c_uint16(scatti * 120).value << 16), (y << 16) | (x & 0xFFFF))
    time.sleep(0.8)


def prova_vuote(p, args):
    """Righe vuote «manca» e scorrimento comune (prompt 146c): due cartelle con nomi alternati, Alt+C, foto; la
    rotellina nel riquadro destro (attivo) e poi nel sinistro (non attivo), Pag↓, Fine, Home. Le foto sono da
    guardare: i due riquadri stanno sempre alla stessa riga (a 175%, come le altre prove di questo file)"""
    base = cartelle_lunghe()
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    p.png(w, PNG + "-vuote-0.png")
    rotella_in(p, w, 0.75, 0.5, -5)              # destro, attivo: giù di 5 scatti
    p.png(w, PNG + "-vuote-1-rotella-destro.png")
    rotella_in(p, w, 0.25, 0.5, -5)              # sinistro, non attivo: scorre anche lui (e l'altro con lui)
    p.png(w, PNG + "-vuote-2-rotella-sinistro.png")
    p.tasto(0x22)                                # Pag↓
    time.sleep(0.8)
    p.png(w, PNG + "-vuote-3-pagina.png")
    p.tasto(VK_END)
    time.sleep(0.8)
    p.png(w, PNG + "-vuote-4-fine.png")
    p.tasto(VK_HOME)
    time.sleep(0.8)
    p.png(w, PNG + "-vuote-5-inizio.png")
    return True


def raggruppa_stato(p, sx, sy, x):
    """Tasto destro sull'intestazione del riquadro che ha la sua colonna Stato verso x (schermo, relativo alla
    finestra), «Raggruppa per…», «Stato»: gli scarti dal punto del clic sono quelli di prova_menu"""
    clic_destro(p, sx + x, sy + 85)
    p.clic(sx + x + 87, sy + 295)
    p.clic(sx + x + 53, sy + 233)
    time.sleep(1.0)


def prova_seguente(p, args):
    """I due riquadri hanno lo stesso stato (prompt 153, punti 1 e 3; 163: ordine, filtri e gruppi sono della coppia).
    1. il menu del filtro di Stato conta le righe; 2. l'intestazione di tutti e due i riquadri ha i segni dell'ordine
    (Stato ↑ anche a sinistra); 3. un gruppo per Stato ha il nome in tutti e due («Solo a sinistra · 3», non «· 3»); 4. il clic
    su un titolo di gruppo dell'altro riquadro. Coordinate di una
    finestra a tutto schermo a 175% (foto di 2552 px); le foto sono da guardare (PNG-seguente-*.png)"""
    base = cartelle()
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    p.clic(sx + 2443, sy + 85)      # l'imbuto di Stato del riquadro destro (attivo)
    time.sleep(0.8)
    p.png(w, PNG + "-seguente-1-imbuto.png")
    p.clic(sx + 2347, sy + 168)     # «Solo qui» (oggi «Solo a sinistra» e «Solo a destra»: coordinate e conteggi da rivedere): tre righe (le due vuote a destra comprese), il menu resta aperto
    time.sleep(0.8)
    p.png(w, PNG + "-seguente-1b-solo-qui.png")
    p.clic(sx + 2340, sy + 116)     # «Tutti» toglie il filtro
    time.sleep(0.5)
    p.tasto(0x1B)
    time.sleep(0.4)
    p.clic(sx + 2420, sy + 85)      # il titolo Stato: ordina tutti e due
    time.sleep(0.8)
    p.png(w, PNG + "-seguente-2-testata.png")
    raggruppa_stato(p, sx, sy, 2100)
    p.png(w, PNG + "-seguente-3-gruppi.png")
    p.clic(sx + 700, sy + 111)      # l'intestazione del primo gruppo nel riquadro sinistro, non attivo
    time.sleep(0.8)
    p.png(w, PNG + "-seguente-4-clic-gruppo.png")
    return True


def prova_cursore(p, args):
    """Il cursore che segue il cambio di riquadro (prompt 153, punto 2): tutti e due i riquadri per Stato; il cursore
    del destro su «solo-in-b» (a sinistra, dopo F6, la riga di fronte è vuota): passando a sinistra con F6
    va alla voce dello stesso gruppo («solo-in-a.txt», una riga sopra), non a «sotto» oltre l'intestazione del gruppo
    dopo (a pari distanza vinceva la successiva); poi Maiusc+freccia giù parte da lì, non dalla voce su cui si era
    cliccato prima a sinistra. In fondo, col mouse l'ancora resta dov'era: un Maiusc+clic in un riquadro non attivo
    estende da data.txt (foto 4: 3 selezionati, non 2). Coordinate come in prova_seguente (175%, tutto schermo)"""
    base = cartelle()
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    raggruppa_stato(p, sx, sy, 2100)            # destro (attivo): i gruppi sono della coppia, anche il sinistro li ha
    p.tasto(0x75)                               # F6: a sinistra
    time.sleep(0.8)
    p.clic(sx + 320, sy + 137)                  # una voce di sinistra: l'ancora è lì (data.txt)
    time.sleep(0.5)
    p.tasto(0x75)                               # F6: a destra
    time.sleep(0.8)
    p.clic(sx + 1480, sy + 223)                 # «solo-in-b.txt»: a destra le voci vengono prima delle righe vuote
    time.sleep(0.6)
    p.png(w, PNG + "-cursore-1-destro.png")
    p.tasto(0x75)                               # F6: a sinistra, il cursore segue
    time.sleep(0.8)
    p.png(w, PNG + "-cursore-2-sinistro.png")
    p.tasto(VK_DOWN, SHIFT)
    time.sleep(0.6)
    p.png(w, PNG + "-cursore-3-maiusc-giu.png")
    # Col mouse l'ancora non si sposta con l'attivazione: Maiusc+clic in un riquadro non attivo estende da dove si era
    # cliccato lì prima (data.txt), non dalla voce che il cursore ha trovato passando
    p.clic(sx + 320, sy + 137)                  # data.txt a sinistra: l'ancora è lì
    time.sleep(0.5)
    p.tasto(0x75)                               # F6: a destra (il cursore a sinistra resta su data.txt)
    time.sleep(0.8)
    p.clic(sx + 320, sy + 223, (SHIFT,))        # Maiusc+clic a sinistra, che non è attivo: da data.txt a «solo-cartella-a», 3 voci
    time.sleep(0.6)
    p.png(w, PNG + "-cursore-4-maiusc-clic.png")
    return True


# Non si riusa png() di finestra-prova.py con runpy: ridichiara gli argtypes delle DLL di sistema già usate da
# finestre-prova.py e Prova.cattura va in OverflowError. Qui il PNG è scritto con zlib e struct
def png_grezzo(file, w, h, raw):
    """Un PNG dai pixel BGRA di Prova.cattura, senza librerie (zlib e struct)"""
    import struct, zlib
    righe = bytearray()
    for y in range(h):
        righe.append(0)
        riga = raw[y * w * 4:(y + 1) * w * 4]
        righe += bytes(b for i in range(0, len(riga), 4) for b in (riga[i + 2], riga[i + 1], riga[i]))
    def chunk(t, d):
        c = struct.pack(">I", len(d)) + t + d
        return c + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(file, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(righe), 1)) + chunk(b"IEND", b""))


def prova_rilettura(p, args):
    """Lo sfarfallio alla rilettura (prompt 153, punto 4): con il confronto acceso un file nuovo (e poi tolto) in b fa
    rileggere la cartella; fra la lista nuova e l'esito del confronto un riquadro è nella vista normale (senza righe
    vuote) e l'altro in quella allineata? Un fotogramma solo, che la foto non prende: lo dice il registro della build
    di prova («confronto: fotogramma senza righe», cmpFrameCheck), ed è l'esito della prova (True se nessuna riga
    nuova dopo l'avvio del confronto). Con «100k» le cartelle sono confronto-100k\\a e \\b, dove il fotogramma c'era
    a ogni rilettura. In più si fotografa lo schermo di continuo (Prova.cattura, circa ogni 30 ms) per 2 s dopo ogni
    modifica e si salvano in PNG-rilettura-N-K.png i fotogrammi diversi da quello di prima e da quello di dopo: sono
    da guardare, non decidono (la colonna Stato «in calcolo» di una cartella ne dà uno anche senza sfarfallio)"""
    grande = "100k" in args   # confronto-100k\\a e \\b: la rilettura dura abbastanza perché una finestra intermedia si veda
    base = os.path.join(TEMP, "confronto-100k") if grande else cartelle()
    if grande and not os.path.isdir(os.path.join(base, "b")):
        raise Ferma("mancano %s\\a e \\b (100.000 file ognuna)" % base)
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(6.0 if grande else 2.0)
    r = Z["W"].RECT(); Z["u"].GetClientRect(w, Z["ctypes"].byref(r))
    W, H = r.right, r.bottom
    tot = 0
    segno = "fotogramma senza righe"
    prima_log = sum(segno in r for r in p.righe_registro())   # quelli dell'avvio del confronto non contano
    for giro in range(4 if grande else 6):
        nome = os.path.join(base, "b", "rilettura-%d.txt" % giro)
        prima = p.cattura(w)
        t0 = time.time()
        if giro % 2 == 0: scrivi(nome, b"x", 5, time.time())
        else: os.remove(os.path.join(base, "b", "rilettura-%d.txt" % (giro - 1)))
        visti = []
        while time.time() - t0 < 2.0:
            c = p.cattura(w)
            if not visti or c != visti[-1][1]: visti.append((time.time() - t0, c))
        dopo = visti[-1][1]
        # I fotogrammi tra il primo cambiamento e l'ultimo: quelli che non sono né prima né dopo
        mezzo = [(t, c) for t, c in visti if c != prima and c != dopo]
        print("giro %d: %d fotogrammi diversi, %d intermedi" % (giro, len(visti), len(mezzo)))
        for k, (t, c) in enumerate(mezzo):
            png_grezzo(PNG + "-rilettura-%d-%d.png" % (giro, k), W, H, c)
            print("   intermedio a %.0f ms" % (t * 1000))
        tot += len(mezzo)
        time.sleep(0.5)
    print("foto intermedie in tutto (da guardare):", tot)
    time.sleep(1.0)   # il registro lo scrive un thread
    senza = sum(segno in r for r in p.righe_registro()) - prima_log
    print("fotogrammi senza righe unite dopo l'avvio del confronto (registro): %d" % senza)
    return senza == 0


def prova_gesti(p, args):
    """I gesti accanto alle righe vuote (prompt 146c). Coordinate di una finestra larga 2552 px a 96 DPI, senza
    ZF_SCALA (altrimenti la prova si ferma: ferma_se_altre_coordinate): la riga i della lista sta a y = 111 + 26 i, il riquadro sinistro a x 300…1380, il destro
    a x 1440…2520. Comanda il riquadro attivo: le sue voci per prime, le righe che gli mancano in fondo (le vuote
    stanno dall'altra parte, e in coda). Le foto sono da guardare (PNG-gesti-*.png)"""
    base = cartelle_lunghe()
    w = due_riquadri(p, base)
    ferma_se_altre_coordinate(w, "gesti")
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    riga = lambda i: sy + 111 + 26 * i
    # 1. destro (attivo): f002 (riga 2) selezionata
    p.clic(sx + 1480, riga(2))
    p.png(w, PNG + "-gesti-1-destro.png")
    # 2. Fine: l'ultima voce (f119) e sotto le righe vuote di coda; un clic su una riga vuota non toglie la selezione
    p.tasto(VK_END)
    time.sleep(0.8)
    p.png(w, PNG + "-gesti-2-fine.png")
    p.clic(sx + 2000, riga(4))
    time.sleep(1.5)                                  # il mouse resta sulla riga vuota: niente hover né tooltip
    p.png(w, PNG + "-gesti-3-clic-vuota.png")
    # 3. il rettangolo parte da una riga vuota (4) e sale fino a f119 (0): la prende, come dal vuoto della lista
    p.trascina((sx + 2000, riga(4)), (sx + 2000, riga(0)))
    p.png(w, PNG + "-gesti-4-rettangolo.png")
    # 4. il tasto destro su una riga vuota: il menu della cartella
    clic_destro(p, sx + 2000, riga(4))
    p.png(w, PNG + "-gesti-5-destro-vuota.png")
    p.tasto(0x1B)
    time.sleep(0.4)
    # 5. Incolla: f001 (solo in b, riga 1) copiata dal destro e incollata nel sinistro (F6: il cursore va alla voce
    # più vicina); f001 diventa uguale
    p.tasto(VK_HOME)
    time.sleep(0.6)
    p.clic(sx + 1480, riga(1))
    p.tasto(ord("C"), Z["CTRL"])
    p.tasto(0x75)
    time.sleep(0.8)
    p.png(w, PNG + "-gesti-6-f6.png")
    p.tasto(ord("V"), Z["CTRL"])
    time.sleep(3)
    p.tasto(VK_HOME)
    time.sleep(0.8)
    p.png(w, PNG + "-gesti-7-incolla.png")
    # 6. trascinamento con Ctrl dal sinistro: f000 (riga 1, solo in a) sull'altro riquadro, sulla riga vuota
    # che le sta di fronte: la copia in b
    p.clic(sx + 320, riga(1))
    p.trascina((sx + 320, riga(1)), (sx + 2000, riga(1)), mod=(Z["CTRL"],))
    time.sleep(3)
    p.png(w, PNG + "-gesti-8-trascina.png")
    # 7. Canc sulla riga 2 del sinistro (dopo l'incolla è f001: sotto, f000, f001…): nel Cestino; a destra la riga
    # vuota; poi Ctrl+Z (il Cestino è quello vero: il file è finto, e il Ctrl+Z lo rimette)
    p.clic(sx + 320, riga(2))
    p.tasto(0x2E)
    time.sleep(2.5)
    p.png(w, PNG + "-gesti-9-canc.png")
    p.tasto(ord("Z"), Z["CTRL"])
    time.sleep(2.5)
    p.png(w, PNG + "-gesti-10-annulla.png")
    # 8. F2 sulla riga 3 del sinistro (f002): rinominata, la riga si sposta; poi Ctrl+Z
    p.clic(sx + 320, riga(3))
    p.tasto(0x71)
    time.sleep(0.5)
    p.scrivi("q")
    p.tasto(VK_RETURN)
    time.sleep(2.5)
    p.png(w, PNG + "-gesti-11-rinomina.png")
    p.tasto(ord("Z"), Z["CTRL"])
    time.sleep(2.5)
    # 9. scrivere "f09" filtra: le righe vuote seguono il filtro
    p.scrivi("f09")
    time.sleep(1.2)
    p.png(w, PNG + "-gesti-12-ricerca.png")
    p.tasto(0x1B)
    time.sleep(0.6)
    # 10. Invio su sotto (riga 0): i due riquadri entrano nella cartella
    p.tasto(VK_HOME)
    time.sleep(0.5)
    p.tasto(VK_RETURN)
    time.sleep(1.5)
    p.png(w, PNG + "-gesti-13-invio.png")
    return True


def prova_gruppi(p, args):
    """Gruppi per Stato con le righe vuote (prompt 146c): rotellina, Pag↓, Fine e Home nei gruppi. Le coordinate sono
    quelle di prova_menu (finestra larga 2552 px a 96 DPI: ferma_se_altre_coordinate); le foto sono da guardare"""
    base = cartelle_lunghe()
    w = due_riquadri(p, base)
    ferma_se_altre_coordinate(w, "gruppi")
    p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    clic_destro(p, sx + 2100, sy + 85)
    p.clic(sx + 2187, sy + 295)     # "Raggruppa per…"
    p.clic(sx + 2153, sy + 233)     # "Stato"
    time.sleep(1.0)
    p.png(w, PNG + "-gruppi-0-per-stato.png")
    rotella_in(p, w, 0.75, 0.5, -5)
    p.png(w, PNG + "-gruppi-1-rotella.png")
    p.tasto(0x22)
    time.sleep(0.8)
    p.png(w, PNG + "-gruppi-2-pagina.png")
    p.tasto(VK_END)
    time.sleep(0.8)
    p.png(w, PNG + "-gruppi-3-fine.png")
    p.tasto(VK_HOME)
    time.sleep(0.8)
    p.png(w, PNG + "-gruppi-4-inizio.png")
    return True


def cartelle_contenuto():
    """base\\a e base\\b per il confronto per contenuto e le cartelle con differenze (prompt 148). Dà base.
    Stato atteso per dimensione o data / per contenuto:
      uguale.bin       uguale / uguale          copia-data.bin    diverso / uguale (data +10 min, stessi byte)
      contenuto.bin    uguale / diverso (stessa dimensione e data, un byte cambiato)
      dimensione.bin   diverso / diverso        solo-in-a.txt, solo-in-b.txt   solo qui
      sotto-uguale     uguale / uguale          sotto-data        con differenze / uguale
      sotto-diversa    uguale / con differenze  sotto-manca       con differenze / con differenze"""
    base = os.path.join(TEMP, "confronto-contenuto-dati")
    for lato in ("a", "b"):
        d = os.path.join(base, lato)
        if os.path.isdir(d): shutil.rmtree(d)
    t = time.time() - 86400 * 3
    def due(rel, ba, bb, ta=t, tb=t):
        scrivi(os.path.join(base, "a", rel), ba, 5000, ta)
        scrivi(os.path.join(base, "b", rel), bb, 5000, tb)
    due("uguale.bin", b"x", b"x")
    due("copia-data.bin", b"x", b"x", t, t + 600)
    due("contenuto.bin", b"x", b"y")
    scrivi(os.path.join(base, "a", "dimensione.bin"), b"x", 5000, t)
    scrivi(os.path.join(base, "b", "dimensione.bin"), b"x", 5001, t)
    scrivi(os.path.join(base, "a", "solo-in-a.txt"), b"x", 10, t)
    scrivi(os.path.join(base, "b", "solo-in-b.txt"), b"x", 10, t)
    due(os.path.join("sotto-uguale", "1.bin"), b"x", b"x")
    due(os.path.join("sotto-uguale", "2.bin"), b"z", b"z")
    due(os.path.join("sotto-data", "1.bin"), b"x", b"x", t, t + 600)
    due(os.path.join("sotto-diversa", "1.bin"), b"x", b"x")
    due(os.path.join("sotto-diversa", "2.bin"), b"x", b"y")
    due(os.path.join("sotto-manca", "1.bin"), b"x", b"x")
    scrivi(os.path.join(base, "a", "sotto-manca", "2.bin"), b"x", 7, t)
    return base


def prova_contenuto(p, args, per_contenuto=True, rete=False):
    """Il confronto per contenuto (impostazione confronto_contenuto=1) o per dimensione e data (predefinito) con le
    cartelle con differenze. Foto subito (le righe «in calcolo» se si fa in tempo) e dopo 3 s con i risultati; con F12
    aperto anche la riga «contenuto e cartelle». Da guardare: gli stati attesi sono in cartelle_contenuto"""
    base = cartelle_contenuto()
    Z["imposta_dati"]("confronto_contenuto=" + ("1" if per_contenuto else "0"))
    # rete: le stesse cartelle da \\localhost\C$ (SMB sul PC): per [z]f sono di rete (slowPath), come una condivisione vera
    w = due_riquadri(p, ("\\\\localhost\\" + base[0] + "$" + base[2:]) if rete else base)
    tag = ("-rete" if rete else "") + ("-contenuto" if per_contenuto else "-differenze")
    p.tasto(ord("C"), ALT)
    time.sleep(0.15)
    p.png(w, PNG + tag + "-subito.png")
    time.sleep(3)
    p.png(w, PNG + tag + ".png")
    p.tasto(0x7B)                   # F12: i tempi, con la riga «contenuto e cartelle»
    time.sleep(0.8)
    p.png(w, PNG + tag + "-f12.png")
    p.tasto(0x7B)
    # Un file cambia sul disco: lo stato si rifà (la memoria degli esiti risparmia gli altri)
    scrivi(os.path.join(base, "b", "contenuto.bin"), b"x", 5000, time.time() - 86400 * 3)
    time.sleep(4)
    p.png(w, PNG + tag + "-dopo.png")
    return esito("foto " + tag + " (da guardare: " + PNG + tag + ".png)", True)


def prova_differenze(p, args):
    return prova_contenuto(p, args, False)


def prova_rete_contenuto(p, args):
    """Come «contenuto», ma da una condivisione (rete): la visita dentro le cartelle parte solo per contenuto"""
    return prova_contenuto(p, args, True, True)


def prova_rete_differenze(p, args):
    """Come «differenze», ma da una condivisione (rete): senza «per contenuto» le cartelle comuni dicono «non verificata»
    subito, senza visitarle (guardia delle unità lente, DESIGN §10)"""
    return prova_contenuto(p, args, False, True)


def prova_contenuto_grande(p, args):
    """10.000 file da 4 KB per lato, in 20 sottocartelle, con le date diverse e due soli contenuti diversi: per contenuto
    le 20 cartelle sono «in calcolo» e poi, a lotti, «uguale» o «con differenze»; F12 dà la riga «contenuto e cartelle».
    Con «ordina» (anche: contenuto-grande ordina) il titolo Stato si clicca subito: i lotti rifanno la vista e d07 e d17,
    «con differenze», finiscono in cima (coordinate di una finestra a tutto schermo a 175%)"""
    base = os.path.join(TEMP, "confronto-grande-dati")
    ordina = "ordina" in args
    args = [a for a in args if a != "ordina"]
    n = int(args[0]) if args else 10000
    if os.path.isdir(os.path.join(base, "a")) and len(os.listdir(os.path.join(base, "a"))) == 20 + 0:
        pass
    else:
        for lato in ("a", "b"):
            d = os.path.join(base, lato)
            if os.path.isdir(d): shutil.rmtree(d)
        t = time.time() - 86400 * 3
        for i in range(n):
            sub = "d%02d" % (i % 20)
            for lato, dt in (("a", 0), ("b", 600)):
                scrivi(os.path.join(base, lato, sub, "f%d.dat" % i), bytes([i % 251]) * 4096, 1, t + dt)
        for lato, byte in (("a", b"x"), ("b", b"y")):   # due diversi, stessa dimensione
            for i in (7, n - 3):
                scrivi(os.path.join(base, lato, "d%02d" % (i % 20), "f%d.dat" % i), byte, 4096, t)
    Z["imposta_dati"]("confronto_contenuto=1")
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    if ordina:
        time.sleep(0.4)
        r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
        p.clic(r.left + 2412, r.top + 85)   # il titolo Stato del riquadro destro (attivo)
    time.sleep(1.0)
    p.png(w, PNG + "-grande-1s.png")
    time.sleep(6)
    p.png(w, PNG + "-grande.png")
    p.tasto(0x7B)
    time.sleep(0.8)
    p.png(w, PNG + "-grande-f12.png")
    p.tasto(0x7B)
    return esito("foto con 10.000 file (da guardare: " + PNG + "-grande.png)", True)


def prova_menu_contenuto(p, args):
    """Il clic sulla voce «Confronta per contenuto» del menu delle schede (tasto destro sulla scheda del riquadro destro,
    coordinate di una finestra a tutto schermo a 175%): prima senza confronto (la spunta compare e l'avviso dice che
    deciderà dal contenuto), poi col confronto acceso (la voce si rifà da capo: copia-data.bin diventa «uguale»).
    Le foto sono da guardare"""
    base = cartelle_contenuto()
    Z["imposta_dati"]("confronto_contenuto=0")
    w = due_riquadri(p, base)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    scheda = (1510, 20)             # la scheda «b» del riquadro destro
    voce = args[0:2] if len(args) >= 2 else None
    clic_destro(p, sx + scheda[0], sy + scheda[1])
    p.png(w, PNG + "-menucont-aperto.png")
    if voce:
        p.clic(sx + int(voce[0]), sy + int(voce[1]))
        time.sleep(0.8)
        p.png(w, PNG + "-menucont-spento.png")
        p.tasto(ord("C"), ALT)
        time.sleep(2.5)
        p.png(w, PNG + "-menucont-acceso-differenze.png")
        clic_destro(p, sx + scheda[0], sy + scheda[1])
        p.clic(sx + int(voce[0]), sy + int(voce[1]))   # spunta tolta: «per contenuto» spento, il confronto si rifà
        time.sleep(2.5)
        p.png(w, PNG + "-menucont-tolto.png")
    return esito("foto del menu (da guardare: " + PNG + "-menucont-*.png)", True)


def prova_copia_differenze(p, args):
    """Copia → (Ctrl+Alt+→) con il confronto per contenuto acceso: una cartella «con differenze» (sotto-manca) o una riga
    ancora «in calcolo» non parte, e l'avviso lo dice (prompt 148). Prima si preme subito (con il thread che legge), poi,
    a risultati pronti, la sola cartella: le foto sono da guardare. Coordinate di una finestra a tutto schermo a 175%"""
    CTRL = Z["CTRL"]
    base = cartelle_contenuto()
    Z["imposta_dati"]("confronto_contenuto=1")
    w = due_riquadri(p, base)
    r = Z["W"].RECT(); Z["u"].GetWindowRect(w, Z["ctypes"].byref(r))
    sx, sy = r.left, r.top
    p.tasto(ord("C"), ALT)
    time.sleep(2.5)
    p.clic(sx + 330, sy + 163)              # sotto-manca nel riquadro sinistro (con differenze)
    time.sleep(0.4)
    p.tasto(0x27, CTRL, ALT)                # Ctrl+Alt+→
    time.sleep(0.5)
    p.png(w, PNG + "-copia-cartella.png")
    p.clic(sx + 330, sy + 215, (CTRL,))     # più contenuto.bin (diverso per contenuto): parte, e l'avviso dice che la cartella è saltata
    time.sleep(0.3)
    p.tasto(0x27, CTRL, ALT)
    time.sleep(0.9)
    p.png(w, PNG + "-copia-mista.png")
    return esito("foto (da guardare: " + PNG + "-copia-cartella.png: avviso sulle cartelle che non si uniscono; -copia-mista.png: «1 elemento copiato…; 1 saltata»)", True)


def prova_interrompi(p, args):
    """Il lavoro lungo smette quando la generazione cambia (prompt 148): con 100.000 file della stessa dimensione per lato
    (c100k, per contenuto) il thread di lettura e i suoi 7 compagni vivono per ~20 s; dopo 2 s si cambia generazione
    (args[0]: «spegni» = Alt+C, «su» = Alt+Su, i due riquadri collegati vanno nella cartella sopra) e si contano i thread
    del processo: devono tornare al numero di prima. Esito dai numeri"""
    base = os.path.join(TEMP, "c100k")
    if not os.path.isdir(os.path.join(base, "a")): return esito("mancano le cartelle " + base, False)
    modo = args[0] if args else "spegni"
    Z["imposta_dati"]("confronto_contenuto=1")
    w = due_riquadri(p, base)
    pid = Z["processi"]("z-f-dev.exe")[0]
    import subprocess
    def thread():
        o = subprocess.run(["powershell", "-NoProfile", "-Command", "(Get-Process -Id %d).Threads.Count" % pid], capture_output=True, text=True)
        return int(o.stdout.strip())
    prima = thread()
    p.tasto(ord("C"), ALT)
    time.sleep(2.0)
    durante = thread()
    if modo == "su": p.tasto(VK_UP, ALT)
    else: p.tasto(ord("C"), ALT)
    time.sleep(1.5)
    dopo = thread()
    print("thread: prima %d · durante la lettura %d · dopo %s %d" % (prima, durante, modo, dopo))
    p.tasto(0x7B)
    time.sleep(0.8)
    p.png(w, PNG + "-interrompi-f12.png")
    p.tasto(0x7B)
    return esito("thread dopo l'interruzione tornati a %d (prima %d, durante %d)" % (dopo, prima, durante), dopo <= prima + 1 and durante > prima + 4)


def prova_contenuto_100k(p, args):
    """100.000 file della stessa dimensione per lato (c100k\\a e \\b, date diverse: per contenuto sono tutti «in
    calcolo»), senza sottocartelle: quanto costa sul thread UI preparare i lavori (F12, riga «visita»: preparazione) e
    se l'interfaccia resta viva. Le cartelle le crea `python prove\\confronto-prova.py` no: uno script a parte
    (n file «file-con-nome-lungo-numero-NNNNNN.dat» da 64 byte, date a+0 e b+600 s) in TEMP\\c100k"""
    base = os.path.join(TEMP, "c100k")
    if not os.path.isdir(os.path.join(base, "a")): return esito("mancano le cartelle " + base, False)
    Z["imposta_dati"]("confronto_contenuto=1")
    w = due_riquadri(p, base)
    p.tasto(ord("C"), ALT)
    time.sleep(0.5)
    p.png(w, PNG + "-100k-subito.png")
    for i in range(6):               # l'interfaccia risponde mentre il thread legge: la rotellina scorre la lista
        p.tasto(0x22)                # Pag↓
        time.sleep(0.5)
    p.tasto(0x7B)
    time.sleep(0.8)
    p.png(w, PNG + "-100k-f12.png")
    p.tasto(0x7B)
    return esito("foto 100.000 file (da guardare: " + PNG + "-100k-f12.png)", True)


PROVE = {"misura-filtro-stato": prova_misura_filtro_stato, "rilettura": prova_rilettura, "cursore": prova_cursore, "seguente": prova_seguente, "copia-differenze": prova_copia_differenze, "interrompi": prova_interrompi, "menu-contenuto": prova_menu_contenuto, "contenuto-100k": prova_contenuto_100k, "rete-contenuto": prova_rete_contenuto, "rete-differenze": prova_rete_differenze, "contenuto-grande": prova_contenuto_grande, "contenuto": prova_contenuto, "differenze": prova_differenze, "scorri": prova_misura_scorri, "vuote": prova_vuote, "gesti": prova_gesti, "gruppi": prova_gruppi, "stato": prova_stato, "scioglie": prova_scioglie, "menu": prova_menu, "allineate": prova_allineate, "schede": prova_schede, "misura": prova_misura,
         "misura-vista": prova_misura_vista}


def main():
    args = sys.argv[1:]
    forza = "--forza" in args
    if forza: args.remove("--forza")
    if not args or args[0] not in PROVE:
        sys.exit("uso: confronto-prova.py %s [--forza]" % "|".join(PROVE))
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
    # Partenza pulita: vuoti, non tolti (l'AppData di una sessione di Claude può essere una vista sopra quella vera)
    os.makedirs(Z["DATI"], exist_ok=True)
    for n in ("schede.txt", "profili.txt"):
        with open(os.path.join(Z["DATI"], n), "w", encoding="utf-8", newline="") as t:
            t.write("")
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
