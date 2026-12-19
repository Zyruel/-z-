# 140 · Stabilità di [z]f: una sessione lunga con tutto insieme, senza perdite né cedimenti
Stato: in corso · ramo dev-zf · Dopo: — (il 113 e il 112 sono chiusi) · In parallelo con: 144 (stessa copia di lavoro, scelto da Zyruel il 19/12/2026) · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Un resoconto con numeri che dice se [z]f regge ore di uso: nessun crash, memoria, handle, GDI, USER e
thread che non crescono, nessuna riga anomala nel registro; ogni cedimento diventa una voce di
`da-sistemare.md`.

## Perché
Zyruel (18/12/2026), dopo il check-up 113, che misura solo i tempi: serve anche la stabilità. Le
prove che toccano pezzi di stabilità esistono ma separate (`prove\finestre-prova.py`: `giri`,
`scorri`, `persa`, `crash`, `bloccato`, `riavvio`; `dirsize-profondo.py`; `memoria.ps1`, 112) e durano
minuti; nessuna le ha fatte girare insieme e a lungo. In `build\z-f-crash.txt` c'è un solo crash
scritto (10/12, 0xC0000005 in z-f-dev); se ce ne sono stati altri e non sono scritti, non si sa
(da verificare: il file viene riscritto a ogni crash?).

## Da leggere
`docs/z-f/ARCHITETTURA.md`: "Misure e diagnostica" (compresa la tabella del 113, i riferimenti di
memoria a riposo), "GPU persa" e la sessione dopo un crash (`schede.txt`); `/prova` sezioni 3, 4.1, 6
(le voci normali del registro) e 7; le voci aperte di `da-sistemare.md` su crash e chiusura.

## Da fare
1. Un programma di ciclo, `prove\stabilita.py`, sopra `finestra-prova.py` (la classe `Prova`): in
   ogni giro apre e chiude finestre e schede, cambia vista, naviga, F5, Vai a, anteprima, ridimensiona,
   riduce e ripristina, cartella con molti file; ogni N giri una GPU persa (`ZF_GPU_PERSA`), una
   lettura lenta (`ZF_LETTURA_LENTA`) e un indirizzo che non risponde (`\\192.0.2.1`). Le cartelle di
   prova si fanno dentro `%LOCALAPPDATA%\Temp\z-f-prova` e si tolgono con `cartella.sh --via <nome>`
   (`/prova` §3, 19/12/2026): niente `rm -rf` a mano, che la guardia di zw blocca.
2. Ogni 5 minuti: memoria privata e working set, handle, thread (`memoria.ps1 -Csv`), GDI e USER
   (F12), righe nuove del registro non nell'elenco normale di `/prova` §6, `z-f-crash.txt`.
3. Una sola finestra principale a lungo, più cicli di avvio e chiusura (`giri`) e un crash forzato per
   PID (`crash`) con la ripresa: tutto solo su finestre `z-f-dev` avviate qui, chiuse per PID.
4. Il resoconto: tabella con durata, giri, crescite nette per grandezza e righe anomale; i cedimenti
   in `da-sistemare.md` senza correggerli; lo script resta in `prove\` e in `/prova` §3.

## Fuori dal compito
Le correzioni; [z]t; la rete SMB di prova (138, fatto: `prove\rete.ps1`; usarla qui sarebbe un'aggiunta a parte); le misure di
tempo (113).

## Deciso con Zyruel (18/12/2026)
Il motivo delle tre scelte non è stato detto: da chiedere.
- **Durata (Deciso):** una notte, con il PC acceso e fermo. Il lancio si fa quando Zyruel lo lascia
  così; la sessione tiene il PC sveglio (`request_keep_awake`) e non usa lo schermo.
  *Da verificare prima di partire:* `finestra-prova.py` (PrintWindow) con lo schermo spento o
  bloccato, e che il PC non vada in stand-by da solo.
- **Perdita (Deciso):** privata, handle, GDI, USER o thread in crescita oltre il 10% dopo 100
  giri (dal valore del giro 10, a finestre chiuse). Non scelta: segnalare ogni salita che non scende
  dopo la chiusura delle finestre (resta come lettura aggiuntiva nel resoconto, senza soglia).
- **GPU persa e crash forzato (Deciso):** inclusi, solo su finestre `z-f-dev` avviate dallo script,
  chiusi per PID; il crash forzato si prova con `finestre-prova.py crash`, che vuole nessun altro
  `z-f-dev` aperto.

## Fatto quando
- Il resoconto c'è, con data, build e durata; ogni crescita netta e ogni riga anomala ha la sua voce
  in `da-sistemare.md`; `prove\stabilita.py` gira da solo con `finestra-prova.py` e `z-f-dev` chiude
  tutto per PID, senza lasciare finestre né cartelle di prova.
