# Misurare

Dettaglio della sezione 7. «Sezione N» o «§N» senza altro è una sezione di [SKILL.md](SKILL.md).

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
