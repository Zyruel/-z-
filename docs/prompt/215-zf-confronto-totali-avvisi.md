# 215 · [z]f: i totali dell'altro lato del confronto, e cinque correzioni piccole
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Nel confronto i due lati hanno sempre totali e destinazioni, e le altre cinque voci qui sotto sono chiuse.

## Perché
Voci di `docs/z-f/da-sistemare.md` su `dev-zf`. I punti 4–6 erano «Da decidere»: casi di confine senza perdita di dati, decisi
da Claude il 28/12/2026 come *Proposta* (regola di `CLAUDE.md`, "Il lavoro"); nel DESIGN si scrivono con quella marca.

## Da leggere
Le voci per intero; `app/z-f/dirsize.cpp` (`dsMayQueue`, `dirSizeQueueCurrent`), `app/z-f/links.cpp` (`linksQueueCurrent`,
`bgQueuesActivated`); DESIGN di [z]f §7 («Riquadri non attivi», «Ciò che si sta rinominando…») e §10.

## Da fare
Prima `git merge dev-core` (il 214). Poi, con `/zw:fix`, una voce alla volta:
1. **Totali e destinazioni dell'altro lato:** le voci «La coda delle dimensioni e delle destinazioni non conta l'altro riquadro»
   e «`cache-altro-lato` fallisce a volte» (con le tre sottocartelle identiche) hanno forse la stessa causa: prima si trova,
   poi si corregge. Regola: una finestra in secondo piano finisce il conto quando si torna da lei (DESIGN §7), quindi
   portarla davanti basta per tutti e due i lati. Se le cause sono due, si dice.
2. `cmpCursorFollow` usa `tableSlotNearest` e `appSettingsText` il valore del motore per la barra laterale
   (`Sidebar::savedVisible`, da `A.cmpSideWas`), al posto del codice a mano.
3. «Icona non tolta» del menu dell'icona usa l'avviso a comparsa del motore (come `popupError`, `pair.cpp`), senza aprire
   una finestra: attenzione a chi vive quanto il processo che lo mostra. Gli altri usi di `launcherNotice` non cambiano.
4. Con la casella del nome aperta, trascinando sulla sua riga il cursore è il divieto, come dice già il DESIGN: l'etichetta
   non promette più «Sposta in …».
5. «Per contenuto» con un lato su disco ottico legge un file alla volta; la rete resta a 32. Si prova la scelta del numero,
   non la velocità (non c'è un disco).
6. Solo DESIGN: il tooltip non torna da solo se il menu si chiude col mouse fermo (compare al primo movimento); nel confronto
   il filtro vuoto e non in uso si stringe per far posto all'avanzamento.

## Fuori dal compito
Le altre regole della rinomina (213 e `7808ab7`); gli script di prova che falliscono a volte e la pulizia di `da-sistemare.md` (216).

## Da chiedere a Zyruel
Niente: una scelta che spunta diventa una voce «Da decidere».

## Fatto quando
Ogni punto di codice ha il caso che falliva e ora passa (il punto 1 con almeno 10 lanci di fila di `cache-altro-lato`), zero
avvisi con MSVC e zig, `/controllo` sul codice toccato, le voci chiuse tolte da `da-sistemare.md`.
