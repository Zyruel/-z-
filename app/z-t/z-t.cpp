// [z]t — task manager per Windows. Win32 + Direct3D 11, nessun framework UI.
//
// Unity build: questo è l'unico file che si compila; include i file del motore (core/, in comune con
// le altre app della suite) e i moduli di [z]t nell'ordine in cui dipendono l'uno dall'altro.
//
// Regola d'oro: il thread dell'interfaccia non tocca mai il disco e non aspetta niente; i processi si
// leggono su un thread (procs.cpp).

#include "id.h"       // versione, nome delle finestre, nome del registro (prima di core/base.h)
// Il motore serve tutte le app della suite: una sua funzione che [z]t non usa (le finestre
// secondarie, il menu a comparsa…) la usa [z]f, e non è codice morto. zig
// avviserebbe per ognuna (-Wunused-function): l'avviso tace solo sui file del motore, fino a
// core/stato.cpp; quelli di [z]t, dopo, lo hanno
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#endif
#include "../../core/base.h"  // include di sistema, tempo, registro dei rallentamenti, messaggi del motore
#include "messaggi.h" // messaggi interni di [z]t, i suoi campi in WinLive (WinLiveExtra)
#include "../../core/work.h"  // lavoro sui thread: avvio, consegna, lavoro periodico, generazioni
#include "../../core/theme.h" // colori, misure e tempi dell'interfaccia (regole in docs/core/DESIGN.md)
#include "theme.h"    // misure e tempi solo di [z]t (colonne, lettura, ordine fermo)
#include "../../core/gfx.cpp" // D3D11: device, swapchain, shader, quad
#include "../../core/text.cpp" // glifi, testo, casella di testo, appunti
#include "../../core/table.h" // la tabella, i dati: ordine, filtri, valori, gruppi
struct MenuExtra {};  // [z]t non aggiunge campi al menu del motore
#include "../../core/ui.h" // stato dell'interfaccia di una finestra (UiState, UI), menu, px()
#include "../../core/anim.h" // animazioni: approach, evidenziazione che sfuma, easeOut
#include "../../core/app-richiami.h" // ciò che il motore chiede all'app: le dichiarazioni dei richiami
#include "../../core/icons.cpp" // icone della shell: thread, code, atlante
#include "../../core/shortcuts.cpp" // scorciatoie: testo dal tasto, tasto del comando (la tabella è dell'app)
#include "../../core/draw.cpp" // pannelli, voci e barre degli elenchi, barre in fondo
#include "../../core/graph.cpp" // il grafico degli ultimi secondi (Prestazioni)
#include "../../core/menu.cpp" // il menu: misura, posto, scorrimento, tastiera, disegno
#include "../../core/table-cols.cpp" // la tabella, le colonne: definizioni, disposizione, larghezze, intestazione
#include "../../core/table-rows.cpp" // la tabella, le righe: selezione, scorrimento, tastiera, fondo e cursore, barra del filtro
#include "../../core/sidebar.cpp" // la barra laterale: stato, larghezza e bordo, scorrimento, voci con la barra d'uso
#include "../../core/notice.h" // gli avvisi: testo, tipo, scadenza
#include "../../core/stats.cpp" // il pannello F12
#include "../../core/chrome.cpp" // la cornice: area non client, – □ ×, menu di sistema, icona della finestra
struct WinStartExtra {}; // [z]t ha una finestra sola: niente campi per aprirne altre
#include "../../core/windows.cpp" // le finestre del processo, le impostazioni alle altre
#include "../../core/utente.cpp" // chi sta usando il PC, e la porta della sua cartella dei dati (prima di settings.cpp)
#include "../../core/settings.cpp" // cartella dei dati, salvataggio su un thread, tema, impostazioni.txt
#include "../../core/update.cpp" // aggiornamento dalle Release di GitHub
#include "../../core/hybrid.cpp" // WARP all'avvio, poi GPU; GPU persa
#include "../../core/loop.cpp" // il frame, il ciclo e i messaggi comuni della finestra (uiWindowProc)
#include "../../core/avvio.cpp" // l'avvio di una finestra: DPI, Direct3D in parallelo, classe, comparsa, prime letture
struct TooltipExtra {}; // [z]t non aggiunge campi al tooltip del motore
#include "../../core/tooltip.cpp" // il tooltip: stato, chiusura, disegno
#include "../../core/stato.cpp" // lo stato del motore di una finestra: coreStateNew, coreStateFree
#include "../../core/popup.cpp" // il menu a comparsa: lo chiamano menu.cpp e draw.cpp (popupChosen, popupItemIcon), [z]t non ne apre
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "totali.cpp" // i totali del sistema per la barra laterale, letti dal thread dei processi (prima di app.h, che li tiene)
#include "app.h"      // stato della finestra, processi, colonne
#include "colonne.cpp" // le celle, i processi come righe della tabella del motore, i gruppi, i menu delle colonne
#include "storia.cpp" // la storia dei grafici con i vuoti, per Prestazioni e per il pannello di dettaglio
#include "procs.cpp"  // la lettura dei processi su un thread, la vista e l'ordine fermo
#include "devservizi.cpp" // un gestore dei servizi finto per le prove (ZF_DEV; prima di chi usa i servizi)
#include "devguard.cpp" // la build di prova agisce solo sui processi di prova (ZF_DEV; prima di chi agisce)
#include "servizi.cpp" // i servizi: lettura, righe della tabella, vista; il cambio di parte
#include "servizi-azioni.cpp" // Avvia, Ferma, Riavvia: il thread, l'esito, la finestra chiusa che aspetta
#include "utente.cpp" // il registro e le variabili di chi sta usando il PC, di cui sono le App di avvio dell'utente
#include "pacchetti.cpp" // le App di avvio in pacchetto: stato dal registro, nome ed exe dal manifesto
#include "run.cpp"    // le App di avvio: lettura, righe della tabella, interruttore, accendere e spegnere
#include "azioni.cpp" // le azioni sui processi, il menu, la conferma sul posto, i diritti
#include "nomi.cpp"   // il percorso di un handle di un altro processo, con un'attesa massima
#include "aperti.cpp" // i file aperti: chi tiene aperto un percorso, quali file tiene aperti un processo
#include "dettaglio.cpp" // il pannello di dettaglio
#include "barra.cpp"  // la barra laterale: le parti e i totali
#include "prestazioni.cpp" // Prestazioni: la storia dei grafici e la pagina
#include "render.cpp" // layout e disegno di un frame
#include "input.cpp"  // tastiera, mouse, messaggi, richiami del motore, impostazioni
#include "main.cpp"   // avvio
