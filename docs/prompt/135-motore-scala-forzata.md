# 135 · Motore: `--scala=<n>` forza la scala dell'interfaccia
Stato: pronto · Dopo: — · In parallelo con: 137 · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
`build\motore-minimo.exe --scala=1.75` disegna a scala 1,75 anche con il DPI di sistema a 96, e `prove\finestra-prova.py` ne cattura i pixel veri: l'aspetto a 175% si guarda senza il monitor di Zyruel.

## Perché
In `prove/solo-zyruel.md` la «Passata a 175%» ha 21 voci. Nelle prove di Claude `GetDpiForSystem()` è 96 (`/prova` §4.1, «12/12: 96»), e `WM_DPICHANGED` ha in `lp` un puntatore a `RECT`, che da un altro processo non si può mandare (Deduzione): serve un'opzione nella riga di comando. Questo prompt dà il meccanismo al motore; l'uso in [z]f e le foto di riferimento sono il 136.

## Da leggere
`core/loop.cpp:282-295` (`WM_DPICHANGED`, `g_dpiTo`); `core/ui.h:76,166` (`UI.scale`, `px`); `core/chrome.cpp:21` (la cornice è nostra e usa `UI.scale`: Verificato la riga, non il resto); `core/avvio.cpp` (`enableDpiAwareness`); `prove/motore-minimo.cpp:911-913` (gli argomenti), `:932` (scala di sistema, per la misura iniziale) e `:942` (`UI.scale` dalla finestra); `build.bat:132` (`build.bat motore` compila senza `ZF_DEV`); DESIGN comune, sezione sulla scala.

## Da fare
1. In `core/avvio.cpp` una funzione `scaleForced()` che dà 0 (nessuna) o il valore di `--scala=<n>` (da 1,0 a 3,0; fuori da lì si ignora e si scrive una riga nel registro). La riga di comando si legge una volta sola. Nel motore vale sempre, anche senza `ZF_DEV` (il programma minimo non lo ha); se un'app la limita alle build di prova lo decide l'app (136).
2. `scaleInitial(HWND)` (`scaleForced()` se c'è, altrimenti `GetDpiForWindow(hwnd) / 96.0f`) e `scaleSystem()` (`scaleForced()` se c'è, altrimenti `LOGPIXELSX / 96`, per la misura della finestra prima che esista). Qui si usano solo in `motore-minimo.cpp:932,942`; le quattro righe di [z]f (`app/z-f/main.cpp:327,643`, `app/z-f/launcher.cpp:283`) le cambia il 136.
3. In `WM_DPICHANGED` (`loop.cpp:288`) con la scala forzata `UI.scale` non cambia (la finestra spostata su un altro schermo resta a quella scala); `g_dpiTo` e il `SetWindowPos` restano come sono.
4. Il pannello F12 dice «scala forzata 1,75» quando c'è.
5. Provare con `motore-minimo` a 1,0, 1,75 e 2,25: foto con `finestra-prova.py foto`, icone della shell a 16 / 28 / 36 px (`iconSetScaled`), cornice e – □ × della misura giusta, nessun avviso.
6. Documentare in `docs/core/` dove sta la scala. La riga di `/prova` §4.1 e §4.2 («a 96 le prove a 175% restano a Zyruel») non si cambia da qui: la modifica esatta (file, testo vecchio, testo nuovo) va nel resoconto e la applica una sessione su `dev`.

## Fuori dal compito
Le app (136). `px()` e le misure di `theme.h`. Il rilevamento normale del DPI. [z]t. Non si copre ciò che disegna Windows (menu della shell, dialoghi, ombra di DWM): resta a 96, e si scrive in `docs/core/`.

## Da chiedere a Zyruel
Il nome `--scala` (proposta di Claude). In [z]f l'opzione vale solo con `ZF_DEV` (proposta di Claude, si decide nel 136).

## Fatto quando
- `build.bat motore` senza avvisi con MSVC e con zig; `build.bat motore avvio` passa.
- `motore-minimo.exe --scala=1.75`: la foto ha le icone e il testo della misura attesa, l'area interna minima è più grande di 984 × 672 (misura con `finestra-prova.py misura`; Da verificare di quanto), F12 dice «scala forzata».
- `--scala=9` o `--scala=abc` non cambia niente e lascia una riga nel registro.
- Chi apre il resoconto trova la modifica a `/prova` scritta, file per file.
