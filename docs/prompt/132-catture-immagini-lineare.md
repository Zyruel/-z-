# 132 · [z]f dopo l'unione di `dev-core`: le immagini sono identiche a prima (`ZF_IMG_LINEAR`)
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: — · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Due foto di [z]f vero (la lista a icone con le miniature, l'anteprima di un'immagine), prima e dopo
l'unione del 123, con lo stesso numero di pixel diversi: zero; oppure ogni differenza scritta e
spiegata.

## Perché
Il 123 ha dato al motore la scelta `ZF_IMG_LINEAR` (immagini campionate in modo lineare), spenta in
[z]f e [z]t (scelta di Zyruel, 17/12/2026): unendo `dev-core` nulla deve cambiare. Nel programma
minimo le catture sono identiche; in [z]f non le ha fatte né il 128 né il 129.

## Da leggere
- `.claude/skills/prova/SKILL.md`, sezione 4.4 «Foto di riferimento» (`prove\riferimento.py`: foto di
  un ritaglio e confronto pixel per pixel, soglia 0; `cartella.sh --fissa`; `prove\sposta.ps1`) e
  4.1 (`prove\finestra-prova.py`: foto senza permesso dello schermo). Gli strumenti sono su `dev-zf`
  (136, c4365ff).
- `core/gfx.cpp` (il campionatore `sampImg`, `#ifdef ZF_IMG_LINEAR`), `core/base.h`.

## Da fare
1. «Prima»: l'ultimo commit di `dev-zf` che non contiene `78ecff6` (`git merge-base --is-ancestor
   78ecff6 <commit>`; si trova con `git log --merges` sulle unioni di `dev-core`). Si compila in
   una cartella di scratchpad (`git worktree add` staccato, mai cambiare il ramo di `z-f`) e si
   toglie dopo. «Dopo»: la punta di `dev-zf`.
2. Una cartella sempre uguale con immagini che si riducono davvero: `bash prove/cartella.sh
   immagini-132 --fissa` e dentro, in `foto`, immagini finte deterministiche più grandi della
   miniatura, con tratti fini (righe e scacchiera, dove il campionamento lineare e quello vicino
   danno pixel diversi); la sessione le scrive con uno script nello scratchpad. Stesse impostazioni
   per le due build (`prove\dev.bat`, profilo `z-f-dev`, `--scala` mai usato: è 100%): la finestra
   alla stessa misura (`--misura 1800 1200`, il mouse vero fuori: `prove\sposta.ps1`), la lista a
   icone con le miniature e l'anteprima di un'immagine ridotta.
3. «Prima» e «dopo» con `riferimento.py`: `salva` con la build «prima» (nomi `img132-lista`,
   `img132-anteprima`, un ritaglio ciascuno), `confronta` con la build «dopo», stessa serie 100.
   Uscita 0 = identiche: si scrive nella chiusura (numero di pixel diversi: 0). Uscita 1: `docs/z-f/da-sistemare.md`,
   con il numero dei pixel, il rettangolo e `build\riferimento-100-<nome>.png`; non si corregge qui. Le foto
   `img132-*` sono una prova di questa sessione: non si committano (le si toglie da `prove/riferimento/100/`), salvo
   che Zyruel le voglia tra quelle fisse. Se le due foto della stessa build non vengono uguali tra loro, ci si ferma e si
   scrive perché (4.4): la soglia non si allarga.
4. La voce del 123 in `prove/da-verificare.md` (se c'è) si toglie.

## Fuori dal compito
Accendere `ZF_IMG_LINEAR` (è un'idea: `docs/z-f/idee.md`, «Miniature e anteprima morbide quando sono
ridotte»). La prova in [z]t: non ha la lista a icone.

## Da chiedere a Zyruel
Niente.

## Fatto quando
- Le due coppie di foto confrontate, con il numero dei pixel diversi scritto.
- Nessuna voce del 123 o del 128 sulle catture resta nella coda o in `prove/da-verificare.md` (oggi
  il README non ne ha: il controllo è solo non lasciarne).
- Il worktree staccato del «prima» e la cartella `immagini-132` sono tolti.
