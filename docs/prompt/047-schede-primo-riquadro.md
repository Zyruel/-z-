# 047 · Schede del primo riquadro allineate a quelle degli altri
Stato: in corso · Dopo: 044 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

Scritto da una sessione Sonnet, non Opus: rileggere i fatti sotto prima di cominciare.

## Obiettivo
Con due o più riquadri, la prima scheda del riquadro in alto a sinistra comincia alla stessa distanza dal
bordo sinistro del suo riquadro (`GAP_S`) a cui comincia quella degli altri, e non più spostata a destra da ⚙ e
dal pulsante dei profili.

## Perché
Segnalazione di Zyruel (9/12): dall'introduzione dei riquadri le schede del primo riquadro (quello a
sinistra con 2 riquadri, in alto a sinistra con più di 2) risultano disallineate rispetto a quelle degli altri.
Verificato nel codice: `titleLayout` (`app.cpp:146`) parte da `A.rowX0`, che per il primo riquadro è 0
(`panes.cpp:281`, sopra la barra laterale), e per `firstPane` somma `btnW + profW` (⚙ e profili, `chrome.cpp:72-73`)
prima di `tabStripX`; per gli altri `rowX0 = paneX` e le schede cominciano a `paneX + GAP_S`.
`docs/DESIGN.md` §10 ("Composizione" e "Barra del titolo") dice oggi che le righe del primo riquadro
cominciano al bordo della finestra con ⚙, profili, ▯: è Deciso, quindi cambia solo dopo il sì di Zyruel.

## Da leggere
`titleLayout` e `panesLayout` (`app.cpp`, `panes.cpp:272`); chi usa `A.tabStripX` (`drag.cpp:942`,
`tabdrag.cpp:104,246`, `tabs.cpp:895,912`); `A.profHoldW` (`tabs.cpp:177`); DESIGN §10 "Barra del titolo".
Misure in `theme.h`: `SIDE_W` 210, `SIDE_MIN` 150, `PROFILE_NAME_MAX` 160, `TAB_MIN` 70.

## Da fare
1. Chiedere a Zyruel le due scelte sotto; scrivere la risposta e il perché in DESIGN §10 prima del codice.
2. Con la variante scelta, cambiare `titleLayout`: `tabStripX` del primo riquadro = `paneX + GAP_S`. Con la
   variante A il nome del profilo si accorcia allo spazio sopra la barra laterale (`paneX - btnW - …`), non più a
   quello che lasciano le schede: controllare se `profHoldW` serve ancora.
3. Con la barra laterale nascosta (`sideW` 0, `app.cpp:229`) `paneX` è 0 e ⚙ e profili non hanno posto sopra di lei:
   lì le schede restano dopo di loro, come oggi.
4. Provare (`/prova`): 2 riquadri affiancati, 3 o più, barra laterale a 150 / 210 / nascosta, scala 175%, nome di
   profilo lungo, molte schede, linea d'inserimento del trascinamento di una scheda (`tabdrag.cpp`).
   Guardare anche il tratto tra barra laterale e riquadro sulla fila delle schede.

## Fuori dal compito
Pulsanti ⚙ e profili (menu, tooltip, tasto destro), le schede degli altri riquadri, la riga del percorso.

## Da chiedere a Zyruel
1. Dove vanno ⚙ e profili? **A (consigliata, Proposta mia):** restano sopra la barra laterale e le schede cominciano
   dove comincia il riquadro; costo: il nome del profilo ha meno spazio (150 px al minimo). **B:** a destra, prima
   di – □ ×; costo: lontani dalla barra laterale, in un posto che oggi è dello spazio per trascinare. **C:** una
   fila in più; costo: altezza.
2. Solo con più riquadri, o sempre (anche con uno)? Proposta: sempre, una regola sola.

## Risposte di Zyruel (9/12) — il codice parte da qui
Scritte in DESIGN §10 ("Composizione", "Barra del titolo"); le strade non prese in `idee.md`.
- Né A né B né C: **un blocco ⚙, profili, ▯ in alto a sinistra, sopra la barra laterale e indipendente da lei**
  (potrà essere compressa). **▯ passa dalla riga del percorso alla barra del titolo** (`chromeRect`, `CH_SIDEBAR`,
  `chrome.cpp:77`; l'ordine ⚙, profili, ▯ è Proposta). Blocco compatto: il profilo si accorcia alla sola icona
  quando la barra è stretta, così sta sempre in `SIDE_MIN`; con la barra nascosta le schede del primo riquadro
  cominciano dopo il blocco (unico caso non allineato).
- **Sempre**, anche con un riquadro solo. I motivi del blocco compatto e del "sempre" sono proposti da Claude, da confermare.
- Da fare in più rispetto a sopra: togliere ▯ dalla riga del percorso (il suo posto a sinistra, `A.navW`, si libera);
  il nome del profilo si accorcia allo spazio sopra la barra, non a quello che lasciano le schede (`profHoldW`).
- Il codice aspetta il commit del 044: `src/app.h`, `src/panes.cpp`, `src/tabs.cpp` hanno modifiche non committate.

## Fatto quando
Con 2 e con 4 riquadri la prima scheda di ogni riquadro in alto comincia a `GAP_S` dal bordo sinistro del suo
riquadro (misurato a schermo); zero avvisi MSVC; DESIGN §10 e `NOVITA.md` aggiornati; `build\z-f-log.txt` pulito.
