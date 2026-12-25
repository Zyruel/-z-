# 200 · [z]f: la cartella cambiata da fuori avvisa del nome perso, l'altro riquadro resta fermo, il confronto ripassa a calcolo finito

Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Il nome di una rinomina non si perde più in silenzio quando la cartella cambia senza un clic, né per un clic sulle schede
dell'altro riquadro; nel confronto per Destinazione non resta selezionata fuori vista una voce mai scelta a calcolo finito.

## Perché
Tre scelte di Zyruel del 25/12/2026, lasciate dai prompt 198 e 199: sono le tre voci in cima a «Da correggere» di
`docs/z-f/da-sistemare.md`. Partono da `dev-zf` a `61eb5ff` (committato e pushato).

## Da leggere
Le tre voci; DESIGN di [z]f §7 («Riquadro attivo», colonna Destinazione) e §8 (rinomina); ARCHITETTURA, le parti di
rinomina e confronto. 181 e 182 toccano `compare.cpp`: se uno è in corso, fermati e dillo.

## Da fare
Ogni punto con `/zw:fix`, prima il caso che fallisce. `git merge dev` all'inizio. I numeri di riga sono di `61eb5ff`.

1. **Cartella cambiata senza un clic:** se la casella della lista è ancora aperta quando la cartella cambia, avviso
   errore «Nome non applicato: la cartella è cambiata». Oggi si perde in `app/z-f/app.cpp` `onListing` (`A.renaming =
   false`, riga 1214: cartella sparita da `folderGone` in `watch.cpp`, esito in ritardo di «Vai a», preferito-file o
   «Ricollega…») e in `tabs.cpp` `tabActivate` (riga 84: apertura da fuori `openFromOutside`, profilo da un'altra
   finestra, scheda trascinata qui da `tabdrag.cpp`, file fermo su una scheda da `drag.cpp`).
   - Un nome valido che quella strada conferma da sé (`renameCommitAll`) non avvisa; la cartella solo spostata, con la
     casella che resta, nemmeno.
   - L'avviso deve restare leggibile quando arriva la cartella nuova (nel 198 un avviso spariva così). Se un altro
     avviso della stessa occasione lo coprirebbe («Cartella spostata in…»), vince questo: *Proposta*, nel DESIGN.
2. **Spazio vuoto delle schede dell'altro riquadro:** con la rinomina della lista o dell'anteprima rimasta aperta non
   attiva il riquadro e dà l'avviso del nome (`paneRenameHolds`, `input.cpp` riga 614); la finestra si trascina lo
   stesso, e con un nome valido conferma e attiva. Il punto è `WM_NCLBUTTONDOWN` su `HTCAPTION` (riga 579). Controlla
   anche il tasto laterale sopra la barra del titolo (`WM_APPCOMMAND`, riga 1573): stessa regola.
   - Il caso di `prove/filtro-casella-prova.py` che usa quel clic (circa riga 1653, «rinomina rimasta aperta nel
     riquadro non attivo») va rifatto: con la regola nuova non ci si arriva così.
3. **Confronto, a calcolo finito:** la regola della «prima voce in vista» (`cmpRowsCursorToView`, `compare.cpp` riga 801)
   si rifà quando il primo calcolo lungo di quelle cartelle ha finito (`onCmpDeep`, `A.pair.cmpBusy` a zero), dopo che la
   vista è stata rifatta (con un gesto in corso la rifà il timer 26, `cmpViewWhenIdle`). Una volta sola: non ai
   riconfronti dopo un primo calcolo finito. Se una rilettura fa ripartire il calcolo prima della fine, vale il primo
   che finisce. Cursore mosso o più voci selezionate: niente (lo fa già `cursorToViewNow`). Casi: gruppi per Stato e
   filtro per Stato, con «Per contenuto» o con cartelle da visitare.
4. DESIGN di [z]f §7 e §8, ARCHITETTURA e NOVITA; togli le tre voci da `da-sistemare.md`.
5. Compila senza avvisi: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'`. Prove, in
   background e una alla volta: `python -I -X utf8 prove/filtro-casella-prova.py --finti` (ultimo giro 176 casi, 0
   falliti) e `prove/destinazione-vaia-prova.py` (62, 0), con `prove/dati-dev.sh salva` e `rimetti` se lo script non lo fa
   da sé. `/controllo` sul codice toccato: ogni rilievo corretto o scritto in `da-sistemare.md`.

## Fuori dal prompt
`core/`; la chiusura della finestra, il clic centrale su ciò che si rinomina e l'eliminazione in corso (decisi: restano);
Cestino, appunti e dati veri; `.claude/`.

## Da chiedere
Niente: una scelta nuova va in «Da decidere» con le opzioni.

## Fatto quando
- Ogni caso nuovo falliva prima e passa dopo; le strade del punto 1 non provate sono nominate nel resoconto.
- Le due prove senza falliti, zero avvisi, `python -I -X utf8 .claude/skills/controllo/documenti.py HEAD` a zero.
