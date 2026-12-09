# 051 · Rilascio 1.0.0-beta.13: finestre, GPU e icone
Stato: pronto · Dopo: 050 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Ogni finestra del processo unico libera le sue risorse, ritorna alla GPU da sola, non blocca il
thread UI per ricreare il device e non si segna "in riavvio" per niente.

## Perché
Revisione e `/controllo cambiati` del rilascio 1.0.0-beta.13 (9/12/2026, punti 8, 9, 10, 12, 13,
16, 17). Zyruel ha scelto: tutto prima di pubblicare.

## Da leggere
ARCHITETTURA "Avvio, finestra e rendering", "Attese sul thread UI, le sole eccezioni", "Regole
comuni del codice" (CtxLock); `src/hybrid.cpp`, `winRun` in `src/main.cpp`.

## Da fare
1. `winRun` (`main.cpp:443-447`): la finestra che ripiega su un suo WARP imposta `A.ownWarp`,
   azzera `A.gpuRegainTries` e arma il timer 4 (`GPU_REGAIN`), come `gpuRecovered`.
2. `appIconSet` (`chrome.cpp:44`): le due icone `thread_local` si distruggono alla chiusura della
   finestra (`appIconRelease` da `winStateFree`, dopo la distruzione della finestra).
3. `restartBegin` (`update.cpp:507`): `g_restartAll` a 1 solo quando una finestra si riavvia
   davvero, dopo il ritorno anticipato; controllare che la finestra che sta partendo (il motivo del
   commento) si chiuda ancora.
4. Dopo una perdita della GPU (`hybrid.cpp`, `gpuRecovered` e i tentativi del timer 4): il WARP si
   crea su un thread e si consegna con `PostMessage`, come `gpuRecoverThread`. Misurare prima
   quanto blocca oggi (ZF_GPU_PERSA in z-f-dev); se il thread non si può, l'attesa misurata va
   tra le eccezioni di ARCHITETTURA, chiedendo a Zyruel.
5. `onIconResults` (`icons.cpp:282-288`): `CtxLock` una volta per lotto, non per icona, e l'attesa
   misurata con `hitchLog` e in F12.
6. `kProbeFrameWait` (`main.cpp:503`) in `theme.h` accanto a `kProbeIconWait`.
7. Blocco `ZF_GPU_PERSA` (`render.cpp:1109`): `lostDone` per primo e la variabile letta una volta,
   fuori dalla misura di Present.

## Fatto quando
Con più finestre: aperte e chiuse 20 volte, gli handle USER del processo non crescono (Gestione
attività); ZF_GPU_PERSA: le finestre tornano alla GPU, nessun "messaggio lento" nel registro;
zero avvisi MSVC; `/controllo` sui file toccati; commit su `dev`.
