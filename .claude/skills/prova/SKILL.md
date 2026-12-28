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
  - **I programmi di `prove\` e `strumenti\`:**
    `cmd //c '.\build.bat prova prove\x.cpp <librerie>'`, con le opzioni di tutti e l'exe in
    `build\`. Il comando esatto è in cima a ogni file. Non si scrivono script con il percorso di
    Visual Studio. `zip-prova`, `collegamenti-prova` e `vai-a-esegue-prova` includono i sorgenti:
    si ricompilano quando cambiano gli `#include` di quei file, o quando un file incluso comincia
    a chiamare una funzione di un altro modulo (serve un sostituto nel programma) (nel prompt 066 i primi
    due non compilavano più da prima, senza che nessuno lo vedesse).
  - **Il motore su `dev-core`** (dove le app possono non compilare): `cmd //c '.\build.bat motore'`
    compila `prove\motore-minimo.cpp` con MSVC e con zig (`build_zig.bat motore`) ed esce con 1 se
    c'è un avviso; `cmd //c '.\build.bat motore avvio'` lancia anche `--prova-avvio` (una finestra
    per qualche secondo: non con Zyruel al PC a schermo intero) e mostra le due righe "prova avvio"
    del registro `build\z-motore-minimo-log.txt`. Gli shader li genera nella copia di lavoro.
    A schermo: `Start-Process build\motore-minimo.exe -WindowStyle Minimized -PassThru` dà il PID,
    e `finestra-prova.py` (sezione 4) accetta anche la classe `z-motore-minimo` (dal 093, su
    `dev-core` finché non si unisce). `build\motore-minimo.exe --prova-scrittura` (senza finestra,
    dal 118) salva `impostazioni.txt` in `%APPDATA%\z-motore-minimo` e chiude: con il file in sola
    lettura (`(Get-Item $f).IsReadOnly = $true`) il registro ha "impostazioni.txt non scritto"
    con il codice di Windows (0x0005), con il file scrivibile nessuna riga; poi si toglie il file.
    `--prova-scrittura-vuota` (senza finestra, dal 150) toglie `APPDATA` e scrive solo in `%TEMP%`: nel
    registro `make` 0, `done(false)` 3, `done(true)` 1 e «righe non scritto» 3, «prova rete: codici sbagliati» 0, «righe due fallite» 1, «righe fallita saltata fallita» 2 e
    «make saltati» 1. `--prova-menu=300` dà
    anche «modificatori che lasciano aperto» 5, «modificatori che lasciano la conferma» 5, «tasti che
    annullano la conferma» 2, «modificatore tenuto premuto lascia la conferma» 1 e «opzioni dopo il
    layout» 0; `motore-minimo --prova-scambio` (dal 156, con una seconda finestra e una già distrutta):
    un controllo in corso non è uno scambio (0), uno scambio in corso lo è (1), il richiamo
    `appUpdateSwapEnded` arriva 1 volta dopo il round con finestra e 2 in tutto dopo quello senza (la
    seconda finestra dà 2), e alla fine lo scambio non è più in corso (0). `motore-minimo` esce 0 anche
    con numeri sbagliati: si leggono nel registro. `--prova-popup` ha i casi
    del tasto Windows (con una finestra e un menu per caso: non con Zyruel al PC a schermo intero).
    `--prova-filtro` (dal 174) dà le righe «prova filtro» e `--prova-colonne` (dal 175) le righe
    «prova colonne», tutte a 1; quante sono cresce con i casi (86 e 39 dopo la revisione del 209), quindi si
    guarda che nessuna sia a 0 e che non siano meno di prima. `--prova-animazione` (dal 209) dà 5 righe
    «prova animazione», tutte a 1: una finestra nascosta o ridotta a icona non chiede frame. Tutte e tre
    aspettano che la finestra non sia più ridotta a
    icona: `finestra-prova.py <pid> dietro`; `--colonne-nascoste` accende `TableCols::hideUnfit`
    per le prove a schermo. Il registro si accumula tra i
    giorni: di una prova si leggono le righe nuove.
- **Deve uscire senza avvisi.** Attenzione a C4244 (int → float), che zig non segnala. L'uscita
  normale è solo `z-f.cpp`, una riga vuota e `Fatto: …`.
- **Gli eseguibili:**
  - `build\z-f.exe`: la build MSVC di Zyruel (come file manager predefinito registra una sua
    copia sul Desktop, slegata da `build\`). Se è aperta, il link non può riscriverla: **non si chiudono le sue finestre**.
    Per le prove basta `build.bat z-f dev`; per riscriverla si chiede a lui, anche solo per
    "controllare gli avvisi" (033: riscritta con codice non provato, a [z]f chiuso).
  - `build\z-f-dev.exe`: la build di prova, da `build.bat z-f dev`, con le finestre di prova chiuse
    (per PID). Non si aggiorna da sola (`ZF_DEV`).
- **Alternativa senza Visual Studio:** `build_zig.bat` (`winget install zig.zig`), che scrive
  `build\z-f-dev.exe` con `ZF_DEV` e non tocca `build\z-f.exe`, con gli stessi avvisi del comando
  qui sotto. `cmd //c '.\build_zig.bat z-f <scratchpad>\z-f-zig.exe [senza-dev]'` scrive altrove (per
  non sostituire l'exe MSVC da misurare); `cmd //c '.\build_zig.bat z-f verifica'` compila con e senza
  `ZF_DEV` senza exe e dice solo gli avvisi (circa 20 s, uscita 1 se ce ne sono): al posto del
  comando scritto a mano (4 volte nel prompt 032). Un errore "sub-compilation of
  libcxx failed … checking cache failed: file_open Unexpected" è della cache di zig, non del
  codice: si rilancia lo stesso comando (prompt 032, due volte, passato al secondo tentativo).
  La cache di zig non ridà gli avvisi di un file che non è cambiato: "zero avvisi" vale solo se dopo
  l'ultima verifica il codice è cambiato (prompt 071, un rilancio senza modifiche li ha nascosti).
- **Compilazione incrociata da Linux** (sessione cloud), equivalente:
  ```
  python3 -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++17 -municode -Wall -Wextra \
    -Wno-unused-parameter -Wno-missing-field-initializers -Wno-date-time -DUNICODE -D_UNICODE -DZF_DEV \
    app/z-f/z-f.cpp app/z-f/z-f.rc -o build/z-f-dev.exe \
    -Wl,--subsystem,windows -luser32 -lgdi32 -ld3d11 -lshell32 -lole32 -luuid -ladvapi32 -lwinhttp -lbcrypt
  ```
  Anche qui: zero avvisi. `-Wno-missing-field-initializers` perché il codice inizializza le
  strutture solo in parte apposta (`{ L"Shift+F10", M_MORE }` in `kShortcuts`, 83 avvisi senza; MSVC
  non li dà). Provato il 29/11 sul PC con zig 0.17.1 e questi flag: zero avvisi; da Linux non
  ancora. `ZF_DEV` (anche in `build_zig.bat`): la build di prova non si aggiorna
  da sola. `app/z-f/z-f.rc` (l'icona) lo compila zig stesso, dalla 0.12; MSVC con `rc` in `build.bat`.
- **Percorsi nei testi:** dalla shell Bash i backslash nei testi passati a script (heredoc, sed) possono dimezzarsi o diventare caratteri
  di controllo: per scrivere percorsi nei file .md si usa lo strumento Edit (anche in un file `.py`
  dello scratchpad che riscrive il codice un `\v` finisce come carattere di controllo: il backslash si
  scrive `chr(92)`, e l'`assert` controlla che il file non ne abbia). `git clone` non
  trova `/c/…/[z]f`: si scrive `C:/…/[z]f`. Una prova che cambia file in una copia del repository
  va in uno script con `set -euo pipefail` e il controllo di `pwd`: nel prompt 025 un `git clone`
  fallito ha lasciato il `sed` dopo l'heredoc a cambiare il `DESIGN.md` vero.
- **Python e la console:** `python -I -X utf8` per il codice in linea che stampa testo non ASCII
  (nomi di file, trascrizioni): la console di Windows non è UTF-8 e con `-I` le variabili
  `PYTHONUTF8` e `PYTHONIOENCODING` sono ignorate (4 errori `UnicodeEncodeError` nella
  1.0.0-beta.7). Gli script di `prove\` lo fanno da soli (`sys.stdout.reconfigure`).
- **Fine riga: non si controllano né si rimettono.** Nel repository i file sono LF e
  `core.autocrlf=true` li converte in un senso e nell'altro; nella copia di lavoro CRLF e LF
  convivono (22 e 18 file nei sorgenti alla 1.0.0-beta.6) e git non vede differenze, MSVC nemmeno.
  Un `sed -i` che porta un file a LF va bene così (nella 1.0.0-beta.6 tre sessioni hanno
  "ripristinato i CRLF" e cinque li hanno controllati, senza nessun effetto). Eccezioni:
  `.githooks/*` e `.claude/hooks/*` sono sempre LF (`.gitattributes`); i `.bat` si cambiano con
  Edit, perché cmd con i fine riga LF può sbagliare le etichette.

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

- `cartella.sh <nome> [numero di file] [--apri [--davanti] [--scala N] [--misura L A]]`: la cartella di prova con file finti (file-NN,
  testo, JSON, XML, Markdown, un binario, sottocartelle, uno zip, un collegamento, file e cartella
  nascosti) in `%LOCALAPPDATA%\Temp\z-f-prova\<nome>`, rifatta da capo; stampa il percorso Windows
  e, con `--apri`, il PID della finestra di prova (con `--misura L A` portata a L × A pixel veri, come
  `sposta.ps1`). `cartella.sh --via <nome>` toglie una cartella qualsiasi di
  `%LOCALAPPDATA%\Temp\z-f-prova` (anche quelle fatte a mano da una prova; nome in minuscole,
  cifre e trattini): è il modo di cancellarle, al posto di `rm -rf "$R/…"` (5 degli 11 blocchi
  della guardia zw nella 1.0.0-beta.15 erano lì); le cartelle di prova nuove si fanno lì
  dentro, non in `Temp`. Al posto
  di `mkdir` e `rm -rf "$S/…"` a mano (4 blocchi della guardia zw nella 1.0.0-beta.11).
  **Si cancellano solo elementi di prova** (le cartelle di `cartella.sh`, quelle fatte dalla
  sessione nello scratchpad, i `.tmp` di prova in `%APPDATA%\z-f-dev`), e con il percorso scritto
  intero: niente `rm -rf "$S/…"` né `rm "$D"/*.tmp` con una variabile, che fermano la guardia zw e
  il controllo di sicurezza di Claude Code (7 blocchi nella 1.0.0-beta.12). Una cartella di prova
  su `\\127.0.0.1\c$` si toglie dal suo percorso locale.
  Aperta, quella cartella dà da sola 2 notifiche e 1 ricarica: le date di `foto` e `documenti`,
  appena scritte, NTFS le corregge nella cartella sopra al primo accesso (ARCHITETTURA,
  "Sottocartelle appena scritte"). Per contare notifiche e ricariche in F12 serve una cartella con
  solo qualche `.txt`;
- `ZF_DIETRO=1` (variabile d'ambiente, solo z-f-dev): le finestre di [z]f stanno in fondo senza
  attivarsi, anche quelle aperte da dentro, e non prendono la tastiera. La impostano gli script a
  messaggi di `prove\`; mai con tasti o mouse veri. Il menu a comparsa e le finestre di Windows
  vanno davanti lo stesso;
- `ZF_LETTURA_LENTA=<ms>` (variabile d'ambiente, solo z-f-dev): ogni lettura di una cartella dura
  `<ms>` in più dopo l'ultima voce, come una rete lenta. Per i cambiamenti durante un'apertura
  (cartella creata o rinominata da Bash mentre la lista legge):
  `ZF_LETTURA_LENTA=4000 cmd //c ".\\prove\\dev.bat <cartella>" > /dev/null 2>&1`. L'uscita va
  in un file o in `/dev/null`: con `$(…)` Bash aspetta anche la finestra, che eredita la pipe
  (2/12, uno script bloccato). Il ritardo vale anche per la prima lettura dopo l'avvio, che parte
  più di un secondo dopo `dev.bat`. Una sottocartella mostrata dall'anteprima, o letta in quel
  momento, impedisce di rinominare le cartelle che la contengono ("Permission denied"): per le
  rinomine si chiude l'anteprima (Alt+P);
- `osservatore-prova.cpp` (`build.bat prova prove\osservatore-prova.cpp`, poi
  `build\osservatore-prova.exe <cartella>`): la data della cartella che usa l'osservatore
  (`WATCH_MISSED`) cambia creando, rinominando ed eliminando; su una condivisione si prova al lavoro;
- `accesso-prova.cpp` (`build.bat prova prove\accesso-prova.cpp user32.lib`, poi
  `build\accesso-prova.exe <cartella>`): le notifiche estese di una sottocartella letta, con un
  attributo cambiato e compressa, confrontate con la lettura della cartella; con
  `<cartella> --osserva <s>` mostra per s secondi ogni notifica e che cosa diceva la lettura di
  quella voce (per vedere che cosa arriva mentre [z]f apre la cartella);
- `ZF_LNK_LENTO=<ms>` (variabile d'ambiente, solo z-f-dev): la lettura di ogni collegamento dura `<ms>`
  in più, per le destinazioni che arrivano durante un gesto (ordine per Destinazione);
- `ZF_GPU_PERSA=<ms>` (variabile d'ambiente, solo z-f-dev): la finestra che disegna dopo `<ms>`
  dalla sua nascita fa come se il Present avesse perso il device, una volta per processo: il
  ripristino si prova senza reimpostare il driver vero (che tocca tutti i programmi). Nel registro
  "GPU persa" (0x887A0007) e "GPU ripristinata";
- `ZF_ICONA_FALLISCI=<n>` (variabile d'ambiente, solo z-f-dev): i primi `n` tentativi di aggiungere
  l'icona nell'area di notifica falliscono, come con un Explorer lento all'accesso. Con 21 (1 + 20 a
  tempo, 63 s) il processo `--icona` deve restare vivo, e `prove\icona-prova.py taskbar` rimette
  l'icona (riga "aggiunta dopo i tentativi falliti"); si avvia con `Start-Process` di PowerShell con
  la variabile impostata nella sessione, e si chiude con `prove\icona-prova.py chiudi`;
- `dati-dev.sh salva|rimetti|mostra [nome]`: i file di `%APPDATA%\z-f-dev` copiati prima di una
  prova che li cambia (profili, preferiti, impostazioni) e rimessi dopo, con le finestre di prova
  chiuse; `mostra` dice cosa è cambiato. Si lancia da Bash (da PowerShell `bash` non c'è e il
  `rimetti` non parte); la copia `dati-<nome>` si cancella solo dopo aver letto «rimessi: …», mai
  nello stesso comando (18/12: `rimetti` non partito e copia cancellata, a mano si è ripulito
  `recenti.txt`);
- `preferiti-formato.sh`: la prova di `preferiti.txt` senza schermo (righe vecchie e nuove, zip,
  cartella segnata `file`, nome dato a mano, UTF-8, file che manca): z-f-dev ridotta a icona e
  senza attivarsi (non prende la tastiera), il file riscritto confrontato con quello atteso, i dati
  di prima rimessi. Con le finestre di z-f-dev chiuse;
- `rete.ps1 su|cade|torna|giu|mostra`: un'unità di rete vera sul PC (condivisione SMB `prova` e `Z:` → `\\127.0.0.1\prova`, DRIVE_REMOTE); creare e togliere la condivisione vuole l'amministratore (un UAC a comando, lo accetta Zyruel), `Z:` no. `cade` toglie la condivisione e lascia `Z:`, `torna` la rimette, `giu` pulisce: sempre `giu` a fine prova (SMB è in ascolto anche per la rete di casa);
- `rete-prova.sh crea|togli|mostra`: i dati di prova della rete senza un server (tre percorsi di
  rete di Windows in Network Shortcuts, verso una cartella su C:, la stessa da `\\localhost\C$` e
  un indirizzo che non risponde; cinque preferiti finti in `%APPDATA%\z-f-dev`). I percorsi di rete
  valgono per tutto l'account: si vedono anche in Explorer e nelle finestre vere di [z]f di
  Zyruel, quindi `togli` appena finita la prova;
- `rete-avvio.py [--giri N] [--attesa S] [caso …]` (154): il tempo alla finestra con un percorso dato
  sulla riga di comando (cartella, file, `/select,`, percorso che non c'è, rete che non risponde
  `\\192.0.2.1\prova`, file su `\\localhost\C$`); ogni caso è un processo `z-f-dev` suo, esito OK
  sotto 200 ms;
- `finti.py` (207): le funzioni comuni delle prove a messaggi di [z]f (la finestra di prova, la copia con appunti e
  Cestino finti, il suo registro, i dati di `z-f-dev`, il conto dei casi e `--caso`); le tre prove lo importano, non
  si lancia da solo. Lo stato della tastiera che scrive (`premuti`, `con`) può non tenere un tasto: sul PC di prova
  restano modificatori e Invio, non lettere, frecce, Canc e tasto Menu (`premuti` si ferma). Per quelli serve un
  cambio nella copia finta;
- `menu-lista-prova.py`: il menu della lista si chiude se cambia ciò su cui agirebbe; a soli messaggi, con Cestino e
  appunti finti (la copia di `finti.py`, che compila da sé);
- `filtro-casella-prova.py` (177): la casella del campo del filtro a soli messaggi (lista, anteprima, schede,
  riquadri; `--exe <file>` per un'altra build, `--foto` salva `build\casella-N.png` se un caso fallisce).
  Mentre si corregge: `--caso <testo>` (ripetibile) fa solo i blocchi con un caso che lo contiene (11–15 s);
  `--finti` (compila la copia di `finti.py`) aggiunge incolla e taglio a menu aperto. Ctrl, Maiusc e AltGr
  con lo stato dei tasti della sola finestra di prova, niente appunti veri. La suite intera dura circa 10 minuti:
  **una volta per prompt, alla fine** (`CLAUDE.md`, "Provare");
- `destinazione-vaia-prova.py` (186): l'ordine per Destinazione e l'icona dello zip in «Vai a», a soli messaggi
  (`--exe <file>`, `--foto`); con `prove/dati-dev.sh salva|rimetti` intorno. Mentre si corregge: `--caso <testo>`
  (ripetibile) fa solo i blocchi con un caso che lo contiene (13–50 s). La suite intera dura circa 9 minuti:
  **una volta per prompt, alla fine** (`CLAUDE.md`, "Provare");
- `zt-filtro-casella-prova.py` (178): la stessa casella in [z]t, a soli messaggi (`--exe <file>`, `--foto` salva
  `build\casella-zt-N.png`; `--caso <testo>`, ripetibile, mentre si corregge: solo i blocchi con un caso che lo
  contiene nel nome, in 3–15 s invece di circa 2 minuti); vuole `build\processo-prova.exe` (`build.bat prova
  prove\processo-prova.cpp user32.lib advapi32.lib`), usa chiavi finte in `HKCU\Software\z-t-prova` e rimette
  `impostazioni.txt` di `z-t-dev`;
- `clic-rimandato-prova.py` (155): il clic rimandato su una voce già selezionata con la cartella che
  cambia a tasto premuto (messaggi alla finestra, foto in `build\clic-rimandato-N.png`);
- `giunzione-prova.py [unità]`: la cartella aperta rinominata o spostata da fuori, in 8 casi (giunzioni
  con `mklink /J` verso una cartella altrove o accanto, cartelle normali, solo maiuscole, dentro una
  giunzione); legge il titolo di z-f-dev ridotta a icona, senza mouse né tastiera. Con una lettera
  (`Z`, da `net use Z: \\127.0.0.1\C$`, senza amministratore) la prova passa da un'unità collegata.
  Con `prove/dati-dev.sh salva|rimetti` intorno: la finestra scrive `recenti.txt` di z-f-dev;
- `libero.ps1`: da quanti secondi il PC non riceve mouse né tastiera; le prove che portano finestre
  in primo piano partono solo a PC libero, controllato **prima** di avviare qualsiasi finestra o
  menu di prova (anche una sola, anche con un messaggio simulato: il menu prende il fuoco);
- `icona-prova.py clic|destro|chiudi|taskbar` (prompt 056): al processo `z-f-dev.exe --icona` manda i
  messaggi di Explorer (il clic sull'icona in X, Y dello schermo, "Chiudi", TaskbarCreated) senza
  muovere mouse né tastiera. Il clic vero sull'icona non si simula: `prove\solo-zyruel.md`;
- `finestre.ps1`: le finestre di z-f-dev con PID, posizione, misura e DPI (pixel veri, per
  `sposta.ps1`), titolo e riga di comando; al posto di `Get-CimInstance` scritto a mano. Tutte le
  finestre di ogni processo, dall'alto in basso, con quella in primo piano, ingrandita, ridotta o
  nascosta e il posto da non ingrandita (quello di un profilo). Anche quelle di servizio senza
  titolo: il menu a comparsa (`z-f-dev-popup`), l'avviso e la finestra nascosta dell'icona;
- `finestre-prova.py <prova>` (`python -I prove/finestre-prova.py …`): più finestre dello stesso
  processo (Ctrl+N) senza lo strumento dello schermo, con tasti veri, catture e confronto dei
  pixel. Prove: `impostazioni` (un'opzione di [z]f arriva all'altra finestra, una della finestra
  no), `tre [ordine]` (Alt+Su cambia solo la sua finestra, chiusura in quell'ordine, processo
  finito), `giri [n]` (memoria e mediana di "finestra nuova: contenuto"), `menu` (menu della shell
  aperto in una: l'altra risponde e scorre; la finestra del menu sparisce con la sua finestra),
  `profili` (`profili.txt` bloccato, scritto allo sblocco col processo vivo), `scorri [s]` (memoria
  con 1, 2 e 3 finestre, poi due che scorrono insieme: frame e attese del contesto D3D nel registro
  alla chiusura di ogni finestra, `devFrameStats`, solo `ZF_DEV`; con `--exe` della build di prima
  per il confronto della memoria), `persa` (GPU persa simulata con `ZF_GPU_PERSA` e due finestre:
  una perdita, un ripristino per ognuna, tutte e due ridisegnano; il confronto dei pixel vuole la
  rotellina verso dove la lista può scorrere, e con finestre larghe cambia poco), `esterno
  [separate]` (cartelle consegnate da fuori: scheda della finestra più in alto, o finestra nuova con
  `finestre_separate`; anche con la prima chiusa), `riavvio [icona]` (il riavvio dopo un
  aggiornamento: finestre e posti di prima, la ridotta a icona resta tale; `esterno`, `riavvio`,
  `nascosta`, `crash`, `bloccato` e `aggiornamento` vogliono nessun altro z-f-dev aperto, anche con
  `--forza`), `nascosta` (due finestre, la copia
  di 6000 file nella prima, tutte e due chiuse e una cartella da fuori con `finestre_separate`:
  `schede.txt` torna "aperto=" con la sola finestra nuova; vuole anche lei nessun altro z-f-dev
  aperto; con `nascosta scheda` senza `finestre_separate`: la principale nascosta torna visibile),
  `crash` (due finestre, processo ucciso per PID: `schede.txt` resta con "aperto=" e le due
  finestre, il processo nuovo le riapre) e `bloccato` (come `crash`, con `schede.txt` tenuto 70 ms
  all'avvio, `ZF_BLOCCO_S`: le finestre tornano; oltre i 100 ms la sessione si perde, da-sistemare);
  senza tastiera, quando la finestra di prova non viene davanti (col PC fermo da ore le altre si
  fermano): `riavvio uno` (la sola principale e il messaggio `z-f-dev.riavvio`: processo nuovo,
  riga di comando con `--riavvio`/`--finestra`, posto) e `aggiornamento` (il controllo chiesto
  dalla seconda di due finestre con `z-f-dev.controlla`, solo `ZF_DEV`, e la seconda chiusa prima
  dell'esito: la prima controlla di nuovo; il server di prova è nello script; nel registro
  "aggiornamento: esito senza finestra" è giusto, e così "errore di rete 12030" del primo controllo
  o di quello tenuto 4 s: è il server di prova, come in `da-sistemare.md`). Un argomento `--` in
  più (`--aggiorna-da`, `--gpu`) fa un processo a sé, che non riceve le cartelle da fuori: per il
  principale serve anche `--principale` (`main.cpp`; nel prompt 084 la consegna aspettava 15 s);
  `apri [n]` lascia n
  finestre aperte per le prove a schermo e stampa PID e HWND (poi `rimetti`, a finestre chiuse).
  Usa una sua cartella con 200 `.txt` (`%LOCALAPPDATA%\Temp\z-f-prova\finestre`), rimette i dati
  di `%APPDATA%\z-f-dev` a processo finito, stampa le righe nuove del registro; vuole una build
  con `ZF_DEV` (`--exe` per un'altra), parte solo a PC fermo da 20 s e senza altri z-f-dev aperti
  (`--forza` salta questi due: i tasti della prova stessa contano come uso del PC, quindi una prova
  subito dopo un'altra lo vuole) e si ferma se davanti non c'è una sua finestra. Con il PC fermo da
  ore (Zyruel lontano) una finestra nuova non va davanti e la prova si ferma con ogni build (prompt
  067, anche quella di prima): due finestre dello stesso processo senza tastiera si hanno col menu
  del launcher dentro un [z]f acceso (`icona-prova.py clic`, anche su un altro schermo). Gli aiuti (avvia, nuova, posa, davanti, tasto, scrivi, rotella, cattura,
  diversi, png, memoria, chiudi) si usano da uno script dello scratchpad con
  `runpy.run_path(…)["Prova"]()`, come scritto in cima. Per mettere davanti una finestra serve
  `davanti` (un Alt vero): `SetWindowPos(HWND_TOP, SWP_NOACTIVATE)` da un altro processo torna 1
  ma non cambia l'ordine sopra quella attiva (5/12, prompt 034). Tutte le prove passate il 4/12 a 100%.
  **Come libreria serve anche per provare una funzione a schermo senza lo strumento dello schermo**
  (e quindi senza il permesso da concedere): da uno script dello scratchpad `Prova().avvia(cartella)`,
  `davanti`, `tasto`, `scrivi`, `png` e `cattura.ps1` per una zona; i processi lanciati si cercano con
  `processi()` prima e dopo e si chiudono per PID. Il mouse vero (un `SendInput` assoluto, per il
  tooltip o un clic centrale) si manda solo dopo `_nostra_davanti()`, e a passi ravvicinati: un
  salto solo non fa partire il tooltip. Per un tempo (il ritardo del tooltip, cosa c'è a 100 ms da
  un clic) `png()` non va: `cattura.ps1` arriva circa 1 s dopo; si usa `cattura()`, una `BitBlt`
  nel processo in pochi ms, salvata in BMP (prompt 068). Le coordinate di un punto del PNG di `png()` valgono dal
  `GetWindowRect` della finestra, non dall'area interna. Serve il PC fermo (`libero.ps1`); una
  schermata intera mostra il desktop di Zyruel: per il pannello bastano le zone. Il DPI del PC è
  `GetDpiForSystem()`: a 96 le prove a 175% si fanno con `--scala=1.75` (`motore-minimo`; in [z]f dal prompt 136), tranne ciò che disegna Windows (menu della shell, dialoghi, ombra di DWM);
- **Un'opzione a schermo con i tasti veri, senza lo strumento dello schermo** (i messaggi di
  `finestra-prova.py` non tengono Ctrl, sezione 4; Zyruel in remoto: `request_access` non si può
  approvare, `libero.ps1` dice migliaia di secondi): `cartella.sh <nome> --apri --davanti` per il PID,
  `Prova()` con `p.pid = <pid>` (non serve `avvia`), `davanti`, `tasto(0xBC, CTRL)` per le opzioni, `rotella`
  e `png`; il clic vero con `clic.py <pid> x y` (la x del PNG di `png()` meno 8, il bordo di DWM; la y
  uguale). Il guard non lascia cancellare chiavi di registro, nemmeno quelle di prova di z-f-dev
  (prompt 057: `HKCU\Software\z-f-dev` resta). Quella chiave non è nel registro di Zyruel: Claude è
  un'app MSIX e le scritture in HKCU dei suoi processi vanno in un registro privato (Deduzione: il
  suo `reg delete` ha dato "chiave non trovata", il `reg query` di Claude la vede), quindi non gli si
  chiede di cancellarla e la voce `Run` che Claude legge può essere solo quella vera di Zyruel;
- **Senza la finestra davanti** (PC fermo da ore, o davanti una finestra di sistema da non toccare:
  prompt 068): è il modo normale di provare a schermo, `finestra-prova.py` (sezione 4). Dopo
  `os.environ["ZF_DIETRO"] = "1"` e `Prova().avvia(cartella)`, `foto`, `clic`, `tasto` e `testo` valgono con il suo PID, e così si
  confrontano i pixel di due build (menu col tasto Menu, voce attiva, avvisi, la tendina dei profili
  dal suo pulsante, il menu del launcher con `icona-prova.py destro X Y` e poi
  `finestra-prova.py <pid> --classe popup foto|muovi|clic`: il PID è quello che dice `elenco` o
  `finestre.ps1`, di solito [z]f acceso; senza `--classe` i comandi vanno alla finestra principale);
- `prove\confronto-messaggi-prova.py <vedi|menu|rete-conferma no|si|locale|grande no|si|primo-clic|doppio-clic
  [stesso-ordine]|gruppi-stato|rete-elimina|lotto-gesto [premuto] [fine]|lotto-gesto doppio [destro]|lotto-totali|cache-altro-lato|ferma [naviga] [rete]|riapre [finito]|avanzamento [cartelle|file|senza|cambi|ridotta|vedi]>`
  (dal 157): le prove del confronto a soli messaggi, con una
  finestra ridotta e senza tasti veri; alla finestra della shell si risponde con `prove\premi-shell.ps1`.
  `--exe <file>` prova una build di prima. `lotto-gesto`, `lotto-totali` e `cache-altro-lato` (dal 171)
  usano `ZF_CONTENUTO_LENTO=<ms>` (ogni gruppo del confronto per contenuto dura di più),
  `ZF_TOTALE_LENTO=<ms>` (ogni conto di una cartella dura di più) e `ZF_CACHE_PIENA` (cache delle
  dimensioni piena, ogni totale scaduto), solo z-f-dev. `ferma` e `riapre` (dal 181) usano
  `ZF_CONFRONTO_FILE_LENTO=<ms>` (ogni coppia di una visita dura di più). `avanzamento` (dal 182) usa
  anche `ZF_CONTENUTO_FILE_LENTO=<ms>` (ogni file di un gruppo dura di più), `ZF_CARTELLA_LENTA=<ms>`
  (ogni cartella visitata dura di più) e `ZF_LOG_AVANZAMENTO` (il registro dice coppie e righe in
  lettura). Per dire "nessun frame continuo" si contano i frame alla chiusura con due attese
  diverse. Le prove con tasti veri
  (`confronto-azioni-prova.py`, `confronto-prova.py`, `riquadri-prova.py`) vogliono il PC fermo;
- `riquadri-prova.py <prova>` (`python -I -X utf8 prove/riquadri-prova.py …`, usa `finestre-prova.py`
  e le sue regole): i riquadri salvati e riaperti, con finestre vere. `crash` (3 riquadri, processo
  ucciso per PID: il testo di `schede.txt` torna uguale), `profilo` (salva con "Crea profilo…",
  chiude un riquadro, riapre il profilo), `vecchi` (file di prima: un riquadro), `stretta` (profilo
  con più riquadri di quanti ne stiano nel posto salvato: la finestra si allarga ai minimi),
  `cattive` (file scritti male: un riquadro con le schede di tutti), `riavvio`, `nuova` (profilo
  con 2 finestre "in una finestra nuova"), `aggiungi` (cartella data all'avvio, dopo le schede
  salvate), `chiusa` (chiusura normale e `riapri_schede`), `sparite` (3 riquadri, due su cartelle che non ci
  sono più: ognuno ripiega da sé sulla cartella utente), `sparite-schede` (3 schede, 2 su cartelle
  sparite, aperte una dopo l'altra con Ctrl+2 e Ctrl+3: ripiegano tutte e due). Screenshot in
  `%LOCALAPPDATA%\Temp\z-f-prova\riquadri-*.png`;
- `istanza.bat`: istanza unica e `/select`;
- uno zip grande per provare l'annullamento dell'estrazione si fa con `zlib` a livello 6: lo `zlib-ng`
  di Python 3.14 con `compresslevel=1` scrive un solo blocco Deflate, che `zInflate` non interrompe
  (172, `da-sistemare.md`);
- in `z-f-dev` non si preme Invio in "Vai a" su una riga "Esegui: …": apre il file col programma
  associato (per uno `.zip` con parametri, il [z]f installato di Zyruel). Dal 180 uno zip da solo,
  senza parametri, si apre come cartella: prima di Invio si guarda che la riga non sia "Esegui" (172);
- `memoria.ps1 -Ids <pid>[,<pid>…]`: working set, memoria privata, memoria GPU, thread e handle
  di ogni PID (da Bash: `powershell -NoProfile -File prove/memoria.ps1 -Ids <pid>,<pid>`). Nel
  tempo, in sola lettura anche su un [z]f aperto (112): `-Every 1 -For 600 -Csv <file>` scrive ogni
  secondo working set privato (la colonna Memoria di [z]t: 21 MB a riposo contro 75 di privata),
  working set, privata, GPU, CPU (un core = 100; il Task Manager divide per i processori logici),
  thread e handle; `-Soglia <MB>` stampa i salti. Un campione costa 0,8 s: un picco di meno di un
  secondo non si vede, si cerca con un ciclo a 50 ms come `dirsize-profondo.py`. Il CSV si legge con
  `python -I -X utf8` (`csv.DictReader`), non a occhio; per un [z]f in uso si prende il PID con
  `Get-Process`, non lo si chiude;
- `dirsize-profondo.py [livelli]` (112): `z-f-dev` ridotta a icona su un albero di 3000 livelli
  (`\\?\`, sotto `%LOCALAPPDATA%\Temp\z-f-prova\profondo112`), F5, picco di memoria privata e di
  handle ogni 20 ms; esce con 1 se supera di 40 MB quella di prima (era +199 MB). Toglie l'albero.
  `dirsize-ricontare.py [secondi]`: un file che cambia ogni 5 s nella cartella aperta, F12
  fotografato all'inizio, alla fine, dopo un ingresso e dopo F5: "N cartelle" della riga
  "dimensione cartelle (thread)" deve restare 5, poi 10 e 15. Un picco di memoria che dura meno
  di un campione di `memoria.ps1` si cerca prima con `Get-Process` a 50 ms (`.Refresh()`);
- `stabilita.py [--ore 8] [--giri N] [--episodio 25] [--campione 300] [--avvii 30] [--senza-finale] [--forza] [--solo <operazione>] [--campione-giri N] [--attesa S] [--opzioni "…"]`
  (140): la stabilità in una sessione lunga, per una notte. Una principale di `z-f-dev` che resta
  aperta e intorno un ciclo di giri: una finestra nuova (cartella consegnata da fuori con
  `finestre_separate=1`, quindi niente Ctrl+N), entra e torna, F5, filtro, «Vai a» (F4), anteprima
  (Alt+P), tasti, rotellina, ridimensiona, riduci e ripristina, poi chiusa; sulla principale una
  scheda (+ e clic centrale), F12, la cartella con 5000 file in una finestra sua; ogni N giri a
  rotazione un episodio in un processo suo (GPU persa `ZF_GPU_PERSA`, lettura lenta
  `ZF_LETTURA_LENTA`, `\\192.0.2.1\prova` che non risponde: la finestra deve comparire subito).
  Ogni 5 minuti (e ai giri 10, 100, 200…) memoria privata e working set, handle, thread (da
  `memoria.ps1`), GDI e USER (`GetGuiResources`: F12 non li mostra), le righe nuove del registro
  non normali (§6) e `z-f-crash.txt` (dal 158 in coda, ogni voce con data e ora, PID e versione, tetto
  64 KB), di cui tiene una copia delle voci nuove. Alla fine cicli di avvio e chiusura, un crash forzato per PID con la ripresa
  (`schede.txt`) e `build\stabilita\<data-ora>\resoconto.md` (con `eventi.txt` e `campioni.csv`).
  **Niente tasti né mouse veri e niente schermo**: solo `PostMessage`, `SendMessageTimeout` e
  `WM_CLOSE`, quindi gira anche con lo schermo spento (con la sola eccezione di una cattura
  all'inizio per verificare le schede: se non va, le salta); tiene sveglio il sistema
  (`SetThreadExecutionState`), non parte a batteria né con altri `z-f-dev` aperti né con il PC
  fermo da meno di 20 s (`--forza` salta il secondo e il terzo), e se durante il ciclo qualcuno usa il
  PC aspetta. `--breve` (12 giri, un episodio ogni 4, 3 avvii, circa 5 minuti) è la prova dello
  script; un file `build\stabilita\STOP` lo ferma dopo il giro in corso. La soglia (Deciso, 18/12): privata,
  handle, GDI, USER o thread oltre il 10% dal giro 10 al giro 100, a finestre chiuse. Dal 21/12 un
  secondo criterio, sulla sola memoria privata: la retta dei campioni dal giro 50 oltre 0,10 MB per
  giro dà un SÌ nel resoconto, e con meno di 4 campioni «non valutabile» (`SOGLIA_PENDENZA`; Deciso con
  Zyruel il 21/12: criterio, soglia e regola; il motivo è proposto da Claude); l'handle resta un'informazione
  perché sale a gradino. Le cartelle
  di prova sono in `%LOCALAPPDATA%\Temp\z-f-prova\stabilita-ciclo` e le toglie lui;
- `handle-tipi.py <pid> [--nomi] [--csv f] [--ogni N --per M]` (159): gli handle di un processo per
  tipo. Una prova di più ore va lanciata staccata dall'app, con `Invoke-CimMethod -ClassName
  Win32_Process -MethodName Create` da PowerShell: un lavoro in background della sessione o
  `Start-Process` muoiono quando l'app si chiude;
- `crash-prova.cpp` e `uscita-scambio-prova.cpp` (dal 158, `build.bat prova`): il registro dei crash col
  codice vero del filtro (tre processi che cedono: tre voci in coda con data, PID e versione; il file di
  prima resta; il tetto; il filtro senza allocare, con l'heap bloccato) e la chiusura dell'ultima finestra
  durante lo scambio dell'exe, con una finestra vera e il motore vero (lo stato dello scambio lo mette la
  prova: il consenso di Windows non si clicca). `correzioni-messaggi-prova.py esc-ricarica [--exe <file>]`: Esc dopo la
  ricarica, a soli messaggi;
- `cattura.ps1 <x> <y> <larghezza> <altezza> <file.png> [-colori]`: una zona dello schermo coi
  pixel veri (coordinate dello screenshot dello strumento), per i colori che lo screenshot
  schiarisce (sezione 4, tema chiaro); con `-colori` stampa anche i colori della zona, i più
  frequenti prima, al posto di PowerShell o Python in linea sul PNG;
- `rotella-cattura.ps1 -procId <pid> -scatti " -3" -x … -y … -w … -h … -pre <file>`: rotellina
  mandata alla finestra nel punto del mouse e catture della zona ogni 30 ms, per vedere lo
  scorrimento morbido a metà (lo screenshot dello strumento arriva a animazione finita); con
  `-scatti 0` solo le catture, subito dopo un file creato da fuori. Parametri per nome: un `-3`
  da solo PowerShell lo legge come nome di parametro (1/12);
- `avvio.bat [volte] [exe]`: tempi di avvio con `--prova-avvio` (nel registro "prova avvio:
  contenuto", "primo fuoco", "icone", cioè la prima icona vera al posto dei segnaposto, e "icona
  fin.", l'icona della finestra con la misura grande nel codice; poi 120 frame di seguito, "frame"
  e "frame 90%", il tempo trascorso di un frame senza schermo né F12; la finestra si chiude dopo i frame;
  predefiniti 10 volte e `build\z-f-dev.exe`). `--prova-avvio` è un'opzione `--`: il processo non
  è il principale e non misura quello che fa solo lui (lettura di `schede.txt`, aggiornamenti;
  prompt 035). Ogni
  avvio porta una finestra in primo piano: **solo a PC libero**. Per confrontare due build,
  `avvio-confronto.sh` (sezione 7). Da Bash si lancia con `cmd //c 'prove\avvio.bat 1'` (o `1 build\z-t-dev.exe`
  per [z]t): **mai** `cmd //c 'start "" /wait …'`, perché cmd riceve `start \"\" /wait`, legge `\\` come
  programma e la shell mostra «Impossibile trovare '\\'» sullo schermo di Zyruel (18/12/2026). Da
  PowerShell, `Start-Process -Wait`;
- `rotella.py <pid> <scatti> [ctrl|maiusc|semplice] [x y]`: rotellina, Ctrl+rotellina e
  Maiusc+rotellina mandate alla finestra di quel PID (`WM_MOUSEWHEEL`, senza toccare mouse e
  tastiera), nel punto x y della finestra (pixel veri dall'angolo dell'area interna: la x dello
  screenshot per il suo fattore di scala, meno l'origine data da `ClientToScreen`) o al centro.
  Lo strumento dello schermo non tiene Ctrl né Maiusc con la rotellina (prompt 007: Maiusc+su ha
  fatto scorrere in verticale): lo zoom della lista e lo scorrimento di lato delle tabelle del
  Markdown si provano da qui (`python -I prove/rotella.py <pid> 1`), poi si guarda con uno
  screenshot. La rotellina orizzontale invece la manda lo strumento (`scroll` a destra o a
  sinistra). Funziona anche col tasto del mouse premuto dallo strumento (2/12: Ctrl+rotellina
  durante un rettangolo);
- `sposta.ps1 <pid> <x> <y> <larghezza> <altezza>`: sposta e ridimensiona la finestra di quel PID
  senza attivarla (pixel veri dello schermo). Serve a portarla fuori dalla zona coperta dello
  screenshot (sezione 4), a una misura precisa (984 × 672, la larghezza minima), a ridimensionarla
  durante un trascinamento e a spostare una seconda finestra di prova senza cambiare chi è attiva;
- `predefinito.bat`: [z]f al posto di Explorer (apre cartelle come un altro programma e simula
  Win+E); `ripristina-explorer.bat` è l'emergenza che rimette Explorer;
- `hw.bat`, `warp.bat`, `ibrido.bat`: GPU (WinSxS con `--gpu=hw`, `--gpu=warp`, ibrido);
  `msvc.bat` apre WinSxS con `build\z-f.exe`; `home.bat`, `desktop.bat`, `system32.bat` aprono
  z-f-dev lì;
- `aggiornamenti-prova.py <cartella>`: un server locale che fa da GitHub, per provare
  l'aggiornamento con `--aggiorna-da=http://127.0.0.1:8766` su una **copia** dell'exe in una
  cartella di prova (l'exe viene sostituito); con `--altre=N`, `--tag=` e `/vecchio` le Release di
  più app, il prefisso dei tag e il 301 (intestazione dello script). Per provare con il vero GitHub:
  `--aggiorna-da="https://api.github.com/repos/Zyruel/-z-/releases?x="` (quello che [z]f aggiunge
  finisce nel parametro `x`), su una copia con la versione abbassata in `id.h`;
- `aggiornamenti-casi.py <exe> <cartella> [caso…] [--prima] [--giri=N]`: i casi della prova degli
  aggiornamenti (una pagina, due app, ponte, 301) uno dopo l'altro, con il server di prova, una
  copia di z-f-dev per caso, l'esito letto dal registro e la finestra chiusa per PID; esce con 1 se
  un caso non torna. Rifiuta `z-f.exe` (scriverebbe nei dati veri);
- `clic.py <pid> <x> <y> [attesa_ms] [--da <x0> <y0>] [--destro]`: mouse e clic veri
  (`SendInput`) nella finestra di quel PID, il clic `attesa_ms` dopo l'arrivo sul punto
  (predefinito 30), arrivando da x0 y0; coordinate dentro la finestra come `rotella.py`
  (l'origine la dà `ClientToScreen`). Per ciò che cambia nei primi 100 ms sotto il mouse (glifo
  di un preferito, cestino, dissolvenze) e per un clic a un tempo preciso dopo un cambiamento da
  fuori (2/12: un file creato e, 15 ms dopo, il clic su un preferito, da uno script dello
  scratchpad che importa `clic.py` con `runpy`). La finestra deve essere davanti (prima un clic
  dello strumento sulla barra del titolo), altrimenti non fa niente; muove il mouse vero, quindi
  solo con Zyruel che lo sa. I messaggi mandati con `PostMessage` non bastano: `WM_MOUSEMOVE` fa
  partire `TrackMouseEvent`, che dà subito `WM_MOUSELEAVE` se il mouse vero è altrove;
- cartelle di prova con file finti: `griglia-prova.py` (griglia e miniature; vuole Pillow, che
  qui è nei pacchetti dell'utente: si lancia senza `-I`, che li esclude, 2/12),
  `anteprima-prova.py` (anteprima), `formattata-prova.py` (anteprima formattata: JSON, XML e
  Markdown, piccoli e grandi, sbagliati e tagliati a 256 KB). Senza schermo, `formattata-tokenizer.py`
  copia i tokenizer veri di `preview.cpp` in un programma a parte che dice classi, nodi e tempo
  di un file, e con `--righe` il Markdown com'è letto (i passi in cima allo script). Gli spazi
  a fine riga nei file finti si scrivono `\x20`: lo strumento Edit li toglie (nel 004 i "due
  spazi che vanno a capo" erano spariti);
- misure e confronti a parte, senza interfaccia: `zip-prova.cpp`, `collegamenti-prova.cpp`,
  `dialoghi-prova.cpp`, `shell-verbi.cpp`, `colonne-nascoste-prova.cpp` (le colonne nascoste per spazio e «non ci sta», senza finestra), `vai-a-misura.cpp`, `vai-a-esegue-prova.cpp` (`app\z-f\runcmd.cpp` incluso com'è: file e comandi di "Vai a", 28 casi e il tempo; `build.bat prova prove\vai-a-esegue-prova.cpp user32.lib advapi32.lib`), `costi-frame.cpp`,
  `ime-avvio.cpp`, `coda-miniature-misura.cpp` (`thQueuesTakeBack` con code miste, com'era e
  com'è), `processi-prova.cpp` (per [z]t: cosa si legge dei processi senza diritti e quanto costa,
  per sezioni; il comando di compilazione in cima al file, i numeri in `docs/z-t/ARCHITETTURA.md`), `icona-grande-prova.cpp`, `icona-misure.cpp` (l'icona di [z]f a ogni misura
  da 100% a 225% senza cambiare il DPI: tempo e immagine), `device-misura.cpp` (memoria e tempi
  di uno o due device Direct3D e di una o due swapchain nello stesso processo: un caso per
  processo con l'argomento `A`, `B` o `C`, PID stampato, poi `memoria.ps1`), `tls-prova.cpp`
  (un oggetto `thread_local` con costruttore: in quanti thread lo costruiscono MSVC e zig, e il
  costo di un thread; prompt 032), `tabella-misura.cpp` ([z]f intero senza `wWinMain`: ordine,
  filtri, valori e gruppi su 100.000 voci finte, e dal prompt 079 le colonne: geometria, bordi,
  intestazione, imbuto, larghezze, adattamento, i tre menu; con `verifica` un'impronta di ogni risultato, per
  dire se due versioni del codice si comportano allo stesso modo; si esegue da `build\misura`,
  perché il registro va accanto all'exe; prima e dopo un cambio con `confronto.sh`, sezione 7),
  `tabella-posti-prova.cpp` (il motore da solo, senza finestra, `build.bat prova prove\tabella-posti-prova.cpp
  user32.lib`: la mappa dei posti della tabella, controlli con l'uscita 1 se uno non passa; con `misura` anche
  i tempi su 100.000 voci; per il confronto col codice di prima, vedi l'intestazione del file; prompt 146a),
  `colori-prova.cpp` (il motore da solo: stampa tutti i `C_*` nei due temi e `WINDOW_*`, `NOTICE_*` con
  l'`id.h` di un'app trovato con `/I`, per esempio `build.bat prova prove\colori-prova.cpp /Iapp\z-f`;
  con `/DPROVA_APP` un'app d'esempio che cambia accento, finestra e avviso d'errore. Per il prima e il
  dopo di una modifica a `core/theme.h`: `git archive HEAD core -o x.tar`, estratto in una cartella con
  `prove\colori-prova.cpp` e `build.bat`, e le due stampe ordinate a confronto);
  come si compilano è scritto in cima a ognuno. Un
  programma che include [z]f e cambia `A.cur` azzera prima vista, ordine e cursore, come
  `onListing`; con l'uscita rediretta in un file, `setvbuf(stdout, nullptr, _IONBF, 0)`, o un crash
  sembra avvenire dove finisce il buffer;
- `online-prova.cpp`: file solo online senza OneDrive (una radice di sincronizzazione finta con
  l'API Cloud Files di Windows). `passi` misura le chiamate di [z]f su segnaposto nuovi;
  `attendi <secondi>` resta in ascolto mentre si prova z-f-dev sulla cartella con
  `prove\dev.bat`, e alla fine dice quanti file ha scaricato ogni processo.
- `uscita-prova.cpp <pid> [secondi]`: cosa tiene vivo un processo dopo la chiusura. Si avvia
  subito dopo `taskkill //PID <pid>` (senza `/F`) e scrive le pile dei thread quando cambiano,
  fino all'uscita (solo nomi di modulo e offset: per le funzioni di [z]f si ricompila con
  `cmd //c '.\build.bat z-f dev map'` e si cercano gli offset nel .map, base `0x140000000`; con un
  `build.bat` di prima del 176, finché il ramo dell'app non unisce `dev-core`, si ricompila con
  `LINK='/MAP:build\z-f-dev.map' cmd //c '.\build.bat z-f dev'`).
- `winhttp-giri.cpp <url> [giri] [proxy|senza] [nuova|unica] [riprova]`: una GET WinHTTP ripetuta
  contro il server di prova degli aggiornamenti, con la sequenza di `httpGet`; dice quale chiamata
  fallisce e con che codice (12030). Si compila con `build.bat prova prove\winhttp-giri.cpp winhttp.lib`.
- `tema-avvio.cpp [volte] [exe] [opzione]`: il tema all'avvio, a schermo. Avvia z-f-dev in una
  finestra separata e scrive i cambi di colore di quattro punti della finestra (letti dallo schermo
  ogni 6 ms circa) col tempo dall'avvio; il tema lo decide `%APPDATA%\z-f-dev\impostazioni.txt`.
  Porta la finestra in primo piano: **solo a PC libero**. Legge con una `BitBlt` sola per lettura:
  un `GetPixel` per punto costa decine di ms (prompt 010: due letture per avvio).
- `appunti-prova.cpp`: gli appunti occupati da un altro programma. `occupa <secondi>
  [senza-finestra]` li tiene aperti, `fermo <secondi>` li possiede e non risponde ai messaggi
  (chi li svuota lo aspetta), `chi` dice proprietario e testo; si prova intanto Copia percorso o
  Taglia in una casella di z-f-dev.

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
    comparsa del launcher o il suo avviso, con gli stessi comandi.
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
  strumento.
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

Solo per ciò che 4.2 lascia fuori. Tutto qui sotto vale per `z-f-dev.exe` e, con il suo nome, per
`z-t-dev.exe`.

- **Un clic su un'icona dell'area di notifica solo se è la nostra, identificata prima** (21/12/2026:
  nella prova 170 un tasto destro su un'icona presa a caso era di un altro programma avviato come
  amministratore; il suo menu è rimasto aperto più di 12 minuti e finché c'è `SetCursorPos` e Esc
  non fanno niente). Prima del clic si legge il tooltip dell'icona (mouse fermo sopra) o si cerca la
  finestra dell'icona per PID di `--icona`; se non si riconosce, non si clicca e la voce resta a Zyruel.
  Un menu di un altro programma lasciato aperto non si chiude con tasti (Alt+F4 può chiudere il suo
  programma): lo si dice a Zyruel.

- **Il permesso (`request_access`) si dà solo sul PC, una volta per sessione**
  (https://code.claude.com/docs/en/desktop.md, "Computer use"): se Zyruel non è lì la richiesta
  viene rifiutata da sola, anche se in chat ha detto di sì o "pc libero". Nella 1.0.0-beta.10, 6
  richieste negate in 4 sessioni e quattro suoi messaggi per capire perché non succedeva niente.
  - **Zyruel lontano** (scrive dal thread del progetto o dal telefono, o dice che non è al PC):
    niente `request_access`. Si fa tutto quello che non chiede lo strumento dello schermo
    (compilazione, registro, programmi e script di `prove\`, per esempio `formattata-tokenizer.py`,
    e le prove a messaggi di 4.1, che non vogliono il permesso), si scrivono in
    `prove\da-verificare.md` (sezione 8) solo le prove che chiedono lo strumento (4.2) e lo si dice
    in una riga: "le prove con il mouse vero aspettano che tu sia al PC per premere Consenti".
  - **Zyruel al PC:** prima della richiesta gli si dice che sta per comparire e che va premuto
    "Consenti"; se non si sa dov'è, glielo si chiede.
  Prima si avvia la finestra di prova (`prove\dev.bat`), poi
  si chiede, in una sola richiesta, `["z-f-dev.exe", "File Explorer"]` (`z-t-dev.exe` per [z]t):
  - `"z-f-dev.exe"` o il percorso completo dell'exe. `"z-f-dev"` e `"[z]f"` non sono
    riconosciuti, e nemmeno l'exe se non è in esecuzione (39 richieste fallite nelle sessioni
    della 1.0.0-beta.4; lo ferma `.claude/hooks/regole.sh`). Lo stesso per i programmi di prova
    (`"dialoghi-prova.exe"`, avviato prima);
  - con `systemKeyCombos: true` lo strumento manda anche Alt+Tab e Alt+F4 (provato l'1/12: prima
    le prove con Alt+Tab restavano da fare). Con `clipboardWrite` il `type` di un testo lungo
    passa dagli appunti di Zyruel e li sostituisce: lo si dice. L'1/12 anche senza
    `clipboardWrite` un `type` con un percorso (`C:\…`, `\\server\…`) è passato dagli appunti
    ("Typed (via clipboard)"): lo si dice sempre prima di scrivere percorsi;
  - `"File Explorer"`, concesso solo per il clic: quando davanti c'è il desktop lo strumento
    rifiuta qualsiasi clic, anche quello che riporta davanti z-f-dev ("The desktop shell is
    frontmost": 13 volte in 7 sessioni della 1.0.0-beta.6, poi chiesto a parte in 5). Si usa solo
    per quel clic: niente doppio clic, tasto destro o Invio sul desktop.
- **Prima dei tasti, la finestra davanti:** un clic su z-f-dev (al centro della barra del titolo,
  lontano dai pulsanti) all'inizio di ogni batch che preme tasti. Altrimenti i tasti finiscono
  nel desktop o nella finestra di Claude e il batch si ferma (44 volte nella 1.0.0-beta.4).
  - Per riportarla davanti si clicca, **mai `open_application` su z-f-dev**: avvia una seconda
    finestra di prova (3 volte nella 1.0.0-beta.6, lo ferma `regole.sh`).
  - La finestra di avanzamento di Windows di una copia lunga va davanti e prende la tastiera:
    un tasto durante la copia va a lei (1/12, Ctrl+Shift+N perso). Prima si clicca sulla lista.
    Compare con un ritardo e può riprendere la tastiera anche dopo quel clic (prompt 015: ↓ è
    arrivato a [z]f, il "txt" del filtro subito dopo no): un filtro "durante la copia" si scrive
    prima di incollare, e durante si cambia solo il cursore, con un clic e una freccia.
  - La barra del titolo di [z]f è la barra delle schede: dopo aver ristretto la finestra il "+"
    si sposta, e un clic "al centro" può aprire una scheda (1/12). Il punto si riprende dallo
    screenshot dopo ogni cambio di dimensione.
- **Il tema chiaro non si giudica dallo screenshot:** lo strumento schiarisce i colori quasi
  bianchi (bordi `C_LINE`, righe alterne `C_CODE`, selezione `C_SEL` spariscono, il testo nero
  sembra grigio), anche nello zoom. Si guarda con `prove\cattura.ps1` (pixel veri in un PNG, poi
  Read), che però vede la barra dello strumento in alto a destra (1/12: tabelle "senza bordi" che
  invece li avevano).
- **L'exe rinominato perde il permesso:** lo strumento riconosce le finestre dal percorso
  dell'exe del processo. Con `build\z-f-dev.exe` rinominato mentre le finestre sono aperte (per
  la prova di "Nuova finestra" che non parte, o per LNK1104) le finestre spariscono dagli
  screenshot e i clic vanno al desktop, anche dopo aver rimesso il nome. Si chiede il permesso
  anche per l'exe col nome nuovo (`request_access` col percorso completo, Zyruel al PC preme
  Consenti) e le finestre tornano visibili (2/12: così è passata la prova dell'avviso "non esiste
  più"); senza, si chiudono per PID e si riaprono.
- **Nomi dei tasti:** `=` e `+` si scrivono come carattere (`ctrl+=`); `ctrl+equal` e `ctrl+plus`
  fermano il batch ("Invalid key name", 1/12).
- **`hold_key` non ripete:** tiene il tasto, ma Windows non manda le ripetizioni per i tasti
  simulati (1/12: X tenuta 2 s nel filtro scrive una X sola). Le prove "tenendo premuto" un tasto
  restano a Zyruel.
- **Niente tasti col tasto del mouse premuto:** dopo `left_mouse_down` lo strumento rifiuta ogni
  `key`, anche in una chiamata a parte (1/12: "the left mouse button is already down"). Le prove
  "trascinando…, Alt+Tab" o "…, Esc" restano a Zyruel. Un clic con un tasto (`text: "shift"`)
  preme prima il tasto, come una persona: con un menu di [z]f aperto Shift lo chiude.
- **Mouse fermo e lista che cambia:** i cambi si fanno da fuori (un file creato o rinominato da
  Bash nella cartella di prova), non coi tasti: ogni tasto chiude il tooltip (`WM_KEYDOWN` →
  `tipHide`), anche F5. I totali delle cartelle restano in cache 60 s (`DS_FRESH`): per vederli
  cambiare si aspetta un minuto con `wait` dello strumento (il `sleep` lungo di Bash è bloccato).
- **Bordi delle colonne:** la fascia è larga pochi pixel e lo screenshot non mostra la linea: si
  mette il mouse sul punto e si guarda con `cattura.ps1` (la linea compare solo sopra la fascia).
  Un bordo comanda la colonna alla sua **destra**: per allargare Tipo si trascina il suo bordo
  sinistro verso sinistra (4/12: trascinato quello di Data modifica, sembrava un difetto).
  Una rinomina da fuori che cambia solo le maiuscole si fa con `cmd //c "ren Viaggi viaggi"`: `mv`
  di Bash non la fa in un passo.
- **Alt+Tab verso una finestra concessa:** con una seconda finestra z-f-dev aperta per ultima
  (`prove\dev.bat` su un'altra cartella di prova) Alt+Tab va lì e i clic dopo restano permessi; la
  stessa finestra fa da sorgente per i "file trascinati da fuori" (1/12).
- **Ingrandire, non trascinare il bordo fuori:** un `left_click_drag` che finisce sul desktop è
  rifiutato (Explorer solo clic), quindi la finestra si allarga col pulsante ingrandisci, e un
  pannello si stringe trascinando il suo divisorio dentro la finestra.
  - Se davanti c'è un'app che non è né z-f-dev né il desktop (un desktop remoto, un programma
    di cattura), Zyruel sta usando il PC: ci si ferma e si aspetta (sopra, "Rispetto per
    Zyruel").
- **Ctrl+rotellina:** lo strumento non tiene Ctrl con la rotellina (`scroll` con `text: "ctrl"`
  non lo manda): si usa `prove\rotella.py` (sezione 3), non uno script improvvisato (un tentativo
  con Windows Forms è stato negato dal classificatore).
- **Trascinamenti nel batch:** fra `left_mouse_down` e `left_mouse_up` solo movimenti e attese,
  niente tasti (il batch viene rifiutato). Una breve `wait` prima del primo movimento evita "could
  not be verified this soon". Il mouse non esce dalla finestra di prova: sul desktop (Explorer,
  solo clic) il movimento viene rifiutato e il batch si ferma col tasto premuto (si rilascia con
  `left_mouse_up`). Per far scorrere oltre il bordo basso si ingrandisce la finestra e si va sulla
  banda in fondo (prompt 006).
  - **Mai `left_click` e subito `left_mouse_down` sullo stesso punto:** arrivano come doppio clic
    e il file si apre (4/12 sera: un .txt aperto in Notepad++, che è andato davanti col tasto del
    mouse ancora premuto, e lo ha dovuto rilasciare Zyruel). Si seleziona col clic, poi
    `mouse_move` di qualche pixel e `wait` di 1 s prima del tasto premuto.
- **Due finestre dello stesso processo** (Ctrl+N): le prove senza schermo sono in
  `finestre-prova.py` (sezione 3). `taskkill //PID` senza `/F` ne chiude una per volta: con due
  finestre si ripete (4/12). `finestre.ps1` le vede tutte, `sposta.ps1` solo la
  prima per PID. Per affiancarle: Win+→ sulla seconda, poi un clic sulla miniatura della prima
  nell'aiuto di Windows per affiancare (4/12 sera). Nell'aiuto possono comparire finestre di
  Zyruel: si clicca solo z-f-dev.
- **Nomi dei tasti di pagina:** `pagedown` e `pageup`; `Next` e `Page_Down` fermano il batch.
- **La scala del monitor si legge in F12, non si presume:** "icone 16 px" è 100%, "28 px" 175%.
  Il 4/12 notte il monitor era a 100% e due esiti erano stati scritti "a 175%" (corretti dopo).
- **Prove col mouse nella lista:** si fanno in una cartella di prova con file finti
  (`prove/cartella.sh`), mai in cartelle vere. Il trascinamento dei file parte da icona e nome di una voce selezionata, e in
  una cartella con nomi lunghi il nome occupa tutta la colonna: un punto che sembra vuoto può
  avviare uno spostamento vero (è successo in WinSxS, annullato). **Prima di premere, uno zoom
  sul punto.**
- **Le coordinate si leggono dallo screenshot intero, non dallo zoom:** l'immagine dello zoom non
  dice la sua scala, e una x stimata da lì sbaglia di qualche pixel (prompt 007: un doppio clic su
  "10" è caduto sullo spazio prima). Lo zoom serve a guardare, poi il punto si prende sullo
  screenshot. Lo stesso per il PNG di `cattura.ps1` (1/12: un clic su "… 3 voci" stimato da lì è
  caduto sulla parentesi, e sembrava un difetto).
- **Alt+Tab verso Claude:** la finestra di Claude sta sull'altro monitor, quindi dopo Alt+Tab il
  mouse resta sopra z-f-dev e Windows le manda un movimento: si prova il caso "un'altra app
  davanti che non copre il mouse" (1/12, tooltip che tornava). Chi è davanti lo dice
  `GetForegroundWindow` (da PowerShell con `Add-Type`), non lo screenshot, che non mostra Claude.
- **La finestra di avanzamento di una copia** è di z-f-dev: i clic sulla lista e il testo nel
  filtro durante la copia passano (2/12 sera). Se un batch si ferma con "Z-f-dev is not in the
  allowed applications", davanti c'è una z-f-dev di un'altra sessione (un altro exe, nel suo
  scratchpad): `prove\finestre.ps1` lo dice, e lo schermo si chiede a chi l'ha aperta.
- **Un avviso informativo dura 2,5 s** (`NOTICE_INFO`): dopo uno script da Bash il batch dello
  strumento arriva qualche secondo dopo e l'avviso è già sparito. Lo script si lancia in
  background con un'attesa (`(sleep 4; python …) &`) e il batch guarda la barra ogni 0,6 s (2/12
  sera: "Profilo … eliminato", creduto mancante, c'era).
- **Clic rapidi (doppi, tripli):** due `middle_click` o `left_click` di fila nel batch arrivano
  come due clic separati, non come doppio clic (prompt 014: due clic centrali hanno chiuso due
  schede invece di provare `WM_MBUTTONDBLCLK`). Si mandano alla finestra nel punto del mouse come
  li manda Windows (DOWN, UP, DBLCLK, UP, DOWN…) con `PostMessageW`, come fa `rotella.py`; il
  `double_click` dello strumento invece arriva come doppio clic.
- **Ciò che si sposta sotto il mouse:** lo strumento muove il mouse e clicca dopo più dei ~100 ms
  di una dissolvenza: un clic durante la dissolvenza (il cestino che entra accanto al glifo rosso
  di un preferito) si prova con `prove\clic.py` (sezione 3), con la finestra davanti (prompt 009 e
  2/12: quando il glifo scivolava, il clic a 37 ms dall'arrivo armava il cestino; dal 4/12 il
  glifo resta fermo).
- **Una zona coperta nello screenshot:** lo strumento copre con un rettangolo la finestra di
  un'app non concessa, anche quando sta dietro (prompt 016: il centro dello schermo, sopra la
  finestra ingrandita). `cattura.ps1` lì vede i pixel veri di z-f-dev (2/12: i valori di F12),
  quindi la zona si legge da lì; per cliccare si porta la finestra di prova fuori dalla zona con
  `sposta.ps1` (2/12: a sinistra, 600 × 1330), mai un clic dentro la zona coperta. La barra di
  Claude, in alto a destra e sempre in primo piano, invece copre davvero: una finestra ingrandita
  ci finisce sotto (anche per `cattura.ps1`), una larga 2000 px no.
- **Un avviso che non si vede:** sta tra il filtro e i contatori, e con la finestra di prova
  stretta e l'anteprima larga non ha spazio (prompt 009): si chiude l'anteprima (Alt+P) o si
  allarga la finestra prima di guardarlo.
- Attenzione a dove si clicca nella barra del titolo di [z]f: a destra ci sono riduci,
  ingrandisci e chiudi.
- Non usare `open_application` per un programma di confronto già aperto, perché ne apre una
  finestra nuova: per portarlo davanti basta cliccarlo.
- Lo strumento che controlla lo schermo non lascia cliccare nei dialoghi Apri/Salva: il salto
  "al ritorno" (`filedlg.cpp`) con un dialogo vero lo prova Zyruel. Senza mouse né tastiera lo
  simula `dialoghi-prova ritorno <pid di z-f-dev> <A> <B> [ms] [ms in [z]f]`, che funziona anche a
  PC bloccato (porta davanti le finestre e legge il primo piano dalla notifica).

### 4.4 Foto di riferimento: l'aspetto a 100%, 175% e 200% in un confronto

Un cambio di aspetto si vede in un numero, non a occhio (prompt 136). `prove/riferimento.py` fa la foto
di un ritaglio della finestra di prova (la cattura di `finestra-prova.py`, 4.1) e la confronta pixel per
pixel con una salvata prima; solo libreria standard. Le foto stanno in git, in
`prove/riferimento/<scala in percento>/<nome>.png`, solo ritagli piccoli (0,8–9 kB i primi tre); la
soglia è 0 pixel diversi (decisi da Zyruel il 18/12/2026).

- **Scala:** `bash prove/cartella.sh <nome> --fissa --apri --scala 1.75 --misura 1800 1200` apre la
  finestra a 1,75 su una cartella sempre uguale (`--fissa`: stessa data di creazione e modifica a ogni
  voce, `grande.bin` con byte fissi). `--scala` è `prove\dev.bat --scala=1.75`: forza la scala
  dell'interfaccia (da 1,0 a 3,0) anche col PC a 96 DPI, per tutto quel processo; il DPI della finestra
  resta 96 (`misura`). Senza forzarla, 100% e 200% sono quelli del monitor.
- **Il mouse vero fuori dalla finestra:** con il cursore sopra la finestra l'hover e il tooltip finiscono
  nella foto, e il mouse di Zyruel non si tocca: `riferimento.py` rifiuta la foto (uscita 3) e si sposta la
  **finestra**, sempre alla stessa misura, per esempio
  `powershell -NoProfile -File prove/sposta.ps1 <pid> 700 100 1800 1200` (1784 × 1192 di area interna a
  1,75: la misura cambia i riquadri, quindi i ritagli).
- **Salvare e confrontare:** `python -I -X utf8 prove/riferimento.py salva <pid> <nome> --scala 1.75
  --ritaglio x y w h` e, dopo la modifica, `confronta <pid> <nome> --scala 1.75` (il ritaglio lo legge dal
  file). `--scala` si dà sempre: la cartella si ricava dal DPI della finestra, che con la scala forzata
  è 96, e senza la foto finisce nella serie 100. Uscita 0 uguale, 1 diversa (quanti pixel, il rettangolo che
  li contiene, `build\riferimento-<scala>-<nome>.png` con le differenze in rosso), 2 misura diversa o
  riferimento mancante, 3 errore. Un pannello si apre prima con `clic` (⚙ per le opzioni: 31, 1166 a 1,75).
- **Scegliere il ritaglio:** parti della finestra che non dipendono dai dati di z-f-dev: titolo di una
  sezione, intestazione della tabella, un pannello nella parte che non mostra preferiti, unità o spazio
  libero. Cosa fa cambiare una foto senza che il codice cambi è nell'intestazione dello script (dati di
  `%APPDATA%\z-f-dev`, tema «Come Windows», una casella col cursore del testo, la scheda video: con
  `prove\warp.bat` è un'altra serie). Se due foto della stessa cosa non vengono uguali, ci si ferma e si
  scrive perché: la soglia non si allarga.
- **Miniature: la cache di Windows cambia la prima foto (prompt 132, 18/12):** nella prima finestra su una
  cartella di immagini mai viste le miniature non vengono dalla cache delle miniature di Windows, nelle
  successive sì, e i pixel sono molto diversi (37% di una lista a icone). Si lancia la finestra una volta e
  la si chiude prima di `salva`, e si fa sempre un `confronta` di controllo con la stessa build (0 pixel) prima
  di confrontare due build. Per confrontare due build, quella «prima» si compila in un `git worktree add
  --detach` nello scratchpad. A 1:1 (miniature e anteprima sono già ridotte alla misura e disegnate 1:1) anche
  `ZF_IMG_LINEAR` dà 0 pixel diversi: per vedere il campionatore serve un'immagine disegnata a una scala
  diversa da quella decodificata (non provata).
- **Una foto salvata cambia solo di proposito:** se il cambio di aspetto è voluto (nuovo colore, nuova
  misura), si rifà `salva` e il commit lo dice; il confronto a 0 serve a vedere i cambi che nessuno voleva.
- **Cosa resta a Zyruel:** il «mi piace» e ciò che 4.2 lascia ai messaggi (il tooltip, il mouse vero, il
  trascinamento di file). Le voci «a 175%» di `prove/solo-zyruel.md` che sono troncamenti, allineamenti e
  angoli si verificano con le foto; il 18/12 la prima è stata il pannello delle opzioni.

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
ora (prompt 039: un filtro "19:4" ha preso righe di altri giorni). Voci **normali**, da non
segnalare:

- all'avvio, due voci dello stesso evento, il passaggio WARP → GPU: `primo Present GPU`
  (15–30 ms, il driver prepara la swapchain nuova; fino a novembre 2026 si chiamava
  `Present lento`) e `messaggio lento 0x8034`, che lo contiene (circa 30 ms; fino al prompt 078 `0x8002`);
- `primo Present GPU` (15–30 ms) anche subito prima di `finestra nuova: contenuto`, circa una
  volta su due: la finestra nuova disegna subito sulla GPU con una swapchain sua (fino al 4/12
  si chiamava `Present lento`; `prove\finestre-prova.py giri`);
- può comparire `messaggio lento 0x0006`, con dentro `0x0281`: è il primo fuoco della finestra,
  in cui Windows avvia il Text Input Framework (di solito 12 ms, a volte 25–80;
  `prove\ime-avvio.cpp`). Dopo la 0.25 succede dopo il primo frame (F12, "attivazione"), quindi
  non ritarda più il contenuto (`docs/z-f/ARCHITETTURA.md`, "Avvio, finestra e rendering");
- `attesa vsync lunga` (40–110 ms) è un debito tecnico noto (CLAUDE.md): si segnala solo se
  cambia;
- `chiusura: file salvati` a ogni chiusura della finestra principale (0,2–0,8 ms): si segnala
  solo se supera qualche millisecondo;
- `chiusura: WM_DESTROY` e `chiusura: resto di DestroyWindow` sono le parti di una chiusura lenta
  (`messaggio lento 0x0010`) e compaiono solo con lei, in coppia (notte del prompt 149: 37 coppie su
  3218 giri, tutte dopo una GPU persa; WM_DESTROY mediana 0,7 ms, il resto di DestroyWindow mediana
  71 ms, fino a 119; il messaggio intero fino a 120 ms): di giorno il «resto» lento compare anche senza GPU persa
  (55 chiusure su 747, 7%, misurate nel prompt 164: ARCHITETTURA, «Una chiusura lenta»), quindi si segnalano solo
  se tornano in serie o sopra i 120 ms. Due messaggi lenti isolati della stessa notte, una volta ciascuno in 3218
  giri e mai ripetuti, sono normali: `messaggio lento 0x000F` (`WM_PAINT`, 66 ms) e `0x800D`
  (`WM_APP_PREVIEW`, 40 ms). `finestra chiusa: liberata` a ogni chiusura di una finestra (mediana 1,6 ms, da 0,4 a
  9,5 su 3770 chiusure): è una misura, si segnala solo se cresce;
- `profilo: finestre raccolte` a ogni salvataggio di un profilo, col numero di finestre in esadecimale
  (0,4 ms con 3): si segnala solo se supera qualche millisecondo;
- `riquadri: riaperti` a ogni riapertura di una finestra con 2 o più riquadri (avvio, riavvio, crash,
  profilo), col numero di riquadri in esadecimale (0,14–0,21 ms con 3, 3,8 ms in una prova con la
  finestra da allargare): si segnala solo se supera qualche millisecondo;
- `sessione: testo lento` solo oltre `LOG_MSG`: il testo delle schede e dei riquadri di una finestra
  (normalmente 0,02–0,03 ms con 3 riquadri);
- `menu a comparsa: primo frame` a ogni apertura del menu (codice 0 il processo solo menu, 1 un
  menu nel [z]f acceso; 15–60 ms) e `icona nell'area di notifica: pronta` a ogni avvio di `--icona`
  (la riga è di `core/tray.cpp`; fino al prompt 131 si chiamava `icona del launcher: pronta`), solo in
  z-f-dev (14,5–16 ms dalla creazione del processo, 25 il primo a freddo): sono misure, si segnalano
  solo se crescono; `icona all'avvio di Windows` a ogni clic sull'interruttore dell'opzione (codice 1
  acceso, 0 spento; 16 ms acceso, 4 ms spento): è una misura;
  `menu a comparsa: non parte (…)`, `menu del launcher: … non parte` e `icona nell'area di notifica: non …`
  sono errori, salvo `icona nell'area di notifica: non si aggiunge` ripetuta all'accesso a Windows
  (l'area di notifica non è pronta, fino a `ui::TRAY_RETRY_MAX` righe) se poi l'icona compare;
- `avvio: è un file?` (solo z-f-dev, prompt 154): la misura della domanda sul thread di lettura, codice 1
  se è un file, 0 se no: è una misura, non si segnala;
- `confronto: lavoro partito`, `confronto: lavoro finito`, `confronto: lavoro superato` e
  `confronto: cartelle toccate` (solo z-f-dev, prompt 201): il lavoro lungo del confronto, col numero
  di lavori o di cartelle in esadecimale: sono misure, si segnalano solo se a un'apertura partono più
  di 2 lavori;
- il passaggio WARP → GPU può arrivare anche come `messaggio lento 0x0113` (circa 50 ms, al
  posto di `0x8034`): è il timer che lo rimanda se l'interfaccia è occupata (`core/hybrid.cpp`).

Tutto il resto si legge e si spiega. "fuori finestra: <nome>" (solo z-f-dev, che poi si chiude)
è sempre un errore: un thread di lavoro ha usato lo stato di una finestra (ARCHITETTURA, "Stato
della finestra"), e il codice dice il thread.

## 7. Misurare

- Riferimento (CLAUDE.md, principio 2): contenuto visibile a 64–80 ms dall'avvio, frame sotto
  1 ms. I tempi li danno la barra di stato, il pannello F12 e il registro.
- **Avvio:** `prove\avvio.bat [volte] [exe]`, solo a PC libero; per un confronto
  `bash prove/avvio-confronto.sh [-n giri] [--subito] [--senza file.txt] <exe prima> <exe nuova> [-- argomenti]`:
  giri alternati, mediane di "contenuto", "primo fuoco" e "icone" con la differenza; parte solo
  se il PC è fermo da 2 minuti (`libero.ps1`), salvo `--subito`, solo quando Zyruel ha detto che
  lo lascia fermo. La stessa build contro sé stessa (2/12, 3 giri):
  differenze entro 1–2 ms, il rumore da cui partire. Dà anche "frame" e "frame 90%" (tempo trascorso di
  un frame, due decimali): così il frame si confronta senza schermo (prompt 032: 0,09 ms con la
  cartella utente). La build di prima deve avere la misura (dal prompt 032), altrimenti "-". Tutti e due
  gli exe si chiamano `z-f-dev*.exe`: una copia tenuta da parte è `z-f-dev-prima.exe`, non
  `z-f-prima.exe`, che lo script rifiuta.
- **Un programma di `prove\` prima e dopo un cambio:**
  `bash prove/confronto.sh <prove/programma.cpp> [ref, predefinito HEAD] [giri, predefinito 5]`.
  Compila il programma della cartella sul codice del ref (copia temporanea `build\confronto-prima`,
  tolta alla fine anche se fallisce) e sul codice della cartella, con le opzioni di cl scritte in
  cima al programma; esegue i due exe da `build\misura` a giri alternati e dà per ogni riga
  "… N ms" mediana, minimo, massimo e differenza, con `*` dove gli intervalli non si toccano; se
  il programma ha `verifica`, confronta numero e impronta riga per riga ("verifica: uguali", o le
  righe diverse e l'uscita 1). Nessuna finestra: non serve il PC fermo. `tabella-misura.cpp`
  contro `HEAD` (10/12/2026, 5 giri, 55 s): differenze entro ±3%, intervalli che si toccano,
  verifica uguale su 106 righe; con 1 giro gli intervalli sono punti e non dicono niente. Per un
  ref senza la guardia `ZF_NO_MAIN` (prima del prompt 069) prende `app\z-f\main.cpp` della
  cartella. Il programma si compila anche sul codice del ref: chiama solo nomi che ci sono in tutti
  e due. Una funzione che il cambio toglie da [z]f (perché ora la fa il motore) ma che la prova
  usa, la prova la definisce sulle funzioni nuove dietro `#if __has_include("../core/<file
  nuovo>")` (nella copia del ref il file non c'è); lasciarla in [z]f solo per la prova dà
  `-Wunused-function` con zig (prompt 079).
- **Memoria:** nella stessa finestra la privata scende col tempo (la memoria liberata resta al
  processo, e le misure di F12 una dopo l'altra non si confrontano): un confronto si fa su
  finestre nuove, una per caso, con il file selezionato all'avvio e `prove\memoria.ps1` (prompt
  006: lo stesso Markdown aperto da 87 a 80 MB nella stessa finestra).
- **Impaginazione e primo disegno:** la prima volta comprende la rasterizzazione dei glifi; per
  confrontare due build si legge la seconda, dopo un cambio di larghezza (prompt 006: 2,4–2,7 ms
  la prima, 1,06 la seconda).
- **Build di prima per un confronto:** `git worktree add --detach <scratchpad>/prima <commit>`,
  `build.bat z-f dev` lì (`build.bat dev` per un commit di prima del prompt 066, quando i sorgenti
  erano in `src\`), il permesso dello schermo per quell'exe (percorso completo), poi
  `git worktree remove`. L'exe di prima va copiato con un altro nome prima di ricompilare nella
  cartella del progetto: nel prompt 066 la build "prima" fatta lì è stata sovrascritta ed è
  servito il worktree. Subito dopo `cl` la copia può non togliersi ("Device or resource busy"):
  `vctip.exe`, la telemetria di MSVC, ci tiene la cartella corrente per qualche secondo; si
  riprova dopo un momento (prompt 085). Per un programma di `prove\` c'è `confronto.sh` (sopra).
- **Tokenizer di prima** (Markdown, JSON, XML): `formattata-tokenizer.py` legge `app\z-f\preview.cpp`
  dalla cartella sopra la sua, quindi si copia in `<scratchpad>/prima/prove/` con `git show <commit>:app/z-f/preview.cpp`
  in `<scratchpad>/prima/app/z-f/` (`src/preview.cpp` prima del prompt 066); il `.cpp` che scrive si porta in `build\` con un altro nome e si
  compila con `build.bat prova`. Le due build si alternano (6–8 giri: un processo dopo l'altro
  varia di 0,1 ms) e si confronta anche `--righe` (prompt 008, fatto a mano due volte).
- **F12 si aggiorna solo con un frame:** una misura che non cambia niente a schermo (il tema
  applicato di nuovo uguale, prompt 010) resta col valore di prima finché qualcosa non ridisegna:
  si muove il mouse sulla lista, poi si legge.
- **File «nuovi»:** se la misura legge file appena creati, li crea un processo a sé (Python), non l'exe di
  prova: l'antivirus controlla alla chiusura i file scritti da un exe non firmato, e la lettura dopo non lo
  vede (prompt 181: `prove\confronto-contenuto-coppie.py`).
- Un peggioramento si discute con Zyruel prima di tenerlo.

## 8. Cosa resta

Prima di `/zw:close` la sessione fa lei, con `finestra-prova.py` (sezione 4.1), le prove della
funzione che scriverebbe in `prove\da-verificare.md`: clic, tasti, menu, foto. Si scrivono lì solo
quelle che i messaggi non possono fare (4.2) e che Claude può fare con lo schermo, e in
`prove\solo-zyruel.md` quelle che servono Zyruel (un dialogo Apri/Salva, una rete o un disco che
non c'è, un giudizio a occhio, 175%), nella sezione della funzione, con cosa è già stato provato e
da chi; un difetto trovato va in `docs/z-f/da-sistemare.md`. Nella 1.0.0-beta.14 ogni prompt
lasciava 1–8 prove aperte: `da-verificare.md` da 174 a 255 voci, con una sola sessione di prove. Le misure vanno in `docs/z-f/ARCHITETTURA.md` ("Misurato: …").
