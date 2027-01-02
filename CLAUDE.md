# [z] — istruzioni per Claude

[z] è la suite di app per Windows di Zyruel ([z]f, il file explorer; [z]t, il task manager):
C++17, Win32, Direct3D 11, nessun framework. È gratuita e open source (licenza MIT).
Questo file vale per tutta la suite. Le regole di [z]f sono in `.claude/rules/z-f.md` (D-017):
Claude Code le carica quando legge un file di `app/z-f/` o di `docs/z-f/`.

**Lingua:** commenti nel codice, testi dell'interfaccia e documentazione sono in italiano;
`shader.hlsl` è solo ASCII.

**Documenti:** l'indice è `docs/README.md` (a cosa serve ogni file, quando si legge, come si
aggiorna). La base (CLAUDE.md utente e plugin `zw`) porta la lingua con Zyruel, le domande, i
commit solo quando li chiede, la chiusura e la guardia. **`zw` è un progetto a sé:** da qui non
se ne toccano i file né la coda dei prompt; un problema o una proposta per la base (anche dalla
`/zw:review`) diventa un'issue su github.com/Zyruel/zw, e basta (Zyruel, 18/12/2026: «siamo noi
che dobbiamo smetterla di toccare zw come se fosse questo stesso progetto»). Le decisioni sul modo di lavorare sono
in un repository privato di Zyruel, clonato in `locale/` (fuori da questo repository: l'indice
dice dove).

## Principi (da prendere sul serio, sempre)

Il testo dei principi è in `docs/core/DESIGN.md` §1 (lì sono sette: c'è anche «Zero CPU a
riposo», §1.4, quindi i numeri sotto non coincidono con i suoi). Qui i nomi e le regole del codice.

1. **Leggerezza** (§1.1): nessuna dipendenza, niente processi o DLL in più all'avvio (shell32 e
   ole32 sono a caricamento ritardato).
2. **Velocità misurata, non presunta** (§1.2): ogni funzione nuova si misura (barra di stato,
   pannello F12, `build\z-f-log.txt`); un peggioramento si discute prima di tenerlo.
3. **Correttezza** (§1.3): il thread dell'interfaccia non tocca il disco e non aspetta niente (né
   shell, né vsync); il lavoro lento va su un thread che consegna con `PostMessage` e un contatore
   di generazione.
4. **Pulizia e niente duplicazioni** (§1.5): prima di scrivere qualcosa, cerca se esiste già.
   Componenti, colori, misure e tempi sono in un posto solo.
5. **Coerenza dell'interfaccia** (§1.6 e §2–§9): **`docs/core/DESIGN.md` e il DESIGN dell'app sono
   vincolanti.** Si inventa solo per elementi davvero nuovi, e li si aggiunge al DESIGN (a quello
   comune se valgono per la suite). Tutti i valori visivi stanno in `core/theme.h` e si usano con
   `px()`; un numero visivo scritto direttamente nel codice nuovo è un errore. **Una funzione che
   un'altra app della suite ha già** si fa uguale, o si propone di portarla in `core/`, fin dove è
   possibile (D-045): prima si guarda come la fa l'altra app, e una differenza si propone solo
   dicendo che è una differenza.
6. **Mai interrompere l'utente** (§1.7): niente finestre di dialogo nostre; si agisce e si avvisa
   con `notice()`.

## Struttura

- **Cartelle (D-012):** `core/` è il motore della suite, `app/<app>/` ogni app (`app/z-f/`); i
  documenti in `docs/core/` e `docs/<app>/` (D-015).
- **Unity build:** ogni app si compila da un solo file, `app/<app>/<app>.cpp`, che include i file
  di `core/` e i moduli dell'app in ordine di dipendenza; `build.bat <app> [dev|debug]` (il nome è
  obbligatorio). Le dichiarazioni anticipate stanno nell'`app.h` dell'app.
- **Repository:** `origin` = github.com/Zyruel/-z-, **pubblico** (licenza MIT); la storia fino alla
  1.0.0-beta.1 è nel remoto privato `archivio`, dove non si pusha più. Commit e push sui
  rami delle aree e su `dev` (sotto). `main` riceve solo i rilasci, con la pull request di `/rilascio`
  (skill in `.claude/skills/rilascio`, la lancia solo Zyruel: se chiede una pull request `dev` →
  `main` senza `/rilascio`, non la si apre e gli si ricorda `/rilascio`). `main` è protetto su
  GitHub e da `.githooks/pre-push` (attivo con `git config core.hooksPath .githooks`, una volta
  per clone: i worktree lo condividono, come `.git/info/parole-private.txt`).
- **Rami e cartelle (D-021, D-023):** un ramo per area, ognuno nella sua copia di lavoro (un
  `git worktree`, con `locale\` che è una giunzione verso quello della cartella principale):
  - `dev-core`, il motore (`core/`, `build.bat`, `docs/core/`), in `-z-\.claude\worktrees\core`;
    tocca solo il motore e si prova con `prove/motore-minimo.cpp` (`build.bat motore [avvio]`: MSVC
    e zig senza avvisi, con `avvio` anche la prova d'avvio): le app possono non compilare
    finché non lo uniscono. Una modifica al motore che serve a un'app nasce qui;
  - `dev-zf`, [z]f, in `-z-\.claude\worktrees\z-f`; `dev-zt`, [z]t, in `-z-\.claude\worktrees\z-t`.
    Un'app unisce `dev-core` nel suo ramo e lì si adatta;
  - la cartella principale `Projects\-z-` sta su `dev`, il punto d'incontro: lì vivono la coda dei
    prompt, le skill, gli hook, `CLAUDE.md` e `docs/README.md`, e lì un prompt si apre, va in corso
    e si chiude (commit "Coda: …"). **Commit e push alla chiusura:** `/zw:close` di un prompt della
    coda, o di un gruppo di correzioni di `da-sistemare.md` fatto con `/zw:fix`, con le prove e
    `/controllo` passati, committa senza chiedere sul ramo dell'area e la "Coda:" su `dev`, poi
    pusha i rami che ha committato (mai `main`: lo ferma `.githooks/pre-push`), perché GitHub e le
    copie restino allineati (nella 1.0.0-beta.14 61 messaggi su 325 chiedevano un commit, nessuno
    rifiutato; nella 1.0.0-beta.15 37 con "commit" e 22 con "push", nessuno rifiutato; nella
    1.0.0-beta.16 20 con "commit" o "push", circa 5 dopo la correzione di un rilievo di
    `/code-review` a sessione già chiusa). Lo stesso vale per quella correzione (il pulsante «Apply
    these N code-review findings»): ricompilata senza avvisi e ricontrollata, si committa sullo
    stesso ramo e si pusha senza chiedere, mai `main`. Il codice e i documenti della sua area (ARCHITETTURA, NOVITA, il
    DESIGN dell'app, le prove da verificare) vanno sul ramo dell'area, nella sua copia; una sessione
    comincia lì con `git merge dev` se `dev` è avanti;
  - su `dev` il codice entra solo con un'unione (`.githooks/pre-commit` lo controlla): il ramo di
    un'app quando l'app esce, `dev-core` a ogni rilascio, e con lui le app già uscite che l'hanno
    unito (rilascio corale). Così `dev` può sempre uscire.
- **Revisione del ciclo:** dopo un rilascio, `/zw:review` del plugin (la lancia solo Zyruel)
  valuta come si è lavorato nel ciclo: processo, decisioni, skill, script, permessi. Prende i dati
  dalle trascrizioni delle sessioni e da git e scrive un resoconto privato in `locale/reviews/`,
  con la configurazione di [z]f in `.claude/review.json`; si applicano solo le proposte che Zyruel
  sceglie. Ha preso il posto di `/bilancio`; i bilanci fino alla 1.0.0-beta.7 restano in
  `build\bilanci\`.
- **Repository pubblico:** nei file e nei messaggi di commit niente dati personali (l'autore è
  Zyruel, mai il nome di battesimo; niente riferimenti ad amici o altre persone; niente percorsi con
  il nome utente, nomi di server, condivisioni e cartelle di lavoro: negli esempi `\\server\…`,
  `C:\Users\utente`) e niente nomi di altri file manager presi a confronto.
  `.githooks/pre-push` lo controlla nei commit in uscita (email non anonime, percorsi con un nome
  utente, `.exe`/`.sig`/chiavi, parole private, in `.git/info/parole-private.txt`) e blocca il push
  dicendo commit, file e riga: si corregge il commit.

## Provare

- **Zero avvisi** con MSVC (attenzione a C4244, int → float, che zig non segnala) e con zig.
- **Percorsi nei file .md:** si scrivono con lo strumento Edit (da Bash i backslash possono
  rovinarsi).
- **Su un PC vero, non a memoria.** Zyruel preferisce che le prove le faccia Claude quando può (con
  i messaggi alla finestra, `prove/finestra-prova.py`, uguale in [z]f e [z]t e senza permesso dello
  schermo; il controllo dello schermo solo dove i messaggi non arrivano: `/prova`, sezione 4);
  altrimenti gli si chiede uno screenshot.
- **Rispetto per Zyruel:** se sta usando il PC (con un'app a schermo intero, per esempio), non si
  tocca schermo né tastiera; non si interferisce con le sue finestre di [z]f (le prove in z-f-dev,
  in una finestra separata con `prove\dev.bat`; le finestre di prova si chiudono per PID, mai per
  nome); le prove col mouse nella lista in una cartella di prova con file finti
  (`prove/cartella.sh`).
- **Una prova non prende mai il fuoco** (Zyruel, 01/01/2027: «o mi dici che è necessario e quindi
  finché non lascio il pc non fai le prove o trovi un modo per lanciare i processi senza dare
  fastidio»). Ogni prova che apre finestre si lancia con `prove/a-parte.py`, su un desktop di Windows
  invisibile; lanciata senza, la ferma `.claude/hooks/regole.sh`. Ciò che lì non funziona (mouse e
  tastiera veri) si dice a Zyruel e aspetta che abbia detto di aver lasciato il PC. Vale per le
  sessioni figlie e per i subagenti: il brief lo ripete.
- **Le suite lunghe una volta per prompt** (D-038). Mentre si corregge si lancia solo il caso toccato
  (`--caso <testo>`), anche per vedere che fallisce senza la correzione; le suite intere
  (`prove/filtro-casella-prova.py`, `prove/destinazione-vaia-prova.py`: circa 10 e 9 minuti) una
  volta sola per prompt, alla fine, dopo la revisione se è nella stessa sessione e prima di
  chiuderlo. In una catena con revisione esterna le lancia solo il revisore, dopo le sue correzioni
  (D-041): né il figlio né l'orchestratrice. Vale anche per `/zw:fix` ("tutti i controlli dell'area") e per i subagenti. Una suite
  senza `--caso` si lancia solo lì. Il prezzo scelto: un caso rotto altrove si scopre più tardi.
  Il 25/12/2026 le attese sulle prove erano 7,1 ore contro 3,1 di risposte del modello.

## Convenzioni del codice

- **Disegno:**
  - primitive: `rect`, `rrect` (angoli arrotondati via shader), `drawText`, `drawUiIcon` (font di icone di Windows), `drawIcon` (icone della shell), `graphQuad` (un tratto di grafico con l'area sotto, via shader);
  - un frame si disegna solo se `A.dirty`, o se un'animazione ha impostato `A.animActive`.
- **Animazioni:** solo con `approach` e `hoverFadeUpdate`/`hoverAlpha`, `easeOut` (`core/anim.h`) e
  `fadeA`, con le costanti `ui::TAU_*` e `ui::DUR_*`.
- **Componenti da riusare del motore:** prima di scrivere qualcosa in `core/` o in `app/` si cerca
  in `.claude/rules/motore.md` (pannelli, menu, barra laterale, tooltip, tabella, lavori sui thread,
  impostazioni, scorciatoie…). Claude Code lo carica quando legge un file di `core/` o di `app/`; chi
  pianifica senza aver letto codice lo legge a mano. Un componente nuovo del motore si nomina lì.
- **Commenti:** spiegano il perché, non il cosa, in italiano.
- **Modifiche ai file con lo strumento Edit**, anche quando sono tante nello stesso file. Gli
  script (Python, `sed -i`) solo per un cambio meccanico uguale su molti file: nella 1.0.0-beta.6
  gli script di sostituzione hanno dato 6 errori (heredoc non chiuso, testo non trovato, codifica
  della console), Edit 2. Nella 1.0.0-beta.7 la regola è stata ignorata 34 volte in una sessione
  (con i backslash dei `.md` rovinati): ora `.claude/hooks/regole.sh` ferma il Python in linea
  (`python -c`, `python - <<`) che scrive file di `core/`, di `app/` o `.md`; un cambio meccanico su molti
  file si fa con uno script in un file dello scratchpad, con un `assert` per ogni sostituzione.

## Debiti tecnici noti (da sistemare quando si tocca quel codice)

- **Numeri sparsi:** migrati a `theme.h` (colori, misure, segnaposto delle icone `PH_*`). Restano
  qualche `+ 1`/`- 2` di 1 px per le linee, che `docs/core/DESIGN.md` ammette, e `ROW_EXTRA` arrotondato con
  `lroundf` invece di `px()`, eccezione voluta e scritta in `theme.h` e `docs/core/DESIGN.md` §3.
- **Vsync:** sul PC di Zyruel a volte il log mostra "attesa vsync lunga" (40–110 ms). Ora non blocca
  più l'input, ma la causa non è dimostrata: forse la cattura dello schermo da remoto, forse le
  transizioni di Windows.

## Il lavoro

Il lavoro pronto è in `docs/prompt/`, un prompt per sessione (`/zw:next`); il
prossimo passo si sceglie con Zyruel da `docs/z-f/idee.md`. Prove a mano, piccole correzioni e idee
si scrivono nei loro elenchi appena vengono fuori, non a memoria (`docs/README.md`). Il monitor
di Zyruel è a 175%.

Prima di cominciare una funzione: rileggere `docs/core/DESIGN.md`, il DESIGN dell'app e la parte di
`docs/z-f/ARCHITETTURA.md` che la riguarda.

**Ogni correzione passa da `/zw:fix`** (da `docs/z-f/da-sistemare.md`, da un'issue, da una prova
fallita): prima i casi che la modifica tocca, poi il codice. Nella 1.0.0-beta.13 nessuna delle 8
sessioni di correzioni l'ha usata, e 6 sessioni hanno avuto bisogno di due o più ricontrolli.

**Al terzo prompt sullo stesso tema ci si ferma e si cerca la regola** (Zyruel, 28/12/2026). Prima di
scrivere o lanciare un prompt di correzioni si contano quelli già fatti nel ciclo sullo stesso
comportamento (coda e `git log`): se sarebbe il terzo, non si scrive. Si fa un'analisi senza codice (lo
stato da cui nascono i casi, la regola che li copre, il codice che toglie) e a Zyruel si chiede la
regola, con i casi come esempi. Un caso di confine senza perdita di dati lo decide Claude, segnato come
*Proposta*, senza una domanda. Nella 1.0.0-beta.17 tredici prompt su tre temi (cursore di testo, ordine
per Destinazione, rinomina) sono costati 451 M token e 41 scelte in due giorni; la regola sulla
rinomina, cercata solo quando l'ha chiesta Zyruel, ha sostituito 17 decisioni.

**Una funzione grande in più sessioni.** Con un piano di 3 o più fasi, dopo ogni fase compilata
senza avvisi si propone una sessione nuova (contesto "fresh", nella stessa cartella e sullo stesso
ramo, senza un worktree nuovo) con il percorso del piano, le fasi fatte e i file toccati: il lavoro non committato resta
nella cartella. Le prove a schermo di una funzione finita si possono passare allo stesso modo, con
`/prove-schermo` e la sua sezione di `prove\da-verificare.md` come argomento. Nella 1.0.0-beta.7 una funzione in 4 fasi
fatta tutta in una sessione ha portato il contesto da 80k a 711k token: metà del costo del ciclo.
Ogni fase di codice finisce con `/controllo` sul solo codice di quella fase, prima di proporre la
sessione dopo (D-024): nel 076 tre fasi senza controllo (circa 1300 righe nuove) hanno lasciato
all'ultima circa 33 segnalazioni.
Allo stesso modo, quando una sessione ha già fatto un compito (decisioni, un'analisi, le prove) e
Zyruel chiede di scrivere codice, prima di cominciare si offre la sessione nuova (`start_session`,
"offer", contesto "fresh") con le decisioni prese e i file: nella 1.0.0-beta.12 analisi, decisioni,
correzioni e plugin in una sessione sola hanno dato 46 giri oltre 400k, gli unici del ciclo.
Un lavoro a gruppi (un ciclo di correzioni di `da-sistemare.md`, le fasi di un piano) si scrive
come prompt della coda, uno per gruppo, e ogni gruppo parte con `/zw:next` in una sessione nuova,
non "qui" uno dopo l'altro. Se `start_session` non parte nella copia dell'area (da Remote Control
una sessione in un'altra cartella è rifiutata), si avvia nella cartella principale con il percorso
della copia nel brief. Nella 1.0.0-beta.15 undici gruppi in una sessione sola hanno letto 296 M
token più 69 M nei subagenti (il 27% del ciclo), con 8 compattazioni. Una catena di prompt che
Zyruel lascia correre da sola, con una revisione esterna ristretta dopo ogni prompt di codice, si
orchestra con `/orchestra` (brief pronti, primo passo `EnterWorktree`, i tre numeri della revisione).
Una domanda di Zyruel sul modo di lavorare (sessioni, fasi, ordine) ha sempre una risposta scritta
prima di ripresentare il piano.

**Le sessioni figlie** (avviate da un'altra sessione; il brief lo ripete): non possono cambiare
`.claude/` della cartella principale (skill, hook, impostazioni), quindi scrivono la modifica
esatta (file, testo vecchio, testo nuovo) nel resoconto finale e la applica la sessione madre;
una decisione presa in una figlia si scrive e si toglie dalla lista "Per Zyruel" del piano; a
lavoro finito, committato e senza nulla in sospeso, la figlia si archivia da sola (permesso di
Zyruel). Nella 1.0.0-beta.14: 9 modifiche a `.claude/` rifiutate in 5 sessioni figlie, una
sessione in più per due righe di `/prova`, circa 24 messaggi di Zyruel per instradare e
archiviare, una decisione chiesta due volte.

Dopo:
- misurare e controllare il log (`/prova`);
- le prove nuove le fa la sessione, prima di `/zw:close`, con `prove/finestra-prova.py` (`/prova`
  §8): in `prove\da-verificare.md` restano scritte solo quelle che i messaggi non possono fare, e
  un difetto trovato va in `da-sistemare.md` (nella 1.0.0-beta.14 il file è passato da 174 a 255
  voci aperte, con una sola sessione di prove);
- aggiornare `docs/z-f/ARCHITETTURA.md` (funzione, misure, tabella dei moduli), `NOVITA.md` (sezione della
  versione in corso, nella sua parte: Novità, Ottimizzazioni o Correzioni) e il DESIGN (comune o dell'app); il README solo se cambia qualcosa per chi usa [z]f (elenco
  "Cosa sa fare", scorciatoie), restando breve;
- zero avvisi con MSVC;
- **ogni rilievo corretto o scritto, mai solo in chat:** un rilievo di `/controllo` o di
  `/code-review` sul codice della sessione si corregge qualunque sia la gravità, i nit compresi;
  va in `docs/z-f/da-sistemare.md` (con file, scenario e motivo, prima del commit) solo quello che
  chiede una scelta di Zyruel o è fuori dall'area della sessione, e la chiusura ha una riga per
  rilievo, "corretto" o "scritto in …". Nella 1.0.0-beta.15 circa 13 messaggi di Zyruel in 12
  sessioni chiedevano di correggere o scrivere ciò che una revisione aveva trovato e la chiusura
  aveva solo citato, e la revisione del rilascio ha trovato ancora 28 punti;
- `/controllo` (skill in `.claude/skills/controllo`) sui file cambiati: le regole di questo file e
  dei DESIGN, controllate sul codice, con un resoconto e senza correzioni automatiche
  (prima di un rilascio, o quando serve, `/controllo tutto`). Si fa sul codice che va nel commit:
  se dopo il controllo si cambia ancora codice (una richiesta in più di Zyruel), si ricontrollano
  i file toccati dopo, prima del commit.
