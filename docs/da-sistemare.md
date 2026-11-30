# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

- [ ] **Il menu della finestra aperto con Alt+Spazio finisce nel registro** (`input.cpp`,
  `wndProc`, visto il 30/11 in z-f-dev nelle prove del prompt 008). `DefWindowProc` apre il menu
  dentro `WM_SYSCHAR`, che non è tra i messaggi esclusi dalla misura: "messaggio lento 0x0106"
  lungo quanto il menu resta aperto (7,3 s nella prova), tempo dell'utente. C'era già prima del
  prompt 008. Proposta: un contatore in `WM_ENTERMENULOOP`, guardato come `g_shellCalls`.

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
revisione. Le righe sono quelle dopo le correzioni dei punti 1–9. Il 30/11 le voci rimaste sono
divise per gruppo nei prompt 008 (anteprima, Markdown, tastiera, con "Alt da solo": fatto il
30/11, le prove a schermo in `prove\da-verificare.md`), 009 (barra laterale e rete) e 010 (misure
e tema), in `prompt/`.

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

### Misure

- [ ] **Misure mancanti** (n. 29): il cambio di tema (anche `RegGetValueW` sul thread UI e
  `themeApply` prima della finestra), "Ricollega…" e Ctrl+C di un Markdown grande non hanno né una
  misura né la riga "Misurato" in ARCHITETTURA.
- [ ] **Tema scelto a mano dopo `ShowWindow`** (n. 30): arriva con `impostazioni.txt` dopo
  `ShowWindow`; con `tema=scuro` e Windows in chiaro, fondo GDI e cornice sono chiari fino al primo
  frame. Dubbio, da provare a schermo.

### Pulizia

- [ ] **Il "togli" di una voce si decide in tre posti** (n. 37): i due menu (`menuOpenSide`,
  `menuOpenSideOff` in `src/menu.cpp`) e il titolo del tooltip ("Elimina percorso di rete",
  "Disconnetti", "Togli dai preferiti").

### C'erano già prima del ramo

- [ ] **Il menu della barra laterale ritrova la voce per indice** (n. 39): con una rilettura della
  barra a menu aperto, "Elimina percorso di rete" o "Ricollega…" possono andare a un'altra voce.
  Dubbio.

### Domande di comportamento

- [ ] **Dopo "Ricollega…" riuscito si apre la voce nella scheda attiva** anche se intanto si è
  andati altrove (n. 41). DESIGN §7 dice due cose diverse: "riuscito, si apre la voce" e "l'esito
  di un lavoro non porta via da dove si è andati". **Deciso** (Zyruel, 30/11): si apre solo se la
  scheda è ancora nella cartella in cui era al clic; altrimenti il glifo sparisce e un avviso
  (`notice`) dice che la voce è ricollegata; DESIGN §7 si chiarisce insieme al codice. L'altra
  strada è in `idee.md`, "Rete".
- [ ] **"Percorso di rete nel Cestino" compare anche quando la shell lo ha eliminato per sempre**
  (Cestino disattivato, n. 42). Dubbio.
