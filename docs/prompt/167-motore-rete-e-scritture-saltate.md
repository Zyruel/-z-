# 167 · Motore: un solo elenco dei codici di rete e la riga di `saveFailLog` azzerata anche da una scrittura saltata
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
`fileGet` (`core/update.cpp`) e `netDown` (`app/z-f/listing.cpp`) usano lo stesso elenco di codici di rete, che sta in `core/`; e `saveFailLog` (`core/settings.cpp`) azzera la riga di un nome anche quando la scrittura è saltata.

## Perché
Due voci di `docs/z-f/da-sistemare.md` che il 165 (copia di `dev-zf`) non poteva correggere perché il codice è del motore: «`fileGet` ripete i codici di rete di `netDown`…» (revisione del 151) e «`saveFailLog`: una scrittura saltata non azzera la riga» (150). Vanno su `dev-core` e le app le prendono con `git merge dev-core`.

## Da leggere
`core/update.cpp` (`fileGet`, `UPD_NET_SLOW_MS` in `theme.h`), `app/z-f/listing.cpp` (`netDown`, i suoi chiamanti), `core/settings.cpp` (`saveFailLog`, `saveFailClear`, `saveThread`: il `if (!write) continue;`), la voce di ARCHITETTURA sugli esiti delle scritture.

## Da fare
1. Un elenco unico in `core/` (una funzione `netErrorCode(DWORD)`, o simile, in `core/base.h` o nel modulo di rete già esistente; il nome si sceglie guardando dove sta `slowPath`) con `ERROR_NETWORK_UNREACHABLE`, `ERROR_HOST_UNREACHABLE`, `ERROR_SEM_TIMEOUT`, `ERROR_NETNAME_DELETED`, `ERROR_NO_NETWORK`, `ERROR_CONNECTION_UNAVAIL`. `ERROR_BAD_NETPATH` e `ERROR_BAD_NET_NAME` sono ambigui (un nome sbagliato dà lo stesso codice di un server spento): in `fileGet` contano solo se la risposta ha superato `UPD_NET_SLOW_MS`, in `netDown` come ora. Il codice che li distingue resta dove serve, ma i codici non ambigui sono scritti una volta.
2. `netDown` (l'app) chiama quella funzione; `fileGet` la usa per dire «non risponde» invece di «non si legge (codice N)».
3. `saveFailLog`: azzerare la riga di un nome anche per una scrittura saltata (`write` a `false` in `saveThread`: chiamare `saveFailClear` prima di `continue`), poi aggiornare la frase di ARCHITETTURA («torna dopo una scrittura riuscita»).
4. Prova: una prova in `prove/` che non richiede la rete (la funzione dei codici su un elenco, `saveFailLog` su una sequenza fallita · saltata · fallita con lo stesso codice: due righe). Compilare con `prove/motore-minimo.cpp` (`build.bat motore avvio`): MSVC e zig senza avvisi.
5. Togliere le due voci da `da-sistemare.md` quando le app hanno unito `dev-core` (la sessione che unisce).

## Fuori dal compito
La «cartella vuota» di «Vai a» su un percorso di rete (ha solo la diagnostica nel registro, `app/z-f/listing.cpp`); `tableSlotNearest` (altra voce di `da-sistemare.md`, anch'essa del motore, ma una scelta a parte).

## Da chiedere a Zyruel
Niente: la soglia `UPD_NET_SLOW_MS` resta com'è. Se serve cambiarla per le reti con risoluzione lenta, è una proposta da scrivere, non da fare qui.

## Fatto quando
Un solo elenco di codici di rete nel motore, usato da `fileGet` e `netDown`; la seconda fallita con lo stesso codice di una scrittura saltata dà la sua riga; la prova passa; zero avvisi con MSVC e zig.
