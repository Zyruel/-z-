# 067 · Lo stato dell'interfaccia separato dallo stato di [z]f
Stato: pronto · Dopo: 066 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
I campi che servono a ogni app (finestra, scala, tema, `dirty`, animazioni, GPU, tempi del frame,
menu…) sono in `UiState` (`core/ui.h`) con il suo puntatore per thread `t_ui` e la macro `UI`;
`App` la eredita, quindi il codice di [z]f che scrive `A.scale` non cambia; `px()` legge `UI`;
[z]f si comporta e si misura come prima.

## Perché
`locale/piani/motore.md`, "Lo stato dell'interfaccia" (065). Senza questo passo nessuna funzione di
disegno può uscire da [z]f: `px()` legge `A.scale` (`app.h`, riga 754 prima del 066).

## Da leggere
- `locale/piani/motore.md`, "Lo stato dell'interfaccia" (l'elenco dei campi, `MenuExtra`, quante
  righe cambiano) e "Le regole del motore".
- `app/z-f/app.h`: `struct App`, `PopupMenu`, `MenuItem`, `HoverFade`, `t_app`, `#define A`, `px()`.
- `app/z-f/main.cpp`, `winStateNew` (l'unico punto in cui si imposta `t_app`; lo chiama anche il
  menu del launcher, `launcher.cpp`).

## Da fare
1. `/prova` sul commit prima: avvio, frame, dimensione dell'exe.
2. `core/ui.h`: `HoverFade`, `MenuItem`, `struct PopupMenu : MenuExtra` (i campi comuni),
   `struct UiState` con i campi dell'elenco del piano, `t_ui`, `#define UI ZF_WIN(t_ui, "UI")`,
   `px()`. `MenuExtra` di [z]f (`side`, `preview`, `forPath`, `vals`) in `app/z-f/`, prima di
   `core/ui.h` nella unity build (con `SideItem` e `ColValue`, che le servono).
3. `struct App : UiState, PaneState`, senza i campi spostati; `winStateNew`: `t_ui = t_app`.
4. Nessun altro file di [z]f cambia: se una riga non compila, è un nome in conflitto o un campo
   dimenticato, non un motivo per riscrivere il codice di [z]f.
5. `docs/z-f/ARCHITETTURA.md` (parte comune): lo stato dell'interfaccia, perché è una base di `App`.

## Fuori dal compito
Spostare funzioni (068); cambiare comportamenti; rinominare campi.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova`: avvio e frame come prima (i numeri), più finestre e il menu
  del launcher provati (ogni finestra con la sua scala e il suo tema: due finestre su schermi a DPI
  diverso, se c'è un secondo schermo; altrimenti in `prove\da-verificare.md`).
- `git grep -nE "\bA\.|t_app" core/` vuoto; `git diff --stat` tocca solo `app.h`, `main.cpp`,
  `core/ui.h`, la unity build e i documenti.
