# [z]f — due scelte del prompt 186, a soli messaggi (niente mouse né tastiera veri, niente appunti, nessun file
# aperto col suo programma):
# - ordine per Destinazione: con le destinazioni che arrivano una alla volta (ZF_LNK_LENTO), la riga col cursore
#   che era in vista resta in vista; se non lo era, lo scorrimento non si muove (DESIGN §7, colonna Destinazione).
#   Il cursore mai mosso, nato sulla prima voce, non trattiene la lista, che resta in cima: anche tornandoci con
#   Indietro, e dopo una pressione annullata con Esc; aprire una voce o tornarci conta come averlo mosso, e tornando
#   in un altro ordine la voce si ritrova comunque (191). Il cursore mai mosso, con la sola voce selezionata, passa
#   alla prima voce in vista, anche a lista scorsa e dopo il solo filtro, non con più voci selezionate; Ctrl+Spazio,
#   F2, il tasto Menu e Maiusc+F10 contano come cursore mosso (194); lo stesso con una rilettura arrivata mentre
#   l'ordine aspettava un gesto, e col cursore mosso la rilettura che porta destinazioni non perde la sua riga; nella
#   finestra del confronto la regola vale nei due lati;
# - «Vai a»: uno zip ha la sua icona, non quella di una cartella (percorso scritto, preferito, recente);
# - avviata ridotta a icona e poi mostrata, la lista non è scorsa di una riga e il file di /select è in vista;
# - Canc, Ctrl+C, Ctrl+X, Maiusc+Canc e Invio non agiscono su voci fuori vista col cursore mai mosso (196): un lato
#   del confronto senza voci in vista, cursore e selezione su due righe dopo F6, il clic nel vuoto. Invio agisce
#   invece sulla voce selezionata anche scorsa fuori vista. Usa la
#   copia con appunti e Cestino finti di filtro-casella-prova.py, che qui scrive anche i comandi della shell (e non
#   elimina niente); con --exe questi casi non girano, perché la build data agirebbe sul Cestino vero;
# - la copia nella stessa cartella prende il cursore mai mosso anche se intanto l'ordine ha tolto la selezione o si è
#   premuto Canc senza niente da eliminare o si sono fatti gesti sulla selezione in un'altra cartella, non dopo un
#   clic nel vuoto o un rettangolo su righe vuote. Nella copia finta Incolla copia il file scritto in
#   incolla-finto.txt, dopo 6 s.
# Fa la sua cartella di prova (z-f-prova\destinazione), con i collegamenti creati da PowerShell; la finestra parte
# ridotta, va sotto le altre senza attivarsi e si chiude per PID. In «Vai a» non si preme mai Invio. Scrive
# impostazioni.txt e preferiti.txt di z-f-dev e li rimette; il resto (recenti) con dati-dev.sh:
#
#   bash prove/dati-dev.sh salva destinazione
#   python -I -X utf8 prove/destinazione-vaia-prova.py [--exe <file>] [--foto]
#   bash prove/dati-dev.sh rimetti destinazione
# Con --foto salva le foto dei casi falliti in build\destinazione-<numero>.png. Esce con 1 se un caso non torna.
import os, runpy, shutil, subprocess, sys, time

QUI = os.path.dirname(os.path.abspath(__file__))
P = runpy.run_path(os.path.join(QUI, "filtro-casella-prova.py"), run_name="filtro")
U, lp = P["U"], P["lp"]
ENTER, DOWN, HOME, ESC, LEFT = (P[n] for n in ("ENTER", "DOWN", "HOME", "ESC", "LEFT"))
UP = 38
RADICE = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "destinazione")
LINK = 60                         # collegamenti nella cartella "zzlk": il doppio di quelli che si vedono
LENTO = 150                       # ms in più per leggere ogni collegamento
FILA = (258, 98, 262, 860)        # il bordo sinistro delle righe: lì si vede lo sfondo della riga col cursore
RIGHE = (258, 98, 1376, 860)      # le righe intere (senza anteprima)
FONDO = (260, 98, 261, 860)       # accanto alla pillola: il fondo delle righe selezionate
FUORI = (700, 879)                # la barra di stato: col mouse lì nessuna riga è sotto il mouse
TESTA = (258, 72, 1376, 96)       # le intestazioni delle colonne
TESTA_DESTINAZIONE = (730, 84)    # quella di Destinazione
TESTA_NOME = (300, 84)            # quella di Nome
BARRA = (1379, 150)               # il cursore della barra di scorrimento, con la lista in cima
ICONA_VAI_A = (404, 122, 424, 141)  # l'icona della prima riga di «Vai a»
# Il collegamento "l00" punta al file che va per ultimo: è il primo a essere letto e finisce in fondo
PS_LINK = r"""
$r = $args[0]; $sh = New-Object -ComObject WScript.Shell
function Crea($dove, $nome, $a) { $l = $sh.CreateShortcut((Join-Path $dove "$nome.lnk")); $l.TargetPath = $a; $l.Save() }
Crea (Join-Path $r 'primi') 'uno' (Join-Path $r 't\a01.txt')
Crea (Join-Path $r 'zzlk') 'l00' (Join-Path $r 't\zz.txt')
1..%d | ForEach-Object { Crea (Join-Path $r 'zzlk') ('l{0:d2}' -f $_) (Join-Path $r ('t\a{0:d2}.txt' -f $_)) }
"""
# Nella copia finta, oltre a quelli di filtro-casella-prova.py: Copia, Taglia ed Elimina scrivono nel registro, e
# Elimina (Maiusc+Canc) si ferma lì, senza la shell che chiederebbe conferma ed eliminerebbe davvero
FINTI_DI_QUI = (
    ("app/z-f/shell.cpp", '    bool cut = !strcmp(verb, "cut");\n',
     '    for (uint32_t ei : items) fintiScrivi(L"shell", std::wstring(verb, verb + strlen(verb)) + L" " + A.cur->name(A.cur->e[ei]));\n'
     '    if (!strcmp(verb, "delete")) return;\n'
     '    bool cut = !strcmp(verb, "cut");\n'),
    # Incolla (Ctrl+V) senza gli appunti veri: il file il cui percorso sta nel file di ZF_FINTI_INCOLLA
    ("app/z-f/shell.cpp", "static bool clipHasFiles() {\n    return false;\n",
     'static bool clipHasFiles() {\n    return GetEnvironmentVariableW(L"ZF_FINTI_INCOLLA", nullptr, 0) != 0;\n'),
    ("app/z-f/fileops.cpp", '    if (FAILED(OleGetClipboard(&d)) || !d) return;\n    hdropPaths(d, j->src);\n',
     '    wchar_t fp[MAX_PATH], s[MAX_PATH] = {};\n'
     '    if (!GetEnvironmentVariableW(L"ZF_FINTI_INCOLLA", fp, MAX_PATH)) return;\n'
     '    if (FILE* f = _wfsopen(fp, L"r, ccs=UTF-8", 0x40)) { fgetws(s, MAX_PATH, f); fclose(f); }\n'
     '    if (!s[0]) return;\n'
     '    Sleep(6000);\n'
     '    j->src = { s };\n'
     '    runTransfer(j, false);\n'
     '    return;\n'
     '    hdropPaths(d, j->src);\n'),
)
DEL = 46


def prepara():
    shutil.rmtree(RADICE, ignore_errors=True)
    for d in ("primi", os.path.join("primi", "sotto1"), os.path.join("primi", "sotto2"), "zzlk", "t", "cartella", "corta"):
        os.makedirs(os.path.join(RADICE, d))
    for n in ["zz.txt"] + ["a%02d.txt" % i for i in range(1, LINK)]:
        open(os.path.join(RADICE, "t", n), "w").close()
    open(os.path.join(RADICE, "zzlk", "normale.txt"), "w").close()  # senza destinazione: resta in fondo
    for n in ("archivio.zip", "recente.zip"):
        open(os.path.join(RADICE, n), "wb").write(b"PK\x05\x06" + b"\0" * 18)  # uno zip vuoto
    ps = os.path.join(RADICE, "link.ps1")
    open(ps, "w", encoding="utf-8-sig").write(PS_LINK % (LINK - 1))
    subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps, RADICE], check=True,
                   capture_output=True)
    os.remove(ps)


def main():
    a = sys.argv[1:]
    finti = "--exe" not in a
    exe = P["compila_finti"](FINTI_DI_QUI) if finti else a[a.index("--exe") + 1]
    registro = os.path.join(os.path.dirname(os.path.abspath(exe)), "appunti-finti.txt")
    os.environ["ZF_FINTI_LOG"] = registro  # lo eredita la finestra di prova
    incolla = os.path.join(os.path.dirname(os.path.abspath(exe)), "incolla-finto.txt")
    if finti:
        os.environ["ZF_FINTI_INCOLLA"] = incolla
    foto = "--foto" in a
    prepara()
    dati = os.path.join(os.environ["APPDATA"], "z-f-dev")
    os.makedirs(dati, exist_ok=True)
    nuovi = {
        "impostazioni.txt": P["IMPOSTAZIONI"].replace("colonne=tipo", "colonne=destinazione,tipo")
                                             .replace("anteprima=1", "anteprima=0"),
        "preferiti.txt": os.path.join(RADICE, "archivio.zip") + "\n" + os.path.join(RADICE, "cartella") + "\n",
    }
    prima = {}
    for n, testo in nuovi.items():
        f = os.path.join(dati, n)
        prima[f] = open(f, "rb").read() if os.path.exists(f) else None
        open(f, "w", encoding="utf-8", newline="\r\n").write(testo)
    os.environ["ZF_LNK_LENTO"] = str(LENTO)  # lo eredita la finestra di prova
    w = P["Finestra"]()
    esiti = []

    def ok(nome, vero):
        esiti.append(bool(vero))
        print("%s  %s" % ("ok  " if vero else "NO  ", nome), flush=True)
        if not vero and foto:
            w.foto(os.path.join(QUI, "..", "build", "destinazione-%d.png" % len(esiti)))

    def righe_della_fila():
        """Il colore del bordo sinistro della lista, riga di pixel per riga di pixel."""
        pix = w.resta(FILA)
        larga = FILA[2] - FILA[0]
        return [pix[y * larga * 4:(y * larga + 1) * 4] for y in range(FILA[3] - FILA[1])]

    def cursore_in_vista(colore):
        return righe_della_fila().count(colore) >= 10

    def fondo_righe():
        """Il colore del fondo delle righe, riga di pixel per riga di pixel."""
        pix = w.resta(FONDO)
        return [pix[y * 4:(y + 1) * 4] for y in range(FONDO[3] - FONDO[1])]

    def rotella(scatti):
        r = P["W"].POINT(600, 400)
        U.ClientToScreen(w.h, P["ctypes"].byref(r))
        for _ in range(abs(scatti)):
            w.post(0x20A, ((120 if scatti > 0 else -120) & 0xFFFF) << 16, lp(r.x, r.y))
        time.sleep(0.3)

    def riga_cursore():
        """La prima riga di pixel della riga col cursore, -1 se non si vede."""
        righe = righe_della_fila()
        return righe.index(colore) if righe.count(colore) >= 10 else -1

    def in_cima():
        """La lista è all'inizio: la rotellina all'indietro non la muove."""
        def foto_righe():
            w.post(0x200, 0, lp(*FUORI))
            return w.resta(RIGHE)
        prima = foto_righe()
        rotella(40)
        return foto_righe() == prima

    def indietro():
        w.con([P["ALT"]], LEFT)  # Alt+←
        time.sleep(0.8)

    def rileggi(cartella="zzlk"):
        """Le destinazioni della cartella si rileggono alla prossima apertura: il file riscritto ha un'altra data."""
        for n in os.listdir(os.path.join(RADICE, cartella)):
            os.utime(os.path.join(RADICE, cartella, n))

    def righe_del_registro():
        """Cestino, comandi della shell e file aperti della copia finta."""
        if not os.path.exists(registro):
            return []
        t = open(registro, encoding="utf-8-sig").read().split("\n")[:-1]
        return [r for r in t if r != "menu chiuso"]

    def agisce(gesto):
        """Che cosa ha fatto il tasto: le righe nuove del registro."""
        prima = len(righe_del_registro())
        gesto()
        time.sleep(0.8)
        return righe_del_registro()[prima:]

    AZIONI = (("Canc", lambda: w.tasto(DEL)), ("Ctrl+C", lambda: w.con([P["CTRL"]], ord("C"))),
              ("Ctrl+X", lambda: w.con([P["CTRL"]], ord("X"))), ("Maiusc+Canc", lambda: w.con([P["SHIFT"]], DEL)),
              ("Invio", lambda: w.tasto(ENTER)))

    def da_incollare(cartella, nome):
        """Il file che il prossimo Ctrl+V della copia finta incolla."""
        with open(incolla, "w", encoding="utf-8") as f:
            f.write(os.path.join(RADICE, cartella, nome))

    def arrivate():
        time.sleep(LINK * LENTO / 1000 + 2.0)

    def entra(nome):
        """Dalla cartella di prova nella sottocartella: il filtro lascia solo lei, Invio la apre."""
        w.testo(nome)
        w.tasto(ENTER)

    def apri_zzlk():
        """entra("zzlk"), e torna appena la sua lista è a schermo (in quella di partenza la colonna Destinazione
        non c'è): i tasti e il mouse mandati dopo trovano lei, con quasi tutte le destinazioni ancora da leggere."""
        entra("zzlk")
        for _ in range(200):
            if P["ritaglio"](P["F"]["cattura"](w.h, False, 10), TESTA) == testa_zzlk:
                return
        sys.exit("zzlk non si è aperta")

    def su():
        w.con([P["ALT"]], 0x26)  # Alt+↑: la cartella sopra
        time.sleep(0.8)

    try:
        w.apri(os.path.abspath(exe), os.path.join(RADICE, "primi"))
        time.sleep(1.0)
        # l'ordine per Destinazione si chiede con un clic sulla sua intestazione, in una cartella con un
        # collegamento: resta della scheda, e la cartella dopo si apre già in quell'ordine
        senza = w.resta(TESTA)
        w.clic(*TESTA_DESTINAZIONE)
        ok("l'ordine per Destinazione si chiede dall'intestazione", w.vedi(TESTA) != senza)
        w.post(0x200, 0, lp(*FUORI))  # via il mouse dall'intestazione
        colore = righe_della_fila()[13]  # lo sfondo della riga col cursore (la prima)
        prima_riga = riga_cursore()
        selezionata = fondo_righe()[13]  # e il suo fondo di riga selezionata
        entra("sotto2")  # il filtro porta il cursore lì senza muoverlo: l'apertura conta
        time.sleep(0.8)
        indietro()
        ok("Indietro dopo aver aperto una cartella trovata col filtro: il cursore è su di lei",
           riga_cursore() > prima_riga + 15)
        w.tasto(HOME)
        su()
        entra("zzlk")
        ok("all'arrivo nella cartella il cursore è in vista", cursore_in_vista(colore))
        testa_zzlk = w.resta(TESTA)
        arrivate()
        ok("cursore mai mosso: arrivate le destinazioni la riga selezionata è la prima in vista, la lista resta in cima",
           riga_cursore() == prima_riga and in_cima())
        su()
        indietro()  # le destinazioni sono in memoria: la lista nasce già in ordine
        ok("Indietro su un cursore mai mosso: la cartella riparte dalla cima",
           riga_cursore() == prima_riga and in_cima())
        su()
        rileggi()
        apri_zzlk()      # il primo collegamento è ancora in cima
        w.tasto(DOWN)    # una voce giù e di nuovo su: il cursore è quello di prima, ma mosso
        w.tasto(UP)
        arrivate()
        # in fondo alla vista: con una voce diversa dalla prima il cursore sarebbe rimasto in cima
        ok("cursore mosso: la riga col cursore, che era in vista, resta in vista", riga_cursore() > 300)
        su()
        rileggi()
        indietro()  # il cursore torna sulla voce lasciata, ora di nuovo in cima: conta come mosso
        arrivate()
        ok("Indietro su una voce su cui si stava: il cursore la ritrova e la lista la segue", riga_cursore() > 300)
        su()
        rileggi()
        apri_zzlk()
        w.post(0x200, 0, lp(900, 180))  # premuto su una riga lontano dal nome, annullato con Esc: il cursore torna
        w.post(0x201, 1, lp(900, 180))
        w.tasto(ESC)
        w.post(0x202, 0, lp(900, 180))
        w.post(0x200, 0, lp(*FUORI))
        arrivate()
        ok("pressione annullata con Esc: il cursore resta mai mosso, sulla prima voce in vista, e la lista in cima",
           riga_cursore() == prima_riga and in_cima())
        su()
        rileggi()
        apri_zzlk()
        w.post(0x200, 0, lp(300, 111))  # sul nome della prima voce, già selezionata (l'altra pressione che Esc annulla)
        w.post(0x201, 1, lp(300, 111))
        w.tasto(ESC)
        w.post(0x202, 0, lp(300, 111))
        w.post(0x200, 0, lp(*FUORI))
        arrivate()
        ok("pressione sul nome annullata con Esc: il cursore resta mai mosso, sulla prima voce in vista, e la lista in cima",
           riga_cursore() == prima_riga and in_cima())
        su()
        rileggi()
        apri_zzlk()
        rotella(-3)  # la lista scorre e lascia indietro il cursore mai mosso, sulla prima voce
        arrivate()
        ok("cursore mai mosso, lista scorsa: la riga selezionata è la prima in vista e la lista non torna in cima",
           riga_cursore() == prima_riga and not in_cima())
        su()
        rileggi()
        apri_zzlk()
        w.testo("l")  # il filtro lascia tutti i collegamenti: non conta come cursore mosso
        arrivate()
        ok("dopo il solo filtro il cursore resta mai mosso: selezionata la prima voce in vista, la lista in cima",
           riga_cursore() == prima_riga and in_cima())
        w.tasto(ESC)
        su()

        # un clic nel vuoto toglie la selezione: arrivate le destinazioni il solo cursore passa alla prima voce in vista,
        # senza selezionarla (196). Il filtro lascia i dieci l0x, sotto ci sono righe vuote; l00 va in fondo
        if finti:
            for nome, mosso, attesa in (("mai mosso", False, "cestino l01.lnk"), ("mosso", True, "cestino l00.lnk")):
                rileggi()
                apri_zzlk()
                w.testo("l0")
                if mosso:
                    w.tasto(DOWN)
                    w.tasto(UP)
                w.clic(700, 700)
                w.post(0x200, 0, lp(*FUORI))
                arrivate()
                ok("clic nel vuoto con il cursore %s: niente diventa selezionato" % nome,
                   fondo_righe().count(selezionata) == 0)
                fatto = agisce(lambda: w.tasto(DEL))
                ok("clic nel vuoto con il cursore %s: Canc agisce su %s" % (nome, attesa.split()[1]), fatto == [attesa])
                if fatto != [attesa]:
                    print("      ", fatto)
                w.tasto(ESC)  # la selezione sul cursore
                w.tasto(ESC)  # il filtro
                su()

            # la voce selezionata, scorsa fuori vista dopo l'arrivo: è selezionata, e Invio agisce come Canc
            rileggi()
            apri_zzlk()
            arrivate()
            rotella(-40)
            fatto = agisce(lambda: w.tasto(ENTER))
            ok("voce selezionata scorsa fuori vista: Invio la apre", fatto == ["apre l01.lnk"])
            if fatto != ["apre l01.lnk"]:
                print("      ", fatto)
            su()

            # la copia nella stessa cartella di l05 (non la prima voce) con un clic nel vuoto intanto: non prende il
            # cursore. Annullato con Esc il clic, sì
            for annullato in (False, True):
                rileggi()
                apri_zzlk()
                w.testo("l0")
                arrivate()
                da_incollare("zzlk", "l05.lnk")
                w.con([P["CTRL"]], ord("V"))
                if annullato:
                    w.post(0x200, 0, lp(700, 700))
                    w.post(0x201, 1, lp(700, 700))
                    w.tasto(ESC)
                    w.post(0x202, 0, lp(700, 700))
                else:
                    w.clic(700, 700)
                w.post(0x200, 0, lp(*FUORI))
                time.sleep(8.0)  # la copia dura 6 s, poi la rilettura e la sua destinazione
                copiato = os.path.exists(os.path.join(RADICE, "zzlk", "l05 (2).lnk"))
                if annullato:
                    fatto = agisce(lambda: w.tasto(DEL))
                    ok("copia nella stessa cartella, clic nel vuoto annullato con Esc: il cursore va sulla copia",
                       copiato and fatto == ["cestino l05 (2).lnk"])
                    if fatto != ["cestino l05 (2).lnk"]:
                        print("      ", copiato, fatto)
                else:
                    ok("copia nella stessa cartella con un clic nel vuoto: la copia non prende il cursore",
                       copiato and fondo_righe().count(selezionata) == 0)
                w.tasto(ESC)  # il filtro
                su()
                if copiato:
                    os.remove(os.path.join(RADICE, "zzlk", "l05 (2).lnk"))
                time.sleep(0.8)

            # i gesti sulla selezione fatti intanto in un'altra cartella non contano: tornati, la copia prende il cursore
            rileggi()
            apri_zzlk()
            arrivate()
            da_incollare("zzlk", "l05.lnk")
            w.con([P["CTRL"]], ord("V"))
            su()
            w.con([P["CTRL"]], ord("A"))
            indietro()
            time.sleep(8.0)
            copiato = os.path.exists(os.path.join(RADICE, "zzlk", "l05 (2).lnk"))
            fatto = agisce(lambda: w.tasto(DEL))
            ok("copia nella stessa cartella, Ctrl+A intanto in un'altra: tornati, il cursore va sulla copia",
               copiato and fatto == ["cestino l05 (2).lnk"])
            if fatto != ["cestino l05 (2).lnk"]:
                print("      ", copiato, fatto)
            su()
            if copiato:
                os.remove(os.path.join(RADICE, "zzlk", "l05 (2).lnk"))
            time.sleep(0.8)

        rileggi()
        apri_zzlk()
        w.ultimo_post = 0  # subito: il primo collegamento si legge in LENTO ms
        w.con([P["CTRL"]], ord("A"))
        arrivate()
        ok("cursore mai mosso con più voci selezionate: la selezione non si tocca",
           fondo_righe().count(selezionata) > 300)

        # le destinazioni lette mentre la scheda non è attiva arrivano con la sua rilettura, già in ordine
        su()
        rileggi()
        apri_zzlk()
        w.ultimo_post = 0  # subito, prima che il primo collegamento sia letto
        w.con([P["CTRL"]], ord("T"))  # la stessa cartella in una scheda nuova: le destinazioni le legge lei
        arrivate()
        w.con([P["CTRL"]], ord("1"))
        time.sleep(1.0)
        ok("cursore mai mosso, destinazioni arrivate con la rilettura: selezionata la prima voce in vista",
           riga_cursore() == prima_riga and in_cima())
        w.con([P["CTRL"]], ord("2"))
        w.con([P["CTRL"]], ord("W"))
        time.sleep(0.8)

        # una rilettura che non porta destinazioni non sposta la selezione: la cartella nuova va prima della voce
        su()
        rileggi()
        apri_zzlk()
        arrivate()
        nuova = os.path.join(RADICE, "zzlk", "000")
        os.mkdir(nuova)
        time.sleep(1.5)
        ok("cartella nuova da fuori a destinazioni lette: la selezione resta sulla sua voce, ora seconda",
           riga_cursore() > prima_riga + 15)
        os.rmdir(nuova)
        time.sleep(1.0)

        # le destinazioni arrivano con la barra di scorrimento in mano: l'ordine aspetta, e una cartella nuova da fuori
        # fa rileggere prima. La lista riletta nasce già in ordine, senza destinazioni che quella di prima non avesse
        su()
        rileggi()
        apri_zzlk()
        w.post(0x200, 0, lp(*BARRA))
        w.post(0x201, 1, lp(*BARRA))
        arrivate()
        os.mkdir(nuova)
        time.sleep(1.5)
        col_tasto_giu = riga_cursore()  # già all'arrivo della rilettura: al rilascio Canc vale subito
        w.post(0x202, 0, lp(*BARRA))
        w.post(0x200, 0, lp(*FUORI))
        time.sleep(0.8)
        ok("cursore mai mosso, riletta con l'ordine ancora rimandato: selezionata la prima voce in vista",
           col_tasto_giu == prima_riga and riga_cursore() == prima_riga and in_cima())
        os.rmdir(nuova)
        time.sleep(1.0)

        # lo stesso con un file premuto: la rilettura porta l'ordine, Esc rimette il cursore mai mosso, e dove va si
        # decide a gesto finito
        su()
        rileggi()
        apri_zzlk()
        w.post(0x200, 0, lp(300, 111))
        w.post(0x201, 1, lp(300, 111))
        arrivate()
        os.mkdir(nuova)
        time.sleep(1.5)
        w.tasto(ESC)
        w.post(0x202, 0, lp(300, 111))
        w.post(0x200, 0, lp(*FUORI))
        time.sleep(0.8)
        ok("file premuto, cartella riletta, Esc: selezionata la prima voce in vista",
           riga_cursore() == prima_riga and in_cima())
        os.rmdir(nuova)
        time.sleep(1.0)

        # e col cursore mosso, con le destinazioni arrivate con la rilettura, la lista segue la sua riga
        su()
        rileggi()
        apri_zzlk()
        w.tasto(DOWN)
        w.tasto(UP)
        w.ultimo_post = 0
        w.con([P["CTRL"]], ord("T"))
        arrivate()
        w.con([P["CTRL"]], ord("1"))
        time.sleep(1.0)
        ok("cursore mosso, destinazioni arrivate con la rilettura: la riga col cursore resta in vista",
           riga_cursore() > 300)
        w.con([P["CTRL"]], ord("2"))
        w.con([P["CTRL"]], ord("W"))
        time.sleep(0.8)

        def ctrl_spazio():
            for _ in range(2):  # toglie la voce dalla selezione e la rimette
                w.ultimo_post = 0  # subito: il primo collegamento si legge in LENTO ms
                w.con([P["CTRL"]], 0x20)

        def f2():
            w.tasto(P["F2"])
            w.tasto(ESC)

        def menu():
            w.tasto(P["APPS"])
            w.tasto(ESC)

        def maiusc_f10():
            w.ultimo_post = 0
            with w.premuti([P["SHIFT"]]):
                U.SendMessageTimeoutW(w.h, 0x104, 0x79, 1, 2, 3000, P["ctypes"].byref(P["ctypes"].c_size_t()))
            w.tasto(ESC)

        for nome, gesto in (("Ctrl+Spazio", ctrl_spazio), ("F2 ed Esc", f2), ("il tasto Menu", menu),
                            ("Maiusc+F10", maiusc_f10)):
            su()
            rileggi()
            apri_zzlk()  # il cursore è sul primo collegamento, ancora da leggere: finirà in fondo
            gesto()
            arrivate()
            ok("dopo %s sulla prima voce la lista la segue" % nome, riga_cursore() > 300)
            su()
            indietro()  # le destinazioni sono in memoria: la lista nasce già in ordine
            ok("dopo %s Indietro ritrova la voce" % nome, riga_cursore() > 300)
        su()
        rileggi()
        apri_zzlk()
        # il cursore sul 21° collegamento, non ancora letto: quando arriva la sua destinazione sale di una riga. Una
        # riga che non cambia posto non direbbe niente: lo scorrimento non la seguirebbe nemmeno se la si vedesse
        w.tasto(HOME)
        for _ in range(20):
            w.tasto(DOWN)
        rotella(-40)  # in fondo, lontano dal cursore
        arrivate()
        ok("il cursore non era in vista: lo scorrimento non va da lui", not cursore_in_vista(colore))
        w.tasto(ESC)
        su()

        # con una rinomina aperta la riga del nome resta in vista anche se l'ha lasciata indietro la rotellina e la
        # rilettura porta una destinazione (l30, già in memoria: tolta e rimessa nella cartella). Revisione del 195
        rileggi()
        apri_zzlk()
        arrivate()
        via = os.path.join(RADICE, "l30.lnk")
        os.rename(os.path.join(RADICE, "zzlk", "l30.lnk"), via)
        time.sleep(1.5)
        w.tasto(P["F2"])
        rotella(-40)
        lontana = riga_cursore() == -1
        os.rename(via, os.path.join(RADICE, "zzlk", "l30.lnk"))
        time.sleep(1.5)
        ok("rinomina aperta e riga fuori vista, riletta con una destinazione in più: la riga del nome torna in vista",
           lontana and riga_cursore() >= 0)
        w.tasto(ESC)
        su()

        # «Vai a»: la prima riga per un testo scritto. Niente Invio
        def icona(testo):
            w.con([P["CTRL"]], ord("P"))
            time.sleep(0.3)
            w.testo(testo)
            time.sleep(1.2)
            pix = w.resta(ICONA_VAI_A)
            w.tasto(ESC)  # il primo svuota la ricerca, il secondo chiude
            w.tasto(ESC)
            return pix

        cartella = icona(os.path.join(RADICE, "cartella"))
        ok("«Vai a», percorso scritto di uno zip: la sua icona, non quella della cartella",
           P["disegnato"](cartella) and icona(os.path.join(RADICE, "archivio.zip")) != cartella)
        pref_cartella = icona("cartella")
        ok("«Vai a», preferito: lo zip ha la sua icona",
           P["disegnato"](pref_cartella) and icona("archivio") != pref_cartella)
        entra("recente.zip")  # si apre come una cartella ed entra tra i recenti
        time.sleep(1.0)
        su()
        ok("«Vai a», recente: lo zip ha la sua icona",
           P["disegnato"](pref_cartella) and icona("recente") != pref_cartella)

        # aperta per nome e lasciata senza muovere il cursore, poi l'ordine passa a Destinazione: Indietro non
        # porta la lista dalla vecchia prima voce
        w.chiudi()
        w = P["Finestra"]()
        w.apri(os.path.abspath(exe), os.path.join(RADICE, "zzlk"))
        arrivate()
        su()
        entra("primi")
        time.sleep(0.8)
        w.clic(*TESTA_DESTINAZIONE)
        time.sleep(0.5)
        indietro()
        indietro()
        ok("Indietro su un cursore mai mosso in un altro ordine, passati a Destinazione: dalla cima", in_cima())

        # il contrario: lasciata in ordine per Destinazione (il cursore nato su l01, la prima) e ripresa per nome,
        # la voce è quella di prima, ora seconda
        su()
        w.clic(*TESTA_NOME)
        time.sleep(0.5)
        indietro()
        ok("Indietro in ordine per nome su un cursore mai mosso lasciato per Destinazione: la stessa voce",
           riga_cursore() > prima_riga + 15)

        # negli altri ordini niente cambia: Indietro ritrova la voce lasciata anche col cursore mai mosso, e anche
        # se intanto ne è arrivata una che la precede
        w.chiudi()
        w = P["Finestra"]()
        w.apri(os.path.abspath(exe), os.path.join(RADICE, "t"))
        time.sleep(0.8)
        su()
        nuovo = os.path.join(RADICE, "t", "a00.txt")
        open(nuovo, "w").close()
        indietro()
        ok("Indietro in ordine per nome su un cursore mai mosso: la voce lasciata, non quella arrivata prima",
           riga_cursore() > prima_riga + 15)
        os.remove(nuovo)

        # avviata ridotta a icona, la lista si legge con la finestra senza altezza: mostrata, parte dalla prima
        # voce, e con /select il file scelto è in vista (il 20° di 60: né in cima né in fondo)
        w.chiudi()
        w = P["Finestra"]()
        w.apri(os.path.abspath(exe), os.path.join(RADICE, "t"))
        mostrata = w.resta(P["LISTA"])
        w.tasto(HOME)
        ok("avviata ridotta a icona: la lista parte dalla prima voce", w.resta(P["LISTA"]) == mostrata)
        w.chiudi()
        w = P["Finestra"]()
        w.apri(os.path.abspath(exe), "/select," + os.path.join(RADICE, "t", "a20.txt"))
        ok("avviata ridotta a icona con /select: il file è in vista", cursore_in_vista(colore))

        # nel confronto, rilette le destinazioni del solo lato attivo: anche l'altro, col cursore mai mosso, seleziona
        # la prima voce in vista. Senza barra laterale e con la sola Destinazione, per le coordinate
        w.chiudi()
        f = os.path.join(dati, "impostazioni.txt")
        open(f, "w", encoding="utf-8", newline="\r\n").write(
            nuovi["impostazioni.txt"].replace("colonne=destinazione,tipo,data,dimensione", "colonne=destinazione")
                                     .replace("barra_laterale=1", "barra_laterale=0"))
        gemella = os.path.join(RADICE, "zzlk2")
        shutil.copytree(os.path.join(RADICE, "zzlk"), gemella)

        def confronta(sinistra, destra):
            """La finestra del confronto di due cartelle, con le destinazioni dei due lati lette e per nome."""
            nonlocal w
            w = P["Finestra"]()
            w.apri(os.path.abspath(exe), os.path.join(RADICE, sinistra))
            viste = {t[0] for t in P["F"]["finestre"](("z-f-dev",)) if t[1] == w.p.pid}
            w.con([P["ALT"]], ord("C"))  # «Confronta con…»
            time.sleep(0.8)
            w.testo(os.path.join(RADICE, destra))
            time.sleep(1.0)
            w.tasto(ENTER)
            for _ in range(60):
                time.sleep(0.1)
                nuove = [t[0] for t in P["F"]["finestre"](("z-f-dev",)) if t[1] == w.p.pid and t[0] not in viste]
                if nuove:
                    break
            else:
                sys.exit("la finestra del confronto non si è aperta")
            origine, w.h = w.h, nuove[0]
            U.SetWindowPos(w.h, P["W"].HWND(1), 60, 60, P["MISURA"][0], P["MISURA"][1], 0x0010)  # in fondo, senza attivarsi
            U.EnableWindow(w.h, False)
            # La finestra di partenza si chiude: finché la coda delle destinazioni è sua, quella del confronto, che qui
            # non si attiva, non le legge (linksQueueCurrent)
            U.PostMessageW(origine, 0x10, 0, 0)
            time.sleep(1.0)
            w.tasto(0x74)  # F5: la coda passa a questa
            arrivate()
            arrivate()  # i due lati

        confronta("zzlk", "zzlk2")

        def punto(x, y):
            return w.resta((x, y, x + 1, y + 1))

        def primi_nomi():
            return w.resta((36, 100, 110, 122)), w.resta((750, 100, 824, 122))

        nomi = primi_nomi()  # per nome: l00 in cima
        rileggi()  # solo zzlk: le destinazioni dell'altro lato restano quelle lette
        w.tasto(0x74)  # F5
        time.sleep(0.3)
        w.clic(385, 84)  # l'intestazione di Destinazione del lato sinistro
        arrivate()
        w.post(0x200, 0, lp(*FUORI))
        # l00 porta a zz.txt, che va in fondo: se in cima è rimasto, le destinazioni non sono arrivate e non si è provato niente
        ok("confronto, rilette le destinazioni di un lato: nei due la prima riga è selezionata",
           all(a != b for a, b in zip(nomi, primi_nomi()))
           and punto(300, 111) != punto(300, 163) and punto(1360, 111) != punto(1360, 163))

        if finti:
            # un lato senza voci in vista (196): a sinistra 12 collegamenti che stanno in cima, poi solo righe vuote. La
            # lista è scorsa in fondo quando arrivano le loro destinazioni: niente resta selezionato e nessun tasto agisce
            for i in range(1, 13):
                shutil.copy(os.path.join(RADICE, "zzlk", "l%02d.lnk" % i), os.path.join(RADICE, "corta"))
            w.chiudi()
            confronta("corta", "zzlk")
            rileggi("corta")
            w.tasto(0x74)  # F5 rilegge solo il lato attivo, il sinistro
            time.sleep(0.3)
            w.clic(385, 84)  # ordine per Destinazione
            rotella(-40)
            sinistra_scorsa = w.resta((36, 100, 110, 122))
            arrivate()
            for nome, gesto in AZIONI:
                fatto = agisce(gesto)
                ok("confronto, lato senza voci in vista: %s non agisce" % nome, fatto == [])
                if fatto:
                    print("      ", fatto)
            fatto = agisce(lambda: (w.tasto(ESC), w.tasto(DEL)))
            ok("confronto, lato senza voci in vista: Esc e poi Canc non agiscono", fatto == [])
            if fatto:
                print("      ", fatto)
            w.ultimo_post = 0
            w.con([P["CTRL"]], 0x20)  # Ctrl+Spazio: la voce del cursore torna in vista e si seleziona
            time.sleep(0.5)
            in_vista = w.resta((36, 100, 110, 122)) != sinistra_scorsa
            fatto = agisce(lambda: w.tasto(DEL))
            # quale sia dipende dai lotti delle destinazioni: il cursore mai mosso ha seguito quelle in vista nel mentre
            una = len(fatto) == 1 and fatto[0].startswith("cestino l")
            ok("confronto, lato senza voci in vista: Ctrl+Spazio porta in vista la voce che seleziona", in_vista and una)
            if not (in_vista and una):
                print("      ", in_vista, fatto)

            # cursore e selezione su due righe (196): l00 c'è solo a sinistra, quindi F6 due volte porta il cursore di
            # sinistra su l01 e la selezione resta su l00, che per Destinazione va in fondo, fuori vista
            senza = os.path.join(RADICE, "zzlk3")
            shutil.copytree(os.path.join(RADICE, "zzlk"), senza)
            os.remove(os.path.join(senza, "l00.lnk"))
            w.chiudi()
            confronta("zzlk", "zzlk3")
            w.tasto(P["F6"])
            w.tasto(P["F6"])  # di nuovo a sinistra
            time.sleep(0.3)
            rileggi()
            w.tasto(0x74)
            time.sleep(0.3)
            w.clic(385, 84)
            arrivate()
            w.post(0x200, 0, lp(*FUORI))
            fatto = agisce(lambda: w.tasto(DEL))
            ok("confronto, cursore e selezione su due righe: Canc agisce sulla prima voce in vista",
               fatto == ["cestino l01.lnk"])
            if fatto != ["cestino l01.lnk"]:
                print("      ", fatto)

            # la copia nella stessa cartella chiesta con una voce selezionata, mentre l'ordine lascia il lato senza voci
            # in vista e la selezione si toglie da sé: il cursore va lo stesso sulla copia, anche se intanto si è
            # premuto Canc, che lì non elimina niente
            copia = os.path.join(RADICE, "corta", "l05 (2).lnk")
            for canc in (False, True):
                w.chiudi()
                if os.path.exists(copia):
                    os.remove(copia)
                confronta("corta", "zzlk")
                rileggi("corta")
                w.tasto(0x74)
                time.sleep(0.3)
                w.clic(385, 84)
                da_incollare("corta", "l05.lnk")
                w.con([P["CTRL"]], ord("V"))
                rotella(-40)
                time.sleep(3.0)  # le destinazioni di «corta» sono arrivate, la copia (6 s) è in corso
                a_vuoto = agisce(lambda: w.tasto(DEL)) if canc else []
                arrivate()
                fatto = agisce(lambda: w.tasto(DEL))
                nome = "confronto, copia mentre il lato resta senza voci in vista%s: il cursore va sulla copia" % (
                    " e Canc a vuoto" if canc else "")
                ok(nome, a_vuoto == [] and fatto == ["cestino l05 (2).lnk"])
                if a_vuoto != [] or fatto != ["cestino l05 (2).lnk"]:
                    print("      ", a_vuoto, fatto)

            # un rettangolo sulle righe vuote del lato non tocca niente e toglie la selezione: la copia non prende il cursore
            w.chiudi()
            if os.path.exists(copia):
                os.remove(copia)
            confronta("corta", "zzlk")
            w.clic(385, 84)  # per Destinazione, già lette
            time.sleep(0.5)
            da_incollare("corta", "l05.lnk")
            w.con([P["CTRL"]], ord("V"))
            w.post(0x201, 1, lp(300, 500))
            w.post(0x200, 1, lp(320, 640))
            w.post(0x202, 0, lp(320, 640))
            w.post(0x200, 0, lp(*FUORI))
            time.sleep(8.0)
            copiato = os.path.exists(copia)
            fatto = agisce(lambda: w.tasto(DEL))
            ok("confronto, rettangolo sulle righe vuote durante la copia: la copia non prende il cursore",
               copiato and fatto == ["cestino l01.lnk"])
            if fatto != ["cestino l01.lnk"]:
                print("      ", copiato, fatto)

            # confronto ridotto a icona mentre arrivano le destinazioni, col lato scorso dove non ha voci: mostrata, niente
            # è selezionato fuori vista
            w.chiudi()
            if os.path.exists(copia):
                os.remove(copia)
            confronta("corta", "zzlk")
            rileggi("corta")
            w.tasto(0x74)
            time.sleep(0.3)
            w.clic(385, 84)
            rotella(-40)
            U.ShowWindow(w.h, 7)  # SW_SHOWMINNOACTIVE
            arrivate()
            ridotta = bool(U.IsIconic(w.h))
            U.ShowWindow(w.h, 4)  # SW_SHOWNOACTIVATE
            time.sleep(1.0)
            fatto = agisce(lambda: w.tasto(DEL))
            ok("confronto ridotto a icona mentre arrivano le destinazioni: Canc non agisce su voci fuori vista",
               ridotta and fatto == [])
            if not ridotta or fatto:
                print("      ", ridotta, fatto)
    finally:
        w.chiudi()
        for f, testo in prima.items():
            if testo is None:
                os.remove(f)
            else:
                open(f, "wb").write(testo)
    shutil.rmtree(RADICE, ignore_errors=True)
    print("%d casi, %d falliti" % (len(esiti), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


main()
