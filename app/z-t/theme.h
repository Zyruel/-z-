// [z]t — misure e tempi degli elementi solo di [z]t (quelli della suite sono in core/theme.h).
// Misure in px a scala 100%, con px(); tempi in ms. Le regole sono in docs/z-t/DESIGN.md.

namespace ui {
// Colonne dei processi: larghezze predefinite (Nome prende lo spazio che avanza)
// (CPU_W lascia posto a "Sospeso", DESIGN §5)
constexpr float PID_W = 64, CPU_W = 68, MEM_W = 88, IO_W = 80;
constexpr float NAME_MIN = 160;    // spazio minimo della colonna Nome, dall'inizio della lista
// Lettura dei processi (DESIGN §8): la seconda presto, perché la CPU è la differenza tra due letture,
// poi una al secondo. Una lettura con la precedente più vecchia di READ_STALE periodi (dopo la
// finestra ridotta a icona) non dà la CPU: sarebbe la media di tutta la pausa
constexpr int READ_SECOND = 250, READ_PERIOD = 1000;
constexpr float READ_STALE = 2;
// Una lettura più vicina di così alla precedente (la ripresa subito dopo un giro) non dà la CPU: i
// tempi di Windows vanno a scatti di 15,6 ms e su pochi ms darebbero picchi finti
constexpr int READ_SOON = 125;
// Ordine fermo (DESIGN §4): dopo un tasto che muove il cursore l'ordine resta fermo così tanto
constexpr int FREEZE_KEYS = 3000;
// Soglie del registro di [z]t: lettura sul thread e lavoro del thread dell'interfaccia oltre i tempi
// del DESIGN §8 (2 ms e 0,5 ms) con un margine: si scrive solo ciò che è davvero fuori
constexpr double LOG_READ = 8, LOG_MERGE = 4;
// --prova-avvio: quante letture e quanti frame misurare, e il tempo dopo cui chiude comunque (8
// letture ne chiedono 7 s; senza GPU i frame non arrivano)
constexpr int PROBE_READS = 8, PROBE_FRAMES = 120, PROBE_READ_WAIT = 20000;
// Azioni (DESIGN §5): dopo "Chiudi" il processo ha CLOSE_WAIT ms per chiudersi da solo; poi la riga
// chiede la conferma. LOG_ACT: un'azione sul thread dell'interfaccia oltre questi ms va nel registro.
// ELEVATE_WAIT: il [z]t con i diritti aspetta al più così che quello di prima finisca
constexpr int CLOSE_WAIT = 2000, ELEVATE_WAIT = 5000;
constexpr double LOG_ACT = 4;
constexpr double SUSPEND_HOLD = 2500; // dopo Sospendi/Riprendi la lettura non cambia lo stato per questi ms: una già in corso è di prima
constexpr double SUSPEND_LATE = 10000; // un lavoro di sospensione ancora in corso dopo questi ms: l'avviso dice da quanto
constexpr double LOG_SUSPEND = 50; // sospendi/riprendi sul suo thread oltre questi ms va nel registro (aspetta i thread di ogni processo)
// Pannello di dettaglio (DESIGN §6): larghezza predefinita, minima e massima (la metà della finestra)
constexpr float DETAIL_W = 320, DETAIL_MIN = 220, DETAIL_MAX = 0.5f;
constexpr int DETAIL_W_FILE_MAX = 8000; // la larghezza letta da impostazioni.txt: un valore più grande è un file rovinato
constexpr float DETAIL_GRAPH_H = 28; // altezza di un grafico degli ultimi 60 secondi
constexpr int HIST_N = 60;         // i secondi che ogni processo ricorda (CPU e Memoria del pannello)
constexpr int DETAIL_SLOW = 300;   // il dettaglio che arriva dopo più di così nel registro (thread)
// Il dettaglio si chiede quando il cursore si ferma da DETAIL_DELAY ms (scorrendo con le frecce non si
// legge niente), e si rilegge dopo DETAIL_REFRESH se il cursore resta lì: servizi e connessioni cambiano
constexpr int DETAIL_DELAY = 80, DETAIL_REFRESH = 5000;
constexpr int DETAIL_LIST = 6;     // al più tante voci per elenco (figli, servizi): poi "+ altri"
constexpr int DETAIL_PATH_LINES = 3, DETAIL_CMD_LINES = 4; // righe del percorso e della riga di comando: poi i puntini
constexpr size_t DETAIL_WRAP_MAX = 600;  // caratteri di un testo che si spezzano in righe (il resto sono i puntini)
constexpr size_t DETAIL_WRAP_SHORT = 24; // sotto questi caratteri non si ricorda: costa meno della chiave
constexpr size_t DETAIL_CACHE = 64;      // processi di cui si tiene il dettaglio letto
constexpr size_t DETAIL_WRAP_MEMO = 32; // testi spezzati ricordati (percorso, comando), poi si ricomincia
constexpr size_t TIP_CMD_MAX = 200; // la riga di comando nel tooltip di una riga: oltre, i puntini
constexpr float DETAIL_BAR_GAP_MIN = 3; // barre del grafico più larghe di così (px) lasciano 1 px di spazio tra l'una e l'altra
constexpr float DETAIL_BAR_ALPHA = 0.85f; // le barre dei grafici, appena sotto il pieno
// Lo scudo dei diritti nella barra in fondo (DESIGN §5): Shield di Segoe MDL2/Fluent, non nel motore
constexpr uint32_t IC_SHIELD = 0xEA18;
} // namespace ui
