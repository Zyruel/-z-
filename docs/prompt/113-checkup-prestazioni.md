# 113 · Check-up delle prestazioni di [z]f: le misure di oggi contro quelle scritte
Stato: bozza · Dopo: — (il 112 è chiuso) · In parallelo con: — · Esecuzione: — · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Una tabella: per ogni misura di riferimento di `ARCHITETTURA.md` il valore scritto, quello di oggi
sulla 1.0.0-beta.14 e lo scarto; ogni peggioramento diventa una voce o un prompt.

## Perché
Zyruel (12/12/2026): "credo serva fare un check-up sulla qualità del codice in termine di
prestazioni generali". Le misure sono sparse nelle sezioni di `ARCHITETTURA.md`, prese in giorni
diversi; nessuno le ha mai rifatte tutte insieme. Dopo il 112, che porta la misura della memoria
nel tempo.

## Da leggere
`docs/z-f/ARCHITETTURA.md` "Misure e diagnostica" e le righe *Misurato* delle sezioni scelte;
la skill `/prova` (misure di avvio, registro); i programmi di misura in `prove\` (`costi-frame.cpp`,
`tabella-misura.cpp`, `coda-miniature-misura.cpp`, `vai-a-misura.cpp`, `avvio-confronto.sh`,
`griglia-prova.py`, `memoria.ps1`).

## Da fare
1. Raccogliere le misure di riferimento delle aree scelte (sotto) con data, macchina e come.
2. Rifarle sulla build di oggi, stessa macchina e stesso modo; frame, avvio, memoria e CPU a riposo
   sempre.
3. La tabella in `ARCHITETTURA.md` "Misure e diagnostica" (o dove dice l'indice), gli scarti oltre
   il rumore in `da-sistemare.md` o in prompt, senza correggerli qui.

## Fuori dal compito
Le correzioni; le misure di [z]t.

## Da chiedere a Zyruel
- Quali aree: tutte (lunga, forse due sessioni) o le più usate (avvio, cartelle enormi, griglia,
  anteprima, "Vai a")?
- Che cosa è un peggioramento da segnalare: oltre il 10%, o oltre i riferimenti di CLAUDE.md
  (frame sotto 1 ms) soltanto?

## Fatto quando
- La tabella c'è, con data e build; ogni scarto ha la sua voce o il suo prompt.
