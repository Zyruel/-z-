# 158 · [z]f: quattro correzioni decise da Zyruel il 20/12/2026 (collega, Esc, registro dei crash, uscita durante lo scambio)
Stato: in corso · ramo dev-zf · Dopo: 156, 157 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Quattro voci di [z]f decise da Zyruel il 20/12/2026 sono corrette e provate, e scritte nel DESIGN §7 e §10.

## Perché
Seconda metà del 157 (diviso per stare nel tetto di circa 6 voci del README della coda): voci di `docs/z-f/da-sistemare.md`
(«Da correggere», «deciso da Zyruel il 20/12/2026»), decisioni in `docs/z-f/DESIGN.md` §10 («Decisioni del 20/12/2026»), strade
non scelte in `idee.md`. Il motore è il 156; il punto 4 usa la sua domanda sullo scambio. Comincia con `git merge dev-core` e
`git merge dev`.

## Da leggere
`da-sistemare.md` (le quattro voci qui sotto), DESIGN §7 («Rettangolo», «Collegare») e §10, `drag.cpp` (`dragCursorTo`),
`pair.cpp` (`pairPicked`, `paneActivate`), `main.cpp` (`crashFilter`), `fileops.cpp` (`closeDeferred`, `closeIfIdle`),
`core/update.cpp` e `core/app-richiami.h` (la domanda sullo scambio e il richiamo del 156), `prove\stabilita.py`.

## Da fare
Per ogni voce `/zw:fix`: prima il caso che fallisce (finestra di prova con `prove/finestra-prova.py` o un programma di
`prove\`), poi la correzione.
1. **«Collega a…»**: la scelta non si consuma col clic sulla fila delle schede, solo sul contenuto del riquadro.
2. **Esc su un file premuto dopo una ricarica**: ritrovare la voce per nome (`dragCursorTo`, come `curEntry`); DESIGN §7,
   «Rettangolo».
3. **`z-f-crash.txt` in coda**: `OPEN_ALWAYS`, data e ora, PID, `ZF_TAG`, tetto di dimensione (senza allocazioni nel filtro);
   adattare `prove\stabilita.py`.
4. **Uscita durante lo scambio dell'exe**: `closeDeferred` aspetta anche lo scambio in corso (`updSwapRunning()`, dal 156) e
   `closeIfIdle` richiude a scambio finito. Attenzione: la finestra del consenso di Windows può restare aperta a lungo; chi
   chiude l'ultima finestra aspetta anche quella (è la scelta decisa). Dal 156 e dalla sua revisione:
   - dopo `git merge dev-core` [z]f non compila finché non definisce il richiamo del motore, in `fileops.cpp` subito dopo
     `closeIfIdle`: `static void appUpdateSwapEnded() { closeIfIdle(); }` (con il commento sul perché);
   - dopo un riavvio riuscito il motore manda `WM_CLOSE` con `updRestartAll` e poi `updSwapEnded`: il richiamo arriva anche a
     finestre già in chiusura per il riavvio, quindi `closeIfIdle` non deve fare niente se `UI.restartOnExit` è vero;
   - con `--new-window` un altro processo non sa dello scambio (lo stato `U` è per processo): uscire non rompe l'exe, ma va
     detto nel DESIGN;
   - lo scambio reale col consenso di Windows (`prove\aggiornamento-cartella.py --consenso`) e il caso «finestra nascosta in
     attesa, poi riavvio» non sono provati dal 156: scrivili in `prove\da-verificare.md`, e prova con un programma di `prove\` o
     con la finestra di prova tutto ciò che si può senza il clic.
   - l'unione dà un conflitto in `NOVITA.md` (tutte e due le parti hanno voci in «Correzioni»): si tengono le due serie.
5. ARCHITETTURA, NOVITA (Correzioni), voci tolte da `da-sistemare.md` (anche le tre del 156 dopo l'unione, se il 157 non l'ha
   già fatto), zero avvisi MSVC e zig, `/controllo`, `/zw:close`.

## Fuori dal compito
Le scelte «tenere così» (DESIGN §10, «Decisioni del 20/12/2026»); il motore (156); i punti del 157; le altre voci di
`da-sistemare.md`; [z]t.

## Fatto quando
Ogni voce è corretta e provata prima e dopo, o scritta come non provabile qui; `da-sistemare.md` non ha più le quattro voci.
