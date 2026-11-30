# 011 · Backspace senza cartella superiore; copia nella stessa cartella con "nome (2)"
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Backspace non risale più alla cartella superiore (resta Alt+↑), e copiare un elemento nella sua
stessa cartella crea "nome (2)" invece dell'errore della shell.

## Perché
Due richieste di Zyruel del 30/11/2026, decise in chat. Backspace: "da rimuovere lasciando solo
Alt+↑". Copia: oggi Ctrl+C e Ctrl+V nella stessa cartella danno la finestra della shell "la
cartella di destinazione e quella di origine coincidono" (solo Ignora o Annulla, visto da Zyruel
al lavoro e a casa); il formato scelto è "nome (2)" (`idee.md`, "Copia nella stessa cartella").

## Da leggere
- `src/input.cpp`, `onKey`: `case VK_BACK` e il calcolo di `window` per `cmd == 0`.
- `src/options.cpp`, `kShortcuts`: la riga di `M_UP` e quella del filtro.
- `src/fileops.cpp`: `runTransfer`, `foRun`, `FoItem::name`.
- DESIGN.md: le parti su Backspace (cerca "Backspace") e §7, "Avvisi".

## Da fare
1. Backspace toglie solo l'ultima lettera del filtro (lista o anteprima); senza filtro non fa
   niente. Togliere "Backspace" dalla riga di `M_UP` in `kShortcuts`, dal README e da DESIGN.md
   dove lo legano alla cartella superiore. Controllare che la tastiera nell'anteprima resti giusta
   (`window` in `onKey`).
2. In `runTransfer`, per una copia (non uno spostamento) di un elemento nella cartella dove già
   si trova: sul thread, il primo nome libero "nome (2)", "nome (3)"… (per un file prima
   dell'estensione: "relazione (2).docx"; per una cartella in fondo), messo in `FoItem::name`.
   Vale per Ctrl+V e per il trascinamento con copia nella stessa cartella, se passa da lì.
3. Il cursore va sulla copia nuova, come dopo una copia normale; Ctrl+Z la toglie (`IK_CREATED`,
   senza `IF_REPLACED`).

## Fuori dal compito
- Incolla da un'altra cartella su un nome che c'è già: resta la finestra della shell a tre scelte.
- Lo spostamento (Taglia e Incolla nella stessa cartella non fa niente, già così).

## Da chiedere a Zyruel
- Se un nome che finisce già con " (2)" deve diventare " (3)" o " (2) (2)" (Windows fa il primo).

## Fatto quando
- Backspace senza filtro non cambia cartella, nella lista e nell'anteprima; con il filtro toglie
  una lettera; Alt+↑ risale; la tabella delle scorciatoie (F1 o opzioni) non nomina più Backspace
  per la cartella superiore.
- Copia e Incolla di un file e di una cartella nella stessa cartella creano "nome (2)", poi
  "nome (3)", senza finestre; Ctrl+Z toglie la copia. Provato in una cartella di prova (`/prova`).
- Zero avvisi MSVC, `/controllo` sui file cambiati, NOVITA.md aggiornato.
