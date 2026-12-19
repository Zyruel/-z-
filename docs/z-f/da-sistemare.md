# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

Due parti: **Da decidere** (la voce aspetta una scelta di Zyruel: "è voluto?", quale delle due
strade) e **Da correggere** (la strada è chiara, o l'ha già scelta Zyruel). La sessione che
aggiunge una voce da decidere la chiede a fine sessione con `/zw:decide`, se Zyruel c'è; decisa,
la voce passa in "Da correggere" con "deciso da Zyruel il …, motivo: …". Una voce si corregge
con `/zw:fix` (CLAUDE.md, "Il lavoro"). Il 2/12/2026 10 voci su
15 aspettavano una decisione e il file sembrava "sempre pieno".

## Da decidere

- [ ] **«Confronta per contenuto» non ha una scorciatoia** (controllo del prompt 148, dubbio; `menu.cpp`, `M_CMP_CONTENT`).
  DESIGN comune §8 dice che ogni comando ha una scorciatoia; il menu delle schede ha già voci senza (`M_TAB_OTHERS`) e
  questa è un'opzione a spunta, non un comando. Due strade: lasciare così (proposta di Claude, non confermata) o
  darle un tasto in `kShortcuts` (`options.cpp`).
- [ ] **Confronto per contenuto e cartelle con differenze: sette scelte prese al posto di Zyruel** (prompt 148, 19/12;
  tutte *Proposta*, scritte in `docs/z-f/DESIGN.md` §10; ognuna si cambia in un punto, in `theme.h` dove è un
  numero). Il motivo è di Claude, non confermato; i numeri sono misurati (`ARCHITETTURA.md`, «Misurato, il
  contenuto»).
  1. *Il contenuto si confronta a blocchi, non con un hash* (il prompt diceva «hash»). Motivo: nessuna collisione,
     si ferma al primo blocco diverso (6–10 ms contro 168 ms su due file da 512 MB) e anche a file uguali va
     più in fretta (116 ms contro 168 ms). Non scelte: (a) un hash a 64 bit per file (14,5 GB/s in memoria
     contro 24,6 di `memcmp`; ricordare l'hash di un file per più confronti, utile solo se lo stesso file si
     confronta con più copie); (b) un hash forte (SHA-256 di `bcrypt`, più lento, una DLL in più all'uso).
  2. *Il file grande si legge per intero*, nessun campione. Non scelta: leggere solo inizio, fine e qualche blocco
     in mezzo sopra una soglia, con un avviso «controllo parziale» (più rapido, ma può dire «uguale» di due
     file diversi).
  3. *Il tetto della visita di una cartella*: `CMP_DIR_MAX_ENTRIES` 200.000 voci (le due parti insieme) e
     `CMP_DIR_MAX_READ` 8 GiB per lato; oltre, «non verificata». Non scelte: un tetto di tempo (non ripetibile: lo
     stesso confronto direbbe cose diverse su un disco lento), un tetto più alto (memoria: circa 100 byte a
     voce sulla lista dei file da leggere), nessun tetto (una cartella di un milione di file blocca il lavoro).
  4. *Più file si leggono insieme*: `CMP_READ_THREADS` 8, con thread nostri (`cmpParallel`) di sfondo. Non scelte:
     4 (in locale è più rapido: 126–132 ms contro 223–228 ms per 10.000 file; su rete 13,7 s invece di 8,1 s), 16 (5,1 s su rete, ma 16 file aperti per volta), o un
     numero che dipende dal tipo di unità. Non è misurato su un disco rotativo.
  5. *Rete e unità ottiche: guardia prudente, come `dirsize.cpp`* (revisione del 148, sostituisce la scelta
     «nessuna guardia» del 148, che visitava dentro le cartelle comuni anche col criterio «dimensione o data»,
     dove prima restavano «uguale» per nome senza toccare il disco). Ora, se uno dei due lati è su rete o ottica
     (`slowPath`) e «Confronta per contenuto» è spento, le cartelle comuni dicono «non verificata» subito, senza
     visita; con «per contenuto» acceso la visita parte coi tetti (l'utente ha chiesto di leggere). Provato su
     `\\localhost\C$` (prove `rete-differenze` e `rete-contenuto`). Motivo (di Claude, non confermato): i
     totali delle cartelle già non leggono in background su quei percorsi; un confronto per dimensione e data
     che visita una condivisione lenta a ogni rilettura sarebbe una lettura che nessuno ha chiesto. Costo: su una
     condivisione le cartelle comuni non dicono più «uguale» senza «per contenuto» (era una falsa certezza
     per nome). Non scelte: (a) visita sempre, come prima della revisione (le cartelle di rete dicono subito
     «con differenze» o «uguale», ma ogni rilettura percorre la condivisione: 33–37 ms per 20.000 voci per lato
     su rete, molto di più su una vera); (b) visita su rete con un tetto basso (poche migliaia di voci) e «non
     verificata» oltre; (c) sulle unità lente tenere «uguale» per nome, come prima del 148 (nessuna lettura, ma
     «uguale» può essere falso). Si cambia in `cmpDeepStart` (`slowNoContent`, `compare.cpp`).
  6. *Una cartella «con differenze», «in calcolo» o «non verificata» non parte con Copia → e ←* (e la sua
     riga «uguale» si salta come prima). Non scelta: unirla come fa la copia di oggi.
  7. *Un file con la sua stessa dimensione e data riscritto resta nell'esito ricordato* fino a una copia o al
     riavvio (la chiave non ha l'ID del file). Non scelta: aggiungere data di creazione o ID alla chiave (una
     chiamata in più per file).
- [ ] **Copia → e Copia ←: sei scelte prese al posto di Zyruel** (prompt 147, 19/12; tutte *Proposta*, scritte
  in `docs/z-f/DESIGN.md` §10; ognuna si cambia in un punto). Il motivo è di Claude, non confermato.
  1. *Una «diversa» sostituisce senza chiedere, con la vecchia nel Cestino a copia riuscita* (`CMP_COPY_RECYCLES_OLD`,
     `app.h`). Motivo: il comando è esplicito, niente finestre (principio 6), Ctrl+Z rimette la vecchia.
     Non scelte: (a) lasciar fare alla shell con la sua finestra «Sostituisci o salta» come la copia di oggi (la
     sostituzione non si annulla: `IF_REPLACED`); (b) una conferma sul posto nostra (`confirmSet`, ma per N file
     è una domanda sola prima di partire, e con le «solo qui» insieme diventa un doppio gesto).
  2. *La data di modifica si conserva* (la copia della shell lo fa da sé). Motivo: la riga torna «uguale».
     Non scelta: data di adesso (la riga resterebbe «diversa» per la data).
  3. *Il doppio clic su un file diverso apre il file del lato cliccato* (come oggi). Non scelta: aprire i due
     file in un programma di confronto esterno (già in `idee.md`).
  4. *Una cartella che c'è da tutte e due le parti si salta* (`CMP_COPY_MERGES_DIRS`). Motivo: è «uguale» per nome e
     l'unione farebbe chiedere alla shell i conflitti file per file; il contenuto è del confronto delle cartelle.
     Non scelta: unire come fa la copia di oggi (e l'annullamento rifiuta le unioni: `IF_REPLACED`).
  5. *Il verso delle frecce è la posizione dei riquadri* (sinistra → destra, sopra → sotto), la selezione è quella del
     riquadro di partenza, qualunque sia attivo. Non scelta: «→ = dal riquadro attivo all'altro, ← = dall'altro
     all'attivo», che cambia verso a ogni cambio di riquadro attivo.
  6. *La vecchia non si tocca finché la nuova non è copiata; dove il Cestino non c'è (rete, o un file troppo
     grande per lui) la vecchia, a copia riuscita, si elimina per sempre senza la conferma della shell*
     (`runSync`: la nuova si copia accanto con un nome temporaneo `….z-nuovo`, poi la vecchia nel Cestino con
     `foRun` e `quiet`, `FOF_NOCONFIRMATION`, poi il nome temporaneo diventa quello vero; l'avviso dice «senza
     Cestino: non si annulla» e Ctrl+Z rifiuta la sostituzione). Motivo (di Claude): la prima versione eliminava
     la vecchia prima di copiare, e in rete una copia fallita subito dopo (origine in uso, disco pieno, Annulla
     nella finestra della shell) lasciava la cartella senza né la vecchia né la nuova: provato il 19/12 su
     `\\localhost\c$` con un'origine aperta senza condivisione (la vecchia sparita, e un Annulla a metà dava lo
     stesso). Ora una copia che fallisce o si annulla non toglie niente. Resta: senza Cestino la vecchia, dopo una
     copia riuscita, è persa (come ogni sostituzione di Esplora file, ma qui senza la sua conferma); per
     qualche istante il riquadro di fronte può mostrare il nome temporaneo, e se il processo muore tra la copia
     accanto e il cambio di nome (kill, spegnimento) il file `nome.z-nuovo` resta, e il confronto lo mostra
     come «solo qui» (nessuno lo ripulisce: toglierli all'apertura della cartella è un'altra strada). Non scelte: (a) rifiutare la
     sostituzione dove il Cestino non c'è, con un avviso (serve saperlo prima di toccare, e non c'è una domanda
     sicura: un file troppo grande per il Cestino lo scopre solo la shell, a eliminazione fatta); (b) tenere la
     vecchia come `nome.z-vecchio` accanto alla nuova dove il Cestino non c'è (nessuna perdita, ma un file in
     più da togliere a mano); (c) la conferma della shell «Sei sicuro di eliminare definitivamente?» solo per le
     sostituzioni senza Cestino (una finestra: principio 6).
  Resta fuori e va in `idee.md` solo se Zyruel lo vuole: eliminare dal lato «solo qui».
- [ ] **`sidebarLayout` rifà l'hover di ⚙ da un punto che può essere vecchio, con un menu aperto** (`/code-review`
  del prompt 150, nit; il limite è scritto nel commento di `sidebarLayout`; guardato nel 152). `Sidebar::optsX`/
  `optsY` si aggiornano solo quando l'app chiama `sidebarOptionsHover`; con un menu, le opzioni o «Vai a»
  aperti non la chiama né `WM_MOUSEMOVE` né `hoverFollowList` (esce prima). Scenario: il mouse sta su ⚙, si
  apre un menu, il mouse si sposta, la finestra cambia altezza: ⚙ si accende dove cade il vecchio punto,
  fino alla chiusura del menu (poi `hoverFollowList` rimette il punto vero). La riga di `hoverFollowList`
  (`input.cpp`) **resta**: non fa lo stesso lavoro di `sidebarLayout` ma gli dà il punto giusto dopo un gesto
  o un menu (Deduzione dal codice, non provata: l'hover non si prova con i messaggi, /prova 4.2). Proposta
  di Claude, non confermata: lasciare così (il limite resta solo con un menu aperto, dove ⚙ non si vede
  cambiare sotto un mouse che non è lì); la strada contraria è che l'app dia `sidebarOptionsHover(-1, 0)`
  quando un menu si apre.
- [ ] **Esc su un file premuto, dopo una ricarica della cartella: il cursore resta sulla voce premuta** (controllo
  del prompt 152, 19/12, sicuro sul fatto). Il cursore di prima si ricorda per voce e per `Listing::id`
  (`dragCursorTo`, `drag.cpp`): una ricarica della stessa cartella col tasto premuto (un download in corso, il
  watch) crea un `Listing` nuovo e Esc non rimette niente; il rettangolo (`mqReload`) invece continua e rimette
  per nome la selezione e l'ancora, mentre il suo cursore resta alla stessa posizione della vista (`MQ.sel`).
  Il DESIGN §7 lo dice («se la cartella non è stata ricaricata»). Due strade: lasciare così (la ricarica col
  tasto premuto è rara) oppure ricordare il nome della voce e ritrovarlo nella vista, come `listReload` col
  cursore (`curEntry`); la voce «`DD.deferRow` dopo una ricarica» in «Da correggere» è lo stesso lavoro.
- [ ] **Il tasto Windows da solo annulla la conferma sul posto della tendina dei profili** (controllo del prompt 152,
  19/12, dubbio; `confirmKey`, `core/draw.cpp`, è del motore: `dev-core`). Con `keyIsModifier` del motore in
  `onKey` (152, punto 2) `profKeys` è falso per Win come per Maiusc, Ctrl e Alt, e `confirmKey` annulla «Elimina?» per
  ogni tasto non ripetuto, modificatori da soli compresi: Win+Maiusc+S la fa sparire e lascia aperto il menu.
  Maiusc, Ctrl e Alt facevano già così. Strada: `confirmKey` ignora `keyIsModifier(vk)` (motore, con il DESIGN
  comune §7, «Conferma sul posto»).

- [ ] **Il confronto: il clic su un riquadro non attivo cade su un'altra voce se l'ordine cambia** (prompt 146b, 19/12,
  dubbio). Attivare l'altro riquadro rifà le righe nel suo ordine (`cmpLeadChanged`, prima che il clic sia letto): con
  ordini diversi la riga cliccata è un'altra voce. Due strade: il primo clic su un riquadro non attivo fa solo da
  attivazione, oppure la voce si calcola prima del riordino e si seleziona quella. Il cursore dell'altro riquadro
  (prompt 146c) è fatto (`cmpCursorFollow`, in `paneActivate`); come si comporta il clic, con quel cursore, non è
  stato provato: da vedere prima di decidere. Visto il 19/12 (prompt 153, foto `seguente-4-clic-gruppo`): anche
  il clic sul titolo di un gruppo del riquadro che segue si comporta così, cioè attiva il riquadro e basta (le
  righe diventano le sue, e lì quel gruppo non c'è se non raggruppa per Stato). Per questo il clic non può cambiare
  il `groupClosed` di un riquadro che segue: la voce «un clic su un titolo di gruppo del riquadro che segue» non
  si riproduce, e dipende da questa scelta. Verificato nel codice nella revisione del 153: `groupClosed` cambia solo
  in `groupToggle` (`app.cpp`), chiamata solo dal rilascio del tasto sinistro (`WM_LBUTTONUP`, `input.cpp`), e la
  pressione ha già attivato il riquadro (`paneClickActivate`) prima di cercare l'intestazione, con l'`A` nuovo;
  nessun tasto, doppio clic (il secondo non toglie né rimette) o voce di menu lo cambia. Il clic lascia un
  titolo di gruppo di chi comanda, mai di chi segue.
- [ ] **Il confronto: il menu del filtro delle altre colonne (Tipo, Data…) con le righe «manca»** (prompt 153,
  19/12, dubbio; `cmpMenuFilter` in `compare.cpp`, `tableMenuFilter`/`tableValues` nel motore). Lo Stato è
  corretto (conta le righe: «Tutti 8 · Solo qui 3»). Le altre colonne sono della voce, e una riga vuota non ha un
  valore: i conteggi dei valori sono già quelli delle righe che ne hanno uno (uguali alle voci), ma «Tutti» conta
  le voci (6) mentre la lista mostra 8 righe, due vuote. *Proposta:* lasciare così (come la barra di stato in
  fondo, che conta le voci: «1 cartelle · 5 file»). Alternativa: contare le righe, ma allora le righe vuote
  compaiono come un valore «Manca nel riquadro attivo» scelto dal menu: sceglierlo darebbe un filtro che, a
  confronto spento, svuota la lista, e il motore (`tableValues`) non permette di non elencarlo (è `dev-core`).
- [ ] **Il confronto: il primo clic su un segno di ordine o filtro del riquadro che segue** (prompt 153, 19/12,
  dubbio; controllo del prompt). Il riquadro che segue mostra i segni di chi comanda (per esempio «Stato ↑» con
  l'imbuto acceso), ma il clic attiva quel riquadro e agisce con il suo stato: sul titolo «Dimensione ↓» ordina
  per Dimensione col verso di quel riquadro, sull'imbuto di una colonna che lì non è filtrata apre il suo
  menu. È lo stesso gesto della voce sul clic su un riquadro non attivo (sopra): *Proposta*, deciderli insieme
  (il primo clic su un riquadro non attivo fa solo da attivazione).
- [ ] **Il confronto: l'ancora di Maiusc+freccia dopo un clic fuori dalle voci su un riquadro non attivo** (ricontrollo
  della revisione del prompt 153, 19/12, probabile). Col mouse l'attivazione sposta il cursore sul posto dell'altro
  riquadro ma non l'ancora (`g_activateByMouse`, `cmpCursorFollow`): un clic su una voce la fissa lui, ma un clic
  sull'intestazione, sulla barra di scorrimento o sullo spazio delle schede lascia l'ancora sull'ultima voce cliccata
  lì, e Maiusc+Giù seleziona da quella al cursore nuovo. Due strade: lasciarlo (la selezione non cambia con
  l'attivazione, come prima del cursore che segue; *Proposta*) oppure spostare l'ancora anche per questi clic (serve
  sapere in `paneClickActivate` se il clic cade su una voce).
- [ ] **Il confronto: il tasto destro su una riga vuota «manca»** (prompt 146c, 19/12, dubbio). Oggi apre il menu
  dello spazio vuoto della lista (Incolla, Nuova cartella…) e non cambia la selezione (`itemAt` dà -1, `menu.cpp`).
  Due strade: lasciarlo così (come il rettangolo e il trascinamento, che partono «come dallo spazio vuoto»), oppure
  nessun menu. Da scrivere in DESIGN §7, "Righe allineate", dopo la scelta.
- [ ] **Il confronto con una cartella mancante dice «manca» due volte** (prompt 146c, 19/12, dubbio). Una cartella
  che dall'altra parte non c'è mostra il messaggio «manca» nella colonna Nome (`render.cpp`) e, per ogni voce
  dell'altro lato, la riga vuota con «manca» nella colonna Stato. Due strade: tenere il messaggio (dice che è la
  cartella a mancare) o toglierlo col confronto acceso (lo dicono già le righe).
- [ ] **`C_FAINT` per «manca»** (prompt 146c, 19/12, dubbio). `docs/core/DESIGN.md` §2 dice che `C_FAINT` non va
  per un testo che porta un'informazione; «manca» la ripete l'altro lato («solo qui»), ma l'uso non è nell'elenco
  del DESIGN comune. Due strade: aggiungere l'uso alla riga di `C_FAINT` (su `dev-core`), oppure usare `C_DIM`.
- [ ] **`z-f-crash.txt` tiene solo l'ultimo crash e non dice quando** (prompt 140, 19/12, dubbio). 
  `crashFilter` (`app/z-f/main.cpp:12`) lo apre con `CREATE_ALWAYS`: ogni crash cancella quello di
  prima, e il file ha solo codice, indirizzo e modulo, senza data, PID né versione. In `build\` del
  progetto c'è un crash solo (10/12, 0xC0000005 in z-f-dev) e non si può sapere se ce ne siano stati altri.
  Due strade: scrivere in coda (`OPEN_ALWAYS` e posizione in fondo) con data e ora, PID e la versione
  (`ZF_TAG`), con un tetto di dimensione; oppure lasciarlo così (un crash è raro e il file serve a chi lo
  vede subito). Vale solo per i crash che passano dal filtro: uno stack overflow o un processo ucciso no.
  `prove\stabilita.py` ne tiene una copia ogni volta che cambia.
- [ ] **«Collega a…» con più di due riquadri: un clic sulla scheda di un altro riquadro lo collega e subito lo
  scioglie** (controllo del prompt 144, 19/12, dubbio). La scelta del riquadro da collegare si consuma con
  il primo riquadro che diventa attivo (`paneActivate` → `pairPicked`): un clic sul titolo di una scheda non
  attiva di quel riquadro lo attiva (collega, avviso «Riquadri collegati») e poi cambia la scheda, quindi
  `pairCheck` scioglie con «Riquadri scollegati: è cambiata la scheda». Due avvisi di fila e niente
  collegamento. Due strade: la scelta non si consuma con un clic sulla fila delle schede (solo sul contenuto
  del riquadro), oppure lo si lascia (è il comportamento coerente con «cambiare scheda scioglie»).
- [ ] **I glifi dei gruppi nella banda non hanno una scorciatoia** (controllo del prompt 143, 19/12, dubbio).
  ▯ ha Ctrl+B e i profili Ctrl+Shift+P, e il tooltip lo dice (DESIGN comune §8: ogni elemento
  interattivo ha il tooltip con la scorciatoia); ☆ e il monitor, a barra chiusa, aprono il menu di un
  gruppo e non hanno un tasto, quindi il tooltip dà solo il nome e «Clic per aprire…». Due strade: una
  scorciatoia per ognuno (voce di menu, `kShortcuts`, riga «Scorciatoia» nel tooltip), oppure si lascia
  così: il menu è per chi usa il mouse con la barra chiusa, e con la barra aperta ci sono già le voci.
- [ ] **La mappa dei posti costa qualche ns in più alle ricerche dei gruppi, anche senza confronto**
  (prompt 146a, 19/12, misurato). Con 2000 gruppi e 100.000 voci, senza mappa, `tableItemAlong` passa da
  6,9 a 9,1 ns, `tablePageStep` da 638 a 863 ns, `tableItemsInSpan` da 14,9 a 16,0 ns; senza gruppi
  nessuna differenza misurabile (1,10 ns). Causa probabile (deduzione, non provata): `Group` è passato da
  64 a 72 byte (`slot0`, `slots`), quindi la ricerca binaria tocca più righe di cache, più un controllo in
  `tableSlotted`. In un frame sono circa 100 ns (una cinquantina di righe), mai visibili. Due strade:
  tenere (consigliata: i due campi servono, e il costo c'è solo con migliaia di gruppi) oppure riportare
  `Group` a 64 byte (togliere un campo, per esempio `total` ricavandolo da `n` e `closed`) e rimisurare.
  Prova e misure: `prove\tabella-posti-prova.cpp` (intestazione del file per il confronto col codice di prima).

- [ ] **`trayStart` torna `true` con il mutex di un `trayRun` che nasce e non crea la finestra** (`core/tray.cpp`,
  prompt 151, 19/12; il prompt lasciava la scelta a chi lo eseguiva, qui scelto da Claude: nota, non confermato).
  Scenario: il launcher (`trayRun`) ha preso il mutex e la sua classe o finestra falliscono (già nel registro del
  suo processo) e chiude il mutex; `trayStart` di [z]f, in quel millisecondo, ha visto il mutex preso e ha
  detto `true` senza fare un'icona: niente icona fino alla chiamata dopo di `trayStart`. Due strade: lasciare la
  nota (consigliata: la finestra nasce in millisecondi e non nasce quasi mai, e un nuovo tentativo costa un thread
  che aspetta a ogni chiamata) oppure un nuovo tentativo dopo qualche decimo di secondo, se `trayFind` non
  trova la finestra.
- [ ] **Il confronto: la freccia dell'ordine nel riquadro che segue, con la colonna nascosta** (prompt 153, 19/12,
  dubbio; `tableColArrow`, `core/table-cols.cpp:166`, usata da `tableHeadDraw`, motore: `dev-core`). Verificato
  nella revisione del 153: la scelta delle colonne è della finestra (togliere Dimensione a un riquadro la toglie a
  tutti e due), e a due riquadri larghi diversi le colonne si stringono ma non spariscono (`tableColsPlace` le porta
  fino a `COL_MIN`). Una colonna che si vede in un riquadro e non nell'altro è solo Destinazione (`colWanted`: c'è
  con almeno un collegamento nella cartella). Allora, se chi comanda ordina per Destinazione e il riquadro che segue
  non ha collegamenti, la freccia finisce su Nome (la regola del motore: colonna nascosta, freccia su Nome, la stessa
  di una lista sola che ordina per una colonna che non vede). *Proposta:* lasciare così, il caso è raro e la freccia
  su Nome è già la regola; alternativa, nel motore, nessuna freccia se la colonna non si vede (cambia anche la lista
  sola).
- [ ] **Il confronto: il campo del filtro in fondo del riquadro che segue** (revisione del 153, 19/12, dubbio; foto
  `allineate-filtro`, `tableFilterBarDraw` nel motore, `drawBarFilter` in `render.cpp`). Con un filtro per nome in
  chi comanda («solo») le righe dei due riquadri sono filtrate, ma il campo in fondo del riquadro che segue dice
  «Filtra 1 elemento…» come senza filtro: il segno del filtro di testo è di chi comanda come quelli
  dell'intestazione, e lì non si vede. Passare lo stato di chi comanda a `tableFilterBarDraw` mostrerebbe anche la
  × e il cursore di scrittura in un campo che non è quello attivo (il clic sulla × attiva il riquadro e vuota il suo
  filtro, vuoto). *Proposta:* lasciare così (il filtro si scrive e si toglie dal riquadro attivo, che comanda).
  Alternativa: il testo di chi comanda in `C_DIM`, senza × né cursore, nel campo del riquadro che segue (richiede una
  modifica a `tableFilterBarDraw`, `dev-core`).

## Da correggere

- [ ] **Lo stato delle cartelle si perde a ogni rilettura e la visita ricomincia** (controllo del prompt 148, probabile;
  `cmpCarry`, `onCompare`). Gli esiti dei file si ricordano (`g_cmpV`), quelli delle cartelle no: in una cartella dove
  un programma scrive di continuo (una build, un download) ogni notifica rifà `cmpStart`, le cartelle comuni tornano
  «in calcolo» e la visita riparte (fino a 200.000 voci). **Attenzione: ricordare l'esito per cartella con la sua data
  non è sicuro**: una modifica in profondità non cambia la data della cartella, e la riga direbbe «uguale»
  sbagliando. Strade: ricordare l'esito solo finché nessun evento di `watch.cpp` tocca quella cartella (serve
  l'elenco delle cartelle sorvegliate, non solo la radice), oppure lasciare com'è e contare sul tetto e sugli
  esiti dei file ricordati (la seconda visita legge solo i metadati).
- [ ] **`cmpParallel`: un gruppo di thread nuovo ogni 128 file, e la lettura di chi chiama non si annulla**
  (controllo del prompt 148; `comparefs.cpp`). L'attesa guarda ora `stop()` ogni `CMP_WAIT_MS` e annulla le letture
  dei thread che ha creato (`CancelSynchronousIo`), ma restano fino a 7 thread nuovi, con 2 MB ognuno, a ogni gruppo
  di `CMP_DEEP_GROUP_N` file, e la coppia che legge il thread chiamante finisce prima di accorgersi dello stop.
  Correzione, se serve: un gruppo di thread che vive quanto `cmpDeepRun`. L'eccezione alla regola di `workStart` è
  scritta in ARCHITETTURA e nella lista di `/controllo` (`.claude/skills/controllo`: vedi il resoconto).
- [ ] **`runSync` rilegge due file della stessa dimensione, e la rilettura non si annulla** (ricontrollo del prompt
  148; `fileops.cpp`). Se l'esito non è ricordato (esito tolto o `CMP_VERDICT_MAX` superato) la rilegge con uno
  `stop` che non ferma mai (`FileJob` non ha un flag di annullamento): due file da alcuni GB non si annullano a
  metà. Correzione: il flag di annullamento del lavoro, se `FileJob` ne ha uno (da vedere con la copia, `foRun`).
- [ ] **Tre dubbi del controllo del prompt 148** (non corretti: serve un caso vero per decidere).
  (a) `g_cmpV` non si svuota a confronto spento: gli esiti restano fino a `CMP_VERDICT_MAX` voci (circa
  100 byte l'una) o al riavvio; con confronto spento è memoria tenuta per niente (poca). (b) `g_cmpThreads` è una
  variabile solo per la misura (`confronto-contenuto-misura`): potrebbe essere una costante.
  (c) L'ordine dei gruppi per Stato (`In calcolo`, `Diversi`, `Solo qui`, `Uguali`, `Non verificate`, per chiave) non
  è quello dell'ordinamento (`cmpRank`: differenze, solo qui, non verificate, uguali, da calcolare). Due strade:
  ordinare anche i gruppi per `cmpRank` in `colValueBefore`, o lasciare (i gruppi sono per valore).
- [ ] **Un lotto di esiti rifà la vista durante un gesto, se la vista dipende dallo Stato** (controllo del prompt 148,
  dubbio; `onCmpDeep`). Ora `onCmpDeep` rifà la vista solo con ordinamento, gruppo o filtro per Stato
  (`cmpViewUsesState`): negli altri casi solo `A.dirty`, e la prova `contenuto-grande ordina` lo mostra giusto.
  Resta il caso con l'ordine per Stato e un gesto in corso (rettangolo, trascinamento): ogni lotto (100 ms)
  riordina e le voci si muovono sotto il mouse. Da provare con una visita lunga; se serve, tenere il lotto finché
  il gesto dura.
- [ ] **Copia → e Copia ←: la cartella di arrivo creata dalla copia resta, vuota, dopo Ctrl+Z** (prompt 147,
  19/12; rivista il 19/12: non si corregge nel 147, nessun dato in gioco). Quando la cartella di fronte «manca» la
  crea `runSync` (`dirsCreate`) e non è nell'operazione d'annullamento, perché potrebbe aver preso altro nel
  frattempo; dopo Ctrl+Z resta una cartella vuota. Registrarla come `IF_EMPTYOK` non basta: `runInvert` toglie
  gli `IK_CREATED` in un lotto solo, dopo il ciclo, e a quel punto la cartella non è ancora vuota (i file sono
  ancora dentro: `RemoveDirectoryW` fallisce e la cartella finirebbe nel lotto del Cestino insieme ai suoi file);
  serve un terzo passaggio dopo il lotto, e per Ctrl+Y l'ordine inverso (la cartella prima dei file, che
  altrimenti non hanno dove tornare: `placeFree`). Si fa insieme a un lavoro sull'annullamento, non qui.
  Anche le cartelle madri create da `dirsCreate` (se ne manca più d'una) sono nella stessa condizione.
- [ ] **Avvisi di Copia → e Copia ← troncati nei riquadri stretti** (prompt 147, 19/12, nit). Il testo di
  `syncNotice` («Niente da co…») si taglia quando la barra del riquadro di partenza è corta; la durata è quella di
  sempre (2,5 s) e a riquadri larghi si legge intero (provato il 19/12 a 2536 px: «4 elementi copiati in b (2
  sostituiti); 2 già uguali; conflitto: …»). La barra e il troncamento sono del motore (`core/notice.h`,
  `drawNotice`): da qui non si cambia. Strade: lasciare; o far durare di più un avviso troncato (motore, `dev-core`).
- [ ] **L'estrazione da uno zip non si ferma con Esc a metà file** (revisione del prompt 152, 19/12, dubbio; c'era
  già prima del 152). Con un `lungo.zip` da un `big.bin` di 3 GB di zeri l'estrazione dura 2,4 s anche con Esc
  0,5 s dopo la pressione: Esc rimette il cursore (`zipDragCancel`, `zipout.cpp`, azzera `g_zipLatest[ZJ_DRAG]`) ma non
  interrompe la lettura. Dal codice (da verificare con una misura): il controllo `sink.cancel` sta a ogni 16 blocchi
  deflate (`zInflate`, `zip.cpp`) e, per i file non compressi, a ogni pezzo (`zipExtract`); una serie di zeri
  compressa in pochi blocchi enormi lo incontra di rado, e dentro un blocco `zipPutFile` scrive senza guardare. Due
  strade: (a) lasciare (un file da gigabyte di zeri è un caso estremo, e il file a metà si cancella comunque); (b)
  guardare `sink.cancel` anche dentro `ZOut::flush`, a ogni scarico del buffer (circa ogni `kZipOutBuf` byte), così
  Esc ferma al più tra un blocco di uscita e l'altro: costa un confronto atomico per scarico.

- [ ] **`DD.deferRow` dopo una ricarica: il rilascio porta il cursore su un'altra voce** (revisione del prompt 152,
  19/12, sicuro dal codice, non provato). Premuto su una voce già selezionata, `DD.deferRow` è un indice di vista
  (`input.cpp`, `WM_LBUTTONDOWN`) che vale al rilascio (`dragRelease`: `moveCursorTo(r)`). Una ricarica della
  stessa cartella col tasto premuto (un file arrivato da fuori, un download in corso) rifà `A.view` e
  `listReload` ritrova per nome cursore, ancora e destinazione di un collegamento (`linkEntry`), ma non
  `deferRow`. Scenario: premere su `b.txt` (indice 4), un file nuovo ordinato prima arriva, rilasciare: il
  cursore va sulla voce che ora ha l'indice 4, non su `b.txt`. Strada: tenere la voce (`A.view[r]`) invece
  dell'indice, come `curBefore`, e ritrovarla con `viewIndexOf` al rilascio.
- [ ] **Il confronto, il cursore che segue il cambio di riquadro: un nit** (prompt 146c, 19/12;
  `cmpCursorFollow`, `app/z-f/compare.cpp`; gli altri due, il gruppo a parità di distanza e `A.anchor`, sono
  corretti nel prompt 153):
  - la ricerca della voce più vicina è scritta a mano sul vettore dei posti: spostarla nel motore come
    `tableSlotNearest` (`core/table-rows.cpp`, su `dev-core`, con CLAUDE.md), usando anche `tableSlotOf`/`tableSlotItem`
    (e `cellAt` in `listmouse.cpp` ha un caso simile).
- [ ] **`prove\confronto-prova.py`: coordinate fisse e `rotella_in`** (prompt 146c, 19/12, dubbio). Le prove `gesti` e
  `gruppi` hanno le coordinate di una finestra a tutto schermo a 175% e non controllano la scala: con un'altra i
  clic cadono su altre righe e la prova passa lo stesso (le foto sono da guardare); mettere un `Ferma` se la scala
  o la finestra non sono quelle. `rotella_in` è `Prova.rotella` (`finestre-prova.py`, comune con [z]t) con un punto
  scelto: dare a `Prova.rotella` due parametri `fx, fy` nei due repository.
- [ ] **`prove\confronto-prova.py`: `porta_davanti` va portata in `Prova.davanti`** (prompt 146b, 19/12, sicuro).
  Con il PC fermo da ore Windows non lascia attivare la finestra di prova col solo Alt (`Prova.davanti`, in
  `prove\finestre-prova.py`, che deve restare uguale in [z]f e [z]t): la funzione locale (`AttachThreadInput` e
  `SetForegroundWindow`, solo a PC fermo) va messa lì come secondo tentativo, nei due repository, e tolta da qui.
- [ ] **Il confronto, tre nit del secondo `/code-review` del prompt 145** (`app/z-f/compare.cpp`):
  - `cmpCarry` guarda 32 voci avanti nella lista di prima: dopo più di 32 voci tolte di fila (una
    cancellazione di massa) le seguenti restano senza stato fino al risultato, e con il filtro «solo
    differenze» la vista si svuota per qualche frame (selezione e scorrimento persi). Le righe unite
    (`cmpCarryRows`) in quel caso cadono come prima (vista normale fino al risultato: se tra le due
    letture ne sono cambiate più di 32 da entrambe le parti). Da fare se capita: una tabella dei nomi
    (come `remapByName`) oltre la finestra, per lo stato e per le righe;
  - `cmpMerge` abbina per nome minuscolo dentro un gruppo con la stessa chiave con un doppio ciclo,
    quadratico nel gruppo: migliaia di nomi che differiscono solo per maiuscole o accenti allungano il
    thread (che non blocca l'interfaccia). Da fare: ordinare il gruppo per nome minuscolo;
  - `cmpSnap` si fida di `PaneState::order` come ordine per nome quando l'ordinamento è Nome crescente
    e la lunghezza coincide: se un riordino rimandato lo lasciasse vecchio, l'unione sbaglierebbe senza
    dirlo (dubbio: non l'ho visto; `listReload` mette l'ordine della lettura, già ordinato). Da fare:
    una verifica a basso costo in `cmpRun` nelle build di sviluppo.

- [ ] **Il confronto copia le due liste sul thread UI a ogni rilettura, senza limite di frequenza**
  (`app/z-f/compare.cpp`, `cmpStart`, `/code-review` del prompt 145, nit). Con due cartelle grandi e
  occupate (Download con 100.000 voci per lato) ogni notifica dell'osservatore costa circa 2,5 ms sul
  thread UI (misurato) e avvia un thread. Non rompe niente, e la rilettura stessa è già raggruppata
  dall'osservatore (`WATCH_BATCH`); da fare, se serve: non partire se un calcolo è ancora in volo e
  rifarlo al suo arrivo. Il numero reale si guarda con F12, «confronto», in una cartella che cambia.

- [ ] **Un argomento della riga di comando che passa da una giunzione o un collegamento simbolico locale
  verso la rete aspetta ancora in linea** (controllo del 154, 19/12, dubbio). `startArgSlow`
  (`app/z-f/main.cpp`) guarda solo la forma del percorso e il tipo della lettera: `C:\collegamento` verso
  `\\server\…` è «locale» e `GetFileAttributesW` aspetta il timeout prima della finestra. Da vedere: se
  serve (rarissimo), lasciare la domanda alla lettura per ogni percorso che non è una lettera fissa
  conosciuta, a costo di una lettura in più per i file locali.
- [ ] **Un file di rete aperto da fuori, restato «in lettura» durante un aggiornamento o un crash, torna come
  cartella** (revisione del 154, dubbio, bassa gravità): `schede.txt` e `riavvio-<pid>.txt` non scrivono
  `TabState::pendingAsk`, e alla riapertura `\\srv\sh\file.txt` è una cartella che dà «Non è una cartella».
  Da vedere se serve (20 s di finestra e un riavvio nello stesso momento): `tabsRestore` potrebbe mettere
  `A.askPath` per le schede senza voce che finiscono in errore.
- [ ] **Un server che risponde `ERROR_FILE_NOT_FOUND` a `file\*` darebbe una cartella vuota** (revisione del
  154, dubbio, da provare con un NAS o Samba veri): `enumFindFirst` (`app/z-f/listing.cpp`) trasforma 2 in
  «radice vuota» (err 0) e la domanda `ask` non parte; prima `resolveStartArg` riconosceva il file. Su
  Windows/SMB la risposta è 3 o 267 (provato con `\\localhost\C$`). Se capita: un flag «errore grezzo 2» da
  `enumFindFirst` nella condizione di `listRun`.
- [ ] **`pathDriveType` dà `DRIVE_REMOTE` a `\\?\C:\…`** (controllo del 154, difetto già esistente):
  il percorso comincia con `\\` e conta come di rete, quindi `slowPath` lo tratta come lento (letture in
  background dopo le locali, niente totali delle cartelle). `startArgSlow` invece lo legge giusto.
- [ ] **Chiudere l'ultima finestra durante il consenso dello scambio** (controllo del 141, 18/12, dubbio):
  `updSwapRun` è nel lotto di `IFileOperation` mentre il processo può uscire (`U.running` non frena
  l'uscita come `closePending` per `foRun`). Se esce dopo che `z-f.exe` è stato spostato e prima della
  copia, resta la copia di prima nella cartella dei dati e manca l'exe. Da vedere: far aspettare l'uscita
  finché lo scambio è in corso, o lasciare così (la finestra di consenso di Windows resta, e il lotto
  della shell di norma finisce da sé).

- [ ] **Due finestre che finiscono nello stesso istante, una nascosta e una visibile** (gruppo K, 18/12,
  dubbio, rarissimo): `g_winsOpen` e `g_winsHidden` (`main.cpp`) sono due atomici letti uno dopo l'altro
  (`winsShownLast`): se si leggono sfasati, nel `schede.txt` può restare la finestra nascosta, più vecchia,
  al posto di quella visibile, e al prossimo avvio si riapre quella. Una correzione vera vuole un contatore
  unico impacchettato (un meccanismo nuovo); riordinare i decrementi sposta solo l'errore. La prova
  `nascosta` ora copia 6000 file (Ctrl+C, Ctrl+V) invece di usare il Cestino, ma dipende ancora dal tempo:
  la copia deve durare fino alla consegna da fuori.

- [ ] **Percorso di rete scritto in "Vai a": si apre una cartella vuota invece della cartella giusta**
  (visto da Zyruel al lavoro il 30/11 su un Windows Server, non riprodotto). Scrivendo
  `\\server\condivisione\sub` e Invio si apriva "sub" vuota; con `\\server\condivisione\` e Invio
  la condivisione si apriva e mostrava SUB. Se le sottocartelle della condivisione non sono ancora
  arrivate, `gotoSearchPath` (`goto.cpp`) ha solo la voce col testo scritto e Invio apre il
  percorso così come è scritto. Due ipotesi scartate il 30/11 con `FindFirstFileExW` su
  `\\localhost\c$` (Windows): il minuscolo non conta (si apre), e una sottocartella che non c'è dà
  3 (`ERROR_PATH_NOT_FOUND`, "Percorso non trovato"), non il 2 che `enumFindFirst` (`listing.cpp`)
  scambia per "radice vuota". Resta da sapere, al lavoro: se aprendo SUB dalla condivisione si
  vedono i suoi file; che cosa dicevano titolo, barra di stato e avviso della cartella vuota; le
  righe di `z-f-log.txt` di quel momento; se si ripete scrivendo di nuovo il percorso intero
  (forse un collegamento DFS o l'enumerazione basata sull'accesso, non verificato). Da notare
  comunque: `ERROR_FILE_NOT_FOUND` vale "vuota" per ogni cartella, non solo per una radice.

- [ ] **`trayQuit` torna `false` anche quando la finestra dell'icona rifiuta il messaggio (UIPI), e `iconStop` lo
  ignora** (revisione del prompt 151, 19/12, dubbio): con un'icona accesa da un processo elevato di una versione
  senza il filtro, «Toglila» non fa niente e non dice niente (prima era uguale, aspettando 3 s). Da guardare su
  `dev-zf` dopo l'unione: `iconStop` può dare un avviso (DESIGN comune §7, «Avvisi») se `trayQuit` torna `false`
  e `trayFind` trova ancora la finestra.

- [ ] **`fileGet` ripete i codici di rete di `netDown` (`app/z-f/app.cpp`) e ne lascia fuori alcuni** (revisione
  del prompt 151, 19/12, dubbio): `netDown` elenca gli stessi `ERROR_NETWORK_UNREACHABLE`, `ERROR_HOST_UNREACHABLE`,
  `ERROR_BAD_NETPATH` e il motore non può chiamarlo; mancano in `fileGet` `ERROR_SEM_TIMEOUT`,
  `ERROR_NETNAME_DELETED`, `ERROR_NO_NETWORK`, `ERROR_CONNECTION_UNAVAIL`, che per un server spento danno «non si
  legge (codice N)». Inoltre la soglia `UPD_NET_SLOW_MS` (5 s) presume che un nome sbagliato dia
  `ERROR_BAD_NETPATH` subito: su questo PC sì (2–30 ms per tre nomi), in una rete con una risoluzione lenta
  (NetBIOS) un nome sbagliato oltre 5 s direbbe «non risponde». Strada: un solo elenco in `core/` usato da tutti e due.

- [ ] **`saveFailLog`: una scrittura saltata non azzera la riga** (`/code-review` del prompt 150, nit; è la
  regola chiesta: una riga per nome finché l'esito non cambia). La riga si azzera solo con una scrittura
  riuscita. Scenario: `profili.txt` fallisce per disco pieno (una riga), poi una scrittura è saltata
  (`make` mette `write` a `false`, nessuna modifica in attesa), poi fallisce di nuovo con lo stesso codice: nessuna
  seconda riga, e il registro sembra dire che il secondo fallimento non c'è stato. Strada: azzerare la riga
  anche per una scrittura saltata, o lasciare e dirlo in ARCHITETTURA (già dice «torna dopo una scrittura
  riuscita»).
