# 087 · I rami per area: `dev-core`, `dev-zf`, `dev-zt`, poi `dev` e `main`
Stato: bozza · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
Si lavora con un ramo per area (D-023 in `locale/decisioni.md`): `dev-core` il motore, `dev-zf`
[z]f, `dev-zt` [z]t. Un ramo entra in `dev` solo quando la sua app esce, `dev-core` a ogni
rilascio. Regole, skill e copie di lavoro lo dicono.

## Perché
D-023 sostituisce D-022 per i rami. Zyruel la vuole subito, prima del 086, perché `dev` resti
sempre rilasciabile e ogni area abbia il suo ramo.

## Da leggere
- `locale/decisioni.md`, D-021, D-022 e D-023; `locale/idee.md`, le alternative a D-022 e D-023.
- `CLAUDE.md`, "Rami e cartelle"; `docs/prompt/README.md`, "Ramo".
- `.claude/skills/rilascio/SKILL.md`, `.githooks/pre-push`, `.claude/hooks/regole.sh`.

## Da fare
1. Le scelte della sezione sotto, con Zyruel, scritte in D-023.
2. I rami: `dev-core` e `dev-zf` nascono da `dev`, con le copie di lavoro che servono (come
   `.claude/worktrees/z-t`, D-022). Push dei rami nuovi solo con il sì di Zyruel.
3. `CLAUDE.md` "Rami e cartelle" (con il sì di Zyruel), il campo Ramo in
   `docs/prompt/README.md` e nei prompt in coda (086 diviso in tre parti, D-023), e `/rilascio`:
   prima di un rilascio, `dev-core` e il ramo dell'app entrano in `dev`; per D-021, escono anche
   le app già uscite il cui ramo ha unito `dev-core`.
4. `.githooks/pre-push`, `regole.sh` e i rami protetti della guardia `zw`: cosa resta protetto
   (`main`, e `dev`?).

## Fuori dal compito
Il codice. Le skill di altri progetti e il plugin `zw`: se serve, un prompt nella loro coda.

## Da chiedere a Zyruel
- Quale ramo sta nella cartella principale `-z-` e quali nelle copie di lavoro.
- Dove vanno i file comuni (coda dei prompt, skill, `CLAUDE.md`, `prove/`, `build.bat`), e su
  quale ramo si chiude un prompt.
- Se `dev` diventa protetto come `main`, cioè se ci si scrive solo da `/rilascio`.

## Fatto quando
- `git branch` mostra `dev-core`, `dev-zf` e `dev-zt`; `git worktree list` le copie scelte.
- `CLAUDE.md`, `docs/prompt/README.md` e `/rilascio` dicono lo stesso flusso, senza `dev` come
  ramo di lavoro.
- Il 086 dice su quale ramo va ogni sua parte.
