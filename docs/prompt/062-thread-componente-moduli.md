# 062 · Il lavoro sui thread come componente: gli altri moduli
Stato: pronto · Dopo: — (il 061 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
I 13 punti del 062 e le 4 code di `locale/piani/thread.md` usano il componente, `genNew` non c'è
più e le generazioni rimaste sono quelle che il piano lascia fuori, con il motivo.

## Perché
Prompt 060 (il piano) e 061 (il componente e i primi moduli).

## Da leggere
- `locale/piani/thread.md`; `src/work.h` e la sua parte di `docs/ARCHITETTURA.md`.

## Da fare
1. Misure di prima (sezione "Come si misura" del piano, tutti i punti) con la build del 061.
2. Con `workStart`/`workPost`: `listing.cpp`/`app.cpp` (`listThread`, 2 punti), `preview.cpp`
   (`pvThread`; `pvCancelled` con `workGone`), `zipout.cpp`/`zip.cpp` (`zipJobThread`, con
   `workGone`), `sidebar.cpp` (6 punti: `sideFastThread`, `sideSlowThread` con i suoi invii in
   serie, `sideThread`, `favOpenThread`, `netThread` ×2), `drag.cpp` (2), `hybrid.cpp`
   (`ownWarpThread`). Anche gli altri `PostMessage` con un puntatore (impostazioni e profili tra
   finestre, `main.cpp` e `profiles.cpp`) passano da `workPost`.
3. Le code: `workPostOnce` in `dirsize.cpp`, `thumbs.cpp`, `icons.cpp`, `links.cpp`; `workGone` in
   `thGone`. Thread e code restano come sono.
4. `genNew` sostituita da `workGen` nei suoi punti (`app.cpp`, `crumbs.cpp`, `preview.cpp`,
   `tabdrag.cpp`, `tabs.cpp`, `watch.cpp`, `panes.cpp`) e tolta da `app.h`; i `++` dei lavori
   singoli elencati nel piano ("Le generazioni") prendono `workGen()`.
5. Rifare il conteggio del piano (thread avviati, `PostMessage`, contatori) e scriverlo lì.
6. `/controllo` ha una regola nuova: un lavoro su un thread parte con `workStart` e consegna con
   `workPost`, salvo i punti che il piano lascia fuori (la skill in `.claude/skills/controllo`).
7. `docs/ARCHITETTURA.md`: le aree toccate dicono come consegnano.

## Fuori dal compito
I thread che il piano lascia fuori (osservatori, menu della shell, dialoghi, finestre, scrittori,
avvio della GPU); il motore della suite.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova` con le misure del punto 1 rifatte, uguali entro il rumore.
- Le funzioni toccate provate a schermo (cartella grande, anteprima, zip, barra laterale con un
  preferito di rete, trascinamenti, miniature, colonna Dimensione, Nuova finestra chiusa durante
  una lettura).
- `/controllo tutto` senza errori sulla regola nuova.
