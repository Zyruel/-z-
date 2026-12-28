# 210 · Motore: le prove e le misure che non girano
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Le prove del programma minimo si lanciano con un comando solo, e `tabella-misura` e `grafico-misura` tornano a girare.

## Perché
Voci aperte di `docs/z-f/da-sistemare.md` al rilascio della 1.0.0-beta.17: senza `tabella-misura verifica` il confronto
«prima e dopo» della tabella non si può fare.

## Da leggere
Le quattro voci per intero in `docs/z-f/da-sistemare.md`; `prove\tabella-misura.cpp`, `prove\grafico-misura.cpp`,
`build.bat`, `/prova` (le prove del programma minimo).

## Da fare
1. `tabella-misura.exe verifica`: trovare la causa dell'errore di memoria e correggerla (`/zw:fix`);
2. `grafico-misura.cpp` compila di nuovo;
3. uno script in `prove\` lancia tutte le prove del programma minimo ed esce con 1 se una fallisce;
4. `prove\build-ambiente.py` rifà le prove delle protezioni di `build.bat`, con l'ambiente finto solo nel suo processo.

## Fuori dal compito
Cambiare il motore della tabella oltre ciò che la causa del punto 1 chiede.

## Fatto quando
I quattro comandi girano ed escono con 0, e le voci sono tolte dal file.
