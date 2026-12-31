# 231 · [z]t: letture, memoria e riapertura, le sei voci da sistemare
Stato: in corso · ramo `dev-zt` · Dopo: 230 · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Le sei voci di [z]t su letture, cache e riapertura sono corrette, o hanno il motivo scritto per restare.

## Perché
Prima del primo rilascio di [z]t le voci aperte sono più di 15 (`/rilascio` §2): si raccolgono per area.

## Da leggere
`docs/z-f/da-sistemare.md`, le voci "[z]t: se i contatori della GPU non si aprono", "un totale fermo sull'ultimo valore",
"l'anello di «Cerco chi lo tiene aperto…»", "la cache del dettaglio tiene l'elenco dei file aperti", "riaperto durante
lo scambio dell'exe non compare", "ARCHITETTURA di [z]t, «Cosa chiede al motore»". `app/z-t/totali.cpp` (`sysGpuOpen`),
`app/z-t/procs.cpp` (`onProcs`), `app/z-t/aperti.cpp`, `app/z-t/main.cpp` (`otherInstance`).

## Da fare
1. Ogni voce con `/zw:fix`. La cache del dettaglio si misura prima: se non pesa, la voce si toglie con la misura.
2. La riapertura durante lo scambio: se serve un meccanismo nuovo tra le due istanze, si scrive come scelta, senza codice.
3. ARCHITETTURA: la sezione diventa «Cosa usa del motore». La frase di DESIGN comune §7 è di `dev-core`: resta scritta come voce.

## Fuori dal compito
La domanda del nome di un handle (prompt 232). Il motore (`core/`): una modifica che serve lì si scrive, non si fa.

## Fatto quando
Zero avvisi, casi nuovi e toccati passati, voci tolte da `da-sistemare.md`, `docs/z-t/NOVITA.md` aggiornato.
