# 098 · [z]t adotta l'interruttore e l'avviso con lo scudo; il PID collegamento; la misura di accendi/spegni
Stato: bozza · Dopo: 097 (096 chiuso) · In parallelo con: 099 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
[z]t usa `drawSwitch` del motore al posto di `drawRunSwitch` (e toglie `TAU_SWITCH` dal suo
`theme.h`); gli avvisi dei diritti portano lo scudo; la scrittura di accendi/spegni è misurata.

## Perché
Decisioni di Zyruel del 12/12/2026 sul 076 (motore nel 097, eccezione del hook nel 096).

## Da leggere
- `docs/z-t/DESIGN.md` §5 e §7 (l'avviso dei diritti, oggi *Proposta* senza scudo);
  `docs/z-t/ARCHITETTURA.md`, "Le parti"; `app/z-t/run.cpp`.

## Da fare
1. `git merge dev`, poi `git merge dev-core`.
2. `drawRunSwitch` → `drawSwitch`; gli avvisi "servono i diritti di amministratore" (processi,
   servizi, app di avvio) con lo scudo; il DESIGN di [z]t senza la nota *Proposta* sul 🛡.
3. Con `--avvio-prova=<chiave>` (chiavi sotto `HKCU\Software\z-t-prova`, create e tolte dalla
   prova): F12 "accendi, spegni (thread)", e se il doppio clic sull'interruttore con la scrittura
   in corso può dare "Una scrittura è già in corso" (oggi Deduzione: no).
4. Il PID dei Servizi è un collegamento (Zyruel, 12/12/2026; DESIGN di [z]t §7, "Il PID"): in
   `C_ACCENT` e con la mano sotto il mouse, come i collegamenti del pannello di dettaglio
   (`dettaglio.cpp`); il gesto resta il doppio clic sulla cella (`servizi.cpp`, `input.cpp`). Il
   PID vuoto (servizio fermo) non è un collegamento. Poi nel DESIGN via "l'aspetto di collegamento
   è ancora da fare".
5. Prova a schermo con `prove/finestra-prova.py` su z-t-dev (impostazioni copiate e rimesse;
   chiusura per PID), zero avvisi MSVC e zig, `/controllo`.

## Fatto quando
Niente copie dell'interruttore in `app/z-t/`; il PID dei Servizi si vede come collegamento (foto);
la misura in ARCHITETTURA; NOVITA aggiornato.
