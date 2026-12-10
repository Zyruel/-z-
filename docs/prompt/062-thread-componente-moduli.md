# 062 · Il lavoro sui thread come componente: gli altri moduli
Stato: bozza · Dopo: 061 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
I moduli della seconda parte di `locale/piani/thread.md` usano il componente; i contatori di
generazione rimasti sono solo quelli che il piano lascia fuori, con il motivo.

## Perché
Prompt 060 e 061. Bozza finché il 060 non scrive qui i file.

## Da leggere
- `locale/piani/thread.md`; il componente fatto dal 061 e la sua parte di `docs/ARCHITETTURA.md`.

## Da fare
1. I moduli della seconda parte: (scritti dal 060).
2. Rifare il conteggio del 060 (thread avviati, contatori `*Gen`) e scriverlo nel piano.
3. `/controllo` ha una regola nuova: un lavoro su un thread passa dal componente (la skill in
   `.claude/skills/controllo`).

## Fuori dal compito
I thread che il piano lascia fuori; il motore della suite.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova` con le misure delle aree toccate come prima.
- `/controllo tutto` senza errori sulla regola nuova.
