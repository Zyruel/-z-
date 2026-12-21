# 160 · Il confronto in una finestra sua: la colonna centrale di glifi
Stato: in corso · ramo dev-zf · Dopo: 159 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Nella finestra del confronto lo stato di ogni riga è un glifo colorato in una colonna sola tra i due lati, con la
sua intestazione per ordine, gruppi e filtro; i due lati non hanno più la colonna Stato né la parola «manca».

## Perché
DESIGN §10, «Il confronto in una finestra sua» (Zyruel, 21/12/2026): la colonna Stato ripetuta nei due lati
dice una cosa sola, e un glifo colorato si legge a colpo d'occhio. Parte dal 159 committato (la finestra c'è).

## Da leggere
DESIGN §10 (i glifi e i colori), §7 «Stato e tinta», «Righe allineate»; DESIGN comune §2 (`C_CMP_DIFF`,
`C_CMP_ONLY`, `C_FAINT`) e §7 (intestazione della tabella); ARCHITETTURA, «Confronto di due riquadri collegati»
(«La colonna», «La tinta»). Codice: `COL_STATE` (25 usi in `columns.cpp`, `compare.cpp`, `listing.cpp`,
`listmouse.cpp`, `menu.cpp`, `options.cpp`, `render.cpp`), `colWanted`, `cmpMenuFilter`, `cmpFixAll`, `drawItemBg`,
`core/table-cols.cpp` (`tableHeadDraw`), il bordo tra i riquadri (`panes.cpp`).

## Da fare
1. Prima del codice, verificare che ≠ (U+2260), ◂ (U+25C2), ▸ (U+25B8) e ⋯ (U+22EF) ci siano nel font del testo
   o in quello delle icone (`drawUiIcon`); se uno manca, proporre a Zyruel un glifo `IC_*` del font di icone.
2. La colonna centrale sta tra i due lati della finestra del confronto, al posto del bordo tra i riquadri; se il
   bordo resta trascinabile (e come, con la colonna in mezzo) si propone a Zyruel dopo aver letto `panes.cpp`, e si
   scrive nel DESIGN. Una riga per riga unita, alla
   stessa altezza dei lati: nessun glifo per *uguale*; ≠ in `C_CMP_DIFF` per *diverso* e *con differenze*; ◂ / ▸ in
   `C_CMP_ONLY` dove la voce c'è solo a sinistra / a destra; ⋯ e ? in `C_FAINT` per *in calcolo* e *non verificata*.
   La tinta delle righe resta.
3. L'intestazione della colonna centrale, senza titolo: freccia dell'ordine e imbuto come le altre (`tableHeadDraw`);
   clic ordina, imbuto filtra (`cmpMenuFilter`), destro apre i gruppi. Tooltip con lo stato per parola (`tipRow`).
4. `COL_STATE` non si mostra più nei lati (`colWanted`); la riga vuota non scrive «manca».
5. La larghezza in `theme.h`: foto a 100%, 175% e 200% (`prove\riferimento.py`, `prove\dev.bat --scala=1.75`),
   proposte a Zyruel.
6. Compilare `cmd //c '.\build.bat z-f dev'` e zig, zero avvisi; provare con `prove\finestra-prova.py` (`/prova` §8).

## Fuori dal compito
"Confronta con…", Alt+C e la pulizia del menu delle schede (161).

## Da chiedere a Zyruel
La larghezza della colonna (passo 5), un glifo che manca nel font (passo 1).

## Fatto quando
Le foto della finestra del confronto mostrano i glifi nei colori giusti e nessuna colonna Stato nei lati; ordine,
filtro «solo differenze» e gruppi per stato funzionano dall'intestazione centrale; zero avvisi con MSVC e zig;
DESIGN §7/§10, ARCHITETTURA e NOVITA aggiornati; `/controllo` sui file cambiati, ogni rilievo corretto o scritto.
