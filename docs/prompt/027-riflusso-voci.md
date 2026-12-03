# 027 · Riallineare le voci divise con documenti.py
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
`documenti.py` ha un'opzione che riallinea le voci di elenco toccate rispetto a un ref, così
dividere una voce lunga non lascia righe spezzate a caso.

## Perché
Nel prompt 026 le 69 voci lunghe si sono divise con Edit, inserendo "- " a metà di una riga;
poi sono serviti due script scritti al volo nello scratchpad: uno ha messo le righe di
continuazione al rientro del testo del loro sottopunto (190 righe), l'altro ha riallineato a 100
colonne le voci che cominciano su una riga cambiata rispetto a HEAD (125 voci), con un `assert`
che il testo, spazi a parte, resti uguale. La prossima volta che `/controllo` trova voci lunghe
servirà di nuovo.

## Da leggere
- `.claude/skills/controllo/documenti.py`: intestazione, `added_lines`, `blocks`.
- `.claude/skills/controllo/SKILL.md`, dove parla delle voci lunghe.

## Da fare
1. Un'opzione (per esempio `documenti.py riallinea [ref]`) che, solo per le voci di elenco la cui
   prima riga è cambiata rispetto al ref: mette le continuazioni al rientro del testo della voce
   e la riscrive a 100 caratteri (`textwrap`, senza spezzare parole né trattini), saltando codice,
   tabelle, titoli e citazioni, e tenendo i fine riga del file (CRLF o LF).
2. Prima di scrivere, controlla che il testo senza spazi sia identico e che nessuna riga finisca
   con due spazi (a capo forzato); se no non scrive e dice dove.
3. L'intestazione dice che lo script, con quell'opzione, scrive; senza resta di sola lettura.
4. Una riga nella skill `controllo`: dopo aver diviso le voci lunghe, `riallinea`.
5. Provarla su una copia: dividere una voce a mano, lanciare, guardare `git diff`.

## Fuori dal compito
Riallineare voci non toccate; nessun file di `src/`.

## Fatto quando
Su una voce divisa a metà riga l'opzione dà righe rientrate e sotto i 100 caratteri, `git diff
--word-diff` non mostra parole cambiate, e senza l'opzione lo script non scrive niente.
