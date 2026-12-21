# 175 · Motore: le colonne che non stanno nemmeno al minimo si nascondono, se l'app lo chiede
Stato: in corso · ramo dev-core · Dopo: 174 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
In un'app che lo accende, con la tabella stretta le colonne al minimo si nascondono una alla volta
invece di restare troncate; [z]f e [z]t restano uguali.

## Perché
Issue 28, con la scelta di D-036: **lo accende l'app**, così chi ha poche colonne non vede sparire
dati da un riquadro stretto. `tableColsPlace` cede le larghezze fino a `COL_MIN` e lì si ferma.

## Da leggere
`core/table-cols.cpp` (`TableCols`, `TableLayout`, `tableColsPlace`, `tableColMax`, `tableColArrow`,
`tableMenuCols`, il trascinamento dei bordi); i chiamanti di `tableColsPlace`
(`prove/motore-minimo.cpp`, `app/z-f/app.cpp`, su `dev-zt` `app/z-t/render.cpp`);
`docs/core/DESIGN.md` §7, "La tabella".

## Da fare
1. Un membro di `TableCols` con un valore di partenza spento (le app lo inizializzano con le graffe:
   non devono cambiare).
2. In `tableColsPlace`, acceso: prima si decide quali colonne stanno, contando ognuna a `COL_MIN` e
   nascondendo (`colWd` 0) nell'ordine di `yield`; poi la cessione di oggi solo tra quelle rimaste,
   dalle larghezze volute, così lo spazio liberato torna a loro. La colonna 0 non si nasconde mai.
3. La colonna nascosta resta spuntata nel menu (`colOn`), non si scrive in `impostazioni.txt` e
   torna da sola. Controllare che intestazione, imbuto, freccia dell'ordine, bordi da trascinare e
   doppio clic sul bordo la trattino come una colonna a larghezza 0.
4. Il programma minimo ha almeno quattro colonne, con l'opzione accesa da un argomento. DESIGN
   comune §7: la regola.
5. Alla chiusura, chiedere a Zyruel di chiudere la Issue 28 con un commento: `/rilascio` non la vede.

## Fuori dal compito
L'ordine di `yield` (è dell'app). Un segno di colonne nascoste. Accenderlo in [z]f o [z]t.

## Deciso da Zyruel (21/12/2026)
La soglia è `COL_MIN` per tutte le colonne: la larghezza minima di oggi, nessun dato nuovo da dare
nelle app.

## Fatto quando
- Nella cartella di `dev-core`, `cmd //c '.\build.bat motore avvio'`: MSVC e zig senza avvisi.
- Nel programma minimo, acceso: stringendo, le colonne scendono a `COL_MIN` e poi spariscono nel
  loro ordine, allargando tornano nell'ordine inverso, il menu le mostra spuntate. Spento: due
  catture alla stessa misura uguali a prima.
