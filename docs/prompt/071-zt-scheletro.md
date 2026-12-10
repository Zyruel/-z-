# 071 · [z]t, prima fase: finestra, elenco dei processi, aggiornamento al secondo
Stato: bozza · Dopo: 063, 069, 070 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
`build\z-t-dev.exe` si apre con la cornice e il tema della suite e mostra i processi in una tabella
(nome con icona, PID, CPU, memoria), ordinabile e filtrabile, aggiornata ogni secondo da un thread,
nei tempi scritti dal 063; nessuna azione sui processi.

## Perché
Prima app della suite oltre a [z]f (idee.md, 10/12/2026), costruita solo con `core/`: è la prova
che il motore regge una seconda app. I passi definitivi e le fasi dopo li scrive il 063: bozza fino ad allora.

## Da leggere
- Il `DESIGN` di [z]t e le misure di fattibilità del 063.
- `locale/piani/motore.md`; `core/` (componenti, tabella, thread) e la sua parte di ARCHITETTURA.

## Da fare
1. `app/z-t/`: la unity build, l'avvio, la finestra, `build.bat z-t [dev]`, il file `.rc` con l'icona.
2. La lettura dei processi su un thread con il componente dei thread, il modo scelto dal 063; la
   consegna con la generazione; CPU come differenza tra due letture.
3. Le colonne di [z]t sulla tabella generica; icone degli exe con il codice di `core/` (o di
   `icons.cpp`, se il 065 l'ha spostato).
4. Le misure: avvio fino al contenuto, costo di una lettura e di un frame con tutti i processi.
5. La documentazione di [z]t nella cartella del 059 (ARCHITETTURA, NOVITA).

## Fuori dal compito
Azioni sui processi, dettaglio, gruppi, rilascio: le fasi dopo, scritte dal 063.

## Fatto quando
- Zero avvisi MSVC e zig per [z]t e per [z]f (`core/` non si è rotto per [z]f).
- Le misure del punto 4 rispettano i numeri del 063; log di [z]t pulito.
- In `app/z-t/` nessuna copia di codice di `core/` o di `app/z-f/`.
