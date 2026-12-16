# 127 · [z]f: il launcher usa il menu a comparsa del motore
Stato: bozza · Dopo: 125 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
`app/z-f/launcher.cpp` non ha più la sua finestra a comparsa (`menuWinFrame`, `menuWinRun`): usa
quella di `core/popup.cpp`; il launcher si apre e si chiude come prima, con gli stessi tempi.

## Perché
Il 125 porta la finestra del menu nel motore: finché [z]f non la usa, il codice è in due posti
(principio 4). Nasce dalla Issue 21 (D-026). Si comincia con `git merge dev` e `git merge dev-core`
quando il 125 è chiuso.

## Da leggere
`app/z-f/launcher.cpp`, `app/z-f/main.cpp` (`menuWinRun` dichiarata), `app/z-f/win-extra.h`,
`docs/z-f/ARCHITETTURA.md` "Il launcher".

## Da fare
1. Togliere da `launcher.cpp` classe, stili, angoli DWM e posto, e chiamare quelli del motore; la
   scelta e i richiami dell'app (`appMenu*`) restano.
2. Primo frame del menu misurato prima e dopo (i valori in ARCHITETTURA); `/prova` e
   `prove\da-verificare.md` per l'apertura dal tasto destro sull'icona.
3. ARCHITETTURA, tabella dei moduli.

## Fuori dal compito
Cambiare il comportamento del launcher.

## Da chiedere a Zyruel
Nessuna scelta nota.

## Fatto quando
- Zero avvisi MSVC e zig; il launcher si apre dal clic sull'icona, si chiude con Esc e al clic
  fuori; i tempi del primo frame uguali a prima (o la differenza discussa).
