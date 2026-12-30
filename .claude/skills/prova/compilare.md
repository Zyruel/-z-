# Compilare: il resto

Dettaglio della sezione 1. «Sezione N» o «§N» senza altro è una sezione di [SKILL.md](SKILL.md).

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
  `dev-core` finché non si unisce).
- **Tutte le prove del programma minimo** (`--prova-…`): `python -I -X utf8 prove/motore-prove.py`
  (dal 210, su `dev-core` finché non si unisce) compila, le lancia, legge le righe nuove del
  registro ed esce con 1 se una non va; i numeri attesi stanno nello script (`motore-minimo` esce
  con 0 anche con numeri sbagliati). `--caso <testo>` ne lancia una, `--righe` mostra le righe. Con
  Zyruel al PC a schermo intero `--senza-primo-piano`, che salta popup, avviso, avvio, immagine,
  icona e solo-icona. `popup`, `icona` e `solo-icona` vogliono il primo piano: con un altro
  programma davanti risultano «non provata» e lo script esce con 1. Lanciandone una a mano serve
  `finestra-prova.py <pid> dietro` (testi, tooltip, filtro, colonne, animazione e icone-menu aspettano
  una finestra non ridotta a icona); `--colonne-nascoste` accende `TableCols::hideUnfit` per le prove a
  schermo.
- **Le protezioni di `build.bat`:** dopo un cambio di `build.bat` o un aggiornamento di Visual
  Studio, `python -I -X utf8 prove/build-ambiente.py` (dal 210; ambiente e strumenti finti in una
  cartella temporanea; esce con 1 se una protezione manca). Due release della stessa app lanciate
  insieme possono restare senza exe anche se una dice «Fatto»: si rilancia da sola.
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
