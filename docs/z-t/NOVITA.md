# [z]t — novità

Cosa cambia in ogni versione di [z]t, il task manager della suite [z], dalla più recente. Ogni
versione è divisa in tre parti, come quelle di [z]f: **Novità**, **Ottimizzazioni** e
**Correzioni**; una parte senza voci si toglie. I dettagli tecnici sono in
[`ARCHITETTURA.md`](ARCHITETTURA.md).

## 0.1.0-beta.1 (in corso)

### Novità

- **Si aggiorna da solo,** come [z]f: ⚙ in fondo a sinistra mostra la versione (un clic apre le
  novità) e il glifo per controllare o aggiornare; l'aggiornamento riapre la finestra dov'era, sulla
  stessa parte. Anche con l'exe in una cartella protetta, con il consenso di Windows.
- **L'elenco dei processi:** nome con l'icona dell'exe, PID, CPU, Memoria (il working set privato)
  e I/O (letture e scritture al secondo), aggiornati ogni secondo; la CPU compare dopo un quarto
  di secondo. Uno zero si lascia vuoto. Ridotto a icona, [z]t non disegna niente e legge solo
  processi e totali, così i grafici non hanno buchi quando torna.
- **Ordine fermo:** ordinato per CPU (o per un'altra colonna, con un clic sull'intestazione), con
  il mouse sull'elenco o per qualche secondo dopo una freccia le righe restano al loro posto; un
  processo nuovo va in fondo, o nel suo gruppo, uno finito resta in grigio fino al riordino e non si
  conta più. Ciò che stai guardando non si sposta.
- **Digitare filtra** per nome e PID, come in [z]f; Esc toglie il filtro (il cursore resta sul
  suo processo), e di nuovo quelli delle colonne.
- **Il campo del filtro:** un clic lo rende una casella, con frecce, selezione e appunti; Su e
  Giù restano alla lista. Col menu di sistema di Windows aperto (Alt+Spazio) il cursore del campo se
  ne va, come con gli altri menu.
- **Le colonne si scelgono** (tasto destro sull'intestazione): Descrizione, Utente, Tipo, Commit,
  Thread, Handle, Connessioni, Priorità, Avviato, Servizi, Percorso e Riga di comando, oltre a Nome,
  PID, CPU, Memoria e I/O. Le scelte si ricordano. Con la finestra stretta una colonna che non ci sta
  si nasconde (nel menu dice «non ci sta») e torna da sola quando c'è posto: un numero si vede
  intero, con la sua unità, se non stringi tu la colonna. Descrizione, utente e riga di comando si leggono una volta per processo,
  senza fermare niente.
- **I gruppi** (tasto destro sull'intestazione, "Raggruppa per…"): App (lo stesso exe), Utente e
  Tipo (App con finestre, In background, Servizi). L'intestazione di ogni gruppo ha i totali di CPU,
  Memoria, I/O, Commit, Thread, Handle e Connessioni, e un clic la chiude o la apre.
- **Il filtro per colonna** con l'imbuto nel titolo: le fasce di CPU e di Memoria, gli utenti, la
  priorità e il Tipo (App con finestre, In background, Servizi), ognuno con quanti processi ha.
- **La barra laterale** a sinistra: le voci Processi, Servizi (quelli avviati), App di avvio
  (quelle accese) e Prestazioni, con un clic si passa da una all'altra e, in fondo, i totali del PC
  con la barra d'uso, aggiornati ogni secondo: CPU, Memoria (in uso su totale), I/O dei dischi (la
  barra è il tempo attivo del disco più occupato) e Rete (la barra è la parte usata del
  collegamento). La CPU conta anche i processi che nascono e finiscono in meno di un secondo. Il
  tooltip di un totale dice che cosa conta, e un clic porta al suo grafico in Prestazioni, che si
  accende per un istante. Ctrl+1, 2, 3 e 4 passano da una parte all'altra. Il bordo si trascina
  (doppio clic: la larghezza predefinita) e Ctrl+B la nasconde e la riapre, come in [z]f.
- **Niente numeri vecchi:** se Windows non risponde, dopo 10 secondi un totale torna vuoto invece di
  restare sull'ultimo numero, e l'elenco dice «Elenco non aggiornato». Dopo una sospensione del PC i
  grafici hanno un vuoto, non uno zero.
- **Servizi:** la tabella di tutti i servizi con Nome, Stato ("Avviato", "Fermo"), Avvio e PID, e
  da scegliere Nome breve, Descrizione, Account e Percorso; ordine, filtro per Stato e Avvio, gruppi
  per Stato, Avvio e Processo, come i processi. Dal menu del tasto destro Avvia, Ferma e Riavvia
  (con i diritti; la riga dice "Avvio…" o "Arresto…" finché non cambia), Vai al processo (anche con
  un doppio clic sul PID, che si vede come un collegamento) e Copia. Un'azione è finita quando lo dice
  Windows; se non riesce, l'avviso dice com'è rimasto il servizio e perché. Riavvia non ferma
  un servizio disabilitato, che poi non ripartirebbe; se chiudi [z]t a metà, prima di uscire aspetta
  che riparta, al più un minuto. Gli avvisi che chiedono i diritti di amministratore hanno lo scudo
  davanti.
- **App di avvio:** le voci di avvio del registro e delle cartelle Esecuzione automatica,
  dell'utente e di tutti, e le app in pacchetto (quelle del Microsoft Store), con nome, editore e dove
  stanno. L'interruttore le accende e le spegne con un clic, con Spazio sulle righe scelte o dal menu,
  come fa Windows: la voce resta, cambia solo se parte. Quelle di tutti gli utenti chiedono i diritti;
  le app in pacchetto si cambiano dalle Impostazioni di Windows, che si aprono dal menu. Un programma
  su un server spento non fa aspettare l'elenco, e una parte del registro che non si legge si dice,
  invece di sembrare vuota. Se i diritti arrivano con la password di un altro account le voci restano
  quelle di chi sta usando il PC, non dell'amministratore.
- **Prestazioni:** i grafici degli ultimi 60 secondi di CPU, Memoria, I/O dei dischi (lettura e
  scrittura), Rete (ricezione e invio) e di ogni scheda video, in una griglia a due colonne (una se
  la finestra è stretta) che scorre con la rotellina, i tasti e la barra di scorrimento (il cursore si
  trascina, un clic sulla traccia lo porta lì, Esc annulla). Sopra ogni grafico il valore e il
  massimo, sotto poche letture utili (processi e thread, memoria disponibile e impegnata, tempo
  attivo del disco, velocità del collegamento, nome e memoria dedicata della scheda). Un clic sul
  titolo della CPU, o "Per processore" nel menu del tasto destro, apre un grafico piccolo per ogni
  processore. Col mouse sopra, il valore di quell'istante. La GPU si legge solo dopo la prima
  apertura della parte.
- **Il tema «Come Windows»** segue Windows anche mentre [z]t è aperto.
- **L'icona "[t]":** [z]t ha la sua icona, nello stesso blu di quella di [z]f ("[f]"), così le due
  app si distinguono nella barra delle applicazioni e in Alt+Tab.
- **Una finestra sola:** aprire [z]t con [z]t già aperto porta davanti quella che c'è.
- **Tooltip** sul titolo di una colonna (per cosa ordina, il verso di adesso e quello del clic) e
  sul campo del filtro (come si filtra e come si toglie il filtro).
- **Barra di scorrimento:** un clic sulla traccia porta lì il cursore e lo prende, così si
  continua a trascinare senza rilasciare.
- **Pannello di dettaglio** a destra (Alt+P lo apre e lo chiude, il bordo si trascina e il doppio
  clic rimette la larghezza predefinita; un testo troncato si legge intero nel tooltip): descrizione
  ed editore, percorso, riga di comando, utente, avvio, padre e figli (si va lì con un clic),
  priorità, servizi ospitati, connessioni TCP, e i grafici di CPU e Memoria degli ultimi 60
  secondi, gli stessi di Prestazioni, con il valore di un istante col mouse sopra. In cima
  l'icona grande dell'exe, e il percorso va a capo anche dopo un `\`.
- **File aperti** in fondo al pannello di dettaglio: aperta la sezione, i file che il processo tiene
  aperti, con il nome e la cartella; chiusa, non si legge niente. Senza diritti, solo per i processi
  dell'utente.
- **Chi tiene aperto un file:** un percorso scritto nel filtro (`C:\…`), o un file trascinato su
  [z]t, mostra solo i processi che tengono aperto il file o qualcosa nella cartella, anche un exe o
  una DLL; si chiudono con Canc come sempre, e quando sono finiti tutti la ricerca riparte da sola per
  dire se ora il file è libero. Il percorso può essere tra virgolette, lungo quanto si vuole, su
  un'unità `subst` o in rete (lì si guarda solo questo PC). Se non trova nessuno ma non ha potuto
  guardare tutto, lo dice; e se l'unità o il server non c'è, non dice che il file non esiste. Un file
  trascinato porta [z]t davanti e toglie la tastiera al campo del filtro, se ci stavi scrivendo.
- **File che non rispondono:** non bloccano più l'elenco né la ricerca; il pannello e un avviso dicono
  che qualcosa manca.
- **Un'azione tocca solo la riga che scegli:** con un clic, le frecce, Ctrl+A, o scrivendo nel
  filtro (il primo risultato). Se la tua riga finisce e il cursore passa a un'altra, [z]t non fa
  niente e lo dice.
- **Chiudi** (Canc): prima chiede alle finestre di chiudersi ("Chiusura…"); se il processo resta,
  la riga chiede "Terminare?" e un secondo Canc (o un clic) lo termina; la domanda si toglie come in
  [z]f, anche muovendo il mouse fuori dalla riga. **Chiudi l'albero**
  (Maiusc+Canc) fa lo stesso con i processi nati da lui, e un avviso dice quanti sono da terminare. Un processo indispensabile a Windows non si
  termina né si sospende mai: un avviso dice perché. "Terminare?" compare solo se Windows lascia
  terminare il processo, e lo stesso vale per Sospendi; se no l'avviso è "Accesso negato". Con i diritti
  di amministratore [z]t arriva anche ai processi di sistema, come Gestione attività.
- **Sospendi e Riprendi**, **Priorità**, **Affinità** (un processore per voce) e **Modalità
  efficienza** dal menu del tasto destro; un processo sospeso dice "Sospeso" nella colonna CPU.
- **Tooltip di una riga** (a pannello chiuso): descrizione, percorso, comando, utente, avvio e padre
  (e "Accesso negato" per un processo che non si apre).
  Anche lo scudo, il percorso e i collegamenti del pannello e il suo bordo hanno il loro tooltip.
- **Il menu delle righe** si apre anche con il tasto Menu e con Maiusc+F10.
- **Apri percorso** (Ctrl+Invio) e **Copia** (Ctrl+C: le righe come testo).
- **Diritti di amministratore** su richiesta, con lo scudo in fondo a destra: [z]t si riapre con i
  diritti, nella stessa parte (Processi, Servizi, App di avvio o Prestazioni) e con lo stesso filtro. Un'azione negata lo dice con un avviso
  ("Accesso negato a csrss.exe"), senza finestre. Anche con la password di un altro account le
  impostazioni e il tema restano i tuoi.
- **F12** a ogni apertura e chiusura fa ripartire da zero i tempi peggiori, anche quelli della
  lettura dei processi.
