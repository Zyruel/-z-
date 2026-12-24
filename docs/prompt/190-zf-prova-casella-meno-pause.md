# 190 · [z]f: la prova della casella del filtro dura meno, con meno pause
Stato: in corso · Dopo: 189 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
`prove/filtro-casella-prova.py` intera dura meno di oggi, con gli stessi casi e senza diventare instabile.

## Perché
Scelta di Zyruel del 24/12/2026 (D-037): dopo il 183 dura ancora 107 s, quasi solo attese fisse. Parte da `dev-zf`
`0837e61`, committato e pushato.

## Da leggere
La voce «la prova della casella del filtro dura ancora più di un minuto» in `docs/z-f/da-sistemare.md` (le attese per
tipo); la classe `Finestra` di `prove/filtro-casella-prova.py`; `cattura_ferma` in `prove/finestra-prova.py`.

## Da fare
1. `git merge dev` e `git merge dev-core`. Poi la misura di partenza: durata, numero dei casi, `time.sleep` avvolta da
   fuori e sommata per chiamante, esiti caso per caso.
2. Togliere la pausa tra un messaggio in coda e il seguente (i metodi `clic`, `doppio`, `destro`, `testo`, `tasto`):
   arrivano comunque in ordine. Si aspetta solo prima di una foto e prima di un tasto con i modificatori (`con`).
3. Trappole: un messaggio **mandato** scavalca quelli in coda, quindi un `SendMessage` di `WM_NULL` non dice che sono
   stati letti; `cattura_ferma` si ferma a due foto uguali, anche se sono uguali perché l'app non ha ancora letto
   niente. `resta` (i casi «non deve cambiare» e i «prima») tiene l'attesa intera.
4. Si cambia solo questa prova: `finestra-prova.py` è condivisa con le altre (il 183 aveva rotto
   `menu-lista-prova.py`); se serve toccarla, si rilanciano anche quelle che la usano.
5. Con la misura nuova si toglie la voce da `da-sistemare.md`, e la durata si aggiorna nella voce della prova in
   `/prova` (`.claude/skills/prova/SKILL.md`, su `dev`).

## Fuori dal compito
Il segnale «ho finito di disegnare» dall'app (scartato per ora, `locale/idee.md`). La prova di [z]t.

## Fatto quando
- Build: da Bash `cmd //c '.\build.bat z-f dev'` senza avvisi; prova: `python -I -X utf8
  prove/filtro-casella-prova.py`, e una volta con `--finti`.
- Stessi casi di prima; 5 lanci interi di fila senza un caso fallito. Se non si riesce, si tiene la prova di prima e
  si scrive quali casi contano sulle pause.
- Almeno due casi di correzioni (AltGr, incolla sotto il menu) falliscono ancora contro una build senza la correzione
  (`--exe`, o la copia di `--finti`).
- La durata prima e dopo è nel resoconto.
