# 230 · [z]t: pannello di dettaglio, tooltip e testi, le sei voci da sistemare
Stato: pronto · Dopo: 229 · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Le sei voci di [z]t su ciò che si legge (pannello, tooltip, colori, caricamento) sono corrette, o hanno il motivo scritto per restare.

## Perché
Prima del primo rilascio di [z]t le voci aperte sono più di 15 (`/rilascio` §2): si raccolgono per area.

## Da leggere
`docs/z-f/da-sistemare.md`, le voci "[z]t: il PID dei Servizi in `C_ACCENT`", "il tooltip di un processo che non si apre",
"il gesto del bordo del pannello è rifatto a mano", "i testi troncati del pannello di dettaglio", "Servizi e App di avvio
non dicono che stanno caricando", "il nome lungo di un gruppo si rimisura". `app/z-t/dettaglio.cpp`,
`app/z-t/colonne.cpp` (`groupLabel`), `app/z-t/servizi.cpp`. DESIGN comune §4 e §6, DESIGN di [z]t §4, §6 e §7.

## Da fare
1. Chiedere le quattro scelte (sotto) con `/zw:decide`, prima del codice.
2. Ogni voce con `/zw:fix`. Il nome dei gruppi si misura prima: se non pesa, la voce si toglie con la misura.
3. Per il bordo del pannello guardare come fa [z]f con l'anteprima (D-045).

## Fuori dal compito
Le voci dei prompt 231 e 232. Il motore (`core/`): una modifica che serve lì si scrive, non si fa.

## Da chiedere a Zyruel
- PID sulla riga selezionata: un accento per la selezione in `theme.h`, o 3,5:1 accettato e scritto nel DESIGN.
- Tooltip di un processo che non si apre: la riga «Accesso negato» come nel pannello, o toglierla dal DESIGN.
- Doppio clic sul bordo del pannello: rimette la larghezza predefinita come in [z]f, o niente.
- Testi troncati del pannello: il tooltip col testo intero, o l'eccezione scritta nel DESIGN.

## Fatto quando
Zero avvisi, casi nuovi e toccati passati, voci tolte da `da-sistemare.md`, `docs/z-t/NOVITA.md` aggiornato.
