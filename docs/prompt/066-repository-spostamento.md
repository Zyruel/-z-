# 066 · La struttura nuova del repository: spostare i file
Stato: pronto · Dopo: 065, 072 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Il repository ha le cartelle di D-012 (`core/`, `app/z-f/`) e di D-015 (`docs/core/`,
`docs/z-f/`, ognuna con la sua coda `prompt/`); in `core/` ci sono solo i file già liberi da `A`;
`build.bat` compila un'app per nome; skill, hook e documenti puntano ai percorsi nuovi. [z]f è lo
stesso programma: nessun comportamento cambiato.

## Perché
D-012 e D-015 (prompt 059) e il piano del 065. È uno spostamento meccanico, tenuto da solo perché il diff resti leggibile
(`git mv`, la storia dei file si segue con `git log --follow`).

## Da leggere
- D-012 e D-015 in `locale/decisioni.md`; `locale/piani/motore.md`, "La divisione di `base.h` e
  i messaggi" e la prima riga di "I file e le funzioni".
- Se il plugin `zw` legge già più code (`/zw:next`, `/zw:close`): senza, le code non si dividono.
- `build.bat`, `build_zig.bat`, `src/z-f.cpp`, `src/z-f.rc`, `.claude/skills/*`,
  `.claude/hooks/regole.sh`, `.githooks/pre-push`, `prove\dev.bat` e gli script di `prove\` che
  citano `src\` o `build\z-f`.

## Da fare
0. `/prova` sul commit di partenza: avvio, frame, dimensione di `build\z-f-dev.exe` (i numeri "prima").
1. `git mv` in `core/` di `work.h`, `theme.h`, `gfx.cpp`, `text.cpp`, `shader.hlsl`; il resto di
   `src/` in `app/z-f/` (anche `hybrid.cpp`, che usa `A`: va nel 078). `base.h` in `core/` diviso
   come dice il piano: `app/z-f/id.h` (prima di `core/base.h`: `ZF_VERSION`, `ZF_ID`, il nome del
   registro `ZF_LOG_NAME`) e `app/z-f/messaggi.h` (dopo: i `WM_APP_*` di [z]f, `risorse.h`,
   `WinLive`). `WM_APP_CLIPTEXT`, `WM_APP_CLIPSET` e `WM_APP_WARP` vanno in `core/base.h` con i
   numeri del motore (`WM_APP + 48`…), gli altri non cambiano numero.
2. `build.bat [app] [dev|debug|prova|firma]` e `build_zig.bat`: un'app per nome, stesse opzioni
   di oggi; senza nome resta [z]f, così `build.bat dev` di oggi funziona ancora (Proposta); gli exe
   restano `build\z-f.exe` e `build\z-f-dev.exe`.
3. Ogni percorso in skill, hook, script di prove, CLAUDE.md (con il sì di Zyruel), `docs/README.md`,
   `docs/ARCHITETTURA.md` (tabella dei moduli). Cercare `src\` e `src/` in tutto il repository.
4. Il pre-push e `regole.sh` provati sui percorsi nuovi (un caso che deve bloccare e uno che passa).
5. I documenti di [z]f in `docs/z-f/`; la coda divisa: `docs/core/prompt/`, `docs/z-f/prompt/`,
   `docs/z-t/prompt/`, ogni prompt nella coda dell'area che tocca, i numeri invariati; una
   dipendenza tra code si scrive con la coda (`core/065`).
6. La parte "[z]f" di CLAUDE.md in `.claude/rules/z-f.md` con `paths:` `app/z-f/**` e
   `docs/z-f/**` (D-017); nel CLAUDE.md della radice resta la parte della suite. Provare che la
   regola entra leggendo un prompt in `docs/z-f/prompt/`.
7. Le skill, con le regole comuni segnate dal 064 (Deduzione, da rileggere sul testo):
   - `/controllo` §3: comuni Repository pubblico, Correttezza (thread UI, `PostMessage` e
     generazione, Zero CPU), Leggerezza, Velocità, Mai interrompere, Coerenza (`theme.h`/`px()`,
     animazioni, pannelli, `drawSpinner`), Interazione (tranne "dati della versione prima", che
     cita `%APPDATA%\z-f`), Pulizia (duplicati, commenti, `shader.hlsl`), Documenti; di [z]f
     percorsi lenti, zip, collegamenti, voci della lista (`rowH`), operazioni sui file, file di
     [z]f, scorciatoie. Le fette A–D di §2 vanno rifatte per `core/` e per app;
   - `/prova`: comuni §4 (controllo dello schermo), §5 (sessione cloud), §8 (cosa resta), e il
     metodo di §1 (zero avvisi), §6 (il registro dopo ogni prova) e §7 (misurare); di [z]f
     comandi, exe, finestra di prova (§2), script di `prove\` (§3), voci normali del registro.

## Fuori dal compito
Cambiare codice oltre gli `#include`; il nome del repository (072).

## Fatto quando
- `cmd //c '.\build.bat z-f dev'` e la build MSVC normale: zero avvisi; zig lo stesso.
- `/prova`: avvio come prima (numeri nel resoconto), log pulito.
- `git grep -n "src[\\/]"` non trova percorsi vecchi (o solo quelli voluti, elencati).
- `git grep -nE "\bA\.|ZF_VERSION|WinLive" core/` vuoto (righe di codice; i commenti si correggono).
