# 028 · Cartelle affiancate: design e piano
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Le cartelle affiancate (fino a 4 liste nella finestra) hanno le scelte di design di Zyruel scritte
in `docs/DESIGN.md` §10 "Elementi previsti" e un piano in fasi diviso in prompt pronti nella coda.
Nessun codice.

## Perché
Idea di Zyruel del 30/11 (`docs/idee.md`, "Finestre" › "Cartelle affiancate"): la voce stessa dice
"prima un piano in più fasi e le scelte di design con Zyruel", perché è il lavoro più grande
dell'elenco. Va anche verso la sua preferenza per "tutto in una finestra" (stessa sezione).

## Da leggere
- `docs/idee.md`, sezione "Finestre" e "Navigazione dentro l'anteprima" (stessa barra del percorso).
- `docs/DESIGN.md` §7: "Composizione della finestra", "Barra del titolo", "Profili", "Barra del
  percorso", "Pannello di anteprima", "Barra di stato", "Trascinamento dei file"; §10.
- `docs/ARCHITETTURA.md`: "Schede", "Percorso a segmenti e Vai a", "Tooltip e anteprima" (la
  cartella nell'anteprima come seconda lista), "Trascinamento".
- `src/app.h`: `ListPane` (l'anteprima) e `App A`, che ne ripete i campi accanto a quelli della
  finestra; `paneSwap` li scambia uno per uno; `PaneScope` (con `g_paneAfter`:
  navigazione, schede e layout chiesti dentro uno scope si rimandano), `TabState`; `src/crumbs.cpp`:
  lo stato `CB` della barra del percorso, uno solo.

## Da fare
1. Misurare la superficie: quali moduli usano `A` e per cosa (31 file .cpp su 36 contengono `A.`,
   conteggio grezzo del 03/12), quali parti di `App` oltre a `ListPane` sono per lista (cartella,
   cronologia, schede, percorso), cosa assume "la" lista (comandi, Incolla, scorciatoie, sidebar).
   Proporre il modello: N `ListPane` con un indice attivo, generalizzando `PaneScope`, o altro.
2. Le scelte di Zyruel (sotto), una per domanda, con un disegno a caratteri come quelli di
   "Composizione della finestra" per ogni opzione.
3. Scrivere le scelte in DESIGN.md §10 (con i non scelti in `docs/idee.md`) e il piano in fasi:
   ogni fase un prompt (dal primo numero libero) che compila senza avvisi e lascia [z]f usabile, con dipendenze.
4. Una stima della memoria per lista in più (una `Listing` e le sue icone, nessun device): da
   misurare in una fase, non ora.

## Fuori dal compito
Codice; il processo unico e il launcher nella tray (le altre due idee di "Finestre"); la
navigazione dentro l'anteprima, se non come scelta legata (stessa barra del percorso).

## Esempio portato da Zyruel (4/12)
Due screenshot di un altro file manager (in chat, sessione del 038): ogni lista ha la sua fila di
schede, le sue frecce e il suo percorso; il menu ⋮ di una lista ha "Dividi a destra" (Ctrl+Maiusc+S)
e "Dividi in basso" (Ctrl+S), che dividono la lista su cui si è. Dividendo più volte si arriva a
disposizioni libere: nello screenshot due liste sopra e tre sotto. Parole di Zyruel: "fa più di
quello che ho chiesto io"; la sua idea è "la suddivisione in finestre da 1 a 4 all'interno della
stessa sessione come se fosse una gestione del desktop dove disponi le app in posizioni finite
dello schermo", cioè disposizioni fisse da scegliere (come le zone di un gestore delle finestre del
desktop), non divisioni a piacere. Da confermare con lui nelle domande qui sotto (Disposizioni).

## Da chiedere a Zyruel
- Disposizioni: affiancate, una sotto l'altra, 2×2; come si divide e si richiude una lista.
- Come si vede quale lista è attiva (tastiera, comandi, barra laterale vanno a lei).
- Schede: una fila per lista o una per finestra.
- Barra del percorso: una per lista o una sola della lista attiva.
- Anteprima: una per la finestra (segue la lista attiva) o una per lista.
- Profili: tengono anche la divisione e le cartelle di ogni lista?
- Trascinare tra due liste: copia o spostamento come oggi tra cartelle (`drag.cpp`)?

## Fatto quando
- DESIGN.md §10 descrive le cartelle affiancate con le scelte segnate "Deciso" e il motivo.
- `docs/idee.md` tiene le opzioni non scelte; la voce rimanda al piano.
- I prompt delle fasi sono in `docs/prompt/` con le righe nella coda e le dipendenze.
