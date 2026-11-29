# 001 · Selezionare e copiare il testo nell'anteprima
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Nell'anteprima di un file di testo si seleziona col mouse e si copia (Ctrl+C), senza memoria in
più se non la selezione e senza frame più lenti.

## Perché
Chiesto da Zyruel il 29 novembre 2026. Oggi un clic nell'anteprima fuori dalle voci di una
cartella non fa niente (`input.cpp`, `WM_LBUTTONDOWN`: "niente da cliccare"); sul testo
funziona solo la rotellina (`previewWheel`).

## Da leggere
- `src/preview.cpp`: `pvText` (testo in `PvRes::text`, inizi di riga in `PvRes::lines`, al massimo
  `kPvTextMax`), la parte "testo che va a capo" (`pvWrap`, `pvRows`, `pvTextScroll`), `drawPvText`.
- `src/input.cpp`: i clic nell'anteprima e `PV.keys` ("la tastiera a chi si è toccato").
- `docs/DESIGN.md` §8 (Mouse, Tastiera: Esc un livello alla volta, Tab tra lista e anteprima);
  `docs/ARCHITETTURA.md`, "Tooltip e anteprima".

## Da fare
1. Selezione = due offset in `PvRes::text` (ancora e cursore), azzerati quando cambia il file.
2. Dal punto al carattere: lo stesso giro di `drawPvText` (da `PV.top`/`PV.topSub`, `pvWrap`,
   `monoGlyph().adv`). Una funzione sola, usata dal disegno e dal clic.
3. Disegno: un `rect` per riga visibile sotto il testo, colore della selezione da `theme.h`.
4. Trascinamento oltre il bordo alto o basso: il testo scorre (con `A.animActive` solo
   finché si trascina).
5. Copia: la parte selezionata a `clipSetText`; Ctrl+C va al testo quando la tastiera è
   all'anteprima (`PV.keys`), altrimenti copia i file come oggi.
6. Fedeltà: oggi `pvText` trasforma tabulazioni e caratteri di controllo in spazi e spezza le
   righe a `kPvLineMax`, quindi la copia non è uguale al file. Tenere il testo com'è e fare
   queste conversioni solo al disegno (tocca `pvWrap`); misurare prima e dopo.
7. Misure con F12 su un file da 256 KB a riga lunga (minimizzato) e uno a righe corte.

## Fuori dal compito
Selezione nelle immagini e nelle informazioni del file; cercare nel testo; leggere oltre
`kPvTextMax`.

## Deciso da Zyruel (29 novembre 2026)
- Si selezionano i caratteri col trascinamento, doppio clic parola, triplo clic riga (scartato:
  solo righe intere).
- Ctrl+A con la tastiera all'anteprima seleziona tutto il testo (scartato: resta alla lista).
- Esc toglie la selezione del testo come primo livello nell'anteprima; va scritto nella catena
  di Esc di DESIGN.md §8.

## Fatto quando
- Trascinando, doppio e triplo clic si seleziona; Ctrl+C mette negli appunti esattamente quel
  testo, tabulazioni comprese, anche da un file in uno zip.
- Clic sulla lista e Ctrl+C copia di nuovo i file.
- F12: frame dell'anteprima sotto 1 ms mentre si trascina; memoria uguale a prima più la selezione.
- Zero avvisi MSVC e zig; `/controllo` sui file cambiati; DESIGN.md §8 e ARCHITETTURA.md aggiornati.
