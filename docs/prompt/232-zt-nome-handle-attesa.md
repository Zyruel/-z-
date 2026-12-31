# 232 · [z]t: la domanda del nome di un handle con un'attesa massima
Stato: in corso · ramo dev-zt · Dopo: 231 · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Un handle che non risponde non ferma più il dettaglio né la ricerca di chi tiene aperto un file.

## Perché
Voce di `da-sistemare.md` (controllo del 075, probabile, mai vista): è un meccanismo nuovo, quindi un prompt suo.

## Da leggere
`docs/z-f/da-sistemare.md`, "[z]t: la domanda del nome di un handle può fermare il thread". `app/z-t/aperti.cpp`
(`handlePath` e chi lo chiama), `core/work.h`, ARCHITETTURA di [z]t sui file aperti.

## Da fare
1. Prima il caso che fallisce: `prove/processo-prova.cpp` con una cartella letta da `ReadDirectoryChangesW` sincrono.
   Se il blocco non si riproduce, fermarsi e scriverlo: il meccanismo non serve.
2. La domanda su un thread di servizio con un'attesa massima, che si abbandona se non torna. Un tetto ai thread
   abbandonati e chi chiude la copia dell'handle si decidono prima del codice; il tempo sta in `theme.h`.
3. Misurare la lettura dei file aperti prima e dopo: non deve rallentare nel caso normale.

## Fuori dal compito
Ogni altra voce di [z]t e il motore (`core/`).

## Fatto quando
Zero avvisi, il caso nuovo passa, la misura è in ARCHITETTURA, voce tolta da `da-sistemare.md`.
