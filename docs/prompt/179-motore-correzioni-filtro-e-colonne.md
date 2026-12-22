# 179 · Motore: le correzioni decise sul filtro e sulle colonne
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Le cinque voci sul motore della catena 171-176 in `docs/z-f/da-sistemare.md` sono corrette e tolte dal
file.

## Perché
Quattro decise da Zyruel il 22/12/2026 (motivi in `locale/scelte-design.md`); `textWidth` è una
*Proposta* di Claude, una riga.

## Da leggere
- `docs/z-f/da-sistemare.md` su `dev-core`, «Da correggere», le prime cinque voci.
- `core/table-rows.cpp` (`tableFilterBarDraw`), `core/table-cols.cpp` (`tableColsPlace`,
  `tableMenuCols`), `core/text.cpp`; `docs/core/DESIGN.md` §7 (campo del filtro, la tabella).

## Da fare
1. `/zw:fix` per ogni voce: il caso che fallisce nel programma minimo, poi il codice.
   - Campo strettissimo: la × sparisce quando lascerebbe meno di un'altezza di testo.
   - Menu aperto sopra la casella: il cursore del filtro non si disegna.
   - `hideUnfit`: una colonna con un filtro si nasconde solo se non ce ne sono altre.
   - Menu delle colonne: la voce di una colonna che non ci sta dice «non ci sta» a destra.
   - `textWidth(const wchar_t*)` e i sei punti con `(int)wcslen(…)`.
2. DESIGN comune §7: le quattro regole.

## Fuori dal compito
Le app. Le altre voci di `da-sistemare.md`.

## Fatto quando
- `cmd //c '.\build.bat motore avvio'` senza avvisi MSVC e zig; `--prova-filtro` e `--prova-colonne`
  senza righe a 0, con i casi nuovi che fallivano prima.
- Le cinque voci tolte da `da-sistemare.md`.
