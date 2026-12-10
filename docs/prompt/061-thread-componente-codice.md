# 061 · Il lavoro sui thread come componente: il codice e i primi moduli
Stato: bozza · Dopo: 060 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Il componente del piano `locale/piani/thread.md` esiste in un file suo, senza dipendenze da `A`, e
lo usano i moduli della prima parte del piano; [z]f si comporta e si misura come prima.

## Perché
Prompt 060. Bozza finché il 060 non scrive qui i file e i passi.

## Da leggere
- `locale/piani/thread.md` (tutto).
- `docs/ARCHITETTURA.md`, le aree dei moduli toccati.

## Da fare
1. Il componente in un file nuovo, incluso in `src/z-f.cpp` prima di `app.h` (non usa `A`).
2. I moduli della prima parte del piano: (scritti dal 060).
3. `docs/ARCHITETTURA.md`: il componente (come funziona, perché così) e la tabella dei moduli;
   CLAUDE.md, "Componenti da riusare": una riga, con il sì di Zyruel.

## Fuori dal compito
I moduli della seconda parte (062); cambiare cosa fa un lavoro.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova`: avvio e misure delle aree toccate come prima (i numeri nel
  resoconto), `build\z-f-log.txt` senza voci nuove.
- `/controllo cambiati` senza errori.
