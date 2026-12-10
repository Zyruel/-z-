# 079 · La tabella in core/, seconda parte: colonne, larghezze, intestazione, menu
Stato: pronto · Dopo: — (069 e 085 chiusi) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
La disposizione delle colonne, le larghezze trascinate e adattate, l'intestazione con la freccia e
l'imbuto, i menu delle colonne, del filtro e dei gruppi lavorano su colonne qualsiasi, in `core/`;
i Dettagli di [z]f li usano con le colonne dei file; nessun comportamento cambia.

## Perché
`locale/piani/motore.md`, "La tabella", "Le colonne" (065). [z]t ha colonne sue (PID, CPU,
Memoria…) con lo stesso menu, le stesse larghezze e lo stesso filtro.

## Da leggere
- `locale/piani/motore.md`, "Le colonne" (cosa va nel motore, cosa resta di [z]f).
- `docs/z-f/DESIGN.md` di [z]f, Dettagli e intestazione; `docs/z-f/ARCHITETTURA.md`, colonne.
- `app/z-f/columns.cpp` righe 1–135 e 519–544, `listmouse.cpp` righe 345–528, `menu.cpp` righe
  280–394, `render.cpp` (`paneDraw`, l'intestazione), `settings.cpp` (le larghezze in
  `impostazioni.txt`).

## Da fare
1. `/prova` sul commit prima: frame in Dettagli, trascinamento di un bordo, apertura del menu del
   filtro con i conteggi (F12, "menu del filtro di una colonna").
2. `TableCols` (le definizioni: titolo, tooltip, chiave delle impostazioni, allineamento, verso del
   primo clic) e `TableLayout` (per finestra: `colX`, `colWd`, `colW`, `colOn`) in `core/`; le
   funzioni del piano su di esse; `text(col, row, buf)` in più nella sorgente per `colFit`.
3. [z]f: `kCols` diventa una `TableCols`; restano suoi Destinazione che cede lo spazio, Questo PC e
   l'anteprima in `colWanted`, le etichette di Elenco e Icone.
4. `docs/z-f/ARCHITETTURA.md` e CLAUDE.md (con il sì di Zyruel).

## Fuori dal compito
Selezione, righe, gruppi nella geometria (080); colonne nuove; cambiare chiavi di
`impostazioni.txt`.

## Fatto quando
- Zero avvisi MSVC e zig; i numeri del passo 1 come prima.
- `prove/colonne-prova.py` passa; bordi, doppio clic sul bordo, menu delle colonne, del filtro e dei
  gruppi provati a schermo (o in `prove\da-verificare.md`).
- `git grep -nE "\bA\.|Listing|Entry|COL_" core/` vuoto.
