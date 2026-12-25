# 201 · [z]f: «Per contenuto» salvato acceso confronta per contenuto, e il calcolo non riparte a ogni sottocartella

Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
La finestra del confronto aperta con «Per contenuto» salvato acceso confronta davvero i contenuti; del calcolo che
ricomincia a ogni sottocartella si sa, misurato, se è vero, ed è corretto se la correzione non chiede scelte.

## Perché
Due voci di `docs/z-f/da-sistemare.md`, «Da correggere», trovate dal prompt 200. La prima è la più seria: con
l'interruttore acceso due file diversi possono risultare uguali. Partono da `dev-zf` a `ecb74cc` (committato e pushato).

## Da leggere
Le due voci; DESIGN di [z]f §7 («Confrontare»); ARCHITETTURA, la parte del confronto. 181 e 182 toccano
`compare.cpp`: se uno è in corso, fermati e dillo.

## Da fare
Ogni punto con `/zw:fix`, prima il caso che fallisce. `git merge dev` all'inizio. I numeri di riga sono di `ecb74cc`.

1. **«Per contenuto» salvato:** `app/z-f/sidebar.cpp` `onSideLoaded` (riga 482): con `L->fast`, `settingsLoaded`
   (riga 485) cambia `A.cmpByContent` (chiave `confronto_contenuto`, `settings.cpp` 153 e 184) e niente rifà il
   confronto. La finestra nasce in `main.cpp` 514 (`cmpWinSetup`). Se l'opzione cambia, `cmpOptionChanged()`
   (`compare.cpp` 1307, dichiarata in `app.h` 772). La causa è dedotta dal codice: la conferma il caso che fallisce.
   - Guarda le altre opzioni che `options.cpp` rifà quando arrivano da un'altra finestra (righe 260–287): se una ha
     lo stesso difetto all'avvio, stessa correzione nel punto comune.
   - Casi: `confronto_contenuto=1` salvato, finestra del confronto senza toccare l'interruttore: stessi byte e data
     diversa = uguali; stessa dimensione e data e byte diversi = diversi.
2. **Calcolo che riparte:** visto con 50 sottocartelle appena create per lato e `ZF_CONTENUTO_LENTO`
   (`compare.cpp` 1070). Causa dedotta: aprire una sottocartella ne aggiorna l'orario, l'osservatore rilegge e
   `cmpStart` (riga 270) fa ripartire `cmpDeepRun` (riga 1013; le richieste si preparano alle righe 1100–1164).
   - **Prima misura, senza rallentamento:** quante volte riparte e quanto dura, su cartelle appena create e su un
     albero già lì da tempo. Scrivi i numeri in ARCHITETTURA.
   - Si corregge senza mostrare esiti vecchi e senza perdere cambi veri. Se ogni strada chiede di rinunciare a una
     delle due, niente codice: voce «Da decidere» con le opzioni e la misura.
3. ARCHITETTURA, NOVITA, DESIGN se cambia ciò che si vede; aggiorna le due voci di `da-sistemare.md`.
4. Compila senza avvisi: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'`. Prove, in
   background e una alla volta: `python -I -X utf8 prove/destinazione-vaia-prova.py` (ultimo giro 71 casi, 0 falliti;
   col PC in uso si ferma a volte, vedi `da-sistemare.md`), e le prove del confronto a soli messaggi che toccano ciò
   che cambi (`prove/confronto-*.py`: leggi prima l'intestazione; niente casi che usano il Cestino vero, la rete o
   tasti veri). `/controllo` sul codice toccato: ogni rilievo corretto o scritto in `da-sistemare.md`.

## Fuori dal prompt
La velocità di «Per contenuto» (181) e l'avanzamento (182); `core/`; Cestino, appunti e dati veri; `.claude/`.

## Da chiedere
Niente: una scelta nuova va in «Da decidere» con le opzioni.

## Fatto quando
- I due casi del punto 1 fallivano prima e passano dopo.
- Del punto 2 ci sono i numeri misurati, e la correzione con il suo caso oppure la voce «Da decidere».
- Prove senza falliti (un fallito per l'instabilità nota va detto), zero avvisi,
  `python -I -X utf8 .claude/skills/controllo/documenti.py HEAD` a zero.
