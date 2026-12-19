# 146b · Confronto, fase 3b: le righe unite, la vista del riquadro attivo e la vista fissa in Dettagli
Stato: pronto · Dopo: — (il 146a è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con il confronto acceso ogni riquadro ha una vista fatta dalle righe unite per nome, ordinate, filtrate e
raggruppate dal riquadro attivo, con la mappa dei posti del motore (146a); i due riquadri stanno in Dettagli.
Il disegno delle righe vuote e i gesti sono del 146c.

## Perché
Seconda parte del 146 (DESIGN §10, "Liste allineate", "Ordine, gruppi e filtri: comanda il riquadro attivo",
"Vista fissa in Dettagli"; la rappresentazione in ARCHITETTURA, "Righe allineate: la rappresentazione").
Lascia la vista giusta ma ancora senza righe vuote disegnate: ci pensa il 146c.

## Da leggere
- `docs/z-f/DESIGN.md` §10; `docs/z-f/ARCHITETTURA.md`: "Confronto di due riquadri collegati", la tabella.
- `app/z-f/compare.cpp` (`cmpMerge`, `cmpRun`, `onCompare`, `cmpApplied`), `app/z-f/app.cpp` (`applyFilter`,
  `rebuildView`, `refilterQuiet`, `resort`), `app/z-f/columns.cpp` (`FileRows`), `app/z-f/pair.cpp`.

## Da fare
0. Il motore (146a, su `dev-core`): in `dev-zf`, `git merge dev-core`. Cosa cambia per [z]f (dalla chiusura del
   146a): `tableGroupLines` e `tableGroupLen` chiedono lo stato (`groupLines` in `app.cpp`: `tableGroupLines(A,
   lines(), g)`: è l'unico punto che non compila); `tableSlotItem(st, ln, posto)` ha anche `ln`; c'è in più
   `tableSlotAlong(st, ln, posto)` (dove sta un posto, anche vuoto); la mappa si legge solo se coerente
   (`TableState::slot` lunga come la vista e `slot0 + slots` dell'ultimo gruppo uguale a `slots`), quindi
   mappa, vista e gruppi si rifanno insieme. Le funzioni nuove sono `[[maybe_unused]]` finché nessuno le usa.
   Quando la mappa è in uso, in ARCHITETTURA la voce "Righe allineate: la rappresentazione" passa da *Progetto*
   a com'è, rimandando alla voce "La mappa dei posti" (dove 146a ha scritto prova e misure del motore); nel
   CLAUDE.md della cartella principale (elenco "la tabella, le righe") e nella lista Pulizia di
   `.claude/skills/controllo/SKILL.md` si aggiungono `tableSlotItem`/`tableSlotsInSpan`/`tableSlotAlong` e
   `TableState::slot` (file di `dev`: da fare con la chiusura, in "Coda: …").
1. `cmpMerge` consegna anche le righe unite, `CmpRow {a, b, stato}` (indici di voce o `UINT32_MAX`, 12 byte
   per nome, in ordine di nome) in `CmpRes`; gli stati per voce restano (`Listing::cmp`).
2. Una sorgente di righe per la tabella del motore (`CmpRows`: un indice è una riga unita; `less`, `textHas`,
   `bucket`, `label`, `valueBefore`… sull'ultima voce del riquadro attivo, sulla `FileRows`) che ordina,
   filtra e raggruppa: la voce mancante nel riquadro attivo va in fondo, per nome; il filtro per testo è sul
   nome (di qualunque dei due lati); un filtro per colonna diverso da Stato sul valore del riquadro attivo, e
   la riga senza quella voce non lo passa; la colonna Stato sullo stato della riga.
3. Dalle righe unite visibili, la vista dei due riquadri: ognuno le sue voci vere, in quell'ordine, con la
   mappa dei posti e i gruppi con `slot0`/`slots` (le intestazioni stanno alla stessa altezza).
   `A.view[i]` resta una voce vera: niente cambia nel resto di [z]f.
4. Si rifà quando arriva un risultato o una cartella riletta, cambia il riquadro attivo, e a ogni cambio di
   ordine, filtro o gruppo del riquadro attivo; selezione e cursore restano sulle stesse voci. Senza
   confronto, in Elenco e in Icone, o in un `PaneScope`, tutto com'è.
5. Vista fissa: accendendo il confronto i due riquadri vanno in Dettagli (si ricorda la vista di ognuno);
   cambio vista e zoom non fanno niente, con un `notice()` che dice perché; spegnendo (anche da `pairBreak`)
   ogni riquadro torna alla sua. Non si salva su disco.
6. Misura (principio 2): due cartelle di 100.000 voci, ordine per Nome e per Dimensione del riquadro attivo,
   cambio di riquadro attivo, filtro e gruppi: ms e dove girano. Se il riordino sul thread UI supera
   `ui::LOG_MSG`, il lavoro va su un thread con `workGen` (principio 3). Il registro non deve segnalare.
7. Prove: estendere `prove\confronto-stato-prova.cpp` (le righe unite e la mappa contro una forza bruta: due
   ordini, voci mancanti, nomi che differiscono per maiuscole o accenti, cartella e file con lo stesso nome,
   `crossCmp` di `prove/confronto-cartelle-misura.cpp`) e provare la vista fissa con `prove\confronto-prova.py`.

## Fuori dal compito
Il disegno delle righe vuote, la tinta, lo scorrimento comune, il cursore e le operazioni (146c); le azioni
(147); il confronto per contenuto (148).

## Da chiedere a Zyruel
Niente. Se una scelta sul dettaglio (per esempio dove va una voce mancante con più filtri) non è in DESIGN §10,
si propone con il costo e si scrive *Proposta*.

## Fatto quando
Le viste dei due riquadri sono quelle descritte, provate con la prova del punto 7 e con una finestra di prova
(filtro e gruppi per Stato e per Tipo, ordine per Dimensione, cambio di riquadro attivo); la vista fissa e il
ritorno provati; misure scritte; zero avvisi MSVC e zig; `/controllo` sul codice della fase; ARCHITETTURA e
DESIGN §10 aggiornati.
