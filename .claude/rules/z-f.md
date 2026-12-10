---
paths:
  - "app/z-f/**"
  - "docs/z-f/**"
---

# [z]f

[z]f è il file explorer per Windows di Zyruel. L'obiettivo è essere il miglior file explorer per Windows.

**Nome:** **[z]f** nell'interfaccia e nei testi; **z-f** dove le parentesi quadre darebbero
problemi (file, cartelle, registro, classe della finestra, mutex); `ZF_` negli identificatori C++.
Fino alla 0.15 si chiamava zx (le copie `build\zx-0.N.exe` sono di allora; il codice di
transizione è in `cleanupLegacyZx` e `migrateLegacyData`).

**Velocità:** riferimento di [z]f, contenuto visibile a 64–80 ms dall'avvio (principio 2).

- **Versione:** `ZF_VERSION` in `app/z-f/id.h`, con il Semantic Versioning dalla 1.0
  (`1.0.0-beta.N`, `1.0.0-rc.N`, `1.0.0`, poi `1.0.1`, `1.1.0`, `2.0.0`: le regole in `/rilascio`).
  Fino alla 0.28 le versioni erano `0.N`.

## Compilare e provare [z]f

Come si compila e si prova, passo per passo: `/prova` (skill in `.claude/skills/prova`). Le regole:

- **Si compila da Bash:** `cmd //c '.\build.bat z-f dev'` per la build di prova (`build\z-f-dev.exe`),
  `cmd //c '.\build.bat z-f'` per `build\z-f.exe` (la build MSVC di Zyruel; come file manager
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
