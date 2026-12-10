# 070 · Rilasci e aggiornamento per app nello stesso repository
Stato: bozza · Dopo: 066 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Ogni app della suite si rilascia e si aggiorna da sola: tag con il prefisso dell'app, `update.cpp`
che guarda solo le Release della sua app, `/rilascio` che chiede quale app; le copie di [z]f già
installate continuano ad aggiornarsi anche dopo il cambio di nome del repository (se il 059 l'ha deciso).

## Perché
Decisione del 059 (versioni e tag). Oggi l'indirizzo è scritto nel codice
(`update.cpp`: `api.github.com/repos/Zyruel/-z-f/releases`, tag `v` + `ZF_VERSION`). Va fatto
prima del primo rilascio di [z]f dopo lo spostamento, e prima di [z]t.

## Da leggere
- La decisione del 059, compreso cosa dice GitHub sul redirect di un repository rinominato.
- `update.cpp` (tutto), `.claude/skills/rilascio`, `strumenti/firma.cpp`, `prove/aggiornamenti-prova.py`
  (il server di prova con `--aggiorna-da`).
- `docs/ARCHITETTURA.md`, "Aggiornamento".

## Da fare
1. `update.cpp`: repository e prefisso del tag come parametri dell'app; le Release delle altre app
   si ignorano; un tag vecchio senza prefisso (`v1.0.0-beta.N`) resta riconosciuto come [z]f.
2. `prove/aggiornamenti-prova.py` con Release di due app mescolate: [z]f vede solo le sue.
3. `/rilascio`: l'app come argomento, tag e nota dalla sezione di `NOVITA.md` di quell'app.
4. Il cambio di nome del repository, se deciso: lo fa Zyruel su GitHub; qui solo i passi scritti
   per lui e la prova con l'indirizzo vecchio dopo il cambio.

## Fuori dal compito
Fare un rilascio; [z]t.

## Fatto quando
- Zero avvisi; la prova degli aggiornamenti passa con due app; una copia con l'indirizzo vecchio
  trova l'aggiornamento (o il motivo per cui no, con la decisione di Zyruel).
