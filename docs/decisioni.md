# Decisioni

> Le scelte sul modo di lavorare in [z]f, con data, stato e motivo. Si leggono prima di proporre qualcosa che le tocca. Si aggiungono, non si riscrivono: una decisione nuova sostituisce la vecchia e lo dice. Le scelte sul prodotto stanno dove stanno già: principi e convenzioni in `CLAUDE.md`, interfaccia in `DESIGN.md`, il perché di ogni area in `ARCHITETTURA.md`. Le opzioni non scelte sono in `idee.md`, "Modo di lavorare".

## D-001 · CLAUDE.md senza ciò che porta la base

- **Data:** 2026-11-29 · **Stato:** Deciso
- **Scelta:** [z]f lavora con la base [z]w: il CLAUDE.md utente di Zyruel e il plugin `zw` (guardia, skill di sessione, `/zw:review`). Da `CLAUDE.md` escono le regole che la base porta già, e l'elenco dei documenti passa all'indice:
  - "con Zyruel si parla in italiano": ora nel CLAUDE.md utente, "Language and style". Resta la lingua di commenti, interfaccia e documenti;
  - "commit e push solo quando Zyruel lo chiede": ora nel CLAUDE.md utente, "Work". Resta "su `dev`";
  - "mai `--no-verify`, push su `main` o push forzati: li ferma `regole.sh`": ora li ferma la guardia del plugin (`hooks/guard.sh`, `main` protetto in modo predefinito). Resta che `main` è protetto su GitHub e da `.githooks/pre-push`; `regole.sh` non cambia;
  - l'elenco dei documenti ("Struttura", "Documenti") e i "Tre elenchi da tenere aggiornati": ora in `docs/README.md`, con un rimando;
  - "Prossimi passi": ora la coda in `docs/prompt/` (D-003), con un rimando.
- **Motivo (Zyruel):** una regola sta in un posto solo; [z]f si lavora dal PC, dove ci sono base e guardia.
- **Costo accettato:** una sessione senza la base (nel cloud, su un altro PC) non ha più queste regole scritte.

## D-002 · I dati di /zw:review in locale/

- **Data:** 2026-11-29 · **Stato:** Deciso
- **Scelta:** `locale/` nel `.gitignore`; `/zw:review` scrive lì, senza opzioni. Le categorie di errore, la compilazione e i file di processo di [z]f sono in `.claude/review.json`. In `locale/reviews/` ci sono i dati della 1.0.0-beta.7 e della 1.0.0-beta.8 raccolti con il plugin, per il confronto col ciclo prima. `/bilancio` di [z]f resta, con i suoi resoconti in `build/bilanci/`, finché `/zw:review` non lo sostituisce su un ciclo vero.
- **Motivo (Zyruel):** la stessa cartella in tutti i progetti, senza opzioni da ricordare.
- **Costo accettato:** finché restano tutti e due, i bilanci stanno in due cartelle.

## D-003 · La coda dei prompt in docs/prompt/

- **Data:** 2026-11-29 · **Stato:** Deciso
- **Scelta:** il lavoro pronto da lanciare è in `docs/prompt/`, un file per prompt, con la tabella e il modello in `docs/prompt/README.md`. Prende il posto di "Prossimi passi" in `CLAUDE.md`. Si parte con `/zw:next` e si chiude con `/zw:close`.
- **Motivo (Zyruel):** così `/zw:next` e `/zw:close` lavorano anche in [z]f, e il progetto pilota le prova davvero.

## D-004 · /zw:review al posto di /bilancio

- **Data:** 2026-11-30 · **Stato:** Deciso
- **Scelta:** la revisione del ciclo si fa con `/zw:review` del plugin. La skill `/bilancio` di [z]f (`.claude/skills/bilancio/`, con `raccogli.py`) esce dal repository; i bilanci fino alla 1.0.0-beta.7 restano in `build/bilanci/` come archivio. Sostituisce la parte di D-002 che teneva `/bilancio` "finché `/zw:review` non lo sostituisce su un ciclo vero": il ciclo vero è la 1.0.0-beta.10, rivista solo con `/zw:review`, i cui dati coprono quelli di `raccogli.py` (token, picco del contesto, costo, errori).
- **Motivo:** proposto nella revisione della 1.0.0-beta.10 (le beta.8 e beta.9 sono rimaste senza revisione, con due strumenti per la stessa cosa); scelto da Zyruel per le prove del resoconto (`locale/reviews/1.0.0-beta.10.md`).
- **Costo accettato:** i bilanci vecchi e le revisioni nuove stanno in due cartelle.

Il 2026-11-30 i nomi delle skill e dei file del plugin in D-001, D-002 e D-003 sono stati portati a quelli di oggi (`/zw:review`, `.claude/review.json`, `locale/reviews/`, `/zw:next`, `/zw:close`; prima `/zw:bilancio`, `.claude/bilancio.json`, `locale/bilanci/`, `/zw:prossimo`, `/zw:chiudi-sessione`): una correzione dei nomi, scelta da Zyruel al posto di una decisione nuova, che non cambia le scelte.

## D-005 · Novità, Ottimizzazioni e Correzioni in NOVITA e nelle note della Release

- **Data:** 2026-12-02 · **Stato:** Deciso
- **Scelta:** dalla 1.0.0-beta.11 ogni versione di `NOVITA.md` è divisa in tre parti, `### Novità` (funzioni che prima non c'erano), `### Ottimizzazioni` (ciò che c'era e ora funziona meglio o in modo diverso) e `### Correzioni` (errori sistemati); le note della Release le riprendono uguali. La skill `/rilascio` le controlla al passo 2 e le estrae al passo 12.
- **Motivo (Zyruel):** fino alla 1.0.0-beta.10 il testo delle note era "tutto ammassato", un elenco solo.
- **Opzione non scelta:** dividere solo le note della Release, in `idee.md`, "Modo di lavorare".
