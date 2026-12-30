# 224 · [z]t: la riga del processo finito se ne va anche da una vista filtrata, e `--scala` vale per la finestra
Stato: in corso · Dopo: 223 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zt, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Le due voci di [z]t in `da-sistemare.md` sono corrette.

## Perché
Voci «la riga grigia di un processo finito resta in una vista filtrata» (218) e «`--scala` non vale per la finestra
principale» (218, revisione).

## Da leggere
Le due voci; `app/z-t/procs.cpp` (l'ordine fermo mentre si usa la lista); `app/z-t/main.cpp` e `scaleInitial`; DESIGN
comune («Scala forzata») e DESIGN di [z]t §4.

## Da fare
1. `git merge dev` (il ramo è molto indietro; `finestra-prova.py` cambiato dal 223 arriva se è già su `dev`, altrimenti
   non serve).
2. Riga grigia: prima il caso che fallisce (`zt-blocco-prova.py` oggi la salta), poi la causa. Se è l'ordine fermo
   voluto dal DESIGN, non si cambia: si scrive una voce «Da decidere» con le opzioni.
3. `--scala`: `UI.scale` da `scaleInitial`; foto a 175% che lo mostra.

## Fuori dal compito
Il motore: una modifica a `core/` si scrive in `da-sistemare.md`. Le prove di [z]t usano solo processi e chiavi finte.

## Fatto quando
Zero avvisi MSVC e zig; i due casi provati; voci tolte.
