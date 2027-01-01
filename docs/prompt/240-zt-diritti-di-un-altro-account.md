# 240 · [z]t: con i diritti presi da un altro account, i dati restano di chi usa il PC
Stato: pronto · Dopo: 239 · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-zt`, in `-z-\.claude\worktrees\z-t`

## Obiettivo
Quando i diritti arrivano con la password di un altro account amministratore, [z]t si riapre davvero e mostra e cambia
le app di avvio di chi sta usando il PC, non dell'amministratore.

## Perché
Analisi di [z]t (`locale/piani/analisi-zt.md`, S10 e A7). Un account senza diritti chiede i diritti, l'amministratore
mette la sua password, e «Registro dell'utente» diventa quello dell'amministratore senza dirlo.

## Da leggere
L'analisi, S10 e A7. DESIGN di [z]t §5 («Diritti») e §7 (App di avvio). `app/z-t/run.cpp`, `main.cpp` (`otherInstance`,
il riavvio con i diritti), la parte delle app in pacchetto.

## Da fare
1. **Regola decisa** (Zyruel, 01/01/2027): le voci sono di chi sta usando il PC. Motivo: sono quelle che chi guarda si
   aspetta. Scartata: lasciare quelle dell'amministratore con il nome dell'account accanto.
2. Prima del codice la tabella dei casi in chat: stesso account o un altro, per ogni cosa «dell'utente»: registro,
   cartella Esecuzione automatica, `StartupApproved`, app in pacchetto, attività, impostazioni di [z]t, «Apri percorso» e
   «Apri le impostazioni di avvio»; più utenti collegati; utente non riconosciuto.
3. Chi usa il PC lo decide una funzione sola, da una fonte che Windows dà (non un nome passato sulla riga di comando). Se
   non si riesce a saperlo le voci dell'utente non si mostrano e si dice: mai quelle di un altro.
   Registro, `StartupApproved`, cartella e stato delle app in pacchetto prendono già l'utente da `RunUser` (`run.cpp`).
   Non ancora: i pacchetti installati (`GetPackagesByPackageFamily` risponde solo per l'account di [z]t; una strada da
   verificare è il registro dell'utente, che ha la cartella di ogni pacchetto), i nomi presi dalle risorse, le variabili
   nei comandi e `shellDesktopOpen`.
4. A7: il [z]t nuovo non aspetta il vecchio senza poterlo sapere; se non parte, il vecchio resta aperto.
5. Ogni caso provato prima del commit, anche che fallisce senza la correzione, sulle chiavi finte; `/controllo` e
   `/code-review` sul diff non committato; un commit per causa, già corretto.

## Fuori dal compito
Creare account sul PC di Zyruel: la prova con un secondo account vero, se serve, si scrive in `prove/solo-zyruel.md`.
Un difetto che sta in `core/` si riferisce.

## Fatto quando
Tabella dei casi provata (o il motivo), suite passate, DESIGN e ARCHITETTURA aggiornati, push.
