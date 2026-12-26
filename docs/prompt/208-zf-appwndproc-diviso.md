# 208 · [z]f: `appWndProc` diviso per famiglie di messaggi

Stato: pronto · Dopo: 207 (le ancore delle copie finte), 206 (`input.cpp`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
`appWndProc` (`app/z-f/input.cpp`) è uno smistamento breve che chiama una funzione per famiglia di messaggi. Il
comportamento non cambia.

## Perché
Analisi del 26/12: la funzione è di 1021 righe (973 alla beta.16), più del triplo della seconda del progetto.
Zyruel ha scelto di mettere in coda tutto.

## Da fare
`git merge dev` all'inizio.

1. Una funzione per famiglia: pressioni e rilasci del sinistro, del destro e del centrale, doppi clic, movimento
   e cursore del mouse, rotellina, tastiera, timer, comandi del browser, chiusura; i casi di una riga restano
   nello smistamento. Stesso ordine dei controlli dentro ogni caso.
2. Il punto delicato: oggi un `break` finisce in `DefWindowProc` e un `return` no. Ogni funzione deve dire
   "gestito, con questo risultato" o "non mio", senza cambiare nessuno dei due percorsi.
3. Un caso per volta, compilando tra uno e l'altro. Nessuna correzione mischiata: un difetto visto va in
   `docs/z-f/da-sistemare.md`.

Le prove con `--finti` compilano una copia **sostituendo righe esatte del sorgente** (`FINTI`, `FINTI_DI_QUI`):
se tocchi una di quelle righe, aggiorna l'ancora.

Compilare: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'`. Alla fine, una volta:
`python -I -X utf8 prove/menu-lista-prova.py`, `python -I -X utf8 prove/filtro-casella-prova.py --finti` e, tra
`bash prove/dati-dev.sh salva` e `rimetti`, `python -I -X utf8 prove/destinazione-vaia-prova.py`; poi `/controllo`.
Aggiorna `ARCHITETTURA.md` dove nomina `appWndProc`.

## Fuori dal compito
`drawOptions`, `onListing` e le altre funzioni lunghe; cambiare il comportamento.

## Da chiedere a Zyruel
Niente.

## Fatto quando
`appWndProc` sotto le 200 righe (soglia proposta da Claude); zero avvisi; le tre suite passano (un caso già
elencato in `docs/z-f/da-sistemare.md` che fallisce anche senza la modifica si dice e non si insegue); avvio
misurato non peggiore (`build\z-f-log.txt`).
