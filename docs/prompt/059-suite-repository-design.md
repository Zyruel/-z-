# 059 · La suite: repository, nome, versioni e rilasci (design)
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
Zyruel ha scelto come si costruisce il repository della suite ([z]f, [z]t, le app dopo): forma,
nome, cartelle, versioni, rilasci, aggiornamento e documenti, con il motivo in `locale/decisioni.md`
e le strade non prese in `locale/idee.md`. Nessun codice, nessun file spostato.

## Perché
`docs/idee.md`, "Altre app con lo stesso motore" e "[z]l, la prima app della suite": il motore si
estrae quando parte la seconda app, che sarà [z]t (task manager, 10/12/2026). Senza un posto
d'arrivo deciso, i prompt 065–071 non possono partire.

## Da leggere
- `docs/idee.md`, le due sezioni sopra.
- `src/z-f.cpp` (l'ordine della unity build), `build.bat`, `src/update.cpp` (righe 13–15: l'indirizzo
  delle Release è scritto nel codice, i tag sono `v` + `ZF_VERSION`).
- `.claude/skills/rilascio`, `.githooks/pre-push`, `.claude/hooks/regole.sh`: cosa dipende dai percorsi.

## Da fare
1. Mostrare a Zyruel le forme possibili con un disegno delle cartelle e il costo di ognuna:
   - **un repository solo** (Proposta di Claude): `core/` (motore), `app/z-f/`, `app/z-t/`, `docs/`
     con la parte comune e una cartella per app, `build.bat <app> [dev|debug]`. Ogni app resta una
     unity build: un `.cpp` che include `core/` e i suoi moduli; niente DLL né librerie, quindi
     niente costo all'avvio (Deduzione). Una modifica a `core/` si prova in tutte le app nello stesso commit;
   - **il motore in un repository a parte** (incluso come sottomodulo git o copiato con `git subtree`):
     ogni modifica al motore diventa lavoro in due progetti (la base: non si cambiano i file di un
     altro progetto), con due code di prompt e versioni del motore da tenere allineate;
   - **[z]t dentro il repository `-z-f` senza rinominarlo**: nessun lavoro su GitHub, ma il nome dice una sola app.
2. Verificare su GitHub (documentazione, da citare) cosa succede rinominando un repository: se
   l'API `api.github.com/repos/Zyruel/-z-f/releases` continua a rispondere (redirect) per le copie
   di [z]f già installate. È ciò che decide se il nome si può cambiare senza rompere l'aggiornamento.
3. Rilasci di più app in un repository: tag con il prefisso (`z-f-v1.2.0`, `z-t-v0.1.0`) e
   `update.cpp` che filtra per prefisso; versioni indipendenti per app (Proposta), il motore senza versione sua.
4. Documenti: cosa diventa comune (principi di CLAUDE.md, la parte generale di `DESIGN.md`, il
   modello dei prompt) e cosa resta per app; una coda di prompt sola o una per app.
5. Scrivere le scelte (decisioni, idee) e aggiornare i prompt 064–071 se cambiano.

## Fuori dal compito
Spostare file o rinominare il repository (prompt 066 e 070); cosa fa [z]t (063).

## Da chiedere a Zyruel
- La forma del repository (le tre sopra).
- Il nome della suite e del repository (oggi `Zyruel/-z-f`), e se il nome si cambia subito o al primo rilascio di [z]t.
- Versioni: indipendenti per app o una versione della suite.
- La coda dei prompt: una sola con il nome dell'app nel titolo, o una per app.

## Fatto quando
- `locale/decisioni.md` ha le quattro scelte con il motivo di Zyruel; le altre in `locale/idee.md`.
- Il comportamento di GitHub sul nome cambiato è citato con la pagina, o marcato da verificare.
- I prompt 064–071 dicono le cartelle scelte.
