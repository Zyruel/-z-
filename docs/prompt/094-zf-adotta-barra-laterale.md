# 094 · [z]f adotta la barra laterale del motore
Stato: in corso · ramo `dev-zf` · Dopo: — (il 093 è chiuso) · In parallelo con: 095 (file diversi: `app/z-f/` e `app/z-t/`; i documenti sono su due rami) · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
[z]f disegna la sua barra laterale con il componente del motore (superficie, titolo, riga, barra
d'uso, bordo): stesso aspetto e stesso comportamento di prima, ma le regole stanno in `core/`.

## Perché
Il 093 ha messo nel motore il componente che [z]t userà; finché [z]f tiene la sua copia, lo stesso
disegno esiste in due posti (CLAUDE.md, principio 4).

## Da leggere
- `docs/core/DESIGN.md` e il componente in `core/` (093); `app/z-f/sidebar.cpp` (`drawSidebar`,
  `sideHit`, `sideMaxScroll`), i campi `side*` di `app/z-f/app.h`, i bordi in `app/z-f/listmouse.cpp`;
- `docs/z-f/ARCHITETTURA.md` e `docs/z-f/DESIGN.md`, "Barra laterale";
- `docs/z-f/idee.md`, "La barra laterale del motore: le strade non prese": l'elenco di ciò che il 094
  toglie (campi, chiavi, `EDGE_SIDE`, `sideMaxW`, `iconCol`, `USE_FULL`).

## Da fare
1. Nella cartella del ramo: `git merge dev`, poi `git merge dev-core`; [z]f deve tornare a compilare.
   Conflitti nei documenti: si tengono le due parti.
2. `drawSidebar` e il resto (hit test, scorrimento, hover, bordo trascinabile) passano dal componente;
   restano in [z]f preferiti, cestino e "Togli?", glifo di rete e anello, le icone delle voci. Le
   misure `SIDE_*` e i campi `side*` comuni escono da `app/z-f/`.
3. Le chiavi `barra_laterale` e `barra_laterale_larghezza` le scrive e le legge ora il motore in
   `impostazioni.txt`: `appSettingsText` non le scrive più (oggi sarebbero due volte). Ma viaggiano anche
   nei profili, in `schede.txt` e nel riavvio (`winPrevText`, `winPrevKey`, `panePrevLine` in
   `app/z-f/settings.cpp`): lì restano, e leggono e scrivono `UI.sidebar`, con lo stesso massimo del
   motore (`COL_MAX`, non più 8000). Prova: un profilo salvato con la barra nascosta la riapre nascosta.
4. Il cestino dei preferiti segue l'hover della barra (`favTrashIn`, oggi `A.sideFade`): passa a
   `UI.sidebar.fade`, così entra in dissolvenza come prima.
5. Zero avvisi con MSVC e zig; `/prova`; `/controllo` sui file cambiati.
6. Documenti: `docs/z-f/ARCHITETTURA.md` (tabella dei moduli e "Barra laterale"), `docs/z-f/DESIGN.md`
   ("Barra laterale" rimanda al comune per ciò che è passato al motore).

## Fuori dal compito
Aspetto, testi e posizioni della barra di [z]f non cambiano; nessuna regola nuova.

## Da chiedere a Zyruel
Niente, se il motore ha le regole di oggi. Dove ne ha di diverse da quelle di [z]f, lo si dice a
Zyruel con un caso concreto.

## Fatto quando
Zero avvisi con MSVC e zig; le prove a schermo della barra (voce sotto il mouse, cartella corrente e
unità che la contiene, barra d'uso e il rosso oltre il 90%, "Preferiti" e "Questo PC" con la freccia,
scorrimento, bordo trascinato, riordinare e togliere un preferito, glifo non raggiungibile, barra
nascosta e larghezza dopo un riavvio e in un profilo) danno quello di prima; in `impostazioni.txt` le
due chiavi della barra una volta sola; in `sidebar.cpp` non resta disegno duplicato del motore.
