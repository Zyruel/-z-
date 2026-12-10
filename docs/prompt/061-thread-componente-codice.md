# 061 · Il lavoro sui thread come componente: il codice e i primi moduli
Stato: pronto · Dopo: — (il 060 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
`src/work.h` esiste, senza dipendenze da `A`, il drain alla chiusura di una finestra è la sua
tabella e i 18 punti del 061 nel piano `locale/piani/thread.md` lo usano; [z]f si comporta e si
misura come prima.

## Perché
Prompt 060: il piano con l'inventario (47 thread), gli schemi e il componente.

## Da leggere
- `locale/piani/thread.md` (tutto: le righe dell'inventario dicono cosa fa oggi ogni punto).
- `docs/ARCHITETTURA.md`, "Regole comuni del codice" e le aree dei moduli toccati.

## Da fare
1. Misure di prima (sezione "Come si misura" del piano, punti 1, 2, 5, 6) con la build di adesso.
2. `src/work.h` con `workStart`, `workPost`, `ZF_WORK`/`ZF_WORK_FREE`, `workDrain`, `workGen`,
   `workPostOnce`, `workGone`; incluso in `src/z-f.cpp` subito dopo `base.h`.
3. `ZF_WORK` per i 28 tipi, accanto alle loro strutture (anche nei file del 062: solo la riga);
   `workDrain` al posto di `winDrainPosted` (`input.cpp`, `launcher.cpp`), con le liberazioni
   speciali di `WM_APP_PROFILES`, `WM_APP_PROFGATHER`, `WM_APP_WARP`, `WM_APP_DIRMOVED`.
4. `genNew()` (`app.h`) restituisce `workGen()`: stessa firma, i suoi punti restano per il 062.
5. Con `workStart`/`workPost`: `crumbs.cpp`, `tooltip.cpp`, `text.cpp` (2), `goto.cpp` (3),
   `profiles.cpp` (lettura), `options.cpp`, `menu.cpp`, `shell.cpp` (apri, terminale),
   `integration.cpp` (2), `update.cpp` (2), `fileops.cpp` (`fileJobThread`, `fsThread`).
   Quando il thread non parte, ogni punto fa quello che fa oggi (la richiesta torna a chi chiama).
6. `docs/ARCHITETTURA.md`: il componente in "Regole comuni del codice" (come funziona, perché così)
   e la tabella dei moduli; CLAUDE.md, "Componenti da riusare": una riga, con il sì di Zyruel, e
   `PvReq::superseded` corretto in `pvCancelled` (non esiste più).

## Fuori dal compito
I punti del 062; cambiare cosa fa un lavoro o quando un risultato è superato; la finestra di tempo
tra il drain e la distruzione della finestra (un'idea a parte, se la si vuole chiudere).

## Fatto quando
- Zero avvisi MSVC e zig; `/prova`: le misure del punto 1 rifatte, uguali entro il rumore (i
  numeri nel resoconto), `build\z-f-log.txt` senza voci nuove.
- Le funzioni toccate provate a schermo una volta ciascuna (menu "›", tooltip, Ctrl+V e Copia
  percorso, "Vai a" su cartella e su comando, profili, rinomina e nuova cartella, copia).
- `/controllo cambiati` senza errori.
