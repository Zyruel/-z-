# 096 · Il hook lascia scrivere sotto HKCU\Software\z-t-prova
Stato: pronto · Dopo: — · In parallelo con: 097 · Esecuzione: Sonnet, sforzo alto · Ramo: `dev`, nella cartella principale

## Obiettivo
`.claude/hooks/regole.sh` lascia passare le scritture nel registro (`reg add/delete`,
`New-Item`/`Remove-Item`/`Set-ItemProperty` su `HKCU:`) solo quando ogni chiave del comando sta
sotto `HKCU\Software\z-t-prova` e non risale con `..`; tutto il resto resta bloccato.

## Perché
D-025 (Zyruel, 12/12/2026). Le prove di [z]t con `--avvio-prova=<chiave>` creano e tolgono lì le
loro chiavi finte; con il blocco di oggi nel 076 la misura di accendi/spegni non si è fatta e la
chiave di prova si è dovuta togliere una sottochiave alla volta.

## Da leggere
- `.claude/hooks/regole.sh`, la parte "Registro" e le prove (`--prova`).

## Da fare
1. Nelle prove: bloccati `reg add HKCU\Software\z-t-prova\..\Microsoft\x`, un comando con due chiavi
   di cui una fuori (`reg add HKCU\Software\z-t-prova /f; reg add HKCU\Software\x /f`), le forme
   con `HKEY_CURRENT_USER\` e `Registry::`; ammessi `reg add`/`reg delete` sotto
   `HKCU\Software\z-t-prova\…` e `Remove-Item -Path "HKCU:\Software\z-t-prova" -Recurse`.
2. Il controllo: si estraggono tutte le chiavi del comando; se una non comincia con
   `HKCU\Software\z-t-prova` (o contiene `..`) il comando è bloccato. Il messaggio dice l'eccezione.
3. La riga in `CLAUDE.md` di [z]f (`.claude/rules/z-f.md`, "Non scrivere nel registro") e
   `/prova` dicono l'eccezione.

## Fatto quando
`bash .claude/hooks/regole.sh --prova` dà zero sbagliate, con i casi nuovi.
