# 191 · [z]f: con l'ordine per Destinazione la lista segue il cursore solo se lo hai mosso
Stato: in corso · Dopo: 190 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Una cartella senza sottocartelle, ordinata per Destinazione, si apre in cima anche se la prima voce finisce in fondo.

## Perché
Scelta di Zyruel del 24/12/2026 (`locale/scelte-design.md`): la regola «la riga col cursore, se era in vista, resta in
vista» serve a non perdere una voce su cui stavi, e su un cursore mai mosso non stavi su nessuna. La precisa.

## Da leggere
La voce «ordine per Destinazione» in `docs/z-f/da-sistemare.md`; DESIGN di [z]f §7, la colonna Destinazione; in
`app/z-f/app.cpp` `cursorSeenAt`, `resort` e la chiamata di Questo PC (`seenAt`, `linksDrivesFill`).

## Da fare
1. `git merge dev` e `git merge dev-core`.
2. Prima il caso che fallisce, in `prove/destinazione-vaia-prova.py`: cursore mai mosso, arrivano le destinazioni, lo
   scorrimento resta in cima. **Il caso di oggi «che era in vista, resta in vista» parte da un cursore mai mosso**: va
   fatto prima un movimento (una freccia), poi deve continuare a passare.
3. Si ricorda se il cursore è stato mosso in quella cartella. Lo stato è della lista (`ListPane` in `app.h`): vale per
   scheda, riquadro e anteprima di una cartella, e riparte entrando in un'altra. Le destinazioni arrivano a lotti: il
   segno resta fino al prossimo ingresso. Il cursore si posa in `app.cpp` all'arrivo (`pendingSelect`) e si muove da
   tastiera, mouse, rettangolo e trascinamento (`input.cpp`, `listmouse.cpp`, `drag.cpp`, `menu.cpp`).
4. **Proposta di Claude, non chiesta a Zyruel** (dal motivo della scelta del 23/12, «per esempio tornando indietro»):
   conta come mosso anche il cursore messo su una voce precisa (tornando indietro, `/select`, «Apri percorso file»);
   mai mosso è solo quello nato sulla prima voce. Se la si cambia, lo si chiede.
5. DESIGN di [z]f §7 con la precisazione, ARCHITETTURA, NOVITA; la voce di `da-sistemare.md` si toglie.

## Fuori dal compito
Gli altri ordini, il confronto (lo scorrimento non si muove, com'è), la rinomina (la riga resta in vista, com'è).

## Fatto quando
- Da Bash, nella copia: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi.
- `python -I -X utf8 prove/destinazione-vaia-prova.py` (con `bash prove/dati-dev.sh salva|rimetti` intorno) passa; il
  caso nuovo fallisce senza la modifica. `menu-lista-prova.py` e `filtro-casella-prova.py` passano ancora.
- `/controllo` sui file cambiati: i rilievi corretti, o scritti in `da-sistemare.md` se chiedono una scelta.
