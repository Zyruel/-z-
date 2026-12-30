# [z]f — l'ordine per Destinazione, l'icona dello zip in «Vai a» e l'avvio ridotto a icona, a soli messaggi
# (niente mouse né tastiera veri, niente appunti, nessun file aperto col suo programma):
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
#   copia con appunti e Cestino finti di finti.py, che qui scrive anche i comandi della shell (e non
#   elimina niente, salvo quanto detto in fondo); con --exe i blocchi che la chiedono (Canc, copia, quelli del 199 e
#   del 200) non girano, perché la build data agirebbe sul Cestino vero;
# - la copia nella stessa cartella prende il cursore mai mosso anche se intanto l'ordine ha tolto la selezione o si è
#   premuto Canc senza niente da eliminare o si sono fatti gesti sulla selezione in un'altra cartella, non dopo un
#   clic nel vuoto o un rettangolo su righe vuote. Nella copia finta Incolla copia il file scritto in
#   incolla-finto.txt, quando la prova la lascia andare (ZF_FINTI_VIA);
# - prompt 199: al primo arrivo delle righe del confronto la voce spinta fuori vista dalle righe vuote non resta
#   selezionata (nei due lati); per la copia nella stessa cartella contano solo le eliminazioni avvenute nella sua
#   lista (non un Maiusc+Canc annullato né un Canc nell'altro riquadro); Questo PC riletto non scorre sotto un
#   gesto;
# - prompt 200: quella del 199 anche quando il primo calcolo lungo del confronto ha finito (gruppi o filtro per
#   Stato, «Per contenuto»), una volta sola, e non sotto un gesto.
# Nella copia finta, con il file di ZF_FINTI_ELIMINA presente, Cestino e «delete» eliminano davvero i file della
# cartella di prova (senza Cestino né shell), e con ZF_FINTI_UNITA Questo PC ha 23 unità di rete finte.
# Fa la sua cartella di prova (z-f-prova\destinazione), con i collegamenti creati da PowerShell; la finestra parte
# ridotta, va sotto le altre senza attivarsi e si chiude per PID. In «Vai a» Invio si preme solo per «Confronta
# con…», su una cartella di prova, e per aprire uno zip della cartella di prova. Scrive
# impostazioni.txt, preferiti.txt e viste.txt di z-f-dev e li rimette; il resto (recenti) con dati-dev.sh:
#
#   bash prove/dati-dev.sh salva destinazione
#   python -I -X utf8 prove/destinazione-vaia-prova.py [--exe <file>] [--caso <testo>]… [--nuovi]
#   bash prove/dati-dev.sh rimetti destinazione
# --caso <testo> (ripetibile, mentre si corregge) fa girare solo i blocchi con un caso il cui nome contiene il testo;
# ogni blocco riparte da capo (finestra, impostazioni, viste). Con --nuovi solo i casi dei prompt 199 e 200. Esce con 1
# se un caso non torna. Un caso che non torna salva la foto e lo stato in build\destinazione-<numero>.png e .txt; una
# prova che si ferma, in build\destinazione-fermata.png e .txt (finti.py, salva_stato).
# Nella copia finta le attese guardano la finestra: WM_USER + 78 dice quante destinazioni e righe del confronto le
# mancano, e finita la parte in cui devono arrivare piano il resto si legge più in fretta (ZF_FINTI_RITMO_LNK e
# _CMP, file col numero di millisecondi). Nei blocchi che agiscono prima che arrivi la prima destinazione, il thread
# che le legge è tenuto fermo (il file del ritmo con «fermo») finché i gesti non sono fatti, e un'eliminazione aspetta
# che la copia finta l'abbia decisa: con le attese a tempo, su un PC carico, il caso falliva a torto (prompt 216).
# Con --exe restano le attese intere.
import ctypes, os, shutil, subprocess, sys, time

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, QUI)
import finti as FINTI_PY
from finti import (ALT, APPS, CTRL, DATI, DEL, DOWN, ENTER, ESC, F, F2, F6, FINTI_DIR, HOME, IMPOSTAZIONI, K, LEFT, LISTA,
                   INCOLLA, PROVE_DIR, RIGHT, SHIFT, TAB, U, UP, VUOTO, Esiti, Finestra, casi_voluti, compila_finti, disegnato,
                   SALVATE, fermati, in_fondo, lascia_andare, letti, lp, registro_agite, registro_finto, registro_righe,
                   ritaglio, salva_dati, salva_stato, scegli, scrivi_dati)

RADICE = os.path.join(PROVE_DIR, "destinazione")
LINK = 60                         # collegamenti nella cartella "zzlk": il doppio di quelli che si vedono
LENTO = 150                       # ms in più per leggere ogni collegamento
FILA = (258, 98, 262, 860)        # il bordo sinistro delle righe: lì si vede lo sfondo della riga col cursore
RIGHE = (258, 98, 1376, 860)      # le righe intere (senza anteprima)
FONDO = (260, 98, 261, 860)       # accanto alla pillola: il fondo delle righe selezionate
FUORI = VUOTO                     # la barra di stato: col mouse lì nessuna riga è sotto il mouse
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
# Il confronto del 199: in «sotto» un lato ha 3 collegamenti con le destinazioni per ultime, l'altro 40 con quelle
# prima: unite per Destinazione, le righe vuote spingono i 3 fuori vista
PS_CONFRONTO = r"""
'a', 'b' | ForEach-Object { Crea (Join-Path $r "conf\$_") 'radice' (Join-Path $r 't\a01.txt') }
1..3 | ForEach-Object { Crea (Join-Path $r 'conf\a\sotto') ('m{0}' -f $_) (Join-Path $r ('t\a{0:d2}.txt' -f (49 + $_))) }
1..40 | ForEach-Object { Crea (Join-Path $r 'conf\b\sotto') ('d{0:d2}' -f $_) (Join-Path $r ('t\a{0:d2}.txt' -f $_)) }
"""
# Nella copia finta, oltre a quelli di finti.py: Copia, Taglia ed Elimina scrivono nel registro, e
# Elimina (Maiusc+Canc) si ferma lì, senza la shell che chiederebbe conferma ed eliminerebbe davvero (col file di
# ZF_FINTI_ELIMINA, sotto, la copia elimina da sé i file di prova)
FINTI_DI_QUI = (
    ("app/z-f/shell.cpp", '    bool cut = !strcmp(verb, "cut");\n',
     '    for (uint32_t ei : items) fintiScrivi(L"shell", std::wstring(verb, verb + strlen(verb)) + L" " + A.cur->name(A.cur->e[ei]));\n'
     '    bool cut = !strcmp(verb, "cut");\n'),
    # «delete» arriva fino al thread della shell, ma la shell non si chiama mai: con il file di ZF_FINTI_ELIMINA i
    # file della cartella di prova si eliminano (confermato), senza il file restano (annullato)
    ("app/z-f/shell.cpp", "    smInvoke(cm, r, r->verb.c_str(), verbW.c_str(), r->shift, false, false);\n",
     '    if (r->verb != "delete") smInvoke(cm, r, r->verb.c_str(), verbW.c_str(), r->shift, false, false);\n'
     '    else if (wchar_t m[MAX_PATH]; GetEnvironmentVariableW(L"ZF_FINTI_ELIMINA", m, MAX_PATH) && GetFileAttributesW(m) != INVALID_FILE_ATTRIBUTES)\n'
     '        for (const std::wstring& n : r->names)\n'
     '            if (std::wstring p = r->folder + L"\\\\" + n; p.find(L"\\\\z-f-prova\\\\") != std::wstring::npos) DeleteFileW(p.c_str());\n'
     # la marca è letta: la prova la può togliere (attende questa riga)
     '    if (r->verb == "delete") fintiScrivi(L"fatto", L"delete");\n'),
    # lo stesso per il Cestino: con il file, il lavoro parte davvero (sulla copia finta) e toglie i file; senza, si
    # ferma lì, come in FINTI di finti.py
    ("app/z-f/fileops.cpp", '    for (const std::wstring& s : src) fintiScrivi(L"cestino", s.substr(s.find_last_of(L\'\\\\\') + 1));\n    return;\n',
     '    for (const std::wstring& s : src) fintiScrivi(L"cestino", s.substr(s.find_last_of(L\'\\\\\') + 1));\n'
     '    if (wchar_t m[MAX_PATH]; !GetEnvironmentVariableW(L"ZF_FINTI_ELIMINA", m, MAX_PATH) || GetFileAttributesW(m) == INVALID_FILE_ATTRIBUTES) return;\n'),
    ("app/z-f/fileops.cpp", "    std::vector<FoOut> out = foRun(j->hwnd, FK_RECYCLE, items, j->hr, j->aborted);\n",
     "    std::vector<FoOut> out(items.size());\n"
     '    for (size_t i = 0; i < items.size(); i++)\n'
     '        out[i].done = items[i].path.find(L"\\\\z-f-prova\\\\") != std::wstring::npos && DeleteFileW(items[i].path.c_str());\n'),
    # Questo PC con 23 unità di rete finte (D: … Z:), senza i percorsi di rete veri: la destinazione segue il
    # nome, e a ogni rilettura l'ordine si inverte
    ("app/z-f/listing.cpp", "static void listRun(std::unique_ptr<ListRequest> r) {\n",
     "static volatile LONG g_fintoGiro = 0;\n"
     "static void listRun(std::unique_ptr<ListRequest> r) {\n"),
    ("app/z-f/listing.cpp", "        DWORD n = GetLogicalDriveStringsW(511, buf);\n",
     "        DWORD n = GetLogicalDriveStringsW(511, buf);\n"
     '        const bool finte = GetEnvironmentVariableW(L"ZF_FINTI_UNITA", nullptr, 0) != 0;\n'
     "        if (finte) {\n"
     "            InterlockedIncrement(&g_fintoGiro);\n"
     "            n = 0;\n"
     "            for (wchar_t c = L'D'; c <= L'Z'; c++) { buf[n++] = c; buf[n++] = L':'; buf[n++] = L'\\\\'; buf[n++] = 0; }\n"
     "            buf[n] = 0;\n"
     "        }\n"),
    ("app/z-f/listing.cpp", "            UINT t = GetDriveTypeW(d);\n", "            UINT t = finte ? DRIVE_REMOTE : GetDriveTypeW(d);\n"),
    ("app/z-f/listing.cpp", "        for (const NetPlace& np : netPlacesRead()) {",
     "        for (const NetPlace& np : finte ? std::vector<NetPlace>() : netPlacesRead()) {"),
    ("app/z-f/links.cpp", '        std::wstring to = d ? d->unc : L"";\n',
     '        std::wstring to = d ? d->unc : L"";\n'
     '        if (GetEnvironmentVariableW(L"ZF_FINTI_UNITA", nullptr, 0)) {\n'
     "            const wchar_t c = A.cur->name(e)[0];\n"
     '            to = L"\\\\\\\\server\\\\";\n'
     "            to += (wchar_t)((g_fintoGiro & 1) ? L'a' + (c - L'D') : L'z' - (c - L'D'));\n"
     "        }\n"),
    # la rilettura di Questo PC, come per un'unità collegata, senza aspettare che ne arrivi una
    ("app/z-f/input.cpp", "    case WM_DEVICECHANGE: // unità collegata o scollegata, disco inserito o tolto\n",
     "    case WM_DEVICECHANGE: // unità collegata o scollegata, disco inserito o tolto\n"
     "        if (wp == 0x7F01) { panesDrivesChanged(); return TRUE; }\n"),
    # Le attese della prova. fintiRallenta è il testDelay del rallentamento var, ma se il file della variabile ritmo c'è
    # ogni collegamento (o gruppo del confronto) si rallenta del numero scritto lì invece che del solito
    ("core/text.cpp", "static void fintiAspetta() {\n",
     'static void fintiRallenta(const wchar_t* var, const wchar_t* ritmo) {\n'
     '    wchar_t ms[16], p[MAX_PATH], s[16] = {};\n'
     '    if (GetEnvironmentVariableW(var, ms, 16) - 1u >= 15u) return;\n'
     '    DWORD d = (DWORD)_wtoi(ms);\n'
     '    if (GetEnvironmentVariableW(ritmo, p, MAX_PATH))\n'
     '        if (FILE* f = _wfsopen(p, L"r", 0x40)) { fgetws(s, 16, f); fclose(f); d = (DWORD)_wtoi(s); }\n'
     '    Sleep(d);\n'
     '}\n'
     'static void fintiAspetta() {\n'),
    # «fermo» nel file del ritmo: la lettura aspetta che la prova lo cambi o lo tolga (al più 30 s), così i gesti che
    # devono arrivare prima della destinazione non dipendono da quanto è carico il PC
    ("core/text.cpp", '    if (GetEnvironmentVariableW(ritmo, p, MAX_PATH))\n'
     '        if (FILE* f = _wfsopen(p, L"r", 0x40)) { fgetws(s, 16, f); fclose(f); d = (DWORD)_wtoi(s); }\n',
     '    const DWORD solito = d;\n'
     '    if (GetEnvironmentVariableW(ritmo, p, MAX_PATH))\n'
     '        for (int i = 0; i < 1500; i++) {\n'
     '            s[0] = 0;\n'
     '            d = solito;\n'
     '            if (FILE* f = _wfsopen(p, L"r", 0x40)) { fgetws(s, 16, f); fclose(f); d = (DWORD)_wtoi(s); }\n'
     '            if (wcscmp(s, L"fermo")) break;\n'
     '            Sleep(20);\n'
     '        }\n'),
    ("app/z-f/links.cpp", 'testDelay(L"ZF_LNK_LENTO");', 'fintiRallenta(L"ZF_LNK_LENTO", L"ZF_FINTI_RITMO_LNK");'),
    # ogni giro del timer 28 del confronto, contato solo quando il caso lo chiede (ZF_FINTI_TIC)
    ("app/z-f/compare.cpp", "static void cmpProgressTick(HWND hwnd) {\n",
     "static void cmpProgressTick(HWND hwnd) {\n"
     "    if (GetEnvironmentVariableW(L\"ZF_FINTI_TIC\", nullptr, 0)) fintiScrivi(L\"tic\", L\"\");\n"),
    ("app/z-f/compare.cpp", 'testDelay(L"ZF_CONTENUTO_LENTO");',
     'fintiRallenta(L"ZF_CONTENUTO_LENTO", L"ZF_FINTI_RITMO_CMP");'),
    # il collegamento che il thread sta leggendo, fuori dalla coda e non ancora consegnato
    ("app/z-f/links.cpp", "static DWORD WINAPI linksThread(void*) {\n",
     "static volatile LONG g_fintoLk = 0;\n"
     "static DWORD WINAPI linksThread(void*) {\n"),
    ("app/z-f/links.cpp", "        if (LK.next < LK.queue.size()) { j = LK.queue[LK.next++]; have = true; }\n",
     "        if (LK.next < LK.queue.size()) { j = LK.queue[LK.next++]; have = true; g_fintoLk = 1; }\n"),
    ("app/z-f/links.cpp", "        std::shared_ptr<WinLive> live = LK.live;\n        HWND hwnd = LK.hwnd;\n",
     "        std::shared_ptr<WinLive> live = LK.live;\n        HWND hwnd = LK.hwnd;\n        g_fintoLk = 0;\n"),
    # quanto manca alla finestra: destinazioni da leggere o consegnare, righe del confronto in calcolo, cartelle in
    # lettura o in rilettura (F5) nei due riquadri, il primo calcolo del confronto non ancora finito (prima che il
    # risultato arrivi non c'è nessuna riga in calcolo) e la sua regola sul cursore da applicare, se nessun gesto la tiene
    ("app/z-f/input.cpp", "    if (msg == g_msgSeparate && msg) {",
     "    if (msg == WM_USER + 78) {\n"
     "        size_t n = A.pair.cmpBusy + (A.loading || A.refreshInFlight ? 1 : 0);\n"
     "        for (int k = 0; k < (int)A.panes.size(); k++)\n"
     "            if (k != A.pane) n += A.panes[(size_t)k].st.loading || A.panes[(size_t)k].st.refreshInFlight ? 1 : 0;\n"
     "        if (A.pair.on && A.pair.compare && A.cur && (!A.cur->cmpDone || (A.pair.cmpCursorDue && !rowsHeld()))) n++;\n"
     "        if (LK.wake) {\n"
     "            EnterCriticalSection(&LK.lock);\n"
     "            n += LK.queue.size() - LK.next + g_fintoLk + (LK.live == WIN_LIVE ? LK.done.size() : 0);\n"
     "            LeaveCriticalSection(&LK.lock);\n"
     "        }\n"
     "        return (LRESULT)n;\n"
     "    }\n"
     "    if (msg == g_msgSeparate && msg) {"),
)


def prepara():
    shutil.rmtree(RADICE, ignore_errors=True)
    for d in ("primi", os.path.join("primi", "sotto1"), os.path.join("primi", "sotto2"), "zzlk", "t", "cartella", "corta"):
        os.makedirs(os.path.join(RADICE, d))
    for n in ["zz.txt"] + ["a%02d.txt" % i for i in range(1, LINK)]:
        open(os.path.join(RADICE, "t", n), "w").close()
    os.makedirs(os.path.join(RADICE, "acc"))
    for i in range(1, LINK):  # 59 file con la è: il 20° chiesto con la È (prompt 211, viewIndexOfName)
        open(os.path.join(RADICE, "acc", "\u00e8%02d.txt" % i), "w").close()
    open(os.path.join(RADICE, "zzlk", "normale.txt"), "w").close()  # senza destinazione: resta in fondo
    for n in ("archivio.zip", "recente.zip"):
        open(os.path.join(RADICE, n), "wb").write(b"PK\x05\x06" + b"\0" * 18)  # uno zip vuoto
    for d in ("elim", os.path.join("conf", "a", "sotto"), os.path.join("conf", "b", "sotto")):
        os.makedirs(os.path.join(RADICE, d))
    open(os.path.join(RADICE, "altro.txt"), "w").close()  # il file che si elimina nell'altro riquadro
    ps = os.path.join(RADICE, "link.ps1")
    open(ps, "w", encoding="utf-8-sig").write(PS_LINK % (LINK - 1) + PS_CONFRONTO)
    subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps, RADICE], check=True,
                   capture_output=True)
    os.remove(ps)
    for i in range(1, 7):
        shutil.copy(os.path.join(RADICE, "zzlk", "l%02d.lnk" % i), os.path.join(RADICE, "elim"))
    for i in range(1, 13):
        shutil.copy(os.path.join(RADICE, "zzlk", "l%02d.lnk" % i), os.path.join(RADICE, "corta"))


def main():
    a = sys.argv[1:]
    finti = "--exe" not in a
    voluti = casi_voluti(a)
    if "--nuovi" in a and not finti:
        sys.exit("--nuovi vuole la copia finta: senza --exe")
    # la copia finta si compila dopo la scelta dei blocchi (in fondo): il suo posto è già noto
    exe = os.path.join(FINTI_DIR, "build", "z-f-dev.exe") if finti else a[a.index("--exe") + 1]
    finto = os.path.dirname(os.path.abspath(exe))
    registro = registro_finto(finto, via=finti)
    incolla = os.path.join(finto, "incolla-finto.txt")
    ritmo_lnk, ritmo_cmp = os.path.join(finto, "ritmo-lnk"), os.path.join(finto, "ritmo-cmp")
    marca = os.path.join(finto, "elimina-finto")
    if finti:
        os.environ["ZF_FINTI_INCOLLA"] = incolla
        os.environ["ZF_FINTI_ELIMINA"] = marca
        os.environ["ZF_FINTI_RITMO_LNK"], os.environ["ZF_FINTI_RITMO_CMP"] = ritmo_lnk, ritmo_cmp
    solo_nuovi = "--nuovi" in a
    # Finestra.pronte resta None: l'avvio aspetta l'attesa intera. Uscendo prima sugli schermi già visti (come nella
    # suite del filtro) il caso «un riconfronto dopo il primo calcolo finito» falliva nel giro intero
    nuovi = {
        "impostazioni.txt": IMPOSTAZIONI.replace("colonne=tipo", "colonne=destinazione,tipo")
                                             .replace("anteprima=1", "anteprima=0"),
        "preferiti.txt": os.path.join(RADICE, "archivio.zip") + "\n" + os.path.join(RADICE, "cartella") + "\n",
    }
    viste = os.path.join(DATI, "viste.txt")  # la vista di Questo PC
    os.environ["ZF_LNK_LENTO"] = str(LENTO)  # lo eredita la finestra di prova
    w = Finestra()
    esiti = Esiti(lambda nome, n: salva_stato(w, "destinazione-%d" % n, "caso non riuscito: " + nome))
    FINTI_PY.SALVA = lambda perche: salva_stato(w, "destinazione-fermata", "%s (blocco %s)" % (perche, blocco_ora))
    blocco_ora = ""
    ok = esiti.ok
    blocchi, tutti = [], []  # (funzione, nomi dei suoi casi) e tutti i nomi, nell'ordine in cui girano
    colore = prima_riga = selezionata = testa_zzlk = None  # li prende riferimenti()
    nuova = os.path.join(RADICE, "zzlk", "000")  # la cartella creata da fuori per far rileggere «zzlk»

    def blocco(f, casi=None):
        """f è un blocco: riparte da capo e fa i suoi casi (i nomi li dice il sorgente; quelli composti a parte)."""
        casi = casi or letti(f, ("ok", "canc"))[0]
        blocchi.append((f, casi))
        tutti.extend(casi)
        return f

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
        for _ in range(abs(scatti)):
            w.post(0x20A, ((120 if scatti > 0 else -120) & 0xFFFF) << 16, w.sullo_schermo(600, 400))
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
        w.con([ALT], LEFT)  # Alt+←
        time.sleep(0.8)

    def rileggi(cartella="zzlk"):
        """Le destinazioni della cartella si rileggono alla prossima apertura: il file riscritto ha un'altra data."""
        for n in os.listdir(os.path.join(RADICE, cartella)):
            os.utime(os.path.join(RADICE, cartella, n))

    def agisce(gesto):
        """Che cosa ha fatto il tasto: le righe nuove del registro."""
        prima = len(registro_agite(registro))
        gesto()
        time.sleep(0.8)
        return registro_agite(registro)[prima:]

    AZIONI = (("Canc", lambda: w.tasto(DEL)), ("Ctrl+C", lambda: w.con([CTRL], ord("C"))),
              ("Ctrl+X", lambda: w.con([CTRL], ord("X"))), ("Maiusc+Canc", lambda: w.con([SHIFT], DEL)),
              ("Invio", lambda: w.tasto(ENTER)))

    def da_incollare(cartella, nome):
        """Il file che il prossimo Ctrl+V della copia finta incolla."""
        with open(incolla, "w", encoding="utf-8") as f:
            f.write(os.path.join(RADICE, cartella, nome))

    def scrivi(f, testo):
        with open(f, "w", encoding="utf-8") as g:
            g.write(testo)

    def pendenti():
        """Quanto manca alla finestra (solo copia finta); senza risposta, qualcosa."""
        return w.chiedi(0x400 + 78, se_muta=1)

    def fermo(quiete=0.5, massimo=30.0):
        """Aspetta che alla finestra non manchi più niente per `quiete` secondi di fila."""
        fine, da = time.monotonic() + massimo, None
        while time.monotonic() < fine:
            if pendenti():
                da = None
            elif da is None:
                da = time.monotonic()
            elif time.monotonic() - da >= quiete:
                return
            time.sleep(0.05)
        fermati("la finestra dopo %d s non ha finito: ciò che si guarderebbe non direbbe niente" % massimo)

    def arrivate():
        """Le destinazioni tutte lette e a schermo. Nella copia finta i gesti di prima si leggono al passo di sempre
        (ZF_LNK_LENTO), poi il resto arriva a 30 ms l'uno: ancora una alla volta, col riordino a ogni arrivo."""
        if not finti:
            time.sleep(LINK * LENTO / 1000 + 2.0)
            return
        w.aspetta_letti(0.3)
        scrivi(ritmo_lnk, "30")
        fermo()
        os.remove(ritmo_lnk)

    def entra(nome):
        """Dalla cartella di prova nella sottocartella: il filtro lascia solo lei, Invio la apre."""
        w.testo(nome)
        w.tasto(ENTER)

    def apri_zzlk():
        """entra("zzlk"), e torna appena la sua lista è a schermo (in quella di partenza la colonna Destinazione
        non c'è): i tasti e il mouse mandati dopo trovano lei, con quasi tutte le destinazioni ancora da leggere."""
        entra("zzlk")
        for _ in range(200):
            ora = ritaglio(F["cattura"](w.h, False, 10), TESTA)
            if ora == testa_zzlk:
                return
        # le due intestazioni confrontate: la foto presa dopo non dice se la lista è arrivata tardi o è diversa
        os.makedirs(SALVATE, exist_ok=True)
        for nome, pix in (("testa-attesa", testa_zzlk), ("testa-ora", ora)):
            F["png"](os.path.join(SALVATE, "destinazione-fermata-%s.png" % nome), TESTA[2] - TESTA[0],
                     TESTA[3] - TESTA[1], pix)
        fermati("zzlk non si è aperta")

    def apri_zzlk_fermo():
        """apri_zzlk() col thread delle destinazioni fermo: i gesti dopo arrivano di sicuro prima della prima
        destinazione. arrivate() lo lascia andare."""
        if finti:
            scrivi(ritmo_lnk, "fermo")
        apri_zzlk()

    def riparti_in_zzlk():
        """riparti(), poi in «zzlk» con quasi tutte le destinazioni ancora da leggere."""
        riparti()
        rileggi()
        apri_zzlk_fermo()

    def su():
        w.con([ALT], UP)  # Alt+↑: la cartella sopra
        pronta()

    def pronta():
        """La lista di adesso è arrivata: i gesti dopo (il filtro, un clic sull'intestazione) non cadono su una lista in
        lettura. Con --exe non si può chiedere, e si aspetta."""
        if finti:
            fermo()
        else:
            time.sleep(0.8)

    def da_capo(testo=None):
        """La finestra chiusa, le impostazioni riscritte e le viste tolte: un blocco parte uguale da solo e dopo gli
        altri."""
        for f in (ritmo_lnk, ritmo_cmp):  # prima di chiudere: una lettura tenuta ferma la farebbe aspettare
            if os.path.exists(f):
                os.remove(f)
        w.chiudi()
        for f in (viste, marca):
            if os.path.exists(f):
                os.remove(f)
        scrivi_dati("impostazioni.txt", testo or nuovi["impostazioni.txt"])  # dopo la chiusura, che può salvarle

    def apri_primi():
        da_capo()
        w.apri(os.path.abspath(exe), os.path.join(RADICE, "primi"))

    def ordine_destinazione():
        """Per Destinazione, con un clic sulla sua intestazione: resta della scheda, anche nelle cartelle dopo. Il clic
        solo a lista arrivata (prima non c'è la colonna), e l'intestazione deve cambiare."""
        pronta()
        prima = w.resta(TESTA)
        w.clic(*TESTA_DESTINAZIONE)
        w.post(0x200, 0, lp(*FUORI))  # via il mouse dall'intestazione
        if w.resta(TESTA) == prima:
            fermati("il clic sull'intestazione di Destinazione non ha cambiato l'intestazione")

    def riferimenti():
        """I colori della riga col cursore e di quella selezionata, e l'intestazione di «zzlk»: una volta."""
        nonlocal colore, prima_riga, selezionata, testa_zzlk
        if colore is not None:
            return
        apri_primi()
        ordine_destinazione()
        colore = righe_della_fila()[13]  # lo sfondo della riga col cursore (la prima)
        prima_riga = riga_cursore()
        selezionata = fondo_righe()[13]  # e il suo fondo di riga selezionata
        su()
        entra("zzlk")
        testa_zzlk = w.resta(TESTA)

    def riparti():
        """La finestra da capo in ordine per Destinazione, sulla cartella di prova col cursore su «primi»: di qui un
        caso entra in «zzlk»."""
        riferimenti()
        apri_primi()
        ordine_destinazione()
        su()

    def apri_confronto(sinistra, destra):
        """La finestra del confronto di due cartelle, appena aperta; quella di partenza si chiude."""
        nonlocal w
        w = Finestra()
        w.apri(os.path.abspath(exe), os.path.join(RADICE, sinistra))
        note = set(w.mie())
        w.con([ALT], ord("C"))  # «Confronta con…»
        time.sleep(0.8)
        w.testo(os.path.join(RADICE, destra))
        time.sleep(1.0)
        w.tasto(ENTER)
        nuova_finestra = w.altra_finestra(note)
        if not nuova_finestra:
            fermati("la finestra del confronto non si è aperta")
        origine, w.h = w.h, nuova_finestra
        in_fondo(w.h)
        U.EnableWindow(w.h, False)
        # La finestra di partenza si chiude: finché la coda delle destinazioni è sua, quella del confronto, che qui
        # non si attiva, non le legge (linksQueueCurrent)
        U.PostMessageW(origine, 0x10, 0, 0)
        # In sottofondo (ZF_DIETRO) l'attivazione non arriva mai, e senza di lei il caso «un riconfronto dopo il primo
        # calcolo finito» agisce su un'altra voce: il WM_ACTIVATE glielo manda la prova, a finestra di partenza chiusa
        time.sleep(1.5)
        U.PostMessageW(w.h, 0x6, 1, 0)

    def confronta(sinistra, destra):
        """La finestra del confronto di due cartelle, con le destinazioni dei due lati lette e per nome."""
        if finti:
            scrivi(ritmo_lnk, "0")  # qui conta solo ciò che si trova a cose fatte
        apri_confronto(sinistra, destra)
        time.sleep(1.0)
        w.tasto(0x74)  # F5: la coda passa a questa
        if not finti:
            arrivate()
            arrivate()  # i due lati
            return
        w.aspetta_letti(0.3)
        fermo()
        os.remove(ritmo_lnk)

    def punto(x, y):
        return w.resta((x, y, x + 1, y + 1))

    def ultime_tre(x):
        """Il fondo delle ultime tre righe del confronto scorso in fondo, dove stanno i tre collegamenti."""
        return {punto(x, y) for y in (801, 827, 853)}

    del_confronto = nuovi["impostazioni.txt"].replace("colonne=destinazione,tipo,data,dimensione", "colonne=destinazione")
    del_confronto = del_confronto.replace("barra_laterale=1", "barra_laterale=0")

    copia_corta = os.path.join(RADICE, "corta", "l05 (2).lnk")

    def confronto_corta(rilette=True):
        """La finestra del confronto di «corta» (12 collegamenti in cima, poi solo righe vuote) e «zzlk», senza la
        copia di l05, ordinata per Destinazione. rilette: le destinazioni di «corta», il lato attivo, da rileggere."""
        da_capo(del_confronto)
        if os.path.exists(copia_corta):
            os.remove(copia_corta)
        confronta("corta", "zzlk")
        if rilette:
            rileggi("corta")
            w.tasto(0x74)  # F5 rilegge solo il lato attivo
            time.sleep(0.3)
        w.clic(385, 84)

    def clic_in_coda(x, y):
        """Un clic su ciò che compare solo col mouse sopra: i tre messaggi tutti in coda prima che la finestra legga il
        movimento (il suo thread fermo intanto). Il mouse vero è altrove, quindi al movimento arriva subito
        WM_MOUSELEAVE: letto prima del tasto giù toglieva l'imbuto, e il clic ordinava invece di filtrare."""
        w.aspetta_letti()
        t = K.OpenThread(0x0002, False, U.GetWindowThreadProcessId(w.h, None))  # THREAD_SUSPEND_RESUME
        if not t:
            fermati("il thread della finestra non si ferma")
        K.SuspendThread(t)
        try:
            w.clic(x, y)
        finally:
            K.ResumeThread(t)
            K.CloseHandle(t)

    def copia_fatta(copia):
        """Lascia andare la copia finta che aspetta, poi la rilettura e la destinazione della copia."""
        lascia_andare()
        fine = time.monotonic() + 8
        while not os.path.exists(copia) and time.monotonic() < fine:
            time.sleep(0.05)
        time.sleep(2.0)
        fermo()

    def casi_199():
        if not finti:
            return  # premono Canc e riconoscono cosa ha fatto dal registro finto: con --exe toccherebbero il Cestino vero

        def elimina_davvero(si):
            if si:
                open(marca, "w").close()
            elif os.path.exists(marca):
                os.remove(marca)

        def elimina(gesto, davvero, segno):
            """Un'eliminazione: la marca resta finché la copia finta non ha deciso (segno nel registro). Il menu della
            shell di «delete» si costruisce su un thread e può durare più di 1,5 s: con l'attesa a tempo la marca si
            toglieva prima, e una conferma diventava un annullamento (prompt 216)."""
            elimina_davvero(davvero)
            prima = len(registro_righe(registro))
            gesto()
            fine = time.monotonic() + 30
            while not any(r.startswith(segno) for r in registro_righe(registro)[prima:]):
                if time.monotonic() > fine:
                    fermati("l'eliminazione non è arrivata: nel registro non c'è «%s»" % segno)
                time.sleep(0.05)
            time.sleep(1.5)  # l'esito arriva alla finestra prima di quello della copia
            elimina_davvero(False)

        # --- confronto: al primo arrivo delle righe la voce spinta fuori vista non resta selezionata ---------------
        def in_sotto(sinistra, destra):
            """Il confronto di conf\\<sinistra> e conf\\<destra> per Destinazione, dentro «sotto» per la seconda
            volta: le destinazioni sono in memoria, quindi le liste nascono in ordine e poi arrivano le righe."""
            confronta(os.path.join("conf", sinistra), os.path.join("conf", destra))
            w.clic(385, 84)
            time.sleep(0.6)
            w.post(0x200, 0, lp(*FUORI))
            w.testo("sotto")
            w.tasto(ENTER)
            arrivate()
            w.con([ALT], UP)
            fermo(1.0)
            w.tasto(ENTER)
            fermo(1.0)

        @blocco
        def confronto_entrando():
            da_capo(del_confronto)
            in_sotto("a", "b")
            fatto = agisce(lambda: w.tasto(DEL))
            ok("confronto entrando in una cartella, a sinistra solo righe vuote in vista: Canc non agisce", fatto == [])
            if fatto:
                print("      ", fatto)
            rotella(-40)
            time.sleep(0.5)
            prima = len(ultime_tre(300)) == 1  # i tre collegamenti di sinistra, spinti in fondo
            w.tasto(0x74)  # F5: un riconfronto non sposta più niente
            arrivate()
            time.sleep(1.5)  # niente deve cambiare: anche un esito in ritardo si vedrebbe
            ok("confronto, scorso in fondo: nessuno dei tre a sinistra è selezionato, neanche dopo un riconfronto",
               prima and len(ultime_tre(300)) == 1)

        @blocco
        def confronto_lato_che_non_comanda():
            da_capo(del_confronto)
            in_sotto("b", "a")
            rotella(-40)
            time.sleep(0.5)
            ok("confronto, lo stesso nel lato che non comanda: a destra niente resta selezionato fuori vista",
               len(ultime_tre(1360)) == 1)

        # --- la copia nella stessa cartella: contano le eliminazioni avvenute nella sua lista ------------------------
        elim = os.path.join(RADICE, "elim")
        copia = os.path.join(elim, "l05 (2).lnk")

        def rimetti_elim():
            for i in range(1, 7):
                n = "l%02d.lnk" % i
                if not os.path.exists(os.path.join(elim, n)):
                    shutil.copy(os.path.join(RADICE, "zzlk", n), elim)
            if os.path.exists(copia):
                os.remove(copia)
            time.sleep(1.0)

        def nuova_lista():
            """Fuori da «elim» e di nuovo dentro: il cursore torna mai mosso."""
            su()
            w.testo("elim")
            w.tasto(ENTER)
            fermo(1.0)

        def incolla_l05():
            da_incollare("elim", "l05.lnk")
            w.con([CTRL], ord("V"))

        def canc_dopo():
            copia_fatta(copia)
            return agisce(lambda: w.tasto(DEL))

        @blocco
        def copia_e_eliminazioni():
            da_capo()
            rimetti_elim()
            w.apri(os.path.abspath(exe), elim)
            pronta()
            w.clic(*TESTA_DESTINAZIONE)
            fermo(1.0)
            nuova_lista()
            incolla_l05()
            # annullato: la shell finta non elimina. Il suo esito arriva prima della copia: contato per sbaglio, il
            # cursore non ci andrebbe
            elimina(lambda: w.con([SHIFT], DEL), False, "fatto delete")
            primo = canc_dopo()
            ok1 = primo == ["cestino l05 (2).lnk"]
            rimetti_elim()
            nuova_lista()
            incolla_l05()
            elimina(lambda: w.con([SHIFT], DEL), True, "fatto delete")  # confermato: il file selezionato se ne va
            secondo = canc_dopo()
            ok2 = len(secondo) == 1 and secondo[0].startswith("cestino l0") and "(2)" not in secondo[0]
            ok("Maiusc+Canc annullato: il cursore va sulla copia; confermato, no", ok1 and ok2)
            if not (ok1 and ok2):
                print("      ", primo, secondo)
            rimetti_elim()

            nuova_lista()
            w.con([ALT, SHIFT], RIGHT)  # Alt+Shift+→: un secondo riquadro
            time.sleep(1.0)
            w.con([ALT], UP)  # la cartella sopra, a destra
            time.sleep(1.0)
            w.testo("altro")
            time.sleep(0.5)
            w.tasto(F6)  # a sinistra
            incolla_l05()
            w.tasto(F6)  # a destra
            elimina(lambda: w.tasto(DEL), True, "cestino ")
            tolto = not os.path.exists(os.path.join(RADICE, "altro.txt"))
            w.tasto(F6)  # a sinistra
            primo = canc_dopo()
            ok1 = tolto and primo == ["cestino l05 (2).lnk"]
            rimetti_elim()
            nuova_lista()
            incolla_l05()
            elimina(lambda: w.tasto(DEL), True, "cestino ")  # nel Cestino, qui: avvenuto
            secondo = canc_dopo()
            ok2 = len(secondo) == 1 and secondo[0].startswith("cestino l0") and "(2)" not in secondo[0]
            ok("Canc nell'altro riquadro: il cursore va lo stesso sulla copia; in questo, no", ok1 and ok2)
            if not (ok1 and ok2):
                print("      ", tolto, primo, secondo)
            rimetti_elim()

        # --- Questo PC riletto sotto un gesto: non scorre ----------------------------------------------------------
        @blocco
        def questo_pc_riletto():
            da_capo()
            os.environ["ZF_FINTI_UNITA"] = "1"
            w.apri(os.path.abspath(exe), os.environ["SystemDrive"] + "\\")
            del os.environ["ZF_FINTI_UNITA"]
            w.con([ALT], UP)  # Alt+↑: Questo PC
            in_fondo(w.h, alta=500)
            time.sleep(1.5)
            w.con([CTRL, SHIFT], ord("2"))  # Dettagli, se la vista di partenza è un'altra: la colonna è lì
            time.sleep(1.0)
            w.clic(990, 84)  # Destinazione, che in Questo PC sta più a destra che nelle cartelle
            time.sleep(1.0)
            nomi = (258, 98, 560, 440)
            barra = (1370, 98, 1384, 440)

            def rileggi_unita():
                w.post(0x219, 0x7F01, 0)
                time.sleep(1.5)

            w.clic(400, 111)  # la prima unità, D: (porta a \\server\a)
            time.sleep(1.0)
            w.post(0x200, 0, lp(*BARRA))
            w.post(0x201, 1, lp(*BARRA))  # la barra di scorrimento in mano
            time.sleep(0.5)
            nomi_prima, barra_prima = w.resta(nomi), w.resta(barra)
            rileggi_unita()  # l'ordine si inverte: D: va in fondo
            riletta, ferma = w.resta(nomi) != nomi_prima, w.resta(barra) == barra_prima
            w.post(0x202, 0, lp(*BARRA))
            w.post(0x200, 0, lp(*FUORI))
            time.sleep(1.0)
            rileggi_unita()  # e torna: D: in cima
            w.clic(400, 111)
            time.sleep(1.0)
            barra_prima = w.resta(barra)
            rileggi_unita()  # senza gesti la riga col cursore, in vista, resta in vista
            ok("Questo PC riletto con la barra di scorrimento in mano: non scorre (senza, segue la riga)",
               riletta and ferma and w.resta(barra) != barra_prima)
            if not (riletta and ferma):
                print("      ", riletta, ferma)

    def casi_200():
        """A calcolo finito del confronto, la voce mai scelta che le righe decise hanno spinto fuori vista non resta
        selezionata (DESIGN §7, colonna Destinazione). In «calcolo» 60 cartelle per lato, le prime 20 uguali: finché il
        thread non le ha visitate (200 ms l'una, ZF_CONTENUTO_LENTO) sono «In calcolo»."""
        if not finti:
            return  # premono Canc: con --exe toccherebbero il Cestino vero
        calcolo, contenuto = os.path.join(RADICE, "calcolo"), os.path.join(RADICE, "contenuto")

        def prepara_200():
            """Le cartelle di «calcolo» e «contenuto», la prima volta che un blocco le chiede."""
            if os.path.exists(calcolo):
                return
            ora = time.time() - 3600
            for lato in ("a", "b"):
                for i in range(60):
                    d = os.path.join(calcolo, lato, "c%02d" % i)
                    os.makedirs(d)
                    if lato == "a" and i >= 20:
                        open(os.path.join(d, "x.txt"), "w").close()
                    # l'ora della sottocartella va subito nell'elenco di quella sopra: se no ce la porta NTFS quando il
                    # confronto la apre, la lista si rilegge e il calcolo ricomincia da capo, ogni volta
                    os.utime(d, (ora, ora))
                for i in range(30):  # le visite che tengono aperto il calcolo mentre si accende «Per contenuto»
                    d = os.path.join(contenuto, lato, "c%02d" % i)
                    os.makedirs(d)
                    os.utime(d, (ora, ora))
                for i in range(40):  # stessa dimensione, date diverse: per contenuto è uguale il solo f00
                    f = os.path.join(contenuto, lato, "f%02d.bin" % i)
                    with open(f, "wb") as h:
                        h.write(b"x" * 100 + (b"y" if i and lato == "b" else b"x"))
                    os.utime(f, (ora + (600 if lato == "b" else 0),) * 2)
            with open(os.path.join(calcolo, "a", "zz.txt"), "w") as f:  # diverso subito, senza calcolo
                f.write("uno")
            with open(os.path.join(calcolo, "b", "zz.txt"), "w") as f:
                f.write("tre volte")
            for d in (calcolo, contenuto):  # la colonna Destinazione c'è solo dove c'è un collegamento
                for lato in ("a", "b"):
                    shutil.copy2(os.path.join(RADICE, "conf", "a", "radice.lnk"), os.path.join(d, lato))

        def apri200(d="calcolo"):
            prepara_200()
            da_capo(del_confronto)  # via anche le viste: i gruppi per Stato del caso di prima restano alla cartella
            os.environ["ZF_CONTENUTO_LENTO"] = "200"
            apri_confronto(os.path.join(d, "a"), os.path.join(d, "b"))
            del os.environ["ZF_CONTENUTO_LENTO"]
            # F5: la coda delle destinazioni passa a questa finestra, che qui può non attivarsi mai. Lette più tardi,
            # alla rilettura di un caso, sposterebbero il cursore mai mosso e il caso non proverebbe il confronto
            w.tasto(0x74)
            time.sleep(0.6)
            w.clic(385, 84)  # ordine per Destinazione
            time.sleep(0.6)
            w.post(0x200, 0, lp(*FUORI))

        def per_stato():  # «Raggruppa per» Stato, dal menu dell'intestazione della colonna di mezzo
            w.destro(690, 85)
            time.sleep(0.5)
            w.clic(742, 233)
            time.sleep(0.5)
            rotella(40)  # in cima: i gruppi tengono ferma la prima voce che si vedeva

        def solo_diversi():  # il filtro della colonna Stato, voce «Diversi»
            clic_in_coda(705, 85)  # l'imbuto compare solo col mouse sopra
            time.sleep(0.5)
            w.clic(746, 142)
            time.sleep(0.5)
            w.tasto(ESC)

        def finito():
            """A gesti letti, il calcolo va a 10 ms a cartella invece di 200 e si aspetta che finisca."""
            w.aspetta_letti(0.3)
            scrivi(ritmo_cmp, "10")
            fermo(1.0)
            os.remove(ritmo_cmp)

        def canc(nome, attesa):
            fatto = agisce(lambda: w.tasto(DEL))
            ok(nome, fatto == attesa)
            if fatto != attesa:
                print("      ", fatto[:4])

        prima_in_vista = ["cestino c20"]  # la prima riga di «Diversi», in cima alla lista

        @blocco
        def gruppi_per_stato():
            apri200()
            per_stato()
            finito()
            canc("gruppi per Stato, a calcolo finito: Canc agisce sulla prima voce in vista, non su quella finita in fondo",
                 prima_in_vista)

        @blocco
        def filtro_per_stato():
            apri200()
            solo_diversi()
            finito()
            canc("filtro per Stato, a calcolo finito: Canc agisce sulla prima voce in vista, non su quella spinta in fondo",
                 prima_in_vista)

        @blocco
        def riconfronto_a_calcolo_finito():
            apri200()
            per_stato()
            finito()
            rotella(-40)
            w.tasto(0x74)  # F5 a primo calcolo finito: la selezione resta, anche fuori vista
            finito()
            canc("un riconfronto dopo il primo calcolo finito non sposta più la selezione", prima_in_vista)

        @blocco
        def riletta_a_calcolo_in_corso():
            apri200()
            per_stato()
            w.tasto(0x74)  # F5 a calcolo in corso: vale il primo che finisce
            finito()
            canc("riletta a calcolo in corso: la regola vale a fine del calcolo ripartito", prima_in_vista)

        @blocco
        def finito_con_un_gesto():
            apri200()
            per_stato()
            w.aspetta_letti(0.3)
            scrivi(ritmo_cmp, "10")
            fine, da = time.monotonic() + 30, None
            while time.monotonic() < fine and (da is None or time.monotonic() - da < 1.0):
                w.destro(450, 879)  # destro nella barra in fondo, uno entro un doppio clic dall'altro: le righe non
                time.sleep(0.25)    # si muovono, e la regola aspetta
                da = None if pendenti() else da or time.monotonic()
            os.remove(ritmo_cmp)
            if da is None or time.monotonic() - da < 1.0:
                fermati("il calcolo con un gesto in corso non è finito: il caso non direbbe niente")
            time.sleep(1.5)
            canc("calcolo finito con un gesto in corso: la regola vale quando la vista si rifà", prima_in_vista)

        @blocco
        def cursore_mosso_in_calcolo():
            apri200()
            per_stato()
            w.tasto(DOWN)  # cursore mosso, su c01: resta lì, anche se finisce in fondo
            finito()
            canc("cursore mosso durante il calcolo: a calcolo finito la selezione non si tocca", ["cestino c01"])

        @blocco
        def piu_voci_in_calcolo():
            apri200()
            per_stato()
            w.con([CTRL], ord("A"))
            finito()
            fatto = agisce(lambda: w.tasto(DEL))
            ok("più voci selezionate: a calcolo finito la selezione non si tocca", len(fatto) > 40 and "cestino c00" in fatto)

        @blocco
        def niente_piu_da_calcolare():
            apri200()
            per_stato()
            rotella(-40)  # in fondo: c00, mai scelta, resta selezionata in cima
            via = os.path.join(RADICE, "via-b")
            os.makedirs(via, exist_ok=True)
            for i in range(60):  # a destra non resta niente da calcolare: il primo calcolo finisce col confronto rifatto
                os.rename(os.path.join(calcolo, "b", "c%02d" % i), os.path.join(via, "c%02d" % i))
            time.sleep(3.0)
            fatto = agisce(lambda: w.tasto(DEL))
            ok("riletta senza più niente da calcolare: la regola vale all'arrivo delle righe",
               len(fatto) == 1 and fatto != ["cestino c00"])
            if len(fatto) != 1 or fatto == ["cestino c00"]:
                print("      ", fatto[:4])
            for i in range(60):
                os.rename(os.path.join(via, "c%02d" % i), os.path.join(calcolo, "b", "c%02d" % i))

        @blocco
        def per_contenuto_in_calcolo():
            apri200("contenuto")
            per_stato()
            w.clic(1280, 879)  # l'interruttore «Per contenuto», a calcolo delle cartelle in corso
            finito()
            canc("«Per contenuto» acceso a calcolo in corso: a calcolo finito Canc agisce sulla prima voce in vista",
                 ["cestino f01.bin"])

    def ctrl_spazio():
        for _ in range(2):  # toglie la voce dalla selezione e la rimette
            w.ultimo_post = 0  # subito: il primo collegamento si legge in LENTO ms
            w.con([CTRL], 0x20)

    def f2():
        w.tasto(F2)
        w.tasto(ESC)

    def menu():
        w.tasto(APPS)
        w.tasto(ESC)

    def maiusc_f10():
        w.ultimo_post = 0
        with w.premuti([SHIFT]):
            U.SendMessageTimeoutW(w.h, 0x104, 0x79, 1, 2, 3000, ctypes.byref(ctypes.c_size_t()))
        w.tasto(ESC)

    @blocco
    def ordine_dall_intestazione():
        # l'ordine per Destinazione si chiede con un clic sulla sua intestazione, in una cartella con un
        # collegamento: resta della scheda, e la cartella dopo si apre già in quell'ordine
        apri_primi()
        pronta()
        senza = w.resta(TESTA)
        w.clic(*TESTA_DESTINAZIONE)
        ok("l'ordine per Destinazione si chiede dall'intestazione", w.vedi(TESTA) != senza)

    @blocco
    def indietro_dopo_il_filtro():
        riferimenti()
        apri_primi()
        ordine_destinazione()
        entra("sotto2")  # il filtro porta il cursore lì senza muoverlo: l'apertura conta
        time.sleep(0.8)
        indietro()
        ok("Indietro dopo aver aperto una cartella trovata col filtro: il cursore è su di lei",
           riga_cursore() > prima_riga + 15)

    @blocco
    def arrivo_in_zzlk():
        riparti()
        entra("zzlk")
        ok("all'arrivo nella cartella il cursore è in vista", cursore_in_vista(colore))
        arrivate()
        ok("cursore mai mosso: arrivate le destinazioni la riga selezionata è la prima in vista, la lista resta in cima",
           riga_cursore() == prima_riga and in_cima())
        su()
        indietro()  # le destinazioni sono in memoria: la lista nasce già in ordine
        ok("Indietro su un cursore mai mosso: la cartella riparte dalla cima",
           riga_cursore() == prima_riga and in_cima())

    @blocco
    def cursore_mosso():
        riparti_in_zzlk()      # il primo collegamento è ancora in cima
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

    @blocco
    def pressione_annullata():
        riparti_in_zzlk()
        w.post(0x200, 0, lp(900, 180))  # premuto su una riga lontano dal nome, annullato con Esc: il cursore torna
        w.post(0x201, 1, lp(900, 180))
        w.tasto(ESC)
        w.post(0x202, 0, lp(900, 180))
        w.post(0x200, 0, lp(*FUORI))
        arrivate()
        ok("pressione annullata con Esc: il cursore resta mai mosso, sulla prima voce in vista, e la lista in cima",
           riga_cursore() == prima_riga and in_cima())

    @blocco
    def pressione_sul_nome():
        riparti_in_zzlk()
        w.post(0x200, 0, lp(300, 111))  # sul nome della prima voce, già selezionata (l'altra pressione che Esc annulla)
        w.post(0x201, 1, lp(300, 111))
        w.tasto(ESC)
        w.post(0x202, 0, lp(300, 111))
        w.post(0x200, 0, lp(*FUORI))
        arrivate()
        ok("pressione sul nome annullata con Esc: il cursore resta mai mosso, sulla prima voce in vista, e la lista in cima",
           riga_cursore() == prima_riga and in_cima())

    @blocco
    def lista_scorsa():
        riparti_in_zzlk()
        rotella(-3)  # la lista scorre e lascia indietro il cursore mai mosso, sulla prima voce
        arrivate()
        ok("cursore mai mosso, lista scorsa: la riga selezionata è la prima in vista e la lista non torna in cima",
           riga_cursore() == prima_riga and not in_cima())

    @blocco
    def solo_il_filtro():
        riparti_in_zzlk()
        w.testo("l")  # il filtro lascia tutti i collegamenti: non conta come cursore mosso
        arrivate()
        ok("dopo il solo filtro il cursore resta mai mosso: selezionata la prima voce in vista, la lista in cima",
           riga_cursore() == prima_riga and in_cima())
        w.tasto(ESC)

    if finti:
        def clic_nel_vuoto():
            # un clic nel vuoto toglie la selezione: arrivate le destinazioni il solo cursore passa alla prima voce in
            # vista, senza selezionarla (196). Il filtro lascia i dieci l0x, sotto ci sono righe vuote; l00 va in fondo
            riparti()
            for nome, mosso, attesa in (("mai mosso", False, "cestino l01.lnk"), ("mosso", True, "cestino l00.lnk")):
                rileggi()
                apri_zzlk_fermo()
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
        blocco(clic_nel_vuoto, [t % x for nome, attesa in (("mai mosso", "l01.lnk"), ("mosso", "l00.lnk"))
               for t, x in (("clic nel vuoto con il cursore %s: niente diventa selezionato", nome),
                            ("clic nel vuoto con il cursore %s: Canc agisce su %s", (nome, attesa)))])

    if finti:
        @blocco
        def invio_fuori_vista():
            # la voce selezionata, scorsa fuori vista dopo l'arrivo: è selezionata, e Invio agisce come Canc
            riparti_in_zzlk()
            arrivate()
            rotella(-40)
            fatto = agisce(lambda: w.tasto(ENTER))
            ok("voce selezionata scorsa fuori vista: Invio la apre", fatto == ["apre l01.lnk"])
            if fatto != ["apre l01.lnk"]:
                print("      ", fatto)

    if finti:
        @blocco
        def copia_con_clic_nel_vuoto():
            # la copia nella stessa cartella di l05 (non la prima voce) con un clic nel vuoto intanto: non prende il
            # cursore. Annullato con Esc il clic, sì
            riparti()
            for annullato in (False, True):
                rileggi()
                apri_zzlk()
                w.testo("l0")
                arrivate()
                da_incollare("zzlk", "l05.lnk")
                w.con([CTRL], ord("V"))
                if annullato:
                    w.post(0x200, 0, lp(700, 700))
                    w.post(0x201, 1, lp(700, 700))
                    w.tasto(ESC)
                    w.post(0x202, 0, lp(700, 700))
                else:
                    w.clic(700, 700)
                w.post(0x200, 0, lp(*FUORI))
                copia_fatta(os.path.join(RADICE, "zzlk", "l05 (2).lnk"))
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

    if finti:
        @blocco
        def copia_con_ctrl_a_altrove():
            # i gesti sulla selezione fatti intanto in un'altra cartella non contano: tornati, la copia prende il cursore
            riparti_in_zzlk()
            arrivate()
            da_incollare("zzlk", "l05.lnk")
            w.con([CTRL], ord("V"))
            su()
            w.con([CTRL], ord("A"))
            indietro()
            copia_fatta(os.path.join(RADICE, "zzlk", "l05 (2).lnk"))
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

    @blocco
    def piu_voci_selezionate():
        riparti_in_zzlk()
        w.ultimo_post = 0  # subito: il primo collegamento si legge in LENTO ms
        w.con([CTRL], ord("A"))
        arrivate()
        ok("cursore mai mosso con più voci selezionate: la selezione non si tocca",
           fondo_righe().count(selezionata) > 300)

    @blocco
    def rilettura_dalla_scheda():
        # le destinazioni lette mentre la scheda non è attiva arrivano con la sua rilettura, già in ordine
        riparti_in_zzlk()
        w.ultimo_post = 0  # subito, prima che il primo collegamento sia letto
        w.con([CTRL], ord("T"))  # la stessa cartella in una scheda nuova: le destinazioni le legge lei
        arrivate()
        w.con([CTRL], ord("1"))
        time.sleep(1.0)
        ok("cursore mai mosso, destinazioni arrivate con la rilettura: selezionata la prima voce in vista",
           riga_cursore() == prima_riga and in_cima())
        w.con([CTRL], ord("2"))
        w.con([CTRL], ord("W"))
        time.sleep(0.8)

    @blocco
    def cartella_nuova():
        # una rilettura che non porta destinazioni non sposta la selezione: la cartella nuova va prima della voce
        riparti_in_zzlk()
        arrivate()
        os.mkdir(nuova)
        time.sleep(1.5)
        ok("cartella nuova da fuori a destinazioni lette: la selezione resta sulla sua voce, ora seconda",
           riga_cursore() > prima_riga + 15)
        os.rmdir(nuova)
        time.sleep(1.0)

    @blocco
    def riletta_con_ordine_rimandato():
        # le destinazioni arrivano con la barra di scorrimento in mano: l'ordine aspetta, e una cartella nuova da fuori
        # fa rileggere prima. La lista riletta nasce già in ordine, senza destinazioni che quella di prima non avesse
        riparti_in_zzlk()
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

    @blocco
    def riletta_col_file_premuto():
        # lo stesso con un file premuto: la rilettura porta l'ordine, Esc rimette il cursore mai mosso, e dove va si
        # decide a gesto finito
        riparti_in_zzlk()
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

    @blocco
    def cursore_mosso_dalla_scheda():
        # e col cursore mosso, con le destinazioni arrivate con la rilettura, la lista segue la sua riga
        riparti_in_zzlk()
        # Mandati anche loro, come Ctrl+T: messi in coda, lui li scavalcava e andavano alla scheda nuova. Senza
        # l'attesa di premuti: la scheda va cambiata prima che le destinazioni arrivino
        for mods, vk in (([], DOWN), ([], UP), ([CTRL], ord("T"))):
            w.ultimo_post = 0
            w.con(mods, vk)
        arrivate()
        w.con([CTRL], ord("1"))
        time.sleep(1.0)
        ok("cursore mosso, destinazioni arrivate con la rilettura: la riga col cursore resta in vista",
           riga_cursore() > 300)
        w.con([CTRL], ord("2"))
        w.con([CTRL], ord("W"))
        time.sleep(0.8)

    for nome, gesto in (("Ctrl+Spazio", ctrl_spazio), ("F2 ed Esc", f2), ("il tasto Menu", menu),
                        ("Maiusc+F10", maiusc_f10)):
        segue, ritrova = "dopo %s sulla prima voce la lista la segue" % nome, "dopo %s Indietro ritrova la voce" % nome

        def dopo_il_gesto(gesto=gesto, segue=segue, ritrova=ritrova):
            riparti_in_zzlk()  # il cursore è sul primo collegamento, ancora da leggere: finirà in fondo
            gesto()
            arrivate()
            ok(segue, riga_cursore() > 300)
            su()
            indietro()  # le destinazioni sono in memoria: la lista nasce già in ordine
            ok(ritrova, riga_cursore() > 300)
        blocco(dopo_il_gesto, [segue, ritrova])

    @blocco
    def cursore_non_in_vista():
        riparti_in_zzlk()
        # il cursore sul 21° collegamento, non ancora letto: quando arriva la sua destinazione sale di una riga. Una
        # riga che non cambia posto non direbbe niente: lo scorrimento non la seguirebbe nemmeno se la si vedesse
        w.tasto(HOME)
        for _ in range(20):
            w.tasto(DOWN)
        rotella(-40)  # in fondo, lontano dal cursore
        arrivate()
        ok("il cursore non era in vista: lo scorrimento non va da lui", not cursore_in_vista(colore))
        w.tasto(ESC)

    @blocco
    def rinomina_fuori_vista():
        # con una rinomina aperta la riga del nome resta in vista anche se l'ha lasciata indietro la rotellina e la
        # rilettura porta una destinazione (l30, già in memoria: tolta e rimessa nella cartella). Revisione del 195
        riparti_in_zzlk()
        arrivate()
        via = os.path.join(RADICE, "l30.lnk")
        os.rename(os.path.join(RADICE, "zzlk", "l30.lnk"), via)
        time.sleep(1.5)
        w.tasto(F2)
        rotella(-40)
        lontana = riga_cursore() == -1
        os.rename(via, os.path.join(RADICE, "zzlk", "l30.lnk"))
        time.sleep(1.5)
        ok("rinomina aperta e riga fuori vista, riletta con una destinazione in più: la riga del nome torna in vista",
           lontana and riga_cursore() >= 0)
        w.tasto(ESC)

    @blocco
    def vai_a():
        # «Vai a»: la prima riga per un testo scritto. Niente Invio
        riparti()

        def icona(testo):
            w.con([CTRL], ord("P"))
            time.sleep(0.3)
            w.testo(testo)
            time.sleep(1.2)
            pix = w.resta(ICONA_VAI_A)
            w.tasto(ESC)  # il primo svuota la ricerca, il secondo chiude
            w.tasto(ESC)
            return pix

        cartella = icona(os.path.join(RADICE, "cartella"))
        ok("«Vai a», percorso scritto di uno zip: la sua icona, non quella della cartella",
           disegnato(cartella) and icona(os.path.join(RADICE, "archivio.zip")) != cartella)
        pref_cartella = icona("cartella")
        ok("«Vai a», preferito: lo zip ha la sua icona",
           disegnato(pref_cartella) and icona("archivio") != pref_cartella)
        entra("recente.zip")  # si apre come una cartella ed entra tra i recenti
        time.sleep(1.0)
        su()
        ok("«Vai a», recente: lo zip ha la sua icona",
           disegnato(pref_cartella) and icona("recente") != pref_cartella)

    @blocco
    def vai_a_cartella_rinominata():
        # La cartella aperta rinominata da fuori con «Vai a» aperto (l'osservatore la segue): la riga di uno zip si
        # rifà, e Invio apre lo zip dov'è adesso. La cartella «aaa» viene prima dello zip nella lista: se «Vai a» si
        # fosse chiuso, Invio aprirebbe lei
        qui, dopo = os.path.join(RADICE, "rinomina"), os.path.join(RADICE, "rinomina-dopo")
        os.makedirs(os.path.join(qui, "aaa"))
        open(os.path.join(qui, "dentro.zip"), "wb").write(b"PK\x05\x06" + b"\0" * 18)
        da_capo()
        w.apri(os.path.abspath(exe), qui)
        w.con([CTRL], ord("P"))
        time.sleep(0.3)
        w.testo("dentro.zip")
        time.sleep(1.2)
        os.rename(qui, dopo)
        time.sleep(1.5)
        w.deve(dopo)
        w.tasto(ENTER)
        time.sleep(1.5)
        ok("«Vai a», cartella aperta rinominata: Invio sulla riga di uno zip apre lo zip dov'è adesso (%s)",
           os.path.normcase(w.cartella()) == os.path.normcase(os.path.join(dopo, "dentro.zip")), w.cartella())

    @blocco
    def vai_a_tab_dopo_rinomina():
        # La stessa rinomina, poi Tab sulla riga dello zip: nel campo non va il percorso di prima. Il primo Tab rifà
        # la verifica, e l'Invio dopo apre lo zip dov'è adesso (con il percorso di prima nel campo non aprirebbe niente)
        qui, dopo = os.path.join(RADICE, "tab"), os.path.join(RADICE, "tab-dopo")
        os.makedirs(os.path.join(qui, "aaa"))
        open(os.path.join(qui, "dentro.zip"), "wb").write(b"PK\x05\x06" + b"\0" * 18)
        da_capo()
        w.apri(os.path.abspath(exe), qui)
        w.con([CTRL], ord("P"))
        time.sleep(0.3)
        w.testo("dentro.zip")
        time.sleep(1.2)
        os.rename(qui, dopo)
        time.sleep(1.5)
        w.deve(dopo)
        w.tasto(TAB)
        time.sleep(1.5)
        w.tasto(ENTER)
        time.sleep(1.5)
        ok("«Vai a», cartella aperta rinominata: Tab sulla riga di uno zip non scrive il percorso di prima (%s)",
           os.path.normcase(w.cartella()) == os.path.normcase(os.path.join(dopo, "dentro.zip")), w.cartella())

    @blocco
    def vai_a_verifica_scaduta():
        # La stessa rinomina, con la verifica rifatta più lenta del tetto: allo scadere non si apre lo zip della
        # cartella di prima, «Vai a» resta aperto e l'Invio dopo, a verifica arrivata, apre quello nuovo. Il nome
        # non somiglia a nessun recente né preferito, o allo scadere si aprirebbe quello (come con «Esegui»)
        qui, dopo = os.path.join(RADICE, "lenta"), os.path.join(RADICE, "lenta-dopo")
        os.makedirs(os.path.join(qui, "aaa"))
        open(os.path.join(qui, "kqxjwy.zip"), "wb").write(b"PK\x05\x06" + b"\0" * 18)
        da_capo()
        os.environ["ZF_VERIFICA_LENTA"] = "3000"
        try:
            w.apri(os.path.abspath(exe), qui)
        finally:
            del os.environ["ZF_VERIFICA_LENTA"]
        w.con([CTRL], ord("P"))
        time.sleep(0.3)
        w.testo("kqxjwy.zip")
        time.sleep(7.5)  # due verifiche di fila: del primo carattere e del testo intero
        os.rename(qui, dopo)
        time.sleep(1.5)
        w.deve(dopo)
        w.tasto(ENTER)
        time.sleep(4.5)  # scade il tetto (GOTO_RUN_WAIT_MAX), poi arriva l'esito
        w.tasto(ENTER)
        time.sleep(1.5)
        ok("«Vai a», verifica scaduta dopo la rinomina: non si apre il percorso di prima, l'Invio dopo apre lo zip (%s)",
           os.path.normcase(w.cartella()) == os.path.normcase(os.path.join(dopo, "kqxjwy.zip")), w.cartella())

    @blocco
    def indietro_in_un_altro_ordine():
        # aperta per nome e lasciata senza muovere il cursore, poi l'ordine passa a Destinazione: Indietro non
        # porta la lista dalla vecchia prima voce
        riferimenti()
        da_capo()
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

    @blocco
    def indietro_per_nome():
        # negli altri ordini niente cambia: Indietro ritrova la voce lasciata anche col cursore mai mosso, e anche
        # se intanto ne è arrivata una che la precede
        riferimenti()
        da_capo()
        w.apri(os.path.abspath(exe), os.path.join(RADICE, "t"))
        time.sleep(0.8)
        su()
        nuovo = os.path.join(RADICE, "t", "a00.txt")
        open(nuovo, "w").close()
        indietro()
        ok("Indietro in ordine per nome su un cursore mai mosso: la voce lasciata, non quella arrivata prima",
           riga_cursore() > prima_riga + 15)
        os.remove(nuovo)

    @blocco
    def avviata_ridotta():
        # avviata ridotta a icona, la lista si legge con la finestra senza altezza: mostrata, parte dalla prima
        # voce, e con /select il file scelto è in vista (il 20° di 60: né in cima né in fondo)
        riferimenti()
        da_capo()
        w.apri(os.path.abspath(exe), os.path.join(RADICE, "t"))
        mostrata = w.resta(LISTA)
        w.tasto(HOME)
        ok("avviata ridotta a icona: la lista parte dalla prima voce", w.resta(LISTA) == mostrata)
        w.chiudi()
        w.apri(os.path.abspath(exe), "/select," + os.path.join(RADICE, "t", "a20.txt"))
        ok("avviata ridotta a icona con /select: il file è in vista", cursore_in_vista(colore))

    @blocco
    def select_con_accentata_in_un_altra_cassa():
        # un'altra app chiede /select,…\È20.txt e su disco c'è è20.txt: _wcsicmp pareggia solo A–Z, e la voce non si
        # trovava (prompt 211). Il 20° di 59: né in cima né in fondo
        riferimenti()
        da_capo()
        w.apri(os.path.abspath(exe), "/select," + os.path.join(RADICE, "acc", "\u00c820.txt"))
        time.sleep(0.8)
        ok("/select con una lettera accentata in un'altra cassa (È per è): la voce è selezionata e in vista",
           riga_cursore() > prima_riga + 15)

    @blocco
    def confronto_rilette():
        # nel confronto, rilette le destinazioni del solo lato attivo: anche l'altro, col cursore mai mosso, seleziona
        # la prima voce in vista. Senza barra laterale e con la sola Destinazione, per le coordinate
        da_capo(del_confronto)
        gemella = os.path.join(RADICE, "zzlk2")
        shutil.copytree(os.path.join(RADICE, "zzlk"), gemella)

        confronta("zzlk", "zzlk2")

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
        def lato_senza_voci():
            # un lato senza voci in vista (196): a sinistra 12 collegamenti che stanno in cima, poi solo righe vuote. La
            # lista è scorsa in fondo quando arrivano le loro destinazioni: niente resta selezionato e nessun tasto agisce
            confronto_corta()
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
            w.con([CTRL], 0x20)  # Ctrl+Spazio: la voce del cursore torna in vista e si seleziona
            time.sleep(0.5)
            in_vista = w.resta((36, 100, 110, 122)) != sinistra_scorsa
            fatto = agisce(lambda: w.tasto(DEL))
            # quale sia dipende dai lotti delle destinazioni: il cursore mai mosso ha seguito quelle in vista nel mentre
            una = len(fatto) == 1 and fatto[0].startswith("cestino l")
            ok("confronto, lato senza voci in vista: Ctrl+Spazio porta in vista la voce che seleziona", in_vista and una)
            if not (in_vista and una):
                print("      ", in_vista, fatto)
        blocco(lato_senza_voci, ["confronto, lato senza voci in vista: %s non agisce" % n for n, _ in AZIONI] + [
            "confronto, lato senza voci in vista: Esc e poi Canc non agiscono",
            "confronto, lato senza voci in vista: Ctrl+Spazio porta in vista la voce che seleziona"])

    if finti:
        @blocco
        def cursore_e_selezione_su_due_righe():
            # cursore e selezione su due righe (196): l00 c'è solo a sinistra, quindi F6 due volte porta il cursore di
            # sinistra su l01 e la selezione resta su l00, che per Destinazione va in fondo, fuori vista
            senza = os.path.join(RADICE, "zzlk3")
            shutil.copytree(os.path.join(RADICE, "zzlk"), senza)
            os.remove(os.path.join(senza, "l00.lnk"))
            da_capo(del_confronto)
            confronta("zzlk", "zzlk3")
            w.tasto(F6)
            w.tasto(F6)  # di nuovo a sinistra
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

    if finti:
        def copia_col_lato_senza_voci():
            # la copia nella stessa cartella chiesta con una voce selezionata, mentre l'ordine lascia il lato senza voci
            # in vista e la selezione si toglie da sé: il cursore va lo stesso sulla copia, anche se intanto si è
            # premuto Canc, che lì non elimina niente
            for canc in (False, True):
                confronto_corta()
                da_incollare("corta", "l05.lnk")
                w.con([CTRL], ord("V"))
                rotella(-40)
                time.sleep(3.0)  # le destinazioni di «corta» sono arrivate, la copia è in corso
                a_vuoto = agisce(lambda: w.tasto(DEL)) if canc else []
                copia_fatta(copia_corta)
                arrivate()
                fatto = agisce(lambda: w.tasto(DEL))
                nome = "confronto, copia mentre il lato resta senza voci in vista%s: il cursore va sulla copia" % (
                    " e Canc a vuoto" if canc else "")
                ok(nome, a_vuoto == [] and fatto == ["cestino l05 (2).lnk"])
                if a_vuoto != [] or fatto != ["cestino l05 (2).lnk"]:
                    print("      ", a_vuoto, fatto)
        blocco(copia_col_lato_senza_voci, ["confronto, copia mentre il lato resta senza voci in vista%s: il cursore va sulla copia" % x
               for x in ("", " e Canc a vuoto")])

    if finti:
        @blocco
        def rettangolo_durante_la_copia():
            # un rettangolo sulle righe vuote del lato non tocca niente e toglie la selezione: la copia non prende il cursore
            confronto_corta(rilette=False)  # per Destinazione, già lette
            time.sleep(0.5)
            da_incollare("corta", "l05.lnk")
            w.con([CTRL], ord("V"))
            w.post(0x201, 1, lp(300, 500))
            w.post(0x200, 1, lp(320, 640))
            w.post(0x202, 0, lp(320, 640))
            w.post(0x200, 0, lp(*FUORI))
            copia_fatta(copia_corta)
            copiato = os.path.exists(copia_corta)
            fatto = agisce(lambda: w.tasto(DEL))
            ok("confronto, rettangolo sulle righe vuote durante la copia: la copia non prende il cursore",
               copiato and fatto == ["cestino l01.lnk"])
            if fatto != ["cestino l01.lnk"]:
                print("      ", copiato, fatto)

    if finti:
        @blocco
        def ridotto_a_icona():
            # confronto ridotto a icona mentre arrivano le destinazioni, col lato scorso dove non ha voci: mostrata, niente
            # è selezionato fuori vista
            confronto_corta()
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

    def avviso_del_launcher(h):
        """Il WM_COPYDATA di un avviso del launcher: una finestra chiusa in attesa torna visibile."""
        class CDS(ctypes.Structure):
            _fields_ = [("dwData", ctypes.c_size_t), ("cbData", ctypes.c_uint32), ("lpData", ctypes.c_void_p)]
        buf = ctypes.create_unicode_buffer("prova")
        cds = CDS(0x7A67, ctypes.sizeof(buf), ctypes.cast(buf, ctypes.c_void_p))
        U.SendMessageTimeoutW(h, 0x4A, 0, ctypes.addressof(cds), 2, 3000, ctypes.byref(ctypes.c_size_t()))

    def tic():
        """I giri del timer 28 in un secondo e mezzo."""
        prima = registro_agite(registro).count("tic ")
        time.sleep(1.5)
        return registro_agite(registro).count("tic ") - prima

    if finti:
        @blocco
        def confronto_nascosto_in_attesa():
            # la finestra del confronto chiusa mentre una sua copia è in corso resta nascosta: il lavoro lungo si ferma,
            # e con lui il timer dell'anello; riaperta, riparte (revisione del 211)
            da_capo(del_confronto.replace("animazioni=0", "animazioni=1"))  # l'anello che gira
            base = os.path.join(RADICE, "tic")
            shutil.rmtree(base, ignore_errors=True)
            for lato in "ab":
                for n in ("s1", "s2", "s3"):
                    os.makedirs(os.path.join(base, lato, n))
                    open(os.path.join(base, lato, n, "f.txt"), "w").close()
            os.environ["ZF_CARTELLA_LENTA"], os.environ["ZF_FINTI_TIC"] = "20000", "1"
            try:
                apri_confronto(os.path.join("tic", "a"), os.path.join("tic", "b"))
                time.sleep(1.5)
                da_incollare("zzlk", "normale.txt")
                w.con([CTRL], ord("V"))
                time.sleep(0.5)
                visibile = tic()
                U.PostMessageW(w.h, 0x10, 0, 0)
                time.sleep(1.0)
                nascosta = tic()
                chiusa = not U.IsWindowVisible(w.h)
                avviso_del_launcher(w.h)
                time.sleep(1.0)
                riaperta = tic()
                giri = set()  # l'anello della prima riga: foto diverse se gira (w.resta aspetta che stia ferma)
                for _ in range(8):
                    giri.add(ritaglio(F["cattura"](w.h, False, 10), (678, 98, 706, 124)))
                    time.sleep(0.07)
                gira = len(giri) > 2
                ok("finti: confronto chiuso con una copia in corso: il timer 28 è fermo (giri in 1,5 s: %s)",
                   visibile > 0 and chiusa and nascosta == 0, "%d da visibile, %d nascosta" % (visibile, nascosta))
                ok("finti: ...e riaperto riparte, con l'anello che gira (%s giri)", riaperta > 0 and gira, riaperta)
                lascia_andare()  # non copia_fatta: il confronto lavora ancora, con le visite rallentate
                time.sleep(1.0)
            finally:
                del os.environ["ZF_CARTELLA_LENTA"], os.environ["ZF_FINTI_TIC"]

    primi_nuovi = len(blocchi)  # --nuovi: da qui i casi dei prompt 199 e 200
    casi_199()
    casi_200()
    scelti = scegli(blocchi[primi_nuovi if solo_nuovi else 0:], voluti, tutti)
    if finti:
        compila_finti(FINTI_DI_QUI + INCOLLA)  # dopo la scelta: un --caso scritto male non aspetta la compilazione
    prepara()

    rimetti_dati = salva_dati("viste.txt", *nuovi)
    try:
        for n, testo in nuovi.items():
            scrivi_dati(n, testo)
        for f, _ in scelti:
            blocco_ora = f.__name__
            f()
    finally:
        w.chiudi()
        if finti and os.path.exists(os.environ["ZF_FINTI_ELIMINA"]):
            os.remove(os.environ["ZF_FINTI_ELIMINA"])
        rimetti_dati()
    shutil.rmtree(RADICE, ignore_errors=True)
    esiti.chiudi(tutti if voluti else None)


main()
