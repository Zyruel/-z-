# 238 · [z]t: i numeri e l'elenco dicono il vero, o dicono che non lo sanno
Stato: pronto · Dopo: 237 · In parallelo con: 235 · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
CPU, grafici ed elenco non mostrano mai un valore vecchio o parziale come se fosse di adesso.

## Perché
Analisi di [z]t (`locale/piani/analisi-zt.md`, sezioni L e D: L2–L10, D5–D12, D14). Misurato: con 189 processi brevi al
secondo la somma dei processi dà 21,4% di CPU, il vero è 37,7%.

## Da leggere
L'analisi. DESIGN di [z]t §3, §4, §7 (Prestazioni) e §8. `app/z-t/procs.cpp`, `totali.cpp`, `prestazioni.cpp`,
`colonne.cpp`, `render.cpp`.

## Da fare
1. Prima del codice le regole e la tabella dei casi in chat: ogni valore (CPU, memoria, I/O, rete, GPU, elenco) per
   lettura riuscita, mancata una volta, mancata a lungo, in ritardo, dopo una sospensione, con contatori indietro.
2. D5: la CPU totale dal tempo inattivo di Windows, una fonte sola per barra, grafico e processori; la prova usa
   processi di prova brevi. D9: nessuna differenza sotto zero.
3. D6, D7, D8, L5: una regola sola per il valore che invecchia; la storia dei grafici ha un salto dove manca il tempo.
4. L2, L3, L10: a vista ferma i processi nuovi entrano comunque nell'ordine, i conteggi sono dei vivi, i finiti hanno
   un tetto.
5. L4: di chi è una finestra lo dice una funzione sola, usata dal Tipo e da «Chiudi»; prima si guarda con un'app vera,
   in sola lettura.
6. L6–L9, D10 (il tema di Windows cambiato con [z]t aperto), D11, D12, D14.
7. Ogni caso provato prima del commit, anche che fallisce senza la correzione; costo di lettura e frame rimisurati;
   `/controllo` e `/code-review` sul diff non committato; un commit per causa. Se non sta in una sessione, i punti 4–6
   diventano un prompt nuovo.

## Fuori dal compito
`core/`.

## Fatto quando
Tabella dei casi provata (o il motivo), misure in ARCHITETTURA, suite passate, push.
