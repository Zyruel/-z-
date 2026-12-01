# 015 · Preferito-file con la rete caduta; avviso della copia "nome (2)" nascosta
Stato: pronto · Dopo: 014 · In parallelo con: —

## Obiettivo
Un clic su un preferito-file mostra subito che si sta aprendo, anche se la rete è appena caduta,
e una copia "nome (2)" nascosta da un filtro lo dice sempre con un avviso.

## Perché
Due voci di `docs/da-sistemare.md` nate nei prompt 012 e 011, da correggere prima della
1.0.0-beta.11. Oggi, con la rete appena caduta, il clic su un preferito-file non mostra niente per
20–45 s: l'anello c'è solo se la voce ha già il glifo rosso. E se durante la copia si cambia
selezione (un filtro, un gruppo chiuso) `selMark` non torna: niente cursore e niente avviso, anche
se la copia resta nascosta.

## Da leggere
- `src/sidebar.cpp`: `favOpenStart`, `favOpening`, `onFavOpen` e il disegno della voce (l'anello
  è solo dentro `if (off)`).
- `src/fileops.cpp`: `selMark` e `onFileJob` (il ramo `copyHere`); `src/app.cpp`: `listReload`
  (`noteIfHidden`).
- DESIGN.md §5 (anello, `LOADING_AFTER`) e §7, "Avvisi".

## Da fare
1. Preferito-file: l'anello nella colonna del glifo anche senza glifo, almeno quando `slowPath`
   (o in ogni caso dopo `LOADING_AFTER`), secondo la scelta di Zyruel. Due clic mentre aspetta:
   un'apertura sola, come oggi.
2. Copia "nome (2)" con la selezione cambiata: secondo la scelta di Zyruel, l'avviso resta senza
   spostare il cursore, oppure DESIGN.md §7 dice che l'avviso c'è solo col cursore.

## Fuori dal compito
- La doppia rilettura di Copia "nome (2)", Nuova cartella e Annulla in locale (voce a parte).
- "Ricollega" mentre la cartella si sta ancora aprendo (c'era già nella 1.0.0-beta.10).

## Da chiedere a Zyruel
- L'anello di un preferito-file: subito quando il percorso è lento (`slowPath`), o per tutti dopo
  `LOADING_AFTER` come per una cartella? Proposta di Claude: dopo `LOADING_AFTER`, così un file
  locale che si apre subito non lampeggia.
- La copia nascosta con la selezione cambiata: avviso senza cursore (proposta di Claude) o niente
  avviso, scritto in DESIGN §7?

## Fatto quando
- A schermo in z-f-dev: un preferito-file su un percorso di rete di prova spento mostra l'anello
  dopo il clic, prima dell'esito (`prove\` per la rete di prova, come nel prompt 009); con
  `animazioni=0` niente anello che resta acceso.
- Una copia lunga nella stessa cartella, un filtro scritto durante la copia che la nasconde:
  l'esito scelto da Zyruel.
- Zero avvisi MSVC, `/controllo` sui file cambiati, le due voci tolte da `da-sistemare.md`,
  DESIGN.md aggiornato se cambia §5 o §7.
