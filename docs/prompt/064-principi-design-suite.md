# 064 · Principi e DESIGN.md: la parte della suite e quella di [z]f
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
I principi (leggerezza, velocità misurata, correttezza, pulizia, coerenza, mai interrompere) e le
regole generali dell'interfaccia sono scritti una volta per la suite; CLAUDE.md e `DESIGN.md` di
[z]f tengono solo ciò che è di [z]f e rimandano al resto. Nessun codice.

## Perché
La suite deve avere la stessa "anima" in ogni app: è la parte che costa meno e conta di più.
D-015: `core/` ha la sua documentazione, ogni app la sua. Proposta di Claude: la parte comune in
`docs/core/` (`DESIGN.md` generale), i principi della suite nel `CLAUDE.md` della radice. I
documenti di [z]f restano dove sono fino al 066, che li sposta in `docs/z-f/`.

## Da leggere
- CLAUDE.md di [z]f, "Principi" e "Convenzioni del codice"; `docs/DESIGN.md` tutto (indice e
  §1–§6 per le regole generali); `docs/README.md` (l'indice dei documenti).
- D-012–D-015 in `locale/decisioni.md`.
- Come Claude Code carica un `CLAUDE.md` in una sottocartella (https://code.claude.com/docs/en/memory):
  decide se le regole di [z]f vanno in `app/z-f/CLAUDE.md`.

## Da fare
1. Dividere `DESIGN.md` per paragrafo: generale (colori, misure, tempi, animazioni, pannelli,
   menu, avvisi, testi) contro [z]f (lista, barra laterale, anteprima, schede…). Una tabella con
   la proposta paragrafo per paragrafo da mostrare a Zyruel prima di spostare.
2. Lo stesso per CLAUDE.md: principi e convenzioni comuni contro le regole di [z]f.
3. Spostare il testo nei documenti comuni (`docs/core/`, il `CLAUDE.md` della radice) senza
   riscriverlo; i rimandi da [z]f; `docs/README.md` aggiornato.
4. `/controllo` e `/prova`: quali regole diventano comuni (da segnare, non da spostare: le skill
   si spostano con i file nel 066).

## Fuori dal compito
Cambiare una regola (qui si sposta e basta; una regola che non regge va in `da-sistemare.md`).

## Da chiedere a Zyruel
- Il sì alla divisione del passo 1 e del passo 2 (CLAUDE.md cambia solo con il suo sì).

## Fatto quando
- Ogni paragrafo di `DESIGN.md` e di CLAUDE.md è in un posto solo (nessun testo doppio: controllo
  con una ricerca di frasi).
- `docs/README.md` elenca i documenti comuni.
