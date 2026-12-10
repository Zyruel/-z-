# 072 · Il nome della suite: repository `Zyruel/-z-` e cartella `-z-`
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
Il repository su GitHub è `Zyruel/-z-`, la cartella sul PC è `Projects\-z-`, e tutto ciò che
puntava ai nomi vecchi (remote, impostazioni, dati di Claude Code, documenti) punta ai nuovi.
[z]f si apre e si aggiorna come prima. Nessun codice: `update.cpp` lo cambia il 070.

## Perché
D-013 in `locale/decisioni.md` (prompt 059): la suite si chiama [z], il nome cambia subito,
prima dello spostamento dei file (066), e la cartella si chiama come il repository.

## Da leggere
- D-013 (cosa dice GitHub sul redirect, provato il 10/12) e D-015.
- `src/integration.cpp`, righe 1–30 e 230–240: il registro tiene il percorso dell'exe.
- La documentazione di Claude Code su dove tiene memorie e trascrizioni di un progetto
  (https://code.claude.com/docs), prima di spostarle.

## Da fare
1. **Da dove:** la cartella non si rinomina con una sessione aperta dentro. Si lancia da una
   sessione aperta in `Projects\`, con chiusi gli altri terminali e le altre sessioni nella cartella
   e le finestre di [z]f che partono da `build\`.
2. **Prima, Zyruel:** spegne "[z]f al posto di Explorer" e "Icona di [z]f all'avvio di Windows".
   Entrambe scrivono nel registro il percorso di `build\z-f.exe`: con la cartella rinominata, le
   cartelle smetterebbero di aprirsi da Windows (Deduzione). Claude non scrive nel registro.
3. Zyruel rinomina su GitHub `-z-f` in `-z-` (Settings › General); poi `git remote set-url origin`
   e la prova `git fetch`. Domanda a Zyruel: rinominare anche il repository privato di `locale/`
   (`-z-f-private` sul Forgejo).
4. Rinominare la cartella; spostare la cartella dei dati di Claude Code del progetto
   (quella di `[z]f` in `~/.claude/projects/`) sotto il nome nuovo, come dice la
   documentazione, e verificare che le memorie si leggono in una sessione aperta in `-z-`.
5. Aggiornare i percorsi in `.claude/settings.local.json` e i rimandi al repository: `CLAUDE.md`
   (`origin`, con il sì di Zyruel), `README.md`, `.claude/skills/rilascio` (`gh api repos/…`),
   `docs/idee.md`. Non `NOVITA.md` (è storia) né `src/update.cpp` (070). Cercare `-z-f` e
   `Projects\[z]f` in tutto il repository e in `locale/`.
6. Zyruel riaccende le due opzioni da `Projects\-z-\build\z-f.exe`.

## Fuori dal compito
Spostare i file del codice (066); cambiare `kUpdApi` (070); il nome di [z]f e di `z-f.exe`.

## Fatto quando
- `api.github.com/repos/Zyruel/-z-f/releases` risponde 301 verso il repository nuovo e
  `git fetch` va sul nome nuovo.
- Da Windows le cartelle si aprono in [z]f, e l'icona parte all'accesso.
- Una sessione aperta in `-z-` ha le memorie; il `git grep` del passo 5 trova solo i rimandi voluti.
