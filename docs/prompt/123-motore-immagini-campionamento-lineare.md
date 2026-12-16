# 123 · Motore: le immagini dell'app con il campionamento lineare
Stato: pronto · Dopo: 120 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Un'app può campionare le texture d'immagine (anteprima, miniature) in modo lineare, così
un'immagine disegnata più piccola o più grande di come è decodificata non si sgrana; glifi e icone
restano per punti; [z]f e [z]t restano uguali a schermo.

## Perché
Issue 22 (D-026). `core/gfx.cpp` crea un solo sampler `MIN_MAG_MIP_POINT` e `core/shader.hlsl` lo usa
per tutte le texture (`s0`). Per glifi e icone a 1:1 è giusto; un'app che disegna le immagini di un
documento più piccole di come le decodifica vede sparire o spezzarsi le linee sottili. Dopo il 120:
tutti e due toccano `core/loop.cpp`.

## Da leggere
`core/gfx.cpp` (sampler, `kShaderSrc`: `SamplerState s` a riga 102), `core/shader.hlsl` (`t`, `ti`,
`tp`, `tt`, `tq` e gli spostamenti di `uv.x`), `core/loop.cpp` (`PSSetSamplers`), `core/hybrid.cpp`
(WARP, la grafica a CPU).

## Da fare
1. Un secondo sampler `MIN_MAG_MIP_LINEAR`, bordi `CLAMP`, in `s1`; `PSSetSamplers` li lega tutti e due.
2. Shader e `kShaderSrc` (da tenere uguali) scelgono per texture: `tp`, `tt`, `tq` con `s1` solo se
   l'app lo chiede (costante in `id.h`, `ZF_IMG_LINEAR`, spenta se non definita), glifo e icone sempre `s0`.
3. Misura su GPU e su WARP del costo del frame con immagini grandi, prima e dopo (principio 2).
4. A 1:1 con le coordinate sui centri dei pixel lineare e punti devono dare gli stessi pixel.

## Fuori dal compito
Le mipmap (per riduzioni forti): una proposta a parte, se serve.

## Da chiedere a Zyruel
Miniature e anteprima di [z]f: a 1:1 non cambiano, ridotte diventano più morbide. Restano per
punti (scelta qui: `ZF_IMG_LINEAR` spenta in [z]f e [z]t) o si guardano a schermo e si accende.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi; frame del programma minimo uguale a prima.
- Con `ZF_IMG_LINEAR` un'immagine a righe sottili ridotta non ha linee spezzate; senza, due catture
  di [z]f (glifi, icone, miniature) sono identiche a prima.
