# 095 · [z]t: la barra laterale con Processi e i totali
Stato: in corso · ramo `dev-zt` (eseguito da Opus, sforzo medio, su richiesta di Zyruel) · Dopo: 093 (074 chiuso) · In parallelo con: — (il 094 è chiuso, commit `f4ae537` su `dev-zf`) · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t ha la barra laterale, fatta con il componente del motore: la voce Processi con il conteggio e,
in fondo, i totali di CPU, memoria, I/O e rete con la barra d'uso.

## Perché
Era il passo 1 del 074. La barra laterale è la struttura scelta per le parti di [z]t (prompt 063,
DESIGN §3) e le parti dopo (076, 077) ci si appoggiano.

## Da leggere
- `docs/z-t/DESIGN.md` §3 e §8; `docs/z-t/ARCHITETTURA.md`, "Come funziona" (la lettura periodica) e
  "Totali"; il componente in `core/` (093);
- `app/z-t/render.cpp` (`layout`), `app/z-t/procs.cpp`, `app/z-t/app.h`.

## Da fare
1. Nella cartella del ramo: `git merge dev`, poi `git merge dev-core`.
2. La barra a sinistra con la voce Processi e il conteggio in `C_DIM`; `layout` dà alla tabella e al
   pannello di dettaglio lo spazio che resta.
3. I totali, letti sul thread della lettura periodica e consegnati con la stessa `workPost`: CPU (la
   somma dei processi), memoria in uso su totale (`GlobalMemoryStatusEx`), I/O del disco fisico
   (`IOCTL_DISK_PERFORMANCE`), rete (`GetIfTable2`). I costi misurati sono in ARCHITETTURA, "Totali".
4. Un clic su un totale: finché non c'è Prestazioni (077) non è cliccabile, o dà un avviso che lo dice.
5. I passi di `CLAUDE.md`, "Dopo": misure con F12 e `z-t-log.txt`, `docs/z-t/ARCHITETTURA.md`,
   `NOVITA.md` e DESIGN, zero avvisi, `/controllo`.

## Fuori dal compito
Le altre voci (Servizi e App di avvio: 076; Prestazioni: 077); colonne, gruppi e filtro (074).

## Da chiedere a Zyruel
- Prima: la scala della barra d'uso di I/O e rete. CPU e memoria hanno la loro (100% e il totale);
  per I/O e rete serve un riferimento (il picco recente, la velocità del collegamento…).
- Se la barra si ridimensiona e si nasconde: la risposta data al 093, stesso componente.
- A schermo: ordine delle voci e dei totali, le parole delle etichette.

## Fatto quando
La barra c'è con Processi e i quattro totali, che si aggiornano al secondo; il lavoro del thread
dell'interfaccia resta entro 0,5 ms e il frame sotto 1 ms (DESIGN §8); documenti aggiornati.
