# 020 · DESIGN più asciutto, 1: da §1 a §7 fino a "Barra del percorso"
Stato: pronto · Dopo: nessuno · In parallelo con: nessuno

## Obiettivo
La prima metà di `docs/DESIGN.md` dice le stesse regole con molte meno parole, senza date né chi
ha scelto; ciò che serve ancora della provenienza è in `locale/scelte-design.md`.

## Perché
Decisione del 3/12/2026 (in `locale/decisioni.md`): DESIGN è passato da 10.193 parole (beta.8) a
18.414, con 21 date, 8 prompt e note "scelta di Zyruel del…" riga per riga. Tutto ciò che sta in
DESIGN è già deciso, quindi la nota non serve lì.

## Da leggere
`docs/README.md` (righe di DESIGN e ARCHITETTURA); la decisione in `locale/decisioni.md`;
`docs/DESIGN.md` dall'inizio fino alla voce "**Barra del percorso**" di §7 compresa.

## Da fare
0. Si parte solo se `git status` non ha modifiche in `docs/DESIGN.md`: altrimenti si chiede a
   Zyruel il commit del lavoro aperto, per non mescolare i due diff.
1. Ogni voce: prima la regola, poi le eccezioni, una per riga; i nomi del codice e i valori
   restano tutti. Via le ripetizioni di ciò che §1–§6 dicono già e i "come nei browser".
2. Via "scelta di Zyruel del…", "il motivo, proposto da Claude", "prompt NNN", "le strade non
   prese in `idee.md`" e le date. Per ognuna che dice qualcosa in più (motivo, opzioni scartate),
   una voce in `locale/scelte-design.md` (crearlo se non c'è: una riga di intestazione, poi una
   voce per regola con sezione di DESIGN, data, chi ha scelto, motivo).
3. Un motivo che serve a non rompere la regola (perché è fatta così) resta, in una frase, senza
   data né autore.
4. `bash prove/doc-confronto.sh docs/DESIGN.md`: ogni riga "sparita" è storia tolta di proposito
   o va rimessa.

## Fuori dal compito
Il resto di DESIGN (prompt 021). Nessuna regola cambia: se una sembra sbagliata o in conflitto con
il codice, va in `docs/da-sistemare.md`, non si corregge qui.

## Da chiedere a Zyruel
Ogni regola che asciugando cambierebbe di senso, prima di toccarla.

## Fatto quando
Nessuna data, "scelta di" o "prompt NNN" nella parte riscritta (`grep`); `doc-confronto.sh` senza
contenuti persi; parole prima e dopo nel resoconto; commit del repository di `locale/` se Zyruel lo
chiede.
