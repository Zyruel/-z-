# 117 · [z]f: ⚙ del motore in basso, ▯ per primo, e la banda quando la barra laterale è chiusa
Stato: in corso · ramo dev-zf · Dopo: — (il 115 e il 116 sono chiusi) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
[z]f usa ⚙ del motore in fondo alla barra laterale e nella banda (116) invece del suo nella barra
del titolo; lì ▯ è il primo, poi profili; con la barra chiusa la banda ha ▯ in alto e profili
(icona e ˅) sotto, e schede, riga del percorso e lista cominciano dopo la banda.

## Perché
Scelta di Zyruel (13/12/2026), con due schizzi: ⚙ "in basso a sinistra" (regola della suite, nel
motore col 116) e ▯ "totalmente a sinistra"; chiuso il pannello resta la banda con "la gestione
profili sotto il glifo della visualizzazione del pannello". Cambia una scelta del 047 (DESIGN §7
"Riquadri", "Il blocco ⚙, profili, ▯"): oggi con la barra nascosta il blocco resta in alto e le
schede del primo riquadro vengono dopo di lui, "l'unico caso non allineato"; con la banda non c'è
più.

## Da leggere
- `docs/z-f/DESIGN.md` §7 "Composizione della finestra", "Riquadri", "Barra del titolo",
  "Profili", "Barra laterale"; `docs/z-f/idee.md`, "Schede del primo riquadro allineate".
- `app/z-f/app.cpp` `titleLayout` (il blocco e lo spazio del nome dei profili),
  `app/z-f/chrome.cpp` (`CH_OPTIONS`, `CH_SIDEBAR`, profili), `app/z-f/panes.cpp` `panesLayout`.

## Da fare
1. Unire `dev-core` (con il 116) in `dev-zf`. Il 116 ha tre conseguenze per [z]f: `sidebarLayout(…, true)`
   (`app.cpp`, dopo `A.statusH`); con la banda `A.sidebar.w` non è 0 a barra nascosta, quindi
   `w <= 0` (`titleLayout`, `drawSidebar`, `sidebar.cpp` ~1020) diventa `!visible`, `x < A.sidebar.w`
   (`input.cpp` ~866, 912–916, 1120; `sidebar.cpp` ~914) diventa `sidebarIn` o `visible && …`, il clic
   su ⚙ (`sidebarOptionsAt`, non doppio) va prima del ramo `x < w` di `input.cpp` ~916, `panesMinSize`
   (`panes.cpp` ~305) conta `sidebarBandW()`, e `sideRowShown` usa `A.sidebar.listBottom`. ⚙ del motore:
   `sidebarFootDraw(dt, updBadge())` dopo `drawSidebar`, hover con `sidebarOptionsHover` (anche dopo
   ogni layout a mouse fermo), tooltip `TIP_SIDE_OPTIONS` con `sidebarTipOptions(shortcutsOf(M_OPTIONS),
   updBadge() ? updMenuLabel() : L"")`; si tolgono `CH_OPTIONS` e le sue copie di `drawChromeBg` e del
   pallino. Con la barra dei tempi accesa (`footH = statusH + timesH`) la barra in fondo della barra
   laterale è alta `statusH`: da guardare nella foto.
2. Via `CH_OPTIONS` dalla barra del titolo; il richiamo del motore apre `optionsOpen`. Barra del
   titolo: ▯, profili (col nome, come oggi), poi le schede.
3. Barra chiusa: nella banda ▯ all'altezza della barra del titolo, profili all'altezza della riga
   del percorso; i riquadri cominciano dopo la banda.
4. Tooltip, tasto destro (niente menu, come oggi), tastiera e trascinamento della finestra come
   prima per ogni pulsante.
5. DESIGN (schemi e regole) con la scelta di oggi; quella del 047 in `idee.md` tra le strade non
   prese; ARCHITETTURA; la riga delle novità.
6. Prova con `prove/finestra-prova.py`: foto con la barra aperta e chiusa, con due riquadri, a
   100% e 175%; clic su ⚙, ▯ e profili nei due stati; il pallino su ⚙ con un aggiornamento pronto.

## Fuori dal compito
Le voci della barra laterale; [z]t.

## Da chiedere a Zyruel
- Un clic sullo spazio vuoto della banda: niente (consigliato) o riapre la barra?

## Fatto quando
- `build.bat z-f dev` senza avvisi con MSVC.
- Le foto del passo 6 corrispondono ai due schizzi; ogni pulsante fa quello che faceva.
- DESIGN non dice più "l'unico caso non allineato".
