# 108 · [z]t si aggiorna da solo, prima del suo primo rilascio
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zt, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t controlla gli aggiornamenti dalle sue Release (tag `z-t-v…`), li scarica, li verifica e riavvia
le sue finestre come [z]f; così può uscire per la prima volta.

## Perché
Nel rilascio della 1.0.0-beta.14 di [z]f (12/12/2026) Zyruel aveva scelto di far uscire anche [z]t,
ma [z]t non usa l'aggiornamento: `core/update.cpp` è compilato (`app/z-t/z-t.cpp:44`, "in questa fase
non parte"), però [z]t non chiama mai `updCheck`, `drawUpdateIcon` né `updRestartAll`, e
`appRestartSave`/`appRestartArgs` sono vuoti (`app/z-t/input.cpp:769`). Una copia pubblicata così non si
aggiornerebbe mai. Scelta di Zyruel: prima questo prompt, poi [z]t esce al rilascio successivo.

## Da leggere
- `core/update.cpp` (le funzioni pubbliche e ciò che chiede all'app) e `core/app-richiami.h`.
- Come lo usa [z]f: `app/z-f/options.cpp` (`updCheck`, `updRestartAll`, `drawUpdateIcon`, e in
  `updAction` il clic per ogni stato, `UP_ADMIN` compreso) e il suo avvio (`updStartup`, il controllo
  di ogni giorno).
- L'exe in una cartella protetta (Program Files), fatto dal prompt 141 su `dev-core`: in
  `docs/z-f/ARCHITETTURA.md` i punti "Cartella protetta (`UP_ADMIN`)" e "Lo scambio con i diritti".
  Prima di cominciare `dev-zt` unisce `dev-core` (`git merge dev-core`): senza, `UP_ADMIN` e
  `updAdminStart` non ci sono.
- `docs/core/DESIGN.md` sull'aggiornamento; `docs/z-t/DESIGN.md` per dove metterlo in [z]t.
- `.claude/skills/rilascio/SKILL.md`, la tabella "Le app".

## Da fare
1. Collegare in [z]t il controllo all'avvio e quello di ogni giorno, l'icona dell'aggiornamento e il
   riavvio di tutte le finestre, con lo stato da riaprire (`appRestartSave`/`appRestartArgs`: la
   parte aperta, Processi o Servizi…). Il posto nell'interfaccia lo decide Zyruel (sotto). Il clic
   sull'icona fa lo stesso che in [z]f per ogni stato: con `UP_ADMIN` (l'exe in una cartella senza
   scrittura per l'utente: lo scudo) chiama `updAdminStart()`, che chiede il consenso di Windows e fa
   lo scambio. Senza quella riga lo scudo c'è ma il clic non fa niente (visto in [z]f il 19/12).
2. Togliere i commenti "in questa fase non parte" (`z-t.cpp`, `id.h`).
3. Provare con una Release finta o un server locale come per [z]f (`/prova`); quello che non si può
   provare va in `prove\da-verificare.md`. Anche con l'exe in una cartella protetta: una copia di
   z-t-dev in una cartella nello scratchpad con i permessi tolti agli Utenti (`icacls /inheritance:r`,
   Amministratori e SYSTEM pieni, Utenti lettura) e `--aggiorna-da`; il consenso di Windows lo clicca
   Zyruel, Claude non lo accetta mai. Si controlla l'exe nuovo (stessa impronta della Release), il
   riavvio e che lo stato torni dov'era.
4. Aggiungere a `/rilascio` la riga di [z]t nella tabella "Le app" (prefisso `z-t-v`, file
   `z-t-$V.exe` e `.sig`, note `docs/z-t/NOVITA.md`): con un commit a parte su `dev`, nella
   cartella principale.

## Fuori dal compito
Il rilascio stesso: lo fa `/rilascio` dopo questo prompt.

## Da chiedere a Zyruel
- **La versione del primo rilascio** (oggi `ZF_VERSION L"0.1.0"` in `app/z-t/id.h`). Il canale beta
  si accende da solo solo se la versione ha un trattino (`core/update.cpp:75`): per uscire a beta
  serve un suffisso, `1.0.0-beta.1` (come [z]f) o `0.1.0-beta.1`.
- Dove stanno in [z]t l'icona dell'aggiornamento e "Controlla aggiornamenti" ([z]t non ha le opzioni
  di [z]f).

## Fatto quando
- `build.bat z-t` compila senza avvisi con MSVC e con zig.
- [z]t con una versione più vecchia trova la Release di prova `z-t-v…` e ignora quelle di [z]f.
- Dopo il riavvio le finestre di [z]t tornano sulla parte che avevano.
- Con l'exe di [z]t in una cartella protetta il clic sullo scudo installa la versione nuova con il
  consenso di Windows e riapre le finestre.
- `/rilascio` ha la riga di [z]t.
