# 066 · La struttura nuova del repository: spostare i file
Stato: bozza · Dopo: 065 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Il repository ha le cartelle decise dal 059 (Proposta: `core/` e `app/z-f/`); in `core/` ci sono
solo i file già liberi da `A`; `build.bat` compila un'app per nome; skill, hook e documenti
puntano ai percorsi nuovi. [z]f è lo stesso programma: nessun comportamento cambiato.

## Perché
Prompt 059 e 065. È uno spostamento meccanico, tenuto da solo perché il diff resti leggibile
(`git mv`, la storia dei file si segue con `git log --follow`).

## Da leggere
- La decisione del 059; `locale/piani/motore.md`, la parte "spostamento".
- `build.bat`, `build_zig.bat`, `src/z-f.cpp`, `src/z-f.rc`, `.claude/skills/*`,
  `.claude/hooks/regole.sh`, `.githooks/pre-push`, `prove\dev.bat` e gli script di `prove\` che
  citano `src\` o `build\z-f`.

## Da fare
1. `git mv` dei file liberi (dal piano: `base.h`, `theme.h`, `gfx.cpp`, `text.cpp`, `hybrid.cpp`?,
   lo shader e il componente dei thread) in `core/`, il resto in `app/z-f/`.
2. `build.bat [app] [dev|debug|prova|firma]` e `build_zig.bat`: un'app per nome, stesse opzioni
   di oggi; senza nome resta [z]f, così `build.bat dev` di oggi funziona ancora (Proposta); gli exe
   restano `build\z-f.exe` e `build\z-f-dev.exe`.
3. Ogni percorso in skill, hook, script di prove, CLAUDE.md (con il sì di Zyruel), `docs/README.md`,
   `docs/ARCHITETTURA.md` (tabella dei moduli). Cercare `src\` e `src/` in tutto il repository.
4. Il pre-push e `regole.sh` provati sui percorsi nuovi (un caso che deve bloccare e uno che passa).

## Fuori dal compito
Cambiare codice oltre gli `#include`; rinominare il repository su GitHub (070).

## Fatto quando
- `cmd //c '.\build.bat z-f dev'` e la build MSVC normale: zero avvisi; zig lo stesso.
- `/prova`: avvio come prima (numeri nel resoconto), log pulito.
- `git grep -n "src[\\/]"` non trova percorsi vecchi (o solo quelli voluti, elencati).
