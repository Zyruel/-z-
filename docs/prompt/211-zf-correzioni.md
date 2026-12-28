# 211 · [z]f: sei correzioni su rinomina, confronto e zip
Stato: pronto · Dopo: — · In parallelo con: 209 · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Le sei voci di [z]f qui sotto, in `docs/z-f/da-sistemare.md`, sono corrette e tolte dal file.

## Perché
Voci aperte al rilascio della 1.0.0-beta.17 (oltre 15 nel file).

## Da leggere
Le sei voci per intero in `docs/z-f/da-sistemare.md`; `app/z-f/shell.cpp` (`openWith`, `onShellMenu`), `app/z-f/app.cpp`
(`viewIndexOfName`), `app/z-f/compare.cpp` (`cmpDeepRun`, `cmpListingArrived`), `app/z-f/zip.cpp` (`zInflate`).

## Da fare
Con `/zw:fix`, una voce alla volta:
1. «Apri con» e gli altri comandi elencati chiedono `renameBlocks` prima di usare un percorso in rinomina;
2. «Rinomina» del menu completo di Windows su una voce sparita dà un avviso;
3. una voce chiesta per nome si trova anche con una lettera accentata in un'altra cassa;
4. nel confronto una cartella ferma in una sola chiamata ha l'anello;
5. entrando in una cartella lenta il calcolo di prima si ferma alla partenza;
6. l'estrazione di un blocco Deflate solo si ferma con Esc.

## Fuori dal compito
Le voci «Da decidere» del file e le prove che falliscono a volte.

## Fatto quando
Ogni voce ha il suo caso che falliva e ora passa, zero avvisi con MSVC e zig, `/controllo` sul codice toccato.
