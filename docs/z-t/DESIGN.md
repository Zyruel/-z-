# [z]t — regole di interfaccia e di design

[z]t è il task manager della suite [z]: processi, servizi, app di avvio e prestazioni, con la
stessa interfaccia e lo stesso modo di lavorare di [z]f. Le regole generali (principi, colori,
misure, testo, movimento, stati di un elemento) sono in `docs/core/DESIGN.md`, la parte
comune della suite; qui c'è solo ciò che è di [z]t. Componenti già fatti
(tabella, barra laterale, anteprima, menu, avvisi, conferma sul posto) si usano come in [z]f.

Le scelte, con il motivo e chi le ha fatte, sono in `locale/scelte-design.md`, sezione "[z]t"; ciò che è
segnato *Proposta* non è ancora deciso e si guarda a schermo nella sua fase. Cosa si può leggere e
quanto costa: `docs/z-t/ARCHITETTURA.md`.

---

## 1. Perché [z]t

Fa ciò che serve del task manager di Windows (processi, prestazioni, app di avvio, dettagli e
servizi) e toglie i suoi quattro fastidi:

- **si apre subito**, con l'elenco pieno al primo frame (§8);
- **l'elenco non salta** sotto il mouse (§4, "Ordine fermo");
- **dice chi tiene aperto un file**, e quali file tiene aperti un processo (§6);
- **si trova tutto**: digitare filtra, filtro per colonna, gruppi, come in [z]f.

---

## 2. Eccezioni ai principi

- **Zero CPU a riposo** (`docs/core/DESIGN.md` §1.4): [z]t legge i processi una volta al secondo e
  ridisegna ciò che è cambiato, perché i numeri vivi sono la sua funzione. Ridotta a icona non
  disegna niente; i processi e i totali si leggono con lo stesso ritmo, così i grafici di
  Prestazioni non hanno buchi quando la finestra torna, ma la tabella, il dettaglio e le letture
  lente delle colonne si rifanno al ripristino. *Proposta.*
- **I servizi** ridotta a icona non si leggono; con la finestra visibile ogni secondo con la parte
  Servizi aperta e ogni 10 secondi nelle altre, per il numero degli avviati nella barra laterale.
  *Proposta.*
- **Mai interrompere** (§1.7): resta. Chiudere un processo non chiede niente in una finestra: la
  conferma è sul posto (§5). L'unica finestra è quella di Windows per i diritti di amministratore
  (UAC), solo quando li si chiede (§5, "Diritti"): è una conferma della shell, già tra le
  eccezioni.

---

## 3. La finestra

```text
┌──────────────────┬────────────────────────────────────────────────────┬─────────────────┐
│ [z]t             │ Nome                  PID   CPU ↓  Memoria    I/O  │ ▣ vivaldi.exe   │
│                  │ ▣ vivaldi.exe       27404   4,2   233,4 MB  39 KB/s│ Vivaldi         │
│ Processi     272 │ ▣ claude.exe        21448   0,6   645,8 MB         │ C:\Program Fil… │
│ Servizi      131 │ ▣ MsMpEng.exe        5488   0,4   424,1 MB         │                 │
│ App di avvio  15 │ ▣ powershell.exe    25060   0,6    48,0 MB   2 KB/s│ CPU        4,2% │
│ Prestazioni      │ ▣ svchost.exe        4440   0,1    12,3 MB 334 KB/s│ Memoria  233 MB │
│                  │ …                                                  │ Avviato   09:12 │
│                  │                                                    │ Padre explorer… │
│ CPU         6%   │                                                    │ Riga di comando │
│ ▬▬               │                                                    │ "C:\Program…"   │
│ Memoria  13/31 GB│                                                    │                 │
│ ▬▬▬▬▬▬           │                                                    │ File aperti   … │
│ I/O     0,4 MB/s │                                                    │                 │
│ Rete    12 KB/s  │                                                    │                 │
│ ⚙                │                                                    │                 │
├──────────────────┴────────────────────────────────────────────────────┴─────────────────┤
│ Chiesto a vivaldi.exe di chiudersi    272 processi · 1 selezionato   ⌕ Cerca…   🛡       │
└──────────────────────────────────────────────────────────────────────────────────────────┘
```

- **Barra del titolo:** il nome e i pulsanti di sistema, come la cornice di [z]f; niente schede.
  *Proposta.*
- **⚙** (regola della suite: in fondo a sinistra, a barra nascosta nella banda, con un pallino se
  c'è una versione nuova). Il clic apre sopra di lui un pannellino con la sola riga della versione
  del motore, come il piede delle opzioni di [z]f. *Deciso.*
- **La riga:** "[z]t 0.1.0-beta.1" (clic: la sua Release, con le novità) e il glifo (clic:
  controlla, o aggiorna). Con una versione nuova dice "Aggiorna a …" (o "Scarica …") ed è un
  controllo solo, con lo scudo se serve il consenso di amministratore. Come in [z]f non ha tooltip.
  Gli avvisi di una versione nuova dicono dov'è: "… parte subito da ⚙ in basso a sinistra, o al
  prossimo avvio". Il tooltip di ⚙ è "Versione e aggiornamenti". *Proposta: le parole.*
- **Il pannellino si chiude** con Esc, con ⚙, cliccando fuori (il clic sinistro non fa altro, il
  destro apre il menu di ciò che tocca, come con i menu), col menu di
  sistema o quando un'altra applicazione viene davanti; ogni altro tasto lo chiude e fa il suo
  lavoro. Sul pannellino il tasto destro e la rotellina non fanno niente. *Proposta.*
- **Dopo l'aggiornamento** la finestra si riapre dov'era, sulla stessa parte e con lo stesso filtro.
- **Barra laterale** (il componente del motore, DESIGN comune §7; `app/z-t/barra.cpp`): le parti di
  [z]t come voci senza icona, con il conteggio in `C_DIM` a destra: Processi, Servizi (quelli
  avviati), App di avvio (quelle accese), Prestazioni; la parte che si vede è la corrente. In fondo
  i totali, sempre visibili (con la finestra bassa vanno sotto le voci e la barra scorre), con la
  barra d'uso delle unità di [z]f: CPU, Memoria (in uso su totale), I/O, Rete. *Proposta: ordine
  delle voci, parole delle etichette, da vedere a schermo.*
  - **Le parti:** Processi, Servizi, App di avvio e Prestazioni. Un clic su una voce mostra la sua
    parte, con la tabella com'era (ordine, filtro, colonne, selezione, e lo scorrimento, anche in
    Prestazioni); [z]t parte sempre su Processi; le voci non hanno tooltip; il pannello di
    dettaglio c'è solo in Processi. *Deciso.*
  - **Ctrl+1…4** mostrano Processi, Servizi, App di avvio, Prestazioni, come un clic sulla voce
    (in `kKeys`, lo stesso gesto delle schede di [z]f). *Deciso.*
  - **`--parte=`:** `--parte=servizi`, `--parte=avvio` e `--parte=prestazioni` riaprono [z]t su
    quella parte (Riavvia come amministratore, §5). *Proposta.*
  - **La CPU** della barra laterale, del suo grafico e dei processori è la stessa misura, dal tempo
    in cui i processori sono stati fermi: conta anche i processi nati e finiti tra due letture. Può
    quindi superare la somma della colonna CPU. *Proposta.*
  - **La scala della barra d'uso:** CPU sul 100%, Memoria sul totale, I/O sul tempo attivo del disco
    fisico più occupato, Rete sulla velocità del collegamento della scheda più occupata (il verso
    più pieno tra ricezione e invio). Il numero a destra resta byte al secondo. *Deciso.*
  - **Larghezza e Ctrl+B:** il bordo si trascina (doppio clic: 210 px) e Ctrl+B la nasconde, come in
    [z]f; larghezza e stato in `impostazioni.txt`, scritti dal motore. La barra si stringe fino a
    `SIDE_MIN` per lasciare alla tabella Nome, `COL_MIN` per ogni colonna scelta e il pannello di
    dettaglio; il pannello, a sua volta, non toglie alla tabella quello spazio con la barra a
    `SIDE_MIN`. Il bordo ha il tooltip con Ctrl+B. *Deciso.*
  - **Un clic su un totale** (CPU, Memoria, I/O, Rete) apre Prestazioni e scorre fino al grafico di
    quel totale, con il nome in cima alla pagina (o fin dove la pagina scorre); quando lo
    scorrimento arriva il grafico si accende per un istante: il fondo `C_HOVER` dietro nome,
    grafico e letture, che si spegne come un hover che esce (`TAU_HOVER_OUT`; con le animazioni
    spente niente). Il secondo clic di un doppio clic non fa niente. *Deciso.*
  - **Hover e tooltip dei totali:** prendono l'hover come le voci, e la mano, perché portano altrove come
    un collegamento; sulle voci il cursore è la freccia, come nella barra di [z]f. *Deciso.*
    Il cursore vale già al primo movimento del mouse. Il tooltip dice che cosa
    contano e su che cosa si misura la barra, aggiornato a ogni lettura, e in fondo "Clic:
    Prestazioni". *Deciso.*
- **Tabella** al centro: la parte scelta (§4 per i processi, §7 per le altre).
- **Pannello di dettaglio** a destra, come l'anteprima di [z]f (Alt+P lo apre e lo chiude, bordo
  trascinabile): la riga che ha il cursore (§6). Solo in Processi: nelle altre parti la tabella
  prende tutta la larghezza e il tooltip della riga dice il resto. *Proposta.* Il bordo si trascina
  con il gesto dei bordi della tabella (Esc torna a prima) e il doppio clic rimette la larghezza
  predefinita, come il bordo dell'anteprima di [z]f. *Deciso.*
- **Barra in fondo**, come quella di [z]f, da destra: lo scudo dei diritti (§5), il filtro, i
  contatori ("272 processi · 1 selezionato"); a sinistra gli avvisi. *Proposta.*
- **Un valore che invecchia:** nessun numero vecchio o parziale si mostra come se fosse di adesso.
  Vale per i totali, i grafici e l'elenco. *Proposta.*
  - **Manca per poco:** il valore di prima resta, al più 10 secondi (`READ_HOLD`); poi è vuoto ("—"
    sopra i grafici). Quando torna si rivede da solo.
  - **L'elenco** non letto da più di 10 secondi resta, con le righe in `C_FAINT`, e in fondo, al
    posto del conteggio, «Elenco non aggiornato» in `C_ERR`; nemmeno il campo del filtro dice il numero.
  - **Nei grafici** il tempo che nessuno ha misurato (il PC sospeso, Windows che non risponde) è un
    vuoto: la linea si interrompe, e non scende a zero. Una lettura in ritardo non lascia vuoti: il
    suo valore è la media di tutto il tempo passato.
  - **Dopo una sospensione** CPU e I/O dei processi sono vuoti per un giro, e chi è ordinato o
    filtrato per loro non si riordina finché non tornano.
- **Una finestra sola:** aprire [z]t con [z]t già aperto porta davanti quella che c'è. *Proposta.*

---

## 4. Processi

Una tabella piatta, con i gruppi (l'albero padre-figli no). È anche la scheda
"Dettagli" del task manager di Windows: le sue informazioni sono colonne.

- **Colonne** (menu delle colonne come in [z]f, con il tasto destro sull'intestazione): Nome (icona
  dell'exe e nome del file), PID, CPU, Memoria, I/O si vedono di predefinito; Descrizione (dalla
  versione dell'exe), Utente, Tipo, Riga di comando, Percorso, Avviato, Thread, Handle, Priorità,
  Commit, Connessioni, Servizi (quelli che il processo ospita) si scelgono. *Proposta.*
  - L'ordine delle colonne è fisso (Nome, Descrizione, Utente, Tipo, PID, CPU, Memoria, Commit, I/O,
    Thread, Handle, Connessioni, Priorità, Avviato, Servizi, Percorso, Riga di comando); quelle che
    non ci stanno cedono larghezza a partire dalla Riga di comando, e CPU per ultima.
  - **Una colonna di numeri o di date si vede intera, con la sua unità, o non si vede** ("952 …"
    non dice se sono KB o MB). Con la finestra stretta cede fino a quanto serve al suo testo più
    lungo, poi sparisce (`TableCols::hideUnfit`: `docs/core/DESIGN.md` §7); i testi cedono fino a
    `COL_MIN`, poi spariscono anche loro. Il minimo è un parametro del motore che ogni app dà alle
    sue colonne. *Deciso.* Vale in ogni parte: nei Servizi il numero è il PID, le App di avvio
    hanno solo testi.
    - Il testo più lungo (*Proposta*): PID 8 cifre, CPU "Sospeso", Memoria e Commit
      "999.999,9 MB", I/O "99.999,9 MB/s", Thread e Connessioni "9.999.999", Handle
      "99.999.999", Avviato con la data. A carattere 13 i minimi vanno da 62 (CPU) a 125 px
      (Avviato), 90 per la Memoria; la Priorità è un testo, e arriva a `COL_MIN`. Seguono il
      carattere, e allargano la larghezza predefinita quando non basta.
    - Una larghezza scelta trascinando il bordo resta com'è anche se un numero ci si tronca. Il
      doppio clic che adatta, invece, a un numero lascia il posto del suo testo più lungo, perché i
      valori cambiano ogni secondo: se basta, rimette la larghezza predefinita. *Proposta.*
    - Il pannello di dettaglio e la barra laterale si stringono solo per lasciare
      `COL_MIN` a ogni colonna scelta (§3); se ai numeri serve di più, si nascondono le colonne.
      *Proposta.*
  - Nascondere la colonna per cui si ordina rimette l'ordine per Nome; nasconderne una con un
    filtro lo toglie. *Proposta.*
- **Valori:**
  - CPU in % di tutti i processori, con un decimale ("4,2"); Memoria il working set privato
    (la colonna "Memoria" di Windows), in MB con un decimale; I/O letture più scritture al secondo
    (file, anche dalla cache e dalla rete), in KB/s o MB/s;
  - numeri a destra (`docs/core/DESIGN.md` §4); uno zero si scrive vuoto, così l'occhio va su chi
    consuma. *Proposta.*
  - Priorità con i nomi del menu ("Normale", "Sopra la norma"…, "Tempo reale"), mai un numero: un
    valore in mezzo prende il nome del livello in cui cade. *Proposta.*
  - le colonne nuove: Commit in MB come la Memoria; Thread, Handle e Connessioni (TCP) numeri interi
    con le migliaia; Avviato "21:39" se è di oggi, altrimenti "11/12/2026 21:39"; Tipo con le parole
    del gruppo ("App con finestre", "In background", "Servizi"); Descrizione, Utente, Riga di
    comando, Percorso e Servizi sono testi a sinistra, che se non ci stanno finiscono in "…" (Copia
    li dà interi). Un valore che non si legge (un processo protetto) è una cella vuota. *Proposta.*
- **Un processo che non si può aprire** (servizi, csrss, dwm…; `ARCHITETTURA.md`) ha comunque
  nome, PID, CPU, Memoria, I/O e percorso; le celle che non si leggono restano vuote e il tooltip
  dice "Accesso negato · i diritti dallo scudo in basso" (solo "Accesso negato" se [z]t li ha
  già). *Deciso.*
- **Ordine fermo**: ordinata per una colonna che cambia (CPU, Memoria, I/O), con
  il mouse sulla tabella o un menu aperto da lì i numeri cambiano ma le righe restano al loro
  posto; si riordina quando il mouse esce dalla tabella o con un clic sull'intestazione.
  - mentre l'ordine è fermo, un processo nuovo va in fondo, o nel suo gruppo, e uno finito resta in
    `C_FAINT` fino al riordino: niente si sposta sotto il mouse, e la lista scorre da sé di quanto
    serve. Una lista così corta da non poter scorrere tiene fuori i nuovi che sposterebbero la riga
    guardata, fino al riordino. *Proposta*;
  - oltre 200 righe finite (`GONE_MAX`) se ne vanno quelle fuori vista che nessuno ha scelto.
    *Proposta*;
  - i conteggi (in fondo, nei gruppi, nel menu del filtro) sono dei processi vivi, mai delle righe
    in grigio. *Proposta*;
  - selezione e cursore seguono il processo, non la posizione; con la tastiera l'ordine si ferma
    anche per qualche secondo dopo una freccia. Togliendo o accorciando il filtro (Esc, Backspace, ×,
    una voce del filtro di una colonna) il cursore resta sul suo processo, o va al primo se il
    filtro lo nasconde; scrivendo va al primo, come in [z]f. Con un percorso nel filtro ogni modifica è
    una ricerca nuova, e il cursore va al primo. *Proposta*;
  - scrivendo, incollando o trascinando un file il primo risultato è **scelto** (§5) e l'ordine si
    ferma come dopo una freccia. *Deciso.* Come in [z]f la selezione di una sola riga passa al primo
    risultato, e una di più righe resta. Una riga finita in cima, ancora in grigio, si salta.
    *Proposta*;
  - una riga nuova entra con la dissolvenza leggera; una che sparisce va via di colpo (§5 di
    `docs/core/DESIGN.md`);
  - chi è già in tabella non cambia gruppo e non esce da un filtro finché l'ordine è fermo, anche se
    il suo valore è cambiato: cambiano i numeri e i totali dei gruppi, e il resto aspetta il mouse
    fuori dalla tabella. *Proposta*;
  - in Servizi e App di avvio, dove le voci nuove sono rare, con i gruppi o con un filtro sullo
    stato anche le righe nuove aspettano il riordino. *Proposta.*
- **Ordine predefinito:** CPU, dal più alto, senza gruppi. *Proposta.*
- **Gruppi** (Raggruppa per…, dal menu del tasto destro sull'intestazione): App (stesso exe, cioè
  stesso percorso, comunque sia scritto: "vivaldi.exe · 14"), Utente ("Non letto" per i processi di
  cui non si apre il token), Tipo. Si apre e si chiude con un clic sull'intestazione, che resta
  dov'è; chiuso, un gruppo tiene i suoi totali; il cursore che era dentro passa alla prima voce dei
  gruppi dopo (come in [z]f), ma a differenza di [z]f la riga d'arrivo non si seleziona: nessuno l'ha
  scelta (§5).
  *Proposta: i valori, i totali e la selezione.*
  - **Tipo:** "App con finestre" ha almeno una finestra di primo livello visibile, senza
    proprietario e non "di strumenti" (come quelle della barra delle applicazioni; le finestre di
    un'app di Windows sospesa, che Windows nasconde con il "cloak", contano lo stesso). La cornice
    delle app di Windows è dell'app che contiene, anche per Chiudi; vuota non è di nessuno; "Servizi"
    ospita servizi di Windows; "In background" il resto. Un processo con finestra e servizi è
    un'app. L'ordine dei gruppi è questo, non l'alfabetico. *Proposta.*
  - **Ordine:** App e Utente alfabetici; dentro ogni gruppo l'ordine della colonna scelta. Per la
    colonna del gruppo l'ordine decide quello dei gruppi. *Proposta.*
  - **Totali nell'intestazione:** CPU, Memoria, I/O, Commit, Thread, Handle e Connessioni, in
    grigio, nelle colonne che si vedono: la somma di tutte le righe del gruppo (con il filtro; un
    processo finito, che resta in grigio finché l'ordine è fermo, non conta). PID, testi, priorità e
    avvio non hanno totale. *Proposta.*
  - Il gruppo Utente vuole gli utenti letti (una lettura sola per processo, sul suo thread): finché
    mancano non compare. Lo stesso il Tipo con finestre e servizi: il gruppo non compare, la colonna
    Tipo ha le celle vuote e il suo imbuto non si apre, finché non sono arrivati.
  - Il **tooltip** dell'intestazione dice il nome intero (per App il percorso), quanti processi e
    "Clic: chiudi il gruppo" (o "apri"). Il nome nell'intestazione si accorcia con "…" per non
    toccare i totali.
- **Filtro:** digitare filtra subito per nome e PID (la descrizione non ancora); filtro per colonna
  con l'imbuto nel titolo (il menu del filtro di [z]f, che dice quanti processi ha ogni voce) su
  CPU, Memoria, Utente, Tipo e Priorità. *Proposta.* Esc toglie prima il filtro scritto, poi quelli
  delle colonne.
  - **Il campo è una casella dopo un clic** (`docs/core/DESIGN.md` §7, «campo come casella»). Finché ha
    la tastiera, Canc cancella testo e non chiude processi, e Spazio scrive uno spazio invece di
    accendere o spegnere le app di avvio. Ogni parte ha il suo filtro: cambiando parte la casella si
    toglie.
  - **Fasce di CPU:** Inattivo (sotto lo 0,05%), Meno di 1%, Da 1 a 5%, Da 5 a 25%, Oltre 25%;
    **di Memoria:** Meno di 10 MB, Da 10 a 100 MB, Da 100 a 500 MB, Da 500 MB a 1 GB, Oltre 1 GB.
    Il menu mostra solo le fasce che hanno processi. *Proposta: le fasce.*
  - **Tipo** è una colonna come le altre (si mostra, si ordina, si filtra e si raggruppa): il menu
    del filtro ha "App con finestre", "In background" e "Servizi" con i loro conteggi, nell'ordine
    del gruppo.
- **Tooltip** di una riga: descrizione, percorso, riga di comando, utente, avvio, padre. Solo con il
  pannello di dettaglio chiuso: aperto, dice già le stesse cose. *Proposta.*

---

## 5. Azioni sui processi

Dal menu del tasto destro (anche con Menu e Maiusc+F10) e dalle scorciatoie (`kKeys`), sulle righe
scelte.

- **Un'azione tocca solo una riga scelta.** Sono quelle selezionate che si vedono; senza selezione
  quella del cursore, se l'ha scelta chi usa [z]t: un clic, una freccia, Ctrl+A, o la prima riga dopo
  aver scritto nel filtro (§4). *Deciso.* Vale in Processi, Servizi e App di avvio.
  - Una riga dove il cursore è arrivato da solo (la sua è finita, un filtro o un gruppo l'ha
    nascosta, la parte si è appena aperta) non si tocca: l'azione non fa niente, con l'avviso "Scegli
    prima la riga: clic o frecce". *Deciso;* le parole: *Proposta.*
  - Un filtro che [z]t rimette da solo (riaperto con i diritti) non sceglie niente; un collegamento a
    un processo (pannello, "Vai al processo") sceglie la riga d'arrivo; Ctrl+clic che toglie l'ultima
    scelta non ne lascia nessuna. *Proposta.*
  - Il menu da tastiera (Menu, Maiusc+F10) su una riga non scelta non si apre, con lo stesso avviso;
    il tasto destro la sceglie. Se le righe scelte sono finite: "La riga scelta non c'è più".
    *Proposta.*
  - Fra le righe di un'azione ne guida una: quella del cursore se è tra loro, se no la prima viva.
    Da lei vengono il verso di Riprendi, dell'interruttore, dell'efficienza e di un processore, le
    spunte del menu, Apri percorso e Vai al processo. *Proposta.*

- **Chiudi** (Canc), prima gentile poi forzata:
  - il primo Canc chiede alle finestre del processo di chiudersi, come un clic sulla loro ×:
    l'app può chiedere di salvare. Le finestre di strumenti (che la barra delle applicazioni non mostra)
    non si toccano: di `explorer.exe` si chiudono le cartelle, non la barra né il desktop. Avviso "Chiesto a vivaldi.exe di chiudersi"; la riga dice
    "Chiusura…" (in `C_DIM`, `C_DIM_SEL` sulla riga selezionata, a destra del nome) finché aspetta;
  - nemmeno una finestra disattivata (aspetta un suo dialogo) né il dialogo di una finestra visibile
    ricevono la richiesta: chiuderlo lascerebbe il programma a metà. Se non ne resta nessuna,
    "Terminare?" subito. *Proposta;*
  - se dopo `CLOSE_WAIT` (2 s) il processo è vivo, o subito se non ci sono finestre, la riga passa alla **conferma sul
    posto** del motore (DESIGN comune §7): "Terminare?" in `C_ERR`; il secondo Canc, o un clic su
    "Terminare?", lo termina ("vivaldi.exe terminato"). *Proposta: il tempo e le parole;*
  - le regole della conferma sono quelle del motore, anche quando l'ha armata un tasto: si annulla
    col mouse che esce dalla riga o dalla finestra (compreso il primo movimento, se il mouse stava
    altrove), con Esc, con un altro tasto, con un clic (anche destro) altrove, con un filtro o un
    ordine nuovi; un tasto tenuto premuto e il secondo clic di un doppio clic non contano. Un
    modificatore da solo, tasto Windows compreso, non la annulla (la conferma di Maiusc+Canc comincia
    da Maiusc);
  - **decide Windows, non un elenco di nomi:** "Terminare?" compare solo se Windows lascia terminare il
    processo, e uno che Windows segna come critico (`IsProcessCritical`) è sempre rifiutato. Uguale con e
    senza diritti, senza eccezioni per nome. *Deciso.*
    - Il critico si rifiuta prima di tutto, anche della richiesta alle finestre: "csrss.exe è
      indispensabile a Windows: terminarlo fermerebbe il PC". *Proposta: le parole.* Senza diritti, di chi
      non si apre nemmeno per leggerlo non si sa se è critico: l'avviso è quello del rifiuto, qui sotto.
    - Chi non si può terminare dà "Accesso negato a <nome>", con lo scudo se [z]t è senza diritti.
      *Proposta: le parole.* Se ha una finestra gli si chiede lo stesso di chiudersi: se dopo l'attesa è
      ancora vivo, l'avviso al posto della domanda.
    - Con una riga rifiutata tra più righe, o nell'albero, non parte niente per nessuna: nessuna
      richiesta e nessuna domanda. Se quella che non si può terminare ha una finestra, la richiesta di
      chiudersi parte per tutte e il rifiuto arriva dopo l'attesa, al posto di tutte le domande. Di due
      che non si possono terminare, quella con una finestra la riceve anche se l'altra non ne ha.
      *Proposta.*
  - per tutto il gesto il PID di un suo processo finito non passa a un altro, e un finito dà "non c'è
    più", non "Accesso negato". Se la sua riga se ne va e il cursore passa a un'altra, Canc non agisce
    su di lei (riga scelta, sopra). *Proposta;*
  - un clic o un Canc termina tutte le righe che la aspettano; [z]t non termina se stesso da fuori:
    chiude la sua finestra;
  - **Chiudi l'albero** (Maiusc+Canc): il processo con tutti quelli nati da lui (stesso padre,
    avviati dopo), con la stessa conferma su ogni riga. L'albero si ricalcola mentre il gesto dura,
    così chi nasce intanto è compreso, anche se il padre si è già chiuso. [z]t si chiude per ultimo; se
    resta solo lui la finestra si chiude senza domanda. *Proposta;*
  - **un gesto, una sola attesa e una sola domanda** (albero o più righe scelte): se una riga ha finestre,
    "Chiusura…" sta su tutte, e dopo `CLOSE_WAIT` "Terminare?" compare insieme su quelle ancora vive. Per
    il mouse le righe del gesto già finite (in grigio) contano come quelle che chiedono: muoverlo lì non
    annulla. *Proposta.*
  - **la domanda sta dove si guarda:** se a chiederla non è la sola riga del cursore, un avviso dice quante
    sono ("3 processi da terminare: Canc per confermare") finché la domanda c'è, perché alcune possono
    non vedersi (il filtro, un gruppo chiuso). *Deciso;* le parole: *Proposta;*
  - **se la riga del cursore se ne va** (il padre si è chiuso) e il cursore passerebbe a un processo
    estraneo, va alla prima riga che chiede (*Proposta*); se nella lista non ce n'è nessuna la domanda si
    annulla, con l'avviso "2 processi non terminati: non si vedono nella lista" (*Deciso;* le parole:
    *Proposta*). Finché l'avviso si vede un altro Canc non agisce, un altro tasto o un clic lo libera.
    *Proposta;*
- **Sospendi e Riprendi:** un processo sospeso (tutti i suoi thread fermi) ha CPU vuota e
  "Sospeso" in `C_DIM` nella colonna CPU. Il comando del menu è uno solo, "Riprendi" se è sospesa
  la riga che guida, e agisce solo sulle righe che cambiano. Un processo sospeso più volte, dopo
  Riprendi, "è ancora sospeso" e l'avviso lo dice. [z]t non sospende se stesso
  (avviso), e con una sospensione ancora in corso un'altra non parte (avviso, che dice da quanto se
  dura oltre `SUSPEND_LATE`). Se tutte le righe sono già nello stato chiesto l'avviso lo dice. *Proposta: l'aspetto.*
  - **Anche qui decide Windows:** un critico e chi Windows non lascia sospendere sono rifiutati come
    nella chiusura, senza sospendere nessuna riga: "csrss.exe è indispensabile a Windows: sospenderlo
    bloccherebbe il PC", o "Accesso negato a <nome>". *Deciso.* Riprendi vale.
- **Priorità** (sottomenu a scelta sola: Alta, Sopra la norma, Normale, Sotto la norma, Bassa) e
  **Affinità** (sottomenu con un processore per voce, voci a spunta che non chiudono il menu,
  e "Tutti i processori"), **Modalità efficienza** (a spunta; accende la modalità efficienza di
  Windows e la priorità Bassa). Il sottomenu prende il posto del menu, come "Raggruppa per…" in
  [z]f, e la spunta mostra ciò che ha già la riga che guida. Tempo reale non c'è. Sono solo nel menu: senza scorciatoia. *Proposta.*
- **Apri percorso**: la cartella dell'exe con l'exe selezionato, nel file
  explorer predefinito di Windows: [z]f se è attivo "[z]f al posto di Explorer", altrimenti Esplora
  file. Con i diritti sempre la shell di Windows, mai un programma scritto nel registro
  dell'utente; con i diritti di un altro account la finestra è di chi sta usando il PC. Si apre con
  Ctrl+Invio, e dal collegamento del percorso nel pannello.
- **Copia** (Ctrl+C): le righe selezionate come testo, con le colonne scelte (anche quelle nascoste
  per lo spazio), separate da tabulazioni. *Proposta.*
- **Un'azione che non riesce** (processo di un altro utente, elevato, protetto) dà l'errore con
  `notice`: "Accesso negato a csrss.exe"; niente finestre. Con più righe l'avviso dice quante sono
  riuscite e quante no, per ogni motivo (negato, non c'è più, critico, ancora sospeso), separate da
  " · ". *Proposta.*
- **Diritti** (su richiesta, non sempre né mai): [z]t parte senza diritti di amministratore. Lo
  scudo 🛡 nella barra in fondo, all'estremo destro, in `C_DIM` (tooltip "Diritti di
  amministratore"), apre la richiesta di Windows e riapre [z]t con i diritti, nella stessa parte
  e con lo stesso filtro; con i diritti lo scudo è in `C_ACCENT` e un clic dà solo l'avviso "[z]t
  ha già i diritti di amministratore". Anche nel menu ("Riavvia come amministratore"). Se si
  rifiuta la richiesta, un avviso lo dice e [z]t resta com'è. *Proposta: lo scudo e dove sta.*
  - **Che cosa può fare con i diritti:** come Gestione attività, [z]t accende il privilegio di debug e
    arriva anche ai processi di sistema: li termina, li sospende, ne cambia priorità e affinità, dove
    Windows lo lascia fare (Chiudi e Sospendi, sopra). *Deciso.*
  - **Finestra con i diritti e UIPI:** Windows non lascia a un'app senza diritti mandare messaggi a
    una con i diritti (UIPI). Una copia di [z]t senza diritti, aperta quando ce n'è una con i
    diritti, la trova (il mutex non si apre) ma non può portarla davanti.
  - **Con la password di un altro account** impostazioni e tema restano quelli di chi sta usando il PC
    (DESIGN comune §7, "I dati sono di chi sta usando il PC"), come le sue App di avvio (§7). *Proposta.*
  - **Il passaggio:** la vecchia istanza si chiude solo quando la nuova è partita, e se la nuova non
    parte resta aperta. Vale anche con la password di un altro account. *Deciso.* La nuova aspetta che
    la vecchia finisca fino a `ELEVATE_WAIT` (5 s: argomento `--dopo=<pid>`), poi si apre lo stesso;
    il filtro passa con `--filtro=`. *Proposta.*
  - **Gli avvisi:** "[z]t con i diritti si è chiuso prima di aprirsi: questo resta com'è", e per un
    clic sullo scudo mentre la nuova parte "[z]t con i diritti sta già partendo". *Proposta.*

---

## 6. Pannello di dettaglio e file aperti

- **Dettaglio** della riga col cursore, come l'anteprima di [z]f, dall'alto:
  - icona, nome, descrizione ed editore (dalla versione dell'exe), PID;
  - percorso (collegamento: Apri percorso), "Comando" (la riga di comando, fino a 4 righe), utente,
    avvio;
  - padre e figli (collegamenti: portano il cursore lì; "+ 10 altri" oltre sei), priorità, servizi
    ospitati, connessioni TCP;
  - CPU e Memoria degli ultimi 60 secondi in piccolo, poi i **file aperti**.

  Aspetto: le etichette e la descrizione in `C_DIM`, i valori in `C_TEXT`; l'editore e il valore che non si legge
  ("—") in `C_FAINT`; i collegamenti in `C_ACCENT`, sottolineati in `C_TEXT` col mouse sopra e con
  la mano; il bordo a sinistra `C_LINE` (`C_SEL_EDGE` sotto il mouse o trascinandolo, con il
  cursore ↔). Tooltip del percorso ("Apri percorso", con la scorciatoia), dei collegamenti ("Vai
  al processo") e del bordo.

  I due grafici sono quelli del motore (DESIGN comune §7, "Grafico degli ultimi secondi"): area con
  linea, alti `DETAIL_GRAPH_H`; sopra il nome in `C_DIM` e a destra il valore attuale e il massimo
  dei 60 s ("4,6% · max 9,3%"). CPU sul 100% di tutti i processori, Memoria in MB sul massimo
  arrotondato (1, 2 o 5 × 10ⁿ, mai sotto 1 MB). Col mouse sopra, la linea sul campione e il
  tooltip dell'istante (il valore e quanti secondi fa), che segue le letture col mouse fermo.
  *Deciso.*

  Un testo che non ci sta e finisce in "…" (nome, descrizione, percorso, riga di comando, servizi,
  padre e figli, file aperti) si legge per intero nel tooltip, a capo, fino a `TIP_FULL_MAX`
  caratteri; per il percorso e per padre e figli il testo intero è il titolo del tooltip del
  collegamento. *Deciso.* Se non sta nella finestra in altezza si ferma prima, con i puntini. *Proposta.*

  Ciò che non si legge (un processo protetto) è "—", anche i servizi e le connessioni; di un processo
  finito restano comando, utente e avvio già letti, e servizi, connessioni e file aperti diventano "—",
  mai "…". La riga di comando che non si può leggere dice "Accesso negato" in `C_FAINT`. *Proposta.*

  Un dettaglio che tarda non ferma quello del processo su cui si passa dopo. Le letture lente stanno su un thread, con una
  cache per processo: il pannello mostra subito ciò che c'è e il resto arriva dopo; l'intestazione ha
  l'icona grande dell'exe (senza il percorso, la generica degli exe), che entra con la dissolvenza
  delle icone e fino ad allora lascia il posto vuoto. *Proposta.*
- **File aperti da un processo:** in fondo al pannello, una sezione che resta aperta o chiusa
  (`file_aperti`). Aperta, i file su disco (anche le cartelle) si leggono con il resto del dettaglio
  per ogni processo su cui il cursore si ferma; chiusa, mai. Senza diritti si leggono solo i processi
  dell'utente. *Deciso.*
  - Il titolo "File aperti · N" con la freccia dei gruppi della tabella: `C_DIM`, `C_TEXT` col mouse
    sopra, la mano; tooltip "Mostra i file aperti" / "Nascondi i file aperti".
  - Ogni riga ha il nome in `C_TEXT` e la cartella dopo in `C_DIM`, finché c'è posto, poi "+ N
    altri"; senza file, "Nessun file aperto" in `C_DIM`. Un processo che non si apre dice "Accesso
    negato" in `C_FAINT`; uno finito, o senza l'elenco degli handle, "—".
  - Un file di cui il nome non arriva (Windows non risponde, per esempio una cartella che un programma
    sta aspettando) non ferma niente: in fondo all'elenco "Qualche file non risponde" in `C_DIM`, e il
    conto del titolo conta quelli che si leggono (senza nessuno, niente conto). *Proposta.*
- **Chi tiene aperto un file:** un percorso scritto nel filtro (comincia con `C:\` o `\\`, anche tra
  virgolette, con `/` o con `\\?\` davanti) mostra
  solo i processi che lo tengono aperto; un file trascinato su [z]t (anche da [z]f) scrive il suo
  percorso nel filtro e cerca subito. Si chiudono con Canc e la conferma sul posto delle azioni
  (§5). *Deciso.*
  - **Il file trascinato ridà la tastiera alla lista**, anche se era nella casella del filtro: si
    trascina un file proprio per arrivare a quei processi, e Canc è per loro, non per il testo del
    filtro. Il percorso resta nel filtro. *Deciso.*
  - **Al rilascio [z]t viene in primo piano:** Windows lascerebbe davanti la finestra da cui si è
    trascinato, e Canc eliminerebbe lì il file. *Deciso.* Non per un file scartato o col percorso
    troppo lungo: non c'è un processo trovato, e Canc andrebbe a uno che non c'entra. *Proposta.*
  - Scrivendo, la ricerca parte dopo una pausa (`HOLD_DELAY`); la lista dice "Cerco chi lo tiene
    aperto…", con l'anello da quando il thread cerca, per almeno un giro (DESIGN comune §5; con le
    animazioni spente niente attesa); poi, se non c'è nessuno, "Nessun processo lo tiene aperto". Se la
    ricerca non parte, "Ricerca non partita" in `C_ERR` con l'avviso dell'errore. Con un percorso nel
    filtro e la lista vuota la barra in fondo non conta e il pannello resta vuoto: lo dice la lista, a
    capo se non ci sta (`HOLD_TEXT_LINES`). *Proposta.*
  - **[z]t non dice "nessuno" se non lo sa:** se non trova nessuno e dei processi non si sono potuti
    leggere, la lista dice "Nessuno tra i processi che Windows lascia leggere". *Deciso. Proposta: le
    parole.* Con dei risultati, e con i diritti, la lista non aggiunge niente.
  - **La frase dice anche la causa**, se è un'altra: "…, ma qualche file non risponde", "…, ma Windows
    non apre il percorso", "…, ma qualcuno usa un altro nome del server"; di un file in rete dice "su
    questo PC". *Proposta.*
  - **"Il percorso non esiste" solo se manca davvero** dove l'unità e la cartella ci sono; se no "L'unità
    Q: non si raggiunge", "Il percorso di rete non si raggiunge" o, per un collegamento verso ciò che non
    c'è, "Il percorso non si raggiunge". *Proposta.*
  - **Una cartella** trova anche chi ha l'exe o una DLL lì dentro, e [z]t compare se è lui. *Proposta.*
  - Avvisi: senza diritti, dove la ricerca vede solo i processi dell'utente (cartelle, DLL di
    sistema), "Senza diritti si cerca solo tra i processi dell'utente"; "Più file trascinati: cercato
    solo il primo"; "Percorso troppo lungo da cercare"; se di qualche file il nome non arriva, "Qualche
    file non risponde: ci possono essere altri processi" (senza diritti, con lo scudo, le due cose in un
    avviso solo). Il processo che ha quel file, se non ha altro sotto il percorso, non compare.
    *Proposta.*
  - Avvisi in rete, anche con dei risultati (può tenerlo aperto un altro PC): "Cercato solo su questo PC"
    e "Qualcuno usa un altro nome del server". Con i diritti, se l'unità non si raggiunge, "Con i diritti
    di amministratore Windows può non vedere le unità di rete e di subst". *Proposta.*
  - L'elenco è quello del momento della ricerca: chi apre il file dopo non compare finché il filtro
    non si riscrive. *Deciso.*
  - **Finiti tutti i processi trovati, la ricerca riparte da sola, una volta:** chi li ha chiusi vuole
    sapere se ora il file è libero. *Deciso.* Chi compare così non è scelto: un Canc di troppo andrebbe a
    lui. Un "Chiudi" su una riga trovata le permette di ripartire ancora; se no, finiti anche i secondi,
    la lista dice "I processi trovati sono finiti". Un trovato che la tabella non mostra ancora: "Trovato,
    entra nell'elenco alla prossima lettura". *Proposta.*
  - La ricerca che riparte aspetta la fine di un gesto (un menu, un trascinamento, "Chiudi l'albero" con
    dei figli ancora vivi) e non ripete gli avvisi della prima. *Proposta.*

---

## 7. Servizi, App di avvio, Prestazioni

- **Servizi:** una tabella con le regole di quella dei processi (menu delle colonne, filtro,
  ordine fermo, gruppi, Copia).
  - **Colonne:** Nome (quello leggibile, "Spooler di stampa"), Stato, Avvio, PID si vedono di
    predefinito; Nome breve ("Spooler"), Descrizione, Account e Percorso (la riga di comando del
    servizio) si scelgono. *Deciso.*
  - **Valori:** Stato "Avviato" o "Fermo", e durante un cambio "Avvio…" o "Arresto…" in `C_DIM`
    (*Deciso*); "In pausa" per un servizio sospeso; Avvio "Automatico", "Automatico (ritardato)",
    "Manuale", "Disabilitato", e "Non letto" (cella vuota, nel filtro e nei gruppi) per un servizio
    che senza diritti non dà la configurazione; il PID vuoto se il servizio è fermo, e porta al
    processo in Processi (sotto). *Proposta.*
  - **Ordine predefinito** per Nome; filtro per colonna su Stato e Avvio; gruppi per Stato, Avvio
    e Processo (i servizi ospitati dallo stesso svchost). *Deciso.*
  - **Azioni** (menu del tasto destro): Avvia, Ferma, Riavvia, solo quelle che cambiano qualcosa
    sulle righe scelte (§5); solo con i diritti, altrimenti l'avviso dei diritti (sotto, e §5). Un
    servizio che non si ferma (altri dipendono da lui, o non accetta l'arresto) dà l'errore con
    `notice`. Il tipo di avvio non si cambia. *Deciso.*
    - **Un'azione che adesso non vale:** un servizio già in avvio o in arresto dà "È in corso un
      avvio o un arresto"; Avvia su uno in pausa dice che Riavvia lo fa ripartire. *Proposta.*
    - **Senza scorciatoia:** Avvia, Ferma, Riavvia e Vai al processo sono solo nel menu, perché un
      tasto premuto per sbaglio fermerebbe un servizio di sistema. *Deciso.*
  - **Un'azione è finita quando Windows dice lo stato chiesto.** Se non ci arriva, l'avviso dice in
    che stato è rimasto il servizio e perché ("… è rimasto fermo: Windows lo sta eliminando", "… si
    è avviato e poi si è fermato (errore 1067)", "… si sta ancora fermando"); con più righe dice chi
    è riuscito e ogni motivo di chi no. Ogni riga si libera quando il suo servizio ha finito.
    *Proposta.*
    - **Riavvia** non ferma ciò che sa di non poter riavviare (Disabilitato, o che Windows sta
      eliminando, letto subito prima), e ciò che ha fermato lo riavvia o lo dice. Con un arresto
      oltre 20 s avvisa ("[z]t lo riavvia appena è fermo") e aspetta fino a 2 minuti. *Proposta.*
    - **Con più righe** chi dipende da un altro servizio scelto si ferma prima di lui e si avvia
      dopo. Chi dipende e non è scelto non si tocca: il servizio resta com'è, e l'avviso lo dice.
      *Proposta.*
    - **Chiudere [z]t con un'azione in corso:** la finestra sparisce e il processo esce quando
      l'azione è finita, al più dopo un minuto; un riavvio non ancora cominciato non parte. Se non
      riesce lo dice un avviso a comparsa. Riaprire [z]t intanto fa tornare la stessa finestra; se
      quella ha i diritti e il nuovo no, Windows non lo permette e se ne apre un'altra. *Proposta.*
  - **Avvio, Account e Percorso** cambiati da fuori si vedono entro circa mezzo minuto, subito per
    un servizio che cambia stato o dopo un'azione. *Proposta.*
  - **Un salto a un processo che non si vede** (Vai al processo, i collegamenti del dettaglio) dice
    il motivo vero: il filtro lo nasconde, è in un gruppo chiuso, non è ancora nell'elenco, non c'è
    più. *Proposta.*
  - **L'avviso dei diritti** è "Servizi: servono i diritti di amministratore" con lo scudo del font
    di icone davanti (l'avviso con un'icona del motore): il carattere 🛡 nel font del testo esce come
    un quadratino. Lo scudo è anche negli altri avvisi dei diritti: le App di avvio, "Accesso negato
    a …" dei processi (solo senza diritti) e la ricerca di chi tiene aperto un percorso senza
    diritti. *Deciso: lo scudo; Proposta: gli altri avvisi.*
  - **L'icona della riga** è l'ingranaggio (`IC_SETTINGS`), la stessa per tutti, come nel task
    manager di Windows. *Deciso.*
  - **Il PID** è un collegamento, come quelli del pannello di dettaglio (`C_ACCENT`, la mano):
    porta al processo con un doppio clic sulla cella e con "Vai al processo" nel menu. La mano e la
    sottolineatura solo sul testo del PID; il PID vuoto (servizio fermo) non è un collegamento.
    Resta in `C_ACCENT` anche sulla riga selezionata, dove il contrasto scende a circa 4,3:1 (3,5:1
    col mouse sopra la riga): accettato, è un numero breve e col mouse sul PID diventa `C_TEXT`
    sottolineato. *Deciso.*
  - **Il menu** ha anche Vai al processo, Copia (Ctrl+C) e, senza diritti, Riavvia come
    amministratore; `--parte=servizi` riapre [z]t sui Servizi. *Proposta.*
  - **Tooltip della riga:** il nome intero, poi nome breve, descrizione, account e percorso; non
    dice i gesti (il PID e l'interruttore si spiegano da sé). *Deciso.*
  - **Senza righe:** "Nessun risultato per il filtro" in `C_DIM`, come i processi; se la lettura
    non riesce, "Servizi non letti" in `C_ERR`. *Proposta.*
- **App di avvio:** una tabella come le altre. Un valore di `Run` senza un comando (vuoto, o solo
  virgolette) non è una voce, come in Gestione attività. *Proposta.*
  - **Colonne:** Nome (la descrizione dell'exe, o il nome della voce se non ce l'ha), Editore, Dove
    (Registro dell'utente, Registro di tutti, Cartella dell'utente, Cartella di tutti, App in
    pacchetto), Stato si vedono di predefinito; Comando si sceglie. *Proposta.*
  - **Stato:** l'interruttore del motore (DESIGN comune §7), lo stesso delle opzioni di [z]f. Un
    clic sull'interruttore accende o spegne subito (un altro clic torna indietro), Spazio cambia le
    righe selezionate, e nel menu c'è "Accendi" o "Spegni". Accendere e spegnere scrive solo
    `StartupApproved`, come Windows; non si aggiungono né si tolgono voci. Le voci di tutti gli
    utenti si cambiano solo con i diritti (senza, l'avviso dei diritti). Accendi e Spegni non hanno
    scorciatoia, e "Spazio" non compare accanto nel menu. *Deciso.*
  - **Come si comporta l'interruttore:** è solo l'interruttore, senza parole; "Accesa" e "Spenta"
    sono nel filtro, nei gruppi, nel tooltip e in Copia. Un clic cambia solo la sua riga, anche il
    secondo di un doppio clic (che la rimette com'era, anche se la prima scrittura non è ancora
    finita: la riga cambia subito e l'ultima richiesta si scrive quando torna la prima). *Deciso.*
  - **Spazio ed esito:** Spazio dà alle righe scelte (§5) lo stato opposto a quello della riga che guida, e con un
    filtro scritto scrive nel filtro. Quando la scrittura riesce nessun avviso: lo dice
    l'interruttore; se non riesce la riga torna com'era e l'avviso dice perché. *Deciso.*
    Se la riga del cursore non si può cambiare (di tutti gli utenti, senza diritti) il verso lo dà la
    prima delle scelte che si può cambiare. *Proposta.*
  - **Le app in pacchetto** (MSIX, quasi sempre dal Microsoft Store), con Dove «App in pacchetto»:
    il nome vale anche per quelle che non vengono dal Microsoft Store. *Deciso.*
    - **Sola lettura:** l'interruttore dice lo stato ma non lo cambia, e con loro il menu ha «Apri
      le impostazioni di avvio», la pagina di Windows dove si cambiano; [z]t non scrive dove Windows
      non lo prevede. *Deciso.*
    - **Interruttore** attenuato (acceso `C_DIM`, spento `C_FAINT`); il clic e lo Spazio danno
      l'avviso «Le app in pacchetto si cambiano dalle Impostazioni di Windows», o che lo stato lo
      decide un criterio e non si cambia. Con voci miste cambiano solo le altre, che danno anche il
      verso, con un avviso solo (quello dei diritti se serve anche lui); Accendi e Spegni contano
      solo le altre. *Proposta.*
    - **Al ritorno a [z]t** dopo «Apri le impostazioni di avvio» l'elenco si rilegge: la modifica si
      vede subito. *Deciso.* Vale per ogni ritorno da lì in poi, con qualsiasi parte, perché le
      Impostazioni restano aperte e la barra laterale conta le accese. *Proposta.*
    - **Stato:** Accesa o Spenta; il tooltip dice se l'ha spenta l'utente o se lo decide un criterio
      (di chi amministra il PC). Un valore che [z]t non conosce è «Non letta», senza interruttore:
      non si indovina. *Proposta.*
    - **Nome** dell'attività, o dell'app, o del pacchetto, o il suo identificativo; mai il nome di
      una risorsa («ms-resource:…»). L'icona è quella dell'exe dell'app. Un'app con più attività ha
      una riga per ognuna; una tolta non si vede, anche se il registro la ricorda. *Proposta.*
  - **Nome** delle altre: la descrizione dell'exe; senza, il nome del valore o del file senza ".lnk"
    (Discord si chiama "Update", come la descrizione del suo exe). *Proposta.*
  - **Ordine** per Nome; filtro per colonna su Editore, Dove e Stato; gruppi per Dove, Stato ed
    Editore; con l'ordine fermo una voce spenta sotto il filtro "Accesa" resta in vista fino al
    riordino. *Deciso.*
  - **Si rilegge** a ogni apertura della parte, dopo ogni scrittura e di ritorno dalle impostazioni
    di avvio (sopra): le voci cambiano quando si installa qualcosa, e nessuno lo dice.
    `--parte=avvio` riapre [z]t sulle App di avvio. *Deciso.*
  - **Senza righe:** "Nessuna app di avvio" in `C_DIM` (o "Nessun risultato per il filtro").
    *Proposta.*
  - **Una sorgente che non si legge** (una chiave, una cartella, o lo stato delle sue voci) non vale
    "non c'è niente": le sue righe restano com'erano, le altre si leggono, e un avviso la nomina,
    "App di avvio non lette: Registro di tutti (errore 5)", una volta per errore. Senza righe resta
    scritto "App di avvio non lette" in `C_ERR`. Una chiave o una cartella che non esiste è vuota,
    senza avviso. *Proposta.*
  - **Di chi sono le voci dell'utente:** di chi sta usando il PC, anche quando i diritti sono arrivati
    con la password di un altro account; mai dell'amministratore, e accendere o spegnere scrive lì.
    Sono quelle che chi guarda si aspetta. *Deciso.*
    - **Chi sta usando il PC** è l'account che ha aperto la sessione di Windows in cui c'è [z]t, non
      chi ha avviato Explorer. Nel tooltip la chiave di un altro account è `HKU\<SID>\…`. *Proposta.*
    - **Se non si sa chi è** le voci dell'utente non si mostrano, quelle di tutti sì, e si dice.
      *Deciso.* L'avviso: "App di avvio non lette: quelle dell'utente, perché Windows non dice chi sta
      usando il PC"; su un interruttore: "<nome> non cambiata: Windows non dice chi sta usando il PC".
      *Proposta.*
    - **La cartella dell'utente su un'unità che [z]t non vede** (collegata da un altro account, o
      senza i diritti) è una sorgente non letta, non una cartella vuota. *Proposta.*
  - **Un exe di un altro PC** non fa aspettare l'elenco: la riga c'è subito, con il nome della voce e
    l'icona generica, e prende nome, editore e icona quando il server risponde. *Proposta.*
  - **L'avviso dei diritti:** "App di avvio di tutti gli utenti: servono i diritti di
    amministratore", con lo scudo come quello dei Servizi. *Proposta.*
- **Prestazioni:** i grafici degli ultimi 60 secondi con il grafico del motore (DESIGN comune §7):
  area con linea, scale, due serie, righe, tooltip.
  - **La pagina** prende il posto della tabella, senza pannello di dettaglio: tutti i grafici a
    vista in una griglia di due colonne, una se ognuna sarebbe più stretta di `PERF_COL_MIN` (360
    px); ordine CPU, Memoria, I/O, Rete, poi un grafico per scheda video. Se la finestra è bassa
    la pagina scorre con la rotellina e con frecce, PagSu, PagGiù, Home e Fine. Niente si clicca
    per vedere tutto: la barra laterale fa già da elenco. *Deciso.*
  - **Le misure** in `theme.h`: `PERF_COL_MIN` 360, l'altezza di un grafico `PERF_GRAPH_H` 120, i
    grafici per processore larghi almeno `PERF_EACH_MIN` 120 e alti `PERF_EACH_H` 48. *Proposta,
    da vedere a schermo.*
  - **Sopra ogni grafico** il nome in `C_DIM`, a destra il valore attuale e il massimo dei 60 s in
    `C_TEXT`; per I/O e Rete la scala dopo, in `C_DIM` ("· su 5 MB/s"). Scale: CPU e GPU sul 100%,
    Memoria sul totale, I/O e Rete in byte al secondo sul massimo arrotondato, mai sotto 1 KB/s.
    Due serie: I/O lettura (area) e scrittura (linea `C_GRAPH_2`), Rete ricezione (area) e invio
    (linea). *Deciso.*
  - **I/O e Rete sopra il grafico:** il valore e il massimo sono la somma delle due serie, lo
    stesso numero del totale della barra laterale, e la scala va sul massimo della somma, così il
    massimo non la supera mai. *Proposta.*
  - **Sotto ogni grafico** una riga di letture in `C_DIM`. *Deciso.* Quali, *Proposta*: CPU
    processi, thread, attivo da (il tempo dall'avvio di Windows); Memoria in uso, disponibile,
    impegnata su limite; I/O lettura, scrittura, tempo attivo del disco più occupato; Rete
    ricezione, invio, velocità del collegamento; GPU il nome della scheda e la memoria dedicata.
    Le parti su un tutto si scrivono come nella barra laterale ("Impegnata 33,3/63,1 GB").
  - **GPU:** un grafico per scheda, col nome "GPU 1", "GPU 2" se sono più d'una; l'uso è quello
    del motore più occupato della scheda (come Gestione attività). Le schede senza nome e senza
    memoria dedicata non hanno il grafico. *Proposta.*
  - **Le letture della GPU e dei processori** partono alla prima apertura della parte: prima il
    grafico GPU è vuoto e cresce da destra. *Deciso.*
  - **CPU per processore:** il titolo della CPU ha la freccia ˅/› come i gruppi della tabella
    (`C_FAINT`, `C_DIM` col mouse sopra, il nome in `C_TEXT`), con il tooltip "Clic: mostra un
    grafico per processore"; un clic, o la voce a spunta "Per processore" nel menu del tasto destro
    sulla pagina, apre sotto la riga della CPU una griglia di grafici piccoli larga quanto la
    pagina, uno per processore logico, senza testo (il valore nel tooltip, con il numero del
    processore). Di predefinito chiuso, ricordato in `impostazioni.txt` (`per_processore`).
    *Deciso.*
  - **Il secondo clic** di un doppio clic sul titolo non lo rimette com'era; "Per processore" non
    ha scorciatoia. *Proposta.*
  - **Il tooltip** di un grafico è quello del motore: il nome, il valore di ogni serie e quanti
    secondi fa; col mouse fermo segue i campioni nuovi. *Deciso.*
  - **La barra di scorrimento:** la pagina ha quella delle tabelle, solo se il contenuto non ci sta,
    con il cursore da trascinare. *Deciso.* Il resto è come nelle tabelle (DESIGN comune §7): solo il
    cursore, un clic sulla traccia lo porta lì e lo prende, Esc durante il trascinamento torna allo
    scorrimento di prima, rotellina e tasti stanno fermi finché lo si tiene. La colonna della barra
    (`UI.sbW`, a destra della pagina a vista) c'è sempre, come nelle tabelle: quando la pagina
    comincia a scorrere i grafici non si spostano né cambiano larghezza. *Proposta.*
  - **I numeri** della pagina hanno un decimale ("40,2 KB/s", "Impegnata 33,3/63,1 GB"), quelli
    della barra laterale sono arrotondati ("40 KB/s", "19/31 GB"): la barra è stretta e si legge di
    colpo, la pagina si guarda da vicino. *Deciso.*

---

## 8. Tempi

- **Contenuto a schermo:** l'elenco pieno (nomi, PID, Memoria, I/O vuoto) nello stesso tempo di
  [z]f, 64–80 ms dall'avvio; la lettura dei processi costa 1 ms. *Proposta.*
- **CPU:** vuota al primo frame; la prima stima dopo una seconda lettura a 250 ms, poi ogni
  secondo. *Proposta.*
- **Icone:** arrivano su un thread con la dissolvenza delle icone di [z]f; lo spazio è fisso, niente
  si sposta. *Proposta.*
- **Aggiornamento al secondo:** lettura e differenze sul thread entro 2 ms, lavoro del thread
  dell'interfaccia entro 0,5 ms, frame sotto 1 ms con 300 righe (riferimento: il frame di [z]f, 0,10
  ms). *Proposta.*
  - **Con tutte le colonne e i gruppi** (misurato, `ARCHITETTURA.md`): le tabelle in più (servizi,
    connessioni, finestre) si leggono solo se una colonna o il gruppo le vuole, e sono ~1 ms sul
    thread a ogni giro; descrizione, utente e riga di comando si leggono una volta per processo su
    un altro thread (48 ms per 284 processi, poi solo i nuovi); la presa e il frame restano sotto i
    limiti. I numeri sono in `ARCHITETTURA.md`.
