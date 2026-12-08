# 040 · Riquadri, fase 2: la struttura del riquadro, con un riquadro solo
Stato: pronto · Dopo: 039 · In parallelo con: —

## Obiettivo
Esiste il riquadro (lista, schede, `CB` del percorso, `Preview` dell'anteprima, posizione e misure
dell'anteprima) e la finestra ne ha un elenco con un indice attivo; con un riquadro solo [z]f è
identico a oggi.

## Perché
Fase 2 di "Riquadri affiancati" (`docs/DESIGN.md` §10). Ogni riquadro ha la sua anteprima e la sua
riga del percorso: `PV` (`preview.cpp`) e `CB` (`crumbs.cpp`) oggi sono uno per finestra.

## Da leggere
- `docs/DESIGN.md` §10, "Riquadri affiancati".
- `src/app.h` (dopo il 039), `src/crumbs.cpp` (`CB`), `src/preview.cpp` (`struct Preview`, `PV`).
- `docs/ARCHITETTURA.md`, "Percorso a segmenti e Vai a", "Tooltip e anteprima".

## Da fare
1. `struct Pane` (nome da scegliere): `ListPane` e `ListNav` della lista (il 039 ha messo la
   navigazione in `ListNav`, che lo scope dell'anteprima non scambia: DESIGN §10), schede,
   `Crumbs`, `Preview`, `prevOpen`/`prevBottom`/misure. Quelli del riquadro attivo vivono dove
   vivono oggi; gli altri nella loro struttura. Uno scope (come `PaneScope`) rende attivo per un
   momento un altro riquadro (puntatori `t_cb`, `t_pv` e scambio di `ListPane` e `ListNav`) e
   rimanda navigazione e layout all'uscita.
   - *Proposta del 039, da valutare qui:* i 16 campi che `tabSwap` scambia con `TabState` (tutti
     tranne `back`/`fwd`) in una base comune (`TabList`?) di `ListPane` e `TabState`: `tabSwap`
     diventa uno scambio della base più la cronologia, e i nomi (`t.cur`, `A.cur`) non cambiano.
2. Le impostazioni dell'anteprima (`anteprima`, posizione, misure) diventano del riquadro attivo;
   con un riquadro solo si leggono e salvano come oggi.
3. I risultati dei thread (lettura, anteprima, osservatore) portano il riquadro (o la sua
   generazione) e si consegnano a lui; con un riquadro solo la strada è la stessa di oggi.
4. Misure prima e dopo, zero avvisi.

## Fuori dal compito
Dividere, disegnare più riquadri, barra del titolo.

## Fatto quando
- Compila senza avvisi, nessun cambiamento visibile, misure uguali entro il rumore.
- `docs/ARCHITETTURA.md` descrive il riquadro e lo scope.
