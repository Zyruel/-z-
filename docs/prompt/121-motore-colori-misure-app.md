# 121 · Motore: i colori d'identità e le misure della finestra scelti dall'app
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Un'app sceglie, senza toccare `core/theme.h`, i suoi colori d'identità (accento, selezione, errore)
e le misure della sua finestra; [z]f e [z]t restano uguali a schermo.

## Perché
Issue 18 (D-026). La tabella dei colori è una sola (`ZF_COLORS`) e le misure sono `constexpr` di
`ui`: un'app ne aggiunge di sue, non ne cambia nessuna. Un'app fuori dalla suite che compila il
motore ha un altro accento e vuole finestra e avviso d'errore diversi (finestra 1280×760, minima
560×320, avviso d'errore 6 s). Ne cambierebbe 7 colori su 26 (la tabella è nell'Issue, non
verificata).

## Da leggere
`core/theme.h` (`ZF_COLORS`, `themeColors`, `WINDOW_*`, `NOTICE_ERROR`), `docs/core/DESIGN.md` §2,
`app/z-f/id.h`; chi usa `ui::WINDOW_*` (`app/z-f/main.cpp`, `input.cpp`, e [z]t).

## Da fare
1. Prima di `core/theme.h` l'app può definire `ZF_COLORS_APP(X)` con le righe che cambia, nella
   forma di `ZF_COLORS`; `themeColors` applica `ZF_COLORS`, poi `ZF_COLORS_APP`. Un nome che non
   esiste non compila; senza la macro nulla cambia. Verificare che `id.h` arrivi prima di `theme.h`.
2. `C_MARQUEE`, `C_SEL_EDGE_PARENT`, `C_ACCENT_60` si calcolano in `themeColors` dal colore base con
   l'alfa di oggi (48/40, 153, 153): oggi hanno già lo stesso RGB, quindi [z]f e [z]t non cambiano.
3. `WINDOW_W`, `WINDOW_H`, `WINDOW_MIN_W`, `WINDOW_MIN_H`, `NOTICE_ERROR` da `ZF_WINDOW_W`… se
   l'`id.h` li definisce, altrimenti il valore di oggi.
4. DESIGN §2: quali colori sono dell'app; l'errore non ha il tono dell'accento; i contrasti scritti
   in `theme.h` valgono per la suite, un'app che cambia `C_SEL` o `C_DIM_SEL` li ricontrolla.

## Fuori dal compito
Superfici e testo restano comuni: un'app che li vuole cambiare lo propone a parte.

## Da chiedere a Zyruel
Macro nell'`id.h` (scelta qui: costo zero, nessun richiamo) o `appThemeColors(light)` in
`core/app-richiami.h`, che ogni app dovrebbe definire anche vuoto.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi; una prova che stampa tutti i `C_*` nei due temi, da
  [z]f e [z]t prima e dopo, dà valori uguali.
- Il programma minimo con un `ZF_COLORS_APP` di prova mostra il suo accento, anche nel rettangolo
  di selezione; senza, è uguale a prima.
