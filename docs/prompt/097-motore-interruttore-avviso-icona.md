# 097 · Motore: l'interruttore e l'avviso con un'icona
Stato: pronto · Dopo: — · In parallelo con: 096 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
Il motore ha `drawSwitch` (l'interruttore, con la sua τ in `core/theme.h`) e un avviso che può
portare un'icona del font di icone di Windows prima del testo (lo scudo dei diritti).

## Perché
Decisioni di Zyruel del 12/12/2026 sul 076: l'interruttore di [z]t (`drawRunSwitch`,
`app/z-t/run.cpp`, con `TAU_SWITCH`) è una copia di quello delle opzioni di [z]f
(`app/z-f/options.cpp`, intorno alla riga 594, con `TAU_TAB_LINE`): va nel motore prima del 077.
L'avviso dei diritti di [z]t vuole lo scudo 🛡, che il font del testo non ha: un avviso con icona.

## Da leggere
- `docs/core/DESIGN.md`, "Avvisi" e la parte sulle righe con interruttore; `core/notice.h`;
- i due interruttori di oggi (`app/z-f/options.cpp`, `app/z-t/run.cpp`, `drawRunSwitch`).

## Da fare
1. `drawSwitch(x, y, on, anim, hover, sel…)` in `core/draw.cpp`, con quello che le due copie hanno in
   comune (pillola, pallino, colori `C_ACCENT`/`C_KNOB_ON`/`C_DIM`), e `ui::TAU_SWITCH` in
   `core/theme.h`. Le app lo adotteranno nei loro rami (098, 099).
2. `Notice` con un'icona facoltativa (un codice del font di icone, `PH_*` o simile), disegnata in
   `C_ACCENT`/`C_ERR` come il testo prima di esso; `noticeSet` resta uguale per chi non la usa. Il
   design (posto, misura, colore) con Zyruel prima del codice, in `docs/core/DESIGN.md`.
3. `prove/motore-minimo.cpp` li usa tutti e due; `build.bat motore avvio`, zero avvisi MSVC e zig.
4. `/controllo` sui file cambiati.

## Fuori dal compito
Le app: [z]t nel 098, [z]f nel 099.

## Fatto quando
Il motore compila senza avvisi con la prova minima; `docs/core/DESIGN.md` descrive i due componenti
e `CLAUDE.md` li elenca tra i "Componenti da riusare del motore" (su `dev`, con la chiusura).
