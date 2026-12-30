# 225 · [z]f usa la riga della versione del motore
Stato: pronto · Dopo: 108 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
La riga della versione nel piede delle opzioni di [z]f è quella del motore, senza copia.

## Perché
Il 108 ha portato riga e clic in `core/update.cpp` per [z]t (commit «Motore: la riga della versione»
su `dev-core`); Zyruel ha scelto che [z]f passi lì con un prompt suo.

## Da leggere
`.claude/rules/motore.md` (la riga della versione); in `core/update.cpp` da `updUrlRun` in poi;
in `app/z-f/options.cpp` `updAction` e il piede con la versione e il glifo.

## Da fare
1. Unire `dev-core` in `dev-zf`.
2. `options.cpp`: `updRowLayout`/`updRowDraw`/`updRowAt`, `updOpenRelease`, `updClick` al posto del
   codice di [z]f; togliere il codice rimasto morto e la voce di `updAction` in `.claude/rules/z-f.md`
   (le modifiche a `.claude/` vanno su `dev`).
3. Controllare `WM_APP_UPDOPEN` (l'avviso se la pagina non si apre).
4. Prove sulla build di prova: riga, glifo, clic sulla versione, doppio clic.

## Fuori dal compito
Cambiare l'aspetto o il comportamento della riga.

## Fatto quando
`build.bat z-f` senza avvisi (MSVC e zig); la riga si vede e si clicca come prima.
