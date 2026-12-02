# Idee per [z]f

Cose venute in mente, non ancora decise né in programma. Per ognuna: da dove viene, cosa
servirebbe, cosa la frena rispetto ai principi di `CLAUDE.md`. Quando un'idea diventa lavoro
diventa un prompt in `prompt/` e si toglie da qui. Le piccole correzioni sono in
`da-sistemare.md`, le prove a mano in `prove\da-verificare.md`.

## Interfaccia

Le tre idee che seguono vengono dalla revisione di design del 27/11 (dopo la 1.0.0-beta.7); le
correzioni piccole della stessa revisione sono in `da-sistemare.md`.

### Il pannello delle opzioni dalla tastiera (novembre 2026)

Nel pannello funzionano solo Esc, ↑↓, PagSu/PagGiù e la ricerca (`optionsKey`): un interruttore o
un selettore si cambia solo col mouse, mentre il resto di [z]f si usa tutto da tastiera.

- **Cosa servirebbe:** un controllo attivo (indice nell'elenco `OP.hits`, senza titolo e piede),
  Tab / Shift+Tab per spostarlo, Spazio o Invio per cambiarlo, ← → sui selettori, un contorno
  `C_SEL_EDGE` sul controllo attivo (lo stesso colore del cursore della lista), e lo scorrimento
  che lo tiene in vista. Le lettere restano alla ricerca.
- **Frena:** oggi ogni tasto che non è di navigazione va alla ricerca: Spazio e Tab andrebbero
  tolti alla casella. Poco codice, ma un comportamento nuovo da scrivere in DESIGN §8.

### Colonne vicine al nome nelle finestre larghe (novembre 2026)

A finestra ingrandita su uno schermo da 2560 px, i nomi stanno a sinistra e Data modifica e
Dimensione all'estremo destro: fra "esempio.cpp" e "22 B" ci sono circa 2.000 px vuoti, e si
segue la riga con l'occhio per capire quale data è di quale file. La riga sotto il mouse aiuta, ma
una voce alla volta.

- **Cosa servirebbe:** la colonna Nome larga quanto il nome più lungo visibile, con un massimo, e
  le altre colonne subito dopo (lo spazio in più a destra resta vuoto); oppure una fascia
  leggerissima a righe alterne, solo oltre una certa larghezza.
- **Frena:** la colonna Nome che cambia larghezza da una cartella all'altra fa saltare le colonne
  a ogni cambio; misurare il nome più lungo costa `textWidth` su tutte le voci (da misurare con
  le cartelle grandi). Le righe alterne sono decorazione, che DESIGN §1.5 chiede di evitare.

### Cartella vuota e filtro senza risultati: cosa fare (novembre 2026)

"Cartella vuota" e "Nessun risultato per il filtro" dicono bene lo stato, in `C_FAINT` in alto a
sinistra (`render.cpp`). Potrebbero dire anche cosa si può fare: "Nessun risultato per «zzq» · Esc
toglie il filtro", "Cartella vuota · Ctrl+Shift+N per una nuova cartella".

- **Cosa servirebbe:** solo i testi, con le scorciatoie prese da `shortcutsOf` (non scritte a
  mano).
- **Frena:** DESIGN §1.5 ("poco testo"): chi usa [z]f ogni giorno lo sa già, e il testo in più si
  vede in ogni cartella vuota. È una scelta di Zyruel.

### Alt da solo: la strada non presa (novembre 2026, revisione prima della 1.0.0-beta.10)

- **Lasciare che Alt da solo entri nella modalità menu di Windows** (`SC_KEYMENU`), il
  comportamento standard delle finestre senza barra dei menu, togliendo solo dal registro il
  "messaggio lento 0x0105", che è tempo dell'utente. Non scelta da Zyruel il 30/11: Alt non passa
  più a `DefWindowProc`, come F10 (`ARCHITETTURA.md`, "Menu e comandi della shell"; fatto nel
  prompt 008). Motivo proposto da Claude, da confermare: i tasti dopo Alt arrivano subito a [z]f.

### File tra i preferiti: le strade non prese (30/11/2026, prompt 012)

Scelte di Zyruel il 30/11 (DESIGN §7, "Barra laterale"), con i motivi confermati da lui. Non
scelti:
- **Clic centrale e Ctrl+clic su un preferito-file che lo aprono come il clic:** più semplice da
  ricordare, ma il gesto "nuova scheda" su un file non farebbe niente di diverso. Scelta: la
  cartella che lo contiene in una nuova scheda, con il file selezionato ("nuova scheda" vuol dire
  la stessa cosa ovunque).
- **Menu del preferito-file con solo Apri:** più corto, ma la cartella del file resterebbe solo al
  clic centrale. Scelta: anche "Apri percorso file", come per i collegamenti nella lista.
- **Trascinati sui preferiti, solo le cartelle come prima:** i file solo dal menu della lista.
  Scelta: file e cartelle, come dal menu.

### Tema scelto a mano già alla comparsa della finestra: la correzione non fatta (novembre 2026, prompt 010)

Un tema scelto a mano diverso da quello di Windows arriva con `impostazioni.txt` dopo
`ShowWindow`: per 20–30 ms fondo GDI e cornice sono dell'altro tema (`ARCHITETTURA.md`, "Tema").
Con le animazioni di Windows accese non si vede (`prove\tema-avvio.cpp`); Zyruel il 30/11 ha
scelto di non correggerlo ora. Motivo proposto da Claude, da confermare: il lampo non si vede.

- **Aspettare `impostazioni.txt` prima di `ShowWindow`:** il thread veloce dell'avvio, appena letto
  il file, dà il tema con un evento; il thread UI lo aspetta un tempo massimo e poi applica il
  tema come prima della finestra. Costo stimato sotto 1 ms sul contenuto visibile (la lettura parte
  subito prima, in `sideStartFast`), da misurare con `prove\avvio.bat` a giri alternati.
- **Far partire il thread veloce prima di `CreateWindowEx`:** la lettura corre insieme alla
  creazione della finestra e l'attesa sarebbe quasi sempre zero, ma il thread deve aspettare la
  finestra per consegnare il resto: più codice nell'avvio.
- Resta il caso del disco lento: se il file arriva dopo l'attesa di 100 ms del primo frame, il
  primo frame è nell'altro tema, e nessuna delle due lo toglie.

### Segnalare un problema su GitHub da [z]f (Zyruel, 02/12/2026)

Un pulsante piccolo a forma di insetto, fisso in basso a sinistra nella barra laterale, che apre un
modulo per scrivere una issue su GitHub, con la possibilità di allegare un'immagine. Fatti
verificati il 02/12 sulla documentazione di GitHub:
[creare una issue dall'indirizzo](https://docs.github.com/en/issues/tracking-your-work-with-issues/using-issues/creating-an-issue)
accetta `title`, `body`, `labels` e `template`, senza allegati;
[l'API delle issue](https://docs.github.com/en/rest/issues/issues#create-an-issue) vuole un token
e il corpo è solo testo, senza un modo per caricare immagini (pagina letta solo in parte: da
verificare che non ci sia altrove); il
[device flow](https://docs.github.com/en/apps/oauth-apps/building-oauth-apps/authorizing-oauth-apps)
chiede solo il `client_id`, senza segreto.

- **A. Il pannello prepara, il browser invia (proposta di Claude):** un pannello sovrapposto
  (`panelEnter`/`drawPanel`, `TextField` per titolo e descrizione), con "allega uno screenshot di
  [z]f" e la sua anteprima. "Apri su GitHub" apre con `shellOpenStart` la pagina della issue nuova
  già compilata (versione, Windows, ultime righe di `z-f-log.txt`), mette lo screenshot negli
  appunti e avvisa con `notice()` di incollarlo con Ctrl+V. Niente token né rete nuova; l'utente
  deve avere un account GitHub ed essere entrato nel browser. Da verificare: il limite di
  lunghezza dell'indirizzo (qualche migliaio di caratteri), che obbliga a tagliare il log.
- **B. Tutto dentro [z]f:** accesso con il device flow, token salvato cifrato, issue creata con
  WinHTTP (c'è già, in `update.cpp`). Le immagini restano senza soluzione: senza un'API per gli
  allegati andrebbero caricate altrove, e l'utente non può scrivere in `Zyruel/-z-f`. Il permesso
  `public_repo` dà lettura e scrittura del codice su tutti i repository pubblici dell'utente: è
  molto da chiedere per una segnalazione.
- **C. Un token di Zyruel dentro l'exe:** da escludere. Il programma è pubblico, il token si
  estrae e si usa per spam o altro.
- **Frena:** le issue sono pubbliche, e screenshot e log mostrano nomi di file e percorsi
  dell'utente: il pannello deve far vedere esattamente cosa parte, con lo screenshot spento
  all'inizio. È un elemento nuovo, da scrivere in DESIGN.md. Da verificare: se in fondo alla
  barra laterale c'è posto e se il font di icone di Windows ha un glifo a insetto.

### Il rettangolo che esclude un file arrivato dopo l'ultima voce (dicembre 2026, non scelta)

Rettangolo partito dallo spazio vuoto sotto l'ultima riga, e intanto un file nuovo arriva dopo
l'ultima voce: la sua riga finisce dentro il rettangolo disegnato e si seleziona. Zyruel ha scelto
di tenerlo così il 2/12 (DESIGN §7, "Rettangolo di selezione").

- **L'alternativa non scelta:** l'inizio resta attaccato all'ultima voce di prima, e la riga nuova
  resta fuori anche se il rettangolo la copre (dal ricontrollo del prompt 016).
- **Frena:** la selezione non corrisponderebbe più a ciò che il rettangolo copre a schermo, e
  servirebbe codice in più in `mqFollow` per ricordare da che lato della cella si è premuto.

## Operazioni sui file

### Copia nella stessa cartella: le strade non prese (30/11/2026, prompt 011)

Copiando un elemento nella sua stessa cartella la shell dice "la cartella di destinazione e quella
di origine coincidono" (Ignora o Annulla): Zyruel il 30/11 ha scelto il nome nuovo "nome (2)"
(prompt 011). Non scelti:

- **"nome - Copia", poi "nome - Copia (2)"**, come Esplora file in italiano. Motivo della scelta
  non detto.
- **Nome nuovo anche incollando da un'altra cartella** dove c'è già lo stesso nome (oggi la
  finestra della shell a tre scelte, che permette di sostituire), o anche per lo spostamento:
  proposta di Claude tenerla, non chiesta a Zyruel.
- **Un nome che finisce già con " (2)" diventa " (2) (2)"** invece di " (3)": il più semplice, ma
  ogni copia di una copia allunga il nome. Zyruel il 30/11 ha scelto " (3)", "come Windows".

## Finestre

### Cartelle affiancate: fino a 4 liste nella finestra (Zyruel, 30/11/2026)

Due cartelle una accanto all'altra (o una sotto l'altra), fino a quattro.

- **Cosa servirebbe:** la base c'è: `ListPane` e `PaneScope` (`app.h`) fanno già dell'anteprima di
  una cartella una seconda lista con le sue voci, filtro e tastiera. Andrebbero generalizzati a N
  liste vere, ognuna con la sua cartella, cronologia e barra del percorso (oggi `crumbs.cpp` è
  legata a `CB`, lo stesso nodo di "Navigazione dentro l'anteprima"); la lista attiva riceve
  tastiera e comandi (Incolla, Nuova cartella); il trascinamento tra due liste è una copia o uno
  spostamento già gestito da `drag.cpp`.
- **Frena:** è il lavoro più grande dell'elenco: una lista attiva al posto di "la" lista tocca
  quasi ogni modulo che usa `A`, e va deciso in DESIGN.md come si vede quale lista è attiva, come
  si dividono e si richiudono, cosa succede alle schede (una fila per lista o una per finestra) e
  all'anteprima. Memoria: una `Listing` e le sue icone per lista, nessun device in più. Prima un
  piano in più fasi e le scelte di design con Zyruel.

### I preferiti come launcher, da un'icona fissa nell'area di notifica (Zyruel, 02/12/2026)

Un'icona di [z]f sempre presente nell'area di notifica (la system tray, vicino all'orologio): un
clic apre un menu con i preferiti, e scegliere una voce apre la cartella in [z]f o avvia il file o
il programma. L'esempio che Zyruel ha mostrato (uno screenshot) è il menu di un launcher: programmi,
cartelle, voci con un sottomenu (gruppi di voci), poi "Configurazione…" e "Chiudi".

- **Cosa c'è già (verificato il 02/12 nel codice e in `ARCHITETTURA.md`):** i preferiti tengono
  cartelle e file (`preferiti.txt`, `SideItem::file`, prompt 012), quindi anche gli exe e i
  collegamenti; aprire un file con la sua app è `shellOpenStart`. Il menu nostro (`menuAdd`,
  `menuPlace`) non ha sottomenu: quelli che ci sono vengono dalle estensioni della shell
  (`shell.cpp`). I preferiti sono un elenco piatto, senza gruppi.
- **Cosa servirebbe:** un'icona con `Shell_NotifyIcon` (non usata finora in [z]f) tenuta da un
  processo che resta acceso anche senza finestre aperte; il menu dell'icona, disegnato col nostro
  menu in una finestra senza cornice (coerente con DESIGN.md) o con un menu di Windows
  (`TrackPopupMenu`, già usato in `chrome.cpp`: più semplice, ma fuori dal nostro stile); per
  avvicinarsi all'esempio, i gruppi di preferiti (cartelle di preferiti, mostrate come sottomenu
  qui e come voci richiudibili nella barra laterale) e un modo di aprirli all'avvio di Windows.
- **Frena:** il principio della leggerezza: un processo sempre acceso è proprio quello che [z]f
  evita (Deduzione: una finestra oggi pesa circa 75 MB per il device Direct3D, un processo con
  la sola icona e un menu di Windows ne peserebbe molto meno, da misurare). Si lega a "Tutte le
  finestre in un solo processo" qui sotto: con un processo solo, l'icona sarebbe naturalmente sua.
  I gruppi di preferiti sono un cambio di formato di `preferiti.txt` e della barra laterale, da
  decidere con Zyruel prima. Elementi nuovi (icona, menu dell'icona, gruppi) da scrivere in
  DESIGN.md.

### Tutte le finestre in un solo processo, con i profili (novembre 2026, dopo la 1.0.0-beta.5)

Oggi ogni finestra è un processo con il suo device Direct3D: circa 75 MB di memoria privata a
finestra, quasi tutti del driver della GPU (`ARCHITETTURA.md`, misure della memoria). Zyruel
preferisce lavorare con tutto in una finestra e con una gestione dei profili: i profili ci sono
dal prompt 013 (le schede di una finestra; sezione qui sotto), e con un processo solo potrebbero
tenere tutte le finestre.

- **Cosa servirebbe:** lo stesso device per tutte le finestre, ognuna con la sua swapchain. Un
  processo con un device per finestra risparmierebbe poco, se la memoria del driver è per device:
  va misurato prima con un programma in `prove\` che crea due device nello stesso processo. Poi
  lo stato di ogni finestra (`A`, `G` e gli `static` dei moduli) separato, per esempio un thread
  per finestra con `thread_local`, e le cache di icone e miniature condivise.
- **Frena:** un crash chiuderebbe tutte le finestre (si attenua riaprendole con le schede,
  `tabsSerialize`), e con `thread_local` un thread di lavoro che legge `A` troverebbe una copia
  vuota senza che nessuno se ne accorga. Ristrutturazione grande.

### Profili: le strade non prese (30/11/2026, prompt 013)

Scelte di Zyruel il 30/11 (DESIGN §7, "Profili"): un profilo tiene le schede di una finestra
(cartelle, ordine, voce selezionata) e l'anteprima (aperta, posizione, misure); un'opzione dice
se aprirlo sostituisce le schede (predefinito) o apre una finestra nuova; una tendina nella barra
del titolo dopo ⚙, con i profili, i glifi salva ed elimina al passaggio e "Crea profilo…" in
fondo. Motivo (Zyruel): più lavori, si passa dall'uno all'altro con un clic. Non scelti:
- **Le schede di tutte le finestre:** ogni finestra è un processo, servirebbe chiederle a ognuna
  con un messaggio e ricreare più finestre all'apertura. Con un processo solo (sezione sopra)
  tornerebbe semplice.
- **Aggiungere le schede del profilo a quelle aperte:** niente si perde, ma le schede si
  accumulano.
- **Salvare e scegliere dal menu delle schede, o da "Vai a", o da un gruppo della barra
  laterale:** il menu è nascosto sotto il tasto destro; "Vai a" va bene da tastiera ma non mostra
  l'elenco; la barra laterale occupa spazio. Si potrebbe aggiungere "Vai a" in un secondo tempo.
- **Pulsante dopo il + delle schede, o solo un'icona:** il primo si sposta con le schede, il
  secondo non dice quale profilo è aperto.
- **Dell'anteprima solo aperta/chiusa e posizione, o solo la posizione:** Zyruel vuole anche le
  misure, così il profilo riporta la finestra com'era.

## Anteprima

### Navigazione dentro l'anteprima (novembre 2026, durante la 1.0.0-beta.7)

Ora l'anteprima di una cartella è una seconda lista. Il doppio clic su una sua cartella la apre in
una nuova scheda in background, perché nell'anteprima non si scende. Zyruel ha pensato di farci
scendere, lasciando la lista principale dov'è, ma lo ha rimandato: per non aggiungere elementi a
caso.

- **Cosa servirebbe:**
  - una barra di navigazione nell'anteprima, al posto del titolo, quando mostra una cartella. Da
    decidere: se il percorso parte dalla voce sotto il cursore della lista o da Questo PC, se ha i
    segmenti cliccabili, ← → ↑ e i menu "›";
  - cosa succede alla discesa quando il cursore della lista si sposta;
  - Alt+↑ con la tastiera nell'anteprima;
  - `PV.item` diverso dalla voce sotto il cursore (oggi `previewSync` li tiene uguali);
  - la barra del percorso (`crumbs.cpp`) usabile anche per una seconda riga, oggi legata a `CB`.
- **Frena:** è un elemento nuovo in un pannello stretto (DESIGN §1: si inventa solo per elementi
  davvero nuovi), e due percorsi visibili insieme possono confondere su quale cartella agiscono
  Incolla e Nuova cartella.

### JSON formattato: le strade non prese (novembre 2026, prompt 002 della 1.0.0-beta.10)

Il JSON nell'anteprima ha colori e nodi richiudibili (DESIGN.md, "testo formattato"). Restano qui
le opzioni che Zyruel non ha scelto e una proposta fuori dal compito:

- **Scartate da Zyruel il 29/11/2026:** le frecce ˅/› dei gruppi al posto del quadratino con + e
  −; il clic su tutta la riga del nodo (toglierebbe la selezione del testo su quella riga);
  ricordare i nodi chiusi di un file finché [z]f è aperto (oggi tornando su un file si riapre
  tutto); una tavolozza più sobria, con le chiavi in `C_TEXT`.
- **Proposta, non chiesta a Zyruel: riformattare un JSON minimizzato** (su più righe, rientrato),
  così si legge e ha i nodi. Costo: il testo mostrato non sarebbe più quello del file, quindi
  servirebbe un secondo testo con la mappa degli offset per la selezione e la copia (che oggi
  copia esattamente il file), più memoria (fino a circa il doppio dei 256 KB) e tempo sul thread;
  e un modo di dire che il testo è riformattato (la banda in fondo).

### XML formattato: le strade non prese (novembre 2026, prompt 003 della 1.0.0-beta.10)

L'XML nell'anteprima ha i colori e i nodi del JSON (DESIGN.md, "testo formattato"). Restano qui
le opzioni che Zyruel non ha scelto il 29/11/2026 e due proposte fuori dal compito:

- **Scartate da Zyruel:** come estensioni XML, solo le otto già lette come testo più `.xaml`; o
  in più ogni testo che comincia con `<?xml` (`.gpx`, `.kml`, `.rss`…), che avrebbe cambiato la
  regola "decide l'estensione"; colori più calmi, col nome del tag in `C_SYN_KEY` e gli attributi
  in `C_TEXT`; "… N elementi" al posto di "… N voci" (un elemento con solo testo direbbe "0
  elementi").
- **Proposta, non chiesta a Zyruel: un elemento che si chiude da solo su più righe come nodo**
  (`<path d="…" … />` degli SVG, `<PackageReference … />` con gli attributi a capo). Oggi non lo
  è, perché non ha figli: "… 0 voci" non direbbe niente. Si potrebbe chiudere su
  `<path … />` contando gli attributi; costo piccolo nel tokenizer, ma un testo nuovo da decidere.
- **Proposta, non chiesta a Zyruel: HTML** (fuori dal compito del 003). Il tokenizer dell'XML
  lo colora già quasi tutto, ma i nodi sarebbero sbagliati: gli elementi senza chiusura (`<br>`,
  `<img>`, `<p>` e `<li>` lasciati aperti) resterebbero sulla pila. Servirebbe la tabella degli
  elementi vuoti e le chiusure implicite, e `<script>`/`<style>` come testo.

### Markdown letto: le strade non prese (novembre 2026, prompt 004 della 1.0.0-beta.10)

Il Markdown nell'anteprima si legge formattato (DESIGN.md, "Markdown letto"). Restano qui le
opzioni che Zyruel non ha scelto il 29/11/2026 e le proposte rimandate:

- **Scartate da Zyruel:** il sorgente colorato come negli editor (monospazio, segni visibili in
  `C_DIM`, titoli richiudibili come i nodi del JSON; una sessione sola); il Markdown letto con i
  titoli alla misura del testo (righe alte uguali, due sessioni); titoli come la pagina di GitHub
  (livello 1 a 2×, livello 2 a 1,5×, con una linea sotto); Ctrl+C che copia il Markdown del file
  con i segni (costo quasi nullo, ma incollando compaiono segni che non si vedevano).
- **Triplo clic, scartate da Zyruel il 29/11/2026 (prompt 006):** il blocco intero (un blocco
  di codice o una tabella interi con un clic) e la riga a schermo (in un paragrafo lungo ne prende
  un pezzo, diversa dal testo semplice che prende la riga del file). Tutte e tre costavano uguale;
  Zyruel ha scelto gli a capo veri perché coerenti col testo semplice e uguali ai browser.
- **Tabelle, scartate da Zyruel il 29/11/2026:** come aspetto, solo linee orizzontali (sotto
  l'intestazione e tra le righe, niente verticali né righe alterne, come la vista Dettagli:
  consigliata da Claude) o solo la linea sotto l'intestazione; per una tabella più larga del
  pannello, solo le celle a capo senza scorrere (consigliata da Claude prima di sapere che GitHub
  fa le due cose), ogni riga su una riga sola che scorre sempre di lato, o la tabella tagliata al
  bordo.
- **Tabella che scorre di lato, scartate da Zyruel il 29/11/2026 (prompt 007):** la barra sotto la
  tabella sempre visibile (consigliata da Claude: come GitHub su Windows, e dice da sola che c'è
  altro) e spessa come quella di Elenco (striscia `SCROLL_W`, cursore spesso 6: consigliata da
  Claude, più facile da prendere); nessun segno al bordo, come GitHub (consigliato da Claude). Scelte
  invece: barra solo col mouse sopra, sottile `EDGE`, ombra al bordo. Presa la consigliata: la
  selezione trascinata oltre il bordo che fa scorrere la tabella (scartato: si ferma al bordo).
- **Rimandate, da proporre con il costo:** le immagini; il clic su un link e il tooltip con l'indirizzo; le voci da
  spuntare (`- [ ]`) con un quadratino; i colori della sintassi nei blocchi di codice con la
  lingua (` ```json `); i titoli richiudibili.

## Archivi

### Modificare gli zip (novembre 2026, dopo la 0.26)

Oggi gli zip sono in sola lettura (`zip.cpp`, `zipout.cpp`): Rinomina, Elimina, Taglia, Incolla e
Nuova cartella sono disattivati, e non si rilascia niente dentro uno zip.

- **Cosa servirebbe:** uno zip non si modifica sul posto. Si riscrive un archivio nuovo accanto,
  copiando così come sono (senza decomprimere) le voci che restano, poi lo si sostituisce con una
  rinomina, come fa `saveDataAsync`. Rinominare ed eliminare costano solo la copia dei byte.
  Aggiungere file richiede un compressore deflate nostro (più lungo dell'inflate), oppure si
  salvano con il metodo "stored" (veloce ma senza compressione).
- **Frena:** è lento sugli archivi grandi (ogni modifica riscrive tutto), va annullato con
  `undoPush` come le altre operazioni, e se qualcosa va storto non deve mai lasciare uno zip
  rovinato. Da fare solo se qualcuno lo chiede.

### 7z, rar e altri formati (novembre 2026, dopo la 0.26)

Oggi solo zip (metodi "stored" e deflate). Deflate64, bzip2, LZMA, zstd e gli zip cifrati
passano a Windows.

- **7z:** il formato ha un'intestazione complicata (spesso compressa a sua volta) e usa LZMA/LZMA2.
  Un decodificatore LZMA nostro è fattibile (qualche centinaio di righe, come l'inflate). Il resto
  del formato è il lavoro grosso.
- **rar:** formato proprietario. Il codice ufficiale per estrarre (unrar) ha una licenza che lo
  permette, ma è una dipendenza grande: contro il principio della leggerezza.
- **Strada da verificare:** Windows 11 (dalla 23H2) apre da sé 7z, rar e tar in Esplora file, con
  libarchive (`archiveint.dll`, non documentata). Usarla darebbe tutti i formati senza scrivere
  decodificatori, ma è un'interfaccia non pubblica che può cambiare. In alternativa, come adesso
  per gli zip non supportati, si lasciano a Windows.
- **tar e tar.gz:** facili (tar è un elenco di intestazioni, gz è deflate: l'inflate c'è già).
  Andrebbero letti tutti per fare l'elenco, perché non hanno una directory centrale.

## Rete

### Condivisioni visitate (novembre 2026)

Mostrare tra le unità le condivisioni già aperte (per esempio quelle di un NAS),
ricavate dalle cartelle recenti, con lo spazio libero. Windows non tiene un elenco simile.

- **Cosa servirebbe:** ricavare da `recenti.txt` le radici `\server\condivisione` e mostrarle
  sotto Questo PC dopo i percorsi di rete, con lo spazio letto dal thread dei percorsi di rete.
- **Frena:** una voce che compare da sola va anche tolta (cestino come i preferiti, o una voce di
  menu), e si mescola con i percorsi di rete veri. Forse basta creare un percorso di rete.

### Dopo "Ricollega…": la strada non presa (novembre 2026, revisione prima della 1.0.0-beta.10)

- **Aprire sempre la voce ricollegata**, anche se intanto la scheda è andata altrove, scrivendo
  in DESIGN §7 che "Ricollega…" è un'eccezione a "l'esito di un lavoro non porta via da dove si è
  andati". Non scelta da Zyruel il 30/11 (`da-sistemare.md`, n. 41): si apre solo se la scheda è
  ferma dov'era.

### Percorso di rete eliminato per sempre: gli avvisi non scelti (novembre 2026, prompt 009)

Senza Cestino la shell elimina per sempre la cartella di "Elimina percorso di rete" (dopo la sua
conferma). Zyruel il 30/11 ha scelto l'avviso "Percorso di rete eliminato definitivamente", perché
la parola dice da sola che Ctrl+Z non lo rimette (DESIGN §7). Non scelti:

- **"Percorso di rete eliminato":** più corto, come gli altri avvisi, ma che non si annulla lo si
  scopre solo con Ctrl+Z ("Niente da annullare").
- **Nessun avviso:** la finestra della shell ha già chiesto l'eliminazione definitiva e la voce
  sparisce dalla barra; ma sarebbe l'unica azione della barra senza un esito scritto.

## Modo di lavorare

Le opzioni non scelte delle decisioni in `decisioni.md`.

- **Tenere in `CLAUDE.md` lingua, commit e regole di git** anche se li porta la base, oppure non
  togliere niente (alternative a D-001). Non scelte da Zyruel: una regola sta in un posto solo,
  e [z]f si lavora dal PC, dove ci sono base e guardia.
- **I dati di `/zw:review` (allora `/zw:bilancio`) in `build/bilanci/`** con `--out build/bilanci` (alternativa a D-002).
  Non scelta: un'opzione da ricordare a ogni bilancio, e una cartella diversa dagli altri progetti.
- **Dividere in Novità, Ottimizzazioni e Correzioni solo le note della Release**, lasciando
  `NOVITA.md` un elenco solo (alternativa a D-005). Non scelta: Zyruel ha voluto la stessa
  divisione anche in `NOVITA.md` e nella skill `/rilascio`.
- **Restare con "Prossimi passi" in `CLAUDE.md`** senza la coda (alternativa a D-003). Non scelta:
  le skill di coda della base in [z]f non avrebbero su cosa lavorare.
- **Una D-004 per i nomi nuovi delle skill del plugin**, lasciando D-001–D-003 come erano
  (30/11, n. 34 della revisione prima della 1.0.0-beta.10). Non scelta: Zyruel ha preferito
  correggere i nomi in posto, con una nota in fondo a D-003. Motivo proposto da Claude, da
  confermare: è un cambio di nomi, non di scelte.
- **Tenere `/bilancio` accanto a `/zw:review`** (alternativa a D-004). Non scelta: due strumenti
  per la stessa cosa, e le beta.8 e beta.9 sono rimaste senza revisione.
- **Archiviare le prove a mano vecchie** (revisione della 1.0.0-beta.10, proposta 6 b):
  `/rilascio` sposta le prove mai fatte delle versioni passate in un elenco "mai provate" fuori
  da `prove\da-verificare.md` (2.531 righe, +17% nel ciclo). Non scelta: il file si accorcia ma
  le prove non si fanno; scelta la via a, una sessione di prove a schermo prima del rilascio.
