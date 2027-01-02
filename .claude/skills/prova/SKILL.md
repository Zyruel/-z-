---
name: prova
description: Come si prova [z]f sul PC: compilazione MSVC senza avvisi da Bash (build.bat z-f dev per la build di prova, build.bat prova per i programmi di prove\; o zig, o incrociata da Linux), finestra di prova separata con prove\dev.bat, gli altri script di prove\, le prove a schermo con messaggi alla finestra (prove\finestra-prova.py, lo stesso per [z]f e [z]t, senza permesso dello schermo: foto, clic, destro, tasto, testo, i limiti dei messaggi; le foto di riferimento prove\riferimento.py a 100%, 175% e 200% con prove\dev.bat --scala=1.75), le regole dello strumento dello schermo per ciò che i messaggi non possono fare (Zyruel al PC, le sue finestre, cartella di prova, zoom prima di premere, chiusura per PID), la copia sul PC da una sessione cloud, il registro build\z-f-log.txt con le voci normali, le misure di avvio e dove scrivere le prove a mano che restano. Da usare prima di provare una modifica o misurare.
---

# /prova — provare [z]f sul PC

Le prove si fanno **su un PC vero, non a memoria.** Zyruel preferisce che le faccia Claude quando
può (con i messaggi alla finestra, sezione 4, e solo dove non bastano con il controllo dello
schermo); altrimenti gli si chiede uno screenshot. Il monitor di Zyruel è a 175%: l'aspetto si
giudica anche lì, e a 96 DPI lo si prova con `--scala=1.75` e le foto di riferimento (4.4); a Zyruel
resta il «mi piace».

**Comune e di [z]f.** Valgono per tutta la suite (anche per una modifica a `core/`, che si prova
in tutte le app nello stesso commit, D-012): le sezioni 4 (provare a schermo: `finestra-prova.py`
è lo stesso per [z]f e [z]t), 5 (sessione cloud) e 8 (cosa resta), e il metodo delle sezioni 1
(zero avvisi con MSVC e zig), 6 (il registro dopo ogni prova) e 7 (misurare). Sono di [z]f: i
comandi e gli exe (`build.bat z-f …`, `build\z-f-dev.exe`), la finestra di prova (sezione 2), gli
altri script di `prove\` (sezione 3) e le voci normali del registro (sezione 6).

**Se aggiungi una riga a questa skill**, va nel file del suo argomento (tabella sotto), non qui: la voce di uno script in
`script.md`, e in `SKILL.md` §3 solo il suo nome. Qui sta ciò che serve a ogni prova: dopo una compattazione Claude Code
ne riallega solo i primi 5.000 token (https://code.claude.com/docs/en/skills), quindi «Sempre» resta in testa e breve.

## Sempre

- **Zero avvisi** con MSVC (`cmd //c '.\build.bat z-f dev'`, da Bash) e con zig (`cmd //c '.\build_zig.bat z-f verifica'`).
  `build\z-f.exe` è di Zyruel: non si riscrive senza chiederlo (§1).
- **La finestra di prova è separata**, `z-f-dev.exe`, con i dati in `%APPDATA%\z-f-dev`: ridotta, con `ZF_DIETRO=1`, e poi
  `finestra-prova.py <pid> dietro`, così non prende la tastiera di chi scrive (§2).
- **Rispetto per Zyruel:** se sta usando il PC non si toccano schermo, mouse né tastiera; mai le sue finestre; ciò che va in
  primo piano solo a PC libero (`libero.ps1`, controllato prima). Le finestre di prova si chiudono **per PID, mai per nome**.
  Niente scritture nel registro di Windows (§4).
- **A schermo si prova con i messaggi:** `python -I -X utf8 prove/finestra-prova.py <pid> foto|clic|destro|tasto|testo` (§4.1).
  Non fanno: l'hover che resta, il tooltip, Ctrl e Maiusc con un tasto, il trascinamento di file, i dialoghi Apri/Salva (§4.2).
  Solo per questi si usa lo strumento dello schermo, con Zyruel al PC, dopo aver letto `schermo.md`.
- **Le suite lunghe una volta per prompt, alla fine** (D-038): mentre si corregge, `--caso <testo>` (§3).
- **Dopo ogni prova** si legge `build\z-f-log.txt` (§6) e si rimettono i dati di prova (`prove/dati-dev.sh`). Si cancellano
  solo cartelle di prova, con `cartella.sh --via <nome>`.

| File | Quando si legge |
| --- | --- |
| [compilare.md](compilare.md) | Programmi di `prove\`, motore su `dev-core`, `build.bat` cambiato, zig, sessione cloud, percorsi, fine riga |
| [script.md](script.md) | Prima di usare uno script di `prove\` o una variabile `ZF_…`, o di scriverne uno nuovo: si cerca il nome |
| [schermo.md](schermo.md) | Prima di ogni uso dello strumento dello schermo (`request_access`) |
| [riferimento.md](riferimento.md) | Un cambio di aspetto da confrontare a 100%, 175% e 200% |
| [registro.md](registro.md) | Una riga del registro che non si riconosce |
| [misure.md](misure.md) | Prima di misurare o di confrontare due build |

## 1. Compilare

- **Riferimento, MSVC:** `build.bat`, **da Bash**, nella cartella del progetto (la cartella
  corrente di Bash):
  ```
  cmd //c '.\build.bat z-f dev'      # la build di prova: build\z-f-dev.exe, con ZF_DEV
  cmd //c '.\build.bat z-f'          # la build di Zyruel: build\z-f.exe
  ```
  - **Con `.\`:** la cartella corrente non è nella ricerca dei comandi, quindi `build.bat` da solo
    "non è riconosciuto".
  - `build.bat` trova Visual Studio con vswhere, precompila gli shader con fxc, compila l'icona
    (`app\z-f\z-f.rc`) con `rc`. `build.bat z-f debug` fa la build con i simboli (in `build\z-f.exe`),
    `build.bat firma` il programma di firma dei rilasci.
- **Deve uscire senza avvisi.** Attenzione a C4244 (int → float), che zig non segnala. L'uscita
  normale è solo `z-f.cpp`, una riga vuota e `Fatto: …`.
- **Gli eseguibili:**
  - `build\z-f.exe`: la build MSVC di Zyruel (come file manager predefinito registra una sua
    copia sul Desktop, slegata da `build\`). Se è aperta, il link non può riscriverla: **non si chiudono le sue finestre**.
    Per le prove basta `build.bat z-f dev`; per riscriverla si chiede a lui, anche solo per
    "controllare gli avvisi" (033: riscritta con codice non provato, a [z]f chiuso).
  - `build\z-f-dev.exe`: la build di prova, da `build.bat z-f dev`, con le finestre di prova chiuse
    (per PID). Non si aggiorna da sola (`ZF_DEV`).
- **Il resto è in [compilare.md](compilare.md):** i programmi di `prove\` e `strumenti\` (`build.bat prova`), il motore su
  `dev-core` e le sue prove (`build.bat motore`, `motore-prove.py`), le protezioni di `build.bat`, zig, la compilazione da
  Linux, i percorsi nei testi, Python e la console, i fine riga.

## 2. Una finestra di prova separata

- **Istanza unica:** se [z]f è già aperto, avviare un altro [z]f consegna la cartella alla
  finestra esistente ed esce. Quindi:
  - per una finestra di prova separata: `prove\dev.bat [cartella]`, che avvia `build\z-f-dev.exe`
    con `--new-window`; da Bash `cmd //c '.\prove\dev.bat <cartella>'`;
  - qualsiasi opzione `--` apre una finestra separata;
  - con un file già selezionato (e nell'anteprima): da Bash
    `build/z-f-dev.exe --new-window "/select,<percorso>" &`. Con `prove\dev.bat` le virgolette di
    `/select` non arrivano e si apre la cartella utente (prompt 006). Il percorso si fa intero con
    `W=$(cygpath -w "<cartella>/<file>")`: `"$W\\$f"` arriva come `…\prova$f`, e si apre la
    cartella sopra con la cartella di prova selezionata (29/11, due tentativi a vuoto). Le righe di
    comando si controllano con `Get-CimInstance Win32_Process` (`CommandLine`).
- **I dati della build di prova** stanno in `%APPDATA%\z-f-dev` (`ZF_ID` in `app/z-f/id.h`), non in
  quelli veri di Zyruel in `%APPDATA%\z-f`. L'`%APPDATA%` delle finestre avviate da Claude **non**
  è virtualizzata: fino al 28/11 le prove scrivevano nelle impostazioni, nei preferiti, nei
  recenti e nelle viste di Zyruel. La prima volta `z-f-dev` parte con le impostazioni predefinite;
  per provare con quelle di Zyruel si copiano (`cp "$APPDATA/z-f/impostazioni.txt" "$APPDATA/z-f-dev/"`),
  mai il contrario. Una prova che li cambia li salva prima e li rimette dopo con
  `prove/dati-dev.sh` (sezione 3). Anche classe della finestra, mutex e messaggi sono di z-f-dev: le finestre di
  prova non parlano con quelle di Zyruel (un'opzione cambiata in prova non arriva alle sue).
- **Le prove vanno sul desktop a parte:** `python -I -X utf8 prove/a-parte.py prove/<script>.py …` (stessi
  argomenti e stesso codice d'uscita; 3 se qualcosa è comparso in primo piano sullo schermo vero). Per una finestra
  sola: `a-parte.py --lascia build/z-t-dev.exe` dà il PID, e anche `finestra-prova.py <pid> …` si lancia da `a-parte.py`,
  perché i messaggi passano solo nello stesso desktop. Le foto funzionano; mouse e tastiera veri no, e quei casi
  dicono «non provata»: si fanno con `PC_LIBERO=1` davanti, solo quando Zyruel ha detto che ha lasciato il PC. Senza,
  li ferma `.claude/hooks/regole.sh`.
- **Una finestra nuova prende la tastiera:** se Zyruel sta scrivendo (anche in chat a Claude),
  i suoi tasti finiscono nel filtro della finestra di prova (29/11: "o chi" di "ho chiuso"). Per le
  prove a messaggi (sezione 4) non succede: la finestra si avvia ridotta da PowerShell,
  `$env:ZF_DIETRO='1'; Start-Process build\z-f-dev.exe -ArgumentList "--new-window" -WindowStyle Minimized -PassThru`
  (dà il PID), e `finestra-prova.py <pid> dietro` la rimette com'era sotto tutte le altre, senza
  attivarla. Non con `cmd //c 'start …'` da Bash con un titolo tra virgolette, vuoto o no (nel 173 `start /wait "x"` non ha lanciato niente): Git Bash rovina le virgolette del titolo
  e Windows mostra a Zyruel "Impossibile trovare '\\'" (successo più volte, l'ultima nel 099 e il 18/12/2026: dal 20/12/2026 lo ferma `.claude/hooks/regole.sh`, anche da PowerShell). Con lo strumento dello schermo, prima di avviarla uno screenshot; se c'è testo che non
  è nostro, la si chiude per PID e si aspetta.
- **`build\z-f-dev.exe` in uso da una finestra non nostra** (il link fallisce con LNK1104): non la
  si chiude. Si rinomina l'exe (`mv build/z-f-dev.exe build/z-f-dev-in-uso-<pid>.exe`: Windows lo
  permette e la finestra continua) e si ricompila; la copia si toglie quando quella finestra è chiusa.
- Si annota il **PID** della finestra di prova appena avviata: serve per chiuderla.
  `bash prove/cartella.sh <nome> --apri` prepara la cartella di prova, avvia la finestra in fondo (con tasti veri o lo strumento dello schermo: `--apri --davanti`) e stampa
  il PID, senza pipe (`| tail`): Bash aspetterebbe la finestra, che eredita l'uscita (prompt 040,
  due minuti fermi); `powershell -NoProfile -File prove/finestre.ps1` dice PID, posizione, misura e riga di
  comando di tutte le finestre di z-f-dev (sezione 3).
- **Chiudere:** per PID (`taskkill //PID <pid>`, `Stop-Process -Id <pid>`) o per cartella,
  **mai per nome**: `taskkill /IM z-f.exe` chiuderebbe anche le finestre di Zyruel, e
  `z-f-dev.exe` quelle di prova di un'altra sessione. Lo ferma `.claude/hooks/regole.sh`.

## 3. Le altre prove in `prove\`

Le voci, una per script, sono in [script.md](script.md): si cerca il nome prima di usarlo, e si guarda qui prima di
scriverne uno nuovo.

- **Cartella, finestra e dati di prova:** `cartella.sh`, `dati-dev.sh`, `finestre.ps1`, `sposta.ps1`, `libero.ps1`,
  `finti.py` (funzioni comuni delle prove a messaggi), `gesti.py` (gesti a messaggi e cattura).
- **Variabili solo di z-f-dev:** `ZF_DIETRO` (qui sotto), `ZF_LETTURA_LENTA`, `ZF_LNK_LENTO`, `ZF_GPU_PERSA`,
  `ZF_ICONA_FALLISCI`, `ZF_CONTENUTO_LENTO`, `ZF_TOTALE_LENTO`, `ZF_CACHE_PIENA`, `ZF_CONFRONTO_FILE_LENTO`,
  `ZF_CONTENUTO_FILE_LENTO`, `ZF_CARTELLA_LENTA`, `ZF_LOG_AVANZAMENTO`, `ZF_VERIFICA_LENTA`.
- **Suite e prove a soli messaggi:** `filtro-casella-prova.py` (circa 10 minuti), `destinazione-vaia-prova.py` (circa 9), `dati-non-letti-prova.py` (circa 5),
  `blocco-prova.py` (circa 3), `zt-avvio-prova.py` (circa 3), `zt-passaggio-prova.py` (circa 1), `zt-colonne-prova.py` (circa 1 per scala),
  `zt-servizi-prova.py` (circa 4), `zt-letture-prova.py` (circa 4), `zt-aperti-prova.py` (circa 3), `zt-blocco-prova.py` (circa 14; i casi
  «riga grigia» spostano la finestra sotto il mouse vero),
  `zt-filtro-casella-prova.py`, `menu-lista-prova.py`, `clic-rimandato-prova.py`, `confronto-messaggi-prova.py`, `confronto-prova.py`,
  `correzioni-messaggi-prova.py`, `giunzione-prova.py`, `icona-prova.py`, `rotella.py`, `rete-avvio.py`,
  `preferiti-formato.sh`, `fermata-prova.py`.
- **Con tasti o mouse veri, solo a PC libero:** `finestre-prova.py`, `riquadri-prova.py`, `confronto-azioni-prova.py`,
  `clic.py`, `rotella-cattura.ps1`, `avvio.bat`, `tema-avvio.cpp`.
- **Rete, aggiornamenti, file particolari:** `rete.ps1`, `rete-prova.sh`, `aggiornamenti-prova.py`, `aggiornamenti-casi.py`,
  `winhttp-giri.cpp`, `online-prova.cpp`, `appunti-prova.cpp`, `osservatore-prova.cpp`, `accesso-prova.cpp`,
  `griglia-prova.py`, `anteprima-prova.py`, `formattata-prova.py`, `formattata-tokenizer.py`.
- **Memoria e durata:** `memoria.ps1`, `stabilita.py`, `handle-tipi.py`, `dirsize-profondo.py`, `dirsize-ricontare.py`,
  `uscita-prova.cpp`, `crash-prova.cpp`, `uscita-scambio-prova.cpp`. Due build a confronto: `avvio-confronto.sh` e
  `confronto.sh`, in [misure.md](misure.md).
- **Catture e colori:** `cattura.ps1`, `riferimento.py` (4.4), `colori-prova.cpp`.
- **Altri `.bat`:** `istanza.bat`, `predefinito.bat`, `ripristina-explorer.bat`, `hw.bat`, `warp.bat`, `ibrido.bat`,
  `msvc.bat`, `home.bat`, `desktop.bat`, `system32.bat`.
- **Programmi senza interfaccia:** `tabella-misura.cpp`, `tabella-posti-prova.cpp`, `zip-prova.cpp`,
  `collegamenti-prova.cpp`, `vai-a-esegue-prova.cpp` e gli altri nella voce «misure e confronti a parte».

- `ZF_DIETRO=1` (variabile d'ambiente, solo z-f-dev): le finestre di [z]f stanno in fondo senza
  attivarsi, anche quelle aperte da dentro, e non prendono la tastiera. La impostano gli script a
  messaggi di `prove\`; mai con tasti o mouse veri. Il menu a comparsa e le finestre di Windows
  vanno davanti lo stesso.

## 4. Provare a schermo

**Un solo modo, lo stesso per [z]f e per [z]t** (e per ogni app della suite): messaggi alla
finestra di prova con `prove\finestra-prova.py` (`PostMessage`), catturata con `PrintWindow`. Non
muove il mouse né la tastiera di Zyruel, non chiede il permesso dello schermo e funziona con la
finestra dietro ad altre e con Zyruel lontano. **Lo strumento dello schermo** (`request_access`)
si usa solo per ciò che i messaggi non possono fare (4.2), e lì il permesso si chiede con Zyruel al
PC (4.3). Fino all'11/12/2026 [z]f partiva dal permesso e [z]t dai messaggi (`zt-prova.py`): non
c'era un motivo tecnico, era solo come era scritta questa sezione. Le due app rispondono allo
stesso modo (classe della finestra `ZF_ID` = `z-f-dev` o `z-t-dev`, la stessa area interna e
origine, gli stessi messaggi: prove del 12/12 con finestre vere, `prove\finestra-prova.py`).

Valgono per ogni prova a schermo, con i messaggi o con lo strumento:

- **Rispetto per Zyruel:**
  - se Zyruel sta usando il PC (con un'app a schermo intero, per esempio), **non si tocca
    schermo né tastiera**: i messaggi non li toccano, lo strumento dello schermo sì;
  - non si interferisce con le sue finestre di [z]f e di [z]t: per le prove si usano z-f-dev e
    z-t-dev, in finestre separate. `finestra-prova.py` rifiuta le finestre vere (classi `z-f` e
    `z-t`). Su [z]t si agisce solo sui processi di `prove\processo-prova.cpp`, mai su quelli di
    chi usa il PC (`zt-prova.py avvia`, su `dev-zt`).
- **Un gesto che cambia i file (Canc, F2, Ctrl+V, trascinare, Copia →) solo dopo aver controllato dove
  si è**, anche in uno script usa e getta: la cartella aperta e la selezione stanno nella cartella di prova
  (`solo_finti` in `prove/confronto-prova.py`), altrimenti ci si ferma. Nelle prove che usano `finti.Finestra`
  lo fanno `tasto` e `con` (prima di F2, Canc, Ctrl+V, Ctrl+Z, Ctrl+Y, Ctrl+Maiusc+N e F, Copia → e ←), la scelta di
  una voce quando un menu può essere aperto e `rilascio` (il file rilasciato come da un'altra app): il titolo deve
  dire una cartella dentro quella delle prove, non lei, altrimenti «FERMO»; per Copia → e un rilascio anche il posto
  d'arrivo, che dice la copia finta (con una build vera il gesto non parte). `deve(cartella)`
  ferma se un passo di preparazione non ha portato proprio lì. z-f-dev mostra i dischi veri: nel 216
  un clic a coordinate fisse è caduto su «Documenti» nella barra laterale e il Canc dopo ha mandato nel
  Cestino una cartella vera (rimessa con Ctrl+Z). Dal 217 z-f-dev rifiuta da sé ogni modifica fuori da
  `%LOCALAPPDATA%\Temp\z-f-prova\`, con l'avviso «Build di prova: …» (`app/z-f/devguard.cpp`): le cartelle di
  prova che si cambiano stanno lì sotto. `--file-veri` spegne il blocco per quel processo: lo usa solo
  `prove/blocco-prova.py`, su cartelle finte. Il blocco non ferma i programmi aperti da [z]f né la finestra
  Proprietà, e una build fatta prima del 217 non ce l'ha: il controllo resta.
- **z-t-dev agisce solo sul `processo-prova.exe` della sua cartella** (dal 218, `app/z-t/devguard.cpp`): chiudi,
  termina, albero, sospendi, priorità, affinità ed efficienza su altro, anche una sua copia con un altro nome o
  altrove, sono rifiutati con «Build di prova: …»; i servizi, salvo quelli finti `z-t-prova-*`; le app di avvio si cambiano solo sulle chiavi di
  `--avvio-prova`. `--processi-veri` toglie il blocco dei soli processi: nessuno script lo usa. Non ferma Apri
  percorso, Copia (appunti veri) né la richiesta dei diritti, e una build fatta prima del 218 non ce l'ha: prima di
  un gesto lo script controlla comunque la riga.
- **Le prove con i diritti di [z]t** (`prove\zt-diritti-prova.py`): prima si compila senza diritti (`z-t dev` e
  `prova`), poi si chiede a Zyruel se è al PC; prima di ogni richiesta di Windows gli si dice quante sono, che
  programma nominano («Python») e che cosa premere, e si aspetta il suo sì. Si avvia con `Start-Process
  C:\Python314\python.exe -Verb RunAs -WindowStyle Hidden -ArgumentList '-I','-X','utf8','<percorso>\prove\zt-diritti-prova.py'`;
  l'esito è in `build\diritti-prova.txt` (`--solo`, `--riavvio`, `--csrss`, `--togli`: in testa allo script).
  Mentre gira non si tocca il mouse e non si lanciano altre suite di [z]t.
- **Non scrivere nel registro** al posto di Zyruel: l'interruttore "[z]f al posto di
  Explorer" lo usa lui (anche questo lo ferma `.claude/hooks/regole.sh`). Unica eccezione
  (D-025): le chiavi finte delle prove di [z]t con `--avvio-prova=<chiave>`, sotto
  `HKCU\Software\z-t-prova\<chiave>`, che la prova crea e toglie (`reg add`/`reg delete` o
  `New-Item`/`Remove-Item` su `HKCU:\…`); il hook le lascia passare solo se ogni chiave del
  comando sta lì sotto, senza `..` e senza le forme `HKEY_CURRENT_USER\` e `Registry::`.

### 4.1 `finestra-prova.py`: i messaggi

- **Il PID:** `bash prove/cartella.sh <nome> --apri` (`--fissa` per una cartella sempre uguale, `--scala N`
  per forzare la scala: 4.4) o `prove\dev.bat <cartella>` per [z]f,
  `build\z-t-dev.exe` per [z]t. `python -I -X utf8 prove/finestra-prova.py elenco` dice le finestre
  di prova aperte (PID, HWND, classe, area interna, DPI). Si dà il **PID**, mai il nome di un exe
  (prenderebbe anche le finestre di altri). Con più finestre dello stesso processo (Ctrl+N) il PID
  prende la prima dall'alto, `--hwnd <esadecimale>` sceglie. La finestra si avvia ridotta e si
  rimette dietro (sezione 2): non prende la tastiera di chi scrive.
- **I comandi** (`python -I -X utf8 prove/finestra-prova.py <pid> <comando>`, da Bash nella
  cartella del progetto, uno alla volta; l'intestazione del file li elenca tutti):
  - `foto <file.png> [--finestra] [--attesa <ms>]`: l'area interna (la x y di un punto della foto
    è la x y del clic), dopo 400 ms; il PNG si guarda con Read. Con `--finestra` anche cornice e
    bordi di DWM: la x è quella dell'area interna più l'origine che dice `misura` (8, 0; il
    12/12 la foto della finestra era quella dell'area interna spostata di 8 pixel, 0 pixel
    diversi). Ridotta a icona la finestra non ha area interna (0 × 0) e `foto` dice "cattura
    vuota". Per guardare da vicino (antialias, linee di 1 px, bordi) `--ritaglio x y w h --scala
    n`: solo quel rettangolo, ingrandito n volte a pixel netti (fino a 16; dal 100, su
    `dev-core` e nei rami che l'hanno unito), invece di uno script scritto sul momento: Pillow
    con `python -I` non si carica (è nei pacchetti dell'utente, che `-I` esclude; 3 errori nella
    1.0.0-beta.14);
  - `clic x y [ctrl|maiusc]`, `doppio x y`, `destro x y` (WM_RBUTTONDOWN e UP, come il mouse: il
    menu si apre, e uno aperto altrove si chiude), `muovi x y`, `trascina x0 y0 x1 y1`;
  - `tasto <vk> [ripeti|alt]`, `testo <testo>` (un WM_CHAR per carattere, il filtro) e
    `msg <msg> <wp> <lp>` per un messaggio qualsiasi (Maiusc+F10: `msg 0x7B 0 0xFFFFFFFF`;
    l'uscita dalla finestra: `msg 0x2A3 0 0`);
  - `misura`: area interna, origine, DPI; `dietro`: sezione 2;
  - `cornice [--salva f] [--confronta f] [--fino px] [--misura l a]`: la cornice senza il mouse vero,
    WM_NCHITTEST su una griglia (12 × 3 px, finestra a 1200 × 800, un carattere per punto: `.` area
    interna, `C` titolo, `n` `M` `X` riduci, ingrandisci, chiudi, bordi e angoli); con `--confronta`
    le righe diverse dal file `--salva` di un'altra build (la build di prima si avvia e si salva, poi
    quella nuova: serve quando si tocca `core/chrome.cpp`, `appTitleHit` o la barra del titolo).
    `cornice bottoni` poi manda
    ingrandisci, ripristina, riduci e chiudi come WM_NCLBUTTONDOWN/UP e controlla `IsZoomed`,
    `IsIconic` e la finestra chiusa: ingrandisce e riduce, quindi solo a PC fermo da 20 s. Non prova
    snap layout, menu di sistema e hover (vogliono il mouse vero);
  - `--classe popup|popup-avviso` (o `--hwnd`): la finestra di servizio del processo, il menu a
    comparsa del launcher o il suo avviso, con gli stessi comandi. La loro ombra in queste foto non
    si giudica (la finestra è trasparente intorno al pannello: il margine esce scuro): serve una foto
    dello schermo con una finestra bianca dietro, solo a PC fermo.
- **Le coordinate** sono dell'area interna in pixel veri (lo script è per monitor, come le app):
  984 × 672 a misura minima, la finestra intera 1000 × 680, in [z]f e in [z]t (12/12; il
  1000 × 680 che [z]t aveva nelle note era la finestra intera di `zt-prova.py foto`). Quelle di
  `png()` di `finestre-prova.py` (sezione 3) valgono invece dalla finestra intera. `misura` dice
  il DPI: a 96 le prove a 175% si fanno con `--scala=1.75` (§4.4; 12/12: 96), e con la scala forzata
  `misura` dice 96 lo stesso.
- **Più messaggi insieme, nessuna pausa:** `clic` manda movimento, pressione e rilascio di
  seguito; un elemento che compare solo sotto il mouse si prova così (4.2). Un avviso informativo
  dura 2,5 s (`NOTICE_INFO`): `clic …; foto … --attesa 0` nella stessa riga.
- **Esiti:** dopo la prova `build\z-f-log.txt` o `build\z-t-log.txt` (sezione 6); i dati di
  prova rimessi (`prove/dati-dev.sh`, per [z]t `%APPDATA%\z-t-dev\impostazioni.txt` copiato prima
  e rimesso dopo); la finestra chiusa per PID.

### 4.2 I limiti dei messaggi

Verificati il 12/12/2026 con finestre vere di z-f-dev e z-t-dev, salvo dove detto.

- **L'hover non resta.** [z]f rilegge il mouse vero a ogni frame (`hoverFollowList` in
  `app/z-f/input.cpp`: `GetCursorPos`, solo con `A.trackingMouse`), e in tutte e due `WM_MOUSEMOVE`
  fa partire `TrackMouseEvent`, che con il mouse vero altrove dà subito `WM_MOUSELEAVE`: dopo un
  `muovi` nessuna cattura (0, 30, 100, 300 e 900 ms) mostra l'hover, né in [z]f né in [z]t. Un
  elemento che compare solo sotto il mouse (l'imbuto di una colonna) si prova con `clic`, che manda
  movimento e pressione di seguito, senza pause: il menu del filtro di Tipo si apre in [z]f e in
  [z]t. In [z]t `hoverFollow` usa l'ultimo punto dei messaggi e dopo un `trascina` la riga sotto il
  punto d'arrivo è rimasta accesa (Deduzione dalla cattura). Il mouse **vero** sopra la finestra
  manda i suoi `WM_MOUSEMOVE` e annulla ciò che dipende dall'hover (la conferma sul posto, prompt
  091): prima la finestra va spostata lontano dal cursore (`sposta.ps1`).
- **Ctrl e Maiusc non si mandano:** `onKey` ([z]f) e `WM_KEYDOWN` ([z]t) li leggono con
  `GetKeyState`, che PostMessage non cambia. Ctrl e Maiusc di un clic si danno nel parametro del
  messaggio (`clic x y ctrl`). Una scorciatoia con Ctrl si prova dalla sua voce di menu (la
  scorciatoia esegue `menuRun`, lo stesso codice della voce), con `Prova()` (sezione 3) o con lo
  strumento. Fa eccezione la copia finta delle suite (`prove/finti.py`): `Finestra.con` e `premuti` le dicono i
  modificatori con una proprietà della finestra, che lei legge al posto della tastiera (219).
- **Alt+tasto sì:** `tasto <vk> alt` manda WM_SYSKEYDOWN e WM_SYSKEYUP con `SendMessageTimeout`,
  senza metterli in coda: Alt+P cambia l'anteprima in [z]f e il pannello in [z]t. Messi in coda
  (`PostMessage`) Windows li traduce anche in un `WM_CHAR` e la lettera finisce nel filtro (la "p"
  di Alt+P, 12/12 in [z]f; il motivo è una Deduzione: `GetKeyState(VK_MENU)` è falso).
- **Il tooltip** vuole la finestra attiva e il mouse vero: 1,2 s dopo un `muovi` nessun tooltip in
  [z]f (12/12). Si prova con `Prova()` (sezione 3) o con lo strumento, a PC libero.
- **Un tasto tenuto:** `tasto <vk> ripeti` manda tre ripetizioni (bit 30 di `lParam`), come Windows
  (da `zt-prova.py`, non riprovato il 12/12); l'`hold_key` dello strumento non ripete (4.3).
- **Restano all'altro metodo** il trascinamento di file (OLE, vuole il mouse vero), i dialoghi
  Apri/Salva (4.3), una cattura a metà animazione (`PrintWindow` più il PNG costano circa 100 ms:
  `rotella-cattura.ps1`, sezione 3) e il giudizio di Zyruel; l'aspetto a 175% non è più tra questi:
  si misura con `--scala=1.75` e le foto di riferimento (4.4).

### 4.3 Lo strumento dello schermo: le regole

Le regole sono in [schermo.md](schermo.md): si leggono **prima** di ogni `request_access`, non dopo un rifiuto.

### 4.4 Foto di riferimento: l'aspetto a 100%, 175% e 200% in un confronto

Un cambio di aspetto si misura in pixel diversi con `prove/riferimento.py`: come, e che cosa cambia una foto senza che
cambi il codice, è in [riferimento.md](riferimento.md).

## 5. Sessione cloud con il PC collegato

- **Copia sul PC:**
  - si copia con `device_commit_files` e si verifica sempre con `sha1sum`;
  - la copia appena scritta in `outputs` a volte non è ancora pronta: se lo sha1 non torna, si
    ripete il commit;
  - un exe in esecuzione è bloccato: va chiuso prima di sovrascriverlo (la finestra di prova, per
    PID; mai quelle di Zyruel).
- Valgono le stesse regole del controllo dello schermo (sezione 4).

## 6. Dopo ogni prova: il registro

Si legge `build\z-f-log.txt` (rallentamenti con l'ora, accanto all'exe). Le righe hanno l'ora ma
non la data, e nello stesso file scrive anche `build\z-f.exe` di Zyruel: si legge dalla riga
`--- avvio` col PID della finestra di prova (in esadecimale) in giù, con `tail`, non filtrando per
ora (prompt 039: un filtro "19:4" ha preso righe di altri giorni). Nelle build col
motore dal 214 ogni riga porta il PID tra parentesi quadre (`[00412]`, in decimale): si tengono quelle
col suo. Voci **normali**, da non segnalare: [registro.md](registro.md).

Tutto il resto si legge e si spiega. "fuori finestra: <nome>" (solo z-f-dev, che poi si chiude)
è sempre un errore: un thread di lavoro ha usato lo stato di una finestra (ARCHITETTURA, "Stato
della finestra"), e il codice dice il thread.

## 7. Misurare

- Riferimento (CLAUDE.md, principio 2): contenuto visibile a 64–80 ms dall'avvio, frame sotto
  1 ms. I tempi li danno la barra di stato, il pannello F12 e il registro.
- **Come si misura** (avvio, un programma prima e dopo, memoria, impaginazione, build di prima, F12): si legge
  [misure.md](misure.md) prima di cominciare.
- Un peggioramento si discute con Zyruel prima di tenerlo.

## 8. Cosa resta

Prima di `/zw:close` la sessione fa lei, con `finestra-prova.py` (sezione 4.1), le prove della
funzione che scriverebbe in `prove\da-verificare.md`: clic, tasti, menu, foto. Si scrivono lì solo
quelle che i messaggi non possono fare (4.2) e che Claude può fare con lo schermo, e in
`prove\solo-zyruel.md` quelle che servono Zyruel (un dialogo Apri/Salva, una rete o un disco che
non c'è, un giudizio a occhio, 175%), nella sezione della funzione, con cosa è già stato provato e
da chi; un difetto trovato va in `docs/z-f/da-sistemare.md`. Nella 1.0.0-beta.14 ogni prompt
lasciava 1–8 prove aperte: `da-verificare.md` da 174 a 255 voci, con una sola sessione di prove. Le misure vanno in `docs/z-f/ARCHITETTURA.md` ("Misurato: …").
