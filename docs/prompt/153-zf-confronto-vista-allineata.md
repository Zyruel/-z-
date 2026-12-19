# 153 · Correzioni del confronto: la vista allineata e il cursore
Stato: in corso · ramo dev-zf · Dopo: 148 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Le correzioni «sicure» della vista allineata del confronto, nate dai prompt 146b e 146c, sono fatte; nessuna scelta
di Zyruel resta nascosta dentro.

## Perché
Ciclo di correzioni del 19/12/2026. Segue il 148 perché 147 e 148 toccano `compare.cpp` e `render.cpp`: due sessioni
sugli stessi file non stanno insieme (README, «In parallelo solo su file diversi»).

## Da leggere
`docs/z-f/da-sistemare.md` (le voci del confronto in «Da correggere»), DESIGN §7 «Righe allineate» e §10,
`app/z-f/compare.cpp` (`cmpCursorFollow`, `cmpViewBuild`), `tableHeadDraw` e `groupClosed` (motore, solo da leggere).

## Da fare
Con `/zw:fix`: prima il caso che fallisce (una prova di `prove\confronto-prova.py` o una foto), poi la correzione.
1. Il riquadro che segue: i segni di ordine e filtro nell'intestazione sono quelli di chi comanda; il clic su un titolo di
   gruppo cambia il `groupClosed` di chi comanda; il titolo di un gruppo «per Stato» nel riquadro che segue ha il nome
   del valore («Solo qui · 40»).
2. `cmpCursorFollow`: parità di distanza a favore di una voce vicina dello stesso gruppo; muovere anche `A.anchor`
   (Maiusc+freccia dopo il cambio di riquadro).
3. Il menu del filtro conta le voci, non le righe: i conteggi di `tableValues` con il confronto tornano con le righe mostrate.
4. Una rilettura mostra per un attimo la vista normale: tenere le righe vecchie per nome (`remapByName`) fino all'esito
   di `onCompare`, solo se lo sfarfallio si vede in una foto.
5. NOVITA (Correzioni), DESIGN §7 «Righe allineate» dove cambia un comportamento, zero avvisi, `/controllo`, `/zw:close`.

## Fuori dal compito
Le voci «Da decidere» del confronto (il clic su un riquadro non attivo, il destro su «manca», «manca» due volte,
`C_FAINT`): servono scelte di Zyruel. `tableSlotNearest` nel motore (`dev-core`, un prompt a parte), i nit di
`cmpCarry`, `cmpMerge`, `cmpSnap`, le coordinate di `confronto-prova.py` e `porta_davanti`, la frequenza del calcolo.

## Fatto quando
Le quattro correzioni sono provate con una foto o una prova prima e dopo; le voci tolte da `da-sistemare.md`.
