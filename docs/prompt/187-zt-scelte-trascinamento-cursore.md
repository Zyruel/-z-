# 187 · [z]t: un file trascinato ridà la tastiera alla lista; il cursore del filtro
Stato: in corso · Dopo: 185 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zt, in `.claude/worktrees/z-t`

## Obiettivo
Dopo aver trascinato un file su [z]t, Canc agisce sui processi trovati; il cursore del filtro si vede solo se i
tasti vanno al campo.

## Perché
Scelte di Zyruel del 23/12/2026, con i motivi scelti con le opzioni: si trascina un file proprio per arrivare a
quei processi; un solo cursore dice dove finisce quello che scrivi.

## Da leggere
`app/z-t/input.cpp` (`WM_DROPFILES`); DESIGN [z]t §6; il diff del 185 su `dev-core`.

## Da fare
Comincia con `git merge dev-core`.
1. Il trascinamento di un file toglie la tastiera al campo del filtro (il percorso resta nel filtro).
2. Il richiamo del 185 dove in [z]t i tasti vanno altrove (pannelli, menu a comparsa).

## Fatto quando
- La prova della casella copre il trascinamento (clic nel campo, file trascinato, Canc chiede di chiudere) e
  fallisce senza la modifica; zero avvisi MSVC e zig.
- DESIGN [z]t e NOVITA aggiornati.
