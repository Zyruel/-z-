# 181 · [z]f: il confronto «Per contenuto» è più veloce, soprattutto in rete
Stato: in corso · Dopo: 180 (stessi documenti: NOVITA, ARCHITETTURA, DESIGN), 201 (`compare.cpp`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Il confronto «Per contenuto» legge con I/O normale e più file insieme (16 in locale, 32 in rete), e in una
cartella legge prima i file più sospetti.

## Perché
Zyruel l'ha provato al lavoro su cartelle di rete (una decina, con 3-4 sottocartelle e migliaia di file
ciascuna): molto lento. Scelte sue del 22/12/2026, con i motivi, in `locale/scelte-design.md`: I/O normale e
CPU sotto il normale, anche se il confronto può rallentare altri programmi; 16 thread in locale e 32 in rete.

Numeri di partenza (22/12/2026, misurati da un'altra sessione su una copia di `dev-zf`; 4 cartelle uguali, file da
circa 16 KB, almeno 2 giri; «sfondo» è oggi, «sotto» è CPU `BELOW_NORMAL` e I/O normale):

| Caso | 8 sfondo (oggi) | 8 sotto | 16 sotto | 32 sotto |
| --- | --- | --- | --- | --- |
| Locale, 10.000 coppie, file nuovi | 38-43 s | 9,4-9,8 s | 7,0-7,3 s | — |
| Rete finta, 2.000 coppie, file nuovi | 2,7-3,0 s | 2,4-2,5 s | 1,7 s | 1,4 s |
| Rete finta, 2.000 coppie, freddi | 4,7-4,9 s | 2,6-2,7 s | 1,6-1,7 s | 1,3-1,4 s |

Rete finta è `\\localhost\C$`; freddi: cache svuotata riaprendo i file con `FILE_FLAG_NO_BUFFERING`. Che il tempo in
più dei file nuovi sia dell'antivirus è una deduzione.

## Da leggere
- `app/z-f/comparefs.cpp`: `CmpGroup`, `cmpGroupProc`, `cmpParallel`, `cmpTree`; `app/z-f/compare.cpp`: `CmpDeepReq`, `cmpDeepRun`, `cmpDeepStart`; le costanti `CMP_READ_*` in `app/z-f/theme.h`.
- `docs/z-f/DESIGN.md` §10, «Più file si leggono insieme»; `docs/z-f/ARCHITETTURA.md`, da «Il contenuto e le
  cartelle» a «Misurato, il contenuto».

## Da fare
1. **Prima la misura, sul codice di oggi.** In `prove/confronto-contenuto-misura.cpp` due modi nuovi, in due processi
   separati (così l'antivirus vede file nuovi): uno crea N coppie di una dimensione data in 4 cartelle, l'altro le legge
   con un numero di thread dato, anche a freddo. La priorità dei lettori si sceglie solo con `ZF_MISURA`, come
   `g_cmpThreads`. Compilare: `cmd //c '.\build.bat prova prove\confronto-contenuto-misura.cpp'`; come si lancia è in
   cima al file. Rifare i tre casi della tabella, 3 giri, con «8 sfondo».
2. **Priorità:** `THREAD_PRIORITY_BELOW_NORMAL` al posto di `THREAD_MODE_BACKGROUND_BEGIN` in `cmpGroupProc` e in
   `cmpDeepRun` (la visita). `dirsize.cpp` resta di sfondo: i totali non li ha chiesti l'utente.
3. **Thread:** `CMP_READ_THREADS` 16, una costante per rete e ottiche 32, `CMP_READ_THREADS_MAX` almeno 32 (non oltre 64:
   `WaitForMultipleObjects`). `slowPath` vale solo sul thread UI: `cmpDeepStart` lo chiede per i due lati (basta che uno sia
   lento) e lo passa in `CmpDeepReq`; `cmpDeepRun` costruisce `CmpGroup` con quel numero. `CmpGroup` è usato anche da
   `prove/confronto-esiti-prova.cpp` (con `g_cmpThreads = 4`).
4. **Ordine in `cmpTree`:** il tetto `CMP_DIR_MAX_READ` continua a scegliere i file più piccoli; poi, tra quelli scelti,
   prima le coppie con data diversa (oltre `CMP_MTIME_TOL`), dal più piccolo, e dopo le altre. Un caso di misura: tutte le
   date uguali tranne una coppia, diversa e la più grande; byte letti e tempo prima e dopo. Se non migliora, si toglie e
   si scrive in `docs/z-f/idee.md` con i numeri.
5. **Rimisurare** i casi del punto 1 e i file in cache (oggi 179 ms con 8 thread e 251 con 16, ogni 10.000 file da 4 KB).
   Provare anche i file sciolti in una cartella (`CMP_DEEP_GROUP_N` 128, a gruppi: con 32 thread non è misurato).
6. **Fermarsi resta immediato:** cambiare cartella o chiudere la finestra con 32 letture in rete in corso.
7. Commenti in `comparefs.cpp`, `compare.cpp`, `theme.h` che dicono «di sfondo» o «8»; DESIGN §10 (regola e motivo),
   ARCHITETTURA (misure), `NOVITA.md` (versione in corso, Ottimizzazioni), la voce «Il confronto per contenuto» di
   `prove/solo-zyruel.md` (rete vera e disco rotativo, coi numeri nuovi).

## Fuori dal compito
Glifo, avanzamento e tooltip (prompt 182). Hash e letture a campione (scartati, DESIGN §10). I tetti della visita.
`runSync` in `fileops.cpp`, che legge un file alla volta con `cmpFilesEqual`. Il motore (`core/`).

## Fatto quando
- Prima e dopo misurati nella stessa sessione, sullo stesso PC, 3 giri: file nuovi in locale almeno 4 volte più
  veloci; in rete finta almeno 1,5 volte sui file nuovi e 2,5 sui freddi. Se un numero non ci arriva, si scrive
  quello ottenuto e perché, senza toccare le scelte di Zyruel.
- In cache, in locale, non oltre 300 ms ogni 10.000 file da 4 KB.
- «TUTTO OK» da `confronto-contenuto-misura`; `confronto-esiti-prova.cpp` e `confronto-stato-prova.cpp` passano;
  `prove\confronto-messaggi-prova.py locale` e `lotto-gesto` passano; zero avvisi MSVC e zig.
- Scritto come non verificato: rete vera, PC del lavoro, disco rotativo, quanto rallentano gli altri programmi.
