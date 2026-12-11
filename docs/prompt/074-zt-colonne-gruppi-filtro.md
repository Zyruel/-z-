# 074 · [z]t, terza fase: colonne, gruppi e filtro per colonna
Stato: in corso · Dopo: — (073 chiuso) · In parallelo con: 093 e 094 (file diversi: `app/z-t/`, `core/`, `app/z-f/`) · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t ha i gruppi dei processi (App, Utente, Tipo) con i totali nell'intestazione, le colonne che si
scelgono e il filtro per colonna con le fasce di CPU e Memoria.

## Perché
"Difficile trovare" è uno dei quattro fastidi di Zyruel (prompt 063). La barra laterale che questo
prompt aveva è divisa in 093 (il motore), 094 ([z]f) e 095 ([z]t): `core/` non ne aveva una, quella
di [z]f è `app/z-f/sidebar.cpp`.

## Da leggere
- `docs/z-t/DESIGN.md` §4 (colonne, gruppi, filtro); `docs/z-t/ARCHITETTURA.md`, "Servizi" (i servizi
  ospitati da un processo), "Disco e rete per processo" (connessioni).

## Da fare
1. Le colonne di §4 che si scelgono: Descrizione (versione dell'exe, sul thread delle icone),
   Utente, Riga di comando, Percorso, Avviato, Thread, Handle, Priorità, Commit, Connessioni, Servizi.
2. I gruppi e i loro totali; il tipo "App con finestre" dalle finestre di primo livello visibili.
3. Il filtro per colonna con le fasce di CPU e Memoria.

## Fuori dal compito
La barra laterale e i totali (093, 094, 095); le altre voci della barra (076, 077).

## Da chiedere a Zyruel
A schermo: valori dei gruppi, fasce del filtro.

## Fatto quando
- Il costo dell'aggiornamento al secondo con tutte le colonne resta nei numeri di §8; misure e
  documenti come nel 071.
