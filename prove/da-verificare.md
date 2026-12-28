# Prove da fare a mano

Solo le prove che restano: quella fatta si toglie (`docs/README.md`), e cosa è stato provato, da
chi e come resta nella storia di git di questo file. Una prova fatta solo in parte resta come voce
aperta, con tra parentesi la parte già provata. Le sezioni vanno dalla più nuova, in cima, alla più
vecchia, senza numero: `## Titolo (z-f-dev, mese anno)`, e un rimando le cita per titolo. Una
prova che Claude non può fare (un giudizio a occhio, 175%, un tasto tenuto, un'altra app, una rete
o un server veri) non sta qui: va in `prove/solo-zyruel.md`, con la marca `(Zyruel)` o `(lavoro)`
all'inizio, nella sezione con lo stesso titolo. Qui restano le prove che Claude può fare con lo
schermo (`/prove-schermo`) o con gli script. Le voci vecchie si segnano quando una sessione di prove
le incontra. Le idee per dopo sono in `docs/z-f/idee.md`, le piccole cose da sistemare in
`docs/z-f/da-sistemare.md`; le versioni vecchie sono in `build\` (`z-f-0.N.exe`).

## Trascinare sul nome che si sta scrivendo (prompt 215, z-f-dev, dicembre 2026)

Provato con un messaggio di prova che chiama la destinazione del trascinamento (`prove\filtro-casella-prova.py --caso
"trascinare sulla cartella"`), senza un trascinamento vero.

- F2 su una cartella, un nome scritto e non confermato, un file trascinato da una finestra di Explorer aperta dalla
  prova (`Prova.explorer`, `Prova.trascina`) sulla sua riga: cursore di divieto, nessuna etichetta «Sposta in …»; al
  rilascio non succede niente e la casella resta.

## Totali al ritorno sulla finestra (prompt 215, z-f-dev, dicembre 2026)

Provato a messaggi (`prove\confronto-messaggi-prova.py cache-altro-lato` e `collegamenti-al-ritorno`, con il
`WM_ACTIVATE` mandato dalla prova). Con il primo piano vero:
- due finestre di z-f-dev su cartelle con sottocartelle grandi e la «Dimensione cartelle» accesa, passando dall'una
  all'altra col mouse prima che il conto finisca: quella davanti riprende a contare senza altri gesti.

## Le prove del programma minimo che vogliono il primo piano (motore, dicembre 2026)

Le altre di `prove\motore-prove.py` passano; queste tre Windows non le lascia passare davanti a un programma di un
altro, e lo script le dà per non provate:
- da un terminale in primo piano, `python -I -X utf8 prove/motore-prove.py`: `popup`, `icona` e `solo-icona` `ok`
  (`popup` provata solo sulle righe di giri vecchi del registro, `icona` mai per intero).

## Il tasto Menu apre il menu una volta (z-f-dev, dicembre 2026)

Provato a messaggi (`prove\filtro-casella-prova.py --caso "tasto Menu"`), con il `WM_CONTEXTMENU` del rilascio mandato
dalla prova. Col tasto vero, finestra davanti:
- premere Menu, poi ↓ tenendolo premuto, poi rilasciarlo: il menu resta sulla seconda voce, non torna alla prima;
- a menu aperto, Menu di nuovo: si chiude e non si riapre.

## A che punto è il confronto (prompt 182, z-f-dev, dicembre 2026)

Provato a messaggi (`prove\confronto-messaggi-prova.py avanzamento`): anello, ⋯, conteggi nella barra, cambi a metà. I
tooltip vogliono il mouse vero:
- con «Per contenuto» acceso e una lettura lunga, mouse fermo sull'anello: «In lettura», sotto «Si sta leggendo il
  contenuto»; su ⋯: «In coda», sotto «Si legge dopo le altre»;
- senza «Per contenuto», sull'anello: «In lettura», sotto «Si sta guardando dentro la cartella».

## Scambio dell'exe, riquadri del confronto e «Vai a»: le correzioni del 165 (z-f-dev, dicembre 2026)

Provato col codice vero fuori dalla finestra (`uscita-scambio-prova.cpp`, `confronto-stato-prova.cpp` con `cmpCarryMatch`,
`confronto-esiti-prova.cpp`, `handle-tipi.py` su un processo vero). Restano le prove con finestre vere:
- «Chiudi tutte le finestre» dalla barra delle applicazioni con due finestre di [z]f aperte e uno scambio dell'exe in corso
  (consenso di Windows aperto): una sparisce e aspetta, l'altra esce, e a scambio finito il processo finisce (la prova in
  `uscita-scambio-prova.cpp` simula le due finestre in sequenza, un solo `A`). (Claude, 21/12: non fatto. In z-f-dev lo scambio
  in corso si ha solo con il consenso di Windows aperto sul desktop sicuro, che i messaggi non raggiungono e che Claude non
  approva né rifiuta; lo stato non si mette da fuori: `uscita-scambio-prova.cpp` lo mette dentro il suo processo. Resta a
  Zyruel, con `prove\aggiornamento-cartella.py --consenso`.)
- un percorso di rete scritto in «Vai a» che si apre vuoto: nel registro compare «elenco: cartella vuota senza «.»»?
  (la riga è diagnostica; il caso non si riproduce qui, `prove\rete.ps1` chiede il consenso di Windows).

## Il confronto in una finestra sua: le correzioni del 162 (z-f-dev, dicembre 2026)

Provato con i messaggi alla finestra (`prove\confronto-messaggi-prova.py`: `locale`, `primo-clic`, `vedi`, `chiude-rinomina`,
`zip-rifiutato`; `confronto-ordine-prova.py`, `confronto-filtro-prova.py`, `correzioni-messaggi-prova.py esc-ricarica`): la
copia ←, il primo clic, la chiusura della finestra con una cartella di partenza rinominata da fuori (a o b), il rifiuto di `x.zip`.
Restano le prove che i messaggi non fanno (tasti e mouse veri, la finestra davanti):
- le prove a tasti veri riscritte per entrare da «Confronta con…» (Alt+C): (Claude, 21/12, passate: `confronto-prova.py` `stato`,
  `rilettura`, `vuote`, `contenuto`, `differenze`; `confronto-azioni-prova.py` `copia` e `mancante`; `confronto-messaggi-prova.py`
  tutte le prove; `confronto-ordine-prova.py`. `confronto-azioni-prova.py rete` fallisce 2 volte su 2, è lo script vecchio: voce di
  `da-sistemare.md`.) Restano `confronto-prova.py` `menu`, `allineate`, `misura-vista`, `misura-filtro-stato`, `seguente`,
  `cursore`, `gesti`, `gruppi`, `copia-differenze`, `contenuto-grande`, che si fermano finché le coordinate non sono
  rimisurate (voce di `da-sistemare.md`), `riquadri-prova.py` e le parti di `finestre-prova.py` che usano `Prova.davanti`
  (Claude, 21/12, passate alla prima: `finestre-prova.py impostazioni`, `tre`, `menu`, `persa`, `esterno`, `giri 10`);
- l'interruttore «Per contenuto» dopo Esc da un menu aperto da tastiera, con il mouse fermo sopra: non resta acceso;
- Invio senza una voce in «Confronta con…»: l'avviso; («Vai a» con una cartella chiamata `.zip`: Claude, 21/12, messaggi e
  foto, nessuna finestra nuova);
- il conto delle dimensioni delle cartelle e delle destinazioni dell'altro riquadro che riparte quando una cartella cambia
  nell'altro lato (costo non misurato a parte) (Claude, 21/12: colonne Destinazione e Dimensione dei due riquadri piene entro
  qualche secondo a finestra davanti; ordinando per Destinazione o per Dimensione l'attivazione dell'altro riquadro, subito e
  dopo 3 s, non sposta nessuna riga: l'unica differenza è la barra del cursore);
- Copia → con due file grandi della stessa dimensione (o di rete) e la finestra chiusa durante la rilettura: la rilettura smette,
  non si copia niente (`WinLive::gone` messo da `closeDeferred`: non provato, solo letto nel codice);
- un confronto per contenuto con una cartella che cambia di continuo (un download in corso), per vedere che il conto delle
  dimensioni non si ferma a ogni notifica.

## Lo schermo spento e le finestre nuove (prompt 149, z-f-dev, dicembre 2026)

La notte di stabilità del 20/12 non l'ha provato: a corrente Windows ha schermo e stand-by su «mai» e lo script chiede
solo `ES_SYSTEM_REQUIRED`, quindi lo schermo è rimasto acceso (stand-by: no, nessun evento e nessun buco nei
campioni). Da provare con Zyruel al PC, che dà il via (il monitor si riaccende da solo al primo movimento del mouse):
- spegnere il monitor con `WM_SYSCOMMAND`/`SC_MONITORPOWER` (valore 2) e lanciare `prove\stabilita.py --breve --forza`
  (circa 4 minuti, con `--exe` su una copia): le finestre nuove si aprono e si chiudono come con lo schermo acceso, e
  `attesa vsync lunga` e `Present lento` nel registro restano come nella prova breve (circa 20 righe, mediana 60 ms)
  oppure cambiano in modo che si capisce (il `Present` di una finestra con lo schermo spento). (Claude, 21/12: provato con
  il monitor spento per 70 s, `prove\stabilita.py --giri 5 --episodio 5 --avvii 1 --senza-finale --forza` su una copia, per
  non lasciarlo spento oltre un minuto, e riacceso con un movimento: 5 giri e un episodio di GPU persa, finestra nuova 9,6 ms
  di mediana, chiusa 1,8 ms, nessuna riga non normale e **zero** «attesa vsync lunga» e «Present lento» (con lo schermo
  acceso la breve ne ha circa 25 e due): con il monitor spento il vsync non aspetta. Resta la prova intera di 4 minuti e
  una notte con lo schermo davvero spento);

Provato il 20/12 da Claude con un programma di `prove\` (`prove\uscita-scambio-prova.cpp`: il codice vero di
`closeDeferred`, `closeIfIdle` e `appUpdateSwapEnded` con lo stato dello scambio messo come `updAdminStart`, su una
finestra vera nascosta): chiudere l'ultima finestra con lo scambio in corso la nasconde e la lascia in attesa, a scambio
finito (in ogni esito) si distrugge, con altre finestre aperte si chiude subito, con `UI.restartOnExit` si richiude
anche lei, un controllo (`UP_CHECKING`) non conta, e operazioni sui file e scambio insieme aspettano tutti e due. Provato
sul codice di prima: 5 punti falliscono. Restano da provare **col consenso di Windows vero**, con Zyruel al PC che
clicca (il consenso è sul desktop sicuro: i messaggi non lo raggiungono):
- `prove\aggiornamento-cartella.py --consenso` (e `--rifiuto`) con [z]f al posto del programma minimo: lo scambio reale
  non è mai stato provato con una finestra di [z]f da chiudere;
- con la versione nuova in una cartella protetta e il consenso **ancora aperto**, chiudere l'ultima finestra di
  z-f-dev (×): la finestra sparisce, il processo resta (Gestione attività), e dopo il «Sì» o il «No» esce da solo, con
  l'exe nuovo al suo posto dopo il «Sì» e quello di prima dopo il «No»;
- «finestra nascosta in attesa, poi riavvio» (da leggere nel codice prima: `restartBegin` ritorna per una finestra già
  in attesa e `updRestartAll` non ha finestre da riaprire): chiusa l'ultima finestra col consenso aperto, dopo il «Sì»
  il processo esce da solo con l'exe nuovo al suo posto, e da solo non si riapre; il caso serve a vedere se è questo
  che si vuole (con la finestra nascosta chiusa dall'utente a mano dopo un aggiornamento nessuno si aspetta il riavvio);
- con due finestre dello stesso processo e il consenso aperto: chiudere una esce subito, chiudere l'altra aspetta;
- con `--new-window`: un secondo processo non sa dello scambio del primo, e chiudere le sue finestre non lo aspetta
  (DESIGN §7, «Versione e aggiornamento»).
- `prove\stabilita.py --breve` con la copia in coda di `z-f-crash.txt` (`controlla_crash`, adattata nel 158): non
  rifatta nella revisione del 158, perché il PC era in uso (l'attività di tastiera e mouse era di pochi secondi).
  Si prova con un crash vero della build di prova, con gli altri processi di z-f-dev chiusi per PID. (Claude, 21/12: la
  `--breve` con `--exe` su una copia passa, 12 giri, 3 episodi ok, 3 avvii ok, crash forzato per PID con ripresa di
  `schede.txt` ok, «Nessun cedimento registrato»; manca solo un cedimento vero che scriva `z-f-crash.txt`.)

## Il confronto per contenuto e le cartelle con differenze (prompt 148, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con messaggi alla finestra e foto (`prove\confronto-prova.py contenuto|differenze|contenuto-grande`),
su cartelle finte: in tutte e due i modi le sottocartelle dicono «uguale» o «con differenze» come attese (data diversa,
byte diversi, file mancante), un file riscritto sul disco si rifà da solo, 10.000 coppie di file in 20 cartelle (due
con una differenza) in 4,4 s sul thread di sfondo, F12 e registro senza righe nuove. Rifatto nella revisione del
19/12 (`prove\confronto-prova.py contenuto|differenze|contenuto-grande [ordina]|contenuto-100k|menu-contenuto|
interrompi spegni|su|copia-differenze|rete-differenze|rete-contenuto`, foto guardate): il clic sulla voce
«Confronta per contenuto» (spunta, avviso, il confronto si rifà, e toglierla lo rifà); la navigazione e lo
spegnimento durante la lettura di 100.000 file fermano il thread (i thread del processo tornano a quelli di prima);
Copia → con una cartella «con differenze» e un file diverso copia il file e dice «1 saltata»; a 100%, 175% e 200%
«con differenze» sta nella colonna Stato; su `\\localhost\C$` senza «per contenuto» le cartelle comuni dicono «non
verificata» subito e con «per contenuto» la visita parte; con l'ordine per Stato le cartelle con differenze salgono
in cima mentre il thread lavora e il cursore resta dov'è; 100.000 file: preparazione sul thread UI 4,9 ms (era
32,8 ms), registro senza righe. Resta da provare: un file solo online (OneDrive) e un `.zip` aperto, «non
verificata» (non c'è un file online su questo PC); un rettangolo di selezione durante la visita con l'ordine per
Stato (da-sistemare); AltGr e tastiera vera restano come prima.

## Il confronto: Copia → e Copia ← (prompt 147, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con messaggi alla finestra, voci del menu della lista e foto, su cartelle finte
(`prove\confronto-azioni-prova.py prepara`): copia in tutti e due i versi con la data di modifica conservata, una
diversa sostituita con la vecchia nel Cestino, una cartella contro un file saltata, Annulla e Ripeti, la cartella
mancante dall'altra parte creata e il riquadro rifatto, «Niente da copiare» sulle sole «uguale». Rifatto nella
revisione del 19/12 con i **tasti veri** (`prove\confronto-azioni-prova.py copia`, `mancante`, `sotto`, `rete`,
PC fermo da 20 s): la prima volta Ctrl+Alt+→ e ← non facevano niente (con Ctrl e Alt Windows manda
`WM_KEYDOWN`, non `WM_SYSKEYDOWN`; corretto in `input.cpp`) e ora funzionano, in tutti e due i versi, con Annulla e
Ripeti; a riquadri uno sopra l'altro → va da sopra a sotto, la voce del menu dice ↓ e il tasto resta Ctrl+Alt+→
(foto; ramo poi tolto, prompt 171: i riquadri del confronto stanno sempre affiancati); l'avviso intero si legge con i riquadri larghi (2536 px); sulla condivisione `\\localhost\c$` (senza
Cestino) una «diversa» la cui origine è aperta senza condivisione, o con Annulla nella finestra «File in uso»,
lascia la vecchia dov'è e nessun file `.z-nuovo`; liberata l'origine la sostituzione riesce e l'avviso dice «senza
Cestino: non si annulla». Resta solo: AltGr + freccia su una tastiera con AltGr (italiana) non deve copiare
(l'Alt destro non conta, dal codice; non provato: serve la tastiera vera), e il giudizio di Zyruel.

## Esc su un file premuto: il cursore (prompt 152, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con messaggi alla finestra (WM_LBUTTONDOWN, Esc, WM_LBUTTONUP) e foto: premuto su un file
già selezionato con due file selezionati e il cursore sul secondo, Esc rimette il cursore sul secondo (col sinistro e
col destro, senza menu al rilascio); senza Esc il rilascio porta selezione e cursore sul file premuto. Provati anche
il 19/12 (revisione del 152, stessi messaggi e foto): Esc nell'anteprima di una cartella (`DD.preview`, due voci
selezionate, cursore sulla seconda: premuto sulla prima il cursore va lì, Esc lo rimette sulla seconda) e Esc durante
l'estrazione da uno zip (`lungo.zip` con un `big.bin` da 3 GB di zeri, circa 2,4 s di estrazione: Esc 0,5 s dopo
la pressione e lo spostamento), nella lista e nell'anteprima dello zip, con lo stesso esito. Resta solo il giudizio
di Zyruel col mouse vero.

## Il confronto: le righe vuote, lo scorrimento comune e i gesti (prompt 146c, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con messaggi alla finestra e foto (`prove\confronto-prova.py vuote`, `gesti`,
`gruppi`, `scorri`, `allineate`, `schede`), con due cartelle finte da 120 nomi a posti alternati e con
due da 100.000 voci: «manca» in grigio senza tinta, rotellina nel riquadro attivo e nell'altro, Pag↓,
Fine e Home con le righe a paro, il clic su una riga vuota (la selezione resta), il rettangolo che parte
da una riga vuota e scorre da solo, Ctrl+C / F6 / Ctrl+V, il trascinamento con Ctrl su una riga vuota
dell'altro riquadro, Canc e Ctrl+Z, F2, la ricerca scrivendo, Invio su una cartella, i gruppi per Stato,
100.000 voci per lato con F12 (frame 0,28 ms mediano, 0,56 ms al 99%). Restano: il tasto destro su una
riga vuota (il menu deve essere quello dello spazio vuoto della lista); il tooltip e l'anteprima col
cursore accanto a righe vuote; la finestra a 100% (da rifare con `prove\dev.bat --scala=1`, perché
`ZF_SCALA=1` non basta); il tema chiaro; Pag↑/↓ che con righe vuote tra le voci muovono il cursore di
una pagina di posti. Il clic sul riquadro non attivo con ordini diversi è deciso e fatto (prompt 157), provato con
`prove\confronto-messaggi-prova.py primo-clic` e `doppio-clic`.

## Il confronto: lo stato di ogni voce (prompt 145, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con messaggi alla finestra, a 175%, tema scuro (`prove\confronto-prova.py stato`,
`scioglie`, `menu`, `misura`; `prove\confronto-stato-prova.cpp` per lo stato contro una tabella hash):
Alt+C accende e spegne, la colonna Stato e la tinta ambra e verde, lo stato che si rifà con un file nuovo,
lo scollegamento che spegne il confronto, l'ordine per Stato (differenze prima), il menu delle colonne
(Stato spuntata e spenta), il filtro dell'imbuto con i conteggi, «Diversi» come filtro solo-differenze, i
gruppi per Stato, una rilettura col filtro acceso (la selezione resta), 100.000 voci per lato (F12:
2,1 ms sul thread, 2,5 ms di copia). Restano: il tema chiaro (la tinta e il testo `C_DIM` sopra la
tinta, dove i contrasti calcolati sono 5,0–5,1:1); la finestra a 100% (la prova con `ZF_SCALA=1` ha dato la
stessa finestra di 175%, quindi non conta: da rifare con `prove\dev.bat --scala=1`); Alt+C senza
collegamento (l'avviso «Impossibile confrontare…»); il menu delle schede con la voce «Confronta» grigia
senza collegamento e con la spunta quando è acceso; una cartella che cambia di continuo (Download) col
confronto acceso: la colonna e la tinta non lampeggiano a ogni rilettura.

## I gruppi della barra laterale nella banda (prompt 143, z-f-dev, dicembre 2026)

Provato il 19/12 da Claude con messaggi alla finestra, a 100% e a 175%: barra aperta con ☆ e il monitor e i
nomi allineati; barra chiusa con i due glifi sotto i profili; clic su ☆ (menu dei preferiti), su una
cartella (si apre nel riquadro attivo), su un file (si apre con la sua app); clic sul monitor (menu con
«Questo PC», il separatore e le unità), su un'unità e su «Questo PC»; Esc chiude. Restano le prove
col mouse vero, a PC libero: il tooltip dei due glifi (nome e «Clic per aprire…»); il fondo che
entra in dissolvenza al passaggio e che si spegne dopo una scelta o Esc a mouse fermo sul menu
(`hoverFollowList`); con un preferito-file `.lnk` o `.exe` su una condivisione di rete spenta il menu
si apre subito, senza l'icona del tipo (`iconForFile` con `sideOff`); la barra riaperta da un'altra
finestra mentre il menu è aperto lo chiude; a carattere grande e finestra bassa il glifo del
monitor non copre ⚙.

## La memoria e la CPU a riposo (prompt 112, z-f-dev, dicembre 2026)

Provato il 17/12 da Claude con i messaggi alla finestra e `prove\memoria.ps1`: albero di 3000
livelli (+0,3 MB), totali identici, un file che cambia (5 cartelle contate dopo 130 s), il ritorno su
una scheda (15), build MSVC e zig senza avvisi.

Misurata il 21/12 (Claude, `z-f-dev.exe --new-window` ridotto a icona, `memoria.ps1 -Every 1 -For 600`, 441
campioni): working set privato 19,4–22,3 MB (sotto 30, nessun picco sopra 40); CPU 100% di un core fra 3 e 10 s
dall'avvio, poi 0,04% in media. Alt+P mandato 6 s dopo l'avvio, non verificato con una foto (la finestra è ridotta):
il 100% dei primi secondi è avvio, non riposo.

## Il motore: l'avviso a comparsa (prompt 126, motore-minimo, dicembre 2026)

Provato il 18/12 da Claude con `--prova-avviso` (un thread guarda la finestra) a 100%: il fuoco non
cambia, `WS_EX_NOACTIVATE`, a 16 px dall'angolo in basso a destra, 35 px con un avviso e 62 con due col
bordo in basso fermo, un clic (messaggio) toglie la prima riga, sparisce 4,6 s dopo il primo; foto
dell'angolo con i due avvisi; `build.bat motore` senza avvisi (MSVC e zig). Il 18/12 (prompt 133) anche:
due clic ravvicinati (sullo stesso punto il secondo non fa niente, su un altro toglie un'altra riga), la
foto dell'angolo con due avvisi uguale a prima, e col cursore vero sopra l'avviso per 6 s (oltre la sua
scadenza) resta visibile e a cursore uscito sparisce dopo 3,75 s.

Col mouse e la tastiera veri il 21/12 (Claude, `prove\motore-mouse.py`, `SendInput` a 100%, PC fermo): la riga
sotto il mouse si accende (foto dell'angolo con e senza mouse); un clic toglie una riga, un doppio clic sulla stessa
ne toglie una sola, due clic a 150 ms su due righe ne tolgono due; sette Ctrl+N di fila: al massimo cinque righe
(143 px), il bordo in basso fermo; con una finestra davanti che non è la nostra (un campo di testo in un programma
di prova) il testo continua a entrare mentre l'avviso è sullo schermo, e un clic sull'avviso non porta via il fuoco.
Resta da guardare a occhio solo il lampo del fondo mentre la finestra cresce (non si vede in una foto).

## ⚙ in fondo alla barra laterale e la banda (motore-minimo, dicembre 2026)

Provato il 17/12 da Claude con `prove\finestra-prova.py` a 100%: foto con la barra aperta e con
`--barra-nascosta`, clic su ⚙ nei due stati (l'avviso), tasto destro su ⚙ (nessun menu), `build.bat
motore avvio` senza avvisi.

Col mouse e la tastiera veri il 21/12 (Claude, 100%): Ctrl+B con il mouse fermo su ⚙, nei due sensi: ⚙ resta
evidenziato (foto prima, dopo e al ritorno); con la finestra 700 × 250 e la rotellina sulla barra le voci scorrono e
finiscono sopra la barra in fondo, niente sotto ⚙.

## Disegno, menu, tooltip e avvisi nel motore (prompt 068, z-f-dev, dicembre 2026)

Provati il 10/12 dalla sessione, con la build di prima e la nuova, senza la finestra davanti (davanti
c'era una finestra di sistema di Windows: tasti e clic mandati come messaggi alla finestra di prova,
catture con `PrintWindow`): pixel uguali nella lista, nel menu della lista aperto col tasto Menu e con
la voce attiva spostata da tastiera, nell'avviso "Un nome non può contenere…", nella tendina dei
profili (aperta, voce attiva, casella del nome, profilo creato con i glifi sulla voce attiva) e nel
menu del launcher (processo solo per il menu); "menu contestuale: apertura" in F12 0,015 ms con tutte
e due. Avvio e frame come prima (`avvio-confronto.sh`, 10 giri).

Col mouse vero (Claude, 10/12, z-f-dev a 100%, `SendInput` a piccoli passi e catture nel processo),
passati: il tooltip su file, cartella, unità, scheda e ⚙, tra 400 e 600 ms dall'arrivo, subito
passando alla voce vicina, chiuso da un tasto e dalla rotellina, assente con un menu aperto; il menu
col tasto destro, la voce sotto il mouse accesa, il clic che la esegue ("Nuova cartella"), la
rotellina sul menu della lista in una finestra alta 300 px (scorre fino in fondo, la lista dietro
resta ferma). Dopo un clic sulla voce, col mouse fermo, il tooltip ricompare entro 100 ms, come
nella build di prima del 068: in `docs/z-f/da-sistemare.md`, "Da decidere".

## Riquadri, fase 3: dividere, disegnare e attivare (z-f-dev, dicembre 2026)

Dal prompt 041 (NOVITA 1.0.0-beta.13, "Riquadri affiancati"). Compilato senza avvisi con MSVC
l'8/12. Provato da Claude l'8/12 con lo schermo (z-f-dev MSVC, 100%): divisione a destra e in
basso fino a 4 riquadri, ognuno naviga da solo (doppio clic, barra laterale sul riquadro attivo);
clic che attiva; F6; Ctrl+W e × sull'ultima scheda chiudono il riquadro e il vicino prende lo
spazio; bordi verticale e orizzontale trascinati e doppio clic (metà e metà); la finestra si
trascina dalla fila di schede del riquadro in alto a destra; finestra stretta: avviso "troppo
stretto" e la finestra non si stringe sotto i minimi; rotellina su un riquadro non attivo; frame
con 4 riquadri (mediana 0,18 ms, ARCHITETTURA "Riquadri"). Provato da Claude il 9/12 con lo
schermo (z-f-dev MSVC, 100%, `prove/cartella.sh`, 3 e 4 riquadri): Shift+F6 torna al riquadro
precedente e dal primo salta all'ultimo; "Vai a" (Ctrl+P) si apre sul riquadro attivo e la cartella
scelta si apre lì; Nuova cartella e Incolla (copiato da un altro riquadro) agiscono sul riquadro
attivo e non sugli altri; tasto destro su una voce di un riquadro non attivo lo attiva e apre il
menu della voce; clic centrale su una cartella di un riquadro non attivo lo attiva e apre la
scheda in sottofondo; anteprima in basso in un riquadro diviso in basso: lista, barra di stato,
anteprima e sua barra dentro il riquadro; ingrandire e ripristinare con 4 riquadri: bordi come
prima; cartella lenta (`ZF_LETTURA_LENTA=4000`) aperta in un riquadro non attivo: "caricamento…"
nella sua barra e la lista arriva lì, il riquadro attivo non cambia (la rotella di punti non
l'ho guardata da vicino). Le miniature in Icone in un riquadro non attivo non sono più l'icona
della shell: dal prompt 042 compaiono in tutti i riquadri (visto il 9/12). Niente resta aperto
in questa sezione.

## Giunzione rinominata, code delle miniature con più finestre (z-f-dev, dicembre 2026)

Da `docs/z-f/da-sistemare.md` (NOVITA 1.0.0-beta.13). Compilate senza avvisi con MSVC e zig il 4/12.
Provato da Claude il 4/12 senza schermo (z-f-dev ridotta a icona, il titolo letto dal processo):
una giunzione aperta e rinominata da fuori segue il nome nuovo (la build di prima andava alla
destinazione); una cartella dentro una giunzione, rinominata, resta sul percorso con la giunzione;
una cartella normale rinominata segue come prima; una giunzione rinominata col nome della sua
destinazione resta nella cartella sopra; con una `subst` (`Q:`) una rinomina di sole maiuscole
resta su `Q:\…`. Le code: misurate a parte
(`prove\coda-miniature-misura.cpp`), stesse richieste nello stesso ordine. Provato da Claude il 9/12
con lo schermo (z-f-dev MSVC, 100%): due finestre affiancate in Icone piccole (40%, non 20%) sulla
stessa cartella di 1500 file (`griglia-prova.py 0.5`), scorse una dopo l'altra con la rotellina: le
miniature arrivano in tutte e due e nessuna resta vuota; il registro non ha frame lenti nuovi
(solo "attesa vsync lunga"). Provato da Claude il 18/12 (prompt 138) con `Z:` su `\\127.0.0.1\C$`
(`DRIVE_REMOTE`, senza amministratore): una giunzione con la destinazione in un'altra cartella,
aperta e rinominata da `Z:`, la lista segue il nome nuovo; una cartella su `Z:` rinominata cambiando
solo le maiuscole resta su `Z:\…` senza avviso. Con la destinazione accanto alla giunzione la lista
andava alla destinazione, anche in locale: corretto lo stesso giorno (`entryIsLink`, `watch.cpp`), e
`prove\giunzione-prova.py` prova 8 casi, in locale e su `Z:`. Niente altro resta aperto in questa
sezione.
