# 176 · build.bat: strumenti per percorso assoluto e ambiente pulito
Stato: in corso · ramo dev-core · Dopo: — · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
`build.bat` compila con `cl`, `link`, `rc` e `fxc` presi per percorso assoluto sotto Program Files,
con un ambiente pulito: il PATH, `CL`/`LINK`/`INCLUDE`/`LIB` e i file lasciati in `build\` non
cambiano l'exe.

## Perché
Issue 29 (D-036). Oggi `:findcl` usa il `cl` che trova con `where`, chiama gli strumenti per nome e
compila con `/Ibuild`, cartella ignorata da git: ciò che entra così nell'exe che si firma non si
vede in nessun diff. Protezione parziale: chi gira come l'utente può ancora cambiare l'exe dopo.

## Da leggere
`build.bat` intero; `build_zig.bat` (la riga `OPZ`, con `-Ibuild`); `prove/confronto.sh` (copia
`build/shader_*.h`); `prove/aggiornamento-cartella.py` (chiama `build.bat` con `/Ibuild`).

## Da fare
1. Program Files dal registro (`HKLM\…\CurrentVersion`, `ProgramFilesDir` e `ProgramFilesDir (x86)`)
   letto con `%SystemRoot%\System32\reg.exe`, non dalle variabili d'ambiente.
2. Prima di `vcvars64`: PATH del solo sistema più la cartella dell'Installer (per `vswhere`), vuote
   `INCLUDE`, `EXTERNAL_INCLUDE`, `LIB`, `LIBPATH`, `CL`, `_CL_`, `LINK`, `_LINK_`,
   `VCToolsInstallDir`, `WindowsSdkVerBinPath`, `VSCMD_*`, `__VSCMD_*`. Niente `where cl`.
3. `cl` e `link` da `%VCToolsInstallDir%bin\Hostx64\x64\`, `rc` e `fxc` da
   `%WindowsSdkVerBinPath%x64\`, in variabili usate in ogni riga (app, `firma`, `prova`, `motore`).
   Ognuno, e ogni cartella di `INCLUDE` e `LIB`, sotto Program Files, o la compilazione si ferma e
   lo dice.
4. **Zig sta fuori dal PATH di sistema:** il ramo `motore` lo cerca con `where zig`. Tenere il PATH
   di prima e rimetterlo solo per `build_zig.bat`, se no il controllo di zig salta in silenzio.
5. Le intestazioni generate in `build\gen\`, vuotata a ogni compilazione, e `/Ibuild\gen` al posto
   di `/Ibuild`; aggiornare i tre file di "Da leggere" che ci contano.
6. Alla chiusura, chiedere a Zyruel di chiudere la Issue 29 con un commento: `/rilascio` non la vede.

## Fuori dal compito
La sicurezza della compilazione con zig. La firma e `/rilascio`.

## Deciso da Zyruel (21/12/2026)
Il controllo «sotto Program Files» ferma ogni compilazione: un ambiente solo, ciò che si prova è
compilato come ciò che si firma.

## Fatto quando
- `cmd //c '.\build.bat z-f'`, `z-f dev`, `firma` e `motore avvio` senza avvisi (zig compreso, con
  la sua riga nell'uscita); exe di dimensione uguale a prima; [z]f ha gli shader precompilati.
- Con un `cl.exe` finto in testa al PATH, con `set CL=/FIfinto.h` e con un `windows.h` finto in
  `build\`, la compilazione non li usa.
