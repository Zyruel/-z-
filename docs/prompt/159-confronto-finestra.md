# 159 · Il confronto in una finestra sua: la finestra
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con due cartelle selezionate, il tasto destro ha "Confronta", che apre una finestra di [z]f nuova con le due cartelle
affiancate e il confronto acceso (calcolo, righe allineate, Copia → e ← di oggi), senza barra laterale, anteprima e
schede, che non si salva né si riapre.

## Perché
Decisioni di Zyruel del 21/12/2026, `docs/z-f/DESIGN.md` §10, «Il confronto in una finestra sua» (committate su
`dev-zf`). Prima fase di tre: la colonna centrale di glifi è il 160, "Confronta con…" da "Vai a", Alt+C e la
pulizia di "Collega a…" sono il 161. Qui la colonna Stato dei due lati resta com'è.

## Da leggere
DESIGN §10 «Il confronto in una finestra sua» e §7 «Collegare», «Confrontare»; ARCHITETTURA, «Confronto di due
riquadri collegati». Codice (letto il 21/12/2026): `pair.cpp` (`pairMake`, `pairNavigated`, `pairBreak`,
`pairText`/`pairRestore`), `compare.cpp` (`cmpCommand`, `cmpOff`, `cmpContentCommand`), `main.cpp` (`winOpenNew`,
`winLaunch`), `app/z-f/win-extra.h` (`WinStartExtra`), `menu.cpp` (`menuOpen`, `menuRun`), `tabs.cpp`
(`tabsSaveText`, `sessionTouch`), `render.cpp` (`drawBarCounts`), `core/draw.cpp` (`drawSwitch`).

## Da fare
1. `WinStartExtra` con le due cartelle del confronto; `winOpenCompare(left, right)` in `main.cpp` accanto a
   `winOpenNew`. La finestra nasce divisa a destra (come `paneSplit(false)`), un lato per cartella, poi
   `pairMake` e il confronto acceso. Un flag della finestra (in `App`) dice «finestra del confronto».
2. In quella finestra: niente barra laterale (senza cambiare l'impostazione delle altre finestre: `winsShare`),
   niente anteprima né ◨, niente fila delle schede né comandi che ne aprono (nuova scheda, clic centrale, Dividi,
   "Collega a…", trascinare una scheda fuori). Come nascondere la fila delle schede: non verificato, da guardare in
   `titleLayout` e `core/chrome.cpp`.
3. La navigazione collegata resta, solo qui: doppio clic, Indietro, Avanti come oggi; Su alle cartelle di
   partenza non fa niente (oggi `pairNavigated` scioglie con «si è usciti dalla cartella di partenza»). Il
   collegamento qui non si scioglie: chiudere la finestra chiude il confronto (`cmpWindowClosed`).
4. Non si salva: la finestra resta fuori da `schede.txt`, da `riavvio-<pid>.txt` e dai profili (`tabsSaveText`,
   `pairText`, `appRestartSave`).
5. "Per contenuto": interruttore `drawSwitch` nella barra in fondo di questa finestra, accanto ai conteggi,
   con `M_CMP_CONTENT` (lo stesso comando, `confronto_contenuto` in `impostazioni.txt`). Nuove misure in `theme.h`.
6. "Confronta" in `menuOpen` (`menu.cpp`) con esattamente due cartelle selezionate (la prima, nell'ordine
   della lista, a sinistra); non dentro uno zip né su Questo PC.
7. Compilare: `cmd //c '.\build.bat z-f dev'` (zero avvisi), poi zig; provare con `/prova` (§8, `prove\finestra-prova.py`) in una
   cartella di prova (`prove/cartella.sh`); il registro `build\z-f-log.txt`.

## Fuori dal compito
La colonna centrale e la colonna Stato (160); "Confronta con…", Alt+C, togliere "Collega a…" e "Confronta" dal
menu delle schede (161).

## Da chiedere a Zyruel
Nel riavvio di un aggiornamento la finestra del confronto si chiude e non torna (*Proposta* di Claude, DESIGN §10).

## Fatto quando
"Confronta" su due cartelle apre la finestra con i due lati allineati e gli stati; Su alle partenze non scioglie;
la finestra non compare in `schede.txt` dopo la chiusura del processo; l'interruttore rifà il confronto; zero
avvisi con MSVC e zig; DESIGN §10, ARCHITETTURA e NOVITA aggiornati; `/controllo` sui file cambiati, ogni
rilievo corretto o scritto in `docs/z-f/da-sistemare.md`.
