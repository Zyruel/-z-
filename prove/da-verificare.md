# Prove da fare a mano

Solo le prove che restano: quella fatta si toglie (`docs/README.md`), e cosa è stato provato, da
chi e come resta nella storia di git di questo file. Una prova fatta solo in parte resta come voce
aperta, con tra parentesi la parte già provata. Le sezioni vanno dalla più nuova, in cima, alla più
vecchia, senza numero: `## Titolo (z-f-dev, mese anno)`, e un rimando le cita per titolo. Una
prova che Claude non può fare comincia con `(Zyruel)` (un giudizio a occhio, 175%, un tasto
tenuto, un'altra app) o `(lavoro)` (una rete o un server veri): `/prove-schermo` la salta senza
rileggerla. Le voci vecchie si segnano quando una sessione di prove le incontra. Le idee per dopo sono in `docs/idee.md`, le piccole cose da sistemare in
`docs/da-sistemare.md`; le versioni vecchie sono in `build\` (`z-f-0.N.exe`).

## Sessione, GPU e prove delle finestre: correzioni da da-sistemare (z-f-dev, dicembre 2026)

Dalle voci di `docs/da-sistemare.md` del 9/12. Compilato senza avvisi con MSVC e zig. Provati da
Claude il 9/12 senza lo strumento dello schermo (PC fermo, tutte passate): `finestre-prova.py`
`esterno`, `esterno separate`, `riavvio`, `riavvio icona`, `persa`; `avvio-confronto.sh --subito`
(la stessa build contro sé stessa, 2 giri: differenze entro 3,5 ms); `cartella.sh --apri --misura
2300 1250` (finestra 2300 × 1250). Le prove nuove avevano due errori loro, corretti (conto delle
finestre dopo la chiusura; `tasklist` in `-X utf8`). Provato da Claude con lo schermo (z-f-dev
MSVC, 100%, `riapri_schede=1`, `finestre_separate=1`, una cartella di 3000 file): chiudere l'unica
finestra durante un'operazione sui file (Cestino di 3000 voci): il processo vive finché finisce e
il file resta con quella finestra; copia o Cestino in A, chiudere A e poi B: il file resta con B
(al riavvio torna B); il file ha le due finestre subito dopo l'avvio della seconda. Una cartella
consegnata da fuori mentre A è nascosta apriva una finestra nuova e lasciava il file "pulito" e con
la finestra già chiusa: corretto (`sessionUpdateLocked` dice se la voce è nuova; `sessionOnTimer`
rimette il file "aperto=" e toglie le finestre distrutte) e provato da Claude il 9/12 con
`finestre-prova.py nascosta` (Cestino di 6000 file in A, A e B chiuse, cartella da fuori: file con
`aperto=` e la sola finestra nuova; alla chiusura, senza `aperto=` e una finestra). Provato da
Claude il 9/12 (PC fermo da 90 minuti, senza schermo), con prove nuove di `finestre-prova.py`:
`crash` (processo con due finestre ucciso per PID: il file resta con `aperto=` e le due finestre;
il processo nuovo le riapre, il file diventa `riaperto=`); `bloccato` (`schede.txt` tenuto 70 ms
all'avvio, 3 volte su 3: il registro dice "riletto", le due finestre tornano); `nascosta scheda`
(`sessionReshown`: senza `finestre_separate`, la principale nascosta torna visibile con la
cartella da fuori, file con `aperto=` e una finestra). Un blocco oltre i 100 ms perde la sessione:
`docs/da-sistemare.md`, "Da decidere". Da provare:

- schede.txt: con due copie in corso in due finestre, chiuse una dopo l'altra, torna l'ultima
  chiusa anche se finisce dopo (provato a schermo con una copia sola e il Cestino; non con due
  copie);
- GPU: `finestre-prova.py persa` passata il 9/12; con la GPU persa a Windows 7/8 la CPU non gira a vuoto,
  nemmeno con uno scorrimento in corso (Deduzione); la finestra rimasta sul suo WARP (`A.ownWarp`,
  timer 4, `GPU_REGAIN`) e i tentativi di `GPU_RETRY_SLOW` non si possono provocare con
  `ZF_GPU_PERSA`, che simula solo la perdita: Deduzione dal codice, non provati (anche il tetto
  `GPU_REGAIN_TRIES` e il tentativo che resta nel registro);

## Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata (z-f-dev, dicembre 2026)

Dal prompt 043 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC il 9/12. Provato da Claude
il 9/12 con lo schermo (z-f-dev MSVC, 100%, `prove/cartella.sh tab043 30`, due riquadri con
Alt+Shift+→): file trascinati dal riquadro di sinistra al destro, con avviso e hover sul riquadro non
attivo (lista, percorso, scheda), spostamento e Ctrl+Z; scheda trascinata su un'altra fila (diventa
attiva lì); sul bordo destro e sul bordo inferiore di un riquadro (area mostrata, scheda sola nel
riquadro nuovo, attivo); l'unica scheda di un riquadro sul bordo di un altro (il suo riquadro si
chiude); fuori dalla finestra (finestra nuova sulla cartella della scheda, dove si è rilasciato, il
riquadro di partenza chiuso). Provato da Claude anche il 9/12 sera (stesso modo, finestra
2300 × 1250): l'avviso "Spostato in …" non compare quando la cartella di destinazione è mostrata
nell'altro riquadro e compare altrimenti; la scheda sul lato sinistro, sul bordo alto e in un angolo
(vince il lato: l'area mostra la metà sinistra); l'unica scheda sul bordo del suo stesso riquadro:
niente area e niente succede; con "Vai a" aperto il clic sulla scheda chiude Vai a e non la sposta
(il guard `gotoIsOpen` non si raggiunge col mouse). Da provare:

- la lista del riquadro non attivo scorre vicino ai bordi; l'hover si spegne lasciando il riquadro;
- scheda nella sua fila (linea d'inserimento, la scheda attiva resta attiva e il suo indicatore la
  segue: con due schede dallo stesso titolo non si vede, usarne con titoli diversi); sul lato
  superiore con più schede; in Icone: le miniature della cartella spostata compaiono nel riquadro
  nuovo;
- un riquadro stretto: niente area; Esc a metà gesto (non si prova con gli strumenti: tasto con il
  mouse premuto) e rilascio al centro: non succede niente; scheda con un caricamento in corso,
  mossa o staccata;
- scheda "Questo PC" staccata: la finestra nuova è su Questo PC (provato da Claude il 9/12, dopo la
  correzione); con la barra delle applicazioni in alto o a sinistra, o su un secondo schermo, la
  finestra nuova nasce dove si è lasciato il mouse (corretto il 9/12 togliendo lo scarto tra
  area di lavoro e schermo principale, `tabDragCommit`; non provato con la barra spostata); tasto
  destro, centrale e rotellina con la scheda in mano non fanno niente;
- (Zyruel) Esc con la scheda solo premuta (sotto la soglia): annulla e non svuota selezione o
  filtro (serve un tasto con il mouse premuto: lo strumento lo rifiuta); un file trascinato con
  "Vai a" aperto non ha bersaglio (come per la scheda, il clic fuori chiude Vai a); quanto dura il rilascio di una scheda (nel registro compare "scheda trascinata: rilascio lento"
  solo oltre `LOG_MSG`: se non compare, è sotto la soglia);
- l'unica scheda dell'unico riquadro trascinata fuori dalla finestra: cursore di divieto, non
  succede niente; staccata fuori da una finestra massimizzata o su un altro schermo;
- (Zyruel) l'aspetto dell'area e della linea a 175%, il cartellino col titolo.

## Riquadri, fase 4: osservatori, icone e miniature di tutti i riquadri (z-f-dev, dicembre 2026)

Dal prompt 042 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC l'8/12. Provato da Claude
l'8/12 con lo schermo (z-f-dev MSVC, 100%): un file copiato nella cartella mostrata da un riquadro
non attivo compare lì, e nell'anteprima di cartella; le miniature in Icone compaiono in tutti i
riquadri; chiudere riquadri con le miniature in corso; memoria e frame con 1, 2 e 4 riquadri
(ARCHITETTURA "Riquadri"). Riprovato da Claude l'8/12 sera con lo schermo (z-f-dev MSVC, 100%):
due riquadri sulla stessa cartella (file nuovo da fuori e rinomina in uno compaiono in tutti e
due); la cartella di un riquadro non attivo rinominata da fuori (la segue) e poi cancellata (risale
alla cartella sopra, gli altri riquadri continuano; l'avviso però compare nella barra del riquadro
attivo: `docs/da-sistemare.md`, "Da correggere"); un'unità fatta con `subst` e tolta mentre un
riquadro non attivo la mostra (nessun blocco; l'osservatore riparte solo quando si attiva il
riquadro: `da-sistemare.md`); una scheda in background di un riquadro non attivo, con un file
creato intanto nella sua cartella, lo mostra appena la si apre (che non osservi non si vede a
schermo). Registro pulito. Dopo le due correzioni, riprovato da Claude l'8/12 notte con lo schermo
(z-f-dev MSVC, 100%, riquadro di sinistra non attivo su `Z:` fatta con `subst`, quello di destra
attivo su `C:\`): la cartella del riquadro di sinistra cancellata da fuori dà l'avviso rosso nella
barra di quel riquadro, non in quella dell'attivo, e sparisce alla scadenza; `Z:` tolta e rimessa
due volte, i file creati dopo il ritorno compaiono nel riquadro di sinistra senza attivarlo, anche
uno creato più tardi senza toccare l'unità (l'osservatore è ripartito). Riprovato con il filtro per
lettera: `Z:` tolta, arriva `Y:` (un'altra `subst`), poi torna `Z:`: i file nuovi compaiono nella
lista e nell'anteprima di cartella del riquadro di sinistra, senza attivarlo. Registro pulito. Restano:

- [ ] (Zyruel) A 175%: 4 riquadri in Icone con immagini, le miniature nitide e nessun riquadro vuoto.
- [ ] (lavoro) Una cartella di rete mostrata da un riquadro non attivo, con la rete che cade e
  torna: nessun blocco, e la lista si aggiorna quando si attiva il riquadro o con F5 (Windows non
  segnala il ritorno di una condivisione; con `subst` riparte da solo, provato da Claude l'8/12, sopra).
- [ ] (lavoro) Con 4 riquadri in Icone in cartelle di centinaia di immagini, il riquadro attivo si
  riempie per primo. Claude, 8/12: con 4 × 366 immagini finte da 3 MB (`griglia-prova.py`) e la
  finestra allargata di colpo, le miniature nuove arrivano in tutti e quattro entro circa 100 ms
  (catture ogni 60 ms), l'ordine non si vede; serve una decodifica più lenta (in rete, o foto vere
  grandi). I riquadri non attivi scorsi con la rotellina hanno subito le loro miniature, senza
  attivarli.

## Riquadri, fase 3: dividere, disegnare e attivare (z-f-dev, dicembre 2026)

Dal prompt 041 (NOVITA 1.0.0-beta.13, "Riquadri affiancati"). Compilato senza avvisi con MSVC
l'8/12. Provato da Claude l'8/12 con lo schermo (z-f-dev MSVC, 100%): divisione a destra e in
basso fino a 4 riquadri, ognuno naviga da solo (doppio clic, barra laterale sul riquadro attivo);
clic che attiva; F6; Ctrl+W e × sull'ultima scheda chiudono il riquadro e il vicino prende lo
spazio; bordi verticale e orizzontale trascinati e doppio clic (metà e metà); la finestra si
trascina dalla fila di schede del riquadro in alto a destra; finestra stretta: avviso "troppo
stretto" e la finestra non si stringe sotto i minimi; rotellina su un riquadro non attivo; frame
con 4 riquadri (mediana 0,18 ms, ARCHITETTURA "Riquadri"). Restano:

- [ ] (Zyruel) A 175%: 1, 2 e 3 riquadri, finestra stretta; il bordo di 1 px tra i riquadri si
  vede abbastanza, e il punto per prenderlo col mouse non è troppo stretto (a 100% sta tra la
  barra in fondo e la fila di schede sotto, largo pochi pixel).
- [ ] Shift+F6 torna al riquadro precedente.
- [ ] Esc durante il trascinamento di un bordo rimette la misura di prima.
- [ ] "Vai a" (Ctrl+P) con due riquadri: centrato sul riquadro attivo, e la cartella scelta si apre
  lì; Incolla e Nuova cartella agiscono sul riquadro attivo.
- [ ] Tasto destro e clic centrale su un riquadro non attivo: lo attivano e fanno il loro solito
  (menu della voce, scheda nuova).
- [ ] Anteprima in basso in un riquadro diviso in basso: lista, anteprima e barre dentro il riquadro.
- [ ] Icone in un riquadro non attivo: l'icona della shell al posto delle miniature, che tornano
  quando lo si attiva.
- [ ] Una cartella lenta (`ZF_LETTURA_LENTA=4000`) in un riquadro non attivo: la rotella di
  caricamento gira e la lista arriva lì, non nel riquadro attivo.
- [ ] Ingrandire e ripristinare la finestra con 3 riquadri: le proporzioni restano.
- [ ] Dopo le correzioni del controllo: × sull'unica scheda di un riquadro non attivo lo chiude al
  primo clic, e un doppio clic rapido sulla × con due schede ne chiude una sola; clic centrale su
  un altro riquadro durante una rinomina la conferma; Ctrl+W col bordo tra due riquadri ancora
  premuto non fa crash; Alt+Tab durante il trascinamento di un bordo lo ferma; tasto destro su
  una voce di un menu che sporge in un altro riquadro; la barra di scorrimento del riquadro di
  sinistra si prende fino al bordo; la barra laterale non si allarga oltre i minimi dei riquadri;
  sul bordo della barra laterale all'altezza di un riquadro non attivo c'è ↔; tooltip di ⚙ con il
  riquadro in alto a sinistra non attivo (provato da Claude l'8/12: c'è e non sparisce muovendo
  il mouse); F6 col tasto premuto su una voce selezionata: muovendo non si trascina la selezione
  dell'altro riquadro; un nome non valido in una rinomina e un clic su un altro riquadro: la
  casella resta aperta in quello attivo, con un avviso solo.

## Profili con tutte le finestre (z-f-dev, dicembre 2026)

Dal prompt 037 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig l'8/12. Provato da
Claude l'8/12 con lo schermo (z-f-dev MSVC): un profilo con tre finestre salvato e riaperto uguale
(posti, schede, voci, anteprime); un profilo di prima (una finestra) aperto con tre finestre ne
lascia una; tre finestre su tre aperte; "In una finestra nuova"; `--profilo=` con tre finestre; la
finestra da cui si apre il profilo resta davanti. Dopo l'apertura a catena: un profilo di quattro
finestre su una sola aperta, al posto delle schede e con `--profilo=`, tutte al loro posto e in
ordine, la prima davanti. Restano:

- [ ] "In una finestra nuova" con un profilo di quattro finestre: la nuova davanti, le altre sotto,
  nell'ordine del profilo (con la catena provato solo al posto delle schede e con `--profilo=`).

- [ ] Una finestra ingrandita nel profilo: si riapre ingrandita, e restringendola torna alla misura
  salvata; una ridotta a icona resta ridotta (salvo quella da cui si apre il profilo).
- [ ] Due monitor: un profilo salvato con una finestra sul secondo, aperto con il secondo staccato:
  la finestra compare sul primo.
- [ ] Una finestra chiusa mentre copia dei file (sparisce subito, si chiude a fine copia): non entra
  in un profilo salvato intanto, e aprendo un profilo non riceve una parte.
- [ ] Un profilo aperto al posto delle schede su tre finestre aperte (una ingrandita): l'8/12 il
  registro ha dato un frame lento di 24 ms, quasi tutto attesa del contesto Direct3D. Ripetere:
  se torna, va in `docs/da-sistemare.md`.

## Processo unico, fase 5: un device per tutte le finestre (z-f-dev, dicembre 2026)

Dal prompt 036 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig l'8/12. Provato da
Claude l'8/12 senza lo schermo (`finestre-prova.py scorri`, due giri alternati con la build di
prima; i numeri in ARCHITETTURA, "Avvio, finestra e rendering"): tre finestre partono e chiudono
col processo, due scorrono insieme con frame a 0,09 ms; avvio ibrido, `--gpu=warp` e `--gpu=hw`
con una finestra; GPU persa simulata (`ZF_GPU_PERSA`) con una e con due finestre, ripristinata in
tutte; Ctrl+N a 145 ms dall'avvio ibrido; tempi d'avvio uguali alla build di prima entro il rumore.
Win+Ctrl+Shift+B mandato con lo strumento dello schermo e due finestre aperte: nel registro niente
"GPU persa", le finestre continuano a disegnare sullo stesso device. Restano:

- [ ] (Zyruel) GPU persa vera, con due finestre aperte: driver reimpostato (Win+Ctrl+Shift+B da
  tastiera vera, con lo schermo che lampeggia; o un aggiornamento del driver): le due finestre
  tornano a disegnare, nel registro "GPU ripristinata" per ognuna (la "GPU persa" la scrive solo
  chi disegna dopo la perdita).
- [ ] "messaggio lento 0x0020" (`WM_SETCURSOR`, 54 ms) visto una volta l'8/12, 105 ms dopo l'avvio
  di una finestra di prova mentre il PC era in uso; il primo in tutto il registro. Il gestore di
  [z]f fa solo un confronto di coordinate: Deduzione, il tempo è di Windows al primo passaggio del
  mouse (come 0x0006). Se ricompare a PC fermo, è da capire.
- [ ] (Zyruel) A 175%, due finestre affiancate che scorrono insieme: niente scatti né sfarfallio.

## Processo unico, fase 4: finestre riaperte dopo un crash (z-f-dev, dicembre 2026)

Dal prompt 035 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig il 5/12. Provato da
Claude il 5/12 con soli processi e file (z-f-dev con `finestre_separate` per la seconda finestra,
dati salvati e rimessi con `dati-dev.sh`): con due finestre `schede.txt` ha `aperto=<pid>` e due
blocchi; `taskkill /F` e un avvio senza cartella riaprono le due finestre nello stesso processo,
ognuna sulla sua cartella e la seconda al suo posto, con `riaperto=<pid>` per 10 s e poi
`aperto=`; un altro `taskkill /F` in quei 10 s e l'avvio dopo apre una finestra sola; con
`aperto=` di un processo vivo non si riapre niente; chiusa una finestra esce dal file, chiusa
l'ultima il file resta senza segno e un avvio normale (opzione spenta) apre una finestra sola.
Restano:

- [ ] L'avviso "[z]f si era chiuso di nuovo riaprendo le finestre: non riaperte" dopo un crash nei
  10 s della riapertura: si vede e non sparisce all'arrivo della prima cartella.
- [ ] "Aggiorna" vero con due finestre (vedi la sezione della fase 3): dopo il riavvio `schede.txt`
  ha le due finestre e `aperto=` del processo nuovo.

- [ ] L'avviso "[z]f non si era chiuso bene: finestre e schede riaperte" nella prima finestra dopo
  una chiusura forzata: si vede, in rosso, e non sparisce all'arrivo della prima cartella.
- [ ] Con "Schede riaperte all'avvio" acceso: due finestre (Ctrl+N), la seconda spostata e poi
  ingrandita; chiuse a una a una con la ×, all'avvio torna solo l'ultima chiusa; dopo un riavvio
  di Windows con tutte e due aperte (`WM_ENDSESSION`) tornano tutte e due, senza l'avviso.
- [ ] Un profilo aperto nella seconda finestra: dopo una chiusura forzata il suo nome torna sul
  pulsante dei profili di quella finestra.

## Processo unico, fase 3: cartelle da fuori e riavvio (z-f-dev, dicembre 2026)

Dal prompt 034 (NOVITA 1.0.0-beta.13). Compilato senza avvisi con MSVC e zig il 5/12. Provato da
Claude il 5/12 con soli messaggi e processi (uno script dello scratchpad sopra gli aiuti di
`prove\finestre-prova.py`, e un Alt vero per portare davanti una finestra): con
`finestre_separate` una cartella da fuori apre una finestra nuova nello stesso processo, sulla
cartella; senza, diventa una scheda della finestra più in alto (provato con l'una e con l'altra
davanti); chiusa la prima finestra il processo riceve ancora; il riavvio (il messaggio
`z-f-dev.riavvio` a tutte e due, quello che manda "Aggiorna") riapre un processo solo con le due
finestre, cartelle e posizioni di prima, con `--principale`, e il file di riavvio sparisce. Restano:

- [ ] "Aggiorna" vero dalle opzioni con due finestre (Ctrl+N), su una **copia** dell'exe con
  `prove\aggiornamenti-prova.py` (`/prova`): tornano tutte e due con le schede, e in primo piano
  quella da cui si è cliccato. Attenzione: la copia di `z-f.exe` ha la classe di [z]f vero, e
  "Aggiorna" riavvia anche le finestre di Zyruel; si fa solo con le sue chiuse.
- [ ] Con `finestre_separate`, doppio clic su una cartella in Explorer (o Win+E con [z]f al posto
  di Explorer): la finestra nuova viene in primo piano, sopra Explorer.
- [ ] (Zyruel) La nota dell'opzione "Una finestra per ogni cartella aperta da fuori", più lunga di
  prima, a 175%: si legge intera e va a capo bene.

## Giunzione rinominata, code delle miniature con più finestre (z-f-dev, dicembre 2026)

Da `docs/da-sistemare.md` (NOVITA 1.0.0-beta.13). Compilate senza avvisi con MSVC e zig il 4/12.
Provato da Claude il 4/12 senza schermo (z-f-dev ridotta a icona, il titolo letto dal processo):
una giunzione aperta e rinominata da fuori segue il nome nuovo (la build di prima andava alla
destinazione); una cartella dentro una giunzione, rinominata, resta sul percorso con la giunzione;
una cartella normale rinominata segue come prima; una giunzione rinominata col nome della sua
destinazione resta nella cartella sopra; con una `subst` (`Q:`) una rinomina di sole maiuscole
resta su `Q:\…`. Le code: misurate a parte
(`prove\coda-miniature-misura.cpp`), stesse richieste nello stesso ordine. Restano:

- [ ] (lavoro) Una giunzione su un'unità collegata (`Z:\…`), aperta e rinominata da fuori: la
  lista va a `Z:\…\nome nuovo`.
- [ ] (lavoro) Una cartella su `Z:\` (unità di rete collegata) rinominata cambiando solo le
  maiuscole: la lista resta su `Z:\…`, senza avviso (le radici ora passano da `sameDir`, che in
  rete chiede l'id del file al server).
- [ ] Due finestre in Icone al 20% sulla stessa cartella con molte immagini (`griglia-prova.py`),
  scorrendo in una: le miniature arrivano in tutte e due, nessuna resta vuota; F12 e registro
  senza frame lenti nuovi.

## Indietro e Avanti con la voce, atlante dell'anteprima, unità collegate (z-f-dev, dicembre 2026)

Da `docs/da-sistemare.md` (NOVITA 1.0.0-beta.13). Compilate senza avvisi con MSVC e zig il 4/12.
Provato da Claude il 4/12 senza schermo: con una `subst` (`Q:` su una cartella di prova) la
cartella aperta, rinominata da fuori, poi rinominata cambiando solo le maiuscole, poi spostata in
un'altra cartella: il titolo resta sempre su `Q:\…` (prima diventava il percorso su C:). Provate
da Claude a schermo il 4/12 sera, a 100% (2560 × 1440): Indietro e Avanti ritrovano la voce
(Alt+← e Alt+→, dopo Alt+↑, dopo un preferito, l'ultima di 52 voci con la lista che scorre, la
voce eliminata intanto con il cursore sulla prima; Backspace toglie solo dal filtro, la cartella
sopra è Alt+↑); atlanti con `griglia-prova.py`: lista al 20% a finestra ingrandita e anteprima
stretta in Icone grandi, tutte le miniature, F12 80 MB; lista in Dettagli e anteprima in Icone
16 MB; anteprima chiusa 64 MB; lista da Dettagli di nuovo in Icone e da 40 a 20% senza muovere il
mouse, miniature giuste subito; anteprima larga metà finestra al 20% (circa 120 voci), tutte, F12
"370 sulla GPU (80 MB)". Restano:
- [ ] (Zyruel) le dissolvenze, a occhio: scorrendo tra una cartella e un file nell'anteprima in
      Icone le sue miniature non rientrano in dissolvenza; Ctrl+rotellina nella lista da 20 a 100%:
      quelle dell'anteprima restano ferme (lo screenshot arriva a dissolvenza finita);
- [ ] Nuova cartella, subito clic sul preferito della stessa cartella, poi Alt+← prima che la
      cartella compaia: tornati, la rinomina della cartella nuova parte lo stesso. Serve una
      creazione lenta (una cartella su `\\127.0.0.1\c$`, o `ZF_LETTURA_LENTA`): in locale la cartella
      compare prima di Alt+←;
- [ ] (lavoro) una cartella su una `Z:` collegata a una condivisione, rinominata da un altro PC o
      da Explorer: la lista resta su `Z:\…`, e una rinomina di sole maiuscole non dà "Cartella
      spostata in".

## Glifo del preferito, pannello F12, colonne, menu, rinomina (z-f-dev, dicembre 2026)

Da `docs/da-sistemare.md` (NOVITA 1.0.0-beta.13, Correzioni). Compilate senza avvisi con MSVC il
4/12. Provate da Claude a schermo il 4/12 sera: glifo fermo, clic a 41 ms che apre il menu del
glifo, cestino che arma e toglie; F12 senza hover, clic, tasto destro, rotellina, e rettangolo che
passa sotto; F12 con l'anteprima in basso (24 righe per colonna a 984 × 672, anche con la lista al
minimo); colonne che cedono Destinazione e poi Nome, doppio clic sul bordo; menu che scorre in una
finestra bassa (rotellina, frecce, PagGiù fino ad "Altre opzioni…", barra lunga uguale e in fondo,
nessuna riga che comincia con un separatore; "›" alto 11 voci intere); rinomina in Icone grandi
che resta sul nome ridimensionando. Restano:
- [ ] (lavoro) preferito-file che si apre: l'anello nella colonna, il cestino a sinistra (con un
      file locale l'apertura è troppo veloce per vedere l'anello). (Claude, 4/12 notte: su
      `\\192.0.2.1`, che non risponde, l'anello sta nella colonna del glifo e il cestino alla sua
      sinistra; resta un file su una condivisione lenta che poi si apre.)
- [ ] (Zyruel) F12 aperto sopra la lista, i cursori: niente manina su una destinazione di
      collegamento, freccia anche sopra il bordo di una colonna (lo screenshot non mostra il
      cursore); file trascinati da Explorer sopra il pannello: nessuna cartella evidenziata,
      cursore di divieto, il rilascio non fa niente (lo strumento non trascina da Explorer);
- [ ] (Zyruel) colonne: Esc durante il trascinamento di un bordo rimette Destinazione e Nome (lo
      strumento non manda tasti col tasto del mouse premuto);
- [ ] (lavoro) preferito-file su una condivisione lenta, mouse sopra prima che compaia l'anello
      (`LOADING_AFTER`): il cestino resta nella colonna delle frecce e l'anello compare alla sua
      sinistra; uscendo, l'anello torna nella colonna; uscendo verso il preferito accanto, e
      tornando subito (ritorno rapido), cestino e anello non si scambiano di posto;
- [ ] (lavoro) lo stesso col glifo rosso: mouse su un preferito di rete raggiungibile, il server
      cade e il glifo compare alla sinistra del cestino; clic sul glifo: il menu si apre sotto il
      glifo, lì dove sta; doppio clic sul glifo: il secondo clic non richiude il menu; clic sul
      cestino: "Togli?" subito a sinistra del cestino, il glifo più a sinistra.

## Sei piccole correzioni: avvisi, maiuscole, F5, profili (z-f-dev, dicembre 2026)

Da `docs/da-sistemare.md` (NOVITA 1.0.0-beta.13, Correzioni). Provata da Claude il 4/12 senza
schermo, col titolo della finestra (`prove\finestre.ps1`): la cartella aperta rinominata da fuori
"Viaggi" → "viaggi" → "Vacanze" → "VACANZE", il titolo segue ogni volta; registro pulito.
Provate da Claude a schermo il 4/12 sera: gli avvisi delle rinomine (nessuno per le maiuscole,
"Cartella spostata in …\Vacanze"; con `ZF_LETTURA_LENTA` A → A0 → A, in due finestre, l'ultimo
dice il nome finale); F5 che riconta una sottocartella, anche coi gruppi per Dimensione; gli
avvisi di Nuovo file e Nuova cartella in `C:\Windows` e della rinomina di un file tenuto aperto;
annulla e ripeti della creazione da un'altra cartella, anche "nel Cestino perché non era vuota".
Restano:
- [ ] Copia di due file in una cartella, uno più grande del Cestino, poi Ctrl+Z confermando
      l'eliminazione definitiva: "Annullata la copia: 2 elementi eliminati, 1 nel Cestino";
- [ ] con l'ordine per Dimensione (dal più grande) in una cartella con sottocartelle già contate,
      F5: le cartelle restano al loro posto con i totali di prima, che poi si aggiornano (Claude,
      4/12: l'ordine finale è giusto, ma lo stato intermedio dura meno di quanto lo strumento
      riesce a guardare);
- [ ] (Zyruel) con `build\z-f.exe`, due clic veloci su "[z]f al posto di Explorer": il secondo dà
      "Modifica del registro in corso" (nella build di prova l'interruttore non scrive il registro);
      con le opzioni aperte in due finestre, il clic in una sposta l'interruttore anche nell'altra,
      e l'avviso dell'esito compare solo nella prima.

## Una finestra è un thread: correzioni del controllo (z-f-dev, dicembre 2026)

Prompt 038 (ARCHITETTURA, "Stato della finestra"). Provate da Claude con script il 4/12:
impostazioni e tema tra due finestre, finestra nuova con il testo appena cambiato, thread del menu
della shell finiti alla chiusura, timer dei tentativi di profili.txt passato a un'altra finestra,
20 aperture e chiusure. Provate da Claude a schermo il 4/12 sera (due finestre dello stesso
processo, con Ctrl+N): C:\Windows contato nella seconda, chiusa a metà, e nella prima il conto di
C:\ riparte e finisce; profili.txt tenuto aperto in esclusiva, "Lavoro" salvato di nuovo nella
prima e aperto dalla seconda: "Impossibile aprire il profilo Lavoro in una nuova finestra:
profili.txt non è ancora salvato, riprova", e dopo lo sblocco il file scritto. Il menu delle colonne
aperto nella prima mentre la seconda nasconde una colonna non si dà con mouse e tastiera: il menu
della prima si chiude già quando la prima perde il primo piano. Restano:
- [ ] (Zyruel) tema "Come Windows" con due o tre finestre aperte, cambiando chiaro/scuro in
      Windows: tutte cambiano, nessun fondo sbagliato in un ridimensionamento (le impostazioni di
      Windows);
- [ ] (Zyruel) una finestra nuova che non parte (difficile da provocare: troppi oggetti grafici,
      driver in errore): l'avviso compare nella finestra da cui la si è chiesta.

## Valori per finestra, code che consegnano alla finestra giusta (z-f-dev, dicembre 2026)

Prompt 033 (ARCHITETTURA, "Stato della finestra"). Con una finestra non deve cambiare niente.
Compilato senza avvisi con MSVC (di prova e normale) e zig il 3/12; provato senza schermo: 50
avvii confrontati con la build di prima (`prove\avvio-confronto.sh`), memoria uguale. Le prove a
schermo non sono state fatte (accesso allo schermo non dato). Ogni voce: niente "fuori finestra"
nel registro. Provate da Claude a schermo il 4/12 sera, registro senza "fuori finestra": Icone
grandi in 2.830 immagini (PagGiù ×25, Fine, PagSu ×40: le miniature arrivano), anteprima in Icone
cambiando voce in fretta (immagini e cartelle), colonna Dimensione e Destinazione, tooltip di una
cartella, Shift+F10 con un clic subito dopo (il menu non compare) e poi normale, zip (copia fuori,
due copie di fila: incollato solo l'ultimo; trascinamento di una cartella), profilo creato,
osservatore, percorso di rete che non risponde nella barra laterale. Restano:
- [ ] (Zyruel) "[z]f al posto di Explorer" (solo avviso): il classificatore di Claude Code ha
      fermato il clic sull'interruttore.

## Stato della finestra thread_local (z-f-dev, dicembre 2026)

Prompt 032 (ARCHITETTURA, "Stato della finestra"). Compilato senza avvisi con MSVC (build di
prova) e zig (di prova e normale) il 3/12; provato senza schermo: avvio, icone, barra laterale,
passaggio alla GPU e 120 frame (`prove\avvio-confronto.sh`, 30 avvii); il controllo scatta
davvero con un thread che usa `A` (copia di prova: "fuori finestra: A" nel registro, messaggio).
Ogni voce: il registro non deve avere "fuori finestra", e z-f-dev non deve chiudersi da solo.
Provate da Claude a schermo il 4/12 sera, registro senza "fuori finestra" e nessuna chiusura:
anteprima di immagine, testo, Markdown e cartella, miniature in Icone grandi; tooltip di un file e
di una cartella, colonna Destinazione; menu nostro e della shell, rinomina, Copia e Incolla, due
Ctrl+Z; trascinamento sul preferito di una cartella ("Spostato in tb") e da un'altra finestra; "Vai
a", Cartella delle impostazioni (si apre in una scheda), profilo creato; zip, un file copiato fuori;
osservatore nella lista e nell'anteprima di una cartella. Restano:
- [ ] (Zyruel) la build MSVC normale (`build.bat`, scrive `build\z-f.exe`: la si fa quando Zyruel
      lo dice) compila senza avvisi;
- [ ] (Zyruel) "[z]f al posto di Explorer" nelle opzioni (nella build di prova solo l'avviso: il
      classificatore di Claude Code ha fermato il clic);
- [ ] (Zyruel) uno zip: aprire un file dentro (porta davanti l'app del file, che lo strumento non
      può chiudere);
- [ ] (Zyruel) un dialogo Apri di un altro programma che salta nella cartella di z-f-dev;

## Nuova cartella e Nuovo file nel menu (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 3/12 (DESIGN, "Menu contestuale"). Provate da Claude a schermo
il 4/12 sera: i menu di file, cartella, sfondo, Questo PC e di un'unità; Nuovo file dal menu e con
Ctrl+Shift+F (scorciatoia mostrata), "Nuovo file (2).txt" la seconda volta, "Nuovo file"
selezionato senza ".txt"; Ctrl+Z dopo la rinomina ("Annullata la creazione di alfa.txt"), Ctrl+Y
(ricreato vuoto), scritto da fuori e Ctrl+Z ("è stato modificato dopo"); rinomina aperta,
un'altra app davanti e ritorno, Invio, poi i due Ctrl+Z; Esc, F2, i due Ctrl+Z; nell'anteprima di
una cartella (nasce lì); nello zip le due voci spente; niente di questi file nel Cestino.
Ctrl+Shift+F premuto di nuovo con la rinomina aperta non crea un secondo file (va alla casella):
voluto, deciso da Zyruel il 4/12 (DESIGN, "Menu contestuale"). Restano:
- [ ] (lavoro) Ctrl+Z dopo Nuovo file e rinomina su una condivisione di rete: nessuna finestra
      "eliminare definitivamente?";
- [ ] misura: tempo da Ctrl+Shift+F alla rinomina aperta (Nuova cartella: circa 60 ms, con una
      copia strumentata), da scrivere in ARCHITETTURA, "Misurato".

## Voci che tolgono qualcosa in fondo ai menu (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 3/12 (DESIGN, "Menu contestuale"). Provate da Claude a schermo
il 4/12 sera: menu di un file (anche nello zip, che finisce con "Sposta nel Cestino" spento), di un
preferito, di un percorso di rete; glifo di un preferito e di un percorso di rete che non
rispondono (`prove\rete-prova.sh`, tolti subito dopo): "Ricollega…", separatore, "Togli dai
preferiti"/"Elimina percorso di rete", menu sotto la riga. Resta:
- [ ] (lavoro) su un'unità di rete "Disconnetti" da solo tra separatori, prima di Proprietà, e
      nel menu del glifo.

## Osservatore dopo la lettura, cartella spostata due volte (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12 notte (ARCHITETTURA, "Cambiamenti tra la lettura e
l'osservatore"). Provati da Claude il 2/12 a 100% con `ZF_LETTURA_LENTA` (lettura allungata di
4–6 s): una cartella creata tra la lettura e l'osservatore compare (prima no), senza cambiamenti
nessuna ricarica in più; `A` rinominata entrando in `A\sub` porta a `A2\sub` e Indietro ad `A2`;
due rinomine nella stessa apertura portano ad `A4\sub`; A → A0 → A a lista ferma resta su `A`;
`prove\osservatore-prova.cpp` passa su NTFS. Restano:
- [ ] (lavoro) su una condivisione vera: `build\osservatore-prova.exe \\server\condivisione\cartella`
      (una cartella dove si può scrivere): "." e handle danno la stessa data e la cambiano; poi in
      z-f-dev aprire qualche cartella di rete e guardare in F12 "cambiamenti prima
      dell'osservatore": deve restare assente senza cambiamenti (se cresce a ogni apertura, la data
      della rete non coincide e costa una rilettura per apertura);
- [ ] (lavoro) in una cartella di rete, una rinomina che cambia solo le maiuscole fatta da [z]f mentre la
      stessa cartella si riapre (clic sul suo preferito): il nome nuovo compare;
- [ ] (Zyruel) una chiavetta FAT32 e una exFAT (serve infilarla): `build\osservatore-prova.exe` su una cartella della
      chiavetta, anche copiata con `robocopy /DCOPY:T` (su FAT "." è una voce scritta su disco con
      le date della creazione, l'handle legge quella nella cartella sopra: potrebbero non
      coincidere mai); poi in z-f-dev, aprendo cartelle lì, F12 senza "cambiamenti prima
      dell'osservatore". Se non coincidono: `dirTime` a 0 su quei file system.

## Dissolvenze leggere: menu, "Vai a", glifi (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12 sera (DESIGN §5, "Dissolvenze leggere"). Provati da
Claude il 2/12 a 100%, leggendo i pixel dello schermo ogni ~5 ms mentre il mouse o un tasto veri
cambiavano la voce (uno script dello scratchpad con `SetCursorPos`/`keybd_event` e una `BitBlt`):
la voce del menu entra in ~60 ms e quella lasciata esce in ~200 ms; il fondo di salva nella
tendina dei profili entra in ~70 ms, e da salva a elimina uno esce mentre l'altro entra; il fondo
del cestino di un preferito entra passando dalla voce al cestino; "Togli?" tiene il fondo pieno col
mouse sul nome, Esc lo toglie; in "Vai a", con la voce attiva sulla quarta riga, una lettera
scritta lascia la prima voce accesa subito e nessun fondo sulla quarta; F12: preparazione del
frame 0,20 ms, peggiore 0,34; a riposo 16 ms di CPU in 3 s. Restano:
- [ ] un'altra finestra che cambia i profili a tendina aperta, col mouse su "Crea profilo…": la
      voce resta accesa e nessun fondo su un altro profilo. (Claude, 3/12: i profili si rileggono
      all'apertura della tendina e la rilettura arriva in pochi ms, prima che lo strumento porti il
      mouse su una voce; aperta con Ctrl+Shift+P col mouse fermo dove stava "Crea profilo…" e un
      profilo aggiunto a `profili.txt` da Bash, la voce attiva è la prima, il profilo nuovo compare
      e quello sotto il mouse non ha fondo. Serve una build che ritardi la rilettura.)
- [ ] (Zyruel) a 175%, a occhio: le dissolvenze si notano appena e non rallentano niente.

## Tooltip sopra F12, una lettura in meno cambiando cartella (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12 sera. Provati a schermo da Claude, a 100%: il tooltip non
compare col mouse sopra F12 su una voce della lista, e uno già aperto si chiude entrando nel
pannello; un file creato da fuori e, 15 ms dopo, il clic (`prove\clic.py`) su un preferito di
un'altra cartella: F12 conta la notifica e nessuna ricarica. Restano:
- [ ] il mouse fermo sopra F12 su una scheda: niente tooltip. (Claude, 3/12: sopra una voce della
      barra laterale coperta da F12 nessun tooltip, fuori sì; F12 sta nella zona della lista e non
      copre le schede neanche con la finestra di 984 × 672: forse non serve.)

## Avvisi durante un'apertura, copia nell'anteprima, cestino dei profili, cartella spostata durante un'apertura (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Provato a schermo da Claude il 2/12 notte (z-f-dev con
`prove\dev.bat`, cartella di prova con file finti, clic mandati per PID; registro con le sole voci
normali): preferito-file diventato cartella, clic e subito clic su un preferito-cartella: la
scheda resta nell'altra cartella e, arrivata quella, la barra dice "Il preferito diventa.txt ora è
una cartella: si apre con un altro clic"; doppio clic sul cestino dell'ultimo profilo col secondo
rilascio su "Crea profilo…": la casella del nome non si apre, e un clic normale su "Crea profilo…"
la apre ancora; due file da 3 GB copiati e incollati nell'anteprima di `lavoro` col filtro "txt"
dell'anteprima: "Copie create, la prima è grosso-1 (2).dat, nascosta dal filtro", senza "2
elementi copiati in lavoro"; cartella aperta `foto` rinominata da Bash in `foto-nuova` mentre si
apre un preferito di rete che non risponde (`\\192.0.2.1\prova`): durante l'attesa lista e titolo
restano su `foto`, all'errore "caricamento…" sparisce, la lista segue `foto-nuova` e il preferito
prende il glifo rosso; la stessa rinomina 6 ms dopo il clic su un preferito di `C:\Windows\WinSxS`
(che si apre): si arriva in WinSxS senza avvisi, e Indietro porta a `foto-nuova`. Dopo il
controllo (stessa sera): rinomina durante l'attesa, poi un'altra scheda e di nuovo questa: all'errore
la lista segue `foto-nuova` (la scheda in background, ferma su `foto` senza osservatore, sale a
`corr` con "La cartella è stata eliminata o spostata", come prima). Restano:

- [ ] (Zyruel) Ctrl+trascina di un file dell'anteprima col filtro dell'anteprima che nasconde la
      copia: "Copia creata: … (2)…, nascosta dal filtro" (lo strumento non tiene Ctrl durante un
      trascinamento). (Claude, 4/12 notte: un file trascinato da un'altra finestra e rilasciato
      sullo spazio vuoto dell'anteprima di `lavoro` arriva lì, selezionato, senza "Spostato in …".)

## Cartella che non si apre, "Ricollega…" durante l'apertura, tag XML lunghi (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato (Zyruel lontano dal PC, niente schermo):

- [ ] (lavoro) Clic su un preferito di rete che resta appeso, poi "Ricollega…" sulla sua unità o sul suo
      percorso di rete che riesce prima della fine: la cartella si apre (non solo "ricollegata").
      Se intanto il caricamento è fallito e si è rimasti nella cartella di prima: si apre lo
      stesso. Se è riuscito, o si è cliccata un'altra cartella: solo l'avviso, come prima (e la
      cartella non entra due volte in Indietro). (Serve una condivisione che torna: `192.0.2.1`
      non risponde mai.)
- [ ] Nuova cartella su una condivisione (`\\localhost\C$`) e clic sul preferito spento
      (`prove/rete-prova.sh crea`) **arrivato prima che la rinomina si apra**: all'errore si resta
      nella cartella e la rinomina della cartella nuova si apre. In locale la rinomina si apre circa
      60 ms dopo Ctrl+Shift+N: a mano e con lo strumento dello schermo il clic arriva dopo, e allora
      conferma la rinomina (DESIGN §7, "Il clic altrove la conferma") e si resta sulla cartella
      nuova, selezionata, senza rinomina: è ciò che si è visto il 2/12, corretto. Serve
      Ctrl+Shift+N col clic mandati insieme (`prove\clic.py`, in `docs/da-sistemare.md`). (Passato
      in locale, Claude, 2/12, in una copia strumentata con Nuova cartella e clic mandati per PID:
      all'errore, 36 s dopo, la cartella si rilegge e la rinomina si apre sulla cartella nuova; il
      file creato da Bash durante l'attesa si vede all'errore; il cambio di scheda durante l'attesa.)

## Rettangolo e cartella cambiata, una lettura sola dopo le operazioni (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato (sessione senza schermo):

- [ ] (Zyruel) Rettangolo: in una cartella di prova (`prove/cartella.sh`), tasto premuto sullo spazio vuoto
      senza muovere, Alt+↑ due volte, poi si trascina: nessun rettangolo e la selezione della
      cartella arrivata non cambia. (Per Zyruel: lo strumento dello schermo non manda tasti col
      tasto del mouse premuto.)
- [ ] (Zyruel) Destinazione di un collegamento: premuto sulla destinazione, Alt+↑ due volte, rilascio:
      non si apre niente. (Per Zyruel: tasti col tasto del mouse premuto.)
- [ ] (lavoro) Le stesse operazioni su una cartella di rete vera: il cursore va sulla voce come
      prima. (Claude, 2/12 e 3/12, nell'anteprima di una cartella su `\\localhost\C$`: Nuova
      cartella apre la rinomina, il cursore va sulla copia "nome (2)" e sul file rinominato;
      l'eliminazione lì è definitiva, quindi Annulla non c'entra. Nell'anteprima locale, 3/12,
      passate tutte e quattro, Annulla compreso.)
- [ ] Nuova cartella e subito un clic su un'altra cartella, arrivato prima che la rinomina si apra
      (circa 60 ms in locale: vedi "Cartella che non si apre…"): la rinomina non compare per un
      istante nella lista che si lascia. (Lo screenshot arriva a cambio finito: serve una cattura
      veloce, come `prove\rotella-cattura.ps1`.)

## Percorsi di rete verso una cartella, "Ricollega…" e preferiti-file (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato (sessione senza schermo):

- [ ] (lavoro) Con una condivisione vera spenta e un preferito-file lì dentro: clic sul preferito, poi
      "Ricollega…" sull'unità (o sul percorso di rete) mentre il clic aspetta, server riacceso: il
      file si apre una volta, senza glifo (e la scheda va nell'unità o nel percorso di rete, se
      intanto non ci si è spostati: è l'esito di "Ricollega…" su una cartella).
- [ ] (lavoro) Come sopra con un preferito-file scritto con la lettera (`G:\doc.txt`) e "Ricollega…" su un
      percorso di rete verso la stessa condivisione di G:: il file si apre una volta.
- [ ] (lavoro) Stessa condivisione: "Ricollega…" sul preferito-file, e un clic sul preferito mentre
      ricollega che apre il file prima che "Ricollega…" finisca: il file si apre una volta sola.

## Finestre nuove, profili in attesa, Alt+Spazio nel registro (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Provato da Claude il 2/12 senza toccare mouse e
tastiera: Alt+Spazio (`WM_SYSCHAR` mandato alla finestra) e tasto destro sulla barra del titolo
(`WM_NCRBUTTONUP`) aprono il menu della finestra (finestra `#32768` visibile), che resta aperto
3 s: la build di prima registrava "messaggio lento 0x0106" di 3009 ms, questa niente in tutti e
due i casi. Non provato:

- [ ] Due profili in attesa di `profili.txt` (solo con una build di prova che ritarda la scrittura,
      per esempio uno `Sleep` di qualche secondo in `profilesMake`: un file bloccato non basta,
      perché dopo circa 80 ms il salvataggio fallisce e da lì ogni apertura dà subito il suo
      avviso): con "Un profilo si apre: In una finestra nuova", salvare A, aprirlo, salvare B,
      aprirlo, entro il ritardo: a scrittura finita si aprono due finestre, ognuna col suo profilo;
      A aperto due volte dà due finestre. Con lo stesso ritardo e il file poi bloccato (il
      salvataggio fallisce): un avviso solo, "Impossibile aprire i profili A e B in finestre
      nuove…", nessuna finestra.

## Issue #13 e #14: unità in Questo PC, caselle col mouse (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Non provato a schermo:

- [ ] Ricerca delle opzioni, rinomina in Elenco, Icone e nell'anteprima di una cartella: sopra la
      casella il cursore per scrivere. (La forma del cursore non si vede negli screenshot, a
      Zyruel. Claude, 2/12 e 3/12: in Dettagli, Elenco, Icone, nell'anteprima di una cartella e
      nella ricerca delle opzioni il clic tra le lettere, Maiusc+clic, il trascinamento anche fuori
      dalla casella e il doppio clic sulla parola, e dopo il clic si scrive ancora.)
- [ ] Questo PC senza unità di rete né percorsi di rete: niente colonna Destinazione. (Sul PC di
      Zyruel c'è sempre un percorso di rete vero. Claude, 2/12: nascosta dal menu delle
      colonne non compare neanche con le unità di rete.)
- [ ] Questo PC all'avvio (prima che la barra laterale legga le etichette): le lettere, poi i nomi
      e le destinazioni delle unità di rete (il posto della colonna c'è da subito). (Troppo veloce
      per gli screenshot: serve una cattura veloce.)
- [ ] Questo PC con un nome di unità lungo e la colonna Nome stretta (o Elenco): " (G:)" resta
      dopo "…", come nella barra laterale. (Claude, 3/12: sul PC di casa i nomi, "Disco locale
      (C:)" il più lungo, entrano nella larghezza minima di Nome, 160 px, e in Elenco: serve
      un'unità di rete col nome lungo, al lavoro.)
- [ ] Trascinando una selezione in una casella, Alt+Tab: la selezione resta com'è e, tornati, il
      mouse non seleziona più senza tasto premuto. (Per Zyruel: tasti col tasto del mouse premuto.)

## Preferiti-file, avvisi e anello: prompt 018 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC il 2/12. Provato a schermo da Claude il 2/12 sera (build di
d247629): trascinati sui preferiti file e cartella, coi file cancellati da Bash col tasto del mouse
ancora premuto, i tre avvisi arrivano in rosso ("resta fuori file-10.txt…", "… (e altri 1)",
"Impossibile aggiungere ai preferiti file-13.txt: … (e altri 1)" con due file spariti su due).
Restano:

- [ ] Due preferiti-file su una rete spenta (`\\192.0.2.1\…`) cliccati a 100 ms l'uno dall'altro:
      all'esito ognuno finisce il suo giro. (Claude, 3/12, coi clic veri di `prove\clic.py` a circa
      120 ms e catture della colonna dei glifi ogni 30 ms: l'anello del primo entra circa 200 ms
      dopo il suo clic, quello del secondo circa 200 ms dopo il suo, e dopo 25 s tutti e due col
      glifo rosso. Il giro finito all'esito chiede catture veloci al momento dell'errore.)
- [ ] Clic su un preferito-file su una condivisione spenta durante "Ricollega…" riuscito: il file
      si apre (serve una condivisione vera che si spegne e si riaccende).

## Profili e barra del titolo: prompt 017 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC e con zig il 2/12. Provato da Claude il 2/12 senza toccare mouse e
tastiera: `z-f-dev --profilo=Prova017` (lettura riprovata ora in `profilesReadRetry`) apre le due
schede del profilo con quella attiva giusta, registro pulito. Non provato a schermo (Zyruel fuori
casa):

- [ ] Barra del titolo con una finestra sempre in primo piano sopra (Gestione attività con "Sempre
      in primo piano"): chiudere due schede con la ×, poi portare il mouse sulla finestra che copre
      la barra: le schede tornano alla loro larghezza; sulla barra libera restano ferme come prima.

## Correzioni prima della 1.0.0-beta.11 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC (`build.bat dev`) il 2/12. Provato a schermo da Claude il 2/12
(z-f-dev con `prove\dev.bat`, cartella di prova con file finti): il tooltip resta e si aggiorna se
una ricarica lascia la stessa voce sotto il mouse, si chiude se ne porta un'altra; un profilo
aggiunto a `profili.txt` da fuori con la casella del nome aperta resta dopo Invio; con il file
bloccato da un altro processo la tendina tiene i profili, e un profilo salvato intanto resta in
memoria e arriva nel file col salvataggio dopo lo sblocco, o da solo col tentativo a tempo
(`PROFILE_RETRY`: sbloccato alle 01:18:09, scritto alle 01:18:12). Restano:

- [ ] Preferito-file su una rete spenta, clic, poi "Ricollega…" riuscito prima che il primo clic
      finisca l'attesa: il file si apre una volta sola, e quando il primo clic finisce non torna
      il glifo rosso né un avviso d'errore (serve una condivisione vera che si spegne e si riaccende).
- [ ] Due finestre di [z]f vere che salvano profili diversi una dopo l'altra, senza riaprire la
      tendina: nel file ci sono tutti e due.

## Preferito-file con la rete caduta; avviso della copia nascosta: prompt 015 (z-f-dev, dicembre 2026)

Compilato senza avvisi con MSVC (`build.bat dev`) l'1/12. Provato a schermo da Claude l'1/12 sera
(z-f-dev con `prove\dev.bat`, cartella di prova con file finti, un preferito-file finto su
`\\192.0.2.1\prova`, che non risponde; registro con le sole voci normali):

- [ ] Il primo clic sulla finestra appena avviata (non ancora attiva), con `animazioni=0`, su una
      voce col glifo: non ha aperto niente, il secondo sì; non capito se il primo clic arriva.
      (Claude, 4/12 notte, preferito-file su `\\192.0.2.1`, glifo rosso, un'altra z-f-dev attiva:
      una volta su tre il primo clic sul nome non ha fatto partire l'anello, il secondo sì, nella
      prima finestra appena avviata; le altre due, una appena avviata e una già usata, l'anello è
      partito al primo clic. Un preferito-cartella si apre al primo clic. Da capire quando.)
- [ ] Un preferito-file locale che si apre subito: nessun anello (non provato per non aprire app
      sul PC; dipende da `LOADING_AFTER`, 150 ms).

## Sei correzioni dalle prove dell'1/12 (z-f-dev, dicembre 2026)

Le sei voci sono state tolte da `docs/da-sistemare.md`; resta lì un punto venuto dal controllo
(F12 con l'anteprima in basso). Punto di partenza del rettangolo dopo una ricarica e rimappatura
per nome in un posto solo: prompt 016, provati da Claude in Dettagli, in Elenco, in Icone (da una
voce) e nell'anteprima di una cartella (Dettagli, in basso), con un file nuovo in cima durante il
trascinamento, e in Dettagli per Dimensione con un totale di cartella arrivato a metà. Prove con
due finestre di `prove\dev.bat` e file finti. Con la build finale (0cb09d3) Claude ha ripetuto il
rettangolo da file-30 in Dettagli con un file nuovo in cima (2/12): l'inizio resta su file-30; la
misura della ricarica in WinSxS è in `docs/ARCHITETTURA.md` ("Selezione col rettangolo").
Provate da Claude il 2/12 sulla build finale anche: il tooltip dopo Alt+Tab verso una seconda
z-f-dev sopra il mouse (spostata poi senza attivarla: la prima, inattiva col mouse sopra, non lo
rimette); F12 con gruppi per Tipo, filtro "file" e tre .lnk a 984 × 672 (due colonne), 1984 × 1382
(una colonna) e 404 × 664 (si perdono le ultime righe); Ctrl+rotellina con `rotella.py` e finestra
ridimensionata con `SetWindowPos` col tasto del mouse premuto, poi un file nuovo in cima (l'inizio
resta su file-30, anche quando in Elenco passa in un'altra colonna); rettangolo dallo spazio vuoto
in Icone sotto file-20, che con un file nuovo va a capo a sinistra (il punto scende di una riga,
file-20 resta fuori); rinomina aperta su file-20 con un file nuovo in cima (la casella scende con
lei, col testo).

- [ ] F12 a 175%.
- [ ] Shift tenuto premuto (non solo premuto e lasciato) col menu aperto: a Zyruel, lo strumento
      non ripete i tasti.
- [ ] Rettangolo e ricarica con Ctrl e con Shift, Esc durante il rettangolo, Esc col tasto ancora
      premuto: a Zyruel (lo strumento non preme tasti col mouse giù).
- [ ] "frame lento (CPU)" 25,3 ms al primo frame aprendo WinSxS con `prove\dev.bat` (1/12, 23:56):
      su WARP, prima di qualsiasi ricarica; capire se è normale per 30.000 voci. Il 2/12 WinSxS
      aperta due volte (00:12 e 00:13) senza questa voce. Il 2/12 pomeriggio, aprendo WinSxS (anche
      ridotta a icona) e una cartella di prova da 30.000 file: "messaggio lento 0x8002" 28,7–41,3 ms
      in 4 aperture su 5, cioè `WM_APP_GPU` (il passaggio WARP → GPU, `onGpuReady`, col primo frame
      sulla GPU). Non viene dalla ricarica (`remapByName`, corretta lo stesso giorno).
- [ ] "frame lento (CPU)" 67,1 ms (2/12, 00:22:02) ridimensionando con `SetWindowPos` la finestra
      di prova da 404 × 664 a 984 × 672, con F12 aperto, gruppi per Tipo e filtro: `WM_SIZE` disegna
      subito; da capire cosa costa in quel frame. Il primo ridimensionamento di un'altra finestra
      (00:17:40) ha dato "Present lento" 28,6 ms: forse il primo Present dopo `ResizeBuffers`
      (deduzione).
- [ ] Menu di una colonna → "Raggruppa per…" → Tipo: una volta (2/12) il clic non ha raggruppato;
      rifatto subito dopo, e poi con Data modifica, ha raggruppato al primo clic. Non riprodotto
      (anche Claude, 2/12 sera: due volte di fila, al primo clic; 4/12 notte: tre volte su tre,
      alternando con "Nessun gruppo").

## Profili: prompt 013 (z-f-dev, novembre 2026)

Prove in z-f-dev con `prove\dev.bat`, in una cartella di prova con file finti; un `profili.txt`
scritto a mano in `%APPDATA%\z-f-dev` basta per le prove senza schermo.

- [ ] Un cambio di scala (finestra trascinata su un monitor con un'altra scala) con la tenuta
      attiva: tornando, schede e nome alla loro larghezza. Non provato: serve il secondo monitor.
- [ ] La manina sopra i glifi: gli screenshot non mostrano il cursore.
- [ ] Le schede inattive di un profilo lette solo quando le si apre: non guardato.

## File tra i preferiti: prompt 012 (z-f-dev, novembre 2026)

Cartella di prova: testi, uno zip, un .exe (copia di una build vecchia), un .lnk, un file e una
cartella nascosti e un .bat che scrive una riga in un file a ogni apertura (per contarle).

- [ ] La freccia del .lnk tra i preferiti: lo zoom dello schermo non ingrandisce abbastanza.
- [ ] Le icone dei preferiti-file dal primo frame (senza vedere prima quella del tipo): troppo
      veloce per uno screenshot.
- [ ] La pagina dell'aggiornamento e Proprietà di Questo PC (ora da `shellOpenStart`): non
      provate, avrebbero aperto pagine nel browser e nelle Impostazioni di Zyruel.
- [ ] (Zyruel) Clic su un preferito-file col glifo rosso, due clic mentre aspetta e la rete che
      torna: si apre una volta sola (serve una condivisione che si riaccende). (Claude, 4/12 notte,
      `\\192.0.2.1\prova\doc.txt`: l'anello nella colonna del glifo per tutta l'attesa, circa 35 s,
      col cestino alla sua sinistra col mouse sopra, poi torna il glifo rosso; il secondo clic
      durante l'attesa non cambia niente; con `animazioni=0` l'anello c'è durante l'attesa e
      sparisce all'esito.)
- [ ] Un preferito-file su un'unità di rete spenta: glifo rosso; "Ricollega…" riuscito apre il
      file con la sua app (serve una rete, Zyruel).

## Backspace e copia nella stessa cartella: prompt 011 (z-f-dev, novembre 2026)

Cartella di prova con file finti (`relazione.docx`, `note (5).txt`, `.gitignore`, `cartella`).

Da provare (lo strumento dello schermo non tiene Ctrl durante un trascinamento):
- [ ] Trascinamento con Ctrl di un file nella sua stessa cartella (e col tasto destro, "Copia
      qui"): "nome (2)" come con Incolla.
- [ ] Su una condivisione di rete: copia nella stessa cartella e Ctrl+Z; con molti file, il tempo
      di F12 "nomi liberi" (una lettura della cartella prima della finestra di avanzamento).
- [ ] La stessa cartella aperta da un'unità mappata e copiata da Esplora file col percorso UNC (o
      il contrario): i due percorsi non si riconoscono uguali e torna la finestra di Windows
      "origine e destinazione coincidono" (non corretto: proposta di Claude dopo il controllo del
      30/11, da decidere con Zyruel se succede davvero).

## Misure del tema, di "Ricollega…" e della copia: prompt 010 (z-f-dev, novembre 2026)

Le righe nuove di F12 ("tema prima della finestra", "tema: ultima applicazione", "Ricollega (dal
clic, thread)", "anteprima: copia del testo") e le misure sono in `docs/ARCHITETTURA.md`. Il tema
all'avvio si prova con `prove\tema-avvio.cpp`.

Da provare:
- [ ] Il tema all'avvio con gli effetti di animazione di Windows spenti (Impostazioni ›
      Accessibilità › Effetti visivi): `tema=chiaro` in `%APPDATA%\z-f-dev\impostazioni.txt` e
      Windows in scuro (o il contrario), `build\tema-avvio.exe`. La finestra compare scura per 1–2
      frame prima del chiaro? Se sì, la correzione è in `docs/idee.md`.
- [ ] Un cambio vero del tema di Windows (Personalizzazione › Colori) con "Come Windows" e F12
      aperto: [z]f segue senza riavvio, "tema: ultima applicazione" (cambiato) intorno a 0,1 ms,
      come dalle opzioni, e nel registro nessun "messaggio lento"; con Scuro o Chiaro scelti a
      mano non cambia. (Provata il 30/11 solo con la notifica mandata alla finestra di prova.)
- [ ] "Ricollega…" riuscito su una condivisione vera che torna raggiungibile: F12 "Ricollega (dal
      clic, thread)" con codice 0, e quanto costa l'esito sul thread UI (`sideLoad`, `navigate`).

## Anteprima, Markdown e tastiera: prompt 008 (z-f-dev, novembre 2026)

File di prova: `python -I prove\formattata-prova.py <cartella>`; il tokenizer di
`prove\formattata-tokenizer.py` (`--righe`) confronta la build di prima e quella di dopo. I numeri
sono quelli del resoconto della revisione.

Da provare:
- [ ] `md_blocchi.md`, col margine in fondo a un codice (o lo spazio sotto una tabella larga, col
      mouse sopra) proprio al bordo alto: il fondo del codice e la barra si vedono (n. 10). Non
      riuscita il 30/11: la rotellina scorre di una riga di testo alla volta e lì i blocchi sono
      allineati alle righe, quindi il margine (14 px a 175%) non cade mai al bordo; forse
      trascinando la barra di scorrimento o cambiando la dimensione del testo. Non riuscita
      nemmeno l'1/12: con la finestra ingrandita e l'anteprima a destra lo strumento non prende la
      barra di scorrimento al bordo dello schermo (tre tentativi, ogni volta parte una selezione
      del testo); da riprovare con la finestra non ingrandita;
- [ ] l'hover della n. 16 in dissolvenza (entrando e uscendo da un quadratino: troppo breve per uno
      screenshot), e nella barra laterale col mouse fermo sul glifo di una voce non raggiungibile
      (o sul cestino di un preferito) mentre la barra scorre: con pochi preferiti non scorre;
- [ ] `md_tabelle_larghe_252k.md`: trascinando la selezione oltre il bordo basso col mouse fermo,
      la barra della tabella che arriva sotto il mouse compare (n. 17). Il 30/11 la selezione
      scorreva, ma la barra sta sotto la griglia e restava fuori dalla vista;
- [ ] Alt+trascina (crea un collegamento) dopo la correzione di Alt: non provato, lo strumento non
      tiene un tasto durante un trascinamento; il cambio tocca solo il rilascio di Alt da solo
      (deduzione).

## Scorciatoie della revisione prima della 1.0.0-beta.10 (z-f-dev, novembre 2026)

Non provate a schermo. In Opzioni, Scorciatoie, sezione Vista (n. 31 di `docs/da-sistemare.md`,
ora tolto):
- [ ] (Zyruel) le descrizioni nuove a 175% (il monitor di Zyruel): se sono troncate, il
      tooltip ha il testo intero. (Claude, 4/12 notte, a 100%: triplo clic "nel Markdown letto: il
      paragrafo", il quadratino del JSON o XML, Ctrl+C · Ctrl+A "quando ha la tastiera" e
      "Rotellina di lato · Shift+rotellina" troncate, col testo intero e i tasti nel tooltip;
      "rotellina" nella ricerca trova anche la riga nuova.)

## Correzioni della revisione prima della 1.0.0-beta.10 (z-f-dev, novembre 2026)

I numeri sono quelli del resoconto della revisione; file di prova da `formattata-prova.py`.

Da provare:
- [ ] una cartella di rete aperta e la rete che cade (server spento, cavo staccato): la lista
      resta, niente "La cartella è stata eliminata o spostata", la voce di rete prende il glifo;
      con la rete tornata F5 rilegge e il glifo sparisce (n. 7);
- [ ] una condivisione tolta dal server: Windows dà 67 o un altro codice? (staccato dalla voce
      sopra l'1/12: serve un server con una condivisione da togliere);
- [ ] (Zyruel) l'atlante dei glifi a 175% con i Markdown grandi (n. 4: le misure del 29/11 e del
      4/12 sono a 100%; serve il monitor a 175%, F12 dice "icone 28 px");
- [ ] "Anteprima formattata" cambiata mentre un file lento si carica (da una condivisione o da un
      disco lento): arriva col formato nuovo (n. 6);
- [ ] doppio clic sul glifo di un'unità di rete in fondo alla finestra: l'unità resta collegata
      (n. 2, provato solo con un preferito);

## Tabelle del Markdown che scorrono di lato (z-f-dev, novembre 2026)

File di prova: `md_tabelle.md` e `md_tabelle_larghe_252k.md` di `formattata-prova.py` (prompt 007);
Maiusc+rotellina con `prove\rotella.py <pid> 1 maiusc x y`. Misure in `ARCHITETTURA.md`.

Da provare:
- [ ] Zyruel: l'aspetto di barra e ombra a 175% (spessore, larghezza dell'ombra, dissolvenza);
- [ ] un touchpad: lo scorrimento di lato con due dita (frazioni di scatto) e il ritorno della
      rotellina verticale;

## Tabelle nel Markdown letto (z-f-dev, novembre 2026)

File di prova: `md_tabelle.md` e `md_tabelle_252k.md` di `formattata-prova.py`. Misure in
`ARCHITETTURA.md`.

Da provare:
- [ ] Zyruel: l'aspetto (bordi, righe alterne, margini delle celle) e i dettagli presi da GitHub
      che DESIGN.md segna "da confermare" (intestazione centrata, testo a metà della riga, copia
      con le tabulazioni);
- [ ] una tabella copiata e incollata in LibreOffice Calc: ogni cella nella sua;

## Correzioni di da-sistemare prima della 1.0.0-beta.10 (z-f-dev, novembre 2026)

Da provare:
- [ ] tenendo premuti Maiusc+F10 il menu si apre una volta sola, non a ogni ripetizione del tasto.
      L'1/12 non provabile con lo strumento dello schermo: `hold_key` tiene il tasto ma Windows
      non manda le ripetizioni per i tasti simulati (X tenuta 2 s nel filtro scrive una X sola);
      il menu si è aperto una volta e il primo Esc l'ha chiuso, ma senza ripetizioni non dice
      niente. Serve la tastiera vera (Zyruel);
- [ ] compilazione incrociata da Linux col comando di `/prova` (sessione cloud): zero avvisi.

## Markdown letto nell'anteprima (z-f-dev, novembre 2026)

File di prova: `md_tutto.md`, `md_selezione.md` e `md_252k.md` di `prove\formattata-prova.py`.
Misure in `docs/ARCHITETTURA.md`, "Misurato, Markdown intero".

- [ ] tema chiaro: il fondo del codice ora è `#EEEEEE` (prima `#F5F5F5`, che non si vedeva): si
      vede bene, senza pesare?
- [ ] allargare e stringere il pannello con un `.md` aperto: il testo va a capo di nuovo, niente
      scatti (l'impaginazione è 1,06 ms sul file da 252 KB coi glifi già pronti, 2,4–2,7 la prima
      volta);
- [ ] con il monitor al 100% e con un altro carattere scelto nelle opzioni: titoli e codice
      allineati sulla linea di base;
- [ ] la selezione da vicino, a 175% (gli screenshot di Claude sono ridotti): il fondo allineato al
      testo nei titoli, nel codice in linea e nelle righe di altezze diverse; l'a capo largo uno
      spazio sulle righe vuote e sulle linee (tre quadratini a sinistra con `***`, `- - -`, `___`)
      ti va bene?
- [ ] la selezione nel tema chiaro, trascinando oltre il bordo alto e con l'anteprima in basso;
- [ ] incollare il testo copiato in un programma vero (Blocco note, Word): gli a capo CR LF.

## XML formattato nell'anteprima (z-f-dev, novembre 2026)

Prompt 003. Misure in `docs/ARCHITETTURA.md`, "Testo formattato".

- [ ] L'aspetto dei colori dell'XML a 175%, da vicino (gli screenshot di Claude sono ridotti).

## JSON formattato nell'anteprima (z-f-dev, novembre 2026)

Prompt 002. Misure in `docs/ARCHITETTURA.md`, "Testo formattato".

- [ ] L'aspetto del quadratino a 175%: dimensione, segno al centro, distanza dal testo.
- [ ] La manina sul quadratino.

## Selezionare e copiare il testo nell'anteprima (z-f-dev, novembre 2026)

Prompt 001.

- [ ] Il colore della selezione, con e senza la tastiera nell'anteprima, nei due temi (chiaro non
  guardato): si distingue dal testo e dal fondo?

## Voci di rete non raggiungibili nella barra laterale (z-f-dev, novembre 2026)

Preferiti finti per le prove: un server inesistente `\\192.0.2.1\prova` (il glifo arriva dopo
circa 40 s), `Q:\prova` (lettera che non c'è), `\\127.0.0.1\nonesiste` (67 in 2 ms). Da provare:
- [ ] a 175%: glifo allineato con il cestino e le frecce dei titoli, leggibile;
- [ ] una chiavetta tolta con un preferito sopra: il glifo compare appena Windows toglie la
      lettera, e sparisce rimettendola;
- [ ] "Vai a" o la barra del percorso verso una cartella su un server vero spento, con la barra
      laterale nascosta: l'avviso c'è (con un indirizzo che non risponde "Percorso di rete non
      trovato … (codice 53)"; con un server spento il codice può essere un altro).

Il glifo cliccabile:
- [ ] "Ricollega…" su un'unità di rete con la lettera e il server riacceso: la lettera torna (se
      Windows rifiuta la lettera, la sola condivisione: la lettera poi funziona?);
- [ ] "Disconnetti" dal glifo di un'unità di rete scollegata: la lettera sparisce.

Correzioni del prompt 009 (30/11). Per "Ricollega…" riuscito senza un server vero serve una copia
strumentata (ricollegamento finto di 4 s, rilettura della barra ritardata di 4 s). Da provare:
- [ ] "Disconnetti" spenta durante un'altra operazione di rete, su un'unità di rete vera;
- [ ] un server che torna mentre la barra rilegge le voci lente: aperta una cartella lì, il glifo
      non torna a fine giro;
- [ ] aperta una cartella su una condivisione, il glifo sparisce anche dai preferiti sulla stessa
      condivisione (G:\foto aprendo G:);
- [ ] un preferito su un'unità ottica o un lettore di schede vuoto: nessuna finestra "Nessun
      disco" (sul PC di prova non ce ne sono);
- [ ] "Elimina percorso di rete" con il Cestino disattivato su C:: la shell chiede l'eliminazione
      definitiva, poi l'avviso "Percorso di rete eliminato definitivamente" (non provato: andrebbero
      cambiate le impostazioni del Cestino).

## Tema chiaro, scuro e come Windows (z-f-dev, novembre 2026)

Il prompt 010 (36057fa) ha provato a schermo, a 175%, il tema dalle opzioni nei tre passaggi e
l'avvio con `tema=chiaro` e Windows in scuro (nessun lampo); il cambio vero in Windows è nella
sezione del prompt 010. Da provare a 100% e a 175%:

- [ ] **Avvio** con Windows in chiaro e in scuro, `tema` assente (Come Windows): il fondo che
      compare prima del primo frame è già del tema giusto; nessun lampo dell'altro tema.
- [ ] **Cornice**: bordo e ombra della finestra di Windows nel tema; pulsanti
      riduci/ingrandisci/chiudi.
- [ ] **Menu completo di Windows** (Shift+tasto destro o l'opzione) chiaro nel tema chiaro, scuro
      nello scuro, anche dopo un cambio di tema a finestra aperta.
- [ ] **Leggibilità nel chiaro**: testo ClearType scuro su chiaro (il glifo è fuso in modo lineare:
      può sembrare più sottile che nelle app di Windows), testo secondario (`C_DIM`) sulle voci
      selezionate, file nascosti (`C_FAINT`), hover su lista, barra laterale, schede, barre e menu
      (nero trasparente), selezione, rettangolo di selezione, barra d'uso delle unità, accento.

## Correzioni della revisione prima della 1.0.0-beta.9 (z-f-dev, novembre 2026)

Revisione e `/controllo` del ramo prima del rilascio (28/11), corretti in più sessioni.

**Filtro e gruppi che dipendono dai totali delle cartelle o dalle date.** Cartella di prova di
`colonne-prova.py`; la mezzanotte si prova senza interfaccia con una copia strumentata che la sposta
a 5 secondi. Da provare a schermo:
- [ ] un filtro "Oggi" o i gruppi per Data modifica lasciati aperti a cavallo della mezzanotte:
      dopo la mezzanotte i file di ieri sono in "Ieri" senza toccare niente; lo stesso dopo una
      sospensione del PC a cavallo della mezzanotte;

**Colonne, menu delle colonne e tooltip.** Da provare:
- [ ] colonna nascosta dalla scheda attiva mentre un'altra scheda è ordinata per lei: tornando
      su quella non si vede per un istante l'ordine di prima (provato a schermo, ma negli
      screenshot il lampo non si vede);

Con la finestra ingrandita, l'imbuto di Data modifica e di Dimensione spariva portandoci sopra il
mouse: non è [z]f, è la barra dello strumento dello schermo in alto a destra, che copre la finestra
(i movimenti lì non arrivano). Con la finestra più in basso l'imbuto si prende e si clicca.

**Opzioni, trascinamento fermo, Shift del Cestino.** Da provare:
- [ ] trascinamento da Esplora file (non da [z]f) fermo su una cartella della lista, con il filtro
      o i gruppi per Dimensione mentre si contano le cartelle: quando un totale cambia la vista,
      bordo e "Sposta in…" seguono la cartella che ora sta sotto il mouse, non l'indice di prima;
- [ ] lo stesso fermo su una scheda finché si apre: la destinazione resta la scheda, e spostando
      poi il mouse sulla lista si prendono le voci della scheda nuova;
- [ ] "Sposta nel Cestino" dal menu (tasto destro) con Shift premuto su una voce di Questo PC o
      prima che OLE sia pronto (subito dopo l'avvio): resta Cestino (o il messaggio della shell
      per il Cestino), non l'eliminazione definitiva. Shift+Canc resta definitivo.

**Collegamenti di rete, dialoghi e "al posto di Explorer" nella build di prova.** Strumenti:
`build\collegamenti-prova.exe --crea` (collegamenti di rete a sola IDList scritti a mano),
`dialoghi-prova ritorno`. Da provare:
- [ ] z-f.exe e z-f-dev aperte insieme, l'ultima usata z-f.exe: un dialogo Apri (Blocco note,
      Ctrl+O) va nella cartella di z-f.exe e salta una volta sola; poi si usa z-f-dev e si torna
      al dialogo: va nella cartella di z-f-dev, e z-f.exe non salta;
- [ ] lo stesso dopo aver chiuso la finestra di z-f.exe usata per ultima: salta la finestra di
      z-f.exe rimasta, se c'è, altrimenti z-f-dev;
- [ ] in z-f-dev, clic su "[z]f al posto di Explorer": solo l'avviso, l'interruttore non si
      muove e le cartelle continuano ad aprirsi come prima (da fare solo da Zyruel);
- [ ] un vero collegamento di rete a sola IDList, se ce n'è uno vecchio (fatto da Windows XP o 7,
      o copiato da un altro PC) con la condivisione spenta: colonna Destinazione e tooltip
      mostrano `\\server\condivisione\…`.

## Piccole correzioni di da-sistemare (z-f-dev, novembre 2026)

Cartella di prova: `python -I prove\colonne-prova.py <cartella>` (dal 27/11 i file grandi sono
sparsi davvero: prima `f.truncate()` li scriveva interi, 31 GB). Le fasi dello scorrimento morbido
si leggono con catture dei pixel veri (`prove\rotella-cattura.ps1`). Le voci:
- [ ] trascinando la barra di scorrimento della lista (e dell'anteprima), Alt+Tab: tornando, la
      lista non segue il mouse senza tasto. Claude, 1/12: non fatta, lo strumento dello schermo non
      manda tasti col tasto del mouse premuto (neanche in una chiamata a parte). Resta a Zyruel;
- [ ] a 175%, i tooltip delle righe Dimensione del testo (Scorciatoia Ctrl+/−, Predefinita
      Ctrl+0), Barra laterale (Ctrl+B), Anteprima (Alt+P), Posizione dell'anteprima (Alt+Shift+P)
      (a 100% provati da Claude l'1/12).

Seconda parte (28/11), provata da Claude solo a 100%. Da provare:
- [ ] le stesse etichette troncate a 175%. L'1/12 il monitor era a 100%: non fatta.
- [ ] l'atlante delle miniature con le due liste, a 175%. Il 2/12 sera Claude l'ha provato
      credendo di essere a 175%, ma il monitor era a 100%: tutte piene con l'anteprima larga metà
      finestra o in basso; con l'anteprima stretta al minimo quelle dell'anteprima restano vuote.
      Corretto il 4/12 con un atlante per l'anteprima (sezione "Indietro e Avanti con la voce,
      atlante dell'anteprima…"): da rifare a 175%, dove l'atlante dell'anteprima ha 64 posti da
      448 px (F12: 64 + 49 MB sulla GPU), anche con l'anteprima larga metà finestra in Icone grandi.

## Gruppi (z-f-dev, novembre 2026)

Terza fase delle colonne. Cartella di prova di `prove\colonne-prova.py`; misure su WinSxS in
`ARCHITETTURA.md`. Restano:
- [ ] a 175%: intestazioni (freccia nella colonna delle icone, nome nella colonna dei nomi) in
      tutte le viste, `GROUP_GAP` tra i gruppi, Elenco con la riga delle intestazioni;
- [ ] gruppi per Dimensione con "Dimensione delle cartelle" accesa, in una cartella con
      sottocartelle ancora da contare: le cartelle passano da "Cartelle" alla loro fascia mentre
      arrivano i totali (corretto: prima restavano in "Cartelle" fino a un'altra ricarica);
- [ ] rilascio di file trascinati da un'altra cartella sull'intestazione di un gruppo: vanno nella
      cartella aperta;
- [ ] anteprima di una cartella raggruppata: nell'anteprima niente gruppi;
- [ ] Dettagli con un gruppo chiuso e la barra di scorrimento trascinata fino in fondo: l'ultima
      intestazione si vede intera;
- [ ] clic su un'intestazione in una cartella che si ricarica di continuo (Download durante uno
      scaricamento, o un file scritto in un ciclo da uno script): il gruppo si chiude anche se tra
      pressione e rilascio arriva una ricarica (corretto: prima il clic si perdeva);
- [ ] il menu dei gruppi aperto col mouse da "Raggruppa per…" nel menu dell'intestazione (da
      tastiera provato).

## Filtro per colonna (z-f-dev, novembre 2026)

Seconda fase delle colonne. Cartella di prova: `python -I prove\colonne-prova.py <cartella>`
(estensioni, date in tutti i periodi, fasce di dimensione, attributi); misure in `ARCHITETTURA.md`.
Restano:
- [ ] a 175%: imbuto, fondo sotto il mouse e titolo con la freccia dell'ordinamento nelle colonne
      strette (il titolo finisce in "…" se non c'è posto), menu sotto l'intestazione;
- [ ] Dimensione con "Dimensione delle cartelle" accesa in una cartella con sottocartelle ancora
      da contare: "Cartelle" nel menu, poi le cartelle entrano nella loro fascia mentre arrivano i
      totali, senza che la lista scorra;
- [ ] dentro uno zip, il filtro di Dimensione con l'opzione "Dimensione delle cartelle" spenta.

## Colonne a scelta ed estensioni nascoste (z-f-dev, novembre 2026)

Prima fase delle colonne. Restano:
- [ ] a 175%, tutte le colonne visibili: niente titoli tagliati con le larghezze predefinite;
- [ ] trascinare i bordi di Attributi e di Dimensione con Attributi visibile (lo spazio tra i due
  testi resta, Esc rimette la larghezza);
- [ ] riavvio: colonne scelte, larghezze ed estensioni rilette da `impostazioni.txt`.

## Correzioni della revisione prima della 1.0.0-beta.8 (z-f-dev, novembre 2026)

Revisione e controllo del ramo prima del rilascio (27/11). Da provare in z-f-dev, in una cartella
di prova con file finti:
- [ ] anteprima di una cartella con un filtro, F2 su una voce e un nome che il filtro non trova:
  tolto il filtro, a un cambiamento nella cartella il cursore non salta su quella voce;
- [ ] lista e anteprima in Icone alla stessa misura, una cartella di .pdf nell'anteprima, poi ↓ su
  un file: le icone .pdf della lista compaiono senza muovere il mouse;

## Punti minori del controllo della 1.0.0-beta.7 (z-f-dev, novembre 2026)

Correttezza, velocità, testi e pulizia attorno all'anteprima di una cartella (`docs/da-sistemare.md`,
27/11). Da provare in una cartella di prova con file finti:
- [ ] Tab con l'anteprima aperta ma senza spazio (finestra stretta, o bassa con l'anteprima in
  basso): "La finestra è troppo stretta/bassa per l'anteprima", non "chiusa"; Alt+P nella
  finestra bassa con l'anteprima in basso: "troppo bassa";
- [ ] testo negli appunti, Ctrl+V con la tastiera nell'anteprima: l'avviso è rosso;
- [ ] tasto Aggiorna della tastiera (o il gesto del browser) con la tastiera nell'anteprima: si
  rilegge l'anteprima, non la lista;
- [ ] trascinamento della barra di scorrimento dell'anteprima mentre la cartella cambia voce (il
  cursore della lista si sposta da sé, per esempio per un'eliminazione da fuori): il mouse torna
  libero al rilascio;
- [ ] un file trascinato sopra l'anteprima di una cartella mentre l'anteprima sparisce: nessun
  bordo disegnato sopra la lista;
- [ ] lista e anteprima in Icone alla stessa misura, con file dello stesso tipo: passando
  l'anteprima a Dettagli le icone per tipo della lista arrivano tutte, senza scorrere.

## Pannello delle opzioni dalla revisione di design (z-f-dev, novembre 2026)

Fase 1 della revisione di design del 27/11, provata da Claude solo a 100%:
- [ ] **a 175%** (il monitor di Zyruel): le stesse cose, in particolare le spiegazioni a capo e i
  tooltip delle scorciatoie troncate (a 175% se ne troncano di più);

Fase 2 (testi), provata solo a 100%:
- [ ] a 175%: con le descrizioni più lunghe se ne troncano di più (tooltip col testo intero).

Fase 3 (finestra), provata solo a 100%:
- [ ] "Ctrl+D aggiunge" con i preferiti vuoti: si legge e non si sovrappone a Questo PC (non
      provato: si sarebbero dovuti togliere; con `prove\dev.bat` i dati sono quelli di z-f-dev);
- [ ] a 175%: le stesse cose, e quante lettere del nome di un'unità restano prima di "… (C:)".

## Correzioni del controllo prima della 1.0.0-beta.7 (z-f-dev, novembre 2026)

Otto correzioni dal `/controllo cambiati` prima del rilascio. Restano:
- [ ] **zip dentro uno zip** nell'anteprima: doppio clic su `interno.zip` mostrato dall'anteprima
  di `archivio.zip`: si estrae e si apre come dalla lista (prima: "Non è una cartella"). Non
  provato: aprirlo avvia il programma degli zip, che sul PC di Zyruel è [z]f;
- [ ] **trascinamento dall'anteprima** di una cartella che cambia (un download in corso): parte;
  prima si annullava a ogni rilettura;
- [ ] **cartella di rete nell'anteprima:** Ctrl+Z di uno spostamento da lì la rilegge e mette il
  cursore sul file tornato; Alt+trascina un file sull'anteprima (collegamento) e Shift+Canc con la
  tastiera nell'anteprima la rileggono;
- [ ] **miniature della lista** in Icone piccole al 20% con l'anteprima in Icone grandi: scorrendo
  con ↓ tra cartelle e file, le miniature della lista non lampeggiano.

## Correzioni della revisione del codice (z-f-dev, novembre 2026)

Sette correzioni dopo la revisione del ramo: atlante delle miniature, risincronizzazione delle due
liste in Icone, trascinamento dall'anteprima, rilettura dopo un'operazione, contatori col filtro,
avviso di Ctrl+V. Restano:
- [ ] trascinamento premuto nell'anteprima mentre arriva un'altra cartella (si sposta il cursore
  della lista con la tastiera e si preme subito su una voce della vecchia): non deve partire; non
  riprodotto (servono una cartella lenta e il tempo giusto);
- [ ] operazione in una cartella di rete mostrata dall'anteprima: si rilegge da sola (lì non c'è
  l'osservatore).

## Anteprima a destra o in basso (z-f-dev, novembre 2026)

Il pannello di anteprima ha un rettangolo suo (`prevX/Y/W/H`) e la barra di stato della lista
finisce a `footY`. Provato da Claude in z-f-dev, nella cartella di `prove\anteprima-prova.py`, a
175% e finestra piccola; poi il PC è stato preso da Zyruel e il resto è rimasto da fare.
- [ ] corretto ma non riprovato: il menu della vista della **lista** si apriva sotto il
  controllo, sopra l'anteprima (c'era posto); ora si apre sempre sopra;
- [ ] finestra bassa: l'anteprima sparisce (resta aperta) e torna allargandola; aprirla senza
  spazio: avviso "troppo bassa";
- [ ] Elenco nell'anteprima in basso con la barra di scorrimento orizzontale (il bordo non la
  prende);
- [ ] trascinamento di file da e verso l'anteprima in basso; rettangolo nella lista accanto al
  bordo; rinomina nell'anteprima in basso;

## Anteprima di una cartella come seconda lista (z-f-dev, novembre 2026)

La cartella nell'anteprima è una lista vera (`ListPane` scambiato con `App` nei `PaneScope`), con
la sua vista, selezione, menu, trascinamento, tastiera (Tab) e aggiornamento da sola. Cartella di
prova: `prove\anteprima-prova.py`.
- [ ] le correzioni del `/controllo` venute dopo, compilate ma non riprovate a schermo: atlante
  che non si rifà passando da un file a una cartella, rilettura con la selezione al posto della
  voce eliminata, osservatore che riparte, Ctrl+V e Backspace con la tastiera nell'anteprima, menu
  dopo una rilettura;
- [ ] con un testo o un'immagine nell'anteprima, il controllo della vista in fondo a destra resta
  inerte;
- [ ] tastiera nell'anteprima (provati Tab, frecce, Fine, Canc, F2, Ctrl+Shift+N, Esc): PagSu e
  PagGiù, Home, Ctrl+A, Invio, Ctrl+C/X/V, F5, Alt+Invio, tasto Menu; Alt+← e Ctrl+T restano della
  finestra;
- [ ] filtro dell'anteprima (provati clic nel campo, lettere, contatori, Backspace, Esc,
  azzeramento cambiando voce): la ×, il tooltip, il filtro che resta quando la cartella si
  rilegge, e con la finestra stretta il campo che si accorcia e sparisce;

## Correzioni del controllo prima della 1.0.0-beta.6 (z-f-dev, novembre 2026)

Dal `/controllo cambiati`: doppio clic su ⚙ e sulla versione, Ctrl+rotellina con le opzioni
aperte, menu di sistema sullo spazio vuoto della barra del titolo. Resta:
- [ ] doppio clic sulla versione in fondo alle opzioni: una sola scheda del browser (non provato
      per non aprire pagine nel browser di Zyruel);

## Versione nelle opzioni come collegamento (z-f-dev, novembre 2026)

Tolti data e compilatore dal piede delle opzioni; la versione apre la sua Release su GitHub;
l'anello del controllo resta almeno un giro. Resta:
- [ ] con una versione nuova pronta (`aggiornamenti-prova.py`), "Aggiorna a [z]f …" nel piede
      delle opzioni, in `C_TEXT`, si clicca per intero insieme alla freccia (niente collegamento).

## Banda in fondo all'anteprima (z-f-dev, novembre 2026)

La riga d'informazione dell'anteprima diventa una banda come la barra di stato: a destra il tipo
di contenuto, prima i dati. Senza il totale della cartella. Restano:
- [ ] una cartella con più di 5000 voci: i numeri col "+";
- [ ] "caricamento…" (cartella lenta, di rete): la banda c'è, vuota;
- [ ] un'unità di Questo PC e una cartella illeggibile: Informazioni, e Dettagli senza contatori;
- [ ] anteprima stretta: i dati di un'immagine finiscono in "…" prima della barretta;
- [ ] a 175% (Zyruel).

## Anteprima a tutta altezza (z-f-dev, novembre 2026)

L'anteprima arriva in fondo alla finestra come la barra laterale; barra di stato e barra dei
tempi stanno sotto la lista, tra i due pannelli. Il filtro si accorcia se non ci sta. Restano:
- [ ] rotellina sulla parte bassa dell'anteprima, con un testo o una cartella lunghi: scorre;
- [ ] tooltip della barra dei tempi solo sopra la lista;
- [ ] finestra così stretta che il filtro sparisce (meno di `FILTER_MIN` altezze): scrivendo nella
      lista il filtro funziona lo stesso. Claude, 1/12: non raggiunta. Alla larghezza minima, con
      la barra laterale al massimo e il testo a +5 passi, il campo resta ("Filtra 4 elementi…"
      accorciato): forse il caso non capita più;
- [ ] a 175% (Zyruel).

## ⚙ al posto del menu ≡, ▯ nella riga del percorso (z-f-dev, novembre 2026)

Il menu ≡ non c'è più: il pulsante in alto a sinistra è ⚙ e apre le opzioni. ▯ è sceso nella
riga del percorso, a sinistra di ←, gemello di ◨. "Nuova finestra" ha Ctrl+N ed è nel menu della
scheda; "Ripeti" è nel menu dello sfondo quando c'è. Restano:
- [ ] **a 175%** (Zyruel): ⚙ e ▯ ben centrati, e la distanza fra ▯ e ← uguale a quella fra ☆ e ◨;
- [ ] **versione nuova pronta** (`aggiornamenti-prova.py`): pallino su ⚙, tooltip con "Aggiorna a
      [z]f …"; l'avviso dice "… o subito dalle opzioni" (il piede delle opzioni è nella sezione
      "Versione nelle opzioni come collegamento").

## Zoom della lista e vista nella barra di stato (z-f-dev, novembre 2026)

Ctrl+rotellina passa per Dettagli (0%), Elenco (10%, nuovo) e Icone da 20 a 100%; il controllo
della vista è nella barra di stato, il pulsante ▦ della riga del percorso non c'è più. Cartella
di prova di `griglia-prova.py`. Da provare:
- [ ] Elenco: trascinare file da una colonna e su una cartella in un'altra colonna, con lo
      scorrimento vicino ai bordi sinistro e destro.
- [ ] Lo stesso ridimensionando la finestra (anche in altezza, che in Elenco cambia le voci per
      colonna) e trascinando il bordo della barra laterale, in Dettagli, Elenco e Icone.

## "Aggiungi percorso di rete…" in Questo PC (z-f-dev, novembre 2026)

La voce apre la procedura di Windows con il comando di Explorer (letto da `CommandStore`); alla
chiusura la barra laterale si rilegge. Resta a Zyruel:
- [ ] La voce nel **menu dello sfondo** di Questo PC (lista): stessa procedura.
- [ ] Con **"Apri il percorso di rete quando si sceglie il pulsante Fine"** spuntata (com'è di
      solito): il percorso si apre (in [z]f se è il file manager predefinito) e compare sotto
      Questo PC.

## File solo online appena scaricati: icona e miniatura (z-f-dev, novembre 2026)

Un file solo online ha ora l'icona del tipo (`iconSource`), così quando si scarica la chiave
cambia e l'icona vera arriva da sola; le miniature si rifanno anche quando cambiano solo gli
attributi (`thEntry`). Senza OneDrive si prova con `prove\online-prova.cpp attendi`. Resta a
Zyruel (serve OneDrive vero):
- [ ] In una cartella di OneDrive, un .exe o un .lnk "solo online": icona generica; aperto (si
      scarica), in [z]f l'icona diventa quella vera senza riavviare. Lo stesso per una foto in
      griglia: dopo averla aperta compare la miniatura.

## Icona con le misure di 175% e 225%, in PNG (z-f-dev, novembre 2026)

Le misure si guardano con `prove\icona-misure.cpp`. Provata solo a 100%: a 175% dal vero non l'ha
vista nessuno.

- [ ] **A 175%**, con `prove\dev.bat`: l'icona nella barra delle applicazioni, in Alt+Tab e nella
      barra del titolo è nitida, senza bordi sfumati né alone scuro intorno a "[z]" (prima Windows
      riduceva la 32 e la 64).
- [ ] **Esplora file** sulla cartella `build\`, in Icone grandi e in Dettagli: l'icona di
      `z-f-dev.exe` è nitida (Windows può tenere in cache quella di prima: se sembra vecchia,
      basta una copia dell'exe con un altro nome).

## Zip al posto di Explorer (z-f-dev, novembre 2026)

Il registro di Windows non lo tocca Claude: l'interruttore lo usa Zyruel.

- [ ] **Con l'integrazione attivata prima della 1.0.0-beta.6:** le opzioni dicono "Attivo senza
      gli zip: un clic li aggiunge"; un clic → "attivo", e l'avviso dice "cartelle, unità e zip".
      (Dubbio: se Zyruel ha già cliccato, sul suo PC il caso non c'è più.)
- [ ] **Tasto destro su uno zip** in Esplora file: "Apri in [z]f" in grassetto, "Estrai tutto…"
      ancora lì.
- [ ] **Zip cifrato** aperto in [z]f, doppio clic su un file: si apre ancora in Esplora file (il
      ripiego di `zipout.cpp`), senza tornare in [z]f.
- [ ] Lo stesso con `build\z-f.exe` e le schede vere di Zyruel.
- [ ] **Disattivando:** gli zip tornano a Esplora file (`HKCU\Software\Classes\CompressedFolder\shell`
      senza valore predefinito, senza il verbo `z-f`); idem con `prove\ripristina-explorer.bat`.

## Memoria delle cartelle enormi (z-f-dev, novembre 2026)

Memoria misurata su WinSxS con `prove\memoria.ps1` (126 → 98–101 MB di privata). La pulizia della
cache è stata provata solo con soglie abbassate apposta.

- [ ] **Colonna Dimensione in una cartella grande, nell'uso normale:** i totali compaiono come
      prima, dall'alto verso il basso, anche cambiando scheda a metà conto e tornando.
- [ ] **Pulizia della cache con le soglie vere:** dopo qualche cartella grande (WinSxS, System32,
      un `node_modules`) e più di un minuto, la colonna della cartella aperta resta piena.
      Ordinare per dimensione mette ancora in ordine le cartelle già contate.

## Gesti del touchpad e tasti Indietro/Avanti (z-f-dev, novembre 2026)

I tasti Indietro/Avanti simulati con `PostMessage`/`SendMessage` non bastano: Windows li trasforma
in `WM_APPCOMMAND` solo se arrivano da input vero.

- [ ] Gesti sopra le opzioni e "Vai a": non succede niente; con un menu aperto il menu si chiude.
- [ ] **Tasti laterali del mouse:** navigano una volta sola per clic (prima della modifica il
      rilascio non arrivava mai a Windows; ora lo ferma `WM_XBUTTONUP`). Sopra la barra del titolo
      ora navigano anche lì.
- [ ] **Tastiera con i tasti del browser** (Indietro, Avanti, Aggiorna), se c'è: navigano e
      ricaricano. Volume e tasti della musica funzionano come prima.

## Destinazione dei collegamenti su un'unità di rete (z-f-dev, novembre 2026)

Un collegamento come lo scrive Windows per `V:\cartella\programma.exe` (LinkInfo con unità e
condivisione, senza percorso locale) dava `cartella\programma.exe`, ora il percorso intero.
Strumento: `build\collegamenti-prova.exe`, che confronta i collegamenti con Windows.

- [ ] Clic sulla destinazione di uno di questi: si apre la sua cartella sull'unità di rete con il
      programma selezionato, senza "Percorso non trovato".
- [ ] `build\collegamenti-prova.exe` su quella cartella: nessun collegamento diverso da Windows.

## "Vai a" dal percorso (z-f-dev, novembre 2026)

Provato da Zyruel su un altro PC. Resta:

- [ ] Ctrl+V di un percorso copiato ci va con Invio; un percorso che non esiste: avviso come prima
  (non provato: avrebbe scritto negli appunti di Zyruel).

## Una finestra per ogni cartella aperta da fuori (z-f-dev, novembre 2026)

Senza schermo l'opzione si simula col messaggio `z-f.finestre-separate`. Restano:

- [ ] Ctrl+, → Integrazione con Windows: l'interruttore "Una finestra per ogni cartella aperta da
  fuori" si accende e si spegne, la spiegazione si legge per intero a 175%.
- [ ] Con [z]f al posto di Explorer e l'opzione accesa: doppio clic su una cartella del desktop,
  Win+E, "Apri percorso file" da un altro programma. Ognuno apre una finestra nuova, in primo
  piano, con la cartella (e il file selezionato).
- [ ] Interruttore acceso in una finestra aperta con "Nuova finestra": vale subito anche per la
  principale (aprire una cartella da fuori apre una finestra nuova).
- [ ] Chiusa la principale con le finestre separate ancora aperte, l'avvio successivo apre subito
  (non dopo 3 secondi) e diventa la principale.
- [ ] Con l'opzione spenta tutto come prima: una scheda nella finestra esistente.
- [ ] Memoria a confronto, a PC libero: Esplora file aperto come lo apre una persona (Win+E, 10
  volte) e la crescita del processo explorer.exe della shell, contro 10 schede e 10 finestre di
  z-f-dev (`prove\memoria.ps1`). Avviato dall'app di Claude, explorer.exe apre ogni finestra in
  un processo suo anche con `SeparateProcess=0`: quella misura non vale per l'uso normale.

## Correzioni del controllo prima della 1.0.0-beta.4 (z-f-dev, novembre 2026)

I punti del controllo delle modifiche di questa versione: spazio delle unità lente azzerato se la
lettura fallisce (`sidebar.cpp`), avviso quando Proprietà o "Apri con…" non trovano l'elemento
(`shell.cpp`), controllo della cartella dei dialoghi fuori dal turno e `FD_WAIT_MAX` dalla
richiesta (`filedlg.cpp`), niente errore degli appunti da un tentativo superato (`input.cpp`),
icona della griglia in una cartella che si chiama come uno zip e coda delle unità appena
connesse (`thumbs.cpp`), id stabile delle schede per lo zip nello zip (`zipout.cpp`, `app.h`),
coda a parte per le icone di rete e ottiche anche in elenco, barra laterale e menu (`icons.cpp`).

Da provare a mano (serve un'unità o una rete che sparisce):
- [ ] DVD nell'unità ottica, poi tolto (o un'unità di rete verso un server che si spegne): dopo il
      giro delle voci lente la barra laterale non mostra più spazio libero e barra d'uso, e il
      tooltip non ha più Capacità, Usato, Libero, come un'unità vuota;
- [ ] Proprietà (Alt+Invio) della cartella aperta su un NAS spento: dopo l'attesa della rete,
      l'avviso "Impossibile aprire le Proprietà di …: percorso di rete non trovato (codice 53)" o
      simile, invece di niente;
- [ ] dialogo Apri o Salva con [z]f in una cartella su una condivisione che non risponde, poi
      ritorno con una cartella locale: il dialogo entra subito in quella locale, senza aspettare
      la rete;
- [ ] schede: doppio clic su uno zip dentro uno zip grande e, durante l'estrazione, chiusura di
      una scheda a sinistra: finita l'estrazione si entra lo stesso nello zip interno.

## Zip: zip nello zip e trascinamento misurato (z-f-dev, novembre 2026)

Correzione del controllo del codice (`zipout.cpp`, `drag.cpp`): uno zip dentro uno zip, finita
l'estrazione, si apriva sempre, anche se intanto l'utente era andato altrove; ora solo se è
l'ultima richiesta e la scheda e la cartella sono quelle di partenza (un file si apre sempre).
L'inizio del trascinamento da uno zip (oggetto dei file e immagine, sul thread UI) ora si misura
come quello di molte voci, con la stessa funzione (`dragObjectFor`).

Da provare a mano:
- [ ] trascinare da uno zip su un'altra app (il desktop, una cartella di Explorer): la copia
      arriva come prima;
- [ ] doppio clic su due file di fila dentro uno zip: si aprono tutti e due (scelta voluta).

## Proprietà e "Apri con…" sul thread del menu della shell (z-f-dev, novembre 2026)

Correzione del controllo del codice (`shell.cpp`, `menu.cpp`): le Proprietà di una voce sola,
della cartella aperta e delle voci della barra laterale erano `SHObjectProperties` sul thread
dell'interfaccia, che analizza il percorso prima di aprire la finestra (su una condivisione che
non risponde: il timeout di rete, senza traccia nel registro); "Apri con…" era
`SHOpenWithDialog`, modale sul thread dell'interfaccia. Ora passano dal thread del menu della
shell come Shift+Canc e le Proprietà di più voci: i verbi "properties" e "openas" (`shellVerb`, e
`shellVerbPath` per un percorso intero), con la misura in F12 ("comando della shell") e nel
registro oltre 50 ms.

Da provare a mano:
- [ ] **condivisione che non risponde** (server spento o rete staccata): Alt+Invio su una sua
      cartella e Proprietà del percorso di rete o dell'unità di rete nella barra laterale; la lista
      deve rispondere durante l'attesa, poi una riga "comando della shell lento" (se Windows non
      trova il percorso non compare niente, come prima);
- [ ] Proprietà di un'unità ottica senza disco e di un'unità di rete con lettera.

## Appunti: Copia percorso e Copia/Taglia nelle caselle su un thread (z-f-dev, novembre 2026)

Correzione del controllo del codice (`text.cpp`, `clipSetText`): il testo si scriveva negli
appunti sul thread dell'interfaccia, che poteva aspettare il programma che li possedeva (se
bloccato), e "Percorso copiato" compariva anche quando gli appunti erano occupati e non si era
copiato niente. Ora scrive un thread, che riprova per un secondo; l'avviso arriva con l'esito, e
un fallimento dice chi tiene gli appunti. Un Taglia non riuscito rimette il testo nella casella,
selezionato. Anche Ctrl+V riprova per un secondo se gli appunti sono occupati.

Strumento: `prove\appunti-prova.cpp`.

Da provare a mano:
- [ ] **Desktop remoto** (rdpclip) o un gestore degli appunti (Ditto, la cronologia di Win+V):
      Copia percorso e Ctrl+C nella barra del percorso arrivano negli appunti, e nel PC remoto;
- [ ] Copia percorso con migliaia di voci selezionate (il testo si prepara ancora sul thread
      dell'interfaccia: con 20.000 voci, quanto dura?).

## Barra laterale: prima le unità locali, poi rete e ottiche (z-f-dev, novembre 2026)

Correzione del controllo del codice (`sidebar.cpp`): le unità si leggevano tutte nell'ordine
delle lettere, rete e ottiche comprese, e si consegnavano insieme ai nomi dei preferiti. Un'unità
di rete verso un server spento tratteneva etichetta e spazio delle altre unità e il nome di un
preferito appena aggiunto, a ogni ritorno sulla finestra. Ora il thread della barra legge solo le
voci locali (unità fisse, rimovibili, RAM e i preferiti su di esse); unità di rete e ottiche,
percorsi di rete e preferiti su di loro li legge dopo un altro thread, una voce alla volta,
consegnata appena pronta. Intanto si vedono col nome generico ("Unità di rete (G:)") o con quello
della lettura precedente. Un'unità ottica si rilegge solo all'avvio e quando Windows segnala un
disco inserito o tolto, non a ogni ritorno sulla finestra (il DVD si avviava ogni volta).

Senza un server spento si prova con una lettera connessa a `\\localhost\C$` e un ritardo di 8 s su
ogni unità di rete, aggiunto solo in una build di prova.

Da provare a mano:
- [ ] **unità di rete vera con il server spento** (o il NAS spento con una lettera connessa): le
      altre unità hanno subito nome e spazio, la chiavetta inserita intanto compare con la sua
      etichetta senza aspettare; l'unità di rete resta "Unità di rete (G:)" (o col nome di prima)
      finché il server risponde o rinuncia;
- [ ] **DVD inserito:** compare con la sua etichetta all'inserimento; tornando su [z]f più volte il
      lettore non si riavvia (Claude non ha potuto mandare `WM_DEVICECHANGE` alla finestra di
      prova, e qui non c'è un lettore ottico);
- [ ] **preferito su una condivisione** aggiunto con Ctrl+D: compare subito col nome della
      cartella; il nome di Windows arriva dopo, senza ritardare quello dei preferiti locali;

## Dialoghi Apri/Salva: un salto alla volta (z-f-dev, novembre 2026)

Correzione del controllo del codice (`filedlg.cpp`): tornando a un dialogo due volte di fila con
cartelle diverse partivano due thread sullo stesso dialogo. Il secondo poteva leggere come nome
"vecchio" il percorso messo dal primo, e il suo "Salva" confermare il nome appena rimesso dal
primo: il dialogo Salva avrebbe salvato il file (Apri lo avrebbe aperto). Ora ogni dialogo ha un
thread solo: una cartella arrivata durante un salto aspetta, e vale l'ultima; se il salto in
corso non ha ancora toccato il campo del nome, lo si lascia e si va subito all'ultima. I tempi
del salto sono in `theme.h` (`FD_*`).

Strumento: `dialoghi-prova ritorno` (`prove\dialoghi-prova.cpp`): apre Salva, consegna una cartella
a z-f-dev, torna al dialogo, poi lo stesso con un'altra; scrive le cartelle in cui entra il dialogo
e ogni conferma del nome (bloccata). Con cartelle locali il guasto non si vede nemmeno nella build
di prima: con una cartella lenta (rete) la finestra in cui succede è più larga.

Da provare a mano:
- [ ] **ritorno rapido** con un dialogo Salva vero (Blocco note, Salva con nome): passa a [z]f,
      cambia cartella, torna al dialogo, subito di nuovo a [z]f su un'altra cartella e di nuovo al
      dialogo. Il dialogo finisce nell'ultima cartella, il nome proposto resta, niente viene
      salvato;
- [ ] **dialogo lento**: lo stesso con una cartella di rete (o un NAS lento) come prima cartella:
      il dialogo finisce comunque nell'ultima e non salva niente;
- [ ] F12, "dialoghi: ultimo salto (thread)": circa 200–250 ms dopo un salto (a PC bloccato
      Claude non ha potuto leggerlo).

## File di [z]f mai sovrascritti prima della lettura (z-f-dev, novembre 2026)

Correzione del controllo del codice (`settings.cpp`, `settingsSave`): con il disco lento il
thread veloce della barra laterale può non aver ancora letto `impostazioni.txt` quando l'utente
cambia qualcosa (l'attesa all'avvio è al massimo 100 ms), e il salvataggio riscriveva il file con
i valori predefiniti. Lo stesso per `preferiti.txt` (Ctrl+D, trascinamento), `viste.txt` (griglia)
e `annulla.txt` (opzione accesa nei primi istanti). Ora nessuno si scrive prima della lettura;
dopo, il cambiamento si unisce a quello che c'era.

Senza un disco lento si prova con una build che ritarda di 4 s la lettura del thread veloce, con
`APPDATA` in una cartella di prova.

Da provare a mano:
- [ ] `annulla.txt`: con "Annullamento anche dopo il riavvio" accesa nel file, accenderla di nuovo nelle
      opzioni nei primi istanti di un avvio lento non deve cancellare la cronologia (non provato:
      serve un disco lento vero o la build di prova).
- [ ] Su un avvio a freddo vero (PC appena acceso, antivirus), Ctrl+rotellina appena compare la
      finestra: al riavvio le altre impostazioni sono ancora quelle di prima.

## File solo online: tooltip e anteprima (z-f-dev, novembre 2026)

Correzione del controllo del codice (`tooltip.cpp`, `readInfo`): la risoluzione di un'immagine
si leggeva aprendo il file anche quando è solo online, e così OneDrive lo scaricava. Ora, come già
per i .lnk, il contenuto si legge solo se il file è sul disco (`onlineOnly`).

Sul PC OneDrive non è configurato: la prova la fa `prove\online-prova.cpp`, che crea una radice
di sincronizzazione finta con l'API Cloud Files di Windows (la stessa di OneDrive) e conta ogni
scaricamento con il processo che lo chiede. I segnaposto hanno gli attributi dei file solo online
di OneDrive (`0x00401620`: offline, recall on data access, sparse, reparse point).

Restano a Zyruel (serve OneDrive vero, con un account):
- [ ] In una cartella di OneDrive con foto "solo online" (icona della nuvola in Esplora file):
      cursore sulle foto con Alt+P aperto e tooltip fermo su una foto. Le foto restano con la
      nuvola (non diventano "disponibili su questo dispositivo") e l'anteprima mostra "Solo
      online: si legge solo aprendolo".
- [ ] Lì stesso, un .exe o un .lnk solo online: icona generica, nessuno scaricamento (la radice
      finta non è registrata presso la shell come quella di OneDrive: da confermare che la shell
      si comporti uguale).

## Miniature: zip, percorsi e unità di rete (z-f-dev, novembre 2026)

Tre correzioni del controllo del codice (`thumbs.cpp`, `preview.cpp`, `icons.cpp`): le miniature
dentro uno zip si rifanno sempre dallo zip (`thRestart`), i percorsi di rete di Questo PC hanno
l'icona di cartella anche in griglia e nell'anteprima (`iconSource`, `iconDrive`), le icone delle
unità di rete e ottiche in Questo PC vanno sui thread della rete.

Restano a Zyruel (servono una rete vera):
- [ ] **NAS spento o condivisione irraggiungibile**, con un percorso di rete in Questo PC
      ("Aggiungi un percorso di rete"): Questo PC in griglia mostra subito l'icona di cartella
      per il percorso di rete; aprendo subito dopo una cartella di foto locale, le miniature
      arrivano senza aspettare. Le cartelle della griglia non prendono l'icona della condivisione.
- [ ] **Anteprima (Alt+P) su quel percorso di rete** in Questo PC: icona di cartella, le
      informazioni del percorso di rete, nessuna attesa.
- [ ] **Unità di rete scollegata (Z:)** in Questo PC in griglia: le altre unità hanno subito la
      loro icona; aprendo poi una cartella locale in griglia, le miniature non aspettano Z:.

## Aggiornamento automatico e riapertura delle schede (1.0.0-beta.3, novembre 2026)

Strumento: `prove\aggiornamenti-prova.py` (server locale al posto di GitHub), con una copia dell'exe
in una cartella di prova. Il registro scrive il motivo di ogni errore ("aggiornamento: <motivo>");
un controllo fallito si ripete da solo un'ora dopo.

Restano a Zyruel:
- [ ] **Schede riaperte all'avvio:** accendila, apri tre schede, chiudi [z]f e riaprilo (senza
      cartella, per esempio dal menu Start): tornano le tre schede, con quella attiva di prima.
      Poi riaprilo su una cartella (doppio clic sul desktop): le schede di prima più quella.
- [ ] **Spegnimento:** con l'opzione accesa e [z]f aperto, riavvia Windows: le schede tornano.
- [ ] **Avvio:** `prove\avvio.bat` (a PC libero) con l'opzione accesa: il contenuto deve comparire
      come con l'opzione spenta (64–80 ms).
- [ ] **Un aggiornamento vero con più finestre aperte** (anche una aperta con "Nuova finestra"):
      il riavvio di tutte, con le loro schede e posizioni, poi "Aggiornato a [z]f …". (Con una
      finestra sola provato il 25/11 dalla Release 1.0.0-beta.3, 731a3d4.)

## Percorsi di rete sotto Questo PC (z-f-dev, novembre 2026)

Provato da Claude con un percorso di rete verso un NAS lentissimo (50–60 s per rispondere).
Restano a Zyruel:

- [ ] **Con la condivisione veloce** (in rete locale): spazio e menu di Windows arrivano
      subito.
- [ ] **Un percorso di rete nuovo** creato con "Aggiungi un percorso di rete" mentre [z]f è
      aperto: compare tornando su [z]f.
- [ ] **NAS spento:** la voce resta (senza spazio), [z]f non si blocca, aprirla dà l'errore
      solito.
- [ ] **Condivisione del NAS:** se lo aggiungi come percorso di rete, compare anche lui.

## Barra laterale a tutta altezza, filtro nella barra di stato, barra dei tempi (0.28, novembre 2026)

Chiesto da Zyruel, con uno screenshot: la barra laterale arriva in fondo alla finestra, libera, e
si allarga trascinandone il bordo come l'anteprima; il filtro sta a sinistra nella barra di stato,
allineato alla lista (prima prova: era nell'ultima riga della barra laterale, Zyruel la vuole tutta
libera); i contatori di cartelle e file vanno a destra nella barra di stato; i tempi
misurati hanno una barra loro sopra la barra di stato, solo con l'opzione "Barra dei tempi"
(`barra_tempi`). I bordi di colonne, barra laterale e anteprima ora passano dallo stesso codice
(`colDragStart`/`colDragEnd` in `listmouse.cpp`, `panelEdgeAt` in `app.cpp`); quello vecchio
dell'anteprima è stato tolto. DESIGN, "Barra laterale", "Barra di stato", "Barra dei tempi".

**Da provare:**
- [ ] trascinare il bordo dell'anteprima: si comporta come prima (Esc torna a prima, doppio clic 360);
- [ ] Esc mentre si trascina un bordo (della barra laterale, dell'anteprima, di una colonna): torna
      alla larghezza di prima; sopra i bordi il cursore ↔ (negli screenshot non si vede); un clic
      sul bordo di una colonna non ordina (lo strumento dello schermo non manda tasti col mouse
      premuto: a Zyruel);
- [ ] barra laterale con molte voci: scorre fino in fondo alla finestra e l'ultima voce si raggiunge;
- [ ] un avviso lungo (per esempio un errore) con molti selezionati: finisce in "…" prima della selezione;
- [ ] con la barra dei tempi accesa, il pannello F12 sta sopra le due barre, non le copre;
- [ ] trascinare file sulla barra laterale in basso: il rilascio sui preferiti funziona fino all'ultima voce.

**Preferiti rientrati, riordinabili, cestino** (chiesto da Zyruel, stessa sera; `sidebar.cpp`,
`favMouseDown`/`favMouseMove`/`favMouseUp`, `favTrashAt`, `drawFavGap` in comune con il rilascio
da fuori). La conferma del cestino è sul posto e non un dialogo, per il principio 6.
**Da provare:**
- [ ] Esc durante il trascinamento di un preferito: resta dov'era (lo strumento dello schermo non
      manda tasti col mouse premuto);

## Unità sotto Questo PC nella barra laterale (0.28, novembre 2026)

Chiesto da Zyruel: niente più titolo "Unità"; "Questo PC" è un nodo dell'albero, come in
Explorer, con le unità rientrate sotto (`SIDE_INDENT`) e la freccia ˅/› a destra. La prova la fa
Zyruel.

- [ ] aspetto a 175%: spazio tra i preferiti e Questo PC (`GAP_L`), rientro delle unità, freccia
  allineata a quella di "Preferiti", nomi lunghi delle unità di rete tagliati prima dello spazio libero;
- [ ] Questo PC chiuso o aperto si ricorda al riavvio;
- [ ] a 175%, la sfumatura della pillola della voce in uso su Questo PC e sulle unità;
- [ ] trascinare file su un'unità rientrata: l'indicatore è sulla riga giusta;
- [ ] barra laterale più alta della finestra: lo scorrimento arriva fino all'ultima unità.

## Colonna Destinazione dei collegamenti (0.27, novembre 2026)

Chiesto da Zyruel: accanto ai collegamenti (.lnk) la loro destinazione, in
grigio, e un clic porta lì ("Apri percorso file"). Scelta con Zyruel: una colonna "Destinazione",
solo nelle cartelle con collegamenti (`lnk.cpp` lettore, `links.cpp` colonna e thread; README,
"collegamenti"; DESIGN, sezione 7).

Strumento senza interfaccia: `prove\collegamenti-prova.cpp` (confronta con IShellLink di Windows).
Provata da Zyruel in z-f-dev sulla cartella di prova (si crea come sotto). Dalle colonne a scelta
Destinazione è spenta finché non la si accende dal menu dell'intestazione:
- [ ] su un altro PC, in una cartella con molti collegamenti a percorsi di rete e a un'unità di
  rete: le destinazioni uguali a quelle delle proprietà di Windows;
- [ ] mouse sopra la destinazione: la manina (negli screenshot non si vede);
- [ ] clic su una destinazione `C:\` e su una `\\server\…`: va nella cartella che la contiene;
- [ ] un collegamento creato o cambiato da fuori a cartella aperta: nessun lampeggio (negli
  screenshot non si vede);

Per creare la cartella di prova (PowerShell):
`$sh = New-Object -ComObject WScript.Shell; $l = $sh.CreateShortcut("$PWD\prova.lnk"); $l.TargetPath = "C:\Windows\notepad.exe"; $l.Save()`

## Zip come cartelle (0.26, novembre 2026)

Aprire uno zip apriva Esplora file. Ora uno zip
si apre dentro [z]f, con un lettore nostro (`zip.cpp`, `zipout.cpp`; README, "archivi zip come
cartelle"; DESIGN, sezione 7).

Strumento senza interfaccia: `prove\zip-prova.cpp`. Zip di prova: `prove\prova.zip`, o uno grande
fatto con `Compress-Archive`. Da provare a mano:
- [ ] dentro lo zip: ordinamento, filtro e nascosti attenuati;
- [ ] dentro lo zip: un'immagine nell'anteprima;
- [ ] dentro lo zip, doppio clic su un file: si apre col suo programma;
- [ ] Ctrl+C su file dello zip e Incolla in Esplora file;
- [ ] trascinamento verso Esplora file e verso un'altra scheda di [z]f (copia); rilasciare prima
  della fine di un'estrazione lunga (un file grande): niente trascinamento, niente rilascio sbagliato;
- [ ] dentro lo zip, Ctrl+V con dei file negli appunti (avviso "L'archivio zip è in sola
  lettura") e file trascinati dentro (cursore di divieto);
- [ ] uno zip cifrato o con un altro metodo (7-Zip, "Deflate64" o "LZMA"): avviso e Esplora file
  selezionato sulla voce (`explorer.exe /select,` con un percorso dentro lo zip: da verificare che
  Esplora file lo accetti);

## Incolla da uno zip (0.26, novembre 2026)

Un file copiato con Explorer da dentro uno zip non si incollava in [z]f.
Negli appunti, in quel caso, non c'è `CF_HDROP` ma solo i formati della shell: "Shell IDList
Array", "FileGroupDescriptorW", "FileContents", "AsyncFlag". [z]f guardava solo `CF_HDROP`.
Lo stesso vale per telefoni e allegati.

Ora:
- "Incolla" (Ctrl+V, il nostro menu, il menu completo della shell) è attivo anche con "Shell IDList
  Array" o "FileGroupDescriptorW" (`clipHasFiles`, `shell.cpp`: `IsClipboardFormatAvailable`, non
  apre gli appunti);
- sul thread di Incolla (`runPaste`), se gli appunti non hanno percorsi, l'oggetto degli appunti va
  all'`IDropTarget` della cartella con l'effetto copia, o sposta dopo Taglia: lo stesso codice del
  rilascio, spostato in `shellDropInto` (`drag.cpp`). Con `CF_HDROP` non cambia niente
  (`IFileOperation`, annullabile). Gli elementi senza percorso non si annullano, come nel
  rilascio da uno zip. Dopo Taglia gli appunti restano.

**Strumento di controllo dello schermo:** ogni clic o tasto mandato da solo svuota gli appunti,
anche un semplice testo. Dentro un `computer_batch` non succede.

Da provare a mano:
- [ ] da uno zip, una cartella con dentro dei file, e più voci insieme;
- [ ] "Incolla" del tasto destro (nostro menu) e del menu completo della shell, anche "Incolla" su
      una cartella (finisce lì dentro: niente avviso, perché quanti elementi non si sa);
- [ ] da uno zip con un nome che c'è già: la finestra dei conflitti di Explorer;
- [ ] Taglia dentro uno zip e Incolla in [z]f;
- [ ] da un telefono (MTP) e da un allegato di Outlook, se capita;
- [ ] trascinare da uno zip in [z]f funziona come prima (anche il rilascio passa da `SyncData`).

## Ultimi punti del controllo del codice (0.25, novembre 2026)

Shift+Canc e Proprietà di più voci sul thread del menu della shell, attivazione della finestra dopo
il primo frame, tasti ricavati dalla tabella delle scorciatoie. Come funzionano e le misure:
`docs/ARCHITETTURA.md` ("Menu e comandi della shell", "Avvio, finestra e rendering").

Attivazione dopo il primo frame, da provare a mano:
- [ ] [z]f al posto di Explorer: Win+E, una cartella aperta dal desktop, "Apri percorso file" da
      un'altra app: la finestra nuova viene in primo piano;

Comandi della shell e tasti, da provare a mano:
- [ ] Shift+Canc su pochi file in una cartella vera: conferma come prima, "Sì" li elimina e la
      lista si aggiorna;
- [ ] Shift+Canc su una cartella di rete vera, con molte voci: l'interfaccia resta libera finché
      compare la conferma;
- [ ] Proprietà di più voci da menu (tasto destro → Proprietà) e da Alt+Invio;
- [ ] Ctrl+C e Ctrl+X su un'unità in Questo PC, poi Incolla in Explorer (ci si aspetta che
      Explorer rifiuti come prima: è la stessa operazione della shell);
- [ ] i tasti presi dalla tabella delle scorciatoie (`kShortcuts`, Opzioni › Scorciatoie) uno per
      uno: Ctrl+P e Ctrl+G, Ctrl+L e F4 (Vai a col percorso), F5, Ctrl+D (aggiunge e toglie dai
      preferiti), Ctrl+Shift+2…6, Ctrl+Y e Ctrl+Shift+Z, Ctrl+C/X/V su file, Ctrl+Shift+C; e che
      Alt+F4 chiuda ancora la finestra (Alt+Spazio: provato il 2/12, sezione "Finestre nuove").

## Inizio di un trascinamento con molte voci (z-f-dev, novembre 2026)

Compilato con MSVC senza avvisi (`/W3` e `/W4`). L'oggetto della shell per la selezione costa
circa 25 µs a voce sul thread dell'interfaccia (20.300 voci: 550 ms prima che il trascinamento
parta). Da 500 voci (`kDragFastItems`, circa 12 ms con l'oggetto della shell) si trascina un
oggetto con i soli percorsi (`CF_HDROP`), lo stesso di Copia e Taglia (`hdropObject` in
`shell.cpp`). Senza immagine Windows disegnava un quadrato bianco: ora è l'icona grande del primo
elemento, per estensione dalla lista delle icone di sistema, con "Sposta in …" sotto. Sotto le 500
voci non cambia niente.

Da provare a mano:
- [ ] 600 file trascinati su altre app: il desktop, una cartella di Explorer, una cartella zip,
      un allegato di Outlook o del browser (ricevono solo i percorsi);
- [ ] Alt+trascina 600 file sul desktop: crea i collegamenti;
- [ ] 400 file: tutto come prima (immagine della shell con le miniature).

## Chiusura del controllo del codice (z-f-dev, novembre 2026)

Le voci di `prompt-dopo-il-controllo.md`, corrette una per una. Da provare a mano:
- [ ] Ctrl+V nella rinomina e in "Vai a" (il testo arriva e "Vai a" cerca);
- [ ] "[z]f al posto di Explorer" acceso e spento dalle opzioni: l'interruttore si aggiorna
      all'avviso, nel registro una riga "al posto di Explorer" con il tempo;
- [ ] icone di .lnk ed .exe su una condivisione lenta: le altre icone arrivano lo stesso.

## Velocità: misure e memoria delle miniature (z-f-dev, novembre 2026)

Quando nessuna scheda è più in griglia si libera anche la RAM delle miniature (fino a 96 MB), non
solo la VRAM; in F12 i tempi nuovi "miniature: creazione dell'atlante (UI)" e "primo caricamento di
WIC"; il primo `Present` sulla GPU ora si chiama "primo Present GPU". Non provati a schermo:
- [ ] **memoria:** in una cartella di foto, Icone grandi (Ctrl+Shift+6), scorri un po', poi
      Elenco (Ctrl+Shift+3): in Gestione attività la memoria di z-f-dev scende; tornando in griglia le
      miniature ricompaiono subito;
- [ ] **F12 in griglia:** le righe "creazione dell'atlante" e "primo caricamento di WIC" hanno
      valori sensati (se la prima immagine la apre la griglia).

## Niente duplicati (z-f-dev, novembre 2026)

Un posto solo per "unità lenta?" (`slowPath`), "solo online?" (`onlineOnly`) e il tipo di unità
(`driveKind`, con le parole di Windows: "Unità rimovibile", "Unità ottica", "Disco RAM").

- [ ] **una chiavetta o un lettore DVD**: in Questo PC e nella barra laterale lo stesso nome,
      "Unità rimovibile" / "Unità ottica";
- [ ] **un file OneDrive solo online**: tooltip, anteprima e miniatura dicono tutti "solo online".

## Il thread dell'interfaccia non tocca il disco (z-f-dev, novembre 2026)

Appunti, ingresso di un trascinamento, watcher, registro e cartella delle impostazioni passati su
un thread. Non provati a schermo:
- [ ] **unità di rete lenta o appesa**: entrare e uscire da una sua cartella non blocca più
      l'interfaccia (il watcher apre e chiude sul suo thread); **Disconnetti** stando dentro
      l'unità funziona ancora (il thread della disconnessione aspetta che il watcher abbia chiuso);
- [ ] **antivirus o disco lento al salvataggio**: le impostazioni si salvano senza bloccare (la
      coda ha un lock suo, separato da quello delle scritture);
- [ ] **chiavetta inserita e tolta più volte di fila**: la barra laterale si aggiorna con un solo
      thread alla volta;
- [ ] **"Annullamento anche dopo il riavvio" con un'operazione enorme** (Ctrl+A e sposta migliaia di file):
      F12 "annulla: registrazione" resta sotto pochi ms;
- [ ] **Incolla in Explorer** di file copiati in [z]f, e Taglia in [z]f + Incolla in Explorer
      (sposta). Ora negli appunti ci sono solo `CF_HDROP` e l'effetto, non più l'oggetto della
      shell: è quello che usano molte app, ma va visto con Explorer, il desktop, una zip, Outlook.

## Correzioni del controllo del codice (z-f-dev, novembre 2026)

Corretti ma non provati a schermo (servono cose che Claude non può fare, o file veri):
- [ ] **rotellina di un touchpad di precisione** nel menu che scorre, in "Vai a" e nelle opzioni:
      prima non si muovevano, gli scatti parziali si perdevano;
- [ ] **monitor a 144 Hz**: le animazioni della barra delle schede, dei pulsanti del titolo e della
      barra laterale hanno la stessa velocità delle altre (prima andavano 2,4 volte più veloci);
- [ ] **animazioni spente**: anche lo scorrimento con la rotellina salta subito, senza scivolare;
- [ ] **scheda lasciata a metà caricamento** (una cartella di rete lenta): tornandoci, la voce da
      selezionare (la cartella da cui si è saliti, `/select`) è selezionata;
- [ ] **doppio clic sul bordo della colonna Dimensione** con "Dimensione delle cartelle nella
      colonna": la colonna si allarga anche per i totali delle cartelle ("12,3 GB");
- [ ] **avvisi**: dopo "Percorso copiato" (azzurro), un errore di caricamento è rosso;
- [ ] **griglia con migliaia di foto** (oltre 96 MB di miniature): le celle visibili non restano
      vuote; un `.ico` senza miniatura mostra la sua icona;
- [ ] **"Vai a"** dopo aver cambiato cartella in una scheda: le sottocartelle della cartella di
      prima si aggiornano (prima restavano quelle di quando era aperta);
- [ ] **riaprire [z]f mentre si chiude** con un'operazione in corso: torna la stessa finestra.

## Dimensione delle cartelle e salto dei dialoghi (0.21)

Strumento per i dialoghi: `build\dialoghi-prova.exe` (`prove\dialoghi-prova.cpp`).

Restano a te (lo strumento di Claude non lascia cliccare nei dialoghi):
- [ ] **salto al ritorno**: con un dialogo aperto, passa a [z]f, cambia cartella, torna al dialogo
      (clic o Alt+Tab): deve entrare nella cartella nuova. Tornando senza cambiare cartella in [z]f
      non deve muoversi (anche se nel dialogo sei andato altrove);
- [ ] dialoghi veri: Blocco note (Apri, Salva con nome), Paint, un browser (carica file), Office o
      LibreOffice, un programma vecchio; nessuno deve chiudersi o cadere;
- [ ] con l'opzione dei dialoghi spenta non succede niente (con due finestre di [z]f: sezione
      "Correzioni della revisione prima della 1.0.0-beta.9");
- [ ] colonna Dimensione su un disco lento o una cartella enorme: il PC resta reattivo; dopo una
      copia dentro una sottocartella il suo totale si aggiorna (dubbio: forse solo dopo `DS_FRESH`,
      vedi "F5 non riconta le sottocartelle cambiate" in `docs/da-sistemare.md`).

## Primi commenti (0.20)

Per provare senza una rete: `\\localhost\D$` collegata su Z: con "Connetti". Attenzione: togliere
"Riconnetti all'accesso" nel dialogo cambia anche il predefinito di Windows (`net use` passa a
"non saranno memorizzate"); si rimette con `net use /persistent:yes`.

Restano a te:
- [ ] **un'unità di rete vera**: deve avere il nome della condivisione, come in Explorer; un'unità non raggiungibile non deve bloccare niente;
- [ ] **Disconnetti con un file aperto** sull'unità (in Notepad): avviso "ci sono file aperti";
- [ ] Ctrl+clic e clic centrale su Questo PC nella barra laterale aprono una scheda;
- [ ] con l'opzione del menu completo della shell accesa (`menu_completo`), anche il tasto Menu
      della tastiera apre il menu della shell; l'opzione resta dopo il riavvio.

## Vista a griglia con miniature (0.19)

Cartella di prova: `python prove\griglia-prova.py <cartella>` (circa 3.000 file finti).

Restano a te:
- [ ] **Trascinamento dalla griglia**: da miniatura o nome di una voce selezionata partono i file;
      da una voce non selezionata il rettangolo. Rilascio su una cartella della griglia (bordo
      attorno alla voce). Claude non l'ha provato per non spostare file veri.
- [ ] **Clic, doppio clic, clic centrale e tasto destro** su una voce della griglia; menu da
      tastiera (tasto Menu) sotto la voce del cursore.
- [ ] **Una cartella di foto vera del telefono** (HEIC, se hai il codec) e una **di rete**: le
      miniature arrivano senza bloccare niente; uscendo dalla cartella di rete le altre restano veloci.
- [ ] **Scala 150%** (o un altro monitor): il riquadro e le miniature si rifanno alla misura nuova.
- [ ] **Da decidere:** l'aspetto (riquadri, nome su due righe, cartelle e icone a metà del
      riquadro, cursore) e i thread delle miniature (metà dei core, da 2 a 8), che per un attimo
      occupano metà del processore.

## Annulla e ripeti (0.19)

Restano a te:
- [ ] **Ctrl+trascinamento** (copia) e **Alt+trascinamento** (collegamento) → Ctrl+Z: la copia e il
      .lnk vanno nel Cestino. Claude non può tenere un tasto premuto mentre trascina.
- [ ] **Con Explorer:** Taglia in Explorer e Incolla in [z]f (sposta, gli appunti si svuotano) →
      Ctrl+Z; trascinamento da Explorer a [z]f → Ctrl+Z.
- [ ] **Tra due unità** (C: → D:, file grande): avanzamento di Explorer, poi Ctrl+Z lo riporta
      (anche qui con l'avanzamento); [z]f resta reattivo.
- [ ] **Conferma dell'eliminazione:** se nelle proprietà del Cestino hai "Visualizza conferma
      eliminazione", Canc la chiede come Explorer; altrimenti no.
- [ ] **Unità di rete o chiavetta senza Cestino:** Canc → la shell avvisa che l'eliminazione è
      definitiva; dopo, Ctrl+Z non la annulla (e annulla l'operazione prima, dicendo quale).
- [ ] **Ctrl+Z durante una copia lunga:** "Operazione sui file in corso: si potrà annullare quando finisce".
- [ ] **Ctrl+Z mentre scrivi** (rinomina, percorso, "Vai a", ricerca delle opzioni): non tocca i file.
- [ ] **Da decidere:** un annullamento che non riesce per un motivo definitivo (posto occupato,
      file sparito, modificato dopo) esce dalla cronologia, come in Explorer: il Ctrl+Z dopo annulla
      l'operazione precedente. Per un motivo che può passare (file in uso, Annulla, permessi)
      resta e si riprova. Ti va bene questa divisione? (È già scritta in `docs/DESIGN.md`, "annulla
      e ripeti": manca il sì di Zyruel.)

## Pannello di anteprima (z-f-dev)

Cartella di prova: `python prove\anteprima-prova.py <cartella>`.

Restano a te (Claude non può tenere un tasto premuto mentre trascina, né usare la rete):
- [ ] **Freccia tenuta premuta** davvero (la ripetizione della tastiera) in una cartella con molte
      foto grandi: la lista scorre come prima, l'anteprima non lampeggia.
- [ ] **File lenti:** su un'unità di rete l'interfaccia non si blocca; se tarda si vedono il nome e
      "caricamento…".
- [ ] **Opzioni:** cambiare "Carattere dell'anteprima" (Consolas, Lucida Console, Courier New,
      Segoe UI) cambia subito il testo.
- [ ] **Da decidere:** il nome nell'intestazione del pannello è in `C_TEXT` (è il contenuto, non
      un'etichetta come "Nome ↑"). Ti va bene? L'immagine è centrata anche in verticale: su uno
      schermo alto resta a metà pannello. E 360 px di larghezza predefinita su 2560 ti bastano?

## "Vai a" (z-f-dev)

Provati solo senza schermo: `recenti.txt` e la ricerca su 20.000 nomi (0,3 ms a tasto). Tutto il
resto va visto:

- [ ] **Apertura:** Ctrl+P e Ctrl+G aprono il pannello sotto la riga del percorso, in dissolvenza
      come un menu; lo stesso tasto lo richiude.
- [ ] **Campo vuoto:** mostra le cartelle recenti (naviga un po' prima: alla prima apertura ci
      sono solo quelle visitate), non quella aperta. Il primo giorno, senza recenti: preferiti e unità.
- [ ] **Ricerca:** "dl" → Download; "doc" → Documenti; le lettere trovate sono in blu, nel nome o
      nel percorso; il percorso è in grigio accanto al nome. Una cartella usata spesso sale.
- [ ] **Sottocartelle:** trova le sottocartelle della cartella aperta, delle altre schede, dei
      preferiti e delle recenti più usate (queste arrivano dal thread un attimo dopo l'apertura:
      la voce attiva non deve saltare).
- [ ] **Percorso scritto:** `C:\` elenca le cartelle di C:; `C:\Us` filtra; Tab sulla voce scende
      (`C:\Users\`); Backspace risale. `%APPDATA%\` funziona. Un percorso che non esiste: Invio
      dà l'errore solito nella barra di stato. Unità di rete lenta: "caricamento…" e niente blocchi.
- [ ] **Tastiera:** ↑ ↓ PagSu PagGiù; Invio apre; Ctrl+Invio apre in una nuova scheda in
      background; Esc svuota, il secondo Esc chiude; Home/Fine/Ctrl+frecce/Ctrl+V nella casella.
- [ ] **Mouse:** la voce sotto il mouse diventa attiva; clic apre; clic centrale o Ctrl+clic in
      una nuova scheda; rotellina scorre; clic fuori chiude senza fare altro; un doppio clic su una
      voce non apre anche il file che nella lista sta sotto.
- [ ] **Tooltip** su una voce: percorso, quante volte è stata aperta e quando, "Tra i preferiti".
- [ ] **F12** con il pannello appena usato: righe "Vai a: apertura", "ricerca a ogni tasto" e
      "sottocartelle (sul thread)" con valori sensati (apertura e ricerca sotto 1 ms).
- [ ] **Aspetto:** misure, colori, larghezza (al massimo 600 px a scala 100%), nome lungo
      troncato con "…". Ti va bene il percorso troncato alla fine ("…") come dice DESIGN.md?
- [ ] **Log:** dopo le prove `build\z-f-log.txt` non ha voci "vai a: ricerca lenta".
- [ ] **Da decidere:** cambiando scheda dalla barra del titolo con il pannello aperto, il
      pannello resta aperto con le voci di prima. Va chiuso?

## Rettangolo di selezione e colonne (z-f-dev)

Restano soprattutto le prove con un tasto premuto insieme al mouse, che lo strumento dello schermo
non fa:

- [ ] **Aspetto:** il fondo `C_MARQUEE` (azzurro al 20% circa) e il contorno 1 px ti piacciono?
      Angoli squadrati come Windows: va bene?
- [ ] **Dove parte cosa:** dal nome di una voce non selezionata parte il
      rettangolo (provato da Claude); da icona e nome di una voce già selezionata il trascinamento
      dei file (provato da Claude: parte, e senza destinazione non fa niente). Per trascinare un
      file non selezionato prima lo si clicca. Prova anche un
      trascinamento vero verso un'altra cartella di prova.
- [ ] **Scorrimento:** la velocità vicino al bordo e oltre ti sembra giusta? Parte già quando il
      mouse è sull'ultima riga visibile: se dà fastidio si riduce la fascia.
- [ ] **Finestra stretta:** stringendo la finestra il nome resta leggibile e le colonne cedono
      nell'ordine di `kColYield` (Destinazione, Attributi, Data creazione, Tipo, Data modifica,
      Dimensione); riallargandola tornano le larghezze scelte.
- [ ] **Tasto destro e doppio clic** fuori dal nome si comportano come prima (menu, apre).
- [ ] **Copia e collegamento verificati:** Claude non ha potuto tenere premuti Ctrl o Alt durante
      il trascinamento. Prova Ctrl+trascinamento verso un'altra cartella ("Copiato in …"), verso
      una cartella dove il file c'è già e scegli "Salta" (nessun avviso), e Alt+trascinamento
      ("Collegamento creato in …").
- [ ] **Allegati e altre app** (elementi senza percorso): ora dopo il rilascio non compare
      l'avviso, perché l'esito non si può verificare. Va bene così?

Per le prove di trascinamento conviene una cartella di prova con file finti, non file veri.

## Pannelli e scorciatoie

- [ ] **Pannello F12:** ora ha il fondo `C_MENU` (un po' più chiaro di prima), l'ombra e la
      dissolvenza d'ingresso, come menu e tooltip. Va bene così?
- [ ] Nel menu di una cartella selezionata, "Aggiungi ai preferiti" **non** mostra Ctrl+D e
      aggiunge quella cartella, non quella aperta.
- [ ] "Apri in nuova scheda" funziona dalla lista e dal menu di un preferito.

## Trascinamento

Restano da provare:

- [ ] **[z]f → Explorer** e **Explorer → [z]f**: sposta sulla stessa unità, copia su un'altra.
- [ ] **[z]f → desktop** e **[z]f → browser** (per esempio un caricamento in una pagina web).
- [ ] **Da un'app che non è la shell** (un allegato da un client di posta, un'immagine dal
      browser): deve copiare; se Windows non mostra la scritta accanto al cursore, la scrive [z]f
      in un piccolo pannello.
- [ ] **Unità di rete o chiavetta:** il rilascio non deve bloccare l'interfaccia (la shell lavora
      su un thread); il log non deve mostrare "trascinamento lento".
- [ ] **Molti file o file grandi:** compare l'avanzamento di Explorer; [z]f resta reattivo.
- [ ] **Conflitto di nomi:** compare la finestra di Explorer per sostituire o saltare.
- [ ] **Tasto destro, menu:** quando si apre, la voce predefinita è evidenziata, ma
      l'evidenziazione sparisce appena muovi il mouse. Ti va bene, o vuoi che resti?
- [ ] **Tasto destro da un'altra app:** clic fuori dal menu o Esc lo chiudono e l'altra app non
      resta bloccata.
- [ ] **Selezione multipla:** selezionare più file, cliccarne uno e trascinare → si trascinano
      tutti; un clic senza trascinare lascia selezionato solo quello.
- [ ] **Scheda:** tenendo il file fermo su una scheda per mezzo secondo, si apre.
- [ ] **Scorrimento:** trascinando vicino al bordo alto o basso della lista, la lista scorre.
- [ ] **F12:** le righe "trascinamento: registrazione (OLE)", "rilascio e operazione (thread)"
      (ora dura tutta l'operazione, finestre di Windows comprese) e "chiamata più lenta (UI)"
      hanno valori sensati.
