# 138 · Una rete di prova sul PC: condivisione SMB sul loopback
Stato: in corso · Dopo: — (il 136 è chiuso, dev-zf c4365ff) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
`prove\rete.ps1` crea, e toglie, una condivisione e un'unità di rete (`Z:`) sul PC stesso, e le voci `(lavoro)` che chiedono solo «un'unità di rete vera» si provano da Claude.

## Perché
`prove/solo-zyruel.md` ha 17 voci `(lavoro)`, in parte dedotte da Claude dal testo (lo dice il file). Oggi Claude usa `subst` e `\\192.0.2.1` che non risponde (`prove/rete-prova.sh`): né l'uno né l'altro è un'unità `DRIVE_REMOTE` vera.

## Da leggere
`prove/rete-prova.sh`; `/prova` (la parte sulla rete e sull'unità lenta); le voci `(lavoro)` di `prove/solo-zyruel.md`; `slowPath` e `driveKind` in `app/z-f/`.

## Da fare
1. Provare a mano che `net use Z: \\127.0.0.1\prova` (o `\\localhost\…`) dia `DRIVE_REMOTE` (`GetDriveTypeW`) e il nome della condivisione come in Explorer: Da verificare. La condivisione (`New-SmbShare`) vuole l'amministratore; `net use` invece si fa dal processo normale, perché un'unità collegata da un processo amministratore non si vede da quelli normali (Da verificare). Se non vale, fermarsi e dirlo.
2. `prove/rete.ps1 su|giu|cade|torna`: crea la cartella di prova, la condivisione e `Z:`; `cade` toglie la condivisione senza smontare `Z:` (la condivisione sparita, che dà un errore subito); `torna` la rimette; `giu` pulisce. La parte da amministratore la lancia Zyruel una volta (finestra di UAC), non Claude.
3. Provare le voci `(lavoro)` che chiedono solo un'unità di rete vera: nome dell'unità, «Disconnetti» nel menu, cartella di rete rinominata (anche solo nelle maiuscole), Ctrl+Z dopo Nuovo file e rinomina, giunzione su `Z:`.
4. Un server che non risponde (attese di secondi: «Vai a» con il server spento, preferito-file su una condivisione lenta, riquadro con la rete che cade) il loopback non lo dà: si prova, dove si può, con i percorsi UNC verso `\\192.0.2.1` di `prove/rete-prova.sh`, e le voci che vogliono un'unità collegata lenta restano `(lavoro)` con il motivo.

## Fuori dal compito
Un secondo PC o una macchina virtuale; il codice di [z]f (se una prova trova un difetto: `docs/z-f/da-sistemare.md`, senza correggerlo).

## Da chiedere a Zyruel
Il sì per l'amministratore (una finestra di UAC, che Claude non può accettare da sola).

## Fatto quando
- `rete.ps1 su` e `giu` lasciano il PC com'era (`net use`, `Get-SmbShare` vuoti, cartella tolta).
- Per ogni voce `(lavoro)` provata: esito scritto e voce tolta da `solo-zyruel.md`; per le altre, perché restano.
