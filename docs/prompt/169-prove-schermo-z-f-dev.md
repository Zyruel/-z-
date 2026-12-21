# 169 · Prove a schermo col mouse vero: le finestre di [z]f
Stato: pronto · Dopo: 168 · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: dev, nella cartella principale

## Obiettivo
Le voci di `prove\da-verificare.md` che si fanno in `z-f-dev` col mouse e la tastiera veri sono provate, e ognuna è tolta (provata) o resta con scritto cosa manca.

## Perché
Zyruel, 21/12/2026: «prepara il tutto per fare i giri in autonomia». Sono le voci rimaste aperte dopo le due sessioni di prove del rilascio della 1.0.0-beta.16; nessuna è coperta dalle prove di quel giorno (controllato).

## Da leggere
- `/prove-schermo` e `/prova` §3–§4 (i messaggi, lo strumento dello schermo, la chiusura per PID, Zyruel al PC).
- `prove/da-verificare.md`, le sezioni sotto.

## Da fare
Con `/prove-schermo`, **solo a PC fermo** (Zyruel lontano; se scrive o usa il PC ci si ferma) e un blocco solo, queste sezioni:
1. «Vai a»: Invio aspetta l'esito della verifica (prompt 111): Ctrl+Invio e clic anche centrale durante la verifica; Invio su una voce che non è la prima; `notepad C:\Windows\win.ini` incollato e Invio (Blocco note si chiude per PID); lo sfarfallio di «Esegui:» con le foto fotogramma per fotogramma, il giudizio resta a Zyruel.
2. «⚙ in basso, ▯ per primo e la banda» (117): evidenziazione e tooltip di ⚙, profilo in uso con la barra aperta e chiusa, la ˅ del pulsante dei profili durante la dissolvenza.
3. «Correzioni prima della 1.0.0-beta.15»: i due zip con un file grande (creane uno da qualche centinaio di MB nella cartella di prova), la copia lunga con F6 e × sulla finestra, il carattere grande con `--icona`, il trascinamento sul riquadro non attivo da una seconda finestra di [z]f (non da Esplora file).
4. «Contorni a 1 px dal 200%»: `prove\dev.bat --scala=2`, trascinare file dentro `z-f-dev` sopra riga, spazio vuoto, barra laterale, anteprima.

## Fuori dal compito
- Le voci di rete vera o di un server (la «condivisione lenta vera», un `Z:` su un server), Explorer da riavviare, il secondo schermo, i giudizi a occhio a 175% e 200%: restano a Zyruel.
- Correggere un difetto: va in `docs/z-f/da-sistemare.md` con file e funzione sospetta.
- Le finestre di [z]f di Zyruel: si guardano solo `z-f-dev` e il registro `build\z-f-log.txt`.

## Fatto quando
- Il resoconto elenca per ogni voce: passata e tolta, non passata (con la voce di `da-sistemare.md`), o rimasta e perché.
- La cartella di prova e i dati sono rimessi com'erano (`prove/cartella.sh --via`, `dati-dev.sh rimetti`), `git status` ha solo documenti.
