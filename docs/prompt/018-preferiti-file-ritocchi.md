# 018 · Preferiti-file: avvisi e anello, dalla revisione della 1.0.0-beta.11
Stato: pronto · Dopo: 017 · In parallelo con: nessuno

## Obiettivo
Gli avvisi e l'anello dei preferiti-file dicono sempre cosa è successo, anche nei casi rari.

## Perché
`/controllo cambiati` del 2/12/2026, prima della 1.0.0-beta.11: Zyruel ha scelto di correggerli
nella beta.12. Dopo 017 perché tutti e due toccano ARCHITETTURA e NOVITA.

## Da leggere
DESIGN §5 (anello), §7 "Avvisi", §9 "Errori"; ARCHITETTURA, preferiti-file; `src/sidebar.cpp`
(`favOpenStart`, `onFavOpen`, `favOpening`, `onSideSlow`), `src/drag.cpp` (`favDropThread`,
`onFavDrop`).

## Da fare
1. Rilascio sui preferiti (`onFavDrop`): con niente da aggiungere l'avviso dice sempre "i file non
   si trovano sul disco", anche per cartelle o per un errore di rete, senza nominare l'elemento; e
   una parte scartata non si dice. Il thread consegna il primo scartato col suo errore, l'avviso lo
   scrive come gli altri errori ("… x: percorso non trovato (e altri 2)").
2. Un preferito-file diventato cartella, con la scheda non più dov'era al clic: si corregge in
   silenzio e non si apre. Un avviso.
3. Timer 21: uno solo per tutte le aperture in attesa, riarmato a ogni clic. Armarlo per la
   scadenza più vicina di `g_favPending`.
4. Il giro intero dell'anello vale solo per l'ultimo file cliccato (`g_favOpenSpin`/`End`): portarli
   in `FavPending`, o scrivere l'eccezione in DESIGN §7.
5. Commento di `favChanged` (`onSideSlow`): dice "file diventati cartelle", il codice salva ogni
   cambio tra file e cartella.
6. Un clic sulla voce durante "Ricollega…" (`favOpenLive`: l'esito non riapre) ha chiamato
   `GetFileAttributes` prima della connessione: se la sua attesa finisce con un errore di rete dopo
   la ricollegatura riuscita, arrivano glifo o avviso e il file non si apre (dubbio, dipende dal
   redirector). In `onFavOpen`, un errore di rete su un percorso appena ricollegato riparte con
   `favOpenStart(path, true)`.

## Fuori dal compito
La logica dell'apertura superata (`FavOpen::stale`), corretta nella 1.0.0-beta.11.

## Fatto quando
Zero avvisi con MSVC; prova a schermo dei punti 1 e 3 (o in `prove\da-verificare.md` se serve una
rete spenta); `/controllo` sui file toccati.
