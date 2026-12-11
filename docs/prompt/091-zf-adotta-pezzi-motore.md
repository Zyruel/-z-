# 091 · [z]f adotta i pezzi del motore: conferma sul posto e avviso degli appunti
Stato: pronto · Dopo: — (090 chiuso) · In parallelo con: 092 (file diversi: `app/z-f/` e `app/z-t/`; i documenti sono su due rami) · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
[z]f usa `confirm*` e `clipSetNotice` del motore al posto delle sue copie: il cestino dei preferiti e i
profili hanno la stessa conferma sul posto di prima (stesso aspetto e stesse regole), ma lo stato e le
regole stanno in `core/`.

## Perché
Il prompt 090 ha messo nel motore le regole che [z]f ha oggi (`docs/core/DESIGN.md` §7, "Conferma sul
posto"), perché [z]t le usi uguali. Finché [z]f tiene le sue copie, la stessa cosa esiste in tre posti.

## Da leggere
- `docs/core/DESIGN.md` §7 (Conferma sul posto, Avvisi); `core/draw.cpp` (`confirm*`), `core/notice.h`
  (`clipSetNotice`), `core/ui.h` (`Confirm`);
- `app/z-f/sidebar.cpp` (da `favTrashAt`, `favDisarm`, `favMouseDown`), `app/z-f/input.cpp` (righe
  143, 170, 206 e `onClipSet`), `app/z-f/profiles.cpp` (`PM.armed`, `profMenuMove`, `profMenuExec`, i tasti).

## Da fare
1. Nella cartella del ramo: `git merge dev`, poi `git merge dev-core`; i conflitti nei documenti si
   risolvono tenendo entrambe le parti. [z]f deve tornare a compilare.
2. Cestino dei preferiti: `A.favTrashArmed` diventa `UI.confirm` (id = indice del preferito);
   `favDisarm` e l'uscita dalla voce passano da `confirmCancel`/`confirmHover`, il secondo clic da
   `confirmPress` (il disegno e il posto di "Togli?" restano di [z]f: `favTrashX`, `favTogliW`; si può
   usare `confirmDraw`).
3. Profili: `PM.armed` diventa `UI.confirm` (id = indice del profilo); Canc tenuto premuto, il doppio
   clic e "ogni altro tasto" passano da `confirmKey` e `confirmPress`. Invio e Spazio, che con la
   conferma accesa la tolgono senza aprire il profilo, li consuma [z]f prima di `confirmKey`.
   Una sola conferma per finestra: armare un profilo toglie quella di un preferito e viceversa.
4. `onClipSet`: la parte dell'avviso diventa `clipSetNotice(*c)`; il Taglia che rimette il testo nella
   casella resta in `onClipSet`.
5. Zero avvisi con MSVC e zig; `/prova`; `/controllo` sui file cambiati.
6. Documenti: `docs/z-f/ARCHITETTURA.md` (tabella dei moduli e le sezioni che nominano le copie),
   `docs/z-f/DESIGN.md` §7 (rimanda al DESIGN comune). Su `dev`, nella cartella principale: la parte
   "Componenti da riusare del motore" di `CLAUDE.md` con `confirm*`, `clipSetNotice`, `iconBigForKey`,
   `drawIconBig` e `textLineEnd` con i caratteri di rottura (commit "Coda: …").

## Fuori dal compito
L'aspetto, i testi e le posizioni della conferma di [z]f non cambiano. L'icona grande e i caratteri di
rottura di `textLineEnd` sono per [z]t (092). Il tooltip non cambia.

## Da chiedere a Zyruel
Niente, se le regole restano quelle di oggi. Se i profili e la barra laterale hanno regole diverse
(i profili annullano con ogni altro tasto, la barra solo con Esc), il motore ha quella dei profili: la
barra laterale la prende, e se non va bene lo si dice a Zyruel con un caso concreto.

## Fatto quando
Zero avvisi con MSVC e zig; le prove a schermo del cestino e dei profili (primo clic, secondo clic,
uscire dalla voce, Esc, un altro tasto, Canc tenuto premuto, doppio clic) danno quello di prima;
`A.favTrashArmed` e `PM.armed` non ci sono più; `CLAUDE.md` nomina i componenti nuovi.
