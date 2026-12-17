# 122 · Motore: il menu con la casella di ricerca
Stato: in corso · Dopo: — (il 121 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Il menu del motore ha, a richiesta, una casella di ricerca in cima che restringe le voci mentre si
scrive, con le lettere trovate segnate; i menu di oggi restano come sono.

## Perché
Issue 20 (D-026). `core/menu.cpp` non ha ricerca: con decine o centinaia di voci si scorre. Un'app
fuori dalla suite ha liste lunghe e oggi dovrebbe rifarla con i tre richiami (`appMenuFrame`,
`appMenuItemDraw`, `appMenuKey`), come [z]f per il nome di un profilo. Servirebbe anche a
`tableMenuFilter` con molti valori (`table-cols.cpp` scrive già «menu del filtro lento»). Dopo il
121: tutti e due toccano `docs/core/DESIGN.md`.

## Da leggere
`core/menu.cpp`, `core/ui.h` (`MenuItem`, `PopupMenu`), `core/text.cpp` (`TextField`, `drawField`,
`drawTextMarked`), `core/app-richiami.h`, `docs/core/DESIGN.md` "Menu".

## Da fare
1. `PopupMenu`: `search` (la casella c'è), un `TextField`, gli indici delle voci mostrate. Senza
   `search` il menu è quello di oggi, riga per riga.
2. `menuPlace` misura su tutte le voci (la larghezza non cambia mentre si scrive), una riga per la
   casella, un tetto facoltativo di voci visibili oltre il quale scorre.
3. `menuKey`: caratteri e modifica del testo alla casella; frecce, Pag, Home, Fine, Invio sulle voci
   mostrate; Esc chiude. `drawMenu` disegna la casella («Cerca…») e le voci con `drawTextMarked`.
4. Ricerca senza distinguere le maiuscole, su etichetta e testo a destra. Un richiamo
   `appMenuQuery()` dopo ogni cambio lascia all'app ordinare o aggiungere voci; [z]f e [z]t lo
   definiscono vuoto.
5. DESIGN comune "Menu": la casella, i tasti, le misure (220–420 px, al massimo 16 voci: dall'Issue).
6. Misura: un menu di 300 voci e uno di 10 000 (`menuPlace` misura tutto): frame sotto 1 ms mentre
   si scrive.

## Fuori dal compito
Accendere la ricerca nei menu di [z]f (filtro colonne, sottocartelle): su `dev-zf`, dopo.

## Da chiedere a Zyruel
Da quante voci un menu del motore mostra la casella da solo, o se la chiede sempre l'app
(consigliato: sempre l'app, i menu di [z]f restano uguali).

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi; i menu di [z]f e [z]t uguali a prima.
- Nel programma minimo si scrive, la lista si restringe con le lettere segnate, frecce e Invio
  scelgono fra le voci mostrate; frame sotto 1 ms con 300 e con 10 000 voci.
