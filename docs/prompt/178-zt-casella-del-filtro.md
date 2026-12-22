# 178 · [z]t: il campo del filtro è una casella dopo un clic
Stato: bozza · Dopo: 177 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zt, in `.claude/worktrees/z-t`

## Obiettivo
In [z]t un clic sul campo del filtro dà la casella del motore, come in [z]f.

## Perché
Il seguito del 177 per l'altra app (deciso da Zyruel il 22/12/2026: [z]f prima, [z]t dopo). Bozza
finché il 177 non è chiuso: il modo di collegarla si copia da lì.

## Da leggere
- Il lavoro del 177 (`git log` su `dev-zf`), `docs/core/DESIGN.md` §7 «campo del filtro».
- `docs/z-f/da-sistemare.md` su `dev-core`: «Backspace dalla lista taglia a metà un'emoji».

## Da fare
1. `git merge dev-core` e adattare: [z]t deve dare `appUpdateSwapEnded`, senza non compila.
2. Collegare la casella come nel 177, compreso il Backspace con `textPrevPos` (`app/z-t/input.cpp`) e il
   tooltip senza la × quando il campo non la disegna.

## Fuori dal compito
L'aggiornamento di [z]t (prompt 108). Accendere `hideUnfit`.

## Fatto quando
- Zero avvisi MSVC e zig; le stesse prove a messaggi del 177.
