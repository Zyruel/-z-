# Foto di riferimento

Dettaglio della sezione 4.4. «Sezione N» o «§N» senza altro è una sezione di [SKILL.md](SKILL.md).

Un cambio di aspetto si vede in un numero, non a occhio (prompt 136). `prove/riferimento.py` fa la foto
di un ritaglio della finestra di prova (la cattura di `finestra-prova.py`, 4.1) e la confronta pixel per
pixel con una salvata prima; solo libreria standard. Le foto stanno in git, in
`prove/riferimento/<scala in percento>/<nome>.png`, solo ritagli piccoli (0,8–9 kB i primi tre); la
soglia è 0 pixel diversi (decisi da Zyruel il 18/12/2026).

- **Scala:** `bash prove/cartella.sh <nome> --fissa --apri --scala 1.75 --misura 1800 1200` apre la
  finestra a 1,75 su una cartella sempre uguale (`--fissa`: stessa data di creazione e modifica a ogni
  voce, `grande.bin` con byte fissi). `--scala` è `prove\dev.bat --scala=1.75`: forza la scala
  dell'interfaccia (da 1,0 a 3,0) anche col PC a 96 DPI, per tutto quel processo; il DPI della finestra
  resta 96 (`misura`). Senza forzarla, 100% e 200% sono quelli del monitor.
- **Il mouse vero fuori dalla finestra:** con il cursore sopra la finestra l'hover e il tooltip finiscono
  nella foto, e il mouse di Zyruel non si tocca: `riferimento.py` rifiuta la foto (uscita 3) e si sposta la
  **finestra**, sempre alla stessa misura, per esempio
  `powershell -NoProfile -File prove/sposta.ps1 <pid> 700 100 1800 1200` (1784 × 1192 di area interna a
  1,75: la misura cambia i riquadri, quindi i ritagli).
- **Salvare e confrontare:** `python -I -X utf8 prove/riferimento.py salva <pid> <nome> --scala 1.75
  --ritaglio x y w h` e, dopo la modifica, `confronta <pid> <nome> --scala 1.75` (il ritaglio lo legge dal
  file). `--scala` si dà sempre: la cartella si ricava dal DPI della finestra, che con la scala forzata
  è 96, e senza la foto finisce nella serie 100. Uscita 0 uguale, 1 diversa (quanti pixel, il rettangolo che
  li contiene, `build\riferimento-<scala>-<nome>.png` con le differenze in rosso), 2 misura diversa o
  riferimento mancante, 3 errore. Un pannello si apre prima con `clic` (⚙ per le opzioni: 31, 1166 a 1,75).
- **Scegliere il ritaglio:** parti della finestra che non dipendono dai dati di z-f-dev: titolo di una
  sezione, intestazione della tabella, un pannello nella parte che non mostra preferiti, unità o spazio
  libero. Cosa fa cambiare una foto senza che il codice cambi è nell'intestazione dello script (dati di
  `%APPDATA%\z-f-dev`, tema «Come Windows», una casella col cursore del testo, la scheda video: con
  `prove\warp.bat` è un'altra serie). Se due foto della stessa cosa non vengono uguali, ci si ferma e si
  scrive perché: la soglia non si allarga.
- **Miniature: la cache di Windows cambia la prima foto (prompt 132, 18/12):** nella prima finestra su una
  cartella di immagini mai viste le miniature non vengono dalla cache delle miniature di Windows, nelle
  successive sì, e i pixel sono molto diversi (37% di una lista a icone). Si lancia la finestra una volta e
  la si chiude prima di `salva`, e si fa sempre un `confronta` di controllo con la stessa build (0 pixel) prima
  di confrontare due build. Per confrontare due build, quella «prima» si compila in un `git worktree add
  --detach` nello scratchpad. A 1:1 (miniature e anteprima sono già ridotte alla misura e disegnate 1:1) anche
  `ZF_IMG_LINEAR` dà 0 pixel diversi: per vedere il campionatore serve un'immagine disegnata a una scala
  diversa da quella decodificata (non provata).
- **Una foto salvata cambia solo di proposito:** se il cambio di aspetto è voluto (nuovo colore, nuova
  misura), si rifà `salva` e il commit lo dice; il confronto a 0 serve a vedere i cambi che nessuno voleva.
- **Cosa resta a Zyruel:** il «mi piace» e ciò che 4.2 lascia ai messaggi (il tooltip, il mouse vero, il
  trascinamento di file). Le voci «a 175%» di `prove/solo-zyruel.md` che sono troncamenti, allineamenti e
  angoli si verificano con le foto; il 18/12 la prima è stata il pannello delle opzioni.
