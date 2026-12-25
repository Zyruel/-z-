# 202 · [z]f: la casella del nome è aperta solo finché ha i tasti

Stato: in corso · Dopo: 201 (stessi documenti) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Quando fai altro, la casella del nome si chiude: il nome si applica o, se non è valido, si annulla con un avviso, e
l'azione va avanti. Il clic centrale sullo spazio vuoto delle schede attiva il riquadro.

## Perché
Regola decisa da Zyruel il 25/12/2026 al posto dei casi scoperti uno alla volta (prompt 195, 197, 198, 200):
`locale\analisi-regole-generali-2026-12-25.md`, «Regola 1». Sostituisce le decisioni segnate «Sostituita» in
`locale\scelte-design.md`. Prende le tre voci del 202 di prima. Parte da `dev-zf` a `ecb74cc`.

## La regola
- Fai altro (clic ovunque fuori dalla casella, anche nell'anteprima; comando; scheda; riquadro; pannello;
  chiusura): il nome valido si applica, quello non valido si annulla con un avviso. L'azione chiesta avviene.
- Invio con un nome non valido lascia la casella (i tasti sono ancora suoi); Esc annulla.
- Cambio venuto da fuori (cartella cambiata, voce sparita, anteprima cambiata): il nome si scarta con un avviso.
- Ciò che si sta rinominando non si apre col percorso vecchio: il clic conferma il nome e basta.

## Da leggere
DESIGN di [z]f §8 (rinomina) e §7 («Riquadro attivo»); ARCHITETTURA, riquadri e rinomina.

## Da fare
`git merge dev` all'inizio. Soprattutto **si toglie** codice. I numeri di riga sono di `ecb74cc`.

1. **Prima la prova della regola**, che oggi fallisce: per ogni strada che porta via i tasti (le elencate sopra),
   con un nome valido e uno no, la casella è chiusa, l'azione è avvenuta e c'è il nome applicato o l'avviso.
2. **Una sola uscita:** `renameCommitAll` ed `endRename` (`input.cpp` 600, `shell.cpp` 799) non lasciano mai la
   casella aperta se i tasti vanno altrove. Via `listRenameHolds`, `paneRenameHolds`, `held` e i casi della
   rinomina «rimasta aperta» (comandi fermi, cursore nelle altre caselle, due rinomine, Ctrl+C e Ctrl+A).
3. **Nome che cambia:** il controllo di `renameWouldMove` (`shell.cpp` 790) in un posto solo, dove si apre una
   cartella, per ogni clic (preferito, riga, scheda, percorso, ← →, collegamento, centrale). Il secondo clic di un
   doppio clic arriva a casella chiusa (`input.cpp` 1483).
4. **Chiusura della finestra:** prima si verifica che la rinomina faccia in tempo (l'attesa delle operazioni in
   corso in `fileops.cpp`). Se non si può, non inventare: «Da decidere».
5. **Centrale:** il blocco di `WM_NCLBUTTONDOWN` su `HTCAPTION` (`input.cpp` 580) vale anche per il centrale.
6. DESIGN §8: la regola al posto dell'elenco dei casi. ARCHITETTURA, NOVITA; togli da `da-sistemare.md` le voci
   chiuse; riscrivi o togli i casi superati di `prove/filtro-casella-prova.py`.
7. Zero avvisi (`cmd //c '.\build.bat z-f dev'`, `cmd //c '.\build_zig.bat z-f verifica'`); prove in background e
   una alla volta (`filtro-casella-prova.py --finti`, `menu-lista-prova.py`); `/controllo` sul codice toccato.

## Fuori dal prompt
`core/` (se serve, scrivilo e fermati lì); il cursore nell'ordine per Destinazione e la destinazione dei tasti
(regole 2 e 3 dell'analisi); Cestino, appunti e dati veri; `.claude/`.

## Da chiedere
Solo se la regola non basta: una domanda sulla regola, non sul singolo caso.

## Fatto quando
- La prova della regola falliva prima e passa dopo; le strade non provate sono nominate nel resoconto.
- Nessuna strada lascia la casella aperta senza tasti; il resoconto dice quante righe si sono tolte.
- Prove senza falliti (l'instabilità nota va detta), zero avvisi,
  `python -I -X utf8 .claude/skills/controllo/documenti.py HEAD` a zero.
