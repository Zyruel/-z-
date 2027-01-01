# 236 · [z]t: un'azione tocca solo la riga scelta
Stato: pronto · Dopo: le app in pacchetto · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Nessuna azione arriva a un processo o a un servizio che non è stato scelto, e l'esito dice il vero.

## Perché
Analisi di [z]t (`locale/piani/analisi-zt.md`, sezioni A e L: A1–A11, L1c, S1, S9, S15). La riga scelta finisce da sola,
il cursore passa alla vicina e Canc la chiude.

## Da leggere
L'analisi. DESIGN di [z]t §4 e §5. `app/z-t/azioni.cpp`, `procs.cpp` (`procsViewRebuild`, `procsCompactHidden`),
`servizi.cpp` (`partSelRows`, `partRebuild`), `run.cpp`, `input.cpp` (tasti, menu, filtro).

## Da fare
0. `git merge dev-core` (il motore del 235) e, in un commit suo, la voce «[z]t: lo stesso per `impostazioni.txt`» di
   `docs/z-f/da-sistemare.md`: `setLoadRun` legge con `settingsRead` e passa l'esito a `settingsLoaded`. Casi: file
   assente, bloccato all'avvio, letto; con quello bloccato le impostazioni di prima restano nel file.
1. **Regola decisa** (Zyruel, 01/01/2027): un'azione agisce solo su righe scelte: un clic, una freccia, Ctrl+A, o la
   prima riga dopo aver scritto nel filtro, che resta ferma. Se il cursore si è spostato da solo si avvisa e non si fa
   niente. Motivo: un'azione non tocca mai un processo non scelto. Scartata: una pausa e poi la vicina.
2. Prima del codice la tabella dei casi in chat: ogni azione (tasti, menu, collegamenti) per ogni modo in cui il cursore
   o la vista cambiano da soli, nelle tre tabelle. Un punto solo nel codice decide le righe di un'azione.
3. L'identità resta per tutto il gesto (A3, A4): handle tenuti fino alla fine, un finito è «finito» e non «negato», niente
   WM_CLOSE a un PID riusato.
4. L'albero si ricalcola a «Terminare?» (A5) e [z]t si chiude per ultimo (A6). Gli esiti si contano per tipo (A8, A9).
5. A10, A11, S9 con la stessa tabella (A7 è nel 240). `cursorMoved` sta nella tabella della sua parte (S15).
6. Ogni caso provato prima del commit, anche che fallisce senza la correzione; `/controllo` e `/code-review` sul diff non
   committato; un commit per causa, già corretto.

## Fuori dal compito
`core/`. Gli altri gruppi dell'analisi.

## Fatto quando
Tabella dei casi tutta provata (o il motivo), suite di [z]t passate, DESIGN e ARCHITETTURA aggiornati, push.
