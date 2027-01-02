// Il programma minimo del motore (prompt 081): include solo i file di core/, definisce i richiami
// (core/app-richiami.h) vuoti o minimi e apre una finestra con una tabella, un pannello, un menu, un
// tooltip, un avviso e un'icona della shell. È la prova che il motore sta in piedi da solo: se un
// file di core/ usa qualcosa di [z]f, qui non compila.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\motore-minimo.cpp /link /SUBSYSTEM:WINDOWS'
// (gli shader precompilati li fa build.bat a ogni compilazione, in build\gen\prova o \motore)
// Con zig, le opzioni di build_zig.bat più -Wno-unused-function: il programma non usa tutte le
// funzioni static del motore (workDrain, fontLineH…), e zig avvisa per ognuna; MSVC no.
// Uso: build\motore-minimo.exe [--prova-avvio] [--prova-menu=N] [--chiaro] [--barra-nascosta] [--scala=1,75]
//        [--colonne-nascoste] [--prova-colonne]
//        (--chiaro: il tema chiaro, anche con Windows scuro; --scala=<n> (prompt 135): forza la scala
//        dell'interfaccia, da 1,0 a 3,0, anche col DPI di sistema a 96)
//   - a sinistra la tabella (core/table*): 300 righe lette "su un thread", che il primo frame
//     aspetta (firstWait), con le colonne Nome, Tipo, Numero e Dimensione; clic sul titolo ordina, i
//     bordi delle colonne si trascinano (Esc torna a prima; il doppio clic qui non adatta la colonna:
//     niente tableColFit), il tasto destro sull'intestazione apre il menu delle colonne; la barra di
//     scorrimento si prende o salta dove si clicca (Esc torna a prima),
//     digitare filtra, la × o Esc vuotano il filtro; il mouse fermo su titolo e filtro: i tooltip; Su, Giù,
//     PagSu, PagGiù, Home, Fine muovono il cursore e la selezione, Invio dice la riga (un avviso)
//   - un clic sul campo del filtro (prompt 174) ne fa una casella: frecce, Home, Fine, Maiusc, Ctrl+A/C/X/V,
//     Canc, Backspace, trascinamento e doppio clic; Su, Giù, PagSu, PagGiù, Invio e le scorciatoie restano
//     della lista; Esc vuota e torna alla lista, un clic altrove toglie il fuoco. --parola: le voci sono
//     "riga"/"righe" nel suggerimento del campo. Col menu a comparsa aperto (Ctrl+P) il cursore del campo
//     non c'è (appKeysElsewhere, prompt 185)
//   - --colonne-nascoste (prompt 175): accende TableCols::hideUnfit: stringendo la finestra le colonne
//     che non stanno nemmeno al minimo spariscono (Tipo, poi Dimensione, poi Numero), spuntate nel menu,
//     e tornano allargando. --prova-colonne: i controlli della regola e del suo seguito (bordi, freccia,
//     imbuto, menu), la colonna filtrata che cede per ultima e «non ci sta» nel menu delle colonne;
//     «prova colonne: …» nel registro, 1 se va come deve; poi chiude
//   - a destra il pannello; il mouse fermo sopra: il tooltip
//   - clic sul pannello, tasto destro o Ctrl+M (dalla tabella delle scorciatoie): il menu
//   - Ctrl+K (300 voci) e Ctrl+Maiusc+K (10 000): il menu con la casella di ricerca (core/menu.cpp,
//     UI.menu.search, prompt 122): scrivendo restano le voci che hanno il testo (nell'etichetta o a
//     destra, senza badare alle maiuscole) con le lettere trovate in C_ACCENT; le frecce, PagSu/PagGiù,
//     Home, Fine e Invio vanno alle voci rimaste, Esc chiude; il clic sulla casella mette il cursore,
//     Ctrl+V incolla, la rotellina scorre; una voce ogni undici è spenta
//   - Ctrl+P e Ctrl+Maiusc+P (anche dal menu): il menu a comparsa del motore (core/popup.cpp, prompt 125), fuori
//     dalla finestra e dove sta il mouse: senza cornice, prende la tastiera (frecce, Invio, Esc), si chiude al
//     clic fuori o se un'altra finestra passa davanti; la scelta arriva alla finestra (un avviso) a menu chiuso.
//     La prima ha le icone della cartella, dell'unità e del file, una voce spenta, una con la spunta e un testo a
//     destra; la seconda sessanta voci con la casella di ricerca
//   - le voci del menu: un avviso informativo, un avviso d'errore, uno d'errore con lo scudo prima del
//     testo (drawNotice con IC_SHIELD), copiare il nome della riga, eliminare la
//     riga (la conferma sul posto: "Elimina?" in C_ERR; Canc o clic sulla domanda la conferma; Esc,
//     un altro tasto (non un modificatore da solo), il mouse che esce dalla riga o dalla finestra, un clic su altro la annullano; la
//     riga poi non sparisce),
//     chiudere la finestra
//   - il pannello ha l'icona grande della shell (iconBigForKey) e un percorso a capo anche dopo un "\"
//     (textLineEnd con i caratteri di rottura); Ctrl+C copia il nome della riga e l'avviso dell'esito
//     è quello del motore (clipSetNotice)
//   - in fondo al pannello l'interruttore (drawSwitch), che un lavoro periodico del motore
//     (workEveryStart) accende e spegne ogni TICK_MS: il pallino scorre
//   - sotto, due grafici degli ultimi secondi (core/graph.cpp), con un campione finto al secondo da un
//     altro lavoro periodico: una serie su scala fissa al 100% (parte con 40 campioni su 60: cresce da
//     destra), due serie su scala sul massimo arrotondato; il mouse sopra: la linea verticale e,
//     fermo, il tooltip (graphTip)
//   - a sinistra la barra laterale (core/sidebar.cpp): tre sezioni con titolo e freccia (clic: si
//     chiudono e si aprono), voci con icona e hover in dissolvenza, la corrente col fondo e la
//     pillola (clic su una voce: diventa lei la corrente), le unità con lo spazio libero a destra e la
//     barra d'uso (una oltre il 90% in C_ERR, una con la pillola attenuata: contiene la corrente),
//     nomi lunghi accorciati che tengono " (D:)", una sezione vuota con la sua nota; il bordo si
//     trascina (Esc torna a prima, doppio clic: la larghezza predefinita), la rotellina la scorre se
//     non ci sta, Ctrl+B la nasconde e la riapre
//   - in fondo alla barra laterale la sua barra con ⚙ (una opzione finta: Ctrl+, o il clic mostrano un
//     avviso; il tooltip ha la scorciatoia), e a barra nascosta la banda stretta con ⚙ in fondo
//   - F12: il pannello delle statistiche del motore (i peggiori ripartono da zero)
//   - in fondo a destra il campione dei colori d'identità: "Accento" in C_ACCENT, "Errore" in C_ERR e un
//     rettangolo di selezione (C_MARQUEE con il contorno C_SEL_EDGE). Con /DPROVA_COLORI_APP (build.bat
//     prova prove\motore-minimo.cpp /DPROVA_COLORI_APP /link /SUBSYSTEM:WINDOWS) l'app sceglie
//     altri colori, un'altra finestra e un altro avviso d'errore con ZF_COLORS_APP, ZF_WINDOW_* e
//     ZF_NOTICE_ERROR (prompt 121). La finestra minima (ZF_WINDOW_MIN_*) il programma non la applica
//     (niente WM_GETMINMAXINFO): la prova prove\colori-prova.cpp ne stampa i valori
//   - --prova-immagine[=N] (prompt 123): una texture di 2048x2048 con righe sottili nello slot
//     dell'anteprima (G.prevTex), disegnata in alto a sinistra ridotta a 0,6, a 1:1 e dall'angolo, e con
//     N > 0 N volte su tutta la finestra; con --prova-avvio il lavoro GPU del frame (F12 acceso) nel
//     registro. Con /DPROVA_IMG_LINEAR (build.bat prova prove\motore-minimo.cpp /DPROVA_IMG_LINEAR
//     /link /SUBSYSTEM:WINDOWS) l'app chiede ZF_IMG_LINEAR e le immagini sono campionate in modo lineare;
//     --gpu=warp e --gpu=hw scelgono il renderer (come in [z]f)
//   - --barra-nascosta: parte con la barra laterale nascosta (la banda), per le foto con i messaggi
//   - --prova-avvio: dopo il primo frame 60 frame di seguito, la mediana e il 90% nel registro, poi chiude
//   - --prova-chiusura[=N] [--gpu-persa] (prompt 164): dopo 8 frame sul renderer definitivo (con --gpu-persa: poi la GPU
//     persa come con ZF_GPU_PERSA, il ripristino e altri 8 frame) chiude la finestra e scrive nel registro, a pezzi,
//     quanto costa («prova chiusura: …»); N è il modo (0 DestroyWindow com'è nelle app, 1 prima nascosta, 2 prima la
//     swapchain lasciata, 3 prima la figlia della swapchain distrutta, 4 nascosta e swapchain lasciata)
//   - --prova-tooltip: dopo il primo frame traccia un elemento, manda alla finestra un clic vero
//     (WM_LBUTTONDOWN, quindi da uiWndProc) e lo ritraccia: dopo il clic il tooltip non deve ripartire
//     finché il mouse non passa a un altro elemento o esce; nel registro «prova tooltip: …», 1 se va
//     come deve (senza primo piano né mouse: tipTrack si chiama direttamente); poi chiude
//   - --prova-testi: dopo il primo frame controlla i testi che il motore compone (la data dell'ultimo
//     controllo degli aggiornamenti, DESIGN §9, con oggi, ieri e dieci giorni fa; l'errore di rete con il
//     codice tra parentesi; l'avviso d'errore di un thread che non parte, workStartFailed), la barra laterale che si
//     salva (savedVisible) e la voce più vicina a un posto (tableSlotNearest); nel registro «prova testi: …», 1 se
//     è come atteso; poi chiude
//   - --prova-filtro (prompt 174): un passo per frame, con i messaggi alla finestra e Ctrl/Maiusc nella
//     tastiera del thread, i casi del campo del filtro (lista, casella, appunti finti, clic altrove, ×,
//     filtro cambiato dall'app, trascinamento, doppio clic, pannello F12, emoji, incolla che arriva tardi);
//     il campo strettissimo senza ×, il cursore che manca con un menu aperto, con i tasti altrove (prompt
//     185) e con la finestra senza tastiera (189, col ciclo che si sveglia; dal 193 in ogni casella,
//     drawField), e il tooltip senza ×;
//     «prova filtro: …» nel registro, 1 se va come deve; poi chiude. Dal 209: il taglio che non riesce
//     non torna in un altro filtro (Blur, filtro cambiato da fuori), Ctrl+V con gli appunti occupati dà
//     l'avviso (appunti finti «occupati»: g_fakeClipBusy), il tooltip porta «Clic per modificare il testo»
//   - --prova-animazione (prompt 209): un'animazione continua (UI.animActive) non chiede frame con la
//     finestra nascosta o ridotta a icona, e tornata visibile si ridisegna; «prova animazione: …», poi chiude
//   - --prova-menu=N: apre il menu con ricerca di N voci e vi scrive "voce 0" e lo cancella, due volte,
//     un tasto per frame, dopo sei volte Fine; nel registro l'apertura (menuPlace) e, mediana, 90% e
//     massimo, il tasto (filtro compreso) e il frame che lo mostra, e i frame col menu in fondo; poi chiude
//   - --prova-icone-menu (prompt 221): le icone dei file del menu a comparsa (popupItemIcon) disegnate in questa
//     finestra, senza primo piano: il programma stesso ha la sua, un testo, un .exe e un .lnk che non ci sono
//     quella del tipo; «prova icone menu: …» nel registro, 1 se l'icona è disegnata, poi chiude
//   - --prova-popup: dopo i primi frame sul renderer definitivo apre più volte il menu a comparsa in (120, 120)
//     e un thread manda tasti alla sua finestra (aperto dalla tastiera Invio sceglie la prima voce, dal mouse
//     no; con la ricerca Alt+lettera, F10 e Alt+F4 lo chiudono, Alt e Alt+Maiusc e una lettera no; la
//     casella di ricerca ha il cursore, dal 193), poi chiude la finestra: nel registro «prova popup: …», 1 se
//     va come deve, e per ogni apertura «menu a comparsa: primo frame», col codice 1 e i millisecondi dalla
//     richiesta (processo acceso)
//   - --prova-avviso (prompt 126): sul renderer definitivo mostra l'avviso a comparsa e un thread lo guarda:
//     «prova avviso: …» nel registro (il fuoco non cambia, WS_EX_NOACTIVATE, la distanza dal bordo destro e
//     basso dell'area di lavoro, l'altezza con uno e con due avvisi e il bordo in basso fermo, quando sparisce;
//     poi cinque avvisi e i clic ravvicinati: sullo stesso punto il secondo non fa niente e il terzo toglie una
//     riga, su un altro punto toglie un'altra riga); poi chiude. Ctrl+N e Ctrl+Maiusc+N (o il menu) ne mostrano uno a mano
//   - --solo-popup[=x,y[,k]]: niente finestra, solo il menu a comparsa in (x, y), (120, 120) se manca, con k = 1 aperto
//     dalla tastiera (la prima voce evidenziata), chiuso da sé: la
//     stessa riga col codice 0 e i millisecondi dalla creazione del processo (processo che parte solo per il menu)
//   - --icona (prompt 130): l'icona nell'area di notifica (core/tray.cpp) con la finestra: il clic e il tasto destro
//     sull'icona aprono il menu a comparsa nel punto del clic (Invio e il tasto Menu con la prima voce evidenziata); ogni gesto è una
//     riga «icona: …» del registro; l'icona si toglie alla chiusura. --prova-icona: lo stesso con i controlli
//     (l'icona è nell'area, il destro, il clic, la tastiera e il tasto Menu mandati alla sua finestra aprono il menu,
//     dalla tastiera e col tasto Menu Invio sceglie la prima voce, l'icona è tolta alla chiusura), «prova icona: …» nel registro, poi chiude. --solo-icona: un processo che tiene solo
//     l'icona, senza finestra né stato (trayRun), come il launcher di [z]f con --icona: il clic fa partire un
//     processo solo menu (--solo-popup=x,y); nel registro «prova icona (processo): …» (quando è pronta, i moduli
//     prima e dopo, la memoria privata, un secondo avvio che esce, il menu dal clic), poi un altro processo
//     (--chiudi-icona, trayQuit) la chiude e il processo finisce. La prova cerca solo la finestra dell'icona del
//     suo processo (trayFindOwn: un --solo-icona rimasto acceso non la falsa), e se non compare esce dal thread
//     principale (WM_QUIT, codice 1). --prova-icona-mutex (prompt 134): senza finestre né UI, il mutex di D-030:
//     con un trayRun che sta nascendo trayStart non fa una seconda icona, con una sua icona il mutex è preso
//     finché c'è, «prova icona (mutex): …» nel registro. I tempi della prova sono i TP_* in testa alla sezione
//   - --prova-aggiorna (prompt 124): dopo il primo frame un controllo degli aggiornamenti (updCheck) e,
//     finito, chiude; nel registro «aggiornamento: controllo» (stato 3 pronto, 5 errore, 2 aggiornato) e
//     «prova aggiornamento: stato». La sorgente è --aggiorna-da=<cartella o url>, o, con
//     /DPROVA_AGGIORNA (senza ZF_REPO), la ZF_UPD_SOURCE e la ZF_UPD_KEY di build\aggiornamento-prova.h:
//     la prova è prove\aggiornamento-cartella.py, su una COPIA dell'exe (lo scambio lo sostituisce);
//     onUpdate scrive impostazioni.txt (UI.updLast) nella cartella dei dati del programma minimo.
//     Lo stato va anche in prova-aggiorna.txt nella cartella dei dati (con l'exe in una cartella protetta il
//     registro accanto all'exe non si scrive). Stato 6 (UP_ADMIN, prompt 141): l'exe nuovo è pronto ma la
//     cartella dell'exe non è scrivibile; con --prova-admin il clic (updAdminStart) fa lo scambio con il
//     consenso di Windows, senza riavvio. --prova-pulizia: la pulizia dei file dell'aggiornamento (updCleanRun)
//   - --prova-scrittura: niente finestra; salva impostazioni.txt (saveDataAsync, saveFlush), scrive il registro
//     e chiude. Con il file in sola lettura (la rinomina è rifiutata dopo SAVE_TRIES tentativi) il registro
//     ha la riga "impostazioni.txt non scritto" con il codice di Windows; riuscito, nessuna riga.
//     --prova-scrittura-vuota (prompt 150): senza APPDATA, con una scrittura MergeWrite: done(false) 3 volte e
//     nessun make; una riga "non scritto" sola per tre fallimenti uguali, un'altra dopo una scrittura riuscita
//     (nella cartella temporanea); e (prompt 167) fallita · saltata (make con write a false) · fallita con lo
//     stesso codice: due righe, e i codici di rete di netErrorCode/netErrorAmbiguous (core/base.h, senza la rete:
//     "prova rete: codici sbagliati" 0). --prova-menu=N controlla anche i modificatori che lasciano aperto un menu
//     semplice (5 su 5, il tasto Windows compreso) e l'hover di ⚙ rifatto dal layout (0 dopo); e (prompt 156) i
//     modificatori che lasciano la conferma sul posto (5 su 5) e i tasti che la annullano (2 su 2: un tasto e Esc), la ripetizione di un tasto tenuto premuto che la lascia (1), e quella di un modificatore (1)
//   - --prova-letture (prompt 235): niente finestra; impostazioni.txt assente, bloccato, troppo grande, rovinato e
//     di una versione più nuova, il primo controllo degli aggiornamenti (il tempo del timer), lo scambio dell'exe
//     con exe finti, l'attesa all'uscita e il nome ripristinato; «prova letture: …» nel registro, 1 se va
//   - --prova-scambio (prompt 156): lo scambio dell'exe con i diritti, senza il consenso di Windows: un controllo
//     in corso non è uno scambio (updSwapRunning 0), uno scambio in corso sì (1); a scambio finito, rifiutato, il
//     richiamo appUpdateSwapEnded arriva a ogni finestra, con la finestra che ha cliccato (round 1: 1 richiamo)
//     e senza (round 2, updOrphan: 2 in tutto), e updSwapRunning torna 0; con una seconda finestra del
//     processo (1 e 2 messaggi) e una già distrutta ancora nell'elenco (nessun danno)
//   - --prova-misure: niente finestra; una larghezza trascinata riapre con gli stessi pixel, da 100% a 300% («…
//     sbagliate» 0), il suggerimento del campo del filtro e gli avvisi di una versione nuova («prova misure: …», 1)
//   - --prova-dati[=<caso>]: niente finestra; di chi sono impostazioni e tema (core/utente.cpp): stesso account, con i
//     diritti (finti), un altro, non riconosciuto, cartella o registro negati, giunzioni e collegamenti, un dominio
//     lontano. I profili sono finti, in una cartella temporanea; il registro anche, in una chiave volatile sotto
//     HKCU\Software\z-t-prova (la radice delle prove della suite). «prova dati: …» nel registro dell'app, 1 se va;
//     l'uscita è quanti controlli non vanno
// Per il resto non scrive impostazioni: niente nella cartella dei dati (%APPDATA%\z-motore-minimo).

// --- chi è l'app (come l'id.h di un'app) -----------------------------------------------------------
#define ZF_VERSION L"0.0.0"
#define ZF_NAME L"[z] motore minimo"
#define ZF_FILE L"z-motore-minimo"
#ifdef PROVA_AGGIORNA
#include "../build/aggiornamento-prova.h" // ZF_UPD_SOURCE e ZF_UPD_KEY, scritti da prove\aggiornamento-cartella.py; niente ZF_REPO
#else
#define ZF_REPO L"Zyruel/-z-"
#endif
#define ZF_TAG L"z-motore-minimo-v"
#define ZF_TAG_OLD L"z-motore-minimo-v"
#define ZF_TAG_RELEASE ZF_TAG
#define ZF_ID L"z-motore-minimo"
#define ZF_LOG_NAME L"z-motore-minimo-log.txt"
#ifdef PROVA_IMG_LINEAR
#define ZF_IMG_LINEAR // prompt 123: le immagini (anteprima, miniature) campionate in modo lineare (core/gfx.cpp)
#endif
#ifdef PROVA_COLORI_APP
// Con /DPROVA_COLORI_APP: l'identità di un'altra app (prompt 121). Accento, selezione e errore diversi,
// finestra più larga, avviso d'errore di 6 s; il campione in fondo (accento, errore, rettangolo di
// selezione) e la riga corrente nella tabella li mostrano. Senza, il programma è quello di sempre
#define ZF_COLORS_APP(X) \
    X(C_ACCENT,   rgba(0x3d, 0xd6, 0x8c),        rgba(0x0a, 0x7d, 0x4c)) \
    X(C_SEL,      rgba(0x1c, 0x4a, 0x38),        rgba(0xcc, 0xf0, 0xdf)) \
    X(C_SEL_HOVER, rgba(0x23, 0x5c, 0x45),       rgba(0xb8, 0xe6, 0xd2)) \
    X(C_SEL_EDGE, rgba(0x3d, 0xd6, 0x8c),        rgba(0x0a, 0x7d, 0x4c)) \
    X(C_ERR,      rgba(0xff, 0x9a, 0x3c),        rgba(0xb3, 0x5a, 0x00))
#define ZF_WINDOW_W 1280
#define ZF_WINDOW_H 760
#define ZF_WINDOW_MIN_W 560
#define ZF_WINDOW_MIN_H 320
#define ZF_NOTICE_ERROR 6000
#endif
#define ZF_USER_TEST // --prova-dati: chi sta usando il PC si finge (core/utente.cpp)
#define ZF_ICON 1 // nessuna risorsa: Windows lascia la sua icona generica

#include "../core/base.h"
#define WM_APP_ROWS (WM_APP + 1) // le righe della tabella "lette" su un thread: lParam RowsLoad*
#define WM_APP_TICK (WM_APP + 2) // un giro del lavoro periodico (WorkEvery): l'interruttore cambia, nessun dato
#define WM_APP_SAMPLE (WM_APP + 3) // un campione dei grafici: nessun dato, i valori finti li fa la finestra
#define WM_APP_POPUP (WM_APP + 4) // il menu a comparsa si è chiuso (core/popup.cpp): lParam MiniPopup* con la scelta
#define WM_APP_TRAY (WM_APP + 5) // il clic sull'icona nell'area di notifica (core/tray.cpp), passato dal thread dell'icona a quello della finestra: lParam il punto dello schermo (MAKELPARAM), wParam 1 se dalla tastiera
#define WM_APP_POPTEST (WM_APP + 6) // --prova-popup: il thread della prova chiede un menu a comparsa in (120, 120); wParam POPTEST_*
enum { POPTEST_KEY = 1, POPTEST_SEARCH = 2 }; // dalla tastiera, con la ricerca
struct WinLiveExtra {};
#include "../core/work.h"
#include "../core/theme.h"
#include "../core/gfx.cpp"
// --prova-filtro (prompt 174): gli appunti finti, per provare copia e incolla della casella senza toccare
// quelli di chi usa il PC. Senza la prova sono quelli veri; le funzioni di Windows si ridefiniscono solo
// mentre si compila core/text.cpp
static bool g_fakeClip = false;
// Occupati: un altro programma li tiene aperti (OpenClipboard fallisce con ERROR_ACCESS_DENIED). Quel
// thread aspetta CLIP_WAIT_MAX e rinuncia, come con rdpclip
static volatile bool g_fakeClipBusy = false;
static HGLOBAL g_fakeClipData = nullptr;
// Come quelli veri, gli appunti finti li ha uno per volta: li leggono e scrivono thread diversi
static SRWLOCK g_fakeClipLock = SRWLOCK_INIT;
static BOOL miniOpenClipboard(HWND h) {
    if (!g_fakeClip) return OpenClipboard(h);
    if (g_fakeClipBusy) { SetLastError(ERROR_ACCESS_DENIED); return FALSE; }
    AcquireSRWLockExclusive(&g_fakeClipLock);
    return TRUE;
}
static BOOL miniCloseClipboard() {
    if (!g_fakeClip) return CloseClipboard();
    ReleaseSRWLockExclusive(&g_fakeClipLock);
    return TRUE;
}
static BOOL miniEmptyClipboard() {
    if (!g_fakeClip) return EmptyClipboard();
    if (g_fakeClipData) GlobalFree(g_fakeClipData);
    g_fakeClipData = nullptr;
    return TRUE;
}
static HANDLE miniSetClipboardData(UINT f, HANDLE d) {
    if (!g_fakeClip) return SetClipboardData(f, d);
    g_fakeClipData = (HGLOBAL)d;
    return d;
}
static HANDLE miniGetClipboardData(UINT f) { return g_fakeClip ? (HANDLE)g_fakeClipData : GetClipboardData(f); }
#define OpenClipboard miniOpenClipboard
#define CloseClipboard miniCloseClipboard
#define EmptyClipboard miniEmptyClipboard
#define SetClipboardData miniSetClipboardData
#define GetClipboardData miniGetClipboardData
#include "../core/text.cpp"
#undef OpenClipboard
#undef CloseClipboard
#undef EmptyClipboard
#undef SetClipboardData
#undef GetClipboardData
#include "../core/table.h"
struct MenuExtra {};
#include "../core/ui.h"
#include "../core/anim.h"
#include "../core/app-richiami.h"
#include "../core/icons.cpp"
#include "../core/shortcuts.cpp"
#include "../core/draw.cpp"
#include "../core/graph.cpp"
#include "../core/menu.cpp"
#include "../core/table-cols.cpp"
#include "../core/table-rows.cpp"
#include "../core/sidebar.cpp"
#include "../core/notice.h"
#include "../core/stats.cpp"
#include "../core/chrome.cpp"
struct WinStartExtra {};
#include "../core/windows.cpp"
#include "../core/utente.cpp"
#include "../core/settings.cpp"
#include "../core/update.cpp"
#include "../core/hybrid.cpp"
#include "../core/loop.cpp"
#include "../core/avvio.cpp"
struct TooltipExtra {};
#include "../core/tooltip.cpp"
#include "../core/stato.cpp"
#include "../core/popup.cpp"
#include "../core/tray.cpp"

// --- la tabella: Nome, Numero, Tipo e Dimensione ---------------------------------------------------
// Sullo schermo, da sinistra: Nome, Tipo, Numero, Dimensione; con la finestra stretta cedono Tipo,
// poi Dimensione, poi Numero (un ordine diverso da quello dello schermo, apposta)
enum { COL_NAME, COL_NUM, COL_KIND, COL_SIZE, COL_COUNT };
// Le larghezze predefinite (un'app le ha nel suo theme.h)
constexpr float NUM_W = 80, KIND_W = 100, SIZE_W = 90;
static const TableColDef kColDefs[] = {
    { L"Nome", L"Ordina per nome", nullptr, nullptr, false, false, 0, true },
    { L"Numero", L"Ordina per numero", nullptr, "numero", true, true, NUM_W, true },
    { L"Tipo", L"Ordina per tipo", nullptr, "tipo", false, false, KIND_W, true },
    { L"Dimensione", L"Ordina per dimensione", nullptr, "dimensione", true, true, SIZE_W, true },
};
static const int kColOrder[] = { COL_KIND, COL_NUM, COL_SIZE };
static const int kColYield[] = { COL_KIND, COL_SIZE, COL_NUM };
static TableCols kCols = { kColDefs, COL_COUNT, kColOrder, kColYield }; // non const: --colonne-nascoste accende hideUnfit
constexpr uint32_t ROWS = 300;

// Le righe per le funzioni table* del motore: il nome "Riga N", il numero un valore sparso, il tipo tra
// tre e la dimensione un altro valore sparso
struct MiniRows {
    static int num(uint32_t r) { return (int)(r * 37 % 1000); }
    static int name(uint32_t r, wchar_t* b) { return _snwprintf(b, 15, L"Riga %03u", r + 1); }
    static const wchar_t* kind(uint32_t r) {
        static const wchar_t* const k[] = { L"Documento", L"Immagine", L"Archivio" };
        return k[r % 3];
    }
    static int size(uint32_t r) { return (int)(r * 53 % 900) + 1; } // KB
    uint32_t count() const { return ROWS; }
    bool less(int col, uint32_t a, uint32_t b, bool desc) const {
        if (col == COL_NUM && num(a) != num(b)) return desc ? num(a) > num(b) : num(a) < num(b);
        if (col == COL_KIND && wcscmp(kind(a), kind(b))) return (wcscmp(kind(a), kind(b)) < 0) != desc;
        if (col == COL_SIZE && size(a) != size(b)) return desc ? size(a) > size(b) : size(a) < size(b);
        return desc && col == COL_NAME ? a > b : a < b;
    }
    bool textHas(uint32_t row, const wchar_t* lower) const {
        wchar_t b[16];
        name(row, b);
        b[0] = L'r'; // "riga 001": il filtro è minuscolo
        return wcsstr(b, lower) != nullptr;
    }
    TableBucket bucket(int, uint32_t row) const { return TableBucket{ (uint32_t)(num(row) / 100), nullptr }; }
    std::wstring label(int, const TableValue& v) const { return L"da " + std::to_wstring(v.key * 100); }
    bool valueBefore(int, const TableValue& a, const TableValue& b) const { return a.key < b.key; }
    bool valueDesc(int) const { return false; }
    bool flags(int) const { return false; }
    bool groupable(int) const { return false; }
};

// L'opzione finta: ⚙ della barra laterale (o Ctrl+,) mostra un avviso al posto delle opzioni di un'app
static void optionsOpen();

// I bordi delle colonne, per il trascinamento del motore
static void layout();
static float sideContentH(); // la barra laterale: l'altezza del contenuto (sideWalk)
struct MiniEdges;

// --- lo stato della finestra ----------------------------------------------------------------------
enum { CMD_MENU = 1, CMD_INFO, CMD_ERROR, CMD_SHIELD, CMD_CLOSE, CMD_FILTER_CLEAR, CMD_COPY, CMD_DELETE, CMD_SIDEBAR, CMD_OPTIONS,
       CMD_SEARCH, CMD_SEARCH_BIG, CMD_POPUP, CMD_POPUP_SEARCH, CMD_POPNOTICE, CMD_POPNOTICE_ERR,
       CMD_COL = 50, CMD_PICK = 100 }; // i comandi: voci del menu e tasti; CMD_COL + c: la colonna c nel menu delle colonne; CMD_PICK + n: la voce n del menu con ricerca
const int SEARCH_ITEMS = 300, SEARCH_ITEMS_BIG = 10000; // le voci del menu con ricerca (Ctrl+K, Ctrl+Maiusc+K)
enum { EDGE_SIDE = COL_COUNT };                       // il bordo della barra laterale, dopo quelli delle colonne (MiniEdges)
const int SIDE_SECS = 3;                              // le sezioni della barra laterale (kSideSecs)
static const wchar_t kAskText[] = L"Elimina?"; // la domanda della conferma sul posto
static const wchar_t kLongPath[] = L"C:\\Users\\utente\\Documenti\\Progetti\\una cartella con spazi\\e una sottocartella\\prova.txt";
enum { TIMER_NOTICE = 1, TIMER_PROBE };               // l'avviso scade: si ridisegna; --prova-avvio: sveglia il ciclo
enum { TIP_PANEL = 1, TIP_GRAPH };                     // il tooltip del pannello e quello dei grafici (index: age; owner: il grafico)
const int GRAPHS = 2, GRAPH_N = 60;                    // i grafici del pannello, campioni a vista
const DWORD SAMPLE_MS = 1000;                          // un campione al secondo, come in [z]t
static const wchar_t* const kGraphName[GRAPHS] = { L"Processore", L"Disco" };
static const wchar_t* const kGraphSeries[GRAPHS][2] = { { L"Uso", nullptr }, { L"Lettura", L"Scrittura" } };

struct Mini : UiState, TableState, TableLines, TableWin, TableLayout, TableFilterBar {
    Notice note;
    float px0 = 0, py0 = 0, pw = 0, ph = 0; // il pannello, all'ultimo frame
    double panelAt = 0;                      // per la dissolvenza d'ingresso
    float headY = 0, nameEnd = 0, footY = 0; // la tabella: intestazione, fine del nome, barra in fondo
    float nameRoom = 0;                      // lo spazio delle colonne dopo il nome (tableColsPlace, tableColMax)
    bool loaded = false;                     // le righe sono arrivate (WM_APP_ROWS)
    int mx = -1, my = -1;                    // il mouse nella finestra (-1: fuori), per l'hover che segue le righe
    bool menuClosedByClick = false;          // il clic ha chiuso il menu: il secondo di un doppio clic non fa altro
    bool sideOpen[SIDE_SECS] = { true, true, true }; // le sezioni della barra laterale aperte
    int sideCur = 0;                         // la voce corrente della barra laterale
    bool switchOn = false;                   // l'interruttore del pannello, che il lavoro periodico cambia
    float switchAnim = -1;                   // drawSwitch: sotto zero, al primo frame niente animazione
    std::shared_ptr<WorkEvery> ticker;       // il lavoro periodico (core/work.h): un giro ogni TICK_MS
    GraphHist graph[GRAPHS];                 // i grafici: Processore (una serie, 100%), Disco (due serie, sul massimo)
    Box graphBox[GRAPHS] = {};               // dove sono, all'ultimo frame
    int graphHover[GRAPHS] = { -1, -1 };     // il campione sotto il mouse (graphAgeAt)
    uint32_t seed = 12345;                   // i valori finti
    std::shared_ptr<WorkEvery> sampler;      // un campione ogni SAMPLE_MS
};
static thread_local Mini* t_mini = nullptr;
#define M ZF_WIN(t_mini, "M")

// Le colonne della tabella e il bordo della barra laterale, che sta a destra di ciò che comanda
struct MiniEdges {
    float& chosen(int b) { return b == EDGE_SIDE ? sidebarChosen() : M.colW[b]; }
    float shown(int b) { return b == EDGE_SIDE ? sidebarShown() : M.colWd[b]; }
    bool vertical(int) { return false; }
    bool before(int b) { return b == EDGE_SIDE; }
    void set(int b, float w) {
        if (b == EDGE_SIDE) sidebarWidthSet(w);
        else tableColSetWidth(M, b, w, tableColMax(kCols, M, b, M.nameRoom));
        layout();
    }
    void aside(int) {}
    void back(int) { layout(); }
    bool moved(int) { return false; }
};

static Shortcut kKeys[] = {
    { { K(CMD_MENU, KC, 'M') }, L"Apre il menu" },
    { { K(CMD_COPY, KC, 'C') }, L"Copia il nome della riga" },
    { { K(CMD_DELETE, 0, VK_DELETE) }, L"Elimina la riga, con la conferma sul posto" },
    { { K(CMD_SIDEBAR, KC, 'B') }, L"Nasconde o mostra la barra laterale" },
    { { K(CMD_OPTIONS, KC, VK_OEM_COMMA) }, L"Mostra un avviso al posto delle opzioni" },
    { { K(CMD_SEARCH, KC, 'K') }, L"Apre il menu con la casella di ricerca (300 voci)" },
    { { K(CMD_SEARCH_BIG, KC | KS, 'K') }, L"Lo stesso con 10 000 voci" },
    { { K(CMD_POPUP, KC, 'P') }, L"Apre il menu a comparsa, fuori dalla finestra, sul mouse" },
    { { K(CMD_POPUP_SEARCH, KC | KS, 'P') }, L"Lo stesso con la casella di ricerca (60 voci)" },
    { { K(CMD_POPNOTICE, KC, 'N') }, L"Mostra un avviso a comparsa, fuori dalla finestra, in basso a destra" },
    { { K(CMD_POPNOTICE_ERR, KC | KS, 'N') }, L"Lo stesso, d'errore" },
    { { { L"Digitare", 0 } }, L"Filtra le righe" },
    { { { L"Su, Giù, PagSu, PagGiù, Home, Fine", 0 } }, L"Muove la riga scelta" }, // a mano: dipendono dal contesto
    { { { L"Invio", 0 } }, L"Dice la riga scelta con un avviso" },
    { { { L"Esc", CMD_FILTER_CLEAR } }, L"Svuota il filtro" }, // a mano (dipende dal contesto), con l'id per shortcutsOf
    { { { L"F12", 0 } }, L"Mostra statistiche e tempi" },
};
static const ShortcutGroup kGroups[] = { { L"Prova", kKeys, (int)(sizeof(kKeys) / sizeof(kKeys[0])) } };
#undef K // la macro serve solo alla tabella: un K( scritto altrove non si espande in silenzio

// A sinistra la barra laterale fino in fondo; a destra di lei la tabella nella metà sinistra, il
// pannello nella destra
static void layout() {
    UI.rowH = rowHeightNow();
    UI.statusH = UI.rowH;
    UI.sbW = px(ui::SCROLL_W);
    UI.padX = px(ui::PAD_X);
    UI.tabH = floorf(UI.rowH * ui::TAB_BAR);
    UI.capW = px(ui::CAPTION_W);
    float W = (float)G.w, H = (float)G.h;
    sidebarLayout(UI.tabH, H, 0, true); // nessuno spazio da tenere oltre la frazione massima; con le opzioni: ⚙ in fondo, e la banda a barra nascosta
    M.headY = UI.tabH;
    M.listX = UI.sidebar.w;
    M.listR = M.listX + floorf((W - M.listX) * 0.5f);
    M.listTop = M.headY + UI.rowH;
    M.footY = H;
    M.listH = std::max(0.0f, H - UI.statusH - M.listTop);
    M.perLine = 1;
    M.cellX = M.listX;
    M.cellW = M.listR - UI.sbW - M.listX;
    M.cellH = UI.rowH;
    M.iconX = M.listX + UI.padX;
    M.nameX = M.iconX + (float)I.size + px(ui::GAP_M);
    for (int c = 1; c < COL_COUNT; c++) M.colWd[c] = M.colOn >> c & 1 ? px(M.colW[c]) : 0; // ogni volta dalle larghezze volute
    float right = M.listR - UI.sbW - UI.padX;
    M.nameRoom = right - M.listX - px(ui::COL_MIN) * 2; // il nome tiene almeno due colonne strette
    tableColsPlace(kCols, M, right, M.nameRoom, &M.colFilter);
    // Una colonna che si nasconde non ha più bordo: il mouse rimasto lì non dà il cursore ↔
    if (M.colHover >= 0 && M.colWd[M.colHover] <= 0) M.colHover = -1;
    // Una colonna nascosta comincia dove comincia la successiva; senza nessuna il nome arriva in fondo
    M.nameEnd = tableColLast(kCols, M) < 0 ? right : M.colX[kColOrder[0]] - UI.padX;
    tableFilterBarPlace(M, M);
    tableClampScroll(M, M);
    sidebarScrollClamp(sideContentH()); // più alta, la barra può non avere più niente da scorrere
}

// La vista da capo: ordine della colonna scelta, poi il filtro
static void viewRebuild() {
    confirmCancel(); // un filtro o un ordine nuovi: la riga della domanda può non esserci più
    if (!M.loaded) return;
    tableSort(MiniRows(), M.order, M.sortCol, M.sortDesc);
    tableFilterInto(MiniRows(), M, M.view, -1);
    M.sel = std::min(M.sel, std::max(0, (int)M.view.size() - 1));
    tableClampScroll(M, M);
    UI.dirty = true;
}

// La riga del cursore (il suo numero nella sorgente), -1 se non c'è
static int curRow() { return M.sel >= 0 && M.sel < (int)M.view.size() ? (int)M.view[M.sel] : -1; }

// La lista da tastiera: Su, Giù, PagSu, PagGiù, Home, Fine spostano il cursore e la selezione, Invio dice
// quale riga è. false: il tasto non è della lista
static bool listKey(WPARAM vk) {
    if (M.view.empty()) return false;
    int vi = std::max(0, std::min(M.sel, (int)M.view.size() - 1));
    switch (vk) {
    case VK_UP:
    case VK_DOWN: {
        int u = tableLineStep(M, M, vi, vk == VK_UP ? -1 : 1);
        if (u >= 0) vi = u;
        break;
    }
    case VK_PRIOR:
    case VK_NEXT: vi = tablePageStep(M, M, vi, vk == VK_PRIOR ? -1 : 1, M.listH - M.cellH); break;
    case VK_HOME: vi = 0; break;
    case VK_END: vi = (int)M.view.size() - 1; break;
    case VK_RETURN: {
        wchar_t b[16];
        int n = MiniRows::name(M.view[vi], b);
        notice(L"Invio: " + std::wstring(b, (size_t)n), true);
        return true;
    }
    default: return false;
    }
    M.sel = vi;
    tableSelOnly(M, vi);
    tableEnsureVisible(M, M);
    UI.dirty = true;
    return true;
}

// Ctrl+C: il nome della riga negli appunti, su un thread; l'esito torna come WM_APP_CLIPSET
static void rowCopy() {
    int r = curRow();
    if (r < 0) return;
    wchar_t b[16];
    int n = MiniRows::name((uint32_t)r, b);
    clipSetText(new ClipSet{ UI.hwnd, std::wstring(b, (size_t)n), L"Nome copiato", L"Impossibile copiare il nome" });
}

// Il secondo gesto della conferma: la riga r "eliminata" (la prova non la toglie)
static void rowDeleted(int r) {
    wchar_t b[16];
    int n = MiniRows::name((uint32_t)r, b);
    notice(std::wstring(b, (size_t)n) + L" eliminata (la prova la lascia)", true);
}

// Canc, o la voce del menu: la prima volta la domanda, la seconda (o un clic sulla domanda) elimina. La
// riga poi non sparisce: la prova è la domanda
static void rowDelete() {
    int r = curRow();
    if (r < 0) return;
    if (confirmIs(r)) { confirmCancel(); rowDeleted(r); }
    else confirmSet(r);
}

// Le righe "lette" su un thread, come la prima lettura di un'app: il primo frame le aspetta (firstWait)
struct RowsLoad { HWND hwnd; };
ZF_WORK(WM_APP_ROWS, RowsLoad)
static void rowsLoadRun(std::unique_ptr<RowsLoad> L) {
    HWND h = L->hwnd;
    workPost<WM_APP_ROWS>(h, L.release());
}
// Il lavoro periodico del motore (workEveryStart): a ogni giro un messaggio senza dati, e la finestra
// cambia l'interruttore. Il contesto è solo del thread
struct Tick { HWND hwnd; };
const DWORD TICK_MS = 1500;
static void tickRun(Tick& t) { PostMessageW(t.hwnd, WM_APP_TICK, 0, 0); }
// I campioni dei grafici: in un'app il thread legge i valori e consegna solo il campione nuovo;
// qui i valori sono finti e li fa la finestra
static void sampleRun(Tick& t) { PostMessageW(t.hwnd, WM_APP_SAMPLE, 0, 0); }

// Un numero finto tra 0 e 1
static float fakeRand() {
    M.seed = M.seed * 1664525u + 1013904223u;
    return (float)(M.seed >> 8) / 16777216.0f;
}
// I valori come li scriverebbe l'app: "4,2%" e "1,5 MB/s", con la virgola
static std::wstring percentText(float v) {
    wchar_t b[32];
    _snwprintf(b, 31, L"%.1f%%", v);
    for (wchar_t* c = b; *c; c++) if (*c == L'.') *c = L',';
    return b;
}
static std::wstring rateText(float v) {
    const wchar_t* u[] = { L"B/s", L"KB/s", L"MB/s", L"GB/s" };
    int i = 0;
    while (v >= 1024 && i < 3) { v /= 1024; i++; }
    wchar_t b[32];
    _snwprintf(b, 31, i && v != floorf(v) ? L"%.1f %s" : L"%.0f %s", v, u[i]); // una scala tonda senza decimale: "5 MB/s"
    for (wchar_t* c = b; *c; c++) if (*c == L'.') *c = L',';
    return b;
}
static std::wstring graphValueText(int i, float v) { return i == 0 ? percentText(v) : rateText(v); }

static void graphHoverAt(int x, int y); // più sotto, con il mouse
static void tipMouseMove(int x, int y);

// Un campione nuovo per ogni grafico: il processore oscilla con qualche picco, il disco legge a
// raffiche e scrive meno
static void graphSample() {
    float cpu = std::min(100.0f, 4 + fakeRand() * 10 + (fakeRand() < 0.12f ? fakeRand() * 70 : 0));
    float rd = fakeRand() < 0.3f ? fakeRand() * 3e6f : fakeRand() * 2e4f, wr = fakeRand() * fakeRand() * 8e5f;
    graphPush(M.graph[0], cpu);
    graphPush(M.graph[1], rd, wr);
    // Il grafico si è spostato sotto il mouse fermo (DESIGN §6): mentre cresce da destra un campione
    // può arrivare dove prima non c'era niente; il tooltip che si vede ha un altro valore
    // (non durante un gesto o col menu aperto, come WM_MOUSEMOVE)
    if (M.mx >= 0 && !appBusy() && !UI.menu.open) { graphHoverAt(M.mx, M.my); tipMouseMove(M.mx, M.my); }
    if (T.visible && T.kind == TIP_GRAPH) tipShow();
    UI.dirty = true;
}
static void onRows(RowsLoad* raw) {
    std::unique_ptr<RowsLoad> L(raw);
    M.loaded = true;
    tableSelReset(M, ROWS);
    viewRebuild();
}

static TableHead headBox() {
    return TableHead{ M.listX, M.listR - UI.sbW, M.headY, UI.rowH, M.headY + floorf((UI.rowH - F.lineH) * 0.5f), M.nameX, M.nameEnd };
}

// Pannello, intestazione e lista, fuori dalla parte coperta da F12 (a ciò che sta sotto F12 non
// arriva niente, DESIGN §7)
static bool inPanel(int x, int y) {
    return !statsCovers(x, y) && x >= M.px0 && x < M.px0 + M.pw && y >= M.py0 && y < M.py0 + M.ph;
}
static bool inHead(int x, int y) { return !statsCovers(x, y) && y >= M.headY && y < M.listTop && x >= M.listX && x < M.listR - UI.sbW; }
static bool inList(int x, int y) { return !statsCovers(x, y) && y >= M.listTop && y < M.listTop + M.listH && x >= M.listX && x < M.listR; }
static int rowAt(int x, int y) {
    if (!inList(x, y) || x >= tableItemsRight(M)) return -1;
    float ox, oy;
    tableScrollOffset(M, M, ox, oy);
    int i = (int)floorf((y - M.listTop + oy) / UI.rowH);
    return i >= 0 && i < (int)M.view.size() ? i : -1;
}

// --- la barra laterale (core/sidebar.cpp): il contenuto è dell'app ---------------------------------
// Gli indici di hover: le voci da 0, di seguito tra le sezioni; il titolo della sezione s è -2 - s
struct MiniSideItem { const wchar_t* name; const wchar_t* free; float used; bool parent; uint32_t glyph = 0; };
static const MiniSideItem kSideFolders[] = {
    { L"Documenti", nullptr, -1, false },
    { L"Immagini", nullptr, -1, false, IC_IMAGE }, // una voce con glifo al posto dell'icona della shell
    { L"Una cartella con un nome molto lungo che non ci sta", nullptr, -1, false },
};
static const MiniSideItem kSideDrives[] = {
    { L"Disco locale (C:)", L"112 GB", 0.55f, true }, // contiene la corrente: la pillola attenuata
    { L"Archivio con un nome molto lungo (D:)", L"20,4 GB", 0.95f, false }, // oltre il 90%
    { L"Chiavetta (E:)", L"3,1 GB", 0.2f, false },
};
struct MiniSideSec { const wchar_t* title; const MiniSideItem* items; int n; bool drives; const wchar_t* empty; uint32_t glyph = 0; };
static const MiniSideSec kSideSecs[SIDE_SECS] = {
    { L"Cartelle", kSideFolders, 3, false, nullptr },
    { L"Unità", kSideDrives, 3, true, nullptr, IC_THIS_PC }, // un titolo con glifo, gli altri due senza
    { L"Recenti", nullptr, 0, false, L"Nessuna cartella recente" },
};

// La geometria del contenuto, la stessa per il mouse e per l'altezza: l'elemento alla y py (-1
// nessuno) e, in contentH, l'altezza di tutto. Il disegno (drawSide) la segue passo per passo
static int sideWalk(float py, float* contentH) {
    float y = sidebarContentY(), y0 = y, sh = sidebarSectionH(), ih = UI.sidebar.itemH;
    int hit = -1, id = 0;
    for (int s = 0; s < SIDE_SECS; s++) {
        const MiniSideSec& sec = kSideSecs[s];
        if (s > 0) y += px(ui::GAP_L);
        if (py >= y && py < y + sh) hit = -2 - s;
        y += sh;
        int rows = !M.sideOpen[s] ? 0 : std::max(1, sec.n); // una sezione vuota ha la riga della nota
        for (int i = 0; i < rows; i++, y += ih)
            if (sec.n && py >= y && py < y + ih) hit = id + i;
        id += sec.n;
    }
    if (contentH) *contentH = y - y0 + px(ui::GAP_M);
    return hit;
}
static int sideHitAt(int x, int y) {
    return sidebarIn(x, y) && !statsCovers(x, y) && !sidebarEdgeAt(x, y) ? sideWalk((float)y, nullptr) : -1;
}
static float sideContentH() { float h = 0; sideWalk(-1e9f, &h); return h; }
// La voce i (indice di hover) e se è un'unità
static const MiniSideItem* sideItemOf(int i, bool& drive) {
    for (const MiniSideSec& sec : kSideSecs) {
        if (i < sec.n) { drive = sec.drives; return &sec.items[i]; }
        i -= sec.n;
    }
    return nullptr;
}

static void drawSide(double dt) {
    if (!UI.sidebar.visible) return; // nascosta: resta la banda, che disegna sidebarFootDraw
    SidebarPen p = sidebarDrawBegin(dt, M.colDrag == EDGE_SIDE);
    // Icone della shell chieste su un thread: finché non arrivano, niente
    const IconEntry* folder = iconForKey(L"<dir>", L"cartella", FILE_ATTRIBUTE_DIRECTORY, true, false);
    const IconEntry* drive = iconForKey(L"C:\\", L"C:\\", 0, false, false);
    int id = 0;
    for (int s = 0; s < SIDE_SECS; s++) {
        const MiniSideSec& sec = kSideSecs[s];
        if (s > 0) p.y += px(ui::GAP_L);
        sidebarSection(p, sec.title, UI.sidebar.hover == -2 - s, M.sideOpen[s], sec.glyph);
        if (M.sideOpen[s] && !sec.n) sidebarNote(p, sec.empty, px(ui::SIDE_INDENT));
        for (int i = 0; M.sideOpen[s] && i < sec.n; i++) {
            const MiniSideItem& it = sec.items[i];
            SidebarRow r;
            r.id = id + i;
            r.icon = sec.drives ? drive : folder;
            r.glyph = it.glyph;
            r.indent = px(ui::SIDE_INDENT);
            r.current = r.id == M.sideCur;
            r.parent = it.parent && !r.current;
            if (it.free) { r.rightText = it.free; r.used = it.used; }
            r.keepTail = sec.drives ? 5 : 0; // " (C:)" resta anche quando il nome non ci sta
            sidebarRow(p, r, it.name);
        }
        id += sec.n;
    }
}

// Il mouse in (x, y) sulla barra: l'elemento sotto di lui
static void sideMouse(int x, int y) { sidebarHoverSet(sideHitAt(x, y)); }

// L'hover di tutto ciò che sta sotto il mouse in (x, y): righe, bordi delle colonne, × del filtro,
// barra laterale. Da un movimento, o da un cambio che sposta le cose sotto il mouse fermo (Ctrl+B)
static void mouseHover(int x, int y) {
    int h = rowAt(x, y), b = inHead(x, y) ? tableColBorderAt(kCols, M, x, UI.padX) : -1;
    confirmHover(h >= 0 ? (int)M.view[h] : -1); // uscendo dalla riga la conferma si annulla
    bool fc = !statsCovers(x, y) && tableFilterClearAt(M, x, y);
    sideMouse(x, y);
    sidebarOptionsHover(statsCovers(x, y) ? -1 : x, y);
    if (h != M.hover || b != M.colHover || fc != M.fltClearHover) {
        M.hover = h;
        M.colHover = b;
        M.fltClearHover = fc;
        UI.dirty = true;
    }
}

// Clic sulla barra: titolo (apre o chiude la sezione) o voce (diventa la corrente). true se era sulla barra
static bool sideClick(int x, int y) {
    if (!sidebarIn(x, y) || statsCovers(x, y)) return false;
    int h = sideHitAt(x, y);
    if (h <= -2) {
        M.sideOpen[-2 - h] = !M.sideOpen[-2 - h];
        sidebarScrollClamp(sideContentH());
        sideMouse(x, y); // le voci sotto si sono spostate
    } else if (h >= 0) {
        bool dr = false;
        if (const MiniSideItem* it = sideItemOf(h, dr)) notice(std::wstring(it->name) + L": la voce corrente", true);
        M.sideCur = h;
    }
    UI.dirty = true;
    return true;
}

static void menuOpenAt(float x, float y, bool key) {
    double t0 = nowMs();
    tipHide();
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    menuAdd(L"Mostra avviso informativo", CMD_INFO);
    menuAdd(L"Mostra avviso d'errore", CMD_ERROR);
    menuAdd(L"Mostra avviso con lo scudo", CMD_SHIELD);
    menuSep();
    menuAdd(L"Copia il nome della riga", CMD_COPY, curRow() >= 0); // la scorciatoia accanto viene dalla tabella (shortcutFor)
    menuAdd(L"Elimina la riga", CMD_DELETE, curRow() >= 0);
    menuSep();
    menuAdd(L"Apri menu", CMD_MENU, false); // la scorciatoia accanto viene dalla tabella (shortcutFor)
    menuAdd(L"Menu con ricerca (300 voci)", CMD_SEARCH);
    menuAdd(L"Menu con ricerca (10 000 voci)", CMD_SEARCH_BIG);
    menuAdd(L"Menu a comparsa", CMD_POPUP);
    menuAdd(L"Menu a comparsa con ricerca", CMD_POPUP_SEARCH);
    menuAdd(L"Avviso a comparsa", CMD_POPNOTICE);
    menuAdd(L"Avviso a comparsa d'errore", CMD_POPNOTICE_ERR);
    menuSep();
    menuAdd(L"Chiudi finestra", CMD_CLOSE);
    menuPlace(x, y, key, t0);
}

// Il menu con la casella di ricerca (core/menu.cpp, UI.menu.search): count voci "Voce 0001 Nome", ogni
// settima con una scorciatoia a destra, una ogni undici spenta; scrivendo restano quelle che hanno il
// testo, con le lettere segnate. Le etichette vivono in labels (deque: indirizzi stabili)
static void menuOpenSearch(float x, float y, int count, bool key) {
    double t0 = nowMs();
    tipHide();
    PopupMenu& m = UI.menu;
    m.items.clear();
    m.labels.clear();
    m.paths.clear();
    static const wchar_t* const kNames[] = { L"Alfa", L"Bravo", L"Charlie", L"Delta", L"Echo", L"Foxtrot", L"Golf", L"Hotel" };
    for (int i = 0; i < count; i++) {
        wchar_t b[48];
        _snwprintf(b, 47, L"Voce %04d %s", i + 1, kNames[i % 8]);
        b[47] = 0;
        m.labels.push_back(b);
        m.items.push_back(MenuItem{ m.labels.back().c_str(), i % 7 == 0 ? L"Ctrl+N" : L"", CMD_PICK + i, i % 11 != 10 });
    }
    m.kind = 0;
    m.hot = -1; // quella del menu di prima: da tastiera menuPlace la terrebbe
    m.search = true; // la casella la chiede l'app, per ogni menu (menuPlace la legge e la azzera)
    menuPlace(x, y, key, t0);
}

// --- il menu a comparsa (core/popup.cpp, prompt 125) ----------------------------------------------
// La richiesta con la finestra che l'ha chiesta: il thread la fa girare fino alla chiusura e consegna la
// scelta (WM_APP_POPUP). Un menu per volta
struct MiniPopup : PopupMenuReq { HWND hwnd = nullptr; };
ZF_WORK(WM_APP_POPUP, MiniPopup)
static volatile LONG g_popupLive = 0;
static volatile LONG g_popupChosenLast = -1; // --prova-popup: la scelta dell'ultimo menu chiuso (onPopup), -1 finché non arriva
static void popupThread(std::unique_ptr<MiniPopup> r) {
    HWND h = r->hwnd; // letto prima di release: l'ordine di valutazione degli argomenti non è fissato
    popupMenuRun(*r);
    MiniPopup* res = r.release();
    if (!workPost<WM_APP_POPUP>(h, res)) InterlockedExchange(&g_popupLive, 0); // la finestra non c'è più: nessuno azzererebbe il flag
}
// Le voci: dieci con separatori, una spenta, una con la spunta, la cartella, l'unità e il file con le loro
// icone e un testo a destra; con la ricerca sessanta voci
static void popupItems(PopupMenuReq& r, bool search) {
    r.items.clear();
    auto add = [&](const wchar_t* label, int id, const wchar_t* keys = L"", bool on = true, int icon = 0, const wchar_t* path = L"") {
        PopupItem it;
        it.label = label;
        it.id = id;
        it.keys = keys;
        it.enabled = on;
        it.icon = icon;
        it.path = path;
        r.items.push_back(it);
    };
    if (search) {
        static const wchar_t* const kNames[] = { L"Alfa", L"Bravo", L"Charlie", L"Delta", L"Echo", L"Foxtrot", L"Golf", L"Hotel" };
        for (int i = 0; i < 60; i++) {
            wchar_t b[48];
            _snwprintf(b, 47, L"Voce %04d %s", i + 1, kNames[i % 8]);
            b[47] = 0;
            add(b, CMD_PICK + i, i % 7 == 0 ? L"Ctrl+N" : L"", i % 11 != 10);
        }
        r.search = true;
        return;
    }
    add(L"Nuova finestra", 1, L"Ctrl+N");
    add(L"Opzioni\x2026", 2);
    r.items.push_back(PopupItem()); // un separatore
    add(L"Documenti", 3, L"", true, 1);
    add(L"Disco locale (C:)", 4, L"", true, 2, L"C:\\");
    add(L"Un file di testo", 5, L"", true, 4, L"C:\\prova.txt");
    add(L"Una voce spenta", 6, L"", false);
    add(L"Una voce con la spunta", 7, L"", true, 3);
    r.items.push_back(PopupItem());
    add(L"Chiudi", 8, L"Ctrl+Q");
}
// byKey: aperto dalla tastiera (Ctrl+P, una voce scelta con Invio, Invio o il tasto Menu sull'icona): la prima voce evidenziata
static void popupOpen(bool search, int x, int y, bool byKey) {
    if (InterlockedCompareExchange(&g_popupLive, 1, 0)) return; // uno per volta
    tipHide();
    std::unique_ptr<MiniPopup> r(new MiniPopup());
    r->hwnd = UI.hwnd;
    r->x = x;
    r->y = y;
    r->byKey = byKey;
    r->animations = UI.animations;
    r->fontPx = F.px;
    r->face = F.face;
    r->t0 = nowMs();
    popupItems(*r, search);
    if (!workStart<popupThread>(r)) {
        InterlockedExchange(&g_popupLive, 0);
        notice(L"Il menu a comparsa non parte (thread)", false);
    }
    UI.dirty = true; // i tasti sono del menu: il cursore del filtro se ne va (appKeysElsewhere)
}
// La scelta arriva a finestra chiusa: l'app la esegue qui, sul suo thread
static void onPopup(MiniPopup* raw) {
    std::unique_ptr<MiniPopup> r(raw);
    InterlockedExchange(&g_popupChosenLast, r->chosen); // prima di liberare il flag: la prova la legge quando il flag è libero
    InterlockedExchange(&g_popupLive, 0);
    UI.dirty = true; // la tastiera torna alla finestra: il cursore del filtro ricompare
    if (!r->chosen) notice(L"Menu a comparsa: chiuso senza una scelta", true);
    for (const PopupItem& it : r->items) if (it.id && it.id == r->chosen) notice(L"Menu a comparsa: " + it.label, true);
}
// Prove (--prova-popup, --solo-popup): la finestra compare, resta un momento e si chiude da sola; il
// tempo del primo frame è nel registro. Un thread: la finestra è di un altro
static DWORD WINAPI popupCloser(void*) {
    for (int i = 0; i < 250; i++) { // al più cinque secondi
        HWND w = FindWindowW(kPopupClass, nullptr);
        if (w && IsWindowVisible(w)) {
            Sleep(600);
            PostMessageW(w, WM_CLOSE, 0, 0);
            return 0;
        }
        Sleep(20);
    }
    return 0;
}
static void popupCloseLater() {
    HANDLE h = CreateThread(nullptr, 0, popupCloser, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// --- l'avviso a comparsa (core/popup.cpp, prompt 126) ----------------------------------------------
// Un avviso: da qualunque thread, senza aspettare. Con più chiamate di fila la finestra li impila
static int g_noticeCount = 0;
static void popupNoticeOpen(bool info) {
    PopupNoticeReq r;
    r.text = (info ? L"Avviso a comparsa n. " : L"Avviso a comparsa d'errore n. ") + std::to_wstring(++g_noticeCount);
    r.info = info;
    r.fontPx = F.px;
    r.face = F.face;
    r.animations = UI.animations;
    if (!popupNoticeShow(r)) notice(L"L'avviso a comparsa non parte (thread)", false);
}
// Prova (--prova-avviso): la finestra compare senza togliere il fuoco, sta in basso a destra, con un
// secondo avviso cresce verso l'alto (il bordo in basso non si muove) e sparisce da sola; nel registro
// «prova avviso: …». Un thread: la finestra è di un altro
static HWND g_noticeProbeMain = nullptr;
static HWND g_noticeProbeFg = nullptr; // la finestra col fuoco prima dell'avviso
static double g_noticeProbeT0 = 0;
static int g_noticeProbeFontPx = 0;        // carattere e animazioni della finestra principale, che il thread della prova non ha (F e UI sono del thread)
static std::wstring g_noticeProbeFace;
static bool g_noticeProbeAnim = true;
static DWORD WINAPI noticeProbeThread(void*) {
    HWND w = nullptr;
    for (int i = 0; i < 250 && !(w = FindWindowW(kNoticeClass, nullptr)); i++) Sleep(20);
    if (!w) { hitchLog("prova avviso: non compare", 0, 0); PostMessageW(g_noticeProbeMain, WM_CLOSE, 0, 0); return 0; }
    for (int i = 0; i < 250 && !IsWindowVisible(w); i++) Sleep(20);
    Sleep(150); // un po' dopo la comparsa: se prendesse il fuoco, qui lo si vede
    hitchLog("prova avviso: occupato a schermo", popupNoticeBusy(), 0);
    RECT rc, work;
    GetWindowRect(w, &rc);
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    // La finestra è il pannello più il margine dell'ombra, a destra e sotto: le misure sono del pannello
    int sx = (int)floorf(ui::SHADOW_X * scaleSystem()), sy = (int)floorf(ui::SHADOW_Y * scaleSystem());
    rc.right -= sx;
    rc.bottom -= sy;
    hitchLog("prova avviso: fuoco", GetForegroundWindow() == g_noticeProbeFg, nowMs() - g_noticeProbeT0);
    hitchLog("prova avviso: attivabile", (GetWindowLongW(w, GWL_EXSTYLE) & WS_EX_NOACTIVATE) == 0, 0); // 0: WS_EX_NOACTIVATE c'è
    hitchLogCount("prova avviso: dal bordo destro", (unsigned)(work.right - rc.right), 0);
    hitchLogCount("prova avviso: dal bordo basso", (unsigned)(work.bottom - rc.bottom), 0);
    hitchLogCount("prova avviso: altezza", (unsigned)(rc.bottom - rc.top), 0);
    Sleep(400);
    PopupNoticeReq r;
    r.text = L"Il secondo avviso, d'errore";
    r.info = false;
    popupNoticeShow(r);
    Sleep(200);
    RECT r2;
    GetWindowRect(w, &r2);
    hitchLog("prova avviso: bordo basso fermo", r2.bottom - sy == rc.bottom, 0);
    hitchLogCount("prova avviso: altezza con due", (unsigned)(r2.bottom - sy - r2.top), 0);
    SendMessageW(w, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(30, 12)); // un clic sulla prima riga (il mouse vero non c'entra: il clic usa solo il punto)
    Sleep(150);
    GetWindowRect(w, &r2);
    hitchLogCount("prova avviso: altezza dopo il clic", (unsigned)(r2.bottom - sy - r2.top), 0);
    for (int i = 0; i < 600 && IsWindow(w) && IsWindowVisible(w); i++) Sleep(20);
    hitchLog("prova avviso: scomparso", IsWindow(w) && IsWindowVisible(w) ? 0 : 1, nowMs() - g_noticeProbeT0);
    for (int i = 0; i < 100 && popupNoticeBusy(); i++) Sleep(20); // il thread finisce dopo la sua finestra
    hitchLog("prova avviso: occupato dopo la scomparsa", popupNoticeBusy(), 0);

    // Due clic ravvicinati (dentro il tempo del doppio clic di Windows). Sullo stesso punto il secondo non fa
    // niente: sotto il mouse è sceso l'avviso che stava sopra, non letto. Su un altro punto toglie l'avviso che
    // c'è lì, uno per clic. Un terzo clic veloce sullo stesso punto è un clic nuovo e toglie l'avviso sotto.
    // Cinque avvisi in una finestra nuova; i clic hanno il punto dello schermo
    // che avrebbe dato il mouse (mai quello vero: Zyruel può usarlo)
    for (int i = 1; i <= 5; i++) {
        PopupNoticeReq q;
        q.text = L"Avviso per i clic n. " + std::to_wstring(i);
        q.fontPx = g_noticeProbeFontPx; // lo stesso carattere della prima finestra: l'altezza di una riga si ricava dalle due
        q.face = g_noticeProbeFace;
        q.animations = g_noticeProbeAnim;
        popupNoticeShow(q);
    }
    HWND w2 = nullptr;
    for (int i = 0; i < 250 && !(w2 = FindWindowW(kNoticeClass, nullptr)); i++) Sleep(20);
    for (int i = 0; w2 && i < 250 && !IsWindowVisible(w2); i++) Sleep(20);
    Sleep(200);
    if (!w2) {
        hitchLog("prova avviso: clic ravvicinati, non compare", 0, 0);
    } else {
        RECT c5;
        GetWindowRect(w2, &c5);
        float rowH = (float)((c5.bottom - sy - c5.top) - (rc.bottom - rc.top)) / 4.0f; // cinque righe meno una, in quattro
        float gap = ((float)(rc.bottom - rc.top) - rowH) * 0.5f;                       // lo spazio sopra la prima riga
        auto rows = [&]() { RECT r3; GetWindowRect(w2, &r3); return (int)lroundf(((float)(r3.bottom - sy - r3.top) - 2 * gap) / rowH); };
        auto click = [&](bool bottom) { // il centro della riga in fondo o in cima, nella finestra com'è adesso
            RECT r3;
            GetWindowRect(w2, &r3);
            r3.right -= sx;
            r3.bottom -= sy;
            POINT p = { (r3.left + r3.right) / 2, bottom ? r3.bottom - (int)(gap + rowH * 0.5f) : r3.top + (int)(gap + rowH * 0.5f) };
            ScreenToClient(w2, &p);
            SendMessageW(w2, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(p.x, p.y));
        };
        hitchLogCount("prova avviso: righe prima dei clic", (unsigned)rows(), 0); // 5
        click(true);
        hitchLogCount("prova avviso: righe dopo il primo clic", (unsigned)rows(), 0); // 4
        click(true);                                                                   // lo stesso punto, subito
        hitchLogCount("prova avviso: righe dopo il clic sullo stesso punto", (unsigned)rows(), 0); // 4: non fa niente
        click(true);                                                                   // ancora, subito: il terzo
        hitchLogCount("prova avviso: righe dopo il terzo clic veloce", (unsigned)rows(), 0); // 3: un clic nuovo
        Sleep(GetDoubleClickTime() + 100);                                             // finito il doppio clic
        click(true);
        hitchLogCount("prova avviso: righe dopo il clic in fondo", (unsigned)rows(), 0); // 2
        click(false);                                                                  // un altro punto, subito: la riga in cima
        hitchLogCount("prova avviso: righe dopo il clic in un altro punto", (unsigned)rows(), 0); // 1: uno per clic
    }
    PostMessageW(g_noticeProbeMain, WM_CLOSE, 0, 0);
    return 0;
}
static void noticeProbeStart() {
    g_noticeProbeMain = UI.hwnd;
    g_noticeProbeFg = GetForegroundWindow();
    g_noticeProbeT0 = nowMs();
    g_noticeProbeFontPx = F.px;
    g_noticeProbeFace = F.face;
    g_noticeProbeAnim = UI.animations;
    hitchLog("prova avviso: occupato prima di chiederlo", popupNoticeBusy(), 0);
    popupNoticeOpen(true);
    hitchLog("prova avviso: occupato appena chiesto", popupNoticeBusy(), 0); // la finestra non c'è ancora: lo aspetta
    HANDLE h = CreateThread(nullptr, 0, noticeProbeThread, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// --- l'icona nell'area di notifica (core/tray.cpp, prompt 130) ------------------------------------
// --icona e --prova-icona: l'icona con la finestra (trayStart: un thread suo, che passa il clic al thread
// della finestra con WM_APP_TRAY); il clic sull'icona apre il menu a comparsa nel punto del clic.
// --solo-icona: un processo che tiene solo l'icona (trayRun), senza lo stato di una finestra: il clic fa
// partire un processo solo menu (--solo-popup=x,y), come il launcher di [z]f
//
// I tempi della prova, in ms (sono della prova, non del motore: non stanno in theme.h)
constexpr int TP_POLL = 20;          // ogni quanto si ricontrolla ciò che si aspetta
constexpr int TP_FIND_MS = 5000;     // la finestra dell'icona di questo processo c'è (nasce subito; l'icona nell'area, che aspetta Explorer, è TP_RECT_MS)
constexpr int TP_RECT_MS = 1000;     // Windows dà il punto dell'icona sullo schermo
constexpr int TP_ADDED_MS = 1000;    // trayRun: l'icona è stata aggiunta (g_trayAddedAt), controllato ogni TP_ADDED_POLL
constexpr int TP_ADDED_POLL = 10;
constexpr int TP_MENU_MS = 5000;     // il menu a comparsa si apre, e poi si chiude
constexpr int TP_SETTLE_MS = 300;    // dopo il menu: l'app libera il suo flag (onPopup)
constexpr int TP_SECOND_MS = 3000;   // un secondo avvio esce
constexpr int TP_ICON_MS = 5000;     // --prova-icone-menu: le icone arrivano dai loro thread
constexpr int TP_ICON_TICK = 100;    // ...e ogni quanto il timer sveglia il ciclo
constexpr int TP_QUIT_MS = 5000;     // --chiudi-icona finisce
static bool g_traySolo = false;          // --solo-icona: niente finestra né UI
static HWND g_trayMain = nullptr;        // la finestra a cui il thread dell'icona passa il clic (scritta prima di trayStart)
static volatile LONG g_trayClicks = 0, g_trayRight = 0, g_trayKeys = 0; // i clic arrivati all'app, quanti con il tasto destro e quanti dalla tastiera (scritti dal thread dell'icona, letti da quello della prova)
static HANDLE g_traySoloMenu = nullptr;  // il processo solo menu partito da un clic, finché è vivo: un altro clic (un doppio clic) non ne fa partire un secondo
static HICON appTrayIcon(int) { return CopyIcon(LoadIconW(nullptr, IDI_INFORMATION)); } // una copia dell'icona di Windows, che il motore distrugge
static const wchar_t* appTrayTip() { return ZF_NAME; }

// Questo exe con altri argomenti, in un processo nuovo; proc: l'handle del processo, che chi chiama chiude
static bool selfSpawn(const wchar_t* args, HANDLE* proc) {
    wchar_t exe[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    if (!n || n >= MAX_PATH) return false;
    wchar_t cmd[MAX_PATH + 64];
    _snwprintf(cmd, ARRAYSIZE(cmd) - 1, L"\"%s\" %s", exe, args);
    cmd[ARRAYSIZE(cmd) - 1] = 0;
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return false;
    CloseHandle(pi.hThread);
    AllowSetForegroundWindow(pi.dwProcessId); // l'ultimo input è stato qui: il menu del processo nuovo può prendere il fuoco (popup.cpp, SetForegroundWindow)
    *proc = pi.hProcess;
    return true;
}

static void appTrayClick(int x, int y, bool right) {
    bool key = g_trayByKey; // Invio, Spazio o il tasto Menu sull'icona: il menu con la prima voce evidenziata
    InterlockedIncrement(&g_trayClicks);
    if (right) InterlockedIncrement(&g_trayRight);
    if (key) InterlockedIncrement(&g_trayKeys);
    // Ogni gesto nel registro: con Invio vero sull'icona dice che cosa manda Windows (due righe di tastiera,
    // o un clic e una di tastiera: prove\da-verificare.md)
    hitchLog(right ? "icona: tasto destro" : key ? "icona: tastiera" : "icona: clic", 0, 0);
    if (!g_traySolo) { PostMessageW(g_trayMain, WM_APP_TRAY, key, MAKELPARAM(x, y)); return; } // la finestra apre il menu: un menu per volta, popupOpen lo sa
    if (g_traySoloMenu) {
        if (WaitForSingleObject(g_traySoloMenu, 0) == WAIT_TIMEOUT) return;
        CloseHandle(g_traySoloMenu);
        g_traySoloMenu = nullptr;
    }
    wchar_t arg[48];
    _snwprintf(arg, ARRAYSIZE(arg) - 1, L"--solo-popup=%d,%d,%d", x, y, key ? 1 : 0);
    arg[ARRAYSIZE(arg) - 1] = 0;
    selfSpawn(arg, &g_traySoloMenu);
}

// La finestra dell'icona di questo processo, nullptr se non c'è. trayFind prende la prima di qualunque
// processo (un --solo-icona rimasto acceso farebbe passare la prova senza che questa icona esista)
static HWND trayFindOwn() {
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, kTrayClass, nullptr)) != nullptr; ) {
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid == GetCurrentProcessId()) return w;
    }
    return nullptr;
}
// Aspetta (al più ms) che la finestra dell'icona di questo processo ci sia
static HWND trayWaitOwn(int ms) {
    HWND w = nullptr;
    for (int i = 0; i * TP_POLL < ms && !(w = trayFindOwn()); i++) Sleep(TP_POLL);
    return w;
}
// Dove sta l'icona sullo schermo: Windows lo sa solo se c'è
static bool trayIconRect(HWND w, RECT& r) {
    NOTIFYICONIDENTIFIER id = {};
    id.cbSize = sizeof(id);
    id.hWnd = w;
    id.uID = TRAY_ID;
    return Shell_NotifyIconGetRect(&id, &r) == S_OK;
}
// Aspetta (al più TP_RECT_MS) che Windows sappia dove sta l'icona
static bool trayWaitRect(HWND w, RECT& r) {
    bool shown = false;
    for (int i = 0; i * TP_POLL < TP_RECT_MS && !(shown = trayIconRect(w, r)); i++) Sleep(TP_POLL);
    return shown;
}
// Aspetta (al più ms) che il menu a comparsa, di questo processo o di un altro, sia visibile o non lo sia più
static bool popupWait(bool visible, int ms) {
    for (int i = 0; i * TP_POLL < ms; i++) {
        HWND p = FindWindowW(kPopupClass, nullptr);
        if ((p && IsWindowVisible(p)) == visible) return true;
        Sleep(TP_POLL);
    }
    return false;
}
// Il messaggio che manda Windows (versione 4): wParam il punto dello schermo, lParam l'evento e l'id
static void trayClickSend(HWND w, int x, int y, UINT ev) {
    SendMessageW(w, TRAY_CALLBACK, MAKEWPARAM(x, y), MAKELPARAM(ev, TRAY_ID));
}

// --- --prova-popup: i tasti del menu a comparsa -----------------------------------------------------
// Un caso: il menu aperto (POPTEST_*), i tasti mandati alla sua finestra (PostMessage, come finestra-prova.py:
// GetKeyState non cambia), poi o si chiude con la scelta attesa, o resta aperto (chosen -1) e lo chiude la prova.
// caret (solo con chosen -1): prima di chiuderlo si guarda anche il cursore della casella di ricerca
struct PopKey { UINT msg; WPARAM vk; LPARAM lp = 1; }; // lp: quello del messaggio; PK_MOUSE per WM_MOUSEMOVE nel punto dove sta il mouse
constexpr LPARAM PK_MOUSE = -1;
constexpr LPARAM PK_REPEAT = 1 | (1 << 30); // un tasto ripetuto (tenuto premuto)
constexpr LPARAM PK_PAD = 1;                // un tasto del tastierino: senza il bit esteso
constexpr LPARAM PK_EXT = 1 | (1 << 24);    // lo stesso tasto fuori dal tastierino (le frecce vere)
constexpr LPARAM PK_OUT = -2;               // WM_MOUSEMOVE fuori dal menu, lontano dal mouse vero
struct PopCase { const char* name; WPARAM flags; PopKey keys[2]; int nkeys; int chosen; bool caret = false; };
static HWND g_popupProbeMain = nullptr;
// La casella di ricerca del menu a comparsa ha il cursore finché la sua finestra ha la tastiera. UI è del thread
// del menu: si guarda da lì, con una procedura messa davanti alla sua, contando i quad di due frame (il
// secondo come senza tastiera, in meno solo il cursore)
constexpr UINT WM_TEST_CARET = WM_USER + 1;
static WNDPROC g_popupProbeProc = nullptr;
static LRESULT CALLBACK popupCaretProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg != WM_TEST_CARET) return CallWindowProcW(g_popupProbeProc, hwnd, msg, wp, lp);
    auto frame = [] { UI.dirty = true; render(); return (int)G.base; };
    bool has = UI.menu.searching && GetFocus() == hwnd; // la tastiera è davvero sua
    int with = frame();
    UI.keysAway = true;
    int without = frame();
    UI.keysAway = false;
    UI.dirty = true;
    return has && with == without + 1;
}
static bool popupCaretCheck(HWND p) {
    g_popupProbeProc = (WNDPROC)GetWindowLongPtrW(p, GWLP_WNDPROC);
    SetWindowLongPtrW(p, GWLP_WNDPROC, (LONG_PTR)popupCaretProc);
    DWORD_PTR r = 0;
    return SendMessageTimeoutW(p, WM_TEST_CARET, 0, 0, SMTO_ABORTIFHUNG, TP_MENU_MS, &r) && r == 1;
}
static bool popupLiveWait(int ms) { // il menu chiuso e la scelta arrivata alla finestra (onPopup)
    for (int i = 0; i * TP_POLL < ms; i++) { if (!g_popupLive) return true; Sleep(TP_POLL); }
    return false;
}
static DWORD WINAPI popupKeysProbe(void*) {
    static const PopCase kCases[] = {
        { "prova popup: da tastiera, Invio sceglie la prima voce", POPTEST_KEY, { { WM_KEYDOWN, VK_RETURN } }, 1, 1 },
        { "prova popup: dal mouse, Invio senza voce attiva resta aperto", 0, { { WM_KEYDOWN, VK_RETURN } }, 1, -1 },
        { "prova popup: ricerca, Alt e Alt+Maiusc da soli restano aperti", POPTEST_SEARCH, { { WM_SYSKEYDOWN, VK_MENU }, { WM_SYSKEYDOWN, VK_SHIFT } }, 2, -1 },
        { "prova popup: ricerca, il tasto Windows da solo resta aperto", POPTEST_SEARCH, { { WM_KEYDOWN, VK_LWIN } }, 1, -1 },
        { "prova popup: senza ricerca, il tasto Windows con Alt resta aperto", 0, { { WM_SYSKEYDOWN, VK_RWIN } }, 1, -1 },
        { "prova popup: senza ricerca, il tasto Windows da solo resta aperto", 0, { { WM_KEYDOWN, VK_RWIN } }, 1, -1 },
        { "prova popup: ricerca, una lettera resta aperto", POPTEST_SEARCH, { { WM_KEYDOWN, 'V' }, { WM_CHAR, 'v' } }, 2, -1 },
        { "prova popup: ricerca, Alt+lettera chiude", POPTEST_SEARCH, { { WM_SYSKEYDOWN, 'A' } }, 1, 0 },
        { "prova popup: ricerca, F10 chiude", POPTEST_SEARCH, { { WM_SYSKEYDOWN, VK_F10 } }, 1, 0 },
        { "prova popup: ricerca, Alt+F4 chiude", POPTEST_SEARCH, { { WM_SYSKEYDOWN, VK_F4 } }, 1, 0 },
        { "prova popup: ricerca da tastiera, Invio sceglie la prima voce", POPTEST_SEARCH | POPTEST_KEY, { { WM_KEYDOWN, VK_RETURN } }, 1, CMD_PICK },
        { "prova popup: da tastiera, Invio ripetuto non sceglie", POPTEST_KEY, { { WM_KEYDOWN, VK_RETURN, PK_REPEAT } }, 1, -1 },
        { "prova popup: da tastiera, il mouse fermo non toglie la prima voce", POPTEST_KEY, { { WM_MOUSEMOVE, 0, PK_MOUSE }, { WM_KEYDOWN, VK_RETURN } }, 2, 1 },
        { "prova popup: da tastiera, il mouse che si muove fuori toglie la prima voce", POPTEST_KEY, { { WM_MOUSEMOVE, 0, PK_OUT }, { WM_KEYDOWN, VK_RETURN } }, 2, -1 },
        { "prova popup: ricerca, Alt+tastierino (codice Alt) resta aperto", POPTEST_SEARCH, { { WM_SYSKEYDOWN, VK_NUMPAD0 }, { WM_SYSKEYDOWN, VK_LEFT, PK_PAD } }, 2, -1 },
        { "prova popup: ricerca, Alt+freccia (non del tastierino) chiude", POPTEST_SEARCH, { { WM_SYSKEYDOWN, VK_LEFT, PK_EXT } }, 1, 0 },
        { "prova popup: senza ricerca, Alt+Invio chiude", POPTEST_KEY, { { WM_SYSKEYDOWN, VK_RETURN } }, 1, 0 },
        { "prova popup: ricerca, la casella ha il cursore", POPTEST_SEARCH, {}, 0, -1, true },
    };
    // La finestra della prova si attiva dopo il suo primo frame (startShow): se lo fa a menu aperto gli
    // toglie il primo piano, e il menu si chiude. Prima del primo caso deve essere già davanti
    for (int i = 0; i * TP_POLL < TP_MENU_MS && GetForegroundWindow() != g_popupProbeMain; i++) Sleep(TP_POLL);
    Sleep(TP_SETTLE_MS);
    for (const PopCase& c : kCases) {
        InterlockedExchange(&g_popupChosenLast, -1);
        PostMessageW(g_popupProbeMain, WM_APP_POPTEST, c.flags, 0);
        bool ok = popupWait(true, TP_MENU_MS);
        HWND p = ok ? FindWindowW(kPopupClass, nullptr) : nullptr;
        if (p) {
            // Il menu deve essere davanti e aperto prima dei tasti: se si è chiuso da sé (primo piano negato),
            // un caso «chiude» passerebbe senza aver provato niente
            Sleep(TP_SETTLE_MS);
            if (!(g_popupLive && IsWindowVisible(p) && GetForegroundWindow() == p)) {
                hitchLog(c.name, 0, 0);
                hitchLog("prova popup: il menu non è davanti", 0, 0);
                PostMessageW(p, WM_CLOSE, 0, 0);
                if (!popupLiveWait(TP_MENU_MS)) break;
                continue;
            }
            RECT pr;
            GetWindowRect(p, &pr);
            POINT cur = {};
            GetCursorPos(&cur);
            bool mouseCase = false;
            for (int k = 0; k < c.nkeys; k++) mouseCase |= c.keys[k].lp == PK_MOUSE;
            if (mouseCase && PtInRect(&pr, cur)) { // il mouse vero sul menu: col mouse fermo su una voce il caso non prova niente
                hitchLog((std::string(c.name) + ": saltata, il mouse è sul menu").c_str(), 0, 0);
                PostMessageW(p, WM_CLOSE, 0, 0);
                if (!popupLiveWait(TP_MENU_MS)) break;
                continue;
            }
            for (int k = 0; k < c.nkeys; k++) {
                LPARAM lp = c.keys[k].lp;
                if (lp == PK_MOUSE) { POINT m = cur; ScreenToClient(p, &m); lp = MAKELPARAM(m.x, m.y); } // il mouse vero non si muove: il punto è dov'è
                else if (lp == PK_OUT) { POINT m = { cur.x == pr.left - 40 ? pr.left - 60 : pr.left - 40, pr.top - 40 }; ScreenToClient(p, &m); lp = MAKELPARAM(m.x, m.y); }
                PostMessageW(p, c.keys[k].msg, c.keys[k].vk, lp);
            }
            if (c.chosen >= 0) {
                ok = popupLiveWait(TP_MENU_MS) && g_popupChosenLast == c.chosen;
            } else {
                Sleep(TP_SETTLE_MS);
                ok = g_popupLive && IsWindowVisible(p); // ancora aperto
                if (c.caret) ok = popupCaretCheck(p) && ok;
                PostMessageW(p, WM_CLOSE, 0, 0);
                ok = popupLiveWait(TP_MENU_MS) && ok && g_popupChosenLast == 0;
            }
        } else ok = false;
        hitchLog(c.name, ok ? 1u : 0u, 0);
        if (g_popupLive) { // rimasto aperto (un caso «chiude» fallito) o comparso tardi: si chiude, e i casi dopo partono
            HWND q = FindWindowW(kPopupClass, nullptr);
            if (q) PostMessageW(q, WM_CLOSE, 0, 0);
        }
        if (!popupLiveWait(TP_MENU_MS)) break; // un menu che non si chiude: quelli dopo non partirebbero
    }
    PostMessageW(g_popupProbeMain, WM_CLOSE, 0, 0);
    return 0;
}

// --prova-icona: l'icona è nell'area di notifica; un tasto destro e un clic mandati alla finestra
// dell'icona, nel punto dell'icona, aprono il menu a comparsa (si chiude da sé); poi la finestra si
// chiude. Un thread: i clic si mandano da fuori, come fa Windows
static HWND g_trayProbeMain = nullptr;
static bool g_trayProbe = false;
static DWORD WINAPI trayProbeThread(void*) {
    HWND w = trayWaitOwn(TP_FIND_MS); // quella di questo processo (trayStart è tornato con la finestra: qui di solito c'è già)
    if (!w) { hitchLog("prova icona: non compare", 0, 0); PostMessageW(g_trayProbeMain, WM_CLOSE, 0, 0); return 0; }
    RECT r = {};
    bool shown = trayWaitRect(w, r);
    hitchLog("prova icona: nell'area di notifica", shown ? 1u : 0u, trayAddedMs());
    hitchLogCount("prova icona: lato", (unsigned)(r.right - r.left), 0);
    int x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2;
    // I gesti come li manda Windows 11 (provato con la tastiera vera per Invio: core/tray.cpp, trayKeyGesture): il
    // destro WM_CONTEXTMENU e il clic NIN_SELECT nel punto del mouse; Invio NIN_SELECT e il tasto Menu
    // WM_CONTEXTMENU nel punto dell'icona, col mouse altrove (il tasto Menu: dedotto da Invio, non provato con la
    // tastiera vera, prove\solo-zyruel.md). Il mouse vero non si muove: il clic prende il punto dov'è, la
    // tastiera il centro dell'icona
    POINT cur = {};
    GetCursorPos(&cur);
    int tol = GetSystemMetrics(SM_CXSMICON);
    bool away = abs(cur.x - x) > tol || abs(cur.y - y) > tol; // il mouse non è sull'icona: la tastiera si distingue
    static const char* const kNames[] = { "prova icona: tasto destro, menu", "prova icona: clic, menu", "prova icona: tastiera, menu", "prova icona: tasto Menu, menu" };
    static const char* const kEnter[] = { nullptr, nullptr, "prova icona: tastiera, Invio sceglie la prima voce", "prova icona: tasto Menu, Invio sceglie la prima voce" };
    for (int k = 0; k < 4; k++) {
        if (k >= 2 && !away) { if (k == 2) hitchLog("prova icona: tastiera e tasto Menu, saltati (il mouse è sull'icona)", 0, 0); continue; }
        double t = nowMs();
        InterlockedExchange(&g_popupChosenLast, -1);
        if (k == 0) trayClickSend(w, cur.x, cur.y, WM_CONTEXTMENU);
        else if (k == 1) trayClickSend(w, cur.x, cur.y, NIN_SELECT);
        else trayClickSend(w, x, y, k == 2 ? NIN_SELECT : WM_CONTEXTMENU);
        bool ok = popupWait(true, TP_MENU_MS);
        hitchLog(kNames[k], ok ? 1u : 0u, nowMs() - t);
        if (!ok) continue;
        if (k >= 2) { // dalla tastiera la prima voce è evidenziata: Invio la sceglie
            HWND p = FindWindowW(kPopupClass, nullptr);
            if (p) PostMessageW(p, WM_KEYDOWN, VK_RETURN, 1);
            bool closed = popupWait(false, TP_MENU_MS);
            Sleep(TP_SETTLE_MS); // l'app riceve la scelta e libera il suo flag (onPopup)
            hitchLog(kEnter[k], closed && g_popupChosenLast == 1 ? 1u : 0u, 0);
            continue;
        }
        popupCloseLater(); popupWait(false, TP_MENU_MS); Sleep(TP_SETTLE_MS); // il menu si chiude e l'app libera il suo flag (onPopup)
    }
    // Il tasto Menu conta come la tastiera e non come il destro (right è solo il tasto destro del mouse)
    hitchLog("prova icona: richiami", g_trayClicks == (away ? 4 : 2) && g_trayRight == 1 && g_trayKeys == (away ? 2 : 0) ? 1u : 0u, 0);
    PostMessageW(g_trayProbeMain, WM_CLOSE, 0, 0);
    return 0;
}
// --icona e --prova-icona: dopo il primo frame sul renderer definitivo
static void trayWindowStart(bool probe) {
    g_trayMain = UI.hwnd;
    double t = nowMs();
    bool ok = trayStart(); // torna con la finestra (circa 1 ms, misurato qui sotto): la shell la aspetta il thread dell'icona
    if (probe) hitchLog("prova icona: avvio", ok ? 1u : 0u, nowMs() - t);
    if (!ok) { notice(L"L'icona nell'area di notifica non parte", false); return; } // il motivo (thread, mutex, finestra) è nel registro
    if (!probe) return;
    g_trayProbe = true;
    g_trayProbeMain = UI.hwnd;
    HANDLE h = CreateThread(nullptr, 0, trayProbeThread, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// --solo-icona: il processo con la sola icona, e un thread che lo prova da fuori (un secondo avvio che
// esce, il clic che fa partire il menu, la chiusura da un altro processo); le misure sono quelle di
// un processo senza finestre
static unsigned g_trayModsBefore = 0;
constexpr unsigned MODULES_MAX = 1024;
static HMODULE g_trayModList[MODULES_MAX]; // i moduli prima dell'icona
static unsigned moduleList(HMODULE* m) { // m ha MODULES_MAX posti
    DWORD need = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), m, MODULES_MAX * sizeof(HMODULE), &need)) return 0u;
    return std::min((unsigned)(need / sizeof(HMODULE)), MODULES_MAX);
}
static unsigned moduleCount() {
    HMODULE m[MODULES_MAX];
    return moduleList(m);
}
// I moduli arrivati con l'icona (quelli che prima non c'erano), uno per riga: la shell li carica con Shell_NotifyIcon
static void moduleNewLog() {
    HMODULE now[MODULES_MAX];
    unsigned n = moduleList(now);
    for (unsigned i = 0; i < n; i++) {
        bool old = false;
        for (unsigned j = 0; j < g_trayModsBefore && !old; j++) old = g_trayModList[j] == now[i];
        if (old) continue;
        wchar_t path[MAX_PATH];
        char line[96] = "prova icona (processo): modulo nuovo ";
        if (GetModuleFileNameW(now[i], path, MAX_PATH)) {
            const wchar_t* name = wcsrchr(path, L'\\');
            size_t len = strlen(line);
            WideCharToMultiByte(CP_ACP, 0, name ? name + 1 : path, -1, line + len, (int)(sizeof(line) - len), nullptr, nullptr);
        }
        line[sizeof(line) - 1] = 0;
        hitchLog(line, 0, 0);
    }
}
static DWORD g_traySoloMainThread = 0;   // il thread principale, che fa girare trayRun
static bool g_traySoloFail = false;      // la prova ha rinunciato: il processo finisce con 1
static DWORD WINAPI traySoloThread(void*) {
    HWND w = trayWaitOwn(TP_FIND_MS);
    if (!w) { // trayRun non ha una finestra: nessuno chiuderebbe il processo, che esce dal suo thread principale (WM_QUIT: trayRun torna)
        hitchLog("prova icona (processo): non compare", 0, 0);
        logFlush();
        g_traySoloFail = true;
        PostThreadMessageW(g_traySoloMainThread, WM_QUIT, 0, 0);
        return 0;
    }
    for (int i = 0; i * TP_ADDED_POLL < TP_ADDED_MS && !g_trayAddedAt; i++) Sleep(TP_ADDED_POLL);
    hitchLog("prova icona (processo): pronta", g_trayAddedAt > 0 ? 1u : 0u, trayAddedMs()); // dalla creazione del processo
    hitchLogCount("prova icona (processo): moduli prima", g_trayModsBefore, 0);
    hitchLogCount("prova icona (processo): moduli dopo", moduleCount(), 0);
    moduleNewLog();
    PROCESS_MEMORY_COUNTERS_EX pmc = {};
    pmc.cb = sizeof(pmc);
    if (K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc)))
        hitchLogCount("prova icona (processo): memoria privata (KB)", (unsigned)(pmc.PrivateUsage / 1024), 0);
    RECT r = {};
    hitchLog("prova icona (processo): nell'area di notifica", trayIconRect(w, r) ? 1u : 0u, 0);
    HANDLE h = nullptr;
    double t = nowMs();
    if (selfSpawn(L"--solo-icona --secondo", &h)) { // ce n'è una sola: il secondo avvio esce subito, senza errori
        DWORD wait = WaitForSingleObject(h, TP_SECOND_MS), code = 99;
        GetExitCodeProcess(h, &code);
        hitchLog("prova icona (processo): secondo avvio, uscito", wait == WAIT_OBJECT_0 && code == 0 ? 1u : 0u, nowMs() - t);
        CloseHandle(h);
    } else hitchLog("prova icona (processo): secondo avvio, non parte", 0, 0);
    t = nowMs();
    POINT cur = {};
    GetCursorPos(&cur); // il destro vero parte dal cursore: dal centro dell'icona, con il mouse lontano, sarebbe un tasto Menu (trayKeyGesture)
    trayClickSend(w, cur.x, cur.y, WM_CONTEXTMENU);
    bool ok = popupWait(true, TP_MENU_MS); // il menu è di un altro processo
    hitchLog("prova icona (processo): tasto destro, menu", ok ? 1u : 0u, nowMs() - t);
    if (ok) popupWait(false, TP_MENU_MS); // si chiude da sé (--solo-popup)
    if (selfSpawn(L"--chiudi-icona", &h)) { // trayQuit da un altro processo: questo finisce, e quello scrive l'esito
        WaitForSingleObject(h, TP_QUIT_MS);
        CloseHandle(h);
    } else hitchLog("prova icona (processo): --chiudi-icona non parte", 0, 0);
    return 0;
}

// Il mutex dell'icona (D-030), in un processo senza finestre né UI: l'icona di un altro processo che sta
// nascendo (ha il mutex e non ancora la finestra) tiene fuori trayStart; un'icona di trayStart tiene il mutex
// finché c'è, e lo lascia con trayStop (il mutex c'è ancora: trayMutexLive del motore, la stessa domanda di trayQuit)
static int trayMutexProve() {
    bool clean = !trayFind() && !trayMutexLive(); // senza, la prova non prova niente
    hitchLog("prova icona (mutex): partenza pulita", clean ? 1u : 0u, 0);
    HANDLE other = CreateMutexW(nullptr, FALSE, kTrayMutex); // il trayRun di un altro processo, che sta nascendo
    double t = nowMs();
    bool ok = trayStart();
    hitchLog("prova icona (mutex): trayStart con un'icona che sta nascendo, true", ok ? 1u : 0u, nowMs() - t);
    hitchLog("prova icona (mutex): nessuna seconda finestra", trayFindOwn() ? 0u : 1u, 0);
    if (other) CloseHandle(other);
    hitchLog("prova icona (mutex): mutex libero dopo", trayMutexLive() ? 0u : 1u, 0); // il thread di trayStart non ha preso né lasciato il mutex dell'altro
    t = nowMs();
    ok = trayStart(); // ora tocca a noi
    hitchLog("prova icona (mutex): trayStart, true", ok ? 1u : 0u, nowMs() - t);
    HWND w = trayWaitOwn(TP_FIND_MS);
    hitchLog("prova icona (mutex): finestra di questo processo", w ? 1u : 0u, 0);
    hitchLog("prova icona (mutex): mutex preso dall'icona", trayMutexLive() ? 1u : 0u, 0);
    hitchLog("prova icona (mutex): secondo trayStart, true", trayStart() ? 1u : 0u, 0); // già accesa: non fa niente
    bool stopped = trayStop();
    hitchLog("prova icona (mutex): trayStop", stopped ? 1u : 0u, 0);
    hitchLog("prova icona (mutex): mutex lasciato da trayStop", trayMutexLive() ? 0u : 1u, 0);
    logFlush();
    return 0;
}

// Fine del gesto in corso (bordo della colonna, barra di scorrimento o selezione nella casella del
// filtro): keep tiene il risultato, altrimenti (Esc) torna com'era, tranne la selezione, che resta.
// Durante il gesto WM_MOUSELEAVE non spegne niente: finito fuori
// dalla finestra, hover e bordo acceso si spengono qui
static bool gestureEnd(bool keep) {
    MiniEdges e;
    bool was = tableDragEnd(M, e, keep);
    if (was) layout();
    was = tableScrollBarEnd(M, M, keep) || was;
    was = tableFilterDragEnd(M) || was; // la selezione nella casella resta, anche con Esc
    // Solo nell'area client: sulla barra del titolo, sui pulsanti e sui bordi (anche quelli invisibili
    // fuori dalla cornice) arriva WM_NCMOUSEMOVE, nessun WM_MOUSEMOVE spegnerebbe il bordo
    POINT c;
    bool inside = GetCursorPos(&c) && WindowFromPoint(c) == UI.hwnd &&
                  SendMessageW(UI.hwnd, WM_NCHITTEST, 0, MAKELPARAM(c.x, c.y)) == HTCLIENT;
    if (was && !inside) {
        M.mx = M.my = -1;
        M.hover = M.colHover = -1;
        UI.dirty = true;
    }
    return was;
}

// --- i richiami del motore ------------------------------------------------------------------------
static void drawTable(double dt) {
    float rh = UI.rowH, textOff = floorf((rh - F.lineH) * 0.5f);
    float itemsR = tableItemsRight(M);
    float bpX = M.listX + px(ui::GAP_S), bpW = itemsR - M.listX - px(ui::GAP_S) * 2;
    hoverFadeUpdate(M.rowFade, M.hover, dt);
    float ox, oy;
    tableScrollOffset(M, M, ox, oy);
    int first, last;
    tableItemsInSpan(M, M, M.scrollY, M.scrollY + M.listH, first, last);
    wchar_t buf[16];
    for (int i = first; i < last; i++) {
        uint32_t r = M.view[i];
        float y = M.listTop + tableItemAlong(M, M, i) - oy;
        tableItemBgDraw(M, M, i, bpX, y, bpW, rh);
        int n = MiniRows::name(r, buf);
        float nEnd = M.nameEnd; // la conferma sul posto sta a destra del nome, che si accorcia per lasciarle posto
        if (confirmIs((int)r)) nEnd = confirmDraw(M.nameEnd, y + textOff, kAskText);
        drawText(M.nameX, y + textOff, buf, n, C_TEXT, nEnd);
        uint32_t dim = tableIsSel(M, r) ? C_DIM_SEL : C_DIM;
        for (int c = 1; c < COL_COUNT; c++) {
            if (M.colWd[c] <= 0) continue; // tolta dal menu o nascosta per lo spazio
            float x0 = tableColStart(kCols, M, c, UI.padX), x1 = tableColEnd(kCols, M, c, UI.padX);
            if (c == COL_KIND) { drawText(x0, y + textOff, MiniRows::kind(r), dim, x1); continue; }
            n = c == COL_NUM ? _snwprintf(buf, 15, L"%d", MiniRows::num(r)) : _snwprintf(buf, 15, L"%d KB", MiniRows::size(r));
            drawTextRight(x0, x1, y + textOff, buf, n, dim);
        }
    }
    tableScrollBarDraw(M, M);
    if (M.loaded && M.view.empty()) drawText(M.iconX, M.listTop + floorf(rh * 0.5f), L"Nessun risultato per il filtro", C_DIM);
    // L'intestazione, dopo le righe: le copre quando scorrono
    rect(M.listX, M.headY, M.listR - M.listX, UI.rowH, C_HEADER);
    rect(M.listX, M.headY + UI.rowH - 1, M.listR - M.listX, 1, C_LINE);
    tableHeadDraw(kCols, M, M, M, headBox(), UI.padX, true, -1, dt);
}

// --- --prova-immagine[=N] (prompt 123): la texture dell'anteprima (G.prevTex) con righe sottili -----
// Un'immagine di IMG_T x IMG_T texel: a sinistra righe orizzontali di 1 texel ogni 6, a destra righe
// diagonali di 1 texel ogni 12, tutta cornice di 1 texel. Disegnata in tre modi: ridotta a 0,6 (i tratti
// sottili che per punti si spezzano), a 1:1 (le coordinate sui centri dei pixel: lineare e per punti
// danno gli stessi pixel) e, con N > 0, N volte su tutta la finestra (il costo di un frame con
// un'immagine grande, col lavoro GPU misurato: F12 acceso)
static int g_imgProbe = -1;       // -1 spenta, altrimenti N
static GDev* g_imgDev = nullptr;  // il device per cui G.prevTex è fatta: con l'avvio ibrido cambia
static const int IMG_T = 2048;
static void imgProbeTexture() {
    if (G.prevTex && g_imgDev == G.d) return;
    safeRelease(G.prevSrv);
    safeRelease(G.prevTex);
    std::vector<uint32_t> img((size_t)IMG_T * IMG_T);
    for (int y = 0; y < IMG_T; y++)
        for (int x = 0; x < IMG_T; x++) {
            uint32_t c = 0xffffffffu; // bianco, BGRA opaco
            bool left = x < IMG_T / 2;
            if (left ? (y % 6 == 0) : ((x + y) % 12 == 0)) c = 0xff000000u;
            if (x == 0 || y == 0 || x == IMG_T - 1 || y == IMG_T - 1) c = 0xffcc0000u;
            img[(size_t)y * IMG_T + x] = c;
        }
    D3D11_TEXTURE2D_DESC td = {};
    td.Width = td.Height = IMG_T;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd = { img.data(), (UINT)IMG_T * 4, 0 };
    if (SUCCEEDED(G.dev->CreateTexture2D(&td, &sd, &G.prevTex))) G.dev->CreateShaderResourceView(G.prevTex, nullptr, &G.prevSrv);
    if (!G.prevSrv) return; // senza texture si riprova al frame dopo
    g_imgDev = G.d;
    G.ctx->PSSetShaderResources(2, 1, &G.prevSrv); // il frame in corso l'ha già legata (loop.cpp): si rilega
}
static void imgProbeDraw(float W, float H) {
    if (g_imgProbe < 0) return;
    imgProbeTexture();
    if (!G.prevSrv) return;
    const float TS = (float)IMG_T;
    // Un riquadro dell'immagine: tx, ty, tw, th in texel; u + 2 è la texture dell'anteprima
    auto img = [&](float x, float y, float w, float h, float tx, float ty, float tw, float th) {
        quad(x, y, x + w, y + h, 2.0f + tx / TS, ty / TS, 2.0f + (tx + tw) / TS, (ty + th) / TS, C_ICON);
    };
    for (int k = 0; k < g_imgProbe; k++) img(0, UI.tabH, W, H - UI.tabH, 0, 0, TS, TS);
    // A sinistra in alto, in posizioni intere: 480 texel ridotti a 288 pixel (0,6), poi 64 texel a 1:1
    // dal punto (992, 0) (a cavallo tra le righe orizzontali e le diagonali), poi 200 texel a 0,6 dall'angolo (la cornice)
    img(40, UI.tabH + 40, 288, 288, 0, 0, 480, 480);
    img(40 + 288 + 20, UI.tabH + 40, 64, 64, 992, 0, 64, 64);
    img(40 + 288 + 20, UI.tabH + 40 + 64 + 20, 120, 120, 0, 0, 200, 200);
}

// --- --prova-testi: la barra laterale salvata e la voce più vicina a un posto (prompt 214) -------
// savedVisible: in barra_laterale si scrive lui al posto di visible (in [z]f la finestra del confronto,
// che tiene la barra chiusa senza cambiare il file)
static void savedVisibleProbe() {
    auto ok = [](const char* what, bool v) { hitchLog(what, v ? 1u : 0u, 0); };
    const bool vis = UI.sidebar.visible;
    const float w = UI.sidebar.width;
    UI.sidebar.width = 250;
    UI.sidebar.visible = false;
    UI.sidebar.savedVisible = 1;
    ok("prova testi: barra laterale, chiusa e salvata mostrata",
       sidebarSettingsText() == "barra_laterale=1\r\nbarra_laterale_larghezza=250\r\n" &&
       settingsText().find(sidebarSettingsText()) != std::string::npos && !UI.sidebar.visible);
    UI.sidebar.visible = true;
    UI.sidebar.savedVisible = 0;
    ok("prova testi: barra laterale, aperta e salvata nascosta",
       sidebarSettingsText() == "barra_laterale=0\r\nbarra_laterale_larghezza=250\r\n");
    ok("prova testi: barra laterale, la lettura non tocca il salvato",
       sidebarSettingsKey(L"barra_laterale", L"1") && UI.sidebar.visible && UI.sidebar.savedVisible == 0);
    UI.sidebar.savedVisible = -1;
    UI.sidebar.visible = false;
    ok("prova testi: barra laterale, senza salvato si scrive com'è", sidebarSettingsText().rfind("barra_laterale=0\r\n", 0) == 0);
    UI.sidebar.visible = vis;
    UI.sidebar.width = w;
}

// tableSlotNearest: la voce più vicina a un posto, anche vuoto, di una lista con la mappa dei posti
static void slotNearestProbe() {
    auto ok = [](const char* what, bool v) { hitchLog(what, v ? 1u : 0u, 0); };
    const TableLines ln;
    auto group = [](int first, int n, uint32_t slot0, uint32_t slots) {
        Group g;
        g.first = first; g.n = n; g.slot0 = slot0; g.slots = slots;
        return g;
    };
    // Voci ai posti slot (vuoto: nessuna mappa, n voci), slots posti in tutto
    auto state = [](std::initializer_list<uint32_t> slot, uint32_t slots, int n = 0) {
        TableState st;
        st.slot = slot;
        st.slots = slots;
        st.view.resize(st.slot.empty() ? (size_t)n : st.slot.size());
        return st;
    };
    auto near_ = [&](const TableState& st, int s) { return tableSlotNearest(st, ln, s); };
    const TableState plain = state({}, 0, 3), m = state({ 1, 2, 5, 8, 9 }, 11);
    ok("prova testi: posto più vicino, senza mappa è l'indice", near_(plain, 1) == 1 && near_(plain, 99) == 2 && near_(plain, -1) == 0);
    ok("prova testi: posto più vicino, posto pieno", near_(m, 2) == 1 && near_(m, 8) == 3);
    ok("prova testi: posto più vicino, posto vuoto", near_(m, 4) == 2 && near_(m, 3) == 1);
    ok("prova testi: posto più vicino, prima della prima", near_(m, 0) == 0 && near_(m, -3) == 0);
    ok("prova testi: posto più vicino, dopo l'ultima", near_(m, 10) == 4 && near_(m, 50) == 4);
    ok("prova testi: posto più vicino, pari distanza: la successiva", near_(state({ 1, 5 }, 8), 3) == 1);
    TableState g = state({ 1, 2, 6, 9 }, 12);
    g.groups = { group(0, 2, 0, 5), group(2, 2, 5, 7) };
    ok("prova testi: posto più vicino, a cavallo di un gruppo: la precedente", near_(g, 4) == 1);
    g.groups = { group(0, 2, 0, 4), group(2, 0, 4, 0), group(2, 2, 4, 8) }; // in mezzo un gruppo chiuso, senza posti
    ok("prova testi: posto più vicino, a cavallo di un gruppo: la successiva", near_(g, 4) == 2);
    g.groups = { group(0, 4, 0, 12) };
    ok("prova testi: posto più vicino, tutte e due nel gruppo: la successiva", near_(g, 4) == 2);
    ok("prova testi: posto più vicino, lista vuota", near_(TableState{}, 0) == -1);
}

// --- --prova-colonne: le colonne che non ci stanno nemmeno al minimo (prompt 175) -----------------
// Gira dentro un frame, per contare i quad dell'intestazione; lavora su copie, salvo il menu, che richiude
static int g_colProbe = 0; // 0 niente, 1 da fare nel prossimo frame, 2 fatta

static void columnsProbe() {
    auto ok = [](const char* what, bool v) { hitchLog(what, v ? 1u : 0u, 0); };
    TableCols on = kCols, off = kCols;
    on.hideUnfit = true;
    off.hideUnfit = false;
    const float mn = px(ui::COL_MIN), right = 1000;
    float wanted = 0;
    for (int c = 1; c < COL_COUNT; c++) wanted += px(kColDefs[c].w);
    // Come un layout dell'app: dalle larghezze volute, con i filtri delle colonne se ci sono
    auto place = [&](const TableCols& t, float room, const TableFilter* f = nullptr) {
        TableLayout l;
        for (int c = 1; c < COL_COUNT; c++) l.colWd[c] = px(kColDefs[c].w);
        tableColsPlace(t, l, right, room, f);
        return l;
    };
    const int n = COL_COUNT - 1;
    const float big = wanted + 50;

    bool offOk = true, order = true;
    int before = 0;
    for (float room = big; room >= -20; room -= 1) {
        TableLayout a = place(off, room), b = place(on, room);
        for (int c = 1; c < COL_COUNT; c++) offOk = offOk && a.colWd[c] >= mn;
        int gone = 0;
        while (gone < n && b.colWd[kColYield[gone]] <= 0) gone++; // nascoste: le prime di yield
        float sum = 0;
        for (int k = gone; k < n; k++) {
            float w = b.colWd[kColYield[k]];
            order = order && w >= mn; // le altre si vedono, almeno al minimo
            sum += w;
        }
        order = order && gone >= before && sum <= std::max(0.0f, room) && (room >= mn || gone == n);
        before = gone;
    }
    ok("prova colonne: spento, nessuna si nasconde a nessuno spazio", offOk);
    ok("prova colonne: spariscono nell'ordine di yield e tornano nell'inverso", order);

    TableLayout wide = place(on, wanted), min = place(on, mn * n), less = place(on, mn * n - 1);
    bool same = true, atMin = true, sameAsOff = true;
    for (int c = 1; c < COL_COUNT; c++) {
        same = same && wide.colWd[c] == px(kColDefs[c].w);
        atMin = atMin && min.colWd[c] == mn;
    }
    for (float room = mn * n; room <= big; room += 1) {
        TableLayout a = place(off, room), b = place(on, room);
        for (int c = 1; c < COL_COUNT; c++) sameAsOff = sameAsOff && a.colWd[c] == b.colWd[c] && a.colX[c] == b.colX[c];
    }
    ok("prova colonne: spazio largo, le larghezze volute", same);
    ok("prova colonne: tutte scendono a COL_MIN prima di sparire", atMin);
    ok("prova colonne: con spazio per tutte, come spento", sameAsOff);

    const int h = kColYield[0]; // la prima a nascondersi
    float shown = 0;
    int count = 0;
    for (int c = 1; c < COL_COUNT; c++) if (less.colWd[c] > 0) { shown += less.colWd[c]; count++; }
    ok("prova colonne: un pixel meno e sparisce la prima di yield", less.colWd[h] == 0 && count == n - 1);
    // Lo spazio che lei lascia va alle altre: di nuovo più larghe del minimo
    ok("prova colonne: lo spazio liberato torna alle altre", count == n - 1 && shown == mn * n - 1 && shown > mn * (n - 1));

    // Ciò che legge la disposizione la tratta come larga 0. In two è nascosta anche la seconda di yield,
    // la più a destra: il suo bordo non coincide con quello di una colonna che si vede
    TableLayout two = place(on, mn * 2 - 1);
    const int h2 = kColYield[1];
    const float x0 = right - big - 100, x1 = right + 20, pad = UI.padX;
    bool noBorder = two.colWd[h2] == 0, noAt = noBorder;
    for (float x = x0; x <= x1; x += 1) {
        noBorder = noBorder && tableColBorderAt(on, less, (int)x, pad) != h && tableColBorderAt(on, two, (int)x, pad) != h2;
        noAt = noAt && tableColAt(on, less, (int)x, pad) != h && tableColAt(on, two, (int)x, pad) != h2;
    }
    ok("prova colonne: nessun bordo da trascinare sulla nascosta", noBorder);
    ok("prova colonne: l'intestazione non la trova sotto il mouse", noAt);
    ok("prova colonne: la freccia dell'ordine passa a Nome", tableColArrow(on, less, h) == 0 && tableColArrow(on, less, COL_NUM) == COL_NUM);
    ok("prova colonne: l'ultima a destra è una che si vede", tableColLast(on, two) == COL_NUM);
    ok("prova colonne: non toglie spazio al bordo trascinato", tableColMax(on, less, COL_NUM, big) == big - less.colWd[COL_SIZE]);
    TableLayout none = place(on, 0);
    bool empty = tableColLast(on, none) == -1;
    for (float x = x0; x <= x1; x += 1)
        empty = empty && tableColBorderAt(on, none, (int)x, pad) == -1 && tableColAt(on, none, (int)x, pad) == 0;
    ok("prova colonne: senza spazio resta solo Nome", empty);

    // L'imbuto, con le colonne che filtrano: sulla nascosta non c'è, neanche filtrata e col mouse lì
    TableColDef defs[COL_COUNT];
    for (int c = 0; c < COL_COUNT; c++) { defs[c] = kColDefs[c]; defs[c].filterBy = L"Filtra"; }
    TableCols flt = on;
    flt.defs = defs;
    TableState st;
    tableFilterFlip(st.colFilter, h, TableValue{ 1, L"" });
    TableWin w;
    tableWinInit(flt, w);
    w.colFltHead = h;
    TableHead hd{ x0, x1, 0, UI.rowH, floorf((UI.rowH - F.lineH) * 0.5f), x0, right - wanted - pad };
    bool noGlyph = !tableGlyphShown(flt, less, w, st, h, h);
    for (float x = x0; x <= x1; x += 1) {
        int y = (int)(UI.rowH * 0.5f);
        noGlyph = noGlyph && tableFilterHeadAt(flt, less, w, hd, (int)x, y, pad) != h &&
                  tableGlyphAt(flt, less, w, st, hd, (int)x, y, pad, h) != h;
    }
    ok("prova colonne: nessun imbuto sulla nascosta", noGlyph);

    // La linea del bordo, contata nei quad dell'intestazione: col mouse su un bordo uno in più che senza;
    // col mouse (o il trascinamento) rimasto su una colonna che ora è nascosta, nessuno in più
    auto quads = [&](int hover, int drag) {
        TableWin v;
        tableWinInit(on, v);
        v.colHover = hover;
        v.colDrag = drag;
        TableState s;
        uint32_t q = G.base + G.nq;
        tableHeadDraw(on, less, v, s, hd, pad, true, -1, 0);
        return (int)(G.base + G.nq - q);
    };
    int plain = quads(-1, -1);
    ok("prova colonne: il mouse su un bordo ne disegna la linea", quads(COL_NUM, -1) == plain + 1);
    ok("prova colonne: nessuna linea sulla colonna nascosta", quads(h, -1) == plain && quads(-1, h) == plain);

    // Una colonna con un filtro cede per ultima: con spazio per una sola resta lei, anche se è la prima di
    // yield; si nasconde solo quando le senza filtro sono finite
    TableFilter f1;
    tableFilterFlip(f1, h, TableValue{ 1, L"" });
    // Quanto costa la disposizione (l'app la rifà a ogni layout), con una colonna filtrata e spazio per una
    // sola, con la regola e senza
    constexpr int TIMES = 100000;
    volatile float sink = 0; // il compilatore non toglie il ciclo
    for (const TableCols* t : { &off, &on }) {
        double t0 = nowMs();
        for (int i = 0; i < TIMES; i++) sink = sink + place(*t, mn, &f1).colWd[h];
        hitchLogCount(t == &on ? "tempo colonne: disposizioni, con hideUnfit" : "tempo colonne: disposizioni, senza",
                      TIMES, nowMs() - t0);
    }
    TableLayout k1 = place(on, mn * n - 1, &f1), k2 = place(on, mn, &f1), k3 = place(on, mn - 1, &f1);
    ok("prova colonne: la filtrata resta, sparisce la seconda di yield", k1.colWd[h] > 0 && k1.colWd[h2] == 0);
    ok("prova colonne: con spazio per una sola resta la filtrata", k2.colWd[h] == mn && k2.colWd[h2] == 0 && k2.colWd[COL_NUM] == 0);
    ok("prova colonne: senza spazio sparisce anche la filtrata", k3.colWd[h] == 0);
    // Due filtrate, le prime due di yield: con spazio per una resta la seconda, non la senza filtro che
    // cederebbe dopo di loro
    TableFilter f2 = f1;
    tableFilterFlip(f2, h2, TableValue{ 1, L"" });
    TableLayout k4 = place(on, mn, &f2);
    ok("prova colonne: tra due filtrate cede prima la prima di yield", k4.colWd[h2] == mn && k4.colWd[h] == 0 && k4.colWd[COL_NUM] == 0);
    TableFilter f0;
    TableLayout k5 = place(on, mn * n - 1, &f0);
    ok("prova colonne: senza filtri, come prima", k5.colWd[h] == 0 && k5.colWd[h2] > 0);

    // Il minimo dato dall'app (TableLayout::colMin): Numero ne chiede uno suo, le altre restano a COL_MIN. A
    // ogni spazio Numero si vede almeno al suo o non si vede, e chi si nasconde è ancora il primo di yield
    const float own = mn + 20; // sotto la larghezza voluta di Numero (NUM_W)
    auto placeOwn = [&](float room, const TableFilter* f = nullptr) {
        TableLayout l;
        for (int c = 1; c < COL_COUNT; c++) l.colWd[c] = px(kColDefs[c].w);
        l.colMin[COL_NUM] = own;
        tableColsPlace(on, l, right, room, f);
        return l;
    };
    const float sumOwn = mn * (n - 1) + own;
    bool ownOk = own < px(NUM_W), ownFits = true;
    for (float room = big; room >= -20; room -= 1) {
        TableLayout l = placeOwn(room);
        float sum = 0;
        int gone = 0;
        while (gone < n && l.colWd[kColYield[gone]] <= 0) gone++;
        for (int c = 1; c < COL_COUNT; c++) sum += l.colWd[c];
        for (int k = gone; k < n; k++) ownOk = ownOk && l.colWd[kColYield[k]] >= (kColYield[k] == COL_NUM ? own : mn);
        ownFits = ownFits && sum <= std::max(0.0f, room) && (room >= own || gone == n) && (room < sumOwn || gone == 0);
    }
    ok("prova colonne: minimo dell'app, almeno quello o nascosta", ownOk);
    ok("prova colonne: minimo dell'app, le altre cedono e spariscono come prima", ownFits);
    TableLayout m1 = placeOwn(sumOwn), m2 = placeOwn(sumOwn - 1);
    ok("prova colonne: minimo dell'app, tutte al minimo prima di sparire", m1.colWd[COL_NUM] == own && m1.colWd[h] == mn && m1.colWd[h2] == mn);
    ok("prova colonne: minimo dell'app, un pixel meno e sparisce la prima di yield", m2.colWd[h] == 0 && m2.colWd[h2] > 0 && m2.colWd[COL_NUM] >= own);
    ok("prova colonne: minimo dell'app, la filtrata resta e Numero sparisce",
       placeOwn(own, &f1).colWd[h] > 0 && placeOwn(own, &f1).colWd[COL_NUM] == 0);
    // Chi cede si ferma al suo minimo e la successiva cede il resto: sulla prima di yield, che altrimenti
    // scenderebbe a COL_MIN. E senza hideUnfit Numero non scende sotto il suo nemmeno senza spazio
    TableLayout y, u, s1;
    for (int c = 1; c < COL_COUNT; c++) y.colWd[c] = u.colWd[c] = s1.colWd[c] = px(kColDefs[c].w);
    y.colMin[h] = own;
    tableColsPlace(on, y, right, wanted - (px(kColDefs[h].w) - own) - 8);
    u.colMin[COL_NUM] = own;
    tableColsPlace(off, u, right, 0);
    ok("prova colonne: minimo dell'app, chi cede si ferma lì e cede la successiva",
       y.colWd[h] == own && y.colWd[h2] == px(kColDefs[h2].w) - 8 && u.colWd[COL_NUM] == own && u.colWd[h] == mn);
    // Un minimo più grande della larghezza voluta (la colonna stretta a mano) non la allarga né la nasconde prima
    s1.colWd[COL_NUM] = mn + 2;
    s1.colMin[COL_NUM] = own;
    TableLayout s2 = s1;
    tableColsPlace(on, s1, right, mn * (n - 1) + mn + 2);
    tableColsPlace(on, s2, right, mn + 2);
    ok("prova colonne: minimo dell'app, stretta a mano vale la scelta", s1.colWd[COL_NUM] == mn + 2 && s1.colWd[h] == mn && s2.colWd[COL_NUM] == mn + 2);

    // Il menu delle colonne dice «non ci sta» a destra di ciò che non si vede per lo spazio
    TableWin mw;
    tableWinInit(on, mw);
    auto notes = [&](const TableLayout& l, uint32_t colOn) {
        mw.colOn = colOn;
        tableMenuCols(on, mw, 0, CMD_COL, 0, 0, 0, 0, nowMs(), 0, &l);
        std::wstring s; // una lettera per voce nell'ordine dello schermo: 'x' «non ci sta», '-' niente, '?' altro
        for (const MenuItem& it : UI.menu.items) s += !wcscmp(it.keys, L"non ci sta") ? L'x' : !it.keys[0] ? L'-' : L'?';
        menuClose();
        return s;
    };
    auto onlyOn = [&](uint32_t mask, float room) { // la disposizione con solo quelle colonne volute
        TableLayout l;
        for (int c = 1; c < COL_COUNT; c++) l.colWd[c] = mask >> c & 1 ? px(kColDefs[c].w) : 0;
        tableColsPlace(on, l, right, room);
        return l;
    };
    const uint32_t all = 1u << COL_KIND | 1u << COL_NUM | 1u << COL_SIZE;
    // Ordine dello schermo: Tipo, Numero, Dimensione. Spazio per una: Tipo e Dimensione spuntate e nascoste
    ok("prova colonne: menu, spuntate che non ci stanno", notes(onlyOn(all, mn), all) == L"x-x");
    ok("prova colonne: menu, spazio per tutte, nessuna nota", notes(onlyOn(all, big), all) == L"---");
    // Spazio per una, spuntata Tipo: aggiungere Numero o Dimensione la farebbe cedere (compaiono loro)
    ok("prova colonne: menu, una che cederebbe il posto a quella nuova", notes(onlyOn(1u << COL_KIND, mn), 1u << COL_KIND) == L"---");
    // Spuntata Numero (l'ultima di yield): Tipo e Dimensione non ci starebbero
    ok("prova colonne: menu, una non spuntata che non ci starebbe", notes(onlyOn(1u << COL_NUM, mn), 1u << COL_NUM) == L"x-x");
    // Il menu conta con il minimo dell'app: con il posto di Numero la nota è sulle altre due, con un pixel meno su
    // tutte (a COL_MIN Numero ci starebbe ancora)
    ok("prova colonne: menu, conta con il minimo dell'app",
       notes(placeOwn(own), all) == L"x-x" && notes(placeOwn(own - 1), all) == L"xxx");
    // Il conto del menu tiene i filtri della disposizione: la filtrata (Tipo) resta senza nota, le altre no
    mw.colOn = all;
    TableLayout lf = place(on, mn, &f1);
    ok("prova colonne: menu, la filtrata non ha la nota", notes(lf, all) == L"-xx");
    TableCols offc = off;
    mw.colOn = all;
    TableLayout l0 = onlyOn(all, mn);
    tableMenuCols(offc, mw, 0, CMD_COL, 0, 0, 0, 0, nowMs(), 0, &l0);
    bool bare = true;
    for (const MenuItem& it : UI.menu.items) bare = bare && !it.keys[0];
    menuClose();
    ok("prova colonne: menu, senza hideUnfit nessuna nota", bare);
    ok("prova colonne: finita", true);
}

// --- --prova-icone-menu: le icone dei file del menu a comparsa (core/popup.cpp, prompt 221) -------
// popupItemIcon dentro un frame di questa finestra: il menu vero vuole il primo piano, e l'icona non dipende
// dalla sua finestra. Un caso è riuscito se il frame disegna un quad per lui; il primo (il programma stesso)
// solo se l'icona è la sua, non quella del tipo. Gli ultimi due hanno un'icona propria per file e non ci sono:
// la shell non la dà, e il menu ripiega su quella del tipo
struct IconCase { const char* name; std::wstring path; };
static std::vector<IconCase> g_iconCases;
static unsigned g_iconDrawn = 0; // un bit per caso: disegnata nell'ultimo frame
static void menuIconCases() {
    wchar_t self[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, self, MAX_PATH);
    const std::wstring gone = L"C:\\z-motore-minimo-non-esiste\\cancellato";
    g_iconCases = {
        { "prova icone menu: un programma che c'è ha la sua", std::wstring(self, n < MAX_PATH ? n : 0) },
        { "prova icone menu: un testo che non c'è ha quella del tipo", gone + L".txt" },
        { "prova icone menu: un programma che non c'è più ha quella del tipo", gone + L".exe" },
        { "prova icone menu: un collegamento che non c'è più ha quella del tipo", gone + L".lnk" },
    };
}
static void menuIconsProbeDraw() {
    g_iconDrawn = 0;
    for (size_t i = 0; i < g_iconCases.size(); i++) {
        auto q = G.base + G.nq;
        popupItemIcon(MI_FILE, &g_iconCases[i].path, false, 0, 0, (float)UI.rowH, 1);
        auto own = I.cache.find(g_iconCases[i].path);
        bool ownReady = own != I.cache.end() && own->second.state == 2;
        if (G.base + G.nq > q && (i != 0 || ownReady)) g_iconDrawn |= 1u << i;
    }
}

// --prova-filtro: il frame dopo fa filterDrawProbe (i quad si contano solo dentro un frame)
static bool g_fltDrawProbe = false;
static void filterDrawProbe();

static void appDrawWindow(double dt, double) {
    float W = (float)G.w, H = (float)G.h;
    if (g_colProbe == 1) { columnsProbe(); g_colProbe = 2; }
    if (!g_iconCases.empty()) menuIconsProbeDraw(); // --prova-icone-menu (il resto del frame ci disegna sopra)
    drawTable(dt);
    drawSide(dt); // prima della barra del titolo, che copre le voci scorse in su
    sidebarFootDraw(dt, updBadge()); // dopo le voci: la barra in fondo con ⚙ le copre, o la banda
    rect(0, 0, W, UI.tabH, C_TABBAR);
    drawText(UI.padX, floorf((UI.tabH - F.lineH) * 0.5f), ZF_NAME, C_DIM);
    chromeFrame(dt);
    drawChromeSys();

    // Il pannello, nella metà destra, con una voce e un'icona della shell (quella dei .txt, chiesta su un thread)
    PanelEnter e = panelEnter(M.panelAt, ui::DUR_MENU);
    float half = W - M.listR;
    M.pw = half - px(ui::GAP_XL) * 2;
    float head = (float)I.bigSize + px(ui::GAP_M) * 2; // l'intestazione: l'icona grande e il titolo
    M.ph = head + UI.rowH * 7 + (UI.rowH * 4 + px(ui::GAP_M)) * GRAPHS + px(ui::GAP_M);
    M.px0 = M.listR + floorf((half - M.pw) * 0.5f);
    M.py0 = floorf((H - M.ph) * 0.5f) + e.dy;
    drawPanel(M.px0, M.py0, M.pw, M.ph, px(ui::R_M), e.k);
    float tx = M.px0 + UI.padX, te = M.px0 + M.pw - UI.padX, hy = M.py0 + px(ui::GAP_M);
    float ty = M.py0 + head + floorf((UI.rowH - F.lineH) * 0.5f); // la prima riga sotto l'intestazione
    // L'icona grande della shell (quella dei .txt, chiesta su un thread); finché non c'è, niente
    if (const IconEntry* ie = iconBigForKey(L".txt", L"file.txt", FILE_ATTRIBUTE_NORMAL, true))
        drawIconBig(tx, hy, *ie, fadeA(C_ICON, e.k));
    drawText(tx + I.bigSize + px(ui::GAP_M), hy + floorf(((float)I.bigSize - F.lineH) * 0.5f), L"Un pannello del motore (drawPanel)", fadeA(C_TEXT, e.k), te);
    drawText(tx, ty, L"Clic, tasto destro o " + std::wstring(shortcutFor(CMD_MENU)) + L": il menu", fadeA(C_DIM, e.k), te);
    drawText(tx, ty + UI.rowH, L"Mouse fermo qui: il tooltip", fadeA(C_DIM, e.k), te);
    drawText(tx, ty + UI.rowH * 2, L"F12: le statistiche", fadeA(C_DIM, e.k), te);
    // Un percorso lungo, a capo dopo uno spazio o un "\" (textLineEnd con i caratteri di rottura)
    int pn = (int)wcslen(kLongPath);
    for (int start = 0, line = 0; start < pn && line < 3; line++) {
        int end = textLineEnd(kLongPath, pn, start, te - tx, L" \\");
        drawText(tx, ty + UI.rowH * (3 + line), kLongPath + start, end - start, fadeA(C_DIM, e.k));
        start = end;
        while (start < pn && kLongPath[start] == L' ') start++; // gli spazi all'inizio della riga dopo
    }
    // L'interruttore del motore, che il lavoro periodico accende e spegne
    float sy = M.py0 + head + UI.rowH * 6;
    drawText(tx, sy + floorf((UI.rowH - F.lineH) * 0.5f), L"Interruttore (drawSwitch, WorkEvery)", fadeA(C_TEXT, e.k), te - px(ui::SWITCH_W) - px(ui::GAP_M));
    drawSwitch(te - px(ui::SWITCH_W), sy, UI.rowH, M.switchOn, M.switchAnim, dt, e.k);
    // I grafici (core/graph.cpp): sopra il nome e, a destra, il valore attuale, il massimo a vista e
    // per la scala sul massimo la scala (DESIGN §7)
    float gy = sy + UI.rowH + px(ui::GAP_M);
    for (int i = 0; i < GRAPHS; i++) {
        const GraphHist& g = M.graph[i];
        float top = graphTop(g, i == 0 ? 100.0f : 0.0f, 1024, 1024); // il disco in byte al secondo, scritti in KB/s, MB/s
        float ly = gy + floorf((UI.rowH - F.lineH) * 0.5f);
        drawText(tx, ly, kGraphName[i], fadeA(C_DIM, e.k), te);
        std::wstring v = g.count ? graphValueText(i, graphAt(g, 0, 0)) + L" \x00B7 max " + graphValueText(i, graphMax(g)) : std::wstring();
        float vr = te; // la scala sul massimo, in C_DIM, dopo il valore
        if (i == 1) {
            std::wstring sc = L" \x00B7 su " + rateText(top);
            drawTextRight(tx, te, ly, sc.c_str(), (int)sc.size(), fadeA(C_DIM, e.k));
            vr = te - (float)textWidth(sc);
        }
        drawTextRight(tx, vr, ly, v.c_str(), (int)v.size(), fadeA(C_TEXT, e.k));
        M.graphBox[i] = { tx, gy + UI.rowH, te - tx, UI.rowH * 3 };
        const Box& b = M.graphBox[i];
        graphDraw(g, b.x, b.y, b.w, b.h, top, M.graphHover[i], e.k);
        gy += UI.rowH * 4 + px(ui::GAP_M);
    }

    // La barra in fondo, a destra della barra laterale: il filtro della tabella (del motore), poi l'avviso
    float y0 = M.footY - UI.statusH;
    drawBarBand(M.listX, W, y0, UI.statusH);
    tableFilterBarDraw(M, M, M, M.view.size(), M.listR, y0, dt, M.loaded, false);
    if (g_fltDrawProbe) { g_fltDrawProbe = false; filterDrawProbe(); }
    if (nowMs() < M.note.until) drawNotice(M.listR + UI.padX, y0, UI.statusH, W - UI.padX, M.note);
    else {
        // Il campione dei colori d'identità (quelli che un'app sceglie con ZF_COLORS_APP, core/theme.h):
        // accento, errore e un rettangolo di selezione (C_MARQUEE e C_SEL_EDGE), a destra della barra
        float bw = UI.rowH * 2.5f, bh = UI.statusH - px(ui::GAP_M);
        float bx = W - UI.padX - bw, by = y0 + floorf((UI.statusH - bh) * 0.5f);
        float ex = bx - px(ui::GAP_L), ay = y0 + floorf((UI.statusH - F.lineH) * 0.5f);
        float ax = ex - (float)textWidth(L"Errore", 6) - px(ui::GAP_L) - (float)textWidth(L"Accento", 7);
        float filterW = std::min(px(ui::FILTER_W), (W - M.listR) * ui::FILTER_MAX); // il campo del filtro, a sinistra
        if (ax > M.listR + UI.padX + filterW + px(ui::GAP_L)) { // il campione solo se c'è posto accanto
            drawMarqueeRect(bx, by, bw, bh);
            drawTextRight(M.listR, ex, ay, L"Errore", 6, C_ERR);
            drawTextRight(M.listR, ax + (float)textWidth(L"Accento", 7), ay, L"Accento", 7, C_ACCENT);
        }
    }

    imgProbeDraw(W, H);
    if (UI.showStats) drawStats(W, UI.tabH, H - UI.statusH);
    else UI.statsW = 0;
    if (UI.menu.open) drawMenu(dt);
    else drawTooltip();
}
static bool appAnimating() { return false; }
static void appAnimEnd() {}
static bool appFrameHold() { return false; }
// Lo scorrimento con la rotellina, che insegue il suo obiettivo; l'hover va alla riga che ora sta
// sotto il mouse fermo, accesa com'era (DESIGN §5, §6)
static void appFrameBegin(double dt) {
    if (M.scrollY != M.scrollTarget) {
        M.scrollY = UI.animations ? approach(M.scrollY, M.scrollTarget, dt, ui::TAU_SCROLL, 0.5f) : M.scrollTarget;
        if (M.scrollY != M.scrollTarget) UI.animActive = true;
    }
    if (M.mx < 0 || appBusy() || UI.menu.open) return;
    int h = rowAt(M.mx, M.my);
    if (h == M.hover) return;
    confirmHover(h >= 0 ? (int)M.view[h] : -1); // la rotellina porta un'altra riga sotto il mouse fermo: anche questo è uscire dalla riga
    hoverFadeMoved(M.rowFade, h);
    M.hover = h;
    UI.dirty = true;
}

// Il campione sotto il mouse in ogni grafico (x -1: il mouse è uscito)
static void graphHoverAt(int x, int y) {
    for (int i = 0; i < GRAPHS; i++) {
        const Box& b = M.graphBox[i];
        int h = x < 0 || !inPanel(x, y) ? -1 : graphAgeAt(M.graph[i], b.x, b.y, b.w, b.h, (float)x, (float)y);
        if (h != M.graphHover[i]) { M.graphHover[i] = h; UI.dirty = true; }
    }
}

// Il tooltip dell'elemento sotto il mouse: titolo o imbuto di una colonna, filtro, grafico, pannello
static void tipMouseMove(int x, int y) {
    if (!tipAllowed()) return;
    int kind = 0, index = -1;
    const void* owner = nullptr;
    if (!statsCovers(x, y) && !tableTipHeadAt(kCols, M, M, M, headBox(), x, y, UI.padX, -1, kind, index)) {
        if (tableFilterFieldAt(M, x, y)) kind = TIP_TABLE_FILTER;
        else if (sidebarOptionsAt(x, y)) kind = TIP_SIDE_OPTIONS;
        else if (inPanel(x, y)) {
            kind = TIP_PANEL;
            for (int i = 0; i < GRAPHS; i++)
                if (M.graphHover[i] >= 0) { kind = TIP_GRAPH; index = M.graphHover[i]; owner = &M.graph[i]; }
        }
    }
    tipTrack(x, y, kind, index, owner);
}

// --prova-chiusura[=N] [--gpu-persa] (prompt 164): i modi N sono nel commento d'intestazione. Ogni pezzo
// va nel registro («prova chiusura: …»), da confrontare tra i modi e tra con e senza GPU persa.
static int g_closeProbe = -1;
static bool g_closeLoss = false;
constexpr int CLOSE_MODES = 5;           // i modi 0..4
constexpr int CLOSE_FRAMES = 8;          // frame sul renderer definitivo prima della perdita, e dopo il ripristino prima di chiudere
constexpr UINT CLOSE_TICK_MS = 20;       // il timer che sveglia il ciclo mentre la finestra non disegna (GPU persa)
constexpr double CLOSE_WAIT_MS = 30000;  // oltre, la prova chiude lo stesso (il driver non passa alla GPU, il ripristino non arriva)

static void closeProbeRun(HWND hwnd) {
    double t0 = nowMs();
    auto lap = [&](const char* what) { double n = nowMs(); hitchLog(what, (unsigned)g_closeProbe, n - t0); t0 = nowMs(); };
    const int m = g_closeProbe;
    winsRemove(hwnd); // la voce messa dalla prova della GPU persa (la chiusura vera lo fa nel suo WM_DESTROY)
    if (m == 1 || m == 4) { ShowWindow(hwnd, SW_HIDE); lap("prova chiusura: nascondi"); }
    if (m == 2 || m == 4) {
        if (G.d) { // come gfxRelease, ma solo la swapchain: il resto lo lascia a coreStateFree
            CtxLock l(G.d);
            G.ctx->ClearState();
            G.ctx->Flush();
            lap("prova chiusura: ClearState + Flush");
            safeRelease(G.rtv);
            lap("prova chiusura: rilascio rtv");
            safeRelease(G.swap);
            lap("prova chiusura: rilascio swapchain");
        }
    }
    if (m == 3 && UI.viewWnd) {
        DestroyWindow(UI.viewWnd);
        UI.viewWnd = nullptr;
        lap("prova chiusura: DestroyWindow della figlia");
    }
    DestroyWindow(hwnd);
    lap("prova chiusura: DestroyWindow");
}

static LRESULT CALLBACK appWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CLOSE:
        if (g_closeProbe >= 0) { closeProbeRun(hwnd); return 0; }
        break;
    case WM_APP_ROWS: onRows((RowsLoad*)lp); return 0;
    case WM_APP_TICK: M.switchOn = !M.switchOn; UI.dirty = true; return 0;
    case WM_APP_SAMPLE: graphSample(); return 0;
    case WM_APP_POPUP: onPopup((MiniPopup*)lp); return 0;
    case WM_APP_TRAY: popupOpen(false, GET_X_LPARAM(lp), GET_Y_LPARAM(lp), wp != 0); return 0; // il menu a comparsa nel punto del clic; wParam: dalla tastiera
    case WM_APP_POPTEST: popupOpen((wp & POPTEST_SEARCH) != 0, 120, 120, (wp & POPTEST_KEY) != 0); return 0;
    case WM_APP_CLIPSET: { // il nome è negli appunti, o no: l'avviso è quello del motore
        std::unique_ptr<ClipSet> c((ClipSet*)lp);
        menuClipRestore(*c); // Ctrl+X nella casella del menu: se gli appunti non lo prendono, il testo torna
        if (tableFilterClipRestore(M, M, *c)) viewRebuild(); // e lo stesso nella casella del filtro
        clipSetNotice(*c);
        return 0;
    }
    case WM_APP_CLIPTEXT: { // Ctrl+V in una casella (il menu, il filtro): il testo arriva da un thread
        std::unique_ptr<ClipText> c((ClipText*)lp);
        if (c->gen != g_clipGen) return 0; // una richiesta più recente la sostituisce
        clipTextNotice(*c); // gli appunti non si sono aperti: l'avviso, e niente testo da inserire
        if (c->target == &UI.menu.field) menuInsert(c->text);
        else if (tableFilterPaste(M, M, c->target, c->text)) viewRebuild();
        return 0;
    }
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        M.mx = x;
        M.my = y;
        if (!UI.trackingMouse) { // WM_MOUSELEAVE quando esce
            TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 };
            UI.trackingMouse = TrackMouseEvent(&t) != 0;
        }
        if (M.thumbDrag) { tableScrollBarMove(M, M, x, y); return 0; }
        if (tableFilterDrag(M, x)) return 0;
        if (M.colDrag >= 0) { MiniEdges e; tableDragMove(M, e, x, y); return 0; }
        if (UI.menu.open) {
            int h = menuInside(x, y) ? menuHit(x, y) : -1;
            // Nel menu con ricerca il mouse sulla casella, su una voce spenta o fuori dal menu non toglie la
            // voce attiva che Invio sceglie
            if (UI.menu.searching && h < 0) return 0;
            if (h != UI.menu.hot) { UI.menu.hot = h; UI.dirty = true; }
            return 0;
        }
        mouseHover(x, y);
        graphHoverAt(x, y);
        tipMouseMove(x, y);
        return 0;
    }
    case WM_MOUSELEAVE: // fuori dalla finestra (o nella barra del titolo): niente hover né tooltip
        UI.trackingMouse = false;
        if (appBusy()) return 0; // il gesto ha il mouse catturato: lo segue anche fuori
        M.mx = M.my = -1;
        graphHoverAt(-1, -1);
        tipHide();
        confirmHover(-1); // fuori dalla finestra la conferma si annulla
        sidebarHoverSet(-1);
        sidebarOptionsHover(-1, -1);
        if (M.hover >= 0 || M.colHover >= 0 || M.fltClearHover) { M.hover = M.colHover = -1; M.fltClearHover = false; UI.dirty = true; }
        return 0;
    case WM_SETCURSOR: {
        // Il bordo della barra dal punto del cursore adesso: dopo un gesto finito sopra la tabella
        // WM_SETCURSOR arriva prima del WM_MOUSEMOVE che aggiornerebbe un valore tenuto da parte
        POINT c;
        bool at = GetCursorPos(&c) && ScreenToClient(hwnd, &c) && !statsCovers(c.x, c.y);
        bool sideEdge = at && sidebarEdgeAt(c.x, c.y);
        if (LOWORD(lp) == HTCLIENT && (M.colHover >= 0 || M.colDrag >= 0 || sideEdge)) { SetCursor(LoadCursorW(nullptr, IDC_SIZEWE)); return TRUE; }
        // Sul campo del filtro (non sulla ×) il cursore per scrivere, come su ogni casella; trascinando resta,
        // perché col mouse preso WM_SETCURSOR non arriva
        if (LOWORD(lp) == HTCLIENT && !UI.menu.open && at && tableFilterFieldAt(M, c.x, c.y) && !tableFilterClearAt(M, c.x, c.y)) {
            SetCursor(LoadCursorW(nullptr, IDC_IBEAM));
            return TRUE;
        }
        break;
    }
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK: {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        bool dbl = msg == WM_LBUTTONDBLCLK;
        tipHide(); // il tooltip sparisce a ogni clic, tasto o rotellina (DESIGN §8)
        // Il secondo clic di un doppio clic non tocca il menu appena aperto, né ciò che il primo ha
        // scoperto chiudendolo (DESIGN §7, "Pulsanti")
        bool closed = M.menuClosedByClick;
        M.menuClosedByClick = false;
        if (dbl && UI.menu.open && menuFieldPress(x, y, false, true)) return 0; // la parola nella casella
        if (dbl && (UI.menu.open || closed)) return 0;
        if (UI.menu.open) {
            if (menuInside(x, y)) {
                if (!menuFieldPress(x, y, GetKeyState(VK_SHIFT) < 0, dbl)) menuExec(menuHit(x, y)); // la casella prende il cursore e il menu resta
            } else {
                menuClose();
                mouseHover(x, y); // ciò che stava sotto il menu torna sotto il mouse (DESIGN §6)
            }
            M.menuClosedByClick = !UI.menu.open; // chiuso da una voce o da un clic fuori
            return 0;
        }
        // La conferma sul posto: un clic sulla domanda è il secondo gesto, un clic (sinistro) su altro la
        // annulla; il secondo clic di un doppio clic non fa né l'uno né l'altro
        int vc = rowAt(x, y), asked = UI.confirm.id;
        if (confirmPress(vc >= 0 ? (int)M.view[vc] : -1, vc >= 0 && confirmAt((float)x, M.nameEnd, kAskText), dbl)) {
            tableFilterBlur(M); // anche questo è un clic altrove
            rowDeleted(asked);
            return 0;
        }
        // Il campo del filtro: il clic lì gli dà la tastiera (casella), altrove gliela toglie
        if (statsCovers(x, y)) tableFilterBlur(M); // il pannello F12 sta sopra il campo: anche quello è altrove
        else if (tableFilterPress(M, M, x, y, (wp & MK_SHIFT) != 0, dbl)) return 0;
        // Il bordo della barra laterale: si trascina; il doppio clic rimette la larghezza predefinita
        if (!statsCovers(x, y) && sidebarEdgeAt(x, y)) {
            if (dbl) { sidebarEdgeReset(); layout(); }
            else { MiniEdges e; tableDragStart(M, e, EDGE_SIDE, x, y); }
            return 0;
        }
        if (!statsCovers(x, y) && sidebarOptionsAt(x, y)) { // ⚙ in fondo alla barra o nella banda: qui le opzioni sono un avviso
            if (!dbl) optionsOpen();
            return 0;
        }
        if (!dbl && sideClick(x, y)) return 0; // il secondo clic non richiude la sezione appena aperta
        if (inHead(x, y)) {
            int b = tableColBorderAt(kCols, M, x, UI.padX);
            if (b > 0) { if (!dbl) { MiniEdges e; tableDragStart(M, e, b, x, y); } return 0; } // qui il doppio clic non adatta la colonna
            if (dbl) return 0; // il secondo clic non rimette l'ordine di prima
            int c = tableColAt(kCols, M, x, UI.padX);
            if (c == M.sortCol) M.sortDesc = !M.sortDesc;
            else { M.sortCol = c; M.sortDesc = kCols[c].desc; }
            viewRebuild();
            return 0;
        }
        if (!statsCovers(x, y) && tableScrollBarDown(M, M, x, y)) return 0;
        int vi = rowAt(x, y);
        if (vi >= 0) { tableSelOnly(M, vi); M.sel = vi; UI.dirty = true; }
        else if (!statsCovers(x, y) && tableFilterClearAt(M, x, y)) { M.filter.clear(); viewRebuild(); }
        else if (inPanel(x, y)) menuOpenAt((float)x, (float)y, false);
        return 0;
    }
    case WM_LBUTTONUP:
        gestureEnd(true);
        return 0;
    case WM_CAPTURECHANGED: // un'altra finestra ha preso il mouse (Alt+Tab): il gesto finisce dov'è
        if ((HWND)lp != hwnd) gestureEnd(true);
        return 0;
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        tipHide();
        // Clic altrove; un gesto in corso (la selezione nella casella compresa) non si interrompe
        if (!appBusy() && !UI.menu.open &&
            (statsCovers(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)) || !tableFilterFieldAt(M, GET_X_LPARAM(lp), GET_Y_LPARAM(lp))))
            tableFilterBlur(M);
        return 0;
    case WM_MOUSEWHEEL: {
        tipHide();
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(hwnd, &pt);
        if (appBusy()) return 0;
        if (UI.menu.open) { // sul menu scorre se le voci non ci stanno (il menu con ricerca); fuori lo chiude e scorre ciò che c'è sotto
            if (menuInside(pt.x, pt.y)) {
                if (UI.menu.visible < menuCount()) {
                    menuScroll(-(int)lroundf((float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * ui::WHEEL_LINES));
                    int h = menuHit(pt.x, pt.y); // sotto il mouse fermo c'è un'altra voce
                    if (!(UI.menu.searching && h < 0)) UI.menu.hot = h;
                }
                return 0;
            }
            menuClose();
            mouseHover(pt.x, pt.y); // ciò che stava sotto il menu torna sotto il mouse (DESIGN §6)
        }
        if (!statsCovers(pt.x, pt.y) && sidebarWheel(pt.x, pt.y, (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA, sideContentH())) {
            sideMouse(pt.x, pt.y); // l'hover va alla voce che ora sta sotto il mouse
            return 0;
        }
        if (!inList(pt.x, pt.y)) return 0; // scorre ciò che sta sotto il mouse
        M.scrollTarget -= (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * ui::WHEEL_LINES * UI.rowH;
        tableClampScroll(M, M);
        UI.dirty = true;
        return 0;
    }
    case WM_RBUTTONUP: { // il menu del pannello, come col clic; fuori niente. Col menu aperto, fuori lo chiude e lo riapre lì
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (appBusy()) return 0;
        if (UI.menu.open) {
            if (menuInside(x, y)) return 0;
            menuClose();
            mouseHover(x, y); // come col clic
        }
        if (inHead(x, y)) { // le colonne da mostrare; quelle nascoste per lo spazio restano spuntate
            M.colHover = -1; // col menu aperto il mouse è suo: niente linea del bordo né cursore ↔
            tableMenuCols(kCols, M, 0, CMD_COL, 0, 0, (float)x, (float)y, nowMs(), 0, &M);
        }
        else if (inPanel(x, y)) menuOpenAt((float)x, (float)y, false);
        return 0;
    }
    case WM_SYSKEYDOWN:
    case WM_SYSCHAR: // un gesto in corso: niente menu di sistema né Alt+F4 (Esc lo annulla)
        if (appBusy()) return 0;
        break;
    case WM_KEYDOWN: {
        tipHide();
        if (UI.menu.open) {
            menuKey(wp);
            // Chiuso da Esc: l'hover sotto il mouse fermo. Solo Esc: dopo Invio su «Elimina la riga» l'hover
            // annullerebbe la conferma appena chiesta
            if (wp == VK_ESCAPE && !UI.menu.open && M.mx >= 0) mouseHover(M.mx, M.my);
            return 0;
        }
        if (appBusy()) { if (wp == VK_ESCAPE) gestureEnd(false); return 0; } // un gesto in corso: solo Esc, che lo annulla
        int mods = (GetKeyState(VK_CONTROL) < 0 ? KC : 0) | (GetKeyState(VK_SHIFT) < 0 ? KS : 0) | (GetKeyState(VK_MENU) < 0 ? KA : 0);
        int cmd = shortcutCmd((UINT)wp, mods);
        // La casella del filtro ha la tastiera: prima la conferma (un tasto la annulla), poi la casella, e ciò
        // che non è suo (Su, Giù, PagSu, PagGiù, Invio, le scorciatoie) va alla lista come senza
        if (M.fltFocus) {
            if (confirmKey((UINT)wp, lp)) return 0;
            FilterKey fk = tableFilterKey(M, M, hwnd, wp, (mods & KC) != 0, (mods & KS) != 0, (mods & KA) != 0);
            if (fk == FILTER_KEY_CHANGED) viewRebuild();
            if (fk != FILTER_KEY_PASS) return 0;
        }
        // Canc è il primo gesto e il secondo; tenuto premuto non fa niente (il tasto che ha chiesto non conferma)
        if (cmd == CMD_DELETE) { if (!(lp & (1 << 30))) rowDelete(); return 0; }
        if (confirmKey((UINT)wp, lp)) return 0; // Esc annulla la conferma; ogni altro tasto la annulla e prosegue, un modificatore da solo la lascia
        if (wp == VK_F12) { statsToggle(); return 0; }
        if (wp == VK_ESCAPE) { if (!M.filter.empty()) { M.filter.clear(); viewRebuild(); } return 0; }
        if (wp == VK_BACK && !M.filter.empty()) { M.filter.resize((size_t)textPrevPos(M.filter, (int)M.filter.size())); viewRebuild(); return 0; }
        if (!mods && listKey(wp)) return 0;
        if (cmd == CMD_MENU) menuOpenAt(M.px0 + UI.padX, M.py0 + M.ph, true);
        else if (cmd == CMD_SEARCH || cmd == CMD_SEARCH_BIG)
            menuOpenSearch(M.px0 + UI.padX, M.py0 + M.ph, cmd == CMD_SEARCH ? SEARCH_ITEMS : SEARCH_ITEMS_BIG, true);
        else if (cmd == CMD_POPUP || cmd == CMD_POPUP_SEARCH) { // fuori dalla finestra, dove sta il mouse
            POINT p;
            GetCursorPos(&p);
            popupOpen(cmd == CMD_POPUP_SEARCH, p.x, p.y, true);
        }
        else if (cmd == CMD_POPNOTICE || cmd == CMD_POPNOTICE_ERR) popupNoticeOpen(cmd == CMD_POPNOTICE);
        else if (cmd == CMD_COPY) rowCopy();
        else if (cmd == CMD_OPTIONS) optionsOpen();
        else if (cmd == CMD_SIDEBAR) { // barra e tabella si spostano sotto il mouse fermo: l'hover va a ciò che ora c'è (DESIGN §6)
            sidebarShow(!UI.sidebar.visible);
            layout();
            if (M.mx >= 0) mouseHover(M.mx, M.my);
        }
        return 0;
    }
    case WM_CHAR: { // digitare filtra
        wchar_t c = (wchar_t)wp;
        if (UI.menu.open) { menuChar(c); return 0; } // col menu aperto le lettere sono della sua casella, se ce l'ha
        if (appBusy() || c < 32 || c == 127) return 0;
        if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0) return 0; // Ctrl sì, AltGr (Ctrl+Alt) no
        if (M.fltFocus) { // la casella del filtro: il carattere va al cursore
            if (tableFilterChar(M, M, c)) viewRebuild();
            return 0;
        }
        M.filter += (wchar_t)towlower(c);
        viewRebuild();
        return 0;
    }
    case WM_TIMER:
        if (wp == TIMER_NOTICE) { // il timer di Windows può arrivare qualche ms prima della scadenza: si riprova
            KillTimer(hwnd, TIMER_NOTICE);
            double left = M.note.until - nowMs();
            if (left > 0) SetTimer(hwnd, TIMER_NOTICE, (UINT)left + 1, nullptr);
            UI.dirty = true;
        } // TIMER_PROBE: basta svegliare il ciclo, che guarda il tempo con nowMs; resta acceso finché la prova finisce
        return 0;
    case WM_KILLFOCUS: // un'altra app davanti: tooltip e menu si chiudono, come in [z]f
        tipHide();
        menuClose();
        break;
    case WM_DESTROY:
        if (M.ticker) workEveryStop(*M.ticker); // il thread non si aspetta: finisce il giro e smette
        if (M.sampler) workEveryStop(*M.sampler);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
static void appInput(UINT, WPARAM, LPARAM) {}
// Ridotta a icona il lavoro periodico si ferma; riaperta riparte con un giro subito (workEveryPause)
static void appResized() {
    if (M.ticker) workEveryPause(*M.ticker, IsIconic(UI.hwnd) != 0);
    if (M.sampler) workEveryPause(*M.sampler, IsIconic(UI.hwnd) != 0);
    layout();
}
static void appDpiChanged() { layout(); }
static void appStatsRows(StatsRows& s, int part) {
    if (part == STATS_TOP) s.head(L"Motore minimo");
}
static void appStatsReset() {}
static bool appTitleHit(int, int) { return false; }
// Nella barra del titolo il tooltip della tabella non resta; col mouse già sceso nell'area client
// (M.mx valido: WM_NCMOUSELEAVE arriva dopo il suo primo movimento) non si tocca quello appena partito
static void appTitleNcMouse() { if (M.mx < 0) tipHide(); }
static bool appBusy() { return M.colDrag >= 0 || M.thumbDrag || M.fltDrag; }
static void appDeviceChanged(Gfx&, bool) {}
// Le larghezze delle colonne (il motore le scrive; qui impostazioni.txt non si legge, quindi non si scrive)
static void appSettingsText(std::string& d, std::string* shared) { tableColsSettingsText(kCols, M, d, shared); }
static void appSettingsApply(const std::wstring& k, const std::wstring& v) { tableColsSettingsApply(kCols, M, k, v); }
static void appSettingsSaving() {}
static void appSettingsOtherBefore() {}
static void appSettingsOther(bool font) { if (font) layout(); }
static void appFontSize(int px) { F.px = px; fontCreate(UI.scale); layout(); }
static bool appSlowPath(const std::wstring&) { return false; } // qui nessun aggiornamento lo chiede
static std::string appRestartSave() { return std::string(); }
static std::wstring appRestartArgs() { return std::wstring(); }
static const wchar_t* g_updPlace = L"dal pannello di prova"; // --prova-misure lo cambia
static const wchar_t* appUpdatePlace() { return g_updPlace; }
static volatile LONG g_swapEnded = 0; // --prova-scambio: quante volte è arrivato il richiamo (in [z]f closeIfIdle)
static void appUpdateSwapEnded() { InterlockedIncrement(&g_swapEnded); }
// --prova-scambio: una seconda finestra del processo (nascosta, senza messaggi dell'app) che conta il messaggio da sé
static volatile LONG g_swapEnded2 = 0;
static LRESULT CALLBACK swapProbeProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_APP_UPDSWAP) { InterlockedIncrement(&g_swapEnded2); return 0; }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
static void appItemIcon(int, const std::wstring*, bool, float, float, float, float) {}
static bool appRowShowEnd(uint32_t) { return false; } // le righe sono alte una riga
// I tasti vanno altrove: qui col menu a comparsa aperto (popupOpen) e, per --prova-filtro, per il campo che la
// prova indica (nullptr: nessuno)
static const TableFilterBar* g_fltAway = nullptr;
static bool appKeysElsewhere(const TableFilterBar& b) { return g_popupLive || &b == g_fltAway; }
static void appMenuExec(int i) {
    int id = UI.menu.items[i].id;
    std::wstring label = UI.menu.items[i].label; // menuClose non la tocca, ma il testo si legge prima di chiudere
    float mx = UI.menu.x, my = UI.menu.y;
    bool byKey = g_menuByKey; // scelta da tastiera: il menu nuovo ha la prima voce attiva
    menuClose();
    if (id >= CMD_PICK) notice(L"Scelta: " + label, true);
    else if (id > CMD_COL && id < CMD_COL + COL_COUNT) { // mostra o nasconde la colonna
        int c = id - CMD_COL;
        M.colOn ^= 1u << c;
        if (!(M.colOn >> c & 1) && M.sortCol == c) { M.sortCol = COL_NAME; M.sortDesc = false; viewRebuild(); }
        layout();
        if (M.mx >= 0) mouseHover(M.mx, M.my); // i bordi si spostano sotto il mouse fermo (DESIGN §6)
        UI.dirty = true;
    }
    else if (id == CMD_SEARCH || id == CMD_SEARCH_BIG) menuOpenSearch(mx, my, id == CMD_SEARCH ? SEARCH_ITEMS : SEARCH_ITEMS_BIG, byKey); // al posto di questo
    else if (id == CMD_POPUP || id == CMD_POPUP_SEARCH) { // al posto di questo, ma fuori dalla finestra
        POINT p = { (LONG)mx, (LONG)my };
        ClientToScreen(UI.hwnd, &p);
        popupOpen(id == CMD_POPUP_SEARCH, p.x, p.y, byKey);
    }
    else if (id == CMD_POPNOTICE || id == CMD_POPNOTICE_ERR) popupNoticeOpen(id == CMD_POPNOTICE);
    else if (id == CMD_INFO) notice(L"Avviso informativo mostrato (noticeSet)", true);
    else if (id == CMD_ERROR) notice(L"Avviso d'errore mostrato (noticeSet)", false);
    else if (id == CMD_SHIELD) notice(L"Servono i diritti di amministratore (noticeSet con IC_SHIELD)", false, IC_SHIELD);
    else if (id == CMD_COPY) rowCopy();
    else if (id == CMD_DELETE) rowDelete();
    else if (id == CMD_CLOSE) PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
}
static void appMenuOpened() {}
static void appMenuFrame(double) {}
static float appMenuItemDraw(int, float, float, float textEnd, bool) { return textEnd; }
static bool appMenuKey(WPARAM) { return false; }
static void appMenuQuery() {} // qui l'ordine delle voci non cambia scrivendo
static const ShortcutGroup* appShortcuts(int& n) { n = (int)(sizeof(kGroups) / sizeof(kGroups[0])); return kGroups; }
static bool appTipWait() { return false; }
static bool appTipBuild() {
    switch (T.kind) {
    case TIP_TABLE_SORT: return tableTipSort(kCols, M, T.index, TIP_MENU_COLS); // qui il menu delle colonne non ha "Raggruppa per…"
    case TIP_TABLE_COLFILTER: return tableTipColFilter(kCols, M, MiniRows(), T.index, std::wstring()); // qui nessuna colonna filtra
    case TIP_TABLE_FILTER: tableTipFilter(M, L"Scrivi in qualsiasi punto per filtrare le righe", shortcutsOf(CMD_FILTER_CLEAR), nullptr, M.fltClearFits); return true;
    case TIP_SIDE_OPTIONS: sidebarTipOptions(shortcutsOf(CMD_OPTIONS), updBadge() ? updMenuLabel() : std::wstring()); return true;
    case TIP_PANEL:
        T.rows.clear(); // tipShow non le svuota: ogni volta si rifanno
        T.title = L"Il tooltip del motore";
        tipRow(L"Da", L"core/tooltip.cpp (tipRow)");
        tipRow(L"Menu", shortcutsOf(CMD_MENU));
        return true;
    case TIP_GRAPH: {
        int i = T.owner == &M.graph[1] ? 1 : 0;
        return graphTip(kGraphName[i], M.graph[i], T.index, kGraphSeries[i], SAMPLE_MS, [i](float v) { return graphValueText(i, v); });
    }
    }
    return false;
}
static void appTipHide() {}
static bool g_noticeFile = false; // --prova-aggiorna: gli avvisi anche in prova-avvisi.txt nella cartella dei dati (la prova li legge)
static void notice(const std::wstring& text, bool info, uint32_t icon) {
    if (g_noticeFile) { // senza DataIo: è la prova, che gira col suo account e vuole la riga subito
        std::string line = toUtf8(text) + "\n";
        HANDLE fh = CreateFileW((updDataDir() + L"\\prova-avvisi.txt").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
        if (fh != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(fh, line.data(), (DWORD)line.size(), &w, nullptr); CloseHandle(fh); }
    }
    noticeSet(M.note, text, info, icon);
    SetTimer(UI.hwnd, TIMER_NOTICE, info ? ui::NOTICE_INFO : ui::NOTICE_ERROR, nullptr);
    UI.dirty = true;
}
static void optionsOpen() { notice(L"Qui si aprirebbero le opzioni dell'app", true); }

// --- --prova-letture (prompt 235) -------------------------------------------------------------------
// Senza finestra, con APPDATA in una cartella temporanea e exe finti: impostazioni.txt assente, bloccato,
// troppo grande, rovinato, di una versione più nuova; il controllo degli aggiornamenti mai fatto, recente,
// vecchio, futuro; lo scambio dell'exe, l'attesa all'uscita e il nome ripristinato. Una riga per caso, 1 se va
static std::wstring g_lpDir; // la cartella della prova (senza barra finale)
static HANDLE g_lpLocked = nullptr; // il file è bloccato
static void lpCheck(const char* what, bool ok) {
    std::string n = std::string("prova letture: ") + what;
    hitchLogCount(n.c_str(), ok ? 1u : 0u, 0);
}
static bool lpExists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static std::string lpRead(const std::wstring& p) {
    std::string d;
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return "<assente>";
    char buf[4096];
    DWORD got = 0;
    while (ReadFile(h, buf, sizeof(buf), &got, nullptr) && got) d.append(buf, got);
    CloseHandle(h);
    return d;
}
static void lpWrite(const std::wstring& p, const std::string& d) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD w = 0;
    WriteFile(h, d.data(), (DWORD)d.size(), &w, nullptr);
    CloseHandle(h);
}
static size_t lpCount(const std::string& d, const char* needle) {
    size_t c = 0;
    for (size_t at = d.find(needle); at != std::string::npos; at = d.find(needle, at + 1)) c++;
    return c;
}
// Lo stato di una finestra appena aperta: le impostazioni predefinite, niente letto
static void lpFresh() {
    F.px = ui::FONT_PX;
    F.face = L"Segoe UI";
    UI.theme = THEME_SYSTEM;
    UI.animations = true;
    UI.updAuto = true;
    UI.updBeta = -1;
    UI.updLast = 0;
    UI.setRead = false;
    UI.setEarly.clear();
    UI.setShared.clear();
    UI.setSeq.clear();
    settingsMarkStart();
}
static void lpSave() { settingsSave(); saveFlush(); InterlockedExchange(&g_updSwap, 0); } // saveFlush è l'uscita: lo scambio si riapre per la prova
static DWORD WINAPI lpLockThread(void* p) { // tiene il file per 40 ms (l'antivirus)
    HANDLE h = CreateFileW((const wchar_t*)p, GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    SetEvent(g_lpLocked);
    if (h != INVALID_HANDLE_VALUE) { Sleep(40); CloseHandle(h); }
    return 0;
}
static void lpSettings() {
    std::wstring f = g_lpDir + L"\\" ZF_ID L"\\impostazioni.txt";
    std::vector<std::wstring> lines;
    // 1-3: assente, vuoto, leggibile
    DeleteFileW(f.c_str());
    lpCheck("file assente letto", settingsRead(lines) && lines.empty());
    lpWrite(f, "");
    lines.clear();
    lpCheck("file vuoto letto", settingsRead(lines) && lines.empty());
    lpWrite(f, "dimensione=15\r\n");
    lines.clear();
    lpCheck("file leggibile letto", settingsRead(lines) && lines.size() == 1);
    // 4: bloccato per un attimo
    g_lpLocked = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE th = CreateThread(nullptr, 0, lpLockThread, (void*)f.c_str(), 0, nullptr);
    WaitForSingleObject(g_lpLocked, 2000);
    lines.clear();
    lpCheck("bloccato per un attimo, riprovato", settingsRead(lines) && lines.size() == 1);
    WaitForSingleObject(th, 2000);
    CloseHandle(th);
    CloseHandle(g_lpLocked);
    // 5 e 10: bloccato oltre le riprove; il file resta com'era, anche con una modifica prima e dopo
    const std::string user = "dimensione=17\r\ntema=chiaro\r\naggiornamenti=0\r\n";
    lpWrite(f, user);
    HANDLE hold = CreateFileW(f.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    lines.clear();
    lpFresh();
    bool read = settingsRead(lines);
    CloseHandle(hold);
    lpCheck("bloccato: esito non letto", !read);
    F.px = 14;
    lpSave(); // una modifica prima dell'arrivo
    settingsLoaded(lines, read);
    F.px = 16;
    lpSave(); // e una dopo
    lpCheck("bloccato: file intatto", lpRead(f) == user);
    // 5, h-j: senza il file, niente controllo automatico (il manuale sì)
    U.base = g_lpDir + L"\\non-c-e";
    UI.mainInstance = true;
    UI.updLast = 0;
    updCheck(false);
    lpCheck("non letto: niente controllo automatico", updRead() == UP_IDLE);
    U.base.clear();
    // 6: oltre 1 MB
    std::string big = user;
    big.resize((1 << 20) + 10, 'x');
    lpWrite(f, big);
    lines.clear();
    lpFresh();
    read = settingsRead(lines);
    settingsLoaded(lines, read);
    F.px = 14;
    lpSave();
    lpCheck("oltre 1 MB: file intatto", !read && lpRead(f).size() == big.size());
    // 7, 8, 9, 13: rovinato e di una versione più nuova
    lpWrite(f, "riga senza uguale\r\n\x01\x02=zz\r\n=senza chiave\r\ndimensione=15\r\nnuova_chiave=valore con spazi\r\ncolonna_nuova=77\r\n"
               "griglia_dimensione=1\r\naggiornamenti_beta=1\r\ntema=arcobaleno\r\n");
    lines.clear();
    lpFresh();
    read = settingsRead(lines);
    settingsLoaded(lines, read);
    F.px = 16;
    lpSave();
    std::string d = lpRead(f);
    lpCheck("rovinato: righe senza chiave tolte", d.find("senza uguale") == std::string::npos && d.find("=zz") == std::string::npos && d.find("senza chiave") == std::string::npos);
    lpCheck("chiave sconosciuta resta", d.find("nuova_chiave=valore con spazi\r\n") != std::string::npos);
    lpCheck("colonna sconosciuta resta", d.find("colonna_nuova=77\r\n") != std::string::npos);
    lpCheck("chiave di prima resta", d.find("griglia_dimensione=1\r\n") != std::string::npos);
    lpCheck("conservate prima delle correnti", d.find("nuova_chiave=") < d.find("dimensione=16\r\n") && d.find("griglia_dimensione=") < d.find("dimensione=16\r\n"));
    lpCheck("chiave nota aggiornata, una volta", lpCount(d, "dimensione=16\r\n") == 1 && lpCount(d, "\ndimensione=") + (d.rfind("dimensione=", 0) == 0) == 1);
    lpCheck("valore nuovo di una chiave nota: sostituito", d.find("tema=arcobaleno") == std::string::npos && d.find("tema=sistema\r\n") != std::string::npos);
    lpSave();
    lpCheck("due salvataggi: niente doppioni", lpCount(lpRead(f), "nuova_chiave=") == 1);
    UI.updBeta = -1;
    lpSave();
    lpCheck("riga omessa apposta non ricompare", lpRead(f).find("aggiornamenti_beta") == std::string::npos);
    // 12: un'impostazione da un'altra finestra in una che non ha letto
    lpWrite(f, user);
    hold = CreateFileW(f.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    lines.clear();
    lpFresh();
    read = settingsRead(lines);
    CloseHandle(hold);
    settingsLoaded(lines, read);
    settingsFromOther(new std::string("animazioni=0\r\n"), 1);
    lpSave();
    lpCheck("da un'altra finestra: applicata, non scritta", !UI.animations && lpRead(f) == user);
    // 11: cartella dei dati assente
    SetEnvironmentVariableW(L"APPDATA", nullptr);
    lines.clear();
    lpCheck("senza APPDATA vale assente", settingsRead(lines) && lines.empty());
    SetEnvironmentVariableW(L"APPDATA", g_lpDir.c_str());
}

// updStartup e il primo giro del timer: il tempo, in ms, fino a WM_TIMER di TIMER_UPD; -1 se non arriva entro 4,5 s.
// lastAgo: quanti secondi fa l'ultimo controllo (negativo: nel futuro; LLONG_MAX: mai). before: le
// impostazioni arrivano prima di updStartup
static double lpFirstTick(long long lastAgo, bool before) {
    lpFresh();
    UI.mainInstance = true;
    std::vector<std::wstring> lines;
    if (lastAgo != LLONG_MAX) lines.push_back(L"aggiornamenti_ultimo=" + std::to_wstring(unixNow() - lastAgo));
    KillTimer(UI.hwnd, TIMER_UPD);
    if (before) settingsLoaded(lines);
    double t0 = nowMs();
    updStartup();
    if (!before) settingsLoaded(lines);
    MSG m;
    double out = -1;
    while (nowMs() - t0 < 4500) {
        if (PeekMessageW(&m, UI.hwnd, WM_TIMER, WM_TIMER, PM_REMOVE) && m.wParam == TIMER_UPD) { out = nowMs() - t0; break; }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_TIMER);
    }
    KillTimer(UI.hwnd, TIMER_UPD);
    return out;
}
static void lpUpdates() {
    HWND keep = UI.hwnd;
    UI.hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
    // updStartup fa la pulizia accanto all'exe: qui ne ha uno finto nella cartella della prova, non quello vero
    g_exeRestored = g_lpDir + L"\\finto.exe";
    InterlockedExchange(&g_updRestored, 1);
    auto soon = [](double ms) { return ms >= 0 && ms < 4500; };
    lpCheck("mai controllato: presto", soon(lpFirstTick(LLONG_MAX, false)));
    lpCheck("vecchio, impostazioni dopo: presto", soon(lpFirstTick(2 * 24 * 3600, false)));
    lpCheck("vecchio, impostazioni prima: presto", soon(lpFirstTick(2 * 24 * 3600, true)));
    lpCheck("nel futuro: presto", soon(lpFirstTick(-30 * 24 * 3600, false)));
    lpCheck("recente: non presto", lpFirstTick(3600, false) < 0);
    UI.updLast = unixNow() + 30 * 24 * 3600;
    lpCheck("data futura: non si mostra", updLastText().empty());
    UI.updLast = unixNow() - 3600;
    lpCheck("data passata: si mostra", !updLastText().empty());
    DestroyWindow(UI.hwnd);
    UI.hwnd = keep;
    InterlockedExchange(&g_updRestored, 0);
}

// Lo scambio dell'exe: exe finti (copie di programmi di Windows) in una cartella della prova
static bool lpRun(const std::wstring& exe, PROCESS_INFORMATION& pi) {
    std::wstring cmd = L"\"" + exe + L"\" -n 30 127.0.0.1";
    STARTUPINFOW si = { sizeof(si) };
    return CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi) != 0;
}
static void lpKill(PROCESS_INFORMATION& pi) {
    TerminateProcess(pi.hProcess, 0);
    WaitForSingleObject(pi.hProcess, 5000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}
static void lpClear(const std::wstring& dir) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring p = dir + L"\\" + fd.cFileName;
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) { SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL); DeleteFileW(p.c_str()); }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
static volatile LONG g_lpStop = 0, g_lpMissing = 0;
static DWORD WINAPI lpWatchThread(void* p) {
    while (!g_lpStop)
        if (GetFileAttributesW((const wchar_t*)p) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND) InterlockedIncrement(&g_lpMissing);
    return 0;
}
static DWORD WINAPI lpReleaseThread(void* ms) { Sleep((DWORD)(uintptr_t)ms); InterlockedExchange(&g_updSwap, 0); return 0; }
static void lpSwap() {
    std::wstring dir = g_lpDir + L"\\scambio", exe = dir + L"\\app.exe", tmp = exe + L".nuovo", old = dir + L"\\app.old.exe";
    CreateDirectoryW(dir.c_str(), nullptr);
    wchar_t sys[MAX_PATH];
    GetSystemDirectoryW(sys, MAX_PATH);
    std::wstring ping = std::wstring(sys) + L"\\PING.EXE";
    // s1: il nome dell'exe non manca mai (un thread lo guarda mentre si scambia 200 volte)
    lpClear(dir);
    lpWrite(exe, "versione 0");
    InterlockedExchange(&g_lpStop, 0);
    InterlockedExchange(&g_lpMissing, 0);
    HANDLE th = CreateThread(nullptr, 0, lpWatchThread, (void*)exe.c_str(), 0, nullptr);
    bool all = true;
    for (int i = 1; i <= 200; i++) {
        lpWrite(tmp, "versione " + std::to_string(i));
        all = updReplaceExe(exe, tmp) && all;
    }
    InterlockedExchange(&g_lpStop, 1);
    WaitForSingleObject(th, 5000);
    CloseHandle(th);
    lpCheck("200 scambi riusciti", all && lpRead(exe) == "versione 200" && lpRead(old) == "versione 199");
    lpCheck("il nome dell'exe non manca mai", g_lpMissing == 0);
    // Il file nuovo è sparito (la quarantena dell'antivirus): niente rinomine, l'exe non si tocca
    DeleteFileW(tmp.c_str());
    InterlockedExchange(&g_lpStop, 0);
    InterlockedExchange(&g_lpMissing, 0);
    th = CreateThread(nullptr, 0, lpWatchThread, (void*)exe.c_str(), 0, nullptr);
    bool none = true;
    for (int i = 0; i < 200; i++) none = !updReplaceExe(exe, tmp) && none;
    InterlockedExchange(&g_lpStop, 1);
    WaitForSingleObject(th, 5000);
    CloseHandle(th);
    lpCheck("nuovo sparito: l'exe non si tocca", none && g_lpMissing == 0 && lpRead(exe) == "versione 200");
    // s2, s3: exe in uso; poi la copia di prima in uso
    lpClear(dir);
    CopyFileW(ping.c_str(), exe.c_str(), FALSE);
    PROCESS_INFORMATION a, b;
    bool ra = lpRun(exe, a);
    lpWrite(tmp, "nuovo");
    double at = nowMs();
    bool replaced = updReplaceExe(exe, tmp);
    double swapMs = nowMs() - at;
    hitchLog("misura: scambio con l'exe in uso", 0, swapMs);
    lpCheck("exe in uso: sostituito", ra && replaced && lpRead(exe) == "nuovo" && lpRead(old) == lpRead(ping));
    // Il ripiego arriva solo dopo tutte le riprove: più breve di così, è passata la rinomina unica
    lpCheck("exe in uso: con una sola rinomina", swapMs < (double)ui::UPD_SWAP_TRIES * ui::SAVE_RETRY);
    CopyFileW(ping.c_str(), tmp.c_str(), FALSE);
    bool again = updReplaceExe(exe, tmp); // la copia di prima è in uso: se ne fa un'altra
    bool rb = lpRun(exe, b);
    lpWrite(tmp, "terzo");
    again = updReplaceExe(exe, tmp) && again;
    WIN32_FIND_DATAW fd;
    int olds = 0;
    HANDLE f = FindFirstFileW((dir + L"\\app.old*.exe").c_str(), &fd);
    if (f != INVALID_HANDLE_VALUE) { do olds++; while (FindNextFileW(f, &fd)); FindClose(f); }
    lpCheck("copia di prima in uso: un'altra", rb && again && lpRead(exe) == "terzo" && olds >= 2);
    if (ra) lpKill(a);
    if (rb) lpKill(b);
    // s4: senza collegamenti fisici (FAT): due rinomine
    lpClear(dir);
    lpWrite(exe, "uno");
    lpWrite(tmp, "due");
    lpCheck("senza collegamenti: sostituito", updReplaceExe(exe, tmp, false) && lpRead(exe) == "due" && lpRead(old) == "uno");
    // s5: la sostituzione in un passo è rifiutata (exe in sola lettura): due rinomine
    lpClear(dir);
    lpWrite(exe, "uno");
    lpWrite(tmp, "due");
    SetFileAttributesW(exe.c_str(), FILE_ATTRIBUTE_READONLY);
    lpCheck("sostituzione rifiutata: sostituito", updReplaceExe(exe, tmp) && lpRead(exe) == "due");
    // s6: il file nuovo c'è ma non si rinomina (tenuto aperto senza condividere la cancellazione): anche
    // le due rinomine falliscono alla seconda, e l'exe torna al suo nome
    lpClear(dir);
    lpWrite(exe, "uno");
    lpWrite(tmp, "due");
    HANDLE held = CreateFileW(tmp.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    lpCheck("scambio fallito: exe com'era", held != INVALID_HANDLE_VALUE && !updReplaceExe(exe, tmp) && lpRead(exe) == "uno");
    if (held != INVALID_HANDLE_VALUE) CloseHandle(held);
    DeleteFileW(tmp.c_str());
    // s7: l'uscita aspetta lo scambio in corso (300 ms), e saveFlush è l'uscita
    InterlockedExchange(&g_updSwap, 1);
    th = CreateThread(nullptr, 0, lpReleaseThread, (void*)(uintptr_t)300, 0, nullptr);
    double t0 = nowMs();
    saveFlush();
    double took = nowMs() - t0;
    WaitForSingleObject(th, 5000);
    CloseHandle(th);
    lpCheck("l'uscita aspetta lo scambio", took >= 250 && took < 2000);
    // s8: dopo l'uscita lo scambio non parte, e il file nuovo si toglie
    lpWrite(tmp, "due");
    lpCheck("dopo l'uscita niente scambio", !updReplaceExe(exe, tmp) && lpRead(exe) == "uno" && !lpExists(tmp));
    // s7 bis: uno scambio che non finisce si aspetta al massimo 5 s
    InterlockedExchange(&g_updSwap, 1);
    t0 = nowMs();
    updExitWait();
    took = nowMs() - t0;
    lpCheck("attesa massima all'uscita", took >= 4000 && took < 7000);
    InterlockedExchange(&g_updSwap, 0);
    // s10: interrotto tra le due rinomine: resta .old e .nuovo, lanciando .old si ripristina
    auto recover = [&](const wchar_t* oldName, bool primary, bool nuovo) {
        lpClear(dir);
        std::wstring o = dir + L"\\" + oldName;
        lpWrite(o, "vecchio");
        if (primary) lpWrite(exe, "nuovo");
        if (nuovo) lpWrite(tmp, "nuovo");
        return !updRecover(o).empty();
    };
    lpCheck("interrotto: nome ripristinato", recover(L"app.old.exe", false, true) && lpRead(exe) == "vecchio" && !lpExists(tmp) && !lpExists(old));
    lpCheck("interrotto, copia numerata: ripristinato", recover(L"app.old-123.exe", false, true) && lpRead(exe) == "vecchio");
    lpCheck("l'exe c'è: niente", !recover(L"app.old.exe", true, true) && lpRead(exe) == "nuovo" && lpExists(old));
    lpCheck("senza .nuovo: niente", !recover(L"app.old.exe", false, false) && lpExists(old));
    lpCheck("non è una copia di prima: niente", !recover(L"app-old.exe", false, true));
    // La pulizia dopo il primo frame (updCleanRun), con una finestra che riceve il suo avviso: -1 se non ne manda
    HWND w = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
    auto clean = [&](const std::wstring& run) {
        std::unique_ptr<UpdClean> c(new UpdClean{ w, run, 0 });
        updCleanRun(std::move(c));
        MSG m;
        return PeekMessageW(&m, w, WM_APP_UPDCLEAN, WM_APP_UPDCLEAN, PM_REMOVE) ? (int)m.wParam : -1;
    };
    lpClear(dir);
    lpWrite(exe, "nuovo");
    lpWrite(old, "vecchio");
    lpCheck("dopo uno scambio: copia tolta, avviso", clean(exe) == 0 && !lpExists(old));
    // Interrotto tra il collegamento e la rinomina: .old è un secondo nome dell'exe di prima, che c'è
    lpClear(dir);
    lpWrite(exe, "vecchio");
    CreateHardLinkW(old.c_str(), exe.c_str(), nullptr);
    lpWrite(tmp, "nuovo");
    lpCheck("interrotto prima della rinomina: senza avviso", clean(exe) == -1 && !lpExists(old) && !lpExists(tmp) && lpRead(exe) == "vecchio");
    // Dopo il ripristino exePath() dice il nome che l'exe ha adesso, non quello con cui è partito
    lpClear(dir);
    lpWrite(old, "vecchio");
    lpWrite(tmp, "nuovo");
    lpCheck("ripristino: avvisato", clean(old) == 2);
    lpCheck("ripristino: exePath dice il nome nuovo", exePath() == exe);
    InterlockedExchange(&g_updRestored, 0);
    DestroyWindow(w);
    lpClear(dir);
    RemoveDirectoryW(dir.c_str());
}
static void readsProbe() {
    wchar_t tmp[MAX_PATH], old[MAX_PATH];
    DWORD n = GetTempPathW(MAX_PATH, tmp), oldN = GetEnvironmentVariableW(L"APPDATA", old, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    g_lpDir = std::wstring(tmp, n) + L"z-prova-letture-" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(g_lpDir.c_str(), nullptr);
    CreateDirectoryW((g_lpDir + L"\\" ZF_ID).c_str(), nullptr);
    SetEnvironmentVariableW(L"APPDATA", g_lpDir.c_str());
    lpSettings();
    lpUpdates();
    lpSwap();
    saveFlush();
    lpClear(g_lpDir + L"\\" ZF_ID);
    RemoveDirectoryW((g_lpDir + L"\\" ZF_ID).c_str());
    RemoveDirectoryW(g_lpDir.c_str());
    SetEnvironmentVariableW(L"APPDATA", oldN && oldN < MAX_PATH ? old : nullptr);
}

// --- --prova-misure ---------------------------------------------------------------------------------
static void mpCheck(const char* what, bool ok) { hitchLogCount((std::string("prova misure: ") + what).c_str(), ok ? 1u : 0u, 0); }
// Il suggerimento del campo del filtro: conta le righe che dice l'app, non quelle della vista
static void hintProbe() {
    TableFilterBar b;
    b.fltOne = L"processo";
    b.fltMany = L"processi";
    auto hint = [&](size_t n, bool more) {
        wchar_t t[96];
        return std::wstring(t, tableFilterHint(b, n, more, t, 96));
    };
    mpCheck("suggerimento, tante", hint(290, false) == L"Filtra 290 processi\x2026");
    mpCheck("suggerimento, una", hint(1, false) == L"Filtra 1 processo\x2026");
    mpCheck("suggerimento, lette in parte", hint(1, true) == L"Filtra 1+ processi\x2026");
    mpCheck("suggerimento, nessuna", hint(0, false).empty() && hint(0, true).empty());
    std::wstring longWord(200, L'x');
    b.fltMany = longWord.c_str();
    mpCheck("suggerimento, parola troppo lunga", hint(2, false).size() == 95);
}
// Gli avvisi di una versione nuova: il posto è quello dell'app
static void placeProbe() {
    UpdJob j{ 0, false, false, L"" };
    j.version = L"1.2.0";
    j.err = L"motivo";
    for (const wchar_t* place : { L"dalle opzioni", L"da un altro posto" }) {
        g_updPlace = place;
        const std::wstring at = place, v = ZF_NAME L" 1.2.0";
        j.st = UP_READY;
        mpCheck("avviso, pronto", updNewText(j) == v + L" è pronto: parte subito " + at + L", o al prossimo avvio");
        j.st = UP_ADMIN;
        mpCheck("avviso, serve il consenso", updNewText(j) == v + L" è pronto: si mette " + at + L", con il consenso di amministratore");
        j.st = UP_MANUAL;
        mpCheck("avviso, da scaricare", updNewText(j) == L"C'è " + v + L": si scarica " + at + L" (motivo)");
        j.st = UP_CURRENT;
        mpCheck("avviso, negli altri stati niente", updNewText(j).empty());
    }
}
// Senza finestra: ciò che si è scelto trascinando un bordo riapre con gli stessi pixel (tableEdgeSet,
// edgeText, edgeRead), a ogni scala. Una riga per caso, col numero dei casi sbagliati: 0 se va
static void edgeProbe() {
    const float was = UI.scale;
    for (int pct : { 100, 125, 150, 175, 200, 300 }) {
        UI.scale = pct / 100.0f;
        unsigned colBad = 0, sideBad = 0, againBad = 0;
        for (int w = (int)px(ui::COL_MIN); w <= 1200; w++) {
            TableWin win, back, again;
            for (TableWin* t : { &win, &back, &again }) tableWinInit(kCols, *t);
            auto reopen = [](const TableWin& from, TableWin& to) { // il file scritto e riletto
                std::string d;
                tableColsSettingsText(kCols, from, d, nullptr);
                for (size_t i = 0, e; (e = d.find("\r\n", i)) != std::string::npos; i = e + 2) {
                    size_t eq = d.find('=', i);
                    tableColsSettingsApply(kCols, to, fromUtf8(d.substr(i, eq - i)), fromUtf8(d.substr(eq + 1, e - eq - 1)));
                }
            };
            float shown = tableColSetWidth(win, 1, (float)w, 1e6f);
            reopen(win, back);
            reopen(back, again);
            if (shown != (float)w || px(win.colW[1]) != shown || px(back.colW[1]) != shown) colBad++;
            if (again.colW[1] != back.colW[1]) againBad++;
            if ((float)w < px(ui::SIDE_MIN)) continue;
            UI.sidebar.maxW = 1e6f;
            sidebarWidthSet((float)w);
            std::string d = sidebarSettingsText();
            size_t at = d.find("larghezza=") + 10;
            UI.sidebar.width = 0;
            sidebarSettingsKey(L"barra_laterale_larghezza", fromUtf8(d.substr(at, d.size() - at - 2)));
            if (px(UI.sidebar.width) != (float)w) sideBad++;
        }
        std::string n = "prova misure: " + std::to_string(pct) + "%, ";
        hitchLogCount((n + "colonne sbagliate").c_str(), colBad, 0);
        hitchLogCount((n + "barra laterale sbagliata").c_str(), sideBad, 0);
        hitchLogCount((n + "riscritte diverse").c_str(), againBad, 0);
    }
    // Le misure che nessuno ha trascinato: la predefinita e la minima restano il numero intero di theme.h
    unsigned whole = 0, all = 0;
    for (int pct = 100; pct <= 300; pct += 5) {
        UI.scale = pct / 100.0f;
        for (float v : { ui::COL_MIN, ui::SIDE_MIN, ui::SIDE_W }) if (edgeChosen(px(v)) > v || px(edgeChosen(px(v))) != px(v)) whole++;
        for (int w = 40; w <= 2000; w++) {
            float back = 0;
            edgeRead(fromUtf8(edgeText(edgeChosen((float)w))), 1, ui::COL_MAX, back);
            if (px(back) != (float)w) all++;
        }
    }
    hitchLogCount("prova misure: minima e predefinita, cambiate", whole, 0);
    hitchLogCount("prova misure: da 100% a 300% ogni 5, sbagliate", all, 0);
    UI.scale = 1;
    auto read = [](const wchar_t* t) { float v = 7; edgeRead(t, ui::COL_MIN, ui::COL_MAX, v); return v; };
    mpCheck("il numero intero di una versione di prima", read(L"150") == 150);
    mpCheck("un numero fuori misura o rovinato non vale", read(L"47") == 7 && read(L"4001") == 7 && read(L"abc") == 7 && read(L"") == 7 && read(L"nan") == 7);
    mpCheck("un intero si scrive intero", edgeText(150) == "150" && edgeText(380.3f) == "380.3" && edgeText(100) == "100");
    UI.scale = was;
    UI.sidebar.width = ui::SIDE_W;
}

// --- --prova-dati ------------------------------------------------------------------------------------
// I dati sono di chi sta usando il PC (core/utente.cpp). Un processo per caso, perché chi è si decide una volta: senza
// argomento li lancia tutti, e l'uscita è quanti controlli non vanno. Niente di vero: una cartella temporanea con due
// profili (amministratore, l'account del processo; persona, chi usa il PC) e un'esca dove i collegamenti portano; il
// registro è una chiave che sparisce alla fine, al posto di HKCU, HKLM e HKEY_USERS di questo processo
static const wchar_t* const kDpCases[] = { L"stesso", L"diritti", L"altro", L"prima", L"nessuno", L"negata", L"registro", L"registro-assente", L"spostata",
                                           L"giunzione", L"giunzione-sopra", L"collegamenti", L"lento", L"esca-vuota", L"diritti-giunzione", L"lontano", L"nome", L"nome-ignoto", L"giunzione-pendente",
                                           L"sopra-negata" }; // la cartella dei dati c'è, e in quella sopra non si creano file
static std::string g_dpCase;
static int g_dpBad = 0;
static void dpCheck(const char* what, bool ok) {
    if (!ok) g_dpBad++;
    hitchLogCount(("prova dati: " + g_dpCase + ", " + what).c_str(), ok ? 1u : 0u, 0);
}
static DWORD dpRun(std::wstring cmd) { // senza finestra; l'uscita del programma
    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) return 1000;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1000;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return code;
}
static void dpDeny(const std::wstring& path, bool deny, const std::wstring& sid, const wchar_t* what = L"0x1000ff") {
    PSECURITY_DESCRIPTOR sd = nullptr;
    std::wstring text = deny ? L"D:P(D;;" + std::wstring(what) + L";;;" + sid + L")(A;;FA;;;" + sid + L")" : L"D:P(A;OICI;FA;;;" + sid + L")";
    if (ConvertStringSecurityDescriptorToSecurityDescriptorW(text.c_str(), SDDL_REVISION_1, &sd, nullptr)) {
        SetFileSecurityW(path.c_str(), DACL_SECURITY_INFORMATION, sd);
        LocalFree(sd);
    }
}
static void dpReg(HKEY root, const std::wstring& key, const wchar_t* name, const std::wstring* text, DWORD num) {
    HKEY k;
    if (RegCreateKeyExW(root, key.c_str(), 0, nullptr, REG_OPTION_VOLATILE, KEY_ALL_ACCESS, nullptr, &k, nullptr)) return;
    if (text) RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)text->c_str(), (DWORD)((text->size() + 1) * 2));
    else RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&num, sizeof(num));
    RegCloseKey(k);
}
// Una cartella vuota diventa una giunzione verso to senza spostarla, come può fare un programma senza diritti
static bool dpTurn(const std::wstring& dir, const std::wstring& to) {
    struct { ULONG tag; USHORT len, pad, subOff, subLen, printOff, printLen; wchar_t path[600]; } r = {}; // REPARSE_DATA_BUFFER, che è solo nel DDK
    const std::wstring nt = L"\\??\\" + to;
    r.tag = IO_REPARSE_TAG_MOUNT_POINT;
    r.subLen = (USHORT)(nt.size() * 2);
    r.printOff = (USHORT)(r.subLen + 2);
    r.len = (USHORT)(8 + r.printOff + 2);
    memcpy(r.path, nt.c_str(), r.subLen);
    HANDLE h = CreateFileW(dir.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    DWORD n;
    bool ok = h != INVALID_HANDLE_VALUE && DeviceIoControl(h, 0x000900A4 /* FSCTL_SET_REPARSE_POINT */, &r, r.len + 8u, nullptr, 0, &n, nullptr);
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    return ok;
}
static void dpCase(const std::wstring& which) {
    g_dpCase = toUtf8(which);
    auto is = [&](const wchar_t* n) { return which == n; };
    const bool same = is(L"stesso") || is(L"diritti") || is(L"diritti-giunzione") || is(L"nome"), none = is(L"nessuno") || is(L"nome-ignoto");
    auto junction = [](const std::wstring& at, const std::wstring& to) {
        wchar_t sys[MAX_PATH];
        GetSystemDirectoryW(sys, MAX_PATH);
        return dpRun(std::wstring(sys) + L"\\cmd.exe /d /c mklink /J \"" + at + L"\" \"" + to + L"\"") == 0;
    };
    wchar_t tmp[MAX_PATH], tmpLong[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    GetLongPathNameW(tmp, tmpLong, MAX_PATH);
    const std::wstring root = std::wstring(tmpLong) + L"z-prova-dati-" + std::to_wstring(GetCurrentProcessId());
    const std::wstring admin = root + L"\\amministratore", profile = root + L"\\persona", roam = profile + L"\\AppData\\Roaming", bait = root + L"\\esca";
    const std::wstring his = roam + L"\\" ZF_ID, mine = admin + L"\\" ZF_ID, file = L"\\impostazioni.txt";
    const std::wstring pidTmp = L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp", staged = L"\\" ZF_FILE L".nuovo-1.exe";
    for (const std::wstring& d : { root, admin, mine, profile, profile + L"\\AppData", bait, bait + L"\\" ZF_ID }) CreateDirectoryW(d.c_str(), nullptr);
    if (!is(L"giunzione-sopra")) CreateDirectoryW(roam.c_str(), nullptr);
    const std::string adminText = "dimensione=20\r\n", hisText = "dimensione=16\r\n", baitText = "dimensione=18\r\nsegreto=esca\r\n";
    const std::wstring away = root + L"\\altrove"; // chi usa il PC ha spostato la cartella su un altro disco: con i diritti si segue
    bool moved = true;
    if (is(L"diritti-giunzione")) {
        CreateDirectoryW(away.c_str(), nullptr);
        RemoveDirectoryW(mine.c_str());
        moved = junction(mine, away);
    }
    lpWrite(mine + file, adminText);
    SetEnvironmentVariableW(L"APPDATA", admin.c_str());

    // Il registro finto: il tema dell'amministratore è scuro, quello di chi usa il PC chiaro
    HANDLE tok;
    union { TOKEN_USER u; BYTE b[256]; } who;
    DWORD n;
    OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok);
    GetTokenInformation(tok, TokenUser, &who, sizeof(who), &n);
    CloseHandle(tok);
    LPWSTR s;
    ConvertSidToStringSidW(who.u.User.Sid, &s);
    const std::wstring sid = s, base = L"Software\\z-t-prova\\motore-" + std::to_wstring(GetCurrentProcessId());
    LocalFree(s);
    const std::wstring theme = L"\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
    dpCheck("le variabili del sistema si sciolgono", userExpandSystem(L"%SystemDrive%\\x").find(L'%') == std::wstring::npos);
    HKEY real, over[3] = {};
    RegOpenCurrentUser(KEY_ALL_ACCESS, &real);
    dpReg(real, base + L"\\HKCU" + theme, L"AppsUseLightTheme", nullptr, 0);
    if (!is(L"registro-assente")) dpReg(real, base + L"\\HKU\\" + sid + theme, L"AppsUseLightTheme", nullptr, 1);
    HKEY shut = nullptr; // il registro negato: la chiave si riapre a chi la deve togliere alla fine
    auto shutSet = [&](const std::wstring& text) {
        PSECURITY_DESCRIPTOR sd = nullptr;
        if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(text.c_str(), SDDL_REVISION_1, &sd, nullptr)) return false;
        const bool ok = !RegSetKeySecurity(shut, DACL_SECURITY_INFORMATION, sd);
        LocalFree(sd);
        return ok;
    };
    if (is(L"registro")) {
        RegOpenKeyExW(real, (base + L"\\HKU\\" + sid + theme).c_str(), 0, KEY_ALL_ACCESS, &shut);
        dpCheck("registro negato preparato", shutSet(L"D:P(D;;KR;;;" + sid + L")"));
    }
    std::wstring claimed = is(L"spostata") ? bait : roam;
    dpReg(real, base + L"\\HKU\\" + sid + L"\\Volatile Environment", L"APPDATA", &claimed, 0);
    dpReg(real, base + L"\\HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\ProfileList\\" + sid, L"ProfileImagePath", &profile, 0);
    const wchar_t* const names[] = { L"\\HKCU", L"\\HKU", L"\\HKLM" };
    const HKEY roots[] = { HKEY_CURRENT_USER, HKEY_USERS, HKEY_LOCAL_MACHINE };
    bool fake = true;
    for (int i = 0; i < 3; i++) fake = fake && !RegOpenKeyExW(real, (base + names[i]).c_str(), 0, KEY_ALL_ACCESS, &over[i]) && !RegOverridePredefKey(roots[i], over[i]);
    dpCheck("registro finto", fake);
    if (!fake) { logFlush(); ExitProcess(1); } // con quello vero si scriverebbe nel profilo vero

    // Ciò che si trova chi apre l'app
    const std::wstring his2 = same ? mine : his;
    bool link = moved;
    lpWrite(bait + L"\\" ZF_ID + file, baitText);
    lpWrite(bait + L"\\" ZF_ID + staged, baitText);
    lpWrite(bait + L"\\" ZF_ID L"\\riavvio-1.txt", baitText);
    if (is(L"giunzione") || is(L"esca-vuota")) link = junction(his, is(L"giunzione") ? bait + L"\\" ZF_ID : bait);
    else if (is(L"giunzione-sopra")) link = junction(roam, bait);
    else if (is(L"giunzione-pendente")) link = junction(his, bait + L"\\nuova"); // che non c'è: creare la cartella dei dati la farebbe nascere
    else if (!same && !is(L"prima")) {
        CreateDirectoryW(his.c_str(), nullptr);
        lpWrite(his + file, hisText);
        lpWrite(his + staged, "x");
        lpWrite(his + L"\\riavvio-1.txt", "x");
    }
    dpCheck("preparata", link);
    bool symbolic = false;
    if (is(L"collegamenti")) { // il temporaneo di questo processo è già lì, ed è un secondo nome dell'esca
        dpCheck("collegamento fisico preparato", CreateHardLinkW((his + file + pidTmp).c_str(), (bait + L"\\" ZF_ID + file).c_str(), nullptr) != 0);
        symbolic = CreateSymbolicLinkW((his + L"\\simbolico.txt").c_str(), (bait + L"\\" ZF_ID + file).c_str(), 2 /* SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE */) != 0;
        hitchLogCount("prova dati: collegamenti, collegamento simbolico provato (0: Windows non lo lascia creare)", symbolic, 0);
    }
    if (is(L"negata")) dpDeny(his, true, sid);
    if (is(L"sopra-negata")) {
        dpDeny(roam, true, sid, L"0x2"); // FILE_ADD_FILE
        lpWrite(roam + L"\\x", "x");
        dpCheck("negata preparata", !lpExists(roam + L"\\x"));
    }

    wchar_t name[256] = L"";
    DWORD nameLen = _countof(name);
    GetUserNameW(name, &nameLen);
    g_devUserName = is(L"nome") ? name : L"z-nessuno-con-questo-nome"; // senza il dominio: un altro nome, lo stesso SID
    g_devUser = is(L"stesso") ? DEVU_NO : is(L"nome") || is(L"nome-ignoto") ? DEVU_NAME : same ? DEVU_PLAIN : none ? DEVU_NONE : DEVU_OTHER;
    if (is(L"lento")) g_devUserWait = 700;
    if (is(L"lontano")) g_devUserWait = ui::DATA_WHO_WAIT + 2000;
    dpCheck("tema provvisorio, quello del processo", !dataUserNow() && !themeSystemLight());
    double t0 = nowMs();
    themeStart();
    dpCheck("il tema all'avvio non aspetta", nowMs() - t0 < 100);
    if (is(L"lontano")) { // chiusa subito, con una scrittura in coda e una già partita
        saveDataAsync(L"altro.txt", "prima");
        t0 = nowMs();
        saveFlush();
        InterlockedExchange(&g_updSwap, 0);
        saveFlush(); // un'app può chiamarla due volte (in [z]f la finestra e il main)
        InterlockedExchange(&g_updSwap, 0);
        dpCheck("la chiusura non aspetta il dominio", nowMs() - t0 < ui::DATA_WHO_WAIT + 500 && !dataUserNow());
    }

    // La lettura: di chi usa il PC, o niente
    const bool refused = none || is(L"negata") || is(L"spostata") || is(L"giunzione") || is(L"giunzione-sopra") || is(L"esca-vuota") || is(L"giunzione-pendente");
    lpFresh();
    std::vector<std::wstring> lines;
    dataUser(); // la domanda a Windows non entra nella misura dei tentativi
    t0 = nowMs();
    bool read = settingsRead(lines);
    if (refused && !is(L"negata")) dpCheck("rifiutata subito, senza riprovare", nowMs() - t0 < ui::SAVE_RETRY * (ui::SAVE_TRIES - 1));
    dpCheck("letta solo se si può", read == !refused && (!refused || lines.empty()));
    settingsLoaded(lines, read);
    dpCheck("le impostazioni sono le sue", F.px == (same ? 20 : refused || is(L"prima") ? ui::FONT_PX : 16));
    dpCheck("il tema è il suo", themeSystemLight() == !(same || none || is(L"registro") || is(L"registro-assente")));
    if (none) dpCheck("nessun percorso", zfDataPath(L"x").empty() && dataUser().err == USER_UNKNOWN);

    if (is(L"diritti")) { // dentro la porta il thread non ha i diritti, fuori sì
        auto level = [](bool& on) {
            HANDLE t = nullptr;
            on = OpenThreadToken(GetCurrentThread(), TOKEN_QUERY | TOKEN_DUPLICATE, TRUE, &t) != 0;
            if (!on) return 0ul;
            union { TOKEN_MANDATORY_LABEL l; BYTE b[128]; } il;
            DWORD m = 0, r = 0;
            if (GetTokenInformation(t, TokenIntegrityLevel, &il, sizeof(il), &m)) r = *GetSidSubAuthority(il.l.Label.Sid, 0);
            BOOL adm = TRUE;
            BYTE asid[SECURITY_MAX_SID_SIZE];
            DWORD al = sizeof(asid);
            HANDLE chk = nullptr;
            if (CreateWellKnownSid(WinBuiltinAdministratorsSid, nullptr, asid, &al) && DuplicateToken(t, SecurityIdentification, &chk)) CheckTokenMembership(chk, asid, &adm);
            if (chk) CloseHandle(chk);
            CloseHandle(t);
            return adm ? 0ul : r;
        };
        bool in, out;
        DWORD il;
        { DataIo io(DATA_READ); il = level(in); SetLastError(1234); }
        dpCheck("l'errore di prima resta", GetLastError() == 1234);
        dpCheck("dentro: integrità media, non amministratore", in && il == SECURITY_MANDATORY_MEDIUM_RID);
        level(out);
        dpCheck("fuori: il token del processo", !out);
        {
            DataIo a(DATA_READ);
            { DataIo b(DATA_READ); }
            level(in);
        }
        level(out);
        dpCheck("una porta dentro l'altra: i diritti tornano solo alla fine", in && !out);
    }
    if (is(L"altro")) { // finché è aperta nessuno la sposta
        {
            DataIo io(DATA_WRITE);
            dpCheck("tenuta ferma: non si rinomina", !io.err && !MoveFileW(his.c_str(), (his + L"2").c_str()) && !MoveFileW(roam.c_str(), (roam + L"2").c_str()));
        }
        dpCheck("poi si può", MoveFileW(his.c_str(), (his + L"2").c_str()) && MoveFileW((his + L"2").c_str(), his.c_str()));
    }
    if (is(L"prima")) { // la cartella appena creata è vuota: finché la si tiene non diventa una giunzione
        {
            DataIo io(DATA_WRITE);
            dpCheck("tenuta ferma: non diventa una giunzione", !io.err && !dpTurn(his, bait));
        }
        WIN32_FIND_DATAW fd;
        HANDLE f = FindFirstFileW((his + L"\\*").c_str(), &fd);
        int files = 0;
        if (f != INVALID_HANDLE_VALUE) {
            do files += !(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY); while (FindNextFileW(f, &fd));
            FindClose(f);
        }
        dpCheck("e non ci resta niente", !files);
        dpCheck("poi lo può diventare", dpTurn(his, bait) && RemoveDirectoryW(his.c_str()) && CreateDirectoryW(his.c_str(), nullptr));
    }
    if (is(L"collegamenti")) {
        std::vector<std::wstring> l;
        dpCheck("collegamento fisico da leggere preparato", CreateHardLinkW((his + L"\\fisico.txt").c_str(), (bait + L"\\" ZF_ID + file).c_str(), nullptr) != 0);
        dpCheck("un secondo nome di un altro file non si legge", !readDataLines(L"fisico.txt", l) && GetLastError() == DATA_ELSEWHERE && l.empty());
    }
    if (symbolic) {
        std::vector<std::wstring> l;
        dpCheck("un collegamento simbolico al posto del file non si legge", !readDataLines(L"simbolico.txt", l) && GetLastError() == DATA_ELSEWHERE && l.empty());
    }

    // La scrittura
    F.px = 24;
    std::vector<std::wstring> guards; // rimaste da un PC spento: di un processo finito, e con i nomi che userebbe questo
    if (is(L"altro")) {
        for (const std::wstring& d : { his, roam }) guards.push_back(dataGuardBase(d) + L".999999996-1.tmp");
        for (const std::wstring& g : guards) lpWrite(g, "");
        for (int i = 1; i <= 20; i++) lpWrite(dataGuardBase(his) + L"." + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(i * 2) + L".tmp", "");
    }
    lpSave();
    saveDataAsync(L"altro.txt", "prova");
    if (is(L"altro")) { // le toglie il thread di scrittura, non la chiusura
        for (t0 = nowMs(); nowMs() - t0 < 5000 && (lpExists(guards[0]) || lpExists(guards[1]));) Sleep(10);
        dpCheck("le guardie di un processo finito si tolgono", !lpExists(guards[0]) && !lpExists(guards[1]));
    }
    saveFlush();
    InterlockedExchange(&g_updSwap, 0);
    if (is(L"negata")) dpDeny(his, false, sid);
    const bool wrote = lpRead(his2 + file).find("dimensione=24") != std::string::npos && lpRead(his2 + L"\\altro.txt") == "prova";
    if (refused) dpCheck("non scritta", !wrote && (is(L"negata") || is(L"spostata") ? lpRead(his + file) == hisText : true) && !lpExists(mine + L"\\altro.txt"));
    else dpCheck("scritta da lui", wrote && !lpExists(his2 + file + pidTmp));
    if (!same) dpCheck("quelle dell'amministratore intatte", lpRead(mine + file) == adminText && !lpExists(mine + L"\\altro.txt"));

    // L'exe in attesa, la pulizia, il file del riavvio
    if (is(L"negata")) dpDeny(his, true, sid);
    UpdJob j{ 0, false, false, L"" };
    const uint8_t digest[32] = {};
    bool put = updStage(&j, "exe", digest);
    dpCheck("l'exe in attesa solo da lui", put == !refused && (!put || j.staged == updStagedPath()));
    if (j.hold) CloseHandle(j.hold);
    dataDelete(L"riavvio-1.txt");
    CreateDirectoryW((root + L"\\exe").c_str(), nullptr);
    updCleanRun(std::unique_ptr<UpdClean>(new UpdClean{ nullptr, root + L"\\exe\\x.exe", 0 }));
    if (is(L"negata")) dpDeny(his, false, sid);
    if (!refused) dpCheck("pulizia fatta", !lpExists(his2 + staged) && !lpExists(his2 + L"\\riavvio-1.txt") && !lpExists(j.staged));
    dpCheck("l'esca è intatta", lpRead(bait + L"\\" ZF_ID + file) == baitText && lpRead(bait + L"\\" ZF_ID + staged) == baitText &&
            lpRead(bait + L"\\" ZF_ID L"\\riavvio-1.txt") == baitText && !lpExists(bait + L"\\" ZF_ID L"\\altro.txt") &&
            !lpExists(bait + file) && !lpExists(bait + L"\\nuova") && !lpExists(bait + L"\\altro.txt"));

    if (is(L"sopra-negata")) dpDeny(roam, false, sid);
    for (int i = 0; i < 3; i++) { RegOverridePredefKey(roots[i], nullptr); RegCloseKey(over[i]); }
    if (shut) { shutSet(L"D:(A;;KA;;;" + sid + L")"); RegCloseKey(shut); }
    RegDeleteTreeW(real, base.c_str());
    RegDeleteKeyW(real, base.c_str());
    RegDeleteKeyW(real, L"Software\\z-t-prova"); // solo se vuota
    RegCloseKey(real);
    // I collegamenti prima, senza entrarci: RemoveDirectory toglie la giunzione, non ciò a cui porta
    if (is(L"giunzione") || is(L"esca-vuota") || is(L"giunzione-pendente")) RemoveDirectoryW(his.c_str());
    RemoveDirectoryW((bait + L"\\nuova").c_str()); // se è nata per sbaglio
    if (is(L"giunzione-sopra")) RemoveDirectoryW(roam.c_str());
    if (is(L"diritti-giunzione")) RemoveDirectoryW(mine.c_str());
    for (const std::wstring& d : { mine, away, his, bait + L"\\" ZF_ID, bait, root + L"\\exe" }) { lpClear(d); RemoveDirectoryW(d.c_str()); }
    for (const std::wstring& d : { roam, profile + L"\\AppData", profile, admin, root }) RemoveDirectoryW(d.c_str());
    dpCheck("niente lasciato in giro", !lpExists(root));
}
static int dpAll() {
    int bad = 0;
    for (const wchar_t* c : kDpCases) {
        DWORD r = dpRun(L"\"" + exePath() + L"\" --prova-dati=" + c);
        if (r) hitchLogCount(("prova dati: " + toUtf8(c) + ", controlli che non vanno").c_str(), r, 0);
        bad += (int)r;
    }
    hitchLogCount("prova dati: in tutto, controlli che non vanno", (unsigned)bad, 0);
    return bad;
}

// --- avvio (core/avvio.cpp) -----------------------------------------------------------------------
// --prova-scrittura-vuota (prompt 150): senza cartella dei dati (APPDATA tolta) una scrittura con MergeWrite
// dice comunque l'esito, done(false) senza make; e il registro ha una riga sola per nome finché l'esito non
// cambia (tre fallimenti uguali: una riga; poi una scrittura riuscita e di nuovo un fallimento: la seconda)
static int g_wvMake = 0, g_wvDone = 0, g_wvDoneOk = 0;
static std::string wvMake(bool& write) { g_wvMake++; write = true; return "prova=1\r\n"; }
static void wvDone(bool ok) { g_wvDone++; if (ok) g_wvDoneOk++; }
static const MergeWrite kWvWrite = { wvMake, wvDone };
// Una scrittura che decide di non scrivere (prompt 167): write a false, niente testo
static int g_wvSkip = 0;
static std::string wvSkipMake(bool& write) { g_wvSkip++; write = false; return std::string(); }
static const MergeWrite kWvSkip = { wvSkipMake, wvDone };

// I codici di rete del motore (prompt 167, core/base.h), senza la rete: quelli che dicono «non risponde» da soli,
// i due ambigui, e qualche codice che con la rete non c'entra. Gli sbagliati: 0
static unsigned netCodesWrong() {
    const DWORD yes[] = { ERROR_UNEXP_NET_ERR, ERROR_NETNAME_DELETED, ERROR_SEM_TIMEOUT, ERROR_CONNECTION_UNAVAIL, ERROR_NO_NET_OR_BAD_PATH,
                          ERROR_NO_NETWORK, ERROR_NETWORK_UNREACHABLE, ERROR_HOST_UNREACHABLE, ERROR_CONNECTION_ABORTED, ERROR_NOT_CONNECTED };
    const DWORD amb[] = { ERROR_BAD_NETPATH, ERROR_BAD_NET_NAME };
    const DWORD no[] = { 0, ERROR_FILE_NOT_FOUND, ERROR_PATH_NOT_FOUND, ERROR_ACCESS_DENIED, ERROR_LOGON_FAILURE, ERROR_DIRECTORY };
    unsigned wrong = 0;
    for (DWORD e : yes) wrong += !netErrorCode(e) || netErrorAmbiguous(e);
    for (DWORD e : amb) wrong += netErrorCode(e) || !netErrorAmbiguous(e); // da soli non dicono «non risponde»
    for (DWORD e : no) wrong += netErrorCode(e) || netErrorAmbiguous(e);
    return wrong;
}

// Quante volte compare il testo nel registro (dopo logFlush): la prova conta la differenza tra prima e dopo
static unsigned logCountOf(const char* needle) {
    logFlush();
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    while (n && path[n - 1] != L'\\') n--;
    wcscpy(path + n, ZF_LOG_NAME);
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return 0;
    std::string d;
    LARGE_INTEGER sz;
    if (GetFileSizeEx(f, &sz) && sz.QuadPart < (64 << 20)) {
        d.resize((size_t)sz.QuadPart);
        DWORD got = 0;
        ReadFile(f, &d[0], (DWORD)d.size(), &got, nullptr);
        d.resize(got);
    }
    CloseHandle(f);
    unsigned c = 0;
    for (size_t at = d.find(needle); at != std::string::npos; at = d.find(needle, at + 1)) c++;
    return c;
}

static void writeEmptyProbe() {
    wchar_t tmp[MAX_PATH], old[MAX_PATH];
    DWORD n = GetTempPathW(MAX_PATH, tmp), oldN = GetEnvironmentVariableW(L"APPDATA", old, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    std::wstring dir(tmp, n);
    while (!dir.empty() && dir.back() == L'\\') dir.pop_back();
    std::wstring blocker = dir + L"\\z-prova-vuota.tmp"; // un file dove APPDATA vorrebbe una cartella: la scrittura fallisce con un codice di Windows
    hitchLogCount("prova rete: codici sbagliati", netCodesWrong(), 0);               // 0
    unsigned before = logCountOf("vuoto.txt non scritto");
    SetEnvironmentVariableW(L"APPDATA", nullptr); // zfDataPath vuoto (codice 0)
    for (int i = 0; i < 3; i++) { saveDataAsync(L"vuoto.txt", "x", &kWvWrite); saveFlush(); }
    saveDataAsync(L"vuoto.txt", "x"); saveFlush(); // senza MergeWrite: nessun done da chiamare, e la stessa riga
    hitchLogCount("prova vuota: make", (unsigned)g_wvMake, 0);                       // 0: niente cartella, niente testo
    hitchLogCount("prova vuota: done(false)", (unsigned)(g_wvDone - g_wvDoneOk), 0); // 3
    HANDLE bl = CreateFileW(blocker.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (bl != INVALID_HANDLE_VALUE) CloseHandle(bl);
    SetEnvironmentVariableW(L"APPDATA", blocker.c_str());                            // fallisce con un altro codice: una riga nuova, non due
    for (int i = 0; i < 2; i++) { saveDataAsync(L"vuoto.txt", "x", &kWvWrite); saveFlush(); }
    DeleteFileW(blocker.c_str());
    SetEnvironmentVariableW(L"APPDATA", dir.c_str());                                // la cartella c'è: la scrittura riesce e l'esito torna "buono"
    saveDataAsync(L"vuoto.txt", "x", &kWvWrite); saveFlush();
    hitchLogCount("prova vuota: done(true)", (unsigned)g_wvDoneOk, 0);               // 1
    SetEnvironmentVariableW(L"APPDATA", nullptr);
    saveDataAsync(L"vuoto.txt", "x", &kWvWrite); saveFlush();                        // dopo una scrittura riuscita il fallimento torna a dirsi
    unsigned lines = logCountOf("vuoto.txt non scritto") - before;
    hitchLogCount("prova vuota: righe non scritto", lines, 0);                       // 3: codice 0 (quattro fallimenti), altro codice (due), codice 0 dopo il successo
    // Prompt 167: fallita · saltata · fallita con lo stesso codice. La scrittura saltata (make mette write a false)
    // azzera la riga: il secondo fallimento ha la sua, non sembra che non ci sia stato
    unsigned before2 = logCountOf("vuoto.txt non scritto");
    bl = CreateFileW(blocker.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (bl != INVALID_HANDLE_VALUE) CloseHandle(bl);
    SetEnvironmentVariableW(L"APPDATA", blocker.c_str());
    saveDataAsync(L"vuoto.txt", "x", &kWvWrite); saveFlush();                        // fallita: una riga (il codice di prima era 0)
    saveDataAsync(L"vuoto.txt", "x", &kWvWrite); saveFlush();                        // fallita di nuovo con lo stesso codice: nessuna riga
    hitchLogCount("prova vuota: righe due fallite", logCountOf("vuoto.txt non scritto") - before2, 0); // 1
    SetEnvironmentVariableW(L"APPDATA", dir.c_str());
    saveDataAsync(L"vuoto.txt", "x", &kWvSkip); saveFlush();                         // saltata: azzera la riga
    SetEnvironmentVariableW(L"APPDATA", blocker.c_str());
    saveDataAsync(L"vuoto.txt", "x", &kWvWrite); saveFlush();                        // fallita con lo stesso codice di prima: la sua riga
    DeleteFileW(blocker.c_str());
    hitchLogCount("prova vuota: righe fallita saltata fallita", logCountOf("vuoto.txt non scritto") - before2, 0); // 2
    hitchLogCount("prova vuota: make saltati", (unsigned)g_wvSkip, 0);               // 1: il make della scrittura saltata c'è stato, e nessuna scrittura è partita
    DeleteFileW((dir + L"\\" ZF_ID L"\\vuoto.txt").c_str());
    RemoveDirectoryW((dir + L"\\" ZF_ID).c_str());
    SetEnvironmentVariableW(L"APPDATA", oldN && oldN < MAX_PATH ? old : nullptr);    // com'era
}

// --- --prova-filtro: il campo del filtro come casella (prompt 174) ---------------------------------
// Un passo per frame, con i messaggi alla propria finestra: Ctrl e Maiusc si mettono nella tastiera del
// thread (SetKeyboardState), che GetKeyState legge; i messaggi mandati da fuori non li portano. Ogni caso
// scrive «prova filtro: …», 1 se va come deve. Gli appunti sono finti (in testa al file): quelli di chi
// usa il PC non si toccano
static bool g_fltProbe = false;

// Il campo del filtro molto stretto e con un menu aperto sopra: su copie della barra e dello stato, con la
// larghezza voluta scelta qui. Si ridisegna più volte sopra la barra: la prova chiude comunque
static void filterDrawProbe() {
    auto ok = [](const char* what, bool v) { hitchLog(what, v ? 1u : 0u, 0); };
    float y0 = M.footY - UI.statusH, fh = UI.statusH - px(ui::GAP_XS) * 2;
    TableState st = M;
    st.filter = L"abc";
    // away: il richiamo appKeysElsewhere dice che i tasti vanno altrove per il campo disegnato (1) o per un altro (2)
    auto draw = [&](float want, bool focus, int away = 0) {
        TableFilterBar b = M;
        b.fltWant = want;
        b.fltFocus = focus;
        tableFilterSync(b, st);
        g_fltAway = away == 1 ? &b : away == 2 ? static_cast<const TableFilterBar*>(&M) : nullptr;
        tableFilterBarDraw(b, st, M, st.view.size(), M.listR, y0, 0, true, false);
        g_fltAway = nullptr;
        return b;
    };
    // La più stretta con la × e un'altezza di testo, contando il margine della casella (il testo più stretto)
    float need = ceilf(M.nameX - M.fltX + fh + px(ui::FIELD_PAD) + (float)F.lineH);
    TableFilterBar w = draw(need, false), n = draw(need - 1, false), tiny = draw(fh * ui::FILTER_MIN, false);
    ok("prova filtro: stretto con posto per il testo, la × c'è", w.fltClearW == fh);
    ok("prova filtro: un pixel meno, la × sparisce", n.fltW == need - 1 && n.fltClearW == 0);
    ok("prova filtro: al minimo del campo la × non c'è", tiny.fltW > 0 && tiny.fltClearW == 0);
    // Il suggerimento conta le righe dell'app, non quelle della vista (che qui ci sono): zero, nessun testo
    st.filter.clear();
    auto hintQuads = [&](size_t count) {
        TableFilterBar b = M;
        b.fltFocus = false;
        const int from = G.base + G.nq;
        tableFilterBarDraw(b, st, M, count, M.listR, y0, 0, true, false);
        return G.base + G.nq - from;
    };
    ok("prova filtro: il suggerimento conta le righe che dice l'app", !st.view.empty() && hintQuads(5) > hintQuads(0) && hintQuads(290) == hintQuads(5) + 2);
    st.filter.clear(); // il tooltip c'è anche a campo vuoto: nomina la × solo se ci starebbe
    ok("prova filtro: vuoto, posto per la × solo se ci starebbe", draw(need, false).fltClearFits && !draw(need - 1, false).fltClearFits);
    st.filter = L"abc";
    ok("prova filtro: senza × il posto della × non cancella",
       !tableFilterClearAt(tiny, (int)(tiny.fltX + tiny.fltW - 4), (int)(tiny.fltY + tiny.fltH * 0.5f)));
    TableFilterBar c = draw(need, true);
    ok("prova filtro: con la × la casella lascia un'altezza di testo",
       c.fltClearW == fh && c.fltField.bx + c.fltField.bw - px(ui::FIELD_PAD) - M.nameX >= (float)F.lineH);
    TableFilterBar f = draw(need - 1, true);
    ok("prova filtro: senza × la casella arriva in fondo al campo", fabsf(f.fltField.bx + f.fltField.bw - (f.fltX + f.fltW)) < 0.5f);

    // I messaggi di fuoco al motore, come quelli veri. La finestra delle prove non è mai stata attivata; una
    // lanciata in primo piano può aver perso la tastiera: qui si parte sempre con la tastiera
    auto focus = [](UINT m) { LRESULT r; uiWndProc(UI.hwnd, m, 0, 0, &r); };
    focus(WM_SETFOCUS);

    // I quad di un disegno: con il menu aperto, con i tasti altrove o con la finestra senza tastiera, in meno
    // solo il cursore (la casella, o la linea dopo il testo). «Senza filtro tutto uguale» e «per un altro campo»
    // sono guardie: passano anche senza la regola, e falliscono se toglie più del cursore o lo toglie al campo
    // sbagliato. Guardia anche «tornata la tastiera, il cursore torna»: fallisce se WM_SETFOCUS non lo ridà
    auto quads = [&](bool focus, const std::wstring& text, bool menu, int away = 0) {
        st.filter = text;
        bool was = UI.menu.open;
        UI.menu.open = menu;
        uint32_t q = G.base + G.nq;
        draw(M.fltWant, focus, away);
        UI.menu.open = was;
        return (int)(G.base + G.nq - q);
    };
    ok("prova filtro: menu aperto, la casella non ha il cursore", quads(true, L"abc", true) == quads(true, L"abc", false) - 1);
    ok("prova filtro: menu aperto, senza fuoco niente linea dopo il testo", quads(false, L"abc", true) == quads(false, L"abc", false) - 1);
    ok("prova filtro: menu aperto, senza filtro tutto uguale", quads(false, L"", true) == quads(false, L"", false));
    ok("prova filtro: tasti altrove, la casella non ha il cursore", quads(true, L"abc", false, 1) == quads(true, L"abc", false) - 1);
    ok("prova filtro: tasti altrove, senza fuoco niente linea dopo il testo", quads(false, L"abc", false, 1) == quads(false, L"abc", false) - 1);
    ok("prova filtro: tasti altrove, senza filtro tutto uguale", quads(false, L"", false, 1) == quads(false, L"", false));
    ok("prova filtro: tasti altrove per un altro campo, il cursore resta",
       quads(true, L"abc", false, 2) == quads(true, L"abc", false) && quads(false, L"abc", false, 2) == quads(false, L"abc", false));
    { // il caso vero del programma minimo: il menu a comparsa aperto
        int plain = quads(true, L"abc", false);
        InterlockedExchange(&g_popupLive, 1);
        int away = quads(true, L"abc", false);
        InterlockedExchange(&g_popupLive, 0);
        ok("prova filtro: col menu a comparsa aperto niente cursore", away == plain - 1);
    }
    // Le altre caselle (rinomina, ricerca, «Vai a», nome del profilo, menu) passano da drawField col cursore
    // predefinito
    auto boxQuads = [&] {
        TextField t;
        t.set(L"abc", 3, 3);
        uint32_t q = G.base + G.nq;
        drawField(t, M.fltX, y0, px(ui::FILTER_W), fh);
        return (int)(G.base + G.nq - q);
    };
    { // un'altra applicazione davanti: la finestra ha perso la tastiera
        int field = quads(true, L"abc", false), list = quads(false, L"abc", false), empty = quads(false, L"", false);
        int box = boxQuads();
        UI.dirty = false;
        focus(WM_KILLFOCUS);
        ok("prova filtro: persa la tastiera della finestra, si ridisegna", UI.dirty);
        ok("prova filtro: finestra senza tastiera, la casella non ha il cursore", quads(true, L"abc", false) == field - 1);
        ok("prova filtro: finestra senza tastiera, senza fuoco niente linea dopo il testo", quads(false, L"abc", false) == list - 1);
        ok("prova filtro: finestra senza tastiera, senza filtro tutto uguale", quads(false, L"", false) == empty);
        ok("prova filtro: finestra senza tastiera, nemmeno le altre caselle hanno il cursore", boxQuads() == box - 1);
        UI.dirty = false;
        focus(WM_SETFOCUS);
        ok("prova filtro: tornata la tastiera, si ridisegna", UI.dirty);
        ok("prova filtro: tornata la tastiera, il cursore torna",
           quads(true, L"abc", false) == field && quads(false, L"abc", false) == list && boxQuads() == box);
    }

    // Il tooltip nomina la × solo se il campo la mostra
    auto howTo = [&](bool cross, const wchar_t* keys) {
        tableTipFilter(st, L"x", keys, nullptr, cross);
        std::wstring s = T.rows.empty() || T.rows.back().first != L"Togli il filtro" ? std::wstring() : T.rows.back().second;
        T.rows.clear();
        return s;
    };
    // «Clic per modificare il testo» è del motore (209): una riga sua dopo il suggerimento, una volta sola
    auto clickRows = [&] {
        tableTipFilter(st, L"x", L"Esc", nullptr, true);
        int n = 0, at = -1;
        for (size_t i = 0; i < T.rows.size(); i++)
            if (T.rows[i].first.empty() && T.rows[i].second == L"Clic per modificare il testo") { n++; at = (int)i; }
        bool after = at == 1 && T.rows[0].second == L"x"; // dopo il suggerimento, prima del come si toglie
        T.rows.clear();
        return n == 1 && after;
    };
    ok("prova filtro: tooltip, la riga «Clic per modificare il testo» c'è una volta, dopo il suggerimento", clickRows());
    ok("prova filtro: tooltip con la ×", howTo(true, L"Esc") == L"Esc \x00B7 \x00D7");
    ok("prova filtro: tooltip senza la ×", howTo(false, L"Esc") == L"Esc");
    ok("prova filtro: tooltip senza × né tasti, nessuna riga", howTo(false, L"").empty());
}

static void probeKey(WPARAM vk, int mods) {
    BYTE ks[256] = {}, was[256] = {};
    GetKeyboardState(was);
    memcpy(ks, was, sizeof(ks));
    ks[VK_CONTROL] = mods & KC ? 0x80 : 0;
    ks[VK_SHIFT] = mods & KS ? 0x80 : 0;
    ks[VK_MENU] = 0;
    SetKeyboardState(ks);
    SendMessageW(UI.hwnd, WM_KEYDOWN, vk, 1);
    SetKeyboardState(was);
}
static void probeChars(const wchar_t* s) {
    for (; *s; s++) SendMessageW(UI.hwnd, WM_CHAR, (WPARAM)*s, 1);
}
static void probeClick(float x, float y, bool dbl) {
    LPARAM p = MAKELPARAM((int)x, (int)y);
    SendMessageW(UI.hwnd, dbl ? WM_LBUTTONDBLCLK : WM_LBUTTONDOWN, MK_LBUTTON, p);
    SendMessageW(UI.hwnd, WM_LBUTTONUP, 0, p);
}
// Il campo del filtro dell'ultimo frame: in fondo al testo (prima della ×), la ×
static float probeFieldY() { return M.fltY + M.fltH * 0.5f; }
static void probeClickFieldEnd() { probeClick(M.fltX + M.fltW - M.fltClearW - 6, probeFieldY(), false); }

// Il testo degli appunti della prova (finti: g_fakeClipData, in testa al file)
static std::wstring probeClip() {
    miniOpenClipboard(UI.hwnd);
    const wchar_t* p = g_fakeClipData ? (const wchar_t*)GlobalLock(g_fakeClipData) : nullptr;
    std::wstring t = p ? p : L"";
    if (p) GlobalUnlock(g_fakeClipData);
    miniCloseClipboard();
    return t;
}

// La generazione dell'ultimo Taglia della casella del filtro (ClipSet::gen), che l'esito finto deve portare
static LONG probeCutGen() { return M.fltField.cutGen; }

// Un passo per volta; false: finita. Un passo che aspetta gli appunti (che passano da un thread) resta
// fermo finché ci sono o scade
static bool filterProbeStep() {
    static int step = 0, sel0 = 0;
    static float xCross = 0; // dove stava la × del filtro
    static double waitFrom = 0;
    auto ok = [](const char* what, bool v) { hitchLog(what, v ? 1u : 0u, 0); };
    // true: la condizione c'è o è scaduta (3 s); false: si riprova al frame dopo
    auto ready = [](bool v) {
        if (!waitFrom) waitFrom = nowMs();
        if (!v && nowMs() - waitFrom < 3000) return false;
        waitFrom = 0;
        return true;
    };
    switch (step) {
    case 0: // dalla lista: scrivere filtra, le frecce muovono le righe
        probeChars(L"1");
        ok("prova filtro: scritto dalla lista", M.filter == L"1");
        sel0 = M.sel;
        probeKey(VK_DOWN, 0); probeKey(VK_DOWN, 0); probeKey(VK_UP, 0);
        ok("prova filtro: dalla lista le frecce muovono le righe", M.sel == sel0 + 1);
        probeKey(VK_END, 0);
        ok("prova filtro: dalla lista Fine va all'ultima", M.sel == (int)M.view.size() - 1);
        probeKey(VK_HOME, 0);
        probeChars(L"2");
        break;
    case 1: // il clic dà il cursore alla casella
        probeClickFieldEnd();
        probeKey(VK_LEFT, 0);
        probeChars(L"0");
        ok("prova filtro: dopo il clic il cursore si sposta", M.filter == L"102");
        probeKey(VK_HOME, 0); probeKey(VK_DELETE, 0);
        ok("prova filtro: Home e Canc", M.filter == L"02");
        ok("prova filtro: Canc nella casella non chiede di eliminare", !confirmOn());
        probeKey(VK_END, 0); probeKey(VK_LEFT, KS); probeChars(L"5");
        ok("prova filtro: Maiusc+Sinistra seleziona e si scrive sopra", M.filter == L"05");
        break;
    case 2:
        probeKey('A', KC); probeKey('C', KC);
        break;
    case 3:
        if (!ready(probeClip() == L"05")) return true;
        ok("prova filtro: Ctrl+C copia", probeClip() == L"05");
        probeKey(VK_END, 0); probeKey(VK_LEFT, 0);
        probeKey('V', KC);
        break;
    case 4:
        if (!ready(M.filter == L"0055")) return true;
        ok("prova filtro: Ctrl+V incolla nel mezzo", M.filter == L"0055");
        probeKey('A', KC); probeKey('X', KC);
        ok("prova filtro: Ctrl+X taglia", M.filter.empty());
        break;
    case 5: {
        if (!ready(probeClip() == L"0055")) return true;
        ok("prova filtro: il taglio è negli appunti", probeClip() == L"0055");
        probeKey('A', KC); probeChars(L"1");
        sel0 = M.sel;
        probeKey(VK_DOWN, 0);
        ok("prova filtro: con il fuoco Giù muove la lista", M.sel == sel0 + 1 && M.filter == L"1");
        probeKey(VK_NEXT, 0);
        ok("prova filtro: con il fuoco PagGiù muove la lista", M.sel > sel0 + 1);
        probeKey(VK_PRIOR, 0); probeKey(VK_UP, 0);
        ok("prova filtro: con il fuoco PagSu e Su muovono la lista", M.sel == 0);
        M.note.text.clear();
        probeKey(VK_RETURN, 0);
        ok("prova filtro: con il fuoco Invio va alla lista", !M.note.text.compare(0, 5, L"Invio"));
        probeChars(L"2");
        ok("prova filtro: dopo Invio la casella scrive ancora", M.filter == L"12");
        probeKey('M', KC);
        ok("prova filtro: Ctrl+M passa all'app", UI.menu.open);
        menuClose();
        probeKey(VK_ESCAPE, 0);
        ok("prova filtro: Esc vuota", M.filter.empty());
        probeChars(L"1"); probeKey(VK_LEFT, 0); probeChars(L"2");
        ok("prova filtro: dopo Esc la tastiera è della lista", M.filter == L"12");
        probeKey(VK_BACK, 0);
        ok("prova filtro: dalla lista Backspace toglie", M.filter == L"1");
        break;
    }
    case 6: // il clic altrove toglie il fuoco
        probeClickFieldEnd();
        probeClick(M.nameX, M.listTop + UI.rowH * 1.5f, false);
        probeKey(VK_LEFT, 0); probeChars(L"4");
        ok("prova filtro: il clic su una riga toglie il fuoco", M.filter == L"14");
        probeClickFieldEnd();
        break;
    case 7: // la × con il fuoco: vuota e il fuoco resta
        probeClick(M.fltX + M.fltW - M.fltClearW * 0.5f, probeFieldY(), false);
        ok("prova filtro: la × vuota", M.filter.empty());
        probeChars(L"7"); probeKey(VK_LEFT, 0); probeChars(L"8");
        ok("prova filtro: dopo la × il fuoco resta", M.filter == L"87");
        probeKey(VK_END, 0);
        M.filter = L"abc"; viewRebuild(); // il filtro cambiato dall'app: la casella lo segue
        probeChars(L"d");
        ok("prova filtro: il filtro cambiato da fuori", M.filter == L"abcd");
        M.filter = L"ab cd"; viewRebuild();
        break;
    case 8: // trascinare seleziona, il doppio clic la parola
        probeClickFieldEnd();
        SendMessageW(UI.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM((int)M.nameX, (int)probeFieldY()));
        SendMessageW(UI.hwnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM((int)(M.fltX + M.fltW - M.fltClearW - 6), (int)probeFieldY()));
        SendMessageW(UI.hwnd, WM_LBUTTONUP, 0, MAKELPARAM((int)(M.fltX + M.fltW - M.fltClearW - 6), (int)probeFieldY()));
        probeChars(L"9");
        ok("prova filtro: trascinando si seleziona", M.filter == L"9");
        M.filter = L"ab cd"; viewRebuild();
        break;
    case 9: {
        float x = M.nameX + (float)textWidth(L"ab c", 4);
        probeClick(x, probeFieldY(), false);
        probeClick(x, probeFieldY(), true);
        probeChars(L"x");
        ok("prova filtro: il doppio clic seleziona la parola", M.filter == L"ab x");
        probeKey(VK_ESCAPE, 0);
        break;
    }
    case 10: // un doppio clic sulla ×, senza il fuoco: prima il filtro e un frame che disegni la ×
        M.filter = L"abc"; viewRebuild();
        break;
    case 11:
        xCross = M.fltX + M.fltW - M.fltClearW * 0.5f;
        probeClick(xCross, probeFieldY(), false);
        break;
    case 12: // il secondo clic dopo il frame che ha tolto la ×
        probeClick(xCross, probeFieldY(), true);
        ok("prova filtro: il doppio clic sulla × non dà il fuoco", M.filter.empty() && !M.fltFocus);
        break;
    case 13: // il tasto destro a metà di una selezione non la interrompe
        probeClickFieldEnd();
        SendMessageW(UI.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM((int)M.nameX, (int)probeFieldY()));
        SendMessageW(UI.hwnd, WM_RBUTTONDOWN, MK_LBUTTON | MK_RBUTTON, MAKELPARAM((int)M.nameX, (int)M.listTop));
        ok("prova filtro: il destro non interrompe la selezione", M.fltDrag && M.fltFocus);
        SendMessageW(UI.hwnd, WM_LBUTTONUP, 0, MAKELPARAM((int)M.nameX, (int)probeFieldY()));
        break;
    case 14: // domanda e clic nello stesso passo: tra un frame e l'altro il mouse finto, uscito, la annulla
        tableFilterFocus(M, M);
        M.scrollY = M.scrollTarget = 0; // la prima riga in cima, ferma
        M.note.text.clear();
        confirmSet((int)M.view[0]);
        probeClick(M.nameEnd - 4, M.listTop + UI.rowH * 0.5f, false);
        ok("prova filtro: il clic sulla domanda elimina", M.note.text.find(L"eliminata") != std::wstring::npos);
        ok("prova filtro: il clic sulla conferma toglie il fuoco", !M.fltFocus);
        break;
    case 15: { // il pannello F12 sopra il campo (finto, fino al frame dopo): il clic non gli arriva
        tableFilterFocus(M, M);
        UI.statsX = 0; UI.statsY = 0; UI.statsW = 100000; UI.statsH = 100000;
        probeClick(M.nameX, M.listTop + UI.rowH * 1.5f, false);
        ok("prova filtro: il clic sul pannello F12 toglie il fuoco", !M.fltFocus);
        probeClickFieldEnd();
        ok("prova filtro: sotto il pannello F12 il campo non si clicca", !M.fltFocus);
        tableFilterFocus(M, M);
        SendMessageW(UI.hwnd, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM((int)M.nameX, (int)probeFieldY()));
        ok("prova filtro: anche il destro sul pannello F12 toglie il fuoco", !M.fltFocus);
        UI.statsW = 0;
        break;
    }
    case 16: // un carattere fuori dal piano base (due WM_CHAR): Backspace, frecce e Canc non lo spezzano
        M.filter.clear(); viewRebuild();
        tableFilterFocus(M, M);
        probeChars(L"a\xD83D\xDE00");
        probeKey(VK_BACK, 0);
        ok("prova filtro: Backspace toglie un'emoji intera", M.filter == L"a");
        probeChars(L"\xD83D\xDE00");
        probeKey(VK_LEFT, 0); probeChars(L"b");
        ok("prova filtro: le frecce non si fermano dentro un'emoji", M.filter == L"ab\xD83D\xDE00");
        probeKey(VK_DELETE, 0);
        ok("prova filtro: Canc toglie un'emoji intera", M.filter == L"ab");
        probeKey(VK_HOME, 0); probeChars(L"\xD83D\xDE00"); probeKey(VK_HOME, 0); probeKey(VK_RIGHT, 0); probeChars(L"c");
        ok("prova filtro: Destra salta un'emoji intera", M.filter == L"\xD83D\xDE00" L"cab");
        { // il punto del clic: il mezzo è quello dell'emoji intera, non della sua metà spaiata
            const wchar_t* t = L"a\xD83D\xDE00";
            M.fltField.set(t, 0, 0);
            float a = (float)textWidth(t, 1), e = (float)textWidth(t, 3) - a, x = M.fltField.ox + a;
            ok("prova filtro: il clic a sinistra del mezzo di un'emoji va prima", M.fltField.indexAt((int)(x + e * 0.4f)) == 1);
            ok("prova filtro: il clic a destra del mezzo di un'emoji va dopo", M.fltField.indexAt((int)(x + e * 0.6f)) == 3);
        }
        tableFilterBlur(M);
        M.filter = L"a\xD83D\xDE00"; viewRebuild();
        probeKey(VK_BACK, 0);
        ok("prova filtro: dalla lista Backspace toglie un'emoji intera", M.filter == L"a");
        break;
    case 17: { // un Taglia che gli appunti non prendono: il testo torna dov'era
        M.filter = L"xz"; viewRebuild();
        tableFilterFocus(M, M);
        ClipSet c{ UI.hwnd, L"y", nullptr, L"" };
        c.target = &M.fltField;
        c.at = 1;
        c.after = L"xz";
        c.gen = M.fltField.cutGen = 7; // un taglio a mano: la generazione che la casella si ricorda e quella dell'esito
        ok("prova filtro: il taglio non riuscito torna", tableFilterClipRestore(M, M, c) && M.filter == L"xyz");
        break;
    }
    case 18: // il testo di Ctrl+V che arriva tardi: il testo lo si dà a mano, quello del thread si scarta poi
        M.filter = L"ab"; viewRebuild();
        tableFilterFocus(M, M);
        probeKey('V', KC);
        ok("prova filtro: l'incolla chiesto arriva", tableFilterPaste(M, M, &M.fltField, L"c") && M.filter == L"abc");
        probeKey('V', KC);
        tableFilterBlur(M);
        tableFilterFocus(M, M);
        ok("prova filtro: chiesto prima di perdere la tastiera non arriva", !tableFilterPaste(M, M, &M.fltField, L"d") && M.filter == L"abc");
        probeKey('V', KC);
        M.filter = L"ef"; viewRebuild();
        ok("prova filtro: chiesto per un filtro di prima non arriva", !tableFilterPaste(M, M, &M.fltField, L"d") && M.filter == L"ef");
        g_clipGen = 0; // le richieste vere di questo passo non valgono più
        break;
    case 19: // il campo molto stretto e il menu aperto sopra, nel frame dopo (filterDrawProbe)
        tableFilterBlur(M);
        M.filter.clear(); viewRebuild();
        g_fltDrawProbe = true;
        break;
    case 20: { // «Elimina la riga» dal menu con l'Invio, il mouse fermo sul pannello: la domanda resta
        M.sel = 0;
        int x = (int)(M.listR + px(ui::FILTER_W) * 0.25f), y = (int)(M.listTop + px(ui::GAP_L));
        SendMessageW(UI.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        menuOpenAt((float)x, (float)y, false);
        for (int i = 0; i < (int)UI.menu.items.size(); i++) if (UI.menu.items[i].id == CMD_DELETE) UI.menu.hot = i;
        SendMessageW(UI.hwnd, WM_KEYDOWN, VK_RETURN, 1);
        ok("prova filtro: dall'Invio sul menu la conferma resta", !UI.menu.open && confirmOn());
        confirmCancel();
        break;
    }
    case 21: // i tasti vanno altrove (appKeysElsewhere) per il campo vero: il frame dopo lo disegna così
        M.filter.clear(); viewRebuild();
        tableFilterFocus(M, M);
        g_fltAway = &M;
        break;
    case 22: // guardie: disegnato senza cursore, il campo tiene la tastiera (falliscono se la regola gliela toglie)
        ok("prova filtro: tasti altrove, la tastiera resta del campo", M.fltW > 0 && M.fltFocus);
        probeChars(L"3");
        ok("prova filtro: tasti altrove, i tasti vanno ancora al campo", M.fltFocus && M.filter == L"3");
        g_fltAway = nullptr;
        tableFilterBlur(M);
        break;
    case 23: { // persa e ripresa la tastiera della finestra, con i messaggi veri (anche all'app)
        M.filter.clear(); viewRebuild();
        tableFilterFocus(M, M);
        // I messaggi di fuoco sono mandati, non in coda: col ciclo fermo in GetMessageW il frame si disegna
        // solo se resta un messaggio che lo sveglia. La coda si svuota prima, eseguendo ciò che c'è
        auto wakes = [](UINT m) {
            MSG q;
            while (PeekMessageW(&q, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&q);
            SendMessageW(UI.hwnd, m, 0, 0);
            bool found = false;
            while (PeekMessageW(&q, nullptr, 0, 0, PM_REMOVE)) {
                if (q.hwnd == UI.hwnd && q.message == WM_NULL) found = true;
                DispatchMessageW(&q);
            }
            return found;
        };
        ok("prova filtro: persa la tastiera della finestra, il ciclo si sveglia", wakes(WM_KILLFOCUS));
        ok("prova filtro: tornata la tastiera della finestra, il ciclo si sveglia", wakes(WM_SETFOCUS));
        probeChars(L"3");
        ok("prova filtro: tornata la tastiera della finestra, i tasti vanno al campo", M.fltFocus && M.filter == L"3"); // guardia
        tableFilterBlur(M);
        break;
    }
    case 24: { // un Taglia che gli appunti non prendono torna solo nel filtro e nella casella da cui è uscito (209)
        // Il taglio vero (Ctrl+X) e l'esito finto «non riuscito» con la sua generazione: quella dell'ultimo taglio della casella
        auto cut = [&](ClipSet& c) {
            M.filter = L"xyz"; viewRebuild();
            tableFilterFocus(M, M);
            M.fltField.set(L"xyz", 2, 1); // «y» scelta
            probeKey('X', KC);
            c = ClipSet{ UI.hwnd, L"y", nullptr, L"" };
            c.target = &M.fltField;
            c.at = 1;
            c.after = L"xz";
            c.gen = probeCutGen();
            return M.filter == L"xz";
        };
        ClipSet c;
        bool a = cut(c) && tableFilterClipRestore(M, M, c) && M.filter == L"xyz";
        ok("prova filtro: il taglio non riuscito torna nel suo filtro", a);
        bool b = cut(c);
        tableFilterBlur(M); // la tastiera va via e un clic la riporta sul campo (un'altra scheda, un'altra cartella)
        ok("prova filtro: la tastiera persa toglie il segno del taglio", M.fltField.cutGen == 0);
        tableFilterFocus(M, M);
        ok("prova filtro: il taglio non torna se la casella ha perso la tastiera", b && !tableFilterClipRestore(M, M, c) && M.filter == L"xz");
        bool d = cut(c);
        M.filter = L"q"; // il filtro cambiato da fuori (scheda, cartella) e poi tornato uguale
        tableFilterSync(M, M);
        M.filter = L"xz";
        tableFilterSync(M, M);
        ok("prova filtro: il taglio non torna se il filtro è cambiato da fuori", d && !tableFilterClipRestore(M, M, c) && M.filter == L"xz");
        bool e = cut(c);
        tableFilterForget(M); // l'app lo dice quando cambia cartella con lo stesso testo e la stessa tastiera
        ok("prova filtro: il taglio non torna se l'app ha cambiato cartella", e && !tableFilterClipRestore(M, M, c) && M.filter == L"xz");
        tableFilterBlur(M);
        M.filter.clear(); viewRebuild();
        // Ctrl+V con gli appunti occupati nella casella di un menu con ricerca: il testo è vuoto, e la selezione resta
        {
            PopupMenu& pm = UI.menu;
            bool wasOpen = pm.open, wasSearching = pm.searching;
            pm.open = pm.searching = true;
            pm.field.set(L"abc", 0, 3); // tutto selezionato
            menuInsert(L"");
            ok("prova filtro: Ctrl+V senza testo nel menu non toglie la selezione", pm.field.text == L"abc");
            pm.field.set(L"", 0, 0);
            pm.open = wasOpen;
            pm.searching = wasSearching;
        }
        break;
    }
    case 25: // Ctrl+V con gli appunti occupati da un altro programma: il testo non arriva e l'avviso lo dice (209)
        M.filter = L"abc"; viewRebuild(); // un filtro che si vede cambiare, se il testo arrivasse
        tableFilterFocus(M, M);
        M.note.text.clear();
        g_fakeClipBusy = true;
        probeKey('V', KC);
        break;
    case 26:
        if (!ready(!M.note.text.empty())) return true; // il thread riprova per CLIP_WAIT_MAX, poi l'esito torna alla finestra
        g_fakeClipBusy = false;
        ok("prova filtro: gli appunti occupati, Ctrl+V dà l'avviso", M.note.text.compare(0, 21, L"Impossibile incollare") == 0 && !M.note.info);
        ok("prova filtro: gli appunti occupati, il filtro resta com'era", M.filter == L"abc");
        ok("prova filtro: gli appunti occupati, l'avviso dice il codice di Windows",
           M.note.text.find(L"(codice " + std::to_wstring(ERROR_ACCESS_DENIED) + L")") != std::wstring::npos);
        tableFilterBlur(M);
        M.note.text.clear();
        M.filter.clear(); viewRebuild();
        break;
    default:
        ok("prova filtro: finita", true);
        return false;
    }
    step++;
    return true;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    bool writeEmpty = false, wordRows = false; // --prova-scrittura-vuota, --parola
    bool readsRun = false; // --prova-letture (prompt 235)
    bool edgeRun = false;  // --prova-misure
    bool dataAll = false;  // --prova-dati, --prova-dati=<caso>
    std::wstring dataCase;
    bool colProbe = false; // --prova-colonne
    bool probe = false, light = false, noSide = false, writeProbe = false, popupProbe = false, soloPopup = false, noticeProbe = false;
    int menuProbe = 0; // --prova-menu=N: il menu con ricerca di N voci, un tasto per frame
    bool updProbe = false, updAsked = false; // --prova-aggiorna
    bool swapProbe = false; // --prova-scambio (prompt 156)
    int swapStep = 0;
    double swapAt = 0;
    bool cleanProbe = false; // --prova-pulizia
    bool updAdmin = false, updAdminAsked = false; // --prova-admin (con --prova-aggiorna): se l'exe è in una cartella protetta (stato 6), lo scambio con il consenso, senza riavvio
    bool tipProbe = false, textProbe = false, animProbe = false; // --prova-tooltip, --prova-testi, --prova-animazione
    bool iconProbe = false; // --prova-icone-menu
    double iconFrom = 0;
    bool trayWin = false, trayWinProbe = false, traySolo = false, traySecond = false, trayClose = false, trayMutexProbe = false; // --icona, --prova-icona, --solo-icona (con --secondo), --chiudi-icona, --prova-icona-mutex
    int soloX = 120, soloY = 120; // --solo-popup=x,y[,k]
    bool soloKey = false;         // k = 1: aperto dalla tastiera (Invio o il tasto Menu sull'icona)
    for (int i = 1; __wargv && i < __argc; i++) {
        if (!wcscmp(__wargv[i], L"--icona")) trayWin = true;
        if (!wcscmp(__wargv[i], L"--prova-icona")) trayWin = trayWinProbe = true;
        if (!wcscmp(__wargv[i], L"--solo-icona")) traySolo = true;
        if (!wcscmp(__wargv[i], L"--secondo")) traySecond = true;
        if (!wcscmp(__wargv[i], L"--chiudi-icona")) trayClose = true;
        if (!wcscmp(__wargv[i], L"--prova-icona-mutex")) trayMutexProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-aggiorna")) updProbe = g_noticeFile = true;
        if (!wcscmp(__wargv[i], L"--prova-admin")) updAdmin = true;
        if (!wcscmp(__wargv[i], L"--prova-pulizia")) cleanProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-scambio")) swapProbe = true;
        if (!wcsncmp(__wargv[i], L"--aggiorna-da=", 14)) U.base = __wargv[i] + 14; // come in [z]f: un server di prova o una cartella
        if (!wcscmp(__wargv[i], L"--prova-popup")) popupProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-tooltip")) tipProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-testi")) textProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-animazione")) animProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-icone-menu")) iconProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-filtro")) g_fltProbe = g_fakeClip = true;
        if (!wcscmp(__wargv[i], L"--parola")) wordRows = true; // la parola del conteggio dell'app: "riga", "righe"
        if (!wcscmp(__wargv[i], L"--colonne-nascoste")) kCols.hideUnfit = true;
        if (!wcscmp(__wargv[i], L"--prova-colonne")) colProbe = true;
        if (!wcsncmp(__wargv[i], L"--solo-popup", 12) && (!__wargv[i][12] || __wargv[i][12] == L'=')) {
            soloPopup = true;
            if (__wargv[i][12] == L'=') { // --solo-popup=x,y: il punto del clic sull'icona (--solo-icona)
                wchar_t* end = nullptr;
                soloX = (int)wcstol(__wargv[i] + 13, &end, 10);
                if (end && *end == L',') soloY = (int)wcstol(end + 1, &end, 10);
                if (end && *end == L',') soloKey = wcstol(end + 1, nullptr, 10) != 0;
            }
        }
        if (!wcscmp(__wargv[i], L"--prova-avviso")) noticeProbe = true;
        if (!wcsncmp(__wargv[i], L"--prova-menu=", 13)) menuProbe = std::max(1, _wtoi(__wargv[i] + 13));
        if (!wcscmp(__wargv[i], L"--prova-avvio")) probe = true;
        if (!wcscmp(__wargv[i], L"--prova-chiusura")) g_closeProbe = 0;
        if (!wcsncmp(__wargv[i], L"--prova-chiusura=", 17)) { // un modo che non c'è falserebbe le misure: la prova non parte
            int n = _wtoi(__wargv[i] + 17);
            if (n < 0 || n >= CLOSE_MODES) return 1;
            g_closeProbe = n;
        }
        if (!wcscmp(__wargv[i], L"--gpu-persa")) g_closeLoss = true;
        if (!wcsncmp(__wargv[i], L"--prova-immagine", 16)) g_imgProbe = __wargv[i][16] == L'=' ? std::max(0, _wtoi(__wargv[i] + 17)) : 0;
        if (!wcscmp(__wargv[i], L"--gpu=warp")) g_gpuPref = GPU_WARP; // le stesse opzioni di [z]f, solo per le misure
        if (!wcscmp(__wargv[i], L"--gpu=hw")) g_gpuPref = GPU_HW;
        if (!wcscmp(__wargv[i], L"--prova-scrittura")) writeProbe = true;
        if (!wcscmp(__wargv[i], L"--prova-scrittura-vuota")) writeEmpty = true;
        if (!wcscmp(__wargv[i], L"--prova-letture")) readsRun = true;
        if (!wcscmp(__wargv[i], L"--prova-misure")) edgeRun = true;
        if (!wcscmp(__wargv[i], L"--prova-dati")) dataAll = true;
        if (!wcsncmp(__wargv[i], L"--prova-dati=", 13)) dataCase = __wargv[i] + 13;
        if (!wcscmp(__wargv[i], L"--chiaro")) light = true;
        if (!wcscmp(__wargv[i], L"--barra-nascosta")) noSide = true; // parte con la banda: Ctrl+B non si può mandare con i messaggi (finestra-prova.py)
    }
    if (trayClose) { // --chiudi-icona: un altro processo chiede a quello dell'icona di toglierla (trayQuit) e scrive l'esito
        double t = nowMs();
        bool found = trayQuit();
        hitchLog("prova icona (processo): chiusa da un altro processo", found ? 1u : 0u, nowMs() - t); // aspetta che la finestra dell'altro sparisca e il suo mutex si liberi
        hitchLog("prova icona (processo): finestra rimasta", trayFind() ? 1u : 0u, 0); // di qualunque processo: questo non ne ha, e dopo trayQuit non ne deve restare nessuna
        hitchLog("prova icona (processo): mutex libero", trayMutexLive() ? 0u : 1u, 0); // chi viene dopo parte pulito
        logFlush();
        return found ? 0 : 1;
    }
    if (trayMutexProbe) return trayMutexProve();
    if (traySolo) { // --solo-icona: prima di tutto il resto, come il launcher di [z]f: niente tema, Direct3D, thread di lavoro
        g_traySolo = true;
        g_trayModsBefore = moduleList(g_trayModList);
        if (!traySecond) { // il secondo avvio (--secondo) non prova niente: deve solo uscire
            MSG q;
            PeekMessageW(&q, nullptr, WM_USER, WM_USER, PM_NOREMOVE); // la coda di questo thread c'è già: il thread di prova può mandarle WM_QUIT
            g_traySoloMainThread = GetCurrentThreadId();
            HANDLE th = CreateThread(nullptr, 0, traySoloThread, nullptr, 0, nullptr);
            if (th) CloseHandle(th);
        }
        int r = trayRun();
        return g_traySoloFail ? 1 : r;
    }
    if (dataAll) {
        int bad = dpAll();
        logFlush();
        return bad;
    }
    if (!dataCase.empty()) { // prima di themeStart: di chi sono i dati si decide una volta per processo
        saveInit();
        winsInit();
        t_mini = new Mini();
        tableWinInit(kCols, *t_mini);
        t_ui = t_mini;
        coreStateNew();
        dpCase(dataCase);
        logFlush();
        return g_dpBad;
    }
    d3dPreloadStart();
    enableDpiAwareness();
    if (g_gpuPref == GPU_HW) g_hwTh = hwStart(); // solo GPU: il driver si carica subito (come in [z]f)
    themeStart();
    if (light) themeColors(true); // il tema chiaro anche con Windows scuro (qui non c'è impostazioni.txt)
    winClassRegister(inst);
    saveInit();
    if (writeEmpty) {
        writeEmptyProbe();
        logFlush();
        return 0;
    }
    if (writeProbe) { // la fine del processo di un'app: saveFlush, poi logFlush (la riga d'errore arriva prima della fine)
        saveDataAsync(L"impostazioni.txt", "prova=1\r\n");
        saveFlush();
        logFlush();
        return 0;
    }
    winsInit();
    if (soloPopup) { // niente finestra: un processo che parte solo per il menu (come il launcher di [z]f con [z]f spento)
        PopupMenuReq r;
        popupItems(r, false);
        r.x = soloX;
        r.y = soloY;
        r.byKey = soloKey;
        popupCloseLater();
        popupMenuRun(r); // t0 vale 0: il primo frame si conta dalla creazione del processo
        logFlush();
        return 0;
    }

    // Lo stato della finestra: quello dell'app (con dentro UiState), poi quello del motore
    t_mini = new Mini();
    if (wordRows) { t_mini->fltOne = L"riga"; t_mini->fltMany = L"righe"; }
    tableWinInit(kCols, *t_mini);
    t_ui = t_mini;
    coreStateNew();
    if (readsRun) { // senza finestra né Direct3D
        winsInit();
        readsProbe();
        logFlush();
        return 0;
    }
    if (edgeRun) {
        hintProbe();
        placeProbe();
        edgeProbe();
        logFlush();
        return 0;
    }
    if (noSide) UI.sidebar.visible = false;
    UI.inst = inst;
    UI.stMain = winAgeMs();

    float sys = scaleSystem(); // il DPI del sistema, o --scala=<n>
    UI.hwnd = CreateWindowExW(0, ZF_ID, ZF_NAME, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                              (int)(ui::WINDOW_W * sys), (int)(ui::WINDOW_H * sys), nullptr, nullptr, inst, nullptr);
    if (!UI.hwnd) return 1;
    SetWindowPos(UI.hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    UI.themeLight = g_themeLight != 0;
    themeWindow(UI.hwnd);
    UI.viewWnd = createView(UI.hwnd);
    InterlockedExchangePointer(&g_mainHwnd, UI.hwnd); // l'avvio ibrido: WARP, poi la GPU
    UI.scale = scaleInitial(UI.hwnd);
    std::unique_ptr<RowsLoad> L(new RowsLoad{ UI.hwnd });
    if (!workStart<rowsLoadRun>(L)) { M.loaded = true; tableSelReset(M, ROWS); } // senza thread: subito
    std::unique_ptr<Tick> tick(new Tick{ UI.hwnd });
    if (!workEveryStart<tickRun>(M.ticker, tick, TICK_MS, TICK_MS)) {
        DWORD err = GetLastError(); // subito, prima di altro (workEveryStart)
        notice(L"Il lavoro periodico non parte (codice " + std::to_wstring(err) + L")", false);
    }
    // I grafici: il processore con 40 campioni su 60 (cresce da destra), il disco già pieno
    graphInit(M.graph[0], GRAPH_N, 1);
    graphInit(M.graph[1], GRAPH_N, 2);
    for (int i = 0; i < GRAPH_N; i++) graphSample();
    graphInit(M.graph[0], GRAPH_N, 1);
    for (int i = 0; i < 40; i++) graphSample();
    std::unique_ptr<Tick> samp(new Tick{ UI.hwnd });
    if (!workEveryStart<sampleRun>(M.sampler, samp, SAMPLE_MS, SAMPLE_MS)) {
        DWORD err = GetLastError();
        notice(L"I campioni dei grafici non partono (codice " + std::to_wstring(err) + L")", false);
    }
    winShowFirst(UI.hwnd, startShow());
    UpdateWindow(UI.hwnd);
    UI.stWindow = winAgeMs();
    if (!winGfxStart(true)) { MessageBoxW(UI.hwnd, L"Direct3D 11 non parte.", ZF_NAME, MB_ICONERROR); return 1; }
    UI.stGfx = winAgeMs();
    fontCreate(UI.scale);
    UI.stFont = winAgeMs();
    iconInit();
    iconSetScaled();
    RECT rc;
    GetClientRect(UI.hwnd, &rc);
    gfxResize(rc.right, rc.bottom);
    layout();
    firstWait([] { return M.loaded; }, { WM_APP_ROWS });
    viewRebuild();
    M.panelAt = nowMs();

    bool first = true;
    std::vector<double> frames, keyMs, menuFrames, scrollFrames, gpuFrames;
    if (g_imgProbe > 0) UI.showStats = true; // il lavoro GPU del frame (timestamp) con le N immagini grandi
    int menuStep = -1; // --prova-menu: -1 il menu da aprire, poi i tasti
    double probeFrom = nowMs();
    // Senza frame da forzare (avvio ibrido non ancora passato alla GPU) il ciclo dorme: il timer lo
    // sveglia a ogni giro, così la prova si chiude lo stesso (un colpo solo può arrivare prima della
    // scadenza misurata con nowMs, e allora nessuno sveglierebbe più il ciclo)
    if (probe) SetTimer(UI.hwnd, TIMER_PROBE, (UINT)ui::PROBE_FRAME_WAIT, nullptr);
    int closeStep = 0, closeFrames = 0; // --prova-chiusura: 0 frame sul renderer definitivo, 1 la GPU persa aspetta il ripristino, 2 frame sul device nuovo, 3 chiusa
    const double closeFrom = nowMs();
    if (g_closeProbe >= 0) SetTimer(UI.hwnd, TIMER_PROBE, CLOSE_TICK_MS, nullptr);
    for (;;) {
        bool drew = false; // loopStep lo scrive solo quando disegna
        if (!loopStep(&drew)) break;
        if (g_closeProbe >= 0 && closeStep < 3 && (!first || nowMs() - closeFrom > CLOSE_WAIT_MS)) { // il primo frame non è nella serie
            UI.dirty = true;
            if (nowMs() - closeFrom > CLOSE_WAIT_MS) { // un passo che non arriva non appende la prova
                hitchLog("prova chiusura: scaduta al passo", (unsigned)closeStep, 0);
                closeStep = 3;
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            } else if (closeStep == 0 && drew && (UI.switched || g_gpuPref == GPU_WARP) && ++closeFrames >= CLOSE_FRAMES) {
                if (g_closeLoss) {
                    // Il programma minimo non ha l'elenco delle finestre (le app ci entrano da sole): senza, il device
                    // nuovo di gpuRecoverThread non ha a chi dire WM_APP_GPU, come per la prova dello scambio
                    EnterCriticalSection(&g_winsLock);
                    g_wins.push_back(WinEntry{ UI.hwnd, nullptr });
                    LeaveCriticalSection(&g_winsLock);
                    gpuLost(DXGI_ERROR_DEVICE_RESET); // come render() con ZF_GPU_PERSA
                    closeStep = 1;
                }
                else closeStep = 2;
                closeFrames = 0;
            } else if (closeStep == 1 && !UI.gpuLost && UI.gpuRecoveries > 0) closeStep = 2;
            else if (closeStep == 2 && drew && ++closeFrames >= CLOSE_FRAMES) {
                closeStep = 3;
                hitchLog("prova chiusura: pronta", (unsigned)UI.gpuRecoveries, 0);
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            }
        }
        if (drew && first) { first = false; UI.stFirst = winAgeMs(); if (probe) probeFirstFrameLog(); winIconSet(); continue; } // il frame dell'avvio non è nella serie
        if (tipProbe && !first) { // --prova-tooltip: i casi del clic sul tooltip (DESIGN, "Tooltip"); ognuno scrive 1 se va come deve
            tipProbe = false;
            auto click = [](int x, int y) { // un clic vero: passa da uiWindowProc (il motore) e poi dall'app
                SendMessageW(UI.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
                SendMessageW(UI.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
            };
            const int kA = TIP_PANEL, kB = TIP_GRAPH; // due elementi diversi
            tipHide();
            bool a = tipTrack(100, 100, kA, -1, nullptr);               // un elemento: il tooltip parte
            click(100, 100);
            bool b = !tipTrack(101, 100, kA, -1, nullptr);              // lo stesso dopo il clic: non riparte
            bool c = !tipTrack(102, 100, kA, -1, nullptr);              // e continua a non ripartire muovendosi dentro
            tipTrack(110, 100, 0, -1, nullptr);                         // il mouse passa su niente
            bool d = tipTrack(100, 100, kA, -1, nullptr);               // tornato sull'elemento: riparte
            click(100, 100);
            bool e = tipTrack(100, 120, kB, 0, &M.graph[0]);            // un altro elemento: parte
            bool f = tipTrack(100, 100, kA, -1, nullptr);               // e il primo, ora, è di nuovo "nuovo": parte
            tipHide();                                                  // il tooltip chiuso da altro (rotellina, un tasto), il mouse fermo
            click(100, 100);                                            // un clic sullo stesso elemento blocca lo stesso
            bool g = !tipTrack(100, 100, kA, -1, nullptr);
            click(100, 100);
            click(100, 100);                                            // un secondo clic sullo stesso elemento tiene il blocco
            bool h = !tipTrack(101, 100, kA, -1, nullptr);
            SendMessageW(UI.hwnd, WM_MOUSELEAVE, 0, 0);                 // il mouse esce dalla finestra: il blocco finisce
            bool i = tipTrack(100, 100, kA, -1, nullptr);
            // Gli altri messaggi che sono un clic (tasto destro, doppio clic, cornice) bloccano; perdere il primo piano scioglie
            // I messaggi del client passano da uiWndProc (lo smistamento del motore, senza l'app); quelli della
            // cornice no: un WM_NCLBUTTONDOWN vero apre il ciclo modale di Windows, e lì si prova tipPress
            bool j = true;
            for (UINT m : { (UINT)WM_LBUTTONDBLCLK, (UINT)WM_RBUTTONDOWN, (UINT)WM_RBUTTONDBLCLK, (UINT)WM_MBUTTONDOWN, (UINT)WM_XBUTTONDOWN }) {
                tipTrack(100, 100, 0, -1, nullptr);                     // fuori da tutto: il blocco di prima finisce
                tipTrack(100, 100, kA, -1, nullptr);                    // sull'elemento, con il tooltip in arrivo
                LRESULT r;
                uiWndProc(UI.hwnd, m, 0, MAKELPARAM(100, 100), &r);
                if (tipTrack(101, 100, kA, -1, nullptr)) j = false;     // il blocco c'è: non riparte
            }
            tipTrack(100, 100, 0, -1, nullptr);
            tipTrack(100, 100, kA, -1, nullptr);
            tipPress();                                                 // la cornice
            bool k = !tipTrack(101, 100, kA, -1, nullptr);
            LRESULT r2;
            uiWndProc(UI.hwnd, WM_ACTIVATE, WA_INACTIVE, 0, &r2);       // un'altra finestra davanti: il blocco finisce
            bool l = tipTrack(101, 100, kA, -1, nullptr);
            hitchLog("prova tooltip: parte", a ? 1u : 0u, 0);
            hitchLog("prova tooltip: dopo il clic non riparte", b ? 1u : 0u, 0);
            hitchLog("prova tooltip: muovendosi dentro non riparte", c ? 1u : 0u, 0);
            hitchLog("prova tooltip: dopo essere uscito riparte", d ? 1u : 0u, 0);
            hitchLog("prova tooltip: un altro elemento parte", e ? 1u : 0u, 0);
            hitchLog("prova tooltip: il primo, dopo l'altro, riparte", f ? 1u : 0u, 0);
            hitchLog("prova tooltip: un clic a tooltip già chiuso blocca lo stesso", g ? 1u : 0u, 0);
            hitchLog("prova tooltip: due clic di fila tengono il blocco", h ? 1u : 0u, 0);
            hitchLog("prova tooltip: uscito dalla finestra riparte", i ? 1u : 0u, 0);
            hitchLog("prova tooltip: doppio clic, tasto destro, centrale e laterale bloccano", j ? 1u : 0u, 0);
            hitchLog("prova tooltip: un clic nella cornice blocca", k ? 1u : 0u, 0);
            hitchLog("prova tooltip: perso il primo piano riparte", l ? 1u : 0u, 0);
            tipHide();
            PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            continue;
        }
        // --prova-animazione (209): una finestra che non si vede non chiede frame. Come le altre prove aspetta che non sia ridotta
        // a icona (avviata con `start /min` e poi `finestra-prova.py <pid> dietro`): la guardia «visibile» ne ha bisogno
        if (animProbe && !first && drew && !IsIconic(UI.hwnd) && (UI.switched || g_gpuPref == GPU_WARP)) {
            animProbe = false;
            auto ok = [](const char* what, bool v) { hitchLog(what, v ? 1u : 0u, 0); };
            // Un giro vero del ciclo (loopStep) con un messaggio in coda, che sveglia GetMessageW: disegna un frame o no?
            // Con l'animazione il ciclo aspetta il vsync (un messaggio lo sveglia senza disegnare: fino a 3 giri); senza
            // dorme in GetMessageW, e un messaggio mandato prima lo fa uscire
            auto drawsOnce = [] {
                bool d = false;
                if (!animating()) PostMessageW(UI.hwnd, WM_NULL, 0, 0);
                for (int i = 0; i < 3 && !d; i++) {
                    loopStep(&d);
                    if (!animating() && !d) break;
                }
                return d;
            };
            UI.animActive = true; // come un drawSpinner a metà giro: l'ultimo frame ha chiesto il prossimo
            ok("prova animazione: visibile, l'animazione chiede un altro frame", animating() && drawsOnce()); // guardia
            UI.animActive = true;
            ShowWindow(UI.hwnd, SW_HIDE);
            ok("prova animazione: nascosta, nessun frame", !animating() && !drawsOnce());
            UI.dirty = false;
            ShowWindow(UI.hwnd, SW_SHOWNOACTIVATE);
            ok("prova animazione: tornata visibile, si ridisegna", UI.dirty && animating());
            UI.dirty = false; // il WM_SHOWWINDOW di sopra l'ha acceso: qui conta solo l'animazione
            ShowWindow(UI.hwnd, SW_SHOWMINNOACTIVE);
            UI.animActive = true;
            ok("prova animazione: ridotta a icona, nessun frame", IsIconic(UI.hwnd) && !animating() && !drawsOnce());
            ShowWindow(UI.hwnd, SW_SHOWNOACTIVATE); // WM_SIZE la ridisegna da sé (render, che azzera UI.animActive): se ne chiede un'altra
            UI.animActive = true;
            ok("prova animazione: ripristinata, l'animazione chiede di nuovo frame", !IsIconic(UI.hwnd) && IsWindowVisible(UI.hwnd) && animating());
            // Un'animazione dell'app (appAnimating) vale lo stesso: il programma minimo non ne ha, la regola è una sola
            UI.animActive = false;
            PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            continue;
        }
        // --prova-icone-menu (221): frame dopo frame finché tutte le icone sono disegnate, al più TP_ICON_MS, poi
        // chiude. Le icone arrivano dai loro thread; il timer sveglia il ciclo anche se nessuna arriva più
        if (iconProbe && !first && !IsIconic(UI.hwnd) && (UI.switched || g_gpuPref == GPU_WARP)) {
            if (g_iconCases.empty()) {
                menuIconCases();
                iconFrom = nowMs();
                SetTimer(UI.hwnd, TIMER_PROBE, TP_ICON_TICK, nullptr);
                UI.dirty = true;
            } else if (g_iconDrawn == (1u << g_iconCases.size()) - 1 || nowMs() - iconFrom > TP_ICON_MS) {
                for (size_t i = 0; i < g_iconCases.size(); i++)
                    hitchLog(g_iconCases[i].name, (g_iconDrawn >> i) & 1u, nowMs() - iconFrom);
                // La guardia dei due casi sul ripiego: davvero la shell non ha dato l'icona del file
                hitchLog("prova icone menu: la shell non dà l'icona di un file che non c'è",
                         iconFailed(g_iconCases[2].path) && iconFailed(g_iconCases[3].path), 0);
                iconProbe = false;
                g_iconCases.clear();
                KillTimer(UI.hwnd, TIMER_PROBE);
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
                continue;
            }
        }
        if (textProbe && !first) { // --prova-testi: i testi del motore, scritti come li vuole DESIGN §9
            textProbe = false;
            // La data dell'ultimo controllo: sempre gg/mm/aaaa hh:mm, anche oggi e ieri. L'atteso si compone da
            // SystemTimeToTzSpecificLocalTime, non dalle API di updLastText
            for (int giorni : { 0, 1, 10 }) {
                long long t = unixNow() - (long long)giorni * 86400;
                ULARGE_INTEGER u;
                u.QuadPart = (ULONGLONG)(t + 11644473600LL) * 10000000ULL;
                FILETIME ft = { u.LowPart, u.HighPart };
                SYSTEMTIME utc, loc;
                FileTimeToSystemTime(&ft, &utc);
                SystemTimeToTzSpecificLocalTime(nullptr, &utc, &loc);
                wchar_t atteso[32];
                swprintf(atteso, 32, L"%02u/%02u/%04u %02u:%02u", loc.wDay, loc.wMonth, loc.wYear, loc.wHour, loc.wMinute);
                UI.updLast = t;
                std::wstring got = updLastText();
                char nome[64];
                snprintf(nome, sizeof(nome), "prova testi: ultimo controllo %d giorni fa", giorni);
                hitchLog(nome, got == atteso ? 1u : 0u, 0);
                if (got != atteso) { // il testo vero, per chi legge il registro
                    char b[160];
                    WideCharToMultiByte(CP_UTF8, 0, got.c_str(), -1, b, (int)sizeof(b), nullptr, nullptr);
                    hitchLog(b, 0, 0);
                }
            }
            // Un errore di rete senza parole nostre: il codice va tra parentesi alla fine (DESIGN §9, "Errori")
            hitchLog("prova testi: errore di rete con il codice tra parentesi", netError(12030) == L"errore di rete (codice 12030)" ? 1u : 0u, 0);
            // Un thread che non parte: l'avviso d'errore comune, con il GetLastError di CreateThread (1816: quota
            // esaurita) tra parentesi; il caso vero (handle esauriti) non si riproduce
            SetLastError(ERROR_NOT_ENOUGH_QUOTA);
            workStartFailed(L"Impossibile avviare la prova");
            hitchLog("prova testi: thread che non parte, avviso d'errore con il codice",
                     !M.note.info && M.note.text == L"Impossibile avviare la prova: risorse di sistema esaurite (codice 1816)" ? 1u : 0u, 0);
            // Lo stesso in una finestra a comparsa (UI.popupWin: Ctrl+V nella casella del menu a comparsa) non chiama
            // notice() dell'app, che quel thread non ha: solo la riga del registro «finestra a comparsa: …» (codice 1816)
            {
                M.note.text.clear();
                UI.popupWin = true;
                SetLastError(ERROR_NOT_ENOUGH_QUOTA);
                workStartFailed(L"Impossibile incollare");
                UI.popupWin = false;
                hitchLog("prova testi: thread che non parte nel menu a comparsa, nessun avviso", M.note.text.empty() ? 1u : 0u, 0);
            }
            // Le due chiavi della barra laterale: testo e lettura con i loro limiti in un posto solo (motore e app)
            {
                bool vis = UI.sidebar.visible;
                float w = UI.sidebar.width;
                UI.sidebar.visible = false;
                UI.sidebar.width = 250;
                bool text = sidebarSettingsText() == "barra_laterale=0\r\nbarra_laterale_larghezza=250\r\n" &&
                            settingsText().find(sidebarSettingsText()) != std::string::npos; // e impostazioni.txt le scrive da lì
                bool alien = !sidebarSettingsKey(L"tema", L"scuro");                         // una chiave d'altri: non sua
                bool lim = sidebarSettingsKey(L"barra_laterale_larghezza", L"9999") && UI.sidebar.width == 250 && // oltre COL_MAX: scartata
                           sidebarSettingsKey(L"barra_laterale_larghezza", L"1") && UI.sidebar.width == 250;      // sotto SIDE_MIN: scartata
                bool read = sidebarSettingsKey(L"barra_laterale_larghezza", L"230") && UI.sidebar.width == 230 &&
                            sidebarSettingsKey(L"barra_laterale", L"1") && UI.sidebar.visible;
                std::vector<std::wstring> lines = { L"barra_laterale=0", L"barra_laterale_larghezza=240" }; // e settingsApply le legge da lì
                settingsApply(lines);
                bool viaApply = !UI.sidebar.visible && UI.sidebar.width == 240;
                UI.sidebar.visible = vis;
                UI.sidebar.width = w;
                hitchLog("prova testi: barra laterale, testo delle due chiavi", text ? 1u : 0u, 0);
                hitchLog("prova testi: barra laterale, una chiave d'altri non è sua", alien ? 1u : 0u, 0);
                hitchLog("prova testi: barra laterale, larghezza fuori dai limiti scartata", lim ? 1u : 0u, 0);
                hitchLog("prova testi: barra laterale, lettura", read ? 1u : 0u, 0);
                hitchLog("prova testi: barra laterale, settingsApply le legge", viaApply ? 1u : 0u, 0);
            }
            savedVisibleProbe();
            slotNearestProbe();
            PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            continue;
        }
        // --prova-colonne: un frame che fa i controlli, poi chiude. Ridotta a icona la finestra non ha area: aspetta
        if (colProbe && !first && !IsIconic(UI.hwnd) && (UI.switched || g_gpuPref == GPU_WARP)) {
            if (g_colProbe == 2) {
                // Sulla finestra vera, a messaggi: il menu delle colonne aperto su un bordo ne toglie la linea
                // e il cursore ↔; scelta una voce, l'hover va al bordo che arriva sotto il mouse; e il layout
                // che nasconde la colonna sotto il mouse la spegne
                auto borderX = [&](int col) {
                    int bx = (int)M.listX;
                    while (bx < (int)M.listR && tableColBorderAt(kCols, M, bx, UI.padX) != col) bx++;
                    return bx;
                };
                int x = borderX(COL_NUM), y = (int)(M.headY + UI.rowH * 0.5f);
                SendMessageW(UI.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
                hitchLog("prova colonne: il mouse sul bordo lo accende", M.colHover == COL_NUM ? 1u : 0u, 0);
                SendMessageW(UI.hwnd, WM_RBUTTONUP, 0, MAKELPARAM(x, y));
                hitchLog("prova colonne: col menu aperto il bordo è spento", UI.menu.open && M.colHover == -1 ? 1u : 0u, 0);
                SendMessageW(UI.hwnd, WM_KEYDOWN, VK_ESCAPE, 0);
                hitchLog("prova colonne: chiuso il menu con Esc, il bordo si riaccende", !UI.menu.open && M.colHover == COL_NUM ? 1u : 0u, 0);
                SendMessageW(UI.hwnd, WM_RBUTTONUP, 0, MAKELPARAM(x, y));
                // La voce che toglie Numero, col mouse dove senza di lei starà il bordo di Tipo
                M.colOn ^= 1u << COL_NUM;
                layout();
                int after = borderX(COL_KIND);
                M.colOn ^= 1u << COL_NUM;
                layout();
                SendMessageW(UI.hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(after, y)); // col menu aperto si sposta solo il mouse
                for (int i = 0; i < (int)UI.menu.items.size(); i++)
                    if (UI.menu.items[i].id == CMD_COL + COL_NUM) { appMenuExec(i); break; }
                hitchLog("prova colonne: dal menu, l'hover va al bordo che arriva", !UI.menu.open && M.colWd[COL_NUM] <= 0 && M.colHover == COL_KIND ? 1u : 0u, 0);
                M.colOn ^= 1u << COL_KIND;
                layout();
                hitchLog("prova colonne: la colonna che sparisce non resta sotto il mouse", M.colHover == -1 ? 1u : 0u, 0);
                // La regola sulla finestra vera, stretta finché nessuna colonna ci sta (senza attivarla)
                tableWinInit(kCols, M);
                layout();
                bool hid = kCols.hideUnfit;
                kCols.hideUnfit = true;
                RECT wr;
                GetWindowRect(UI.hwnd, &wr);
                auto resizeTo = [&](int w) {
                    SetWindowPos(UI.hwnd, nullptr, 0, 0, w, wr.bottom - wr.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                };
                auto gone = [] { return M.colWd[COL_NUM] <= 0 && M.colWd[COL_KIND] <= 0 && M.colWd[COL_SIZE] <= 0; };
                // Il bordo di Numero preso, poi la finestra si stringe (da tastiera): il movimento non la tocca
                x = borderX(COL_NUM);
                SendMessageW(UI.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
                bool taken = M.colDrag == COL_NUM;
                resizeTo((int)px(500));
                SendMessageW(UI.hwnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x - (int)px(30), y));
                bool kept = gone() && M.colW[COL_NUM] == NUM_W;
                SendMessageW(UI.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(x - (int)px(30), y));
                hitchLog("prova colonne: trascinata e sparita, la larghezza scelta resta", taken && kept && M.colDrag == -1 ? 1u : 0u, 0);
                // Il menu le tiene spuntate, e allargando tornano
                uint32_t was = M.colOn;
                SendMessageW(UI.hwnd, WM_RBUTTONUP, 0, MAKELPARAM((int)(M.listX + px(ui::GAP_M)), y));
                bool ticked = gone() && (int)UI.menu.items.size() == COL_COUNT - 1;
                for (const MenuItem& it : UI.menu.items) ticked = ticked && it.icon == MI_CHECK;
                bool noted = ticked; // le voci ci sono tutte
                for (const MenuItem& it : UI.menu.items) noted = noted && !wcscmp(it.keys, L"non ci sta");
                hitchLog("prova colonne: stretta, il menu dice non ci sta", noted ? 1u : 0u, 0);
                menuClose();
                resizeTo(wr.right - wr.left);
                bool back = M.colWd[COL_NUM] > 0 && M.colWd[COL_KIND] > 0 && M.colWd[COL_SIZE] > 0;
                hitchLog("prova colonne: il menu le tiene spuntate e allargando tornano", ticked && back && M.colOn == was ? 1u : 0u, 0);
                kCols.hideUnfit = hid;
                layout();
                // Finestra stretta, colonne già cedute a COL_MIN (senza la regola che le nasconde): trascinare il bordo
                // di Dimensione per allargarla non si muove, ma non deve salvare meno della larghezza scelta prima (209)
                {
                    kCols.hideUnfit = false;
                    tableWinInit(kCols, M);
                    layout();
                    float mn = px(ui::COL_MIN);
                    auto atMin = [&] { return M.colWd[COL_NUM] <= mn + 0.5f && M.colWd[COL_KIND] <= mn + 0.5f && M.colWd[COL_SIZE] <= mn + 0.5f; };
                    int w = wr.right - wr.left;
                    while (!atMin() && w > (int)px(300)) { w -= (int)px(20); resizeTo(w); }
                    float chosen = M.colW[COL_SIZE];
                    hitchLog("prova colonne: stretta, le tre colonne cedute a COL_MIN", atMin() ? 1u : 0u, 0);
                    x = borderX(COL_SIZE);
                    SendMessageW(UI.hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
                    bool took = M.colDrag == COL_SIZE;
                    SendMessageW(UI.hwnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x - (int)px(30), y));
                    SendMessageW(UI.hwnd, WM_LBUTTONUP, 0, MAKELPARAM(x - (int)px(30), y));
                    hitchLog("prova colonne: allargando a finestra stretta la larghezza scelta non cala", took && M.colW[COL_SIZE] == chosen ? 1u : 0u, 0);
                    resizeTo(wr.right - wr.left);
                    hitchLog("prova colonne: allargata la finestra, la colonna torna alla scelta", fabsf(M.colWd[COL_SIZE] - px(SIZE_W)) < 1.0f ? 1u : 0u, 0);
                    kCols.hideUnfit = hid;
                    tableWinInit(kCols, M);
                    layout();
                }
                colProbe = false;
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            }
            else g_colProbe = 1;
            UI.dirty = true;
            continue;
        }
        // Ridotta a icona la barra in fondo non c'è: la prova aspetta che la finestra torni (finestra-prova.py «dietro»)
        if (g_fltProbe && !first && !IsIconic(UI.hwnd) && (UI.switched || g_gpuPref == GPU_WARP)) { // --prova-filtro: un passo per frame, poi chiude
            if (drew && !filterProbeStep()) {
                g_fltProbe = false;
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            }
            UI.dirty = true;
            continue;
        }
        if (popupProbe && drew && (UI.switched || g_gpuPref == GPU_WARP)) { // --prova-popup: sul renderer definitivo, i menu a comparsa e i loro tasti; finiti i casi, la finestra si chiude
            popupProbe = false;
            g_popupProbeMain = UI.hwnd;
            HANDLE h = CreateThread(nullptr, 0, popupKeysProbe, nullptr, 0, nullptr);
            if (h) CloseHandle(h);
            else PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            continue;
        }
        if (trayWin && drew && (UI.switched || g_gpuPref == GPU_WARP)) { // --icona e --prova-icona: l'icona con la finestra, sul renderer definitivo
            trayWin = false;
            trayWindowStart(trayWinProbe);
            continue;
        }
        if (noticeProbe && drew && (UI.switched || g_gpuPref == GPU_WARP)) { // --prova-avviso: l'avviso a comparsa, e il thread che lo guarda e chiude la finestra
            noticeProbe = false;
            noticeProbeStart();
            continue;
        }
        if (menuProbe > 0 && drew && (UI.switched || g_gpuPref == GPU_WARP)) {
            // Il menu con ricerca (prompt 122): si apre; sei volte Fine (il menu scorso in fondo: la barra di
            // scorrimento conta le voci prima, a ogni frame); poi un tasto prima di ogni frame (si scrive
            // "voce 0", si cancella, due volte); si misura il tasto (filtro compreso) e il frame che lo mostra
            static const wchar_t kType[] = L"voce 0";
            const int SCROLL = 6, KEYS = 24, LEN = 6;
            if (menuStep >= 1) (menuStep <= SCROLL ? scrollFrames : menuFrames).push_back(UI.frameMs);
            if (menuStep < 0) {
                menuOpenSearch(M.px0 + UI.padX, M.py0 + M.ph, menuProbe, true);
                hitchLog("prova menu: apertura", (unsigned)menuProbe, UI.ourMenuMs);
            } else if (menuStep < SCROLL) {
                menuKey(VK_END);
            } else if (menuStep < SCROLL + KEYS) {
                int s = menuStep - SCROLL;
                double t = nowMs();
                if ((s / LEN) % 2 == 0) menuChar(kType[s % LEN]);
                else menuKey(VK_BACK);
                keyMs.push_back(nowMs() - t);
            } else {
                // Un modificatore da solo non chiude il menu (prompt 150: anche il tasto Windows): 5 su 5.
                // Un menu semplice, senza la casella (con la casella i tasti vanno a lei e non lo chiuderebbero comunque)
                unsigned stayed = 0;
                for (WPARAM vk : { (WPARAM)VK_SHIFT, (WPARAM)VK_CONTROL, (WPARAM)VK_MENU, (WPARAM)VK_LWIN, (WPARAM)VK_RWIN }) {
                    menuOpenAt(M.px0 + UI.padX, M.py0 + M.ph, true);
                    menuKey(vk);
                    if (UI.menu.open) stayed++;
                    menuClose();
                }
                hitchLogCount("prova menu: modificatori che lasciano aperto", stayed, 0);
                // La conferma sul posto (prompt 156): un modificatore da solo non la annulla (Win+Maiusc+S: 5 su 5),
                // un tasto qualunque sì e Esc anche (2 su 2); un tasto tenuto premuto (ripetizione) non annulla né passa
                unsigned confKept = 0, confCancelled = 0;
                for (WPARAM vk : { (WPARAM)VK_SHIFT, (WPARAM)VK_CONTROL, (WPARAM)VK_MENU, (WPARAM)VK_LWIN, (WPARAM)VK_RWIN }) {
                    confirmSet(0);
                    confirmKey((UINT)vk, 0);
                    if (confirmIs(0)) confKept++;
                    confirmCancel();
                }
                for (WPARAM vk : { (WPARAM)'A', (WPARAM)VK_ESCAPE }) {
                    confirmSet(0);
                    confirmKey((UINT)vk, 0);
                    if (!confirmOn()) confCancelled++;
                    confirmCancel();
                }
                confirmSet(0); // la ripetizione di un tasto tenuto premuto: consumata (true) e la conferma resta
                unsigned confHeld = confirmKey((UINT)'A', 1 << 30) && confirmIs(0) ? 1u : 0u;
                confirmCancel();
                confirmSet(0); // la ripetizione di un modificatore tenuto premuto: non consumata (false, come la prima pressione) e la conferma resta
                unsigned confModHeld = !confirmKey((UINT)VK_SHIFT, 1 << 30) && confirmIs(0) ? 1u : 0u;
                confirmCancel();
                hitchLogCount("prova menu: modificatore tenuto premuto lascia la conferma", confModHeld, 0); // 1
                hitchLogCount("prova menu: tasto tenuto premuto lascia la conferma", confHeld, 0); // 1
                hitchLogCount("prova menu: modificatori che lasciano la conferma", confKept, 0);
                hitchLogCount("prova menu: tasti che annullano la conferma", confCancelled, 0);
                // L'hover di ⚙ con il mouse fermo (prompt 150): sopra ⚙, poi un layout con la barra più corta di
                // 100 px sposta ⚙ in su, via da sotto il mouse; senza nuovo movimento l'hover deve essersi rifatto
                layout();
                sidebarOptionsHover(2, (int)UI.sidebar.bottom - 2);
                unsigned hotBefore = UI.sidebar.optsHot ? 1u : 0u; // 1
                sidebarLayout(UI.sidebar.top, UI.sidebar.bottom - 100, 0, true);
                hitchLogCount("prova menu: opzioni sotto il mouse", hotBefore, 0);
                hitchLogCount("prova menu: opzioni dopo il layout", UI.sidebar.optsHot ? 1u : 0u, 0); // 0
                sidebarOptionsHover(-1, 0);
                layout();
                hitchLog("prova menu: tasto", (unsigned)keyMs.size(), probeQuantile(keyMs, 50));
                hitchLog("prova menu: tasto 90%", (unsigned)keyMs.size(), probeQuantile(keyMs, 90));
                hitchLog("prova menu: tasto max", (unsigned)keyMs.size(), probeQuantile(keyMs, 100));
                hitchLog("prova menu: frame", (unsigned)menuFrames.size(), probeQuantile(menuFrames, 50));
                hitchLog("prova menu: frame 90%", (unsigned)menuFrames.size(), probeQuantile(menuFrames, 90));
                hitchLog("prova menu: frame max", (unsigned)menuFrames.size(), probeQuantile(menuFrames, 100));
                hitchLog("prova menu: in fondo", (unsigned)scrollFrames.size(), probeQuantile(scrollFrames, 50));
                hitchLog("prova menu: in fondo max", (unsigned)scrollFrames.size(), probeQuantile(scrollFrames, 100));
                menuProbe = 0;
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            }
            menuStep++;
            UI.dirty = true;
            continue;
        }
        if (swapProbe && drew && (UI.switched || g_gpuPref == GPU_WARP)) {
            // --prova-scambio (prompt 156): la domanda «lo scambio è in corso?» e il richiamo a scambio finito, senza il
            // consenso di Windows (che nessuno clicca): lo stato di uno scambio in corso lo mette la prova (con
            // il lock, come updAdminStart) e l'esito (rifiutato) lo consegna come farebbe il thread, a una
            // finestra che c'è (round 1: onUpdate) e a una che non c'è più (round 2: updOrphan)
            if (swapStep == 0) { // un controllo in corso (running vero, stato UP_CHECKING) non è uno scambio
                EnterCriticalSection(&g_winsLock); // il programma minimo non ha l'elenco delle finestre (le app ci entrano da sole): senza, updSwapEnded non ha a chi scrivere
                g_wins.push_back(WinEntry{ UI.hwnd, nullptr });
                // Più finestre, e una già distrutta ancora nell'elenco (il messaggio le manca senza danni): la seconda conta da sé
                WNDCLASSW wc = {};
                wc.lpfnWndProc = swapProbeProc;
                wc.hInstance = GetModuleHandleW(nullptr);
                wc.lpszClassName = L"z-motore-scambio";
                RegisterClassW(&wc);
                HWND second = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
                HWND dead = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
                if (dead) DestroyWindow(dead);
                if (second) g_wins.push_back(WinEntry{ second, nullptr });
                if (dead) g_wins.push_back(WinEntry{ dead, nullptr });
                LeaveCriticalSection(&g_winsLock);
                AcquireSRWLockExclusive(&g_updLock);
                U.st = UP_CHECKING; U.running = true; U.gen = 1; U.asker = nullptr;
                ReleaseSRWLockExclusive(&g_updLock);
                hitchLogCount("prova scambio: un controllo non è uno scambio", updSwapRunning() ? 1u : 0u, 0); // 0
                swapStep = 1;
            }
            if (swapStep == 1 || swapStep == 3) { // la partenza del round 1 e del round 2
                bool orphan = swapStep == 3;
                AcquireSRWLockExclusive(&g_updLock);
                U.st = UP_ADMIN; U.running = true; U.gen = 1;
                U.asker = orphan ? nullptr : UI.hwnd;
                ReleaseSRWLockExclusive(&g_updLock);
                hitchLogCount(orphan ? "prova scambio: in corso (round 2)" : "prova scambio: in corso (round 1)", updSwapRunning() ? 1u : 0u, 0); // 1
                UpdJob* j = new UpdJob{ 1, false, true, L"" };
                j->swap = true;
                j->restart = false;
                j->cancelled = true; // il «No» del consenso
                j->st = UP_ADMIN;
                updFinish(j); // la finestra (onUpdate) o, senza, updOrphan: poi il richiamo arriva per messaggio
                swapAt = nowMs();
                swapStep++;
            } else if ((g_swapEnded >= (swapStep == 2 ? 1 : 2) && g_swapEnded2 >= (swapStep == 2 ? 1 : 2)) || nowMs() - swapAt > 10000) { // 2: aspetta il round 1, 4: il round 2 (al massimo 10 s)
                hitchLogCount(swapStep == 2 ? "prova scambio: richiami dopo il round 1" : "prova scambio: richiami dopo il round 2", (unsigned)g_swapEnded, 0); // 1, 2
                hitchLogCount(swapStep == 2 ? "prova scambio: richiami della seconda finestra dopo il round 1" : "prova scambio: richiami della seconda finestra dopo il round 2", (unsigned)g_swapEnded2, 0); // 1, 2
                hitchLogCount("prova scambio: scambio ancora in corso", updSwapRunning() ? 1u : 0u, 0); // 0
                swapStep++;
                if (swapStep == 5) { swapProbe = false; PostMessageW(UI.hwnd, WM_CLOSE, 0, 0); }
            }
            UI.dirty = true;
            continue;
        }
        if (cleanProbe) { // --prova-pulizia: quello che le app fanno dopo il primo frame (updStartup), senza il controllo: la pulizia dei file di un aggiornamento
            cleanProbe = false;
            updCleanRun(std::unique_ptr<UpdClean>(new UpdClean{ UI.hwnd, exePath(), UI.restartPid }));
            PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            continue;
        }
        if (updProbe) { // --prova-aggiorna: un controllo, poi si chiude (o dopo 60 s, se la rete o la cartella non rispondono)
            if (!updAsked) {
                updAsked = true;
                SetTimer(UI.hwnd, TIMER_PROBE, 1000, nullptr); // sveglia il ciclo, che dorme finché non arriva l'esito
                updCheck(true);
            } else if (updRead() != UP_CHECKING || nowMs() - probeFrom > 60000) {
                if (updAdmin && !updAdminAsked && updRead() == UP_ADMIN) { // exe pronto, cartella protetta: il clic
                    updAdminAsked = true;
                    probeFrom = nowMs(); // il consenso aspetta chi lo clicca: fino a 120 s
                    updAdminStart(false);
                    continue;
                }
                if (updAdminAsked && updSwapRunning() && nowMs() - probeFrom < 120000) continue;
                hitchLog("prova aggiornamento: stato", (unsigned)updRead(), 0);
                hitchLog("prova aggiornamento: winhttp.dll caricata", GetModuleHandleW(L"winhttp.dll") ? 1u : 0u, 0); // da una cartella: 0
                { // lo stesso nella cartella dei dati: con l'exe in una cartella protetta il registro, accanto all'exe, non si scrive
                    std::wstring dir = updDataDir(); // senza DataIo, come in notice
                    char b[160];
                    int n = snprintf(b, sizeof b, "prova aggiornamento: stato 0x%x\nprova aggiornamento: winhttp.dll caricata 0x%x\n",
                                     (unsigned)updRead(), GetModuleHandleW(L"winhttp.dll") ? 1u : 0u);
                    CreateDirectoryW(dir.c_str(), nullptr);
                    HANDLE fh = CreateFileW((dir + L"\\prova-aggiorna.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
                    if (fh != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(fh, b, (DWORD)n, &w, nullptr); CloseHandle(fh); }
                }
                updProbe = false;
                KillTimer(UI.hwnd, TIMER_PROBE);
                PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
            }
            continue;
        }
        if (!probe) continue;
        // Solo i frame del renderer definitivo: nell'avvio ibrido quelli di WARP e il passaggio alla
        // GPU non sono il regime (come in [z]f)
        if (drew && (UI.switched || g_gpuPref == GPU_WARP)) { frames.push_back(UI.frameMs); if (g_imgProbe > 0) gpuFrames.push_back(UI.gpuMs); }
        // Ridotta a icona non disegna, e senza GPU i frame possono non arrivare: si chiude lo stesso
        if (frames.size() >= 60 || IsIconic(UI.hwnd) || nowMs() - probeFrom > ui::PROBE_FRAME_WAIT) {
            if (!frames.empty()) { // senza frame del regime non c'è una misura da scrivere
                hitchLog("prova avvio: frame", (unsigned)frames.size(), probeQuantile(frames, 50));
                hitchLog("prova avvio: frame 90%", (unsigned)frames.size(), probeQuantile(frames, 90));
            }
            if (!gpuFrames.empty()) { // --prova-immagine=N: il lavoro GPU del frame (con F12 acceso)
                hitchLog("prova immagine: lavoro GPU", (unsigned)g_imgProbe, probeQuantile(gpuFrames, 50));
                hitchLog("prova immagine: lavoro GPU 90%", (unsigned)g_imgProbe, probeQuantile(gpuFrames, 90));
                char nm[160]; // con quale scheda: 1 = WARP (software), 0 = GPU
                WideCharToMultiByte(CP_ACP, 0, G.d->adapterName, -1, nm, (int)sizeof(nm), nullptr, nullptr);
                hitchLog(nm, G.d->isWarp ? 1u : 0u, 0.0);
            }
            // L'icona grande del pannello è arrivata dal thread e sta nell'atlante (stato 2): il suo lato e
            // quanto ha impiegato il thread (la shell e il raster)
            auto big = I.big.find(L".txt");
            hitchLog("prova avvio: icona grande, stato (2 = pronta)", big != I.big.end() ? (unsigned)big->second.state : 9u, big != I.big.end() ? big->second.loadMs : -1.0);
            hitchLog("prova avvio: icona grande, lato", (unsigned)I.bigSize, 0.0);
            probe = false;
            KillTimer(UI.hwnd, TIMER_PROBE);
            PostMessageW(UI.hwnd, WM_CLOSE, 0, 0);
        } else if (UI.switched || g_gpuPref == GPU_WARP) {
            UI.dirty = true; // un frame dopo l'altro, al ritmo del vsync, solo sul renderer definitivo
        }
    }
    double stopAt = nowMs();
    bool stopped = trayStop(); // l'icona si toglie con la finestra, a fine processo: aspetta NIM_DELETE
    // Che l'icona sparisca dall'area di notifica Windows non lo dice una volta tolta la finestra: lo vede a occhio chi prova (da-verificare.md)
    if (g_trayProbe) hitchLog("prova icona: finestra tolta alla chiusura", stopped && !trayFindOwn() ? 1u : 0u, nowMs() - stopAt);
    double freeAt = nowMs();
    coreStateFree();
    if (g_closeProbe >= 0) hitchLog("prova chiusura: coreStateFree", (unsigned)g_closeProbe, nowMs() - freeAt);
    stateDelete(t_mini);
    t_ui = nullptr;
    logFlush();
    return 0;
}
