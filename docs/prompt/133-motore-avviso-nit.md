# 133 · Motore: i cinque «nit» dell'avviso a comparsa (126)
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
I cinque difetti minori lasciati dalla revisione del 126 sono corretti, o scritti come scelta con il
loro perché; `build.bat motore avvio` e la prova `--prova-avviso` passano senza avvisi.

## Perché
Il 126 è chiuso con questi cinque «nit» non corretti, solo nel README della coda. Qui diventano
lavoro: sono in `core/popup.cpp` e `core/loop.cpp`, che le app uniscono da `dev-core`.

## Da leggere
- `core/popup.cpp` (la parte dell'avviso: `popupNoticeShow`, il thread dell'avviso, `popupNoticeDraw`),
  `core/loop.cpp` (la chiamata a `popupNoticeDraw`), `core/notice.h`.
- `docs/core/ARCHITETTURA.md` e `docs/core/DESIGN.md` §7 (l'avviso a comparsa); `locale/decisioni.md`, D-028.

## Da fare
1. Un doppio clic su due righe diverse ne toglie una sola: deciderlo (una per clic) e farlo.
2. `popupNoticeShow`: se `CreateThread` fallisce, non scartare anche le richieste in coda degli altri thread.
3. `WindowFromPoint` sul thread dell'avviso: spostarlo dove non blocca, o scrivere perché sta bene lì.
4. `loop.cpp` vuole `popup.cpp` in ogni app: renderlo facoltativo (come `tray.cpp`) o scriverlo in
   ARCHITETTURA come requisito del motore, con la ragione.
5. Il tempo passato col mouse sopra, contato a passi di 100 ms: contarlo col tempo vero.
6. Ogni correzione passa da `/zw:fix` (prima il caso che la prova non vede, poi il codice), con la
   prova in `programma minimo` (`--prova-avviso`, foto dell'angolo).

## Fuori dal compito
Il carattere personalizzabile di angolo, durata e clic (D-028 dice «in futuro»).

## Da chiedere a Zyruel
- Il motivo dell'avviso come elemento (D-028) è «proposto da Claude, da confermare»: confermarlo o cambiarlo.

## Fatto quando
- `build.bat motore avvio` senza avvisi (MSVC e zig); `/controllo` sul codice toccato.
- `--prova-avviso` passa e una foto dell'angolo con due avvisi è invariata.
- Il motivo di D-028 è confermato da Zyruel o la voce resta «proposto» in `locale/decisioni.md`.
