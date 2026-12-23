# 183 · [z]f: le prove della casella del filtro durano meno, a parità di casi
Stato: in sospeso (manca la riga di /prova) · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Mentre si corregge si lancia un solo caso in pochi secondi, e la prova intera dura meno senza perdere casi né
diventare instabile.

## Perché
Zyruel, il 23/12/2026: le prove sono sempre più lente. Misurato sulle trascrizioni: le prove precedenti durano
di solito 20–55 s, le due della casella del filtro (prompt 177 e 178) 2,5–3,5 minuti, e a ogni correzione si
rilanciano intere (10 lanci, 16 minuti, in una sola correzione). Nel lancio cronometrato di quella di [z]t:
208 s, di cui 206 di attese fisse; `lontano()` 68 s (114 volte), l'attesa di 450 ms prima di ogni foto 47 s
(105 volte), il resto dopo tasti, clic e testo. La prova di [z]f ha la stessa struttura, non cronometrata.

## Da leggere
`prove/filtro-casella-prova.py`; in `prove/finestra-prova.py` la funzione `cattura`; la voce della prova in
`/prova` (`.claude/skills/prova/SKILL.md`).

## Da fare
1. Prima di cambiare: durata, attese per funzione (`time.sleep` avvolta da fuori, sommata per chiamante) ed
   esiti caso per caso.
2. `--caso <testo>` (ripetibile): solo i blocchi con un caso il cui nome lo contiene. I casi oggi si passano lo
   stato: ogni blocco riparte da `vuota()`. Senza l'opzione, stesso ordine e stessi esiti. Il riepilogo di un
   lancio parziale dice «N casi su M».
3. `lontano()` aspetta solo il tempo che manca dall'ultimo clic mandato (doppio clic di Windows più 0,1 s). Se
   un caso ne aveva bisogno per altro, lì resta l'attesa intera, con il perché.
4. In `finestra-prova.py` una funzione nuova (per esempio `cattura_ferma`): foto ogni 30–50 ms finché due di
   fila sono uguali, mai oltre i 450 ms di oggi. La usa `vedi` per i casi che aspettano un cambiamento. I casi
   «non deve cambiare niente» tengono l'attesa fissa: un risultato in ritardo li farebbe passare a torto.
   `cattura` resta com'è per gli altri script.

## Fuori dal compito
Il segnale «ho finito di disegnare» dall'app in modalità di prova (tocca il motore): si propone solo se dopo
questo la prova dura ancora più di un minuto, con la misura. Lanci in parallelo. Gli altri script di prova.

## Fatto quando
- Stessi casi di prima; 5 lanci interi di fila senza un caso fallito (oggi un caso è fallito una volta in 4 lanci:
  «anteprima: la casella, la lista principale ferma»; se ricompare si trova la causa).
- La durata prima e dopo è nel resoconto, e la riga della prova in `/prova` dice `--caso`.
- Almeno due casi di correzioni (AltGr, incolla sotto il menu) falliscono ancora contro un exe senza la
  correzione (`--exe`, o la copia finta di `--finti`).
