# 222 · [z]f: i rilievi della beta.18, il launcher sul motore nuovo, il confronto che scorre in fondo
Stato: pronto · Dopo: 221 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Le voci di codice di [z]f in `da-sistemare.md` sono corrette.

## Perché
Voci «`/code-review` e `/controllo` della 1.0.0-beta.18», «il launcher guarda lo stato interno» (215) e «nel confronto
Canc e Ctrl+Z portano le due liste in fondo» (216).

## Da leggere
Le tre voci, e per ognuna il codice che nomina.

## Da fare
1. `git merge dev`, poi `git merge dev-core` (221).
2. `launcherNoticeWait` usa la funzione del motore.
3. Rilievi: la riga di uno zip in `gotoExec` rifà la verifica se la cartella cambia nome; `devOpen`/`finalPathOf` senza
   doppioni se si può, e la riga «Misurato:» di `devListedInside`; per `dropProbe` e `CmpVisit` il testo per
   «Eccezioni scritte» di `/controllo` (*Proposta*: eccezione scritta, è solo nella build di prova).
4. Canc e Ctrl+Z nel confronto: prima il caso che fallisce (`confronto-prova.py gesti`), poi la causa. Si guarda anche
   senza confronto.
5. NOVITA: il confronto e l'icona del tipo nel menu del launcher; provare l'icona con un preferito-file finto cancellato.

## Fuori dal compito
Le suite (`prove/`), salvo i casi che servono qui: sono del 223.

## Fatto quando
Zero avvisi MSVC e zig; il caso del confronto falliva e passa; la foto del menu mostra l'icona; voci tolte.
