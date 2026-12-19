# 144 · Confronto, fase 1: due riquadri collegati navigano insieme
Stato: in corso · ramo dev-zf · Dopo: — · In parallelo con: 140 (stessa copia di lavoro, scelto da Zyruel il 19/12/2026) · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Un comando collega due riquadri: il doppio clic su una cartella, Indietro, Avanti e Su di uno portano
l'altro alla cartella corrispondente; uscire dalla cartella di partenza scioglie il collegamento con un
avviso. Il collegamento si salva con profili e riavvio. Nessun confronto ancora.

## Perché
Fase 1 di "Confronto tra cartelle e navigazione collegata" (`docs/z-f/DESIGN.md` §10, prompt 045):
la navigazione collegata è utile da sola e porta lo stato del collegamento che il confronto usa.

## Da leggere
- `docs/z-f/DESIGN.md` §10 (le voci non segnate *Proposta* sono decise) e §7 "Riquadri", "Avvisi
  dei riquadri", "Schede".
- `docs/z-f/ARCHITETTURA.md`: riquadri, navigazione e cronologia, profili e schede riaperte.
- `app/z-f/app.cpp` (`navigate`, `goUp`, `goBack`, `goForward`), `app/z-f/panes.cpp`, `app/z-f/app.h`
  (`Pane`, `PaneScope`, `PaneOn`, `ListNav`), `app/z-f/tabs.cpp` (`tabsSerialize`, `layoutParse`,
  `tabsRestore`), `app/z-f/options.cpp` (`kShortcuts`, `MenuId`).

## Da fare
1. Lo stato del collegamento nella finestra: i due riquadri per `Pane::id`, le due radici (le cartelle
   di quando si collega), l'interruttore Collega. Una sola coppia.
2. Il comando "Collega a…" sul riquadro attivo (menu delle schede, voce in `kShortcuts`): con due soli
   riquadri collega subito, con più di due si sceglie l'altro con un clic. Stesso comando per scollegare.
3. Propagazione: dopo la navigazione di un riquadro collegato, l'altro naviga al percorso relativo con
   `navigate` (lettura su un thread con la generazione, niente disco sul thread UI); nessun rimbalzo
   tra i due. Con il percorso mancante dall'altro lato: elenco vuoto con la dicitura "manca".
4. Scioglimento con `notice()`: sopra la radice (anche con Su), altra unità, preferito, percorso
   digitato fuori dalla radice, chiusura di uno dei due riquadri.
5. Salvare e riaprire il collegamento con profili, schede riaperte e riavvio.
6. Prove a schermo con `prove/finestra-prova.py` (due cartelle finte di `prove/cartella.sh`, 100% e 175%).

## Fuori dal compito
Il confronto, le righe allineate, la colonna Stato (145–148).

## Da chiedere a Zyruel
- La scorciatoia di "Collega a…" (proporre un tasto libero in `kShortcuts`), e dove sta il comando oltre
  al menu delle schede.
- Posto e aspetto dei due interruttori Collega e Confronta: la pillola `drawSwitch` (dove? la riga del
  percorso, la barra in fondo) o voci a spunta del menu delle schede. Con uno screenshot.
- Le proposte di DESIGN §10 su scollegare con lo stesso comando, chiudere un riquadro e cambiare
  scheda (il collegamento si scioglie come uscendo dalla radice).

## Fatto quando
Si collega, si naviga insieme (doppio clic, Indietro, Avanti, Su), si scioglie con l'avviso giusto, il
collegamento torna dopo un profilo e un riavvio; zero avvisi; `/controllo` sul codice della fase.
