# 156 · Motore: tre correzioni decise da Zyruel il 20/12/2026
Stato: in corso · ramo dev-core · Dopo: — · In parallelo con: — (il 158 usa il punto 3: va dopo) · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Tre voci di `da-sistemare.md` che toccano il motore sono corrette, provate con `prove/motore-minimo.cpp` dove si può,
e scritte nel DESIGN comune.

## Perché
Scelte di Zyruel del 20/12/2026 (`docs/z-f/DESIGN.md` §10, «Decisioni del 20/12/2026»; le voci sono in
`docs/z-f/da-sistemare.md` su `dev-zf`, «Da correggere»). Motori e [z]f stanno in prompt diversi: il lavoro di [z]f è il 157 e il 158.

## Da leggere
`core/draw.cpp` (`confirmKey`, `confirmCancel`), `core/base.h` (`keyIsModifier`), `docs/core/DESIGN.md` §2 (riga di
`C_FAINT`) e §7 («Conferma sul posto»), `core/update.cpp` (`updSwapRun`, `updAdminStart`, `onUpdate`, `U.running`,
`U.st == UP_ADMIN`), `core/app-richiami.h`.

## Da fare
Per ogni voce `/zw:fix`: prima il caso che fallisce, poi la correzione.
1. **`confirmKey` ignora i modificatori da soli** (motivo di Zyruel: nessuno vuole annullare con Maiusc): se
   `keyIsModifier(vk)` torna `false` senza annullare la conferma; Maiusc, Ctrl, Alt e Win non annullano «Elimina?». Una
   riga in DESIGN comune §7, «Conferma sul posto». Caso: Win+Maiusc+S con la conferma aperta.
2. **`C_FAINT` per «manca»**: si aggiunge alla riga di `C_FAINT` in `docs/core/DESIGN.md` §2 l'uso nelle righe vuote del
   confronto (informazione ripetuta dall'altro lato); nessun codice.
3. **Lo scambio dell'exe in corso, per chi decide di uscire** (motivo: un programma che non parte più): il motore dà
   all'app una domanda «lo scambio di un aggiornamento è in corso?» (`U.running` con `U.st == UP_ADMIN`, sotto il lock) e,
   a scambio finito, un modo di far richiudere l'app che aspettava (un richiamo in `core/app-richiami.h`, chiamata
   diretta come gli altri: `closeIfIdle` in [z]f). Resta del 158 usarla in `closeDeferred`. Attenzione: la finestra del
   consenso di Windows può restare aperta a lungo (l'utente non risponde): chi aspetta l'uscita aspetta anche quella, come
   con la finestra di avanzamento della shell per le operazioni sui file; se il consenso è rifiutato lo scambio finisce
   e l'app esce. Provarlo con la prova dell'aggiornamento esistente, se c'è, o con un programma di `prove\`.
4. ARCHITETTURA (motore), NOVITA (Correzioni), voci tolte da `da-sistemare.md` (le tre qui sopra, che stanno sul ramo
   `dev-zf`: si tolgono dopo l'unione, nel 157, nel 158 o con `git merge dev-core`), zero avvisi MSVC e zig, `/controllo`,
   `/zw:close`.

## Fuori dal compito
Le altre voci di `dev-core` in `da-sistemare.md` (`fileGet` e `netDown`, `saveFailLog`, `tableSlotNearest`, la freccia
dell'ordine, il campo del filtro): non sono decise. Tutto [z]f. [z]t.

## Fatto quando
Un'unione di `dev-core` in `dev-zf` compila senza avvisi; `confirmKey` non annulla con un modificatore (prova); il DESIGN
comune dice i due usi; la domanda sullo scambio esiste e il 158 può chiamarla.
