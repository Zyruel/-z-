# 008 · Anteprima, Markdown e tastiera: piccole correzioni
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Le voci di anteprima, Markdown e tastiera di `docs/da-sistemare.md` sono corrette e tolte
dall'elenco: n. 10–18, 28, 38, 40 della revisione prima della 1.0.0-beta.10, e "Alt da solo".

## Perché
Punti minori di `/code-review` e `/controllo cambiati` del 29/11 (commit a1450b5), rimandati per
non allungare quella sessione. Zyruel il 30/11 ha scelto di farli un gruppo per sessione; questo
è il primo. Le descrizioni delle voci sono in `da-sistemare.md`, con i numeri.

## Da leggere
- `docs/da-sistemare.md`: "Alt da solo" in cima, "Anteprima e Markdown", "Tastiera e mouse", e le
  n. 38 e 40. Le righe citate lì possono essere spostate di qualche riga: cercare per nome.
- ARCHITETTURA.md: "Tooltip e anteprima" (le parti "Testo" e "Testo formattato", Markdown), "Menu e
  comandi della shell" (F10, per Alt).
- DESIGN.md: "Pannello di anteprima" (§7), §6 per la dissolvenza dell'hover (n. 16).

## Da fare
1. Alt da solo (**Deciso** da Zyruel il 30/11): il rilascio di Alt da solo non passa a
   `DefWindowProc`, come F10 in `WM_SYSKEYUP` (`src/input.cpp`). Provare che restano Alt+Spazio
   (menu di sistema), Alt+F4, Alt+Tab, Alt+frecce, Alt+P, Alt+trascina; nel registro non c'è più
   il "messaggio lento 0x0105".
2. Le n. 10–18, 28, 38, 40, nell'ordine che conviene al codice. La n. 11 dice "da verificare":
   prima la prova (due file con BOM uniti), poi la correzione. La n. 40: la costante in `theme.h`.
3. Prove a schermo in z-f-dev (`/prova`) con i file di `prove\formattata-prova.py`, a 100% e, se
   si può, a 175%; quelle che restano in `prove\da-verificare.md`.

## Fuori dal compito
Barra laterale e rete (prompt 009), misure e tema (prompt 010). Se la n. 13 (stili in linea
quadratici) chiede più di una correzione locale, la si propone come prompt a parte.

## Da chiedere a Zyruel
Niente di noto. Una scelta di comportamento che salta fuori si chiede prima di scriverla.

## Fatto quando
- Le voci n. 10–18, 28, 38, 40 e "Alt da solo" non sono più in `da-sistemare.md`, oppure dicono
  perché restano (una n. "dubbio" verificata e non vera si toglie dicendolo nel commit).
- Alt premuto e rilasciato da solo, poi una lettera: la lettera arriva a [z]f (filtro per nome).
- Zero avvisi con MSVC e zig; `/controllo` sui file cambiati; ARCHITETTURA, DESIGN e NOVITA
  aggiornati dove cambia qualcosa.
