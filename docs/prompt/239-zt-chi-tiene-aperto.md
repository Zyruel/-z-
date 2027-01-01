# 239 · [z]t: «chi tiene aperto» e il pannello non dicono «nessuno» se non lo sanno
Stato: pronto · Dopo: 238 · In parallelo con: 235 · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
La ricerca trova chi blocca un file o una cartella, anche un programma in esecuzione lì dentro, e ogni «nessuno», «non
esiste» e «0» è vero.

## Perché
Analisi di [z]t (`locale/piani/analisi-zt.md`, sezione P: P1–P17) e la voce «chi tiene aperto, appena trovato e non ancora
nella lista» di `docs/z-f/da-sistemare.md`.

## Da leggere
L'analisi. DESIGN di [z]t §6. `app/z-t/aperti.cpp`, `nomi.cpp`, `dettaglio.cpp`, `render.cpp` (la lista vuota).

## Da fare
1. Prima del codice la tabella dei casi in chat: tipo di percorso (file, cartella, radice, oltre 260 caratteri, di rete,
   `subst`, collegamento, 8.3, tra virgolette, con `/`) per chi lo tiene (handle, exe, DLL, cartella di lavoro, [z]t
   stesso, processo protetto) e per esito (letto, niente, non si sa, non raggiungibile).
2. Ogni lettura ha tre esiti: letto, non c'è, non si sa (P7, P8, P11, P15, P16). «Il percorso non esiste» solo se manca
   davvero su un'unità che c'è (P3, P4, P5).
3. Una cartella cerca anche programmi e DLL (P1); [z]t compare se è lui (P10); in rete si dice «su questo PC» (P6).
4. **Deciso** (Zyruel, 01/01/2027): finiti tutti i processi trovati, la ricerca riparte una volta da sola. Motivo: chi lo
   chiude vuole sapere se ora il file è libero. Scartata: «I processi trovati sono finiti». La frase nasce dall'esito,
   non dalla vista vuota (P2, P13, la voce già scritta).
5. Nel pannello un processo finito ha «—» (P9); un dettaglio lento non ferma gli altri e una ricerca superata smette
   (P12, P17); P14.
6. Ogni caso provato prima del commit, anche che fallisce senza la correzione; tempi rimisurati; `/controllo` e
   `/code-review` sul diff non committato; un commit per causa, già corretto.

## Fuori dal compito
`core/`.

## Fatto quando
Tabella dei casi provata (o il motivo), suite passate, documenti aggiornati, voce tolta da `da-sistemare.md`, push.
