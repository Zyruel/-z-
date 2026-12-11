# 092 · [z]t adotta i pezzi del motore: conferma sul posto, a capo, avviso degli appunti, icona grande
Stato: pronto · Dopo: — (090 chiuso) · In parallelo con: 091 (file diversi: `app/z-t/` e `app/z-f/`) · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t usa `confirm*`, `textLineEnd` con i caratteri di rottura, `clipSetNotice` e l'icona grande del
motore: via la conferma sul posto fatta in casa, `detWrapRaw` e la sua memo, il ramo di
`WM_APP_CLIPSET` copiato da [z]f; il pannello di dettaglio ha l'icona grande dell'intestazione.

## Perché
Il controllo del prompt 073 ha trovato le copie; il 090 le ha messe in `core/`. La conferma sul posto
del motore ha le regole di [z]f (`docs/core/DESIGN.md` §7), che [z]t non aveva: Zyruel ha chiesto uno
standard per tutte le app.

## Da leggere
- `docs/core/DESIGN.md` §7 (Conferma sul posto, Icone, Avvisi), §4 (testo su più righe);
  `docs/z-t/DESIGN.md` §5 (Azioni) e `docs/z-t/ARCHITETTURA.md`, "Le azioni";
- `app/z-t/azioni.cpp` (`Proc::act`, `kConfirmText`, `actCancel`, `actTerminate`, `actCloseCmd`),
  `app/z-t/input.cpp` (`confirmAt`, i punti che chiamano `actCancel`, `WM_APP_CLIPSET`),
  `app/z-t/render.cpp` (`drawRows`), `app/z-t/dettaglio.cpp` (`detWrapRaw`, `detWrap`, l'intestazione).

## Da fare
1. Nella cartella del ramo: `git merge dev`, poi `git merge dev-core`; [z]t deve compilare.
2. Conferma: lo stato per riga resta in `Proc::act` (ACT_CONFIRM, ACT_CLOSING: "Chiusura…" è di [z]t,
   il motore non l'ha), ma l'armarsi, la domanda e il secondo gesto passano da `confirm*` (id = un
   valore per "le righe selezionate"; `confirmDraw` per la domanda in `C_ERR`, `confirmAt` per il
   clic, `confirmKey` e `confirmPress` per tasti e mouse). Un tasto tenuto premuto, Esc e il doppio
   clic seguono il motore. Gli annullamenti che il motore non ha (filtro, ordine, F12, tasto destro
   altrove, Maiusc da solo) restano chiamate di [z]t a `confirmCancel`, se Zyruel li vuole.
3. `detWrapRaw` e la memo spariscono: `textLineEnd(s, n, start, w, L" \\")` fa le righe del percorso
   (i puntini a fine dell'ultima, se non è finito, restano di [z]t).
4. `WM_APP_CLIPSET`: dopo `if (!c->skipped)` basta `clipSetNotice(*c)`; l'avviso dice "(codice N)".
5. Il dettaglio: l'icona grande dell'intestazione con `iconBigForKey` e `drawIconBig` (stessa chiave
   di `drawProcIcon`: percorso del file eseguibile; per estensione se non c'è); finché non arriva,
   niente. Misura e riga in `docs/z-t/ARCHITETTURA.md`.
6. Zero avvisi con MSVC e zig; `/prova` (cartella e finestra di prova, mai le finestre di Zyruel);
   `/controllo` sui file cambiati; `docs/z-t/DESIGN.md` §5 e `ARCHITETTURA` (via le copie, i nomi nuovi).

## Fuori dal compito
Il motore (`core/`) non si tocca: una modifica nasce su `dev-core`. Niente nuove azioni sui processi.

## Da chiedere a Zyruel
[z]t arma la conferma da tastiera (Canc), e il motore la annulla appena il mouse esce dalla riga
(`confirmHover`): un pixel di mouse mosso fuori dalla riga armata la annulla. Tre strade, la prima
consigliata: (a) [z]t chiama `confirmHover` solo quando la riga sotto il mouse cambia mentre si muove
il mouse, non a ogni frame, e accetta che muovere il mouse annulli; (b) [z]t non lo chiama, e la
conferma armata da tastiera si annulla solo con tasti, clic e Esc; (c) il motore ha un modo "armata da
tastiera", prompt di `dev-core`. Il motivo di Zyruel va scritto in `locale/scelte-design.md`.

## Fatto quando
Zero avvisi con MSVC e zig; Canc, Canc termina; il clic sulla domanda termina; Esc, un altro tasto, un
clic altrove, Canc tenuto premuto e il doppio clic si comportano come il motore; i percorsi lunghi del
dettaglio vanno a capo dopo un `\`; l'intestazione del pannello ha l'icona grande; `detWrapRaw`, la sua
memo e la copia di `WM_APP_CLIPSET` non ci sono più.
