# 170 · Prove a schermo col mouse vero: il programma minimo del motore e la memoria
Stato: pronto · Dopo: — (il 169 è chiuso, 21/12/2026: lo schermo è uno, un blocco per volta) · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: dev, nella cartella principale

## Obiettivo
Le voci di `prove\da-verificare.md` che si fanno con `build\motore-minimo.exe` (avviso a comparsa, menu con la ricerca, icona, barra laterale con ⚙) e le due misure di memoria sono provate o restano con scritto cosa manca.

## Perché
Stesso motivo del 169: un blocco solo per volta, lo schermo è uno. Dopo il 169 perché i due non possono girare insieme.

## Da leggere
- `/prove-schermo` e `/prova` §3–§4; `docs/core/ARCHITETTURA.md` o la parte del motore in `docs/z-f/ARCHITETTURA.md` («avviso», «Il launcher»).
- `prove/da-verificare.md`, le sezioni sotto.

## Da fare
**Fatte il 21/12/2026 (sessione del 170, esiti in `prove\da-verificare.md`):** 1 (avviso), 2 (⚙ e barra alta), 3 (Alt+0200; resta la voce con due lingue), 6 (memoria 10 minuti). Lo strumento è `prove\motore-mouse.py` (`SendInput`, `finestre`, `attiva`, `clicdue`, `altnum`).

**Restano, con `/prove-schermo`, a PC fermo:**
4. «Il motore: l'icona nell'area di notifica (130)»: il tasto destro sull'icona vera, l'icona che sparisce alla chiusura. **Attenzione (21/12):** `motore-minimo.exe --icona` mette l'icona nell'area; un tasto destro su un'icona presa a caso (la quadrata grigia accanto a «^») ha aperto il menu «Hide/Show · Exit» di OpenHardwareMonitor, che gira come amministratore: finché quel menu è aperto, `SendInput` e `SetCursorPos` dal nostro processo sono bloccati (UIPI) e non si chiude con Esc. Prima di cliccare si identifica l'icona nostra (confronto di due foto della barra con e senza `--icona`, o `ToolTip` al passaggio del mouse) e non si clicca mai un'icona che non è nostra. Il menu di OpenHardwareMonitor va chiuso da Zyruel con un clic fuori (se è ancora aperto).
5. «Il launcher nel menu a comparsa (127)»: il carattere scelto a mano (`dimensione=16` in `impostazioni.txt` di `z-f-dev`: oggi vale 13, rimetterlo a 13), la memoria del processo solo menu (`z-f-dev.exe --menu=300,300`, si chiude da sé appena perde il fuoco: serve una finestra nostra davanti che non lo faccia perdere, e `prove\memoria.ps1` subito).

## Fuori dal compito
- Riavviare Explorer e il secondo schermo (la barra di Zyruel): restano a lui.
- Un difetto trovato: in `da-sistemare.md`, senza correggerlo.

## Fatto quando
- Resoconto per voce come nel 169; il PC com'era (finestre di prova chiuse per PID, dati rimessi).
