# 120 · Motore: il frame lento dice i suoi page fault, il registro scrive i conteggi in decimale
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Sotto ogni «frame lento» del registro c'è una riga con i page fault del processo avuti durante quel
frame; la riga non dice più «(CPU)» per un tempo trascorso; i conteggi nuovi sono in decimale; la
prova d'avvio ha dal motore l'aiuto per scrivere il primo frame.

## Perché
Issue 23 e 26 fuse (D-026): toccano la stessa riga di `core/loop.cpp`. `UI.frameMs = nowMs() - t0`
è tempo trascorso, non CPU del thread, ma commento, registro (`frame lento (CPU)`) e F12
(`stats.cpp`, «frame: preparazione (CPU)») dicono CPU. Un page fault è una pagina che Windows deve
rimettere in RAM: tanti in un frame (un primo frame a freddo ne ha circa mille, da verificare)
dicono memoria, pochi un lavoro del disegno. Il conteggio è del processo, anche di altri thread.

## Da leggere
`core/loop.cpp` (`render`), `core/base.h` (`hitchLog`), `core/stats.cpp` (la stessa chiamata per
F12), `core/avvio.cpp` (`probeQuantile`), `app/z-f/main.cpp` (la prova d'avvio scrive «frame» e
«frame 90%», non il 99%, che è di `devFrameStats`), `prove/avvio-confronto.sh` (toglie ` 0x…` dalle
righe «prova avvio»), `prove/finestre-prova.py` (legge `contenuto 0x…`).

## Da fare
1. Accanto a `t0`, `PageFaultCount` con `K32GetProcessMemoryInfo`; sopra `ui::LOG_FRAME` la riga
   «frame lento» e sotto «page fault nel frame» con la differenza nel campo numerico.
2. Corretti commento di `UI.frameMs` e di `LOG_FRAME` e la voce di F12; `grep` in `docs/` e nelle
   skill per «frame lento (CPU)».
3. Una funzione `hitchLog` in decimale per i conteggi nuovi; le righe esistenti restano come sono
   (gli script che le leggono contano sull'esadecimale).
4. Per la prova d'avvio un aiuto del motore che scrive «primo frame» (tempo dall'inizio del `main`);
   prima verificare che «contenuto» di `main.cpp` non lo misuri già. Le app lo chiamano in un
   prompt dopo, uno per ramo.
5. Misura: il costo della chiamata per frame sul frame a regime, prima e dopo, scritto in
   ARCHITETTURA (principio 2).

## Fuori dal compito
La CPU vera del thread (`QueryThreadCycleTime`); l'uso dell'aiuto in `app/z-f/main.cpp` e nel
`main` di [z]t.

## Da chiedere a Zyruel
Il nome della riga: «frame lento» (consigliato: nessuno script in `prove/` la cerca) o un altro. E
se anche le righe esistenti passano in decimale, aggiornando gli script (non consigliato).

## Fatto quando
- `build.bat motore avvio`: MSVC e zig senza avvisi.
- Un frame rallentato apposta (`Sleep` oltre `LOG_FRAME`) lascia le due righe; uno veloce nessuna;
  il costo a regime è misurato. NOVITA, voce in Ottimizzazioni o Correzioni.
