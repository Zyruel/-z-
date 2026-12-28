// [z]f — misure e tempi degli elementi che sono solo di [z]f: barra laterale, schede, colonne dei
// file, profili, riquadri, anteprima, vista a icone, "Vai a", pannello delle opzioni, lavoro in
// background sui file. Stesso namespace e stesse regole di core/theme.h (px(), docs/core/DESIGN.md);
// dopo core/theme.h. Colori e misure della suite restano lì.

namespace ui {
// --- misure (px a scala 100%) -----------------------------------------------------------
constexpr float TAB_TOP = 5;       // spazio sopra le schede, nella barra del titolo
constexpr float NAV_MENU_W = 0.75f; // ˅ accanto a ◨ (posizione dell'anteprima), in righe: metà pulsante doppio
constexpr float PROFILE_NAME_MAX = 160; // pulsante dei profili: il nome del profilo in uso, al massimo (poi "…")
constexpr float PROFILE_MENU_W = 220;   // tendina dei profili, larghezza minima: la casella del nome ci sta
// Riquadri (DESIGN §7): la misura sotto cui un riquadro non scende, larghezza e altezza.
// Ci stanno una scheda col suo +, ← → ↑ con qualche segmento del percorso e ☆ ˅ ◨, l'intestazione,
// qualche riga e la barra in fondo; sotto, "Dividi" non divide e un avviso lo dice
constexpr float PANE_MIN_W = 340, PANE_MIN_H = 240;
constexpr float DATE_W = 150, SIZE_W = 100;     // colonne: larghezze predefinite (impostazioni.txt le cambia); DATE_W anche Data creazione
constexpr float TYPE_W = 110, ATTR_W = 80;      // colonne Tipo (ci sta "Percorso di rete" di Questo PC) e Attributi
constexpr float STATE_W = 120;     // colonna Stato del confronto tra cartelle (ci sta "con differenze", il testo più lungo)
// La colonna di mezzo della finestra del confronto (DESIGN §10): sta al posto del bordo tra i due riquadri, larga
// quanto serve a un glifo (≠ ◂ ▸ ⋯ ?) e, nell'intestazione senza titolo, alla freccia dell'ordine e all'imbuto del
// filtro. Scelta sulle foto a 100%, 175% e 200%
constexpr float CMP_COL_W = 44;
// Due date di modifica che differiscono di meno non sono una differenza: FAT le arrotonda a 2 s (confronto
// tra cartelle, intervalli da 100 ns come i FILETIME)
constexpr uint64_t CMP_MTIME_TOL = 2ull * 10000000ull;
// Il confronto per contenuto e le cartelle con differenze (comparefs.cpp, DESIGN §10: le scelte sono lì, qui si
// cambiano). Un blocco di lettura per file, per lato: i file di un confronto si leggono a blocchi e si
// fermano al primo diverso. I tetti di una visita ricorsiva (una cartella con differenze): oltre uno dei due la
// riga dice "non verificata", senza dire uguale
constexpr size_t   CMP_READ_BLOCK = 1u << 20;              // byte letti per volta da ognuno dei due file
constexpr size_t   CMP_DEEP_GROUP_N = 128;                   // file letti per volta dal thread del contenuto: uno stop costa al più un gruppo
constexpr size_t   CMP_READ_THREADS_MAX = 64;                // il più che un gruppo di lettura può avere (WaitForMultipleObjects ne aspetta al massimo 64)
constexpr DWORD    CMP_WAIT_MS = 100;                      // l'attesa dei thread di lettura guarda stop() ogni tanto (cmpParallel)
constexpr size_t   CMP_READ_THREADS = 16;                  // file letti insieme (a coppie) durante il confronto per contenuto, su disco locale
constexpr size_t   CMP_READ_THREADS_SLOW = 32;             // …con uno dei due lati in rete: ogni file costa un'attesa
constexpr size_t   CMP_READ_THREADS_OPTICAL = 1;           // …con uno dei due lati su disco ottico: la testina salterebbe (cmpReadThreads)
constexpr uint64_t CMP_DIR_MAX_ENTRIES = 200000;           // voci (file e cartelle) viste, di tutti e due i lati, per una cartella
constexpr uint64_t CMP_DIR_MAX_READ = 8ull << 30;          // byte di contenuto letti (per lato) per una cartella; un file della lista non ha tetto
constexpr uint64_t CMP_VERDICT_MAX = 200000;               // coppie di file ricordate (esito del confronto per contenuto, finché data e dimensione non cambiano)
constexpr size_t   CMP_VERDICT_TRASH_N = 4096;             // esiti ricordati: oltre tanti, svuotando i nodi si liberano su un thread (cmpVerdictsClear), sotto qui sul thread dell'interfaccia
constexpr size_t   CMP_PAIR_SCAN = 16;                    // cmpMerge: un gruppo di nomi con la stessa chiave si abbina a scansione fino a tanti confronti (lati per lati) o se un lato ha al più 2 voci, oltre ordinando per nome minuscolo
constexpr double   CMP_DEEP_BATCH_MS = 100;                // il thread consegna esiti e avanzamento a questo ritmo (un lotto di esiti può rifare la vista)
constexpr size_t   CMP_DEEP_BATCH_N = 512;                 // …o appena gli esiti sono tanti
constexpr size_t   CMP_DIR_TICK_N = 256;                   // cmpDirRead: ogni tante voci si guarda se è ora di mandare l'avanzamento
constexpr float LINK_W = 300;      // colonna Destinazione (cartelle con collegamenti): larghezza predefinita
constexpr float LINK_MAX = 0.5f;   // colonna Destinazione: al massimo questa frazione dello spazio tra l'inizio della lista e la colonna dopo (mai più larga di Nome)
constexpr float COL_NAME_MIN = 160; // spazio minimo della colonna Nome, dall'inizio della lista
constexpr float TAB_MIN = 70, TAB_MAX = 220;    // larghezza di una scheda
constexpr float TAB_TEXT_X = 10;   // titolo della scheda: margine a sinistra
constexpr float TAB_SEP_INSET = 6; // separatore tra due schede: staccato di tanto da sopra e da sotto
constexpr float TAB_PLUS_W = 1.2f, TAB_CLOSE_W = 0.9f; // pulsanti + e × delle schede, in righe
constexpr float TAB_CLOSE_INSET_Y = 3; // fondo della × sotto il mouse: rientro in alto e in basso
// Pannello delle opzioni: misura massima, spazio dal bordo della finestra, distanza minima dall'alto;
// la casella della ricerca
constexpr float OPT_W = 640, OPT_H = 720, OPT_MARGIN = 48, OPT_TOP_MIN = 24;
constexpr float OPT_INFO_FRAC = 0.6f; // l'informazione sull'aggiornamento occupa questa parte della larghezza del pannello
constexpr float OPT_SEARCH_W = 240;
constexpr float GOTO_W = 600;      // pannello "Vai a": larghezza massima
constexpr int GOTO_ROWS = 12;      // pannello "Vai a": voci visibili prima di scorrere
// "Vai a": le sottocartelle in memoria più vecchie di GOTO_STALE (ms) si rileggono; una lettura chiesta e
// mai arrivata (rete lenta) si richiede dopo GOTO_ASK_AGAIN (ms)
constexpr double GOTO_STALE = 10000, GOTO_ASK_AGAIN = 30000;
constexpr float GOTO_NAME_MAX = 0.6f; // pannello "Vai a": spazio massimo del nome, il resto al percorso
constexpr int GOTO_RUN_WAIT_MAX = 1500; // "Vai a": quanto Invio aspetta la verifica del comando (ms), poi apre la voce scelta
constexpr float MENU_KEYBOARD_X = 48; // menu aperto da tastiera sullo sfondo o in elenco: distanza dall'inizio della lista
constexpr double MENU_AIM_HOLD = 400; // ms: dopo un menu chiuso da sé (cambiati i file), Invio e Canc non fanno niente
// Pannello di anteprima: larghezza (a destra) e altezza (in basso) predefinite e minime
// (impostazioni.txt le cambia), massime in frazione della finestra; in basso la lista sopra tiene
// almeno PREVIEW_LIST_ROWS righe; icona grande per i file senza anteprima
constexpr float PREVIEW_W = 360, PREVIEW_MIN = 220, PREVIEW_MAX = 0.5f;
constexpr float PREVIEW_H = 280, PREVIEW_HMIN = 140;
constexpr int PREVIEW_LIST_ROWS = 4;
constexpr float PREVIEW_ICON = 96;
constexpr float PREVIEW_SAVED_MAX = 8000; // larghezza o altezza letta da un file: oltre, un numero scritto a mano sbagliato
constexpr int PREVIEW_FIT_TOL = 2;        // px di differenza tra l'immagine pronta e la misura voluta, sotto cui non si rilegge
// Nodi richiudibili nell'anteprima formattata: quadratino con + o − in una colonna a sinistra del
// testo, larga NODE_BOX + GAP_M; segno a GAP_XS dal bordo del quadratino
constexpr float NODE_BOX = 9;
// Nodo XML chiuso con un tag che chiude troppo largo: la parte dello spazio che il tag che chiude ha
// almeno, il resto al testo prima (tutti e due tagliati con "…")
constexpr float XML_CLOSE_SHARE = 0.5f;
// Markdown letto nell'anteprima (DESIGN.md §7): rientro di un livello di elenco o di citazione, che è
// anche la colonna del segno di una voce (i titoli, MD_H1 e MD_H2, in core/theme.h)
constexpr float MD_INDENT = 24;
// Vista a icone: lato del riquadro delle miniature per ogni livello di zoom, da 20% a 100% (Ctrl+rotellina;
// Ctrl+Shift+4/5/6 portano a 40, 70 e 100%: ZOOM_SMALL, ZOOM_MEDIUM, ZOOM_LARGE in app.h); icona
// dei file senza miniatura in frazione del riquadro; righe del nome sotto la miniatura
constexpr float THUMB_PX[9] = { 64, 80, 96, 112, 128, 160, 192, 224, 256 };
constexpr float THUMB_ICON = 0.5f;
constexpr double THUMB_UPLOAD_MS = 0.25; // miniature: tempo massimo, per frame, di caricamenti sulla GPU (il resto al frame dopo)
constexpr int GRID_NAME_LINES = 2;
constexpr float LIST_COL_W = 300;  // vista Elenco (zoom 10%): larghezza di una colonna di voci

// --- movimento e attese (ms) ------------------------------------------------------------
constexpr float TAU_TAB_LINE = 30; // indicatore della scheda attiva
constexpr int NOTICE_RENEW = NOTICE_INFO / 2; // un avviso che vale finché dura un lavoro ("Estrazione…") si rinnova prima di scadere
// Anteprima: una lettura che dura più di così (rete) non trattiene la successiva, che parte su
// un altro thread. Il contenuto di una cartella si legge al massimo per PREVIEW_DIR_READ (sul
// thread; poi "+" dopo i numeri, come oltre le 5000 voci)
constexpr int PREVIEW_SLOW = 300, PREVIEW_DIR_READ = 300;
// Trascinamento dei file
constexpr int DRAG_SPRING = 500;   // fermi su una scheda: si apre
constexpr int DRAG_TICK = 16;      // passo del timer durante il trascinamento (scorrimento, disegno)
constexpr float DRAG_GAP = 0.25f;  // tra i preferiti: fascia in alto e in basso di una voce che inserisce
constexpr float TAB_WINDOW_GRAB = 0.125f; // scheda lasciata fuori dalla finestra: la finestra nuova nasce con il mouse a questa frazione della sua larghezza dal bordo sinistro
constexpr float GUIDE_SIDE = 40, GUIDE_GAP = 6; // scheda trascinata: lato di un riquadretto di guida e distanza tra due riquadretti della croce
// Lavoro in background
constexpr int NET_WATCH_WAIT = 5000; // ms: quanto la disconnessione di un'unità di rete aspetta che gli osservatori chiudano le cartelle (in tutto, non per riquadro)
constexpr int WATCH_BATCH = 50;    // notifiche della cartella aperta raggruppate: al massimo una ricarica ogni tanto
constexpr int SIDE_RELOAD = 5000;  // tornando a [z]f, unità e preferiti si rileggono se più vecchi di così
constexpr int SESSION_SAVE_DELAY = 1000; // schede.txt dopo un cambio di schede o di posto: una scrittura per una serie di cambi (sessionTouch)
constexpr int SESSION_END_GRACE = 5000;    // dopo un WM_ENDSESSION: un salvataggio più tardi vuol dire che il processo è rimasto vivo (sessionOnTimer)
constexpr int SESSION_REOPEN_GRACE = 10000; // finestre riaperte dopo un crash: per questo tempo un altro crash non le riapre (sessionStartLines)
constexpr int CRASH_WAIT_MS = 2000;     // un secondo crash mentre il primo scrive il registro (crashFilter): attesa massima, poi il sistema fa il suo
constexpr int PROFILE_LOCK_WAIT = 1000; // profili.txt: attesa massima del mutex delle altre finestre (rilettura e rinomina), poi si scrive lo stesso
constexpr int PROFILE_RETRY = 5000;     // profili.txt non scritto (non si apre, antivirus): il tentativo dopo…
constexpr int PROFILE_RETRY_MAX = 12;   // …e quanti di fila (un minuto), poi un avviso e il tentativo all'uscita
constexpr int ZIP_TEMP_KEEP = 3 * 24 * 3600 * 1000; // file estratti da uno zip (%TEMP%\z-f): tolti all'estrazione dopo questo tempo
// Copia nella stessa cartella ("nome (2)", fileops.cpp): da tante copie in su si leggono i nomi della
// cartella una volta (5.000 nomi in locale: 5,1 ms invece di 153); sotto, due richieste per copia
// costano meno che elencare una cartella enorme in rete per una copia sola (scelta di Zyruel, 30/11/2026)
constexpr int COPY_NAMES_DIR_READ = 8;
// Dimensione delle cartelle (dirsize.cpp): un totale vale DS_FRESH, poi una richiesta lo riconta;
// il tooltip vede il parziale ogni DS_PROGRESS; la cache oltre il suo limite si pulisce
// al massimo ogni DS_TRIM_EVERY
constexpr int DS_FRESH = 60000, DS_PROGRESS = 100, DS_TRIM_EVERY = 15000;
// Filtro o gruppi per Dimensione: la vista si rifà coi totali arrivati al più ogni DS_REFILTER.
// Più lungo di WATCH_BATCH perché in una cartella enorme un rifiltro costa qualche ms (WinSxS, filtro
// e gruppi per Dimensione: circa 6,4) e i totali arrivano per tutto il conto: così è circa il 3% del thread
constexpr int DS_REFILTER = 250;
// Salto dei dialoghi Apri e Salva (filedlg.cpp, sul suo thread): ogni FD_POLL si guarda se il
// dialogo è pronto, per al massimo FD_WAIT_MAX; poi FD_SETTLE di margine (prima, il comando fa
// cadere il programma del dialogo). Attesa massima di una risposta del dialogo: FD_MSG_WAIT per il
// campo del nome, FD_OK_WAIT per Apri/Salva (che entra nella cartella)
constexpr int FD_POLL = 25, FD_WAIT_MAX = 3000, FD_SETTLE = 150;
constexpr int FD_MSG_WAIT = 500, FD_OK_WAIT = 2000;

// --- registro dei rallentamenti (z-f-log.txt, ms) -----------------------------------------
constexpr double LOG_MENU = 50;    // menu completo della shell e suoi comandi, sul loro thread (costano sempre: si segna solo se esagera)
constexpr double LOG_GOTO = 8;     // ricerca di "Vai a"
constexpr double LOG_RUN = 150;    // verifica di un file o di un comando di "Vai a", sul suo thread (dischi e registro)
constexpr double LOG_RUN_WAIT = 50; // Invio in "Vai a" che ha aspettato l'esito della verifica (dal tasto all'esecuzione)
constexpr double LOG_ZIP = 100;   // zip: lettura della directory centrale, estrazione (sul loro thread)
constexpr double LOG_FS = 100;    // rinomina, cartella nuova, file nuovo (fsRun, sul suo thread)
} // namespace ui
