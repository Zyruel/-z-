# 168 · Gli script di prova del confronto tornano validi
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: dev, nella cartella principale

## Obiettivo
`prove\confronto-ordine-prova.py`, `confronto-azioni-prova.py rete` e le prove con coordinate fisse di `confronto-prova.py` provano davvero quello che dicono, e `riquadri-prova.py` ha la prova `guide`. Nessun file di codice cambia: l'exe di rilascio resta com'è.

## Perché
Le prove a schermo del 21/12/2026 hanno trovato che quattro script del confronto sono vecchi o non provano niente (una prova che passa senza provare è peggio di una che manca). Le voci sono in `docs/z-f/da-sistemare.md`.

## Da leggere
- `docs/z-f/da-sistemare.md`: le voci «`confronto-ordine-prova.py`: l'ordine per Data non viene mai applicato», «`confronto-azioni-prova.py rete` è vecchia», «`confronto-prova.py`: le prove con coordinate fisse…», «`confronto-prova.py`: `rotella_in`».
- `prove/da-verificare.md`, la voce «Portare la prova delle guide in `riquadri-prova.py`» (sezione «Scheda trascinata»).
- `.claude/skills/prova/SKILL.md` §3 e §4.1 (gli script con `finestre-prova.py` come libreria, i messaggi alla finestra).

## Da fare
1. Con `/zw:fix`: prima il caso che fallisce (la prova che passa senza provare Data: falla fallire su una build dove l'ordine per Data è sbagliato, o a mano con una foto), poi la correzione (attivare il riquadro dell'intestazione prima di cliccarla).
2. `rete`: rispondere alla finestra della shell come fa `rete-conferma` (`premi(h, "si")`), o toglierla se `rete-conferma` basta (la scelta è tua, dilla nel resoconto).
3. Coordinate fisse: misurare con una foto nella finestra del confronto (984 × 672 a 96 DPI, senza barra laterale né schede, con la colonna di mezzo), aggiornare `COORDINATE`, poi togliere i nomi da `COORDINATE` e lanciare ogni prova (`gesti`, `gruppi`, `menu`, `allineate`, `misura-vista`, `misura-filtro-stato`, `seguente`, `cursore`, `copia-differenze`, `contenuto-grande`).
4. `rotella_in` e `Prova.rotella`: aggiungere `fx, fy` in `prove\finestre-prova.py` di [z]f. **Il file deve restare uguale in [z]t**: scrivere in `da-sistemare.md` che una sessione di [z]t lo copia (la voce c'è già per `Prova.davanti`: aggiungerci questa).
5. `guide`: portare la prova in `riquadri-prova.py` (trascinare con `WM_MOUSEMOVE` e `MK_LBUTTON`, foto a ogni passo, rilascio su una guida).
6. Lanciare tutte le prove toccate, a PC fermo o con soli messaggi; poi `/zw:close`.

## Fuori dal compito
- Qualunque file di `core/`, `app/` o `build.bat`. Un difetto del programma trovato strada facendo va in `da-sistemare.md`, non si corregge.
- La copia di `finestre-prova.py` in [z]t.

## Fatto quando
- Ogni prova toccata passa e fallisce su un caso sbagliato noto (`confronto-ordine-prova.py` per Data: anche questo).
- Le voci corrette sono tolte da `da-sistemare.md` e `da-verificare.md`; `git status` ha solo file di `prove\` e documenti.
