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
