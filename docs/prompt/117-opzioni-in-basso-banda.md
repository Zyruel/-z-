# 117 · [z]f: ⚙ in basso a sinistra, ▯ per primo, e la banda quando la barra laterale è chiusa
Stato: pronto · Dopo: 115, 116 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
⚙ sta nella riga in fondo della barra laterale, a sinistra; nella barra del titolo ▯ è il primo,
poi profili; con la barra chiusa resta la banda con ▯ in alto, profili (icona e ˅) sotto e ⚙ in
fondo, e schede, riga del percorso e lista cominciano dopo la banda.

## Perché
Scelta di Zyruel (13/12/2026), con due schizzi: "sposterei il glifo delle opzioni in basso a
sinistra e il glifo di visualizzazione del pannello totalmente a sinistra"; chiuso il pannello,
le voci spariscono "come ora ma poi resta una banda a sinistra" con ⚙ in basso e "la gestione
profili sotto il glifo della visualizzazione del pannello". Cambia una scelta del 047 (DESIGN §7
"Riquadri", "Il blocco ⚙, profili, ▯"): oggi con la barra nascosta il blocco resta in alto e le
schede del primo riquadro vengono dopo di lui, "l'unico caso non allineato"; con la banda non c'è
più. Usa la banda e la riga in fondo del motore (116) e la barra laterale alta del 115.

## Da leggere
- `docs/z-f/DESIGN.md` §7 "Composizione della finestra", "Riquadri", "Barra del titolo",
  "Profili", "Barra laterale"; `docs/z-f/idee.md`, "Schede del primo riquadro allineate".
- `app/z-f/app.cpp` `titleLayout` (il blocco e lo spazio del nome dei profili),
  `app/z-f/chrome.cpp` (pulsanti di [z]f), `app/z-f/panes.cpp` `panesLayout`.

## Da fare
0. Unire `dev-core` (con il 116) in `dev-zf`.
1. Barra visibile: barra del titolo ▯, profili (col nome, come oggi), poi le schede; ⚙ nella
   riga in fondo della barra laterale.
2. Barra chiusa: la banda (116) con ▯ all'altezza della barra del titolo, profili all'altezza
   della riga del percorso, ⚙ nella riga in fondo; i riquadri cominciano dopo la banda.
3. Tooltip, tasto destro (niente menu, come oggi), tastiera e trascinamento della finestra: come
   prima per ogni pulsante.
4. DESIGN (schemi e regole), con la scelta di oggi; quella del 047 in `idee.md` tra le strade non
   prese; ARCHITETTURA; la riga delle novità.
5. Prova con `prove/finestra-prova.py`: foto con la barra aperta e chiusa, con due riquadri, a
   100% e 175%; clic su ⚙, ▯ e profili nei due stati.

## Fuori dal compito
Le voci della barra laterale; [z]t.

## Da chiedere a Zyruel
- Un clic sullo spazio vuoto della banda: niente (consigliato) o riapre la barra?

## Fatto quando
- `build.bat z-f dev` senza avvisi con MSVC.
- Le foto del passo 5 corrispondono ai due schizzi; ogni pulsante fa quello che faceva.
- DESIGN non dice più "l'unico caso non allineato".
