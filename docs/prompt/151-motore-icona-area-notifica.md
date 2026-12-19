# 151 · Correzioni del motore: l'icona nell'area di notifica
Stato: in corso · Dopo: — (il 150 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Le correzioni di `core/tray.cpp` rimaste dal controllo del prompt 134, più il tasto Menu che evidenzia la prima voce.

## Perché
Ciclo di correzioni del 19/12/2026 (voci «L'icona nell'area di notifica, i punti minori del controllo del prompt 134»
e «Il tasto Menu sull'icona vicino all'orologio…» di `docs/z-f/da-sistemare.md` su `dev-zf`). Segue il 150 perché
toccano gli stessi documenti (ARCHITETTURA, NOVITA) sullo stesso ramo.

## Da leggere
`core/tray.cpp` (tutto: è corto), DESIGN comune §7 («L'icona nell'area di notifica», «come ogni menu aperto dalla
tastiera»), `core/popup.cpp` (`popupMenuRun`), `core/app-richiami.h` (`appTrayClick`).

## Da fare
Per ogni punto, prima il caso che fallisce (`/zw:fix`); dove serve un processo elevato o un Explorer riavviato e qui non si
può provare, la voce resta con scritto che cosa manca e il resto si corregge lo stesso se è dimostrabile dal codice.
1. Tasto Menu (deciso, sotto): `WM_CONTEXTMENU` che arriva dalla tastiera (lParam senza coordinate, -1) è un gesto
   della tastiera: `appTrayClick` lo sa (un parametro in più, o un valore al posto del `bool right`), il menu si apre con
   la prima voce evidenziata come con Invio e Spazio. Il destro vero resta senza evidenziazione.
2. UIPI: `ChangeWindowMessageFilterEx(hwnd, msg, MSGFLT_ALLOW, nullptr)` per `TaskbarCreated` e il messaggio di
   `trayQuit`, dopo `CreateWindowExW`; da provare con [z]f avviato come amministratore (se non si può, dirlo).
3. `trayStart` torna `true` con il mutex di un `trayRun` che sta nascendo e poi non crea la finestra: il caso
   (finestra di millisecondi) si scrive e si decide se si chiude con un nuovo tentativo o resta una nota.
4. `trayQuit`: l'attesa di `ui::TRAY_WAIT_MS` ha senso solo se il processo esce; aspettare che `IsWindow(w)` sia falso
   e il processo solo se tiene ancora il mutex.
5. `g_trayAddedAt` da `volatile double` a un intero in decimi di ms (`volatile LONG`, come il resto del motore).
6. `trayAdd`: non scrivere `GetLastError()` dopo `Shell_NotifyIcon` (non lo imposta); controllare `NIM_SETVERSION` e
   scrivere una riga se fallisce.
7. `fileGet` (`core/update.cpp`): l'avviso per i codici di rete (`ERROR_NETWORK_UNREACHABLE`, e `ERROR_BAD_NETPATH`
   dopo l'attesa lunga) dice che il server non risponde; `ERROR_BAD_NETPATH` subito e `ERROR_BAD_NET_NAME` restano
   «manca releases.json». Caso prima: `\\192.0.2.1\prova` (21 s, poi «manca»).
8. ARCHITETTURA e NOVITA (Correzioni), `build.bat motore avvio`, `/controllo`, `/zw:close`.

## Fuori dal compito
Il resto del motore.

## Deciso con Zyruel (19/12/2026)
- **Tasto Menu sull'icona:** conta come gesto della tastiera (prima voce evidenziata). Motivo (confermato da
  Zyruel il 19/12/2026): il DESIGN comune §7 già dice «come ogni menu aperto dalla tastiera». Non scelto: valere come
  il destro e scriverlo nel DESIGN.
- **Server spento negli aggiornamenti:** per i codici di rete l'avviso dice che il server non risponde; «manca
  releases.json» resta per una condivisione scritta male. Motivo proposto da Claude (non ancora confermato): per un
  server spento «manca» è falso e manda a guardare la cartella. Non scelto: lasciare «manca releases.json».

## Fatto quando
Ogni punto è corretto, provato o scritto come non provabile qui; il tasto Menu sull'icona evidenzia la prima voce
(provato con la finestra di prova); le voci sono tolte da `da-sistemare.md`.
