# 229 · [z]t: tastiera e mouse sulla lista, le cinque voci da sistemare
Stato: in corso · dev-zt · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Le cinque voci di [z]t su Canc, filtro, cursore del mouse e interruttore sono corrette, o hanno il motivo scritto per restare.

## Perché
Prima del primo rilascio di [z]t le voci aperte sono più di 15 (`/rilascio` §2): si raccolgono per area.

## Da leggere
`docs/z-f/da-sistemare.md`, le voci "[z]t: il secondo clic di un doppio clic sull'interruttore", "il secondo Canc può
andare al processo accanto", "Esc nel filtro porta il cursore sulla prima riga", "il cursore del mouse è indietro di un
movimento", "la mano solo sui totali della barra laterale". `app/z-t/input.cpp` (`filterChanged`, `WM_SETCURSOR`),
`app/z-t/azioni.cpp` (`actCloseCmd`, `actCursorCheck`), `app/z-t/run.cpp` (`runSet`). DESIGN di [z]t §3, §4, §5 e §7.

## Da fare
1. Chiedere le tre scelte (sotto) con `/zw:decide`, tutte insieme e prima del codice.
2. Ogni voce con `/zw:fix`: prima il caso che fallisce, in `prove/zt-blocco-prova.py` o
   `prove/zt-filtro-casella-prova.py`, poi la correzione.

## Fuori dal compito
Le voci di [z]t dei prompt 230, 231 e 232. Il motore (`core/`): una modifica che serve lì si scrive, non si fa.

## Da chiedere a Zyruel
- Interruttore: ricordare il secondo clic e scriverlo dopo il primo, o togliere dal DESIGN che il secondo clic torna indietro.
- Secondo Canc sul processo accanto: ignorarlo per meno di un secondo da quando la riga se ne va, o lasciarlo com'è.
- Voci della barra laterale: la mano come sui totali, o la freccia (e si corregge il DESIGN).

## Fatto quando
Zero avvisi, casi nuovi e toccati passati, voci tolte da `da-sistemare.md`, `docs/z-t/NOVITA.md` aggiornato.
