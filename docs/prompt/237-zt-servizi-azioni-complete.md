# 237 · [z]t: un'azione sui servizi finisce, o dice dove si è fermata
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Riavvia non lascia mai un servizio fermo senza dirlo, e «avviato» e «fermato» si dicono quando è vero.

## Perché
Analisi di [z]t (`locale/piani/analisi-zt.md`, sezione S: S2–S8 e S16).

## Da leggere
L'analisi. DESIGN di [z]t §7. `app/z-t/servizi.cpp`, `input.cpp` (`WM_CLOSE`), `prove/zt-diritti-prova.py` e i servizi
finti `z-t-prova-*`.

## Da fare
1. Prima del codice la regola e la tabella dei casi in chat: verbo (Avvia, Ferma, Riavvia) per stato (fermo, avviato, in
   pausa, intermedio), avvio Disabilitato, dipendenti scelti o no, arresto lento, servizio che cade subito, più righe,
   chiusura di [z]t a metà, servizio tolto o ricreato.
2. S2: Riavvia non ferma ciò che non potrà riavviare; un arresto oltre il tempo non lascia il servizio fermo in
   silenzio; la chiusura di [z]t aspetta un riavvio a metà, con un massimo.
3. S3, S4, S7: l'esito è per servizio e arriva a stato raggiunto; dipendenti prima in arresto e dopo in avvio.
4. S5: la configurazione letta scade. S6, S8: una funzione sola porta alla riga di un processo e dice il motivo vero
   (filtro, gruppo chiuso, non ancora letto, finito). S16: lo scorrimento torna com'era.
5. Ogni caso provato prima del commit, anche che fallisce senza la correzione, solo sui servizi finti; `/controllo` e
   `/code-review` sul diff non committato; un commit per causa, già corretto.

## Fuori dal compito
I servizi veri: si leggono soltanto. La conferma di Windows per i diritti la dà solo Zyruel: la parte che la vuole si
raccoglie in una prova sola, pronta per quando dice che è al PC e può dare la conferma: [z]t coi diritti si apre sullo
schermo vero, quindi non si lancia prima.

## Fatto quando
Tabella dei casi provata (o il motivo), suite passate, documenti aggiornati, push.
