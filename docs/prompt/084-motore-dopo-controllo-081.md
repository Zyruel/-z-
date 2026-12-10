# 084 · Il motore dopo il controllo del 081: tre scelte e quattro correzioni
Stato: pronto · Dopo: — (081 chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Le voci nate dal controllo del prompt 081 in `docs/z-f/da-sistemare.md` sono decise e corrette, e
lasciano il file.

## Perché
Il controllo del 081 (10/12/2026) ha trovato in `core/` cose che ogni app deve ancora rifare da sé
e difetti dell'aggiornamento che c'erano già prima dello spostamento. Zyruel ha chiesto di farle in
una sessione a parte. Le tre scelte servono prima di [z]t (071), che sarà la seconda app.

## Da leggere
- `docs/z-f/da-sistemare.md`: "Da decidere", la voce "Quello che ogni app della suite deve ancora
  rifare da sé"; "Da correggere", le quattro voci del 10/12 (stato `U` dell'aggiornamento, ora del
  controllo con `ZF_DEV`, timer 16 di `--prova-avvio`, `finestre-prova.py` riavvio con una finestra).
- `core/app-richiami.h`, `core/settings.cpp`, `core/update.cpp`, `app/z-f/options.cpp`
  (`settingsFromOther`), `prove/motore-minimo.cpp` (l'app minima: ciò che ripete di [z]f).

## Da fare
1. Le tre scelte con Zyruel (sotto), una domanda per voce.
2. Le correzioni con `/zw:fix`, una voce per volta. Per lo stato `U`: prima la prova che fallisce
   (due finestre, controllo chiesto dalla seconda, seconda chiusa subito), poi la correzione.
3. Le scelte fatte nel motore: tolte da `app/z-f/` e da `prove/motore-minimo.cpp`, che deve
   restare più corto. CLAUDE.md, "Componenti da riusare del motore", se nasce un componente.
4. La prova `riavvio uno` in `prove/finestre-prova.py` (senza tastiera: la principale, il messaggio
   `z-f-dev.riavvio`, processo nuovo, posto e riga di comando), con la riga in `/prova`.

## Fuori dal compito
La tabella (069); il formato dei file di `%APPDATA%\z-f`; il 12030 del server di prova.

## Da chiedere a Zyruel
- `WM_APP_SETTINGS` ricevuto dal motore (filtro, `setEarly`, `settingsApply`, tema e carattere)
  con un richiamo per la parte di [z]f, o lasciato all'app.
- L'altezza della riga (`rowHeightNow`) e la misura delle icone al cambio di DPI nel motore, o
  lasciate all'app.
- `coreStateNew`/`coreStateFree` per gli stati per finestra del motore, o l'elenco ripetuto da ogni
  app in `winStateNew`.
Per ognuna: adesso, o quando [z]t ne ha bisogno.

## Fatto quando
- Zero avvisi MSVC e zig; `build.bat prova prove\motore-minimo.cpp` compila e si apre.
- `/prova` come prima (`avvio-confronto.sh`); `finestre-prova.py riavvio uno` passa.
- Le voci del 10/12 non sono più in `da-sistemare.md` (decise e fatte, o decise "dopo" e scritte
  in `idee.md` con il motivo).
