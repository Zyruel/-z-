# 213 · A rinomina riuscita il nome nuovo vale subito, e ogni gesto fermato lo dice
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Dopo una rinomina riuscita nessun comando della finestra usa più il nome di prima, e un gesto fermato da una rinomina o
un Incolla scartato non restano senza un avviso.

## Perché
Regole decise da Zyruel il 28/12/2026 (`docs/z-f/DESIGN.md` §8, già scritte), dopo l'analisi chiesta da «al terzo prompt
sullo stesso tema». I difetti nascono tutti da uno stato: `onFsDone` toglie la rinomina da `running`, ma `Listing` tiene il
nome di prima fino alla rilettura (circa 62 ms in locale, secondi in rete). Non si aggiunge un controllo a ogni comando: si
toglie quello stato. Fuori da `rename.cpp` le domande `renameBlocks`/`renameInFlight` sono in una quarantina di righe.

## Da leggere
- DESIGN §8, da «La casella del nome è aperta solo finché ha i tasti» a «Un Incolla arrivato tardi».
- `rename.cpp` (la testa), `onFsDone`, `renameFollows`, `listSelectNow` e `pvSelectNow` (`fileops.cpp`), `listReload` e
  `selectAfterApply` (`app.cpp`), `Listing`, `buildKeys` e `buildLower` (`listing.cpp`), `onDirMoved` (`watch.cpp`).
- Le due voci in fondo a `docs/z-f/da-sistemare.md` («Rinomina finita…», «Gli avvisi decisi…»).

## Da fare
1. **Nome nuovo subito.** Una funzione sola, chiamata da `onFsDone` quando la rinomina riesce, per tutti i riquadri, le
   anteprime e le schede della finestra: la voce rinominata cambia nome (con minuscolo, chiave ed estensione: un nome più
   lungo si accoda a `names` e `lower`, che hanno gli stessi offset); una lista, una scheda o una lettura dentro la cartella
   rinominata cambia percorso (oggi solo `pendingPath` e `loadPath`). La riga non si sposta fino alla rilettura.
2. **Letture partite prima.** Una lettura cominciata prima della fine della rinomina può arrivare dopo col nome di prima
   (deduzione, da riprodurre): non lo riporta, e se ne chiede un'altra.
3. **Codice che cade.** Con la voce già rinominata si guarda se servono ancora, per la rinomina, `selectAfterRefresh`,
   `PV.selectAfter`, `renameFollows` e `ownRename` in `listReload`. Si toglie ciò che non serve; ciò che resta ha il motivo.
4. **Avviso per tutti.** Aprire (ogni strada dell'elenco in DESIGN), trascinare e «Confronta con…» passano da
   `renameRefuses`. Un solo avviso per gesto, non a ogni movimento del mouse; un avviso di errore già dato dallo stesso
   gesto resta. I dialoghi Apri e Salva tacciono. I commenti che dicono «tacciono» si aggiornano.
5. **Profilo.** `profileSave` si ferma con lo stesso avviso se una scheda da salvare è nella cartella che si rinomina,
   anche quando la rinomina è di un'altra finestra (`onProfGather`: lo stato è per thread).
6. **Incolla tardivo.** In `WM_APP_CLIPTEXT` lo scarto dovuto a `g_clipBoxGen` dà «Testo non incollato: la casella è
   cambiata» (*Proposta*). Non quando lo sostituisce una richiesta più recente, né sopra l'avviso di `clipTextNotice`.

## Fuori dal compito
Le altre finestre prendono il nome nuovo dalla loro rilettura (*Proposta*, da scrivere in DESIGN). Cronologia ← →, preferiti
e `recenti.txt` col nome di prima restano come sono: se danno fastidio, una voce in `da-sistemare.md`. Il motore (`core/`).

## Fatto quando
- Con `ZF_LETTURA_LENTA=3000`, subito dopo la rinomina, Ctrl+C, Copia percorso, Alt+Invio, Invio, Canc e F2 usano il nome
  nuovo, nella lista, nell'anteprima e in un altro riquadro; la prova fallisce sul codice di prima.
- Lo stesso con una lettura partita prima della rinomina, e aprendo una sottocartella della cartella rinominata altrove.
- Una rinomina fallita lascia il nome di prima; «A.txt» accanto ad «a.txt» non cambia nome.
- Ogni gesto dei punti 4–6 ha un caso che vede l'avviso; le due suite intere, una volta alla fine, senza falliti.
- La rinomina in WinSxS non allunga il messaggio sul thread dell'interfaccia (misurato, scritto in ARCHITETTURA).
