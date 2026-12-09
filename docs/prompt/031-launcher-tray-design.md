# 031 · I preferiti come launcher dall'area di notifica: design e piano
Stato: pronto · Dopo: 030 · In parallelo con: — · Esecuzione: —

## Obiettivo
Il launcher nell'area di notifica ha le scelte di Zyruel in `docs/DESIGN.md` §10 e un piano in
fasi diviso in prompt, oppure è scartato con il motivo in `docs/idee.md`.

## Perché
Idea di Zyruel del 02/12 (`docs/idee.md`, "Finestre" › "I preferiti come launcher"): un'icona
fissa vicino all'orologio, un clic apre un menu con i preferiti (cartelle in [z]f, file e
programmi con la loro app). Viene dopo il 030 perché il processo che tiene l'icona dipende da lì.

## Da leggere
- La voce in `idee.md` (cosa c'è già e cosa servirebbe, verificato il 02/12) e l'esito del 030.
- `docs/DESIGN.md` §7: "Menu contestuale", "Barra laterale" (i preferiti), principi §1.
- `docs/ARCHITETTURA.md`, "Barra laterale": il formato di `preferiti.txt`.
- `src/chrome.cpp:195` (`TrackPopupMenu`, l'unico menu di Windows dell'interfaccia nostra).

## Da fare
1. Misurare quanto pesa un processo con la sola icona e un menu di Windows: un programma in
   `prove\` con `Shell_NotifyIcon` (oggi non usata in [z]f) e `prove\memoria.ps1`.
2. Le scelte di Zyruel (sotto), con il costo misurato e, per il menu, un disegno a caratteri.
3. Scrivere le scelte in DESIGN.md §10 (i non scelti in `idee.md`) e le fasi come prompt: i
   gruppi di preferiti (formato di `preferiti.txt`, barra laterale) sono una fase a sé, prima del
   menu che li mostra come sottomenu.

## Fuori dal compito
Codice di [z]f; scrivere nel registro (anche l'avvio con Windows: lo prova Zyruel, CLAUDE.md).

## Da chiedere a Zyruel
- Chi tiene l'icona: il processo unico del 030, o un processo leggero a parte sempre acceso.
- Il menu: il nostro (`menuAdd` in una finestra senza cornice, senza sottomenu oggi) o quello
  di Windows (`TrackPopupMenu`, sottomenu già pronti, fuori dal nostro stile).
- I gruppi di preferiti: sì o no, e come si vedono nella barra laterale.
- L'avvio con Windows: un'opzione nostra, o niente.
- Le voci fisse in fondo al menu ("Configurazione…" apre le opzioni? "Chiudi").

## Fatto quando
- DESIGN.md §10 ha le scelte segnate "Deciso" con il motivo, la misura è in ARCHITETTURA.md, e i
  prompt delle fasi sono nella coda; oppure `idee.md` dice che è scartato, con il motivo.
