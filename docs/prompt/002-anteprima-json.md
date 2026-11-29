# 002 · Anteprima del JSON: colori e nodi richiudibili
Stato: pronto · Dopo: 001 · In parallelo con: —

## Obiettivo
Nell'anteprima un file .json (e .jsonc) ha i colori della sintassi e oggetti e array che si chiudono e riaprono, con un interruttore nelle opzioni, misurato.

## Perché
Idea di Zyruel (29/11/2026): leggere meglio i file comuni. Valutata come plugin scaricabile e scartata: una DLL costa più della funzione (interfaccia stabile, firma, aggiornamento, crash nel processo). Va dentro l'exe se supera tre misure: peso dell'exe, memoria, oggetti GDI (fase 0: le righe del peso in F12). Sblocca 003 (XML) con lo stesso motore dei nodi. Dopo 001 (selezione del testo nell'anteprima), che tocca lo stesso disegno in `drawPvText`: i colori vanno d'accordo con la selezione.

## Da leggere
DESIGN.md, "Pannello di anteprima"; ARCHITETTURA.md, "Tooltip e anteprima"; `preview.cpp` (`pvText`, `pvLines`, `drawPvText`, `pvWrap`).

## Da fare
1. Prima del codice: l'aspetto dei nodi in DESIGN.md (triangolino o altro, dove, clic, tastiera, riga di un nodo chiuso con "…" e il numero di voci), da far confermare a Zyruel.
2. Sul thread, dopo `pvLines`: un tokenizer che dà a ogni pezzo di riga una classe (chiave, stringa, numero, true/false/null, punteggiatura) come intervalli, non un byte per carattere, e per ogni riga l'inizio e la fine del nodo. Un JSON non valido o tagliato a 256 KB si colora fin dove si può, senza errori.
3. Colori in `theme.h` (chiari e scuri), disegno in `drawPvText` con `drawMono` a pezzi; righe nascoste dei nodi chiusi saltate da scorrimento, a capo e barra di scorrimento.
4. Interruttore nelle opzioni, sezione dell'anteprima; spento = il testo di oggi.

## Fuori dal compito
XML e Markdown (003, 004); riformattare un JSON minimizzato (si propone a Zyruel, con il costo).

## Da chiedere a Zyruel
L'aspetto dei nodi (passo 1); se un nodo chiuso resta chiuso tornando sullo stesso file.

## Fatto quando
Misurati e scritti in ARCHITETTURA ("Misurato:"): dimensione dell'exe prima e dopo (MSVC), `decodeMs` su file da 10 KB e 256 KB, frame con un JSON grande a schermo, memoria e oggetti GDI in F12 prima e dopo (GDI invariati). Zero avvisi con MSVC, `/controllo` sui file cambiati.
