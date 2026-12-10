# 068 · Il motore in core/: disegno, menu, tooltip, avvisi, cornice, ciclo dei messaggi
Stato: bozza · Dopo: 067 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Le funzioni che il piano (065) assegna al motore, tranne la tabella, sono in `core/` e [z]f le usa
da lì; nessuna copia resta in `app/z-f/`; [z]f si comporta e si misura come prima.

## Perché
`locale/piani/motore.md`, "funzioni del motore". Se il piano ne elenca troppe per una sessione,
il 065 divide questo prompt in due (prima disegno e menu, poi cornice, ciclo, impostazioni e aggiornamento).

## Da leggere
- `locale/piani/motore.md`, l'elenco con file d'origine e destinazione.
- `docs/DESIGN.md` comune (064) per i componenti che si spostano; `docs/ARCHITETTURA.md` delle aree.

## Da fare
1. Spostare le funzioni nell'ordine del piano, una famiglia per volta, compilando dopo ognuna:
   primitive di `render.cpp`, menu generico, tooltip, `notice`, cornice, ciclo dei messaggi e F12,
   `saveDataAsync`, `update.cpp` con repository e prefisso del tag come parametri.
2. Ciò che oggi una funzione prende da `A` e non è stato dell'interfaccia diventa un parametro o un
   richiamo che l'app fornisce: senza indirezioni sul percorso del frame (il piano dice dove).
3. CLAUDE.md, "Componenti da riusare": i percorsi nuovi (con il sì di Zyruel);
   `docs/ARCHITETTURA.md`, tabella dei moduli.

## Fuori dal compito
La tabella (069); cambiare l'aspetto o il comportamento di un componente.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova`: avvio e frame come prima (i numeri), log pulito.
- `/controllo tutto` senza errori; nessuna funzione definita due volte tra `core/` e `app/z-f/`.
- Un programma minimo in `prove\` (finestra, pannello, menu, avviso) compila con il solo `core/`:
  la prova che il motore sta in piedi da solo.
