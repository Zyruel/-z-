# 080 · La tabella in core/, terza parte: righe, selezione, cursore, gruppi, barra del filtro
Stato: pronto · Dopo: — (079 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
La selezione, il cursore e lo scorrimento, i gruppi nella geometria delle linee, i passi da
tastiera, il disegno delle righe in Dettagli (fondo, cursore che scivola, intestazioni dei gruppi)
e la barra del filtro sono in `core/` su `TableState`; la lista di [z]f li usa in tutte e tre le
viste; nessun comportamento cambia.

## Perché
`locale/piani/motore.md`, "La tabella", "Le righe" (065). Senza, [z]t riscriverebbe selezione e
tastiera della lista: un doppione.

## Da leggere
- `locale/piani/motore.md`, "Le righe".
- `docs/z-f/DESIGN.md` di [z]f: lista, selezione, gruppi, tastiera; `docs/z-f/ARCHITETTURA.md`, gruppi.
- `app/z-f/app.cpp` righe 400–650 e 1405–1450, `render.cpp` righe 264–320 e 490–525, `input.cpp`
  (dove chiama `lineStep`, `pageStep`, `sel*`).

## Da fare
1. `/prova` sul commit prima: frame in Dettagli, Elenco e Icone, con e senza gruppi.
2. In `core/`, su `TableState` e sulla geometria a linee (`perLine`, `cellW`, `cellH`; [z]t ha
   `perLine` 1): `sel*`, `clampScroll`, `scrollToItem`, `cursorInView`, `ensureVisible`,
   `groupsPlace`, `groupOf`, `itemAlong`, `itemsInSpan`, `groupHeadAt`, `lineStep`, `pageStep`,
   `drawItemBg`, `drawGroupHeads`, `drawBarFilter` con il suo campo. La rinomina, le icone e le
   miniature restano di [z]f (`ensureVisible` chiede la rinomina in corso con un richiamo).
3. `docs/z-f/ARCHITETTURA.md` e CLAUDE.md (con il sì di Zyruel).
4. Le regole visive della tabella, che dal 079 disegna il motore per ogni app, da
   `docs/z-f/DESIGN.md` §7 a `docs/core/DESIGN.md` (CLAUDE.md, principio 5), con un rimando dal
   DESIGN di [z]f: intestazione delle colonne (titoli, freccia, imbuto del filtro, bordo sotto il
   mouse), menu delle colonne, dei gruppi e del filtro, e le righe di questo prompt. Deciso con
   Zyruel il 10/12/2026: in una volta, qui, e non nel 079.

## Fuori dal compito
La chiave della riga e l'ordine fermo (071); Elenco e Icone come viste del motore; cambiare la
tastiera o la selezione.

## Fatto quando
- Zero avvisi MSVC e zig; i frame del passo 1 come prima.
- `prove/colonne-prova.py`, `prove/griglia-prova.py` e le prove dei gruppi passano; tastiera
  (frecce, Pag, Home/Fine, Shift, Ctrl) e rettangolo provati in Dettagli ed Elenco con i gruppi.
- `git grep -nE "\bA\.|Listing|Entry" core/` vuoto.
