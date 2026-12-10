# 067 · Lo stato dell'interfaccia separato dallo stato di [z]f
Stato: bozza · Dopo: 066 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
I campi che servono a ogni app (finestra, scala, tema, `dirty`, animazioni, menu…) sono in una
struttura del motore con il suo puntatore per thread; `px()` e il motore non leggono più `A`;
[z]f si comporta e si misura come prima.

## Perché
`locale/piani/motore.md`, "stato dell'interfaccia" (065). Senza questo passo nessuna funzione di
disegno può uscire da [z]f: `px()` legge `A.scale` (`src/app.h`, riga 759 prima del 066).

## Da leggere
- `locale/piani/motore.md`, il design dello stato e l'elenco dei campi.
- `app/z-f/app.h` (o dove l'ha messo il 066): `t_app`, `#define A`, `struct App`, `PaneState`.
- `docs/ARCHITETTURA.md`, le finestre del processo (`g_wins`, `WinLive`) e il cambio di finestra
  sullo stesso thread (launcher, finestre in più).

## Da fare
1. La struttura e il suo puntatore in `core/`, impostato dove oggi si imposta `t_app` (ogni punto,
   anche il menu del launcher e le finestre in più).
2. `App` la contiene come il piano dice; spostare i campi senza cambiare i nomi visti da [z]f, se il
   piano lo permette.
3. `px()` e le funzioni già in `core/` usano lo stato nuovo.
4. `docs/ARCHITETTURA.md`: lo stato dell'interfaccia e perché è separato.

## Fuori dal compito
Spostare funzioni di disegno (068); cambiare comportamenti.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova`: avvio e frame come prima, più finestre e il menu del
  launcher provati (lo stato giusto per ogni finestra).
- In `core/` nessuna riga usa `A.` (`git grep -n "\bA\." core/` vuoto).
