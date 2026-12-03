# 024 · ARCHITETTURA più asciutta, 3: da "Barra laterale" alla fine
Stato: pronto · Dopo: 023 · In parallelo con: nessuno

## Obiettivo
`docs/ARCHITETTURA.md` da "Barra laterale" a "Differenze note rispetto a Explorer" asciugata come
il resto: tutto il file senza storia.

## Perché
Ultima parte di 022–023, stessa decisione (`locale/decisioni.md`, 3/12/2026).

## Da leggere
`docs/ARCHITETTURA.md` da "## Barra laterale" alla fine; una sezione già riscritta come esempio.

## Da fare
1. Come i passi 1–5 di 022 (in git: `git show 5afbfef:docs/prompt/022-architettura-asciutta-1.md`).
2. Le sezioni "Compilare" e "Controllo prima del push" contro `/prova`, `/rilascio` e `CLAUDE.md`:
   ciò che è già scritto lì diventa un rimando (una cosa in un posto solo).
3. `bash prove/doc-confronto.sh docs/ARCHITETTURA.md` sull'ultimo commit prima di 022
   (`5afbfef`): il confronto di tutto il file. Le righe di 022 e 023 sono già state guardate: per
   la sola parte di 024, prima anche contro `HEAD`.

## Fuori dal compito
Il codice; `CLAUDE.md` e le skill (i doppioni si segnalano a Zyruel).

## Fatto quando
`grep -nE '[0-9]{1,2}/1[0-2]\b|prompt 0[0-9]{2}|\*Provato' docs/ARCHITETTURA.md` trova solo date
di misure; `doc-confronto.sh` senza contenuti persi; parole prima di 022 e dopo nel resoconto.
