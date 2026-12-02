# 021 · DESIGN più asciutto, 2: da "Pannello di anteprima" alla fine
Stato: pronto · Dopo: 020 · In parallelo con: nessuno

## Obiettivo
La seconda metà di `docs/DESIGN.md` (§7 da "Pannello di anteprima", §8–§11) asciugata come la
prima, con la provenienza delle scelte in `locale/scelte-design.md`.

## Perché
Seguito di 020, stessa decisione (`locale/decisioni.md`, 3/12/2026). Dopo 020 perché toccano lo
stesso file e `locale/scelte-design.md`. In 020 la prima metà è scesa solo da 7.799 a 7.521
parole: le note di storia erano 16, il resto sono regole; ci si aspetta un risparmio simile.

## Da leggere
`docs/prompt/020-design-asciutto-1.md` è già chiuso: il modo è lo stesso, si guarda la prima metà
di DESIGN come esempio. Da leggere: `docs/DESIGN.md` dalla voce "**Pannello di anteprima**" di §7
alla fine; `locale/scelte-design.md`.

## Da fare
1. Come i passi 1–4 di 020 (in git: `git show <commit>:docs/prompt/020-design-asciutto-1.md`):
   regola prima, eccezioni una per riga, via date, "scelta di", prompt e "come nei browser", ciò
   che serve ancora in `locale/scelte-design.md`, motivi necessari in una frase.
2. §10 "Codice" e la lista dei componenti in `CLAUDE.md` si ripetono in parte: segnalare a Zyruel
   i doppioni, senza toccare `CLAUDE.md` (lo cambia solo con un suo sì).
3. `bash prove/doc-confronto.sh docs/DESIGN.md` sull'ultimo commit prima di 020.

## Fuori dal compito
Nessuna regola cambia; i conflitti col codice in `docs/da-sistemare.md`.

## Da chiedere a Zyruel
Ogni regola che cambierebbe di senso; i doppioni con `CLAUDE.md` del passo 2.

## Fatto quando
Nessuna data, "scelta di" o "prompt NNN" in tutto DESIGN; `doc-confronto.sh` senza contenuti
persi; parole prima di 020 e dopo nel resoconto.
