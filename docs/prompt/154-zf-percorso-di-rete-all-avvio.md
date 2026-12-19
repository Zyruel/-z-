# 154 · [z]f: la finestra compare subito anche con un percorso di rete che non risponde
Stato: in corso · ramo dev-zf · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
`z-f-dev.exe --new-window \\192.0.2.1\prova` mostra la finestra in meno di 200 ms, non dopo 21 s.

## Perché
Voce di `da-sistemare.md` del prompt 140 (misurata tre volte, 21,1–21,5 s): contro i principi 3 e 6 di CLAUDE.md.
Causa dedotta dal codice, non misurata dentro la chiamata: `resolveStartArg` (`app/z-f/main.cpp`) chiede
`GetFileAttributesW` sull'argomento prima di creare la finestra, e su SMB aspetta il timeout.

## Da leggere
`app/z-f/main.cpp` (`resolveStartArg` e dove si usa il suo risultato), `prove\stabilita.py` (episodio «rete»),
`/prova` (misure di avvio, `--prova-avvio`), DESIGN §1.7.

## Da fare
1. Misurare dentro la chiamata (che sia davvero `GetFileAttributesW`): una riga di registro con i millisecondi, solo in dev.
2. Il caso prima, come prova ripetibile (l'episodio «rete» di `stabilita.py`, o uno script che misura il tempo alla finestra).
3. La finestra compare col percorso come arriva; la domanda «è un file da selezionare?» (`/select,`, un collegamento) si fa
   su un thread con `workStart`/`workPost` e la generazione, e se è un file la lista si apre sulla sua cartella con la voce
   selezionata a risposta arrivata. Casi da elencare prima: cartella locale (nessun ritardo in più, il contenuto visibile a
   64–80 ms), file locale, `/select,` su un file, percorso di rete che risponde, che non risponde, percorso che non esiste.
4. Misure di avvio invariate per l'avvio normale (`--prova-avvio`), voce in NOVITA (Correzioni) e ARCHITETTURA.

## Fuori dal compito
Il percorso di rete scritto in «Vai a» (voce non riprodotta), il tray, il resto di `main.cpp`.

## Fatto quando
Il tempo alla finestra con un indirizzo che non risponde è sotto i 200 ms (misurato, prima e dopo), l'avvio normale non
peggiora, la voce è tolta da `da-sistemare.md`.
