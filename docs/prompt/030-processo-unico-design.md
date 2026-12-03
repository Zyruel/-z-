# 030 · Tutte le finestre in un solo processo: design e piano
Stato: pronto · Dopo: 029 · In parallelo con: —

## Obiettivo
Il processo unico ha le scelte di Zyruel in `docs/DESIGN.md` §10 e un piano in fasi diviso in
prompt; oppure, se la misura del 029 dice che risparmia poco, Zyruel lo ha scartato e la voce di
`docs/idee.md` dice perché.

## Perché
`docs/idee.md`, "Finestre" › "Tutte le finestre in un solo processo": circa 75 MB di memoria
privata a finestra, e Zyruel preferisce lavorare con tutto in una finestra e con i profili.
Sblocca le schede di tutte le finestre nei profili ("Profili: le strade non prese") e dà al
launcher (031) un processo che c'è già.

## Da leggere
- Il risultato del prompt 029 (ARCHITETTURA.md, misure della memoria; la voce in `idee.md`).
- `src/app.h` (`App A`, una per processo), `src/gfx.cpp` (`static Gfx G`).
- `src/main.cpp`: la finestra principale e `forwardToRunning` (il mutex `-istanza`, le cartelle
  da fuori consegnate a una finestra già aperta), l'opzione `finestre_separate`.
- `docs/ARCHITETTURA.md`, "Avvio, finestra e rendering" e "Aggiornamento automatico" (il riavvio
  di tutte le finestre, `updRestartAll`); `docs/DESIGN.md` §7 "Profili".

## Da fare
1. Se il risparmio per finestra misurato dal 029 è piccolo, portare a Zyruel i numeri e la
   domanda se fermarsi qui; se ci si ferma, scriverlo in `idee.md` e chiudere.
2. Mappare lo stato per finestra: `A`, `G` e gli `static` dei moduli (circa 300 righe che
   cominciano con `static` e finiscono con `;` nei .cpp, conteggio grezzo del 03/12). Dire quali
   restano del processo (cache di icone e miniature, impostazioni, preferiti) e quali vanno per
   finestra.
3. Confrontare i modelli: un thread per finestra con `thread_local` (il rischio scritto in
   `idee.md`: un thread di lavoro che legge `A` trova una copia vuota) o un contesto esplicito
   per finestra; costo, rischio, quante righe tocca.
4. Scrivere le scelte in DESIGN.md §10 (i non scelti in `idee.md`) e le fasi come prompt (dal primo numero libero),
   ognuna che compila senza avvisi e lascia [z]f usabile.

## Fuori dal compito
Codice; le cartelle affiancate (028), salvo dire come convivono le due cose.

## Da chiedere a Zyruel
- Un crash chiude tutte le finestre: accettabile, con le schede riaperte (`tabsSerialize`)?
- "Nuova finestra" sempre nello stesso processo, o resta un modo per aprirne una separata?
- I profili tengono le schede di tutte le finestre?

## Fatto quando
- DESIGN.md §10 ha le scelte segnate "Deciso" con il motivo, e i prompt delle fasi sono nella
  coda; oppure `idee.md` dice che è scartato, con i numeri e il motivo di Zyruel.
