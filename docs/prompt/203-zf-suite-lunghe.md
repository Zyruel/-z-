# 203 · [z]f: le due suite lunghe durano meno

Stato: pronto · Dopo: 202 (cambia la stessa prova) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: `dev-zf`, in `-z-\.claude\worktrees\z-f`

## Obiettivo
`filtro-casella-prova.py` e `destinazione-vaia-prova.py` durano molto meno con gli stessi casi, si sa dove va il
loro tempo, e anche la seconda ha `--caso`.

## Perché
Il 25/12/2026 duravano circa 12 minuti l'una (189 e 71 casi), e le attese sulle prove erano 7,1 ore contro 3,1
di risposte del modello. Zyruel: «fai entrambe», la regola D-038 (`CLAUDE.md`, "Provare") e questo prompt. Il
segnale «ho finito di disegnare» di `locale/idee.md` si doveva riprendere se la prova restava lunga: è il caso.

## Da leggere
`prove/filtro-casella-prova.py`: la classe `Finestra` (`apri`, `aspetta_letti`, `lontano`, `vedi`, `resta`) e
`--caso` in `main`. `cattura` e `cattura_ferma` in `prove/finestra-prova.py`.

## Da fare
`git merge dev` all'inizio. Comandi, dopo `cmd //c '.\build.bat z-f dev'`:
`python -I -X utf8 prove/filtro-casella-prova.py --finti` e, tra `bash prove/dati-dev.sh salva` e `rimetti`,
`python -I -X utf8 prove/destinazione-vaia-prova.py`.

1. **Misura, prima di toccare.** Un lancio intero di ciascuna, con `time.sleep` sostituito per la misura da uno
   che somma per chiamante: pause scritte nei casi, `resta` (450 ms fissi a foto), `vedi`, `lontano` (doppio
   clic), `aspetta_letti`, avvio della finestra (`apri`, almeno 2 s), comandi esterni. Totale per tipo e per blocco
   in `locale/piani/203-tempi-prove.md`.
   Due voci si vedono già dal codice (analisi del 26/12: stime dal sorgente, non misure):
   - `arrivate()` in `destinazione-vaia-prova.py` aspetta `LINK * LENTO / 1000 + 2` = 11 s a ogni chiamata, circa
     53 volte in un giro (circa 9,7 minuti). `ZF_LNK_LENTO` si legge nella finestra ma si imposta prima di aprirla:
     dove un caso guarda solo lo stato finale (per esempio `confronta`) la finestra si apre senza rallentamento, o
     quei casi si raggruppano in una finestra così. Caso per caso: se il caso conta sull'arrivo a rilento, resta.
   - `filtro-casella-prova.py --finti` apre la finestra circa 107 volte (`strada` e `non_apre` le più), con almeno
     2,1 s fissi in `Finestra.apri`: circa 3,7 minuti.
2. **Taglia dalla voce più grande, nello script.** Si aspetta una condizione (registro dei finti, file sul disco,
   zona che cambia) invece di una pausa fissa. `resta` serve a vedere che niente cambia: non si accorcia a occhio.
3. **Il segnale, solo se serve.** Se il punto 2 non dimezza il tempo (soglia proposta da Claude) e il grosso è
   aspettare che la finestra abbia letto e disegnato: l'app della sola build di prova dice quando ha finito di
   disegnare. Tocca il motore: nasce in `dev-core` (copia `core`, si prova con `build.bat motore avvio`), poi si
   unisce in `dev-zf`. In [z]t lo unirà il suo ramo. In [z]f di rilascio non cambia niente.
4. **`--caso` in `destinazione-vaia-prova.py`**, come nella prima: solo i blocchi con un caso che contiene il
   testo, ogni blocco riparte da uno stato noto, riepilogo «N casi su M».
5. Zero avvisi (anche `cmd //c '.\build_zig.bat z-f verifica'` se cambia il codice), `/controllo` su ciò che hai
   toccato, la riga delle due prove in `/prova`.

## Fuori dal prompt
Togliere o indebolire casi; lanciare le suite in parallelo (se la misura dice che conviene, scrivilo in
`locale/idee.md`); le altre suite; il comportamento di [z]f.

## Da chiedere
Niente: un caso che conta su una pausa senza una condizione da aspettare tiene la pausa, e lo si scrive.

## Fatto quando
- Tempo totale prima e dopo, per tipo di attesa, di entrambe le suite.
- Stesso numero di casi, 3 lanci interi di fila senza falliti (l'instabilità nota va detta).
- Un caso solo di `destinazione-vaia` con `--caso` sta sotto il minuto.
- Tre casi di blocchi diversi falliscono ancora rompendo di proposito il codice (copia temporanea, non
  committata): la prova più veloce non passa a torto.
- Zero avvisi; `python -I -X utf8 .claude/skills/controllo/documenti.py HEAD` a zero.
