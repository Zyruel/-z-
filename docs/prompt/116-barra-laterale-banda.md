# 116 · Motore: la barra laterale nascosta lascia una banda, e una riga in fondo per l'app
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
La barra laterale del motore sa due cose nuove, chieste dall'app: da nascosta resta una banda
stretta (superficie e bordo, niente contenuto), e ha in fondo una riga sua dove l'app mette i
pulsanti; un'app che non le chiede resta com'è oggi.

## Perché
Scelta di Zyruel (13/12/2026) per [z]f (prompt 117): chiusa la barra laterale "resta una banda a
sinistra" con ▯, profili e ⚙; ⚙ va "in basso a sinistra". Oggi (`core/sidebar.cpp`) a barra
nascosta `sidebarLayout` dà `w = 0` e `sidebarDrawBegin` disegna la superficie `C_TABBAR` con il
bordo `C_LINE` da `top` a `bottom`, tutta per le voci. La barra è del motore (CLAUDE.md, DESIGN
comune §7 "Barra laterale"), quindi la parte comune nasce qui.

## Da leggere
`core/sidebar.cpp`; `docs/core/DESIGN.md` §7 "Barra laterale"; `prove/motore-minimo.cpp`.

## Da fare
1. La banda: larghezza chiesta dall'app (0 = niente banda), `sidebarShown()` e i punti che oggi
   guardano `w > 0` (bordo trascinabile, `sidebarIn`, rotellina) la trattano come barra chiusa:
   niente voci, niente bordo da trascinare.
2. La riga in fondo: altezza chiesta dall'app (0 = niente), alla stessa altezza delle barre in
   fondo; le voci finiscono sopra di lei e scorrono senza passarci sotto. C'è anche nella banda.
3. `motore-minimo.cpp`: banda e riga in fondo, con un pulsante finto.
4. DESIGN comune §7 "Barra laterale" e `docs/core/ARCHITETTURA.md` se c'è la voce.

## Fuori dal compito
I pulsanti di [z]f (117); [z]t.

## Da chiedere a Zyruel
- Larghezza della banda: quella di un pulsante della barra del titolo (`tabH`, come ▯; consigliata)
  o un'altra.
- Una linea `C_LINE` tra le voci e la riga in fondo (consigliata, come sopra le barre in fondo), o niente.
- Anche [z]t avrà banda e ⚙ in basso (un suo prompt dopo il 117), o resta com'è?

## Fatto quando
- `build.bat motore avvio`: MSVC e zig senza avvisi, prova d'avvio passata.
- `motore-minimo` mostra banda e riga in fondo; senza chiederle è uguale a prima (foto).
