# 212 · La skill /prova sotto le 500 righe, il dettaglio in file accanto
Stato: pronto · Dopo: 210, 211 · In parallelo con: — · Esecuzione: — · Ramo: dev, nella cartella principale

## Obiettivo
`.claude/skills/prova/SKILL.md` sta sotto le 500 righe e i 40 KB, e il dettaglio è in file accanto che si leggono
solo quando servono, senza perdere una regola.

## Perché
Revisione della 1.0.0-beta.17 (scelta di Zyruel, 28/12/2026). La skill è di circa 1.000 righe e 88 KB (63 KB nella
1.0.0-beta.14). Dopo una compattazione Claude Code ne riallega solo i primi 5.000 token
(https://code.claude.com/docs/en/skills, che consiglia meno di 500 righe): è successo dopo 14 usi su 16 nel ciclo, e le
regole in fondo sparivano a metà sessione. Parte dopo 210 e 211 perché quelle sessioni possono cambiare `/prova`.

## Da leggere
- `.claude/skills/prova/SKILL.md`, intera. Le parti più grosse: §3, gli script di `prove\` (circa 37 KB), §4.3, lo
  strumento dello schermo (14 KB), §1, compilare (8 KB), §7, misurare (5 KB), §6, il registro (4,5 KB).
- La pagina delle skill qui sopra, "Add supporting files" e "Skill content lifecycle".

## Da fare
1. I primi 5.000 token di `SKILL.md` tengono ciò che serve sempre: compilare senza avvisi, la finestra di prova separata,
   il rispetto per Zyruel (schermo, tastiera, chiusura per PID), `ZF_DIETRO`, `--caso` e le suite intere una volta per
   prompt, `finestra-prova.py` con i suoi limiti.
2. Il resto va in file accanto, uno per argomento (per esempio script, schermo, registro, misure): ognuno con un link in
   `SKILL.md` e una riga che dice quando leggerlo.
3. Testo spostato, non riscritto. Si toglie solo ciò che è ripetuto o non più vero, e il resoconto lo elenca.
4. I numeri delle sezioni sono citati fuori dalla skill: `CLAUDE.md`, `prove-schermo`, `rilascio`, `.claude/hooks/regole.sh`
   (commenti), `prove/finestra-prova.py`, `riferimento.py`, `stabilita.py`, `avvio-confronto.sh`. Si tengono gli stessi numeri
   in `SKILL.md` (una sezione spostata resta come titolo con il link), così nessun riferimento si rompe.
5. Chi aggiunge una riga a `/prova` trova in testa a `SKILL.md` dove va: la voce di uno script nel suo file, non in `SKILL.md`.

## Fuori dal compito
Gli script di `prove\`, le altre skill (salvo un riferimento rotto), `/controllo` e `/rilascio`, anche se sono lunghe.

## Fatto quando
- `wc` dà meno di 500 righe e di 40 KB per `SKILL.md`.
- Ogni riga di prima è in uno dei file o nell'elenco di quelle tolte (controllato con uno script, non a occhio).
- Ogni link apre un file che c'è, e ogni «`/prova` §N» o «sezione N» fuori dalla skill porta a un titolo che esiste.
