# 082 · Il ramo dev-zt e la seconda copia di lavoro per [z]t
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
Esistono il ramo `dev-zt` (anche su `origin`) e una seconda copia di lavoro su quel ramo in cui
[z]f compila senza avvisi; CLAUDE.md e i prompt di [z]t dicono dove si lavora. Il codice non cambia.

## Perché
D-022 in `locale/decisioni.md`: [z]t si costruisce su `dev-zt` finché non esce, perché il rilascio
corale di D-021 non faccia uscire [z]t a metà. Va fatto prima del 071, il primo prompt con il codice
di [z]t.

## Da leggere
- `locale/decisioni.md`, D-012, D-020, D-021, D-022.
- CLAUDE.md, "Repository" e "Una funzione grande in più sessioni" (la riga "senza worktree").
- https://code.claude.com/docs: dove Claude Code tiene memorie e trascrizioni di un progetto, e come
  tratta i worktree di git. D-022 lo dà come da verificare.

## Da fare
1. La verifica sulla documentazione, con il link e Verificato/Da verificare: se una seconda cartella
   ha memorie e trascrizioni sue, cosa ne perdono `/zw:review` e le memorie del progetto.
2. Le domande a Zyruel (sotto), poi `dev-zt` da `dev`, `git push -u origin dev-zt` (con conferma) e
   `git worktree add <cartella> dev-zt`. `core.hooksPath` e `.git/info/parole-private.txt` sono
   in comune tra le copie (Deduzione: stanno nella cartella comune di git): controllarlo con un
   push di prova bloccato, o leggendo `git rev-parse --git-common-dir`.
3. Nella copia nuova: `locale/` come scelto, poi `cmd //c '.\build.bat z-f dev'` senza avvisi.
4. CLAUDE.md, "Repository": i due rami (D-022), il rilascio corale (D-021), chi lavora dove (i prompt
   di `core/` e di [z]f su `dev`, quelli di [z]t su `dev-zt`), e che una sessione di [z]t comincia
   con `git merge dev` se `dev` è avanti. La riga "senza worktree" vale per la cartella dello stesso
   ramo.
5. I prompt 071 e 073–077: nell'intestazione il ramo e la cartella; il 071 dopo l'080 e l'082.
6. Se il punto 1 dice che `/zw:review` non vede la seconda cartella: con il sì di Zyruel, un prompt
   nella coda di -z-w (come il 025 di D-020), senza toccare i file del plugin.

## Fuori dal compito
`/rilascio` (prompt 083), il codice di [z]t (071), rami separati per `core/` e [z]f (dopo l'081, D-022).

## Da chiedere a Zyruel
- Nome e posto della seconda cartella. Proposta: `Projects\-z-t`, accanto a `-z-` (fuori dal
  repository, come `-z-` per D-013).
- `locale/` nella seconda cartella. Proposta: una giunzione di Windows (un collegamento a una
  cartella) verso `-z-\locale`, così decisioni e piani restano uno solo. Alternativa: un secondo
  clone, che va tenuto allineato.
- Una modifica a `core/` che serve a un prompt di [z]t. Proposta: si fa su `dev`, nella cartella
  principale, con [z]f compilato, e poi si unisce in `dev-zt`.
- Dove si chiudono i prompt di [z]t (file e riga di `docs/prompt/README.md`). Proposta: su
  `dev-zt`; i conflitti sulla tabella si risolvono a ogni `git merge dev`, finché la coda non si
  divide (D-020).

## Fatto quando
- `git worktree list` mostra le due cartelle; `git ls-remote origin dev-zt` trova il ramo.
- Nella seconda cartella [z]f compila senza avvisi e `git config core.hooksPath` dà `.githooks`.
- CLAUDE.md e le intestazioni del 071 e del 073–077 dicono ramo e cartella; le risposte di Zyruel
  sono in D-022 (`locale/decisioni.md`).
