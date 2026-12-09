# [z]f — regole di interfaccia e di design

Come è fatto [z]f e come deve continuare a essere fatto. Ogni elemento nuovo si costruisce con i
componenti, i colori, le misure e i comportamenti che ci sono già; si inventa solo per un elemento
davvero nuovo, e lo si aggiunge qui.

I valori stanno in `src/theme.h`, con un nome per ognuno; questo file dice quando usarli. Se i due
non coincidono, si corregge uno dei due nello stesso momento.

---

## 1. Principi

1. **Leggerezza.** Niente framework, dipendenze o processi in più. Ogni byte e ogni millisecondo
   all'avvio va giustificato.
2. **Prestazioni misurate, non presunte.** Ogni operazione importante ha un tempo misurato (barra
   di stato, F12, `z-f-log.txt`). Un cambiamento che peggiora un tempo si discute prima di tenerlo.
3. **Il thread dell'interfaccia non tocca mai il disco** e non aspetta niente di lento (shell, rete,
   unità): tutto ciò che può bloccare va su un thread, l'interfaccia mostra quello che ha.
4. **Zero CPU a riposo.** Si ridisegna solo dopo un input o finché qualcosa si muove.
5. **Pulizia.** Poco testo, poche linee, nessuna decorazione senza funzione: un elemento che non
   aiuta a capire o a fare qualcosa non c'è.
6. **Coerenza.** Lo stesso concetto ha sempre lo stesso aspetto, nome e scorciatoia.
7. **Mai interrompere.** Niente finestre di dialogo nostre né conferme: si agisce e si avvisa nella
   barra di stato. Anche chiudere non chiede niente: con un'operazione sui file in corso la
   finestra sparisce subito e il processo esce a operazione finita. Eccezioni:
   - le conferme della shell di Windows (per esempio l'eliminazione definitiva);
   - se Direct3D non parte all'avvio, un `MessageBox` (non c'è altro modo);
   - solo nella build di prova, lo stato di una finestra usato da un thread di lavoro: un
     `MessageBox` non in primo piano sulle altre app, poi [z]f si chiude (`winStateMissing`,
     `base.h`). È un errore di programmazione, da un thread che non può dare un avviso.

---

## 2. Colori

Due temi, **scuro** e **chiaro**, più **Come Windows** (il predefinito), che segue la modalità delle
app di Windows e cambia con lei, senza riavviare. Il tema si sceglie nelle opzioni (Aspetto, "Tema")
e cambia tutto subito, anche la cornice e il menu completo di Windows.

- Solo i colori di `theme.h`: un colore nuovo entra nella tabella `ZF_COLORS`, con un nome che dice
  a cosa serve e **i due valori**, scuro e chiaro.
- Il chiaro tiene i rapporti di contrasto dello scuro: lo sfondo della lista è il più chiaro, le
  barre un po' più scure; gli stati del mouse (`C_HOVER`, `C_HOVER_STRONG`, `C_HOVER_PANEL`) sono
  nero trasparente, così si vedono uguali su sfondo, barre e barra laterale.
- I contrasti scritti qui sotto sono del tema scuro.

| Nome | Uso |
|---|---|
| `C_INPUT` | fondo delle caselle di testo |
| `C_TABBAR` | barra delle schede, barra laterale (contorno, più scuro dello sfondo) |
| `C_BG` | sfondo della lista |
| `C_HEADER` | intestazione delle colonne |
| `C_BAR` | barra del percorso, barra di stato, scheda attiva |
| `C_MENU` | menu, tooltip, pannelli sovrapposti |
| `C_LINE` | separatori e bordi, sempre 1 px |
| `C_SHADOW` | ombra dei pannelli sovrapposti |
| `C_HOVER` | elemento sotto il mouse |
| `C_HOVER_STRONG` | sotto il mouse, su un controllo piccolo dentro un elemento già evidenziato (la × della scheda, la destinazione di un collegamento) |
| `C_HOVER_PANEL` | sotto il mouse nei pannelli sovrapposti: su `C_MENU` si vede quanto `C_HOVER` sullo sfondo (1,2:1); `C_HOVER` lì sarebbe invisibile (1,04:1) |
| `C_SEL` | selezionato; elemento corrente (cartella corrente nella barra laterale, voce attiva di un menu) |
| `C_SEL_HOVER` | selezionato e sotto il mouse |
| `C_SEL_EDGE` | cursore da tastiera |
| `C_SEL_TEXT` | testo selezionato in una casella di testo, e nel testo dell'anteprima che ha la tastiera (senza: `C_SEL`) |
| `C_MARQUEE` | fondo del rettangolo di selezione (`C_SEL_EDGE` trasparente) |
| `C_SCROLL` | barra di scorrimento, barra d'uso delle unità |
| `C_TEXT` | testo primario |
| `C_DIM` | testo secondario: date, dimensioni, etichette, scorciatoie; ogni testo da leggere che non è primario (spiegazioni, titoli di sezione, note dei tooltip, messaggi) |
| `C_DIM_SEL` | `C_DIM` sopra `C_SEL` (voce selezionata, voce attiva di un menu o di "Vai a"): lì `C_DIM` scende a 3,5:1 (2,9 su `C_SEL_HOVER`), questo è 5,4 e 4,4 |
| `C_FAINT` | voci disattivate, file nascosti, suggerimento a casella vuota ("Cerca…"): ciò che si può non leggere. Contrasto 2,5–3:1, sotto il minimo per il testo: mai per un testo che porta un'informazione |
| `C_ACCENT` | stato attivo, informazione, filtro, scheda attiva |
| `C_ERR` | errori, spazio su disco oltre il 90%, voci non raggiungibili della barra laterale |
| `C_FOLDER`, `C_FILE` | segnaposto delle icone |
| `C_ICON`, `C_ICON_HIDDEN` | icone e immagini come sono (bianco, che moltiplica la texture); file nascosti al 43% |
| `C_CLOSE`, `C_ON_CLOSE` | pulsante chiudi della finestra sotto il mouse: il rosso di Windows (#C42B1C), simbolo bianco |
| `C_KNOB_ON` | pallino di un interruttore acceso, sul fondo `C_ACCENT` |
| `C_SEL_EDGE_PARENT` | pillola dell'unità che contiene la cartella aperta (`C_SEL_EDGE` al 60%) |
| `C_SYN_KEY`, `C_SYN_STRING`, `C_SYN_NUMBER`, `C_SYN_LITERAL` | sintassi nell'anteprima formattata: nel JSON chiave, stringa, numero, true/false/null; l'XML usa gli stessi (§7, "Pannello di anteprima"). Tutti sopra 4,5:1 nei due temi (il più vicino al minimo: il numero nel chiaro, 4,6:1) |
| `C_CODE` | fondo del codice nel Markdown letto (in linea e a blocchi) e delle righe alterne delle tabelle |

**Gerarchia del testo: si fa con il colore** (`C_TEXT` → `C_DIM` → `C_FAINT`), mai con la
dimensione o con il grassetto.

---

## 3. Misure

In pixel a scala 100%, nel codice con `px()`: moltiplica per la scala DPI e arrotonda per difetto,
così i bordi cadono su pixel interi.

- **Spaziature:** `GAP_XS` 2 · `GAP_S` 4 · `GAP_M` 8 · `GAP_L` 12 · `GAP_XL` 16. Un valore fuori
  scala va motivato.
- **Riga:** altezza del testo + `ROW_EXTRA` (9), arrotondata al pixel più vicino invece che per
  difetto (unica eccezione a `px()`): così le righe restano alte come sempre a 150%, 175% e 250%. È
  l'unità verticale di tutto:
  - righe della lista, voci di menu, voci della barra laterale, intestazione e barra di stato sono alte una riga;
  - la barra del percorso è alta `PATH_BAR` (1,45) righe, la barra delle schede `TAB_BAR` (1,35).
- **Margine orizzontale dei contenuti:** `PAD_X` (12).
- **Barre d'accento** (cursore, scheda attiva, barra d'uso): `EDGE` (2).
- **Linee e bordi:** 1 px, anche ad alta risoluzione.
- **Forme: angoli arrotondati come Windows 11** (linee guida Fluent, "Geometry in Windows 11"):
  - `R_M` (8): contenitori sovrapposti e di primo livello: menu, pannello delle opzioni, pannello F12, scheda attiva (solo gli angoli in alto);
  - `R_S` (4): elementi nella pagina: sfondo delle righe e delle voci, pulsanti, caselle di testo, campo del filtro; anche i tooltip, perché piccoli;
  - pillole (raggio = metà dell'altezza): interruttori, barre di scorrimento, barre d'uso, indicatore del cursore e della scheda attiva;
  - squadrati: i pulsanti di sistema (riduci, ingrandisci, chiudi), a filo come in Windows;
  - squadrato: il rettangolo di selezione, che segue il mouse e non è un elemento della pagina;
  - i rettangoli arrotondati li disegna lo shader (`rrect`: distanza dal bordo, 1 px di antialiasing), anche solo come contorno.
- **Pannelli sovrapposti** (menu, tooltip, pannello delle opzioni, pannello F12, "Vai a"): fondo
  `C_MENU`, bordo 1 px `C_LINE`, ombra spostata di `SHADOW_X`/`SHADOW_Y` (2, 3) in `C_SHADOW`. Li
  disegna tutti `drawPanel`; compaiono con `panelEnter` (§5).

---

## 4. Testo

- **Un solo carattere e una sola dimensione** in tutta l'interfaccia: Segoe UI, 13 px a scala
  100%. L'utente li cambia con Ctrl +/−, Ctrl+0, `impostazioni.txt` (Ctrl+rotellina è lo zoom della
  lista, non il testo). Eccezioni:
  - **il testo dentro l'anteprima** (codice, log): spaziatura fissa, Cascadia
    Mono (altrimenti Consolas), stessa dimensione, perché in Segoe UI il codice perde
    l'allineamento. È contenuto del file; si sceglie nelle opzioni (`carattere_anteprima`).
    Intestazione, banda in fondo e note dell'anteprima restano in Segoe UI;
  - **il Markdown letto nell'anteprima**: titoli più grandi, grassetto e
    corsivo, perché sono il contenuto del file (§7, "Markdown letto").
- **Testo su più righe** (tooltip, testo nell'anteprima, spiegazioni delle opzioni): interlinea
  `LINE_GAP` (3); a capo dopo l'ultimo spazio che ci sta (`textLineEnd`).
- **ClearType** se Windows lo usa, altrimenti scala di grigi.
- **Testo troncato** con "…" alla fine; il testo completo nel tooltip (anche per le etichette delle
  opzioni, che finiscono a `GAP_M` dal loro controllo). Eccezione: nella barra laterale il nome di
  un'unità perde le lettere prima di " (C:)", che resta ("Disco l… (C:)", `drawTextKeepTail`),
  perché la lettera distingue le unità.
- **Allineamento:** numeri a destra (dimensioni), tutto il resto a sinistra.

---

## 5. Movimento

Le animazioni ci sono **solo con uno scopo**: dire da dove arriva una cosa, dove è andata, o che è
cambiata. Mai per decorazione, mai così lente da farsi aspettare.

- **Durata:** sotto i 150 ms. L'input funziona sempre, anche a metà animazione.
- **Due meccanismi soltanto:**
  - *avvicinamento esponenziale* (`approach`, costante di tempo `TAU_*`) per i valori che
    inseguono un obiettivo: hover, cursore, scorrimento, indicatore della scheda;
  - *durata fissa con ease-out* (`easeOut`, `DUR_*`) per ciò che compare: pannelli (`panelEnter`), icone.
- **Cosa compare:** dissolvenza più uno spostamento di `ENTER_DY` (4 px).
- **Cosa sparisce:** di colpo. Non si aspetta mai che una cosa se ne vada.
- **Dissolvenze leggere**: ciò che compare a video di colpo (un fondo sotto il mouse, un glifo, una
  voce che si accende) entra con una dissolvenza leggera, che attutisce l'apparizione:
  - solo con i meccanismi di sopra: ciò che segue mouse o cursore con `hoverFadeUpdate`/
    `hoverAlpha` (`TAU_HOVER_*`), ciò che compare con `easeOut` e un `DUR_*`; mai tempi o curve
    scritti sul posto, e una costante nuova entra in `theme.h` e nella tabella qui sotto;
  - costa solo i frame della dissolvenza (`A.animActive`), nessuno a riposo; ogni dissolvenza nuova
    si misura nel pannello F12;
  - l'input non la aspetta: il clic va a ciò che si vede in quell'istante;
  - solo per ciò che compare: un pannello o un glifo che sparisce va via di colpo; il fondo lasciato
    dal mouse esce come ogni hover (`TAU_HOVER_OUT`);
  - quando le voci di un elenco si rifanno (ricerca, rilettura) la voce attiva resta accesa
    (`hoverFadeMoved`) e non resta un fondo su un'altra voce;
  - con `animazioni=0` non c'è.
- **Salti lunghi:** niente animazione. Se il cursore deve fare più di una schermata e mezza, si
  sposta e basta.
- **Dopo una pausa** il primo frame avanza di un vsync, non del tempo trascorso, altrimenti le
  animazioni partirebbero già finite.
- **Tutto è disattivabile** con `animazioni=0`: i valori arrivano subito all'obiettivo.
- **Un'eccezione, l'anello di punti** (`drawSpinner`, `render.cpp`): l'unica animazione continua.
  - solo mentre un lavoro è davvero in corso, e almeno per un giro (`SPIN_PERIOD`), così un lavoro
    breve non è un lampo;
  - solo dove l'utente guarda (il controllo degli aggiornamenti accanto alla versione);
  - `SPIN_DOTS` (8) punti tondi fermi su un cerchio: gira solo la luminosità (dal 100% della testa
    a `SPIN_MIN_ALPHA` della scia); niente glifi ruotati, che con l'atlante rasterizzato diritto si
    vedrebbero male;
  - con `animazioni=0` è fermo.

| Cosa | Valore |
|---|---|
| hover: entrata / uscita | τ 20 / 50 ms |
| cursore tra le righe | τ 24 ms |
| cartella nuova che entra | τ 35 ms, parte da 25% di opacità e 6 px più in basso |
| cambio di scheda | come la cartella nuova, da 55% di opacità |
| indicatore della scheda attiva | τ 30 ms |
| scorrimento con la rotellina | τ 45 ms |
| menu / tooltip / icona | 90 / 80 / 110 ms |
| anello di punti: un giro | 900 ms, finché il lavoro è in corso e almeno un giro |

---

## 6. Stati di un elemento

Valgono per righe, voci della barra laterale, schede e voci di menu.

| Stato | Aspetto |
|---|---|
| normale | nessun fondo |
| sotto il mouse | `C_HOVER`, in dissolvenza; nei pannelli sovrapposti (fondo `C_MENU`) `C_HOVER_PANEL` |
| selezionato | `C_SEL`; sotto il mouse `C_SEL_HOVER`; il testo secondario (date, dimensioni) in `C_DIM_SEL` |
| corrente (cartella aperta, scheda attiva) | `C_SEL` nella barra laterale; per le schede fondo `C_BAR` e barra `C_ACCENT` in alto |
| cursore da tastiera | pillola verticale `PILL_W` a sinistra in `C_SEL_EDGE` (metà dell'altezza della riga), più un contorno 1 px arrotondato se l'elemento non è selezionato |
| disattivato | testo `C_FAINT`, nessun hover |
| nascosto (file) | testo `C_FAINT`, icona al 43% di opacità |
| in caricamento | "caricamento…" nella barra di stato, solo dopo `LOADING_AFTER` (150 ms) |

L'hover segue anche il contenuto che si sposta sotto il mouse fermo:

- nella lista, nella barra laterale (anche il cestino e il glifo di una voce) e nell'anteprima
  (anche il quadratino di un nodo e la barra di una tabella): dopo rotellina, filtro, ricarica;
- nell'intestazione delle colonne (bordo e imbuto del filtro): dopo Esc da un menu, o con Ctrl+B e
  Alt+P che la spostano;
- nelle schede (e la loro ×): dopo una chiusura, una scheda nuova, il testo o la scala che le
  spostano, col mouse su una scheda. Sullo spazio vuoto della barra, che trascina la finestra, la
  scheda arrivata sotto si accende al primo movimento.

---

## 7. Componenti

Se serve un componente nuovo, prima si guarda se uno esistente basta con una piccola estensione.

### Composizione della finestra

```
[⚙][▤ Lavoro ˅][▯]│[scheda][scheda][+]  ·····trascina·····    [–][□][×]    barra del titolo (C_TABBAR)
 [←][→][↑]  Questo PC › Disco locale (C:) › Users               [☆][˅][◨]    riga del percorso (C_BAR)
Preferiti ˅  │ Nome ↑              Data       Dimensione │ foto.jpg         intestazione (C_HEADER)
  Desktop    │ …                                         │                  lista (C_BG) │ anteprima (C_BG)
Unità ˅      │                                           │  [immagine]
  Disco (D:) │ lettura 0,18 ms · … · avvio 93 ms · F12   │                  barra dei tempi (C_BAR, opzione)
             │ [⏷ Filtra 72 elementi…]  🗀 53 🗋 19 │ ☰ Dettagli │ 4032 × 3024 · … │ 🖼 Immagine   barre in fondo (C_BAR)
```

Barra laterale e anteprima sono le due colonne della finestra e arrivano in fondo, libere. Barra
dei tempi e barra di stato (filtro a sinistra, contatori e vista a destra) parlano della lista e
stanno sotto di lei, tra le due. L'anteprima ha in fondo la sua banda, con le stesse parti e alla
stessa altezza: le due bande si leggono come una sola, divisa dal bordo del pannello.

Con l'**anteprima in basso** la barra laterale arriva sempre in fondo; a destra di lei, dall'alto:
lista, barra dei tempi e barra di stato, poi l'anteprima (bordo orizzontale, intestazione col nome,
contenuto, banda in fondo alla finestra), larga quanto la lista:

```
Preferiti ˅  │ Nome ↑              Data       Dimensione        intestazione
  Desktop    │ …                                                lista
             │ [⏷ Filtra 72 elementi…]  🗀 53 🗋 19 │ ☰ Dettagli   barra di stato
             ├─────────────────────────────────────────────────  bordo dell'anteprima
             │ foto.jpg                                         intestazione dell'anteprima
             │                 [immagine]
             │ 4032 × 3024 · …                     │ 🖼 Immagine   banda dell'anteprima
```

Sopra, quando servono: menu, tooltip, pannello delle opzioni, "Vai a" (sotto la riga del percorso), F12.

Nessuna barra del titolo di Windows: [z]f disegna la sua (`chrome.cpp`). Ogni riga ha un compito e i
comandi stanno dove servono: la barra del titolo è della finestra (⚙ per le opzioni, profili, ▯ per
la barra laterale, le schede, i pulsanti di sistema); la riga del percorso di quello che si guarda
(← → ↑ ☆ per la cartella, ◨ per l'anteprima del riquadro); filtro e vista in basso. Nessun menu
dell'applicazione: ogni comando ha il suo posto, e un menu che li raccoglie sarebbe un doppione.

**Riquadri** (le decisioni e le parti che mancano in §10, "Riquadri affiancati"):

- **Dividere:** "Dividi a destra" (Alt+Shift+→) e "Dividi in basso" (Alt+Shift+↓), anche nel menu
  delle schede, dividono a metà il riquadro attivo. Il nuovo apre la stessa cartella con la stessa
  voce, eredita le scelte dell'anteprima e diventa attivo. Se una metà scenderebbe sotto
  `PANE_MIN_W` × `PANE_MIN_H`, non si divide e un avviso (informazione) lo dice.
- **Composizione:** ogni riquadro ha fila di schede, riga del percorso, lista, anteprima e barra in
  fondo; la barra laterale è una, a sinistra, sotto le righe in alto. ⚙, profili e ▯ sono un
  blocco in alto a sinistra della finestra, sopra la barra laterale e non dipendente da lei
  (*Deciso, Zyruel, 9/12*: "indipendenti dal pannello", che potrà essere compresso; ▯ è una
  funzione della finestra come ⚙ e profili); le schede di ogni riquadro, anche del primo, cominciano
  a `GAP_S` dal bordo sinistro del loro riquadro. – □ × stanno alla fine della fila del riquadro in
  alto a destra; lo spazio vuoto di ogni fila in alto trascina la finestra.
  - *Il blocco sta nella larghezza della barra laterale — Deciso (Zyruel, 9/12):* "blocco compatto,
    sempre sopra la barra": il pulsante dei profili si accorcia fino alla sola icona (il nome nel
    tooltip) quando la barra è stretta (a 100% ⚙ + ▯ + profili-icona sono circa 115 px, meno di
    `SIDE_MIN`). Con la barra nascosta il blocco resta e le schede del primo riquadro cominciano
    dopo di lui: è l'unico caso non allineato. Motivo (proposto da Claude, da confermare): una
    regola sola, senza una colonna in più né una fila in più. Vale sempre, anche con un riquadro
    solo (*Deciso, Zyruel, 9/12*; motivo proposto da Claude, da confermare: una regola sola).
- **Bordi:** 1 px `C_LINE` tra i riquadri; si trascinano col cursore ↔ o ↕ (`C_SEL_EDGE` mentre si
  trascina), ognuno dei due lati si ferma al suo minimo; doppio clic: metà e metà; Esc durante il
  trascinamento rimette la misura di prima. La finestra non si stringe sotto la somma dei minimi.
- **Riquadro attivo:** si attiva con un clic in qualunque punto (anche col tasto destro o centrale),
  F6 e Shift+F6 passano al successivo e al precedente. Solo lì: barra `C_ACCENT` sulla scheda,
  cursore, hover, tooltip; negli altri la selezione resta, come in una finestra senza fuoco. La
  rotellina su un altro riquadro lo scorre senza attivarlo (Ctrl+rotellina lì non fa niente).
  Barra laterale, "Vai a" (centrato sul riquadro attivo), Incolla e Nuova cartella agiscono sul
  riquadro attivo.
- **Richiudere:** l'ultima scheda di un riquadro lo chiude; lo spazio va al riquadro accanto
  nell'albero, che diventa attivo. L'ultima scheda dell'ultimo riquadro chiude la finestra.
- **Riquadri non attivi:** si aggiornano da soli (osservatore della lista e di quella mostrata
  dall'anteprima) e in Icone hanno le loro miniature, come quello attivo; le code di sfondo di
  miniature e icone servono prima il riquadro attivo. Le dimensioni delle cartelle e le
  destinazioni dei collegamenti si contano per il riquadro attivo (la coda è una per finestra:
  negli altri compaiono quando lo si attiva).
- **Osservatore perso nei riquadri:** un osservatore perso (unità tolta) riparte quando l'unità
  torna, in tutti i riquadri, con una rilettura: una lista che si vede non resta vecchia senza
  dirlo. Dove Windows non lo segnala, riparte quando si attiva il riquadro. Un'unità che arriva o
  va via rilegge "Questo PC" in ogni riquadro che lo mostra, non solo nell'attivo.
- **Avvisi dei riquadri:** un avviso compare nella barra in fondo del riquadro da cui viene, anche
  se non è attivo: si legge dove serve.

- **Lista:**
  - righe alte una riga: icona a `PAD_X`, poi nome, data, dimensione;
  - lo sfondo di hover e selezione è arrotondato `R_S`, con un margine di `GAP_S` ai lati;
  - virtualizzata: si disegnano solo le righe visibili;
  - colonne, da sinistra, in ordine fisso: Nome, Destinazione, Tipo, Data modifica, Data creazione,
    Dimensione, Attributi (quali si vedono lo dice il menu delle colonne). Nome prende lo spazio che
    avanza, le altre stanno a destra, larghe quanto scelto (predefinite `TYPE_W` 110, `DATE_W` 150
    per le due date, `SIZE_W` 100, `ATTR_W` 80, minimo `COL_MIN` 48). Dimensione allineata a
    destra, le altre a sinistra; testi in `C_DIM` (`C_DIM_SEL` sulla selezione). Il nome tiene
    sempre almeno `COL_NAME_MIN` (160) dall'inizio della lista: se la finestra si stringe cedono,
    una dopo l'altra fino al minimo, Destinazione, Attributi, Data creazione, Tipo, Data modifica e
    Dimensione;
  - **Tipo**: l'estensione in maiuscolo ("JPG"), "Cartella" per le cartelle, vuota per i file
    senza estensione (".gitignore" non ne ha);
  - in Questo PC: colonne Nome, Tipo (il tipo di unità, "Disco locale") e, con un'unità o un
    percorso di rete, Destinazione (se è tra le colonne scelte). Il nome è quello di Windows e della
    barra laterale ("Windows (C:)", "Disco locale (C:)" senza etichetta, "Condivisione (G:)", il
    nome di un percorso di rete); finché la barra non l'ha letto, la lettera ("C:\"). Se non ci sta,
    " (C:)" resta (§4, `drawTextKeepTail`; in Icone il nome va a capo come gli altri). Filtro e
    ordine per nome usano la voce vera: la lettera, e per i percorsi di rete il percorso;
  - **Data creazione** come Data modifica; **Attributi** come lettere, nell'ordine R (sola
    lettura), H (nascosto), S (sistema), A (archivio), C (compresso), E (crittografato);
  - **estensioni nascoste** (opzione "Estensioni dei file nei nomi", accesa di solito): spenta, il
    nome dei file finisce prima dell'ultimo punto in Dettagli, Elenco e Icone. Restano interi
    tooltip, titolo dell'anteprima e rinomina (che seleziona già il nome senza estensione); il
    filtro cerca anche nell'estensione;
  - **colonna Destinazione** (`lnk.cpp`, `links.cpp`): tra Nome e Data, solo nelle cartelle con
    almeno un collegamento (.lnk), larga `LINK_W` (300) o quanto scelto (`colonna_destinazione`),
    mai più larga di Nome (`LINK_MAX`, metà dello spazio tra l'inizio della lista e la colonna
    dopo): con la finestra stretta le due colonne crescono e calano insieme, e il bordo
    Nome|Destinazione trascinato a sinistra si ferma a metà.
    - ogni collegamento mostra il percorso a cui porta, in `C_DIM`; i collegamenti senza percorso
      (app dello Store) e gli altri file lasciano la cella vuota;
    - sopra il testo (non sullo spazio vuoto della colonna) il fondo `C_HOVER_STRONG`, arrotondato
      `R_S`, largo il testo più `GAP_S` per lato, alto la riga meno `GAP_XS` sopra e sotto: è un
      controllo piccolo dentro la riga. Il cursore è la manina di Windows (`IDC_HAND`), l'unico
      testo della lista che è un collegamento (non durante il rettangolo o un trascinamento);
    - clic: la cartella che contiene la destinazione, con la destinazione selezionata ("Apri
      percorso file", anche nel menu del collegamento); clic centrale: in una nuova scheda; il
      doppio clic non apre altro. Il clic vale al rilascio, quindi trascinando da lì parte il
      rettangolo; Ctrl e Shift selezionano come altrove;
    - tooltip: il percorso intero e "Clic: apri percorso file · clic centrale: nuova scheda";
    - si ordina dalla A, senza destinazione in fondo in tutti e due i versi;
    - in Questo PC porta dove vanno le unità e i percorsi di rete (`\\server\condivisione`), con lo
      stesso controllo; lì il clic apre la destinazione stessa e il tooltip dice "Clic: apri · clic
      centrale: nuova scheda";
  - **dimensione delle cartelle** (`dirsize.cpp`, opzione `dimensione_cartelle`): nella colonna il
    totale di tutto il contenuto, in `C_DIM`; il parziale mentre si conta in `C_FAINT`; una
    cartella illeggibile resta vuota. Si conta in background, una cartella alla volta nell'ordine
    della vista; ordinando per Dimensione le cartelle usano il totale già noto. Nel tooltip la riga
    "Dimensione" ("2,9 GB  (3.128.245.592 byte) · 17.812 file"; mentre conta "almeno 1,2 GB…";
    "accesso negato").
- **Intestazione colonne:** testo `C_DIM`, freccia ↑/↓ sulla colonna di ordinamento (su Nome se
  quella non si vede). Clic per ordinare, di nuovo per invertire. Tooltip: "Ordina per tipo" (e le
  altre), l'ordine attuale se è quella colonna, "Tasto destro: colonne da mostrare e
  raggruppamento".
  - **menu delle colonne** (tasto destro sull'intestazione, in ogni vista): Destinazione, Tipo,
    Data modifica, Data creazione, Dimensione, Attributi, con la spunta su quelle che si vedono; il
    clic ne mostra o nasconde una. Nome non c'è: si vede sempre.
    - le colonne scelte valgono per tutte le cartelle e le schede (`colonne` in
      `impostazioni.txt`; predefinite Destinazione, Tipo, Data modifica, Dimensione); Destinazione
      compare comunque solo nelle cartelle con collegamenti e in Questo PC con un'unità o un
      percorso di rete;
    - in Questo PC Tipo è spuntato e spento (lì si vede sempre); le altre restano attive per
      scegliere quelle delle cartelle;
    - l'anteprima di una cartella in basso ha le stesse colonne (senza Destinazione), a destra solo
      Dimensione;
    - nascondere la colonna per cui la lista è ordinata la riordina per Nome dalla A, in ogni
      scheda (la freccia non resta su Nome con le voci in un altro ordine);
    - un clic che nella vista attuale non cambia niente (Destinazione in una cartella senza
      collegamenti o in Elenco e Icone; in Questo PC ogni colonna tranne Destinazione con un'unità
      o un percorso di rete) dà un avviso che dice dove vale: "Colonna Data modifica mostrata nelle
      cartelle", "Colonna Destinazione nascosta in Dettagli, nelle cartelle con collegamenti"
      ("Colonna" davanti, così il participio va bene per tutte, anche Tipo e Attributi);
  - **bordi tra le colonne** (a sinistra di ogni colonna dopo Nome), a metà dello spazio tra i
    testi; si afferrano solo qui, in una fascia di `COL_GRIP` (4) per lato. Sopra la fascia: cursore
    ↔ di Windows e una linea verticale 1 px `C_LINE`, `C_SEL_EDGE` mentre la si trascina. Un clic
    sulla fascia non ordina;
  - ogni bordo comanda la colonna alla sua destra e segue il mouse (le colonne a sinistra si
    spostano intere); allargando una colonna, lo spazio lo cede Destinazione, fino al suo minimo. Esc
    durante il trascinamento rimette la larghezza di prima;
  - doppio clic sul bordo: la colonna si adatta al testo più largo tra intestazione (con la
    freccia) e voci della vista;
  - le larghezze valgono per tutte le cartelle e le schede e si salvano al rilascio
    (`colonna_tipo`, `colonna_data`, `colonna_creazione`, `colonna_dimensione`,
    `colonna_attributi`, `colonna_destinazione` in `impostazioni.txt`, px a scala 100%);
  - clic su un'intestazione: date e Dimensione partono dal più recente e dal più grande, le altre
    dalla A (Tipo: le estensioni in ordine alfabetico, poi il nome);
  - **filtro per colonna** (Tipo, Data modifica, Data creazione, Dimensione, Attributi; non Nome,
    che ha il filtro della barra di stato, né Destinazione): col mouse sopra l'intestazione compare
    accanto al titolo l'**imbuto** (Filter, `C_DIM`, lo stesso del campo del filtro), a `GAP_XS` dal
    testo: a destra del titolo, a sinistra in Dimensione, allineata a destra, così il titolo non si
    sposta mai.
    - sopra l'imbuto il fondo `C_HOVER`, arrotondato `R_S`, e l'imbuto in `C_TEXT`, come i pulsanti
      a icona; il fondo resta finché il suo menu è aperto;
    - il clic sull'imbuto apre sotto l'intestazione, allineato a lui, il **menu del filtro**; il clic
      sul resto del titolo ordina;
    - tooltip "Filtra per tipo" (data di modifica, data di creazione, dimensione, attributi), con i
      valori scelti se la colonna filtra, nell'ordine del menu (non in quello dei clic);
  - **menu del filtro**: prima "Tutti", poi i valori presenti tra le voci, ognuno col numero di voci
    a destra (al posto della scorciatoia, `C_DIM`) e la spunta se è scelto; "Tutti" ha la spunta
    quando la colonna non filtra.
    - il numero conta le voci che passano gli altri filtri (per nome e delle altre colonne), non
      quello della colonna stessa: così non cambia mentre si spunta;
    - il clic su un valore lo aggiunge o lo toglie e **il menu resta aperto** (voci a spunta, sotto
      "Menu contestuale"); la lista cambia subito. Si vedono le voci con almeno uno dei valori
      scelti; togliere l'ultimo, o "Tutti", toglie il filtro della colonna;
    - un valore scelto che non c'è più (dopo una ricarica) resta nel menu con 0, per poterlo
      togliere;
    - niente separatori, così un elenco lungo scorre.

    I valori, nell'ordine del menu:
    - **Tipo**: "Cartelle", "Senza estensione", poi le estensioni in maiuscolo come nella colonna,
      dalla A; in Questo PC i tipi di unità;
    - **date**: "Data futura", "Oggi", "Ieri", "Questa settimana" (da lunedì), "Settimana scorsa",
      "Questo mese", "Mese scorso", "Quest'anno", poi un valore per anno, dal più recente; "Senza
      data" (creazione dentro uno zip). Ogni voce va nel primo che le corrisponde, in ora locale; a
      mezzanotte (e se cambia l'ora di Windows) la lista filtrata o raggruppata per data si
      aggiorna da sola;
    - **Dimensione**: "Vuoti", "Fino a 16 KB", "Fino a 1 MB", "Fino a 128 MB", "Fino a 1 GB",
      "Fino a 4 GB", "Oltre 4 GB". Le cartelle stanno nella fascia del loro totale se la dimensione
      delle cartelle è accesa e il totale è già contato (la lista si aggiorna quando arriva, e
      quando l'opzione si accende o si spegne), altrimenti in "Cartelle", prima delle fasce. Le
      cartelle si contano anche se "Cartelle" non è scelto o il suo gruppo è chiuso, così entrano
      quando arriva il totale;
    - **Attributi**: un valore per attributo, nell'ordine delle lettere ("Sola lettura (R)",
      "Nascosto (H)", "Sistema (S)", "Archivio (A)", "Compresso (C)", "Crittografato (E)"), poi
      "Nessun attributo"; una voce con più attributi sta in ognuno;
  - **colonna filtrata**: imbuto e titolo in `C_ACCENT` (il colore del filtro, come la
    sottolineatura del campo) e l'imbuto sempre visibile, anche senza il mouse.
    - più colonne filtrate valgono tutte insieme, e insieme al filtro per nome;
    - in Elenco e Icone l'etichetta di una colonna filtrata è in `C_ACCENT` con l'imbuto dopo il
      titolo; il menu si apre solo in Dettagli;
    - nascondere una colonna ne toglie il filtro: un filtro che non si vede non resta;
    - i filtri delle colonne sono della scheda: restano con le ricariche, l'ordinamento e il cambio
      di vista, e si tolgono cambiando cartella, come il filtro per nome. Esc toglie prima il
      filtro per nome, poi quelli delle colonne (§8);
    - con un filtro di colonna e nessun risultato la lista dice "Nessun risultato per il filtro".
  - **Raggruppa per…** (ultima voce del menu delle colonne, dopo un separatore, in ogni vista): apre
    al suo posto il menu dei gruppi, con "Nessun gruppo", Tipo, Data modifica, Data creazione,
    Dimensione e la spunta sulla scelta attuale (una scelta sola: il clic chiude il menu).
    - in Questo PC solo Tipo (i tipi di unità);
    - Attributi non c'è: una voce ha più attributi, e in un gruppo deve starci una volta sola;
    - si può raggruppare per una colonna che non si vede: il valore lo dice l'intestazione del
      gruppo;
    - il raggruppamento è della cartella, come la vista: si ricorda per cartella (`viste.txt`), le
      cartelle mai raggruppate non hanno gruppi.
- **Gruppi** (Dettagli, Elenco, Icone; non nell'anteprima di una cartella): le voci si dividono per
  il valore della colonna scelta, con i valori e le parole del menu del filtro ("Oggi", "Fino a 1
  MB", "JPG", "Cartelle"). Un gruppo c'è solo se ha voci (dopo i filtri).
  - **ordine**: quello del menu del filtro (date dal più recente, Tipo dalla A dopo "Cartelle" e
    "Senza estensione", Dimensione dalla più piccola); se la lista è ordinata per la stessa colonna
    nel verso opposto, anche i gruppi si rovesciano (ordinando per Dimensione dal più grande il
    primo gruppo è "Oltre 4 GB"). Dentro un gruppo le voci seguono l'ordinamento della lista;
  - **intestazione del gruppo**: alta una riga, larga quanto lo sfondo delle righe, come il titolo
    di una sezione della barra laterale: freccia ˅ (aperto) o › (chiuso) in `C_FAINT` nella colonna
    delle icone (`A.iconX`), il nome in `C_DIM` nella colonna dei nomi (`A.nameX`), poi " · " e il
    numero di voci in `C_DIM`; sotto il mouse nome in `C_TEXT` e freccia in `C_DIM`, senza fondo.
    Prima di ogni gruppo tranne il primo, `GROUP_GAP` (8) di spazio vuoto;
  - in **Dettagli** e **Icone** l'intestazione è una riga a sé sopra le voci del gruppo, che
    cominciano su una riga nuova (in Icone l'ultima riga di un gruppo può restare a metà). In
    **Elenco** la prima riga in alto è delle intestazioni: ogni gruppo comincia una colonna nuova,
    con la sua intestazione sopra la prima colonna e larga quanto le sue colonne; le voci stanno
    nelle righe sotto. Tra i gruppi `GROUP_GAP` lungo l'asse dello scorrimento;
  - **chiudere e aprire**: clic sull'intestazione (il doppio clic conta come un clic, come ˅ dei
    titoli della barra laterale).
    - un gruppo chiuso mostra solo l'intestazione e le sue voci escono dalla vista come col filtro:
      non sono selezionate, Ctrl+A e il rettangolo non le prendono, contatori e "Filtra N elementi"
      non le contano (se erano le sole selezionate, si seleziona la voce al cursore); il numero
      sull'intestazione resta;
    - la lista non scorre (l'intestazione resta sotto il mouse); il cursore di un gruppo che si
      chiude passa alla prima voce dei gruppi dopo (all'ultima dei gruppi prima, se dopo sono tutti
      chiusi);
    - il clic vale al rilascio, se non è partito il rettangolo, anche se intanto la cartella si è
      ricaricata (vale il gruppo, non la sua posizione);
    - i gruppi chiusi sono della scheda: restano con le ricariche, l'ordinamento e il cambio di
      vista; si riaprono tutti cambiando cartella o raggruppamento (non si ritrova una cartella con
      voci nascoste da giorni), o quando un altro programma chiede di mostrare una voce della
      cartella (`/select`), insieme ai filtri che si tolgono;
    - tooltip: il nome del gruppo, le voci, "Clic: chiudi il gruppo" (o "apri");
  - sull'intestazione il tasto destro apre il menu dello sfondo, il rettangolo parte come dallo
    spazio vuoto e un rilascio di file vale per la cartella aperta: non è una voce;
  - **tastiera**:
    - il cursore sta solo sulle voci; le frecce passano da un gruppo all'altro saltando le
      intestazioni (↑ ↓ in Icone, ← → in Elenco: la riga o la colonna accanto, nella stessa
      posizione o nell'ultima voce se è più corta);
    - salendo si mostra anche l'intestazione del gruppo della voce; Home porta la lista fino in cima
      e Fine fino in fondo, così si vedono anche le intestazioni dei gruppi chiusi prima del primo
      aperto e dopo l'ultimo;
    - da tastiera i gruppi non si chiudono, come i titoli di sezione della barra laterale: ← → sono
      già delle viste, e i tasti senza modificatori scrivono nel filtro.
- **Viste e zoom** (Ctrl+rotellina · controllo della vista nella barra di stato · Ctrl+Shift+2 per
  Dettagli, 3 per Elenco, 4/5/6 per le icone piccole, medie, grandi · menu dello sfondo → "Mostra
  come icone"/"Mostra come dettagli", `thumbs.cpp`): un solo livello di zoom per cartella sceglie la
  vista. **0% Dettagli** (la lista con le colonne), **10% Elenco**, **da 20% a 100% Icone**, a passi
  di 10% (`ZOOM_*`, `THUMB_PX`). Ctrl+rotellina cambia un livello per scatto e tocca solo la lista:
  barre, menu e testo restano come sono.
  - la stessa lista in altre forme: stesse voci, ordine, filtro, selezione, cursore, rettangolo,
    trascinamento, rinomina, tooltip e anteprima accanto. Le voci stanno su linee (righe; in Elenco
    colonne) e tutte le viste passano dalle stesse funzioni (`itemRect`, `itemAt`, `itemBg`);
  - **Elenco**: icona e nome come in una riga di Dettagli (stesse posizioni, stesso segnaposto), in
    colonne larghe `LIST_COL_W` (300) con tante righe quante ne stanno nell'altezza della lista.
    - la barra di scorrimento è orizzontale, in fondo alla lista; a destra non c'è la barra
      verticale e le colonne arrivano fino al bordo;
    - si scorre in orizzontale: la rotellina di una colonna a scatto; ↑ ↓ una voce, ← → una
      colonna; nomi lunghi in "…" alla fine della colonna;
    - fondo di hover e selezione con `GAP_XS` di margine ai lati (le colonne non si toccano, le
      righe sì); il rettangolo prende le voci di cui tocca il fondo; vicino ai bordi sinistro e
      destro la lista scorre, come in alto e in basso nelle altre viste;
    - intestazione come in Icone; le colonne tagliate a destra non entrano nell'anteprima;
  - **Icone, voce**: riquadro quadrato di lato `THUMB_PX` (da 64 a 256 per i nove livelli; 96, 160
    e 256 per piccole, medie e grandi) a `GAP_M` dai bordi della voce, poi a `GAP_S` il nome su due
    righe centrate (va a capo dopo uno spazio, un punto, un trattino o un trattino basso; la seconda
    riga finisce in "…"). Le voci di una riga si dividono in parti uguali la larghezza della lista:
    niente spazio avanzato a destra;
  - **miniatura** centrata in orizzontale e appoggiata al fondo del riquadro, mai ingrandita, senza
    cornice. Entra con la dissolvenza delle icone (`DUR_ICON`); lo spazio è fisso, quindi niente si
    sposta quando arriva. Per i tipi che avranno una miniatura (immagini, video, documenti) il
    riquadro resta vuoto finché arriva; per gli altri tipi, e se la miniatura non c'è, l'icona
    grande della shell larga `THUMB_ICON` (metà) del riquadro, centrata;
  - stati come le righe (§6): hover e selezione arrotondati `R_S` su tutta la voce, con un margine
    di `GAP_XS`; cursore con la pillola `PILL_W` a sinistra della voce più il contorno se non è
    selezionata; nascosti col nome in `C_FAINT` e l'immagine al 43%;
  - **intestazione**: resta, allineata a quella dell'anteprima, con Nome e le colonne che si vedono
    in Dettagli (senza Destinazione; "Nome · Tipo · Data modifica · Dimensione") a sinistra, a
    `GAP_XL` l'uno dall'altro, in `C_DIM` con la freccia sull'ordinamento. Clic ordina, di nuovo
    inverte. Nessun bordo da trascinare;
  - **tastiera**: ← → una voce, ↑ ↓ una riga (dalla prima o dall'ultima riga non si esce), PagSu
    PagGiù una schermata, Home Fine; Shift e Ctrl come nell'elenco;
  - **mouse**: il trascinamento dei file parte da miniatura e nome di una voce selezionata; da ogni
    altro punto parte il rettangolo, che prende le voci di cui tocca miniatura o nome;
  - rotellina: una riga di voci a scatto;
  - lo zoom si ricorda per cartella (`viste.txt`); le cartelle mai cambiate sono in Dettagli.
- **Archivio zip** (`zip.cpp`, `zipout.cpp`): non è un elemento nuovo, è una cartella. Doppio clic
  o Invio su uno zip lo apre nella lista; il percorso continua oltre l'archivio ("Disco locale (C:)
  › Download › foto.zip › 2024") e tutto il resto (segmenti, "›", ↑, schede, filtro, ordinamento,
  viste, tooltip, anteprima) è quello di sempre. Le differenze:
  - colonna Dimensione: le cartelle hanno il totale dall'archivio, in `C_DIM` (non c'è un conteggio
    in corso), se è accesa l'opzione delle dimensioni delle cartelle;
  - **sola lettura**: nel menu Taglia, Rinomina, Sposta nel Cestino, Incolla, Nuova cartella e
    Nuovo file restano, disattivate (si applicano, ma qui non si può); Proprietà, Apri con, "Apri terminale
    qui" e "Altre opzioni…" non ci sono (la shell non vede dentro lo zip), e Shift+tasto destro apre
    il nostro menu. Da tastiera l'avviso di errore "L'archivio zip è in sola lettura" o "Non
    disponibile dentro un archivio zip". Un trascinamento sopra lo zip non ha destinazione (divieto);
  - aprire, copiare e trascinare usano copie estratte su un thread: se l'estrazione supera
    `LOADING_AFTER`, l'avviso informativo "Estrazione dall'archivio…" resta finché finisce;
    - Copia dà "Estratto e copiato: foto.jpg" / "Estratti e copiati 3 elementi"; un errore dice cosa
      e perché ("Impossibile estrarre a.txt: è danneggiato (e altri 2)");
    - il trascinamento parte quando i file ci sono, col tasto ancora premuto, ed è sempre una copia;
    - uno zip dentro uno zip si apre nella lista solo se è l'ultima apertura chiesta e si è ancora
      dove la si è chiesta ("Avvisi": l'esito di un lavoro non porta via); un file si apre comunque;
  - un file cifrato o compresso in un modo che [z]f non conosce si lascia a Windows: avviso
    informativo ("a.txt è cifrato: si apre in Esplora file") ed Esplora file selezionato sulla voce.
- **Rettangolo di selezione** (`listmouse.cpp`):
  - parte trascinando da qualsiasi punto della lista, **nome compreso**, tranne icona e nome di una
    voce **già selezionata**, da dove parte il trascinamento dei file (per trascinare un file non
    selezionato prima lo si clicca). Comincia oltre la soglia di trascinamento di Windows: prima è
    un clic normale, che vale subito;
  - prende le righe che tocca in altezza e le seleziona mentre si muove. Senza tasti sostituisce la
    selezione, Ctrl alterna le righe toccate, Shift le aggiunge. Alla fine il cursore è sulla riga
    del mouse e l'ancora su quella di partenza;
  - aspetto: fondo `C_MARQUEE`, contorno 1 px `C_SEL_EDGE`, angoli squadrati; disegnato dentro la
    lista, sopra le righe. Durante il rettangolo niente hover e niente tooltip;
  - vicino ai bordi (una riga) o oltre la lista scorre di `DRAG_SCROLL` righe a passo, più veloce
    quanto più il mouse è lontano, fino a `MARQUEE_SCROLL_MAX` volte. Il punto di partenza resta
    attaccato alla sua riga;
  - Esc lo annulla e rimette la selezione di prima del clic;
  - una ricarica della stessa cartella (un file arrivato da fuori) non lo chiude: la selezione di
    prima del clic si ritrova per nome e il rettangolo continua dalla voce dove era partito, anche
    se prima arrivano o spariscono voci (o un totale sposta le voci tra i gruppi). Dallo spazio
    vuoto segue la voce più vicina solo lungo le linee; sparita o nascosta, resta dov'era;
  - un file nuovo dopo l'ultima voce, col rettangolo partito dallo spazio vuoto sotto, entra nel
    rettangolo disegnato e si seleziona: il rettangolo prende ciò che copre;
  - partito dallo spazio vuoto, si chiude tenendo la selezione fatta se la vista passa tra Elenco e
    Dettagli o Icone (Ctrl+rotellina col tasto premuto): le linee cambiano asse e il punto di
    partenza non ha più dove stare;
  - se finisce col tasto ancora premuto (Esc, un'altra cartella, il cambio di vista), fino al
    rilascio niente hover e niente tooltip;
  - clic sullo spazio vuoto sotto le righe, senza trascinare: toglie la selezione (il cursore resta).
- **Barra del titolo** (sempre visibile): a sinistra ⚙ (`IC_SETTINGS`), che apre direttamente le
  opzioni, senza menu (tooltip "Opzioni · Ctrl+,"); poi il pulsante dei profili (sotto) e ▯ (la barra
  laterale, spostato qui dalla riga del percorso), tutti e tre sopra la barra laterale; poi le
  schede e "+", che cominciano a `GAP_S` dal bordo del loro riquadro; a destra i pulsanti di sistema, larghi `CAPTION_W` (46), con la chiusura in rosso Windows
  (#C42B1C) sotto il mouse.
  - tasto destro su ⚙, sul pulsante dei profili, su ▯ e su "+": niente menu; sulle schede il loro (nuova
    scheda, nuova finestra, Dividi a destra, Dividi in basso, chiudi); sullo spazio vuoto quello di sistema;
  - lo spazio vuoto trascina la finestra (doppio clic: ingrandisci; tasto destro: menu di sistema); ne resta sempre almeno `DRAG_MIN`;
  - il bordo superiore ridimensiona; su Windows 11 il pulsante ingrandisci mostra gli snap layout;
  - scheda attiva in `C_BAR` con barra `C_ACCENT` in alto; schede inattive in `C_TABBAR`, separate da un trattino `C_LINE`;
  - la × compare solo sulla scheda attiva o sotto il mouse;
  - **scheda trascinata:** si afferra
    una scheda (non la × né il +) e si trascina oltre la soglia di Windows (`SM_CXDRAG`); la scheda
    si attiva già alla pressione, come oggi:
    - sopra la fila di schede di un riquadro (anche un altro) una **linea d'inserimento** tra due
      schede: la pillola dei preferiti messa in verticale, larga `EDGE`, alta quanto la scheda, in
      `C_SEL_EDGE`; al rilascio la scheda sta lì (nella sua fila cambia posto, in un'altra passa a
      quel riquadro e lì diventa attiva). Non c'è linea dove la scheda resterebbe dov'è;
    - sul bordo del corpo di un riquadro (lista e anteprima, sotto la riga del percorso), nella fascia
      `PANE_DROP_EDGE` (un quarto) di un lato, l'**area del riquadro nuovo**: la metà del riquadro da
      quel lato (negli angoli vince il lato più vicino), con l'aspetto del rettangolo di selezione
      (`C_MARQUEE`, bordo 1 px `C_SEL_EDGE`, angoli squadrati) perché la lista sotto resta leggibile;
      comprende anche le file in alto del riquadro, come sarà il riquadro nuovo;
    - al rilascio sull'area il riquadro si divide e la scheda sta da sola nel riquadro nuovo, attivo.
      Dove una metà scenderebbe sotto la misura minima, o la scheda è l'unica del suo riquadro e lo
      si dividerebbe da solo, l'area non c'è;
    - se la scheda era l'ultima del suo riquadro, il riquadro si chiude (come con la ×);
    - con la scheda attaccata al mouse un cartellino col suo titolo (come l'azione del trascinamento
      dei file: `drawPanel`, `TIP_PAD`), cursore di divieto fuori da ogni destinazione;
    - **rilasciata fuori dalla finestra:** la scheda lascia la sua fila e la sua
      cartella si apre in una **finestra nuova**, nello stesso processo (come Ctrl+N, §10 "Tutte
      le finestre in un solo processo"), dove si è lasciato il mouse: sulla sua fila di schede, a `TAB_WINDOW_GRAB` dal
      bordo sinistro, della misura della finestra di partenza ("Questo PC" resta Questo PC);
    - alla finestra nuova arriva solo il percorso (selezione, filtro e cronologia no). Con un'unica
      scheda e un unico riquadro non c'è da dove staccarla: cursore di divieto;
    - con la scheda in mano il tasto destro, il centrale, la rotellina (anche di lato), i tasti laterali e la tastiera (tranne Esc) non fanno niente; negli angoli di un riquadro vince il lato più vicino in pixel; il tooltip di una scheda e le opzioni dicono che si trascina;
    - Esc annulla (anche con la scheda solo premuta, e senza svuotare selezione o filtro); rilasciata
      altrove (al centro di un riquadro, su un menu, sotto "Vai a", le opzioni o F12) non succede
      niente, la scheda resta dov'è;
  - chiudendo schede col mouse sulla barra (×, clic centrale, Ctrl+W), le schede restano larghe
    com'erano e il nome del profilo, se dipende dalle schede (barra laterale nascosta), non cresce
    finché il mouse non esce dalla barra: la × della
    scheda dopo arriva sotto il mouse, già visibile, e si chiudono più schede di fila senza
    muoverlo, anche con clic rapidi (il doppio clic conta come due clic). Rimettono le larghezze
    anche ridimensionare la finestra, cambiare scala o testo, passare a un'altra app;
  - un clic in una serie rapida (il secondo, il terzo…, entro il tempo del doppio clic dal
    precedente) non chiude l'ultima scheda: la finestra si chiude solo con un clic non in fretta,
    perché un clic in fretta non deve farla sparire;
  - con un menu o "Vai a" aperti il clic centrale li chiude e basta, e il secondo clic rapido non
    chiude la scheda sotto; "Vai a" chiuso da tastiera conta allo stesso modo, come col tasto
    sinistro.
- **Profili** (pulsante dopo ⚙ · Ctrl+Shift+P, `profiles.cpp`): tutte le finestre aperte, ognuna
  con le sue schede (cartelle, ordine, voce selezionata, scheda attiva), la sua anteprima (aperta,
  posizione, larghezza e altezza) e il suo posto (posizione, misure, ingrandita o no), salvate con
  un nome, per passare da un lavoro all'altro con un clic; con la barra laterale della finestra
  (aperta, larghezza, Preferiti e Unità aperti) e la vista delle cartelle nell'anteprima (un
  profilo di prima non le ha: restano quelle della finestra, o di `impostazioni.txt` all'avvio). La prima finestra del profilo è quella
  che l'ha salvato, poi le altre dall'alto in basso; un profilo salvato prima (una finestra, senza
  posto) si apre come prima. Con i riquadri (§10, "Riquadri affiancati") ogni finestra salva anche
  la loro divisione, con le misure, e per ogni riquadro schede, cartelle e anteprima (aperta,
  posizione e misure sue, non più solo quella della finestra); aprire il profilo ricrea la
  disposizione, e il riquadro che era attivo lo resta. Un profilo di prima (senza riquadri) si apre
  in un riquadro solo, con la sua anteprima;
  - il pulsante: icona `IC_PROFILE` in `C_TEXT`, il nome del profilo in uso (aperto o salvato da
    questa finestra, com'è salvato; troncato a `PROFILE_NAME_MAX`, intero nel tooltip) e ˅ in
    `C_DIM`; senza profilo solo icona e ˅. Fondo sotto il mouse, e anche a tendina aperta (come ˅
    accanto a ◨). Tasto destro: niente menu, come su ⚙. Il tooltip dice anche cosa fanno i glifi
    della tendina ("Sulla voce");
  - il nome prende lo spazio che resta della larghezza della barra laterale, dopo ⚙ e ▯ (anche con
    la barra nascosta, così ▯ non si sposta quando la si nasconde o mostra, salvo con così tante
    schede che nasconderla le stringe), fino a sparire (a
    `SIDE_MIN` col testo predefinito il blocco, a 100%, sta in circa 115 px; con un testo più
    grande il blocco può uscire dalla barra e le schede cominciano dopo di lui). Con la barra
    nascosta si accorcia anche per lasciare le schede aperte (ognuna larga `TAB_MIN`), "+" e
    `DRAG_MIN`; chiudendo schede torna, quando il mouse lascia la barra. Le schede non scendono sotto
    `TAB_MIN`: in una finestra al minimo con molte schede le ultime finiscono sotto riduci,
    ingrandisci e chiudi, e va bene così: si allarga la finestra;
  - la finestra non scende sotto `SIDE_MIN` più `PANE_MIN_W`, anche con un riquadro solo (490 px
    logici; nascosta la barra resta `WINDOW_MIN_W`): sotto, la fila non avrebbe posto per una
    scheda e lo spazio per trascinare. La barra laterale si restringe fino a `SIDE_MIN` per lasciare
    `PANE_MIN_W` al riquadro, e mostrandola (▯, Ctrl+B) in una finestra più stretta, questa si
    allarga; passando a un monitor con un'altra scala il minimo è già quello della scala nuova;
  - un profilo in uso eliminato da un'altra finestra (o a mano) lascia il pulsante alla rilettura;
    le schede restano;
  - la tendina è un menu (largo almeno `PROFILE_MENU_W`, sotto il pulsante): i profili, con la
    spunta su quello in uso, poi "Crea profilo…", senza separatore perché con molti profili il menu
    scorre;
  - sulla voce attiva, a destra, due glifi quadrati alti una riga, che entrano con la dissolvenza
    della voce, in `C_DIM_SEL` (sotto il mouse `C_TEXT` con il fondo `C_HOVER_STRONG` in
    dissolvenza e la manina, come il cestino dei preferiti):
    - **salva** (`IC_SAVE`) aggiorna il profilo con le finestre di adesso ("Profilo Lavoro
      aggiornato"), che mostrano tutte il suo nome;
    - **elimina** (`IC_DELETE`), con la conferma sul posto del cestino dei preferiti: il primo clic
      lo fa `C_ERR` con "Elimina?" al posto di salva, il secondo elimina ("Profilo Lavoro
      eliminato"); un doppio clic conta come un clic; uscendo dalla voce, con un tasto o con Esc la
      conferma si annulla. Da tastiera Canc due volte (due pressioni: Canc tenuto premuto non
      conferma); Invio e Spazio con la conferma attiva la tolgono e basta, perché aprirebbero il
      profilo a chi voleva confermare;
  - **"Crea profilo…"** diventa nella tendina stessa una casella di testo ("Nome del profilo"):
    Invio salva ("Profilo Lavoro salvato"; un nome che c'è già, anche con altre maiuscole, aggiorna
    quel profilo), Esc torna alla voce e il menu resta, ↑ ↓ tornano alle voci;
  - **aprire un profilo** (clic, Invio), secondo l'opzione "Un profilo si apre" (Finestra):
    - "Al posto delle schede" (predefinito): la finestra prende la prima finestra del profilo, le
      altre finestre aperte, dall'alto, quelle dopo; ognuna va al suo posto, chiude le sue schede e
      mette quelle del profilo, in attesa come le schede aperte in background, con la sua anteprima.
      Le finestre che mancano si aprono, quelle in più si chiudono: dopo, sullo schermo c'è il
      profilo. La finestra da cui lo si apre resta davanti e attiva, anche se un'altra si ingrandisce;
      una finestra chiusa che aspetta la fine di una copia, o appena aperta e ancora senza le sue
      schede, non conta;
    - "In una finestra nuova": tutte le finestre del profilo si aprono nuove, accanto a quelle che
      ci sono, la prima davanti.

    Nessun avviso: il cambio si vede;
  - i profili stanno in `profili.txt`, modificabile a mano; si rileggono a ogni apertura della
    tendina, così c'è anche un profilo salvato in un'altra finestra.
- **Versione e aggiornamento** (`update.cpp`): nel piede delle opzioni, a sinistra, la versione
  ("[z]f 1.0.0-beta.5") in `C_DIM`, seguita da un'icona di stato larga quanto il font di icone.
  La versione è un collegamento alla sua Release su GitHub (novità e download): sotto il mouse il
  fondo `C_HOVER_PANEL` arrotondato `R_S`, largo il testo più `GAP_S` per lato, e la manina di
  Windows (`IDC_HAND`), come la destinazione di un collegamento nella lista. L'icona di stato:
  - non ancora controllato o errore: frecce circolari (`IC_SYNC`) in `C_FAINT`;
  - controllo in corso: l'anello di punti in `C_DIM` (§5), per almeno un giro (`SPIN_PERIOD`): un
    controllo dura 300–800 ms e altrimenti si vedrebbe solo un lampo;
  - aggiornato: cerchio pieno con la spunta (`IC_DONE`) in `C_DIM`;
  - versione nuova pronta: freccia di download (`IC_DOWNLOAD`) in `C_ACCENT`, e il testo diventa
    "Aggiorna a [z]f …" (da scaricare a mano: "Scarica [z]f …") in `C_TEXT`, cliccabile insieme
    all'icona. Sul pulsante ⚙ compare un pallino `C_ACCENT` di `BADGE` (6) px, a `BADGE_INSET`
    (8) px dall'angolo in alto a destra, e il suo tooltip aggiunge la stessa frase.

  Un clic sull'icona controlla di nuovo con le opzioni aperte (l'anello, poi l'icona del
  risultato); con una versione pronta chiude e riapre tutte le finestre di [z]f con le loro schede.
  L'esito arriva come avviso nella barra di stato ("… o subito dalle opzioni"), mai con un dialogo.
- **Finestre riaperte** (`tabs.cpp`): le finestre del processo principale, con le loro schede e
  il loro posto, si salvano mentre si lavora, un secondo dopo l'ultimo cambio (schede, cartella,
  posto o misura della finestra, profilo, divisione in riquadri, bordo trascinato, anteprima).
  Una finestra con più riquadri si riapre con la stessa divisione e le stesse misure, ognuno con
  le sue schede e la sua anteprima, e con lo stesso riquadro attivo (in ogni riquadro non attivo
  si apre la scheda attiva; le altre restano in attesa, come quelle aperte in background);
  - Con "Schede riaperte all'avvio" si riaprono tutte, com'erano quando si è chiusa l'ultima
    (chiudere una finestra mentre le altre restano la toglie). Una finestra chiusa che aspetta la
    fine di un'operazione sui file non conta come ultima: vale l'ultima che si vedeva.
  - Dopo un crash o una chiusura forzata si riaprono tutte anche con l'opzione spenta, e la prima
    dice "[z]f non si era chiuso bene: finestre e schede riaperte" (avviso d'errore, §7 "Avvisi").
  - Se [z]f cade di nuovo nei primi 10 s dopo averle riaperte, all'avvio dopo non si riaprono (una
    cartella che lo fa cadere non lo farebbe cadere a ogni avvio): una finestra sola, con "[z]f si
    era chiuso di nuovo riaprendo le finestre: non riaperte".
  - Mentre un altro [z]f principale è ancora aperto (non ha risposto in tempo a chi avviava il
    secondo) non si riapre niente.
  - La prima finestra si apre dove la mette Windows, le altre dov'erano e dietro di lei.
- **Pulsanti a icona** (⚙, ▯, ← → ↑, ☆, ◨, pulsanti di sistema): quadrati o larghi `NAV_W` righe,
  icona centrata, hover come le voci. Disattivati in `C_FAINT` (← senza cronologia). Uno stato
  attivo si mostra col colore dell'icona (☆ piena in `C_ACCENT` se la cartella è tra i preferiti).
  - il doppio clic ripete il comando solo su ← → ↑ (due passi); su ⚙ ▯ ☆ ˅ ◨ e sul pulsante dei
    profili conta come un clic;
  - nel pannello delle opzioni il secondo clic conta come un clic, tranne sulla versione e
    sull'icona dell'aggiornamento (aprirebbero la pagina due volte) e su ‹ › dei selettori a due
    valori, posizione dell'anteprima e "Un profilo si apre" (riporterebbero il valore di prima);
  - se il primo clic chiude le opzioni (fuori, ×, Apri cartella), il secondo non va a ciò che c'è
    sotto; chiuse da tastiera (Esc, Ctrl+,) un doppio clic subito dopo vale com'è.
- **Icone:** dal font di icone di Windows (Segoe Fluent Icons, Segoe MDL2 Assets su Windows 10),
  scala di grigi, dimensione 1,15 × testo; codici in `text.cpp` (`IC_*`). Niente immagini nel
  programma. Le icone di file e cartelle restano quelle della shell.
- **Barra del percorso:** percorso a segmenti ("Questo PC › Disco locale (C:) › Users › utente").
  - segmenti con hover come le voci; antenati in `C_DIM`, cartella corrente in `C_TEXT`, separatore "›" in `C_FAINT`;
  - clic su un segmento: ci va; su "›": menu delle sottocartelle (il "›" resta evidenziato finché il menu è aperto); clic centrale: nuova scheda; spazio vuoto: "Vai a" dalla cartella aperta (vedi "Vai a");
  - nomi come altrove: unità con la loro etichetta, preferiti con il loro nome;
  - se non c'è spazio i primi livelli finiscono in "…", che li elenca in un menu;
  - a sinistra ← → ↑, a destra ☆ ˅ ◨. ▯ (barra laterale, icona DockLeft) è nella barra del titolo,
    con ⚙ e profili (9/12, vedi "Composizione"); ◨ (anteprima, DockRight; DockBottom quando
    l'anteprima è in basso, e allora non sta sopra un bordo) è in fondo alla riga di ogni riquadro:
    in `C_TEXT` se il pannello è aperto e `C_DIM` se è chiuso. ◨ apre e chiude l'anteprima dove sta;
  - subito a sinistra di ◨, come la metà di un pulsante doppio, **˅** (ChevronDown, `C_DIM`, largo
    `NAV_MENU_W` righe): un clic apre sotto di lui, allineato al suo bordo destro, il menu della
    posizione dell'anteprima ("A destra", "In basso", con la spunta su quella attuale); ˅ ha il
    fondo `C_HOVER` finché il menu è aperto, come "›" nel percorso. La vista non sta qui: è nella
    barra di stato.
- **Pannello di anteprima** (Alt+P · ◨, `preview.cpp`): non è un
  pannello sovrapposto ma una parte della finestra, in una di due **posizioni** (˅ accanto a ◨,
  Alt+Shift+P che le alterna, o "Posizione dell'anteprima ‹ A destra ›" nelle opzioni;
  `anteprima_posizione`). Nel menu di ˅ la scorciatoia sta sulla voce della posizione non attiva,
  dove porterebbe. Alt+Shift+P ad anteprima chiusa non mostra niente, quindi lo dice un avviso:
  "Anteprima spostata in basso: si aprirà lì" ("a destra"). Le posizioni:
  - **a destra** (predefinita): a destra della lista, dall'intestazione al fondo della finestra,
    come la barra laterale; lista, barra dei tempi e barra di stato finiscono alla sua sinistra
    (`A.listR`);
  - **in basso**: sotto la barra di stato della lista, dal bordo della barra laterale a quello
    della finestra, fino in fondo; lista e barre finiscono sopra di lei (`A.footY`). Tutto il
    resto è uguale.
  - fondo `C_BG` come la lista, separatore 1 px `C_LINE` (verticale a destra, orizzontale in
    basso); in alto un'intestazione alta una riga (a destra allineata a quella delle colonne;
    `C_HEADER`, linea `C_LINE` sotto) con il nome della voce in `C_TEXT` (è il contenuto, non
    un'etichetta);
  - contenuto a `PAD_X` dai lati e `GAP_M` sotto l'intestazione;
  - **banda in fondo**, sempre, come la barra di stato e con le sue stesse parti (`drawBarBand`,
    `drawBarCounts`, `drawBarView` in `render.cpp`): fondo `C_BAR` alto `statusH`, linea `C_LINE`
    in alto, alla stessa altezza della barra di stato. All'estremo destro il **tipo di contenuto**,
    disegnato come il controllo della vista: per una cartella è la **sua vista** ("Dettagli",
    "Elenco", "Icone", con le loro icone) e si sceglie come quella della lista (fondo `C_HOVER`
    sotto il mouse e col menu aperto; clic: lo stesso menu delle viste, con la spunta su quella
    dell'anteprima; la rotellina sopra cambia lo zoom); per gli altri contenuti non si sceglie
    (dipende dalla voce) e non ha fondo: "Testo" (Document), "Immagine" (Photo), "Informazioni"
    (Info: gli altri file e le unità). Largo quanto il nome di vista più largo, come il controllo
    della vista della lista (`barViewW`): per una cartella i contatori non si spostano cambiando
    vista e con l'anteprima in basso sono sotto quelli della barra di stato. Un nome più largo
    ("Immagine", "Informazioni") allarga solo il suo blocco. Prima, dopo la barretta, i **dati** in
    `C_DIM`: per una cartella i contatori di cartelle e file con le icone, come la lista ("+"
    dopo i numeri se la lettura si è fermata prima del fondo); per un testo codifica · righe ·
    dimensione; per un'immagine larghezza × altezza · dimensione · formato. Una cartella ha a
    sinistra anche il campo del filtro (sotto). Informazioni non ha
    dati (sono già nelle righe), e senza dati non c'è la barretta. Il totale di una cartella non
    c'è: sta nella colonna Dimensione e nel tooltip;
  - **immagine**: centrata nello spazio, 1:1 (la decodifica la riduce già alla misura), mai
    ingrandita; nessuna cornice, nessuna scacchiera dietro la trasparenza;
  - **testo**: carattere dell'anteprima (sezione 4), `C_TEXT`, a capo sulle parole, interlinea
    `LINE_GAP`; tabulazioni ogni 4 spazi, caratteri di controllo come spazi; "File vuoto" in
    `C_DIM`. Si seleziona (sezione 8): fondo `C_SEL_TEXT` per tutta l'altezza della riga
    (interlinea compresa, così le righe selezionate si toccano) con la tastiera nell'anteprima,
    `C_SEL` senza, come una voce selezionata della lista che non ha la tastiera; una selezione
    che continua oltre la fine di una riga prende anche il suo a capo, largo uno spazio. Cambiando
    voce la selezione si perde; lo stesso file riletto (un log che cresce) la tiene;
  - **testo formattato** (JSON e JSONC, XML; con l'opzione "Anteprima formattata", accesa
    all'inizio; `anteprima_formattata`):
    - **colori della sintassi**: chiave `C_SYN_KEY`, stringa `C_SYN_STRING`, numero
      `C_SYN_NUMBER`, true/false/null `C_SYN_LITERAL`, punteggiatura e commenti `C_DIM`, una
      parola che non è JSON `C_TEXT`. Un file non valido o tagliato a 256 KB si colora fin dove si
      capisce; un `.txt` con dentro un JSON resta testo semplice (decide l'estensione);
    - **XML**, con gli stessi colori, come gli editor: nome di un tag (anche di `<?xml …?>` e
      `<!DOCTYPE …>`) `C_SYN_LITERAL`, nome di un attributo `C_SYN_KEY`, valore `C_SYN_STRING`,
      entità (`&amp;`, `&#169;`) `C_SYN_NUMBER`, testo tra i tag e contenuto di un CDATA
      `C_TEXT`, i segni `< > / = ?`, `<![CDATA[ ]]>` e i commenti `C_DIM`. Nel tema chiaro tag e
      attributi sono due blu vicini, ma si distinguono. Le estensioni (`kXmlExt`): `.xml .xaml
      .svg .config .manifest .csproj .vcxproj .vbproj .fsproj .props .targets .filters .resx
      .nuspec .natvis .xsd .xsl .xslt .plist .xlf`; anche qui decide l'estensione (un `.txt` con
      dentro un XML resta semplice, un `.config` che non è XML resta testo);
    - **nodi richiudibili**: un oggetto o un array che va a capo, o un elemento XML con il tag che
      chiude su un'altra riga, ha a sinistra della riga che lo apre un **quadratino con −
      (aperto) o + (chiuso)**, in una colonna larga `NODE_BOX` + `GAP_M` che sposta tutto il
      testo. Senza nodi (un JSON su una riga) la colonna non c'è;
      - lato `NODE_BOX` (9) reso dispari, bordo 1 px `C_FAINT`, segno 1 px `C_DIM` a `GAP_XS` dal
        bordo; solo nella prima riga visiva della riga;
      - è un'**eccezione per gli alberi di testo**, perché il segno dice cosa fa il clic: gruppi e
        barra laterale restano con ˅/›;
    - un nodo chiuso è una riga sola, che non va a capo: il testo fino alla parentesi che apre,
      " … N voci " in `C_DIM` (1 voce, N voci: le chiavi di un oggetto, i valori di un array), il
      testo dalla parentesi che chiude alla fine della sua riga: `"scripts": { … 4 voci },`;
      - se la riga non ci sta nel pannello, il testo prima della parentesi che apre si taglia con
        "…" (`"scrip…{ … 4 voci },`): "{ … N voci }" e la parentesi che chiude (nell'XML il tag che
        chiude) restano sempre dentro, e si cliccano;
      - nell'XML un tag che chiude più largo del pannello si taglia anch'esso con "…" e divide lo
        spazio con quello che apre (`<Elemen…> … 2 voci </Elemen…`): metà ciascuno
        (`XML_CLOSE_SHARE`), o il più corto intero;
    - nell'XML il nodo chiuso ha il testo fino al `>` del tag che apre (fino alla fine della sua
      prima riga, se il tag va a capo) e dal tag che chiude:
      `<PropertyGroup> … 2 voci </PropertyGroup>`. Le voci sono gli elementi figli e i pezzi di
      testo non vuoti (i commenti no, come nel JSONC), così un elemento con solo testo su più righe
      dice "… 1 voce". Un elemento che si chiude da solo (`<path … />`) non è un nodo, anche su
      più righe;
    - **clic sul quadratino** (tutta la colonna, alta quanto la riga) o su "… N voci" di un nodo
      chiuso: si chiude o si apre; il resto della riga si seleziona come il testo. Sotto il mouse,
      in dissolvenza (§6), fondo `C_HOVER` sulla riga da bordo a bordo, quadratino `C_DIM`, segno
      `C_TEXT`, manina. Come sull'intestazione di un gruppo: il secondo clic di un doppio clic non
      fa niente, niente tastiera, tooltip con "Oggetto", "Array" o "Elemento", le voci e "Clic:
      chiudi l'oggetto" (o apri, o l'array, o l'elemento);
    - scorrimento, a capo e barra di scorrimento saltano le righe dei nodi chiusi; la riga in cima
      resta dov'è. Passando a un altro file e tornando si riapre tutto; lo stesso file riletto
      tiene chiusi i nodi che cominciano nella stessa riga;
    - la selezione attraversa un nodo chiuso: si copia anche il testo nascosto, com'è nel file;
  - **Markdown letto** (`.md`, `.markdown`; con la stessa opzione "Anteprima formattata", spenta
    è testo semplice): letto e non sorgente colorato, perché un `.md` si apre per leggerlo. È la
    seconda eccezione alla sezione 4, dopo il carattere a spaziatura fissa: titoli più grandi e
    grassetto sono contenuto del file, non interfaccia.
    - **caratteri**: il testo nel carattere dell'interfaccia (Segoe UI, o quello scelto), alla sua
      dimensione, `C_TEXT`; il grassetto (`**`, `__`) e i titoli in Semibold, come i titoli di
      Windows 11; il corsivo (`*`, `_`) in corsivo; grassetto e corsivo insieme in Semibold
      corsivo;
      - titolo di livello 1 a `MD_H1` (1,5) volte il testo, di livello 2 a `MD_H2` (1,25), dal 3 al
        6 alla misura del testo. Codice nel carattere dell'anteprima (sezione 4);
      - ogni carattere si crea la prima volta che serve e si libera quando l'anteprima passa ad
        altro;
      - tabulazioni e caratteri di controllo sono spazi: nel codice come nel testo semplice, negli
        altri caratteri uno spazio solo (Segoe UI ha un glifo per 0x0C e un riquadro per gli altri);
    - **i segni non si vedono**: `#`, `**`, `_`, `` ` ``, `>`, `[ ](url)`, `\` davanti a un
      segno. Le righe di un paragrafo si uniscono e vanno a capo sulle parole alla larghezza del
      pannello (un a capo da solo nel file è uno spazio); due spazi o `\` alla fine della riga
      vanno a capo;
    - **spazi tra i blocchi**: `GAP_M` tra due blocchi (paragrafi, elenchi, citazioni, codice);
      `GAP_L` sopra un titolo, tranne in cima; interlinea `LINE_GAP` dentro un blocco, come il
      testo; le voci di un elenco senza spazio tra loro;
    - **elenchi**: il segno (• al primo livello, ◦ al secondo, ▪ dal terzo; il numero con il punto
      per quelli numerati) in `C_DIM`, allineato a destra in una colonna larga `MD_INDENT` (24),
      a `GAP_S` dal testo; ogni livello rientra di `MD_INDENT`. Le voci da spuntare (`- [ ]`,
      `- [x]`) restano testo (proposta per dopo);
    - **citazioni** (`>`): una barra larga `EDGE` in `C_FAINT`, a pillola, alta quanto il blocco;
      il testo a `GAP_L` dalla barra, in `C_DIM`. Una citazione dentro una citazione rientra di
      nuovo;
    - **codice**: in linea (`` `x` ``) nel carattere dell'anteprima su un fondo `C_CODE` (scuro
      come `C_BAR`, chiaro `#EEEEEE`) con angoli `R_S` e `GAP_XS` di margine a sinistra e a
      destra; un blocco (` ``` ` o rientro di 4 spazi) su un fondo `C_CODE` largo tutto il
      pannello, angoli `R_S`, `GAP_M` di margine dentro, a capo sulle parole come il testo
      semplice, senza colori della sintassi. L'intestazione YAML in cima (`---`) si vede come nel
      file, nel carattere dell'anteprima e senza fondo;
    - **tabelle** (quelle di GitHub: `| a | b |` con la riga `| --- |` sotto), con la griglia di
      GitHub, perché chi apre un README se lo aspetta come lo vede lì:
      - **griglia**: un bordo di 1 px `C_LINE` intorno a ogni cella, angoli vivi; le righe del
        corpo alterne (la seconda, la quarta…) su un fondo `C_CODE`; l'intestazione senza fondo,
        in Semibold. Ogni cella ha `GAP_M` di margine a sinistra e a destra e `GAP_S` sopra e
        sotto. La tabella è larga quanto il suo testo, non quanto il pannello, e rientra con
        elenchi e citazioni come gli altri blocchi;
      - **celle**: il testo nel carattere dell'interfaccia, con gli stili in linea (grassetto,
        corsivo, codice, link); `\|` è una barra, anche nel codice. L'allineamento della colonna
        viene dalla riga `| --- |` (`:---` a sinistra, `:---:` al centro, `---:` a destra); se non
        c'è, il corpo è a sinistra e l'intestazione al centro. In verticale il testo è a metà della
        riga; le righe di testo sono alte uguali in tutta la tabella, così in una riga le celle
        hanno la stessa linea di base;
      - **più larga del pannello**: prima le colonne si stringono, di più quelle col testo più
        lungo e mai sotto la parola più lunga, e il testo va a capo sulle parole nella cella;
        quando neanche le parole più lunghe ci stanno, ogni colonna resta alla sua parola più
        lunga e la tabella scorre di lato: le parole non si spezzano;
      - **scorrimento di lato**: la tabella si sposta dentro la parte che si vede, dal suo
        rientro al bordo destro del testo, e lì è tagliata (non passa sotto il segno di un elenco
        o la barra di una citazione). Si scorre con la rotellina orizzontale, con
        Maiusc+rotellina (in giù verso destra) e con la barra; la rotellina senza Maiusc resta
        verticale. Uno scatto sposta `WHEEL_LINES` righe di testo, come in verticale. Ogni
        tabella ha il suo scorrimento, da 0: si azzera cambiando file e resta, entro il massimo
        nuovo, a un cambio di larghezza;
        - **barra**: solo il cursore, `C_SCROLL`, spesso `EDGE` come la barra verticale
          dell'anteprima, perché le due barre dello stesso pannello siano uguali; `GAP_S` sotto
          la griglia, sul binario largo quanto la parte che si vede. Si vede **solo col mouse
          sopra la tabella** (dissolvenza dell'hover), perché a riposo la pagina resta pulita; lo
          spazio sotto la tabella (`GAP_S` + `EDGE`) c'è anche quando non si vede, se no la barra
          coprirebbe l'ultima riga. Si prende in una striscia alta `SCROLL_W` (fino a `GAP_S`
          sotto la barra): sul cursore lo si trascina, sul binario il cursore salta lì e si
          trascina da lì, come la barra di Elenco; un doppio clic lì conta come un clic;
        - **ombra al bordo** dove la tabella continua, a sinistra e a destra: `C_BG` sempre più
          fitto verso il bordo, largo `GAP_L`, sopra il testo tagliato; più leggera quanto meno
          resta da scorrere, sparisce arrivati in fondo: la barra si vede solo col mouse sopra, e
          l'ombra dice anche senza mouse che di lato c'è altro;
        - **selezione trascinata oltre il bordo** sinistro (prima del rientro) o destro della
          tabella in cui si seleziona: la tabella scorre, più veloce quanto più il mouse è
          lontano, come il testo in verticale; intanto si vede la sua barra.
          Il mouse prende solo quello che si vede: oltre i bordi della parte visibile il punto è
          al bordo;
      - **come le legge GitHub**: le celle che mancano in una riga sono vuote, quelle in più non
        si vedono; una riga senza `|` è una riga con una cella; la tabella finisce a una riga
        vuota o dove comincia un altro blocco; se le celle dell'intestazione non sono quante quelle
        della riga `| --- |`, non è una tabella (resta un paragrafo);
      - **selezione**: si seleziona il testo delle celle, riga di testo per riga di testo, come
        nel resto; il doppio clic resta nella cella, il triplo prende la riga della tabella. Ctrl+C
        mette una tabulazione tra due celle e un a capo tra due righe: incollata in un foglio di
        calcolo, ogni cella va nella sua. Tabulazione e a capo non hanno un segno selezionato (lì
        c'è il bordo);
    - **link** (`[testo](url)`, `<https://…>` e gli indirizzi scritti per intero): il testo in
      `C_ACCENT`, l'indirizzo non si vede. Il clic e il tooltip con l'indirizzo sono per dopo;
    - **immagini** (`![testo](file)`): il testo alternativo in `C_DIM` (il nome del file se è
      vuoto); l'immagine non si mostra;
    - **barrato** (`~~`): il testo in `C_DIM` con una linea di 1 px a metà dell'altezza delle
      minuscole; **linea** (`---`, `***` da soli): 1 px `C_LINE` largo tutto il pannello, a metà
      di una riga;
    - l'HTML dentro il Markdown resta testo, com'è nel file;
    - **scorrimento**: le righe hanno altezze diverse, quindi lo scorrimento è in pixel: uno scatto
      della rotellina sposta `WHEEL_LINES` righe di testo normale; la barra di scorrimento misura i
      pixel;
    - **selezione**: si seleziona quello che si vede, come il testo semplice (stessi colori, doppio
      e triplo clic sulla parola e sul paragrafo); Ctrl+C copia **il testo che si vede**, senza i
      segni nascosti (le righe di un paragrafo unite, un a capo tra i blocchi): è l'eccezione alla
      copia uguale al file degli altri testi. Nella copia l'a capo è quello di Windows (CR LF):
      - il fondo copre il testo selezionato per tutta l'altezza della riga; dentro un blocco le
        righe selezionate si toccano (interlinea compresa), tra due blocchi resta lo spazio; sopra
        il fondo di un codice in linea c'è la selezione;
      - un a capo vero selezionato (fine di un blocco, a capo forzato, riga del codice) è largo
        uno spazio dopo la fine della riga, anche su una riga vuota o una linea: è l'a capo che si
        copia (nelle tabelle no: sopra);
      - pallini, numeri delle voci e barre delle citazioni non si selezionano e non si copiano;
      - il mouse non si ferma sui segni nascosti, e il **doppio clic** li attraversa: in
        `un**bel**lo` prende "unbello", come si vede;
      - il **triplo clic** prende il testo fino agli a capo veri, col suo a capo: un paragrafo
        intero anche se a schermo occupa più righe; nel codice, nelle tabelle e dopo un a capo
        forzato (due spazi o `\`) la riga. È la regola del testo semplice (la riga del file)
        applicata a quello che si vede.
  - **cartella**: è una **seconda lista**, la stessa della finestra (`ListPane` in un
    `PaneScope`, `drawListItems`), con le righe allineate a quelle della lista sotto
    l'intestazione. Non si scende nelle sue sottocartelle, ma sulle voci si agisce come nella
    lista:
    - **vista** del pannello, una per tutte le cartelle che mostra (`anteprima_vista`): Dettagli
      (a destra icona, nome, dimensione in `C_DIM`: niente Data né Destinazione, il pannello è
      stretto; in basso, largo quanto la lista, anche Data, con le larghezze e le regole di
      restringimento delle colonne della lista; la Destinazione dei collegamenti resta della
      lista), Elenco, Icone con le miniature, come le viste della lista. Si sceglie dal suo
      controllo nella banda, con Ctrl+rotellina sopra il pannello e, con la tastiera
      nell'anteprima, con le scorciatoie delle viste;
    - hover, selezione (clic, Ctrl, Shift, rettangolo), tooltip, menu col tasto destro (delle
      voci e dello sfondo: Incolla, Nuova cartella e Nuovo file valgono per la cartella mostrata),
      trascinamento verso fuori e rilascio sopra (su una sua sottocartella o nella cartella
      mostrata), rinomina nella cella: come nella lista;
    - **doppio clic** (e Invio): un file si apre; una cartella (o uno zip) **in una nuova scheda
      in background**, come col clic centrale. Nell'anteprima non si scende e la lista non si
      sposta: una navigazione dentro l'anteprima vorrebbe una sua barra del percorso;
    - **tastiera**: un clic nel pannello (o Tab) gli dà la tastiera; la riprende la lista con un
      clic nella lista, con Tab o con Esc (che prima toglie la selezione). Il **cursore** (pillola
      e contorno) si vede solo nella lista che ha la tastiera; la selezione resta in tutte e due.
      Con la tastiera nell'anteprima agiscono lì frecce, PagSu/PagGiù, Home/Fine, Invio, Canc,
      Ctrl+A/C/X/V, F2, F5, Alt+Invio e il menu; restano della finestra schede, cronologia, Vai a,
      pannelli, annulla e ripeti. Le lettere scrivono nel **filtro dell'anteprima**;
    - **filtro**: a sinistra nella banda in fondo, lo stesso campo della barra di stato della lista
      (`drawBarFilter`, stesse misure: largo `FILTER_W`, al massimo `FILTER_MAX` del pannello, mai
      sopra i contatori, nascosto sotto `FILTER_MIN`), con "Filtra N elementi…", la
      sottolineatura `C_ACCENT` e la × quando è attivo. È dell'anteprima: si scrive con la tastiera
      nell'anteprima (un clic nel campo gliela dà), filtra solo le sue voci e i suoi contatori,
      resta quando la stessa cartella si rilegge e si toglie quando l'anteprima passa a un'altra
      voce. Esc e Backspace come nella lista;
    - si rilegge da sola quando la cartella cambia (operazioni fatte lì o da fuori, sulle unità
      locali; in rete solo dopo le operazioni di [z]f e della shell fatte da [z]f, e con F5),
      tenendo selezione, cursore e scorrimento; dopo Annulla o Ripeti il cursore va sull'elemento
      tornato, e dopo una copia nella stessa cartella ("nome (2)") sulla copia, come nella lista;
    - scorre con la rotellina come la lista (scorrimento morbido) e ha la sua barra di
      scorrimento; voci ritagliate al corpo del pannello;
  - **altri file, unità**: icona grande della shell (`PREVIEW_ICON`, 96, mai ingrandita) centrata
    in alto, poi le righe del tooltip (etichetta `C_DIM`, valore `C_TEXT`, note `C_DIM`);
  - il testo scorre con la rotellina sopra il pannello (tre righe a scatto, senza animazione,
    come i menu che scorrono) e mostra la barra `EDGE` di `drawPanelScroll`;
  - **cambio di voce senza animazione**: con le frecce sarebbe solo rumore. Il contenuto
    precedente resta finché arriva il nuovo; se tarda più di `LOADING_AFTER` si vedono il nome e
    "caricamento…" in `C_DIM` (come "File vuoto" e gli errori);
  - **larghezza**: predefinita `PREVIEW_W` (360), minima `PREVIEW_MIN` (220), al massimo
    `PREVIEW_MAX` (metà) della finestra. Il bordo con la lista si afferra come quelli delle
    colonne (fascia `COL_GRIP` verso il pannello, `GAP_XS` verso la lista per non prendere la
    barra di scorrimento): cursore ↔, separatore in `C_SEL_EDGE` mentre lo si trascina, Esc torna
    a prima, doppio clic torna a `PREVIEW_W`; si salva al rilascio (`anteprima_larghezza`);
  - **altezza** (in basso), con una misura sua, così ognuna delle due posizioni ritrova la sua:
    predefinita `PREVIEW_H` (280), minima `PREVIEW_HMIN` (140), al massimo `PREVIEW_MAX` della
    finestra e quanto lascia alla lista l'intestazione con `PREVIEW_LIST_ROWS` (4) righe e le
    barre; sotto il minimo sparisce come a destra (avviso "troppo bassa"). Il bordo si afferra
    allo stesso modo (fascia `COL_GRIP` verso il pannello, `GAP_XS` verso la barra di stato),
    cursore ↕, stesso Esc e doppio clic (`PREVIEW_H`); si salva al rilascio (`anteprima_altezza`);
  - **finestra stretta**: il pannello tiene la larghezza scelta e cedono le colonne (prima
    Destinazione, poi Data e Dimensione, come sopra); il pannello si stringe solo quando le colonne
    sono tutte al minimo, e sotto `PREVIEW_MIN` sparisce, ma resta aperto e torna quando c'è
    spazio. Aprendolo senza spazio: avviso. Se il pannello cedesse per primo, ogni colonna
    stretta col mouse lo allargherebbe, e allargare una colonna sarebbe impossibile.
- **Barra laterale:**
  - la sezione "Preferiti" ha il titolo in `C_DIM` (`C_TEXT` sotto il mouse) e una freccia ˅/› a destra; clic sul titolo: la sezione si chiude o si apre (ricordato);
    le voci stanno sotto il titolo rientrate di `SIDE_INDENT`, come le unità sotto Questo PC (lo
    sfondo di hover e selezione resta largo quanto la barra);
  - **preferiti col mouse**: il clic vale al rilascio, così una voce si trascina tra le altre
    (oltre la soglia di trascinamento di Windows): linea d'inserimento `C_SEL_EDGE` alta `EDGE`,
    la stessa di quando si rilasciano cartelle da fuori; Esc annulla. Cambia solo l'ordine, mai la
    cartella vera;
    - sotto il mouse la voce ha a destra, nella colonna delle frecce dei titoli, un cestino
      (`C_DIM`, `C_TEXT` sopra di esso con il fondo `C_HOVER_STRONG` e il cursore a manina, in
      dissolvenza con l'hover; il fondo ha la sua, anche passando dalla voce al cestino; lo stesso
      il fondo del glifo "unità scollegata" sotto il mouse);
    - **conferma sul posto, niente dialoghi**: il primo clic lo fa diventare `C_ERR` con "Togli?"
      accanto; il secondo toglie la voce (avviso "Tolta dai preferiti"); uscendo dalla voce o con
      Esc la conferma si annulla;
  - voci con icona e nome; le unità hanno lo spazio libero a destra in `C_DIM` e la barra d'uso
    sotto; un nome che non ci sta perde le lettere prima di " (C:)" (sezione 4);
  - **file tra i preferiti**: "Aggiungi ai preferiti" anche nel menu di un file della lista (non
    dentro uno zip né in Questo PC), o trascinandolo tra i preferiti; avvisi al maschile ("Aggiunto
    ai preferiti", "Tolto dai preferiti"). La voce ha l'icona del file com'è nella lista e il nome
    del file con l'estensione;
    - clic: lo apre con la sua app, come il doppio clic nella lista; clic centrale o Ctrl+clic: la
      cartella che lo contiene in una nuova scheda in background, con il file selezionato ("nuova
      scheda" vuol dire la stessa cosa ovunque);
    - menu: Apri, **Apri percorso file** (la stessa cartella nella scheda attuale, come per un
      collegamento), Sposta su e giù, Togli dai preferiti; niente "Apri in nuova scheda". Tooltip:
      il percorso e "Clic: apri · clic centrale: la sua cartella in nuova scheda";
    - un file che non c'è più dà l'avviso come una cartella ("Percorso non trovato: …"); su una rete
      spenta lo dice il glifo. Mentre il clic aspetta, nella colonna del glifo c'è l'anello, con o
      senza glifo (la rete appena caduta non l'ha ancora), dopo `LOADING_AFTER` come "caricamento…"
      di una cartella, così un file che si apre subito non lampeggia;
    - un file diventato cartella si corregge e si apre come cartella; se intanto si è andati altrove
      si resta lì e l'avviso lo dice ("Il preferito … ora è una cartella: si apre con un altro
      clic");
    - trascinando sui preferiti, ciò che non si aggiunge (sparito, rete) lo dice l'avviso d'errore
      col primo scartato, il motivo e quanti altri ("Impossibile aggiungere ai preferiti note.txt:
      percorso non trovato (codice 2) (e altri 2)"; con una parte aggiunta "Aggiunta ai preferiti;
      resta fuori …"; un errore senza un testo suo, "non si legge" col codice);
    - un preferito nascosto (file o cartella) ha l'icona attenuata come nella lista;
    - uno zip si apre come una cartella (clic, nuova scheda, "Vai a"), ma è un file per l'icona, gli
      avvisi al maschile (anche con Ctrl+D a zip aperto) e i file trascinati, che non riceve; "Vai
      a" non elenca i preferiti-file. I file trascinati da uno zip aperto in [z]f (copie temporanee)
      non si rilasciano tra i preferiti;
  - dopo i preferiti, a `GAP_L`, "Questo PC" (icona della shell) come nodo dell'albero, con le
    unità sotto rientrate di `SIDE_INDENT`. Ha a destra la
    freccia ˅/› dei titoli (`C_FAINT`, `C_DIM` sotto il mouse): clic sulla freccia, il ramo delle
    unità si chiude o si apre (ricordato); clic sul resto della voce, ci va. È evidenziata quando
    è aperta; a ramo chiuso porta la pillola `C_SEL_EDGE_PARENT` se la cartella aperta è su
    un'unità. Non riceve file trascinati. Menu (anche col tasto destro sulla freccia): Apri, Apri
    in nuova scheda, Connetti unità di rete…, Aggiungi percorso di rete…, Proprietà;
  - preferiti vuoti: una riga con la scorciatoia che li aggiunge, in `C_DIM`;
  - unità di rete: il nome della condivisione, come in Windows ("Condivisione (G:)", o quello dato
    dall'utente), non l'etichetta del disco sul server; `\\server\condivisione` nel tooltip
    ("Percorso di rete"). Nel loro menu, prima di Proprietà, "Disconnetti";
  - unità di rete e ottiche, percorsi di rete e preferiti su di loro arrivano dopo le voci locali,
    una alla volta: intanto hanno il nome generico ("Unità di rete (G:)", senza spazio né barra
    d'uso) o quello della lettura precedente. Niente "caricamento…": la voce c'è già e si completa;
  - **voci non raggiungibili**: un'unità o un percorso di rete che non si apre (server spento,
    credenziali rifiutate), un preferito lì sopra o su una lettera che non c'è più hanno nella
    colonna delle frecce dei titoli il glifo "unità scollegata" (`IC_OFFLINE`, DisconnectDrive) in
    `C_ERR`, al posto dello spazio libero e della barra d'uso;
    - in un preferito sotto il mouse il glifo resta fermo e il cestino entra alla sua sinistra, a
      `GAP_M`, con la stessa dissolvenza (il nome si accorcia di una colonna in più): si vedono
      tutti e due, e niente si sposta sotto il mouse, così il clic arrivato sul glifo apre il suo
      menu anche mentre il cestino entra;
    - il posto del cestino si decide quando il mouse entra nella voce: se il glifo, o l'anello di
      un preferito-file che si apre, arriva dopo, va lui alla sinistra del cestino (e di "Togli?",
      che resta accanto al cestino), e torna nella colonna quando il cestino è uscito;
    - il tooltip della voce ha in testa "Stato" col motivo ("scollegato: il server non risponde",
      "non raggiungibile: il server non accetta le credenziali", "non raggiungibile: condivisione
      non trovata", "scollegato: l'unità Q: non c'è") e in fondo "Clic: riprova";
    - aprendo la voce (o una cartella lì dentro) senza riuscirci, nessun avviso: lo dice la voce.
      L'avviso resta se la voce non si vede (barra nascosta, sezione chiusa, riga fuori dalla parte
      scorsa della barra) o se l'errore riguarda solo quella cartella ("Percorso non trovato" su G:
      si dice anche se G: ha il glifo; non su una lettera che non c'è, dove ogni errore viene da
      lì);
    - una cartella che si apre toglie il glifo dalle voci che la contengono e dai preferiti sulla
      stessa unità o condivisione. Se la rete cade con una cartella lì dentro aperta, la rilettura
      che non riesce lascia la lista com'è (la cartella non è sparita) e lo dice la voce; F5
      riprova;
  - **il glifo si clicca**: cursore a manina e, sotto il mouse, il fondo `C_HOVER_STRONG` del
    cestino; tooltip "Ricollega o togli" con lo stato e "Clic: scegli". Il doppio clic sul glifo
    conta come un clic;
    - il clic apre sotto il glifo (se sotto non ci sta, sopra la riga: mai sul glifo, dove cadrebbe
      il secondo clic di un doppio clic) un menu: "Ricollega…" (non per una lettera che non c'è) e
      il "togli" della voce, lo stesso del menu col tasto destro e del titolo del tooltip quando non
      c'è niente da ricollegare (`sideRemove`): "Togli dai preferiti", "Disconnetti" (unità di
      rete), "Elimina percorso di rete";
    - "Elimina percorso di rete" lo mette nel Cestino e si annulla con Ctrl+Z (avviso "Percorso di
      rete nel Cestino"); se il Cestino non c'è, la shell chiede se eliminarlo per sempre e l'avviso
      è "Percorso di rete eliminato definitivamente": la parola dice da sola che Ctrl+Z non lo
      rimette. Ctrl+Z e Ctrl+Y di un percorso di rete aggiornano subito la barra;
    - "Ricollega…" è anche nel menu col tasto destro della voce. Mentre un'operazione di rete è in
      corso (ricollega, connetti, disconnetti) "Ricollega…", "Connetti unità di rete…" e
      "Disconnetti" sono spente;
    - mentre ricollega, al posto del glifo l'anello di `drawSpinner` (almeno un giro; senza
      animazioni, solo finché lavora); se Windows chiede le credenziali è la sua finestra;
    - riuscito, il glifo sparisce subito e la voce si apre se la scheda è ancora nella cartella in
      cui era al clic, altrimenti si resta lì e l'avviso dice "Unità G: ricollegata" o "Condivisione
      `\\server\condivisione` ricollegata" ("Avvisi": l'esito di un lavoro non porta via); un
      preferito-file invece si apre con la sua app anche se intanto si è andati altrove (un'app non
      porta via dalla cartella);
    - fallito, l'avviso con il motivo e la condivisione (è un'azione chiesta: si dice anche se la
      voce mostra già il glifo); annullato nella finestra di Windows, niente;
    - un menu della barra agisce sulla voce per cui si è aperto anche se intanto la barra è stata
      riletta (una lettera in più sposta le altre); se la voce non c'è più, l'avviso "La voce non è
      più nella barra laterale";
  - **percorsi di rete** di Windows (una condivisione senza lettera, da "Aggiungi un percorso di
    rete"): dopo le unità, sotto Questo PC. Icona di cartella (quella di Windows, senza chiederla
    alla rete), il nome dato in Windows, spazio libero e barra d'uso
    come le unità quando arrivano; la pillola come le unità, sulla voce che contiene la cartella
    aperta. Tooltip: Tipo "Percorso di rete", `\\server\condivisione`, spazio. Menu: Apri, Apri in
    nuova scheda, Elimina percorso di rete, Proprietà. In "Questo PC" nella lista hanno il tipo
    "Percorso di rete";
  - arriva in fondo alla finestra, con il bordo `C_LINE` per tutta l'altezza, e resta tutta per
    le sue voci;
  - **larghezza**: predefinita `SIDE_W` (210), minima `SIDE_MIN` (150), al massimo `SIDE_MAX`
    della finestra. Il bordo si afferra come quello dell'anteprima e delle colonne (fascia
    `COL_GRIP` per lato, per tutta l'altezza): cursore ↔, bordo in `C_SEL_EDGE` mentre lo si
    trascina, Esc torna a prima, doppio clic torna a `SIDE_W`; si salva al rilascio
    (`barra_laterale_larghezza`). Una barra più larga toglie spazio prima all'anteprima.
- **Barra di stato** (sotto la lista, tra barra laterale e anteprima, o sopra l'anteprima in basso):
  - a sinistra, a `GAP_S` dall'inizio della lista, il **campo del filtro**: largo `FILTER_W` (al
    massimo `FILTER_MAX` della barra), ma mai sopra i contatori, a `GAP_L` da loro; con la lista
    tanto stretta da lasciargli meno di `FILTER_MIN` (2) altezze del campo non si disegna (il filtro si scrive
    lo stesso). Fondo `C_INPUT`; l'imbuto sta nella colonna
    delle icone della lista e il testo in quella dei nomi (`A.iconX`, `A.nameX`); vuoto mostra
    "Filtra N elementi…" in `C_FAINT`, con N le voci della vista, il punto delle migliaia, "+" se
    la cartella è letta in parte (anteprima) e il singolare per una ("Filtra 1 elemento…"); in una
    cartella vuota niente suggerimento; attivo ha la sottolineatura `C_ACCENT` e la × per
    toglierlo. Si scrive in qualsiasi punto della lista;
  - all'estremo destro, prima del bordo dell'anteprima, il **controllo della vista**: icona della vista (BulletedList, List,
    ViewAll) in `C_FAINT` e nome ("Dettagli", "Elenco", "Icone") in `C_DIM`, largo sempre
    quanto il nome di vista più largo (`barViewW`, come nella banda dell'anteprima): cambiando
    vista non si sposta niente, il nome finisce dove finiscono le colonne e con l'anteprima in
    basso le parti delle due barre stanno una sopra l'altra. Sotto il mouse, e finché
    il suo menu è aperto, fondo `C_HOVER` arrotondato `R_S` come i pulsanti della riga del
    percorso. Clic: menu delle viste, sopra il controllo e allineato al suo bordo destro (Icone
    grandi, medie, piccole, Elenco, Dettagli con le scorciatoie: dalla più grande alla più
    piccola, così Dettagli è accanto al controllo; la vista attuale col segno di spunta). La rotellina sopra il controllo cambia lo zoom come Ctrl+rotellina. Nessuna
    percentuale: lo zoom si vede dalla lista;
  - prima, a `GAP_M`, una barretta verticale 1 px `C_LINE` alta quanto il campo del filtro meno
    `GAP_XS` per parte; poi, a `GAP_L`, i contatori di cartelle e file (con le icone, della vista:
    rispettano il filtro) e, prima, la selezione in `C_ACCENT` ("3 selezionati  12 KB   ·   ");
  - dopo il filtro, a `GAP_L`, avvisi e "caricamento…", che finiscono in "…" a `GAP_L` dalla
    parte destra.
- **Barra dei tempi** (opzione "Barra dei tempi", `barra_tempi`, spenta di solito): sopra la barra
  di stato, alta una riga, stessa larghezza; i tempi misurati in `C_DIM` da `PAD_X`, con il
  tooltip che li spiega. Accesa, la lista si accorcia di una riga; l'anteprima no.
- **Avvisi** (`notice`): una riga a sinistra nella barra di stato.
  - informazione in `C_ACCENT` per 2,5 s, errore in `C_ERR` per 4 s;
  - ogni azione che non ha un effetto visibile immediato dà un avviso ("Percorso copiato", "Aggiunta ai preferiti");
  - **l'esito di un lavoro non porta via da dove si è andati nel frattempo:** un lavoro il cui esito
    apre una cartella (uno zip dentro uno zip estratto, una voce di rete ricollegata) la apre solo se
    si è ancora nella scheda e nella cartella da cui lo si è chiesto (`hereNow`, `stillAt`);
    altrimenti si resta dove si è. Chiesto mentre un'altra cartella si stava aprendo, si è ancora lì
    finché quella si sta aprendo, o se non si apre; non se si è aperta;
    - allo stesso modo la **copia nella stessa cartella** ("nome (2)", un nome che l'utente non ha
      scelto) porta il cursore sulla copia solo se intanto lì non si è cambiato cursore o selezione
      (`selMark`), e la cartella riaperta durante la copia (un clic sul suo preferito) conta come
      cursore cambiato: la copia non lo prende (il cursore è dell'utente, e dopo una navigazione una
      copia non lo porta via);
    - se la copia c'è ma un filtro o un gruppo chiuso la nasconde, un avviso col suo nome e il
      motivo ("Copia creata: note (6).txt, nascosta dal filtro", "…, in un gruppo chiuso"), anche
      quando il cursore non ci va perché nella stessa lista si è cambiata selezione: si sa sempre
      dov'è la copia. Una copia solo fuori dalla parte visibile della lista non ha avviso: si trova
      scorrendo;
  - **annulla e ripeti** danno sempre un avviso, perché possono agire in un'altra cartella: cosa
    e dove ("Annullato lo spostamento: 3 elementi di nuovo in Download", "Annullata la copia di
    a.txt: nel Cestino", "Ripetuta la rinomina: di nuovo foto.jpg"). Se qualcosa non si è potuto
    fare, è un errore che dice cosa e perché, con il primo motivo e "(e altri N)":
    "Annullato lo spostamento solo in parte (2 su 3): a.txt non esiste più", "Impossibile
    annullare la copia: e.txt è stato modificato dopo". Se il motivo può passare (file in uso,
    Annulla nella finestra della shell, permessi) gli elementi restano da annullare e l'avviso
    finisce con "; si può riprovare";
  - un avviso che spiega un cambio di cartella ("La cartella è stata eliminata o spostata") resta
    anche dopo l'arrivo della cartella nuova; gli altri spariscono quando si cambia cartella,
    tranne quelli arrivati mentre la cartella nuova si stava aprendo (l'esito di un lavoro partito
    prima: dicono qualcosa di nuovo, non della cartella che si lascia);
  - un incolla o un rilascio nell'anteprima di una cartella ha l'esito sotto gli occhi: niente "N
    elementi copiati in …", come nella lista principale; resta l'avviso della copia nascosta dal
    filtro.
- **Menu di elenco** (sottocartelle, livelli nascosti): stesso pannello del menu contestuale, con
  icona per voce; gli elementi nascosti in `C_FAINT`; l'elemento corrente già evidenziato. Se le
  voci non stanno nella finestra il menu scorre voce per voce (rotellina, frecce, PagSu/PagGiù),
  con una barra di scorrimento `EDGE` a destra. Lo stesso ogni menu, anche con i separatori (il
  menu di un file in una finestra bassa): lì il menu prende tutta l'altezza che ha, scorso non
  comincia mai con un separatore, e la barra si misura in pixel (il cursore è lungo sempre uguale).
- **Menu contestuale:**
  - pannello `C_MENU`; voci alte una riga, con l'etichetta a sinistra e la scorciatoia a destra in `C_DIM` (`C_DIM_SEL` sulla voce attiva);
  - separatori `C_LINE`; voce attiva `C_SEL`, in dissolvenza come l'hover (§5, `TAU_HOVER_*`), col
    mouse e con le frecce; anche in "Vai a" (`drawPanelItem`);
  - le voci che non si applicano a quel tipo di elemento non compaiono (Taglia su un'unità); quelle
    che si applicano ma ora non sono possibili restano, disattivate (Incolla senza file negli appunti);
  - si apre in un frame. Contiene solo le azioni essenziali; il menu completo della shell sta
    dietro "Altre opzioni…", sempre ultima voce dove esiste. Con l'opzione "Menu completo di
    Windows col tasto destro" (`menu_completo`) i ruoli si scambiano nella lista: il tasto destro
    apre il menu della shell, Shift+tasto destro il nostro; schede, barra laterale e percorso
    tengono sempre il nostro;
  - le azioni che tolgono qualcosa ("Sposta nel Cestino", "Togli dai preferiti", "Disconnetti",
    "Elimina percorso di rete") stanno in un gruppo loro, tra separatori, dopo tutte le altre
    nostre e prima di "Proprietà" e "Altre opzioni…": non si prendono per sbaglio al posto della
    voce accanto. L'interruttore "Aggiungi/Togli dai preferiti" del menu della lista resta al suo
    posto, per non far saltare la voce secondo lo stato;
  - "Nuova cartella" e "Nuovo file" ci sono sia sullo sfondo sia sulle voci (in un gruppo loro,
    prima di Rinomina): valgono sempre per la cartella mostrata, e in una cartella piena non serve
    cercare uno spazio vuoto. "Nuovo file" (Ctrl+Shift+F) crea "Nuovo file.txt", vuoto, e parte
    in rinomina con selezionato "Nuovo file", come Nuova cartella. Con quella rinomina aperta
    Ctrl+Shift+F e Ctrl+Shift+N vanno alla casella e non creano niente: la tastiera è della
    casella, e la seconda voce nascerebbe confermando un nome non scelto (Zyruel, 4/12/2026);
  - aperto dalla tastiera (tasto Menu) ha evidenziata la prima voce attiva, mai quella che il mouse
    aveva in un menu usato prima;
  - lo chiude Esc o un altro tasto, ma non Shift, Ctrl e Alt da soli: Shift tenuto al clic su una
    voce ("Sposta nel Cestino") non deve chiuderlo prima del clic;
  - **sul testo dell'anteprima** (tasto destro, anche con Shift, o tasto Menu con la tastiera nel
    testo, aperto sotto la prima riga): "Copia" (disattivata senza selezione) e "Seleziona tutto",
    come in ogni testo di Windows, con le scorciatoie Ctrl+C e Ctrl+A. Il tasto destro dà la
    tastiera all'anteprima e non tocca la selezione;
  - il menu completo della shell compare quando Windows l'ha costruito (200–450 ms): lo fa un
    thread suo e intanto l'interfaccia continua. Un clic o un tasto in quell'attesa lo annulla:
    l'utente è passato ad altro e un menu che compare dopo sarebbe una sorpresa;
  - Shift+Canc, Proprietà (di una o più voci, della cartella aperta, delle voci della barra
    laterale) e "Apri con…" passano dallo stesso thread: la finestra di Windows (conferma,
    Proprietà, Apri con) compare quando la shell è pronta (20.000 file: circa 3 s per la
    conferma; una condivisione lenta: quanto la rete) e l'interfaccia intanto continua. Un clic
    nell'attesa non la annulla: l'ha chiesta l'utente, ed è una finestra che aspetta. Se Windows
    non trova l'elemento la finestra non compare, e un avviso di errore dice cosa e perché
    ("Impossibile aprire le Proprietà di Condivisione (G:): percorso di rete non trovato (codice 53)");
  - **dialoghi Apri e Salva degli altri programmi** (`filedlg.cpp`, opzione `dialoghi`): non
    sono nostri e non si disegnano, ma entrano nella cartella aperta nell'ultima finestra di [z]f
    usata, appena si aprono e quando ci si torna dopo aver cambiato cartella in [z]f. Nessun avviso
    (è un'azione che si vede nel dialogo stesso); la scelta di una cartella non si tocca;
  - in "Questo PC": "Connetti unità di rete…" e "Aggiungi percorso di rete…" nel menu dello
    sfondo, "Disconnetti" su un'unità di rete. Il dialogo per connettere è quello di Windows (con
    la nostra finestra come proprietaria); dopo la connessione si apre l'unità. Anche la
    procedura per aggiungere un percorso di rete è quella di Windows, in una finestra a sé;
    quando la si chiude la barra laterale si rilegge e il percorso nuovo compare sotto Questo PC.
    I nomi delle due voci sono quelli di Windows;
  - **voci a spunta che non chiudono** (`MenuItem::keep`, il menu del filtro di una colonna): il
    clic, Invio o Spazio cambiano la spunta della voce e il menu resta aperto, con la voce ancora
    attiva, per sceglierne altre; lo chiudono Esc, un altro tasto (non un modificatore da solo) o il clic fuori. Il doppio clic
    sulla voce conta come due clic. Si usano solo dove si sceglie più di un valore insieme; le scelte
    singole (vista, posizione dell'anteprima, colonne da mostrare) chiudono il menu come sempre;
  - **annulla e ripeti:** la voce dice cosa annulla ("Annulla spostamento", "Annulla nuova
    cartella"); senza niente da annullare è "Annulla", disattivata. Nel menu dello sfondo stanno
    subito dopo Incolla: "Annulla …" sempre, "Ripeti …" solo quando c'è.
- **Tooltip:**
  - pannello `C_MENU`: titolo in `C_TEXT`, se serve su più righe; poi coppie etichetta (`C_DIM`) / valore (`C_TEXT`); le note senza etichetta in `C_DIM`;
  - larghezza massima `TIP_MAX_W` (520).
- **Casella di testo:** fondo `C_INPUT`, selezione `C_SEL_TEXT`, margine interno `FIELD_PAD` (6).
  Una sola implementazione (`TextField`) per rinomina, ricerca delle opzioni, "Vai a" e
  ogni campo futuro. Il suggerimento a casella vuota è in `C_FAINT`, `GAP_S` dopo il cursore.
  Col mouse come le caselle di Windows: sopra il cursore per scrivere (`IDC_IBEAM`); il clic mette
  il cursore tra le due lettere più vicine (con Maiusc allunga la selezione), trascinando si
  seleziona, il doppio clic seleziona la parola (tra i separatori di Ctrl+frecce). La tastiera
  resta a chi l'aveva.
- **Barra di scorrimento:** solo il cursore, `C_SCROLL`, largo `SCROLL_W` (10) con margine; alto
  almeno `THUMB_MIN` (24).
- **Pannello delle opzioni** (⚙ · Ctrl+,): pannello sovrapposto
  centrato, con il resto della finestra attenuato da `C_SHADOW`.
  - barra del titolo con ×; sezioni col titolo in `C_DIM`, sul bordo sinistro del fondo delle righe (`GAP_M` prima delle etichette);
    righe con etichetta a sinistra e controllo a destra, a `GAP_M` dai bordi del fondo della riga;
    eventuale spiegazione sotto in `C_DIM`, a capo dove non entra (mai troncata). Una spiegazione
    che avvisa di uno stato a metà ("[z]f al posto di Explorer" attivo con un altro
    eseguibile o senza gli zip, con l'interruttore spento) è in `C_ACCENT`, come quella della
    build di prova, dove l'interruttore non cambia il registro (un clic lo dice con un avviso);
  - le righe con un interruttore si cliccano tutte (etichetta e spiegazione) e hanno il fondo
    `C_HOVER_PANEL` sotto il mouse; il contenuto che non entra scorre (rotellina, ↑↓, PagSu
    PagGiù) con la barra `EDGE` dei pannelli (`drawPanelScroll`);
  - scrivendo, la ricerca mostra solo le scorciatoie (casella e risultati in cima), con le lettere
    trovate in `C_ACCENT` (`drawTextMarked`, come in "Vai a"); una scorciatoia troncata ha il
    testo intero nel tooltip, un'alternativa per riga;
  - una riga di un'opzione che ha anche una scorciatoia (Dimensione del testo, Barra laterale,
    Anteprima, Posizione dell'anteprima) la dice nel tooltip: l'etichetta come titolo e la riga
    "Scorciatoia" (per la dimensione del testo anche "Predefinita", Ctrl+0), come in §8;
  - sezioni: Aspetto (tema: Come Windows, Scuro, Chiaro; dimensione del testo, carattere, animazioni), Finestra (barra laterale,
    anteprima, sua posizione, carattere dell'anteprima, "Anteprima formattata", "Un profilo si apre"), Integrazione con Windows ("[z]f al posto
    di Explorer", "Una finestra per ogni cartella aperta da fuori", menu completo, dialoghi), File
    ("Annullamento anche dopo il riavvio", dimensione delle cartelle, "Estensioni dei file nei
    nomi"), Avvio e aggiornamenti
    ("Schede riaperte all'avvio", "Aggiornamenti automatici" con l'ora dell'ultimo controllo nella
    spiegazione, "Versioni beta"), Scorciatoie e, dopo tutto il resto, Diagnostica ("Barra dei
    tempi"), che serve a chi misura. Scrivendo nella ricerca restano solo le Scorciatoie;
  - etichette, spiegazioni e descrizioni delle scorciatoie come in §9 (*Opzioni*, *Scorciatoie*);
  - in fondo la versione in `C_DIM` (collegamento alla sua Release), seguita dall'icona di stato
    dell'aggiornamento (cliccabile, vedi "Versione e aggiornamento");
  - si chiude con Esc (prima svuota la ricerca), con la × o cliccando fuori.
- **Interruttore:** pillola 32×16 come in Windows 11: spento è un contorno `C_DIM` con il pallino
  `C_DIM`; acceso è pieno `C_ACCENT` con il pallino `C_KNOB_ON` (scuro nel tema scuro, bianco nel chiaro). Il pallino scorre (τ come l'indicatore
  della scheda). Tutta la riga è cliccabile.
- **Selettore:** "−  13 px  +" o "‹  Segoe UI  ›": su un fondo `C_INPUT` arrotondato `R_S`
  attorno a tutto il selettore, come una casella, così si vede che il valore si cambia; pulsanti
  quadrati alti una riga, testo `C_DIM`, hover `C_HOVER_PANEL`; il valore al centro in `C_TEXT`.
  La larghezza non cambia col valore (`OPT_VALUE_W`, `OPT_FACE_W`).
- **Trascinamento dei file** (`drag.cpp`):
  - la destinazione sotto il mouse prende l'hover del suo elemento (`C_HOVER`, in dissolvenza) e un
    bordo 1 px `C_SEL_EDGE` arrotondato `R_S`; lo spazio vuoto della lista (la cartella aperta) ha
    solo il bordo, attorno a tutta la lista;
  - tra i preferiti, una **linea d'inserimento**: pillola alta `EDGE` in `C_SEL_EDGE`, larga come le
    voci; si inserisce nella fascia `DRAG_GAP` (un quarto) in alto o in basso di una voce, o sul
    titolo "Preferiti" (in fondo); al centro della voce si rilascia nella cartella (un preferito-file,
    anche uno zip, non riceve niente); si aggiungono cartelle e file, come dal menu; le copie
    temporanee di file trascinati da uno zip non si rilasciano;
  - l'azione si scrive accanto al cursore con le parole di Windows ("Sposta in %1", "Copia in %1",
    "Crea collegamento in %1", "Aggiungi ai preferiti"), sotto l'immagine trascinata di Windows. Se
    la sorgente non la mostra, la scriviamo noi in un pannello come il tooltip;
  - l'immagine trascinata da [z]f è quella della shell (le miniature delle voci); da 500 voci in su,
    dove la shell impiegherebbe mezzo secondo a prepararla, è l'icona grande del primo elemento;
  - dove non si può rilasciare: niente evidenziazione, cursore di divieto;
  - fermi `DRAG_SPRING` (500 ms) su una scheda, la scheda si apre; vicino ai bordi la lista scorre
    (`DRAG_SCROLL` righe a passo);
  - **con più riquadri** (§10) la destinazione è la voce, lo spazio vuoto della lista, il segmento del
    percorso, la scheda o l'anteprima del riquadro sotto il mouse, non solo di quello attivo: stesse
    regole, stesso aspetto (in un riquadro non attivo il fondo `C_HOVER` della voce non è in
    dissolvenza, e il bordo è lo stesso), la lista scorre e la scheda si apre dove si è. Il riquadro
    attivo non cambia; stessa cartella da cui vengono i file: niente, come sempre;
  - col tasto destro, al rilascio, il menu Copia qui / Sposta qui / Crea collegamento qui / Annulla,
    con la voce che farebbe un trascinamento normale già evidenziata.
- **Pannello F12:** diagnostica, stile dei pannelli sovrapposti, largo `STATS_W` (440); compare
  come il menu. In fondo "F12 chiude" in `C_DIM`.
  - sta sempre nella finestra, tra la riga del percorso e le barre in fondo (della lista; con
    l'anteprima in basso, quelle dell'anteprima, sopra la quale si stende): le righe che non ci
    stanno in una colonna vanno in colonne affiancate verso sinistra, larghe `STATS_W` (o quanto
    permette una finestra più stretta), a `GAP_XL` l'una dall'altra, della stessa altezza (un titolo
    non resta in fondo a una colonna); se neanche così ci stanno si perdono le ultime, mai le prime;
  - come negli altri pannelli sovrapposti, a ciò che sta sotto non arriva niente: né il tooltip
    (coprirebbe i valori), né hover, manina, clic e rotellina. Un gesto già cominciato (rettangolo,
    bordo trascinato) continua anche passandoci sopra.
- **"Vai a"** (Ctrl+P · Ctrl+G · clic sul percorso vuoto, `goto.cpp`): pannello sovrapposto (`drawPanel`,
  `R_M`, compare come il menu) centrato in orizzontale, appena sotto la riga del percorso, largo
  al massimo `GOTO_W` (600). Il resto della finestra non si attenua: è un'azione rapida, come un menu.
  - in alto una casella di testo (`TextField`, `drawField`) a `GAP_M` dai bordi; vuota mostra
    "Vai a una cartella…" in `C_FAINT`;
  - sotto, le voci come quelle di un menu di elenco (`drawPanelItem`): alte una riga, icona della
    cartella o dell'unità, voce attiva `C_SEL`; al massimo `GOTO_ROWS` (12) visibili, poi si scorre
    con la barra `EDGE` (`drawPanelScroll`). Il pannello è alto quanto le voci;
  - ogni voce: il nome in `C_TEXT`, poi a `GAP_M` la cartella che lo contiene in `C_DIM` (`C_DIM_SEL` sulla voce attiva; il
    percorso intero se il nome mostrato non è quello della cartella, come "Documenti"). Il nome
    prende al massimo `GOTO_NAME_MAX` (60%) dello spazio. Nascoste in `C_FAINT`;
  - **lettere trovate in `C_ACCENT`** (il colore del filtro), nel nome o nel percorso
    (`drawTextMarked`). Solo le lettere trovate da una ricerca (qui e nelle scorciatoie delle
    opzioni) cambiano colore dentro un testo;
  - senza voci una riga in `C_DIM`: "Nessuna cartella", "caricamento…" (dopo `LOADING_AFTER`),
    "Impossibile leggere la cartella";
  - campo vuoto: le cartelle recenti, dalla più usata e recente;
  - **dal percorso** (clic sullo spazio vuoto della barra del percorso, Ctrl+L, F4): si apre con
    il percorso della cartella aperta e "\" in fondo, tutto selezionato, quindi la cartella stessa
    e le sue sottocartelle. Scrivendo si sostituisce (ricerca su tutto); Fine o un clic per
    continuare il percorso. Con il pannello già aperto queste scorciatoie rimettono il percorso;
    in Questo PC il campo resta vuoto. È l'unico modo di scrivere un percorso: niente casella
    nella barra;
  - tastiera: ↑ ↓ PagSu PagGiù muovono la voce attiva, il resto va alla casella; Invio apre,
    Ctrl+Invio apre in una nuova scheda in background, Tab completa con la voce attiva e ne mostra
    le sottocartelle, Esc prima svuota il testo e poi chiude;
  - mouse: la voce sotto il mouse diventa attiva; clic apre, clic centrale o Ctrl+clic in una
    nuova scheda; clic fuori chiude e basta, come i menu; tooltip con il percorso completo.
- **Icona dell'applicazione** (`src\z-f.ico`, risorsa di `src\z-f.rc`): "[z]" in `C_ACCENT` su un
  quadrato arrotondato `C_BG`, con i valori del tema scuro (l'icona è una sola per tutti e due i
  temi; `strumenti\icona.py` li legge da `theme.h`). Forma geometrica, senza font:
  parentesi quadre con asta e grazie dello stesso spessore, "z" minuscola centrata fra le due.
  - misure: quelle di ogni DPI comune, piccola e grande (100% 16/32, 125% 20/40, 150% 24/48, 175%
    28/56, 200% 32/64, 225% 36/72), più 256, tutte in PNG: una misura che manca Windows la
    ricaverebbe riducendone un'altra, con i bordi sfumati;
  - 16 e 20 hanno un disegno a pixel fatto a mano, tratti di 2 px tranne le grazie delle
    parentesi, di 1 px: ridotto da quello
    grande, "[z]" diventerebbe una macchia. Dalla 24 in su la stessa geometria con i bordi agganciati ai
    pixel, angolo `0,22 ×` la misura; dalla 32 un margine trasparente di 1/32 della misura;
  - la finestra la prende alla misura del suo schermo (`appIconSet`, `chrome.cpp`), dopo il
    primo frame e a ogni cambio di DPI;
  - si rigenera con `python strumenti\icona.py` (serve Pillow; `--anteprima <cartella>` scrive
    le misure ingrandite in un PNG). I due colori lo script li legge da `theme.h`: se cambiano
    lì, basta rigenerarla.

---

## 8. Interazione

### Mouse
| Gesto | Significato, ovunque |
|---|---|
| clic | seleziona o attiva |
| doppio clic | apre; una cartella nell'anteprima in una nuova scheda in background |
| clic sulla destinazione di un collegamento | la cartella che la contiene, con la destinazione selezionata |
| clic centrale | apre in una nuova scheda in background; su una scheda la chiude; con un menu o "Vai a" aperti li chiude e basta |
| Ctrl+clic | nella lista alterna la selezione; su un preferito apre in nuova scheda (un file: la sua cartella, col file selezionato) |
| tasto destro | il nostro menu contestuale |
| Shift+tasto destro | il menu completo della shell (con "Menu completo di Windows": il nostro) |
| trascina da icona o nome di una voce selezionata | sposta sulla stessa unità, altrimenti copia; Ctrl copia, Shift sposta, Alt collega |
| trascina da un altro punto della lista (anche dal nome di una voce non selezionata) | rettangolo di selezione; Ctrl alterna, Shift aggiunge |
| trascina un bordo nell'intestazione | larghezza della colonna; doppio clic: adatta al contenuto |
| tasto destro sull'intestazione | il menu delle colonne: quali si vedono, "Raggruppa per…" |
| clic sull'imbuto accanto al titolo di una colonna | il menu del filtro della colonna, con i valori presenti |
| clic sull'intestazione di un gruppo | chiude o apre il gruppo |
| clic sul quadratino di un nodo (o su "… N voci") nell'anteprima di un JSON o XML | chiude o apre l'oggetto, l'array o l'elemento |
| trascina nel testo dell'anteprima | seleziona i caratteri (oltre il bordo alto o basso il testo scorre; nel Markdown letto, oltre il bordo sinistro o destro di una tabella più larga del pannello, la tabella scorre di lato); doppio clic la parola, triplo clic la riga (nel Markdown letto il paragrafo), Shift+clic allunga la selezione; il clic dà la tastiera all'anteprima |
| trascina il bordo della barra laterale o dell'anteprima | larghezza del pannello (altezza dell'anteprima in basso); doppio clic: predefinita |
| trascina il bordo tra due riquadri | le loro misure, fino al minimo di ognuno; doppio clic: metà e metà |
| clic (anche destro, centrale o laterale) in un riquadro non attivo | lo rende attivo, e il clic vale lì |
| clic su ˅ accanto a ◨ | posizione dell'anteprima: a destra o in basso |
| clic sul pulsante dei profili (dopo ⚙) | la tendina dei profili: apri, salva, elimina, "Crea profilo…" |
| trascina un preferito | lo sposta tra gli altri preferiti (solo l'ordine); Esc annulla |
| cestino a destra di un preferito | primo clic: "Togli?"; secondo clic: lo toglie dai preferiti |
| trascina col tasto destro | al rilascio, un menu chiede cosa fare |
| rotellina | scorre l'elemento sotto il mouse, non quello attivo; le frazioni di scatto dei touchpad si sommano (negli elenchi a righe intere) |
| Ctrl+rotellina | zoom della lista: Dettagli, Elenco, Icone da 20 a 100% (solo la lista; il testo con Ctrl +/−); sopra l'anteprima di una cartella, la vista dell'anteprima |
| rotellina orizzontale, Maiusc+rotellina | sopra una tabella del Markdown letto più larga del pannello, la fa scorrere di lato (Maiusc+rotellina in giù: verso destra); altrove la rotellina orizzontale non fa niente e Maiusc+rotellina è la rotellina |
| tasti laterali; tasti Indietro/Avanti della tastiera; gesti del touchpad "Spostamento indietro/avanti" di Windows | indietro / avanti (sopra le opzioni e "Vai a": niente) |

### Tastiera
- **Ogni comando ha una scorciatoia**, mostrata nel menu e nel tooltip ed elencata in `kShortcuts`
  (`options.cpp`): la tabella che il pannello delle opzioni mostra e cerca. Una scorciatoia nuova
  si aggiunge lì; se esegue una voce di menu, la si collega alla voce e il menu la mostra da solo.
  - un tasto che esegue solo un comando si scrive nella tabella col suo codice e i modificatori
    (`K(M_..., KC | KS, 'N')`): la tabella lo esegue (con lo stesso codice della voce di menu) e ne
    scrive il nome ("Ctrl+Shift+N"). Vale solo con esattamente quei modificatori (Ctrl+Shift+W non
    chiude la scheda). In `onKey` restano scritti a mano solo i tasti che dipendono dal contesto;
  - eccezione: il menu del filtro di una colonna si apre solo col mouse (l'imbuto
    nell'intestazione); da tastiera Esc toglie i filtri.
- **Si seguono le convenzioni di Windows e dei browser:** Ctrl+C/X/V, F2, Canc, Alt+frecce,
  Ctrl+T/W/Tab, Ctrl+L, F5, Alt+P (il riquadro di anteprima di Explorer), Ctrl+Z e Ctrl+Y
  (anche Ctrl+Shift+Z) per annullare e ripetere le operazioni sui file. Dentro una casella di
  testo Ctrl+Z non tocca i file.
- **Esc toglie un livello alla volta:** rettangolo, bordo o preferito trascinato (si torna a prima), conferma del cestino → menu →
  modifica in corso → filtro per nome → filtri delle colonne → selezione → (nell'anteprima) la
  tastiera torna alla lista. Nel testo dell'anteprima: selezione del testo → la tastiera torna
  alla lista. Nei pannelli
  con una ricerca (opzioni, "Vai a"): prima svuota la ricerca, poi chiude.
- **Indietro e Avanti ritrovano la voce:** ogni passo della cronologia ricorda la voce sotto il
  cursore lasciando la cartella, e tornandoci il cursore è lì (e la lista scorre fino a lei), da
  qualunque salto si torni (Su, preferito, "Vai a", una cartella aperta). Se la voce non c'è più, il
  cursore è sulla prima.
- **Digitare filtra subito:** nessun campo da attivare prima. Filtra la lista che ha la tastiera:
  la lista principale o l'anteprima di una cartella, ognuna col suo campo.
- **Tab** passa la tastiera tra la lista e l'anteprima di una cartella; la lista che ce l'ha
  mostra il cursore (Ctrl+Tab resta il cambio di scheda).
- **Il testo dell'anteprima** prende la tastiera col clic: Ctrl+C copia la selezione (com'è nel
  file: tabulazioni e a capo compresi; del Markdown letto il testo che si vede), Ctrl+A seleziona tutto il testo letto; gli altri tasti
  restano della lista (le frecce cambiano voce). Un clic nella lista ridà la tastiera alla lista
  e Ctrl+C copia di nuovo i file.
- **Durante una rinomina la tastiera resta alla casella:** il tasto destro, che lì non apre menu,
  non la passa al testo o all'anteprima; Invio, Esc e Ctrl+A restano della rinomina. Il clic
  altrove la conferma.

### Tooltip
- Compaiono dopo `TIP_DELAY` (500 ms) fermi su un elemento; passando a un elemento vicino entro
  `TIP_NEAR_WINDOW`, dopo `TIP_DELAY_NEAR` (60 ms).
- Spariscono a qualsiasi clic, tasto o rotellina, quando un'altra app passa davanti (Alt+Tab) e
  quando sotto il mouse fermo arriva un'altra voce (una ricarica che sposta le righe). Se dopo una
  ricarica sotto il mouse c'è la stessa voce, il tooltip resta, con i dati riletti (Download
  durante uno scaricamento: la dimensione che cresce).
- Solo a finestra attiva, come i tooltip di Windows: con un'altra app davanti che non copre il
  mouse (su un altro monitor) l'hover resta, il tooltip no.
- Le informazioni lente (dal disco) si leggono su un thread; il tooltip le aspetta al massimo
  `TIP_INFO_WAIT` (150 ms), così compare già completo invece di allargarsi sotto gli occhi.
- Ogni elemento interattivo ha un tooltip che dice cosa fa e la sua scorciatoia. La scorciatoia
  viene da `kShortcuts`, come nei menu: `shortcutsOf` dà tutte le alternative di un comando
  ("Alt+← · tasto Indietro del mouse o della tastiera"). Un comando senza voce di menu ha comunque un id (`M_BACK`,
  `M_SIDEBAR`…) per legarlo ai suoi tasti; nel tooltip va in una riga con l'etichetta
  ("Scorciatoia", "Modifica", "Togli il filtro").

---

## 9. Testi

- **Italiano**, frasi brevi, solo la prima lettera maiuscola ("Copia percorso", non "Copia Percorso").
- **Voci di menu:** il verbo all'imperativo o all'infinito, senza articoli: "Apri", "Nuova
  cartella", "Apri in nuova scheda". I puntini "…" solo se la voce apre altra interfaccia
  ("Apri con…", "Altre opzioni…").
- **Avvisi:** participio, cosa è successo: "Percorso copiato", "Tolta dai preferiti".
- **Errori:** cosa non va e su cosa, senza scuse né codici in evidenza. Il codice va tra
  parentesi alla fine, se c'è.
- **Scorciatoie:** `Ctrl+Shift+C` (tasti col "+", nessuno spazio; i modificatori nell'ordine di
  Windows, Ctrl, Alt, Shift: `Alt+Shift+P`); più alternative separate da " · ". La descrizione comincia con un verbo al presente ("Va indietro", "Apre le proprietà"),
  e dice abbastanza anche letta da sola ("Va alla cartella di quel segmento", non "Va a quella
  cartella").
- **Opzioni:** l'etichetta è il nome di ciò che l'interruttore accende ("Versioni beta",
  "Annullamento anche dopo il riavvio", non "Ricevi anche le beta"); la spiegazione è
  impersonale ("quando si torna", non "quando ci torni") e senza nomi di file interni.
- **Separatore tra valori** su una riga (tooltip, piede dell'anteprima, versione): lo stesso " · ",
  con uno spazio per parte ("25/11/2026 14:18 · 3 min fa", "UTF-8 · 120 righe · 4 KB"). La barra
  di stato ha la sua spaziatura, perché lì separa zone e non valori.
- **Numeri:**
  - virgola decimale e punto per le migliaia (`1,5 MB`, `212.388 byte`);
  - unità con spazio (`207 KB`, `16 px`); percentuali senza spazio (`70%`).
- **Date:** `gg/mm/aaaa hh:mm`; nei tooltip anche il tempo trascorso ("16 giorni fa").
- **Nomi di Windows** come li mostra Windows nella lingua dell'utente: "Documenti", "Disco
  locale", "Questo PC".

---

## 10. Elementi previsti

Un elemento previsto si descrive qui prima di costruirlo, poi passa nella sezione 7.

### Tutte le finestre in un solo processo (prompt 030, 3/12/2026)

"Nuova finestra" apre la finestra nello stesso processo, con il device Direct3D comune: costa circa
11 MB di memoria privata e 15 sulla GPU, invece dei 75 di un processo (le misure in
`ARCHITETTURA.md`). Dalla fase 3 (034) anche le cartelle aperte da fuori con una
finestra separata nascono nello stesso processo, e l'aggiornamento riavvia un processo solo con
tutte le sue finestre. Le strade non prese sono in
`idee.md`. Le fasi sono i prompt 032–038.

- **Modello — Deciso (Zyruel, 3/12), con una condizione:** un thread per finestra. `A`, `G` e gli
  `static` che riguardano una finestra diventano `thread_local`; restano del processo le cache
  (icone, miniature, dimensioni delle cartelle, destinazioni dei collegamenti, zip), le
  impostazioni, i preferiti, i profili, l'aggiornamento e il device Direct3D (dalla fase del
  device comune). Ogni finestra ha il suo ciclo dei messaggi, come oggi il suo processo: un menu
  della shell o un trascinamento in una non ferma le altre. Motivo (Zyruel): "solo se si riesce a
  rimanere stabili a consumo basso e prestazioni elevate"; altrimenti si ripiega su un thread UI
  per tutte le finestre (`idee.md`).
  - *Come si verifica la condizione — Proposta:* la prima fase (032) porta `thread_local` con una
    finestra sola e misura prima e dopo; si va avanti se il frame resta sotto 1 ms e l'avvio non
    peggiora oltre il rumore delle misure, senza avvisi con MSVC e zig.
  - *Esito della prima fase — Misurato:* la condizione regge: frame, avvio e memoria uguali entro il
    rumore, zero avvisi con MSVC e zig (i numeri in `ARCHITETTURA.md`, "Avvio, finestra e
    rendering", "Misurato").
  - *Device comune — Misurato:* un device per tutte le finestre, ognuna con la sua
    swapchain; il contesto lo usa una finestra alla volta, per un frame intero. Con due finestre
    che scorrono insieme il frame resta a 0,09 ms e l'attesa dell'altra è 0,17 ms al 90% (0,3 nel
    caso peggiore). Una GPU persa si ricrea una volta per tutte le finestre.
  - *Il rischio della copia vuota:* un thread di lavoro che legge `A` troverebbe una `App` vuota
    senza errori. Per questo `App` e le strutture con vettori e stringhe sono puntatori
    `thread_local`, vuoti fuori dal thread di una finestra, e nella build di prova ogni accesso
    controlla il puntatore (`ZF_WIN`); `G`, `CH` e i valori semplici sono `thread_local` diretti,
    senza controllo. I thread di lavoro ricevono la finestra nella richiesta (`r->hwnd`);
    dimensioni delle cartelle e collegamenti la hanno nella loro struttura, copiata dal thread UI.
  - *Icone e miniature con più finestre — Deciso (Zyruel, 3/12):*
    - thread, code e lock sono del processo; la mappa chiave → posto nell'atlante (e per le
      miniature anche le copie dei pixel in RAM) è della finestra, perché l'atlante è della
      finestra. La stessa icona in due finestre si chiede due volte alla shell, che la tiene in cache;
    - il device comune (036) le riunisce. Non presa: le copie in RAM delle miniature in comune con
      un lock (più codice ora, che il 036 rifarebbe). Motivo (proposto da Claude, da confermare): la
      cosa più semplice che il 036 toglie.
    - *Con il device comune — Proposta:* in comune ci sono device, contesto, shader e stati;
      atlanti, mappe e copie in RAM restano della finestra (gli atlanti del testo dipendono dai
      DPI). Riunire icone e miniature è un lavoro a parte, da decidere.
  - *Dimensioni delle cartelle con più finestre — Deciso (Zyruel, 3/12):* la cache è comune; la
    coda di sfondo (la colonna Dimensione) segue la finestra attiva, e una finestra in secondo piano
    finisce il conto quando si torna da lei. Non presa: una coda per finestra servita a turno (più
    codice, più disco occupato insieme). Motivo (proposto da Claude, da confermare): si conta quello
    che si sta guardando.
- **Un crash — Deciso (Zyruel, 3/12):** chiude tutte le finestre; al riavvio si riaprono tutte,
  ognuna con le sue schede, anche senza l'opzione delle schede salvate. Le schede si salvano
  mentre si lavora (con `saveDataAsync`), non solo alla chiusura. Motivo (proposto da Claude, da
  confermare): il prezzo del processo unico non deve essere il lavoro perso.
  - *Con "Schede riaperte all'avvio" — Deciso (Zyruel, 5/12):* un avvio normale riapre tutte le
    finestre dell'ultima sessione, come dopo un crash. Non presa: solo la finestra principale, come
    fino alla 1.0.0-beta.12. Motivo (proposto da Claude, da confermare): un percorso solo, coerente
    con "Profili e schede salvate" (sotto).
  - *L'avviso — Deciso (Zyruel, 5/12):* "[z]f non si era chiuso bene: finestre e schede riaperte".
    Non presi: "Dopo un crash: …" (falso se il processo è stato chiuso a forza), "Finestre e schede
    di prima riaperte" (non dice che qualcosa è andato storto). Motivo (proposto da Claude, da
    confermare): vale anche per una chiusura dal Task Manager.
  - *Un crash mentre si riaprono — Proposta (Claude, 5/12):* nei primi 10 s dopo la riapertura un
    altro crash non fa riaprire le finestre all'avvio dopo, con "[z]f si era chiuso di nuovo
    riaprendo le finestre: non riaperte". Motivo: una cartella che fa cadere [z]f lo farebbe cadere
    a ogni avvio.
- **Nuova finestra — Deciso (Zyruel, 3/12):** sempre nello stesso processo, anche per le cartelle
  aperte da fuori (`forwardToRunning`, `finestre_separate`). Le finestre di prova (`z-f-dev`)
  restano un processo a parte perché sono un altro exe. Motivo (proposto da Claude, da
  confermare): una finestra nuova costa circa 20–30 MB invece di 75 e si apre senza un avvio intero.
- **Quale finestra riceve una cartella da fuori — Deciso (Zyruel, 5/12):** la finestra di [z]f
  più in alto (quella usata per ultima); tutte le finestre del processo possono riceverla, e il
  processo resta quello che riceve finché ha una finestra. Non presa: la prima finestra, con il
  ruolo che passa alla più vecchia quando si chiude. Motivo (proposto da Claude, da confermare):
  la cartella arriva dove si sta lavorando.
- **Impostazioni con più finestre — Deciso:** le impostazioni generali (tema, testo, animazioni,
  estensioni, colonne, opzioni, formattazione e carattere dell'anteprima) sono una per [z]f e
  arrivano subito a tutte le finestre; barra laterale e anteprima (aperte, misure, posizione,
  sezioni della barra, vista delle cartelle nell'anteprima) sono della finestra e vanno nel suo
  profilo e in `schede.txt`; un profilo o un file di prima, senza queste righe, segue
  `impostazioni.txt`. Come
  arrivano: `ARCHITETTURA.md`, "Stato della finestra".
- **Con le cartelle affiancate (028) — Proposta:** le liste affiancate stanno dentro lo stato
  di una finestra (`App`), il processo unico cambia solo come ci si arriva; le due cose non si
  intralciano, ma toccano gli stessi file e vanno una dopo l'altra, non in parallelo.

### Riquadri affiancati (prompt 028, 4/12/2026)

La finestra si divide in **riquadri**, ognuno con le sue cartelle: un riquadro è il corpo di oggi
(schede, riga del percorso, lista, barra dei tempi e barra di stato) più la **sua** anteprima. La
barra laterale resta una per la finestra, a sinistra di tutti. Le fasi sono i prompt 039–044; le
strade non prese sono in `idee.md` ("Riquadri affiancati").

```
[⚙][▤][▯]│[Projects ×][+] ······ │[-z-w ×][+] ·········· [–][□][×]   file di schede in alto: barra del titolo
 [←][→][↑]│… › Projects [☆]│[←][→][↑] … › -z-w [☆][˅][◨]     riga del percorso di ogni riquadro
Preferiti ˅ │ lista     │ anteprima │ lista     │ anteprima
  Desktop   │ [⏷ Filtra…] 🗀 12 🗋 10 │ [⏷ Filtra…] 🗀 9 🗋 7     barra in fondo di ogni riquadro
            ├──────────────────────┼─────────────────────────
            │[Projects ×][+]       │[Projects ×][+]            riquadri in basso: la loro fila di schede
            │[←][→][↑] … › Projects│[←][→][↑] … › Projects
            │ lista                │ lista
            │ anteprima in basso   │ anteprima in basso
```

- **Quanti e come — Deciso (Zyruel, 4/12):** si affianca finché serve, senza un numero fisso e
  senza disposizioni prefissate: ogni riquadro si divide a destra o in basso (un albero di
  divisioni). Motivo (Zyruel): "uno dovrebbe poter affiancare finestre finché lo reputa
  necessario e una finestra è composta dal corpo principale più la sua anteprima".
  - *Misura minima — Deciso (Zyruel, 4/12):* un riquadro non scende sotto la larghezza e l'altezza
    che servono a schede, lista e barra in fondo (costanti nuove in `theme.h`); sotto, il comando
    non divide e un avviso lo dice. Motivo (proposto da Claude, da confermare): nessun tetto
    arbitrario, ma niente riquadri inutilizzabili.
  - *Le misure minime — Proposta di Claude:* `PANE_MIN_W` × `PANE_MIN_H` = 340 × 240: fila di
    schede, riga del percorso con ← → ↑ e qualche segmento, intestazione, qualche riga e barra in
    fondo. La finestra non si stringe sotto la somma dei minimi.
  - *Dividere — Deciso (Zyruel, 4/12):* "Dividi a destra" e "Dividi in basso" sul riquadro attivo,
    nel menu delle schede e con una scorciatoia ciascuno (in `kShortcuts`); il riquadro nuovo apre
    la stessa cartella. Anche **trascinando una scheda** sul bordo di un riquadro: l'area dove
    nascerebbe il riquadro nuovo si evidenzia (elemento nuovo, da descrivere qui nella sua fase).
    Motivo (proposto da Claude, da confermare): col mouse è il gesto naturale, da tastiera bastano
    i comandi.
  - *Scorciatoie — Deciso (Zyruel, 8/12):* Alt+Shift+→ divide a destra, Alt+Shift+↓ in basso.
    Motivo (Zyruel): la freccia dice da che parte nasce il riquadro nuovo.
  - *Richiudere — Proposta:* un riquadro si chiude con la sua ultima scheda; lo spazio va al
    riquadro accanto nell'albero. L'ultima scheda dell'ultimo riquadro chiude la finestra, come oggi.
  - *Bordi tra riquadri — Proposta:* si trascinano come quelli dei pannelli (`colDrag`), fino alla
    misura minima di tutti e due.
  - Richiudere e bordi sono costruiti così (§7, "Riquadri"), con in più il doppio clic sul bordo
    (metà e metà, come il bordo della barra laterale); restano Proposta finché Zyruel li prova.
- **Schede — Deciso (Zyruel, 4/12, con lo screenshot di esempio):** una fila per riquadro, sopra
  la sua riga del percorso. Motivo (proposto da Claude, da confermare): ogni riquadro è un corpo
  intero, con le sue cartelle.
- **Barra del titolo — Deciso (Zyruel, 4/12):** le file di schede dei riquadri in alto sono la
  barra del titolo: – □ × alla fine dell'ultima a destra; lo spazio vuoto di ogni fila in alto
  trascina la finestra (con `DRAG_MIN` per fila). I riquadri più in basso hanno la loro fila senza
  quei pulsanti. Motivo (proposto da Claude, da confermare): nessuna riga in più.
  - *⚙, profili e ▯ — Deciso (Zyruel, 9/12), cambia "⚙ e profili all'inizio della prima a sinistra"
    del 4/12:* un blocco in alto a sinistra della finestra, sopra la barra laterale e indipendente
    da lei; ▯ passa qui dalla riga del percorso. Così la prima scheda del primo riquadro comincia a
    `GAP_S` dal bordo del riquadro, come le altre, anche con un riquadro solo (prompt 047). Motivo
    (Zyruel): la barra laterale potrà essere ancora compressa, e il suo pulsante è una funzione
    della finestra come impostazioni e profili. Il blocco sta nella larghezza della barra (profili
    che si accorcia alla sola icona); con la barra nascosta le schede del primo riquadro cominciano
    dopo il blocco. Motivo del "sempre" e del blocco compatto (proposto da Claude, da confermare):
    una regola sola. L'ordine ⚙, profili, ▯ è *Proposta*.
  - Non scelti (in `idee.md`, "Riquadri affiancati"): ⚙ e profili a destra prima di – □ ×; una fila
    in più per il blocco; la barra laterale che non scende sotto il blocco; la regola solo con più
    riquadri.
- **Riga del percorso — Proposta (Zyruel non ha preferenze, 4/12):** una per riquadro, con ← → ↑,
  segmenti e ☆; ˅ e ◨ alla fine di ogni
  riquadro (aprono la *sua* anteprima). Motivo: con più cartelle visibili si vede su quale agiscono
  Incolla e Nuova cartella.
- **Riquadro attivo — Proposta (Zyruel non ha preferenze, 4/12):** riceve tastiera, comandi,
  barra laterale e "Vai a"; diventa attivo col clic (anche sul fondo) e con un tasto per passare al
  successivo (F6, come i riquadri di Windows). Si riconosce dalla barra `C_ACCENT` sulla scheda
  attiva, che c'è solo nel suo riquadro; negli altri la scheda attiva resta `C_BAR` senza barra, e
  cursore e selezione si disegnano come in una finestra senza fuoco. Motivo: è il segno della
  scheda attiva che c'è già, nessun elemento nuovo. Costruito così (§7, "Riquadri"), con Shift+F6.
- **Anteprima — Deciso (Zyruel, 4/12):** una per riquadro, aperta, posizione e misure sue.
  *Proposta:* il menu ˅ e Alt+P agiscono sul riquadro attivo; un riquadro nuovo eredita le scelte
  di quello che si divide.
- **Trascinamento tra riquadri — Proposta:** come oggi tra cartelle (le regole di Windows: stessa
  unità sposta, altra unità copia; Ctrl e Shift cambiano). La destinazione è la lista sotto il
  mouse, in qualunque riquadro. Costruito così (§7, "Trascinamento dei file", "con più riquadri"):
  anche le sue schede, il suo percorso e la sua anteprima.
- **Scheda trascinata — Deciso (Zyruel, 8/12) il trascinare, il resto Proposta:** cambia posto nella
  fila, passa a un altro riquadro o, sul bordo, lo divide da quel lato (anche sinistra e sopra, non
  solo destra e in basso: il riquadro nuovo nasce dove si rilascia). Aspetto e regole in §7, "Barra
  del titolo". Motivo (proposto da Claude, da confermare): col mouse è il gesto naturale.
  **Deciso (Zyruel, 9/12):** fuori dalla finestra apre una finestra nuova. Motivo: "per ux".
- **Profili e schede salvate — Deciso (Zyruel, 4/12):** un profilo salva, per ogni finestra,
  l'albero dei riquadri con le misure e per ogni riquadro schede, cartelle e anteprima; aprirlo
  ricrea la disposizione. Lo stesso per le schede riaperte all'avvio e dopo un crash. Motivo: è la
  configurazione completa dei profili (§7, "Profili"). Costruito così:
  - *Misura minima in apertura — Proposta di Claude:* una finestra salvata più piccola della somma
    dei minimi dei suoi riquadri (un altro schermo, una scala diversa) si allarga quanto serve, ma
    non oltre l'area di lavoro dello schermo; se è ingrandita, o se l'area non basta, i riquadri si
    stringono in proporzione, e nessuna divisione si perde. Motivo: i dati salvati non si buttano.
  - *Il riquadro attivo di prima — Proposta di Claude:* è quello che già c'è nella finestra (un
    profilo aperto al posto delle schede, un avvio con una cartella): prende le schede e l'anteprima
    del riquadro attivo salvato, e gli altri nascono nuovi. Motivo: la finestra non si ricrea, e il
    riquadro in uso non perde la sua cartella.
  - *Un file che non torna — Proposta di Claude:* un albero che non combacia con i blocchi dei
    riquadri, o un blocco senza schede, non fa perdere le schede: vanno tutte in un riquadro solo.
  - *Un riquadro solo si salva come prima:* senza albero né blocchi, così anche una versione di
    prima legge il file.
- **Modello nel codice — Proposta di Claude (4/12):** il riquadro attivo vive nei campi della
  finestra (`struct App : PaneState`, con `PaneState : ListPane, ListNav`, schede e anteprima), in
  `CB` e in `PV`, così il codice resta scritto con `A.`; gli altri riquadri in una loro `Pane`, e
  per disegnarli o consegnar loro un risultato li si rende attivi con lo scope `PaneOn`
  (ARCHITETTURA, "Riquadri"). `ListNav` (navigazione, cronologia, osservatore) non si scambia nello
  scope dell'anteprima (`PaneScope`): l'anteprima non naviga.
  - *Misura* (conteggio di `A.<campo>`): 4052 accessi in 31 file, circa 1550 a campi già in
    `ListPane`, 310 alla navigazione, 170 alle schede. Non presa: un puntatore al riquadro attivo
    in ogni accesso (circa 1900 righe da cambiare).
- **Memoria — misurata (z-f-dev MSVC, 175% non provato):** un riquadro in più
  costa una `Listing`, le sue icone e la sua anteprima, nessun device; gli atlanti delle miniature
  sono due per finestra, condivisi da tutti i riquadri. Con la stessa cartella di 16 immagini in
  Icone in tutti i riquadri, in un processo nuovo: 1 riquadro 143,9 MB privata e 112,5 MB sulla
  scheda video, 2 riquadri 145,7 e 112,8, 4 riquadri 146,3 e 113,3: circa 0,8 MB e 0,3 MB per
  riquadro (cartelle diverse e grandi costano la loro `Listing`, non di più).
