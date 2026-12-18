# 132 · [z]f dopo l'unione di `dev-core`: le immagini sono identiche a prima (`ZF_IMG_LINEAR`)
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: — · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Due foto di [z]f vero (la lista a icone con le miniature, l'anteprima di un'immagine), prima e dopo
l'unione del 123, con lo stesso numero di pixel diversi: zero; oppure ogni differenza scritta e
spiegata.

## Perché
Il 123 ha dato al motore la scelta `ZF_IMG_LINEAR` (immagini campionate in modo lineare), spenta in
[z]f e [z]t (scelta di Zyruel, 17/12/2026): unendo `dev-core` nulla deve cambiare. Nel programma
minimo le catture sono identiche; in [z]f non le ha fatte né il 128 né il 129.

## Da leggere
- `.claude/skills/prova/SKILL.md`, sezione 4 (`prove\finestra-prova.py`: foto senza permesso
  dello schermo) e `prove\cartella.sh` (cartella di prova con immagini finte).
- `core/gfx.cpp` (il campionatore `sampImg`, `#ifdef ZF_IMG_LINEAR`), `core/base.h`.

## Da fare
1. «Prima»: l'ultimo commit di `dev-zf` che non contiene `78ecff6` (`git merge-base --is-ancestor
   78ecff6 <commit>`; si trova con `git log --merges` sulle unioni di `dev-core`). Si compila in
   una cartella di scratchpad (`git worktree add` staccato, mai cambiare il ramo di `z-f`) e si
   toglie dopo. «Dopo»: la punta di `dev-zf`.
2. Stessa cartella di prova, stessa finestra, stesse impostazioni (`prove\dev.bat`, profilo
   `z-f-dev`): foto della lista a icone con miniature e dell'anteprima di un'immagine ridotta,
   a 100%, con le due build.
3. Confronto pixel per pixel. Se identici: la voce del 123 in `prove/da-verificare.md` (se c'è)
   si toglie e si scrive il risultato nella chiusura. Se diversi: `docs/z-f/da-sistemare.md`, con
   le due foto in `build\` e il punto del primo pixel diverso; non si corregge qui.

## Fuori dal compito
Accendere `ZF_IMG_LINEAR` (è un'idea: `docs/z-f/idee.md`, «Miniature e anteprima morbide quando sono
ridotte»). La prova in [z]t: non ha la lista a icone.

## Da chiedere a Zyruel
Niente.

## Fatto quando
- Le due coppie di foto confrontate, con il numero dei pixel diversi scritto.
- Il README della coda non ha più le voci del 123 e del 128 sulle catture.
