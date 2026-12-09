# 054 · "Vai a" esegue file e comandi: prove a schermo
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
Le prove a schermo della funzione "Vai a esegue file e comandi" sono fatte da Claude con lo schermo, e i
difetti trovati sono in `docs/da-sistemare.md`.

## Perché
Il codice è nel commit "Vai a esegue file e comandi" (compilato senza avvisi con MSVC e zig; l'analisi del
testo provata senza schermo con `prove\vai-a-esegue-prova.cpp`, 28 casi). Il lancio vero e la riga
"Esegui:" a schermo non sono stati provati: nessuno era al PC. Scelte di Zyruel (09/12): percorsi e
comandi, cartella di lavoro = cartella aperta, riga "Esegui:" in cima (`docs/idee.md`, "Vai a esegue file
e comandi: le strade non prese").

## Da leggere
- `prove\da-verificare.md`, sezione "Vai a esegue file e comandi (prompt 054…)": le voci da provare.
- `docs/DESIGN.md`, "Vai a", voci "file e comandi"; `docs/ARCHITETTURA.md`, "Eseguire un file o un comando".

## Da fare
1. `/prove-schermo` con quella sezione (Zyruel al PC: il permesso dello schermo lo dà lui).
2. Scrivere gli esiti nella sezione; i difetti in `docs/da-sistemare.md`, senza correggerli qui.
3. Guardare il registro (`build\z-f-log.txt`): nessuna voce "vai a: verifica del comando lenta" normale.

## Fuori dal compito
Correggere i difetti (un prompt a parte, con `/zw:fix`); eseguire come amministratore, cronologia,
indirizzi (`docs/idee.md`).

## Da chiedere a Zyruel
- Se la riga "Esegui:" davanti alla cartella con lo stesso nome (`git`, `code`) dà fastidio: la
  alternativa è in `docs/idee.md`.

## Fatto quando
Ogni voce della sezione è provata (esito scritto) o spostata in `prove\solo-zyruel.md`.
