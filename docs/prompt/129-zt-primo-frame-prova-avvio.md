# 129 · [z]t: unisce dev-core e scrive «prova avvio: primo frame»
Stato: in corso · Dopo: — (il 120 è chiuso e committato: dev-core `81e6ced`) · In parallelo con: — (il 128 è chiuso: dev-zf `50dc543`; dev-core ha in più `f8aed16`, i tre avvisi zig di `appTray*`: unirlo) · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zt, in `-z-\.claude\worktrees\z-t`

## Obiettivo
`dev-zt` contiene `dev-core` e `--prova-avvio` scrive nel registro di [z]t anche «prova avvio: primo frame», il
tempo dall'inizio del `main` al primo frame disegnato.

## Perché
Il 120 ha dato al motore `probeFirstFrameLog` (`core/avvio.cpp`: scrive `UI.startupMs - UI.stMain`, codice 0) e lo
ha lasciato alle app. [z]t scrive già `UI.stMain = winAgeMs()` all'inizio del `main` (`app/z-t/main.cpp:116`) e
«avvio: contenuto» dalla creazione del processo; il «primo frame» toglie il caricamento prima del `main`. Per usarlo
[z]t deve prima unire `dev-core`: ne ha 79 commit di distanza, quindi l'unione è il grosso del lavoro.

## Da leggere
`docs/prompt/README.md`, «In sospeso (122)» (cosa cambia unendo `dev-core`) e `docs/z-t/ARCHITETTURA.md`, la parte
sull'avvio e su `--prova-avvio` (riga 239 e vicine).

## Da fare
Si lavora in `-z-\.claude\worktrees\z-t`, ramo `dev-zt` (oggi `4fabdcf`, pulito). **Dal 125 (dev-core
`b897dff`):** `core/menu.cpp` e `core/draw.cpp` chiamano `popupChosen` e `popupItemIcon`, che stanno in
`core/popup.cpp`: il file unico di [z]t deve includerlo (dopo `core/stato.cpp`, come nel programma
minimo `prove/motore-minimo.cpp`), anche se [z]t non apre menu a comparsa.
1. `git merge dev` se `dev` è avanti, poi `git merge dev-core`. Con `git merge-tree` i conflitti sono in
   `docs/z-f/da-sistemare.md` e `prove/da-verificare.md` (verificato): si tengono le voci di tutti e due i rami.
2. L'unione porta il richiamo nuovo `appMenuQuery` (`core/app-richiami.h:56`): senza una definizione l'app non
   compila. Si scrive vuoto, accanto a `appStatsReset` in `app/z-t/input.cpp:757`: `static void appMenuQuery() {}`.
   [z]t non accende la ricerca dei menu del motore, quindi basta. Ogni altro errore di compilazione dell'unione si
   corregge qui (non verificato quali ce ne sono: solo i conflitti di testo lo sono).
3. In `app/z-t/main.cpp`, nel blocco `if (probe.on)` del primo frame (riga 193), prima di
   `hitchLog("prova avvio: prima lettura", …)`: `probeFirstFrameLog();`. Il blocco gira una volta, dopo
   `UI.firstFrameDone`.
4. `docs/z-t/ARCHITETTURA.md`: dove elenca le righe di `--prova-avvio`, aggiungere «primo frame» (cosa misura, in una
   riga) con un numero di una prova. Poi `python -I -X utf8 .claude/skills/controllo/documenti.py` senza segnalazioni.
5. Build e prova (Bash, dalla cartella del ramo): `cmd //c '.\build.bat z-t dev'` e `cmd //c '.\build.bat z-t'`
   senza avvisi MSVC; `cmd //c '.\build_zig.bat z-t verifica'` senza avvisi zig. Poi `cmd //c 'prove\avvio.bat 1 build\z-t-dev.exe'`
   (una `--prova-avvio`, finestra separata; **mai** `cmd //c 'start "" /wait …'` da Bash: cmd riceve `\"\"`, `start`
   cerca il programma `\\` e la shell mostra «Impossibile trovare '\\'») e `build\z-t-log.txt`: la riga «primo frame» c'è.
   Anche `prove\zt-prova.py` (la prova di [z]t di `prove\`) passa come prima dell'unione: leggere in testa al file
   come si lancia.

## Fuori dal compito
Il `main` di [z]f (128). Le macro facoltative del motore (`ZF_COLORS_APP`, `ZF_WINDOW_*`, `ZF_NOTICE_ERROR`) e gli
altri richiami nuovi. Il confronto dell'avvio a giri alternati (serve il PC fermo).

## Fatto quando
- `dev-zt` ha `dev-core` (`git merge-base --is-ancestor dev-core dev-zt`), build MSVC e zig senza avvisi.
- Una `--prova-avvio` scrive «prova avvio: primo frame» e le altre righe di prima, invariate.
- `documenti.py` senza segnalazioni; l'unione e le modifiche sono committate su `dev-zt`; il prompt chiuso su `dev`
  (`/zw:close`: file e riga tolti dalla coda).
