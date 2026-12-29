# Prove che solo Zyruel può fare

Le prove aperte che Claude non può fare, tolte da `da-verificare.md` il 9/12/2026. Ogni voce
comincia con la sua marca:

- `(Zyruel)`: serve il tuo PC o la tua mano: il monitor a 175%, un'altra app (il desktop, il
  browser), un'unità o un telefono veri, il registro di Windows, un giudizio a occhio o una scelta.
  Un tasto tenuto mentre il mouse è premuto e un trascinamento da o verso una finestra di Explorer
  aperta dalla prova li fa Claude con `Prova.trascina` e `Prova.explorer` (`finestre-prova.py`,
  prompt 137), a PC libero.
- `(lavoro)`: serve una rete o un server veri (una condivisione, un NAS, un'unità di rete).
  Un'unità di rete `Z:` vera sul PC stesso la dà `prove\rete.ps1` (prompt 138, 18/12: condivisione
  SMB sul loopback, `su|cade|torna|giu`, un UAC per creare o togliere la condivisione, che accetta
  Zyruel): le voci che chiedono solo un'unità di rete le prova Claude. Restano `(lavoro)` quelle che
  vogliono un server che non risponde (attese di secondi: sul loopback la condivisione tolta dà
  errore subito, e un'unità non si collega a un indirizzo che non risponde), il mouse vero sopra un
  elemento (l'hover non resta con i messaggi), i dialoghi di Windows (Connetti, Ricollega…), una
  condivisione lenta o una cartella del telefono.

Le voci già marcate `(Zyruel)` o `(lavoro)` sono le originali; quelle a cui la marca è stata
aggiunta il 9/12 sono dedotte da Claude dal testo (`(lavoro)` se nomina un server, un NAS o una
rete, `(Zyruel)` per il resto): se una marca è sbagliata, o una voce la sa fare Claude, rimettila in
`da-verificare.md`. La «Passata a 175%», quando c'è, sta in cima e raccoglie le prove da fare sul
monitor di Zyruel, con la sezione di origine tra parentesi quadre; le altre sezioni vanno dalla più
nuova alla più vecchia, con lo stesso titolo di `da-verificare.md`, e valgono le stesse regole: la prova fatta si toglie (cosa è stato provato, da
chi e come resta nella storia di git), una prova fatta solo in parte resta con tra parentesi la
parte già provata. Le prove da fare con lo schermo, a PC libero, sono in `da-verificare.md`
(`/prove-schermo`). **Le voci scadono:** a ogni rilascio quelle delle sezioni di due versioni
prima si tolgono, dopo il sì di Zyruel (`/rilascio` §2); resta solo chi porta `(Zyruel,
importante)` o `(lavoro, importante)`.

## A che punto è il confronto (prompt 182, z-f-dev, dicembre 2026)

- (Zyruel) il giudizio sui testi: «In lettura» / «Si sta leggendo il contenuto» (o «Si sta guardando dentro la
  cartella»), «In coda» / «Si legge dopo le altre»; e sulle foto `build\avz-avz-foto-*.png` (anello, avanzamento nella
  barra, filtro stretto, riquadro destro stretto);
- (lavoro) in rete al lavoro: il confronto di due cartelle grandi dice a che punto è.

## Questo PC riletto sotto un gesto (prompt 199, z-f-dev, dicembre 2026)

- (Zyruel) con una chiavetta e almeno un'unità di rete collegata: Questo PC ordinato per Destinazione in una finestra
  così bassa da non mostrare tutte le unità, un clic su un'unità in vista e la barra di scorrimento tenuta col mouse (o
  un file trascinato sopra la lista) mentre si inserisce la chiavetta: la lista non scorre, anche se la riga del
  cursore si sposta fuori vista.

## Appunti in ritardo sotto un menu (z-f-dev, dicembre 2026)

- (Zyruel) con gli appunti tenuti aperti da un altro programma: clic nel campo del filtro con del testo, Ctrl+A,
  Ctrl+X, Giù su un file che il testo nasconderebbe, subito il tasto Menu tenuto giù. Dopo un secondo il testo
  torna e il menu si chiude; lasciando il tasto non si riapre.

## Zip in «Vai a» e ordine per Destinazione (prompt 180, z-f-dev, dicembre 2026)

- (Zyruel) lista ordinata per Destinazione con dei collegamenti ancora da leggere, un file trascinato
  sopra la finestra da un'altra app: le righe non si muovono finché non lo si porta via o lo si rilascia.
- (lavoro) Questo PC ordinato per Destinazione con un'unità di rete mappata: entrandoci con un clic le
  unità compaiono già in ordine, senza saltare mezzo secondo dopo.

## Il motore: il cursore del filtro con un'altra applicazione davanti (prompt 189, motore-minimo, dicembre 2026)

Provato con i messaggi di fuoco alla finestra (`motore-minimo.exe --prova-filtro`).

- (Zyruel) In `build\motore-minimo.exe`, con un filtro scritto (cursore nella casella, poi solo nella lista): con Alt+Tab e con un clic su un'altra applicazione il cursore sparisce, tornando ricompare; ridotta a icona e ripresa dalla barra delle applicazioni, il cursore c'è.

## La rinomina rimasta aperta con un'altra applicazione davanti (prompt 195, z-f-dev, dicembre 2026)

- [ ] (Zyruel) F2 su un file, un nome con `<` e Invio (la casella resta aperta), poi Alt+Tab vero verso un'altra
  applicazione: la casella del nome non ha il cursore; tornando nella finestra ricompare e si scrive lì. (Claude: a
  messaggi, `WM_KILLFOCUS` e `WM_SETFOCUS` mandati a una finestra disabilitata: passa.)

## Da guardare dopo il push e al prossimo rilascio (dicembre 2026)

- [ ] (Zyruel, importante) [da «L'aggiornamento da una cartella (prompt 124)»] Al prossimo rilascio, il percorso reale da GitHub di [z]f e [z]t con il codice del 124 (non lanciare un rilascio solo per questo).

## Percorso di rete scritto in «Vai a»: si apre una cartella vuota (z-f, visto al lavoro il 30/11/2026)

- (lavoro) Visto da Zyruel su un Windows Server, non riprodotto. Scrivendo `\\server\condivisione\sub` e Invio si apriva
  «sub» vuota; con `\\server\condivisione\` e Invio la condivisione si apriva e mostrava SUB. Da guardare, se ricapita: se
  aprendo SUB dalla condivisione si vedono i suoi file; che cosa dicono titolo, barra di stato e avviso della cartella
  vuota; le righe di `z-f-log.txt` di quel momento (in particolare «elenco: cartella vuota senza «.»», con il codice 2, di
  `enumFindFirst`: è proprio questo caso, ma la scrive anche un volume montato in una cartella, vuoto); se si ripete
  riscrivendo il percorso intero (forse un collegamento DFS o l'enumerazione basata sull'accesso, non verificato).
  Ciò che si sa: se le sottocartelle della condivisione non sono ancora arrivate, `gotoSearchPath` (`goto.cpp`) ha solo
  la voce col testo scritto e Invio apre il percorso così com'è scritto; `FindFirstFileExW` su `\\localhost\c$` non fa
  differenza di maiuscole, e una sottocartella che non c'è dà 3 (`ERROR_PATH_NOT_FOUND`, «Percorso non trovato»), non il
  2 che `enumFindFirst` scambia per «radice vuota». `ERROR_FILE_NOT_FOUND` vale «vuota» per ogni cartella, non solo per
  una radice. `prove\rete.ps1` chiede il consenso di Windows e non è stata lanciata.
