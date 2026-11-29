# 010 · Misure mancanti e tema all'avvio
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Il cambio di tema, "Ricollega…" e Ctrl+C di un Markdown grande hanno una misura e la riga
"Misurato" in ARCHITETTURA, e si sa se il tema scelto a mano arriva tardi all'avvio (n. 29 e 30
di `docs/da-sistemare.md`), con la correzione se serve.

## Perché
Principio 2 di `CLAUDE.md`: ogni funzione nuova si misura. La revisione del 29/11 ha trovato tre
funzioni della 1.0.0-beta.10 senza misura e un dubbio sul tema all'avvio. Zyruel il 30/11 ha
scelto di fare le voci un gruppo per sessione.

## Da leggere
- `docs/da-sistemare.md`, "Misure" (n. 29 e 30).
- ARCHITETTURA.md: "Misure e diagnostica", "Avvio, finestra e rendering" (la parte "Tema"), "File
  di [z]f e impostazioni" (quando arriva `impostazioni.txt`).
- `src/settings.cpp`: `themeSystemLight`, `themeWanted`, `themeApply`; `src/main.cpp` per l'ordine
  di avvio.

## Da fare
1. Misurare (`/prova`): il cambio di tema dalle opzioni e da Windows (`themeApply`, anche
   `RegGetValueW` sul thread UI e `themeApply` prima della finestra), "Ricollega…" fino all'esito,
   Ctrl+C di un Markdown grande (un file di `prove\formattata-prova.py` o uno più grande scritto
   per la prova). Righe "Misurato" in ARCHITETTURA.
2. N. 30: con `tema=scuro` in `impostazioni.txt` e Windows in chiaro, guardare a schermo l'avvio
   di z-f-dev (fondo GDI e cornice chiari prima del primo frame?). Se il lampo c'è, correggerlo.

## Fuori dal compito
Anteprima e tastiera (prompt 008), barra laterale e rete (prompt 009).

## Da chiedere a Zyruel
- Se una misura dice che `RegGetValueW` sul thread UI attende (principio 3: il thread UI non
  aspetta niente), se spostarlo su un thread: con i numeri, prima di cambiarlo.
- Se il lampo della n. 30 c'è e la correzione costa all'avvio (riferimento: 64–80 ms), se tenerla.

## Fatto quando
- ARCHITETTURA ha le righe "Misurato" delle tre funzioni, con la data e la scala.
- La n. 30 è provata a schermo: corretta, oppure tolta perché il lampo non c'è.
- Le voci n. 29 e 30 non sono più in `da-sistemare.md`.
- Zero avvisi con MSVC e zig se cambia il codice; `/controllo` sui file cambiati.
