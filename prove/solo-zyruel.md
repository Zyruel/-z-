# Prove che solo Zyruel può fare

Le prove aperte che Claude non può fare, tolte da `da-verificare.md` il 9/12/2026. Ogni voce
comincia con la sua marca:

- `(Zyruel)`: serve il tuo PC o la tua mano: il monitor a 175%, un'altra app (il desktop, il
  browser), un'unità o un telefono veri, il registro di Windows, un giudizio a occhio o una scelta.
  Un tasto tenuto mentre il mouse è premuto e un trascinamento da o verso una finestra di Explorer
  aperta dalla prova li fa Claude con `Prova.trascina` e `Prova.explorer` (`finestre-prova.py`,
  prompt 137), a PC libero.
- `(lavoro)`: serve una rete o un server veri (una condivisione, un NAS, un'unità di rete).
  Un'unità di rete `Z:` vera sul PC stesso la dà `prove\rete.ps1` (prompt 138, 18/12: condivisione
  SMB sul loopback, `su|cade|torna|giu`, un UAC per creare o togliere la condivisione, che accetta
  Zyruel): le voci che chiedono solo un'unità di rete le prova Claude. Restano `(lavoro)` quelle che
  vogliono un server che non risponde (attese di secondi: sul loopback la condivisione tolta dà
  errore subito, e un'unità non si collega a un indirizzo che non risponde), il mouse vero sopra un
  elemento (l'hover non resta con i messaggi), i dialoghi di Windows (Connetti, Ricollega…), una
  condivisione lenta o una cartella del telefono.

Le voci già marcate `(Zyruel)` o `(lavoro)` sono le originali; quelle a cui la marca è stata
aggiunta il 9/12 sono dedotte da Claude dal testo (`(lavoro)` se nomina un server, un NAS o una
rete, `(Zyruel)` per il resto): se una marca è sbagliata, o una voce la sa fare Claude, rimettila in
`da-verificare.md`. La «Passata a 175%», quando c'è, sta in cima e raccoglie le prove da fare sul
monitor di Zyruel, con la sezione di origine tra parentesi quadre; le altre sezioni vanno dalla più
nuova alla più vecchia, con lo stesso titolo di `da-verificare.md`, e valgono le stesse regole: la prova fatta si toglie (cosa è stato provato, da
chi e come resta nella storia di git), una prova fatta solo in parte resta con tra parentesi la
parte già provata. Le prove da fare con lo schermo, a PC libero, sono in `da-verificare.md`
(`/prove-schermo`). **Le voci scadono:** a ogni rilascio quelle delle sezioni di due versioni
prima si tolgono, dopo il sì di Zyruel (`/rilascio` §2); resta solo chi porta `(Zyruel,
importante)` o `(lavoro, importante)`.

## [z]t: chi tiene aperto, in rete e con i diritti (z-t-dev, gennaio 2027)

Il resto è provato a messaggi: `prove\zt-aperti-prova.py`.

- (lavoro) Un file su una condivisione, tenuto aperto da un programma di questo PC: il suo percorso nel filtro, scritto
  con il server e con l'unità mappata, lo trova, e l'avviso dice «Cercato solo su questo PC». Aperto solo da un altro PC:
  «Nessun processo di questo PC lo tiene aperto».
- (Zyruel) Con i diritti, il percorso di un'unità di rete mappata: se Windows non la mostra a chi ha i diritti la lista
  dice «L'unità … non si raggiunge», non che il file non esiste.
- (Zyruel) Un lettore di schede vuoto, o una chiavetta bloccata con BitLocker, e un file lì dentro: «L'unità … non si
  raggiunge».

## [z]t: con i diritti del proprio account (z-t, gennaio 2027)

- (Zyruel, importante) Passa ai diritti dallo scudo, cambia la larghezza di una colonna, chiudi e riapri [z]t senza diritti: la
  colonna è come l'hai lasciata. Poi cambiala senza diritti: si salva ancora (il file resta tuo).

## [z]t: i diritti con la password di un altro account (z-t, gennaio 2027)

Serve un PC dove usi un account normale e i diritti si danno con la password di un altro account, amministratore. Il
resto è provato a messaggi, con l'altro account finto: `prove\zt-avvio-prova.py` e `prove\zt-passaggio-prova.py`.

- (Zyruel, importante) Con [z]t aperto sulle App di avvio, lo scudo e la password dell'altro account: [z]t si riapre con i
  diritti, sulla stessa parte e con lo stesso filtro, e resta una finestra sola.
- (Zyruel, importante) Le voci sono le stesse di prima, con gli stessi stati, comprese quelle in pacchetto; nel tooltip la
  chiave comincia con `HKU\`. Spegni una tua voce e riaccendila: in Gestione attività, aperta senza diritti, cambia.
- (Zyruel, importante) Quel [z]t ha le tue colonne, le tue larghezze e il tuo tema. Cambia una colonna, chiudilo e riapri
  [z]t senza diritti: la colonna è cambiata. È il salvataggio, che da Claude non si può provare con un altro account.
- (Zyruel) Da quel [z]t, Apri percorso su un tuo programma e «Apri le impostazioni di avvio» su un'app in pacchetto: si
  aprono nella tua sessione, davanti a [z]t. Windows potrebbe non lasciare all'altro account parlare con la tua shell:
  in quel caso l'avviso dice che non si apre, e con quale errore.
- (Zyruel) Annulla la richiesta della password: [z]t resta aperto e lo dice.

## [z]t: i numeri e l'elenco dicono il vero (z-t-dev, gennaio 2027)

- (Zyruel) Sospendi il PC con [z]t aperto su Prestazioni e risveglialo: i grafici hanno un vuoto, senza zeri né picchi,
  e dopo un paio di secondi i numeri sono quelli di adesso. Con la prova la sospensione era finta.
- (Zyruel) Con [z]t aperto e il tema «Come Windows», cambia il tema delle app nelle Impostazioni: [z]t lo segue subito.
- (Zyruel) Una scheda video esterna collegata con [z]t aperto su Prestazioni: compare con il suo nome. E un PC con più
  di 64 processori logici li mostra tutti (qui ce n'è un gruppo solo).

## [z]t: un'azione tocca solo la riga scelta (z-t-dev, gennaio 2027)

- (Zyruel) Con i diritti e un servizio di prova `z-t-prova-*` avviato e scelto, col menu aperto il servizio si
  ferma (o viene tolto) da fuori: la voce scelta non agisce su un altro servizio. Richiede di creare il servizio
  di prova, e quelli veri si possono solo leggere.

## [z]t: le app di avvio in pacchetto (z-t-dev, gennaio 2027)

- (Zyruel) Con «Riavvia come amministratore», sulle App di avvio, «Apri le impostazioni di avvio» su una in pacchetto:
  si apre la pagina App > Avvio delle Impostazioni, davanti a [z]t. Spegnine una e torna a [z]t: la riga è spenta
  subito e il tooltip dice «Spenta dall'utente»; poi riaccendila.

## [z]t: App di avvio, sul registro vero (prompt 076, fase 3, z-t-dev, dicembre 2026)

Claude ha provato accendere e spegnere solo su chiavi di prova (`--avvio-prova=<chiave>`, sotto
`HKCU\Software\z-t-prova`): il tuo registro l'ha soltanto letto. Meglio su una voce che non serve
all'avvio (la si rimette com'era subito dopo). Serve `build\z-t.exe` ricompilato (`build.bat z-t`): `z-t-dev.exe` rifiuta
le app di avvio vere («Build di prova: …», prompt 218).
- [ ] (Zyruel) spegni con un clic sull'interruttore una tua voce (per esempio Steam): in Gestione
      attività risulta "Disabilitato"; dopo un riavvio di Windows non parte. Riaccendila con Spazio.
- [ ] (Zyruel) con i diritti ("Riavvia come amministratore" dal menu: [z]t si riapre sulle App di avvio),
      spegni e riaccendi una voce "Registro di tutti" o "Cartella di tutti"; senza diritti l'avviso
      "App di avvio di tutti gli utenti: servono i diritti di amministratore" e la voce non cambia.
- [ ] (Zyruel) a 175%: l'interruttore nella colonna Stato (misura, colori sulla riga selezionata) e
      le parole di Dove (DESIGN §7, *Proposta*).

## [z]t: Prestazioni, il lampeggio (prompt 101, z-t-dev, dicembre 2026)

- [ ] (Zyruel) un clic su CPU nella barra laterale: il lampeggio del grafico è un istante, non un colpo (Claude, 31/12:
      il fondo si accende appena e in circa 0,1 s sbiadisce).

## [z]t: la barra laterale con Processi e i totali (prompt 095, z-t-dev, dicembre 2026)

- [ ] (Zyruel) la barra di Rete si riempie scaricando un file grande, e il numero di Rete è quello di
      Gestione attività (non due o tre volte tanto: le interfacce filtro non contano); con il cavo
      staccato o il Wi-Fi spento Rete dice "0 KB/s";
- [ ] (Zyruel) una chiavetta USB inserita con [z]t aperto si espelle senza "dispositivo in uso", e la sua copia fa
      salire I/O;
- [ ] (Zyruel) a 175%: l'aspetto della barra, l'ordine delle voci e dei totali e le parole delle
      etichette (DESIGN §3, *Proposta*).

## [z]t: pannello di dettaglio e azioni sui processi (prompt 073, z-t-dev, dicembre 2026)

- [ ] (Zyruel) il giudizio a occhio sulle parole ("Chiusura…", "Terminare?", "Sospeso", "Affinità
      di … cambiata", "Riavvia come amministratore"), sull'attesa di 2 s (`CLOSE_WAIT`) e sul posto
      dello scudo (`docs/z-t/DESIGN.md` §5, segnati Proposta).
- [ ] (Zyruel) Apri percorso con "[z]f al posto di Explorer" spento: si apre Esplora file sulla cartella, con l'exe
      selezionato. Con [z]f predefinito è provato (Claude, 01/01/2027: Ctrl+Invio, il collegamento del pannello, più righe).

## Passata a 175% ([z]t, z-t-dev, dicembre 2026)

Le prove di [z]t da fare sul monitor di Zyruel, a 175%, in una passata sola; tra parentesi quadre la
sezione di origine.

- [ ] (Zyruel) [da «[z]t: Prestazioni, i grafici (prompt 101)»] A 175% in z-t-dev: la pagina Prestazioni (`PERF_COL_MIN` 360, `PERF_GRAPH_H` 120, `PERF_EACH_MIN` 120, `PERF_EACH_H` 48: le misure proposte, da scegliere), quando passa a una colonna, la griglia dei processori, le righe sotto i grafici che non si tagliano; i grafici del pannello di dettaglio alti `DETAIL_GRAPH_H`. Se va bene le misure diventano Deciso in DESIGN di [z]t §7.
- [ ] (Zyruel) [da «Tipo come colonna» e dai prompt 073, 074 e 092] A 125% e a 175%, il giudizio a occhio: Tipo che finisce in "…" nella finestra stretta, il nome dei gruppi accorciato prima dei totali con tutte le colonne, l'icona grande nell'intestazione del pannello, "Sospeso" nella colonna CPU. Con `--scala=1.75` e `--scala=1.25` Claude (31/12) ha visto l'icona al suo posto e "Sospeso" intero; i gruppi con tutte le colonne solo a 100%.
- [ ] (Zyruel) Con la scala di Windows a 175%: l'icona "[t]" nitida nella barra delle applicazioni e in Alt+Tab. A 100% è
      nitida e diversa da quella di [z]f, e le misure 28, 40 e 48 del file dell'icona non hanno aloni (Claude, 01/01/2027).

## Da guardare dopo il push e al prossimo rilascio (dicembre 2026)

- [ ] (Zyruel, importante) [da «L'aggiornamento da una cartella (prompt 124)»] Al prossimo rilascio, il percorso reale da GitHub di [z]f e [z]t con il codice del 124 (non lanciare un rilascio solo per questo).

## Percorso di rete scritto in «Vai a»: si apre una cartella vuota (z-f, visto al lavoro il 30/11/2026)

- (lavoro) Visto da Zyruel su un Windows Server, non riprodotto. Scrivendo `\\server\condivisione\sub` e Invio si apriva
  «sub» vuota; con `\\server\condivisione\` e Invio la condivisione si apriva e mostrava SUB. Da guardare, se ricapita: se
  aprendo SUB dalla condivisione si vedono i suoi file; che cosa dicono titolo, barra di stato e avviso della cartella
  vuota; le righe di `z-f-log.txt` di quel momento (in particolare «elenco: cartella vuota senza «.»», con il codice 2, di
  `enumFindFirst`: è proprio questo caso, ma la scrive anche un volume montato in una cartella, vuoto); se si ripete
  riscrivendo il percorso intero (forse un collegamento DFS o l'enumerazione basata sull'accesso, non verificato).
  Ciò che si sa: se le sottocartelle della condivisione non sono ancora arrivate, `gotoSearchPath` (`goto.cpp`) ha solo
  la voce col testo scritto e Invio apre il percorso così com'è scritto; `FindFirstFileExW` su `\\localhost\c$` non fa
  differenza di maiuscole, e una sottocartella che non c'è dà 3 (`ERROR_PATH_NOT_FOUND`, «Percorso non trovato»), non il
  2 che `enumFindFirst` scambia per «radice vuota». `ERROR_FILE_NOT_FOUND` vale «vuota» per ogni cartella, non solo per
  una radice. `prove\rete.ps1` chiede il consenso di Windows e non è stata lanciata.
