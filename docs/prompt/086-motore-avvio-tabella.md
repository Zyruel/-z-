# 086 · Il motore per la seconda app: avvio, barra della lista, F12, larghezze, tooltip della tabella
Stato: in corso · Dopo: — (087 e 071 chiusi) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
Il codice che [z]t ha copiato da [z]f nella prima fase è nel motore, pronto per le due app; le app
lo adottano sui loro rami (088 per [z]f, 089 per [z]t).

## Perché
Il controllo del 071 (10/12/2026) ha trovato in `app/z-t/` parti uguali o quasi a [z]f, alcune
già diverse tra loro (il ripiego dei DPI, il massimo delle larghezze, i massimi di F12 azzerati
solo in [z]f). Il 073 vuole i tooltip dell'intestazione, che oggi sono solo di [z]f. Diviso in tre
prompt dal 087 (D-023): su `dev-core` si tocca solo il motore.

## Da leggere
- `app/z-t/main.cpp`, `input.cpp`, `render.cpp` (su `dev-zt`: `git show dev-zt:app/z-t/…`) e i
  punti di [z]f citati sotto.
- `docs/z-f/ARCHITETTURA.md`, "Avvio, finestra e rendering" e "Regole comuni del codice".

## Da fare
Nel motore, scegliendo la versione giusta quando le due app differiscono:
1. L'avvio: `d3dPreload`, i DPI con il ripiego (`enableDpiAwareness`, z-f `main.cpp`), la classe
   della finestra, la comparsa senza attivarsi e l'attivazione dopo il primo frame
   (`activateLater`), l'attesa breve delle prime letture con il suo tempo in `core/theme.h`
   (in [z]f `< 100` scritto a mano, in [z]t `FIRST_WAIT`), la mediana della prova d'avvio.
2. La barra di scorrimento della lista: disegno del cursore, pressione, trascinamento ed Esc che
   lo annulla (z-f `thumbRect`, `listThumbDrag`; z-t `thumbDrag`, `scrollBarDown`,
   `gestureEnd`) in `core/table-rows.cpp`.
3. F12 aperto e chiuso con l'azzeramento dei massimi, in una funzione del motore (z-f
   `input.cpp`, il tasto F12; [z]t non li azzera).
4. Le larghezze delle colonne in `impostazioni.txt` (`colonna_<chiave>`): scrittura e lettura in
   `core/table-cols.cpp`, con il massimo in `core/theme.h` (oggi 4000 in [z]f, 2000 in [z]t).
5. Il tooltip che segue il mouse (z-f `tipMouseMove`: ritardo, comparsa veloce tra elementi
   vicini, niente con la finestra in secondo piano) nel motore, e quelli dell'intestazione della
   tabella ("Ordina per…", con il verso) e della × del filtro.
6. Per ogni punto, in `docs/core/` e nella lista dei componenti di `CLAUDE.md` (su `dev`, con il
   prompt chiuso), cosa l'app deve chiamare e cosa togliere: è l'elenco del 088 e del 089.

## Fuori dal compito
`app/`: le app adottano il motore nel 088 e nel 089, e su `dev-core` possono non compilare finché
non lo uniscono (D-023). Il tooltip delle righe di [z]t (073).

## Fatto quando
- `git merge dev` prima di cominciare; il commit su `dev-core` tocca solo `core/`, `build.bat`,
  `docs/core/` e `prove/`.
- `prove/motore-minimo.cpp` compila senza avvisi con MSVC e zig e usa i cinque punti.
- Il 088 e il 089 hanno l'elenco dei nomi da togliere e da chiamare.
