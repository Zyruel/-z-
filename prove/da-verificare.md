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

## [z]t: le azioni sui servizi sul gestore vero (z-t-dev, gennaio 2027)

Provate senza diritti sul gestore in memoria (`prove\zt-servizi-prova.py`, tutti i casi). Sul gestore di Windows
vogliono un «Sì» di Zyruel ai diritti; lo script crea e toglie da sé i servizi finti e scrive in
`build\diritti-prova.txt`. Da PowerShell, nella cartella della copia di [z]t, con le due build di prova compilate:

- `Start-Process C:\Python314\python.exe -Verb RunAs -WindowStyle Hidden -ArgumentList '-I','-X','utf8',"$PWD\prove\zt-diritti-prova.py",'--solo','prova_ferma_avvia_riavvia,prova_dipendenti,prova_disabilitato,prova_piu_righe,prova_azioni_finite'`:
  i gesti di base, un servizio che cade subito, Riavvia di un Disabilitato, base e dipendente scelti insieme, uno
  tolto mentre si ferma, un arresto lento, [z]t chiuso a metà di un riavvio.

## [z]t: le righe grigie col mouse (z-t-dev, gennaio 2027)

Vogliono lo schermo vero e il PC libero: sul desktop a parte (`prove\a-parte.py`) dicono «non provata».

- `python -I -X utf8 prove\zt-blocco-prova.py --caso "riga grigia:"`: i quattro casi (dopo un bordo rilasciato,
  un menu o un cambio di parte col mouse sotto un'altra finestra la riga finita se ne va; col mouse sopra la
  tabella resta).

## [z]t: le app di avvio in pacchetto (z-t-dev, gennaio 2027)

Provato a messaggi (`prove\zt-avvio-prova.py --caso pacchetti`), che non aprono le Impostazioni sullo schermo.

- Senza `--avvio-prova`, sulle App di avvio, tasto destro su una in pacchetto, «Apri le impostazioni di avvio»: si apre
  la pagina App > Avvio; chiusa senza cambiare niente, [z]t torna davanti e F12 mostra una lettura in più.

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
