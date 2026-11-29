# 007 · Tabelle del Markdown: scorrimento orizzontale
Stato: pronto · Dopo: — · In parallelo con: —

## Obiettivo
Una tabella del Markdown letto che non entra nel pannello neanche con le colonne alla loro parola
più lunga scorre di lato, invece di spezzare le parole.

## Perché
Scelta di Zyruel del 29/11/2026 (DESIGN.md, "Markdown letto", tabelle, "più larga del pannello"):
prima a capo, poi scorre, come su GitHub. La prima parte (griglia, celle a capo, selezione e
copia) è fatta. Oggi, quando le parole non ci stanno, le colonne larghe le spezzano: con molte
colonne in un pannello stretto si legge una lettera per riga (`md_tabelle.md` di
`prove\formattata-prova.py`, la tabella da 12 colonne).

## Da leggere
- DESIGN.md: "Markdown letto" (tabelle, scorrimento, selezione), "Barra di scorrimento", la vista
  Elenco (la barra orizzontale in fondo alla lista).
- ARCHITETTURA.md: "Markdown, tabelle (`mdTableLayout`)", "Markdown, disegno", "Markdown, selezione".
- `src/preview.cpp`: `mdTableLayout` (il caso `sMn > avail`), `drawPvMd`, `mdHit` e `mdCellHit`,
  `cellSel`, `previewWheel`, `pvSelTick`. `WM_MOUSEHWHEEL` oggi non è gestito da nessuna parte.

## Da fare
1. In `mdTableLayout`, quando `sMn > avail`: colonne alla parola più lunga (`cmn`), tabella più
   larga del pannello. Una x di scorrimento per tabella, da 0: si azzera cambiando file, resta
   (entro il nuovo massimo) a un cambio di larghezza.
2. Disegno: le righe della tabella spostate di quella x e ritagliate ai bordi del testo; la barra
   orizzontale sotto la tabella.
3. Input: rotellina orizzontale e Maiusc+rotellina sopra la tabella; trascinamento della barra; la
   rotellina normale resta verticale. Mouse e selezione (`mdCellHit`, `cellSel`) con la x spostata.
4. Misure (impaginazione, frame scorrendo di lato) e registro; DESIGN.md, ARCHITETTURA.md, NOVITA.md.

## Fuori dal compito
Lo scorrimento di lato per altro che le tabelle (i blocchi di codice vanno a capo, come oggi).

## Da chiedere a Zyruel
- La barra: sotto la tabella, sempre o solo col mouse sopra; spessa come quella verticale
  dell'anteprima (`EDGE`) o come quella di Elenco.
- La selezione trascinata oltre il bordo sinistro o destro della tabella la fa scorrere, come il
  testo in verticale, o no.
- Un segno al bordo che dica che di lato c'è altro (GitHub non ne ha).

## Fatto quando
- La tabella da 12 colonne di `md_tabelle.md` in un pannello stretto ha le parole intere e scorre
  di lato con la rotellina orizzontale, Maiusc+rotellina e la barra; le altre tabelle come prima.
- Clic, doppio e triplo clic, selezione e copia giusti anche con la tabella spostata.
- Zero avvisi con MSVC e zig; misure in ARCHITETTURA.md.
