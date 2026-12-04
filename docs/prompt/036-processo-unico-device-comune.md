# 036 · Processo unico, fase 5: un device Direct3D per tutte le finestre
Stato: pronto · Dopo: 035 · In parallelo con: —

## Obiettivo
Tutte le finestre del processo disegnano con lo stesso device, ognuna con la sua swapchain, e una
finestra in più costa poco più dei buffer della sua swapchain.

## Perché
DESIGN §10: la misura del 029 dice che un secondo device costa circa 13 MB di privata, 25 MB
sulla GPU e 10 thread; una seconda swapchain sullo stesso device solo i suoi buffer (12,5 MB sulla
GPU a 1600×1000, niente di privata) e si crea in 1–2 ms.

## Da leggere
- `docs/DESIGN.md` §10; `docs/ARCHITETTURA.md`, "Avvio, finestra e rendering" e le misure della
  memoria; `prove\device-misura.cpp`.
- `src/gfx.cpp` (`Gfx`, shader, atlanti), `src/hybrid.cpp` (WARP→GPU, `gpuRecoverThread`),
  `src/render.cpp`.

## Da fare
1. Separare in `Gfx` il device, gli shader e gli stati (del processo) dalla swapchain, dai buffer
   e dagli atlanti (della finestra; gli atlanti del testo dipendono dai DPI).
2. Il contesto immediato non è sicuro tra thread: proteggerlo (`ID3D11Multithread` o un lock
   nostro attorno al disegno) e misurare quanto aspetta una finestra quando due disegnano insieme.
3. Device perso: si ricrea una volta e tutte le finestre rifanno la loro parte.
4. Misurare memoria privata, GPU e thread con una, due e tre finestre, e il frame con due finestre
   che scorrono insieme.
5. Con la misura nuova, aggiornare la nota dell'opzione "Una finestra per ogni cartella aperta da
   fuori" (`options.cpp`, oggi "29 MB della scheda video") e DESIGN §10.

## Fuori dal compito
Profili (037).

## Fatto quando
- Zero avvisi con MSVC e zig; frame sotto 1 ms anche con due finestre che disegnano.
- Le misure con 1–3 finestre sono in ARCHITETTURA, accanto a quelle del 029.
