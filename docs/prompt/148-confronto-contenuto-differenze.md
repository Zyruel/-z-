# 148 · Confronto, fase 5: il confronto per contenuto e le cartelle con differenze
Stato: in corso · ramo dev-zf · Dopo: 147 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Un'opzione del confronto fa decidere "diverso" dal contenuto (hash) invece che da dimensione e data,
e una cartella dice se contiene differenze, contate ricorsivamente su un thread.

## Perché
Fase 5 di `docs/z-f/DESIGN.md` §10 (prompt 045). Zyruel ha chiesto "diverso" opzionale: predefinito
dimensione o data, altrimenti per hash (19/12); le cartelle "con differenze" erano nella divisione
proposta l'8/12.

## Da leggere
- `docs/z-f/DESIGN.md` §10 (il paragrafo sull'opzione e le sue "Proposta"); `docs/z-f/ARCHITETTURA.md`:
  totali delle cartelle (`dirsize.cpp`: la visita, la generazione, il limite di thread).
- `app/z-f/dirsize.cpp`, `app/z-f/columns.cpp`, `core/work.h`, il calcolo del confronto della 145.

## Da fare
1. L'opzione (menu del comando Confronta, in `impostazioni.txt` con `saveDataAsync`): "Dimensione o
   data" (predefinita) e "Contenuto". Per contenuto: diverso se la dimensione cambia, altrimenti l'hash
   (un hash veloce non crittografico, da scegliere e misurare); la data non conta.
2. L'hash si legge su un thread con la generazione (un file alla volta, annullabile alla navigazione):
   la riga dice "in calcolo" finché non è pronto; niente disco sul thread UI (principio 3). Misurare
   cartelle da 10.000 file piccoli e file grandi, anche su rete.
3. Le cartelle: stato "con differenze" se qualcosa dentro è diverso o manca, con una visita
   ricorsiva su un thread (come i totali, `dirsize.cpp`); il filtro "solo differenze" le include.
4. Prove a schermo e misure (F12, `build\z-f-log.txt`).

## Fuori dal compito
Sincronizzazione automatica tra cartelle (idea in `idee.md`); confronto del testo dei file.

## Da chiedere a Zyruel
- Il tetto della visita ricorsiva (numero di file o tempo) e che cosa mostra quando lo supera.
- L'hash di file grandi: tutto il file, o un campione con un avviso.

## Fatto quando
Per contenuto e con differenze funzionano su cartelle finte e vere (misurato); il thread UI non
aspetta niente; zero avvisi; `/controllo` sul codice della fase.
