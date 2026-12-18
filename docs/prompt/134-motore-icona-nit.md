# 134 · Motore: i «nit» dell'icona nell'area di notifica (130)
Stato: in corso · Dopo: — (il 133 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
I difetti minori lasciati dalla revisione del 130 in `core/tray.cpp` e nella sua prova sono corretti,
o scritti come scelta con il loro perché; `--prova-icona` e `--solo-icona` passano.

## Perché
Il 130 è chiuso con cinque «nit» non corretti, scritti solo nel README della coda (quattro sono
nominati lì, il quinto no). Dopo il 133 perché toccano gli stessi documenti del motore.

## Da leggere
- `core/tray.cpp`, la prova nel programma minimo (`prove/motore-minimo.cpp`: `--prova-icona`,
  `--solo-icona`, `--chiudi-icona`), `docs/core/ARCHITETTURA.md` («L'icona nell'area di notifica»),
  D-029 e D-030 in `locale/decisioni.md`.

## Da fare
1. La prova può trovare l'icona di un altro processo: farle cercare solo quella del suo processo.
2. `ExitProcess` nel thread di prova: uscire dal thread principale.
3. I tempi della prova scritti nel codice: in `core/theme.h` (`TRAY_*`) o in testa alla prova.
4. `trayStart` non dice se la finestra non nasce: farlo ritornare l'esito.
5. Il quinto «nit» non è scritto da nessuna parte: rifare `/controllo` su `core/tray.cpp`, trovarlo
   e scriverlo in `docs/core/`.
6. Ogni correzione passa da `/zw:fix`.

## Fuori dal compito
Il launcher di [z]f (131). Una seconda icona nella stessa app (D-030: non si fa).

## Da chiedere a Zyruel
- [z]t userà un'icona nell'area di notifica? Non è deciso e nessun passo di questo prompt lo richiede.

## Fatto quando
- `build.bat motore avvio` senza avvisi (MSVC e zig); `/controllo` sul codice toccato.
- `--prova-icona` e `--solo-icona` passano.
- Il quinto «nit» è scritto e corretto, o scritto come scelta.
