# 069 · La tabella in core/, prima parte: ordine, filtro, valori, gruppi
Stato: pronto · Dopo: — (081 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Ordinamento, filtro per testo e per colonna, valori con i conteggi e gruppi lavorano su righe
qualsiasi, in `core/table.h`, con la sorgente delle righe come parametro di template; i Dettagli di
[z]f la usano con le voci di un `Listing`; ordinare, filtrare e raggruppare 100.000 voci non
peggiora.

## Perché
`locale/piani/motore.md`, "La tabella", "Il modello" (065). È ciò che [z]t chiede di più (063) e
servirà anche al peso delle cartelle e ai file aperti. Le colonne (079) e le righe (080) vengono dopo.

## Da leggere
- `locale/piani/motore.md`, "La tabella" (il modello, i tipi, `TableState`, il programma di misura).
- `docs/z-f/DESIGN.md` di [z]f, filtro per colonna e gruppi; `docs/z-f/ARCHITETTURA.md`, colonne e gruppi.
- `app/z-f/columns.cpp` (righe 136–517), `listing.cpp` (`sortListing`), `app.cpp` (`filterTestInit`
  … `resort`, righe 650–790), `app.h` (`ColValue`, `ColFilter`, `Group`, `TabList`).

## Da fare
1. Prima del codice: `prove\tabella-misura.cpp` come lo descrive il piano (unity build vera di
   [z]f, `Listing` finto di 100.000 voci, mediana di 20 giri), con i numeri di oggi; e il frame in
   Dettagli con `/prova` su una cartella grande. Due giri dello stesso codice danno il rumore.
2. `core/table.h`: `TableValue`, `TableBucket`, `TableFilter` (testi scelti per ogni colonna),
   `TableMatch`, `TableTally`, `TableCount`, `Group`, `TableState`; le funzioni template
   `tableSort`, `tableFilterInto`, `tableValues`, `tableGroupsBuild`.
3. In [z]f: `struct TabList : TableState`; la sorgente `FileRows` (confronto di `sortListing`,
   `colBucket`, `colValueLabel`, `colValueBefore`) in `columns.cpp`; `resort`, `applyFilter`,
   `filterInto`, `colValues`, `groupsBuild` passano dalla tabella; i nomi vecchi spariscono.
4. Rifare le misure del passo 1; `docs/z-f/ARCHITETTURA.md` (parte comune: la tabella; di [z]f: le
   colonne dei file) con i numeri prima e dopo.

## Fuori dal compito
Intestazione, larghezze, menu delle colonne (079); selezione e disegno delle righe (080); colonne o
comportamenti nuovi; le colonne di [z]t (071).

## Da chiedere a Zyruel
Un peggioramento misurato oltre il rumore, prima di tenerlo (principio 2).

## Fatto quando
- Zero avvisi MSVC e zig; le misure del passo 1 prima e dopo nel resoconto, senza peggioramenti.
- `prove/colonne-prova.py` e le prove dei gruppi passano; le prove a mano dei Dettagli rimaste in
  `prove\da-verificare.md`.
- `git grep -nE "\bA\.|Listing|Entry" core/` vuoto.
