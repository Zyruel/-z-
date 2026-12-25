# 202 · [z]f: il centrale sulle schede attiva il riquadro, un riquadro chiuso avvisa del nome perso, niente si apre su un nome che cambia

Stato: pronto · Dopo: 201 (stessi documenti) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Il clic centrale sullo spazio vuoto delle schede attiva il riquadro; il nome non si perde in silenzio quando il
riquadro si chiude; il clic che conferma un nome non apre il percorso che sta cambiando.

## Perché
Tre voci di `docs/z-f/da-sistemare.md`, «Da correggere»; la prima e la terza decise da Zyruel il 25/12/2026.
Partono da `dev-zf` a `ecb74cc` (committato e pushato).

## Da leggere
Le tre voci; DESIGN di [z]f §7 («Riquadro attivo») e §8 (rinomina); ARCHITETTURA, riquadri e rinomina.

## Da fare
Ogni punto con `/zw:fix`, prima il caso che fallisce. `git merge dev` all'inizio. I numeri di riga sono di `ecb74cc`.

1. **Centrale:** `app/z-f/input.cpp` `appInput`, il blocco di `WM_NCLBUTTONDOWN` su `HTCAPTION` (riga 580): vale
   anche per `WM_NCMBUTTONDOWN`, con la stessa regola della rinomina aperta (`paneRenameHolds`, riga 615: avviso).
   La finestra si trascina solo col sinistro, com'è. Il destro resta al menu della finestra e non attiva (già nel
   DESIGN §7).
2. **Riquadro chiuso:** `panes.cpp` `paneClose` (riga 614) avvisa solo per la rinomina dell'anteprima (righe 630–649).
   Anche con `A.renaming` del riquadro chiuso: avviso errore «Nome non applicato: il riquadro è chiuso», nel riquadro
   che resta (*Proposta* il testo, nel DESIGN §8), come per le altre strade senza clic, anche con un nome valido.
   - Strade dal codice: scheda trascinata che divide il riquadro, profilo applicato da un'altra finestra. Chi chiude
     dopo aver confermato il nome (`renameCommitAll`, `listRenameHolds`) non avvisa.
3. **Clic verso un nome che cambia:** nome nuovo valido nella casella, e il clic porta alla cartella rinominata o
   dentro di lei (preferito, riga col doppio clic, scheda, ← →, destinazione di un collegamento): il clic conferma e
   basta, col sinistro e col doppio clic. Il centrale lo fa già: `renameWouldMove` (`shell.cpp` 790) e `moving` in
   `input.cpp` 1344.
   - La conferma (`endRename`, `shell.cpp` 799) spegne `A.renaming` e lancia `fsStart` su un thread
     (`fileops.cpp` 1688, esito in `onFsDone` 1696): il controllo va fatto prima della conferma, e il secondo clic di
     un doppio clic (`WM_LBUTTONDBLCLK`, `input.cpp` 1483) arriva a casella chiusa. `sideOpen` è in `sidebar.cpp` 756.
   - A rinomina arrivata, o fallita, il clic torna a funzionare. La rinomina dell'anteprima: stessa regola.
4. DESIGN §8 (la regola del punto 3), ARCHITETTURA, NOVITA; togli le tre voci da `da-sistemare.md`.
5. Compila senza avvisi: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'`. Prove, in
   background e una alla volta: `python -I -X utf8 prove/filtro-casella-prova.py --finti` (ultimo giro 189 casi, 1
   fallito instabile, vedi `da-sistemare.md`; circa 12 minuti) e `prove/menu-lista-prova.py` (26, 0).
   `/controllo` sul codice toccato: ogni rilievo corretto o scritto in `da-sistemare.md`.

## Fuori dal prompt
`core/`; la chiusura della finestra e l'eliminazione in corso (decisi: restano); la prova che si ferma su «zzlk»;
Cestino, appunti e dati veri; `.claude/`.

## Da chiedere
Niente: una scelta nuova va in «Da decidere» con le opzioni.

## Fatto quando
- Ogni caso nuovo falliva prima e passa dopo; le strade dei punti 2 e 3 non provate sono nominate nel resoconto.
- Prove senza falliti (un fallito per l'instabilità nota va detto), zero avvisi,
  `python -I -X utf8 .claude/skills/controllo/documenti.py HEAD` a zero.
