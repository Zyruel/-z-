# 088 · [z]f sul motore del 086: avvio, barra della lista, F12, larghezze, tooltip
Stato: bozza · Dopo: 086 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
[z]f chiama dal motore i cinque punti del 086 e non ne ha più copie sue, con lo stesso
comportamento di prima.

## Perché
Seconda parte del 086, divisa dal 087 (D-023): il motore su `dev-core`, ogni app lo adotta sul suo
ramo.

## Da leggere
- Il commit del 086 su `dev-core` e l'elenco che ha scritto in `docs/core/` (cosa chiamare, cosa
  togliere).
- `docs/z-f/ARCHITETTURA.md`, "Avvio, finestra e rendering".

## Da fare
1. `git merge dev`, poi `git merge dev-core` in `dev-zf`.
2. Per ogni punto del 086 (avvio, barra di scorrimento della lista, F12 con l'azzeramento dei
   massimi, larghezze delle colonne, tooltip), [z]f chiama il motore e toglie la sua copia
   (`enableDpiAwareness`, `activateLater`, `thumbRect`, `listThumbDrag`, `tipMouseMove` e quelle
   dell'elenco).
3. `docs/z-f/ARCHITETTURA.md` e le regole di [z]f (`.claude/rules/z-f.md`) senza i nomi tolti.

## Fuori dal compito
`core/`: un difetto del motore trovato qui si scrive e si corregge su `dev-core` con un prompt suo.
Niente che cambi il comportamento di [z]f.

## Fatto quando
- Zero avvisi con MSVC e zig; `--prova-avvio` come prima.
- `prove/confronto.sh` dal commit prima dell'unione: catture uguali.
- In `app/z-f/` nessuna definizione dei nomi tolti (`git grep`).
