# 157 · [z]f: tre correzioni decise da Zyruel il 20/12/2026 (senza Cestino, primo clic, gruppi per Stato)
Stato: in corso · ramo dev-zf · Dopo: — (il 156 è del motore e non serve qui; il 158 viene dopo) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Tre voci di [z]f decise da Zyruel il 20/12/2026 sono corrette e provate, e scritte nel DESIGN §7 e §10.

## Perché
Scelte lasciate dai prompt 144–155 (voci in `docs/z-f/da-sistemare.md`, «Da correggere»; le decisioni in `docs/z-f/DESIGN.md` §10,
«Decisioni del 20/12/2026»; le strade non scelte in `idee.md`). Il motore è il 156; le altre quattro voci di [z]f sono il 158
(il 157 era di sette voci: diviso per stare nel tetto del README della coda).

## Da leggere
`da-sistemare.md` (le voci con «deciso da Zyruel il 20/12/2026»: qui ne tocchi tre), DESIGN §7 («Confrontare», «Righe
allineate») e §10, `fileops.cpp` (`runSync`, `foRun`), `panes.cpp` (`paneActivate`), `compare.cpp` (`cmpLeadChanged`,
`cmpCursorFollow`, `g_activateByMouse`, `paneClickActivate`), `columns.cpp` (`colValueBefore`).

## Da fare
Per ogni voce `/zw:fix`: prima il caso che fallisce (finestra di prova con `prove/finestra-prova.py` o un programma di
`prove\`), poi la correzione. Dopo i punti 1–2 `/controllo` sul codice di quei punti.
1. **Sostituzione senza Cestino: la conferma della shell** (`runSync`). Dove il Cestino non c'è (rete, `slowPath`; o un
   file troppo grande) la finestra di Windows «eliminare definitivamente?», solo per quelle. Per la rete si sa prima; per un
   file troppo grande per il Cestino lo scopre solo la shell: se non c'è un modo sicuro di coprirlo, si scrive come limite
   e se ne parla con Zyruel (non cambiare la scelta). Aggiornare DESIGN §10 e l'avviso («senza Cestino: non si annulla»).
2. **Il primo clic su un riquadro non attivo fa solo da attivazione**, ovunque cada (voce, segno di ordine o filtro, titolo di
   gruppo, intestazione, barra di scorrimento): né selezione né ordinamento né filtro. L'ancora di Maiusc+freccia resta com'è
   (deciso). Provare con ordini diversi nei due riquadri. Aggiornare il commento di `compare.cpp:689`, che rimanda a una voce
   «Da decidere» che non c'è più.
3. **I gruppi per Stato seguono `cmpRank`** in `colValueBefore`: Diversi, Solo qui, Non verificate, Uguali, In calcolo.
4. ARCHITETTURA, NOVITA (Correzioni), voci tolte da `da-sistemare.md`, zero avvisi MSVC e zig, `/controllo`, `/zw:close`.

## Fuori dal compito
Le scelte «tenere così» (DESIGN §10, «Decisioni del 20/12/2026»); il motore (156); i punti del 158 («Collega a…», Esc dopo la
ricarica, il registro dei crash, l'uscita durante lo scambio); le altre voci di `da-sistemare.md`; [z]t.

## Da chiedere a Zyruel
Solo se il punto 1 non può coprire il file troppo grande per il Cestino (vedi sopra).

## Fatto quando
Ogni voce è corretta e provata prima e dopo, o scritta come non provabile qui; `da-sistemare.md` non ha più le tre voci.
