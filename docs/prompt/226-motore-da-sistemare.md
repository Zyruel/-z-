# 226 · Motore: le tre voci da sistemare di aggiornamento e menu a comparsa
Stato: pronto · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo medio · Ramo: `dev-core`, in `-z-\.claude\worktrees\core`

## Obiettivo
Le tre voci del motore in `docs/z-f/da-sistemare.md` sono corrette o hanno il motivo scritto per restare.

## Perché
Dopo la 1.0.0-beta.19 le voci aperte erano più di 15 (`/rilascio` §2): si raccolgono per area.

## Da leggere
`docs/z-f/da-sistemare.md`, "Da correggere": "Il consenso dell'aggiornamento senza la finestra che l'ha chiesto",
"Menu del launcher: l'icona di un preferito-file solo online" e "`--prova-icone-menu` non vede se il posto resta
vuoto". `core/update.cpp` (`updAdminStart`, `updOrphan`), `core/popup.cpp` (`popupItemIcon`),
`app/z-f/launcher.cpp` (`launcherFavsRead`), `prove/motore-minimo.cpp`.

## Da fare
1. Con `/zw:fix`: prima il caso che fallisce, poi la correzione, per l'icona dei file solo online e per la prova
   del posto vuoto.
2. Il consenso dell'aggiornamento: se serve un meccanismo nuovo, scriverlo come scelta per Zyruel, senza codice.

## Fuori dal compito
Il codice delle app oltre a ciò che serve al campo nuovo di `PopupItem` (quello di [z]f si adatta su `dev-zf`).

## Fatto quando
`build.bat motore` senza avvisi, prove del motore passate, voci tolte o aggiornate.
