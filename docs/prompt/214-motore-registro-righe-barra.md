# 214 · Motore: il processo nel registro, la voce più vicina, la riga della barra laterale
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Il motore dà a [z]f ciò che oggi [z]f si scrive a mano, e una riga del registro dice da quale processo viene.

## Perché
Quattro voci di `docs/z-f/da-sistemare.md` (la versione buona è su `dev-zf`: `git show dev-zf:docs/z-f/da-sistemare.md`):
«Voci lente nel registro», «`appSettingsText` corregge a mano la riga», «il cursore che segue il cambio di riquadro: un nit»,
«`finestre-prova.py` non imposta `ZF_DIETRO`». Il 215 usa in [z]f ciò che nasce qui.

## Da leggere
Le quattro voci per intero; `core/base.h` (`hitchLog`), `core/sidebar.cpp` (`sidebarSettingsText`), `core/table-rows.cpp`
(`tableSlot*`); su `dev-zf`, `app/z-f/compare.cpp` (`cmpCursorFollow`) e `app/z-f/settings.cpp` (`appSettingsText`).

## Da fare
1. Ogni riga del registro porta il PID (`hitchLogRow`, da cui passano `hitchLog` e `hitchLogCount`). Prima si cercano tutti gli script di `prove/` e gli strumenti
   che leggono quelle righe: continuano a riconoscerle, anche le vecchie senza PID.
2. Un richiamo o un valore del motore dice a `sidebarSettingsText` se scrivere la barra mostrata o nascosta, al posto di
   `UI.sidebar.visible`: un'app che non lo usa scrive come oggi.
3. `tableSlotNearest` in `core/table-rows.cpp`: la voce più vicina a un posto, la successiva a pari distanza, tranne quando
   solo la precedente sta nello stesso gruppo del posto. Stesso comportamento di `cmpCursorFollow`, con i casi nel programma
   minimo (senza mappa, posto pieno, posto vuoto, prima della prima, dopo l'ultima, pari distanza a cavallo di un gruppo).
4. `prove/finestre-prova.py` imposta `ZF_DIETRO` dove il caso non ha bisogno del fuoco; i casi che lo vogliono restano com'erano,
   con il motivo. Il file resta uguale nelle tre copie quando le app uniscono `dev-core`.

## Fuori dal compito
`app/z-f` e `app/z-t`; il consenso dell'aggiornamento senza finestra; `render()` senza vsync; il colore `C_GRAPH_2`.

## Da chiedere a Zyruel
Niente.

## Fatto quando
Il programma minimo compila senza avvisi con MSVC e zig, anche con la prova d'avvio; `prove/motore-prove.py` passa; ogni
punto ha un caso che falliva o mancava; `/controllo` sul codice toccato. Le righe per l'elenco dei componenti di `CLAUDE.md`
sono nel resoconto.
