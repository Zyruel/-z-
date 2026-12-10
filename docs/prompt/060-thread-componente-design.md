# 060 · Il lavoro sui thread come componente: inventario e design
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
Un piano in `locale/piani/thread.md` dice com'è fatto il componente che avvia un lavoro su un
thread, lo consegna con `PostMessage` e scarta i risultati superati, quali dei punti di oggi lo
usano e in che ordine; i prompt 061 e 062 hanno i passi e diventano "pronto". Nessun codice.

## Perché
Il principio 3 di CLAUDE.md è una regola riscritta a mano in ogni modulo. Contato il 10/12/2026:
42 punti che avviano un thread in 26 file, circa 70 `PostMessage`, 15 contatori di generazione
diversi (`sizeGen`, `watchGen`, `askGen`, `queueGen`…). Esiste già `genNew()` (usato da
`crumbs.cpp`). Serve a [z]f da solo (meno errori) ed è il primo pezzo del motore della suite.

## Da leggere
- CLAUDE.md, "Correttezza"; `docs/ARCHITETTURA.md`, le parti sui thread di ogni area.
- `src/crumbs.cpp` (righe 150–275: richiesta, risultato, generazione), `src/dirsize.cpp`,
  `src/thumbs.cpp` (`PvReq::superseded`), `src/watch.cpp`, `src/update.cpp` (`UpdJob`).
- `genNew` in `src/app.h` o `src/app.cpp`.

## Da fare
1. Inventario dei 42 punti (`CreateThread`, `_beginthreadex`, `std::thread`, pool): per ognuno
   tipo (un lavoro che finisce, un thread che resta vivo, una coda), chi consegna e come, come si
   scarta il superato, chi libera la memoria se la finestra si chiude prima. Una tabella nel piano.
2. Gli schemi che si ripetono e quelli unici (i thread vivi di `watch.cpp`, l'icona, i dialoghi
   di `filedlg.cpp` probabilmente restano fuori: dirlo con il motivo).
3. Il componente, solo per gli schemi ripetuti: richiesta con finestra e generazione, consegna,
   scarto, liberazione. Requisiti: nessuna allocazione o indirezione in più rispetto a oggi sul
   percorso caldo (thumbs, dirsize), nessuna dipendenza da `A` (deve poter andare in `core/`),
   un nome che non si scontri con quelli esistenti (`U` è già lo stato di `update.cpp`).
4. Come si misura che non peggiora (avvio, miniature in una cartella grande: `/prova`).
5. Dividere la migrazione in 061 (componente e i moduli più semplici) e 062 (gli altri), con i
   file di ognuno; scriverli nei due prompt.

## Fuori dal compito
Codice; cambiare cosa fa un thread (solo come consegna).

## Da chiedere a Zyruel
Niente di suo, salvo un peggioramento misurabile previsto dal design.

## Fatto quando
- `locale/piani/thread.md` ha l'inventario completo (42 righe o il numero rifatto) e il design.
- 061 e 062 elencano file e passi, stato "pronto".
