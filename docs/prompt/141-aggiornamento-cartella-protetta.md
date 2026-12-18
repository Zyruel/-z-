# 141 · L'aggiornamento si installa anche con l'exe in una cartella protetta (Program Files)
Stato: bozza · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Con l'exe in una cartella dove l'utente non scrive (`C:\Program Files\…`), il pulsante della versione nelle opzioni installa la versione nuova (con il consenso di amministratore di Windows, se serve) invece di aprire la pagina della Release.

## Perché
Il 18/12/2026, all'uscita della 1.0.0-beta.15, la copia di Zyruel in `C:\Program Files\Zyruel\[z]f.exe` (spostata lì apposta) mostrava «Scarica [z]f 1.0.0-beta.15», e ogni clic apriva il changelog. Verificato: in quella cartella gli utenti hanno solo lettura (una scrittura dà «Accesso negato»), e accanto all'exe non c'era `z-f-log.txt`. Il 12/12 la stessa copia, sul Desktop, si era aggiornata da sola (registro: «aggiornamento: download», stato 3). Lanciato come amministratore, [z]f si è aggiornato da solo (registro in Program Files, 18/12 22:54: stato 3). Deduzione: `updRun` (`core/update.cpp`) scarica e verifica l'exe, ma `writeWhole(exe + ".nuovo")` fallisce; lo stato resta `UP_MANUAL` («la cartella di [z]f non è scrivibile»), e `updAction` (`app/z-f/options.cpp`) apre la pagina (`shellOpenStart(page)`). Lo stesso succederebbe a [z]t, che usa lo stesso `core/update.cpp`.

## Da leggere
`core/update.cpp`: commento in cima, `updRun` (da «j->st = UP_MANUAL» allo scambio con due `MoveFileExW`), `oldExeName`, `onUpdate`, `updCleanRun` (cancella `*.old*.exe` e `.nuovo` dopo l'avvio), `updMenuLabel`, `restartLaunch`. `app/z-f/options.cpp` `updAction`; `app/z-f/main.cpp` dalla riga 561 (gli argomenti `--icona`, `--menu=`, `--aggiorna-da=`). `docs/z-f/DESIGN.md` §7 «Versione e aggiornamento»; DESIGN comune §1.7 (le finestre di Windows chieste dall'utente sono ammesse). Le prove: `prove\aggiornamento-cartella.py` (programma minimo, sorgente in una cartella, casi letti dal registro) e `prove\aggiornamenti-prova.py`.

## Da fare
1. `git merge dev` all'inizio (`dev-core` non ha le ultime unioni di `dev`).
2. Con `/zw:decide`, prima del codice, la strada (le domande sotto). Costi da dire: un processo in più solo al clic, la richiesta UAC (il consenso di amministratore di Windows), che cosa cambia nell'avvio delle app.
3. Lo stato nuovo, distinto da `UP_MANUAL`: «exe pronto e verificato, ma la cartella non è scrivibile». L'exe resta in una cartella scrivibile, per esempio `%TEMP%` (da verificare: un volume diverso dall'exe vuole `MOVEFILE_COPY_ALLOWED`). L'etichetta in `updMenuLabel` e l'avviso in `onUpdate` dicono che servono i diritti; il clic in `updAction` fa lo scambio con i diritti e poi riavvia come `UP_READY` (`updRestartAll`). Mai una richiesta UAC senza un clic: il controllo automatico si ferma allo stato nuovo.
4. La copia di prima (`[z]f.old.exe`) in una cartella protetta non la cancella `updCleanRun`, che gira senza diritti (Deduzione): o lo scambio la sposta fuori, in una cartella scrivibile dello stesso volume (un exe in uso si può rinominare, non cancellare), o va scritto perché resta.
5. `UP_MANUAL` resta per gli altri casi («la Release non ha l'exe firmato»…). Il suo clic: da decidere se continuare ad aprire la pagina o scaricare l'exe verificato e mostrarlo.
6. Prove: in `prove\aggiornamento-cartella.py` un caso «cartella protetta», con la cartella del caso resa non scrivibile da `icacls` senza diritti di amministratore. Da verificare che si possa: è una cartella dello scratchpad, non di sistema. Il caso controlla che lo stato sia quello nuovo e che l'exe sia ancora il vecchio. La richiesta UAC vera non la accetta Claude: va in `prove\solo-zyruel.md` (Zyruel con la copia in Program Files, alla prossima versione).
7. Build: `cmd //c '.\build.bat motore avvio'` (MSVC e zig senza avvisi); `/controllo` sul codice di questo prompt. Documenti: commento in cima a `core/update.cpp`, `docs/z-f/ARCHITETTURA.md` (aggiornamento), DESIGN §7 «Versione e aggiornamento» (etichetta e clic del caso nuovo), NOVITA nella sezione della versione in corso.

## Fuori dal compito
Installare [z]f in Program Files o cambiare dove sta l'exe: la cartella la sceglie l'utente. Il resto dell'aggiornamento (sorgenti, firma, canali). Se la strada scelta vuole un argomento nuovo nel `main.cpp` di [z]f, quella parte è un secondo prompt su `dev-zf`, dopo questo.

## Da chiedere a Zyruel
- La strada dello scambio con i diritti: **(a)** l'exe nuovo, già verificato, lanciato con la richiesta UAC e un argomento suo («installa al posto di …», poi esce), che vuole un argomento nell'avvio di ogni app; **(b)** un `cmd` o un `powershell` con la richiesta UAC e i due spostamenti, nascosto, senza codice nell'avvio delle app; **(c)** niente UAC: il clic scarica l'exe in Download e lo mostra in [z]f, con un avviso che dice come sostituirlo.
- Il clic di `UP_MANUAL` negli altri casi (passo 5).

## Fatto quando
Il caso «cartella protetta» della prova dà lo stato nuovo senza toccare l'exe, e i casi di prima passano ancora. Le tre strade e la scelta di Zyruel sono scritte. Zero avvisi con MSVC e zig. La prova con la richiesta UAC vera è in `prove\solo-zyruel.md`. Documenti aggiornati.
