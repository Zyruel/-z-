# 142 · Barra laterale del motore: il glifo nel titolo di sezione e al posto dell'icona di una voce
Stato: pronto · Dopo: — (il 141 è chiuso e committato su `dev-core`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Il motore sa disegnare un glifo del font di icone (`drawUiIcon`) a sinistra del nome di un titolo di
sezione e, in una voce, al posto dell'icona della shell; c'è il codice `IC_THIS_PC`. Senza glifo tutto
resta com'è (anche [z]t). Serve al 143, che lo usa in [z]f.

## Perché
Zyruel vuole un glifo per ogni gruppo della barra laterale di [z]f (Preferiti, Questo PC), tutti nello
stesso stile, e gli stessi glifi nella banda a barra chiusa (143). Oggi `sidebarSection` disegna solo
il nome e `SidebarRow` solo un'icona della shell (`IconEntry*`).

Deciso da Zyruel (19/12/2026): il glifo di Questo PC è **E7F4** (il monitor; c'è sia in Segoe Fluent
Icons sia in Segoe MDL2 Assets: provato disegnandolo con i due font), i Preferiti hanno `IC_STAR`
(E734, la ☆ della riga del percorso).

## Da leggere
- `docs/core/DESIGN.md` §7, "Barra laterale": titolo di sezione e voce.
- `core/sidebar.cpp`: `sidebarSection` (riga 161), `SidebarRow` (184), `sidebarRow` (200).
- `core/text.cpp`: l'enum dei codici `IC_*` (riga 88).

## Da fare
1. `core/text.cpp`: `IC_THIS_PC = 0xE7F4` nell'enum, con il commento come gli altri.
2. `sidebarSection(SidebarPen&, const wchar_t*, bool hot, bool open, uint32_t glyph = 0)`: con un
   glifo, `drawUiIcon` a `p.pad` in un riquadro largo `I.size` (la colonna delle icone delle voci,
   così i nomi dei titoli e delle voci senza rientro cominciano allo stesso x), colore del nome
   (`C_DIM`, `C_TEXT` sotto il mouse); il nome parte dopo `I.size + px(ui::GAP_M)` e la sua larghezza
   massima si accorcia di tanto.
3. `SidebarRow::glyph` (`uint32_t`, 0 = nessuno): se c'è, `sidebarRow` disegna il glifo nel posto
   dell'icona (stesso riquadro `I.size`, stesso rientro) invece di `r.icon`, colore del nome della
   voce (`C_DIM`, `C_TEXT` sulla corrente).
4. `prove/motore-minimo.cpp` (la barra laterale, da riga 462): un glifo su una delle sue tre sezioni e
   una voce con glifo, così la prova del motore passa da tutti e due i rami.
5. `docs/core/DESIGN.md` §7: titolo di sezione e voce possono avere un glifo, con le regole sopra.

## Fuori dal compito
[z]f e [z]t (il 143 usa questo in [z]f; [z]t non ha sezioni: chiamano `sidebarRow` senza glifo e non
cambiano). Niente cambi a geometria, hit test o altezze della barra.

## Fatto quando
- `cmd //c '.\build.bat motore avvio'` dalla copia `core`: MSVC e zig senza avvisi, prova d'avvio passata.
- Nella finestra della prova del motore il titolo e la voce con glifo hanno il nome allineato a quello
  delle voci senza rientro; i titoli senza glifo sono come prima: foto di `build\motore-minimo.exe`
  con `python -I -X utf8 prove/finestra-prova.py <pid> foto <file.png>` (`/prova`, "Il motore su
  `dev-core`"), anche con `--scala=1.75`.
- `/controllo` sui file cambiati senza rilievi aperti; commit su `dev-core` e push (`/zw:close`).
