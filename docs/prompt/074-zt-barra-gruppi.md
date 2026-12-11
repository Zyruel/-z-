# 074 · [z]t, terza fase: barra laterale con i totali, gruppi, colonne e filtri
Stato: in corso · Dopo: — (073 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t ha la barra laterale (Processi e i totali di CPU, memoria, I/O e rete con le barre d'uso), i
gruppi dei processi (App, Utente, Tipo) con i totali nell'intestazione, le colonne che si scelgono e
il filtro per colonna.

## Perché
"Difficile trovare" è uno dei quattro fastidi di Zyruel (prompt 063); la barra laterale è la
struttura scelta per le parti di [z]t, e le parti dopo (075–077) ci si appoggiano.

## Da leggere
- `docs/z-t/DESIGN.md` §3 (barra laterale), §4 (colonne, gruppi, filtro); `docs/z-t/ARCHITETTURA.md`,
  "Totali", "Servizi" (i servizi ospitati da un processo), "Disco e rete per processo" (connessioni).

## Da fare
1. La barra laterale di `core/` con la voce Processi e i totali; un clic su un totale non fa ancora
   niente finché non c'è Prestazioni (077): dirlo con l'avviso o non renderlo cliccabile.
2. Le colonne di §4 che si scelgono: Descrizione (versione dell'exe, sul thread delle icone),
   Utente, Riga di comando, Percorso, Avviato, Thread, Handle, Priorità, Commit, Connessioni, Servizi.
3. I gruppi e i loro totali; il tipo "App con finestre" dalle finestre di primo livello visibili.
4. Il filtro per colonna con le fasce di CPU e Memoria.

## Fuori dal compito
Le altre voci della barra laterale (076, 077).

## Da chiedere a Zyruel
A schermo: ordine delle voci e dei totali, valori dei gruppi, fasce del filtro.

## Fatto quando
- Il costo dell'aggiornamento al secondo con tutte le colonne resta nei numeri di §8; misure e
  documenti come nel 071.
