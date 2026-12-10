# [z] — istruzioni per Claude

[z] è la suite di app per Windows di Zyruel ([z]f, il file explorer; [z]t, il task manager):
C++17, Win32, Direct3D 11, nessun framework. È gratuita e open source (licenza MIT).
La prima parte di questo file vale per tutta la suite; la seconda, "[z]f", solo per [z]f (con lo
spostamento dei file andrà in `.claude/rules/z-f.md`, D-017).

**Lingua:** commenti nel codice, testi dell'interfaccia e documentazione sono in italiano;
`shader.hlsl` è solo ASCII.

**Documenti:** l'indice è `docs/README.md` (a cosa serve ogni file, quando si legge, come si
aggiorna). La base (CLAUDE.md utente e plugin `zw`) porta la lingua con Zyruel, le domande, i
commit solo quando li chiede, la chiusura e la guardia. Le decisioni sul modo di lavorare sono
in un repository privato di Zyruel, clonato in `locale/` (fuori da questo repository: l'indice
dice dove).

## Principi (da prendere sul serio, sempre)

1. **Leggerezza:** nessuna dipendenza, niente processi o DLL in più all'avvio (shell32 e ole32
   sono a caricamento ritardato).
2. **Velocità misurata, non presunta:** barra di stato, pannello F12 e `build\z-f-log.txt`
   (rallentamenti con l'ora) dicono i tempi. Ogni funzione nuova si misura; un peggioramento si
   discute prima di tenerlo. Riferimento: frame sotto 1 ms; l'avvio di ogni app nella sua parte.
3. **Correttezza:**
   - il thread dell'interfaccia non tocca mai il disco e non aspetta mai niente: né disco, né shell, né vsync;
   - il lavoro lento va su un thread, che consegna il risultato con `PostMessage` e un contatore di generazione per scartare i risultati superati.
4. **Pulizia e niente duplicazioni:** prima di scrivere qualcosa, cerca se esiste già. Componenti,
   colori, misure e tempi sono in un posto solo.
5. **Coerenza dell'interfaccia:** **`docs/core/DESIGN.md` e il DESIGN dell'app sono vincolanti.** Si inventa
   solo per elementi davvero nuovi, e in quel caso li si aggiunge al DESIGN (a quello comune se valgono per
   la suite). Tutti i valori visivi stanno in `src/theme.h`
   e si usano con `px()`; un numero visivo scritto direttamente nel codice nuovo è un errore.
6. **Mai interrompere l'utente:** niente finestre di dialogo nostre. Si agisce e si avvisa con
   `notice()`.

## Struttura

- **Unity build:** si compila solo `src/z-f.cpp`, che include i moduli in ordine di dipendenza.
  Le dichiarazioni anticipate stanno in `app.h`.
- **Repository:** `origin` = github.com/Zyruel/-z-, **pubblico** (licenza MIT); la storia fino alla
  1.0.0-beta.1 è nel remoto privato `archivio`, dove non si pusha più. Commit e push su `dev`.
  `main` riceve solo i rilasci, con la pull request di `/rilascio`
  (skill in `.claude/skills/rilascio`, la lancia solo Zyruel: se chiede una pull request `dev` →
  `main` senza `/rilascio`, non la si apre e gli si ricorda `/rilascio`). `main` è protetto su
  GitHub e da `.githooks/pre-push` (attivo con `git config core.hooksPath .githooks`, una volta
  per copia del repository).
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
  il controllo dello schermo); altrimenti gli si chiede uno screenshot.
- **Rispetto per Zyruel:** se sta usando il PC (con un'app a schermo intero, per esempio), non si
  tocca schermo né tastiera; non si interferisce con le sue finestre di [z]f (le prove in z-f-dev,
  in una finestra separata con `prove\dev.bat`; le finestre di prova si chiudono per PID, mai per
  nome); le prove col mouse nella lista in una cartella di prova con file finti
  (`prove/cartella.sh`).

## Convenzioni del codice

- **Disegno:**
  - primitive: `rect`, `rrect` (angoli arrotondati via shader), `drawText`, `drawUiIcon` (font di icone di Windows), `drawIcon` (icone della shell);
  - un frame si disegna solo se `A.dirty`, o se un'animazione ha impostato `A.animActive`.
- **Animazioni:** solo con `approach` e `hoverFadeUpdate`/`hoverAlpha`, `easeOut` e `fadeA`, con le
  costanti `ui::TAU_*` e `ui::DUR_*`.
- **Commenti:** spiegano il perché, non il cosa, in italiano.
- **Modifiche ai file con lo strumento Edit**, anche quando sono tante nello stesso file. Gli
  script (Python, `sed -i`) solo per un cambio meccanico uguale su molti file: nella 1.0.0-beta.6
  gli script di sostituzione hanno dato 6 errori (heredoc non chiuso, testo non trovato, codifica
  della console), Edit 2. Nella 1.0.0-beta.7 la regola è stata ignorata 34 volte in una sessione
  (con i backslash dei `.md` rovinati): ora `.claude/hooks/regole.sh` ferma il Python in linea
  (`python -c`, `python - <<`) che scrive file di `src/` o `.md`; un cambio meccanico su molti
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
prossimo passo si sceglie con Zyruel da `docs/idee.md`. Prove a mano, piccole correzioni e idee
si scrivono nei loro elenchi appena vengono fuori, non a memoria (`docs/README.md`). Il monitor
di Zyruel è a 175%.

Prima di cominciare una funzione: rileggere `docs/core/DESIGN.md`, il DESIGN dell'app e la parte di
`docs/ARCHITETTURA.md` che la riguarda.

**Ogni correzione passa da `/zw:fix`** (da `docs/da-sistemare.md`, da un'issue, da una prova
fallita): prima i casi che la modifica tocca, poi il codice. Nella 1.0.0-beta.13 nessuna delle 8
sessioni di correzioni l'ha usata, e 6 sessioni hanno avuto bisogno di due o più ricontrolli.

**Una funzione grande in più sessioni.** Con un piano di 3 o più fasi, dopo ogni fase compilata
senza avvisi si propone una sessione nuova (contesto "fresh", nella stessa cartella, senza
worktree) con il percorso del piano, le fasi fatte e i file toccati: il lavoro non committato resta
nella cartella. Le prove a schermo di una funzione finita si possono passare allo stesso modo, con
`/prove-schermo` e la sua sezione di `prove\da-verificare.md` come argomento. Nella 1.0.0-beta.7 una funzione in 4 fasi
fatta tutta in una sessione ha portato il contesto da 80k a 711k token: metà del costo del ciclo.
Allo stesso modo, quando una sessione ha già fatto un compito (decisioni, un'analisi, le prove) e
Zyruel chiede di scrivere codice, prima di cominciare si offre la sessione nuova (`start_session`,
"offer", contesto "fresh") con le decisioni prese e i file: nella 1.0.0-beta.12 analisi, decisioni,
correzioni e plugin in una sessione sola hanno dato 46 giri oltre 400k, gli unici del ciclo.
Una domanda di Zyruel sul modo di lavorare (sessioni, fasi, ordine) ha sempre una risposta scritta
prima di ripresentare il piano.

Dopo:
- misurare e controllare il log (`/prova`);
- aggiornare `docs/ARCHITETTURA.md` (funzione, misure, tabella dei moduli), `NOVITA.md` (sezione della
  versione in corso, nella sua parte: Novità, Ottimizzazioni o Correzioni) e il DESIGN (comune o dell'app); il README solo se cambia qualcosa per chi usa [z]f (elenco
  "Cosa sa fare", scorciatoie), restando breve;
- zero avvisi con MSVC;
- `/controllo` (skill in `.claude/skills/controllo`) sui file cambiati: le regole di questo file e
  dei DESIGN, controllate sul codice, con un resoconto e senza correzioni automatiche
  (prima di un rilascio, o quando serve, `/controllo tutto`). Si fa sul codice che va nel commit:
  se dopo il controllo si cambia ancora codice (una richiesta in più di Zyruel), si ricontrollano
  i file toccati dopo, prima del commit.

---

# [z]f

[z]f è il file explorer per Windows di Zyruel. L'obiettivo è essere il miglior file explorer per Windows.

**Nome:** **[z]f** nell'interfaccia e nei testi; **z-f** dove le parentesi quadre darebbero
problemi (file, cartelle, registro, classe della finestra, mutex); `ZF_` negli identificatori C++.
Fino alla 0.15 si chiamava zx (le copie `build\zx-0.N.exe` sono di allora; il codice di
transizione è in `cleanupLegacyZx` e `migrateLegacyData`).

**Velocità:** riferimento di [z]f, contenuto visibile a 64–80 ms dall'avvio (principio 2).

- **Versione:** `ZF_VERSION` in `src/base.h`, con il Semantic Versioning dalla 1.0
  (`1.0.0-beta.N`, `1.0.0-rc.N`, `1.0.0`, poi `1.0.1`, `1.1.0`, `2.0.0`: le regole in `/rilascio`).
  Fino alla 0.28 le versioni erano `0.N`.

## Compilare e provare [z]f

Come si compila e si prova, passo per passo: `/prova` (skill in `.claude/skills/prova`). Le regole:

- **Si compila da Bash:** `cmd //c '.\build.bat dev'` per la build di prova (`build\z-f-dev.exe`),
  `cmd //c '.\build.bat'` per `build\z-f.exe` (la build MSVC di Zyruel; come file manager
  predefinito registra una sua copia sul Desktop, slegata da `build\`), `build.bat prova` per i programmi di `prove\`.
- **Non scrivere nel registro** al posto di Zyruel: l'interruttore "[z]f al posto di Explorer"
  lo usa lui. Questa regola e la chiusura per nome le ferma `.claude/hooks/regole.sh`.
- **Dopo ogni prova:** controllare `build\z-f-log.txt` (le voci normali dell'avvio sono in `/prova`).

## Convenzioni del codice di [z]f

- **Componenti da riusare:**
  - i pannelli sovrapposti (`panelEnter` per la dissolvenza d'ingresso, `drawPanel` per ombra,
    fondo e contorno, in `render.cpp`): ogni pannello nuovo passa da lì;
  - il menu (`menuAdd`, `menuPlace`), anche per gli elenchi che scorrono;
  - le voci e la barra di scorrimento degli elenchi nei pannelli (`drawPanelItem`,
    `drawPanelScroll`), usate dal menu e da "Vai a"; la stessa barra in orizzontale
    (`drawPanelScrollH`, le tabelle del Markdown) e il suo cursore per il mouse (`panelThumb`);
  - `drawTextMarked` per evidenziare le lettere trovate da una ricerca;
  - la lettura delle sottocartelle su un thread (`readSubfolders`, in `crumbs.cpp`);
  - il tooltip (`tipRow`); le informazioni di un file (`readInfo` sul thread, `fileRows`,
    `driveRows`) servono anche all'anteprima;
  - l'anteprima (`preview.cpp`): decodifica WIC ridotta con EXIF (`pvImage`), testo con la
    codifica riconosciuta (`pvText`), icona grande della shell (`pvBigIcon`); le usano anche le
    miniature (`thumbs.cpp`, con `pvCancelled`);
  - il lavoro su un thread con un risultato per la finestra: `workStart`/`workPost`, con `ZF_WORK`
    accanto alla struttura (`work.h`); le generazioni con `workGen`;
  - le voci della lista, in elenco e in griglia: `itemRect`, `itemBg`, `itemAt`, `gridParts`
    (`app.cpp`). Il codice nuovo che riguarda una voce passa da lì, mai da `rowH`;
  - `TextField` e `drawField` (anche il suggerimento a campo vuoto, "Cerca…");
  - domande su percorsi e unità, solo dal thread UI (`app.cpp`): `slowPath` (rete o ottica: niente
    letture in background, dopo le locali), `onlineOnly` (file solo online: non si leggono),
    `driveKind` (il tipo di unità con le parole di Windows), `uncShareRoot`;
  - file negli appunti e trascinati: `clipSetFiles` (Copia/Taglia, `shell.cpp`), `hdropPaths`
    (lettura di `CF_HDROP` in un passaggio, `fileops.cpp`); testo negli appunti: `clipSetText` e
    `clipAskText` (`text.cpp`, su un thread, con l'esito alla finestra);
  - percorsi dentro uno zip (`zip.cpp`): `zipSplit`/`zipInside` sul thread, `Listing::zipLen` sul
    thread UI, `zipReadMem` per leggere un file in memoria; aprire, copiare e trascinare da uno zip
    con `zipJobStart` (`zipout.cpp`). Niente shell su questi percorsi (zipfldr è lenta);
  - collegamenti (.lnk): `linkRead` (`lnk.cpp`, lettore nostro, solo su un thread), `linkOf` per
    la destinazione già letta di una voce e `linkReveal` per "Apri percorso file" (`links.cpp`);
    i percorsi di rete di Windows: `netPlacesRead` (`lnk.cpp`, solo su un thread), in `A.drives`
    con `SideItem::place`;
    la cartella che contiene un percorso: `parentOf` (`app.cpp`);
  - `notice`;
  - aprire un file con la sua app o un indirizzo con la shell: `shellOpenStart` (`shell.cpp`, su un
    thread);
  - `drawSpinner` (`render.cpp`), l'anello di punti di un lavoro in corso (almeno un giro):
    l'unica animazione continua, solo dove l'utente guarda (DESIGN.md §5);
  - le barre in fondo, della lista e dell'anteprima: `drawBarBand`, `drawBarCounts`,
    `drawBarView`/`barViewW`, `drawBarFilter` (`render.cpp`), disegnate da destra;
  - le colonne di Dettagli (`columns.cpp`): `kCols`, `kColOrder`, `colWanted`, `colStart`/
    `colEnd`, `colText`, `colTitle`; il nome come si mostra, con le estensioni nascoste: `shownLen`;
    il valore di una voce in una colonna (filtro, gruppi): `colBucket` con `ColCtx`, `colValueLabel`,
    `colValues` (i valori con i conteggi), e il filtro `ColFilter` (`colMatchInit`/`colMatches`,
    applicato da `filterInto` in `app.cpp`);
  - i gruppi: `groupsBuild` (`columns.cpp`, la tabella `A.groups` e la vista riordinata) e la
    geometria in `app.cpp`: `groupsPlace`, `itemAlong`, `itemsInSpan` (le voci tra due posizioni
    lungo l'asse, per disegno e rettangolo), `groupHeadAt`, `lineStep`/`pageStep` (tastiera per
    linee attraverso i gruppi); `viewUsesDirTotals` se la vista dipende dai totali delle cartelle;
  - il menu con le voci a spunta che non lo chiudono: `MenuItem::keep`;
  - le voci di una lista, la principale e (nel suo `PaneScope`) l'anteprima di una cartella:
    `drawListItems`, `layoutItems` (`ListPane`, `paneSwap` in `app.h`); la stessa cartella
    riletta, selezione e voci ritrovate per nome: `remapByName` (`app.cpp`);
  - le schede e i riquadri da salvare o riaprire: `tabsSerialize`, `layoutParse` (legge il file in un
    `SavedLayout`), `tabsRestore` (`tabs.cpp`), `panesRestore` (`panes.cpp`), l'anteprima di ogni
    riquadro `panePrevText`/`panePrevApply` (`settings.cpp`);
  - l'esito di un lavoro che apre una cartella: `hereNow` alla partenza, `stillAt` all'esito
    (`tabs.cpp`; DESIGN §7, "Avvisi");
  - l'aggiornamento (`update.cpp`): `updCheck`, `updAction`, `drawUpdateIcon`, e il riavvio di
    tutte le finestre (`updRestartAll`, `restartLaunch`);
  - il pannello delle opzioni;
  - la cornice (`chrome.cpp`).
- **Operazioni sui file** (`fileops.cpp`): copia, sposta, Cestino passano da `foRun`
  (`IFileOperation` con l'esito di ogni elemento) e si registrano con `undoPush`; rinomina e
  nuova cartella da `fsStart`. Un'operazione nuova sui file passa da lì, così si può annullare.
- **File di [z]f** in `%APPDATA%\z-f` (`preferiti.txt`, `impostazioni.txt`, `recenti.txt`, `viste.txt`, `profili.txt`, `annulla.txt` solo con la sua opzione, `schede.txt` (le finestre del processo principale, sempre), `riavvio-<pid>.txt` per un istante durante un aggiornamento),
  letti all'avvio dal thread veloce della barra laterale e scritti solo con `saveDataAsync`, che
  usa un file temporaneo e poi lo rinomina.
- **Scorciatoie:** la tabella `kShortcuts` in `options.cpp` è l'elenco di riferimento. Ogni tasto
  può indicare la voce di menu (`MenuId`) che fa la stessa cosa: `menuAdd` la mostra da sola
  (`shortcutFor`). Una voce di menu nuova con scorciatoia si collega lì, non si scrive a mano.
  Un tasto che esegue solo un comando si scrive con `K(comando, modificatori, tasto)`: `onKey` lo
  esegue da lì (`shortcutCmd` → `menuRun`, lo stesso codice del menu; i comandi senza voce, come
  `M_BACK`, hanno il loro `case` in `menuRun`) e il nome si ricava dal tasto (`keyName`). In
  `onKey` si scrivono a mano solo i tasti che dipendono dal contesto (frecce, Esc, Backspace,
  Ctrl+V, Ctrl+1…9…).
