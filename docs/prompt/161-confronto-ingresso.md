# 161 · Il confronto in una finestra sua: "Confronta con…" e la pulizia del collegamento
Stato: pronto · Dopo: 160 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
"Confronta con…" (tasto destro su una cartella o su una scheda, e Alt+C) apre "Vai a" e la cartella scelta apre
la finestra del confronto; "Collega a…", "Confronta" e "Confronta per contenuto" non sono più nel menu delle schede,
e due riquadri di una finestra normale non si collegano più.

## Perché
DESIGN §10, «Il confronto in una finestra sua» (Zyruel, 21/12/2026): oggi il confronto è «poco chiaro il come
usarlo»; navigare in parallelo serve quasi solo per confrontare. Parte dal 160 committato.

## Da leggere
DESIGN §10 e §7 («Collegare», «Confrontare», «Vai a»); codice (letto il 21/12/2026): `menu.cpp` (`menuOpenTab`:
`M_PAIR`, `M_COMPARE`, `M_CMP_CONTENT`; `menuOpen`; `menuRun`), `options.cpp` (`kShortcuts`: `K(M_PAIR, KA, 'L')`,
`K(M_COMPARE, KA, 'C')`), `goto.cpp` (`gotoStart`, `gotoOpenHere`, `gotoGo`, la riga `Esegui:`), `pair.cpp` (tutto),
`input.cpp` (righe con `M_PAIR`/`M_COMPARE`), `thumbs.cpp:1264`, `panes.cpp:458` (`pairPicked`).

## Da fare
1. "Vai a" con uno scopo: aperto da "Confronta con…" ricorda la cartella di partenza, e `gotoGo` apre
   `winOpenCompare(partenza, scelta)` invece di navigare; niente riga `Esegui:`, niente nuova scheda (Ctrl+Invio e
   clic centrale come Invio); un suggerimento nel campo vuoto che dica lo scopo (testo da proporre a Zyruel).
2. "Confronta con…" in `menuOpen` con una sola cartella selezionata (non zip, non Questo PC) e in `menuOpenTab`
   (la cartella della scheda); Alt+C in `kShortcuts` sulla cartella del riquadro attivo (Questo PC: avviso).
3. Togliere da menu, `kShortcuts`, `menuRun` e `input.cpp` "Collega a…" (`M_PAIR`, Alt+L), "Confronta" (`M_COMPARE`)
   e "Confronta per contenuto" dal menu delle schede; il collegamento resta solo nella finestra del confronto
   (`pairCommand`, la scelta del riquadro `pairPicked`/`pairPickCancel` e `pairRestore` vanno via). Una riga
   `collegati=` in un `schede.txt` o in un profilo vecchio si ignora senza errore.
4. DESIGN §7: «Collegare», «Confrontare» e «Confronta per contenuto» riscritti per la finestra del confronto; §10
   «Il confronto in una finestra sua» passa in §7 (fatto). README: scorciatoie (Alt+C, niente Alt+L). ARCHITETTURA,
   NOVITA.
5. Compilare `cmd //c '.\build.bat z-f dev'` e zig, zero avvisi; provare con `prove\finestra-prova.py` (`/prova` §8):
   Alt+C, il menu di una cartella e di una scheda, un `schede.txt` con `collegati=`.

## Fuori dal compito
Il calcolo del confronto, Copia → e ←, la colonna centrale.

## Da chiedere a Zyruel
Il testo del suggerimento in "Vai a" (passo 1).

## Fatto quando
Alt+C e le due voci aprono "Vai a" e poi la finestra del confronto; nel menu delle schede non ci sono più le tre
voci; Alt+L non fa niente; un `schede.txt` con `collegati=` si apre senza errori; zero avvisi con MSVC e zig;
`/controllo` sui file cambiati, ogni rilievo corretto o scritto.
