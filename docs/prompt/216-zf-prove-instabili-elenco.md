# 216 · [z]f: le prove che falliscono a volte, e `da-sistemare.md` ripulito
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Una prova di [z]f che fallisce dice perché, `confronto-prova.py` prova solo ciò che esiste, e in `da-sistemare.md` restano solo
voci ancora vere.

## Perché
Quattro voci descrivono prove fallite una volta senza causa: senza foto e stato al momento dell'errore non si trova. Altre voci
sono già fatte, o non sono lavoro da fare.

## Da leggere
Le voci per intero in `docs/z-f/da-sistemare.md`; `prove/destinazione-vaia-prova.py`, `prove/filtro-casella-prova.py`,
`prove/finti.py`, `prove/confronto-prova.py`.

## Da fare
1. **Prove instabili** (`destinazione-vaia-prova.py`: copia finta, «zzlk non si è aperta», i due casi del 201;
   `filtro-casella-prova.py`: cursore del campo, clic sul vuoto delle schede). Si cerca la causa leggendo il codice delle prove
   (tasti con Ctrl letti dopo che `con` ha rimesso la tastiera, attese a tempo invece che su uno stato). Dove si trova, si
   corregge; dove no, il fallimento salva da sé la foto, l'intestazione o il registro della copia finta. Niente attese allungate alla cieca.
2. **`confronto-prova.py`:** `gesti`, `cursore` (due Maiusc+clic, DESIGN §7) e `copia-differenze` (foto a 0 ms) riscritte a
   messaggi (`finestra-prova.py`), senza mouse vero. `menu`, `misura-filtro-stato` e `seguente` provano la colonna Stato, che non
   c'è più: si tolgono, con `STATO_ASSENTE`. Si toglie anche il rimando in `prove/da-verificare.md`, se c'è.
3. **`da-sistemare.md`**, ogni voce ricontrollata sul codice prima di toglierla:
   - già fatte, da togliere: le tre di [z]t (Backspace, tooltip della ×, adattarsi al 209), le due su `finestre-prova.py` uguale in [z]t
     e «`finestre-prova.py` non imposta `ZF_DIETRO`» (214); «Voci lente nel registro» si riscrive: il PID c'è (214), restano il
     `0x0020` da 45 ms e i «Present lento»;
   - in `docs/z-f/idee.md`: la cartella creata da Copia → che resta dopo Ctrl+Z, la cartella vera chiamata `.zip` nel confronto,
     gli avvisi troncati nei riquadri stretti, `UPD_NET_SLOW_MS`;
   - in `prove/solo-zyruel.md` con la marca `(lavoro)`: il percorso di rete scritto in «Vai a»;
   - la memoria della finestra principale: Zyruel ha detto no alla prova da 3000 giri; si toglie, con il residuo misurato in
     ARCHITETTURA se non c'è già;
   - `M_CMP_WITH_SEL` senza scorciatoia: tra le eccezioni del DESIGN di [z]f §4. `C_GRAPH_2` resta *Proposta*: la chiede l'orchestratrice.
4. **Due commenti rimasti dalla revisione del 215:** in `app/z-f/comparefs.cpp` (vicino a `cmpVerdictsClear`) «è l'unica funzione
   di questo file che lo fa» non è più vero, lo fa anche `cmpReadThreads` (solo aritmetica); l'intestazione di
   `prove/confronto-esiti-prova.cpp` elenca i controlli 1–6 e manca il 7.

## Fuori dal compito
Il codice di `app/` e `core/`, tranne il commento del punto 4: un difetto trovato qui è una voce nuova in `da-sistemare.md`.

## Da chiedere a Zyruel
Niente.

## Fatto quando
Le suite intere di `filtro-casella-prova.py` e `destinazione-vaia-prova.py` passano una volta, alla fine; ogni prova di
`confronto-prova.py` parte e finisce; il resoconto ha una riga per ogni voce tolta o spostata, con la prova che era vera.
