# 149 · Stabilità di [z]f: la notte di prova e il resoconto
Stato: in corso · ramo dev-zf · Dopo: — · In parallelo con: — · Esecuzione: — · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Il resoconto di una notte vera (circa 8 ore) di `prove\stabilita.py` su [z]f, con numeri: crescite nette di
memoria privata, handle, GDI, USER e thread, righe anomale del registro, crash; ogni cedimento è una voce di
`docs/z-f/da-sistemare.md`, senza correggerlo.

## Perché
È la seconda metà del 140 (chiuso): lo script è scritto e provato in versione breve (`--breve`), ma la notte
non è partita perché serve il PC acceso, collegato alla corrente e fermo, e Zyruel deve lasciarlo così. Il
140 teneva occupata la coda per questo; ora il lavoro di codice (145 in poi) può andare avanti di giorno.

## Da leggere
`/prova` §3 (la voce di `stabilita.py`: opzioni, cosa fa, cosa rifiuta), `prove/stabilita.py` (l'intestazione),
`docs/z-f/da-sistemare.md` (per non riscrivere voci già aperte), ARCHITETTURA "Misure e diagnostica" (il registro
dei crash in coda, 158; la finestra che compare subito con un indirizzo di rete che non risponde, 154: le due voci
del 19/12 che questo prompt citava, con la finestra dopo circa 21 s e con `z-f-crash.txt` che teneva solo
l'ultimo crash, sono chiuse e non sono più in `da-sistemare.md`).

## Da fare
1. Con Zyruel, prima di partire: il PC collegato alla corrente, nessun `z-f-dev` aperto, nessuna sessione che
   compili o provi in `z-f-dev` per tutta la notte (i dati in `%APPDATA%\z-f-dev` e il registro sono in comune).
   Per non fermare il lavoro di codice di giorno si può copiare `build\z-f-dev.exe` in una cartella a parte e
   lanciare con `--exe <copia>`: la build può così essere ricompilata senza toccare la prova (il registro è
   letto accanto all'exe, quindi la copia scrive il suo `z-f-log.txt`). La build si ricompila prima da `dev-zf`
   (`git merge dev`, poi `build.bat z-f dev`, zero avvisi): la notte deve provare il codice di oggi (confronto
   delle cartelle, scambio dell'exe, registro dei crash in coda), non quello del 19/12; il resoconto riporta il
   commit di `dev-zf` e l'ora della build.
2. `request_keep_awake` (strumento rimandato: caricarlo con ToolSearch) e `python -I -X utf8
   prove/stabilita.py` in background da `-z-\.claude\worktrees\z-f`; per fermarlo prima, il file
   `build\stabilita\STOP`. Non usare schermo né tastiera: lo script aspetta se qualcuno usa il PC.
3. Il mattino: leggere `build\stabilita\<data-ora>\resoconto.md`, `eventi.txt` e le copie `crash-*.txt` (dal 158 ognuna ha le sole
   voci nuove del registro in coda, con data e ora, PID e versione);
   giudicare le righe anomale una per una (messaggi lenti su WM_SIZE e WM_WINDOWPOSCHANGED da 35 a 93 ms già
   visti nelle prove brevi: sono un difetto o il normale?).
4. Una sottosezione «Stabilità (140)» in ARCHITETTURA, "Misure e diagnostica": data, build, durata, giri, crescite
   nette; le voci in `da-sistemare.md` per ogni crescita oltre il 10% (dal giro 10 al 100) e ogni riga anomala;
   `/prova` §6 con le righe normali nuove (`chiusura: WM_DESTROY`, `chiusura: resto di DestroyWindow`,
   `finestra chiusa: liberata`).
5. Rispondere per iscritto: lo schermo spento o bloccato impedisce le finestre nuove? Il PC è andato in
   stand-by? (non verificati: la prova breve è stata fatta col PC acceso e lo schermo acceso).

## Fuori dal compito
Le correzioni (ogni difetto trovato va in `da-sistemare.md`); il formato di `z-f-crash.txt` (deciso e fatto nel 158); [z]t.

## Deciso con Zyruel (18/12/2026)
- **Durata:** una notte, PC acceso e fermo. **Perdita:** privata, handle, GDI, USER o thread oltre il 10% dopo
  100 giri, dal valore del giro 10, a finestre chiuse. **GPU persa e crash forzato:** inclusi, solo su finestre
  `z-f-dev` avviate dallo script e chiuse per PID.

## Fatto quando
Il resoconto della notte esiste con data, build e durata (almeno 6 ore e 100 giri); ogni crescita netta e ogni
riga anomala ha la sua voce in `da-sistemare.md`; non restano finestre `z-f-dev` né la cartella
`stabilita-ciclo`; le due domande del punto 5 hanno una risposta scritta.
