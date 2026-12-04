# 034 · Processo unico, fase 3: cartelle da fuori, aggiornamento e riavvio in un processo
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Una cartella aperta da fuori (doppio clic, altri programmi, `finestre_separate`) arriva al
processo che c'è, e l'aggiornamento riavvia un processo solo con tutte le sue finestre.

## Perché
Terza fase del processo unico (DESIGN §10, "Nuova finestra": sempre nello stesso processo, anche
per le cartelle aperte da fuori).

## Da leggere
- `docs/DESIGN.md` §10; `docs/ARCHITETTURA.md`, "Avvio, finestra e rendering" e
  "Aggiornamento automatico".
- `src/main.cpp` (`forwardToRunning`, il mutex `-istanza`, `onCopyData`, `kForwardNew`),
  `src/update.cpp` (`updRestartAll`, `restartLaunch`, `riavvio-<pid>.txt`), `src/options.cpp`
  (`separateWindowsToggle`, `g_msgSeparate`), `src/filedlg.cpp` (la finestra di [z]f più in alto).

## Da fare
1. `forwardToRunning`: con `finestre_separate` la cartella apre una finestra nuova nel processo
   che c'è (un thread, come Ctrl+N), non un processo. La nota dell'opzione nel pannello
   (`options.cpp`, "Una finestra occupa da 40 a 70 MB") va aggiornata con la misura del 038: una
   finestra in più circa 20–30 MB di privata e 29 sulla GPU (ARCHITETTURA, "Misurato").
2. I cicli `FindWindowExW(…, ZF_ID, …)` (l'elenco del processo c'è già dal 038: `winsEach`) (`main.cpp`, `options.cpp`, `update.cpp`, `filedlg.cpp`):
   per le finestre dello stesso processo basta l'elenco del processo; restano per le finestre di
   un altro exe (prova) dove serve.
3. Aggiornamento: un processo, un file di riavvio con tutte le finestre e le loro schede; il
   processo nuovo le riapre tutte.
4. Prove: doppio clic su una cartella con [z]f aperto (con e senza `finestre_separate`), un
   aggiornamento finto con due finestre (come dice `/prova`).

## Fuori dal compito
Crash (035), device comune (036). Non scrivere nel registro (CLAUDE.md).

## Fatto quando
- Zero avvisi con MSVC e zig; nessun processo in più aprendo cartelle da fuori.
- Il riavvio dell'aggiornamento riapre tutte le finestre con le schede.
