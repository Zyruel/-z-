# 192 · [z]f: con una rinomina rimasta aperta il cursore va dove vanno i caratteri
Stato: in corso · Dopo: 191 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Con la casella del nome aperta e i tasti nel filtro di un'altra lista, il cursore si vede nel filtro e non nel nome.

## Perché
Scelta di Zyruel del 24/12/2026 (`locale/scelte-design.md`): un solo cursore, dove va ciò che scrivi. La frase di
DESIGN comune §7 è già precisata dal 189.

## Da leggere
La voce «con una rinomina rimasta aperta…» in `docs/z-f/da-sistemare.md`; `appKeysElsewhere` in `app/z-f/input.cpp`;
in `app/z-f/render.cpp` i tre `drawField(A.renameField, …)`; `drawField` in `core/draw.cpp` (ha già `caret`).

## Da fare
1. `git merge dev` e `git merge dev-core` (porta il DESIGN del 189).
2. Prima il caso che fallisce, in `prove/filtro-casella-prova.py`: rinomina con un nome non valido (la casella resta),
   clic nel filtro dell'anteprima di una cartella, un testo: il filtro ha il cursore, il nome no. Poi i tasti tornano
   alla casella del nome: il contrario.
3. Oggi `appKeysElsewhere` risponde sì per qualsiasi rinomina (`A.renaming || PV.pane.renaming`; dentro `PaneScope`
   le due sono scambiate): deve dire sì solo se i tasti sono della casella del nome. La stessa domanda decide il
   `caret` dei tre `drawField` del nome, in un punto solo.
4. Controllare gli altri modi in cui i tasti vanno altrove a rinomina aperta (l'altro riquadro, le opzioni, «Vai a»,
   il menu di Windows), se la casella ci resta: non verificato. Vale la stessa regola.
5. ARCHITETTURA e NOVITA; la voce di `da-sistemare.md` si toglie.

## Fuori dal compito
Quando la casella del nome si chiude o resta (com'è). [z]t, che non rinomina file.

## Fatto quando
- Da Bash, nella copia: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi.
- `python -I -X utf8 prove/filtro-casella-prova.py` passa; il caso nuovo fallisce senza la modifica.
- `/controllo` sui file cambiati: i rilievi corretti, o scritti in `da-sistemare.md` se chiedono una scelta.
