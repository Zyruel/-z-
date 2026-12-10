# 071 · [z]t, prima fase: finestra, elenco dei processi, aggiornamento al secondo
Stato: bozza · Dopo: — (080 e 082 chiusi) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
`build\z-t-dev.exe` si apre con la cornice e il tema della suite e mostra i processi in una tabella
(Nome con icona, PID, CPU, Memoria, I/O), ordinabile con l'ordine fermo sotto il mouse, filtrabile
digitando, aggiornata ogni secondo da un thread, nei tempi di `docs/z-t/DESIGN.md` §8; nessuna
azione sui processi.

## Perché
Prima app della suite oltre a [z]f (idee.md, 10/12/2026), costruita solo con `core/`: è la prova
che il motore regge una seconda app. Fasi dopo: 073 (dettaglio e azioni), 074 (barra laterale e
gruppi), 075 (file aperti), 076 (servizi e avvio), 077 (prestazioni).

## Da leggere
- `docs/z-t/DESIGN.md` §2, §3 (solo tabella e barra in fondo), §4, §8; `docs/z-t/ARCHITETTURA.md`,
  "Cosa si legge dei processi" (elenco, CPU, memoria, percorsi, icone).
- `prove\processi-prova.cpp`, sezioni `elenco`, `cpu`, `percorsi`: le strutture e le chiamate.
- `locale/piani/motore.md`; `core/` (componenti, tabella, thread) e la sua parte di ARCHITETTURA.

## Da fare
1. `app/z-t/`: la unity build, l'avvio, una finestra sola (mutex `Local\z-t-istanza`),
   `build.bat z-t [dev]`, il file `.rc` con l'icona.
2. La lettura: `NtQuerySystemInformation` sul lavoro periodico del componente dei thread, una al
   secondo, nessuna con la finestra ridotta a icona; consegna con la generazione; CPU come
   differenza tra due letture per PID più ora di avvio, la seconda a 250 ms dall'avvio.
3. Le colonne sulla tabella generica, con la chiave della riga; l'ordine fermo (righe nuove in
   fondo, finite in `C_FAINT`); il filtro digitando su nome e PID; percorsi con
   `SystemProcessIdInformation` solo per i processi nuovi, icone con il codice di `core/`.
4. Le misure: avvio fino al contenuto, costo di una lettura sul thread e del lavoro sul thread
   dell'interfaccia, frame con tutti i processi; nel registro di [z]t.
5. La documentazione: `docs/z-t/ARCHITETTURA.md` (come funziona, misure, moduli), `NOVITA.md` di
   [z]t (D-015); in `docs/z-t/DESIGN.md` togliere *Proposta* da ciò che Zyruel vede e approva.

## Fuori dal compito
Azioni, dettaglio, barra laterale, gruppi, rilascio: le fasi dopo.

## Da chiedere a Zyruel
A schermo: colonne predefinite, zero scritto vuoto, ordine predefinito per CPU (*Proposta* nel DESIGN).

## Fatto quando
- Zero avvisi MSVC e zig per [z]t e per [z]f (`core/` non si è rotto per [z]f).
- Le misure del punto 4 rispettano `docs/z-t/DESIGN.md` §8; log di [z]t pulito.
- In `app/z-t/` nessuna copia di codice di `core/` o di `app/z-f/`.
