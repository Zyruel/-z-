# 193 · Motore: con un'altra applicazione davanti nessuna casella ha il cursore

Stato: pronto · Dopo: — · In parallelo con: 194 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
Con la finestra senza tastiera (`UI.keysAway`) nessuna casella di testo del motore disegna il cursore, non solo il
campo del filtro.

## Perché
Voce di `docs/z-f/da-sistemare.md` (su `dev-zf`), decisa da Zyruel il 24/12/2026: il cursore dice dove va ciò che si
scrive, la stessa regola scelta per il filtro (prompt 189).

## Da leggere
- `core/draw.cpp`, `drawField`; `core/loop.cpp`, `WM_SETFOCUS`/`WM_KILLFOCUS` (scrive `UI.keysAway`).
- `core/table-rows.cpp`, `tableFilterBarDraw`: la variabile `caret`.
- `docs/core/DESIGN.md` §7, «Casella di testo» e «quando ciò che si scrive non va nel campo».
- `prove/motore-minimo.cpp`, `filterDrawProbe` (il blocco «un'altra applicazione davanti»).

## Da fare
1. Prima il caso che fallisce: in `filterDrawProbe` un `drawField` chiamato con `caret` predefinito, con e senza
   `WM_KILLFOCUS`, contando i quad come fanno i casi vicini.
2. In `drawField` il cursore si disegna solo se `caret` è vero **e** `UI.keysAway` è falso. Così valgono rinomina,
   ricerca delle opzioni, «Vai a», nome del profilo e ricerca dei menu, senza toccare le app. In `table-rows.cpp`
   la condizione resta: serve anche alla linea dopo il testo, che non passa da `drawField`.
3. Controlla che la ricerca del menu a comparsa (`core/popup.cpp`, `--prova-popup`) abbia ancora il cursore quando
   la sua finestra ha la tastiera (non verificato: se quella finestra risulta `keysAway`, va sistemato qui).
4. DESIGN comune §7, «Casella di testo»: la regola vale per ogni casella.
5. Compila e prova: `cmd //c '.\build.bat motore avvio'` (MSVC e zig senza avvisi), poi `--prova-filtro` e
   `--prova-popup` di `build\motore-minimo.exe`: nel registro tutte le righe a 1 (`/prova`).

## Fuori dal compito
`app/`, `docs/z-f/` (la voce di `da-sistemare.md` la toglie il 195, dopo aver unito `dev-core`), `.claude/` (il
numero di righe di `--prova-filtro` in `/prova` cambia: scrivi il nuovo nel resoconto).

## Fatto quando
- Il caso nuovo fallisce senza la modifica e passa con.
- MSVC e zig senza avvisi; `--prova-filtro` e `--prova-popup` tutte a 1.
- DESIGN comune §7 lo dice per tutte le caselle.
