# 042 · Riquadri, fase 4: osservatore, icone e miniature di tutti i riquadri; memoria
Stato: pronto · Dopo: 041 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Ogni riquadro visibile si aggiorna da solo quando la sua cartella cambia e ha icone e miniature,
e la memoria di un riquadro in più è misurata e scritta.

## Perché
Fase 4 di "Riquadri affiancati" (`docs/DESIGN.md` §10). Oggi solo la scheda attiva è osservata
(`docs/ARCHITETTURA.md`, "Schede") e le code delle miniature conoscono la lista e l'anteprima.

## Da leggere
- `docs/DESIGN.md` §10, "Riquadri affiancati".
- `docs/ARCHITETTURA.md`: "Lettura delle cartelle e lista" (osservatore), "Miniature e vista a
  icone" (code, `thOthersResync`), "Dimensione delle cartelle"; `docs/idee.md`, "Code delle
  miniature con più finestre".
- `src/watch.cpp`, `src/thumbs.cpp`, `src/dirsize.cpp`.

## Da fare
1. Un osservatore per la scheda attiva di ogni riquadro visibile, con la consegna al riquadro.
   Dal 040 le generazioni sono uniche nella finestra (`genNew`) e dentro un `PaneOn` osservatori,
   code delle dimensioni e dei collegamenti non girano (`g_paneOther`): da togliere qui, insieme
   all'osservatore dell'anteprima (`previewWatchPath`, uno per finestra).
2. Icone e miniature per tutti i riquadri visibili, la coda del riquadro attivo prima; misurare
   `thQueuesTakeBack` con 4 riquadri.
3. Dimensioni delle cartelle: la coda segue il riquadro attivo, come la finestra attiva.
4. Misurare la memoria privata e sulla GPU con 1, 2 e 4 riquadri; scriverla in DESIGN §10 e in
   `docs/ARCHITETTURA.md`.

## Fuori dal compito
Trascinamento, profili.

## Fatto quando
- Copiare un file in una cartella mostrata da un riquadro non attivo lo fa comparire lì.
- Misure scritte; zero avvisi; frame sotto 1 ms.
