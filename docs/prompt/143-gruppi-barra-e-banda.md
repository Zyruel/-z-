# 143 · [z]f: un glifo per gruppo nella barra laterale, e i gruppi nella banda a barra chiusa
Stato: in corso · ramo dev-zf · Dopo: 142 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Barra aperta: "Preferiti" ha la ☆ a sinistra del titolo e "Questo PC" il glifo del monitor al posto
dell'icona del PC. Barra chiusa: sotto i profili, nella banda, un glifo per gruppo; il clic apre un
menu con le voci del gruppo, e una voce si apre come dalla barra aperta.

## Perché
Richiesta di Zyruel (19/12/2026): ordine nella colonna di sinistra, un glifo per ogni gruppo nello
stesso stile, e i gruppi raggiungibili anche a barra chiusa. Deciso da Zyruel:
- glifi: `IC_STAR` per Preferiti, `IC_THIS_PC` (E7F4, monitor) per Questo PC, dal 142;
- il menu di un gruppo si apre **solo col clic** (al passaggio: il tooltip col nome), perché tutti i
  menu della suite si aprono col clic; si chiude come gli altri (clic fuori, Esc, una scelta);
- il menu di Questo PC: in cima "Questo PC", un separatore, poi unità e percorsi di rete (`A.drives`).

## Da leggere
`docs/z-f/DESIGN.md`: "Composizione della finestra" (la banda, righe 90–96 e 161–165), §7 "Barra
laterale" (da riga 870), la tabella dei clic (riga 1265). DESIGN comune §7, "Barra laterale".

## Da fare
1. Dalla copia `z-f`: `git merge dev` se è avanti, poi `git merge dev-core` (con il 142).
2. `app/z-f/sidebar.cpp`, `drawSidebar`: `sidebarSection(pen, L"Preferiti", …, IC_STAR)` (riga 1210);
   nel lambda `item` (riga 1162) per `it.path.empty()` `r.glyph = IC_THIS_PC` al posto di `iconForKey`.
3. La banda (`app/z-f/chrome.cpp`): due pulsanti nuovi nell'enum `ChromeId` dopo `CH_PROFILE` (e
   `chromeHit`, che oggi si ferma a `CH_PROFILE`); `chromeRect` li mette solo a barra chiusa, sotto
   `CH_PROFILE` (`x = 0`, larghi `A.profW`, alti `A.topH` ciascuno), disegnati come gli altri pulsanti
   (fondo `C_HOVER_STRONG` in dissolvenza, `drawChromeBg`); `chromeExec` apre il menu. Tooltip in
   `app/z-f/tooltip.cpp` accanto a `CH_PROFILE` (riga 418): il nome del gruppo.
4. Il menu: un `MENU_*` nuovo (`app/z-f/app.h`, riga 50), costruito come `crumbMenuOpen`
   (`app/z-f/crumbs.cpp`, riga 200: `labels`, `paths`, icone `MI_FOLDER`/`MI_FILE`/`MI_DRIVE` come
   `launcherFavsRead`, `app/z-f/launcher.cpp` riga 75), messo a destra della banda all'altezza del
   glifo (`menuPlace`). Preferiti vuoti: una voce disattivata con la nota della barra
   (`shortcutFor(M_FAV_TOGGLE)` + " aggiunge"). La scelta in `appMenuExec` (`app/z-f/menu.cpp`, riga
   554) passa da `sideOpen(SideItem, false)` (`sidebar.cpp`, riga 749): la cartella nel riquadro
   attivo, il file con la sua app; "Questo PC" apre l'elenco delle unità. La voce va ritrovata con
   `sideFind` (la barra può essere riletta tra apertura e clic).
5. Documenti: DESIGN di [z]f (banda, barra laterale, tabella dei clic), `ARCHITETTURA.md`, `NOVITA.md`.

## Fuori dal compito
I gruppi di preferiti (058); [z]t; il glifo "non raggiungibile" e l'anello nel menu (scritto in
`docs/z-f/idee.md` se serve); lo spazio libero delle unità nel menu (proposta, non fatta).

## Fatto quando
- `cmd //c '.\build.bat z-f dev'` senza avvisi (MSVC; zig come da `/prova`).
- Con `prove\dev.bat` e `prove/finestra-prova.py` (`foto`, `clic`; `/prova` §8), a 100% e a 175%
  (`--scala=1.75`): foto della barra aperta con i due glifi, nomi allineati; barra chiusa con i due
  glifi sotto i profili; clic su ☆ → menu dei preferiti; clic su una cartella → si apre nel riquadro
  attivo; clic su un file → si apre con la sua app (un .txt della cartella di prova,
  `prove/cartella.sh`); clic su Questo PC → menu con "Questo PC" e le unità; Esc chiude.
- `build\z-f-log.txt` senza voci nuove fuori da quelle normali (`/prova`).
- `/controllo` sui file cambiati, ogni rilievo corretto o scritto; commit su `dev-zf` e push (`/zw:close`).
