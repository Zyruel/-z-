# 184 · [z]t: la prova della casella del filtro dura meno, a parità di casi
Stato: in sospeso (manca la riga di /prova) · Dopo: 183 (stesso modo di aspettare e `finestra-prova.py` uguale nelle due app) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zt, in `.claude/worktrees/z-t`

## Obiettivo
Mentre si corregge si lancia un solo caso in pochi secondi, e la prova intera dura meno senza perdere casi né
diventare instabile.

## Perché
Zyruel, il 23/12/2026: le prove sono sempre più lente. Il lancio cronometrato di questa: 208 s e 37 casi, di cui
206 s di attese fisse (`lontano()` 68 s, l'attesa di 450 ms prima di ogni foto 47 s). In un primo lancio, mentre
girava anche una prova di [z]f, è fallito 1 caso su 37 (non registrato quale); rilanciata da sola, 0.

## Da leggere
`prove/zt-filtro-casella-prova.py`; il diff del 183 su `dev-zf` (`git log dev-zf -- prove/`).

## Da fare
1. `prove/finestra-prova.py` come su `dev-zf` dopo il 183 (`git checkout dev-zf -- prove/finestra-prova.py`):
   resta uguale nelle due app.
2. Nella prova di [z]t le stesse tre cose del 183: `--caso`, `lontano()` che aspetta il tempo che manca, la foto
   appena l'immagine è ferma (non nei casi «non deve cambiare niente»).

## Fuori dal compito
Come nel 183.

## Fatto quando
- Stessi 37 casi; 5 lanci interi di fila senza un caso fallito.
- La durata prima e dopo è nel resoconto, e la riga della prova in `/prova` dice `--caso`.
- Il caso di AltGr fallisce ancora contro un exe senza la correzione (`--exe`).
