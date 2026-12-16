# 112 · La memoria di [z]f sale a oltre 200 MB e torna a 25, a cicli
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Si sa che cosa porta [z]f, aperto e fermo, da circa 25 a oltre 200 MB e indietro a cicli, con le
misure; se è un difetto, è corretto o scritto in un prompt; lo stesso per la CPU a riposo.

## Perché
Zyruel (12/12/2026): "aprendo [z]f dopo un tot aumenta fino a oltre 200MB […] per poi tornare a
circa 25", e lo rifà ciclicamente. Due foto di [z]t sullo stesso processo (la versione rilasciata,
sul Desktop): Memoria 182.424 K e 219.916 K, CPU 04 in tutte e due, gli altri processi a 00.
Fatti letti nel codice (12/12): la colonna Memoria di [z]t è il **working set privato**
(`app/z-t/procs.cpp`, `WorkingSetPrivateSize`; `colonne.cpp` lo dice), mentre il pannello F12
(`core/stats.cpp`) e `prove\memoria.ps1` danno la privata (commit) e il working set. Misure in
`ARCHITETTURA.md` ("Avvio, finestra e rendering", memoria): una finestra all'avvio 83–85 MB di
privata. Deduzioni da verificare:
- 25 MB è sotto quella privata: a 25 Windows ha tolto pagine al working set, la memoria non è
  stata liberata;
- 200 MB è molto sopra: lì c'è memoria toccata davvero (nostra, del driver della GPU, o rimessa nel
  working set). Candidati periodici o grandi: dimensione delle cartelle (`DS_FRESH` 60 s,
  `dirsize.cpp`), miniature (fino a 96 MB di copie in RAM), anteprima, osservatore (`watch.cpp`),
  aggiornamento (`UPD_TICK`), ripresa della GPU (`hybrid.cpp`: `GPU_REGAIN`, e `GPU_RETRY_SLOW`
  che crea e butta un WARP).

## Da leggere
`docs/z-f/ARCHITETTURA.md` "Misure e diagnostica" e le misure della memoria; `prove\memoria.ps1`;
la skill `/prova`.

## Da fare
1. Una misura nel tempo: `memoria.ps1` con un intervallo e una durata, che scrive ogni secondo
   working set privato, working set, privata, memoria GPU, CPU, thread e handle in un CSV. Sul
   [z]f di Zyruel si legge soltanto (per PID, con il suo permesso); la prova vera su z-f-dev
   (`prove\dev.bat`), nella stessa situazione (cartella, vista, anteprima, colonna Dimensione).
2. Riprodurre il ciclo e legarlo a un lavoro: registro (`z-f-log.txt`), F12, e una cosa alla volta
   spenta (griglia, anteprima, colonna Dimensione, `--gpu=warp`, finestra ridotta a icona).
3. La CPU a riposo (il 04 delle foto, da verificare che sia per cento): quale thread lavora e perché.
4. Causa trovata: `/zw:fix` se è piccola, altrimenti un prompt nella coda.

## Fuori dal compito
Il check-up generale delle prestazioni (113). Ridurre la memoria del driver della GPU.

## Da chiedere a Zyruel
- Che cosa ha aperto il suo [z]f quando sale (cartella, vista, anteprima, quante finestre) e se
  la memoria sale anche con [z]f ridotto a icona.

## Fatto quando
- Il CSV di almeno un ciclo, con il lavoro che lo causa (o "non riprodotto", con le situazioni provate).
- La spiegazione e le misure scritte in `ARCHITETTURA.md`; il difetto corretto e misurato di nuovo,
  o in un prompt; lo stesso per la CPU a riposo.
