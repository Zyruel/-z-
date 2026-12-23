# 188 · [z]f: le colonne che non ci stanno le nasconde il motore
Stato: in corso · Dopo: 186 (stesso ramo, `app.cpp`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
In [z]f valgono le regole del motore: una colonna con un filtro si nasconde per ultima e il menu delle colonne
dice «non ci sta»; il codice doppio di [z]f non c'è più.

## Perché
Scelte di Zyruel del 22/12/2026 sulle colonne nascoste per spazio, non ancora valide in [z]f; messo in coda da
Zyruel il 23/12/2026.

## Da leggere
In `docs/z-f/da-sistemare.md` la voce «il nascondersi delle colonne è scritto due volte»: dice i passi e i casi
(`colWanted`, la voce dello Stato). DESIGN comune §7, colonne nascoste per spazio.

## Da fare
Come nella voce di `da-sistemare.md`, che a lavoro finito si toglie.

## Fatto quando
- A finestra stretta, prima e dopo, restano le stesse colonne salvo quelle con un filtro, che ora cedono per
  ultime; il menu dice «non ci sta»; prova che fallisce senza; zero avvisi MSVC e zig.
- NOVITA e ARCHITETTURA aggiornati.
