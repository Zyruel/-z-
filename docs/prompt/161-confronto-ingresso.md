# 161 · Il confronto in una finestra sua: "Confronta con…" e la pulizia del collegamento
Stato: in corso · ramo dev-zf · Dopo: 160 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
"Confronta con…" (tasto destro su una cartella o su una scheda, e Alt+C) apre "Vai a" e la cartella scelta apre
la finestra del confronto; "Collega a…", "Confronta" e "Confronta per contenuto" non sono più nel menu delle schede,
e due riquadri di una finestra normale non si collegano più.

## Perché
DESIGN §10, «Il confronto in una finestra sua» (Zyruel, 21/12/2026): oggi il confronto è «poco chiaro il come
usarlo»; navigare in parallelo serve quasi solo per confrontare. Parte dal 160 committato.

## Da leggere
DESIGN §10 e §7 («Collegare», «Confrontare», «Vai a»); codice (riletto sul ramo dev-zf dopo il 160, 21/12/2026):
`menu.cpp` (`menuOpenTab` righe 192-196: `M_PAIR`, `M_COMPARE`, `M_CMP_CONTENT`; `menuOpen`, dove c'è già
«Confronta» a due cartelle, `M_CMP_NEW`; `cmpWinRefuses`; `menuRun`), `options.cpp` (`kShortcuts` righe 65-66:
`K(M_PAIR, KA, 'L')`, `K(M_COMPARE, KA, 'C')`; riga 288, `M_CMP_CONTENT`), `goto.cpp` (`gotoStart`, `gotoOpenHere`,
`gotoGo`, la riga `Esegui:`), `pair.cpp`, `compare.cpp` (`cmpCommand`, `cmpWinOpen` chiamata da `cmpNewCommand`,
`cmpWinSetup`; le righe 1167-1168 nominano `M_PAIR` e `M_COMPARE` in un avviso), `main.cpp:595` (`cmpWinOpen`),
`input.cpp` (righe 263 e 300 con `M_PAIR`/`M_COMPARE`), `thumbs.cpp:1264` (avviso con `shortcutsOf(M_COMPARE)`),
`panes.cpp` (righe 466 e 473, `pairPicked`/`pairPickCancel`; riga 743, `pairRestore`), `tabs.cpp:763` e
`profiles.cpp:52` (la riga `collegati=`).

**Già fatto dal 159 e dal 160** (non rifarlo): `cmpWinOpen(left, right)` (non esiste `winOpenCompare`); la voce
«Confronta» con due cartelle selezionate (`M_CMP_NEW`, `selectedTwoFolders`, `cmpNewCommand`), che resta e convive
con «Confronta con…» (una sola cartella); `cmpWinRefuses` rifiuta già `M_PAIR` e `M_COMPARE` nella finestra del
confronto; il collegamento della finestra non si scioglie (`cmpWinStays`, il `return` in `pairNavigated`). `pairMake`,
`PairFollow`, `pairNavigated` e `cmpOn` restano: sono il collegamento della finestra del confronto.

## Da fare
1. "Vai a" con uno scopo: aperto da "Confronta con…" ricorda la cartella di partenza, e `gotoGo` apre
   `cmpWinOpen(partenza, scelta)` invece di navigare; niente riga `Esegui:`, niente nuova scheda (Ctrl+Invio e
   clic centrale come Invio); un suggerimento nel campo vuoto che dica lo scopo (testo da proporre a Zyruel).
2. "Confronta con…" in `menuOpen` con una sola cartella selezionata (non zip, non Questo PC; con due resta
   «Confronta») e in `menuOpenTab` (la cartella della scheda); Alt+C in `kShortcuts` sulla cartella del riquadro
   attivo (Questo PC: avviso). Nella finestra del confronto «Confronta con…» non c'è (`cmpWinRefuses`).
3. Togliere da menu, `kShortcuts`, `menuRun`, `input.cpp` e `cmpWinRefuses` "Collega a…" (`M_PAIR`, Alt+L),
   "Confronta" delle schede (`M_COMPARE`, `cmpCommand`) e "Confronta per contenuto" dal menu delle schede
   (`M_CMP_CONTENT` esce dal menu e dalle scorciatoie; `cmpContentCommand` resta, la usa l'interruttore della
   finestra); il collegamento resta solo nella finestra del confronto (`pairCommand`, la scelta del riquadro
   `pairPicked`/`pairPickCancel`, `pairPicking` e `pairRestore` vanno via, con le loro chiamate in `panes.cpp`). Gli
   avvisi che nominano i due comandi (`compare.cpp:1167-1168`, `thumbs.cpp:1264`) si riscrivono per la finestra del
   confronto. Una riga `collegati=` in un `schede.txt` o in un profilo vecchio si ignora senza errore (`tabs.cpp`,
   `profiles.cpp`; `pairText` non scrive più la riga).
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
