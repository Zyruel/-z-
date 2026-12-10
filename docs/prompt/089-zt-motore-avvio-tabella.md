# 089 · [z]t sul motore del 086: avvio, barra della lista, F12, larghezze, tooltip
Stato: bozza · Dopo: 086 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
`app/z-t/` non ha più copie di `core/` né di `app/z-f/` per i cinque punti del 086: [z]t li
chiama dal motore.

## Perché
Terza parte del 086, divisa dal 087 (D-023). Il controllo del 071 ha trovato in `app/z-t/` parti
uguali o quasi a [z]f; il 073 vuole i tooltip dell'intestazione del motore.

## Da leggere
- Il commit del 086 su `dev-core` e l'elenco che ha scritto in `docs/core/`.
- `app/z-t/main.cpp`, `input.cpp`, `render.cpp`; `docs/z-t/ARCHITETTURA.md`.

## Da fare
1. `git merge dev`, poi `git merge dev-core` in `dev-zt`.
2. Per ogni punto (avvio con `FIRST_WAIT` del motore, barra di scorrimento della lista con
   `thumbDrag`, `scrollBarDown`, `gestureEnd`, F12 con l'azzeramento dei massimi, larghezze delle
   colonne con il massimo del motore, tooltip dell'intestazione e della × del filtro), [z]t chiama
   il motore e toglie la sua copia.
3. `docs/z-t/ARCHITETTURA.md` senza i nomi tolti; in `docs/z-t/NOVITA.md` i comportamenti che
   cambiano (F12 che azzera i massimi, i tooltip nuovi).

## Fuori dal compito
`core/`: un difetto del motore si corregge su `dev-core`, con un prompt suo. Il tooltip delle righe
(073).

## Fatto quando
- Zero avvisi con MSVC e zig per [z]t; `--prova-avvio` come prima.
- `app/z-t/` non ha codice uguale a quello di [z]f per i cinque punti; `/controllo` lo conferma.
