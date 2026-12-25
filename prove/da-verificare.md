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

## Rilascio sulla cartella che si sta rinominando (prompt 202, z-f-dev, dicembre 2026)

Non provato: i messaggi non fanno un trascinamento. Con `Prova.trascina` e `Prova.explorer`, a PC libero:
- F2 su una cartella di prova, scrivi un nome nuovo, poi da una finestra di Explorer aperta dalla prova trascina col
  destro un file finto sulla sua riga: il nome si applica, nessun menu, il file non si copia e non c'è errore di Windows.

## Maiusc+Canc vero durante una copia nella stessa cartella (prompt 199, z-f-dev, dicembre 2026)

Provato a messaggi con la shell finta (`destinazione-vaia-prova.py`). Resta, con lo schermo:
- un file grande di prova copiato da un'altra finestra, in una cartella di prova ordinata per Destinazione: Ctrl+V senza
  cliccare e, durante la copia, Maiusc+Canc (agisce sulla voce già selezionata, un file finto), **No** alla conferma di
  Windows: alla fine il cursore va sulla copia; con **Sì** resta dov'è.

## Il menu si chiude se cambiano i suoi file (z-f-dev, dicembre 2026)

Provato a messaggi (`menu-lista-prova.py`, con Cestino e appunti finti): rinomina da fuori, file diventato cartella,
altri file cambiati, lista dell'anteprima, «Annulla» che cambia, finestra del confronto, tasto Menu tenuto. Resta,
con lo schermo o con cartelle grandi (nei file di prova totali e confronto finiscono prima che il menu si apra):
- un filtro per Dimensione mentre arrivano i totali delle cartelle, un filtro per Stato mentre il confronto finisce:
  il menu aperto su una voce che il filtro toglie si chiude, su una che resta no;
- due cartelle selezionate, lista per Dimensione, i totali che le scambiano sotto il menu: si chiude («Confronta»
  metterebbe a sinistra l'altra);
- col mouse vero: dopo la chiusura da sé, col mouse fermo, la riga sotto è di nuovo accesa e il tooltip torna.

## Appunti in ritardo sotto un menu (z-f-dev, dicembre 2026)

Provato a messaggi su una copia con gli appunti finti (`filtro-casella-prova.py --finti`): incolla nella casella e
nella lista (anche dell'anteprima) a menu aperto, taglio non riuscito, tendina dei profili; il `WM_CONTEXTMENU` del
rilascio del tasto Menu lo manda la prova. Resta, con lo schermo:
- il tasto Menu vero su una voce: il menu si apre una volta, al rilascio resta, Esc lo chiude e il tasto lo riapre.

## Zip in «Vai a» e ordine per Destinazione (prompt 180, z-f-dev, dicembre 2026)

Provato a messaggi: la riga dello zip (nome, percorso, tra virgolette), «Esegui» coi parametri, Invio anche prima
dell'esito, clic centrale, Tab; le righe ferme con il tasto premuto (lista, finestra del confronto), lo scorrimento
che resta col cursore fuori vista (anche con la barra trascinata; dal 186, se si vedeva lo segue, dal 191 solo se
il cursore è stato mosso: `destinazione-vaia-prova.py`) e il cambio di scheda mentre il riordino aspetta. Resta, con lo schermo:
- in «Vai a», Ctrl+Invio sulla riga di uno zip: si apre in una nuova scheda.
- (191) con un'unità di rete (`prove\rete.ps1`, il consenso lo accetta Zyruel; un percorso di rete non basta: la
  sua destinazione c'è già quando la lista arriva), Questo PC ordinato per Destinazione in una finestra bassa:
  entrandoci con un clic la lista resta in cima e la voce selezionata è la prima in vista, anche se quella su cui
  nasce il cursore, mai mosso, finisce più in basso (194); lo stesso dopo F5.
- (194) con gli appunti veri: copiato un file grande, rientrare nella sua cartella ordinata per Destinazione (cursore
  mai mosso) e Ctrl+V senza toccare altro. Anche se il riordino o una rilettura spostano la selezione a copia in
  corso, alla fine il cursore va sulla copia «nome (2)».
- (revisione 194) lo stesso, ma durante la copia Canc sulla voce selezionata (un file di prova): alla fine il cursore
  resta dov'è e l'avviso dice «Copia creata». In ordine per nome, lo stesso con Canc: resta dov'è anche lì.

## La casella del filtro in [z]f (prompt 177, z-f-dev, dicembre 2026)

Provato a messaggi (`filtro-casella-prova.py`): lista, anteprima, schede, riquadri, selezione col mouse simulato,
Ctrl e Maiusc con lo stato dei tasti della sola finestra di prova. Restano le prove con mouse, tastiera e appunti veri:
- sopra il campo (lista e anteprima) il cursore per scrivere, non sulla ×, e resta mentre si trascina fuori dal campo;
  con l'anteprima in basso, sul bordo che copre il fondo del campo c'è ↕ e il trascinamento cambia l'altezza;
- un clic nel campo, poi AltGr (€, @), un accento con il tasto morto, Ctrl+C, Ctrl+X e Ctrl+V con gli appunti veri,
  nella lista e nell'anteprima; Ctrl+Shift+V lì non fa niente, anche con dei file copiati;
- con la tastiera italiana, dalla lista, dalla casella e in una rinomina: AltGr+5 ed E (€), AltGr++ (]), con due
  schede aperte, scrivono e basta (né cambio di scheda né testo più grande);
- il tooltip del campo: «Clic per modificare il testo» su una riga sua, intera; con il campo strettissimo niente ×;
- con la casella attiva, spostare la finestra dalla barra del titolo la lascia attiva.

## Confronto: righe ferme durante un gesto (prompt 171, z-f-dev, dicembre 2026)

Provato a messaggi: rettangolo, voce premuta, clic ripetuti col sinistro e col destro (`confronto-messaggi-prova.py
lotto-gesto`), totali delle cartelle in arrivo coi gruppi per Dimensione (`lotto-totali`). Restano, col mouse vero e
con l'ordine per Stato e il contenuto in calcolo:
- un file trascinato sopra la finestra del confronto (da un'altra finestra): le righe non si muovono; lasciato o portato
  fuori, si riordinano;
- tasto destro tenuto su una riga vuota (o il secondo clic di un doppio clic destro tenuto) per qualche secondo: le
  righe non si muovono, al rilascio il menu è quello di ciò che era sotto il mouse, poi si riordinano. Anche rilasciato
  fuori dalla finestra: si riordinano (i messaggi non cambiano lo stato dei tasti, quindi le prove non lo vedono).

## Il motore: il campo del filtro come casella (prompt 174, motore-minimo, dicembre 2026)

Provato con i messaggi alla finestra (`motore-minimo.exe --prova-filtro`, con appunti finti). Restano le prove con
mouse e tastiera veri, in `build\motore-minimo.exe`:
- sopra il campo del filtro il cursore per scrivere, non sulla ×, e resta mentre si trascina fuori dal campo;
- un clic nel campo, poi Maiusc e Ctrl con le frecce, AltGr (€, @), un accento con il tasto morto, e Ctrl+C e
  Ctrl+V con gli appunti veri.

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

## Correzioni prima della 1.0.0-beta.15 (z-f-dev, dicembre 2026)

Provato il 18/12 da Claude con messaggi alla finestra (PC in uso, niente schermo): Esc con la pressione
sulla destinazione di un collegamento non la apre e rimette la selezione (il clic di controllo la apre);
destro premuto, Esc, rilascio: nessun menu; rotellina durante il rettangolo col mouse sulla barra
laterale: scorre la lista; destro su ▯ e sul pulsante dei profili con due riquadri, anche con un menu
aperto: il riquadro attivo resta; lo stesso col tasto laterale Indietro su ▯ e sui profili (nella lista
del riquadro non attivo invece lo attiva); il tasto laterale Indietro sulla presa del bordo della barra
laterale e su quella tra i due riquadri: il riquadro attivo resta. Il menu del launcher con `z-f-dev --icona` e `icona-prova.py`:
un clic lontano dal cursore (per il motore un gesto della tastiera) apre il menu con la prima voce
evidenziata, a [z]f spento (`--menu=x,y,1`) e acceso (`.menu` al processo principale, anche da un
`--menu=x,y,1` avviato a mano); il clic nel punto del cursore e il destro no. Con la tastiera vera
(Zyruel al PC, il menu fotografato da `finestra-prova.py` appena compare): Win+B, frecce, Invio, Spazio e
Invio tenuto 2 s aprono il menu con la prima voce evidenziata, a [z]f spento (`--menu=x,y,1`) e acceso (il
menu nel processo principale); Invio tenuto non sceglie; il clic vero del mouse sull'icona no.

Il 22/12 (Claude, prompt 172, col mouse vero e con messaggi): trascinamento col destro da uno zip grande
(il clic sinistro su un'altra scheda non fa niente, Esc ferma l'estrazione e al rilascio non si apre
nessun menu; con uno zip di un solo blocco Deflate l'estrazione non si ferma: `da-sistemare.md`);
avvisi di due estrazioni nei due riquadri e chiusura del secondo (con un «Copia» e l'apertura di uno
zip nello zip: un secondo «Copia» annulla la prima estrazione, com'è voluto); menu dell'icona col
carattere più grande; copia lunga con F6 e ×.

- [ ] Due riquadri, il destro non attivo su una cartella di prova (anche nell'anteprima di una sua
  sottocartella): file trascinati **da Esplora file** sul riquadro non attivo. L'avviso, se c'è, è
  nella sua barra, non in quella del riquadro attivo (una copia riuscita di un file visibile non ne
  dà); con la sottocartella in anteprima su `\\127.0.0.1\c$\…` l'anteprima si rilegge.
  (Claude, 22/12: passato trascinando da una seconda finestra di z-f-dev, anche con l'anteprima della
  sottocartella riletta e con «Copia creata…» nella barra di destra, con Ctrl e un filtro; resta
  Esplora file come origine.)

## Contorni a 1 px dal 200% (ciclo di correzioni, gruppo B, z-f-dev, dicembre 2026)

Provato il 18/12 da Claude con messaggi alla finestra e `--scala=2`: il contorno del cursore della lista
(motore, `tableCursorDraw`) è di 1 pixel, quello dell'interruttore spento di 2 (l'eccezione scritta in
DESIGN comune §7). Il trascinamento di file passa da `SHDoDragDrop`, che i messaggi non raggiungono.

- [ ] Con il mouse vero e `--scala=2`: trascinando dei file sopra l'anteprima di una cartella il bordo della
  destinazione (`drawDrop`, `drag.cpp`) è di 1 pixel; a 100% e 175% è come prima. (Claude, 21/12, `SendInput`, due
  finestre di z-f-dev a 1272 px, file trascinato dalla seconda e annullato con Esc sul bersaglio: sopra una riga
  (cartella «sotto»), sopra lo spazio vuoto di una cartella vuota e sopra una voce della barra laterale il bordo è di
  1 pixel (colonna di pixel `58,142,208` isolata tra fondo e riga); l'anteprima non è stata provata: a quella larghezza
  non compare.)

## «Vai a»: Invio aspetta l'esito della verifica (prompt 111, z-f-dev, dicembre 2026)

Provato il 18/12 da Claude a 100% con messaggi alla finestra (`finestra-prova.py`, i caratteri e Invio di
seguito senza pause): `cmd /c mkdir` parte con Invio subito dopo il testo (con la build di prima no: si
apriva la cartella utente), Esc annulla l'attesa, un testo riscritto dopo Esc non aspetta, un server che non
risponde (`\\192.0.2.1\…`) mostra l'anello e dopo 1,5 s apre la voce (registro: 1513 ms).
`prove\vai-a-esegue-prova.exe` 0 casi sbagliati. I messaggi non provano il mouse vero né Ctrl.

- [ ] Con il mouse vero, la verifica in corso con due righe (serve un server lento vero, o un
  suggerimento che arriva mentre aspetta: con `\\192.0.2.1\prova` la lista ha una riga sola): un clic su un'altra riga
  cambia la scelta e sposta l'anello; il mouse che passa su altre righe durante l'attesa non sposta l'anello.
  (Claude, 21/12, `SendInput`, `\\192.0.2.1\prova`: Ctrl+Invio, il clic sinistro e il clic centrale sulla riga
  durante l'attesa aspettano con l'anello e poi aprono la scheda «prova» (Ctrl+Invio, centrale) o avvisano
  «Percorso…» (sinistro, il server non c'è).)
- [ ] Con una condivisione lenta vera (la rete di prova del prompt 138, se c'è): l'anello compare dopo
  150 ms, e Invio apre la voce a 1,5 s se il server non risponde; con la verifica finita in tempo lancia.
- [ ] Invio premuto su una voce che non è la prima mentre la verifica è in corso: resta quella voce anche se
  poi arriva «Esegui» (provato solo con la prima voce e con la lista vuota; serve la lista con due righe, come
  sopra).

## Il motore: correzioni prima della 1.0.0-beta.15 (motore-minimo, dicembre 2026)

Provato il 18/12 da Claude a 100%, con i messaggi: `--prova-popup` (14 casi: Invio sceglie la prima voce
solo se il menu è aperto dalla tastiera; con la ricerca Alt+lettera, F10 e Alt+F4 chiudono, Alt e
Alt+Maiusc da soli, una lettera e Alt+tastierino no; Invio ripetuto non sceglie; il mouse fermo non toglie
la prima voce; senza ricerca Alt+Invio chiude), `--prova-icona` (anche Invio come `NIN_SELECT` col cursore
lontano: la prima voce evidenziata), `--prova-avviso` (il terzo clic veloce toglie una riga), `--prova-testi`
(un thread che non parte nel menu a comparsa: solo la riga del registro). Con la tastiera e il mouse veri
di Zyruel: Invio sull'icona evidenzia la prima voce, il clic no; Invio tenuto 2 s sull'icona (`--icona`) apre
il menu dalla tastiera con la prima voce evidenziata e non la sceglie. Nel menu con la ricerca
(Ctrl+Maiusc+P), tastiera vera: dopo Alt+Maiusc la casella riceve «doc» (prima «d» filtra le voci), Alt+A e
F10 chiudono il menu. Nell'avviso a comparsa (cinque Ctrl+N), clic veri sulla riga in fondo registrati col
tasto e l'altezza ogni 5 ms: il primo toglie una riga, il secondo (194 ms dopo, 2 px) niente, il terzo
un'altra; un quarto 483 ms dopo ma spostato di 3 px (fuori dal rettangolo del doppio clic, 4 × 4) ne toglie
un'altra. `build.bat motore avvio` senza avvisi.

Alt+0200 con i tasti del tastierino veri (21/12, Claude, `SendInput`): la casella riceve «È» e il menu resta aperto.

- [ ] Con due lingue della tastiera, Alt+Maiusc cambia lingua e la casella riceve la parola dopo (provato con
  una lingua sola; qui ce n'è una).

## Il motore: l'icona nell'area di notifica (prompt 130, motore-minimo, dicembre 2026)

Provato il 18/12 da Claude a 100% con `--prova-icona` (l'icona nell'area, un tasto destro e un clic mandati
alla sua finestra aprono il menu a comparsa, la finestra è tolta alla chiusura) e `--solo-icona` (pronta in
16–21 ms, 1,8 MB, un secondo avvio che esce, il clic che lancia il processo solo menu, `--chiudi-icona` da
un altro processo); `build.bat motore` senza avvisi (MSVC e zig). I messaggi non provano il mouse vero.

- [ ] `build\motore-minimo.exe --icona`: il tasto destro sull'icona vera apre il menu a comparsa dove si è
  cliccato, e il menu prende la tastiera (frecce, Esc). (Il clic sinistro, Invio e Spazio provati da Zyruel il
  18/12: un menu per gesto, Esc lo chiude.)
- [ ] Dopo la chiusura della finestra l'icona sparisce dall'area di notifica (passare il mouse sull'area:
  nessuna icona fantasma). La prova automatica vede solo che la finestra dell'icona non c'è più.
- [ ] Riavviare Explorer con l'icona accesa: l'icona torna da sola (`TaskbarCreated`).
- [ ] Con più schermi, l'icona nell'area dell'altro schermo: il menu si apre nello schermo del clic.

## Il launcher nel menu a comparsa del motore (prompt 127, z-f-dev, dicembre 2026)

Provato il 18/12 da Claude con messaggi alla finestra (`z-f-dev-popup`) e processi veri, a PC fermo:
[z]f spento (`--menu=300,300`) e acceso (`--principale`): Esc, un clic fuori (messaggio con
coordinate fuori dal pannello), Fine + Invio ("Chiudi" senza icona: niente), Giù ×5 + Invio (Immagini:
con [z]f acceso una scheda nuova nella finestra, con [z]f spento un [z]f nuovo con la cartella), un
file che non c'è (Giù + Invio: l'avviso rosso nella barra della finestra di [z]f), il doppio clic
dall'icona (`icona-prova.py clic 300 300 2`: un menu solo, Esc lo chiude, "Chiudi" ferma l'icona),
**Nuova finestra** e **Opzioni…** (acceso: una finestra in più ciascuna; spento: un [z]f nuovo ciascuna;
il pannello delle opzioni aperto non è stato guardato, solo il numero di finestre);
la foto della finestra, prima e dopo, ha gli stessi pixel; build MSVC (anche `prove\tabella-misura.cpp`) e
zig senza avvisi. Misure in ARCHITETTURA, "Il launcher".

- [ ] Un preferito su un'unità di rete o ottica (`PopupItem::slow`): il menu si apre subito e l'icona
  arriva dopo, senza fermare le icone di una finestra di [z]f aperta.
- [ ] Memoria del processo solo menu rimisurata (`prove\memoria.ps1`): il 9/12 erano 34,5 MB di working
  set e 20,3 MB di privata col menu di prima.
- [ ] Il carattere scelto a mano (`dimensione=16` in `impostazioni.txt` di `z-f-dev`): il menu nel
  processo solo menu ha lo stesso corpo di una finestra (`settingsLookRead`). Il tema `chiaro` con
  Windows scuro è stato provato con una foto (colori giusti); il lampo del fondo prima del primo frame,
  che il motore ora evita col fondo della classe della figlia, non si vede in una foto: da guardare a
  occhio.

## ⚙ in basso, ▯ per primo e la banda (prompt 117, z-f-dev, dicembre 2026)

Provato il 17/12 da Claude con `prove\finestra-prova.py` a 100% (984 × 672): foto con la barra aperta
e chiusa, con un riquadro e con due (Dividi a destra dal menu della scheda), e con la barra dei tempi
accesa (la barra in fondo della barra laterale è allineata a quella di stato); clic su ⚙ nei due
stati (si apre il pannello delle opzioni), sui profili nella banda (si apre la tendina), su ▯
(mostra e nasconde, nello stesso punto), su uno spazio vuoto della banda (niente); build MSVC e zig
senza avvisi. Il pallino su ⚙ è in `prove/solo-zyruel.md`.

- [ ] Con il mouse vero, sul pulsante dei profili (la ˅ sull'angolo, `drawUiIconMenu`): senza profilo il fondo
  sotto il mouse è largo come quello di ▯ (a tendina aperta provato con i messaggi a 100%, 18/12), e allargando
  la barra laterale con un profilo in uso il nome compare e sparisce senza che icona e ˅ saltino.
  (Claude, 21/12, `SendInput` a 100%, `ProvaUno`: ⚙ evidenziato con il tooltip «Opzioni · Scorciatoia Ctrl+,», anche
  con Ctrl+B a mouse fermo; il nome sul pulsante dopo ▯ e, a barra chiusa, solo l'icona con la ˅ e il tooltip
  «Profili · In uso ProvaUno»; la dissolvenza del fondo entrando e uscendo, 6 fotogrammi a 25 ms per verso, a barra
  aperta e chiusa: nessun rettangolo di un altro colore intorno alla ˅.)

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

## Scheda trascinata: correzioni del rilascio 1.0.0-beta.13 (prompt 049, z-f-dev, dicembre 2026)

Non provate a schermo (sessione senza controllo dello schermo): compilato senza avvisi con MSVC.
In una cartella di prova con file finti, con due riquadri:

- [ ] **Prove del confronto con coordinate rimisurate (prompt 168):** `python -I -X utf8 prove\confronto-prova.py <prova>` con
      `ZF_COORDINATE_RIMISURATE=1`, a PC fermo da 20 s, per `gesti`, `cursore` e `copia-differenze` (`gruppi`, `allineate` e
      `misura-vista` passate il 21/12, prompt 169; gli esiti delle altre tre sono in `docs/z-f/da-sistemare.md`: coordinate di
      `gesti` da riscrivere, Maiusc+clic di `cursore` forse un difetto, avviso di `copia-differenze` da fotografare a 0 ms)
      (usano clic e tasti veri: non si lanciano con Zyruel al PC). Guardare le foto
      (`confronto-<prova>-*.png`): i clic cadono sulle righe e sulle voci dei menu giuste. Poi togliere il nome da `DA_PROVARE`
      in `prove\confronto-prova.py`. `menu`, `misura-filtro-stato` e `seguente` aspettano di essere riscritte
      (`docs/z-f/da-sistemare.md`).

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
