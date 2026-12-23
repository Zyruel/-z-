# 185 · Motore: il cursore del filtro si nasconde quando i tasti vanno altrove
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `.claude/worktrees/core`

## Obiettivo
Il cursore del campo del filtro si vede solo dove finisce ciò che si scrive: l'app può dire al motore che i tasti
non sono del campo.

## Perché
Deciso da Zyruel il 23/12/2026, motivo scelto con l'opzione: un solo cursore dice dove finisce quello che scrivi.
Oggi il cursore si nasconde solo con un menu aperto (179, `tableFilterBarDraw`); resta con un pannello
(opzioni, «Vai a»), durante una rinomina, con un menu a comparsa e nell'altro riquadro o nell'altra lista.

## Da leggere
`core/table-rows.cpp` (`tableFilterBarDraw`, `TableFilterBar`), `core/app-richiami.h`; DESIGN comune §7,
«campo del filtro»; in `docs/z-f/da-sistemare.md` la voce «il cursore del filtro resta anche quando i tasti
vanno altrove» (sul ramo `dev-zf` ha i casi di [z]f in più).

## Da fare
1. Il modo per l'app di dire «i tasti vanno altrove»; si nasconde **solo il cursore**: la tastiera resta del
   campo e torna visibile a pannello chiuso.
2. Vale sia per il cursore della casella sia per quello disegnato dopo il testo scritto dalla lista.
3. Il caso nel programma minimo (`prove/motore-minimo.cpp`) e nella prova del filtro.

## Fuori dal compito
Le app: il collegamento è nel 186 ([z]f) e nel 187 ([z]t).

## Fatto quando
- `build.bat motore avvio` senza avvisi; la prova del filtro copre «tasti altrove» e fallisce senza la modifica.
- DESIGN comune §7 lo dice.
