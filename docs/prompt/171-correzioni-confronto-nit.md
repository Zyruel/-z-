# 171 · [z]f: i nit del confronto rimasti
Stato: bozza · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
Le voci di codice di `docs/z-f/da-sistemare.md` sul confronto e sulla lista sono corrette, ognuna con il suo caso provato prima, e tolte dal file.

## Perché
Sono le voci di codice rimaste in `da-sistemare.md` mentre la 1.0.0-beta.16 non è ancora pubblicata. Se Zyruel le vuole nella beta.16, dopo il prompt si rifanno build, firma, commit «Versione» e revisione sul codice nuovo (`/rilascio`); altrimenti restano per la versione dopo. Il prompt è una bozza: Zyruel sceglie se e quali voci entrano (circa 6 per prompt).

## Da leggere
- `docs/z-f/da-sistemare.md`: le voci «La coda delle dimensioni e delle destinazioni non conta l'altro riquadro se la finestra del confronto nasce dietro» (dubbio: prima una scelta di Zyruel), «Il confronto: due nit del controllo del 162», «`appSettingsText` corregge a mano la riga `barra_laterale=`», «Un lotto di esiti rifà la vista durante un gesto», «Avvisi di Copia → e Copia ← troncati nei riquadri stretti», «Il confronto, il cursore che segue il cambio di riquadro».
- `docs/z-f/DESIGN.md` §7 (confronto) e `docs/z-f/ARCHITETTURA.md` (coda delle dimensioni, «Il confronto»).

## Da fare
1. `/zw:fix` per ogni voce scelta: il caso che fallisce, poi il codice, poi le prove dell'area (`confronto-messaggi-prova.py`, `confronto-prova.py` dopo il 168).
2. `/controllo` su un subagente a ogni fase compilata senza avvisi; MSVC e zig senza avvisi.
3. `NOVITA.md` (sezione della versione in corso), ARCHITETTURA e DESIGN dove cambiano.

## Fuori dal compito
- Le voci di motore (`dev-core`: «Il consenso dell'aggiornamento senza la finestra che l'ha chiesto», `UPD_NET_SLOW_MS`) e la voce «Chiudi» dal menu dell'icona: sono altre aree o scelte di Zyruel.

## Da chiedere a Zyruel
- Quali voci entrano; per la finestra che nasce dietro, se «portata davanti» deve contare l'altro riquadro (DESIGN §7 dice che la coda segue la finestra attiva).

## Fatto quando
- Ogni voce scelta ha un caso che falliva e ora passa; zero avvisi; le voci sono tolte da `da-sistemare.md`.
