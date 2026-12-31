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

## [z]t: Tipo come colonna, con `TABLE_COLS` a 24 (z-t-dev, dicembre 2026)

Provato l'11/12 dalla sessione, senza toccare il PC (`prove\zt-prova.py`, solo messaggi, 272–279
processi): zero avvisi con MSVC e zig e con `build.bat motore avvio`; la colonna Tipo dal menu del
tasto destro sull'intestazione (`colonne=tipo,…` scritto e riletto); l'imbuto di Tipo con "App con
finestre 7", "In background 169", "Servizi 120" (somma 296 = i "Tutti" del menu); la scelta di una voce
e di due insieme (7 e 127 righe), "Tutti" toglie il filtro; ordinare per Tipo (↑, poi per nome);
nasconderla con l'ordine per Tipo rimette `ordine=nome`; il gruppo Tipo con la colonna mostrata e
nascosta; misure in `docs/z-t/ARCHITETTURA.md`. Da provare a mano:
- [ ] il filtro per Tipo "App con finestre" con il mouse fuori dalla tabella: aprire una finestra (Blocco
      note) la fa entrare, chiuderla la fa uscire; con il mouse sulla tabella la vista aspetta (come
      CPU e Memoria);
- [ ] la colonna Tipo appena mostrata, con le finestre e i servizi ancora da leggere: la cella è vuota
      per un attimo (non "In background" per tutte), e l'imbuto di Tipo cliccato in quell'attimo non apre
      niente (poi si apre);
- [ ] la finestra stretta con Tipo e le altre colonne: Tipo cede dopo Utente e il testo finisce in "…"
      ("In b…" con il pannello di dettaglio aperto e cinque colonne); a 125% e a 175% (Zyruel);
- [ ] l'ordine per Tipo con il mouse sulla tabella: le righe restano ferme, e si riordinano all'uscita.

## [z]t: colonne, gruppi e filtro per colonna (prompt 074, z-t-dev, dicembre 2026)

Provato l'11/12 dalla sessione, senza toccare il PC (`prove\zt-prova.py`, 284–289 processi): zero avvisi
con MSVC e zig; tutte e 15 le colonne dal menu del tasto destro sull'intestazione (valori, "…" nei testi
che non ci stanno); i tre gruppi con totali e conteggio nell'intestazione; clic su un'intestazione di
gruppo (chiude, i totali restano); l'imbuto di CPU e di Memoria con i conteggi per fascia (anche con un
gruppo aperto: "Non letto · 1" per Memory Compression); Esc toglie il filtro di colonna; `colonne=` e
`gruppo=` scritti e riletti; misure in `docs/z-t/ARCHITETTURA.md`. Con un mouse finto l'hover non regge
(vedi sopra): da provare con il mouse vero:
- [ ] il mouse su un'intestazione di gruppo: nome e chevron si accendono; dopo mezzo secondo il tooltip
      (nome intero, per App il percorso, "Processi", "Clic: chiudi il gruppo" o "apri"); sparisce al
      clic; se il gruppo cambia numero di processi, il testo si rifà senza chiudersi;
- [ ] l'imbuto compare accanto al titolo di CPU, Memoria, Utente, Tipo e Priorità (non di PID, Commit…) con
      il mouse sull'intestazione, resta acceso con il menu aperto; il tooltip dell'imbuto dice cosa
      filtra e come si toglie; con il menu del filtro aperto il resto sta fermo;
- [ ] doppio clic su un'intestazione di gruppo: il secondo clic non lo rimette com'era (con l'imbuto,
      provato con i messaggi: il menu resta aperto; chiudere un gruppo con dentro la riga selezionata
      seleziona la prima voce del gruppo dopo: provato);
- [ ] il menu del filtro Utente aperto nei primi decimi di secondo, con gli utenti ancora in lettura:
      mostra solo "Non letto" e non si rifà da solo (si richiude e si riapre: limite noto, da dire se
      dà fastidio);
- [ ] con un gruppo o un filtro di CPU il mouse sulla tabella ferma le righe (nessuna riga nuova, nessun
      salto); uscendo il riordino arriva; tasto destro su un'intestazione di gruppo: il menu delle
      righe non si apre (apre quello della riga sotto, o niente);
- [ ] frecce, PagSu, PagGiù, Home, End con i gruppi: il cursore salta le intestazioni; un gruppo chiuso
      non perde la selezione senza dirlo; la rotellina con il menu del filtro aperto non scorre;
- [ ] trascinare il bordo di una colonna con i gruppi: i totali seguono la colonna;
- [ ] la finestra stretta con tutte le colonne: si legge il nome del gruppo accorciato con "…" e i totali
      non si sovrappongono; a 125% e a 175% (Zyruel);
- [ ] il gruppo Utente e le colonne Descrizione, Utente, Riga di comando riempiono dall'alto in qualche
      decimo di secondo sul PC di Zyruel (centinaia di processi, antivirus acceso).

## [z]t sui pezzi del motore: conferma sul posto, a capo, avviso degli appunti, icona grande (prompt 092, z-t-dev, dicembre 2026)

Provato l'11/12 dalla sessione, senza toccare il PC (`prove\zt-prova.py`, solo processi di prova): zero
avvisi con MSVC e zig; Canc arma "Terminare?" e il secondo Canc termina; il clic sulla domanda termina
(anche col doppio clic); Esc, un altro tasto, un clic su un'altra riga o sul nome, il tasto destro, F12 e
`WM_MOUSELEAVE` la tolgono; Canc tenuto premuto arma e basta; "Chiusura…" poi "Terminare?" dopo 2 s;
chiusura gentile di una finestra che si chiude; percorso e comando a capo dopo un `\`; icona grande
nell'intestazione; frame e "dettaglio (disegno)" 0,02 ms. Dopo un `WM_MOUSEMOVE` finto Windows manda
subito `WM_MOUSELEAVE` (il mouse vero è altrove): il movimento del mouse va provato a mano. Da provare:
- [ ] Canc su una riga senza finestre con il mouse sulla stessa riga: "Terminare?" resta; muovendo il
      mouse su un'altra riga, o fuori dalla finestra, sparisce;
- [ ] il mouse è su un'altra riga e si preme Canc: la domanda compare e sparisce al primo movimento
      del mouse (come nel motore); con il menu "Chiudi" è lo stesso;
- [ ] clic sulla domanda con il mouse vero: termina; doppio clic sulla domanda: termina una volta;
- [ ] la rotellina che porta un'altra riga sotto il mouse fermo toglie la domanda;
- [ ] Maiusc+Canc due volte (albero): il primo arma, il secondo (Maiusc premuto prima di Canc) termina;
- [ ] a 125% e a 175% (Zyruel): l'icona grande dell'intestazione è nitida e a posto con il nome.

## [z]t: pannello di dettaglio e azioni sui processi (prompt 073, z-t-dev, dicembre 2026)

Provato il 10/12 dalla sessione con lo schermo (`prove\zt-prova.py`, che avvia cinque processi di
`prove\processo-prova.cpp`: dorme, ignora la chiusura, chiude, albero, protetto — mai processi di
Zyruel): chiudi gentile, "Chiusura…" → "Terminare?" dopo 2 s, annullamento con una freccia, secondo
Canc, albero di tre processi con un clic su "Terminare?"; sospendi e riprendi ("Sospeso" nella
colonna, "Riprendi" nel menu); priorità su una e su due righe; affinità (voci che non chiudono il
menu, avviso, "Tutti i processori"); modalità efficienza a spunta; il processo protetto da una DACL
(Canc due volte, Sospendi, Priorità, Affinità: tutti "Accesso negato a processo-prova.exe", niente
cambia); pannello (Alt+P, bordo, collegamenti Padre/Figli, svchost con servizi e figli);
`--filtro=` e `--dopo=` all'avvio; `dettaglio` e `dettaglio_larghezza` in `impostazioni.txt`; frame
0,06 ms; zero avvisi con MSVC e zig. Da provare:
- [ ] un processo con una finestra vera (il Blocco note di prova): il primo Canc lo chiude, con la
      richiesta di salvare se c'è del testo; la riga resta "Chiusura…" finché la richiesta aspetta;
- [ ] "Chiudi l'albero" su un processo con finestre e figli (una finestra di [z]f di prova, mai le
      tue);
- [ ] il tooltip dello scudo ("Diritti di amministratore"), il suo posto a destra in fondo con la
      finestra stretta, e che non copra "N processi · M selezionati";
- [ ] "Sospeso" nella colonna CPU a 175% (c'entra nello spazio di `CPU_W`);
- [ ] il pannello con 3–4 righe selezionate: mostra la riga col cursore;
- [ ] il tooltip di una riga, a pannello chiuso (Alt+P): fermo su una riga compare dopo mezzo
      secondo con descrizione, percorso, comando, utente, avvio e padre (alla prima volta aspetta
      al più 150 ms le informazioni); scorrendo tra righe vicine ricompare in fretta; non compare
      a pannello aperto né con un menu aperto. Il motore lo mostra solo con la finestra in primo
      piano, quindi la prova a distanza non l'ha potuto vedere;
- [ ] il doppio clic su "Priorità…" apre il sottomenu senza scegliere niente (provato: la spunta
      resta su Normale); su "Chiudi" non annulla la conferma; con Canc tenuto premuto un processo
      non viene terminato (non provabile con i messaggi: si tiene il tasto);
- [ ] Maiusc+F10 apre il menu delle righe (arriva come tasto di sistema: con i messaggi non si
      prova), e dopo Alt o F10 da soli i tasti funzionano ancora (niente modalità menu invisibile);
      il tasto Menu tenuto premuto apre il menu una volta sola;
- [ ] Invio o Spazio tenuti premuti su "Chiudi" del menu non annullano "Chiusura…" né scrivono uno
      spazio nel filtro (con i messaggi: Invio provato, "Terminare?" resta);
- [ ] doppio clic su "Processore 3" nel menu Affinità: due cambi di spunta (come in [z]f);
- [ ] i tooltip del pannello (fermi sul percorso, su Padre o Figli, sul bordo): richiedono la
      finestra in primo piano;
- [ ] "Apri percorso" con i diritti apre sempre Esplora file, anche con [z]f predefinito;

## [z]t sul motore del 086: avvio, barra, F12, larghezze, tooltip (prompt 089, z-t-dev, dicembre 2026)

Provato il 10/12 dalla sessione, senza schermo: zero avvisi con MSVC e zig; `--prova-avvio` tre
volte come prima (contenuto a 47 ms, il primo a freddo 89; lettura 4,6–4,7 ms, frame 0,04–0,05).
Da provare con lo schermo:
- [ ] all'avvio l'elenco pieno nel primo frame e la finestra in primo piano; F12, "attivazione
      (dopo il primo frame)" ha un tempo;
- [ ] barra di scorrimento: un clic sulla traccia porta lì il cursore e lo si trascina senza
      rilasciare; Esc durante il trascinamento torna a prima; durante il trascinamento l'ordine
      resta fermo; sotto F12 la barra non prende il clic;
- [ ] tooltip: fermo sul titolo CPU "Ordina per CPU" con il verso, che si rovescia dopo un clic; sul
      bordo tra le colonne niente; sul campo del filtro "Filtro" con "Esc · ×", con il filtro
      scritto "Filtro: …"; il mouse sulla barra del titolo o fuori dalla finestra lo chiude;
- [ ] F12 due volte: "lettura (thread)" e "presa (interfaccia)" ripartono da zero, come i peggiori
      del motore;
- [ ] una larghezza trascinata resta al riavvio (`colonna_…` in `impostazioni.txt`).

## [z]t: finestra, elenco dei processi, aggiornamento al secondo (prompt 071, z-t-dev, dicembre 2026)

Provati il 10/12 dalla sessione, con lo schermo: l'elenco pieno con le icone degli exe, CPU con un
decimale e gli zeri vuoti, l'ordine per CPU; con il mouse sulla tabella i numeri cambiano e le
righe restano, e si riordinano quando il mouse esce; Giù ×3 sposta cursore e selezione; "svc"
scritto filtra. Senza schermo: ridotta a icona nessuna lettura (`QueryProcessCycleTime`, e il
registro con righe temporanee), al ripristino una lettura subito e la seconda dopo 250 ms. Restano:

- [ ] il cursore solo con la finestra attiva: con un'altra finestra davanti non si vede;
- [ ] un processo che parte e uno che finisce con il mouse sulla tabella: il nuovo in fondo con la
  dissolvenza, il finito in grigio, e al riordino il finito sparisce e selezione e cursore restano
  sulle righe giuste;
- [ ] clic sull'intestazione (ordine e verso), bordo trascinato e doppio clic sul bordo, e le
  scelte riprese al riavvio da `impostazioni.txt`;
- [ ] Maiusc+frecce, Ctrl+clic, Ctrl+A, PagSu/PagGiù, Home/Fine, e l'ordine che resta fermo per 3 s
  dopo l'ultimo tasto;
- [ ] il filtro per PID, Backspace ed Esc, e "Nessun processo per il filtro";
- [ ] un secondo `z-t-dev.exe` porta davanti la finestra che c'è, anche ridotta a icona;
- [ ] Ctrl+più, Ctrl+meno e Ctrl+0 (carattere), F12 con le righe "Processi".
