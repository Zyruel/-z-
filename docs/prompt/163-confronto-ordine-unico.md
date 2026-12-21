# 163 · Il confronto: un ordine solo per le due cartelle
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f` (il motore, se serve, su `dev-core`)

## Obiettivo
Nella finestra del confronto le righe si ordinano come unione delle due cartelle, con un ordine solo, uguale per i due lati: cambiare il riquadro attivo non sposta nessuna riga.

## Perché
Provando la 1.0.0-beta.16 a mano (21/12/2026) Zyruel ha visto che con il riquadro attivo a sinistra la voce solo-sinistra sta in alto, con quello a destra in fondo: «diventa problematico spostare cose se cambia l'ordinamento». Ha deciso: «l'ordine dovrebbe essere dato dall'insieme delle due cartelle». La scelta del 19/12 (prompt 146, «comanda il riquadro attivo») è sostituita; la nuova è in `locale/scelte-design.md`.

## Da leggere
- `docs/z-f/DESIGN.md` §7 «Righe allineate» (*Ordine, gruppi e filtri*, *Segni e menu del filtro*, *Colonna nascosta e filtro*) e §10.
- `app/z-f/compare.cpp`: le righe unite (`CmpRows`, `bucket`), `cmpLeadChanged`, `cmpFixAll`, `cmpScrollFollow`, `cmpColEachRow`; `core/table-rows.cpp`: la mappa dei posti (`TableState::slot`, `tableSlot*`).
- `docs/z-f/ARCHITETTURA.md`, la sezione del confronto e «Scorrimento comune».

## Da fare
Con `/zw:fix`, prima i casi che la modifica tocca (cambio di riquadro attivo, filtro per testo e per Stato, gruppi, ordine per ogni colonna, scorrimento comune, selezione e cursore, Copia → e ←, una cartella riletta):
1. L'ordine delle righe è uno, calcolato sull'unione per nome delle due liste: per Nome come ora; per Data modifica, Data creazione e Dimensione decide il valore più recente o più grande dei due lati (una riga da un lato solo usa il suo); in caso di parità il nome. Le cartelle prima dei file, come adesso.
2. Il riquadro attivo non entra più nell'ordine: le righe non cambiano posto quando cambia il riquadro attivo, e la colonna cliccata (qualunque lato) cambia l'ordine di tutti e due.
3. Gruppi e filtri: stessa regola, uno per la coppia. **Prima di scriverla, `/zw:decide`** (vedi «Da chiedere»).
4. Aggiornare DESIGN §7 (*Ordine, gruppi e filtri*, *Segni e menu del filtro*, *Colonna nascosta e filtro*), ARCHITETTURA e le prove (`confronto-prova.py`, prove di `gesti` e `gruppi` che cambiano riquadro attivo), con una misura dell'ordinamento a 100.000 voci per lato.

## Fuori dal compito
Lo stato di ogni voce, la colonna di mezzo, Copia → e ←, «Per contenuto»: non cambiano. Le voci di `da-sistemare.md` del confronto sono nel prompt 162.

## Da chiedere a Zyruel
- Filtro per testo e per Stato: vale per tutta la coppia (una riga sparisce da tutti e due i lati se non passa da nessuno), o ognuno filtra il suo lato lasciando gli spazi vuoti? Lo stesso per i gruppi (il titolo del gruppo è uno solo, in mezzo?).
- Il segno dell'ordine e dell'imbuto nell'intestazione: su tutti e due i lati, o solo su quello cliccato.

## Fatto quando
- Con il riquadro attivo a sinistra e poi a destra le righe stanno ferme (prova con `prove\finestra-prova.py`, due foto uguali).
- Le colonne Nome, Data modifica, Data creazione e Dimensione ordinano l'unione come deciso; zero avvisi MSVC, `/controllo` sul codice toccato.
