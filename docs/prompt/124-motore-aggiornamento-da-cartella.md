# 124 · Motore: gli aggiornamenti da una cartella, con la chiave dell'app
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Un'app si aggiorna con `core/update.cpp` anche se non pubblica sulle Release di GitHub: da una
cartella (locale o di rete), firmata con la sua chiave; per [z]f e [z]t nulla cambia.

## Perché
Issue 19 (D-026). `update.cpp` chiede le Release di `ZF_REPO` (`kUpdApi`) e verifica la firma con
`kUpdKey` (72 byte, blob `ECCPUBLIC`); l'unica altra sorgente è `--aggiorna-da=<url>`. Un'app fuori
dalla suite, che si pubblica copiando exe e firma in una cartella di rete, ha oggi un suo
`update.cpp` di 476 righe che rifà impronta SHA-256, firma ECDSA, scambio con due rinomine e
riavvio. **Delicato:** è la strada con cui [z]f e [z]t ricevono le correzioni; non lanciarlo a
ridosso di un rilascio, e dirlo nel resoconto: il percorso reale da GitHub si prova solo con un
rilascio.

## Da leggere
`core/update.cpp` (`kUpdApi`, `kUpdKey`, `updRun`, `updCheck`, `U.base`, `httpGet`; `ZF_REPO` e
`ZF_TAG` sono usati a compile-time alle righe 30 e 32), `strumenti/firma.cpp`,
`docs/z-f/ARCHITETTURA.md` (l'aggiornamento), `.githooks/pre-push`.

## Da fare
1. `ZF_UPD_KEY` dall'`id.h` se definita, altrimenti la chiave di oggi.
2. `ZF_UPD_SOURCE`, se definita, è una cartella al posto di GitHub, con `releases.json` nel formato
   che `--aggiorna-da` legge già, accanto a exe e `.sig`. Da una cartella `updRun` legge con
   `ReadFile`, non con `httpGet`. Un'app con `ZF_UPD_SOURCE` non deve definire `ZF_REPO` solo per compilare.
3. `--aggiorna-da=` accetta anche una cartella; `UP_MANUAL` da una cartella apre la cartella.
4. `strumenti/` (o il README della parte): come si scrive `releases.json` per una cartella.
5. Prova: il programma minimo con `ZF_UPD_SOURCE` verso una cartella con una versione più alta
   firmata da una chiave di prova: scarica, verifica, scambia; con la firma sbagliata rifiuta.
   La chiave di prova si genera nello scratchpad: `.githooks/pre-push` blocca chiavi, `.sig` ed `.exe`.

## Fuori dal compito
La pubblicazione dell'app nella sua cartella; la scelta della sorgente nelle opzioni (è fissa
nell'exe, come la chiave).

## Da chiedere a Zyruel
Il formato in cartella: `releases.json` come il server di prova (scelta qui: un parser solo) o un
file di testo più piccolo.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi; [z]f si aggiorna dal server di prova
  (`--aggiorna-da=<url>`) come prima.
- Il programma minimo si aggiorna da una cartella e rifiuta una firma diversa; nei moduli del
  processo non c'è `winhttp.dll` (da verificare: `update.cpp` dice che si carica al primo controllo).
