# 128 · [z]f: unisce dev-core e scrive «prova avvio: primo frame»
Stato: pronto · Dopo: — (il 120 è chiuso e committato: dev-core `81e6ced`) · In parallelo con: 129 · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
`dev-zf` contiene `dev-core` e `--prova-avvio` scrive nel registro di [z]f anche «prova avvio: primo frame», il
tempo dall'inizio del `main` al primo frame disegnato.

## Perché
Il 120 ha dato al motore `probeFirstFrameLog` (`core/avvio.cpp`: scrive `UI.startupMs - UI.stMain`, codice 0) e lo
ha lasciato alle app. «contenuto» conta dalla creazione del processo e comprende il caricamento prima del `main`,
che la nostra build non governa: il «primo frame» confronta due build senza quel rumore. Per usarlo [z]f deve
prima unire `dev-core` (24 commit che `dev-zf` non ha).

## Da leggere
`docs/prompt/README.md`, «In sospeso (122)» (cosa cambia unendo `dev-core`) e `docs/z-f/ARCHITETTURA.md`, la voce
«Prova d'avvio» (quella dell'aiuto del motore, da aggiornare).

## Da fare
Si lavora in `-z-\.claude\worktrees\z-f`, ramo `dev-zf` (oggi `9d66d1b`, pulito). **Dal 125 (dev-core
`b897dff`):** `core/menu.cpp` e `core/draw.cpp` chiamano `popupChosen` e `popupItemIcon`, che stanno in
`core/popup.cpp`: `app/z-f/z-f.cpp` deve includerlo (dopo `core/stato.cpp`, come nel programma minimo
`prove/motore-minimo.cpp`), anche se il launcher lo userà solo con il 127.
1. `git merge dev` se `dev` è avanti, poi `git merge dev-core`. Con `git merge-tree` l'unico conflitto è in
   `docs/z-f/da-sistemare.md` (verificato): si tengono le voci di tutti e due i rami. Gli altri file si uniscono da
   soli.
2. L'unione porta il richiamo nuovo `appMenuQuery` (`core/app-richiami.h:56`): senza una definizione l'app non
   compila. Si scrive vuoto, accanto a `appStatsReset` in `app/z-f/render.cpp:400`:
   `static void appMenuQuery() {}`. [z]f non accende la ricerca dei menu del motore, quindi basta. Ogni altro errore
   di compilazione dell'unione si corregge qui (non verificato quali ce ne sono: solo i conflitti di testo lo sono).
3. In `app/z-f/main.cpp:396`, nel blocco `if (s.probe)`, subito dopo `hitchLog("prova avvio: contenuto", …)`:
   `probeFirstFrameLog();`.
4. `docs/z-f/ARCHITETTURA.md`, la voce «Prova d'avvio»: dove dice che lo chiama `prove/motore-minimo.cpp` aggiungere
   [z]f e la misura (data e cartella di prova) con un numero di una `--prova-avvio`. Poi
   `python -I -X utf8 .claude/skills/controllo/documenti.py` senza segnalazioni.
5. Build e prova (Bash, dalla cartella del ramo): `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build.bat z-f'` senza
   avvisi MSVC; `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi zig. Poi `start "" /wait build\z-f-dev.exe
   --prova-avvio` (una volta, finestra separata) e `build\z-f-log.txt`: la riga «primo frame» c'è e «contenuto» è
   più grande di lei di circa «caricamento → main» (F12).

## Fuori dal compito
Il `main` di [z]t (129). Le macro facoltative del motore (`ZF_COLORS_APP`, `ZF_WINDOW_*`, `ZF_NOTICE_ERROR`:
prompt 121, chiuso) e ogni altro uso dei richiami nuovi. Il confronto dell'avvio a giri alternati
(`prove/avvio-confronto.sh`: serve il PC fermo).

## Fatto quando
- `dev-zf` ha `dev-core` (`git merge-base --is-ancestor dev-core dev-zf`), build MSVC e zig senza avvisi.
- Una `--prova-avvio` scrive «prova avvio: primo frame» e le altre righe di prima, invariate.
- `documenti.py` senza segnalazioni; l'unione e le modifiche sono committate su `dev-zf`; il prompt chiuso su `dev`
  (`/zw:close`: file e riga tolti dalla coda).
