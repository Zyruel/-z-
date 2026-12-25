# 198 · [z]f: con la rinomina aperta il nome non si perde col mouse, e se si perde lo si sa

Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con la rinomina della lista rimasta aperta (nome non valido) nessun clic lascia la cartella; chiudendo l'anteprima, o
con la voce sparita da fuori, un avviso dice che il nome non è stato applicato.

## Perché
Tre voci di `docs/z-f/da-sistemare.md`, «Da correggere» (dal 197 e dalla sua revisione), decise da Zyruel il 25/12/2026.

## Da leggere
- Le tre voci; `docs/z-f/DESIGN.md` §8 («Confermare la rinomina», «Rinomina rimasta aperta», «L'anteprima cambia con
  la rinomina aperta») e §7 («Avvisi»).
- `app/z-f/input.cpp`: `renameCommitAll`, `paneRenameHolds` (il modello: dopo la conferma, se la casella è ancora
  aperta il clic non fa altro), `WM_LBUTTONDOWN`, `WM_MBUTTONDOWN`, il doppio clic, `linkOpen` in `WM_LBUTTONUP`.
- `tabs.cpp` `tabActivate`; `chrome.cpp` `chromeExec`; `options.cpp` `optionsOpen`; `goto.cpp` (`endRename(true)`).
- `preview.cpp`: `pvRenameLost`, `previewToggle`, `previewSync` (`A.prevW` a zero), `pvClear`; `panes.cpp`
  `paneClose`; `profiles.cpp` dove chiama `previewToggle`. `app.cpp` `listReload` (`renameEntry`).

## Da fare
1. `git merge dev`. Con `/zw:fix`, prima i casi che falliscono in `prove/filtro-casella-prova.py`.
2. **Clic fermi** (rinomina della lista rimasta aperta): ← → ↑, percorso e «Vai a», barra laterale, ⚙, schede, + e ×,
   clic centrale che apre una scheda, doppio clic su una cartella, destinazione di un collegamento, pulsante dei
   profili: non fanno niente, resta l'avviso del nome non valido (lo dà `endRename` dentro `renameCommitAll`). Ciò che
   non lascia la cartella (▯, ☆, intestazioni, gruppi, vista, pulsanti della finestra) resta com'è. Con un nome valido
   il clic conferma e agisce, come oggi. La rinomina rimasta aperta **nell'anteprima** resta com'è: il clic agisce e,
   se l'anteprima cambia, c'è l'avviso del 197.
3. **Anteprima chiusa col mouse** (◨, menu, opzioni, profilo, finestra ristretta, riquadro chiuso) con la sua rinomina
   aperta: «Nome non applicato: l'anteprima è chiusa», errore, in un riquadro che resta.
4. **Voce sparita** (`listReload` non ritrova `renameEntry`; lista e anteprima): «Nome non applicato: la voce non c'è
   più», errore. Una conferma o un annullo dell'utente non avvisano; una rilettura che ritrova la voce nemmeno.
5. DESIGN §8, ARCHITETTURA e NOVITA; togli le tre voci da `da-sistemare.md`.
6. Compila e prova: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi; poi
   `python -I -X utf8 prove/filtro-casella-prova.py --finti` (126 casi, circa 6 minuti) e
   `destinazione-vaia-prova.py` tra `prove/dati-dev.sh salva` e `rimetti` (56 casi, 12 minuti: in background).

## Fuori dal compito
`core/` (una modifica al motore nasce su `dev-core`: fermati e dillo); i comandi da tastiera (già fermi); il caso
«caricamento…» (resta com'è: deciso). Altre strade che perdono il nome senza dirlo (chiusura della finestra,
navigazione non chiesta con un clic): non correggerle, scrivile in `da-sistemare.md`, «Da decidere». `.claude/`.

## Fatto quando
- I casi nuovi falliscono senza le modifiche e passano con; quelli di prima passano.
- MSVC e zig senza avvisi; `/controllo` sui file toccati, ogni rilievo corretto o scritto.
- Le tre voci non sono più in `da-sistemare.md`.
