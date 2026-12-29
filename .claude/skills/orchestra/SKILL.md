---
name: orchestra
description: Orchestrare una catena di prompt della coda con sessioni figlie, una per prompt e una revisione esterna ristretta dopo ogni prompt di codice, mentre Zyruel non c'è. Brief pronti per il figlio e per il revisore, primo passo EnterWorktree, regole da sessione figlia, resoconti, scelte che passano da una sola lista, e i tre numeri della revisione (punti veri di codice, di prove o documenti, falsi allarmi). Da usare quando Zyruel chiede «orchestra i /next dal N al M» o di chiudere in autonomia un gruppo di prompt.
---

# /orchestra — una catena di prompt in sessioni figlie

Per un prompt solo non serve: si lancia `/zw:next` in una sessione nuova. Qui si orchestra quando
Zyruel dice di far correre più prompt da soli. L'orchestratrice **non scrive codice**: ordina,
lancia, controlla i risultati, applica ciò che i figli non possono fare, risponde.

Nella 1.0.0-beta.16 due catene (151–158 con 21 sessioni avviate e 14 messaggi di Zyruel in 12 ore;
la seconda con 13 sessioni): 10 prompt e 10 revisioni, 271 M di token le revisioni, circa 20 difetti
veri di codice trovati (stima dai resoconti), nessuno in 151, 152 e 156 (59 M). Per questo la
revisione chiude con tre numeri (sezione 4): la prossima `/zw:review` calcola quanto costa un
difetto vero.

## 1. Prima di lanciare

- L'ordine viene dal README della coda (`docs/prompt/README.md`, colonna «Dopo»): due prompt che
  toccano gli stessi file, documenti compresi, vanno uno dopo l'altro; sul motore un solo figlio per
  volta. Un prompt di correzioni oltre circa 6 voci si divide prima (regola del README).
- **Al terzo prompt sullo stesso tema ci si ferma** (`CLAUDE.md`, "Il lavoro"): si conta prima di
  lanciare, e di nuovo prima di scrivere prompt dalle scelte che una catena ha lasciato. Nella
  1.0.0-beta.17 cinque giri «scelte → prompt → catena» di fila, fermati da Zyruel.
- Una riga a Zyruel: l'ordine, quanti figli e quante revisioni. Se vuole cambiare, ora. Nella stessa
  domanda il modo: **subagenti** (la catena va avanti da sola) o **sessioni** (si aprono e si
  seguono, ma l'app può chiedere un «avanti» per ognuna: 10 nella catena 203–208).

## 2. Il figlio (un prompt)

`start_session`, `initiation: "user_asked"`, `context: "fresh"`, `use_worktree: false` (sotto
Remote Control una sessione in un'altra cartella è rifiutata, `CLAUDE.md`), `model` e `effort` come
dice «Esecuzione» del prompt, `wake_when_done: true`, titolo «Prompt NNN: …», un `name` corto.
`background`: il progetto, «sessione figlia di un'orchestratrice, Zyruel non è presente: lavora in
autonomia», le decisioni già prese sono nel prompt. Brief:

> Esegui il prompt NNN con il flusso del plugin zw: `/zw:next NNN` (nella cartella principale
> `<percorso>`, coda su `dev`, commit «Coda: …»). **Poi `ToolSearch` con `select:EnterWorktree` ed
> `EnterWorktree` sulla copia `<percorso copia>` (ramo `<ramo>`): senza, Edit e Write su quella copia sono
> rifiutati dalla guardia dell'app** (11 errori in 6 sessioni nella beta.16); la «Coda:» su `dev` si
> scrive dopo `ExitWorktree` (`action: keep`): nella copia l'app rifiuta `git -C` sulla cartella
> principale. Comincia con `git merge dev` (e `git merge <altro ramo>`
> se serve: `<perché>`). Per ogni punto `/zw:fix` (prima il caso che fallisce), zero avvisi MSVC e zig,
> `/controllo` sul codice toccato, ogni rilievo corretto o scritto in `da-sistemare.md` (mai solo in
> chat), ARCHITETTURA e NOVITA, `/zw:close`. Lancia solo i casi toccati (`--caso`): le suite intere le lancia
> il revisore (`CLAUDE.md`, "Provare"). `<in un prompt senza revisione: «le suite intere una volta sola, alla fine»>` Alla chiusura commit senza chiedere sul ramo dell'area e
> la «Coda:» su `dev`, push dei rami committati (mai `main`).
> Non toccare: `<prompt in parallelo o dopo>`, `<aree>`.
> Regole da sessione figlia: non cambiare `.claude/` della cartella principale; scrivi nel resoconto
> la modifica esatta (file, testo vecchio, testo nuovo) e la applica l'orchestratrice. Non decidere
> al posto di Zyruel e non cambiare ciò che è Deciso: una scelta sua è una voce «Da decidere» in
> `da-sistemare.md` con le opzioni. Modifiche ai file con Edit (l'hook ferma `sed -i` sui `.md`, il
> Python in linea che scrive sorgenti e `cmd … start ""`). Prove solo con messaggi alla finestra
> (`prove/finestra-prova.py`), mai tastiera o mouse veri di Zyruel, finestre di prova chiuse per PID.
> Le prove non toccano gli appunti veri, il registro o i dati in `%APPDATA%\z-f`, e non aprono file col
> programma associato. Se un passo non puoi farlo, fai il resto.
> Resoconto finale in italiano: 5 righe di sintesi, poi per punti del prompt «fatto e provato / fatto e
> non provato / non fatto» con il perché, gli hash dei commit, cosa resta aperto.

## 3. Alla nota del figlio

Una nota è il resoconto del figlio, non una prova: guarda `git log` del ramo, il diff e la coda prima
di dire «fatto». Le suite intere non si rilanciano qui: le ha lanciate chi ha toccato per ultimo il codice
(nella 1.0.0-beta.18 almeno 13 lanci di ognuna per 10 prompt). Applica le modifiche a `.claude/` che il resoconto elenca. Le voci «Da decidere»
(regole, perdita di dati, gusto; un caso di confine senza perdita di dati lo decidi tu, segnato come
*Proposta*) si raccolgono in un elenco unico per Zyruel (nella beta.16 `locale/scelte-da-decidere-2026-12-20.md`),
da far decidere con `/zw:decide` quando c'è: un figlio non lo interrompe. Una domanda che un figlio
deve per forza fare passa da te con `SendMessage`, non da uno screenshot di Zyruel (4 messaggi così
nella beta.16). Niente polling: il figlio ti richiama da solo.

Un figlio che aspetta il suo subagente di controllo manda una nota a ogni turno, ancora senza commit:
si risponde in una riga e si aspetta (nella catena 171–176 è successo per quasi ogni sessione).

**Da un turno automatico l'app può rifiutare un avvio.** Con Zyruel in Remote Control rifiuta già il
primo (catena 179–178); senza, nella 171–176 ha rifiutato due volte il quinto. Rifiutato l'avvio, si
chiede a Zyruel come proseguire: un «avanti» in chat per ogni sessione, o i subagenti (sotto).
`wrap_up` si chiama dopo il risultato di `start_session`, mai insieme: il riepilogo direbbe «avviata»
una sessione rifiutata.

### Con i subagenti, al posto delle sessioni (Zyruel, 22/12/2026)

La catena va avanti da sola, senza messaggi di Zyruel. Provato nella catena 179–178:

- Un subagente **non entra** da solo in una copia (`EnterWorktree` rifiutato), e con
  `isolation: "worktree"` non può scrivere fuori dal suo worktree. **Funziona:** l'orchestratrice fa
  `EnterWorktree` sulla copia dell'area e lancia l'`Agent` da lì, senza `isolation`; resta nella copia
  finché il subagente non ha consegnato. Uno solo alla volta.
- La coda su `dev` e `.claude/` le scrive l'orchestratrice (dopo `ExitWorktree`); il brief lo dice:
  il subagente non chiama `EnterWorktree`, `update_plan`, `wrap_up`, `start_session`.
- I brief sono quelli delle sezioni 2 e 4 con queste differenze; `effort` come dice il prompt.
- Se l'app ha già messo la sessione in una copia, `ExitWorktree` risponde «No-op»: la coda si scrive con i
  percorsi assoluti e `git -C` sulla cartella principale (catena 214–216: funziona).
- Una sessione avviata con `cwd` parte da un messaggio di Zyruel, ma da un turno automatico in Remote Control è
  rifiutata: con Zyruel in Remote Control si propongono subito i subagenti (214–216).
- Il brief di un prompt di prove ripete la regola di `/prova` §4 sui gesti che cambiano i file (`solo_finti`).

## 4. La revisione esterna ristretta (un figlio per prompt di codice)

**Ristretta, e solo sul codice** (Zyruel, 28/12/2026). Un prompt che tocca solo `prove/` e documenti
non ha revisione esterna: chi lo fa lancia una volta ogni script che importa ciò che ha cambiato (nel
183 `menu-lista-prova.py` non partiva più). Nella 1.0.0-beta.17, 38 revisioni: 71 punti di codice,
170 di prove o documenti, 74 falsi allarmi; sui cinque prompt di sole prove, 72 M token e 0 di codice.

Contesto pulito: **senza il resoconto del figlio**, apposta; il prompt si legge dalla storia di git
(`git show <commit>:docs/prompt/NNN-….md`), il lavoro dal diff dei commit. Stessi parametri di avvio,
titolo «Revisione esterna del prompt NNN (…)». Brief:

> Rivedi il lavoro del prompt NNN. Il prompt è `git show <commit>:docs/prompt/NNN-….md`; il lavoro è
> nei commit `<hash>` sul ramo `<ramo>` (copia `<percorso>`: `EnterWorktree` per primo, poi `git -C`),
> la coda su `dev` nei commit `<hash>`. Nessuno ti ha spiegato come è stato fatto.
> In ordine: (1) confronta punto per punto «Da fare» e «Fatto quando» con ciò che il codice fa, senza
> fidarti di commenti e messaggi di commit; (2) cerca difetti di correttezza, in particolare `<l'area
> a rischio: thread, attese sul thread dell'interfaccia, cancellazioni, rete, …>`, e usa `/controllo`;
> (3) rifai le prove dei casi toccati (`--caso`), e per ogni correzione vedi che la prova **fallisce senza**, in una copia
> temporanea fuori dal ramo (`git worktree add` fuori dal repository, poi `git worktree remove
> --force`); se il prompt cambia il motore, unisci `dev-core` in copie temporanee delle app e
> compila (non committare); (4) controlla ARCHITETTURA, NOVITA e DESIGN contro il codice; (5) correggi
> sul ramo **solo** ciò che viola una regola scritta (`CLAUDE.md`, DESIGN), perde dati, fa agire un
> comando sul file sbagliato, non compila o dà avvisi, fa fallire una prova o la fa passare a torto,
> o rende falso un documento; (6) alla fine, sul codice definitivo, lancia una volta le suite intere dell'area
> toccata (chi ha fatto il prompt ha lanciato solo i casi toccati). Il resto (stile, un nome, un caso di confine che rispetta le regole) è
> una riga nel resoconto: niente correzione, niente voce, niente scelta. Un difetto vero fuori area o
> una regola che manca va in `da-sistemare.md` (da `dev-zf`) con file, scenario e motivo; commit
> «Revisione NNN: …» e push (mai `main`). Stesse regole da sessione figlia del prompt.
> **Resoconto finale:** 5 righe di sintesi che cominciano con «Punti veri di codice N, di prove o
> documenti M, falsi allarmi K», poi i rilievi numerati (gravità, `file:riga`, scenario, «corretto» /
> «scritto in …» / «non corretto perché …»), poi cosa hai provato e cosa no, con gli hash.

I tre numeri servono a `/zw:review`: token della revisione divisi per N. Saltare la revisione di un
prompt di codice, anche di un riordino, non è una scelta dell'orchestratrice: nella 1.0.0-beta.17 due
riordini su quattro (204 e 208) avevano difetti veri.

## 5. Chiusura

Un riepilogo a Zyruel in italiano: per prompt, figlio e revisione (hash, i tre numeri, token dalla
nota), cosa non è provato e perché, cosa resta in `da-sistemare.md` o nell'elenco delle scelte.
Una modifica a `.claude/` approvata e non applicata (l'orchestratrice può essere a sua volta una
sessione figlia) non resta nel riepilogo: va in `da-sistemare.md` con il testo esatto. Nella
1.0.0-beta.17 due si sono perse «per la sessione madre».
Le sessioni dei figli si archiviano solo con il sì di Zyruel. Se un passo si è ripetuto a mano (un
errore, un brief da correggere), la correzione va in questo file, non in memoria.
