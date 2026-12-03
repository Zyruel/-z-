# 038 · Processo unico, fase 2b: una finestra è un thread, "Nuova finestra" nello stesso processo
Stato: pronto · Dopo: 033 · In parallelo con: —

## Obiettivo
"Nuova finestra" (Ctrl+N) apre un thread con la sua finestra e il suo device nello stesso
processo, e tutte le finestre del processo lavorano insieme senza pestarsi.

## Perché
Seconda parte della fase 2 del processo unico (DESIGN §10): il 033 ha diviso per finestra i valori
e le code; qui `main` si divide in avvio del processo e thread della finestra.

## Da leggere
- `docs/DESIGN.md` §10; `ARCHITETTURA.md`, "Stato della finestra" (com'è uscito dal 033).
- `src/main.cpp` (tutto), `menu.cpp` (`newWindowThread`, `onNewWindowFail`), `hybrid.cpp`,
  `settings.cpp` (`saveDataAsync`, `settingsApply`, le impostazioni dentro `A`).

## Da fare
1. Dividere `main`: l'avvio del processo (impostazioni, cache, thread delle icone, aggiornamento,
   dialoghi Apri e Salva, mutex) una volta; la finestra (creazione, device, ciclo dei messaggi)
   in una funzione che gira sul suo thread, con lo stato liberato alla fine (`winStateNew`) e le
   sue richieste e i suoi risultati tolti dalle code del processo (icone, miniature; `DS.owner`,
   `DS.askLive`, `LK.live` rilasciati), e i `WM_APP_*` con un puntatore rimasti in coda liberati
   (soprattutto `WM_APP_GPU`, che porta un device; `ProfRead`). `fdActivated` anche su
   `WM_ACTIVATE`. Il processo finisce con l'ultima finestra (`saveFlush` una volta).
   Profili: l'elenco scritto e l'avviso di un tentativo fallito vanno solo all'ultima finestra del
   lotto (`profilesDone`, `profilesRequeue`), e la rilettura della tendina si salta anche per
   modifiche di un'altra finestra (`profilesReadThread`): con più finestre vanno a tutte quelle
   del lotto (controllo del 033).
2. Device: uno per finestra (circa 13 MB, misura del 029); l'ibrido WARP→GPU solo per la prima
   finestra, le altre direttamente sul device che la prima ha scelto.
3. Le impostazioni cambiate in una finestra arrivano alle altre del processo: o una copia del
   processo con un lock, o un messaggio a tutte; scegliere con il costo e scriverlo in ARCHITETTURA.
4. `M_NEW_WINDOW` crea il thread invece del processo; misurare memoria e tempo di una finestra
   nuova (prima: un avvio intero, circa 75 MB).
5. Prove con due e tre finestre: navigare, trascinare tra finestre, menu della shell in una
   mentre l'altra scorre, chiudere nell'ordine e in disordine, cambiare un'opzione.

## Fuori dal compito
Cartelle aperte da fuori, aggiornamento e riavvio (034); crash (035); device comune (036).

## Fatto quando
- Zero avvisi con MSVC e zig; la build di prova non segnala accessi ad `A` da thread sbagliati.
- Ctrl+N apre una finestra nello stesso processo; memoria e tempo misurati in ARCHITETTURA.
