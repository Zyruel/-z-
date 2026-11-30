# 012 · File tra i preferiti
Stato: pronto · Dopo: 011 (gli stessi documenti) · In parallelo con: —

## Obiettivo
Un file si aggiunge ai preferiti della barra laterale come una cartella, e il clic lo apre con la
sua app.

## Perché
Richiesta di Zyruel del 30/11/2026.

## Da leggere
- `src/sidebar.cpp`: `readFavFile` e il formato di `preferiti.txt` (in cima al file), `favToggle`,
  `favMouseUp` (il clic), `sideSlowThread` (per ogni preferito già un `GetFileAttributesW`), il
  disegno della voce (icona `iconForKey(L"<dir>"…)`, spazio, glifo "non raggiungibile").
- `src/menu.cpp`: `selectedFolder`, `M_FAV_SEL`, il menu di una voce della barra (`menuOpenSide`).
- `src/app.cpp`: `openSelected` (come si apre un file: `openThread` in `shell.cpp`; uno zip si apre
  come una cartella). `src/drag.cpp`: la barra come destinazione (`DT_SIDE`).
- DESIGN.md: la barra laterale e i preferiti.

## Da fare
1. "Aggiungi ai preferiti" anche con un file selezionato (`M_FAV_SEL`, il menu della lista).
2. Che un preferito è un file lo si sa senza toccare il disco al primo frame: proposta, un terzo
   campo facoltativo in `preferiti.txt` scritto quando si aggiunge (le righe vecchie restano
   cartelle); `sideSlowThread` lo corregge con gli attributi che legge già.
3. Il clic su un preferito-file lo apre come il doppio clic nella lista (stesso codice, sul
   thread); uno zip si apre come una cartella. L'icona è quella del file (`drawIcon`).
4. Ogni punto che presume una cartella, guardato per un file: rilascio di file sopra la voce
   (un file non è una destinazione), pillola della cartella corrente, Ctrl+clic e clic centrale
   (nuova scheda), menu della voce, tooltip, glifo e "Ricollega…" per un file su una rete spenta.
5. Misurare l'avvio (`/prova`): nessun costo in più al primo frame.

## Fuori dal compito
- Le cartelle affiancate e i profili (`idee.md`).

## Da chiedere a Zyruel
- Ctrl+clic o clic centrale su un preferito-file: lo apre come il clic, o apre in una nuova scheda
  la cartella che lo contiene con il file selezionato.
- Nel menu della voce, "Apri percorso file" (la cartella che lo contiene, con il file selezionato).

## Fatto quando
- Un file e uno zip aggiunti dalla lista compaiono tra i preferiti con la loro icona, si aprono col
  clic, si spostano e si tolgono come le cartelle, restano dopo il riavvio.
- Un `preferiti.txt` vecchio si legge come prima.
- Zero avvisi MSVC, avvio misurato e registro controllato, `/controllo`, DESIGN.md,
  ARCHITETTURA.md, NOVITA.md e README ("Cosa sa fare") aggiornati.
