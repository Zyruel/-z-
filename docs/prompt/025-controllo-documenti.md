# 025 · /controllo: DESIGN e ARCHITETTURA non tornano a gonfiarsi
Stato: pronto · Dopo: 024 · In parallelo con: nessuno

## Obiettivo
`/controllo` segnala nei due documenti cambiati la storia e la provenienza che 020–024 hanno tolto.

## Perché
La regola "Niente storia" era già nell'indice e ARCHITETTURA è raddoppiata lo stesso in tre
rilasci: scritta e basta non è bastata. Decisione del 3/12/2026 (`locale/decisioni.md`).

## Da leggere
`.claude/skills/controllo/SKILL.md`, sezione "Documenti"; `docs/README.md`, righe di DESIGN e
ARCHITETTURA.

## Da fare
1. Nella sezione "Documenti" della skill, sulle righe aggiunte dal diff (con `cambiati`) o su tutto
   il file (con `tutto`):
   - DESIGN: date, "scelta di", "proposto da", "prompt NNN" (vanno in `locale/scelte-design.md`);
   - ARCHITETTURA: date fuori da una misura, "prompt NNN", "*Provato*", "prima…" che racconta il
     codice vecchio, misure con il confronto con la build di prima;
   - voci di elenco oltre una soglia di parole (proporre la soglia a Zyruel, misurata sui file
     dopo 024).
2. Una prova: il controllo su un diff finto con una data e un "prompt 012" li trova.

## Da chiedere a Zyruel
La soglia di parole per voce, con la distribuzione misurata.

## Fatto quando
La skill li controlla; la prova del passo 2 nel resoconto.
