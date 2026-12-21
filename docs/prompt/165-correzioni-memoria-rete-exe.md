# 165 · Correzioni di [z]f: memoria, rete, scambio dell'exe e il disco del confronto
Stato: in corso · ramo dev-zf · Dopo: 162 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Le voci di `docs/z-f/da-sistemare.md` che il 162 lascia (memoria e stabilità, rete, scambio dell'exe, esiti del confronto, scritture sul disco) sono corrette, o scritte come limite, o rimandate con un motivo.

## Perché
`da-sistemare.md` aveva oltre 15 voci aperte al rilascio della 1.0.0-beta.16 (`/rilascio` §2): il 162 prende quelle del confronto e delle sue prove; questo prende il resto, che tocca `fileops.cpp`, `main.cpp`, `app.cpp`. Parte dopo il 162 perché `runSync` e `cmpVerdict*` (`fileops.cpp`, `comparefs.cpp`) sono toccati da tutti e due.

## Da leggere
- `docs/z-f/da-sistemare.md`, «Da correggere»: memoria privata (residuo 0,03 MB per giro) e `handle-tipi.py`; `nome.z-nuovo` che resta; due finestre chiuse insieme durante lo scambio dell'exe (`closeBusy`, `winsLast`); `fileGet` e `netDown`; `saveFailLog`; il percorso di rete scritto in «Vai a»; le due finestre che finiscono insieme (`g_winsOpen`, `g_winsHidden`); i nit di `cmpMerge`, `cmpCarry`, la copia delle liste a ogni rilettura; `cmpVerdictDrop` sotto il lock; l'esito ricordato dopo `cmpVerdictsClear`; i due ultimi di «Solo a sinistra/destra» se il 162 non li ha già presi.
- `docs/z-f/ARCHITETTURA.md` (regole comuni del codice, lavoro sui thread, scambio dell'exe), `CLAUDE.md` (principi 2 e 3).

## Da fare
Con `/zw:fix`, un gruppo alla volta (prima i casi toccati, poi il codice), `/controllo` sul codice di ognuno:
1. **Scambio dell'exe e chiusure:** il contatore di finestre che escono (`g_winsLeaving`) o un modo più semplice; il consenso senza proprietario; `nome.z-nuovo` tolto all'apertura della cartella o scritto come limite.
2. **Rete e scritture:** `fileGet` usa `netDown` (una tabella sola); «Vai a» con `\\server\condivisione\sub` che apre la cartella giusta (riprodurre con `prove\rete.ps1` solo se Zyruel accetta l'UAC; altrimenti leggere il codice e dire cosa non si è provato); `saveFailLog` azzera la riga.
3. **Memoria:** `handle-tipi.py` con `--salti` e `--confronta`; la prova da 3000 giri (circa 7 ore) solo se Zyruel la vuole: si chiede, non si lancia.
4. **Il disco del confronto:** ciò che il 162 non ha preso (`cmpVerdictDrop`, `cmpParallel`, `runSync`, la copia delle liste a ogni rilettura).

## Fuori dal compito
Le scelte restano a Zyruel (una nuova voce da decidere va in `da-sistemare.md`, «Da decidere», e si chiede con `/zw:decide`). Le prove a schermo con il mouse vero sono di una sessione di prove.

## Fatto quando
- Ogni voce è tolta da `da-sistemare.md`, o scritta come limite, o rimandata con un motivo e un prompt.
- Zero avvisi MSVC, `/controllo` sul codice toccato, prove con `prove\finestra-prova.py` e `stabilita.py --breve` senza righe anomale.
