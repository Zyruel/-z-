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

## [z]t: il pannellino di ⚙ (prompt 108, z-t-dev, dicembre 2026)

Provati a messaggi l'aggiornamento (anche in cartella protetta), il doppio clic su ⚙, il tasto
destro sul pannellino, il clic fuori ed Esc.

- Il mouse sulla versione mostra la manina, sul glifo la freccia; il clic sulla versione apre la
  pagina della Release.
- Col pannellino aperto: un clic sulla barra del titolo, il menu di sistema (Alt+Spazio), Alt+P e il
  tasto Menu lo chiudono; la rotellina sul pannellino non scorre ciò che sta sotto.
- Ctrl+B e ⚙ nella banda: il pannellino si apre; il pannello di dettaglio al massimo lascia alla
  tabella il suo minimo anche con la banda.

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

## [z]t: il campo del filtro come casella (prompt 178 e 187, z-t-dev, dicembre 2026)

Provati con i messaggi alla finestra, a 96 DPI (`prove\zt-filtro-casella-prova.py`, 45 casi): tasti, clic,
selezione, clic fuori, cambio di parte, Canc e Spazio che non arrivano a processi e app di avvio, il file
trascinato e il menu di sistema (con i soli messaggi). Restano le prove con mouse e tastiera veri, in
`build\z-t-dev.exe` (il file trascinato da Esplora file è in `prove\solo-zyruel.md`):
- con il filtro scritto, e poi con la casella attiva: Alt+Spazio e il destro sul titolo aprono il menu di Windows e
  il cursore del campo se ne va; Esc, e torna;
- sopra il testo del campo il cursore per scrivere, non sulla ×, e resta mentre si trascina fuori dal campo;
- il tooltip del campo ha «Clic per modificare il testo» una volta sola (dal 209 la scrive il motore); con la finestra stretta al punto che il campo non ha la ×,
  il tooltip non la nomina;
- un clic nel campo, poi AltGr (€, @), un accento con il tasto morto, e Ctrl+C, Ctrl+X e Ctrl+V con gli appunti
  veri;
- Ctrl+V nel campo mentre un altro programma tiene aperti gli appunti: «Impossibile incollare…», anche col menu aperto;
- un clic nel campo, poi la finestra spostata trascinando la barra del titolo: la casella resta.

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

## [z]t: Prestazioni, i grafici (prompt 101, z-t-dev, dicembre 2026)

Provati il 12/12 con i messaggi alla finestra, a 96 DPI, 984 × 672: la griglia a due colonne con
CPU, Memoria, I/O, Rete e due GPU; "Per processore" dal titolo e dal menu (`per_processore`);
rotellina, PagGiù e Fine; una colonna sola con la barra laterale larga; ridotta a icona le letture
vanno avanti. Il clic sui totali: CPU torna in cima, Rete scende fin dove la pagina scorre, Memoria
si accende e dopo un secondo è spenta. I grafici del pannello di dettaglio con l'area e la linea.
Da provare con il mouse vero (con i messaggi l'hover non resta e il tooltip non compare):
- [ ] Prestazioni: sopra un grafico la linea di 1 px sul campione sotto il mouse e, fermo, il
      tooltip con il nome ("GPU 1", "Processore 3"), una riga per serie ("Lettura", "Scrittura") e
      "12 s fa"; col mouse fermo il valore cambia al campione nuovo; rotellina con il mouse fermo su
      un grafico: linea e tooltip passano al grafico che arriva sotto il mouse;
- [ ] il titolo della CPU: la freccia passa da `C_FAINT` a `C_DIM` e il nome a `C_TEXT` col mouse
      sopra, tooltip "Clic: mostra un grafico per processore" (o "nascondi");
- [ ] i totali della barra laterale: fondo dell'hover, cursore a mano, tooltip con "Clic:
      Prestazioni" in fondo; il lampeggio del grafico a occhio (un istante, non un colpo);
- [ ] il pannello di dettaglio: sui grafici CPU e Memoria la linea sul campione e il tooltip ("Uso",
      "In uso", "s fa"), che segue le letture col mouse fermo; cambiando riga col mouse fermo sul
      grafico il tooltip dice il processo nuovo;
- [ ] Ctrl+1, Ctrl+2, Ctrl+3, Ctrl+4 mostrano Processi, Servizi, App di avvio, Prestazioni (anche
      con un filtro scritto, che resta della sua parte); tenuto premuto non ripete; durante il
      trascinamento di un bordo non fa niente; Ctrl+Alt+1 (AltGr) non cambia parte;
- [ ] a PC scarico (senza giochi aperti): riduci e ripristina [z]t su Processi e guarda nel
      registro `build\z-t-log.txt` se torna il "frame lento (CPU)" di 34 ms dopo il ripristino e il
      contenuto a 124 ms dall'avvio (54–64 nelle prove di prima), visti con un gioco aperto.

## Il confronto: le righe vuote, lo scorrimento comune e i gesti (prompt 146c, z-f-dev, dicembre 2026)

- [ ] Un file trascinato col mouse vero su una riga vuota dell'altro riquadro del confronto va nella cartella di quel
  lato (con Ctrl lo copia, senza lo sposta); sulla riga vuota dello stesso lato non fa niente. A messaggi
  `confronto-prova.py gesti` prova solo che cosa farebbe il rilascio (`dropProbe`), non il gesto (OLE).

## [z]t: interruttore del motore, avviso con lo scudo, PID collegamento (prompt 098, z-t-dev, dicembre 2026)

Provati il 12/12 con i messaggi su chiavi di prova (`--avvio-prova`): l'interruttore accende e
spegne con l'animazione del motore, l'avviso "Servizi: servono i diritti" ha lo scudo, il PID è
in `C_ACCENT` e il doppio clic porta al processo. Da provare con il mouse vero:
- Servizi: sul testo di un PID il cursore è la mano e il PID è in `C_TEXT` sottolineato, sulla
  cella vuota di un servizio fermo e a sinistra del numero no; un servizio fermato con il mouse
  fermo sul suo PID toglie mano e sottolineatura.
- A 175%: lo scudo dell'avviso è alto quanto il testo e non lo tocca.

## [z]t: Servizi e App di avvio (prompt 076, z-t-dev, dicembre 2026)

Provati il 12/12 con i messaggi (il piano 076, fase 4): imbuti, filtro su Stato a ordine fermo con i
tasti, avvio con `--parte=`. Da provare con il mouse vero (i messaggi non tengono il cursore sulla
finestra):
- Servizi, filtro Stato "Avviato" e gruppi per Avvio, il mouse sulla tabella: si ferma un servizio dal
  menu; la riga resta finché il mouse è sulla tabella; un clic su un'intestazione di gruppo chiude e
  apre solo quel gruppo, senza far sparire il servizio fermato; uscendo dalla tabella sparisce.
- App di avvio, lo stesso con il filtro Stato "Accesa" e un clic sull'interruttore.
- Lasciato qualche minuto sui Servizi, con processi che nascono e finiscono (una compilazione):
  tornando su Processi il cursore è sullo stesso processo, la selezione è la stessa, nessuna riga
  sbiadita di processi finiti mentre si era via.

## [z]t: la barra laterale con Processi e i totali (prompt 095, z-t-dev, dicembre 2026)

Provato il 12/12 dalla sessione, senza toccare il PC (`prove\finestra-prova.py`, solo messaggi, 291–298
processi, 100%): zero avvisi con MSVC e zig; la barra con Processi (la corrente, con la pillola e il
numero) e i quattro totali con la barra d'uso, aggiornati ogni secondo; la barra in fondo alla sua
destra; il bordo trascinato (`barra_laterale_larghezza` scritto al rilascio) si ferma dove la tabella
tiene Nome e le colonne al minimo; il doppio clic rimette 210; `barra_laterale=0` all'avvio la nasconde
e la tabella va a sinistra; a 1000 × 240 tutto ci sta; i tempi in F12 (ARCHITETTURA, "Totali"). Da
provare:
- [ ] Ctrl+B nasconde la barra e la riapre alla larghezza di prima (i messaggi non tengono Ctrl);
- [ ] il cursore ↔ sul bordo e il bordo in `C_SEL_EDGE` mentre si trascina; con il mouse fermo sul
      bordo, Ctrl+B: il cursore torna freccia senza muovere il mouse;
- [ ] il tooltip del bordo ("Larghezza della barra laterale", Nascondi Ctrl+B);
- [ ] il tooltip di ogni totale (che cosa conta, "Tempo attivo", "Uso del collegamento", la memoria
      "In uso 12,6 GB di 31,8 GB"), e con il mouse fermo i numeri cambiano a ogni lettura;
- [x] finestra di 1000 px con il bordo del pannello trascinato tutto a sinistra: il pannello si ferma
      a 476 px, la barra a `SIDE_MIN`, la tabella tiene Nome e le colonne al minimo (12/12, messaggi);
      il tasto destro sulla fascia del bordo dentro la tabella (righe e intestazione) non apre menu,
      poco più a destra sì (12/12, messaggi);
- [ ] I/O e Rete compaiono poco più di un secondo dopo l'avvio, alla terza lettura (la prima legge
      solo la memoria); con il mouse fermo sul bordo della barra, dentro la tabella (fino a qualche
      pixel a destra): tooltip del bordo, nessuna riga accesa, la rotellina scorre la tabella;
      una chiavetta USB inserita con [z]t aperto si espelle senza "dispositivo in uso", e la sua copia
      fa salire I/O;
- [ ] con un testo grande (Ctrl++ più volte) e la finestra bassa, la rotellina sulla barra la scorre e
      i totali restano raggiungibili;
- [ ] la barra di I/O si riempie copiando un file grande in una cartella di prova.

## [z]t: file aperti e chi tiene aperto un file (prompt 075, z-t-dev, dicembre 2026)

Provato il 12/12 dalla sessione, senza toccare il PC (`prove\finestra-prova.py`, solo messaggi, 292–296
processi, senza diritti): zero avvisi con MSVC e zig; un file tenuto aperto da un PowerShell di prova
scritto nel filtro mostra solo quel processo; la sua cartella lo stesso, con l'avviso "Senza diritti si
cerca solo tra i processi dell'utente"; `kernel32.dll` 121 processi, `explorer.exe` uno; un percorso che
non esiste dice "Il percorso non esiste"; la sezione "File aperti" del pannello si apre con un clic e
mostra i 9 file del PowerShell (nome, cartella, "+ 2 altri"); i tempi in F12 (ARCHITETTURA). Da provare:
- [ ] un file trascinato da [z]f o da Esplora file sulla finestra: il percorso va nel filtro e la ricerca
      parte subito; più file: si cerca il primo, con l'avviso (i messaggi non possono portare un HDROP);
- [ ] lo stesso con [z]t con i diritti (lo scudo) e Esplora file senza: il trascinamento arriva;
- [ ] con i diritti, una cartella e una DLL di sistema trovano anche i processi degli altri utenti, e
      l'avviso non compare;
- [ ] Canc su un processo trovato (il PowerShell di prova): "Chiusura…", poi "Terminare?", e la riga
      diventa grigia;
- [ ] l'anello e "Cerco chi lo tiene aperto…" mentre si cerca una DLL che nessuno ha caricato (la ricerca
      nei moduli arriva a 430 ms): nelle prove le ricerche finivano prima della foto;
- [ ] la sezione "File aperti" aperta su un processo di sistema: "Accesso negato"; il tooltip del suo
      titolo; `file_aperti=1` scritto in `impostazioni.txt` e riletto al riavvio.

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
