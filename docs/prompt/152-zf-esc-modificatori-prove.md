# 152 · Correzioni di [z]f: Esc e cursore, tasto Windows, due prove
Stato: in corso · ramo dev-zf · Dopo: — (il 150 è chiuso) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Quattro voci di `da-sistemare.md` corrette: Esc sul trascinamento armato rimette il cursore, [z]f usa la lista dei
modificatori del motore, `prove\vai-a-misura.cpp` misura il codice vero, il caso «server» di
`prove\aggiornamento-cartella.py` non fallisce a caso.

## Perché
Ciclo di correzioni del 19/12/2026. Segue il 150 perché il punto 2 usa `keyIsModifier` nel motore. Comincia con
`git merge dev-core` (dopo il 150) e `git merge dev`.

## Da leggere
`docs/z-f/da-sistemare.md` (le quattro voci), DESIGN §7 «Rettangolo», `app/z-f/drag.cpp` (`dragCancelArmed`),
`app/z-f/listmouse.cpp` (`mqCancel`), `app/z-f/input.cpp` righe 46, 257, 262, 409, `prove\tabella-misura.cpp` (come
include il codice vero con `ZF_NO_MAIN`), `prove\aggiornamenti-prova.py`, `core/update.cpp` (`UPD_TRIES`).

## Da fare
1. Esc (deciso, sotto): `dragCancelArmed` rimette anche il cursore di prima, come `mqCancel` (`A.sel = r` alla pressione:
   salvare il valore di prima insieme alla selezione). Prova con la finestra: premere su una voce già selezionata,
   Esc, controllare cursore e selezione; DESIGN §7 «Rettangolo» lo dice.
2. Win: `keyIsModifier` esce da `app.h` e si usa quello del motore (150, `core/base.h`, stessa firma: finché
   non si toglie da `app.h` l'unione di `dev-core` non compila, «ridefinizione»); il commento di `input.cpp:262`
   («quelli che menuKey salta: non keyIsModifier») si toglie, e `modifier` lì diventa `keyIsModifier(vk)`.
3. `prove\vai-a-misura.cpp`: includere `goto.cpp` vero (unity build con `ZF_NO_MAIN`, come `tabella-misura.cpp`) invece
   della copia del 26/11; se non si può senza trascinarsi mezza app, toglierlo e lasciare il confronto con F12 in
   `/prova`. Una delle due, con la misura prima e dopo.
4. `prove\aggiornamento-cartella.py`, caso «server»: due voci dicono la stessa cosa (stato 5, codice 12030 al
   download, una su 3-4 volte): una sola. Riprodurre in 10 giri, capire se è il server di prova (un thread, Connection:
   close) o il tentativo (`UPD_TRIES`) o l'avvio; correggere la prova (attesa che il server risponda davvero) e, se è
   il tentativo, scrivere cosa vede un utente. Un esito «NO» di quel caso non vale finché non è stabile in 10 giri.
5. Togliere da `da-sistemare.md` la voce della skill `/controllo` (fatta il 19/12 su `dev`: `trayThread` tra i thread
   che vivono quanto qualcosa, le attese di `trayStop` e `trayQuit` tra le eccezioni), e quella del DESIGN comune
   che non nomina i glifi dei gruppi (fatta nel 150: è solo nella copia di `dev-zf`, quella di `dev-core` non l'ha).
   Poi, dal 150: `sidebarLayout` rifà da sé l'hover di ⚙ dall'ultimo punto di `sidebarOptionsHover`: guardare se
   la riga di `hoverFollowList` (`input.cpp`, `GetCursorPos`) che fa lo stesso per ⚙ serve ancora (resta se
   copre il mouse fermo con un menu aperto, dove l'app non chiama `sidebarOptionsHover`); una cosa in un posto solo.
6. ARCHITETTURA, NOVITA (Correzioni), zero avvisi MSVC e zig, `/controllo`, `/zw:close`.

## Fuori dal compito
Il confronto (153), `resolveStartArg` (154), il tray.

## Deciso con Zyruel (19/12/2026)
- **Esc:** `dragCancelArmed` rimette anche il cursore. Motivo (confermato da Zyruel il
  19/12/2026): un solo comportamento per Esc, come il rettangolo. Non scelto: lasciare così e scrivere nel DESIGN §7,
  «Rettangolo», che il cursore resta sulla voce premuta.

## Fatto quando
I due casi di Esc (rettangolo e trascinamento armato) rimettono selezione e cursore, provati con la finestra; `vai-a-misura`
include il codice vero o non c'è più; `aggiornamento-cartella.py` passa il caso «server» 10 giri su 10.
