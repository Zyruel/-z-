// [z]t — i messaggi interni di [z]t e la parte dello stato della finestra che leggono i thread.
// Incluso da z-t.cpp dopo core/base.h: i numeri da WM_APP + 1 a WM_APP + 47 (quelli del motore sono
// in core/base.h).

#include "risorse.h" // ID delle risorse (ZF_ICON), in comune con app\z-t\z-t.rc

#define WM_APP_PROCS   (WM_APP + 1) // una lettura dei processi (procs.cpp): lParam ProcSnap*
#define WM_APP_SETLOAD (WM_APP + 2) // impostazioni.txt letto all'avvio (main.cpp): lParam SetLoad*
#define WM_APP_DETAIL  (WM_APP + 3) // il dettaglio di un processo, letto su un thread (dettaglio.cpp): lParam DetailRes*
#define WM_APP_ACTDONE (WM_APP + 4) // l'esito di "Apri percorso" o della richiesta dei diritti, su un thread (azioni.cpp): lParam ActDone*
#define WM_APP_EXTRA   (WM_APP + 5) // un lotto delle letture lente per le colonne (dettaglio.cpp, extraRun): lParam ExtraRes*
#define WM_APP_HOLD    (WM_APP + 6) // chi tiene aperto il percorso del filtro (aperti.cpp, holdRun): lParam HoldRes*
#define WM_APP_SVCS    (WM_APP + 7) // una lettura dei servizi (servizi.cpp): lParam SvcSnap*
#define WM_APP_SVCDONE (WM_APP + 8) // i passaggi e l'esito di Avvia, Ferma o Riavvia, su un thread (servizi-azioni.cpp): lParam SvcDone*
#define WM_APP_RUNS    (WM_APP + 9) // una lettura delle App di avvio (run.cpp): lParam RunSnap*
#define WM_APP_RUNDONE (WM_APP + 10) // l'esito di Accendi o Spegni, su un thread (run.cpp): lParam RunDone*
#define WM_APP_RUNNET  (WM_APP + 11) // un exe di un'App di avvio che sta su un altro PC (run.cpp): lParam RunNetDone*

// I campi di [z]t nella parte della finestra che leggono i thread (WinLive, core/work.h): nessuno
struct WinLiveExtra {};
