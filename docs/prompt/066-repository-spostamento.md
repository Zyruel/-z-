# 066 · La struttura nuova del repository: spostare i file
Stato: bozza · Dopo: 065, 072 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Il repository ha le cartelle di D-012 (`core/`, `app/z-f/`) e di D-015 (`docs/core/`,
`docs/z-f/`, ognuna con la sua coda `prompt/`); in `core/` ci sono solo i file già liberi da `A`;
`build.bat` compila un'app per nome; skill, hook e documenti puntano ai percorsi nuovi. [z]f è lo
stesso programma: nessun comportamento cambiato.

## Perché
D-012 e D-015 (prompt 059) e il piano del 065. È uno spostamento meccanico, tenuto da solo perché il diff resti leggibile
(`git mv`, la storia dei file si segue con `git log --follow`).

## Da leggere
- D-012 e D-015 in `locale/decisioni.md`; `locale/piani/motore.md`, la parte "spostamento".
- Se il plugin `zw` legge già più code (`/zw:next`, `/zw:close`): senza, le code non si dividono.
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
5. I documenti di [z]f in `docs/z-f/`; la coda divisa: `docs/core/prompt/`, `docs/z-f/prompt/`,
   `docs/z-t/prompt/`, ogni prompt nella coda dell'area che tocca, i numeri invariati; una
   dipendenza tra code si scrive con la coda (`core/065`).

## Fuori dal compito
Cambiare codice oltre gli `#include`; il nome del repository (072).

## Fatto quando
- `cmd //c '.\build.bat z-f dev'` e la build MSVC normale: zero avvisi; zig lo stesso.
- `/prova`: avvio come prima (numeri nel resoconto), log pulito.
- `git grep -n "src[\\/]"` non trova percorsi vecchi (o solo quelli voluti, elencati).
