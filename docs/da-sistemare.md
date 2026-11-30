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

- [ ] **Percorsi di rete verso una sottocartella o un percorso con lettera** (`sidebar.cpp`,
  `sideSlowThread`; `crumbs.cpp`, `crumbsBuild`; visti il 30/11 nelle prove del prompt 009 con un
  percorso di rete di prova verso una cartella su C:, c'erano già). `volumeRead` chiede
  `GetVolumeInformationW` sul percorso intero, che vuole la radice del volume: su `C:\…\cartella`
  dà 144 (`ERROR_DIR_NOT_ROOT`, provato) e la voce ha il glifo "non raggiungibile (codice 144)"
  anche se si apre; su `\\server\condivisione\cartella` è da verificare (la documentazione
  Microsoft chiede la radice, non provato su una condivisione vera). E il primo segmento del
  percorso di ogni cartella su C: prende il nome di quel percorso di rete ("Questo PC › zz-prova ›
  Users"): `crumbsBuild` prende l'ultima voce di `A.drives` con la stessa lettera, senza guardare
  se è un'unità. Proposta: lo spazio dalla radice (`volumeOf(path)` più la barra) e in
  `crumbsBuild` solo le voci `drive`.

- [ ] **Il glifo di un preferito scivola via da sotto il mouse** (DESIGN §7, scelta di Zyruel: il
  cestino entra e spinge il glifo a sinistra). Arrivando sul glifo dalla lista, in circa 100 ms il
  glifo si sposta di una colonna e sotto il puntatore entra il cestino: un clic poco dopo arma il
  cestino ("Togli?") invece di aprire il menu del glifo. È ciò che si era visto il 29/11 (n. 27
  della revisione, che correggeva solo il clic durante la dissolvenza: fatta nel prompt 009).
  Domanda per Zyruel: va bene così (la conferma sul posto non toglie niente da sola) o il glifo
  resta fermo nella colonna e il cestino entra alla sua sinistra?

- [ ] **Due strumenti di prova fatti a mano nel prompt 009** (`prove\`): uno script che manda
  movimento e clic insieme alla finestra di un PID in un punto dello screenshot (come
  `rotella.py`), per i clic durante una dissolvenza; e uno che crea e toglie i dati di prova della
  rete (percorsi di rete di prova verso cartelle locali in Network Shortcuts, preferiti finti in
  `%APPDATA%\z-f-dev`), fatti a mano due volte. Proposta: `prove\clic.py` e `prove\rete-prova.ps1`.

- [ ] **Un "messaggio lento 0x0020" (WM_SETCURSOR) di 27,8 ms all'avvio** (z-f-dev, 30/11, prove
  del prompt 009): il mouse era sopra la finestra mentre compariva. Il gestore fa solo test di
  posizione in memoria; al riavvio nello stesso punto non si è ripetuto. Forse il primo
  caricamento del cursore di Windows: da guardare se torna.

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
30/11, le prove a schermo in `prove\da-verificare.md`), 009 (barra laterale e rete: fatto il
30/11, compresa la n. 42 decisa da Zyruel) e 010 (misure e tema), in `prompt/`.

### Misure

- [ ] **Misure mancanti** (n. 29): il cambio di tema (anche `RegGetValueW` sul thread UI e
  `themeApply` prima della finestra), "Ricollega…" e Ctrl+C di un Markdown grande non hanno né una
  misura né la riga "Misurato" in ARCHITETTURA.
- [ ] **Tema scelto a mano dopo `ShowWindow`** (n. 30): arriva con `impostazioni.txt` dopo
  `ShowWindow`; con `tema=scuro` e Windows in chiaro, fondo GDI e cornice sono chiari fino al primo
  frame. Dubbio, da provare a schermo.
