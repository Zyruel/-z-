# 207 · Prove di [z]f: le funzioni di appoggio in un modulo, non dentro la suite del filtro

Stato: pronto · Dopo: 206 (le ancore delle copie finte) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Le prove a messaggi prendono le funzioni comuni da un modulo; nessuna carica un'altra suite intera per averle.
Stessi casi, stessi esiti.

## Perché
Analisi del 26/12: `destinazione-vaia-prova.py` e `menu-lista-prova.py` caricano con `runpy` tutta
`filtro-casella-prova.py` (1774 righe) per `Finestra`, `compila_finti` e `FINTI`; le stesse funzioni sono scritte
più volte. Si risparmierebbero circa 150–250 righe (stima). Zyruel ha scelto di mettere in coda tutto.

## Da fare
`git merge dev` all'inizio. Prima, un giro di ogni suite per annotare il numero dei casi.

1. `prove/finti.py`: `Finestra`, `compila_finti`, `FINTI`, `ritaglio` e le coordinate comuni, spostati da
   `filtro-casella-prova.py`; le tre prove li importano.
2. Lì anche, una volta sola: `ok(nome, vero, nota="")` con il riepilogo finale (oggi in tre file), la lettura del
   registro finto (7 punti), salva e rimetti i file di z-f-dev, l'attesa della seconda finestra, le coordinate
   schermo e i parametri dei tasti (`menu-lista` rifà `Finestra.tasto`).
3. In `destinazione-vaia`: il preambolo `su(); rileggi(); apri_zzlk()` (12 volte) e quello del confronto «corta»
   (4 volte) diventano funzioni.

Attenzione: in `filtro-casella` `letti()` ricava i nomi per `--caso` dalle chiamate a `ok`: se `ok` si sposta,
`--caso` deve continuare a trovare gli stessi blocchi. Le 39 coppie `male=…; ok(…)` restano come sono.

Compilare: `cmd //c '.\build.bat z-f dev'`. Prove: `python -I -X utf8 prove/filtro-casella-prova.py --finti` e
`--caso` su due blocchi; `python -I -X utf8 prove/menu-lista-prova.py`; tra `bash prove/dati-dev.sh salva` e
`rimetti`, `python -I -X utf8 prove/destinazione-vaia-prova.py`. Aggiorna le righe delle tre prove in `/prova`.

## Fuori dal compito
La copia di [z]t (`zt-filtro-casella-prova.py` su `dev-zt`: 704 righe, 42 funzioni dallo stesso nome): a modulo
fatto, proponi il prompt per portarlo in `dev-core` e usarlo in [z]t. Aggiungere o togliere casi.

## Da chiedere a Zyruel
Niente.

## Fatto quando
Nessun `run_path` di una suite da un'altra; per ogni suite lo stesso numero di casi di prima, senza falliti nuovi;
`python -I -X utf8 .claude/skills/controllo/documenti.py HEAD` a zero.
