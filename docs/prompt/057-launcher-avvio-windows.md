# 057 · Il launcher: l'opzione "Icona di [z]f all'avvio di Windows"
Stato: pronto · Dopo: — (il 056 è chiuso; la prova del clic vero è in `prove/solo-zyruel.md`) · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Un'opzione nel pannello delle opzioni, spenta di predefinito, tiene l'icona di [z]f a ogni accesso
a Windows; accenderla avvia subito l'icona, spegnerla la toglie. Il launcher è finito e passa da
§10 a §7 di `DESIGN.md`.

## Perché
Ultima fase del launcher (prompt 031): senza questa l'icona non c'è dopo un riavvio. È l'unico
modo di accenderla (`DESIGN.md` §10).

## Da leggere
- `docs/DESIGN.md` §10 "Il launcher"; §7 "Opzioni" (come sono fatti gli interruttori), §9 (testi).
- `docs/ARCHITETTURA.md`: il pannello delle opzioni, le impostazioni (`impostazioni.txt`,
  `saveDataAsync`), l'interruttore "[z]f al posto di Explorer" (`setDefault`, `g_defaultBusy`: il
  registro è uno, l'esito arriva alla finestra, mai sul thread dell'interfaccia).

## Da fare
1. L'interruttore "Icona di [z]f all'avvio di Windows" con la sua spiegazione impersonale, spento di
   predefinito, nel pannello delle opzioni; la scritta e la misura dalle regole delle opzioni.
2. La voce `Run` di `HKCU` con `z-f.exe --icona`, scritta e tolta su un thread, con l'esito
   come avviso (`notice()`); il percorso dell'exe è quello in uso (se [z]f si sposta, si riscrive
   all'avvio come per il resto del registro).
3. Accendere avvia `--icona` subito; spegnere manda "Chiudi" all'icona.
4. Quando il launcher è finito: la sezione "Il launcher" di §10 passa in §7 (Componenti), §10
   torna "Ora non ce n'è nessuno"; `NOVITA.md` (Novità), `README.md` ("Cosa sa fare"),
   `ARCHITETTURA.md` (tabella dei moduli).

## Cosa lascia il 056
- `z-f.exe --icona` c'è (`launcher.cpp`, `iconRun`; `ARCHITETTURA.md` "Il launcher"): mutex
  `Local\z-f-icona`, "Chiudi" con `.icona-chiudi`, `prove\icona-prova.py` per provarlo senza schermo.
- **L'aggiornamento non sa dell'icona** (provato e dedotto dal codice, `ARCHITETTURA.md`): il processo
  resta sull'exe di prima, `updCleanThread` non cancella `z-f.old.exe` finché vive, e un clic lancia
  il nuovo exe con l'icona vecchia. Proposta (non decisa, da chiedere a Zyruel): `updRestartAll`
  manda `.icona-chiudi` e avvia `--icona` col nuovo exe se l'icona c'era.
- **All'accesso a Windows** l'icona può partire prima che l'area di notifica sia pronta:
  `iconAdd` (`launcher.cpp`) oggi, se `Shell_NotifyIcon(NIM_ADD)` fallisce, scrive nel registro e il
  processo resta vivo senza icona; `TaskbarCreated` la rimette solo se arriva dopo. Con la voce
  `Run` da provare: un nuovo tentativo a tempo (durate in `theme.h`) o l'uscita. Dal controllo del 056,
  certezza "dubbio": non si sa quando Windows manda `TaskbarCreated` a chi parte dalla voce `Run`.
- L'icona è presa con `GetSystemMetrics(SM_CXSMICON)` all'avvio e non si ricrea se la scala cambia
  mentre il processo gira (`WM_SETTINGCHANGE`, `WM_DISPLAYCHANGE`): da guardare con la passata a 175%
  e un secondo schermo (`prove\solo-zyruel.md`) prima di decidere se serve.

## Fuori dal compito
**Scrivere nel registro durante la prova**: la voce `Run` la prova Zyruel (CLAUDE.md); Claude prova
il resto con una chiave di prova che non è quella vera, o lascia la prova a lui in `prove\solo-zyruel.md`.
I gruppi di preferiti (058).

## Da chiedere a Zyruel
Il testo dell'etichetta e della spiegazione, se vuole cambiarli.

## Fatto quando
- Zero avvisi MSVC; l'opzione c'è, funziona (provata da Zyruel sul registro vero) e `/controllo` sui file toccati è pulito.
- DESIGN, ARCHITETTURA, NOVITA e README aggiornati; la sezione del launcher è in §7.
