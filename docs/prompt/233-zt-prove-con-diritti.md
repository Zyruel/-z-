# 233 · [z]t: lo strumento di prova con i diritti, e le 12 prove che lo aspettano
Stato: in corso · Dopo: 232 · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Le prove di [z]t con i diritti di amministratore le fa uno script: Zyruel risponde solo alle richieste di Windows.

## Perché
Erano segnate «solo Zyruel», ma 12 su 30 vogliono solo i diritti. Zyruel ha scelto di farle fare a Claude prima della
0.1.0-beta.1.

## Da leggere
`prove/da-verificare.md`, «[z]t: le prove con i diritti». `app/z-t/devguard.cpp`, `app/z-t/servizi.cpp` (`svcAct`,
`svcStopOne`, `svcActRun`), `app/z-t/azioni.cpp` (`elevateRun`). `prove/zt-blocco-prova.py`, `prove/processo-prova.cpp`,
`prove/rete.ps1` (come si chiede il «Sì» e si rimette il PC com'era).

## Da fare
1. Prima verificare la premessa: uno script avviato con i diritti manda messaggi e tasti a uno `z-t-dev` con i diritti, e
   basta un «Sì» per avviarlo. Se non regge, fermarsi e dirlo a Zyruel. Le prove di «Riavvia come amministratore» aprono
   la richiesta vera: un «Sì» e un «No» in più, tutti nello stesso momento.
2. Servizi finti: `processo-prova.exe` fa anche da servizio (nome fisso `z-t-prova-…`; uno normale, uno da cui un altro
   dipende, uno disabilitato). Lo script li crea e li toglie sempre, anche se si interrompe.
3. `devServiceOk` accetta un servizio solo se il nome è di prova **e** il suo eseguibile, chiesto a Windows sull'handle, è
   `processo-prova.exe` della cartella di z-t-dev. In ogni altro caso no, come adesso. Prima il caso che lo rifiuta.
4. Le 12 prove. `csrss.exe` solo con `z-t-dev.exe`, un solo Canc, e solo dopo aver visto che il blocco di prova rifiuta
   un processo non di prova anche con i diritti; mai un secondo Canc, mai con `z-t.exe`.
5. Lo script si ferma da sé quando ha finito: niente attività pianificate né altri modi permanenti di avere i diritti.

## Fuori dal compito
I servizi veri e le app di avvio vere, `HKLM` compreso. `z-t.exe`. Il motore (`core/`).

## Da chiedere a Zyruel
Di essere al PC per rispondere alle richieste di Windows, dicendogli prima quante sono, che cosa premere e quale
programma nominano.

## Fatto quando
Zero avvisi; le 12 voci tolte da `da-verificare.md`, o rimaste con il motivo; un difetto corretto o scritto in
`da-sistemare.md`; nessun servizio `z-t-prova-…` rimasto (`sc query`); `/prova` dice come si usa lo script.
