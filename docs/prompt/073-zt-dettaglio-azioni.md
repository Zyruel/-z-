# 073 · [z]t, seconda fase: pannello di dettaglio e azioni sui processi
Stato: in corso · ramo `dev-zt` · Dopo: — (071 e 089 chiusi) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t sostituisce la scheda Processi del task manager di Windows: pannello di dettaglio della riga,
chiudere (prima gentile, poi forzato con la conferma sul posto), chiudere l'albero, sospendere e
riprendere, priorità e affinità, apri percorso, copia, e la richiesta dei diritti con lo scudo.

## Perché
La fase che Zyruel ha voluto subito dopo l'elenco (10/12/2026, prompt 063).

## Da leggere
- `docs/z-t/DESIGN.md` §2, §5, §6 (solo il dettaglio); `docs/z-t/ARCHITETTURA.md`, "Accesso senza
  diritti".
- La conferma sul posto in [z]f (`docs/z-f/DESIGN.md`, cestino dei preferiti) e la sua forma in `core/`.

## Da fare
1. Menu del tasto destro e scorciatoie (`kShortcuts` di [z]t) per le azioni di §5, sulle righe
   selezionate; ogni errore con `notice`, niente finestre.
2. Chiudi: `WM_CLOSE` alle finestre di primo livello del processo, poi dopo `CLOSE_WAIT` la
   conferma sul posto e `TerminateProcess`. Chiudi l'albero: i discendenti per padre e ora di
   avvio (un PID riusato non è un figlio).
3. Sospendi e riprendi, priorità, affinità, modalità efficienza; l'aspetto di un processo sospeso.
4. Apri percorso nel file explorer predefinito: verificare prima se `SHOpenFolderAndSelectItems`
   passa dal verbo registrato da [z]f; se no, `z-f.exe /select,` quando il verbo è di [z]f.
5. Lo scudo: riavvio con i diritti (`ShellExecuteEx` con `runas`) nella stessa parte e con lo
   stesso filtro; l'istanza elevata e quella senza diritti non si parlano (UIPI): dire cosa succede.
6. Il pannello di dettaglio, con le parti che non chiedono letture lente (niente file aperti: 075).

## Fuori dal compito
File aperti (075), barra laterale e gruppi (074).

## Da chiedere a Zyruel
A schermo: parole delle azioni e degli avvisi, `CLOSE_WAIT`, lo scudo e dove sta.

## Fatto quando
- Ogni azione provata su processi di prova avviati dalla prova stessa (mai su quelli di Zyruel), con
  i casi senza diritti; misure e documenti come nel 071.
