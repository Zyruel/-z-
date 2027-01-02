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
   di stato, F12, `z-f-log.txt`): una funzione nuova si misura, e un cambiamento che peggiora un
   tempo si discute prima di tenerlo. Riferimento: un frame sotto 1 ms; l'avvio di ogni app, nelle
   regole dell'app.
3. **Il thread dell'interfaccia non tocca mai il disco** e non aspetta niente di lento (shell, rete,
   unità): tutto ciò che può bloccare va su un thread, l'interfaccia mostra quello che ha. Il
   thread consegna il risultato con `PostMessage` e un contatore di generazione, per scartare i
   risultati superati.
4. **Zero CPU a riposo.** Si ridisegna solo dopo un input o finché qualcosa si muove.
5. **Pulizia.** Poco testo, poche linee, nessuna decorazione senza funzione: un elemento che non
   aiuta a capire o a fare qualcosa non c'è.
6. **Coerenza.** Lo stesso concetto ha sempre lo stesso aspetto, nome e scorciatoia.
7. **Mai interrompere.** Niente finestre di dialogo nostre né conferme: si agisce e si avvisa nella
   barra di stato, o, per un'app che non ha una finestra dove darlo, con l'avviso a comparsa (§7). Anche chiudere non chiede niente: con un'operazione sui file in corso la
   finestra sparisce subito e il processo esce a operazione finita. Eccezioni:
   - le conferme della shell di Windows (per esempio l'eliminazione definitiva);
   - la conferma sul posto, che non è una finestra: il secondo gesto sull'elemento stesso (§7);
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
- **Quali colori sono dell'app.** Solo i colori d'identità: accento (`C_ACCENT`), selezione
  (`C_SEL`, `C_SEL_HOVER`, `C_SEL_EDGE`, `C_SEL_TEXT`, e `C_DIM_SEL` che gli sta sopra) ed errore
  (`C_ERR`). Un'app li cambia nel suo `id.h`, prima di `theme.h`, con `ZF_COLORS_APP(X)`, nella
  forma di `ZF_COLORS` e con gli stessi nomi (un nome che non c'è non compila; senza la macro nulla
  cambia). Superfici, testo e stati del mouse restano comuni a tutta la suite: un'app che li vuole
  cambiare lo propone a parte.
- **I colori derivati** (`C_MARQUEE`, `C_SEL_EDGE_PARENT`, `C_ACCENT_60`) non si scrivono mai:
  `themeColors` li calcola da `C_SEL_EDGE` e `C_ACCENT` con la loro alfa, quindi seguono il colore
  dell'app, e una riga di `ZF_COLORS_APP` che li nomina viene sovrascritta.
- **Chi cambia i colori ricontrolla i contrasti** scritti qui: `C_SEL` e `C_DIM_SEL` (5,4:1 sopra
  `C_SEL`), `C_ACCENT` su `C_BG` e su `C_INPUT`; il pallino `C_KNOB_ON` sul fondo `C_ACCENT` non è
  dell'app, e se non regge con il suo accento lo propone a parte. L'errore non ha il tono
  dell'accento: si legge per il colore (spazio quasi esaurito, voci non raggiungibili).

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
| `C_FAINT` | voci disattivate, file nascosti, suggerimento a casella vuota ("Cerca…"): ciò che si può non leggere. Contrasto 2,5–3:1, sotto il minimo per il testo: mai per un testo che porta un'informazione che non sta altrove |
| `C_ACCENT` | stato attivo, informazione, filtro, scheda attiva |
| `C_ERR` | errori, spazio su disco oltre il 90%, voci non raggiungibili della barra laterale |
| `C_FOLDER`, `C_FILE` | segnaposto delle icone |
| `C_ICON`, `C_ICON_HIDDEN` | icone e immagini come sono (bianco, che moltiplica la texture); file nascosti al 43% |
| `C_CLOSE`, `C_ON_CLOSE` | pulsante chiudi della finestra sotto il mouse: il rosso di Windows (#C42B1C), simbolo bianco |
| `C_KNOB_ON` | pallino di un interruttore acceso, sul fondo `C_ACCENT` |
| `C_SEL_EDGE_PARENT` | pillola dell'unità che contiene la cartella aperta (`C_SEL_EDGE` al 60%) |
| `C_ACCENT_60` | guida scelta di una scheda trascinata (`C_ACCENT` al 60%) |
| `C_GRAPH_2` | seconda serie di un grafico (scrittura, invio), sola linea sopra l'area `C_ACCENT`: un arancio, #FFA94D scuro, #B35A00 chiaro (sopra 3:1 su `C_INPUT` nei due temi, il minimo per una grafica) |
| `C_CMP_DIFF`, `C_CMP_ONLY` | tinta di una riga che dice una differenza (il confronto tra due cartelle, `docs/z-f/DESIGN.md` §7, «Confrontare»): un ambra (#E8B84A scuro, #E0A830 chiaro) per la voce diversa, un verde (#4AC27A scuro, #1E9E57 chiaro) per la voce che c'è solo da questa parte. Trasparenti (alfa 24 e 22 nello scuro, 64 e 46 nel chiaro) e disegnati sotto il testo, quindi seguono il fondo e lo stato della riga. Sul fondo `C_BG`, `C_TEXT` resta sopra 10:1 nei due temi e `C_DIM` sopra 4,4:1 (nello scuro scende da 5,3 sul fondo senza tinta); la tinta stacca dal fondo di 1,15–1,25:1. Una voce uguale non ha tinta. La tinta non è mai l'unico segnale: lo dice anche il glifo della colonna di mezzo (`docs/z-f/DESIGN.md` §7, «Confrontare») |
| `C_CMP_DIFF_G`, `C_CMP_ONLY_G` | gli stessi due colori, pieni, per i glifi della colonna di mezzo del confronto (≠ ambra, ◂ ▸ verde): la tinta trasparente non si legge come simbolo. Scuro #E8B84A e #4AC27A, chiaro #A9700C e #168048 (più scuri di quelli della tinta, che sul bianco non arrivano a 3:1). Contrasto su `C_BG`: scuro 9,3 e 7,5; chiaro 4,2 e 5,0. *Deciso* (sulle foto a 100%, 175% e 200%, scuro e chiaro) |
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
- **Finestra:** nuova `WINDOW_W` × `WINDOW_H` (1000 × 680), minima `WINDOW_MIN_W` × `WINDOW_MIN_H`
  (420 × 240). Un'app che vuole altre misure le scrive nel suo `id.h`, prima di `theme.h`:
  `ZF_WINDOW_W`, `ZF_WINDOW_H`, `ZF_WINDOW_MIN_W`, `ZF_WINDOW_MIN_H` (in pixel a scala 100%).
- **Immagini ridotte:** per punti, come glifi e icone; un'app che le vuole morbide scrive
  `ZF_IMG_LINEAR` nel suo `id.h` (campionamento lineare di anteprima e miniature, `core/gfx.cpp`).
- **Dove sta la scala** (`UI.scale`, per finestra): viene dal DPI del monitor, `scaleInitial` alla
  creazione (`core/avvio.cpp`) e `WM_DPICHANGED` (`core/loop.cpp`) dopo; `px()` la usa per ogni misura,
  `fontCreate` e `iconSetScaled` per il testo e le icone della shell (16 px a 100%, 28 a 175%, 36 a
  225%), e la cornice (`core/chrome.cpp`) è nostra, quindi la segue. Prima della finestra, per
  misurarla, `scaleSystem` (il DPI del sistema).
- **Scala forzata** (`--scala=<n>`): `scaleForced()` (`core/avvio.cpp`) dà la scala della riga di
  comando, da `SCALE_FORCED_MIN` a `SCALE_FORCED_MAX` (1,0–3,0, la virgola vale come il punto), 0 se
  manca; letta una volta sola, in ogni build del motore. Con lei `scaleInitial` (anche per le finestre a
  comparsa) e `scaleSystem` la danno al posto del DPI, e `WM_DPICHANGED` non cambia `UI.scale`: una
  finestra spostata su un altro schermo resta a quella scala (il `SetWindowPos` col rettangolo suggerito
  da Windows resta, ma con i minimi alla scala forzata). Fuori dai limiti o non un numero: ignorata, e
  nel registro «--scala ignorata». F12 dice «scala forzata».
- **Perché e che cosa non copre:** serve alle prove, perché a DPI 96 l'aspetto a 175% si fotografa con
  `prove/finestra-prova.py` (`WM_DPICHANGED` porta un puntatore a `RECT` che da un altro processo non si
  può mandare). Non copre ciò che disegna Windows (menu della shell, dialoghi, ombra di DWM, bordo della
  finestra): resta a 96. Se un'app la vuole solo nelle build di prova lo decide lei.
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
  `LINE_GAP` (3); a capo dopo l'ultimo spazio che ci sta (`textLineEnd`); un percorso a capo anche
  dopo un `\` (i caratteri di rottura sono un parametro di `textLineEnd`, `L" \\"`; il tooltip di
  [z]f resta a capo solo dopo gli spazi).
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
  - solo dove l'utente guarda (il controllo degli aggiornamenti accanto alla versione): in una finestra
    nascosta o ridotta a icona il motore non chiede frame, per questo e per ogni altra animazione, e
    quando la finestra torna si ridisegna;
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
| pallino dell'interruttore | τ 30 ms |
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
  - **un pulsante che apre solo un menu** (in [z]f i profili) ha una ˅ piccola sull'angolo in basso
    a destra dell'icona (`drawUiIconMenu`, `core/draw.cpp`): dice "tendina" senza una colonna in
    più. Non vale per un pulsante doppio, con un'azione sua e il menu accanto (◨ e la sua ˅): lì
    sono due bersagli;
    - *la ˅:* la stessa ChevronDown delle altre, in `C_DIM`, a `MENU_BADGE_SIZE` del corpo delle
      icone (rasterizzata a quel corpo, non rimpicciolita: resta netta);
    - *dove sta:* entra nel riquadro dell'icona per `MENU_BADGE_IN` della sua larghezza e scende
      `MENU_BADGE_OUT` sotto, perché l'angolo di un'icona è vuoto di rado (in TaskView c'è il
      rettangolo dietro); intorno ha un ritaglio del fondo del pulsante (`MENU_BADGE_CUT`) per le
      icone che lì hanno tratti. Icona e ˅ sono un gruppo, largo `uiIconMenuW`, centrato nel
      pulsante; con un testo accanto, a `GAP_S` dal bordo e il testo dopo;
  - **una scelta attiva:** in un pulsante che sceglie una voce di un menu dove "nessuna" è possibile
    (i profili), una scelta in uso fa l'icona `C_ACCENT`, come ☆; il resto del pulsante (il nome del
    profilo) resta com'è. *Proposta:* dove una voce è sempre scelta (la vista, la posizione
    dell'anteprima) l'icona non cambia, perché l'accento sarebbe sempre acceso e non direbbe niente;
  - il doppio clic ripete il comando solo su ← → ↑ (due passi); su ⚙ ▯ ☆ ˅ ◨, sul pulsante dei
    profili e sui glifi dei gruppi nella banda (☆ Preferiti, il monitor Questo PC, solo a barra
    chiusa) conta come un clic: il secondo clic, con il menu del primo aperto, è scartato;
  - nel pannello delle opzioni il secondo clic conta come un clic, tranne sulla versione e
    sull'icona dell'aggiornamento (aprirebbero la pagina due volte) e su ‹ › dei selettori a due
    valori, posizione dell'anteprima e "Un profilo si apre" (riporterebbero il valore di prima);
  - se il primo clic chiude le opzioni (fuori, ×, Apri cartella), il secondo non va a ciò che c'è
    sotto; chiuse da tastiera (Esc, Ctrl+,) un doppio clic subito dopo vale com'è.
- **Icone:** dal font di icone di Windows (Segoe Fluent Icons, Segoe MDL2 Assets su Windows 10),
  scala di grigi, dimensione 1,15 × testo; codici in `text.cpp` (`IC_*`). Niente immagini nel
  programma. Le icone di file e cartelle restano quelle della shell.
  - **Icona grande della shell** (`iconBigForKey`, `drawIconBig`): `BIG_ICON` (32, al più 64 px alla
    scala), per l'intestazione di un pannello. Le chiavi sono quelle della riga; la shell la dà a
    48 px, quindi sopra i 48 px è un po' ingrandita (la vera icona jumbo di [z]f, `pvBigIcon`, è
    un'altra cosa: l'anteprima). Poche tessere che girano (una riga in cima all'atlante): serve per
    un'icona alla volta; finché non arriva dal thread non si disegna niente.
- **Avvisi** (`notice`, disegnati da `drawNotice` in `core/notice.h`): una riga a sinistra nella
  barra di stato.
  - informazione in `C_ACCENT` per 2,5 s, errore in `C_ERR` per 4 s (un'app cambia l'errore con
    `ZF_NOTICE_ERROR`, in ms, nel suo `id.h`);
  - un avviso può avere un'icona prima del testo (`IC_*`, per ciò che il font del testo non ha: lo
    scudo `IC_SHIELD` dei diritti di amministratore): larga quanto l'altezza del testo e centrata
    nella barra come le icone della barra di stato, dello stesso colore del testo, che la segue a
    `GAP_S`;
  - ogni azione che non ha un effetto visibile immediato dà un avviso ("Percorso copiato", "Aggiunta ai preferiti");
  - copiare negli appunti non riesce sempre (un altro programma li tiene aperti): l'esito arriva da
    un thread e l'avviso lo dà `clipSetNotice` (il testo è quello comune: "Impossibile copiare il
    percorso: gli appunti sono aperti da rdpclip.exe (codice 5)"), solo per l'ultima copia chiesta.
  - Lo stesso per incollare: se gli appunti restano occupati, Ctrl+V in una casella lo dice con
    `clipTextNotice` ("Impossibile incollare: gli appunti sono aperti da …"), solo per l'ultima richiesta.
- **Conferma sul posto** (`confirm*`, `UI.confirm`, `core/draw.cpp`): niente finestre di dialogo
  (§1, "Mai interrompere"). Il primo gesto cambia l'elemento in una domanda in `C_ERR` ("Elimina?",
  "Togli?"), a destra del nome o accanto al glifo, che l'app disegna con `confirmDraw`; il secondo la
  conferma, con un clic sulla domanda (`confirmAt`) o con il tasto che l'ha chiesta. Una sola per
  finestra, con le stesse regole in ogni app:
  - **si annulla** uscendo dall'elemento o dalla finestra col mouse (`confirmHover`), con Esc o con
    un altro tasto (`confirmKey`), premendo altro (`confirmPress`: solo un clic sulla domanda
    conferma). `confirmCancel` per ciò che l'app sa annullare da sé;
  - un tasto **tenuto premuto** non annulla né conferma (la ripetizione automatica non conta);
  - un **modificatore da solo** (Maiusc, Ctrl, Alt, il tasto Windows: `keyIsModifier`) non annulla:
    nessuno vuole annullare con Maiusc, e Win+Maiusc+S con «Elimina?» aperto lascia la domanda;
  - il secondo clic di un **doppio clic** non conferma e non annulla: il primo ha armato.
- **Barra laterale** (`sidebar*`, `UI.sidebar`, `core/sidebar.cpp`): la colonna a sinistra della
  finestra, sotto le righe in alto e fino in fondo; le barre in fondo stanno alla sua destra. Il
  motore la disegna e ne tiene lo stato; il contenuto (sezioni, voci, che cosa fa un clic) è dell'app.
  - **superficie** `C_TABBAR` con il bordo di 1 px a destra, `C_LINE` (`C_SEL_EDGE` mentre si
    trascina); larghezza `SIDE_W` (210), da `SIDE_MIN` (150) al 35% della finestra (`SIDE_MAX`) e a
    quello che lascia l'app; ricordata in `impostazioni.txt` (`barra_laterale_larghezza`), per
    finestra. Il bordo si trascina con il gesto dei bordi della tabella (fascia `COL_GRIP` per lato,
    cursore ↔, Esc torna a prima, si salva al rilascio); doppio clic: la larghezza predefinita;
  - **si nasconde** (in [z]f ▯ e la sua scorciatoia): `barra_laterale`, per finestra. Questa e
    `barra_laterale_larghezza` ci sono in `impostazioni.txt` solo in un'app che ha la barra laterale
    del motore;
  - **titolo di sezione** alto `SIDE_SECTION_H` righe: il nome in `C_DIM` (`C_TEXT` sotto il mouse)
    e a destra la freccia ˅ (aperta) o › (chiusa) in `C_FAINT` (`C_DIM` sotto il mouse); il clic
    apre e chiude, e l'app lo ricorda. La stessa colonna delle frecce serve a una voce che apre un
    ramo e a ciò che l'app mette in fondo alla voce;
  - **glifo del titolo** (facoltativo, `sidebarSection(…, glyph)`, un codice `IC_*` del font di
    icone): prima del nome, nella colonna delle icone delle voci (riquadro largo `I.size` a
    `SIDE_PAD`), del colore del nome (`C_DIM`, `C_TEXT` sotto il mouse). Il nome parte dopo il
    riquadro più `GAP_M`, dove parte quello di una voce senza rientro; senza glifo parte a
    `SIDE_PAD`;
  - **voce** alta una riga, margine `SIDE_PAD`, rientro `SIDE_INDENT` per un livello dell'albero:
    icona della shell e nome in `C_DIM`; la corrente ha il fondo `C_SEL`, il nome in `C_TEXT` e la
    pillola `C_SEL_EDGE` (`PILL_W`, alta mezza riga); una voce che contiene la corrente ha solo la
    pillola, `C_SEL_EDGE_PARENT`. Il fondo sotto il mouse (`C_HOVER`) entra in dissolvenza, largo
    quanto la barra anche per le voci rientrate. Il nome si accorcia con "…", o tiene le sue ultime
    lettere (in [z]f " (C:)");
  - **glifo della voce** (facoltativo, `SidebarRow::glyph`, un codice `IC_*`): al posto dell'icona
    della shell, nello stesso riquadro e con lo stesso rientro; `C_DIM`, `C_TEXT` sulla corrente;
  - **testo a destra** in `C_DIM` (`C_DIM_SEL` sulla corrente) e **barra d'uso** sotto il nome,
    alta `EDGE`, dal nome al margine, con le estremità arrotondate: binario `C_LINE`, pieno
    `C_SCROLL`, `C_ERR` oltre il 90%. Con la barra, nome e testo salgono di `GAP_XS`;
  - una sezione senza voci può avere una **nota** in `C_DIM` (in [z]f la scorciatoia che aggiunge un
    preferito);
  - **la rotellina** scorre la barra se il contenuto non ci sta; la voce che arriva sotto il mouse
    fermo prende l'hover;
  - **le opzioni sono in basso a sinistra**: ⚙ sta sempre in basso a sinistra, in ogni app che ha
    le opzioni. Un'app che le ha lo chiede a `sidebarLayout`; una senza resta com'è:
    - **barra in fondo** alta come le barre in fondo delle app (`UI.statusH`), `C_TABBAR` con la
      linea `C_LINE` sopra, continua con quella delle barre in fondo; le voci finiscono sopra e la
      barra copre ciò che scorre sotto. ⚙ a sinistra, `IC_SETTINGS` in `C_TEXT`, con il fondo
      `C_HOVER_STRONG` in dissolvenza sotto il mouse (come i pulsanti della barra del titolo); il
      pallino `C_ACCENT` se c'è una versione nuova pronta; il tooltip "Opzioni" (in un'app senza
      opzioni dice ciò che ⚙ apre) con la scorciatoia dell'app e, col pallino, che cosa c'è da fare;
    - **banda** a barra nascosta: una colonna larga quanto un pulsante della barra del titolo
      (`UI.tabH`), superficie e bordo della barra, ⚙ in fondo nello stesso punto; niente voci né
      bordo da trascinare. In alto lo spazio è dell'app, per i pulsanti che ci disegna; il
      contenuto dell'app comincia dopo la banda;
    - **«dentro la barra»:** `sidebarIn` vale solo per le voci (sopra la barra in fondo, a barra
      aperta): né il piede con ⚙ né la banda ne fanno parte. Un'app che prova `x < sidebar.w` per
      i clic della barra chiede prima `sidebarOptionsAt` (come [z]f), o passa da `sidebarIn`; l'hover
      di ⚙ si rifà a ogni `sidebarLayout`, dall'ultimo punto dato a `sidebarOptionsHover`.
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
  - lo chiude Esc o un altro tasto, ma non Shift, Ctrl, Alt e il tasto Windows da soli (`keyIsModifier`):
    Shift tenuto al clic su una voce ("Sposta nel Cestino") non deve chiuderlo prima del clic;
  - **voci a spunta che non chiudono** (`MenuItem::keep`, il menu del filtro di una colonna): il
    clic, Invio o Spazio cambiano la spunta della voce e il menu resta aperto, con la voce ancora
    attiva, per sceglierne altre; lo chiudono Esc, un altro tasto (non un modificatore da solo) o il clic fuori. Il doppio clic
    sulla voce conta come due clic. Si usano solo dove si sceglie più di un valore insieme; le scelte
    singole (vista, posizione dell'anteprima, colonne da mostrare) chiudono il menu come sempre.
- **Menu con ricerca** (`PopupMenu::search`): per un elenco lungo (decine o centinaia di
  voci) il menu ha in cima una casella, che **la chiede sempre l'app** (nessuna soglia nel motore: i
  menu corti restano come sono). Stesso pannello, stesse voci e stessa dissolvenza del menu di elenco;
  - la casella è una `TextField` alta una voce, con `MENU_PAD_Y` di margine attorno e il suggerimento
    «Cerca…» a casella vuota; le voci cominciano sotto. Il clic sulla casella mette il cursore e non
    chiude il menu;
  - **misure:** larghezza fra `MENU_SEARCH_W_MIN` e `MENU_SEARCH_W_MAX` (220 e 420), misurata su tutte
    le voci e che non cambia scrivendo; al massimo `MENU_SEARCH_ROWS` (16) voci, o `maxRows` dell'app,
    oltre le quali scorre con la barra di sempre. **Anche l'altezza è quella di tutte le voci e non
    cambia scrivendo**: il menu non si muove né salta; con poche voci restano righe vuote;
  - scrivendo restano le voci che hanno il testo nell'etichetta o nel testo a destra, senza badare alle
    maiuscole; le lettere trovate in `C_ACCENT` (`drawTextMarked`); senza testo ci sono tutte, i
    separatori compresi, con il testo nessun separatore. Le voci spente restano, spente e senza lettere
    segnate. Nessuna voce: «Nessun risultato» in `C_FAINT`;
  - la prima voce attiva rimasta è evidenziata a ogni cambio del testo (Invio la sceglie), senza
    dissolvenza dalla voce di prima;
  - tasti: lettere e modifica del testo (frecce sinistra e destra, Canc, Ctrl+A/C/X/V) alla casella;
    frecce su e giù, PagSu/PagGiù, Home, Fine e Invio alle voci rimaste (Spazio è una lettera); Esc
    chiude, e non chiude nient'altro; la prima freccia su, senza voce attiva, va all'ultima;
  - la casella è una casella di testo (§7): il clic mette il cursore e il doppio clic seleziona la parola;
    il mouse fuori da una voce attiva (la casella, una voce spenta, fuori dal menu) non toglie la voce attiva;
  - l'app può riordinare o aggiungere voci dopo ogni cambio del testo (`appMenuQuery`).
- **Menu a comparsa** (`popupMenuRun`, `core/popup.cpp`): il menu fuori da ogni finestra dell'app, in
  una finestra sua senza bordo, per quando l'app non ha una finestra dove aprirlo (il menu
  dell'icona nell'area di notifica). Stesso pannello, stesse voci e stesso disegno degli altri menu,
  con la ricerca se l'app la chiede (`PopupMenuReq::search`); cambia solo il contorno:
  - **la finestra:** palette e fondo del menu (`C_MENU`), angoli arrotondati e nessun bordo di Windows,
    l'ombra di `drawPanel` come gli altri pannelli (la finestra è trasparente intorno al pannello),
    sempre sopra le altre e fuori dalla barra delle applicazioni. Compare già disegnata, senza
    dissolvenza: è la finestra a comparire, non il pannello. Se Windows non dà la trasparenza, la
    finestra è opaca, con gli angoli e l'ombra che Windows 11 dà loro;
  - **dove sta:** a destra e sotto il punto dello schermo, o dall'altra parte del punto se non ci sta,
    dentro l'area di lavoro dello **schermo del punto** (scala e DPI di quello); le voci che non ci
    stanno scorrono come in ogni menu lungo;
  - **tastiera e mouse:** prende la tastiera (Su, Giù, Invio, Esc, le lettere della ricerca) e cattura
    il mouse: un clic fuori la chiude, e il rilascio degli altri pulsanti non fa niente. La chiudono
    anche Esc, un altro tasto (anche con la ricerca ogni Alt+tasto, F10 e Alt+F4; non Alt, Alt+Maiusc
    e il tasto Windows da soli, né i codici Alt col tastierino, che scrivono nella casella), un'altra finestra davanti, la
    scheda video persa (non si recupera) e il primo piano negato da Windows (senza, la tastiera
    andrebbe altrove);
  - **i gesti fermi:** il mouse fermo non toglie la voce attiva (nemmeno con la rotellina fuori dal
    menu); Invio, o Spazio senza la ricerca, tenuto premuto non sceglie;
  - **la scelta** arriva dopo la chiusura (`PopupMenuReq::chosen`: l'`id` della voce, 0 se non ce n'è),
    sul thread che ha chiamato: lo esegue l'app lì, a finestra sparita (quella dell'app può prendere
    il fuoco senza che il menu lo ritolga). L'app lo fa girare su un thread (`workStart`) e riceve il
    risultato con `workPost`; ne vive uno solo per processo (un secondo torna subito, senza aprire
    niente); ogni app include `core/popup.cpp`;
  - **niente di quello dell'app:** nessun tooltip, nessun avviso, nessuna dissolvenza d'ingresso (quella
    della voce attiva c'è, e segue `animazioni`: `PopupMenuReq::animations`), nessun richiamo
    dell'app (il suo stato su quel thread non c'è: `UI.popupWin`). Le icone di una voce sono semplici
    (`PopupItem::icon`: cartella, unità, spunta, file, con il percorso; `slow` per un'unità di rete o
    ottica); i dettagli di un'app (le
    icone del suo elenco) non ci sono. Un file con l'icona sua che la shell non dà (di solito non c'è
    più) mostra quella del tipo, come nella barra laterale; mentre la sua arriva il posto resta vuoto;
  - **grafica:** il dispositivo del processo se c'è, se no un WARP creato per la finestra e liberato con
    lei. Il primo frame si conta dalla
    richiesta, o dalla creazione del processo se il processo è partito solo per il menu: nel
    registro, «menu a comparsa: primo frame». Misure di riferimento nell'ARCHITETTURA.
- **Avviso a comparsa** (`popupNoticeShow`, `core/popup.cpp`): un avviso fuori da ogni finestra
  dell'app, per quando l'app non ne ha una dove darlo (un'app con la sola icona nell'area di
  notifica). È l'unico elemento della suite che compare fuori dalla finestra senza essere stato
  chiesto da un gesto: per questo non prende **mai** il fuoco né la tastiera (§1, "Mai interrompere":
  chi scrive altrove continua a scrivere). Il contenuto è quello di `notice()`, stesso testo, stessi
  colori e stessa durata (`C_ACCENT` 2,5 s per un'informazione, `C_ERR` 4 s per un errore, icona
  facoltativa), disegnato da `drawNotice`:
  - **la finestra:** palette, fondo, contorno e ombra di un pannello (`drawPanel`), angoli
    arrotondati e nessun bordo di Windows, come il menu a comparsa (trasparente intorno, opaca se
    Windows non dà la trasparenza), sempre sopra le altre e fuori dalla barra delle applicazioni;
    `WS_EX_NOACTIVATE` e `WM_MOUSEACTIVATE` che la rifiuta, nessuna cattura del mouse.
    Compare già disegnata, senza dissolvenza (è la finestra a comparire, come il menu a comparsa);
  - **dove sta:** in basso a destra dell'area di lavoro dello **schermo principale**, a
    `POPNOTICE_MARGIN` (16) dall'angolo. L'angolo è uno solo nel codice (`popupNoticePlace`): in futuro
    potrà essere un'opzione dell'utente, come la durata, ma oggi non lo è;
  - **più avvisi:** una finestra sola, una riga per avviso (il più vecchio in alto, il nuovo in basso, vicino
    all'angolo). Cresce verso l'alto: il bordo in basso non si muove. Larga quanto l'avviso più largo,
    fra `POPNOTICE_W_MIN` e `POPNOTICE_W_MAX` (220 e 420); al massimo `POPNOTICE_ROWS` (5) righe, oltre le
    quali sparisce la più vecchia. Ogni riga scade per conto suo; senza più righe la finestra si chiude;
  - **mouse sopra:** finché il mouse è sulla finestra nessun avviso scade, e il tempo passato sopra
    non conta (a mouse uscito ognuno ha ancora il suo tempo: l'uscita è contata al momento in cui
    avviene; se la finestra si sposta sotto il mouse fermo, si vede entro `POPNOTICE_POLL`, 100 ms).
    La riga sotto il mouse si accende come la voce di un menu (`drawPanelItem`, con la dissolvenza
    di sempre, che segue `animazioni`);
  - **il clic:** **un clic sinistro toglie la riga**, uno per clic; solo il secondo clic di un
    doppio clic di Windows sulla stessa riga non fa niente (non toglie l'avviso che è sceso sotto il
    mouse); un terzo clic, anche veloce, è un clic nuovo e toglie la riga. Gli altri pulsanti non fanno niente;
  - **la riga:** alta quanto il testo più `POPNOTICE_ROW_PAD` (10), con `GAP_S` sopra la prima e sotto
    l'ultima; il testo comincia a `PAD_X`. La finestra non ha il pannello F12: la misura è nel registro;
  - **chi lo chiede:** un thread qualsiasi, anche quello dell'interfaccia: `popupNoticeShow` mette la
    richiesta in coda e non aspetta niente (nessun lock tenuto più del tempo di spostare un vettore). La
    finestra ha un thread suo, che nasce col primo avviso e finisce con l'ultimo. La finestra sparisce col
    processo: chi sta per finire aspetta che `popupNoticeBusy` sia falso (un avviso a schermo, o in
    attesa di comparire), senza leggere lo stato del motore. Il carattere, la
    dimensione e le animazioni sono quelli della richiesta con cui nasce la finestra (`PopupNoticeReq`);
  - **niente di quello dell'app:** nessun tooltip né richiamo (il suo stato su quel thread non c'è: `UI.popupWin`,
    `UI.noticeWin`); grafica come il menu a comparsa (il dispositivo del processo se c'è, se no un WARP suo).
    Il primo frame si conta dalla richiesta: nel registro, «avviso a comparsa: primo frame». Ogni app
    include `core/popup.cpp`.
- **Icona nell'area di notifica** (`core/tray.cpp`): l'icona di un'app che sta accesa senza una
  finestra, o accanto alle sue finestre; il suo menu è il menu a comparsa (sopra). Comune a ogni app che
  la usa, così il gesto è lo stesso:
  - **l'icona e il tooltip** li dà l'app: l'icona piccola dell'exe alla misura dello schermo e il
    nome dell'app. Una per app e per sessione (se un altro processo ha già l'icona, non se ne fa una seconda),
    e si toglie (`NIM_DELETE`) quando l'app la ferma o il processo finisce;
  - **il gesto:** il clic sinistro, il tasto destro e la tastiera (Invio, Spazio o il tasto Menu sull'icona)
    arrivano all'app con il punto dello schermo dell'icona (dove l'utente ha cliccato, con la scala
    di quello schermo): di solito aprono il menu a comparsa, e un secondo clic non ne apre un
    secondo (lo garantisce l'app: il menu a comparsa del motore ne vive uno solo per processo);
  - **dalla tastiera** (Invio, Spazio o il tasto Menu sull'icona) il menu ha evidenziata la prima voce attiva, come
    ogni menu aperto dalla tastiera (`g_trayByKey` durante `appTrayClick`, che l'app passa a
    `PopupMenuReq::byKey`); Windows manda gli stessi messaggi del clic e del destro, e la tastiera si riconosce
    dal cursore lontano dall'icona (`trayKeyGesture`): col cursore fermo sull'icona il menu si apre
    come dal mouse. Il contrario, un clic del mouse (anche il destro) col cursore spostato lontano prima
    che il messaggio arrivi, vale come tastiera: la prima voce evidenziata, nient'altro;
  - **non interrompe:** nessuna finestra sua, nessun dialogo, nessun fuoco preso (§1, "Mai interrompere"): compare
    solo l'icona, e il menu a un gesto dell'utente;
  - **sempre presente:** se Explorer si riavvia l'icona si rimette da sola; se all'accesso l'area di notifica
    non è ancora pronta riprova ogni 3 s, al massimo 20 volte, poi resta, senza timer né CPU, ad aspettare `TaskbarCreated`, senza avvisi;
  - **leggera:** un processo che tiene solo l'icona (`trayRun`) non avvia tema, Direct3D né thread di lavoro;
    se la DLL di Direct3D è a caricamento ritardato nemmeno si carica (da misurare nel processo dell'app); le
    misure sono nell'ARCHITETTURA.
- **Tooltip:**
  - pannello `C_MENU`: titolo in `C_TEXT`, se serve su più righe; poi coppie etichetta (`C_DIM`) / valore (`C_TEXT`); le note senza etichetta in `C_DIM`;
  - larghezza massima `TIP_MAX_W` (520).
- **Casella di testo:** fondo `C_INPUT`, selezione `C_SEL_TEXT`, margine interno `FIELD_PAD` (6).
  Una sola implementazione (`TextField`) per rinomina, ricerca delle opzioni, "Vai a" e
  ogni campo futuro. Il suggerimento a casella vuota è in `C_FAINT`, `GAP_S` dopo il cursore.
  In un pannello compare e sparisce con lui: la dissolvenza (`drawField`, `alpha`) vale per fondo,
  testo, selezione e cursore.
  - **Senza la tastiera della finestra** (davanti c'è altro: un'applicazione, un dialogo, un menu a
    comparsa) nessuna casella disegna il cursore: rinomina, ricerca, "Vai a", nome del profilo, ricerca
    dei menu, campo del filtro. Il cursore dice dove va ciò che si scrive; testo e selezione restano, e
    torna con la tastiera (`drawField`, `UI.keysAway`).
  - **Col mouse** come le caselle di Windows: sopra il cursore per scrivere (`IDC_IBEAM`); il clic
    mette il cursore tra le due lettere più vicine (con Maiusc allunga la selezione), trascinando si
    seleziona, il doppio clic seleziona la parola (tra i separatori di Ctrl+frecce). La tastiera
    resta a chi l'aveva; nel campo del filtro della tabella passa alla casella ("La tabella").
  - **Un carattere fuori dal piano base** (gran parte delle emoji: due unità di testo) non si
    spezza: clic, frecce, Backspace e Canc non si fermano in mezzo. Le emoji composte di più
    caratteri (bandiere, famiglie) si tolgono un pezzo per volta.
- **Barra di scorrimento:** solo il cursore, `C_SCROLL`, largo `SCROLL_W` (10) con margine; alto
  almeno `THUMB_MIN` (24). Nelle liste (la tabella) il cursore si prende e segue il mouse; un clic
  sulla traccia lo porta lì, centrato sotto il mouse, e lo prende, così si continua a trascinare.
  Esc durante il trascinamento torna allo scorrimento di prima.
- **La tabella** (`core/table.h`, `core/table-cols.cpp`, `core/table-rows.cpp`): righe, colonne,
  intestazione, filtri e gruppi, uguali in ogni app. Quali colonne ci sono, i loro valori, i testi
  e dove si ricordano le scelte li dice il DESIGN dell'app (in [z]f §7, "Lista").
  - **righe** alte una riga: icona a `PAD_X`, poi la prima colonna (il nome), poi le altre; lo sfondo
    di hover e selezione è arrotondato `R_S`, con un margine di `GAP_S` ai lati (stati in §6); i
    testi delle altre colonne in `C_DIM` (`C_DIM_SEL` sulla selezione). Virtualizzata: si
    disegnano solo le righe visibili;
  - **righe che mancano** (la mappa dei posti, `TableState::slot`): una lista che ne allinea
    un'altra (in [z]f il confronto tra due cartelle, DESIGN di [z]f §10) può avere un posto senza
    voce, una riga vuota. Le righe vuote non sono voci: il cursore, le frecce (che le saltano), la
    selezione e i conteggi non le vedono. Come si disegna una riga vuota lo dice l'app;
  - **posti:** lo scorrimento, la barra di scorrimento e le intestazioni dei gruppi misurano in
    posti, così le due liste restano allineate. Solo con una voce per linea (Dettagli): con più voci
    per linea o con across la mappa non conta;
  - **cursore** (§6) che scivola tra le voci (`TAU_CURSOR`); con una lista nuova o un salto più
    lungo di una volta e mezza la lista si sposta e basta. Senza la tastiera non si vede, e quando
    torna compare dov'è, senza scivolare;
  - **colonne:** la prima prende lo spazio che avanza, le altre stanno a destra nell'ordine
    dell'app, larghe quanto scelto (minimo `COL_MIN`); con la finestra stretta cedono una dopo
    l'altra fino al minimo, nell'ordine dell'app. Il minimo è `COL_MIN`, o quello che l'app dà a una
    colonna (`TableLayout::colMin`) se troncata direbbe il falso, come un numero senza
    l'unità; trascinando il bordo si scende comunque fino a `COL_MIN` (*Proposta*). Lo spazio tra
    due testi sta nella colonna di sinistra, tranne dopo una allineata a destra, dove sta in quella
    di destra;
    - **colonne che non stanno nemmeno al minimo**, in un'app che lo accende
      (`TableCols::hideUnfit`): si nascondono una alla volta, nello stesso ordine in cui cedono,
      invece di restare troncate; lo spazio che lasciano torna alle altre; la prima non si nasconde
      mai. Senza, ogni colonna resta, troncata.
      - Una colonna con un filtro cede per ultima, perché il suo filtro resti in vista: si nasconde
        solo quando non ce ne sono altre da nascondere. Tolto il filtro (anche con «Tutti», a menu
        aperto) la colonna cede subito come le altre, e se non ci sta sparisce.
      - Le colonne nascoste restano spuntate nel menu delle colonne: la scelta non cambia e tornano
        da sole, nell'ordine inverso, quando lo spazio c'è.
      - Finché non si vedono non hanno bordo né imbuto e la freccia dell'ordine, se era la loro, sta
        sulla prima; l'ordine resta, e resta anche il loro filtro (*Proposta*);
    - una colonna che sparisce mentre se ne trascina il bordo non cambia larghezza;
  - **intestazione:** testo `C_DIM`, freccia ↑/↓ sulla colonna di ordinamento (sulla prima se
    quella non si vede). Clic per ordinare, di nuovo per invertire; il primo clic parte dal più
    grande o recente nelle colonne che l'app dice (date, dimensioni), dalla A nelle altre. Tooltip:
    "Ordina per …", l'ordine attuale se è quella colonna, "Tasto destro: colonne da mostrare e
    raggruppamento";
  - **menu delle colonne** (tasto destro sull'intestazione): le colonne dopo la prima, con la
    spunta su quelle scelte; il clic ne mostra o nasconde una. La prima non c'è: si vede
    sempre.
    - In un'app che nasconde le colonne per spazio, la voce di una colonna che non ci sta, spuntata
      o no, dice «non ci sta» a destra, al posto della scorciatoia: si capisce prima di cliccare,
      senza avvisi.
    - Nascondere dal menu la colonna per cui la lista è ordinata la riordina per la prima dalla A
      (la freccia non resta sulla prima con le voci in un altro ordine).
    - Nascondere dal menu una colonna ne toglie il filtro (un filtro che non si vede non resta);
  - **bordi tra le colonne** (a sinistra di ogni colonna dopo la prima), a metà dello spazio tra i
    testi; si afferrano solo qui, in una fascia di `COL_GRIP` (4) per lato. Sopra la fascia:
    cursore ↔ di Windows e una linea verticale 1 px `C_LINE`, `C_SEL_EDGE` mentre la si trascina.
    Un clic sulla fascia non ordina.
    - ogni bordo comanda la colonna alla sua destra e segue il mouse (le colonne a sinistra si
      spostano intere); Esc durante il trascinamento rimette la larghezza di prima;
    - doppio clic sul bordo: la colonna si adatta al testo più largo tra intestazione (con la
      freccia) e voci della vista;
    - le larghezze valgono per tutte le liste della finestra e si salvano al rilascio;
    - una misura trascinata riapre identica, a ogni scala: si tiene e si scrive lo stesso numero, in
      px al 100%, intero quando basta e se no con un decimale ("380.3"). Vale per ogni bordo che si
      trascina, anche dell'app (`edgeChosen`, `edgeText`, `edgeRead`, `core/table-cols.cpp`).
      *Proposta* il decimale;
  - **filtro per colonna** (le colonne che l'app dice): col mouse sopra l'intestazione compare
    accanto al titolo l'**imbuto** (Filter, `C_DIM`, lo stesso del campo del filtro), a `GAP_XS`
    dal testo: a destra del titolo, a sinistra in una colonna allineata a destra, così il titolo
    non si sposta mai.
    - sopra l'imbuto il fondo `C_HOVER`, arrotondato `R_S`, e l'imbuto in `C_TEXT`, come i
      pulsanti a icona; il fondo resta finché il suo menu è aperto;
    - il clic sull'imbuto apre sotto l'intestazione, allineato a lui, il **menu del filtro**; il
      clic sul resto del titolo ordina;
    - tooltip "Filtra per …", con i valori scelti se la colonna filtra, nell'ordine del menu (non
      in quello dei clic);
  - **menu del filtro:** prima "Tutti", poi i valori presenti tra le voci, ognuno col numero di
    voci a destra (al posto della scorciatoia, `C_DIM`) e la spunta se è scelto; "Tutti" ha la
    spunta quando la colonna non filtra.
    - il numero conta le voci che passano gli altri filtri (per testo e delle altre colonne), non
      quello della colonna stessa: così non cambia mentre si spunta;
    - il clic su un valore lo aggiunge o lo toglie e **il menu resta aperto** (voci a spunta, qui
      sopra, "Menu contestuale"); la lista cambia subito. Si vedono le voci con almeno uno dei
      valori scelti; togliere l'ultimo, o "Tutti", toglie il filtro della colonna;
    - un valore scelto che non c'è più (dopo una ricarica) resta nel menu con 0, per poterlo
      togliere;
    - niente separatori, così un elenco lungo scorre;
  - **colonna filtrata:** imbuto e titolo in `C_ACCENT` (il colore del filtro, come la
    sottolineatura del campo) e l'imbuto sempre visibile, anche senza il mouse. Più colonne
    filtrate valgono tutte insieme, e insieme al filtro per testo; Esc toglie prima il filtro per
    testo, poi quelli delle colonne. Con un filtro e nessun risultato la lista dice "Nessun
    risultato per il filtro";
  - **Raggruppa per…** (ultima voce del menu delle colonne, dopo un separatore): apre al suo posto
    il menu dei gruppi, con "Nessun gruppo", le colonne che raggruppano (non una in cui una voce
    sta in più valori) e la spunta sulla scelta attuale (una scelta sola: il clic chiude il menu).
    Si può raggruppare per una colonna che non si vede: il valore lo dice l'intestazione del
    gruppo;
  - **gruppi:** le voci si dividono per il valore della colonna scelta, con i valori e le parole
    del menu del filtro. Un gruppo c'è solo se ha voci (dopo i filtri).
    - **ordine:** quello del menu del filtro; se la lista è ordinata per la stessa colonna nel
      verso opposto, anche i gruppi si rovesciano. Dentro un gruppo le voci seguono l'ordinamento
      della lista;
    - **intestazione del gruppo:** alta una riga, larga quanto lo sfondo delle righe, come il
      titolo di una sezione della barra laterale: freccia ˅ (aperto) o › (chiuso) in `C_FAINT`
      nella colonna delle icone, il valore in `C_DIM` nella colonna dei nomi, poi " · " e il numero
      di voci in `C_DIM`; sotto il mouse nome in `C_TEXT` e freccia in `C_DIM`, senza fondo (il
      titolo che apre e chiude è un componente: vedi più sotto);
    - **posto dei gruppi:** prima di ogni gruppo tranne il primo, `GROUP_GAP` (8) di spazio vuoto
      lungo l'asse dello scorrimento. L'intestazione è una riga a sé sopra le voci del gruppo, che
      cominciano su una riga nuova; in una lista che scorre in orizzontale (in [z]f Elenco) la
      prima riga in alto è delle intestazioni: ogni gruppo comincia una colonna nuova, con
      l'intestazione larga quanto le sue colonne;
    - **chiudere e aprire:** clic sull'intestazione (il doppio clic conta come un clic, come ˅ dei
      titoli della barra laterale). Un gruppo chiuso mostra solo l'intestazione e le sue voci
      escono dalla vista come col filtro: non sono selezionate, Ctrl+A e il rettangolo non le
      prendono, i contatori non le contano (se erano le sole selezionate, si seleziona la voce al
      cursore); il numero sull'intestazione resta. Tooltip: il valore, le voci, "Clic: chiudi il
      gruppo" (o "apri");
    - **lista e cursore alla chiusura:** la lista non scorre (l'intestazione resta sotto il
      mouse); il cursore di un gruppo che si chiude passa alla prima voce dei gruppi dopo
      (all'ultima dei gruppi prima, se dopo sono tutti chiusi). Il clic vale al rilascio, se non è
      partito il rettangolo, anche se intanto la lista si è ricaricata (vale il gruppo, non la sua
      posizione);
    - sull'intestazione il tasto destro apre il menu dello sfondo e il rettangolo parte come dallo
      spazio vuoto: non è una voce;
    - **tastiera:** il cursore sta solo sulle voci; le frecce passano da un gruppo all'altro
      saltando le intestazioni (la linea accanto, nella stessa posizione o nell'ultima voce se è
      più corta); PagSu e PagGiù contano anche intestazioni e spazi. Salendo si mostra anche
      l'intestazione del gruppo della voce; Home porta la lista fino in cima e Fine fino in fondo,
      così si vedono anche le intestazioni dei gruppi chiusi prima del primo aperto e dopo l'ultimo.
      Da tastiera i gruppi non si chiudono: i tasti senza modificatori scrivono nel filtro;
  - **campo del filtro** a sinistra nella barra in fondo, a `GAP_S` dall'inizio della lista: largo
    `FILTER_W` (al massimo `FILTER_MAX` della barra), ma mai sopra i contatori, a `GAP_L` da loro;
    con la lista tanto stretta da lasciargli meno di `FILTER_MIN` (2) altezze del campo non si
    disegna (il filtro si scrive lo stesso);
  - **aspetto del campo del filtro:** fondo `C_INPUT`; l'imbuto sta nella colonna delle
    icone della lista e il testo in quella dei nomi; vuoto mostra "Filtra N elementi…" in
    `C_FAINT`, con il punto delle migliaia, "+" se la lista è letta in parte e il singolare per una
    ("Filtra 1 elemento…"). N lo dà l'app, ed è lo stesso numero del conteggio in fondo: la lista può
    mostrare anche righe che il conteggio non ha (in [z]t i processi finiti); con zero righe niente
    suggerimento.
    - Attivo ha la sottolineatura `C_ACCENT` e la × per toglierlo.
    - In un campo tanto stretto che la × lascerebbe al testo meno di un'altezza di testo, la × non
      c'è (Esc toglie il filtro lo stesso: il testo conta più di lei);
  - **parola del conteggio:** "elemento" ed "elementi"; un'app può darne altre due, singolare e
    plurale, per le sue voci ("Filtra 12 righe…");
  - **scrivere nel filtro:** in qualsiasi punto della lista (§8, "Digitare filtra subito");
  - **campo come casella:** un clic sul campo, e solo quello, gli dà la tastiera. Diventa una
    casella di testo (sopra) con il filtro scritto e il cursore dove si è cliccato. Il filtro cambia a
    ogni lettera; se lo cambia l'app (un'altra scheda, un'altra cartella) la casella lo segue.
    - alla casella vanno le lettere, ← →, Home, Fine, Canc, Backspace (anche con Ctrl e Maiusc)
      e Ctrl+A, C, X, V; Ctrl+Z e Ctrl+Y non fanno niente;
    - alla lista restano Su, Giù, PagSu, PagGiù, Invio e le altre scorciatoie;
    - Esc vuota il filtro e ridà la tastiera alla lista; un clic fuori dal campo la ridà e lascia il
      filtro (spostare la finestra dalla cornice no, come in Windows); la × vuota il filtro senza
      dare né togliere la tastiera;
    - con la tastiera il campo ha la sottolineatura `C_ACCENT` anche vuoto, e il suggerimento
      resta, `GAP_S` dopo il cursore, senza i puntini; un campo che non si disegna la perde;
    - **quando ciò che si scrive non va nel campo, il suo cursore non si disegna**, né nella casella
      né quello dopo il testo scritto dalla lista: con un menu o un menu a comparsa aperto, con un
      pannello (le opzioni, «Vai a»), durante una rinomina (se i tasti sono suoi), nel campo dell'altro
      riquadro o dell'altra lista, e con la finestra senza tastiera (un'altra applicazione davanti).
      Un solo cursore dice dove finisce quello che scrivi. Se ne va solo il cursore: per questa regola
      il campo non perde la tastiera, e il cursore torna quando tornano i tasti;
    - durante un gesto del mouse (un bordo, una barra di scorrimento) e con «Sposta» e «Ridimensiona»
      del menu di sistema il cursore resta, anche se ciò che si scrive si scarta;
  - **tooltip del campo:** "Filtro" ("Filtro: …" con il filtro scritto), come si filtra, «Clic per
    modificare il testo» su una riga sua (lo scrive `tableTipFilter`, non l'app: con il resto della
    frase passerebbe la larghezza del tooltip), "Togli il filtro" con i tasti e la ×, salvo quando il
    campo è troppo stretto per averla.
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
    dell'aggiornamento (cliccabile, vedi `docs/z-f/DESIGN.md` §7, "Versione e aggiornamento"). La
    riga è del motore (`updRowLayout`, `updRowDraw`, `updRowAt`, `updClick`, `updOpenRelease`): un'app
    senza pannello delle opzioni la mette in un pannellino suo sopra il ⚙. Gli avvisi di una versione
    nuova dicono il posto in cui si clicca in quell'app (`appUpdatePlace`, in [z]f "dalle opzioni"),
    prima del resto perché in una finestra stretta l'avviso si tronca in fondo: "… è pronto: parte
    subito dalle opzioni, o al prossimo avvio". *Proposta* l'ordine;
  - si chiude con Esc (prima svuota la ricerca), con la × o cliccando fuori.
- **Titolo che apre e chiude** (`drawFoldArrow`, `drawFoldName`, `drawFold`, `core/draw.cpp`):
  l'intestazione di un gruppo della tabella, il titolo di una sezione della barra laterale, un titolo
  con le sue righe sotto (in [z]t "File aperti", "Per processore"). Freccia ˅ (aperto) o › (chiuso) in
  `C_FAINT`, nome in `C_DIM`; sotto il mouse la freccia in `C_DIM` e il nome in `C_TEXT`, senza
  fondo. Il clic è dell'app, che ricorda lo stato.
  - **posto:** la freccia sta nella colonna che l'allineamento chiede (le icone nella tabella, le
    frecce a destra nella barra laterale): `drawFoldArrow` e `drawFoldName` separati;
  - **caso semplice:** `drawFold`, freccia larga una riga e nome a `GAP_XS`; dice dove finisce il
    nome, per il clic;
  - ogni titolo così si disegna con questi, non a mano.
- **Interruttore** (`drawSwitch`, `core/draw.cpp`): pillola 32×16 come in Windows 11.
  - spento è un contorno `C_DIM` con il pallino `C_DIM`; acceso è pieno `C_ACCENT` con il pallino
    `C_KNOB_ON` (scuro nel tema scuro, bianco nel chiaro);
  - il pallino scorre (`TAU_SWITCH`); un interruttore che compare mostra il suo stato senza animarlo;
  - su una voce selezionata o che non c'è più l'app cambia i colori (in [z]t: selezionata, lo spento
    in `C_DIM_SEL`; che non c'è più, spento e acceso in `C_FAINT`);
  - il contorno è spesso quanto la scala (2 px dal 200%), un'eccezione ai bordi di 1 px (§3), come in
    Windows 11. Tutta la riga è cliccabile.
- **Grafico degli ultimi secondi** (`core/graph.cpp`): gli ultimi N campioni di una o due
  serie (in [z]t 60, uno al secondo: Prestazioni e i grafici del pannello di dettaglio, che
  prendono il posto delle barre di oggi).
  - **le funzioni:** la storia `GraphHist` è dell'app, una per grafico, e si usa solo dal thread
    dell'interfaccia: il thread che legge consegna il campione nuovo e la finestra lo aggiunge con
    `graphPush` (`graphInit` per N e le serie, `graphAt`, `graphMax`); la scala con `graphTop`; il
    disegno con `graphDraw`; il campione sotto il mouse con `graphAgeAt`; il tooltip con `graphTip`
    (`core/tooltip.cpp`, da `appTipBuild`). A ogni campione nuovo l'app rifà la linea e il tooltip sotto il
    mouse fermo (§6), e con `tipShow` il valore del tooltip che si vede;
  - **forma:** area piena leggera (`C_ACCENT` a `GRAPH_AREA_ALPHA`, *Proposta* 25%) con la linea in alto in
    `C_ACCENT` pieno, di 1 px alla scala (`GRAPH_LINE`: 2 px dal 200%, come il contorno
    dell'interruttore). Si leggono il valore e la tendenza, come nel task manager di Windows.
    *Deciso.* I tratti obliqui li disegna lo shader: un quadrato per coppia di campioni vicini
    (`graphQuad`, `core/gfx.cpp`) con il segmento in antialias e l'area sotto, non strisce
    verticali di `rect` larghe 1 px, che sono a gradini e costano di più (sotto, **costo**).
    *Deciso;*
  - **margine:** i dati stanno a `GAP_XS` dal bordo del fondo, così l'area non esce dagli angoli
    arrotondati. *Proposta;*
  - **scala:** fissa al 100% per le percentuali (CPU, GPU, memoria sul totale); sul massimo dei
    campioni a vista per i byte al secondo (I/O, rete), arrotondato in su a una cifra tonda (1, 2, 5
    × 10ⁿ), così non salta a ogni campione: 3% di CPU non sembra un picco, e la rete a 12 KB/s non è
    una linea piatta. Il componente accetta le due scale; sotto il minimo dell'app (in [z]t 1 KB/s)
    la scala non scende. *Deciso;*
  - **scala dei byte:** l'arrotondamento si fa nell'unità in cui il valore si scrive (KB/s, MB/s,
    da 1024; `graphTop` con `unit`): "su 5 MB/s", non "su 4,8 MB/s"; a 1000 di un'unità si passa a
    1 della dopo. *Proposta;*
  - **due serie** nello stesso grafico (lettura e scrittura, ricezione e invio): la prima con area e
    linea in `C_ACCENT`, la seconda solo linea in `C_GRAPH_2`, sopra; si confrontano a colpo
    d'occhio. *Deciso;*
  - **fondo e righe:** fondo `C_INPUT` arrotondato `R_S`; tre righe orizzontali di 1 px a 25, 50 e
    75% in `C_LINE`, niente assi e niente numeri dentro il grafico: si stima la metà senza rumore.
    *Deciso;*
  - **testo sopra** (lo scrive l'app, a sinistra e a destra di una riga): il nome in `C_DIM`, a
    destra il valore attuale e il massimo dei campioni a vista ("4,2% · max 12,0%") e, per le
    scale sul massimo, la scala in `C_DIM` ("su 2 MB/s"). *Proposta;*
  - **prima di N campioni** il grafico cresce da destra: i campioni che ci sono stanno a destra, il
    resto è solo fondo e righe; non si inventano valori. *Deciso;*
  - **il mouse:** sul campione sotto il mouse una linea verticale di 1 px in `C_DIM` e il tooltip
    del motore (`tipTrack`, `tipRow`): il valore (le due serie con il loro nome) e quanto tempo fa
    ("12 s fa"). Così si legge un picco passato senza stimarlo. *Deciso.* L'ultimo campione è
    "adesso". *Proposta;*
  - **movimento:** a ogni campione nuovo il grafico si sposta di un passo, senza animazione (niente
    scorrimento continuo: costerebbe un frame per vsync, §5). *Proposta;*
  - **costo** (`prove\grafico-misura.cpp`, scala 175%, Ryzen 9 7900 e RTX 5070 Ti, mediane): 8
    grafici da 60 campioni con due serie, 800 × 240 px, 977 quadrati, CPU 0,012–0,026 ms (tra un
    giro e l'altro) e GPU 0,030 ms; 32 grafici piccoli con una serie, 200 × 110 px, CPU
    0,025–0,055 ms e GPU 0,024 ms. Le strisce di `rect` per gli 8 grafici: 19.089 quadrati, CPU
    0,32–0,50 ms e GPU 0,11–0,13 ms.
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
  `STATS_W` (440); compare come il menu. In fondo "F12 chiude" in `C_DIM`. I "peggiore" ripartono
  da zero a ogni apertura e chiusura: dicono cosa succede da quando lo si guarda.
  - sta sempre nella finestra, tra le righe in alto e le barre in fondo (dove sono lo dice l'app):
    le righe che non ci stanno in una colonna vanno in colonne affiancate verso sinistra, larghe
    `STATS_W` (o quanto permette una finestra più stretta), a `GAP_XL` l'una dall'altra, della
    stessa altezza (un titolo non resta in fondo a una colonna); se neanche così ci stanno si
    perdono le ultime, mai le prime;
  - come negli altri pannelli sovrapposti, a ciò che sta sotto non arriva niente: né il tooltip
    (coprirebbe i valori), né hover, manina, clic e rotellina. Un gesto già cominciato (rettangolo,
    bordo trascinato) continua anche passandoci sopra.
- **Icona dell'applicazione** (`app\<app>\<app>.ico`, risorsa di `app\<app>\<app>.rc`):
  - ogni app ha la sua lettera fra parentesi quadre, "[f]" per [z]f e "[t]" per [z]t, in `C_ACCENT`
    su un quadrato arrotondato `C_BG`, con i valori del tema scuro (l'icona è una sola per tutti e
    due i temi; `strumenti\icona.py` li legge da `theme.h`);
  - lo stesso colore per tutte le app della suite;
  - forma geometrica, senza font: parentesi quadre con asta e grazie dello stesso spessore, la
    lettera minuscola centrata fra le due, dello stesso spessore dei tratti;
  - "f": asta, gancio in cima a destra, traversa all'altezza della x. È più alta della "t" (0,46 della
    misura contro 0,42) e la traversa sta più in basso (0,26 dal fondo contro 0,32): fra gancio e
    traversa resta uno stacco di almeno 3 px da 24 px in su, senza il quale a 32 px la lettera si
    legge come una "T";
  - "t": asta, traversa all'altezza della x, piede in fondo a destra; l'asta parte un po' più in
    basso dell'ascendente della "f";
  - misure: quelle di ogni DPI comune, piccola e grande (100% 16/32, 125% 20/40, 150% 24/48, 175%
    28/56, 200% 32/64, 225% 36/72), più 256, tutte in PNG: una misura che manca Windows la
    ricaverebbe riducendone un'altra, con i bordi sfumati;
  - 16 e 20 hanno un disegno a pixel fatto a mano, tratti di 2 px tranne le grazie delle
    parentesi, di 1 px: ridotte da quello grande, le lettere diventerebbero una macchia. Dalla 24 in
    su la stessa geometria con i bordi agganciati ai pixel, angolo `0,22 ×` la misura; dalla 32 un
    margine trasparente di 1/32 della misura;
  - la finestra la prende alla misura del suo schermo (`winIconSet`, `core/chrome.cpp`), dopo il
    primo frame e a ogni cambio di DPI;
  - si rigenera con `python strumenti\icona.py z-f|z-t` (serve Pillow; `--anteprima <cartella>`
    scrive le misure ingrandite in un PNG e non il `.ico`). I due colori lo script li legge da
    `theme.h`: se cambiano lì, basta rigenerarla. Un'app nuova aggiunge la sua lettera a
    `LETTERE` e i suoi disegni a 16 e 20 px.
- **I dati sono di chi sta usando il PC** (`core/utente.cpp`): con i diritti presi dalla password di un
  altro account, impostazioni, dati e tema «come Windows» restano quelli della persona davanti al PC,
  non quelli dell'amministratore.
  - **chi è** lo dice una funzione sola, `userWho`: chi ha aperto la sessione di Windows in cui gira
    l'app. Si decide una volta per processo. *Proposta;*
  - **Windows non lo dice:** valgono i predefiniti, il tema «come Windows» è quello scuro, e non si
    legge né si salva niente. Mai i dati dell'amministratore al loro posto. *Proposta;*
  - **mai fuori dalla sua cartella:** un programma senza diritti può cambiare quella cartella, e un
    processo con i diritti non lo segue. Con lo stesso account i file si aprono senza i diritti; con
    un altro account non si passa da collegamenti e giunzioni, e una AppData spostata altrove non si
    legge né si scrive (valgono i predefiniti). Un file che ha anche un altro nome (collegamento
    fisico) non si legge; un salvataggio prende il posto del collegamento senza seguirlo. *Proposta.*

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
- Dopo un clic (qualsiasi tasto, anche un doppio clic o nella cornice) il tooltip dell'elemento sotto
  il mouse non torna finché il mouse non passa a un altro, o esce dalla finestra, o la finestra perde
  il primo piano (come in Windows), anche se il tooltip era già chiuso per un'altra ragione. Un menu
  aperto non scioglie il blocco. Lo fa il motore per ogni app (`tipPress`, prima dell'app): un
  movimento sullo stesso punto, subito dopo il clic, non lo riarma. L'uscita dalla finestra arriva
  solo se l'app arma `TrackMouseEvent` per l'hover.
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
