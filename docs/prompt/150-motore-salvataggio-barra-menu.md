# 150 · Correzioni del motore: salvataggio, barra laterale, tasto Windows nei menu
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Le cinque voci di `da-sistemare.md` che riguardano `core/settings.cpp`, `core/sidebar.cpp` e `core/menu.cpp` sono
corrette, ognuna con il caso che falliva scritto prima (`/zw:fix`), e il DESIGN comune nomina i glifi dei gruppi.

## Perché
Ciclo di correzioni del 19/12/2026. Le voci vengono dal `/code-review` dei prompt 118 e 119, dal controllo del 143 e dal
controllo delle correzioni prima della 1.0.0-beta.15. L'elenco vero è `docs/z-f/da-sistemare.md` su `dev-zf`
(quello su `dev` è indietro): le voci si tolgono dalla copia del ramo in cui si lavora, e l'unione le porta.

## Da leggere
`docs/z-f/da-sistemare.md` (le voci qui sotto, per titolo), `docs/core/DESIGN.md` §7 (barra laterale, doppio clic),
`core/settings.cpp` (`saveThread`, `saveFailLog`), `core/sidebar.cpp`, `core/menu.cpp` (`menuKey`).

## Da fare
1. `saveThread`: con `zfDataPath` vuoto il ramo salta senza `w.merge->done(false)` (riga `saveFailLog(w.name, 0); continue;`).
   Chiamarlo prima del `continue`, dopo aver visto come `profilesDone` (in [z]f, `profili.txt`) tratta un `done(false)`
   senza `make`; se non lo accetta, la correzione è anche lì (dev-zf: da scrivere come voce, non toccare da qui).
2. `saveFailLog`: una sola riga per nome finché l'esito non cambia (con disco pieno il registro cresce a ogni cambio).
3. `sidebarOptionsHover`: rinfrescarla in `sidebarLayout` e `sidebarShow` (barra che compare con il mouse fermo su ⚙).
4. `sidebarIn` si ferma a `listBottom`, quindi il piede con ⚙ non è «dentro la barra»: decidere se `sidebarIn` deve
   includerlo o se basta dirlo nel commento e nel DESIGN §7; la voce lo lascia da guardare quando [z]f passa a
   `sidebarLayout(…, true)`. Se non c'è un chiamante che sbaglia oggi, vale il commento.
5. Il tasto Windows (deciso, sotto): una sola lista dei modificatori nel motore, usata da `menuKey`
   (`core/menu.cpp:300` salta solo VK_SHIFT, VK_CONTROL, VK_MENU) e da «Vai a» di [z]f (`keyIsModifier`, `app.h` di
   dev-zf, riga 667). Qui si porta `keyIsModifier` nel motore (include comune) e si usa in `menuKey`; il cambio di
   [z]f (`input.cpp:262`, `goto.cpp`, `input.cpp:409`) lo fa il 152 dopo l'unione.
6. `docs/core/DESIGN.md` §7, doppio clic: l'elenco «⚙ ▯ ☆ ˅ ◨ e il pulsante dei profili» va completato con i glifi dei
   gruppi nella banda (☆ Preferiti, il monitor Questo PC, solo a barra chiusa): il doppio clic non fa più di un clic.
7. Compilare `build.bat motore avvio` (MSVC e zig senza avvisi), `/controllo` sul codice toccato, `/zw:close`.

## Fuori dal compito
Il tray (151), `app/z-f/` (152), il formato di `saveFailLog` oltre la deduplicazione.

## Deciso con Zyruel (19/12/2026)
- **Tasto Win:** una sola lista dei modificatori nel motore; Win da solo non chiude più un menu. Motivo (confermato
  da Zyruel il 19/12/2026): «una cosa in un posto solo» (CLAUDE.md, principio 4). Non scelto: lasciare così, con un
  commento in `menuKey` (due elenchi di modificatori che possono divergere).

## Fatto quando
Ogni voce ha il suo caso provato (un test del motore dove si può, o a mano nella finestra di prova), le voci sono
tolte da `da-sistemare.md`, `build.bat motore avvio` è senza avvisi, e il DESIGN comune dice dei glifi.
