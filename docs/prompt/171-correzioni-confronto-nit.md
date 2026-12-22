# 171 · [z]f: i nit del confronto rimasti
Stato: in corso · ramo dev-zf · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Le voci di codice di `docs/z-f/da-sistemare.md` sul confronto e sulla lista sono corrette, ognuna con il suo caso provato prima, e tolte dal file.

## Perché
Sono le voci di codice di [z]f rimaste in `da-sistemare.md`; la 1.0.0-beta.16 è pubblicata, quindi vanno nella versione dopo.

**Deciso da Zyruel (21/12/2026):** entrano solo due voci, «Il confronto: due nit del controllo del 162» e «Un lotto di esiti rifà la vista durante un gesto». La coda delle dimensioni resta in `da-sistemare.md`; le altre tre (barra_laterale, avvisi troncati, cursore tra riquadri) si correggono nel motore e non stanno in un prompt di [z]f.

## Da leggere
- `docs/z-f/da-sistemare.md`: le voci «Il confronto: due nit del controllo del 162» e «Un lotto di esiti rifà la vista durante un gesto».
- `docs/z-f/DESIGN.md` §7 (confronto) e `docs/z-f/ARCHITETTURA.md` (coda delle dimensioni, «Il confronto»).

## Da fare
1. `/zw:fix` per ogni voce scelta: il caso che fallisce, poi il codice, poi le prove dell'area (`confronto-messaggi-prova.py`, `confronto-prova.py` dopo il 168).
2. `/controllo` su un subagente a ogni fase compilata senza avvisi; MSVC e zig senza avvisi.
3. `NOVITA.md` (sezione della versione in corso), ARCHITETTURA e DESIGN dove cambiano.

## Fuori dal compito
- Le voci di motore (`dev-core`: «Il consenso dell'aggiornamento senza la finestra che l'ha chiesto», `UPD_NET_SLOW_MS`) e la voce «Chiudi» dal menu dell'icona: sono altre aree o scelte di Zyruel.

## Fatto quando
- Ogni voce scelta ha un caso che falliva e ora passa; zero avvisi; le voci sono tolte da `da-sistemare.md`.
