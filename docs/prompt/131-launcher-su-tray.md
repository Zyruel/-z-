# 131 · Il launcher di [z]f usa l'icona del motore (`core/tray.cpp`)
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
L'icona del launcher di [z]f nell'area di notifica è disegnata e gestita da `core/tray.cpp`, non più
da codice suo; in `app/z-f/theme.h` non restano `ICON_RETRY_*` e `ICON_WAIT_MS`, che duplicano
`ui::TRAY_*`; il tempo e la memoria del processo dell'icona non sono peggiorati.

## Perché
Il 130 ha messo il modulo nel motore e l'ha provato solo nel programma minimo; il launcher di
[z]f (`launcher.cpp`) ha ancora il suo. Fatto come il 127 per il menu. Lascia una misura aperta: nel
programma minimo `d3d11.dll` non è a caricamento ritardato, e l'icona di [z]f (processo con la sola
icona, `--icona`) deve restare leggera (CLAUDE.md, principio 1).

## Da leggere
- `docs/z-f/ARCHITETTURA.md`: «Il launcher: l'icona e …» e «L'icona nell'area di notifica»
  (`core/tray.cpp`, D-029 e D-030 in `locale/decisioni.md`: due icone nella stessa app non si fanno).
- `core/tray.cpp`, `core/app-richiami.h` (`appTrayIcon`, `appTrayTip`, `appTrayClick`), `core/theme.h`
  (`TRAY_*`); `app/z-f/launcher.cpp`, `app/z-f/theme.h` (`ICON_RETRY_*`, `ICON_WAIT_MS`).
- `docs/core/DESIGN.md` §7 (icona nell'area di notifica); come fa il launcher col menu dopo il 127.

## Da fare
1. Unire `dev-core` e `dev` se sono avanti. Il launcher definisce `appTrayIcon`, `appTrayTip` e
   `appTrayClick` (il clic apre il menu a comparsa già in uso) e chiama `trayRun` (`--icona`) e
   `trayStart`/`trayStop` per l'icona delle finestre; toglie il suo codice dell'icona.
2. Misura prima e dopo: «icona del launcher: pronta» (21–26 ms dalla creazione del processo,
   `build\z-f-log.txt`), memoria del processo con la sola icona (`prove\memoria.ps1`), e se
   `d3d11.dll` si carica nel processo dell'icona (moduli del processo). Se si carica, `tray.cpp` o
   il launcher devono evitarlo (a caricamento ritardato o con un'altra via); se non si può,
   scriverlo e proporre, non tenerlo in silenzio.
3. Togliere `ICON_RETRY_*` e `ICON_WAIT_MS` da `app/z-f/theme.h` e usare `ui::TRAY_*`.
4. Prove (`/prova`, `prove\icona-prova.py`): l'icona compare, il clic e il tasto destro aprono il menu,
   `Chiudi` ferma l'icona, un secondo `--icona` esce, la chiusura di [z]f toglie l'icona.
5. Piccola, dal 124: in `app/z-f/main.cpp` il commento di `--aggiorna-da` dice «server locale», ora
   anche una cartella.
6. ARCHITETTURA (misure, tabella dei moduli), NOVITA (Ottimizzazioni), `prove/da-verificare.md`.

## Fuori dal compito
I cinque «nit» del 130 in `core/tray.cpp` (restano in `docs/prompt/README.md`: si correggono in
`dev-core`, non qui). Un'icona nuova per [z]t.

## Da chiedere a Zyruel
Niente: se `d3d11.dll` non si evita senza cambiare il modulo, si ferma e si chiede.

## Fatto quando
- `build.bat z-f dev` senza avvisi (MSVC e zig); `/controllo` sul codice toccato.
- Nel launcher non c'è più codice proprio dell'icona, e in `theme.h` non ci sono più le tre costanti.
- Tempo di «icona del launcher: pronta» e memoria del processo non peggiorati (numeri prima e dopo
  scritti in ARCHITETTURA), e scritto se `d3d11.dll` si carica.
