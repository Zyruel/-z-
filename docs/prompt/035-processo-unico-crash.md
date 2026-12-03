# 035 · Processo unico, fase 4: dopo un crash si riaprono tutte le finestre
Stato: pronto · Dopo: 034 · In parallelo con: —

## Obiettivo
Le schede di tutte le finestre si salvano mentre si lavora, e dopo un crash [z]f riapre tutte le
finestre con le loro schede, anche senza l'opzione delle schede salvate.

## Perché
DESIGN §10, "Un crash" (Deciso da Zyruel il 3/12): con un processo solo un crash chiude tutte le
finestre insieme. Il formato con più finestre serve anche ai profili (037).

## Da leggere
- `docs/DESIGN.md` §10; `docs/ARCHITETTURA.md`, "Schede" (`schede.txt`, `tabsSerialize`,
  `tabsRestore`) e la parte sui file di [z]f.
- `src/tabs.cpp`, `src/settings.cpp` (`saveDataAsync`, `saveFlush`).

## Da fare
1. Un formato per più finestre (ognuna con le schede, l'anteprima e, se serve a 037, posizione e
   misure), compatibile con il `schede.txt` di oggi.
2. Salvare a ogni cambio di schede (con `saveDataAsync`, mai dal thread UI sul disco), senza
   scrivere più spesso del necessario: misurare quante scritture in una sessione di prova.
3. Riconoscere un'uscita non pulita (per esempio un segno scritto all'avvio e tolto alla chiusura)
   e riaprire tutte le finestre; un avviso con `notice()` dice cosa è successo.
4. Prova: chiudere il processo di prova di forza (per PID, `prove\dev.bat`) con due finestre e
   riaprirlo.

## Fuori dal compito
I profili (037). Nessuna finestra di dialogo (CLAUDE.md, principio 6).

## Da chiedere a Zyruel
Il testo dell'avviso dopo il crash, se la sessione ne propone più d'uno.

## Fatto quando
- Zero avvisi con MSVC e zig; dopo una chiusura forzata tornano tutte le finestre con le schede.
- DESIGN §7 e ARCHITETTURA descrivono il salvataggio e la riapertura.
