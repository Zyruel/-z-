# 137 · Trascinamenti con i tasti veri: Ctrl, Alt, Esc e da o verso Explorer
Stato: in corso · Dopo: — · In parallelo con: — (il 135 è chiuso) · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
La libreria `Prova` di `prove/finestre-prova.py` trascina con il mouse vero tenendo Ctrl, Alt o Maiusc e premendo Esc a metà, anche tra z-f-dev e una finestra di Explorer aperta dalla prova; le voci di `prove/solo-zyruel.md` che chiedono questi gesti le prova Claude, a PC libero.

## Perché
Una decina di voci («Annulla e ripeti», «Trascinamento», «Rettangolo di selezione», «Riquadri, fase 5») dicono «Claude non può tenere un tasto premuto mentre trascina». Non può farlo lo strumento dello schermo; `Prova` manda già tasti e mouse veri con `SendInput` (`/prova` §3, righe 242-257; `finestre-prova.py:275-299`). `PostMessage` invece non cambia `GetKeyState` (§4.2) e l'OLE vuole il mouse vero: per questi gesti si usa `Prova`, non `finestra-prova.py`. Il codice di [z]f non cambia.

## Da leggere
`/prova` §3 (la libreria `Prova`, `libero.ps1`, `davanti`, il mouse vero «a passi ravvicinati») e §4.2; `prove/finestre-prova.py` (in cima l'uso; `_key`, `tasto`, `_nostra_davanti`, `cattura`); le sezioni citate sopra di `prove/solo-zyruel.md`.

## Da fare
1. In `Prova`: `trascina(da, a, mod=(), passi=20, esc_a=None)`: tasti `mod` giù, pulsante giù, movimento a passi (l'OLE parte oltre la soglia di trascinamento), pulsante su, tasti su; con `esc_a` un Esc vero a quel passo, a pulsante premuto. I tasti si rilasciano sempre, anche dopo un errore (`try/finally`): un Ctrl rimasto giù tocca il PC di Zyruel.
2. `explorer(cartella)`: apre una finestra di Explorer sulla cartella di prova e dà la sua HWND (una `CabinetWClass` che prima non c'era); si chiude solo quella, con `WM_CLOSE`. Se al suo posto si apre un [z]f (con «[z]f al posto di Explorer» attivo), la prova si ferma: non è una finestra di prova.
3. Provare, con `cartella.sh` e due cartelle dentro: Ctrl+trascinamento in z-f-dev (copia, «Copiato in …»), Alt+trascinamento (collegamento), Ctrl+Z dopo ognuno (la copia e il `.lnk` nel Cestino); Esc a pulsante premuto (annulla, selezione e filtro restano); Explorer → z-f-dev e z-f-dev → Explorer (sposta sulla stessa unità) con Ctrl+Z; Ctrl+X in Explorer e Ctrl+V in z-f-dev, poi Ctrl+Z; un nome che c'è già (la finestra dei conflitti di Windows: foto con `cattura`, poi «Ignora» da tastiera).
4. Esiti in `prove/solo-zyruel.md`: la voce provata si toglie; se ne resta una parte, la parte provata tra parentesi. Un difetto va in `docs/z-f/da-sistemare.md`, senza correggerlo.

## Fuori dal compito
Desktop, browser e altre app come sorgente o bersaglio (sono di Zyruel); il codice di [z]f; [z]t.

## Da chiedere a Zyruel
Niente: serve solo il PC libero (`libero.ps1`; se Zyruel lo usa, ci si ferma e lo si dice).

## Fatto quando
- `trascina` con Ctrl copia, con Alt fa il collegamento e con Esc annulla, in z-f-dev, e dopo ogni prova `GetAsyncKeyState` dice Ctrl, Alt e Maiusc su.
- Almeno le voci del passo 3 hanno un esito scritto; nessuna finestra di Explorer aperta dalla prova resta aperta; dati di prova rimessi (`prove/dati-dev.sh`), z-f-dev chiuso per PID.
- La nota per `/prova` §3 (`trascina`, `explorer`) e §4.2 (la riga «Restano all'altro metodo il trascinamento di file») è nel resoconto: file, testo vecchio, testo nuovo.
