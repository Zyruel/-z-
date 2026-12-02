# 017 · Profili e barra del titolo: ritocchi dalla revisione della 1.0.0-beta.11
Stato: pronto · Dopo: nessuno · In parallelo con: nessuno

## Obiettivo
I punti minori su profili e barra del titolo trovati prima del rilascio della 1.0.0-beta.11 sono
corretti o scritti come scelte.

## Perché
Revisione e `/controllo cambiati` del 2/12/2026, prima della 1.0.0-beta.11: Zyruel ha scelto di
correggerli nella beta.12.

## Da leggere
DESIGN §7 "Profili" e "Barra del titolo"; ARCHITETTURA, "Profili"; `src/profiles.cpp`,
`newWindowThread` in `src/menu.cpp`, `drawChromeButton`/`drawChromeProfile` in `src/chrome.cpp`.

## Da fare
1. Conferma dell'eliminazione (`profMenuExec`, `PM.armedAt`): il secondo clic si scarta per tempo
   (entro `GetDoubleClickTime`), anche quando è un `WM_LBUTTONDOWN` voluto fuori dal rettangolo
   del doppio clic. Saltarlo solo se arriva da `WM_LBUTTONDBLCLK`, come il cestino dei preferiti.
2. Glifi salva ed elimina della tendina: il fondo compare di colpo; il cestino dei preferiti ha la
   dissolvenza. Chiedere a Zyruel se "come il cestino" la comprende (sotto).
3. Finestra nuova: `exePath` + riga di comando + `CreateThread(newWindowThread, new std::wstring[2]…)`
   è copiato in `menu.cpp`, `profiles.cpp` (`profileOpen`) e `zipout.cpp`, e se il thread non parte
   l'array non si libera e non c'è avviso. Un `newWindowStart(args)` unico, con `notice`.
4. Il fondo del pulsante dei profili (`drawChromeProfile`) rifà quello di `drawChromeButton`: una
   funzione sola per il fondo dei pulsanti della barra.
5. `titleMouseOver` guarda solo le coordinate: con una finestra di un'altra app sopra la barra la
   tenuta delle larghezze resta. Aggiungere `WindowFromPoint(p) == A.hwnd`.
6. Un profilo aperto "in una finestra nuova" mentre la sua modifica è ancora in `g_profOps`
   (scrittura in corso o in attesa del tentativo a tempo): la finestra nuova legge il file vecchio
   e dice "non trovato" o apre la versione di prima. Un avviso, o aprire dopo `profilesDone(ok)`.
7. Duplicazioni piccole: il ciclo "leggi `profili.txt`, `Sleep(SAVE_RETRY)`, `SAVE_TRIES` volte" in
   `profilesMake` e nel ramo `--profilo` di `sideFastThread` (un `profilesReadRetry`); la ricerca di
   `profili.txt` in `g_pendingWrites` in `profilesReadThread` e `profilesRequeue`.

## Fuori dal compito
Preferiti-file (018), copia "nome (2)" (019).

## Da chiedere a Zyruel
- Punto 2: dissolvenza sui glifi della tendina, o scriverlo in DESIGN come differenza voluta.

## Fatto quando
Zero avvisi con MSVC; le prove a schermo di 1, 2 e 5 fatte o scritte in `prove\da-verificare.md`;
`/controllo` sui file toccati.
