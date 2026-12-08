# 046 · Il campo Esecuzione nei prompt di [z]f
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: —

## Obiettivo
Il modello dei prompt di [z]f ha il campo `Esecuzione`, e ogni prompt aperto della coda dice con quale modello e sforzo si esegue.

## Perché
La base prova se i prompt che cambiano codice costano meno e vanno bene eseguiti da Sonnet a sforzo alto (D-028 e D-032 di -z-w, `docs/decisioni.md` di -z-w). La prova vale in tutti i progetti, ma dal 5 all'8 dicembre era ferma a 0 sessioni su 10: i prompt 037, 039, 040 e 041 di [z]f non avevano la riga di esecuzione, perché il modello di `docs/prompt/README.md` non ha il campo, e sono stati eseguiti con Opus. `/zw:next` legge la riga per dire quale sessione deve lanciare il prompt. Il cambio ai file di [z]f lo fa una sessione di [z]f (D-031).

## Da leggere
- `docs/prompt/README.md`: il modello e le regole.
- Le intestazioni dei prompt aperti: `head -n 2 docs/prompt/[0-9]*.md`.
- Come si scrive il campo, nel modello dei prompt di -z-w (`../-z-w/docs/prompt/README.md`, il paragrafo che comincia con «Esecuzione:»). Si legge soltanto.

## Da fare
1. Nel modello aggiungere `· Esecuzione: modello, sforzo` alla riga dello stato.
2. Sotto il modello, un paragrafo breve: un prompt che cambia file di codice dice `Sonnet, sforzo alto` e lo esegue una sessione diversa da quella che l'ha scritto; gli altri (solo documenti, design, piano) dicono `—`, cioè il modello di chi lo lancia. Codice vuol dire solo file di codice. Come si avvia una sessione con Sonnet a sforzo alto: nell'app desktop, prima del primo messaggio, dal selettore del modello sotto la casella; da terminale `claude --model sonnet --effort high`.
3. Aggiungere la riga ai prompt aperti (oggi 031, 042, 043, 044, 045): `Sonnet, sforzo alto` per quelli che cambiano codice; `—` per quelli di design e piano.

## Fuori dal compito
- Il codice e gli altri documenti di [z]f.
- Le skill di zw (`next`, `brief`): si cambiano in -z-w, nel prompt 016.

## Da chiedere a Zyruel
- Per ogni prompt aperto dove non è chiaro se cambia codice: `Sonnet, sforzo alto` oppure `—`.

## Fatto quando
- La riga di stato del modello ha `Esecuzione`, con il paragrafo sotto.
- `head -n 2 docs/prompt/[0-9]*.md` mostra `Esecuzione:` in ogni prompt aperto.
- Il commit tocca solo `docs/prompt/`.
