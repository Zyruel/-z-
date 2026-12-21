# 174 · Motore: il campo del filtro della tabella è una casella vera dopo un clic
Stato: in corso (ramo dev-core) · Dopo: 173 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Un clic sul campo del filtro dà il cursore a una casella (selezione, frecce, appunti); scrivere
dalla lista resta come oggi; la parola del conteggio è dell'app.

## Perché
Issue 27, con la scelta di D-036: il fuoco va al campo **solo col clic**, perché scrivendo dalla
lista le frecce devono continuare a muovere le voci (in [z]f è così oggi). `tableFilterBarDraw`
disegna un cursore finto in fondo al testo e ha «elemento/elementi» scritti dentro.

## Da leggere
`core/table-rows.cpp` (`TableFilterBar`, `tableFilterBarDraw`, `tableFilterFieldAt`,
`tableFilterClearAt`); `core/text.cpp` (`TextField`: `press`, `dragTo`, `key`, `insert`,
`clipAskText`, `ClipText`, `ClipSet`); `core/draw.cpp` (`drawField`); in `prove/motore-minimo.cpp`
`WM_KEYDOWN`, `WM_CHAR`, il clic sul campo, `WM_APP_CLIPTEXT`/`WM_APP_CLIPSET`;
`docs/core/DESIGN.md` §7, "campo del filtro".

## Da fare
1. La `TextField` e il suo fuoco stanno in `TableFilterBar`; il filtro applicato resta la stringa
   `TableState::filter` (le app la leggono e la scrivono, e cambia con la scheda). Alla presa del
   fuoco la casella copia il filtro; se l'app lo cambia da fuori, la casella lo segue.
2. Funzioni del motore che l'app chiama: presa e perdita del fuoco, clic e trascinamento, tasto,
   carattere, testo incollato. Dicono se il filtro è cambiato, così l'app rifà la vista. Senza
   chiamarle un'app si comporta come oggi.
3. Con il fuoco: ← → Home Fine, Maiusc, Ctrl+A/C/X/V, Canc, Backspace alla casella (`drawField`
   dopo l'imbuto, la × resta). Il clic altrove toglie il fuoco. Esc vuota il filtro e torna alla
   lista.
4. La parola: due puntatori in `TableFilterBar` (singolare e plurale), di partenza «elemento» ed
   «elementi».
5. Il programma minimo collega le funzioni. DESIGN comune §7: il fuoco, i tasti, la parola.
6. Alla chiusura, chiedere a Zyruel di chiudere la Issue 27 con un commento: `/rilascio` non la vede.

## Fuori dal compito
Collegare la casella in [z]f e [z]t (un prompt sul loro ramo, da proporre). Il filtro per colonna.

## Deciso da Zyruel (21/12/2026)
Su, Giù, PagSu, PagGiù e Invio con il fuoco nel campo vanno alla lista: si filtra e si scende tra i
risultati senza mouse.

## Fatto quando
- Nella cartella di `dev-core`, `cmd //c '.\build.bat motore avvio'`: MSVC e zig senza avvisi.
- Nel programma minimo (`prove/finestra-prova.py`, `/prova` §8): scritto dalla lista, le frecce
  muovono le righe; dopo un clic sul campo il cursore si sposta, Maiusc+← seleziona, Ctrl+C e
  Ctrl+V incollano nel mezzo; Esc vuota e torna alla lista.
- `Filtra N elementi…` di partenza; un'altra parola data dal programma minimo si vede.
