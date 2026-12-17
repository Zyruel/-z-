# 118 · Motore: una scrittura dei file dei dati non riuscita va nel registro
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Quando `saveThread` non riesce a scrivere un file dei dati (`impostazioni.txt`, o uno che l'app
salva con `saveDataAsync`), il registro dei rallentamenti lo dice, con il nome del file e il codice
d'errore di Windows.

## Perché
Issue 24 (D-026). Oggi `saveThread` (`core/settings.cpp`) toglie il temporaneo e tace: un disco
pieno, un antivirus che tiene aperto il file o una rinomina che fallisce anche dopo `SAVE_TRIES`
tentativi non lasciano traccia, e l'utente scopre al prossimo avvio che un'impostazione non c'è. È
l'unico punto in cui una scrittura si perde in silenzio, per ogni app.

## Da leggere
`core/settings.cpp` (`saveThread`: l'`ok` falso alla riga della creazione/scrittura e quello della
rinomina; `if (fp.empty()) continue;` salta senza dire niente; `saveFlush`), `core/base.h`
(`hitchLog`: il nome oltre 22 caratteri allarga la colonna, non si taglia).

## Da fare
1. Dove `ok` diventa falso, il codice di `GetLastError()` preso subito, prima di `CloseHandle` e
   `DeleteFileW`; una scrittura corta senza errore dà codice 0.
2. Una riga del registro per file non scritto: il nome nel testo («impostazioni.txt non scritto»),
   il codice nel campo numerico. Anche `zfDataPath` vuoto (oggi `continue` muto) ha la sua riga.
3. `MergeWrite` che decide di non scrivere (`write` falso) non è un errore: niente riga.
4. All'uscita la riga deve arrivare prima della fine del processo: `saveFlush` e poi `logFlush`
   (in [z]f `input.cpp`, `main.cpp`); controllare che [z]t faccia lo stesso e dirlo nel resoconto.

## Fuori dal compito
Un avviso all'utente (`notice`): da un thread di scrittura non si tocca la finestra.

## Da chiedere a Zyruel
Nessuna scelta nota.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi.
- Nel programma minimo, con `impostazioni.txt` in sola lettura (la rinomina è rifiutata dopo 5
  tentativi da 20 ms) un salvataggio lascia nel registro la riga con nome e codice; uno riuscito non
  scrive niente. NOVITA, voce in Correzioni.
