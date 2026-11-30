# 013 · Profili: le schede aperte salvate con un nome
Stato: in corso · Dopo: 012 (gli stessi documenti) · In parallelo con: —

## Obiettivo
Si salvano con un nome le cartelle aperte in quel momento e si riapre al volo un profilo scelto.

## Perché
Richiesta di Zyruel del 30/11/2026. In `idee.md` la sezione "Tutte le finestre in un solo
processo" rimanda a questo prompt: a fine lavoro il rimando va tolto o aggiornato.

## Da leggere
- `src/tabs.cpp`: `tabPlace`, `tabsSerialize`, `tabsParse`, `tabsRestore` (con `replace`),
  `onStartTabs`; come si legge `schede.txt` all'avvio dal thread veloce.
- `saveDataAsync` e `readDataLines`; `TextField`/`drawField`; `menuAdd`/`menuPlace`; "Vai a"
  (`goto.cpp`, `GoItem`) se il profilo si sceglie da lì.
- DESIGN.md: menu, pannelli, avvisi (§7); ARCHITETTURA.md: schede e avvio.

## Da chiedere a Zyruel (prima di scrivere codice, con `/zw:decide`)
1. Cosa tiene un profilo: le schede della finestra da cui si salva, o tutte le finestre aperte
   (con un processo per finestra servirebbe chiedere le schede a ognuna con un messaggio: più
   codice).
2. Aprire un profilo: sostituisce le schede della finestra, le aggiunge, o apre una finestra
   nuova.
3. Dove si salva e si sceglie: menu delle schede, "Vai a" (i profili come voci da cercare), o un
   gruppo nella barra laterale.
4. Aggiornare un profilo salvandolo di nuovo con lo stesso nome, e come si toglie.

## Da fare
1. Un file `profili.txt` (nome e righe di `tabsSerialize` per profilo), letto solo quando serve o
   dal thread veloce se è piccolo, scritto con `saveDataAsync`; si può modificare a mano.
2. "Salva come profilo…" con il nome in un `TextField`, avviso con `notice`, niente finestre.
3. L'elenco dei profili dove ha scelto Zyruel; aprirne uno passa da `tabsRestore` (le schede in
   attesa si caricano quando diventano attive: nessuna lettura in più).
4. Misurare: avvio uguale a prima se non ci sono profili; apertura di un profilo.

## Fuori dal compito
- Un processo solo per tutte le finestre (`idee.md`). Le cartelle affiancate.

## Fatto quando
- Si salva un profilo, si chiude [z]f, lo si riapre e il profilo riporta le stesse cartelle con la
  voce selezionata; due profili diversi non si mescolano; un `profili.txt` mancante o rovinato non
  dà errori.
- Zero avvisi MSVC, avvio misurato, `/controllo`, DESIGN.md (l'elemento nuovo), ARCHITETTURA.md,
  NOVITA.md e README aggiornati.
