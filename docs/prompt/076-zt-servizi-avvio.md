# 076 · [z]t, quinta fase: servizi e app di avvio
Stato: in corso · ramo `dev-zt` · Dopo: — (075 e 095 chiusi; la barra laterale è nel commit `0839da0` su `dev-zt`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Nella barra laterale di [z]t le voci Servizi e App di avvio, ognuna con la sua tabella: i servizi
con stato e PID (collegamento al processo), avvia, ferma, riavvia con i diritti; le app di avvio
accese e spente con l'interruttore.

## Perché
Zyruel usa le schede App di avvio e Servizi del task manager di Windows (prompt 063).

## Da leggere
- `docs/z-t/DESIGN.md` §5 (diritti), §7; `docs/z-t/ARCHITETTURA.md`, "Servizi", "App di avvio".

## Da fare
1. Prima del codice, completare §7 del DESIGN con Zyruel: colonne, azioni, parole.
2. Servizi: `EnumServicesStatusEx` sul lavoro periodico; azioni solo con i diritti, altrimenti
   l'avviso che li fa chiedere.
3. App di avvio: chiavi `Run` e `StartupApproved\Run` e cartelle Esecuzione automatica; accendere e
   spegnere scrive solo `StartupApproved`, come Windows. **Il registro di Zyruel non si scrive nelle
   prove** (CLAUDE.md): le prove su chiavi di prova, o le fa Zyruel (`prove\solo-zyruel.md`).

## Fuori dal compito
Aggiungere o togliere voci di avvio (solo accendere e spegnere).

## Fatto quando
- Misure e documenti come nel 071; le prove che toccano il registro vero in `prove\solo-zyruel.md`.
