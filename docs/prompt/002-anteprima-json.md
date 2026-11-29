# 002 · Anteprima del JSON: colori e nodi richiudibili
Stato: pronto · Dopo: 001 · In parallelo con: —

## Obiettivo
Nell'anteprima un file .json (e .jsonc) ha i colori della sintassi e oggetti e array che si chiudono e riaprono, con un interruttore nelle opzioni, misurato.

## Perché
Idea di Zyruel (29/11/2026): leggere meglio i file comuni. Valutata come plugin scaricabile e scartata: una DLL costa più della funzione (interfaccia stabile, firma, aggiornamento, crash nel processo). Va dentro l'exe se supera tre misure: peso dell'exe, memoria, oggetti GDI (fase 0: le righe del peso in F12). Sblocca 003 (XML) con lo stesso motore dei nodi. Dopo 001 (selezione del testo nell'anteprima), che tocca lo stesso disegno in `drawPvText`: i colori vanno d'accordo con la selezione.

## Da leggere
DESIGN.md, "Pannello di anteprima"; ARCHITETTURA.md, "Tooltip e anteprima"; `preview.cpp` (`pvText`, `pvLines`, `drawPvText`, `pvWrap`).

## Da fare
1. Prima del codice: l'aspetto dei nodi in DESIGN.md, come deciso qui sotto.
2. Sul thread, dopo `pvLines`: un tokenizer che dà a ogni pezzo di riga una classe (chiave, stringa, numero, true/false/null, punteggiatura) come intervalli, non un byte per carattere, e per ogni riga l'inizio e la fine del nodo. Un JSON non valido o tagliato a 256 KB si colora fin dove si può, senza errori.
3. Colori in `theme.h` (chiari e scuri), disegno in `drawPvText` con `drawMono` a pezzi; righe nascoste dei nodi chiusi saltate da scorrimento, a capo e barra di scorrimento.
4. Interruttore nelle opzioni, sezione dell'anteprima; spento = il testo di oggi.

## Fuori dal compito
XML e Markdown (003, 004); riformattare un JSON minimizzato (si propone a Zyruel, con il costo).

## Deciso da Zyruel (29 novembre 2026)
- Nodi: un **quadratino con + (chiuso, si apre) e − (aperto, si chiude)** a sinistra della riga
  che apre un oggetto o un array su più righe; quadratino `C_FAINT` e segno `C_DIM`, sotto il mouse
  fondo `C_HOVER` sulla riga, quadratino `C_DIM` e segno `C_TEXT`. In DESIGN.md è un'eccezione
  per gli alberi di testo (gruppi e barra laterale restano con ˅/›). Scartato: le frecce dei gruppi.
- Clic su tutta la riga che apre il nodo; niente tastiera (come i gruppi). Nodo chiuso:
  `"scripts": { … 4 voci },` con "… 4 voci" in `C_DIM` (1 voce / N voci).
- Tornando sullo stesso file dopo averne guardati altri si riapre tutto, come lo scorrimento
  (scartato: ricordarli finché [z]f è aperto). Quando lo stesso file si rilegge da solo (un log
  che cresce) i nodi chiusi restano.
- Tema scuro: chiave #9CDCFE, stringa #CE9178, numero #B5CEA8, true/false/null #569CD6,
  punteggiatura `C_DIM` (scartata: una tavolozza più sobria con le chiavi in `C_TEXT`).

## Da chiedere a Zyruel
I colori del tema chiaro. Proposta, della stessa famiglia: chiave #0451A5, stringa #A31515,
numero #098658, true/false/null #0000FF (contrasti da misurare su `C_BG` chiaro).
L'interruttore nelle opzioni è acceso all'inizio (default proposto, da dire in una riga).

## Fatto quando
Misurati e scritti in ARCHITETTURA ("Misurato:"): dimensione dell'exe prima e dopo (MSVC), `decodeMs` su file da 10 KB e 256 KB, frame con un JSON grande a schermo, memoria e oggetti GDI in F12 prima e dopo (GDI invariati). Zero avvisi con MSVC, `/controllo` sui file cambiati.
