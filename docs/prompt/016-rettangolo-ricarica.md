# 016 · Rettangolo dopo una ricarica: punto di partenza giusto, rimappatura in un posto solo
Stato: pronto · Dopo: 015 · In parallelo con: —

## Obiettivo
Un rettangolo di selezione che continua dopo una ricarica riparte dalla voce dove era partito, e
la rimappatura per nome di selezione e ancora sta in una funzione sola.

## Perché
Due voci di `docs/da-sistemare.md` dalle correzioni dell'1/12, da correggere prima della
1.0.0-beta.11. Visto a schermo: partito da file-30, dopo un file nuovo in cima la selezione è
file-25…29, perché `MQ.x0`/`MQ.y0` restano coordinate del contenuto. E `mqReload` ripete lo
schema di `listReload` (selezione e ancora da un Listing vecchio a uno nuovo per `lowerName`):
principio 4, niente duplicazioni.

## Da leggere
- `src/listmouse.cpp`: `mqPress`, `mqReload`, `mqCancel`, `drawMarquee`.
- `src/app.cpp`: `listReload` (la chiamata a `mqReload` col Listing vecchio ancora vivo).
- `src/app.cpp`: `itemRect`, `scrollOffset` (le voci passano da lì, mai da `rowH`);
  `src/listmouse.cpp`: `toContent`.
- ARCHITETTURA.md, la parte del rettangolo di selezione.

## Da fare
1. Una funzione in `app.cpp` che porta selezione (vettore di flag) e ancora da un Listing vecchio
   a uno nuovo per nome; la usano `listReload` e `mqReload`.
2. In `mqPress` ricordare il nome della voce di partenza (se il clic è su una voce; sullo spazio
   vuoto la voce più vicina, o niente). In `mqReload`, a layout fatto, spostare `MQ.y0` (in
   Elenco `MQ.x0`) di quanto si è spostata la sua cella. Anche nell'anteprima di una cartella
   (`MQ.preview`, `PaneScope`).

## Fuori dal compito
- Le prove con Ctrl, Shift ed Esc durante il rettangolo: restano a Zyruel
  (`prove\da-verificare.md`, sezione delle sei correzioni dell'1/12).

## Fatto quando
- A schermo in z-f-dev, cartella di prova ordinata per nome: rettangolo da file-30 in giù, un file
  creato da Bash in cima durante il trascinamento: la selezione parte ancora da file-30. Lo stesso
  in Elenco e nell'anteprima di una cartella (questa prova si spunta in `da-verificare.md`).
- La selezione di una ricarica senza rettangolo resta com'era (Canc da fuori, file nuovi).
- Zero avvisi MSVC, `/controllo` sui file cambiati, le due voci tolte da `da-sistemare.md`,
  ARCHITETTURA.md aggiornato.
