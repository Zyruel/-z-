# 065 · Il motore della suite: piano dell'estrazione (design)
Stato: bozza · Dopo: 064 · In parallelo con: — · Esecuzione: —

## Obiettivo
Un piano in `locale/piani/motore.md` dice, funzione per funzione, cosa va nel motore comune, come
si separa lo stato dell'interfaccia da `A`, com'è fatta la tabella generica, e in che ordine; i
prompt 066–069 hanno i passi e diventano "pronto". Nessun codice.

## Perché
`docs/idee.md`, "Altre app con lo stesso motore". Il motore si disegna su ciò che [z]t chiede
davvero (063, chiuso), non a vuoto. Bozza finché 064 non è chiuso.

## Da leggere
- `docs/idee.md`, le due sezioni della suite; le richieste di [z]t al motore in
  `docs/z-t/ARCHITETTURA.md`, "Cosa chiede al motore" (tabella con righe per chiave e ordine fermo,
  barra laterale, dettaglio, conferma sul posto, lavoro periodico, grafici); D-012–D-015 in
  `locale/decisioni.md` (repository, nome, versioni, code).
- `src/app.h`: `t_app` e `#define A` (righe 649–650), `struct App : PaneState` (riga 395), `px()` (riga 759).
- `src/render.cpp` righe 1–260 (le primitive), `src/menu.cpp`, `src/tooltip.cpp`, `src/chrome.cpp`,
  `src/columns.cpp`, `src/listmouse.cpp`, `src/settings.cpp`, `src/update.cpp`, `src/main.cpp`.

## Da fare
1. Rifare le misure del 10/12/2026 (righe con `A.` per file: 0 in `gfx.cpp`, `text.cpp`,
   `zip.cpp`, `lnk.cpp`, `runcmd.cpp`; 326 in `render.cpp`, di cui 119 `A.cur`; 126 in `menu.cpp`)
   e quali campi di `A` usa ogni funzione candidata.
2. Lo stato dell'interfaccia: i campi comuni (`hwnd`, `scale`, `themeLight`, `dirty`,
   `animActive`, `menu`…) in una struttura sua con un suo puntatore per thread. Proposta da
   verificare: `App` la eredita, così il codice di [z]f che scrive `A.scale` non cambia e solo il
   motore usa il nome nuovo. Dire quante righe cambiano davvero.
3. Le funzioni del motore, per file d'origine: primitive di `render.cpp` (`panelEnter`,
   `drawPanel`, `drawPanelScroll`/`H`, `panelThumb`, `drawSpinner`, `drawTextRight`, barre in fondo),
   la parte generica di `menu.cpp`, il disegno del tooltip, `notice`, la cornice, il ciclo dei
   messaggi e il pannello F12 di `main.cpp`, `saveDataAsync`, `update.cpp` con repository e
   prefisso del tag come parametri, il componente dei thread (060–062).
4. La tabella generica da `columns.cpp` e `listmouse.cpp`: oggi lavora su `Entry` e `Listing`
   (`colText`, `colBucket`, `colMatches`). Una colonna con una funzione che legge il valore della
   riga; ordinamento, filtro per valore, gruppi, colonne ridimensionabili. Requisito: in [z]f
   ordinare e filtrare 100.000 voci non peggiora (misurarlo prima, con un programma in `prove\`).
5. L'ordine (066 spostamento, 067 stato, 068 primitive, 069 tabella) e i passi in quei prompt.

## Fuori dal compito
Codice; le funzioni di [z]f che nessun'altra app usa (restano in `app/z-f/`).

## Da chiedere a Zyruel
Solo se il piano prevede un peggioramento misurabile, o un cambio di comportamento visibile.

## Fatto quando
- `locale/piani/motore.md` ha l'elenco delle funzioni con file d'origine e destinazione, il design
  dello stato e della tabella, le misure di partenza.
- 066–069 sono "pronto" con file e passi.
