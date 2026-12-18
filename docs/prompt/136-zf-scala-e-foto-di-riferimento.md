# 136 · [z]f usa `--scala` e le foto di riferimento
Stato: pronto · Dopo: — (il 135 è chiuso, dev-core f17756a; il 137 è chiuso, dev-zf 9156b6a) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
`prove\dev.bat` accetta `--scala=<n>`, e `prove\riferimento.py` confronta una foto della finestra con una di riferimento: un cambio di aspetto a 100%, 175% o 200% si vede in un confronto e non a occhio.

## Perché
Oggi Claude guarda ogni screenshot da solo e non c'è una foto di riferimento in `prove/` (Verificato dall'elenco dei file, non ne ho aperti dentro). Con il 135 le 21 voci «a 175%» di `prove/solo-zyruel.md` diventano prove di Claude: troncamenti, allineamenti e angoli sono misurabili; resta a Zyruel il «mi piace».

## Da leggere
`docs/prompt/135-motore-scala-forzata.md` (e che sia chiuso e committato: Da verificare, `git log dev-core`); `app/z-f/main.cpp:327` e `app/z-f/launcher.cpp:283` (due copie di `A.scale = GetDpiForWindow…`); `prove/finestra-prova.py` (`foto`, `--ritaglio`, `--scala`: l'intestazione del file elenca i comandi); `/prova` §4.1 e §4.2.

## Da fare
1. `git merge dev-core`, poi `app/z-f/main.cpp:327` e `app/z-f/launcher.cpp:283` passano a `scaleInitial(hwnd)` e `main.cpp:643` (`g_sysScale`) a `scaleSystem()` del 135, solo con `ZF_DEV` (in `z-f.exe` l'opzione non c'è: proposta di Claude). Un'opzione `--` apre già un processo a sé (`main.cpp:583`): la scala forzata vale per tutto quel processo.
2. Una foto è uguale solo se lo è ciò che mostra. `prove/cartella.sh` scrive i file con l'ora del momento e `grande.bin` con byte casuali (righe 69 e 78): un'opzione `--fissa` mette a tutti la stessa data (`touch -d`) e a `grande.bin` byte fissi. La foto si fa con il mouse lontano (`prove/sposta.ps1`), ad animazioni finite (`--attesa`), senza cursore del testo; vale per la scheda video su cui è stata fatta (con `prove\warp.bat` è un'altra serie).
3. `prove/riferimento.py` (solo libreria standard: Pillow con `python -I` non si carica, `/prova` §4.1): `salva <pid> <nome> [--ritaglio x y w h]` fa la foto e la mette in `prove/riferimento/<scala>/<nome>.png`; `confronta <pid> <nome>` fa la foto, la confronta con quella salvata e dice quanti pixel sono diversi, il rettangolo che li contiene, e scrive una foto delle differenze. Soglia: 0 pixel diversi per il testo e le linee (la proposta di Claude, da confermare dopo le prime prove).
4. Le foto di riferimento stanno nel repository solo se piccole (ritagli, non finestre intere): Da chiedere. Tre scale: 1,0, 1,75, 2,0.
5. Provare: una cartella con `cartella.sh <nome> --fissa`, tre foto a 1,75 (barra laterale, intestazione della tabella, pannello delle opzioni), `confronta` a zero anche con la cartella rifatta e z-f-dev riaperto; cambiare un colore in `theme.h` e vedere il confronto fallire; rimetterlo.
6. Su una voce vera della «Passata a 175%» (la prima con testo troncato: il pannello delle opzioni): verificarla con le foto e scrivere l'esito; ciò che resta di giudizio va in `prove/solo-zyruel.md`.
7. La nota per `/prova` (nuova sezione 4.4 «Foto di riferimento», e la riga sul 175%) va nel resoconto, come nel 135.

## Fuori dal compito
Le altre voci della passata (le fa una sessione `/prove-schermo` dopo questo); [z]t; i trascinamenti (137).

## Da chiedere a Zyruel
Le foto di riferimento in git (peso) o solo in `build\`; la soglia di differenza.

## Fatto quando
- `build.bat z-f dev` senza avvisi con MSVC e con zig.
- `prove\dev.bat --scala=1.75` apre z-f-dev a 1,75: `finestra-prova.py foto` ha il testo della misura giusta.
- `riferimento.py confronta` dà 0 pixel diversi su tre foto, anche dopo aver rifatto la cartella e riaperto z-f-dev, e un numero > 0 con il colore cambiato (provato, poi rimesso). Se due foto della stessa cosa non vengono mai uguali, ci si ferma e si scrive perché.
- `/controllo` sui file cambiati: nessuna segnalazione grave.
