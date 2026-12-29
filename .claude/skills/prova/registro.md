# Le voci normali del registro

Dettaglio della sezione 6: da non segnalare. «Sezione N» o «§N» senza altro è una sezione di [SKILL.md](SKILL.md).

- all'avvio, due voci dello stesso evento, il passaggio WARP → GPU: `primo Present GPU`
  (15–30 ms, il driver prepara la swapchain nuova; fino a novembre 2026 si chiamava
  `Present lento`) e `messaggio lento 0x8034`, che lo contiene (circa 30 ms; fino al prompt 078 `0x8002`);
- `primo Present GPU` (15–30 ms) anche subito prima di `finestra nuova: contenuto`, circa una
  volta su due: la finestra nuova disegna subito sulla GPU con una swapchain sua (fino al 4/12
  si chiamava `Present lento`; `prove\finestre-prova.py giri`);
- può comparire `messaggio lento 0x0006`, con dentro `0x0281`: è il primo fuoco della finestra,
  in cui Windows avvia il Text Input Framework (di solito 12 ms, a volte 25–80;
  `prove\ime-avvio.cpp`). Dopo la 0.25 succede dopo il primo frame (F12, "attivazione"), quindi
  non ritarda più il contenuto (`docs/z-f/ARCHITETTURA.md`, "Avvio, finestra e rendering");
- `attesa vsync lunga` (40–110 ms) è un debito tecnico noto (CLAUDE.md): si segnala solo se
  cambia;
- `messaggio lento 0x0005` (`WM_SIZE`) e `0x0047`, 25–95 ms, quando una prova a messaggi ridimensiona la
  finestra (a volte con un `Present lento` nello stesso istante): è l'attesa del vsync, tenuta così
  (ARCHITETTURA, "Attese sul thread UI"). Trascinando il bordo col mouse vero non compaiono: lì si segnalano;
- `chiusura: file salvati` a ogni chiusura della finestra principale (0,2–0,8 ms): si segnala
  solo se supera qualche millisecondo;
- `chiusura: WM_DESTROY` e `chiusura: resto di DestroyWindow` sono le parti di una chiusura lenta
  (`messaggio lento 0x0010`) e compaiono solo con lei, in coppia (notte del prompt 149: 37 coppie su
  3218 giri, tutte dopo una GPU persa; WM_DESTROY mediana 0,7 ms, il resto di DestroyWindow mediana
  71 ms, fino a 119; il messaggio intero fino a 120 ms): di giorno il «resto» lento compare anche senza GPU persa
  (55 chiusure su 747, 7%, misurate nel prompt 164: ARCHITETTURA, «Una chiusura lenta»), quindi si segnalano solo
  se tornano in serie o sopra i 120 ms. Due messaggi lenti isolati della stessa notte, una volta ciascuno in 3218
  giri e mai ripetuti, sono normali: `messaggio lento 0x000F` (`WM_PAINT`, 66 ms) e `0x800D`
  (`WM_APP_PREVIEW`, 40 ms). `finestra chiusa: liberata` a ogni chiusura di una finestra (mediana 1,6 ms, da 0,4 a
  9,5 su 3770 chiusure): è una misura, si segnala solo se cresce;
- `profilo: finestre raccolte` a ogni salvataggio di un profilo, col numero di finestre in esadecimale
  (0,4 ms con 3): si segnala solo se supera qualche millisecondo;
- `riquadri: riaperti` a ogni riapertura di una finestra con 2 o più riquadri (avvio, riavvio, crash,
  profilo), col numero di riquadri in esadecimale (0,14–0,21 ms con 3, 3,8 ms in una prova con la
  finestra da allargare): si segnala solo se supera qualche millisecondo;
- `sessione: testo lento` solo oltre `LOG_MSG`: il testo delle schede e dei riquadri di una finestra
  (normalmente 0,02–0,03 ms con 3 riquadri);
- `menu a comparsa: primo frame` a ogni apertura del menu (codice 0 il processo solo menu, 1 un
  menu nel [z]f acceso; 15–60 ms) e `icona nell'area di notifica: pronta` a ogni avvio di `--icona`
  (la riga è di `core/tray.cpp`; fino al prompt 131 si chiamava `icona del launcher: pronta`), solo in
  z-f-dev (14,5–16 ms dalla creazione del processo, 25 il primo a freddo): sono misure, si segnalano
  solo se crescono; `icona all'avvio di Windows` a ogni clic sull'interruttore dell'opzione (codice 1
  acceso, 0 spento; 16 ms acceso, 4 ms spento): è una misura;
  `menu a comparsa: non parte (…)`, `menu del launcher: … non parte` e `icona nell'area di notifica: non …`
  sono errori, salvo `icona nell'area di notifica: non si aggiunge` ripetuta all'accesso a Windows
  (l'area di notifica non è pronta, fino a `ui::TRAY_RETRY_MAX` righe) se poi l'icona compare;
- `avvio: è un file?` (solo z-f-dev, prompt 154): la misura della domanda sul thread di lettura, codice 1
  se è un file, 0 se no: è una misura, non si segnala;
- `confronto: lavoro partito`, `confronto: lavoro finito`, `confronto: lavoro superato` e
  `confronto: cartelle toccate` (solo z-f-dev, prompt 201): il lavoro lungo del confronto, col numero
  di lavori o di cartelle in esadecimale: sono misure, si segnalano solo se a un'apertura partono più
  di 2 lavori;
- il passaggio WARP → GPU può arrivare anche come `messaggio lento 0x0113` (circa 50 ms, al
  posto di `0x8034`): è il timer che lo rimanda se l'interfaccia è occupata (`core/hybrid.cpp`).
