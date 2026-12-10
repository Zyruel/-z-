# [z] — regole comuni di interfaccia e di design

Come sono fatte le app della suite [z] ([z]f, [z]t) e come devono continuare a essere fatte. Qui le regole
comuni; ciò che è di un'app è nel suo DESIGN (`docs/z-f/DESIGN.md` per [z]f, `docs/z-t/DESIGN.md` per
[z]t), con gli stessi numeri di paragrafo. Ogni elemento nuovo si costruisce con i
componenti, i colori, le misure e i comportamenti che ci sono già; si inventa solo per un elemento
davvero nuovo, e lo si aggiunge qui.

I valori stanno in `core/theme.h`, con un nome per ognuno; questo file dice quando usarli. Se i due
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
| `C_ACCENT_60` | guida scelta di una scheda trascinata (`C_ACCENT` al 60%) |
| `C_SYN_KEY`, `C_SYN_STRING`, `C_SYN_NUMBER`, `C_SYN_LITERAL` | sintassi nell'anteprima formattata: nel JSON chiave, stringa, numero, true/false/null; l'XML usa gli stessi (`docs/z-f/DESIGN.md` §7, "Pannello di anteprima"). Tutti sopra 4,5:1 nei due temi (il più vicino al minimo: il numero nel chiaro, 4,6:1) |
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
  lista, non il testo). Le eccezioni di un'app sono nel suo DESIGN, §4.
- **Testo su più righe** (tooltip, testo nell'anteprima, spiegazioni delle opzioni): interlinea
  `LINE_GAP` (3); a capo dopo l'ultimo spazio che ci sta (`textLineEnd`).
- **ClearType** se Windows lo usa, altrimenti scala di grigi.
- **Testo troncato** con "…" alla fine; il testo completo nel tooltip (anche per le etichette delle
  opzioni, che finiscono a `GAP_M` dal loro controllo).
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
- **Un'eccezione, l'anello di punti** (`drawSpinner`, `core/draw.cpp`): l'unica animazione continua.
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
i posti di ogni app sono nel suo DESIGN, §6.

---

## 7. Componenti

Se serve un componente nuovo, prima si guarda se uno esistente basta con una piccola estensione.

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
- **Avvisi** (`notice`): una riga a sinistra nella barra di stato.
  - informazione in `C_ACCENT` per 2,5 s, errore in `C_ERR` per 4 s;
  - ogni azione che non ha un effetto visibile immediato dà un avviso ("Percorso copiato", "Aggiunta ai preferiti").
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
  - le azioni che tolgono qualcosa ("Sposta nel Cestino", "Togli dai preferiti", "Disconnetti",
    "Elimina percorso di rete") stanno in un gruppo loro, tra separatori, dopo tutte le altre nostre
    e prima di "Proprietà" e "Altre opzioni…": non si prendono per sbaglio al posto della voce
    accanto. L'interruttore "Aggiungi/Togli dai preferiti" del menu della lista resta al suo posto,
    per non far saltare la voce secondo lo stato;
  - aperto dalla tastiera (tasto Menu) ha evidenziata la prima voce attiva, mai quella che il mouse
    aveva in un menu usato prima;
  - lo chiude Esc o un altro tasto, ma non Shift, Ctrl e Alt da soli: Shift tenuto al clic su una
    voce ("Sposta nel Cestino") non deve chiuderlo prima del clic;
  - **voci a spunta che non chiudono** (`MenuItem::keep`, il menu del filtro di una colonna): il
    clic, Invio o Spazio cambiano la spunta della voce e il menu resta aperto, con la voce ancora
    attiva, per sceglierne altre; lo chiudono Esc, un altro tasto (non un modificatore da solo) o il clic fuori. Il doppio clic
    sulla voce conta come due clic. Si usano solo dove si sceglie più di un valore insieme; le scelte
    singole (vista, posizione dell'anteprima, colonne da mostrare) chiudono il menu come sempre.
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
  - etichette, spiegazioni e descrizioni delle scorciatoie come in §9 (*Opzioni*, *Scorciatoie*);
  - in fondo la versione in `C_DIM` (collegamento alla sua Release), seguita dall'icona di stato
    dell'aggiornamento (cliccabile, vedi `docs/z-f/DESIGN.md` §7, "Versione e aggiornamento");
  - si chiude con Esc (prima svuota la ricerca), con la × o cliccando fuori.
- **Interruttore:** pillola 32×16 come in Windows 11: spento è un contorno `C_DIM` con il pallino
  `C_DIM`; acceso è pieno `C_ACCENT` con il pallino `C_KNOB_ON` (scuro nel tema scuro, bianco nel chiaro). Il pallino scorre (τ come l'indicatore
  della scheda). Tutta la riga è cliccabile.
- **Selettore:** "−  13 px  +" o "‹  Segoe UI  ›": su un fondo `C_INPUT` arrotondato `R_S`
  attorno a tutto il selettore, come una casella, così si vede che il valore si cambia; pulsanti
  quadrati alti una riga, testo `C_DIM`, hover `C_HOVER_PANEL`; il valore al centro in `C_TEXT`.
  La larghezza non cambia col valore (`OPT_VALUE_W`, `OPT_FACE_W`).
- **Cornice** (`core/chrome.cpp`): nessuna barra del titolo di Windows, l'app disegna la sua; ciò
  che contiene (pulsanti, schede) è nel DESIGN dell'app.
  - a destra – □ ×, larghi `CAPTION_W` (46), con la chiusura in rosso Windows (#C42B1C) sotto il
    mouse; su Windows 11 □ mostra gli snap layout;
  - lo spazio vuoto trascina la finestra (doppio clic: ingrandisci; tasto destro: il menu di
    sistema); il bordo superiore ridimensiona.
- **Pannello F12** (`core/stats.cpp`): diagnostica, stile dei pannelli sovrapposti, largo
  `STATS_W` (440); compare come il menu. In fondo "F12 chiude" in `C_DIM`.
  - sta sempre nella finestra, tra le righe in alto e le barre in fondo (dove sono lo dice l'app):
    le righe che non ci stanno in una colonna vanno in colonne affiancate verso sinistra, larghe
    `STATS_W` (o quanto permette una finestra più stretta), a `GAP_XL` l'una dall'altra, della
    stessa altezza (un titolo non resta in fondo a una colonna); se neanche così ci stanno si
    perdono le ultime, mai le prime;
  - come negli altri pannelli sovrapposti, a ciò che sta sotto non arriva niente: né il tooltip
    (coprirebbe i valori), né hover, manina, clic e rotellina. Un gesto già cominciato (rettangolo,
    bordo trascinato) continua anche passandoci sopra.

---

## 8. Interazione

### Mouse
| Gesto | Significato, ovunque |
|---|---|
| clic | seleziona o attiva |
| tasto destro | il nostro menu contestuale |
| rotellina | scorre l'elemento sotto il mouse, non quello attivo; le frazioni di scatto dei touchpad si sommano (negli elenchi a righe intere) |

### Tastiera
- **Ogni comando ha una scorciatoia**, mostrata nel menu e nel tooltip ed elencata in `kShortcuts`
  (`options.cpp`): la tabella che il pannello delle opzioni mostra e cerca. Una scorciatoia nuova
  si aggiunge lì; se esegue una voce di menu, la si collega alla voce e il menu la mostra da solo.
  - un tasto che esegue solo un comando si scrive nella tabella col suo codice e i modificatori
    (`K(M_..., KC | KS, 'N')`): la tabella lo esegue (con lo stesso codice della voce di menu) e ne
    scrive il nome ("Ctrl+Shift+N"). Vale solo con esattamente quei modificatori (Ctrl+Shift+W non
    chiude la scheda). In `onKey` restano scritti a mano solo i tasti che dipendono dal contesto.
- **Si seguono le convenzioni di Windows e dei browser:** Ctrl+C/X/V, F2, Canc, Alt+frecce,
  Ctrl+T/W/Tab, Ctrl+L, F5, Alt+P (il riquadro di anteprima di Explorer), Ctrl+Z e Ctrl+Y
  (anche Ctrl+Shift+Z) per annullare e ripetere le operazioni sui file. Dentro una casella di
  testo Ctrl+Z non tocca i file.
- **Digitare filtra subito:** nessun campo da attivare prima.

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
