# 053 · Rilascio 1.0.0-beta.13: DESIGN e ARCHITETTURA ripuliti
Stato: pronto · Dopo: 052 · In parallelo con: — · Esecuzione: —

## Obiettivo
DESIGN e ARCHITETTURA dicono solo regole e codice di oggi: niente date, chi ha scelto, prompt, nomi
che non esistono più o voci oltre le 100 parole nelle parti cambiate nel ciclo.

## Perché
`/controllo cambiati` del rilascio 1.0.0-beta.13 (9/12/2026, punti 24, 25, 26). Zyruel ha scelto:
prima di pubblicare. Viene per ultimo perché 049–052 aggiornano gli stessi documenti.

## Da leggere
`docs/README.md` (righe di DESIGN e ARCHITETTURA: cosa ci va); la sezione "documenti" della lista
di `.claude/skills/controllo/SKILL.md`; `.claude/skills/controllo/documenti.py`.

## Da fare
1. ARCHITETTURA: `A.fdJumpUs` → `g_fdJumpUs` (~2868); in "Trascinamento" (~2556-2566) togliere
   "(il vecchio corpo)", riportare "Stessa unità sposta, altra unità copia…" nella voce madre
   "Destinazioni" e dividere la sottovoce.
2. DESIGN §7: togliere date e provenienza ("Deciso, Zyruel, 9/12", "proposto da Claude, da
   confermare", "(9/12, …)", "(Zyruel, 4/12/2026)", ~267-277, 745, 1225); data e motivo in
   `locale/scelte-design.md`. Un "proposto da Claude, da confermare" ancora aperto si chiede a
   Zyruel prima di toglierlo.
3. DESIGN §10 "Elementi previsti" (~1510-1708): resta solo ciò che non è ancora costruito, senza
   data né chi; processo unico e riquadri sono già nella §7 (stati superati come "Richiudere —
   Proposta" contro §7 278-288). Quanto resta lo decide Zyruel: proporre l'elenco prima di tagliare;
   le strade non prese vanno in `idee.md`, mai cancellate.
4. Le voci oltre 100 parole (`documenti.py origin/main`) divise in sottopunti con Edit, poi
   `documenti.py riallinea origin/main`.

## Fatto quando
`documenti.py origin/main` non trova date, prompt o voci lunghe nelle parti cambiate; nessuna
regola persa (confronto prima/dopo con `git diff --word-diff`); commit su `dev`.
