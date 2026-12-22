# 177 · [z]f: il campo del filtro è una casella dopo un clic
Stato: in corso · Dopo: 179 (così [z]f unisce il motore già corretto) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
In [z]f un clic sul campo del filtro dà la casella del motore (selezione, frecce, appunti); scrivere
dalla lista resta come oggi.

## Perché
Il 174 ha fatto la casella nel motore (Issue 27, `dev-core` 2bf1b0f e 5939abb), ma nessuna app la
collega. Deciso da Zyruel il 22/12/2026: va in coda, motivo (proposto nell'opzione che ha scelto):
senza, il lavoro del 174 non si vede in nessuna app.

## Da leggere
- `docs/core/DESIGN.md` §7, «campo del filtro»; in `core/table-rows.cpp` le funzioni `tableFilterPress`,
  `Drag`, `DragEnd`, `Key`, `Char`, `Paste`, `ClipRestore`, `Blur`; `prove/motore-minimo.cpp` che le collega.
- `docs/z-f/da-sistemare.md`: «Backspace dalla lista taglia a metà un'emoji» e «il tooltip nomina ancora la ×» (dal 179).

## Da fare
1. `git merge dev-core` e adattare ciò che non compila.
2. Collegare la casella: tasti, caratteri, appunti (anche `TextField::restoreCut` in `onClipSet`), clic e
   trascinamento, cursore a I, `appBusy` durante il trascinamento, clic sul pannello F12, parola del conteggio.
3. La casella perde la tastiera al cambio di scheda e di riquadro: un incolla arrivato tardi non deve
   finire in un'altra scheda con lo stesso filtro.
4. Backspace dalla lista con `textPrevPos`; il tooltip del filtro non nomina la × quando il campo non la
   disegna (`tableTipFilter`, parametro `cross`).
5. `NOVITA.md` (versione in corso): la casella, e che nelle caselle (rinomina, ricerca) un'emoji non si
   spezza più. ARCHITETTURA e DESIGN di [z]f dove cambiano.

## Fuori dal compito
[z]t (prompt 178). Le altre voci di `da-sistemare.md`. Accendere `hideUnfit`.

## Fatto quando
- Zero avvisi MSVC e zig; prove a messaggi: scritto dalla lista le frecce muovono le voci, dopo un clic
  sul campo il cursore si sposta nel testo, Esc vuota e torna alla lista, cambiando scheda la casella
  perde la tastiera. Mouse, tastiera e appunti veri: le voci in `prove/da-verificare.md`.
