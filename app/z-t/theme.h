// [z]t — misure e tempi degli elementi solo di [z]t (quelli della suite sono in core/theme.h).
// Misure in px a scala 100%, con px(); tempi in ms. Le regole sono in docs/z-t/DESIGN.md.

namespace ui {
// Colonne dei processi: larghezze predefinite (Nome prende lo spazio che avanza)
// (CPU_W lascia posto a "Sospeso", DESIGN §5). I numeri che hanno bisogno di più spazio, col carattere di
// adesso, lo prendono da colNeed (colonne.cpp)
constexpr float PID_W = 64, CPU_W = 68, MEM_W = 88, IO_W = 80;
// Quelle che si scelgono (DESIGN §4): il testo lungo ha più spazio, i numeri quanto "1.234.567"
constexpr float DESC_W = 200, USER_W = 120, CMD_W = 320, PATH_W = 300, START_W = 132, SVC_W = 200;
constexpr float THREADS_W = 68, HANDLES_W = 76, PRIO_W = 120, COMMIT_W = 92, CONN_W = 100, TYPE_W = 128; // TYPE_W: "App con finestre"
// Colonne dei Servizi (DESIGN §7): Stato quanto "Arresto…", Avvio quanto "Automatico (ritardato)"
constexpr float SVC_STATE_W = 96, SVC_START_W = 176, SVC_KEY_W = 150, SVC_ACCOUNT_W = 180;
// Colonne delle App di avvio (DESIGN §7): Dove quanto "Cartella dell'utente", Stato quanto il titolo con
// l'imbuto (l'interruttore, SWITCH_W del motore, ci sta)
constexpr float RUN_PUB_W = 180, RUN_WHERE_W = 150, RUN_STATE_W = 72;
// Le App di avvio si leggono a ogni apertura della parte (registro, cartelle, la versione di ogni exe):
// oltre LOG_RUN ms sul thread nel registro; accendere o spegnere oltre LOG_RUN_SET
constexpr double LOG_RUN = 300, LOG_RUN_SET = 200;
// Oltre RUN_PART ms, guardati tra un exe e l'altro e prima di ogni app in pacchetto, le voci arrivano senza aspettare
// ciò che manca
constexpr double RUN_PART = 50;
constexpr float NAME_MIN = 160;    // spazio minimo della colonna Nome, dall'inizio della lista
// Lettura dei servizi (servizi.cpp): ogni READ_PERIOD con la parte Servizi che si vede, ogni SVC_IDLE
// altrimenti (serve solo il numero degli avviati nella barra laterale). Oltre LOG_SVC ms sul thread
// nel registro: la lettura che apre la parte, e quella dopo un'azione, leggono la configurazione di tutti i
// servizi (88 ms per 292 il 12/12/2026), le altre 1 ms più la configurazione di SVC_CFG_TURN servizi
constexpr int SVC_IDLE = 10000;
constexpr double LOG_SVC = 200;
// La configurazione di un servizio (avvio, account, percorso) si rilegge a turno: SVC_CFG_TURN per giro, 4 ms
// al secondo sul thread (misurati il 01/01/2027), e mezzo minuto per vedere un cambio su 300 servizi
constexpr int SVC_CFG_TURN = 10;
// Azioni sui servizi (DESIGN §7): il thread guarda ogni SVC_POLL ms. Senza progressi per SVC_SLOW un arresto o
// un avvio si dice ancora in corso e l'azione finisce; Riavvia lo dice e aspetta ancora, fino a SVC_GIVEUP.
// Anche con dei progressi, al più SVC_MAX per passaggio. Un servizio avviato si guarda per altri SVC_SETTLE:
// chi parte male cade subito. Chiudendo [z]t si aspetta al più SVC_CLOSE_WAIT
constexpr int SVC_POLL = 100, SVC_SLOW = 20000, SVC_GIVEUP = 120000, SVC_MAX = 300000, SVC_SETTLE = 500, SVC_CLOSE_WAIT = 60000;
// Dopo l'azione la lettura ha SVC_HOLD ms per dire lo stato nuovo, e fino ad allora la riga dice "Avvio…" o
// "Arresto…" (una lettura già partita è di prima). Il lavoro sul suo thread oltre LOG_SVC_ACT ms va nel registro
constexpr double SVC_HOLD = 3000, LOG_SVC_ACT = 2000;
// Lettura dei processi (DESIGN §8): la seconda presto, perché la CPU è la differenza tra due letture,
// poi una al secondo. READ_HOLD (DESIGN §3, "Un valore che invecchia") è quanto un valore vale senza una misura
// nuova: una differenza tra due letture più lontane non si fa, e un numero che nessuna lettura ha rinnovato da
// più tempo torna vuoto. Il PC ha dormito, tra due letture, se l'orologio che conta anche la sospensione è andato
// avanti di SLEEP_MIN ms più dell'altro. *Proposta*
constexpr int READ_SECOND = 250, READ_PERIOD = 1000, READ_HOLD = 10000;
constexpr double SLEEP_MIN = 500;
constexpr int STALE_LATE = 50; // ms oltre READ_HOLD del timer che se ne accorge: non arriva mai prima della scadenza
// A ordine fermo le righe dei processi finiti restano in tabella: oltre GONE_MAX quelle fuori vista se ne vanno.
// *Proposta*
constexpr int GONE_MAX = 200;
// Una lettura più vicina di così alla precedente (la ripresa subito dopo un giro) non dà la CPU: i
// tempi di Windows vanno a scatti di 15,6 ms e su pochi ms darebbero picchi finti
constexpr int READ_SOON = 125;
// Ordine fermo (DESIGN §4): dopo un tasto che muove il cursore l'ordine resta fermo così tanto
constexpr int FREEZE_KEYS = 3000;
// Soglie del registro di [z]t: lettura sul thread e lavoro del thread dell'interfaccia oltre i tempi
// del DESIGN §8 (2 ms e 0,5 ms) con un margine: si scrive solo ciò che è davvero fuori
constexpr double LOG_READ = 8, LOG_MERGE = 4;
// Le letture lente per le colonne (Descrizione, Utente, Riga di comando: dettaglio.cpp, extraRun): a lotti
// di EXTRA_CHUNK processi, così le righe che si vedono (le prime) si riempiono subito; il lavoro intero sul
// suo thread oltre LOG_EXTRA ms va nel registro (un exe diverso costa 1–5 ms di disco: 150 exe sono mezzo
// secondo, e va bene perché non aspetta nessuno). CELL_MAX: caratteri di una cella che si disegnano e si
// misurano (una riga di comando arriva a 32.000: una colonna non ne mostra più di qualche centinaio)
constexpr int EXTRA_CHUNK = 40;
constexpr double LOG_EXTRA = 3000;
constexpr int CELL_MAX = 400;
// Sotto questo valore (% di CPU, MB) un decimale scriverebbe 0,0: la cella resta vuota (DESIGN §4) e per la
// CPU è anche il limite della fascia "Inattivo" del filtro
constexpr double DEC_MIN = 0.05;
// Le tabelle in più della lettura (servizi, connessioni, finestre) costano nel giro del thread: oltre
// LOG_OPT ms nel registro
constexpr double LOG_OPT = 6;
// --prova-avvio: quante letture e quanti frame misurare, e il tempo dopo cui chiude comunque (8
// letture ne chiedono 7 s; senza GPU i frame non arrivano)
constexpr int PROBE_READS = 8, PROBE_FRAMES = 120, PROBE_READ_WAIT = 20000;
// Azioni (DESIGN §5): dopo "Chiudi" il processo ha CLOSE_WAIT ms per chiudersi da solo; poi la riga
// chiede la conferma. LOG_ACT: un'azione sul thread dell'interfaccia oltre questi ms va nel registro.
// ELEVATE_WAIT: il [z]t con i diritti aspetta al più così che quello di prima finisca, poi va avanti lo stesso
constexpr int CLOSE_WAIT = 2000, ELEVATE_WAIT = 5000;
constexpr double LOG_ACT = 4;
constexpr double SUSPEND_HOLD = 2500; // dopo Sospendi/Riprendi la lettura non cambia lo stato per questi ms: una già in corso è di prima
constexpr double SUSPEND_LATE = 10000; // un lavoro di sospensione ancora in corso dopo questi ms: l'avviso dice da quanto
constexpr double LOG_SUSPEND = 50; // sospendi/riprendi sul suo thread oltre questi ms va nel registro (aspetta i thread di ogni processo)
// Pannello di dettaglio (DESIGN §6): larghezza predefinita, minima e massima (la metà della finestra)
constexpr float DETAIL_W = 320, DETAIL_MIN = 220, DETAIL_MAX = 0.5f;
constexpr float DETAIL_W_FILE_MAX = 8000; // la larghezza letta da impostazioni.txt: un valore più grande è un file rovinato
constexpr float DETAIL_GRAPH_H = 28; // altezza di un grafico degli ultimi 60 secondi
constexpr int HIST_N = 60;         // i secondi che ogni processo ricorda (CPU e Memoria del pannello)
constexpr int DETAIL_SLOW = 300;   // il dettaglio che arriva dopo più di così nel registro (thread)
// Il dettaglio si chiede quando il cursore si ferma da DETAIL_DELAY ms (scorrendo con le frecce non si
// legge niente), e si rilegge dopo DETAIL_REFRESH se il cursore resta lì: servizi e connessioni cambiano
constexpr int DETAIL_DELAY = 80, DETAIL_REFRESH = 5000;
// Si legge un dettaglio alla volta; uno che ci mette più di DETAIL_LATE ms (un exe su un server lento) non ferma gli altri,
// fino a DETAIL_FLY insieme. Proposta
constexpr int DETAIL_LATE = 1000, DETAIL_FLY = 4;
constexpr int DETAIL_LIST = 6;     // al più tante voci per elenco (figli, servizi): poi "+ altri"
constexpr int DETAIL_PATH_LINES = 3, DETAIL_CMD_LINES = 4; // righe del percorso e della riga di comando: poi i puntini
constexpr size_t DETAIL_WRAP_MAX = 600;  // caratteri di un testo che si spezzano in righe (il resto sono i puntini)
constexpr size_t TIP_FULL_MAX = 4000;    // il tooltip di un testo troncato del pannello: oltre, i puntini (la riga di comando arriva a 32.000)
constexpr int TIP_UNDER_ROWS = 3;        // le righe che quel tooltip lascia alle spiegazioni, quando il testo riempie la finestra
constexpr size_t DETAIL_CACHE = 64;      // processi di cui si tiene il dettaglio letto
constexpr size_t DESC_CACHE = 2048;      // descrizioni per percorso dell'exe (colonna Descrizione): oltre, si ricomincia
constexpr size_t TIP_CMD_MAX = 200; // la riga di comando nel tooltip di una riga: oltre, i puntini
// File aperti (aperti.cpp, DESIGN §6): l'elenco di tutti gli handle del sistema comincia con OPEN_HANDLES_BUF
// byte (130.000 handle ne prendono 8 MB) e non va oltre OPEN_HANDLES_MAX; un percorso arriva a PATH_MAX_W
// caratteri, il limite di Windows, e quasi sempre sta in OPEN_PATH_MAX (sullo stack); scritto nel filtro si cerca dopo
// HOLD_DELAY ms dall'ultimo tasto (non a ogni lettera); la ricerca sul thread oltre LOG_HOLD ms va nel registro
constexpr size_t OPEN_HANDLES_BUF = 8u << 20, OPEN_HANDLES_MAX = 128u << 20;
constexpr DWORD OPEN_PATH_MAX = 1024, PATH_MAX_W = 32767;
// Il nome di un handle si chiede su un thread di servizio (nomi.cpp): fermo sullo stesso handle per
// OPEN_NAME_WAIT ms (tra una e due attese, in pratica) lo si abbandona. Al più OPEN_STUCK_MAX abbandonati
// insieme; poi nessun nome si chiede finché uno non torna. Proposta
constexpr DWORD OPEN_NAME_WAIT = 100;
constexpr int OPEN_STUCK_MAX = 16;
constexpr int HOLD_TEXT_LINES = 4; // la frase della lista vuota va a capo fino a tante righe: la fine dice che cosa non si sa
constexpr int HOLD_DELAY = 300;
constexpr double LOG_HOLD = 600;
// I totali della barra laterale (totali.cpp, DESIGN §3): i dischi fisici cercati (\\.\PhysicalDrive0…N, i
// numeri possono avere buchi), e sotto MEM_GB_DEC GB di memoria in tutto la memoria si scrive con un decimale
constexpr int DISK_MAX = 16;
constexpr int NET_RESCAN = 10;     // ogni quanti giri si rifà l'elenco delle schede di rete (una scheda nuova compare entro 10 s)
constexpr double MEM_GB_DEC = 10;
// Le letture di Prestazioni (totali.cpp, DESIGN §7): al più GPU_ENGINES motori per scheda (misurati 15 sulla
// RTX, 25 su una scheda dello schermo remoto; quelli oltre non contano). Nel registro un giro di PDH oltre
// LOG_GPU ms e la sua apertura (una volta, 250–380 ms misurati) oltre LOG_GPU_OPEN
constexpr int GPU_ENGINES = 64;
// Una scheda che PDH dà e DXGI non conosce ancora (collegata a caldo): i nomi si richiedono ogni GPU_AGAIN giri, al
// più GPU_AGAIN_MAX volte. Poi è una scheda senza nome (quella dello schermo remoto) e non costa più niente. *Proposta*
constexpr int GPU_AGAIN = 10, GPU_AGAIN_MAX = 6;
constexpr double LOG_GPU = 4, LOG_GPU_OPEN = 600;
// La pagina di Prestazioni (prestazioni.cpp, DESIGN §7): i grafici in due colonne, una se ognuna sarebbe più
// stretta di PERF_COL_MIN; l'altezza di un grafico (senza il nome sopra e la riga delle letture sotto); i
// grafici "Per processore" larghi almeno PERF_EACH_MIN e alti PERF_EACH_H. Proposta, da vedere a schermo
constexpr float PERF_COL_MIN = 360, PERF_GRAPH_H = 120, PERF_EACH_MIN = 120, PERF_EACH_H = 48;
} // namespace ui
