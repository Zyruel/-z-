# 085 · Lo strumento del confronto prima e dopo: prove/confronto.sh
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Un comando solo confronta un programma di `prove\` compilato sul codice di un commit e sul codice
della cartella: misure alternate con le mediane e, se il programma ha `verifica`, le stesse righe.

## Perché
Nel 069 il confronto si è fatto a mano due volte: una copia di lavoro temporanea su `HEAD`
(`git worktree add --detach build/wt-prima HEAD`, con `main.cpp` e il programma della cartella e
gli shader di `build\`), l'exe "di prima" compilato là, 5 esecuzioni alternate e le mediane con
uno script scritto sul momento. Il 079 e l'080 chiedono lo stesso confronto (principio 2, "un
peggioramento si discute prima di tenerlo"). Deciso da Zyruel il 10/12/2026, alla chiusura del 069.

## Da leggere
- `prove/tabella-misura.cpp` (in cima: come si compila e si esegue; il ramo `#else` per il codice
  di prima; le righe "nome  numero  ms" della misura e "nome  n  impronta" della verifica).
- `.claude/skills/prova/SKILL.md`, l'elenco dei programmi di `prove\` (dove si aggiunge lo script).

## Da fare
1. `prove/confronto.sh <programma.cpp> [ref, predefinito HEAD] [giri, predefinito 5]`: la copia
   di lavoro temporanea sul ref in `build\`, con il programma della cartella (e `app/z-f/main.cpp`
   se il ref non ha la guardia `ZF_NO_MAIN`), gli shader di `build\`; i due exe in `build\misura\`
   (il registro dei rallentamenti accanto all'exe, non in `build\z-f-log.txt`); la copia tolta alla
   fine, anche se la compilazione fallisce.
2. Le esecuzioni alternate, prima e dopo; per ogni riga la mediana, il minimo e il massimo dei due
   e la differenza in percento, segnando quelle dove gli intervalli non si toccano.
3. Se il programma risponde a `verifica`: le righe dei due exe confrontate solo su numero e impronta
   (le etichette possono cambiare), con le righe diverse.
4. Provarlo con `tabella-misura.cpp` su `HEAD` (deve dire tutto uguale entro il rumore) e
   aggiungerlo all'elenco di `/prova`.

## Fuori dal compito
Cambiare `tabella-misura.cpp` oltre a ciò che serve allo script; misure a schermo (F12).

## Fatto quando
- `prove/confronto.sh prove/tabella-misura.cpp` dà la tabella delle mediane e "verifica: uguali".
- La copia di lavoro temporanea non resta (`git worktree list`).
- `/prova` lo nomina.
