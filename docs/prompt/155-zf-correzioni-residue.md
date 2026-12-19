# 155 · Correzioni di [z]f: le voci sicure rimaste dal ciclo del 19/12
Stato: in corso · ramo dev-zf · Dopo: — (151–154 chiusi) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Sei voci di `da-sistemare.md` che non chiedono una scelta di Zyruel sono corrette e provate.

## Perché
Rilievi delle revisioni esterne dei prompt 148, 152 e 151 (19/12/2026) che le sessioni hanno scritto senza correggere.
Nessuna tocca il motore: restano fuori le voci con una scelta di Zyruel e quelle di `dev-core`.

## Da leggere
`docs/z-f/da-sistemare.md` (le voci qui sotto, in «Da correggere»), DESIGN §7 «Rettangolo» e §10,
`app/z-f/input.cpp` (`WM_LBUTTONDOWN`), `drag.cpp` (`dragRelease`), `app/z-f/compare.cpp`, `comparefs.cpp`.

## Da fare
Per ogni voce `/zw:fix`: prima il caso che fallisce (una prova con la finestra di prova o un programma di `prove\`),
poi la correzione.
1. `DD.deferRow` dopo una ricarica: tenere la voce (`A.view[r]`) e ritrovarla al rilascio con `viewIndexOf`, come
   `curBefore`. Caso: premere su `b.txt`, far arrivare da fuori un file ordinato prima, rilasciare.
2. `iconStop`: se `trayQuit` torna `false` e `trayFind` trova ancora la finestra, un avviso (DESIGN comune §7,
   «Avvisi»). Il caso con un processo elevato non si prova qui: si prova il ramo con `trayQuit` forzato a `false`
   in una prova, e si scrive che il caso vero resta in `prove\solo-zyruel.md`.
3. `cmpMerge`: il doppio ciclo quadratico sui nomi che differiscono solo per maiuscole o accenti diventa un
   ordinamento del gruppo per nome minuscolo; misurare prima e dopo con migliaia di nomi.
4. `cmpSnap`: la verifica a basso costo dell'ordine per nome in `cmpRun`, solo nelle build di sviluppo.
5. I dubbi (a) e (b) del controllo del 148: `g_cmpV` si svuota a confronto spento; `g_cmpThreads` diventa una
   costante se serve solo alla misura (e la misura la legge dalla costante).
6. `prove\confronto-prova.py`: le prove `gesti` e `gruppi` si fermano (`Ferma`) se la scala o la finestra non sono
   quelle delle coordinate; `porta_davanti` e `rotella_in` restano (toccano `finestre-prova.py`, comune con [z]t).
7. ARCHITETTURA, NOVITA (Correzioni), voci tolte da `da-sistemare.md`, zero avvisi MSVC e zig, `/controllo`,
   `/zw:close`.

## Fuori dal compito
Tutto ciò che è «Da decidere»; il motore (`dev-core`: `fileGet` e `netDown`, `saveFailLog`, `tableSlotNearest`);
l'estrazione da zip con Esc; la cartella vuota dopo Ctrl+Z; `cmpParallel` e `runSync` (servono un flag di
annullamento in `FileJob`: un prompt a parte); `Prova.davanti` (comune con [z]t).

## Fatto quando
Ogni voce è corretta e provata (prima e dopo) o scritta come non provabile qui; le voci sono tolte da `da-sistemare.md`.
