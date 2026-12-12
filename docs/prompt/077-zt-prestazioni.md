# 077 · [z]t, sesta fase: Prestazioni, i grafici
Stato: bozza · Dopo: 098 (076 chiuso, commit `e72e805` su `dev-zt`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
La voce Prestazioni di [z]t mostra i grafici degli ultimi 60 secondi di CPU (anche per processore),
memoria, I/O dei dischi, rete e GPU, con un componente "grafico" nuovo in `core/`; un clic su un
totale della barra laterale porta lì.

## Perché
Zyruel usa la scheda Prestazioni del task manager di Windows (prompt 063). Il grafico è un
componente nuovo: va in `core/`, perché servirà anche al dettaglio di un processo.

## Da leggere
- `docs/z-t/DESIGN.md` §7; `docs/z-t/ARCHITETTURA.md`, "Totali".

## Da fare
1. Prima del codice, il design del grafico con Zyruel (linee, scala, assi, colori nuovi con i due
   valori in `theme.h`, cosa fa il mouse): in `docs/core/DESIGN.md` se è un componente della suite.
2. GPU: misurare con un programma in `prove\` D3DKMT e i contatori "GPU Engine" (totale e per
   processo, senza diritti), poi scegliere.
3. I grafici, con un frame sotto 1 ms; nessun disegno con la finestra ridotta a icona.

## Fatto quando
- Misure e documenti come nel 071; il grafico documentato come componente di `core/`.
