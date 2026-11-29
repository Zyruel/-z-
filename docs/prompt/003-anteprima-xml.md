# 003 · Anteprima dell'XML: colori e nodi richiudibili
Stato: bozza · Dopo: 002 · In parallelo con: —

## Obiettivo
Nell'anteprima i file XML (.xml, .xaml, .csproj, .props, .svg come testo, .config…) hanno i colori della sintassi e gli elementi che si chiudono e riaprono, con lo stesso motore e lo stesso interruttore del JSON.

## Perché
Seconda fase delle anteprime formattate (vedi 002). Riusa nodi, colori e disegno di 002: qui cambia solo il tokenizer.

## Da leggere
Quello che ha prodotto il 002 (chiuso): DESIGN.md, "Pannello di anteprima", **testo formattato**; ARCHITETTURA.md, "Testo formattato" (`pvJson`, `PvRes::syn` e `nodes`, `pvEachRow` coi nodi chiusi, le misure); in `preview.cpp` il tokenizer `pvJson` è quello da affiancare. La cartella di prova: `prove\json-prova.py`, se c'è già (altrimenti la voce in `docs/da-sistemare.md`).

## Da fare
1. Tokenizer XML sul thread: tag, nomi degli attributi, valori, testo, commenti, CDATA, dichiarazioni; un nodo per elemento che occupa più righe. XML non valido o tagliato: si colora fin dove si può.
2. Quali estensioni sono XML: una tabella sola, accanto a `kTextExt`.

## Fuori dal compito
Validazione, DTD, schema; HTML (da proporre a Zyruel dopo, se serve).

## Da chiedere a Zyruel
Quali estensioni contano come XML oltre a .xml.

## Fatto quando
Le stesse misure di 002 su un XML da 10 KB e da 256 KB, scritte in ARCHITETTURA; zero avvisi con MSVC, `/controllo` sui file cambiati.
