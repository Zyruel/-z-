# 227 · [z]f: «Vai a» sullo zip e le due scelte del confronto
Stato: pronto · Dopo: 226 · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Il Tab sulla riga di uno zip dà un segno mentre si riverifica, e le due voci "Da decidere" di [z]f sono decise.

## Perché
Dopo la 1.0.0-beta.19 le voci aperte erano più di 15 (`/rilascio` §2): si raccolgono per area.

## Da leggere
`docs/z-f/da-sistemare.md`: le due voci "Da decidere" di [z]f e "«Vai a», il Tab sulla riga di uno zip";
`app/z-f/goto.cpp` (`gotoComplete`, `gotoRunReask`, `gotoWaitStart`).

## Da fare
1. Chiedere a Zyruel le due scelte (sotto) con `/zw:decide`.
2. Il Tab sullo zip con `/zw:fix`, con `ZF_VERIFICA_LENTA` per il caso lento.

## Fuori dal compito
Le fermate delle suite senza causa trovata e le voci lente nel registro: si guardano se ricapitano.

## Da chiedere a Zyruel
- Confronto: tenere il costo di `cmpCarryNew` (fino a 60 ms con 100.000 voci nuove) o usare l'ordine già pronto.
- «Vai a» allo scadere della verifica: aprire la prima voce o restare con l'avviso.

## Fatto quando
Zero avvisi, casi di «Vai a» toccati passati, voci tolte.
