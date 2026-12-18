# 130 · Motore: l'icona nell'area di notifica (da `launcher.cpp`)
Stato: in corso · Dopo: — (il 127 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Il motore ha l'icona nell'area di notifica (tray): l'app dà l'icona, il tooltip e che cosa fanno il
clic e il tasto destro; l'icona sta in un processo che non apre altre finestre, e il menu del tasto
destro è quello a comparsa del motore (`core/popup.cpp`).

## Perché
Il 125 ha portato il menu a comparsa nel motore; l'icona resta in `app/z-f/launcher.cpp` e un'altra
app di [z] la riscriverebbe (principio 4). Zyruel ha deciso il 18/12/2026, chiudendo il 125, che
va in un prompt a parte; il perché è suo da confermare prima di cominciare (da chiedere).

## Da leggere
`app/z-f/launcher.cpp` (icona, finestra dei messaggi, mutex, aggiunta/ritiro dell'icona quando
Explorer riparte), `core/popup.cpp`, `docs/z-f/ARCHITETTURA.md` "Il launcher: l'icona e il menu dei
preferiti", `docs/core/DESIGN.md` §7.

## Da fare
1. `core/tray.cpp`: l'icona (`Shell_NotifyIconW`), la finestra dei suoi messaggi, il riaggancio
   quando la barra delle applicazioni si ricrea, il clic e il tasto destro che chiamano l'app con il
   punto dello schermo; i richiami nuovi in `core/app-richiami.h`.
2. Il costo all'avvio misurato come per il launcher (nessun processo o DLL in più).
3. DESIGN comune §7 e ARCHITETTURA; prova nel programma minimo.

## Fuori dal compito
Cambiare il launcher di [z]f (un prompt dopo, come il 127).

## Da chiedere a Zyruel
- Il motivo della scelta (il tray nel motore) e se [z]t userà un'icona.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi; il programma minimo mostra l'icona, apre il menu a
  comparsa dal tasto destro e la toglie alla chiusura.
