# 125 · Motore: il menu a comparsa fuori dalla finestra (da `launcher.cpp`)
Stato: pronto · Dopo: — (il 122 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Il motore apre una finestra a comparsa senza cornice, in un punto dello schermo, che mostra solo un
menu (prende la tastiera, si chiude al clic fuori o con Esc); un'app non la rifà da sé.

## Perché
Issue 21, prima metà (D-026; la seconda è il 126). Il motore sa già disegnare una finestra che è
solo un menu (`UI.menuWin`: `loop.cpp`, `menu.cpp`), ma la finestra sta in [z]f:
`app/z-f/launcher.cpp` (`menuWinFrame`, `menuWinRun`: `WS_POPUP`, `WS_EX_TOOLWINDOW | WS_EX_TOPMOST`,
`CS_DROPSHADOW`, angoli e bordo di Windows 11 con DWM, posto nell'area di lavoro dello schermo del
clic). Un'app fuori dalla suite lo rifà per il menu della sua icona nell'area di notifica. Dopo il
122 (`docs/core/DESIGN.md`). Finché [z]f non lo usa (127) il codice è in due posti.

## Da leggere
`docs/z-f/ARCHITETTURA.md` "Il launcher", `app/z-f/launcher.cpp`, `core/loop.cpp`,
`core/menu.cpp`, `core/windows.cpp`, `core/stato.cpp`, `core/hybrid.cpp`.

## Da fare
1. `core/popup.cpp`: la finestra a comparsa sul suo thread, con il suo stato (`coreStateNew`) e il
   ciclo `loopStep`, portata da `menuWinRun`/`menuWinFrame`: classe, stili, angoli DWM (dove Windows
   non arrotonda, il bordo lo disegna il motore), posto nell'area di lavoro; la scelta dopo la
   chiusura.
2. La grafica: il device del processo se c'è, se no WARP creato per la finestra e liberato con
   l'ultima.
3. DESIGN comune §7: il menu a comparsa.
4. Prova: il programma minimo apre il menu su un punto dello schermo e lo chiude al clic fuori.
   Il primo frame si misura come nel launcher; i valori dell'Issue (40–50 ms a processo spento,
   14–17 a processo acceso) non sono verificati: si rimisurano prima e dopo.

## Fuori dal compito
Il passaggio del launcher di [z]f (127); l'avviso (126); l'icona nell'area di notifica (resta
delle app).

## Da chiedere a Zyruel
Se anche l'icona nell'area di notifica (ce l'hanno [z]f e un'app fuori dalla suite) va nel motore,
in un prompt a sé.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi.
- Il menu a comparsa del programma minimo si apre, prende la tastiera, si chiude al clic fuori;
  i tempi del primo frame nel registro.
