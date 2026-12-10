// [z]t — misure e tempi degli elementi solo di [z]t (quelli della suite sono in core/theme.h).
// Misure in px a scala 100%, con px(); tempi in ms. Le regole sono in docs/z-t/DESIGN.md.

namespace ui {
// Colonne dei processi: larghezze predefinite (Nome prende lo spazio che avanza)
constexpr float PID_W = 64, CPU_W = 56, MEM_W = 88, IO_W = 80;
constexpr float NAME_MIN = 160;    // spazio minimo della colonna Nome, dall'inizio della lista
// Lettura dei processi (DESIGN §8): la seconda presto, perché la CPU è la differenza tra due letture,
// poi una al secondo. Una lettura con la precedente più vecchia di READ_STALE periodi (dopo la
// finestra ridotta a icona) non dà la CPU: sarebbe la media di tutta la pausa
constexpr int READ_SECOND = 250, READ_PERIOD = 1000;
constexpr float READ_STALE = 2;
// Una lettura più vicina di così alla precedente (la ripresa subito dopo un giro) non dà la CPU: i
// tempi di Windows vanno a scatti di 15,6 ms e su pochi ms darebbero picchi finti
constexpr int READ_SOON = 125;
// All'avvio il primo frame aspetta la prima lettura e impostazioni.txt al massimo così tanto (come la
// prima cartella di [z]f): così compare già pieno
constexpr int FIRST_WAIT = 100;
// Ordine fermo (DESIGN §4): dopo un tasto che muove il cursore l'ordine resta fermo così tanto
constexpr int FREEZE_KEYS = 3000;
// Soglie del registro di [z]t: lettura sul thread e lavoro del thread dell'interfaccia oltre i tempi
// del DESIGN §8 (2 ms e 0,5 ms) con un margine: si scrive solo ciò che è davvero fuori
constexpr double LOG_READ = 8, LOG_MERGE = 4;
// --prova-avvio: quante letture e quanti frame misurare, e il tempo dopo cui chiude comunque (8
// letture ne chiedono 7 s; senza GPU i frame non arrivano)
constexpr int PROBE_READS = 8, PROBE_FRAMES = 120, PROBE_READ_WAIT = 20000;
} // namespace ui
