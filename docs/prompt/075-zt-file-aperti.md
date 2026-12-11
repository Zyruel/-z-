# 075 · [z]t, quarta fase: file aperti e chi tiene aperto un file
Stato: in corso · Dopo: — (074 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Nel dettaglio di un processo la sezione "File aperti"; un percorso scritto nel filtro o un file
trascinato su [z]t mostra i processi che lo tengono aperto, e li si chiude con la conferma sul posto.

## Perché
"Non dice chi blocca un file" è uno dei quattro fastidi di Zyruel (prompt 063), ed è il ponte verso
l'app dei file aperti (`docs/z-f/idee.md`, "Altre app con lo stesso motore").

## Da leggere
- `docs/z-t/DESIGN.md` §6; `docs/z-t/ARCHITETTURA.md`, "File aperti".
- `prove\processi-prova.cpp`, sezione `aperti`.

## Da fare
1. Chi tiene aperto un file: Restart Manager su un thread (37–52 ms a domanda), con la generazione.
   Capire l'errore 6 sulle DLL di sistema e, se serve, cercarle tra i moduli dei processi.
2. Cartelle: il Restart Manager prende solo file; misurare la ricerca negli handle per una cartella
   (percorso che comincia con quello della cartella).
3. File aperti da un processo: handle del sistema, copia di quelli di tipo File, percorso solo per
   i file su disco (una pipe può bloccare la domanda del nome); a richiesta, mai ogni secondo.
4. Come si chiede (filtro con un percorso, trascinamento): proporlo a Zyruel prima di farlo.

## Fuori dal compito
"Chi tiene aperto un file" dentro [z]f (resta in `docs/z-f/idee.md`).

## Fatto quando
- Provato su file tenuti aperti da processi di prova; i tempi scritti in ARCHITETTURA; documenti
  come nel 071.
