# 055 · Il menu del launcher: la finestra del menu e la modalità solo menu
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
[z]f sa aprire, in una finestra senza cornice dove gli si dice, il menu dei preferiti del launcher
(`DESIGN.md` §10, "Il launcher"): sia in un processo già acceso, sia in un processo nuovo che parte
solo per il menu (`--menu=x,y`, con WARP, senza altre finestre).

## Perché
Prima fase del launcher (prompt 031, scelte in `DESIGN.md` §10). L'icona (056) chiede questo menu;
senza il menu l'icona non servirebbe a niente.

## Da leggere
- `docs/DESIGN.md` §10 "Il launcher", §7 "Menu contestuale" e "Barra laterale" (i preferiti), "Più finestre".
- `docs/ARCHITETTURA.md`: "Stato della finestra" (finestre per thread, device del processo, WARP),
  l'avvio ibrido, i preferiti (`SideItem`, `favOpenThread`); le misure del primo frame a freddo.
- `src/main.cpp` (`wWinMain`, `forwardToRunning`, `onCopyData`, `winLaunch`, `winOpenNew`),
  `src/menu.cpp`, `src/render.cpp` (`drawPanel`, `panelEnter`, `drawPanelItem`).

## Da fare
1. Una finestra popup (`WS_POPUP`, senza pulsante nella barra delle applicazioni, in primo piano) sul
   suo thread come le altre finestre del processo, che disegna il pannello `C_MENU` con i preferiti
   (icona e nome come nella barra laterale), un separatore e Nuova finestra, Opzioni…, Chiudi.
   Riusa i componenti del menu (`drawPanel`, `drawPanelItem`, `menuAdd`/`menuPlace` se ci stanno):
   niente disegno duplicato.
2. Aprirla a (x, y): in un processo acceso con un messaggio (come `g_msgRestart`, o `WM_COPYDATA`);
   in uno spento con `--menu=x,y`: solo WARP, nessuna finestra normale, il processo finisce quando
   il menu si chiude senza una scelta che apra una finestra, altrimenti diventa il principale
   (mutex, `schede.txt`) come un avvio normale.
3. Le azioni: cartella come `openFromOutside`; file con la sua app (`favOpenThread`); Nuova finestra
   come Ctrl+N; Opzioni… una finestra con il pannello aperto; un errore come l'avviso di sempre
   nella finestra che si apre. **Chiudi** non agisce ancora (l'icona arriva nel 056): è disegnata e
   manda il messaggio all'icona se c'è.
4. Chiusura con Esc, clic fuori, perdita del fuoco; frecce, Invio e mouse come nel menu contestuale.
5. Misurare il tempo dal comando al primo frame (processo spento, processo acceso) e la memoria del
   processo solo menu (`/prova`, `prove\memoria.ps1`), e scriverli in `ARCHITETTURA.md`.

## Fuori dal compito
L'icona (056), l'opzione dell'avvio (057), i gruppi (058); scrivere nel registro.

## Da chiedere a Zyruel
Le proposte segnate in `locale/scelte-design.md` (§10, "Proposte di Claude") si guardano a schermo
con lui, in `prove\solo-zyruel.md`: posizione vicino all'icona, chiusura, aspetto.

## Fatto quando
- Zero avvisi MSVC; `build\z-f-dev.exe --menu=x,y` mostra il menu e agisce come sopra, con [z]f acceso e spento.
- Il primo frame a freddo è misurato e scritto; `/controllo` sui file toccati; DESIGN §10 e ARCHITETTURA aggiornati.
