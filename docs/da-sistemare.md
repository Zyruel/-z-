# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

- [ ] **Alt da solo entra nella modalità menu invisibile** (`input.cpp`, provato il 29/11 in
  z-f-dev). Come F10 prima della correzione (vedi `ARCHITETTURA.md`, "Menu e comandi della
  shell"), il rilascio di Alt arriva a `DefWindowProc`, che entra nella modalità menu
  (`SC_KEYMENU`) di una barra dei menu che non c'è: non si vede niente, Freccia giù apre il menu di
  sistema (Sposta, Ripristina, Riduci a icona…) e i tasti normali non arrivano a [z]f fino a Esc.
  Nel registro un "messaggio lento 0x0105" lungo quanto la modalità (8,4 s nella prova), che è
  tempo dell'utente, non nostro. È il comportamento di Windows per le finestre senza barra dei
  menu, e dà l'accesso da tastiera al menu di sistema (che resta anche con Alt+Spazio). Da
  decidere con Zyruel: lasciarlo com'è e togliere dal registro quel tempo, o non passare a
  `DefWindowProc` il rilascio di Alt da solo.

- [ ] **Atlante delle miniature con lista e anteprima in Icone a misure diverse** (`thumbs.cpp`).
  I posti sono grandi quanto il riquadro più grande in uso (calano solo quando quello scende alla
  metà o meno): a 175% l'anteprima in Icone grandi ha riquadri di 448 px, quindi nell'atlante
  stanno 81 miniature; con la lista in Icone piccole a tutto schermo se ne vedono di più, e quelle
  oltre restano vuote. Con una lista sola l'atlante segue lo zoom (provato: da 100 a 20% a tutto
  schermo, tutte le miniature). Da provare a 175% con le due liste; se serve, un atlante per misura
  o righe dell'atlante per misura. Dalla 1.0.0-beta.7 l'anteprima aperta in Icone conta anche
  mentre mostra un file (così le miniature della lista non lampeggiano scorrendo tra cartelle e
  file): il limite vale anche allora. Provato il 28/11 a 100% (riquadri di 256 px, 256 posti):
  lista in Icone a 20% con circa 220 miniature visibili e anteprima in Icone grandi, tutte piene
  anche scorrendo. A 175% resta da provare (`prove\da-verificare.md`): lì i posti sono 81, ma
  anche le miniature visibili sono circa un terzo.

## Dalla revisione prima della 1.0.0-beta.10 (29/11)

Trovati da `/code-review` e `/controllo cambiati` sul ramo `dev` (commit a1450b5), verificati sul
codice da chi li ha trovati, non a schermo se non è scritto; "n." è il numero nel resoconto della
revisione. Le righe sono quelle dopo le correzioni dei punti 1–9.

### Anteprima e Markdown

- [ ] **Margine di un blocco sopra la vista non disegnato** (`src/preview.cpp:3632`, `drawPvMd`,
  n. 10). Il disegno comincia dal blocco della prima riga visibile: il margine in fondo a un blocco
  di codice, o lo spazio della barra di una tabella, che sta sopra la vista non si disegna.
- [ ] **U+FEFF in mezzo al testo** (`src/preview.cpp:507`, `pvLines`, n. 11). Non è più saltato:
  due file con BOM uniti mostrano un glifo in più. Da verificare.
- [ ] **Definizioni dei riferimenti dentro il codice** (`src/preview.cpp:1150`, n. 12). Si
  raccolgono anche nei blocchi di codice e nell'intestazione YAML: `[key]: value` in un blocco di
  codice fa di `[key]` un link nel resto del file.
- [ ] **Stili in linea quadratici con file costruiti apposta** (`src/preview.cpp:1496`, `:1515`,
  `dest`, n. 13): secondi sul thread dell'anteprima.
- [ ] **Il tokenizer parte con la richiesta già superata** (`src/preview.cpp:1720`, n. 14):
  aggiungere `!pvCancelled(r)` prima di `pvJson`, `pvXml` e `pvMd`.
- [ ] **Anteprima formattata spenta e riaccesa: un `.md` non tiene la posizione**
  (`src/preview.cpp:2236`, `previewFormatChanged`, n. 15). `PV.top` (testo semplice) e `PV.mdY`
  (Markdown letto) sono separati; il commento dice "resta dov'era".
- [ ] **L'hover non segue la rotellina col mouse fermo** (`src/preview.cpp:2566` `previewWheel`,
  `src/input.cpp:103` `hoverFollowList`, n. 16), né per un nodo né per il glifo nella barra
  laterale. L'hover dei nodi non ha la dissolvenza (DESIGN §6).
- [ ] **La barra della tabella non compare trascinando oltre i bordi** (`src/preview.cpp:2794`,
  `pvSelTick`, n. 17): con la selezione che scorre e il mouse fermo, la tabella che arriva sotto il
  mouse non aggiorna `PV.mdHot`.
- [ ] **I vettori `static` di `mdTableLayout`** (`src/preview.cpp:3157`, n. 18) tengono per sempre
  la capacità della tabella più grande vista.

### Barra laterale e voci di rete

- [ ] **`sideNetResult` e la voce fuori vista** (`src/sidebar.cpp:691`, n. 19). Conta come visibile
  una voce fuori dalla parte scorsa della barra, e guarda lo stato già noto della voce, non
  l'errore di questa lettura: con G: ancora col glifo, un "percorso non trovato" su G: non dà
  nessun avviso.
- [ ] **Una lettura riuscita non rimette a posto i preferiti lì dentro** (`src/sidebar.cpp:686`,
  n. 20): G:\foto resta col glifo dopo aver aperto G:.
- [ ] **Un giro lento partito prima può rimettere il glifo** dopo una navigazione riuscita
  (`src/sidebar.cpp:324`, `:341`, n. 21). Probabile.
- [ ] **Dopo "Ricollega…" riuscito il glifo torna per un momento**, finché la cartella non è letta
  (`src/sidebar.cpp:1004`, n. 22): chiamare `sideNetResult(open, 0)` prima di `navigate`.
- [ ] **Ctrl+Z di "Elimina percorso di rete" non rilegge la barra laterale**
  (`src/fileops.cpp:916`, n. 23): lo fa solo per `J_RECYCLE`.
- [ ] **"Disconnetti" resta attiva con un'altra operazione di rete in corso** (`src/menu.cpp:83`,
  `:101`, n. 24) e non fa niente, senza avviso; "Ricollega…" invece è spenta con `g_netBusy`.
- [ ] **L'anello di "Ricollega…" con `animazioni=0`** resta fermo fino al prossimo ridisegno
  (`src/sidebar.cpp:1004`, n. 25); `src/update.cpp:606` lo evita con `A.animations &&`.
- [ ] **`GetFileAttributesW` sui preferiti senza `SEM_FAILCRITICALERRORS`**
  (`src/sidebar.cpp:269`, n. 26): su un'unità ottica vuota potrebbe comparire la finestra di
  sistema "Nessun disco". Dubbio.
- [ ] **Clic sul glifo durante la dissolvenza del cestino** (`src/sidebar.cpp:713`, `sideOffAt`,
  n. 27): nei circa 100 ms in cui il cestino entra, `sideOffAt` usa la posizione a cestino già
  entrato e il clic arma il cestino. Visto a schermo il 29/11 in z-f-dev: un clic sul glifo col
  mouse che arrivava da fuori ha chiesto "Togli?".

### Tastiera e mouse

- [ ] **Tasto destro sul testo dell'anteprima durante una rinomina** (`src/input.cpp:854`, n. 28):
  la tastiera va al testo senza confermare la rinomina, e Ctrl+A ed Esc vanno al testo
  (`previewTextKey` viene prima di `A.renaming`).

### Misure

- [ ] **Misure mancanti** (n. 29): il cambio di tema (anche `RegGetValueW` sul thread UI e
  `themeApply` prima della finestra), "Ricollega…" e Ctrl+C di un Markdown grande non hanno né una
  misura né la riga "Misurato" in ARCHITETTURA.
- [ ] **Tema scelto a mano dopo `ShowWindow`** (n. 30): arriva con `impostazioni.txt` dopo
  `ShowWindow`; con `tema=scuro` e Windows in chiaro, fondo GDI e cornice sono chiari fino al primo
  frame. Dubbio, da provare a schermo.

### Testi, scorciatoie e documenti

- [ ] **`kShortcuts` e README** (`src/options.cpp:84–87`, n. 31): mancano la rotellina orizzontale
  e Maiusc+rotellina sulle tabelle; "triplo clic → la riga" non dice "nel Markdown il paragrafo";
  due descrizioni cominciano col luogo invece che col verbo (DESIGN §9).
- [ ] **ARCHITETTURA, l'elenco delle opzioni** (n. 32): manca `anteprima_formattata`.
- [ ] **DESIGN** (n. 33): nella tabella §2 manca `C_CODE`, e la riga `C_SYN_*` dice "(JSON)" ma vale
  anche per l'XML; l'elenco della sezione Finestra delle opzioni non ha "Anteprima formattata"
  (neanche in ARCHITETTURA); l'interruttore acceso ha "il pallino scuro", che nel tema chiaro è
  bianco; l'icona usa "gli stessi due colori dell'interfaccia", ora quelli del tema scuro (dubbio).
- [ ] **`docs/decisioni.md`: D-002 e D-003 hanno i nomi vecchi delle skill** (n. 34):
  `/zw:bilancio`, `.claude/bilancio.json`, `/zw:prossimo`, `/zw:chiudi-sessione`; CLAUDE.md e gli
  indici usano `/zw:review`, `.claude/review.json`, `/zw:next`, `/zw:close`. Serve una decisione
  nuova che lo registri (di Zyruel).
- [ ] **Commenti rimasti indietro** (n. 35): `src/theme.h:11` nomina `themeSet`, che non esiste;
  `C_SEL_TEXT` non dice che vale anche per il testo dell'anteprima; `anteprima_formattata` e
  `prevFormat` dicono "JSON e XML" senza il Markdown (`src/settings.cpp:24`, `src/app.h:354`); il
  commento di `previewTextDown` dice "la riga" (nel Markdown è il paragrafo).
- [ ] **NOVITA: due voci "Pannello F12:"** nella sezione della 1.0.0-beta.10, che è la nota della
  Release (n. 36).

### Pulizia

- [ ] **Il "togli" di una voce si decide in tre posti** (n. 37): i due menu (`menuOpenSide`,
  `menuOpenSideOff` in `src/menu.cpp`) e il titolo del tooltip ("Elimina percorso di rete",
  "Disconnetti", "Togli dai preferiti").
- [ ] **Il 4 della tabulazione di CommonMark è scritto in sei punti** (n. 38), accanto a
  `ui::PREVIEW_TAB`, che vuol dire un'altra cosa; `mdIndent` e `mdSkipCols` sono quasi uguali.

### C'erano già prima del ramo

- [ ] **Il menu della barra laterale ritrova la voce per indice** (n. 39): con una rilettura della
  barra a menu aperto, "Elimina percorso di rete" o "Ricollega…" possono andare a un'altra voce.
  Dubbio.
- [ ] **`kPvDirMs` (300 ms) è una costante locale** (`src/preview.cpp:26`, n. 40) e non sta in
  `theme.h`.

### Domande di comportamento, per Zyruel

- [ ] **Dopo "Ricollega…" riuscito si apre la voce nella scheda attiva** anche se intanto si è
  andati altrove (n. 41). DESIGN §7 dice due cose diverse: "riuscito, si apre la voce" e "l'esito
  di un lavoro non porta via da dove si è andati".
- [ ] **"Percorso di rete nel Cestino" compare anche quando la shell lo ha eliminato per sempre**
  (Cestino disattivato, n. 42). Dubbio.

### Processo

- [ ] **`/rilascio`, passo 2, con la cartella su un ramo già unito** (`.claude/skills/rilascio`,
  n. 43). La skill presume la cartella su `dev` e vieta i cambi di ramo. Il 29/11 era sul ramo
  della sessione `claude/project-thread-bm5lwf`, già unito in `origin/dev` con la pull request 10;
  Zyruel ha scelto di passarla su `dev` (`git fetch origin dev:dev`, poi `git switch dev`: albero
  identico, nessun file cambiato). La skill va aggiornata per questo caso.
