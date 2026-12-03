# 033 · Processo unico, fase 2: una finestra è un thread, "Nuova finestra" nello stesso processo
Stato: pronto · Dopo: 032 · In parallelo con: —

## Obiettivo
"Nuova finestra" (Ctrl+N) apre un thread con la sua finestra e il suo device nello stesso
processo, e tutte le finestre del processo lavorano insieme senza pestarsi.

## Perché
Seconda fase del processo unico (DESIGN §10). Dopo 032 lo stato di finestra è già `thread_local`:
qui `main` si divide in avvio del processo e thread della finestra.

## Da leggere
- `docs/DESIGN.md` §10, "Tutte le finestre in un solo processo"; l'esito di 032 in
  `ARCHITETTURA.md`, "Stato della finestra": `winStateNew` (da liberare quando il thread della
  finestra finisce) e l'elenco dei valori rimasti del processo "per ora" (generazioni con il loro
  "ultimo", osservatore, `g_profClosing`…): con più finestre vanno nella richiesta, divisi per
  finestra o protetti. Anche le cache del processo con posti nell'atlante di una finestra
  (`I.cache`, `TH`) e `PF`.
- `src/main.cpp` (tutto: avvio, ciclo dei messaggi, `saveFlush` all'uscita), `menu.cpp`
  (`newWindowThread`, `onNewWindowFail`), `hybrid.cpp`.
- Le code comuni: `icons.cpp` (`I.results`), `thumbs.cpp` (`TH.results`), `dirsize.cpp`,
  `links.cpp`, `settings.cpp` (`saveDataAsync`, le impostazioni dentro `A`).

## Da fare
1. Dividere `main`: l'avvio del processo (impostazioni, cache, thread delle icone, aggiornamento,
   dialoghi Apri e Salva, mutex) una volta; la finestra (creazione, device, ciclo dei messaggi)
   in una funzione che gira sul suo thread. Il processo finisce con l'ultima finestra (`saveFlush`
   una volta).
2. Device: uno per finestra in questa fase (circa 13 MB, misura del 029); l'ibrido WARP→GPU solo
   per la prima finestra, le altre direttamente sul device che la prima ha scelto.
3. Le code comuni consegnano il risultato alla finestra che l'ha chiesto, non ad `A.hwnd`.
4. Le impostazioni cambiate in una finestra arrivano alle altre del processo (oggi ogni processo
   ha la sua copia in `A`): o una copia del processo con un lock, o un messaggio a tutte; scegliere
   con il costo e scriverlo in ARCHITETTURA.
5. `M_NEW_WINDOW` crea il thread invece del processo; misurare memoria e tempo di una finestra
   nuova (prima: un avvio intero, circa 75 MB).
6. Prove con due e tre finestre: navigare, trascinare tra finestre, menu della shell in una
   mentre l'altra scorre, chiudere nell'ordine e in disordine, cambiare un'opzione.

## Fuori dal compito
Cartelle aperte da fuori, aggiornamento e riavvio (034); crash (035); device comune (036).

## Fatto quando
- Zero avvisi con MSVC e zig; la build di prova non segnala accessi ad `A` da thread sbagliati.
- Ctrl+N apre una finestra nello stesso processo; memoria e tempo misurati in ARCHITETTURA.
