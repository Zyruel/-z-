# 026 · Voci lunghe in DESIGN e ARCHITETTURA
Stato: pronto · Dopo: rilascio 1.0.0-beta.12 · In parallelo con: —

## Obiettivo
Le voci di elenco e i paragrafi di `docs/DESIGN.md` e `docs/ARCHITETTURA.md` cambiati nel ciclo
della 1.0.0-beta.12 stanno sotto le 100 parole, senza perdere informazioni.

## Perché
`/controllo cambiati` prima del rilascio della 1.0.0-beta.12 ha trovato, con
`.claude/skills/controllo/documenti.py origin/main`, 12 voci di DESIGN e 47 di ARCHITETTURA
oltre la soglia delle 100 parole scelta da Zyruel. Le più lunghe: DESIGN 910 (358 parole), 964
(350), 947 (257), 1032 (188); ARCHITETTURA 1163 (197), 419 (193), 1122 (188), 1106 (188), 1061
(178). Le righe si spostano col tempo: fa fede lo script.

## Da leggere
- `docs/README.md`: cosa dicono i due documenti e cosa no (la storia sta in git e in `NOVITA.md`).
- `.claude/skills/controllo/documenti.py`, l'intestazione.

## Da fare
1. `python .claude/skills/controllo/documenti.py v1.0.0-beta.11`: l'elenco delle voci lunghe.
2. Ogni voce: dividerla in sottopunti, oppure togliere ciò che ripete il codice o un'altra voce.
   Mai cambiare una regola: se una frase sembra sbagliata rispetto al codice, la si segnala.
3. Rilanciare lo script fino a zero voci lunghe nelle righe cambiate.

## Fuori dal compito
Le voci lunghe in parti non cambiate nel ciclo (`documenti.py tutto`): si contano e si dicono a
Zyruel, senza toccarle. Nessun file di `src/`.

## Fatto quando
Lo script rispetto a `v1.0.0-beta.11` non segnala voci oltre le 100 parole, e `git diff` sui due
documenti non toglie nessuna regola né misura.
