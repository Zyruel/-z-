# 139 · L'ombra dei menu a comparsa è la nostra, come negli altri pannelli
Stato: bozza · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Il menu del launcher (e l'avviso a comparsa) ha intorno la stessa ombra di `drawPanel` (`C_SHADOW`, spostata di `ui::SHADOW_X`/`SHADOW_Y`) invece di quella di Windows (`CS_DROPSHADOW`), e `docs/core/DESIGN.md` e `docs/z-f/DESIGN.md` §7 dicono la stessa cosa.

## Perché
Deciso da Zyruel il 18/12/2026 (gruppo C del ciclo di correzioni, voce «Il launcher, prima che esca» di `docs/z-f/da-sistemare.md`), senza dire il motivo (`locale/scelte-design.md`). Oggi la finestra del menu è grande quanto il pannello (`popupLive`, `core/popup.cpp`) e il suo `drawPanel` disegna l'ombra fuori dalla finestra, dove non si vede; quella che si vede è l'ombra della classe. I due DESIGN si contraddicono: il comune dice «l'ombra della classe», quello di [z]f «ombra e contorno di `drawPanel`».

## Da leggere
`core/popup.cpp` (`popupLive`, `popupRegister`, `popupFrame`), `core/gfx.cpp` (la swapchain: `CreateSwapChainForHwnd`, flip opaco), `core/draw.cpp` (`drawPanel`), `core/hybrid.cpp` (`viewRegister`, il WARP), DESIGN comune §7 «Menu a comparsa» e «Avviso a comparsa», DESIGN di [z]f §7 «Launcher».

## Da fare
1. Il risultato è deciso (l'ombra è la nostra); il modo no. Con `/zw:decide`, prima di scrivere codice, i costi misurati di due strade: **(a)** finestra più grande del pannello di un margine (`SHADOW_X`/`SHADOW_Y`) con swapchain trasparente (DirectComposition, `CreateSwapChainForComposition`, alpha premoltiplicato): carica `dcomp.dll` e cambia la strada della grafica solo per il menu; **(b)** una sfumatura senza trasparenza vera, disegnata dentro la finestra, che resta quadrata. Tenere quella di Windows (scritta nel DESIGN comune) era la terza strada: Zyruel l'ha scartata il 18/12.
2. Misurare prima e dopo il primo frame del menu (`menu a comparsa: primo frame` nel registro, `prove\menu-freddo-misura.cpp`) e la memoria del processo `--menu=` e del processo `--icona` (l'icona non deve caricare niente in più).
3. Con la strada scelta: la finestra, l'ombra, gli angoli arrotondati di Windows 11 (`popupFrame`), il posto sullo schermo (il margine non deve spingere il pannello fuori dall'area di lavoro), il clic nel margine (il menu si chiude come per un clic fuori), `WS_EX_NOACTIVATE` e la cattura del mouse; il WARP e la GPU persa.
4. DESIGN comune e di [z]f §7 allineati, ARCHITETTURA (misura), `prove/da-verificare.md` (l'aspetto a 100%, 175% e 200%).

## Fuori dal compito
Il pannello delle opzioni, il tooltip e gli altri pannelli dentro la finestra: hanno già `drawPanel`.

## Da chiedere a Zyruel
Il modo (passo 1) e il motivo della scelta del 18/12.

## Fatto quando
Il menu del launcher mostra l'ombra scelta a 100%, 175% e 200%, il primo frame non peggiora oltre quanto Zyruel ha accettato al passo 1, zero avvisi con MSVC e zig, i due DESIGN coincidono.
