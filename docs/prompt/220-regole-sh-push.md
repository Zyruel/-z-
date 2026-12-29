# 220 · `regole.sh`: il `-F` di `git commit` non è un push forzato, e `locale` si può pushare
Stato: pronto · Dopo: — · In parallelo con: 219 · Esecuzione: Sonnet, sforzo alto · Ramo: dev, nella cartella principale

## Obiettivo
L'hook ferma i push su `main` e i push forzati di questo repository, e nient'altro di ciò che oggi ferma per errore.

## Perché
Revisione della 1.0.0-beta.18. Provato il 29/12: `git push origin dev` seguito su un'altra riga da `git commit -F x`
è fermato come push forzato; `git -C locale push origin main` è fermato, `git -C locale push` passa. `locale`
(repository privato, ramo `main`) è rimasto 32 commit avanti.

## Da fare
1. In `.claude/hooks/regole.sh` le due regole del push (`pusha su main`, `forza il push`, circa righe 194–197) usano
   `N='[^;&|]*'`, che nel JSON passa oltre il `\n` tra due comandi: «resto dello stesso comando» si deve fermare anche
   lì. `N` è usato anche da altre regole: si controlla ognuna.
2. Il push di `main` è permesso solo quando il comando è `git -C <percorso che finisce in locale> push …`; il push
   forzato resta fermato anche lì.
3. Prima i casi nuovi nell'elenco di `--prova` (le due righe del `-F`, `locale` con e senza `origin main`, un `-C` che
   somiglia a `locale` senza esserlo), che falliscono; poi la correzione.

Prove: `bash .claude/hooks/regole.sh --prova`. I casi contengono testi che l'hook ferma: si scrivono nel file con Edit,
non in un comando.

## Fuori dal compito
Nessun push automatico di `locale`: si decide quando lo si chiede.

## Fatto quando
`--prova` passa con 0 sbagliate, casi nuovi compresi. Se la sessione è figlia e non può scrivere in `.claude/`, il
resoconto porta testo vecchio e nuovo.
