# 041 · Riquadri, fase 3: dividere, disegnare e attivare i riquadri
Stato: pronto · Dopo: 040 · In parallelo con: —

## Obiettivo
"Dividi a destra" e "Dividi in basso" creano riquadri veri, disegnati e usabili, con il riquadro
attivo che riceve tastiera e comandi; un riquadro si richiude con la sua ultima scheda.

## Perché
Fase 3 di "Riquadri affiancati" (`docs/DESIGN.md` §10): la prima fase che si vede.

## Da leggere
- `docs/DESIGN.md` §10, "Riquadri affiancati"; §7 "Composizione della finestra", "Barra del
  titolo", "Barra del percorso", "Barra di stato".
- `src/render.cpp` (layout, barre in fondo), `src/chrome.cpp` (barra del titolo), `src/tabs.cpp`,
  `src/options.cpp` (`kShortcuts`).

## Da fare
1. L'albero delle divisioni (verticale/orizzontale, frazione) e il layout: ogni riquadro con la sua
   fila di schede, riga del percorso, lista, anteprima e barra in fondo; la barra laterale a
   sinistra di tutti. Misura minima in `theme.h`.
2. Le file in alto come barra del titolo: ⚙ e profili nella prima, – □ × nell'ultima, trascinamento
   e `WM_NCHITTEST` sullo spazio vuoto di ogni fila in alto.
3. Comandi "Dividi a destra", "Dividi in basso" (menu delle schede, scorciatoie in `kShortcuts`),
   avviso se il riquadro è troppo piccolo; chiusura con l'ultima scheda; F6 al riquadro dopo.
4. Riquadro attivo: clic ovunque nel riquadro; la barra `C_ACCENT` della scheda attiva solo lì;
   barra laterale, "Vai a", Incolla, Nuova cartella al riquadro attivo.
   Resta dal 040 (la struttura è in `docs/ARCHITETTURA.md`, "Riquadri"):
   - attivare un riquadro come `tabActivate`: osservatore e rilettura di quello che diventa attivo;
   - disegnare gli altri in un `PaneOn`, con il layout di ogni riquadro (oggi `layout` è della
     finestra e dentro un `PaneOn` si rimanda) e la texture dell'anteprima legata di nuovo
     (`render`, slot 2), con `flushQuads()` prima, come le miniature (`thumbs.cpp`, slot 3 e 4);
   - i timer della finestra che oggi agiscono sul riquadro attivo (2 "caricamento…", 11 e 12
     dell'anteprima), anche quando li arma un `PaneOn` (`navigate`, `pvPump`): legarli al
     riquadro che li ha chiesti, o ripartirli al cambio di riquadro.
5. Bordi tra riquadri trascinabili. Scrivere in DESIGN §7 quello che diventa reale.
6. Prove a schermo con `prove\dev.bat`: 1, 2, 3 riquadri, finestra stretta, 175%.

## Fuori dal compito
Osservatore e miniature dei riquadri non attivi (042), trascinamento (043), profili (044).

## Da chiedere a Zyruel
Le scorciatoie di "Dividi a destra" e "Dividi in basso" (proporre tasti liberi in `kShortcuts`).

## Fatto quando
- Si divide e si richiude, ogni riquadro naviga da solo; zero avvisi; frame sotto 1 ms con 4
  riquadri (misurato).
