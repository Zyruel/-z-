# 009 · Barra laterale e voci di rete: piccole correzioni
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Le voci di barra laterale e rete di `docs/da-sistemare.md` sono corrette e tolte dall'elenco:
n. 19–27, 37, 39, 41, 42 della revisione prima della 1.0.0-beta.10.

## Perché
Punti minori di `/code-review` e `/controllo cambiati` del 29/11 (commit a1450b5) sulle voci di
rete non raggiungibili (glifo rosso, "Ricollega…", togliere la voce). Zyruel il 30/11 ha scelto
di farli un gruppo per sessione.

## Da leggere
- `docs/da-sistemare.md`: "Barra laterale e voci di rete", n. 37 ("Pulizia"), n. 39 ("C'erano già
  prima del ramo"), n. 41 e 42 ("Domande di comportamento"). Le righe citate possono essere
  spostate: cercare per nome.
- ARCHITETTURA.md: "Barra laterale" ("Voci non raggiungibili", "Ricollegare", "Quando si rilegge").
- DESIGN.md §7: le voci non raggiungibili della barra laterale e "Ricollega…".
- `prove\da-verificare.md`: "Voci di rete non raggiungibili nella barra laterale", per come si
  prova la rete senza toccare le unità di Zyruel.

## Da fare
1. N. 41 (**Deciso** da Zyruel il 30/11): dopo "Ricollega…" riuscito si apre la voce solo se la
   scheda è ancora nella cartella in cui era al clic; altrimenti il glifo sparisce e un `notice`
   dice che la voce è ricollegata. In DESIGN §7 la regola si scrive una volta sola.
2. Le n. 19–27, 37, 39. Le voci "dubbio" o "probabile" (n. 21, 26, 39, 42): prima si verifica sul
   codice o a schermo che il caso esiste, poi si corregge; se non esiste, si toglie dicendolo.
3. N. 37: il "togli" di una voce deciso in un posto solo, usato dai due menu e dal tooltip.
4. Prove a schermo in z-f-dev (`/prova`); quelle di rete che non si possono fare vanno in
   `prove\da-verificare.md`.

## Fuori dal compito
Anteprima e tastiera (prompt 008), misure e tema (prompt 010). Le condivisioni visitate
(`idee.md`, "Rete").

## Da chiedere a Zyruel
- N. 42, se il caso esiste: cosa dire quando la shell ha eliminato per sempre il percorso di rete
  (Cestino disattivato) invece di "Percorso di rete nel Cestino".

## Fatto quando
- Le voci n. 19–27, 37, 39, 41, 42 non sono più in `da-sistemare.md`, oppure dicono perché restano.
- "Ricollega…" su una voce, poi un'altra cartella prima dell'esito: la scheda resta dov'è e
  compare l'avviso (se la prova di rete non si può fare, è in `da-verificare.md`).
- Zero avvisi con MSVC e zig; `/controllo` sui file cambiati; ARCHITETTURA, DESIGN e NOVITA
  aggiornati dove cambia qualcosa.
