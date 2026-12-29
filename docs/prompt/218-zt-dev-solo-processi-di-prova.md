# 218 · [z]t: la build di prova non può agire su processi, servizi e app di avvio veri
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `.claude\worktrees\z-t`

## Obiettivo
z-t-dev rifiuta da sé, con un avviso, ogni azione su un processo che non è di prova, su un servizio e su un'app di avvio vera, qualunque gesto o script la chieda.

## Perché
Il 217 ha dato a z-f-dev lo stesso blocco per i file, dopo che uno script aveva eliminato una cartella vera; il giorno stesso il blocco ha fermato 16 rinomine di una suite finita nella cartella dell'utente. In [z]t oggi c'è solo la regola di `/prova` §4. Zyruel, 29/12/2026: sì, prima delle prossime prove di [z]t.

## Da leggere
`app/z-t/azioni.cpp` (`actOpenId`, `actEach`, `closeEnum`, `actCloseCmd`, `actTerminate`, sospendi e riprendi sul thread, priorità, affinità, efficienza, `elevateRun`), `servizi.cpp` (`ControlService`, `StartServiceW`), `run.cpp` (`runKeyOf`, la scrittura), `main.cpp` (argomenti), `aperti.cpp` (gli handle duplicati); `prove/processo-prova.cpp`, `prove/zt-prova.py`, `prove/zt-filtro-casella-prova.py`. Come modello, il blocco di [z]f: `git show dev-zf:app/z-f/devguard.cpp` e la sua voce in `git show dev-zf:docs/z-f/ARCHITETTURA.md` (non si unisce `dev-zf`).

## Da fare
1. Una funzione sola, solo `ZF_DEV` (in `z-t.exe` non resta niente), che dice se su un processo si può agire: sì solo se il suo eseguibile, chiesto a Windows sull'handle aperto, è `processo-prova.exe` nella cartella di z-t-dev. Non basta il nome della riga. Se non si riesce a sapere, no. Nessuna lettura del disco sul thread dell'interfaccia.
2. Il controllo sta subito prima di ogni chiamata che agisce: la chiusura gentile (`WM_CLOSE`), termina, albero, sospendi e riprendi, priorità, affinità, efficienza. Tutto o niente: se una riga della selezione (o un figlio dell'albero) non è di prova, non parte niente e nessuna riga resta in «Terminare?» o «Chiusura…». z-t-dev può chiudere sé stesso.
3. I servizi: ferma, avvia, riavvia rifiutati sempre. Le app di avvio: senza `--avvio-prova=<chiave>` si leggono, ma accenderle o spegnerle è rifiutato.
4. Cerca se ci sono altri modi di cambiare qualcosa fuori (ogni chiamata in `app/z-t/` e nel motore) e scrivi l'elenco nel resoconto, con «bloccato», «solo dati suoi» o «non bloccato perché».
5. Quando ferma qualcosa: un avviso con `notice` e una riga in `build\z-t-log.txt` senza il nome del processo. Lo sblocco è solo un argomento d'avvio esplicito (`--processi-veri`), per quel processo: niente variabile d'ambiente, e la richiesta dei diritti (`elevateRun`) non lo passa. Nessuno script lo usa.
6. Le prove in uno script di `prove\` a soli messaggi. Il «vero» è finto anche lui: una copia di `processo-prova.exe` con un altro nome e una in un'altra cartella, avviate dalla prova e chiuse per PID; mai un processo, un servizio o una voce di avvio di chi usa il PC, nemmeno per vedere il caso fallire. Ogni gesto del punto 2 sulla copia: resta viva, con la priorità e l'affinità di prima, e l'avviso c'è; lo stesso gesto su `processo-prova.exe` funziona; selezione mista e albero misto. Per i servizi e le app di avvio vere la prova chiama la funzione che giudica, senza arrivare a Windows.
7. ARCHITETTURA di [z]t (dove si parla della build di prova). Niente in NOVITA.

## Fuori dal compito
Il comportamento di `z-t.exe`; [z]f; `.claude/` (la modifica di `/prova` si scrive nel resoconto); `docs/z-f/da-sistemare.md` (la voce la toglie l'orchestratrice su `dev-zf`).

## Da chiedere a Zyruel
Niente: i casi di confine si decidono dal lato che non agisce, segnati *Proposta*.

## Fatto quando
- Ogni gesto del punto 6 su una copia lascia il processo com'era, e il caso fallisce senza il blocco.
- `zt-filtro-casella-prova.py` passa intera una volta; zero avvisi MSVC e zig, per `z-t-dev` e per `z-t`.
- `z-t.exe` compilato non contiene la stringa dell'avviso né `--processi-veri`.
