# 068 · Il motore in core/: disegno, menu, tooltip, avvisi, animazioni
Stato: pronto · Dopo: 067 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Le primitive di disegno, le barre in fondo, il menu generico, il disegno del tooltip, `Notice`,
le funzioni delle animazioni e le misure comuni di `theme.h` sono in `core/` e [z]f le usa da lì;
nessuna copia resta in `app/z-f/`; [z]f si comporta e si misura come prima.

## Perché
`locale/piani/motore.md`, "I file e le funzioni", le righe del 068. Il prompt era più largo (anche
cornice, ciclo, impostazioni, aggiornamento): il piano l'ha diviso in 068, 078 e 081, perché non
stava in una sessione.

## Da leggere
- `locale/piani/motore.md`: "Le regole del motore" (i richiami dell'app, `UI.`), le righe del 068
  nella tabella delle funzioni, "Le liste di CLAUDE.md".
- `docs/core/DESIGN.md` per i componenti che si spostano; `docs/z-f/ARCHITETTURA.md`, tabella dei moduli.
- `app/z-f/render.cpp` righe 1–260, `menu.cpp` righe 1–100, 477–545, 743–815, `tooltip.cpp`
  (struttura e `drawTooltip`), `shell.cpp` (`notice`), `app.cpp` righe 360–395.

## Da fare
1. `/prova` sul commit prima: avvio, frame in Dettagli e in Icone, menu aperto (F12).
2. `core/app-richiami.h`: le dichiarazioni dei richiami, una riga ciascuno con chi la usa.
3. Una famiglia per volta, compilando dopo ognuna: animazioni (`core/anim.h`); primitive e barre
   (`core/draw.cpp`, con `drawBarCount` al posto di `drawBarCounts` e `appItemIcon` per le icone
   delle voci); menu (`core/menu.cpp`, con `appMenuExec`, `appMenuOpened`, i richiami della
   tendina dei profili e `shortcutFor` come richiamo); tooltip (`core/tooltip.cpp`); `Notice` e
   `noticeSet` (`core/notice.h`, `notice()` resta in [z]f); le misure di `theme.h` usate solo in
   `app/z-f/` in `app/z-f/theme.h` (`git grep` per ognuna).
4. Ogni riga spostata scrive `UI.` per i campi di `UiState`; un campo di [z]f diventa un parametro o
   un richiamo come dice la tabella del piano, mai un puntatore a funzione sul percorso del frame.
5. CLAUDE.md, "Componenti da riusare": le voci spostate nella parte della suite con il percorso
   nuovo (con il sì di Zyruel); `docs/z-f/ARCHITETTURA.md`, tabella dei moduli.

## Fuori dal compito
Frame, ciclo, cornice, F12, GPU (078); impostazioni, aggiornamento, icone (081); la tabella (069);
cambiare l'aspetto o il comportamento di un componente.

## Fatto quando
- Zero avvisi MSVC e zig; `/prova`: avvio, frame, apertura del menu come prima (i numeri), log
  pulito; menu, tendina dei profili, tooltip, avvisi e menu del launcher provati a schermo.
- `/controllo tutto` senza errori; nessuna funzione definita due volte tra `core/` e `app/z-f/`;
  `git grep -nE "\bA\." core/` vuoto.
