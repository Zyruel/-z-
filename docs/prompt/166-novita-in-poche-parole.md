# 166 · Le Novità in poche parole: ogni punto resta, con meno parole
Stato: pronto · Dopo: 172 · In parallelo con: — · Esecuzione: — · Ramo: dev-zf, in `.claude/worktrees/z-f`

## Obiettivo
La sezione della versione in corso di `NOVITA.md` (è anche la nota della Release) porta gli stessi punti di prima, uno per riga e in poche parole, e l'intestazione di `NOVITA.md` dice come si scrive una voce nuova.

## Perché
Zyruel, 21/12/2026: i suoi utenti leggono come su TikTok; le Novità devono riportare sempre tutto quello che viene fatto, con meno parole possibili. I punti non spariscono, si accorciano (il motivo è suo; i limiti qui sotto sono una proposta). Misurato su `NOVITA.md` di `dev-zf` il 21/12, dopo il 162: la sezione beta.16 ha 35 voci e 2.853 parole (mediana 61, la più lunga 255), 34 voci su 35 sopra le 25 parole; la beta.15 ha 48 voci, mediana 39. Nessun file di `app/` o `core/` nomina `NOVITA.md`: le note si leggono sulla pagina della Release e nel file. Dopo il 165 perché è in corso sullo stesso file e sullo stesso ramo.

## Da leggere
- `NOVITA.md`: l'intestazione (righe 1–14) e la sezione `## 1.0.0-beta.16` (nel ramo `dev` ha già «(dicembre 2026)»: prima `git merge dev` nel ramo; è la nota della Release di cui il rilascio è in attesa, quindi dopo questo prompt si rifanno le note con l'`awk` di `/rilascio` e si rifà il commit «Versione» se NOVITA.md è cambiato).
- `docs/z-f/ARCHITETTURA.md`: dove stanno le misure delle funzioni.
- `.claude/skills/rilascio/SKILL.md`, passi 5 e 12 (righe 193 e 396–426): come si usa la sezione (note della Release con `awk`, corpo della pull request «in breve», i `#N` per chiudere le issue al passo 14).

## Da fare
1. Prima di cambiare: conta voci e parole della sezione (uno script in un file dello scratchpad, `python -I -X utf8`) e tieni i numeri.
2. Riscrivi ogni voce delle tre parti in una riga di circa 20 parole (Proposta; 25 il massimo), nella forma `- **Titolo:** frase.`; il titolo può bastare da solo. Resta ciò che l'utente vede o preme (menu, tasti, «testi» dell'interfaccia) e cosa cambia per lui, più i `#N` delle issue. Cade: misure, il perché tecnico, il «prima era così» quando basta dire cosa fa ora, nomi di funzioni e di file interni, i casi limite che non cambiano cosa fa la funzione. Una voce che porta più punti (la prima di Novità, sul confronto, ne ha una decina) si divide in più righe, una per punto: nessun punto si perde, nessuna riga ne fonde due.
   Esempi (Proposta): «**Una finestra chiusa libera la sua cartella** dalla memoria.» · «**Win+Maiusc+S non chiude più «Vai a» né i menu.**» · «**Canc dove non c'è il Cestino:** chiede «eliminare definitivamente?»; con «No» il file resta.»
3. Una misura che cade e non è già in `docs/z-f/ARCHITETTURA.md` (nella parte di quella funzione) si scrive lì: una misura sta in un posto solo. Controllo del 21/12 sulla stessa stringa, non sul contesto: 21 delle 24 quantità distinte della sezione sono già in ARCHITETTURA; mancano `0,15 MB`, `115 KB`, `8 GiB`. Si ricontrolla sul file di quel momento. Il testo lungo di prima resta in git.
4. Nell'intestazione di `NOVITA.md`, dopo le tre parti (righe 12–14), scrivi la regola in tre o quattro righe: una voce, una riga; cosa resta e cosa cade; le misure in ARCHITETTURA. Senza storie e senza esempi.
5. Mostra a Zyruel voci e parole prima e dopo, e sei voci a confronto (la più lunga e una di ogni parte); chiedi il sì allo stile prima di chiudere.

## Fuori dal compito
- Le versioni già uscite (beta.15 e prima) e le note già pubblicate nelle Release: restano com'erano.
- `docs/z-f/LEGGIMI.md` e `README.md`.
- Una frase sulle voci brevi nella riga di `NOVITA.md` di `docs/README.md` e nel passo 5 di `/rilascio`: stanno su `dev`, nella cartella principale; non si fanno da qui, si propongono a Zyruel a fine sessione.
- Emoji o un formato «da social»: non richiesti, non si aggiungono.

## Da chiedere a Zyruel
- Lo stile (circa 20 parole, cosa cade): il sì dopo il prima/dopo. Senza il sì niente commit e `git restore NOVITA.md docs/z-f/ARCHITETTURA.md`.
- Le versioni vecchie: lasciarle (proposta: sono storia e le Release sono già pubblicate) o accorciarle in un secondo momento.

## Fatto quando
- Le righe `- **` della sezione sono almeno quante all'inizio della sessione (le voci unite o tolte, se ce ne sono, stanno nel resoconto con il motivo) e i `#N` della sezione sono gli stessi di prima.
- Nessuna riga supera 25 parole (lo script del passo 1); il resoconto dà voci e parole prima → dopo.
- Ogni misura caduta è in ARCHITETTURA; il resoconto elenca quelle scritte in questa sessione.
- L'estrazione del passo 12 di `/rilascio` sulla sezione dà un testo senza righe spezzate (`build/note-<V>.md`).
- Zyruel ha detto sì allo stile.
