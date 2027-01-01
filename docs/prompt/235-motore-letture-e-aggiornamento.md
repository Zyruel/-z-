# 235 · Motore: un file non letto non è un file vuoto, e l'aggiornamento per chi tiene l'app aperta poco
Stato: in corso · Dopo: — · In parallelo con: 236, 237, 238, 239, 240 · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
Le impostazioni non si perdono se il file non si legge una volta, e il primo aggiornamento di [z]t arriva anche a chi
la apre per pochi secondi.

## Perché
Analisi di [z]t prima della 0.1.0-beta.1 (`locale/piani/analisi-zt.md`, cause D1 e D2: D1–D4 e D13).

## Da leggere
L'analisi, sezione D. `core/update.cpp` (`updRun`, lo scambio dell'exe, `updStartup`), `core/settings.cpp`
(`readDataLines`, `readDataRetry`, `settingsLoaded`, `saveDataAsync`), DESIGN comune su aggiornamento e impostazioni.

## Da fare
1. Prima del codice, la regola e la tabella dei casi in chat: file assente, vuoto, bloccato, oltre 1 MB, rovinato, di
   una versione più nuova; controllo mai fatto, recente, vecchio, con una data futura, fallito senza rete.
2. D4: la lettura riprova e ha un esito; finché il file c'è ma non si è letto, niente lo riscrive.
3. D13: una riga con una chiave sconosciuta resta nel file quando si salva.
4. D1: se l'ultimo controllo riuscito ha più di un giorno, il controllo parte presto (il ritardo in `theme.h`, senza
   costo prima del primo frame). D3: una data nel futuro vale come mai controllato.
5. D2: l'uscita aspetta lo scambio dell'exe anche senza i diritti, con un massimo; dopo un'interruzione tra le due
   rinomine (PC spento) si dice che cosa resta, e se si può rimediare al lancio dopo.
6. Ogni caso provato prima del commit, anche che fallisce senza la correzione; `/controllo` e `/code-review` sul
   diff non committato; compilano [z]f e [z]t.

## Fuori dal compito
Il codice delle app: ciò che serve in [z]f e [z]t (la chiamata nuova) si scrive nel resoconto. Le voci del 226.

## Fatto quando
`build.bat motore` senza avvisi, prove del motore passate, un commit già corretto su `dev-core`, pushato.
