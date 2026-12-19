# 147 · Confronto, fase 4: Copia → e Copia ← sulle differenze
Stato: in corso · ramo dev-zf · Dopo: — (il 146c è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Con il confronto acceso, un comando copia le voci selezionate da un riquadro all'altro, con l'esito
di ogni voce e l'annullamento, e le righe si aggiornano da sole.

## Perché
Fase 4 di `docs/z-f/DESIGN.md` §10 (prompt 045): senza le azioni il confronto si guarda soltanto.

## Da leggere
- `docs/z-f/DESIGN.md` §10; `docs/z-f/ARCHITETTURA.md`: operazioni sui file, annulla.
- `app/z-f/fileops.cpp` (`foRun`, `undoPush`, `recyclePaths`, `errWhy`), `app/z-f/shell.cpp`
  (`notice`), `app/z-f/menu.cpp` (menu contestuale), `app/z-f/options.cpp` (`kShortcuts`).

## Da fare
1. I comandi "Copia →" e "Copia ←" (dal riquadro attivo a quello collegato, e viceversa) sulle voci
   selezionate; menu contestuale e `kShortcuts`. Una voce "solo qui" si copia nella riga vuota di
   fronte; una "diversa" sovrascrive quella dell'altro lato (proposta: vedi "Da chiedere a Zyruel").
2. Passano da `foRun` e si registrano con `undoPush` (annullabili); un avviso con l'esito, nessuna
   finestra di dialogo (principio 6). Conflitti e nomi uguali: come già fa la copia di oggi.
3. A copia finita le due liste si rileggono (osservatore) e le righe vuote si riempiono; lo stato si
   ricalcola (145).
4. Cartelle: la copia di una cartella intera, anche con una "diversa", come la copia di oggi.
5. Prove con `prove/finestra-prova.py` su cartelle finte (`prove/cartella.sh`): copia, annulla,
   cartella mancante dall'altro lato (la crea la copia), nome uguale cartella/file.

## Fuori dal compito
Eliminare dal lato "solo qui" (proposta, da scrivere in `idee.md` se Zyruel la vuole); aprire i due file
in un programma di confronto esterno (idea in `idee.md`); per contenuto e cartelle con differenze (148).

## Da chiedere a Zyruel
- Una voce "diversa" sovrascrive senza chiedere (come la copia di oggi: chiede?) o prima si toglie la
  vecchia nel Cestino? E la data di modifica si conserva?
- Il doppio clic su un file diverso: apre il file del lato cliccato (come oggi) o il confronto esterno.

## Fatto quando
Copia e annulla funzionano nelle due direzioni, le righe si aggiornano; zero avvisi; `/controllo`
sul codice della fase.
