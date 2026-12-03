# 037 · Profili con la configurazione completa: tutte le finestre
Stato: pronto · Dopo: 036 · In parallelo con: —

## Obiettivo
Un profilo salva e riapre la configurazione completa: tutte le finestre aperte, ognuna con le sue
schede e l'anteprima.

## Perché
DESIGN §10, "Profili" (Deciso da Zyruel il 3/12: "Il profilo salva la configurazione completa").
Con il processo unico (032–036) le finestre sono tutte nello stesso processo, e il formato con più
finestre c'è già dal 035. `idee.md`, "Profili: le strade non prese", diceva che sarebbe tornato
semplice.

## Da leggere
- `docs/DESIGN.md` §7 "Profili" e §10; `docs/ARCHITETTURA.md`, "Profili" e "Schede".
- `src/profiles.cpp`, `src/tabs.cpp` (il formato con più finestre del 035).

## Da fare
1. `profili.txt`: un profilo tiene più finestre, e i profili di oggi (una finestra) si leggono
   ancora.
2. Salvare un profilo prende tutte le finestre del processo; aprirlo con "sostituisce" chiude
   quelle in più e crea quelle che mancano, con l'opzione "finestra nuova" le apre accanto.
3. Aggiornare DESIGN §7 "Profili" e togliere la voce da §10 quando tutto il processo unico è
   fatto; la voce "Le schede di tutte le finestre" di `idee.md` passa tra le cose fatte.

## Da chiedere a Zyruel
Le Proposte di DESIGN §10 sui profili: posizione e misure delle finestre nel profilo; cosa fa
"sostituisce" con le finestre in più.

## Fatto quando
- Zero avvisi con MSVC e zig; un profilo con tre finestre si salva e si riapre uguale.
