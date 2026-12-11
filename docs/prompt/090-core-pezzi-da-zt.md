# 090 · Il motore: conferma sul posto, a capo del testo, avviso degli appunti e icona grande
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
`core/` ha tre pezzi che oggi esistono in più copie: la conferma sul posto (una riga con la domanda
e il secondo gesto), l'a capo del testo che si può rompere dopo un `\`, e l'avviso d'errore delle
copie negli appunti; in più dà un'icona della shell più grande di quella della riga (per
l'intestazione del pannello di [z]t); `motore-minimo` li prova.

## Perché
Il controllo del prompt 073 ha trovato le copie: la conferma sul posto è nel cestino dei preferiti
e nei profili di [z]f e in `azioni.cpp` di [z]t (la terza, quando `ARCHITETTURA` diceva di portarla);
`detWrapRaw` (`dettaglio.cpp`) rifà `textLineEnd` un carattere alla volta e per questo ha una memo;
il ramo di `WM_APP_CLIPSET` in `input.cpp` di [z]t copia `onClipSet` di [z]f, con "(codice N)" dove
gli altri avvisi di [z]t dicono "(errore N)".

## Da leggere
- `docs/core/DESIGN.md` (conferma sul posto, avvisi, testo); `docs/z-t/ARCHITETTURA.md`, "Le azioni";
- `app/z-t/azioni.cpp` (`Proc::act`, `kConfirmText`, `actCancel`, `actTerminate`), la conferma del
  cestino dei preferiti e dei profili in `app/z-f/`, `core/text.cpp` (`textLineEnd`), `onClipSet`
  in `app/z-f/input.cpp`, `app/z-t/dettaglio.cpp` (`detWrapRaw`, `detWrap`).

## Da fare
1. La conferma sul posto in `core/`: stato per riga, disegno ("Terminare?" in `C_ERR`, `C_DIM_SEL`
   per "Chiusura…"), annullamento con un altro tasto, un clic (anche destro) altrove, filtro, ordine
   o Esc; la ripetizione automatica di un tasto non conferma. Con `IC_SHIELD` se serve.
2. `textLineEnd` con i caratteri di rottura (`\`), così [z]t toglie `detWrapRaw` e la memo.
3. `clipSetNotice` in `core/text.cpp`: l'avviso d'errore di una copia negli appunti, con il testo
   di [z]f.
4. Un'icona della shell più grande di quella della riga (`core/icons.cpp`: le icone hanno una sola
   misura per tutta la finestra, `I.size`, da `LIST_ICON`; il pannello di [z]t usa quella della
   riga); senza caricare niente in più all'avvio.
5. `motore-minimo` li usa: `build.bat motore avvio`, MSVC e zig senza avvisi.

## Fuori dal compito
Le app: [z]f e [z]t li adottano nei loro rami, dopo aver unito `dev-core` (un prompt per ramo, con
"Dopo: 090"). Non si cambia l'aspetto di ciò che [z]f ha già.

## Da chiedere a Zyruel
Se la conferma si porta in `core/` per intero o solo la parte che le tre copie hanno in comune.

## Fatto quando
Zero avvisi con MSVC e zig; `motore-minimo` parte e prova i tre pezzi; `docs/core/DESIGN.md` e
`ARCHITETTURA` dicono dove sono; nessun nome di app in `core/`.
