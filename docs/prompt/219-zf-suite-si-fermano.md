# 219 · [z]f: le suite a messaggi si fermano invece di andare avanti
Stato: pronto · Dopo: — · In parallelo con: 220 · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Una suite il cui passo di preparazione non riesce si ferma prima di premere tasti che cambiano file, e le suite intere
passano al primo lancio anche col PC in uso.

## Perché
Revisione della 1.0.0-beta.18. Nel 217 la suite del filtro, dopo un passo fallito, ha premuto F2 nella cartella
dell'utente (16 rifiuti di `devguard.cpp`); nel 216 il filtro è passato al terzo lancio e le destinazioni al quarto.

## Da leggere
In `docs/z-f/da-sistemare.md` le voci «le suite a messaggi vanno avanti…», «una prova a messaggi perde un Ctrl…» e
`destinazione-vaia-prova.py`; in `/prova` §4 i gesti che cambiano i file.

## Da fare
1. In `prove/finti.py`, `Finestra.tasto` e `con`: prima di F2, Canc, Ctrl+V e Ctrl+Z la cartella nel titolo
   («[z]f — percorso», come `controlla_cartella` in `prove/blocco-prova.py`) sta dentro `PROVE_DIR`; altrimenti la prova
   si ferma. Il titolo della finestra del confronto non è verificato: va letto, e va trattato lo stesso caso. Stesso
   controllo nei gesti di `prove/destinazione-vaia-prova.py` che non passano da `Finestra`.
2. In `filtro-casella-prova.py`, `scheda_dentro` e `non_apre`: dopo la preparazione si controlla la cartella attesa, non
   solo quella delle prove (è lì che F2 ha rinominato la cartella di prova stessa).
3. In `copia_del_confronto_con_la_voce_in_rinomina` al posto dei 2 s fissi un'attesa su una condizione (l'ipotesi che
   siano la causa non è dimostrata: prima si riproduce; senza un segnale nel registro, si dice).
4. Nella copia finta (`finti.py`, i ritocchi a `app/z-f/input.cpp`) i modificatori di un tasto della prova li dice la
   prova, non la tastiera vera.
5. Ogni fermata nuova si prova: un caso o un lancio a mano che la fa scattare, solo su file finti.

Prove: `python -I -X utf8 prove/filtro-casella-prova.py --finti` e `python -I -X utf8 prove/destinazione-vaia-prova.py`;
in corso d'opera solo `--caso <testo>`. Una causa che non si trova resta in `da-sistemare.md` con ciò che si è visto.

## Fuori dal compito
`lista_scorsa`, `piu_voci_selezionate` e «il cursore del campo non si trova»: restano in `da-sistemare.md` se non si
ripresentano. Il blocco di `devguard.cpp` non si tocca.

## Fatto quando
Le fermate di 1 e 2 scattano dove devono; le due suite intere passano (un lancio ciascuna, con l'esito scritto); le voci
corrette sono tolte da `da-sistemare.md`; `/prova` dice la fermata nuova.
