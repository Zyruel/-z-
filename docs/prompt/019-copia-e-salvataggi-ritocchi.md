# 019 · Copia "nome (2)", voce attesa e salvataggi: ritocchi dalla revisione della 1.0.0-beta.11
Stato: pronto · Dopo: 018 · In parallelo con: nessuno

## Obiettivo
Il cursore dopo una copia non porta mai via una selezione cambiata, la voce attesa non si perde
riaprendo la stessa cartella, e i salvataggi non lasciano file né attese in più.

## Perché
Revisione e `/controllo cambiati` del 2/12/2026, prima della 1.0.0-beta.11: Zyruel ha scelto di
correggerli nella beta.12. Dopo 018 per ARCHITETTURA e NOVITA.

## Da leggere
DESIGN §7 "Avvisi", §10; ARCHITETTURA, copia nella stessa cartella e "I file"; `src/fileops.cpp`
(`selMark`, `onFileJob`, `copyFreeName`), `src/app.cpp` (`onListing`, `selectAfterForget`),
`src/settings.cpp` (`saveThread`, `saveFlush`), `src/update.cpp` (`updOpenPage`), `src/preview.cpp`
(`pvClosedRow`).

## Da fare
1. `selMark` conta quante voci sono selezionate, non quali: selezione cambiata e riportata allo
   stesso numero con lo stesso cursore passa per "niente cambiato". Un'impronta della selezione.
2. `onListing` chiama `selectAfterForget` a ogni navigazione, anche sulla stessa cartella (clic sul
   suo preferito): la nuova cartella da rinominare o l'avviso della copia nascosta si perdono.
   Dimenticare solo se la cartella cambia.
3. `saveFlush` sul thread UI all'uscita può aspettare fino a `(SAVE_TRIES-1) × SAVE_RETRY` = 80 ms
   per file: un tentativo solo lì, o il numero nuovo in DESIGN §10.
4. Temporanei `<file>.<pid>.tmp` lasciati da un processo morto a metà scrittura: toglierli
   all'avvio dal thread veloce, o scriverlo come accettato.
5. Commento di `copyFreeName` sopra `DirNames`; `updOpenPage` ormai solo un altro nome di
   `shellOpenStart` (togliere o tenere come nome del comando); `pvClosedRow` col taglio "…" senza
   misura in F12 né riga "Misurato".

## Da chiedere a Zyruel
- Una copia visibile ma fuori dallo schermo, col cursore che non ci va (selezione cambiata), non dà
  avviso: DESIGN lo prevede solo per filtro e gruppo chiuso. Avviso anche lì, o scritto che non serve?

## Fatto quando
Zero avvisi con MSVC; prove a schermo di 1 e 2 fatte o in `prove\da-verificare.md`; `/controllo`
sui file toccati.
