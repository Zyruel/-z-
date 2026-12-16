# 126 · Motore: l'avviso a comparsa che non prende il fuoco
Stato: bozza · Dopo: 125 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
Il motore apre una finestra a comparsa di tipo avviso: non prende mai il fuoco né la tastiera, sta
in un angolo dell'area di lavoro, si chiude da sola e resta aperta col mouse sopra.

## Perché
Issue 21, seconda metà (D-026). Un'app fuori dalla suite ha un popup di avvisi in basso a destra
(`WS_EX_NOACTIVATE`: un clic non lo attiva, chi scrive altrove continua a scrivere). È un elemento
nuovo per la suite: nessuna app di [z] lo usa, [z]f e [z]t avvisano con `notice()` dentro la
finestra. È **bozza** finché Zyruel non dice sì all'elemento (DESIGN comune §7, principio 6: non
interrompe, ma compare fuori dalla finestra).

## Da leggere
Il 125 e `core/popup.cpp` che nasce lì; `core/notice.h`; `docs/core/DESIGN.md` §7 e §5 (movimento).

## Da fare
1. Tipo **avviso** di `core/popup.cpp`: `WS_EX_NOACTIVATE`, nessuna cattura né tastiera; angolo
   dell'area di lavoro dello schermo principale; cresce verso l'alto con più avvisi.
2. Chiusura dopo un tempo dell'app, fermo col mouse sopra; il contenuto lo disegna l'app
   (`appDrawWindow`, con il tipo della finestra).
3. A finestra principale nascosta funziona (grafica come nel 125).
4. DESIGN comune §7, e prova nel programma minimo: compare senza togliere il fuoco alla finestra
   attiva, sparisce da sola.

## Fuori dal compito
Usarlo in [z]f o [z]t.

## Da chiedere a Zyruel
- Se l'elemento entra nel DESIGN comune (sì di Zyruel prima di cominciare).
- Angolo, durata e se il clic lo chiude.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi.
- Il programma minimo mostra l'avviso in basso a destra senza togliere il fuoco, e sparisce da solo.
