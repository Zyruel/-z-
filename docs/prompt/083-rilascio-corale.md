# 083 · /rilascio corale: le app con il motore cambiato escono insieme
Stato: pronto · Dopo: — (082 chiuso) · In parallelo con: — · Esecuzione: —

## Obiettivo
`/rilascio` fa uscire, insieme all'app chiesta, le altre il cui ultimo tag non ha il motore di
`dev`; revisione e controllo partono dall'ultimo tag di ogni app; il rilascio di [z]t comincia
unendo `dev-zt` in `dev`. Il prossimo rilascio di [z]f, da solo, funziona come oggi.

## Perché
D-021 e D-022 in `locale/decisioni.md`. Va fatto prima del primo `/rilascio z-t`. Oggi la
revisione (`git log origin/main..dev -- core/ app/z-f/`) e `/controllo cambiati`
(`git diff origin/main`) partono da `origin/main`, cioè dall'ultimo rilascio di qualunque app.
Dopo un rilascio di [z]t, quello successivo di [z]f non vedrebbe le modifiche al motore già su
`main`, anche se finiscono nel suo exe.

## Da leggere
- `.claude/skills/rilascio/SKILL.md` (tutto) e `.claude/skills/controllo/SKILL.md`, "cambiati".
- CLAUDE.md, "Repository", come l'ha lasciato l'082.

## Da fare
1. Le app da far uscire: per ognuna con almeno un tag, `git diff --quiet <ultimo tag> dev --
   core/ build.bat` (Deduzione: un exe si fa da `core/`, `app/<app>/` e `build.bat`). Si mostrano a
   Zyruel prima del passo 1 di oggi. Un'app senza tag non esce per il motore.
2. Più app in un rilascio: una pull request `dev` → `main` sola, poi per ogni app versione, build,
   firma, tag e Release. Le tabelle "Le app" e i passi scritti per [z]f restano validi per una sola
   app.
3. La revisione della correttezza e `/controllo` sull'intervallo dall'ultimo tag dell'app
   (`<tag>..dev -- core/ app/<app>/`). In `controllo` "cambiati" accetta un ref, come già
   `documenti.py`.
4. Il rilascio di [z]t: prima `dev-zt` in `dev`, con un merge commit (`git merge --no-ff dev-zt`
   nella cartella di `dev`, con conferma), [z]f compilato senza avvisi su `dev`, poi i passi di
   sempre.
5. `NOVITA.md` di un'app che esce solo per il motore: una voce da `git log <tag>..dev -- core/`,
   nella parte giusta (Ottimizzazioni o Correzioni).

## Fuori dal compito
La riga di [z]t nella tabella "Le app" (si aggiunge al suo primo rilascio, lo dice la skill).
Il paragrafo del ponte di [z]f resta com'è.

## Da chiedere a Zyruel
- Il passo 4 con un merge locale (proposta) o con una pull request `dev-zt` → `dev`, che però
  aggiunge un passo su GitHub e una conferma.

## Fatto quando
- Sul repository di oggi, con [z]f soltanto, i comandi nuovi danno gli stessi commit di quelli di
  prima (`v1.0.0-beta.13..dev` contro `origin/main..dev`), mostrati nel resoconto.
- La skill dice cosa fare con una, due o più app, e con [z]t ancora su `dev-zt`.
