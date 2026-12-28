# 217 · [z]f: la build di prova non può modificare i file veri
Stato: in corso · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `.claude\worktrees\z-f`

## Obiettivo
z-f-dev rifiuta da sé, con un avviso, ogni modifica ai file fuori dalla cartella delle prove, qualunque gesto o script la chieda.

## Perché
Il 28/12/2026 (prompt 216) il Canc di uno script usa e getta ha mandato nel Cestino una cartella vera, rimessa con Ctrl+Z. La build di prova vede i dischi veri; il controllo negli script (`solo_finti`) e la regola in `/prova` non bastano. Zyruel, 29/12/2026: sì al blocco nel programma, prima di ogni altro lavoro.

## Da leggere
`docs/z-f/da-sistemare.md` («z-f-dev può modificare i file veri»); `app/z-f/fileops.cpp` (`newEmpty`, `foRun`, `runSync`, `dirsCreate`, `runInvert`, `fsRun`, il ramo di `J_PASTE` con `shellDropInto`), `shell.cpp` (`smInvoke`, `smRunVerb`, `smRun`, `clipSetPaths`), `drag.cpp` (`shellDropRun`, `dragPrepare`), `main.cpp` (argomenti); `prove/finti.py` e `prove/destinazione-vaia-prova.py` (sostituiscono pezzi di quei file: il testo cercato deve restare o si aggiorna lì).

## Da fare
1. Una funzione sola che dice se un percorso si può modificare, solo `ZF_DEV` (in `z-f.exe` non resta niente: né codice né costo). Sì solo sotto `%LOCALAPPDATA%\Temp\z-f-prova\`; la radice stessa no. Il confronto è sul percorso vero della cartella che contiene la voce (giunzioni, `..`, nomi 8.3, `\\?\`, maiuscole, `\\127.0.0.1\C$`): una giunzione dentro la cartella di prova che porta fuori non fa passare. Se il percorso vero non si riesce a sapere, no. Si chiama solo sui thread di lavoro (apre file: mai sul thread dell'interfaccia).
2. Il controllo sta il più in basso possibile, appena prima della chiamata che scrive, per sorgente e destinazione: elimina, sposta, copia, rinomina, cartella e file nuovi, Copia → del confronto, annulla e ripeti (per una voce che torna dal Cestino conta il posto d'origine), incolla e rilascio dati alla shell, collegamenti. Copiare **da** fuori **verso** la cartella di prova si può (non cambia l'origine); spostare no.
3. I comandi della shell (`InvokeCommand`, anche dal menu completo di Windows e dallo sfondo di una cartella): fuori passano solo i verbi che non cambiano niente (elenco esplicito: apri, copia, Proprietà…); uno sconosciuto o senza nome si rifiuta. Taglia e il trascinamento con «sposta» di voci fuori: rifiutati, o un'altra app le sposterebbe.
4. Cerca se ci sono altri modi di scrivere (ogni chiamata in `app/z-f/` e `core/` che crea, sposta, elimina o cambia attributi) e scrivi l'elenco nel resoconto, con «bloccato», «solo dati suoi» o «non bloccato perché». I dati di z-f-dev in `%APPDATA%\z-f-dev`, `%TEMP%` suo e l'aggiornamento di prova continuano ad andare.
5. Quando ferma qualcosa: un avviso con `notice` (non un'operazione riuscita a metà in silenzio) e una riga in `build\z-f-log.txt` **senza il percorso**. Lo sblocco è solo un argomento d'avvio esplicito (`--file-veri`), che vale per quel processo: non una variabile d'ambiente (la erediterebbero gli script), e il riavvio non lo passa. Nessuno script di `prove\` lo usa.
6. Le prove in uno script di `prove\` a soli messaggi, con cartelle finte **fuori** dalla radice (`%LOCALAPPDATA%\Temp\z-f-fuori\…`, mai le cartelle dell'utente): per ogni gesto dei punti 2 e 3 che i messaggi possono fare, la voce fuori resta com'era (nome, data, contenuto) e l'avviso c'è; lo stesso gesto dentro funziona; la giunzione; `--file-veri`. Ogni caso si vede fallire con la build di prima.
7. Gli script che usano altri posti (rete, unità collegate, `riferimento.py`, stabilità): si passano in rassegna, e quelli che scrivono fuori con [z]f si adattano alla radice.
8. ARCHITETTURA (dove si parla della build di prova) e la voce di `da-sistemare.md` tolta. Niente in NOVITA: chi usa [z]f non vede differenze.

## Fuori dal compito
Il comportamento di `z-f.exe`; [z]t (z-t-dev può terminare processi veri: si valuta a parte); `.claude/` (la modifica di `/prova` si scrive nel resoconto).

## Da chiedere a Zyruel
Niente: i casi di confine si decidono dal lato che non tocca i file, segnati *Proposta*.

## Fatto quando
- Ogni gesto del punto 6 fuori dalla radice lascia i file com'erano, e il caso fallisce con la build di prima.
- Le suite intere passano una volta; zero avvisi MSVC e zig, per `z-f-dev` e per `z-f`.
- `z-f.exe` compilato non contiene la stringa dell'avviso né `--file-veri`.
