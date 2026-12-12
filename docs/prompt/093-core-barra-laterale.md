# 093 · Il motore: la barra laterale generica
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
`core/` ha la barra laterale: la superficie con il bordo, il titolo di sezione, la riga (icona, nome,
testo a destra, fondo del cursore e della voce corrente) e la barra d'uso; `motore-minimo` la prova.
[z]f e [z]t la adottano nei loro rami (094, 095).

## Perché
Il 074 chiedeva a [z]t "la barra laterale di `core/`", ma `core/` non ne ha una: l'unica è quella di
[z]f (`app/z-f/sidebar.cpp`, 1512 righe). Il piano del motore dice di estrarla quando serve a [z]t
(`locale/piani/motore.md`, regola 4) e una modifica al motore nasce su `dev-core` (D-023). Sblocca 094 e 095.

## Da leggere
- `app/z-f/sidebar.cpp`: `drawSidebar` (righe 1107–1236: superficie, `section`, `item`, barra d'uso
  alle 1164–1174), `sideHit` (826), `sideMaxScroll` (809); i campi `side*` di `app/z-f/app.h` (325–375,
  449) e le misure `SIDE_*` di `app/z-f/theme.h` (13–20);
- `docs/z-f/DESIGN.md` e `docs/z-f/ARCHITETTURA.md`, "Barra laterale"; `docs/core/DESIGN.md`;
- il 090 come modello (`fbd58f5`): `core/`, `prove/motore-minimo.cpp` e i documenti che toccò.

## Da fare
1. Separare in `drawSidebar` ciò che è del motore da ciò che è di [z]f. Del motore: la superficie e il
   bordo (`EDGE_SIDE`, larghezza e limiti), lo scorrimento, il titolo di sezione con la freccia, la
   riga con il fondo del cursore e della voce corrente (la pillola `PILL_W`), il testo a destra e la
   barra d'uso (estremità arrotondate, `C_ERR` oltre il 90%). Di [z]f restano preferiti, cestino e
   "Togli?", glifo di rete e anello di apertura, le icone delle voci, `sideHolds`.
2. Il componente in `core/` (disegno, hit test, hover con dissolvenza), lo stato in `UI` come la conferma
   sul posto, nessun nome di app; le misure `SIDE_*` passano a `core/theme.h`.
3. `motore-minimo` lo usa: `build.bat motore avvio`, MSVC e zig senza avvisi.
4. Documenti: `docs/core/DESIGN.md` (le regole della barra), `docs/z-f/ARCHITETTURA.md` (dov'è),
   `docs/z-f/idee.md` e `prove/da-verificare.md` come il 090; su `dev`, nella cartella principale,
   "Componenti da riusare del motore" di `CLAUDE.md` (commit "Coda: …").

## Fuori dal compito
Le app: [z]f adotta il componente nel 094 e [z]t nel 095, ognuna sul suo ramo dopo `git merge dev-core`.
L'aspetto della barra di [z]f non cambia. Preferiti, unità, rete e le loro letture sui thread restano in [z]f.

## Deciso da Zyruel (2026-12-12)
- **Al motore passano disegno e stato:** superficie, titolo, riga, barra d'uso, e anche larghezza
  scelta con il bordo trascinabile, scorrimento, hover con dissolvenza (in [z]f oggi `sideVisible`,
  `sideWidth`, `sideScroll`, `sideHover`, `sideFade` in `App`). Motivo, proposto da Claude e non
  ancora confermato: una cosa in un posto solo, e [z]t (095) li riceve già fatti.
  Non scelta: solo il disegno, con lo stato riscritto da ogni app.
- **La barra di [z]t si ridimensiona e si nasconde (▯) come quella di [z]f:** larghezza (in
  `impostazioni.txt`) e nascondere sono del motore. Motivo, proposto da Claude e non ancora
  confermato: il DESIGN di [z]t dice che la barra laterale si usa come in [z]f.
  Non scelta: una barra fissa, `SIDE_W` e sempre visibile.

## Fatto quando
Zero avvisi con MSVC e zig; `motore-minimo` parte e prova il componente (riga con testo a destra e
barra d'uso, titolo, hover, bordo); nessun nome di app in `core/`; `docs/core/DESIGN.md` e
`ARCHITETTURA` dicono dove sta; `CLAUDE.md` lo nomina.
