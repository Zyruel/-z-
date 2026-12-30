# 221 · Motore: un avviso ancora a schermo si chiede, e il menu ripiega sull'icona del tipo
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Un'app sa dal motore se un avviso a comparsa è ancora a schermo, e nel menu a comparsa un file con l'icona sua che non
esiste più mostra l'icona del tipo.

## Perché
`docs/z-f/da-sistemare.md`: «il launcher guarda lo stato interno dell'avviso a comparsa del motore» (215) e «Menu del
launcher: un preferito-file… senza icona» (prova 170; deciso da Zyruel il 30/12/2026).

## Da leggere
Le due voci; `core/popup.cpp` (`NoticeLock`, `g_noticeRunning`, `popupItemIcon`); `launcherNoticeWait` in
`app/z-f/launcher.cpp` (solo per sapere cosa serve: l'app non si tocca); `.claude/rules/motore.md`; DESIGN comune §7.

## Da fare
1. Una funzione del motore che dice se un avviso è ancora a schermo (o che lo aspetta), con quello che serve
   a `launcherNoticeWait`; si nomina in `.claude/rules/motore.md` (in una sessione figlia: testo nel resoconto).
2. `popupItemIcon`: se l'icona del file non si ha perché il file non c'è più, quella del tipo (`iconExt`), come la
   barra laterale. Nessuna lettura del disco sul thread dell'interfaccia.
3. DESIGN comune §7: il ripiego.

## Fuori dal compito
`app/`: l'uso nel launcher e NOVITA sono del 222.

## Fatto quando
`build.bat motore avvio` senza avvisi (MSVC e zig); la voce del menu è tolta da `da-sistemare.md` (quella del launcher
la toglie il 222).
