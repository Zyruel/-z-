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

## I tooltip dei testi troncati del pannello (prompt 230, z-t-dev, dicembre 2026)

Il contenuto è provato a messaggi (`prove\zt-blocco-prova.py`); il tooltip vero vuole la finestra attiva:
- mouse fermo su una riga di comando lunghissima: il tooltip sta tutto nella finestra e finisce con «…»;
- mouse fermo su un figlio con il nome troncato, finché quel figlio finisce: il tooltip si chiude, non
  resta con il nome di prima;
- mouse fermo su un processo che non si apre, a pannello chiuso: la riga «Accesso negato».

## Il cursore del mouse al primo movimento (prompt 229, z-t-dev, dicembre 2026)

Provato a messaggi (`prove\zt-blocco-prova.py --caso "cursore del mouse"`), chiedendo il cursore per un punto dato.
Col mouse vero:
- un solo salto del mouse su un totale della barra laterale (mano), sul suo bordo (ridimensiona) e su una voce
  (freccia): il cursore giusto subito, senza un secondo movimento.

## Le tre correzioni del rilascio della 1.0.0-beta.18 (z-f-dev, dicembre 2026)

Scritte durante il rilascio: compilate e rilette, mai provate sull'app. Sono nella beta.18 pubblicata.

- Rinominare la cartella A confermando col clic sulla riga e, senza toccare z-f-dev, aprire da fuori il percorso di
  prima (`z-f-dev.exe <percorso di A>`): un avviso o l'errore di cartella che non c'è, mai niente in silenzio.
- Nel confronto, con una rinomina ancora in corso sulla voce sotto il cursore, non selezionata, Ctrl+Alt+→ su altre
  voci selezionate: la copia parte, senza «Rinomina in corso». Con la voce rinominata selezionata, l'avviso esce.
- «Vai a», un comando su un percorso lento a verificare, Invio, e nel frattempo la cartella aperta cambia (una
  rinomina finita): l'anello resta e, senza esito, la voce scelta si apre a 1,5 s dal primo Invio, non oltre.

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
