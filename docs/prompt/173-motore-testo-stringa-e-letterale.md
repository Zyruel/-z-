# 173 · Motore: textWidth di una stringa, e drawText di un letterale
Stato: in corso · ramo dev-core · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
`core/text.cpp` misura una `std::wstring` e disegna un testo fisso senza che chi chiama passi la
lunghezza.

## Perché
Issue 30 (D-036). Un'app fuori dalla suite ha i due adattatori nel suo codice, usati in decine di
punti; nel motore oggi `drawText(x, y, L"…", col)` non compila.

## Da leggere
`core/text.cpp`: `textWidth(const wchar_t*, int)` e le due `drawText`.

## Da fare
1. `textWidth(const std::wstring&)`, che restituisce `int` come l'altra.
2. `drawText(float x, float y, const wchar_t* s, uint32_t col, float maxX = 1e9f)`, con la lunghezza
   da `wcslen`. Deve risolversi senza ambiguità con le due che ci sono, con MSVC e zig, anche nelle
   chiamate di oggi (nessuna deve cambiare significato).
3. Usare le forme nuove dove `core/` scrive `wcslen` o `s.c_str(), (int)s.size()` solo per queste due
   chiamate (per esempio `draw.cpp`, `menu.cpp`, `stats.cpp`). Dove la lunghezza serve anche ad
   altro, o il richiamo è `drawTextMarked` o `drawTextClipped`, resta com'è.
4. Alla chiusura, chiedere a Zyruel di chiudere la Issue 30 con un commento: `/rilascio` non la vede.

## Fuori dal compito
Le altre funzioni con la coppia puntatore e lunghezza (`textLineEnd`, `drawTextMarked`). Le app.

## Fatto quando
- Nella cartella di `dev-core`, `cmd //c '.\build.bat motore avvio'`: MSVC e zig senza avvisi, frame
  a regime uguale a prima.
- Nel programma minimo i testi sono come prima (due catture con `prove/finestra-prova.py`).
