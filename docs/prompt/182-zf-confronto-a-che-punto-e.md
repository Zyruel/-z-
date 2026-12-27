# 182 · [z]f: il confronto dice a che punto è
Stato: in corso · ramo dev-zf, in .claude/worktrees/z-f · Dopo: 181 (stesse funzioni: `cmpDeepRun`, `cmpTree`, `cmpParallel`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Mentre il confronto lavora si vede quale riga sta leggendo (l'anello di punti), quali aspettano (⋯) e quanto ha
fatto («3 di 10 cartelle · 12.400 file», accanto a «Per contenuto»).

## Perché
Zyruel, provandolo in rete al lavoro: ⋯ non dice a che punto è. Oggi una cartella consegna solo alla fine, e i numeri
stanno solo in F12. Scelte sue del 22/12/2026, con i motivi, in `locale/scelte-design.md`: anello sulla riga in
lettura e ⋯ sulle righe in coda; avanzamento nella barra in fondo del riquadro destro, accanto all'interruttore.

## Da leggere
- `app/z-f/compare.cpp`: `CmpDeepRes`, `cmpDeepRun` (`flush`), `cmpDeepStart`, `onCmpDeep`, `drawBarCmpSwitch`,
  `cmpColCellOf`, `cmpColEachRow`, `cmpColGlyphDraw`, `cmpColTip`, `cmpColTipTitle`; `comparefs.cpp`: `cmpTree`,
  `cmpParallel`; `render.cpp`: la barra in fondo (chiama `drawBarCmpSwitch`, poi `drawBarFilter`) e le righe F12;
  `tooltip.cpp`: `TIP_CMPSTATE`; `app.h`: `PairState` (`cmpBusy`, `cmpDeep*`).
- `docs/core/DESIGN.md` §5, l'anello di punti; `drawSpinner` in `core/draw.cpp`, e come lo usa `goto.cpp` (compare dopo
  `LOADING_AFTER`). `docs/z-f/DESIGN.md` §7, «Lo stato sta in una colonna sola».

## Da fare
1. **Conteggi a metà cartella.** I lettori contano le coppie di file decise (lette, o già negli esiti ricordati) con
   un contatore atomico; il thread del lavoro, che in `cmpParallel` aspetta a passi di `CMP_WAIT_MS`, manda un
   `CmpDeepRes` senza esiti (`upd` vuoto) al massimo ogni `CMP_DEEP_BATCH_MS`, anche durante la visita. Stesso
   messaggio e stessa generazione: `onCmpDeep` con `upd` vuoto non rifà la vista, e deve restare così (le righe non si
   muovono sotto un gesto). Contano solo i lavori in `jobs`, non le righe decise subito.
2. **Righe in lettura.** Lo stesso messaggio porta le righe che si stanno leggendo in quel momento: la cartella in
   visita, o i file iniziati e non finiti (al più uno per thread). Un elenco corto in `A.pair`, svuotato a ogni
   generazione nuova e a fine lavoro; **non** uno stato nuovo accanto a `CMP_BUSY`: ordine, filtro e gruppi restano
   «In calcolo» per tutte e due.
3. **Anello** nella colonna di mezzo con `drawSpinner`, misura degli altri (`floorf(FI.lineH * ui::SPIN_SIZE)`), `C_DIM`.
   Regola §5: solo a lavoro in corso, almeno un giro (`SPIN_PERIOD`), solo su una riga visibile. Una lettura da pochi
   millisecondi resta ⋯. Con `animazioni=0` è fermo da sé.
4. **Avanzamento** a sinistra dell'interruttore, `C_DIM`: «3 di 10 cartelle · 12.400 file»; senza cartelle «1.200 di 4.000
   file»; senza «Per contenuto» solo le cartelle. Il totale dei file dentro le cartelle non si conosce prima: niente
   «di». Compare dopo `LOADING_AFTER`, così un confronto breve non lampeggia, e sparisce alla fine. Se non ci sta si
   accorcia a «3 di 10», poi sparisce: filtro, conteggi e interruttore hanno la precedenza. La larghezza non deve
   ballare a ogni cifra (il filtro si adatta a ciò che resta): `digitsWidth` di `core/text.cpp`.
5. **Tooltip** (testi proposti da Claude, da mostrare a Zyruel con le foto): riga in lettura «In lettura», sotto «Si sta
   leggendo il contenuto» o, senza «Per contenuto», «Si sta guardando dentro la cartella»; riga in coda «In coda», sotto
   «Si legge dopo le altre». Oggi dice «Il contenuto si sta ancora leggendo» in tutti i casi.
6. DESIGN §7 di [z]f (glifi, tooltip, barra in fondo), ARCHITETTURA, `NOVITA.md` (versione in corso, Novità). Il
   DESIGN comune non cambia: la regola dell'anello è rispettata.

## Fuori dal compito
Una stima del tempo che manca. L'avanzamento nel riquadro sinistro o solo nel tooltip (scartati, `docs/z-f/idee.md`).
Velocità, priorità e numero di thread (181). Il motore (`core/`): se serve toccarlo, fermarsi e dirlo.

## Fatto quando
- Prove a messaggi in `prove\confronto-messaggi-prova.py`, su z-f-dev (`cmd //c '.\build.bat z-f dev'`): dentro una sola
  cartella grande il conteggio sale prima che finisca; una riga in lettura e una in coda si distinguono; a fine lavoro
  testo e anello spariscono. `ZF_CONTENUTO_LENTO` oggi dorme dopo il gruppo o la cartella, non durante la lettura:
  va spostato o affiancato da un ritardo per file, solo in `ZF_DEV`. `lotto-gesto` passa ancora.
- Foto guardate a 100%, 175% e 200%, scuro e chiaro, anche col riquadro destro stretto.
- F12: il frame con l'anello visibile misurato; a confronto finito, o con la riga in lettura fuori vista, nessun frame
  continuo. Il tempo del confronto (`confronto-contenuto-misura`) non peggiora oltre il rumore rispetto al 181.
- Cambio di cartella, interruttore e chiusura a metà lavoro: niente numeri o anelli rimasti dal lavoro di prima.
- Zero avvisi MSVC e zig.
