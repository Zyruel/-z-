# [z]t — i numeri e l'elenco dicono il vero, o dicono che non lo sanno (prompt 238, DESIGN di [z]t §3 e §4): una
# lettura mancata, in ritardo, dopo una sospensione, con i contatori indietro; i processi brevi; l'elenco a ordine
# fermo; di chi è una finestra; il tema di Windows che cambia.
#
# Le letture si guastano dentro la finestra di prova (devAsk 20, DEV_* in app/z-t/totali.cpp): il PC non si sospende
# e nessuna impostazione vera cambia. Il mouse è una domanda (devAsk 72), non quello vero. Si agisce solo su
# processo-prova.exe avviati da qui.
#
# Uso (una suite di [z]t alla volta, con build\z-t-dev.exe e build\processo-prova.exe compilati):
#   python -I -X utf8 prove/a-parte.py prove/zt-letture-prova.py [--caso <testo>]… [--exe <file>]
# --exe: un'altra build di prova, per vedere i casi fallire senza la correzione. I casi con la stessa finestra stanno
# insieme. impostazioni.txt di z-t-dev si sostituisce per la prova e poi torna com'era. Esce con 1 se un caso non torna.
import ctypes, os, runpy, subprocess, sys, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")
C, Proc, PROVA, avvia = B["C"], B["Proc"], B["PROVA"], B["avvia"]
U, K = ctypes.windll.user32, ctypes.windll.kernel32
U.SendMessageTimeoutW.argtypes = [W.HWND, W.UINT, ctypes.c_size_t, ctypes.c_void_p, W.UINT, W.UINT, ctypes.c_void_p]
DEL = 46
IO, CPU, MEM, GPU, DXGI, LISTA, INDIETRO, SONNELLINO, LENTA, SONNO = (1 << i for i in range(10))
MEMORIA = 3  # COL_MEM
PG_CPU, PG_MEM, PG_IO, PG_NET, PG_GPU, PG_EACH = 0, 1, 2, 3, 4, 128
BASE = C["IMPOSTAZIONI"]
GRUPPI = BASE.replace("gruppo=nessuno", "gruppo=app")
UTENTE = BASE.replace("gruppo=nessuno", "gruppo=utente")
PANNELLO = BASE.replace("dettaglio=0", "dettaglio=1")
TIPO = BASE.replace("gruppo=nessuno", "gruppo=tipo")
PER_CPU = BASE.replace("ordine=nome\n", "ordine=cpu\n", 1).replace("ordine_decrescente=0", "ordine_decrescente=1", 1).replace("colonne=pid", "colonne=pid,cpu")
WINDOWS = BASE.replace("tema=scuro", "tema=sistema")
PRESTAZIONI = ("--parte=prestazioni",)

casi, esiti = [], []


def caso(nome, impostazioni=BASE, args=()):
    def f(fn):
        casi.append((nome, fn, impostazioni, args))
        return fn
    return f


def ok(nome, vero, visto=""):
    esiti.append(bool(vero))
    print("%s  %s" % ("ok  " if vero else "NO  ", nome), flush=True)
    if visto != "":
        print("      visto:", visto, flush=True)


def aspetta(fn, secondi):
    fine = time.monotonic() + secondi
    while True:
        v = fn()
        if v or time.monotonic() > fine:
            return v
        time.sleep(0.1)


def tot(w, i):
    """Un totale (devAsk 62), None se è vuoto."""
    v = w.chiedi(62, i)
    return None if v == 1 else v - 2


def storia(w, g):
    """Un grafico (devAsk 63): campioni, di cui vuoti, l'ultimo è vuoto."""
    v = w.chiedi(63, g)
    return (v % 256 - 1, v % 65536 // 256, v > 65536) if v else (0, 0, False)


def cpu_vera():
    t = [W.FILETIME() for _ in range(3)]
    K.GetSystemTimes(*[ctypes.byref(x) for x in t])
    idle, kernel, user = ((x.dwHighDateTime << 32) | x.dwLowDateTime for x in t)
    return idle, kernel + user


# --- i totali e i grafici (Prestazioni) ---------------------------------------------------------------
def pronti(w):
    """Tutti i totali letti: GPU compresa, se il PC ha una scheda."""
    return aspetta(lambda: all(tot(w, i) is not None for i in (0, 1, 2, 3, 5)), 8) and (aspetta(lambda: tot(w, 4), 5) or True)


@caso("CPU totale con processi brevi: come il tempo inattivo di Windows (D5)", args=PRESTAZIONI)
def brevi(w, nome):
    pronti(w)
    avvia(PROVA, "brevi", "lampo", "60", "8")
    time.sleep(1.5)
    a, visti, fine = cpu_vera(), [], time.monotonic() + 5
    while time.monotonic() < fine:
        time.sleep(0.25)
        visti.append(tot(w, 0) / 10)
    b = cpu_vera()
    vera, letta = 100 * (1 - (b[0] - a[0]) / (b[1] - a[1])), sum(visti) / len(visti)
    ok(nome, abs(vera - letta) < 2.5, "vera %.1f%%, [z]t %.1f%%" % (vera, letta))


@caso("un grafico per ogni processore (D11)", args=PRESTAZIONI)
def processori(w, nome):
    pronti(w)
    ok(nome, tot(w, 5) == os.cpu_count() and storia(w, PG_EACH + os.cpu_count() - 1)[0] > 0, (tot(w, 5), os.cpu_count()))


@caso("letture in ritardo di 3 secondi: numeri e grafici vanno avanti, senza vuoti (D7)", args=PRESTAZIONI)
def ritardo(w, nome):
    pronti(w)
    prima = storia(w, PG_CPU)
    w.chiedi(20, LENTA)
    time.sleep(9.5)
    dopo = storia(w, PG_CPU)
    w.chiedi(20, 0)
    time.sleep(3.2)
    ok(nome, dopo[0] - prima[0] >= 6 and dopo[1] == prima[1], (prima, dopo))


@caso("lettura mancata per due secondi: i valori restano, i grafici hanno un vuoto (D6)", args=PRESTAZIONI)
def mancata(w, nome):
    pronti(w)
    prima = [storia(w, g)[1] for g in (PG_CPU, PG_MEM, PG_IO, PG_NET)]
    w.chiedi(20, LISTA)
    time.sleep(2.6)
    tenuti = [tot(w, i) is not None for i in (0, 1, 2, 3)]
    w.chiedi(20, 0)
    tornati = aspetta(lambda: not storia(w, PG_CPU)[2], 4)
    dopo = [storia(w, g)[1] for g in (PG_CPU, PG_MEM, PG_IO, PG_NET)]
    ok(nome, all(tenuti) and tornati and all(1 <= d - p <= 4 for p, d in zip(prima, dopo)), (tenuti, prima, dopo))


@caso("PC sospeso per 4 secondi: un vuoto in ogni grafico, poi i valori (D6)", args=PRESTAZIONI)
def sonnellino(w, nome):
    pronti(w)
    gpu = [PG_GPU] if tot(w, 4) else []
    quali = [PG_CPU, PG_MEM, PG_IO, PG_NET, PG_EACH] + gpu
    prima = [storia(w, g)[1] for g in quali]
    w.chiedi(20, SONNELLINO)
    time.sleep(3.5)
    dopo = [storia(w, g) for g in quali]
    ok(nome, all(3 <= d[1] - p <= 6 and not d[2] for p, d in zip(prima, dopo)), (prima, dopo))


@caso("niente di misurato negli ultimi 60 secondi: sopra il grafico solo «—», non «max 0%»", args=PRESTAZIONI)
def senza_massimo(w, nome):
    pronti(w)
    prima = w.chiedi(76, PG_CPU)
    w.chiedi(20, SONNO | CPU)
    vuoto = aspetta(lambda: storia(w, PG_CPU)[1] == 60, 4)
    dopo = w.chiedi(76, PG_CPU)
    w.chiedi(20, 0)
    ok(nome, prima == 2 and vuoto and dopo == 1 and aspetta(lambda: w.chiedi(76, PG_CPU) == 2, 4), (prima, bool(vuoto), dopo))


@caso("dopo una sospensione il pannello non comincia da un campione inventato (D6)", impostazioni=PANNELLO)
def pannello(w, nome):
    p = avvia(PROVA, "dorme")
    w.scegli("processo-prova", [p])
    aspetta(lambda: storia(w, 1000)[0] >= 4, 6)
    prima = [storia(w, g) for g in (1000, 1001)]
    w.chiedi(20, SONNO)
    vuoti = aspetta(lambda: storia(w, 1000)[0] < prima[0][0], 4)
    time.sleep(1.5)
    dopo = [storia(w, g) for g in (1000, 1001)]
    for _ in range(3):
        w.tasto(27)
    ok(nome, prima[0][0] >= 3 and vuoti and all(0 < d[0] <= 4 and d[1] == 0 for d in dopo), (prima, dopo))


@caso("contatori indietro: nessun numero enorme (D9)", impostazioni=PER_CPU)
def indietro(w, nome):
    p = avvia(PROVA, "dorme")
    letto = aspetta(lambda: w.chiedi(64, p.pid) >= 2, 5)
    w.chiedi(20, INDIETRO)
    alto = 0
    for _ in range(25):
        time.sleep(0.1)
        alto = max(alto, w.chiedi(64, p.pid), (tot(w, 0) or 0), (tot(w, 2) or 0) // 1000000)
    w.chiedi(20, 0)
    ok(nome, letto and alto <= 1002, (letto, alto))


@caso("totali che non si leggono più: restano per poco, poi vuoti, e tornano (D8)", args=PRESTAZIONI)
def vuoti(w, nome):
    pronti(w)
    quali = [0, 1, 2, 3, 5] + ([4] if tot(w, 4) else [])
    w.chiedi(20, IO | CPU | MEM | GPU)
    time.sleep(5)
    tenuti = [tot(w, i) is not None for i in quali]
    spariti = aspetta(lambda: all(tot(w, i) is None for i in quali), 9)
    visti = [tot(w, i) for i in quali]
    buchi = [storia(w, g)[2] for g in (PG_CPU, PG_MEM, PG_IO, PG_NET)]
    w.chiedi(20, 0)
    tornati = aspetta(lambda: all(tot(w, i) is not None for i in quali), 6)
    ok(nome, all(tenuti) and spariti and all(buchi) and tornati, (tenuti, visti, buchi, bool(tornati)))


@caso("scheda video che Windows conosce solo dopo: il suo grafico arriva (D12)", args=PRESTAZIONI + ("--scala=1.0",))
def scheda(w, nome):
    w.chiedi(20, DXGI)
    time.sleep(3)
    nessuna = tot(w, 4) is None
    w.chiedi(20, 0)
    ok(nome, nessuna and aspetta(lambda: tot(w, 4), 13), (nessuna, tot(w, 4)))


@caso("il tema di Windows cambia con [z]t aperto: i colori lo seguono (D10)", impostazioni=WINDOWS)
def tema(w, nome):
    w.chiedi(70, 1)
    diverso = w.chiedi(70) == 1
    testo, r = ctypes.create_unicode_buffer("ImmersiveColorSet"), ctypes.c_size_t()
    U.SendMessageTimeoutW(w.h, 0x001A, 0, ctypes.addressof(testo), 2, 5000, ctypes.byref(r))  # solo alla finestra di prova
    ok(nome, diverso and w.chiedi(70) == 2, (diverso, w.chiedi(70)))


# --- l'elenco ------------------------------------------------------------------------------------------
@caso("l'elenco non si legge più: lo dice, e poi torna (L5)", impostazioni=PER_CPU)
def elenco(w, nome):
    w.chiedi(20, LISTA)
    time.sleep(5)
    presto = w.chiedi(71)
    detto = aspetta(lambda: w.chiedi(71) == 2, 8)
    cpu = tot(w, 0)
    w.chiedi(20, 0)
    ok(nome, presto == 1 and detto and cpu is None and aspetta(lambda: w.chiedi(71) == 1, 4), (presto, bool(detto), cpu))


@caso("il thread della lettura si pianta: l'elenco lo dice lo stesso (L5)", impostazioni=PER_CPU)
def piantato(w, nome):
    righe = w.chiedi(77, 1)  # il tooltip della Memoria: in uso, e il clic
    w.chiedi(52, 1)  # nessuna lettura arriva alla finestra
    detto = aspetta(lambda: w.chiedi(71) == 2, 13)
    cpu, dopo = tot(w, 0), w.chiedi(77)
    w.chiedi(52, 0)
    ok(nome, detto and cpu is None and (righe, dopo) == (3, 2) and aspetta(lambda: w.chiedi(71) == 1, 4), (bool(detto), cpu, righe, dopo))


@caso("dopo una sospensione la CPU è vuota per un giro e l'ordine resta (D6)", impostazioni=PER_CPU)
def sonno(w, nome):
    time.sleep(1.5)
    riga = [w.chiedi(50, i) for i in range(3)]
    pid = riga[0] - 1
    w.chiedi(20, SONNO)
    vuota = aspetta(lambda: w.chiedi(64, pid) == 1, 3)
    dopo = [w.chiedi(50, i) for i in range(3)]
    ok(nome, vuota and dopo == riga and aspetta(lambda: w.chiedi(64, pid) >= 2, 3), (bool(vuota), riga == dopo))


@caso("tornando a Processi nel giro senza CPU: l'ordine si rifà appena la CPU c'è, anche col mouse sopra (D6)", impostazioni=PER_CPU)
def ritorno(w, nome):
    time.sleep(1.5)
    pid = w.chiedi(50, 0) - 1
    avvia(PROVA, "brevi", "lampo", "10", "8")
    w.chiedi(80, 1)  # Servizi
    w.chiedi(20, SONNO)
    vuota = aspetta(lambda: w.chiedi(64, pid) == 1, 3)
    w.chiedi(80, 0)
    w.chiedi(72, (600 & 0xFFFF) | (300 << 16))
    aspetta(lambda: w.chiedi(64, pid) >= 2, 3)
    cpu = [w.chiedi(64, w.chiedi(50, i) - 1) for i in range(12)]
    w.chiedi(72, 0)
    ok(nome, vuota and cpu == sorted(cpu, reverse=True) and cpu[0] > 2, (bool(vuota), cpu))


@caso("ordine fermo: i selezionati e il menu del filtro contano i vivi (L3)", impostazioni=BASE)
def vivi(w, nome):
    p = [avvia(PROVA, "dorme") for _ in range(3)]
    w.scegli("processo-prova", p)
    time.sleep(3.3)  # oltre FREEZE_KEYS
    w.chiedi(72, punto(w, p[0].pid))
    prima = (w.chiedi(78) - 1, w.chiedi(79, MEMORIA) - 1)
    p[2].termina()
    calati = aspetta(lambda: w.chiedi(66) - 1 == 2, 4)
    dopo, grigie = (w.chiedi(78) - 1, w.chiedi(79, MEMORIA) - 1), w.chiedi(9) - 1
    w.chiedi(72, 0)
    for _ in range(3):
        w.tasto(27)
    ok(nome, calati and prima == (3, 3) and dopo == (2, 2) and grigie == 1, (prima, dopo, grigie))


def stesso_numero(w):
    """Il suggerimento del filtro e il conteggio in fondo dicono lo stesso numero (devAsk 57): dà il numero, None se no.
    Il conteggio si legge prima e dopo: intanto il PC apre e chiude processi suoi."""
    for _ in range(10):
        a, s, b = (B["testo_frame"](w, i) for i in (2, 3, 2))
        if a == b:
            n = a.split(" ")[0]
            return n if s == "Filtra %s element%s…" % (n, "o" if n == "1" else "i") else None
    return None


@caso("suggerimento del filtro: lo stesso numero del conteggio in fondo, senza i finiti", impostazioni=PER_CPU)
@caso("suggerimento del filtro coi gruppi: lo stesso numero del conteggio in fondo, senza i finiti, anche con un gruppo chiuso", impostazioni=GRUPPI)
def suggerimento(w, nome):
    for _ in range(3):
        w.tasto(27)
    p = [avvia(PROVA, "dorme") for _ in range(3)]
    ci_sono = aspetta(lambda: all(w.chiedi(35, x.pid) == 2 for x in p), 4)
    time.sleep(3.3)  # oltre FREEZE_KEYS
    dentro = w.chiedi(72, (600 & 0xFFFF) | (300 << 16)) == 2  # il mouse sulla tabella: ordine fermo
    for x in p:
        x.termina()
    grigie = aspetta(lambda: all(w.chiedi(35, x.pid) == 1 for x in p) and w.chiedi(9) > 3, 4)
    fermo = stesso_numero(w)
    diversi = w.chiedi(30) != w.chiedi(66)  # le righe della vista sono più di quelle contate: il caso c'è
    w.chiedi(72, 0)
    w.testo("processo-prova")
    time.sleep(0.5)
    scritto = B["testo_frame"](w, 3)
    w.tasto(27)
    time.sleep(0.5)
    dopo, chiuso = stesso_numero(w), True
    if w.chiedi(67) > 1:  # coi gruppi: un clic sulla prima intestazione la chiude
        w.tasto(B["HOME"])  # la prima riga, con la sua intestazione sopra
        time.sleep(0.3)
        pid = w.chiedi(50, 0) - 1
        y = w.chiedi(65, pid) - 100000
        w.clic(600, y - 10)
        time.sleep(0.5)
        # la riga è uscita dalla vista: il totale non basta, intanto può nascere un processo
        chiuso = w.chiedi(65, pid) == 0 and stesso_numero(w)
        w.lontano()
        w.clic(600, y - 10)
    ok(nome, ci_sono and dentro and grigie and diversi and fermo and scritto == "" and dopo and chiuso,
       (bool(ci_sono), dentro, bool(grigie), diversi, fermo, scritto, dopo, chiuso))


@caso("suggerimento del filtro con un percorso scritto: non c'è, e tolto il filtro torna", impostazioni=BASE)
def suggerimento_percorso(w, nome):
    for _ in range(3):
        w.tasto(27)
    w.testo(r"C:\zqj\non-esiste.txt")
    vuota = aspetta(lambda: w.chiedi(30) == 1 and w.chiedi(22) % 10 > 1, 6)  # la ricerca è finita
    testi = [B["testo_frame"](w, i) for i in (2, 3)]
    w.tasto(27)
    time.sleep(0.5)
    ok(nome, vuota and testi == ["", ""] and stesso_numero(w), (bool(vuota), testi, B["testo_frame"](w, 3)))


@caso("suggerimento del filtro con l'elenco non aggiornato: nessun numero vecchio", impostazioni=PER_CPU)
def suggerimento_vecchio(w, nome):
    for _ in range(3):
        w.tasto(27)
    prima = stesso_numero(w)
    w.chiedi(20, LISTA)
    vecchio = aspetta(lambda: w.chiedi(71) == 2, 15)
    time.sleep(0.3)
    testi = [B["testo_frame"](w, i) for i in (2, 3)]
    w.chiedi(20, 0)
    torna = aspetta(lambda: w.chiedi(71) == 1 and stesso_numero(w), 6)
    ok(nome, prima and vecchio and testi == ["", ""] and torna, (prima, bool(vecchio), testi, torna))


def punto(w, pid):
    """Il mezzo della riga di pid, nell'area interna."""
    y = w.chiedi(65, pid) - 100000
    return (600 & 0xFFFF) | ((y + 10) << 16)


def conta_vivi(w, finiti):
    """I processi finiti sono ancora righe, e i conteggi (in fondo e dei gruppi) sono delle sole righe vive. Si contano le
    righe: il totale di prima non basta, perché intanto il PC apre e chiude processi suoi."""
    righe = []
    while (v := w.chiedi(50, len(righe))) > 0:
        righe.append(v - 1)
    vivi = sum(w.chiedi(35, p) == 2 for p in righe)
    gruppi = w.chiedi(67) - 1
    return all(p in righe and w.chiedi(35, p) != 2 for p in finiti) and w.chiedi(66) - 1 == vivi and gruppi in (0, vivi)


def nuovo(w, nome, filtro):
    """Ordine fermo col mouse su una riga vista a metà elenco: un processo nuovo entra, e quella riga non si muove."""
    for _ in range(3):
        w.tasto(27)
    if filtro:
        w.testo(filtro)
    time.sleep(3.3)  # oltre FREEZE_KEYS
    righe = [w.chiedi(50, i) - 1 for i in range(200)]
    visibili = [p for p in righe if p > 0 and 62 <= w.chiedi(65, p) - 100000 < 800]
    pid = visibili[len(visibili) * 3 // 4]
    y0 = w.chiedi(65, pid)
    dentro = w.chiedi(72, punto(w, pid)) == 2
    a, b = avvia(PROVA, "dorme"), avvia(PROVA, "dorme")
    entrati = aspetta(lambda: w.chiedi(35, a.pid) == 2 and w.chiedi(35, b.pid) == 2, 4)
    y1 = w.chiedi(65, pid)
    a.termina()
    b.termina()
    calati = aspetta(lambda: conta_vivi(w, (a.pid, b.pid)), 4)
    y2 = w.chiedi(65, pid)
    w.chiedi(72, 0)
    ok(nome, dentro and entrati and y0 == y1 == y2 and calati, (dentro, bool(entrati), y0, y1, y2, bool(calati)))


@caso("ordine fermo con i gruppi App: i nuovi entrano, la riga sotto il mouse no, i conteggi sono dei vivi (L2, L10)", impostazioni=GRUPPI)
def nuovo_app(w, nome):
    nuovo(w, nome, "")


@caso("ordine fermo con i gruppi per Tipo: i nuovi entrano e la riga sotto il mouse resta (L2, L10)", impostazioni=TIPO)
def nuovo_tipo(w, nome):
    time.sleep(1.5)  # finestre e servizi
    nuovo(w, nome, "")


@caso("ordine fermo con i gruppi per Utente: un nuovo entra nel gruppo del suo utente, non in «Non letto» (L2)", impostazioni=UTENTE)
def nuovo_utente(w, nome):
    a = avvia(PROVA, "dorme")
    w.testo("processo-prova")
    aspetta(lambda: w.chiedi(35, a.pid) == 2, 4)
    time.sleep(3.3)  # oltre FREEZE_KEYS
    w.chiedi(72, punto(w, a.pid))
    prima = w.chiedi(45, 6) - 100000
    nuovi = [avvia(PROVA, "dorme") for _ in range(3)]
    entrati = aspetta(lambda: all(w.chiedi(35, p.pid) == 2 for p in nuovi), 6)
    dopo = w.chiedi(45, 6) - 100000
    w.chiedi(72, 0)
    for _ in range(3):
        w.tasto(27)
    ok(nome, entrati and prima == dopo == 1, (bool(entrati), prima, dopo))


@caso("ordine fermo senza gruppi: i nuovi in fondo, il conteggio è dei vivi (L3)", impostazioni=PER_CPU)
def nuovo_piano(w, nome):
    nuovo(w, nome, "")


@caso("ordine fermo, gruppi e filtro senza risultati: un processo nuovo che passa il filtro compare (L2)", impostazioni=GRUPPI)
def nuovo_vuoto(w, nome):
    w.testo("processo-prova")
    w.chiedi(72, (600 & 0xFFFF) | (200 << 16))
    time.sleep(1.2)
    vuota = w.chiedi(30) == 1
    p = avvia(PROVA, "dorme")
    visto = aspetta(lambda: w.chiedi(35, p.pid) == 2, 4)
    w.chiedi(72, 0)
    for _ in range(3):
        w.tasto(27)
    ok(nome, vuota and visto, (vuota, bool(visto)))


@caso("mouse lasciato sulla tabella: le righe finite hanno un tetto e non si contano (L3)", impostazioni=PER_CPU)
@caso("lo stesso con i gruppi App: le righe finite hanno un tetto e non si contano (L3)", impostazioni=GRUPPI)
def tetto(w, nome):
    for _ in range(3):
        w.tasto(27)
    # Una riga che si vede: il caso di prima può aver scorso la lista
    riga = aspetta(lambda: next((p for p in (w.chiedi(50, i) - 1 for i in range(400)) if p > 0 and 150 <= w.chiedi(65, p) - 100000 < 500), 0), 4)
    dentro = w.chiedi(72, punto(w, riga)) == 2
    w.chiedi(81, 1)
    y0 = w.chiedi(65, riga)
    avvia(PROVA, "brevi", "soffio", "60", "6")
    time.sleep(10.5)
    finite, vista, grigie, fondo = w.chiedi(68) - 1, w.chiedi(30) - 1, w.chiedi(9) - 1, w.chiedi(66) - 1
    y1 = w.chiedi(65, riga)
    presa = (w.chiedi(81) - 1) / 1000
    w.chiedi(72, 0)
    ok(nome, dentro and 0 < finite <= 260 and fondo == vista - grigie and y0 == y1, (dentro, finite, vista, grigie, fondo, y0, y1, "presa più lunga %.2f ms" % presa))


@caso("lo stesso exe lanciato con il nome corto: un gruppo solo (L8)", impostazioni=GRUPPI)
def nome_corto(w, nome):
    corto = ctypes.create_unicode_buffer(1024)
    K.GetShortPathNameW(PROVA, corto, 1024)
    if "~" not in corto.value:
        ok(nome, False, "non provata: questo disco non ha i nomi corti")
        return
    w.testo("proces")  # il processo lanciato con il nome corto per Windows si chiama PROCES~1.EXE
    time.sleep(1.2)
    altri = w.chiedi(45, 6) - 100000
    a, b = avvia(PROVA, "dorme"), avvia(corto.value, "dorme")
    entrati = aspetta(lambda: w.chiedi(35, a.pid) == 2 and w.chiedi(35, b.pid) == 2, 6)
    gruppi = w.chiedi(45, 6) - 100000
    for _ in range(3):
        w.tasto(27)
    ok(nome, entrati and gruppi == altri + 1, (bool(entrati), altri, gruppi))


@caso("percorso senza unità: l'icona generica, non il segnaposto (L6)", impostazioni=BASE)
def icona(w, nome):
    p = avvia(PROVA, "dorme")
    w.testo("processo-prova")
    aspetta(lambda: w.chiedi(35, p.pid) == 2, 4)
    w.chiedi(73, p.pid)
    vista = aspetta(lambda: w.chiedi(74, p.pid) == 2, 5)
    for _ in range(3):
        w.tasto(27)
    ok(nome, vista)


@caso("priorità di base 9 e 11: un nome, non un numero (L9)", impostazioni=BASE)
def priorita(w, nome):
    numeri = [b for b in range(1, 32) if w.chiedi(75, b) == 1]
    ok(nome, not numeri, numeri)


# --- di chi è una finestra (L4) --------------------------------------------------------------------------
@caso("la cornice di un'app di Windows è dell'app che contiene; vuota, di nessuno (L4)", impostazioni=TIPO)
def cornice(w, nome):
    f = avvia(PROVA, "cornice")
    trova = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    mie = []

    def una(h, _):
        pid = W.DWORD()
        U.GetWindowThreadProcessId(W.HWND(h), ctypes.byref(pid))
        if pid.value == f.pid and U.IsWindowVisible(W.HWND(h)):
            mie.append(h)
        return True
    aspetta(lambda: U.EnumWindows(trova(una), 0) and mie, 4)
    time.sleep(2.2)
    vuota = w.chiedi(69, f.pid)  # 1 App con finestre, 2 In background
    c = avvia(PROVA, "cuore", str(mie[0]))
    time.sleep(2.5)
    tipi = (w.chiedi(69, f.pid), w.chiedi(69, c.pid))
    w.scegli("processo-prova", [f, c])
    w.scegli(str(c.pid), [c])
    w.canc()
    chiusi = aspetta(lambda: not f.vivo() and not c.vivo(), 4)
    for _ in range(3):
        w.tasto(27)
    ok(nome, vuota == 2 and tipi == (2, 1) and chiusi, (vuota, tipi, bool(chiusi)))


def main():
    a, voluti, exe = sys.argv[1:], [], B["ZT"]
    for i, x in enumerate(a):
        if x == "--caso":
            voluti.append(a[i + 1].casefold())
        if x == "--exe":
            exe = os.path.abspath(a[i + 1])
    if any(c == "z-t-dev" for _, _, c in B["F"]["finestre"]()):
        sys.exit("z-t-dev è già aperto (forse di chi usa il PC): non si tocca")
    scelti = [c for c in casi if not voluti or any(v in c[0].casefold() for v in voluti)]
    scelti.sort(key=lambda c: [(k[2], k[3]) for k in casi].index((c[2], c[3])))  # stessa finestra, casi vicini
    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    w, com = None, None
    try:
        for nome, fn, impostazioni, args in scelti:
            if w is None or com != (impostazioni, args) or w.p.poll() is not None:
                if w:
                    w.chiudi()
                com = (impostazioni, args)
                open(imp, "w", encoding="utf-8", newline="\r\n").write(impostazioni)
                w = B["Finestra"]([*args] + ([] if any(x.startswith("--scala") for x in args) else ["--scala=1"]), exe=exe)
            try:
                fn(w, nome)
            except (B["Fermo"], TypeError, IndexError) as e:
                ok(nome, False, "FERMO: %r" % e)
            finally:
                if w.p.poll() is None:
                    w.chiedi(20, 0)
                for p in Proc.tutti:
                    if p.pid != w.p.pid:
                        p.termina()
    finally:
        if w:
            w.chiudi()
        B["chiudi_tutti"]()
        if prima is not None:
            open(imp, "wb").write(prima)
        elif os.path.exists(imp):
            os.remove(imp)
    print("%d casi su %d, %d falliti" % (len(esiti), len(casi), esiti.count(False)))
    sys.exit(0 if esiti and all(esiti) else 1)


if __name__ == "__main__":
    main()
