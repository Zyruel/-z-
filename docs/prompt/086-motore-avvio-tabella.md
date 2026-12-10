# 086 · Il motore per la seconda app: avvio, barra della lista, F12, larghezze, tooltip della tabella
Stato: bozza · Dopo: 087 (071 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: *Proposta* (D-023): tre parti, il motore su `dev-core`, [z]f che toglie le sue copie su `dev-zf`, [z]t su `dev-zt`; cartelle e passi li fissa il 087

## Obiettivo
Il codice che [z]t ha copiato da [z]f nella prima fase sta nel motore, e le due app lo chiamano
da lì: `app/z-t/` non ha più copie di `core/` né di `app/z-f/`.

## Perché
Il controllo del 071 (10/12/2026) ha trovato in `app/z-t/` parti uguali o quasi a [z]f, alcune
già diverse tra loro (il ripiego dei DPI, il massimo delle larghezze, i massimi di F12 azzerati
solo in [z]f). Il 073 vuole i tooltip dell'intestazione, che oggi sono solo di [z]f.

## Da leggere
- `app/z-t/main.cpp`, `input.cpp`, `render.cpp` e i punti di [z]f citati sotto.
- `docs/z-f/ARCHITETTURA.md`, "Avvio, finestra e rendering" e "Regole comuni del codice".

## Da fare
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
   tabella ("Ordina per…", con il verso) e della × del filtro, usati da tutte e due le app.

## Fuori dal compito
Il tooltip delle righe di [z]t (073). Niente che cambi il comportamento di [z]f: le prove sono le
catture prima e dopo (`prove/confronto.sh`).

## Fatto quando
- Zero avvisi con MSVC e zig per [z]f e [z]t; `--prova-avvio` di tutte e due come prima.
- `app/z-t/` non ha codice uguale a quello di [z]f per i cinque punti; il controllo lo conferma.
- `dev` unito in `dev-zt` (`git merge dev`) prima di cominciare; a fine sessione compila.
