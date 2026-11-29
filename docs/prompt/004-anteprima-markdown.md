# 004 · Anteprima del Markdown formattato
Stato: bozza · Dopo: 002 · In parallelo con: 003

## Obiettivo
Nell'anteprima un file .md (e .markdown) si legge formattato: titoli, grassetto e corsivo, elenchi, citazioni, blocchi di codice, link colorati; con lo stesso interruttore di 002 (spento = il testo di oggi).

## Perché
Terza fase delle anteprime formattate (vedi 002), la più impegnativa: il testo non è più monospazio e va a capo con larghezze diverse, e servono font in più.

## Da leggere
DESIGN.md (tipografia, anteprima); ARCHITETTURA.md, "Testo" (atlante dei glifi, `text.cpp`) e "Tooltip e anteprima", con "Testo formattato" (i tokenizer del JSON e dell'XML scrivono con `PvSynOut`; le estensioni in tabelle accanto a `kTextExt`). I file finti: `prove\formattata-prova.py`, da allargare ai Markdown; `prove\formattata-tokenizer.py` prova un tokenizer senza schermo.

## Da fare
1. Aspetto in DESIGN.md prima del codice (misure dei titoli, rientri, fondo del codice), da far confermare a Zyruel.
2. Sul thread: i blocchi (titoli, paragrafi, elenchi, citazioni, codice) e gli stili in linea, come intervalli.
3. Font in più (grassetto, corsivo, 1–2 misure di titolo): creati al primo .md e liberati quando l'anteprima passa ad altro. Misurare GDI e quanto spesso si svuota l'atlante (1024×1024, condiviso) con titoli grandi.
4. A capo con il font proporzionale, riusando quello che c'è in `text.cpp`.

## Fuori dal compito
Tabelle e immagini (si propongono dopo, con il costo); HTML dentro il Markdown (resta testo).

## Da chiedere a Zyruel
L'aspetto (passo 1); se le tabelle servono subito.

## Fatto quando
Misurati e scritti in ARCHITETTURA: exe prima e dopo, `decodeMs`, frame, memoria, oggetti GDI con un .md aperto e dopo (tornano come prima), svuotamenti dell'atlante. Zero avvisi con MSVC, `/controllo` sui file cambiati.
