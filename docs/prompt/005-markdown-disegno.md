# 005 · Markdown letto: caratteri, impaginazione e disegno
Stato: in corso · ramo claude/project-thread-bm5lwf · Dopo: — · In parallelo con: —

## Obiettivo
Un `.md` nell'anteprima (con "Anteprima formattata" accesa) si vede come in DESIGN.md, "Markdown letto": titoli, stili, elenchi, citazioni, codice, linee; scorre con la rotellina e la barra di scorrimento. La selezione no (è il 006).

## Perché
Seconda parte del vecchio prompt 004, diviso in tre il 29/11/2026. Il tokenizer `pvMd` c'è già e scrive `PvRes::md` (blocchi) e `PvRes::mdRuns` (pezzi visibili con lo stile); oggi un `.md` si vede ancora come testo semplice.

## Da leggere
DESIGN.md §4 (seconda eccezione) e §7 "Markdown letto" (tutto l'aspetto, deciso con Zyruel); ARCHITETTURA.md, "Testo formattato", la parte *Markdown (`pvMd`)*; `text.cpp` (atlante, `FM`, `monoEnsure`, `glyphRaster`); in `preview.cpp` `MdBlock`, `MdRun`, `drawPvText` e `pvEachRow` (come si disegna il testo di oggi).

## Da fare
1. `theme.h`: `MD_H1` (1,5), `MD_H2` (1,25), `MD_INDENT` (24), `C_CODE` (scuro come `C_BAR`, chiaro `#F5F5F5`).
2. Caratteri in `text.cpp`, come `FM`: Semibold, corsivo, Semibold corsivo, titolo 1 e 2 (Semibold), nel carattere dell'interfaccia; ognuno creato al primo uso e liberato quando l'anteprima passa ad altro. **Attenzione:** `glyphRasterImpl` mette ogni glifo nell'atlante alto `F.bh`, la riga più alta dei caratteri in uso: con il titolo 1 tutti i glifi diventerebbero più alti e l'atlante (1024×1024, condiviso) si riempirebbe prima. Va rasterizzato con l'altezza del suo carattere.
3. Impaginazione sul thread UI: righe visive con altezze diverse, a capo sulle parole con il carattere di ogni pezzo (`MS_SOFT` come spazio, `MS_HARD` a capo), rientri di elenchi e citazioni, codice nel carattere dell'anteprima. Si rifà quando cambia la larghezza: misurare quanto costa sul file da 252 KB e, se serve, farla solo per i blocchi in vista.
4. Disegno (`drawPvMd`, al posto di `drawPvText` quando `md` non è vuoto) e scorrimento in pixel; la barra misura i pixel. Mouse e tastiera della selezione spenti sul Markdown (niente `pvTextHit` col monospazio).

## Fuori dal compito
Selezione e copia (006); tabelle, immagini, clic sui link (in `idee.md`).

## Da chiedere a Zyruel
Niente di nuovo: l'aspetto è deciso. Se qualcosa a schermo non torna con DESIGN, prima di cambiarlo.

## Fatto quando
`prove\formattata-prova.py` → `md_tutto.md` a schermo come DESIGN (screenshot), nei due temi e al 175%; misurati frame scorrendo il file da 252 KB, tempo dell'impaginazione, oggetti GDI con un `.md` aperto e dopo (tornano come prima), svuotamenti dell'atlante (F12). Zero avvisi con MSVC, `/controllo` sui file cambiati.
