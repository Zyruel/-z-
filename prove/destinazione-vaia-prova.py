# [z]f — due scelte del prompt 186, a soli messaggi (niente mouse né tastiera veri, niente appunti, nessun file
# aperto col suo programma):
# - ordine per Destinazione: con le destinazioni che arrivano una alla volta (ZF_LNK_LENTO), la riga col cursore
#   che era in vista resta in vista; se non lo era, lo scorrimento non si muove (DESIGN §7, "Ordinare");
# - «Vai a»: uno zip ha la sua icona, non quella di una cartella (percorso scritto, preferito, recente);
# - avviata ridotta a icona e poi mostrata, la lista non è scorsa di una riga e il file di /select è in vista.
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
ENTER, DOWN, HOME, ESC = (P[n] for n in ("ENTER", "DOWN", "HOME", "ESC"))
RADICE = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "destinazione")
LINK = 60                         # collegamenti nella cartella "zzlk": il doppio di quelli che si vedono
LENTO = 150                       # ms in più per leggere ogni collegamento
FILA = (258, 98, 262, 860)        # il bordo sinistro delle righe: lì si vede lo sfondo della riga col cursore
TESTA = (258, 72, 1376, 96)       # le intestazioni delle colonne
TESTA_DESTINAZIONE = (730, 84)    # quella di Destinazione
ICONA_VAI_A = (404, 122, 424, 141)  # l'icona della prima riga di «Vai a»
# Il collegamento "l00" punta al file che va per ultimo: è il primo a essere letto e finisce in fondo
PS_LINK = r"""
$r = $args[0]; $sh = New-Object -ComObject WScript.Shell
function Crea($dove, $nome, $a) { $l = $sh.CreateShortcut((Join-Path $dove "$nome.lnk")); $l.TargetPath = $a; $l.Save() }
Crea (Join-Path $r 'primi') 'uno' (Join-Path $r 't\a01.txt')
Crea (Join-Path $r 'zzlk') 'l00' (Join-Path $r 't\zz.txt')
1..%d | ForEach-Object { Crea (Join-Path $r 'zzlk') ('l{0:d2}' -f $_) (Join-Path $r ('t\a{0:d2}.txt' -f $_)) }
"""


def prepara():
    shutil.rmtree(RADICE, ignore_errors=True)
    for d in ("primi", "zzlk", "t", "cartella"):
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
    exe = os.path.join(QUI, "..", "build", "z-f-dev.exe")
    if "--exe" in a:
        exe = a[a.index("--exe") + 1]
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

    def rotella(scatti):
        r = P["W"].POINT(600, 400)
        U.ClientToScreen(w.h, P["ctypes"].byref(r))
        for _ in range(abs(scatti)):
            w.post(0x20A, ((120 if scatti > 0 else -120) & 0xFFFF) << 16, lp(r.x, r.y))
        time.sleep(0.3)

    def entra(nome):
        """Dalla cartella di prova nella sottocartella: il filtro lascia solo lei, Invio la apre."""
        w.testo(nome)
        w.tasto(ENTER)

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
        w.tasto(HOME)
        colore = righe_della_fila()[13]  # lo sfondo della riga col cursore (la prima)
        su()
        entra("zzlk")
        ok("all'arrivo nella cartella il cursore è in vista", cursore_in_vista(colore))
        time.sleep(LINK * LENTO / 1000 + 2.0)
        ok("destinazioni arrivate: la riga col cursore, che era in vista, resta in vista", cursore_in_vista(colore))
        w.tasto(HOME)
        su()
        # di nuovo, con le destinazioni da rileggere (il file riscritto ha un'altra data)
        for n in os.listdir(os.path.join(RADICE, "zzlk")):
            os.utime(os.path.join(RADICE, "zzlk", n))
        entra("zzlk")
        time.sleep(0.25)  # la cartella letta, o i tasti muovono il cursore nella lista di prima
        # il cursore sul 21° collegamento, non ancora letto: quando arriva la sua destinazione sale di una riga. Una
        # riga che non cambia posto non direbbe niente: lo scorrimento non la seguirebbe nemmeno se la si vedesse
        w.tasto(HOME)
        for _ in range(20):
            w.tasto(DOWN)
        rotella(-40)  # in fondo, lontano dal cursore
        time.sleep(LINK * LENTO / 1000 + 2.0)
        ok("il cursore non era in vista: lo scorrimento non va da lui", not cursore_in_vista(colore))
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
