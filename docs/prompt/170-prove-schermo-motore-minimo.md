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
`build.bat motore` poi, con `/prove-schermo`, **a PC fermo**, nell'ordine:
1. «Il motore: l'avviso a comparsa (prompt 126)»: riga accesa sotto il mouse, clic e doppio clic veri, il fuoco con il Blocco note davanti (chiuso per PID), cinque o sei avvisi di fila.
2. «⚙ in fondo alla barra laterale e la banda»: Ctrl+B con il mouse su ⚙, una barra più alta della finestra.
3. «Il motore: correzioni prima della 1.0.0-beta.15»: Alt+0200 col tastierino (`SendInput` con i tasti del tastierino), se la tastiera lo permette.
4. «Il motore: l'icona nell'area di notifica (130)»: il tasto destro sull'icona vera, l'icona che sparisce alla chiusura. Se l'icona sta nell'area nascosta e il fuoco finisce su un'altra app (successo il 21/12), si ferma e si scrive.
5. «Il launcher nel menu a comparsa (127)»: il carattere scelto a mano (`dimensione=16` in `impostazioni.txt` di `z-f-dev`, poi rimesso), la memoria del processo solo menu (`prove\memoria.ps1`).
6. «La memoria e la CPU a riposo (112)»: `prove\memoria.ps1 -Ids <pid> -Every 1 -For 600`, [z]f ridotto a icona e anteprima chiusa, 10 minuti.

## Fuori dal compito
- Riavviare Explorer e il secondo schermo (la barra di Zyruel): restano a lui.
- Un difetto trovato: in `da-sistemare.md`, senza correggerlo.

## Fatto quando
- Resoconto per voce come nel 169; il PC com'era (finestre di prova chiuse per PID, dati rimessi).
