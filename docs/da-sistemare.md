# Piccole cose da sistemare

Dettagli trovati lavorando, che non meritano una sessione propria: si sistemano quando si tocca
quel codice, o tutti insieme in un momento tranquillo. Quando una voce è fatta si toglie da qui
(la storia resta in git). Le idee nuove sono in `idee.md`, le prove a mano in
`prove\da-verificare.md`, i debiti tecnici più grandi in `CLAUDE.md`.

- [ ] **Il ritaglio costa circa 9 MB di memoria GPU condivisa** (`gfx.cpp`, misurato il 29/11 nel
  prompt 006 con `prove\memoria.ps1` su finestre nuove di z-f-dev): 8,0 MB con un testo semplice
  nell'anteprima, 16,4–17,1 con un Markdown letto (anche da 10 KB) o con l'anteprima di una
  cartella, le due cose che usano `clipBegin`/`clipEnd`. Deduzione (da verificare): ogni ritaglio
  svuota la coda con `flushQuads`, che rimappa il buffer dei vertici (16 384 quadrati, 2,4 MB) con
  `D3D11_MAP_WRITE_DISCARD`; con la GPU ancora al lavoro il driver ne dà una copia nuova, e ne
  tiene più d'una. Proposta: dopo il primo `Map` del frame mappare con
  `D3D11_MAP_WRITE_NO_OVERWRITE` e continuare dopo i quadrati già scritti (`DrawIndexed` con il
  vertice di partenza), con `DISCARD` solo a inizio frame o col buffer pieno. Da misurare prima e
  dopo con lo stesso metodo.
- [ ] **Doppio clic sulla metà destra dell'ultima lettera di una parola nel testo semplice**
  (`preview.cpp`, `previewTextDblClk`). Deduzione dal codice (non provato a schermo): `pvTextHit`
  dà il confine più vicino, quindi oltre la metà dell'ultima lettera l'offset è quello dello spazio
  dopo, e `pvSelectWord` prende gli spazi invece della parola. Nel Markdown letto (prompt 006) il
  doppio clic usa il carattere sotto il mouse (`mdHit` con `under`); lo stesso si può fare con
  `pvScanHit`.

- [ ] **Menu completo di Windows aperto da tastiera che non si chiude** (`shell.cpp`, visto il
  29/11 in z-f-dev durante le prove della fase 0). Dopo una quindicina di aperture con Maiusc+F10
  e chiusure con Esc, mandate dal controllo dello schermo, l'ultimo menu è rimasto a schermo: Esc
  e un clic sulla barra laterale non lo chiudevano, le frecce si muovevano nel menu. Il thread
  dell'interfaccia rispondeva, ma `taskkill` senza `/F` non ha chiuso la finestra (WM_CLOSE dentro
  il ciclo modale del menu?). Nel registro ogni menu aperto da tastiera è un "messaggio lento
  0x0105" lungo quanto è rimasto aperto: il ciclo modale gira dentro WM_SYSKEYUP. Da riprovare a
  mano; se si ripete, catturare le pile con `prove\uscita-prova.cpp`. Succede anche col menu
  nostro: il 29/11 Maiusc+F10 sul testo dell'anteprima ha dato un "messaggio lento 0x0105" di
  1 068 ms, fino all'Esc. Deduzione (da verificare): il rilascio di F10 arriva a `DefWindowProc`,
  che entra nella modalità menu della finestra (`SC_KEYMENU`) e ci resta fino a Esc; se è così,
  basta non passare a `DefWindowProc` il WM_SYSKEYUP di F10 quando ha già aperto un menu.
- [ ] **zig non nel PATH della sessione** (29/11, prompt 002): `build_zig.bat` dice "zig non
  trovato", mentre il 001 lo aveva installato (0.17.1). Da capire se la finestra di Claude non
  vede il PATH nuovo; la build con zig resta comunque ferma su `pvImage` (sotto). Nel 004 (stesso
  giorno, sessione nuova) zig c'era e si è fermato lì, su `IWICBitmapSourceTransform`.
- [ ] **Compilazione incrociata da Linux** (skill `/prova`). Con zig 0.14 e 0.17 da `pip install
  ziglang` non compila: le intestazioni mingw non dichiarano `IWICBitmapSourceTransform`
  (`preview.cpp`, la decodifica JPEG ridotta), e escono avvisi che con zig sul PC non escono
  (`-Wcast-function-type-mismatch` su `GetProcAddress`, `-Wmissing-field-initializers`,
  `float s` inutilizzato in `render.cpp`). Da decidere: fissare nella skill la versione di zig che
  va, o dichiarare l'interfaccia in `base.h` quando manca (novembre 2026). Il 29/11 lo stesso
  errore anche sul PC, con zig 0.17.1 da `winget install zig.zig` e `build_zig.bat`: oggi nessuna
  build con zig compila, quindi "zero avvisi con zig" non si può verificare. Nessun altro avviso
  in quella prova.

- [ ] **Atlante delle miniature con lista e anteprima in Icone a misure diverse** (`thumbs.cpp`).
  I posti sono grandi quanto il riquadro più grande in uso (calano solo quando quello scende alla
  metà o meno): a 175% l'anteprima in Icone grandi ha riquadri di 448 px, quindi nell'atlante
  stanno 81 miniature; con la lista in Icone piccole a tutto schermo se ne vedono di più, e quelle
  oltre restano vuote. Con una lista sola l'atlante segue lo zoom (provato: da 100 a 20% a tutto
  schermo, tutte le miniature). Da provare a 175% con le due liste; se serve, un atlante per misura
  o righe dell'atlante per misura. Dalla 1.0.0-beta.7 l'anteprima aperta in Icone conta anche
  mentre mostra un file (così le miniature della lista non lampeggiano scorrendo tra cartelle e
  file): il limite vale anche allora. Provato il 28/11 a 100% (riquadri di 256 px, 256 posti):
  lista in Icone a 20% con circa 220 miniature visibili e anteprima in Icone grandi, tutte piene
  anche scorrendo. A 175% resta da provare (`prove\da-verificare.md`): lì i posti sono 81, ma
  anche le miniature visibili sono circa un terzo.

- [ ] **Dialoghi Apri e Salva con z-f-dev e [z]f aperti insieme** (`filedlg.cpp`). Dal 28/11 la
  build di prova ha un suo nome (`ZF_ID`), quindi anche la sua "ultima finestra di [z]f" per i
  dialoghi: se entrambe hanno l'opzione accesa (z-f-dev la ha di base, con le impostazioni
  predefinite), un dialogo può ricevere due salti verso cartelle diverse. Prima saltavano tutte e
  due verso la stessa. Da decidere se la build di prova deve partire con `dialoghi=0`.
