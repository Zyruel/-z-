# 056 · Il launcher: il processo leggero con l'icona
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
`z-f.exe --icona` mette l'icona di [z]f nell'area di notifica, senza finestre e senza Direct3D, e un
clic apre il menu del 055 (con [z]f acceso o spento); "Chiudi" toglie l'icona.

## Perché
Seconda fase del launcher (prompt 031): l'icona la tiene un processo leggero a parte
(`DESIGN.md` §10). Misurato in prova: 1,5 MB di privata, 46–52 ms dalla creazione del processo.

## Da leggere
- `docs/DESIGN.md` §10 "Il launcher"; `docs/ARCHITETTURA.md`: la misura del processo con la sola
  icona, l'istanza unica (`forwardToRunning`, mutex), "Stato della finestra".
- `prove\tray-misura.cpp` (il programma di prova che ha dato le misure: `Shell_NotifyIcon`,
  finestra nascosta), `src/main.cpp` (`wWinMain`, gli argomenti).

## Da fare
1. `--icona` in `wWinMain`, prima di tutto il resto (niente tema, niente D3D, niente thread di
   lavoro, niente cache): un mutex suo (`Local\z-f-icona`: ce n'è una sola), una finestra nascosta,
   `Shell_NotifyIcon` con l'icona dell'exe e il tooltip "[z]f".
2. Il clic, sinistro o destro, con la posizione sullo schermo (`NOTIFYICON_VERSION_4`): chiede il
   menu al processo principale acceso (come nel 055); se non c'è, avvia `z-f.exe --menu=x,y`.
3. "Chiudi" (messaggio dal menu): toglie l'icona e il processo esce. Ripristino dell'icona se
   Explorer si riavvia (`TaskbarCreated`).
4. Misurare: memoria privata, working set, thread, DLL caricate (nessuna DLL della GPU), tempo
   dell'icona; con `prove\memoria.ps1` e `prove\tray-misura.cpp` come riferimento. Scriverli in `ARCHITETTURA.md`.

## Cosa lascia il 055
- Il menu c'è (`src/launcher.cpp`, `ARCHITETTURA.md` "Il launcher"). Si apre con `z-f.exe --menu=x,y`
  o con il messaggio registrato `ZF_ID L".menu"` (lParam `MAKELPARAM(x, y)`, coordinate dello schermo)
  a una finestra del processo principale (`findMainInstance`); chi lo manda fa prima
  `AllowSetForegroundWindow` per quel processo.
- "Chiudi" manda `ZF_ID L".icona-chiudi"` alla finestra della classe `kIconClass`
  (`ZF_ID L"-icona"`, `launcher.cpp`): la finestra nascosta dell'icona deve avere quella classe e
  gestire il messaggio (`g_msgIconQuit`, registrato in `wWinMain`).
- Da provare con l'icona vera (`prove\solo-zyruel.md`, "Il menu del launcher"): il fuoco e la tastiera
  del menu dopo il clic sull'icona, il doppio clic sull'icona, il clic a menu aperto.

## Fuori dal compito
L'avvio con Windows e la voce di registro (057); i gruppi (058).

## Da chiedere a Zyruel
Niente di nuovo; le proposte di §10 (tooltip, due tasti, chiusura del menu) si guardano a schermo
(`prove\solo-zyruel.md`).

## Fatto quando
- Zero avvisi MSVC; il processo con l'icona sta intorno a 2 MB di privata e non carica Direct3D né
  il driver (da `memoria.ps1` e dall'elenco delle DLL).
- Clic con [z]f acceso: il menu compare subito; con [z]f spento: il menu compare e il processo di
  solo menu finisce alla chiusura; "Chiudi" toglie l'icona. DESIGN §10 e ARCHITETTURA aggiornati.
