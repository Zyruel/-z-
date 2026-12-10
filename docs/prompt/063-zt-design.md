# 063 · [z]t, il task manager: cosa fa, cosa si può leggere, le fasi (design)
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
[z]t ha le scelte di Zyruel (cosa mostra, cosa fa, cosa no) in `docs/z-t/DESIGN.md` (la cartella
dei documenti di [z]t, D-015), la fattibilità misurata con programmi di `prove\`, e l'elenco di ciò che chiede al
motore (per il 065). Le fasi del codice sono nel 071 e nei prompt dopo. Il codice di [z]t non si scrive qui.

## Perché
`docs/idee.md`, "Altre app con lo stesso motore": [z]t è la seconda app della suite (Zyruel,
10/12/2026), scelta perché obbliga a fare la tabella generica, il pezzo più prezioso per le app
dopo (peso delle cartelle, file aperti), e porta il dominio dei processi, il ponte verso "file aperti".

## Da leggere
- `docs/idee.md`, le due sezioni della suite; D-012–D-015 in `locale/decisioni.md` (repository,
  nome, versioni, code e documenti per app).
- `docs/DESIGN.md` §1–§6 (le regole generali) e le parti della lista, dei Dettagli e del filtro per colonna.
- `src/columns.cpp` (colonne, `ColFilter`, `colValues`, gruppi): cosa [z]t vorrebbe riusare.

## Da fare
1. Chiedere a Zyruel cosa usa oggi del task manager di Windows e cosa gli manca o lo irrita:
   è ciò che dà a [z]t un motivo per esistere.
2. Fattibilità, ognuna con un programma in `prove\` e i numeri: elenco dei processi
   (`NtQuerySystemInformation` contro Toolhelp32: tempo per 300 processi), CPU per processo (due
   letture e la differenza), memoria, icone degli exe (`icons.cpp`), processi di un altro utente o
   elevati senza diritti di amministratore, disco e rete per processo (probabilmente solo con ETW e
   i diritti: da verificare), file aperti da un processo (Restart Manager, `RmGetList`).
3. Un disegno a caratteri della finestra: tabella, colonne, gruppi (per app?), filtro, pannello di
   dettaglio (come l'anteprima di [z]f), barre in fondo, cosa succede ogni secondo.
4. Le azioni e il principio 6: chiudere un processo non si annulla e [z]t non apre finestre di
   dialogo; proporre come si conferma (doppio gesto, avviso con `notice`).
5. I numeri da rispettare: contenuto a schermo entro quanto da avvio (riferimento [z]f: 64–80 ms),
   costo di un aggiornamento al secondo, frame sotto 1 ms con 300 righe.
6. Scrivere: il `DESIGN` di [z]t, le richieste al motore (tabella, menu, pannello, thread) per il
   065, le fasi come prompt (il 071 è la prima).

## Fuori dal compito
Codice di [z]t; "chi tiene aperto un file" come funzione di [z]f (resta in `idee.md`).

## Da chiedere a Zyruel
- Cosa del task manager di Windows serve, cosa manca, cosa irrita (punto 1).
- Le azioni sui processi e come si conferma chiuderne uno.
- Albero dei processi (padre e figli) o elenco piatto con i gruppi.
- Se [z]t chiede i diritti di amministratore (mai, su richiesta, sempre).

## Fatto quando
- Il `DESIGN` di [z]t ha le scelte con il motivo in `locale/scelte-design.md`, le non scelte in `locale/idee.md`.
- Ogni punto del passo 2 ha un numero misurato o è marcato non fattibile, con il programma in `prove\`.
- Il 065 ha l'elenco di ciò che [z]t chiede al motore; il 071 ha i passi.
