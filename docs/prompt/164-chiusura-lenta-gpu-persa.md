# 164 · Il motore: la chiusura lenta dopo una GPU persa
Stato: pronto · Dopo: — · In parallelo con: 162 · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `.claude/worktrees/core`

## Obiettivo
Si sa perché chiudere una finestra dopo una GPU persa costa 40–120 ms sul thread dell'interfaccia («resto di `DestroyWindow`» circa 70 ms), e si è corretto o scritto perché non si può.

## Perché
Nella notte di prova del prompt 149 (20/12/2026) `messaggio lento 0x0010` (`WM_CLOSE`) è comparso 37 volte su 43 episodi `gpu` e mai in un giro normale (mediana 74 ms, peggiore 120). Zyruel ha scelto il 21/12/2026 di cercare la causa (non di tenere e scrivere che è normale). Deduzione non misurata: il rilascio delle risorse D3D dopo la perdita del device è lento e cade in chiusura.

## Da leggere
- `docs/z-f/da-sistemare.md` non ha più la voce (decisa): i numeri sono in «Scelte del 21/12/2026 da fare nel codice», punto (d); quelli completi della notte nel `build\` della prova 149 (`resoconto.md`) e in ARCHITETTURA, «Una chiusura lenta».
- `core/gfx.cpp` (device, swapchain, ripristino dopo la GPU persa: `gpuRecoverThread`), `core/loop.cpp` (`WM_CLOSE`, `WM_DESTROY`, le parti di «chiusura: …» col `hitchLog`), `core/windows.cpp`, `core/hybrid.cpp`.
- `prove/stabilita.py` (gli episodi `gpu` e il registro `build\z-f-log.txt`), `prove/motore-minimo.cpp`.

## Da fare
Con `/zw:fix`: prima un caso che riproduca (un episodio `gpu` di `stabilita.py`, o la perdita del device forzata nel motore minimo) e la misura a pezzi dentro «resto di `DestroyWindow`» (swapchain, render target, contesto, il rilascio del device), poi la correzione se è nel nostro codice (per esempio liberare le risorse prima di distruggere la finestra, o su un altro thread), altrimenti il limite scritto in ARCHITETTURA con i numeri. Il motore si prova con `build.bat motore [avvio]` (zero avvisi MSVC e zig); le app si adattano nei loro rami.

## Fuori dal compito
Il ridimensionamento lento (`WM_SIZE`): si misura col mouse vero in una sessione di prove a schermo. I messaggi lenti isolati della notte: restano.

## Fatto quando
- La causa è misurata e scritta in ARCHITETTURA (misura, non deduzione), e corretta o dichiarata un limite.
- Zero avvisi MSVC e zig, `build.bat motore avvio` passa, `/controllo` sul codice toccato; voce tolta da `da-sistemare.md`.
