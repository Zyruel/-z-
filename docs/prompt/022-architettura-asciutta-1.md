# 022 · ARCHITETTURA più asciutta, 1: dall'inizio a "Lettura delle cartelle e lista"
Stato: pronto · Dopo: 021 · In parallelo con: nessuno

## Obiettivo
La prima parte di `docs/ARCHITETTURA.md` dice per ogni area solo come funziona, il perché e
l'ultima misura, senza storia.

## Perché
Decisione del 3/12/2026 (`locale/decisioni.md`), che applica la regola già nell'indice ("Niente
storia"): ARCHITETTURA è passata da 13.511 parole (beta.8) a 28.894, con 47 date, 15 prompt e 43
voci di elenco oltre 150 parole. Si legge prima di toccare un'area: più è lunga, più costa ogni
sessione. Dopo 021 perché tutte toccano la tabella della coda.

## Da leggere
`docs/README.md`, riga di ARCHITETTURA; `docs/ARCHITETTURA.md` dall'inizio alla fine di
"Lettura delle cartelle e lista". "Regole comuni del codice" ha ricevuto in 021 le parti di
DESIGN §10, tolta (D-010): le regole del codice stanno in `CLAUDE.md`, lì solo i dettagli.

## Da fare
0. Si parte solo se `docs/ARCHITETTURA.md` non ha modifiche non committate.
1. Via: date, "prompt NNN", "*Provato*", come si è visto un errore ("visto l'1/12: …"), "prima il
   clic non…", e nelle misure il confronto con la build di prima. La storia è in git e `NOVITA.md`.
2. Via il comportamento visibile che DESIGN descrive già: al suo posto il rimando (DESIGN §7, voce).
3. Le voci lunghe (es. "Selezione col rettangolo") in sottovoci: cosa fa, chi la chiama, il
   perché in una frase, *Misurato:* l'ultimo numero con data e cartella di prova.
4. Restano tutti i nomi di funzioni, campi, file e costanti.
5. `bash prove/doc-confronto.sh docs/ARCHITETTURA.md`: ogni riga sparita è storia o va rimessa.

## Fuori dal compito
Le altre sezioni (023, 024); il codice. Una descrizione che non torna col codice va in
`docs/da-sistemare.md`.

## Fatto quando
Nessuna data né "prompt NNN" nella parte riscritta, salvo la data di una misura; `doc-confronto.sh`
senza contenuti persi; parole prima e dopo nel resoconto.
