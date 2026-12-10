# 069 · La tabella generica in core/, usata dai Dettagli di [z]f
Stato: bozza · Dopo: 068 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Colonne, ordinamento, filtro per valore, gruppi e colonne ridimensionabili lavorano su righe
qualsiasi, in `core/`; i Dettagli di [z]f la usano con le colonne dei file; ordinare, filtrare e
disegnare non peggiorano.

## Perché
`locale/piani/motore.md`, "tabella" (065). È ciò che [z]t chiede di più (063) ed è il pezzo che
servirà anche al peso delle cartelle e ai file aperti. Oggi `src/columns.cpp` lavora su `Entry` e
`Listing` (`colText`, `colBucket`, `colMatches`, `ColFilter`, `colValues`).

## Da leggere
- `locale/piani/motore.md`, il design della tabella e le misure di partenza.
- `docs/DESIGN.md`, Dettagli, filtro per colonna e gruppi; `docs/ARCHITETTURA.md`, colonne e gruppi.
- `columns.cpp`, `listmouse.cpp`, `app.cpp` (`groupsPlace`, `itemAlong`, `filterInto`).

## Da fare
1. Prima del codice: il programma di misura del piano (`prove\`), con i numeri di oggi su 100.000
   voci (ordinare, filtrare, costruire i gruppi) e il costo del frame in Dettagli.
2. La tabella in `core/` come la disegna il piano; le colonne dei file restano in `app/z-f/` e
   leggono `Entry`.
3. [z]f passa alla tabella nuova; le funzioni vecchie spariscono (niente doppioni).
4. Rifare le misure del punto 1; `docs/ARCHITETTURA.md` con i numeri nuovi.

## Fuori dal compito
Colonne nuove o comportamenti nuovi; le colonne di [z]t (071).

## Da chiedere a Zyruel
Un peggioramento misurato oltre il rumore, prima di tenerlo (principio 2).

## Fatto quando
- Zero avvisi MSVC e zig; misure del punto 1 prima e dopo nel resoconto, senza peggioramenti.
- `prove/colonne-prova.py` e le prove dei gruppi passano; le prove a mano dei Dettagli rimaste in
  `prove\da-verificare.md`.
