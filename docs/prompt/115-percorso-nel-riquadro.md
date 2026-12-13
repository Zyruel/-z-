# 115 · La riga del percorso dentro il riquadro: la barra laterale sale fino alla barra del titolo
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con la barra laterale visibile, la riga del percorso del primo riquadro comincia al bordo destro
della barra laterale, come la lista; la barra laterale va dalla barra del titolo al fondo.

## Perché
Scelta di Zyruel (13/12/2026): la barra del "Vai a" "dovrebbe essere dentro la scheda e liberare
completamente il pannello sinistro" (screenshot: la riga del percorso passa sopra "Preferiti").
Oggi la riga del percorso del primo riquadro comincia al bordo della finestra
(`panes.cpp`, `panesLayout`: `rowX0 = firstPane ? 0 : paneX`, la stessa per la fila di schede e
per la riga del percorso) e la barra laterale comincia sotto le due righe (`app.cpp`, `layout`:
`sidebarLayout(A.tabH + A.topH, …)`). Cambia una regola scritta: DESIGN §7 "Riquadri",
"Composizione": "la barra laterale è una, a sinistra, sotto le righe in alto".

## Da leggere
- `docs/z-f/DESIGN.md` §7 "Composizione della finestra" (i due schemi), "Riquadri", "Barra del
  titolo", "Barra laterale"; `docs/z-f/idee.md`, "Schede del primo riquadro allineate".
- I punti che usano `rowX0` (13/12: `app.cpp`, `chrome.cpp`, `drag.cpp`, `input.cpp`, `menu.cpp`,
  `panes.cpp`, `render.cpp`, `tabdrag.cpp`, `tabs.cpp`): quali valgono per la fila di schede
  (resta da 0) e quali per la riga del percorso (`onPathBar`, i pulsanti ← → ↑ in `chrome.cpp`,
  il disegno in `render.cpp`, il ritaglio e il riquadro sotto il mouse in `panes.cpp`, che prende
  `x >= rowX0 && y < bodyY`).

## Da fare
1. Separare l'inizio della fila di schede da quello della riga del percorso; la seconda a `paneX`.
2. `sidebarLayout` da sotto la barra del titolo; la sua riga di bordo in alto, se serve, secondo
   il DESIGN della barra laterale.
3. Controllare quello che sta sotto la riga del percorso: "Vai a", pannello F12, menu del
   percorso, trascinamento sui segmenti, il bordo della barra laterale trascinato (ora più alto).
4. DESIGN (schemi e regola) con la ragione di Zyruel; la strada di prima in `idee.md` tra quelle
   non prese; ARCHITETTURA; la riga delle novità.
5. Prova con `prove/finestra-prova.py`: foto con un riquadro, con due affiancati, con uno in
   basso, con la barra laterale nascosta; clic su ← e sul percorso vuoto (Vai a).

## Fuori dal compito
La fila di schede e il blocco ⚙, profili, ▯ (restano sopra la barra laterale); i riquadri non
primi, già allineati al loro bordo.

## Da chiedere a Zyruel
- Il blocco ⚙, profili, ▯ resta nella barra del titolo sopra la barra laterale (consigliato: è la
  scelta del 047) o anche lui va spostato?

## Fatto quando
- `build.bat z-f dev` senza avvisi con MSVC.
- Nelle foto del passo 5 la riga del percorso comincia al bordo della barra laterale e lei arriva
  fino alla barra del titolo; con la barra nascosta tutto è come prima.
- DESIGN non dice più "sotto le righe in alto".
