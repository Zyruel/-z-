# 070 · Rilasci e aggiornamento per app nello stesso repository
Stato: bozza · Dopo: 066 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Ogni app della suite si rilascia e si aggiorna da sola, con i tag decisi in D-014, `update.cpp` che guarda solo le Release della sua app e chiede
`Zyruel/-z-`, `/rilascio` che chiede quale app; le copie di [z]f già installate, che chiedono
ancora `-z-f`, continuano ad aggiornarsi.

## Perché
D-013 e D-014 in `locale/decisioni.md`. Oggi l'indirizzo è scritto nel codice
(`update.cpp`: `api.github.com/repos/Zyruel/-z-f/releases`, tag `v` + `ZF_VERSION`). Va fatto
prima del primo rilascio di [z]f dopo lo spostamento, e prima di [z]t.

## Da leggere
- D-013 (il redirect di GitHub, provato su `github/hub`) e D-014 (i tag; le copie installate di
  [z]f riconoscono solo `v…`: `semverParse` non legge un prefisso).
- `update.cpp` (tutto), `.claude/skills/rilascio`, `strumenti/firma.cpp`, `prove/aggiornamenti-prova.py`
  (il server di prova con `--aggiorna-da`).
- `docs/z-f/ARCHITETTURA.md`, "Aggiornamento".

## Da fare
1. `update.cpp`: repository (`Zyruel/-z-`) e prefisso del tag come parametri dell'app; [z]f
   riconosce sia `v…` sia `z-f-v…` (il rilascio ponte di D-014: il primo dopo questo prompt esce
   ancora con `v…`, i successivi con `z-f-v…`); le Release delle altre app si ignorano. Le 10 Release chieste oggi
   (`per_page=10`) possono essere tutte di altre app: chiederne di più o filtrare (D-014).
2. `prove/aggiornamenti-prova.py` con Release di due app mescolate: [z]f vede solo le sue; e un
   301 dal server di prova: WinHTTP lo segue (D-013, oggi è una Deduzione).
3. `/rilascio`: l'app come argomento, tag e nota dalla sezione di `NOVITA.md` di quell'app; per
   [z]f il prossimo rilascio è il ponte (tag `v…`, e nella nota: chi non aggiorna ora dovrà
   scaricare a mano), poi `z-f-v…`.
4. `build\z-f.exe` di prima del 072 (indirizzo `-z-f`) trova l'aggiornamento su GitHub dopo il cambio di nome.

## Fuori dal compito
Fare un rilascio; [z]t; il cambio di nome (072).

## Fatto quando
- Zero avvisi; la prova degli aggiornamenti passa con due app e con il 301; una copia con
  l'indirizzo vecchio trova l'aggiornamento (o il motivo per cui no, con la decisione di Zyruel).
