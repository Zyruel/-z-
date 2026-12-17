# 116 · Motore: ⚙ in basso a sinistra, nella barra in fondo della barra laterale e nella sua banda
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
La barra laterale del motore ha in fondo una barra sua con ⚙ a sinistra; da nascosta lascia una
banda stretta con ⚙ in fondo e lo spazio in alto per i pulsanti dell'app; un'app senza opzioni
non la chiede e resta com'è oggi.

## Perché
Scelta di Zyruel (13/12/2026), regola della suite: "la mia suite voglio che abbia le impostazioni
in basso a sinistra, qui i pannelli di sinistra [quando presenti] hanno comunque una barra bassa
dedicata almeno al glifo delle Opzioni"; chiusa la barra, "resta una banda a sinistra" con ⚙ in
basso. Oggi ⚙ è un pulsante di [z]f nella barra del titolo (`app/z-f/chrome.cpp`, `CH_OPTIONS`,
con il pallino dell'aggiornamento `updBadge`, che è del motore); a barra nascosta `sidebarLayout`
dà `w = 0` (`core/sidebar.cpp`). [z]t ha la barra laterale ma ancora niente opzioni (`dev-zt`,
13/12): le avrà più avanti, con questa regola.

## Da leggere
`core/sidebar.cpp`, `core/app-richiami.h`, `core/chrome.cpp` (pulsanti della cornice);
`app/z-f/chrome.cpp` (`CH_OPTIONS`: posto, icona, pallino, tooltip, clic);
`docs/core/DESIGN.md` §7 "Barra laterale", "Cornice"; `prove/motore-minimo.cpp`.

## Da fare
1. La barra in fondo della barra laterale: alta e allineata come le barre in fondo delle app,
   con ⚙ a sinistra disegnato dal motore (icona, hover, tooltip con la scorciatoia dell'app, in [z]f "Opzioni · Ctrl+,"; pallino
   dell'aggiornamento); il clic con un richiamo all'app (apre le sue opzioni). Le voci finiscono
   sopra e scorrono senza passarci sotto.
2. La banda: a barra nascosta una colonna stretta, superficie e bordo della barra, ⚙ in fondo,
   niente voci né bordo da trascinare; in alto lo spazio per i pulsanti che l'app ci disegna.
3. `motore-minimo.cpp`: barra in fondo, banda, un'opzione finta.
4. DESIGN comune §7 (la regola della suite, con la ragione di Zyruel) e ARCHITETTURA del motore.

## Fuori dal compito
Dove vanno ▯ e profili in [z]f, e il suo ⚙ tolto dalla barra del titolo (117); [z]t (un suo
prompt quando avrà le opzioni).

## Da chiedere a Zyruel
- Larghezza della banda: quella di un pulsante della barra del titolo (`tabH`; consigliata) o un'altra.
- Una linea `C_LINE` tra le voci e la barra in fondo (consigliata, come sopra le barre in fondo), o niente.

## Fatto quando
- `build.bat motore avvio`: MSVC e zig senza avvisi, prova d'avvio passata.
- `motore-minimo` mostra ⚙ in fondo alla barra laterale e nella banda; senza chiederli è uguale a
  prima (foto).
