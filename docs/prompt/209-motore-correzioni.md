# 209 · Motore: cinque correzioni su animazioni, appunti e colonne
Stato: pronto · Dopo: — · In parallelo con: 211 · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Le cinque voci del motore qui sotto, in `docs/z-f/da-sistemare.md`, sono corrette e tolte dal file.

## Perché
Voci aperte al rilascio della 1.0.0-beta.17 (oltre 15 nel file).

## Da leggere
Le cinque voci per intero in `docs/z-f/da-sistemare.md`; `core/loop.cpp` (`render`), `core/table-rows.cpp`
(`tableFilterClipRestore`), `core/text.cpp` (`clipGetText`), `core/table-cols.cpp` (`tableColSetWidth`), `core/tooltip.cpp`
(`tableTipFilter`).

## Da fare
Con `/zw:fix`, una voce alla volta:
1. un'animazione continua non chiede frame se la finestra è ridotta o nascosta;
2. un Ctrl+X fallito non rimette il testo in un altro filtro;
3. un Ctrl+V che non apre gli appunti dà l'avviso;
4. «Clic per modificare il testo» sta nel motore e non nelle app;
5. allargando una colonna a finestra stretta non si salva meno della larghezza scelta prima.

## Fuori dal compito
Le app: si adattano unendo `dev-core` nei loro rami.

## Fatto quando
Ogni voce ha il suo caso che falliva e ora passa (`build.bat motore avvio` compreso), zero avvisi con MSVC e zig.
