# 039 · Riquadri, fase 1: App eredita da ListPane, la navigazione nella lista
Stato: pronto · Dopo: 037 · In parallelo con: —

## Obiettivo
`App` eredita da `ListPane` e `paneSwap` scambia la parte comune in una riga; navigazione,
cronologia e osservatore stanno in `ListPane`. Nessun cambiamento visibile, misure uguali.

## Perché
Prima fase dei riquadri affiancati (`docs/DESIGN.md` §10, "Riquadri affiancati", prompt 028): un
riquadro non attivo deve poter tenere tutto lo stato della sua lista. Dopo il 037 perché il
processo unico tocca `app.h`, `tabs.cpp` e i profili.

## Da leggere
- `docs/DESIGN.md` §10, "Riquadri affiancati" (il modello nel codice).
- `src/app.h`: `ListPane`, `App`, `paneSwap`, `PaneScope`, `TabState`.
- `docs/ARCHITETTURA.md`, "Schede" e "Tooltip e anteprima" (la cartella come seconda lista).

## Da fare
1. `struct App : ListPane`: togliere da `App` i campi che `ListPane` ha già (stessi nomi), e
   `paneSwap` con uno scambio della base (attenzione a `TextField` e `HoverFade`: scambiabili?).
2. Spostare in `ListPane` i campi per lista della navigazione: cronologia (`back`, `fwd`),
   caricamento (`gen`, `loading`, `loadPath`, `pendingHistory`, `pendingSelect`), osservatore
   (`watch*`, `changePending`, `refresh*`, `movedTo`), `selectAfter*`, gruppi premuti, `linkPress*`.
   Per ognuno: l'anteprima di una cartella lo usa? Se no resta inerte nel suo `ListPane`.
3. Controllare che `TabState` e lo scambio delle schede restino coerenti (forse `TabState` può
   diventare un `ListPane` meno la geometria: proporre, non farlo se allarga troppo).
4. Misurare avvio, frame e memoria prima e dopo (`/prova`); zero avvisi con MSVC e zig.

## Fuori dal compito
Più di un riquadro, `CB`, `Preview`, layout.

## Fatto quando
- Compila senza avvisi; [z]f si comporta come prima (schede, anteprima di una cartella, Tab tra
  lista e anteprima, rinomina nell'anteprima).
- Le misure in `docs/ARCHITETTURA.md`, uguali entro il rumore.
