# 114 · Menu contestuale: "Nuova cartella" e "Nuovo file" prima di "Altre opzioni…", via "Mostra come…"
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Nel menu su file e cartelle il gruppo "Nuova cartella" / "Nuovo file" sta dopo Proprietà e prima
di "Altre opzioni…"; nel menu dello sfondo (cartella e "Questo PC") non c'è più "Mostra come
icone" / "Mostra come dettagli".

## Perché
Due scelte di Zyruel (12–13/12/2026):
- spostare "Nuovo *": "sono azioni che non riguardano il file o cartella selezionata ma sono
  azioni generiche". Oggi (`app/z-f/menu.cpp`, `menuOpen`, ramo `!background`) l'ordine è:
  Apri… | Taglia, Copia, Copia percorso | Nuova cartella, Nuovo file | Rinomina | Sposta nel
  Cestino | Proprietà, Altre opzioni…. Cambia una regola scritta: `docs/z-f/DESIGN.md` §7 "Menu
  contestuale" dice "in un gruppo loro, prima di Rinomina";
- togliere dal menu contestuale l'azione che cambia la vista (motivo da chiedere). Oggi è
  `menuAddView` (`menu.cpp`), chiamata solo nei due rami dello sfondo; la vista resta nel suo
  controllo della barra di stato (`kViews`), con Ctrl+Shift+2…6 e Ctrl+rotellina.

## Da leggere
- `app/z-f/menu.cpp`: `menuOpen` (anche i casi `drives` e `zip`), `menuAddView`.
- `docs/z-f/DESIGN.md` §7 "Menu contestuale" e "Viste e zoom" (cita "menu dello sfondo → Mostra
  come icone"); `docs/core/DESIGN.md` §7 "Menu contestuale"; `docs/z-f/ARCHITETTURA.md` "Menu e
  comandi della shell".

## Da fare
1. Voci: … | Sposta nel Cestino | Proprietà | Nuova cartella, Nuovo file | Altre opzioni…, con un
   separatore prima e dopo il gruppo (proposta, sotto). "Altre opzioni…" resta l'ultima voce;
   Rinomina e Sposta nel Cestino restano da sole. In uno zip (niente Proprietà né "Altre
   opzioni…") il gruppo, disattivato, chiude il menu senza separatore in fondo; in "Questo PC" non
   c'è, come oggi.
2. Sfondo: via `menuAddView` e le sue due chiamate; nessun separatore doppio o in fondo.
3. Il commento sopra Rinomina, DESIGN (le due sezioni), ARCHITETTURA con l'ordine nuovo e le
   ragioni di Zyruel; la riga delle novità della versione in corso.
4. Prova con `prove/finestra-prova.py`: foto del menu con il tasto destro su un file, su più voci,
   dentro uno zip, in "Questo PC" (voce e sfondo), sullo sfondo di una cartella.

## Fuori dal compito
Il resto del menu dello sfondo (Incolla, Annulla, Nuova cartella, Nuovo file, Aggiorna…); le
scorciatoie e il controllo della vista.

## Da chiedere a Zyruel
- Separatori: Proprietà | Nuova cartella, Nuovo file | Altre opzioni… (consigliato: tre gruppi,
  come gli altri del menu), oppure Proprietà, Nuova cartella, Nuovo file | Altre opzioni….
- Il motivo per togliere "Mostra come…", da scrivere nel DESIGN.

## Fatto quando
- `build.bat z-f dev` senza avvisi con MSVC.
- Le foto del passo 4 hanno l'ordine nuovo e nessun "Mostra come…"; Ctrl+Shift+2 e 5 cambiano
  ancora la vista.
- DESIGN e ARCHITETTURA dicono l'ordine nuovo e non citano più "Mostra come…" nel menu.
