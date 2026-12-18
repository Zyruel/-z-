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

**In sospeso:** dopo il push, manca lo sguardo di Zyruel al README di suite su GitHub.

**In sospeso (130, dev-core `f3cf077`):** il launcher di [z]f non usa ancora `core/tray.cpp`: passerà in un prompt dopo (come il 127 per il menu), e lì si misura se il processo dell'icona carica Direct3D (nel programma minimo `d3d11.dll` non è a caricamento ritardato) e si tolgono `ICON_RETRY_*` e `ICON_WAIT_MS` di `app/z-f/theme.h`, che duplicano `ui::TRAY_*`. Unendo `dev-core` nulla cambia: il modulo è facoltativo e solo chi lo include definisce `appTrayIcon`, `appTrayTip` e `appTrayClick`. Non provato, in `prove/da-verificare.md` del ramo: il mouse vero sull'icona, nessuna icona fantasma dopo la chiusura, Explorer riavviato, più schermi, il 175%. Due icone nella stessa app non si fanno (D-030: `trayRun` esce e `trayStart` non ne apre una seconda se `trayFind` ne trova una; provato a mano con `--icona` e poi `--solo-icona --secondo`, uscito in 30 ms, non è nel programma minimo); l'icona di `trayStart` sparisce quando l'app chiama `trayStop`. Dal controllo restano cinque «nit» non corretti (la prova può trovare l'icona di un altro processo, `ExitProcess` nel thread di prova, tempi della prova scritti nel codice, `trayStart` che non dice se la finestra non nasce). D-029 e D-030 sono in `locale/decisioni.md` (commit `9c1ffef` e `d3c55d0` nel repository di `locale/`, non pushati); «[z]t userà un'icona» non è deciso.

**In sospeso (126, dev-core `6ec1192`):** unendo `dev-core` ogni app deve già includere `core/popup.cpp` (125) e `core/notice.h` prima di lui: `loop.cpp` chiama `popupNoticeDraw` (dichiarata lì, definita in `popup.cpp`). Provato col programma minimo (`--prova-avviso`: il fuoco non cambia, `WS_EX_NOACTIVATE`, 16 px dall'angolo in basso a destra, bordo in basso fermo con due avvisi, un clic (messaggio) toglie la riga, sparisce da solo; primo frame 6–14 ms col processo acceso) e con una foto dell'angolo. Non provato, in `prove/da-verificare.md` del ramo: il mouse vero sopra l'avviso (non scade finché ci sta) e il clic vero, il fuoco scrivendo in un'altra finestra, cinque o sei avvisi di fila, il 175%. Dalla revisione restano cinque «nit» non corretti: un doppio clic su due righe diverse ne toglie una, `popupNoticeShow` che fallisce `CreateThread` scarta anche le richieste degli altri thread, `WindowFromPoint` sul thread dell'avviso, `loop.cpp` che ora vuole `popup.cpp` in ogni app, il tempo passato sopra contato a passi di 100 ms. **D-028** (angolo, durata, clic; «in futuro personalizzabile») è in `locale/decisioni.md` (commit `ae05b05` nel repository di `locale/`, non pushato); il motivo dell'elemento in sé è ancora «proposto da Claude, da confermare».

**In sospeso (124, dev-core `d49e788`):** provato solo col programma minimo (sei casi da cartella e un server, `prove\aggiornamento-cartella.py`) e con la chiave di sempre; il percorso reale da GitHub di [z]f e [z]t si prova solo con un rilascio (non lanciarlo a ridosso di uno). Non misurata una cartella su condivisione di rete. Unendo `dev-core`: in `app/z-f/main.cpp:582` il commento di `--aggiorna-da` dice «server locale», ora anche una cartella (e in [z]t, se c'è); `kUpdApi` si chiama `kUpdFixed` (nessuna app lo usava). L'errore di rete 12030 col server di prova (`da-sistemare.md`) è più di metà dei controlli su questo PC, con il codice di prima come con quello nuovo.

**In sospeso (125, dev-core `b897dff`):** unendo `dev-core` ogni app deve includere `core/popup.cpp` (`menu.cpp` e `draw.cpp` ne chiamano `popupChosen` e `popupItemIcon`), anche prima di usarlo, o non compila: i prompt 128 e 129 lo fanno insieme alla chiamata a `probeFirstFrameLog`. Provato col programma minimo: il menu si apre nel punto, prende la tastiera (Esc, frecce, la ricerca), si chiude con Esc e col clic fuori; primo frame misurato (launcher 42,8 ms, menu del motore 46,5 ms, a processo spento; 11–13 ms con il processo acceso). Non provato: il clic fuori col mouse vero (provato con il messaggio alla finestra) e la scelta di una voce col clic. Le voci del launcher e la rimisura con il processo acceso sono state fatte nel 127.

**In sospeso (127, dev-zf `cd3226c`, dev-core `4f0ed67`):** il launcher di [z]f usa `popupMenuRun`, con i preferiti letti su un altro thread mentre la finestra si prepara (`PopupLate`, attesa al massimo 100 ms); in `dev-zf` `popup.cpp` è già incluso e `appMenuQuery() {}` c'è già (il 128 non deve rifarli), e il motore è unito. Primo frame a processo spento 40–42 ms (come prima), a [z]f acceso 13,8 ms. `dev-core` ha in più `settingsLookKey`/`settingsLookRead` (le quattro chiavi dell'aspetto) e il fondo della figlia del menu col tema. Non provato, in `prove/da-verificare.md` del ramo: il carattere scelto a mano nel processo solo menu, un preferito su rete, la memoria del processo solo menu, il clic vero e il 175%. Non fatto: `onClipSet` con `menuClipRestore` (non applicabile; una funzione comune nel motore, `da-sistemare.md` di [z]f). Da sistemare su `dev` (`.claude/` è qui): in `/prova` la classe `z-f-dev-menu` è ora `z-f-dev-popup` e la riga «menu del launcher: primo frame» è «menu a comparsa: primo frame» (righe 272 e 703–708 di `SKILL.md`).

**In sospeso (123, dev-core `78ecff6`):** `ZF_IMG_LINEAR` è spenta in [z]f e [z]t (scelta di Zyruel il 17/12/2026); unendo `dev-core` le app compilano senza cambiare niente (nessuna lega i sampler da sé). Non verificato su [z]f vero: due catture (lista a icone, anteprima di un'immagine) prima e dopo l'unione, da fare nei prompt 128 e 129 o alla prima unione; nel programma minimo le catture sono identiche pixel per pixel. Accenderla è un'idea (`docs/z-f/idee.md`, «Miniature e anteprima morbide quando sono ridotte»).

**In sospeso (128, dev-zf `50dc543`, dev-core `f8aed16`):** [z]f ha `dev-core` e scrive «prova avvio: primo frame» (61,9 e 37,7 ms contro «contenuto» 73,3 e 54,9). Il 130 aveva lasciato tre avvisi zig (`appTrayIcon`/`appTrayTip`/`appTrayClick` dichiarate e non definite da chi non include `tray.cpp`): `[[maybe_unused]]` in `dev-core`, e `build_zig.bat verifica` ora aggira la cache di zig (prima dalla seconda esecuzione diceva «zero» con gli avvisi ancora lì). Il 129 ha unito `dev-core` di nuovo (`f8aed16`: `dev-zt` ora ha tutto, build zig a zero avvisi). Le due catture del 123 (lista a icone, anteprima di un'immagine, prima e dopo l'unione) non sono state fatte né nel 128 né nel 129 (in [z]t non c'è la lista a icone; una foto del menu dei processi dopo l'unione è ok): restano per la prima prova a schermo di [z]f. La finestra «Impossibile trovare '\\'» del 18/12 era di `cmd //c 'start "" /wait …'` da Bash (cmd riceve `\"\"`): ora i prompt 128/129 e `/prova` dicono di usare `prove\avvio.bat`.

**In sospeso (120, dev-core `81e6ced`):** la chiamata a `probeFirstFrameLog` è in [z]f (128) e in [z]t (129, dev-zt `b47e4b2`: «primo frame» 29,5–42,7 ms contro «contenuto» 36,6–54,9 in 3 avvii). Non misurato: il «prima/dopo» sul frame a regime sta sotto la risoluzione del registro (la chiamata sola costa 0,23 µs).

**In sospeso (122, dev-core `efdbba0`):** unendo `dev-core`, `dev-zf` e `dev-zt` aggiungono `static void appMenuQuery() {}` (richiamo nuovo di `core/app-richiami.h`) o non compilano; se un'app accende la ricerca di un menu (`menu.search = true`) usa `menuCount()` e non `items.size()` nel confronto «il menu scorre» (in [z]f `input.cpp`, la rotellina, e `launcher.cpp`) e dà a `menuChar`, `menuInsert` e `menuFieldPress` i messaggi (`ARCHITETTURA`, «Il menu con la casella di ricerca»). Mancano, di Zyruel: lo sguardo al menu (`motore-minimo`, Ctrl+K) e la scelta sull'altezza che segue le voci (`locale/idee.md`).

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
