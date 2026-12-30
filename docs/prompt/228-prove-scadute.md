# 228 · `prove/scadute.py`: le prove a mano scadute
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: dev, nella cartella principale

## Obiettivo
Un comando elenca le prove a mano scadute e un altro le toglie; `/rilascio` lo usa al posto della procedura a parole.

## Perché
Revisione della 1.0.0-beta.19: lo script è stato riscritto da zero in quattro rilasci (12, 27, 29 e 30/12/2026).

## Da leggere
- `.claude/skills/rilascio/SKILL.md` §2, «Le prove di Zyruel che scadono» e «Le prove da verificare che scadono»: la regola.
- `prove/solo-zyruel.md`, l'introduzione (le marche) e `prove/da-verificare.md`, l'introduzione.
- `git show 16082b5 -- prove/`: che cosa ha tolto lo script dell'ultimo rilascio.

## Da fare
1. `prove/scadute.py`, solo libreria standard. Senza opzioni elenca e non scrive: per ogni file le voci aperte, quante
   scadute e in quali sezioni. Con `--togli` le toglie. `--tag <tag>` cambia il riferimento; senza, è il penultimo tag
   `z-f-v*` per data (prima di pubblicare la beta.19 era la beta.17).
2. Come si decide: `git blame -C -C -C -l -s` sulla riga del titolo `## ` della sezione, poi
   `git merge-base --is-ancestor <commit> <tag>`. Una voce comincia con `- ` a inizio riga e comprende le righe rientrate sotto.
   Una riga non ancora committata (hash di zeri) non è scaduta.
3. Restano le voci con `importante` nella marca: `(Zyruel, importante)`, `(lavoro, importante)` e `(importante)`. Gli script
   di prima non riconoscevano `(lavoro, importante)`: l'avrebbero tolta. Resta anche `- [x]`.
4. Nella «Passata a 175%» vale la sezione di origine tra parentesi quadre, non il titolo in cui sta la voce.
5. Una sezione rimasta senza voci si toglie intera; una che non ne aveva resta. I fine riga del file (CRLF o LF) non cambiano.
6. `--prova`: i casi dei punti 2–5 su un repository temporaneo, come fa `.githooks/pre-commit --prova`.
7. In `/rilascio` §2 le due voci diventano una, che chiama lo script: elenco, sì di Zyruel, `--togli`. La riga dello
   script va in `.claude/skills/prova/script.md`.

## Quando fermarsi
Un rilievo di `/controllo` o `/code-review` su questi file si corregge qui. Non si toglie nessuna voce vera: `--togli` si
prova solo nel repository temporaneo o in una copia.

## Fuori dal compito
La regola di scadenza (due versioni, il sì di Zyruel) non cambia. Le voci di `prove/` non si toccano.

## Fatto quando
- `python -I -X utf8 prove/scadute.py --prova` passa, e il caso `(lavoro, importante)` fallisce con la marca cercata come prima.
- In una copia temporanea del commit `16082b5^` (`git worktree add`), `--tag z-f-v1.0.0-beta.17` trova 5 voci in
  `da-verificare.md` e 8 in `solo-zyruel.md`, le stesse tolte nel rilascio; una differenza si spiega.
- `/rilascio` §2 nomina lo script una volta sola, e la regola non è scritta in due posti.
