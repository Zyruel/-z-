# 138 · Una rete di prova sul PC: condivisione SMB sul loopback
Stato: pronto · Dopo: — (il 136 è chiuso, dev-zf c4365ff) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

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

## Già verificato (18/12/2026, sessione che ha aperto il prompt e si è fermata: Zyruel non era al PC)
- Il passo 1 vale **senza amministratore**: `net use Z: \\127.0.0.1\C$` dal processo normale ha dato `GetDriveTypeW` = 4 (`DRIVE_REMOTE`) e `WNetGetConnectionW` = `\\127.0.0.1\C$`; `Z:` tolta con `net use Z: /delete` (il PC è com'era). Quindi la parte `net use` si fa da Claude senza UAC, e la condivisione amministrativa `C$` basta per le voci che non chiedono di toglierla (nome dell'unità, «Disconnetti», rinomina, Ctrl+Z, giunzione).
- `Get-SmbShare` si legge senza amministratore; `New-SmbShare`/`Remove-SmbShare` (quindi `cade`/`torna`) no: restano da fare con Zyruel al PC, scelta aperta sul modo (un UAC a comando, consigliato, o solo `C$` senza `cade`/`torna`). Sconsigliata un'attività pianificata con privilegi alti: lascia un modo permanente di eseguire comandi da amministratore.

## Passo 3, parte senza UAC (18/12/2026, stessa sessione, su `Z:` → `\\127.0.0.1\C$`, z-f-dev a 96 DPI, `finestra-prova.py`)
Provato e tolto da `prove/solo-zyruel.md` (modifiche nel worktree `dev-zf`, non committate):
- nome dell'unità: `C$ (Z:)` (voluto: `netLabel` toglie il server, che sta nel tooltip; Explorer dice `C$ (\\127.0.0.1) (Z:)`); il tooltip col server non si prova con i messaggi;
- «Disconnetti» da solo tra separatori, prima di Proprietà, nel menu della riga dell'unità; il clic toglie `Z:` dalla barra laterale e porta la finestra a Questo PC con l'avviso, senza blocchi;
- cartella su `Z:` rinominata solo nelle maiuscole (`cmd /c ren`, `Rename-Item` e `Directory.Move` la rifiutano): resta su `Z:\…`, senza avviso;
- Ctrl+Z (dalla voce di menu, Ctrl non si manda) dopo Nuovo file e dopo una rinomina: file tolto e rinomina annullata, avviso, nessuna finestra;
- giunzione aperta e rinominata da `Z:`: segue il nome nuovo con la destinazione altrove; con la destinazione accanto alla giunzione va alla destinazione (anche in locale): **difetto**, in `docs/z-f/da-sistemare.md`, non corretto.

Restano `(lavoro)`: il tooltip col server; «Connetti»/«Ricollega…» (dialoghi di Windows); il glifo rosso e «Disconnetti» nel suo menu (server che non risponde); tutto il passo 4 (attese di secondi, rete che cade e torna) e `cade`/`torna`, che vogliono `New-SmbShare` (UAC).

## Fuori dal compito
Un secondo PC o una macchina virtuale; il codice di [z]f (se una prova trova un difetto: `docs/z-f/da-sistemare.md`, senza correggerlo).

## Da chiedere a Zyruel
Il sì per l'amministratore (una finestra di UAC, che Claude non può accettare da sola).

## Fatto quando
- `rete.ps1 su` e `giu` lasciano il PC com'era (`net use`, `Get-SmbShare` vuoti, cartella tolta).
- Per ogni voce `(lavoro)` provata: esito scritto e voce tolta da `solo-zyruel.md`; per le altre, perché restano.
