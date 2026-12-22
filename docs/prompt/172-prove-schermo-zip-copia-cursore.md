# 172 · Prove a schermo col mouse vero: zip, copia lunga e il Maiusc+clic nel riquadro non attivo
Stato: in corso · Dopo: — (deciso da Zyruel il 21/12/2026: si fa senza il 170, la dipendenza era solo perché lo schermo è uno; per ultimo nella catena) · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: dev, nella cartella principale

## Obiettivo
Le voci della sezione «Correzioni prima della 1.0.0-beta.15» di `prove\da-verificare.md` che il 169 non ha provato (i due zip con un file grande, il trascinamento col destro da uno zip, la copia lunga con F6 e × sulla finestra, il carattere grande con `--icona`, il trascinamento sul riquadro non attivo da una seconda finestra di [z]f) sono provate, e il Maiusc+clic in un riquadro non attivo del confronto è riprovato isolato.

## Perché
Il 169 si è fermato prima della sezione 3 (21/12/2026). Il Maiusc+clic lascia una sola voce selezionata invece di tre (`docs/z-f/da-sistemare.md`, la voce di `cursore`): sembra un difetto del programma, ma l'esito è di una prova con coordinate fisse e va confermato con una prova isolata prima di scriverlo come difetto.

## Da leggere
- `/prove-schermo`, `/prova` §3–§4; `prove/da-verificare.md` (la sezione sopra); `docs/z-f/da-sistemare.md` (la voce di `cursore` nel confronto).

## Da fare
1. Come il 169: a PC fermo, un blocco solo, `z-f-dev` chiusa per PID alla fine.
2. Prima il Maiusc+clic: nella finestra del confronto, riquadro non attivo, una foto prima e una dopo, con righe prese dalla foto (non da coordinate fisse); un cursore con Maiusc dopo un primo clic deve selezionare l'intervallo. Il DESIGN §7 dice cosa deve fare il primo clic su un riquadro non attivo (prompt 157: attiva e basta): leggilo prima, può essere il comportamento voluto.
3. Poi le voci della sezione 3 (creare lo zip grande di qualche centinaio di MB nella cartella di prova, poi cancellarlo).

## Fuori dal compito
- Correggere un difetto: va in `da-sistemare.md`. Le voci di rete vera e Explorer: restano a Zyruel.

## Fatto quando
- Resoconto per voce come nel 169; PC e dati com'erano; `git status` pulito dopo il commit.
