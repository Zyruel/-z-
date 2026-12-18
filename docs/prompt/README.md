# Prompt

> La coda del lavoro pronto da lanciare: un file per prompt, una sessione per prompt. Si legge per scegliere la prossima sessione (`/zw:next`). Chi lancia un prompt lo mette "in corso"; chi lo chiude toglie il file (resta in git) e la sua riga da questa tabella (`/zw:close`). La coda vive su `dev`, nella cartella principale (D-023): da una copia di lavoro si cambia con `git -C <cartella principale>`, o si apre lì.

## La coda

| Prompt | Stato | Dopo | In parallelo con |
| --- | --- | --- | --- |
| [045 · Confronto tra cartelle e navigazione collegata: design e piano](045-confronto-cartelle-design.md) | bozza | 044 | — |
| [058 · I gruppi di preferiti: design e piano](058-gruppi-preferiti-design.md) | bozza | — | — |
| [108 · [z]t si aggiorna da solo, prima del suo primo rilascio](108-zt-aggiornamento.md) | pronto | — | — |
| [111 · "Vai a": Invio aspetta l'esito della verifica del comando](111-vai-a-invio-aspetta.md) | pronto | — | — |
| [113 · Check-up delle prestazioni di [z]f: le misure di oggi contro quelle scritte](113-checkup-prestazioni.md) | bozza | — | — |
| [131 · Il launcher di [z]f usa l'icona del motore (`core/tray.cpp`)](131-launcher-su-tray.md) | pronto | — | — |
| [132 · [z]f dopo l'unione di `dev-core`: le immagini sono identiche a prima (`ZF_IMG_LINEAR`)](132-catture-immagini-lineare.md) | pronto | — | — |

**In sospeso:** dopo il push, manca lo sguardo di Zyruel al README di suite su GitHub.

**In sospeso (130, dev-core `f3cf077`):** il launcher di [z]f non usa ancora `core/tray.cpp`: è il prompt 131, che misura anche se il processo dell'icona carica Direct3D. Unendo `dev-core` nulla cambia: il modulo è facoltativo e solo chi lo include definisce `appTrayIcon`, `appTrayTip` e `appTrayClick`. Non provato, in `prove/da-verificare.md` del ramo: il mouse vero sull'icona, nessuna icona fantasma dopo la chiusura, Explorer riavviato, più schermi. Due icone nella stessa app non si fanno (D-030: `trayRun` esce e `trayStart` non ne apre una seconda se `trayFind` ne trova una; provato a mano con `--icona` e poi `--solo-icona --secondo`, uscito in 30 ms, non è nel programma minimo); l'icona di `trayStart` sparisce quando l'app chiama `trayStop`. Dal controllo restano cinque «nit» non corretti (la prova può trovare l'icona di un altro processo, `ExitProcess` nel thread di prova, tempi della prova scritti nel codice, `trayStart` che non dice se la finestra non nasce). D-029 e D-030 sono in `locale/decisioni.md` (commit `9c1ffef` e `d3c55d0` nel repository di `locale/`, non pushati); «[z]t userà un'icona» non è deciso.

**In sospeso (126, dev-core `6ec1192`):** unendo `dev-core` ogni app deve già includere `core/popup.cpp` (125) e `core/notice.h` prima di lui: `loop.cpp` chiama `popupNoticeDraw` (dichiarata lì, definita in `popup.cpp`). Provato col programma minimo (`--prova-avviso`: il fuoco non cambia, `WS_EX_NOACTIVATE`, 16 px dall'angolo in basso a destra, bordo in basso fermo con due avvisi, un clic (messaggio) toglie la riga, sparisce da solo; primo frame 6–14 ms col processo acceso) e con una foto dell'angolo. Non provato, in `prove/da-verificare.md` del ramo: il mouse vero sopra l'avviso (non scade finché ci sta) e il clic vero, il fuoco scrivendo in un'altra finestra, cinque o sei avvisi di fila. Dalla revisione restano cinque «nit» non corretti: un doppio clic su due righe diverse ne toglie una, `popupNoticeShow` che fallisce `CreateThread` scarta anche le richieste degli altri thread, `WindowFromPoint` sul thread dell'avviso, `loop.cpp` che ora vuole `popup.cpp` in ogni app, il tempo passato sopra contato a passi di 100 ms. **D-028** (angolo, durata, clic; «in futuro personalizzabile») è in `locale/decisioni.md` (commit `ae05b05` nel repository di `locale/`, non pushato); il motivo dell'elemento in sé è ancora «proposto da Claude, da confermare».

**In sospeso (124, dev-core `d49e788`):** provato solo col programma minimo (sei casi da cartella e un server, `prove\aggiornamento-cartella.py`) e con la chiave di sempre; il percorso reale da GitHub di [z]f e [z]t si prova solo con un rilascio (non lanciarlo a ridosso di uno). Non misurata una cartella su condivisione di rete. Il commento di `--aggiorna-da` in `app/z-f/main.cpp` («server locale», ora anche una cartella) si corregge nel 131; in [z]t, se c'è, è ancora da fare. L'errore di rete 12030 col server di prova (`da-sistemare.md`) è più di metà dei controlli su questo PC, con il codice di prima come con quello nuovo.

**In sospeso (122, dev-core `efdbba0`):** se un'app accende la ricerca di un menu (`menu.search = true`) usa `menuCount()` e non `items.size()` nel confronto «il menu scorre» e dà a `menuChar`, `menuInsert` e `menuFieldPress` i messaggi (`ARCHITETTURA`, «Il menu con la casella di ricerca»). Mancano, di Zyruel: guardare il menu a occhio (`motore-minimo`, Ctrl+K) e la scelta sull'altezza che segue le voci (`locale/idee.md`).
Il prossimo passo si sceglie con Zyruel da `docs/z-f/idee.md` e diventa un prompt qui.

## Il modello

Un prompt contiene solo ciò che è specifico del compito. Lingua, formato delle domande e chiusura li porta la base; come si compila, si prova e si aggiornano i documenti lo dicono `CLAUDE.md` e le skill di [z]f.

```text
# NNN · Titolo
Stato: bozza | pronto | in corso · Dopo: NNN · In parallelo con: NNN · Esecuzione: modello, sforzo [· Ramo: ramo, in cartella]

## Obiettivo
Una frase: cosa è vero a fine sessione che oggi non lo è.

## Perché
Da dove nasce (idea, voce da sistemare, decisione, revisione del ciclo) e cosa sblocca.

## Da leggere
Solo i file o le sezioni che servono (di DESIGN.md e ARCHITETTURA.md, la parte dell'area).

## Da fare
Passi numerati, solo quelli che non si ricavano dalle skill.

## Fuori dal compito
Cosa non si tocca, cosa si propone senza farlo.

## Da chiedere a Zyruel
Le scelte che spettano a Zyruel, se si conoscono già.

## Fatto quando
Criteri verificabili.
```

Esecuzione: il modello e lo sforzo della sessione che esegue il prompt (D-028 di -z-w). Un prompt che cambia file di codice dice `Sonnet, sforzo alto` e lo esegue una sessione diversa da quella che l'ha scritto; gli altri (solo documenti, design, piano) dicono `—`, cioè il modello di chi lo lancia. Codice vuol dire solo file di codice. Una sessione si avvia con Sonnet a sforzo alto così: nell'app desktop, prima del primo messaggio, dal selettore del modello sotto la casella (Sonnet, e sotto Effort il livello alto); da terminale `claude --model sonnet --effort high`.

Ramo: il ramo dell'area e la sua copia di lavoro (CLAUDE.md, "Rami e cartelle", D-023): `dev-core` in `-z-\.claude\worktrees\core` per il motore, `dev-zf` in `-z-\.claude\worktrees\z-f` per [z]f, `dev-zt` in `-z-\.claude\worktrees\z-t` per [z]t. La sessione si apre in quella cartella e comincia con `git merge dev` se `dev` è avanti; un conflitto sui file di `docs/prompt/` si risolve con la versione di `dev` (`git checkout --theirs`), e un prompt chiuso su `dev` che l'unione lascia nel ramo si toglie (089: il 073, la tabella e il file del 086 cambiati su `dev-zt`). Un prompt che tocca solo la coda, le skill, gli hook, `CLAUDE.md` o `docs/README.md` scrive `Ramo: dev, nella cartella principale`. Un prompt che tocca più aree si divide, un prompt per ramo, con le dipendenze ("Dopo"). Lo stato "in corso" e la chiusura (file e riga tolti) si scrivono sempre su `dev`, nella cartella principale, con un commit "Coda: …": la tabella resta una sola, vista da ogni cartella.

Regole: un prompt è una sessione; se non ci sta, diventa due prompt con la loro dipendenza. Soglia indicativa: circa 40 righe. Il file si chiama `NNN-nome.md`, con un numero mai usato (anche nella storia di git). Due prompt girano insieme solo se uno elenca l'altro in "In parallelo con".

- **Correzioni:** un prompt di correzioni tiene una sola area di codice (anteprima, barra laterale, tastiera…) o al massimo circa 6 voci; di più diventano più prompt. Nella 1.0.0-beta.10 i prompt 008 (14 voci) e 009 (11) hanno fatto 118 dei 200 giri del ciclo oltre i 400k token di contesto, le funzioni divise in prompt sono rimaste sotto i 431k.
- **Lavoro in sospeso:** una sessione che finisce con modifiche non committate (sue, o di
  un'altra lasciate lì) aggiunge alla tabella una riga "in sospeso: cosa, file, cosa manca" (una
  prova, lo sguardo di Zyruel, il commit); il commit che le prende toglie la riga (`/zw:close`).
  Nella 1.0.0-beta.11 sei correzioni sono rimaste non committate e non provate per 13 ore, tre
  sessioni sono partite sopra, e Zyruel: "non so più dove siamo arrivati".
- **In parallelo solo su file diversi:** due prompt che toccano gli stessi file, documenti compresi (`NOVITA.md`, `ARCHITETTURA.md`, questa tabella), stanno uno "Dopo" l'altro e il secondo parte dopo il commit del primo. Nella 1.0.0-beta.10 le sessioni dei prompt 008 e 010 si sono fermate ad aspettare il lavoro non committato di un'altra.
