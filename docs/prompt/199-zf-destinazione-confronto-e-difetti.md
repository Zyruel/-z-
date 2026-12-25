# 199 · [z]f: per Destinazione il confronto appena acceso non lascia agire su ciò che non si vede, e tre difetti noti

Stato: pronto · Dopo: 198 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
All'arrivo delle righe del confronto la selezione mai mossa passa alla prima voce in vista; il cursore va sulla copia
anche dopo un'eliminazione non avvenuta lì; Questo PC riletto non scorre sotto un gesto; la rilettura ha una misura.

## Perché
Quattro voci di `docs/z-f/da-sistemare.md`, «Da correggere»: la prima decisa da Zyruel il 25/12/2026, le altre tre
dalla revisione del 196.

## Da leggere
- Le quattro voci; `docs/z-f/DESIGN.md` §7, la parte sull'ordine per Destinazione; ARCHITETTURA «Collegamenti».
- `app/z-f/compare.cpp`: `onCompare`, `cmpViewApply`, `cmpViewWhenIdle`, `cmpOtherCursorToView`; `app.cpp`
  `cursorToView`, `resort`, `onListing` (dove chiama `linksKnown` e `linksDrivesFill`).
- `fileops.cpp`: `g_deleteAsks`, `selMark`, `selMarkSameList`, `deleteSelected`, `recyclePaths`.
- `links.cpp`: `linksKnown`, `linksResort`, `linksDrivesFill`.
- `prove/destinazione-vaia-prova.py` (ha già un Incolla finto, senza appunti veri).

## Da fare
1. `git merge dev`. Con `/zw:fix`, per le prime tre voci prima i casi che falliscono in `destinazione-vaia-prova.py`.
2. **Confronto acceso:** al primo arrivo delle righe vale la regola «prima voce in vista» di `cursorToView`, nei due
   lati, come all'arrivo delle destinazioni. I riconfronti dopo non spostano niente di nuovo.
3. **Eliminazioni per la copia nella stessa cartella:** contale per lista e solo se avvenute (un Maiusc+Canc annullato
   o un Canc nell'altro riquadro non contano). Di quella della shell oggi l'esito non torna: se per saperlo serve
   cambiare il modo di eliminare, conta per lista e lascia il resto scritto in `da-sistemare.md`.
4. **Questo PC riletto:** per la cartella riletta (`seenBefore`) `resort` non scorre se `rowsHeld()`, salvo rinomina.
5. **Misura:** il tempo di una rilettura con migliaia di `.lnk` (in una cartella di prova), `linksKnown` compreso, e la
   riga «Misurato» in ARCHITETTURA, «Collegamenti». Un'ottimizzazione non si fa: se la misura la chiede, «Da decidere».
6. ARCHITETTURA, NOVITA, DESIGN se cambia una regola; togli le voci fatte da `da-sistemare.md`.
7. Compila e prova: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi; poi
   `destinazione-vaia-prova.py` tra `prove/dati-dev.sh salva` e `rimetti` (12 minuti: in background),
   `filtro-casella-prova.py --finti` e, se tocchi il Cestino o il menu, `menu-lista-prova.py`
   (con `python -I -X utf8`).

## Fuori dal compito
`core/` (una modifica al motore nasce su `dev-core`: fermati e dillo); la selezione che non torna con le destinazioni a
lotti (resta com'è: deciso); le prove non toccano il Cestino, gli appunti e i dati veri; `.claude/`.

## Fatto quando
- I casi nuovi falliscono senza le modifiche e passano con; quelli di prima passano. Ciò che i messaggi non provano
  (la chiavetta) è detto nel resoconto.
- MSVC e zig senza avvisi; `/controllo` sui file toccati, ogni rilievo corretto o scritto.
- La riga «Misurato» è in ARCHITETTURA e le voci fatte non sono più in `da-sistemare.md`.
