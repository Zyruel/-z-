# 197 · [z]f: con la rinomina nell'anteprima il nome non si perde in silenzio, e Ctrl+C copia dal nome

Stato: pronto · Dopo: 196 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
La rinomina rimasta aperta nell'anteprima ferma i comandi della finestra come quella della lista; se la sua lista cambia
sotto di lei lo dice un avviso; e senza testo selezionato nell'anteprima Ctrl+C è della casella del nome.

## Perché
Tre voci di `docs/z-f/da-sistemare.md`, «Da correggere» (dal 195 e dalla sua revisione), decise da Zyruel il 24/12/2026.

## Da leggere
- Le tre voci di `da-sistemare.md`; `docs/z-f/DESIGN.md` §8 («Durante una rinomina», «Confermare la rinomina»,
  «Rinomina rimasta aperta») e §7 («Avvisi»).
- `app/z-f/input.cpp`: `historyCmd`, in `onKey` il blocco `if (A.renaming)` e lo `switch` che segna `window`,
  `renameCommitAll`, `paneRenameHolds`; `tabs.cpp`: dove si toglie `A.renaming` cambiando scheda.
- `app/z-f/preview.cpp`: `pvPaneClear`, `pvPaneSet`, `onPreviewResult`, `previewTextKey`, `previewTextCopy`.
- `prove/filtro-casella-prova.py`, i blocchi sulla rinomina rimasta aperta.

## Da fare
1. `git merge dev`.
2. Con `/zw:fix`, prima i casi che falliscono in `filtro-casella-prova.py`.
3. **Comandi fermi:** con `PV.pane.renaming` e i tasti nella lista o nel suo filtro, i tasti di finestra (quelli che lo
   `switch` segna `window`, Ctrl+1…9 compresi) non fanno niente, come per la rinomina della lista; `historyCmd` guarda
   `PV.pane.renaming` senza chiedere dove sono i tasti. Le frecce e gli altri tasti della lista restano della lista.
   Controlla le altre strade che cambiano scheda o riquadro da tastiera.
4. **Avviso quando la casella sparisce:** se l'anteprima passa a un'altra cartella o a un file (`pvPaneSet` con `same`
   falso, `pvPaneClear`) con la rinomina aperta, l'anteprima cambia come oggi e un `notice` dice che il nome non è stato
   applicato (per esempio «Nome non applicato: l'anteprima è cambiata»). La stessa cartella riletta non avvisa (controlla
   che la casella resti, `listReload`). Guarda quali altri percorsi passano di lì (anteprima chiusa, scheda, riquadro):
   l'avviso è per la voce cambiata nella lista; ciò che è dubbio va in `da-sistemare.md`, «Da decidere».
5. **Ctrl+C:** in `previewTextKey`, con `A.renaming` e nessun testo selezionato (`pvTextHasSel`) il tasto non è suo e va
   alla casella; col testo selezionato copia il testo come oggi.
6. DESIGN §8 (nomina anche la rinomina dell'anteprima), ARCHITETTURA e NOVITA; togli le tre voci da `da-sistemare.md`.
7. Compila e prova: `cmd //c '.\build.bat z-f dev'` e `cmd //c '.\build_zig.bat z-f verifica'` senza avvisi, poi
   `filtro-casella-prova.py --finti` e `destinazione-vaia-prova.py` (la seconda con `dati-dev.sh salva|rimetti`).

## Fuori dal compito
`core/` (se serve una modifica al motore, nasce su `dev-core`: fermati e dillo); l'ordine per Destinazione (196); il
clic nella casella dell'anteprima con due rinomine aperte (resta com'è: deciso); `.claude/` (tempi e conteggi nuovi nel
resoconto).

## Fatto quando
- I casi nuovi falliscono senza le modifiche e passano con; quelli di prima passano.
- MSVC e zig senza avvisi; `/controllo` sui file toccati, ogni rilievo corretto o scritto.
- Le tre voci non sono più in `da-sistemare.md`.
