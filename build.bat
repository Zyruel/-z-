@echo off
rem Compila un'app della suite [z] con MSVC.  Uso:
rem   build.bat <app>          (release: build\<app>.exe)
rem   build.bat <app> debug    (debug con simboli, in build\<app>.exe)
rem   build.bat <app> dev      (build di prova: build\<app>-dev.exe, con ZF_DEV)
rem   build.bat firma          (strumenti\firma.cpp: firma dei rilasci)
rem   build.bat prova prove\x.cpp [librerie e opzioni di cl]
rem                            (un programma di prova: build\x.exe)
rem   build.bat motore [avvio] (prove\motore-minimo.cpp, la prova del motore su dev-core: MSVC e
rem                            zig senza avvisi; con "avvio" anche --prova-avvio e le sue righe
rem                            del registro)
rem <app> e' il nome della cartella in app\ (z-f): si compila app\<app>\<app>.cpp, che include i
rem file di core\. Il nome e' obbligatorio: senza, l'uso ed esce.
rem Con un terzo argomento "map" (build.bat <app> dev map) il link scrive anche <exe>.map.
rem PATH, CL, LINK, INCLUDE, LIB e le variabili di Visual Studio di chi lancia non valgono, gli
rem strumenti e le cartelle di INCLUDE e LIB devono stare sotto Program Files e le intestazioni
rem generate stanno in build\gen\<app> (con -dev o -debug nei due modi, o \prova, \motore), rifatta
rem a ogni compilazione (firma non ne usa).
rem Da Bash, nella cartella del progetto:  cmd //c '.\build.bat z-f dev'
rem (con ".\": dove la cartella corrente non e' nella ricerca dei comandi, "build.bat" da solo non
rem si trova)
rem Senza espansione ritardata (anche con cmd /v:on): un "!" in un percorso resta dov'e'
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1

set "APP=%~1"
set "MODE=%~2"
rem prova e firma solo come prima parola: "build.bat <app> firma" e' un errore, non la firma
if /i "%APP%"=="prova" (
    set "MODE=prova"
    goto :findcl
)
if /i "%APP%"=="firma" (
    set "MODE=firma"
    goto :findcl
)
if /i "%APP%"=="motore" (
    set "MODE=motore"
    set "AVVIO=%~2"
    goto :findcl
)
if "%APP%"=="" goto :uso
if not exist "app\%APP%\%APP%.cpp" goto :uso
if "%MODE%"=="" set "MODE=release"
if not "%~3"=="" if /i not "%~3"=="map" goto :uso
if /i "%MODE%"=="release" goto :findcl
if /i "%MODE%"=="dev" goto :findcl
if /i "%MODE%"=="debug" goto :findcl
goto :uso

:findcl
rem L'ambiente si pulisce e gli strumenti si prendono per percorso (Issue 29): cio' che
rem entra nell'exe che si firma deve vedersi in git. E' una protezione parziale: chi gira come
rem l'utente puo' ancora cambiare l'exe dopo.
rem link cerca le librerie prima nella cartella corrente (la radice del progetto) e poi in LIB: un
rem user32.lib lasciato li' finirebbe nell'exe al posto di quello del Windows SDK
if exist "*.lib" goto :librerie
rem La cartella di Windows da quella di cmd (__APPDIR__ non si puo' sovrascrivere), non da SystemRoot
rem di chi lancia. ComSpec, la shell dei "for /f", cmd lo legge all'avvio: se non e' lui, ci si ferma.
rem Con l'espansione ritardata: un valore con virgolette e "&" non diventa un comando
for %%i in ("%__APPDIR__%..") do set "SystemRoot=%%~fi"
set "windir=%SystemRoot%"
setlocal EnableDelayedExpansion
if /i "!ComSpec!"=="!SystemRoot!\System32\cmd.exe" goto :comspecok
if /i not "!ComSpec!"=="!__APPDIR__!cmd.exe" goto :nocomspec
:comspecok
endlocal
rem Il PATH di chi lancia serve solo a zig (:motore). Si copia con un "for", non con %PATH%, che
rem eseguirebbe cio' che ci fosse scritto
set "PATH0="
for /f "tokens=1,* delims==" %%a in ('set PATH 2^>nul') do if /i "%%a"=="PATH" set "PATH0=%%b"
rem Program Files dal registro, non dalle variabili d'ambiente
set "PF="
set "PF86="
for /f "tokens=2,*" %%a in ('%SystemRoot%\System32\reg.exe query "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion" /v ProgramFilesDir /reg:64') do if /i "%%a"=="REG_SZ" set "PF=%%b"
for /f "tokens=3,*" %%a in ('%SystemRoot%\System32\reg.exe query "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion" /v "ProgramFilesDir (x86)" /reg:64') do if /i "%%a"=="REG_SZ" set "PF86=%%b"
if not defined PF goto :nopf
if not defined PF86 goto :nopf
set "ProgramFiles=%PF%"
set "ProgramFiles(x86)=%PF86%"
set "ProgramW6432=%PF%"
rem Solo il sistema, piu' la cartella di vswhere: vcvars64 lo chiama per nome e senza scrive
rem "vswhere.exe non e' riconosciuto" (innocuo, ma rumore dove si cercano gli avvisi). E la cartella
rem corrente fuori dalla ricerca dei comandi: vcvars64 chiama per nome anche reg e findstr
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;%SystemRoot%\System32\WindowsPowerShell\v1.0;%PF86%\Microsoft Visual Studio\Installer"
set "NoDefaultCurrentDirectoryInExePath=1"
rem Cio' che cl, link e rc leggono dall'ambiente: vuoto. Una variabile CD o ERRORLEVEL coprirebbe
rem quella di cmd, da cui vcvars64 ricava le sue cartelle
for %%v in (INCLUDE EXTERNAL_INCLUDE LIB LIBPATH CL _CL_ LINK _LINK_ CD ERRORLEVEL) do set "%%v="
rem Cio' che leggono gli script di vcvars64, per inizio del nome: compilatore e SDK (VC, VS,
rem Windows, UniversalCRT, UCRT, NETFX), le cartelle di .NET (Framework) e le loro interne ("__",
rem "_VC"...). Con una di queste di chi lancia cambierebbero PATH, INCLUDE o LIB
for %%p in (VC VS Windows UniversalCRT UCRT NETFX Framework ExtensionSdkDir IFCPATH TEST_ DevEnvDir CommandPromptType __ _VC _NETFX _WINSDK) do (
    for /f "delims==" %%v in ('set %%p 2^>nul') do set "%%v="
)

rem "call" serve: il percorso contiene (x86) e senza, cmd toglierebbe le virgolette al comando.
set "VSWHERE=%PF86%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :novs
for /f "usebackq tokens=*" %%i in (`call "%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH goto :nocpp
call :sotto "%VSPATH%" || goto :fail
if not exist "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" goto :nocpp
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not defined VCToolsInstallDir goto :nocpp
if not defined WindowsSdkVerBinPath goto :nosdk

rem Gli strumenti per percorso: un cl.exe nel PATH o nella cartella del progetto non conta. link non
rem si chiama da qui: cl lo prende dalla sua cartella, la stessa controllata
set "T_CL=%VCToolsInstallDir%bin\Hostx64\x64\cl.exe"
set "T_LINK=%VCToolsInstallDir%bin\Hostx64\x64\link.exe"
set "T_RC=%WindowsSdkVerBinPath%x64\rc.exe"
set "T_FXC=%WindowsSdkVerBinPath%x64\fxc.exe"
if not exist "%T_CL%" goto :nocpp
if not exist "%T_LINK%" goto :nocpp
if not exist "%T_RC%" goto :nosdk
call :sotto "%T_CL%" || goto :fail
call :sotto "%T_LINK%" || goto :fail
call :sotto "%T_RC%" || goto :fail
call :sotto "%T_FXC%" || goto :fail
call :cartelle INCLUDE || goto :fail
call :cartelle EXTERNAL_INCLUDE || goto :fail
call :cartelle LIB || goto :fail

if not exist build mkdir build
rem La cartella di cio' che la compilazione genera (shader e, per un'app, oggetto e risorse): una per
rem app e per modo (o prova, motore), cosi' "z-f dev" non toglie ne' riscrive i file della release
rem che gira nella stessa cartella
set "GEN=build\gen\%APP%"
if /i "%MODE%"=="dev" set "GEN=build\gen\%APP%-dev"
if /i "%MODE%"=="debug" set "GEN=build\gen\%APP%-debug"
rem Le opzioni dei programmi di prova, uguali per tutti (anche per il programma minimo del motore)
set "PROVA=/nologo /std:c++17 /utf-8 /EHsc /W3 /O2 /MT /DUNICODE /D_UNICODE /I%GEN% /Fo:build\ /Fe:build\"
if /i "%MODE%"=="firma" (
    "%T_CL%" /nologo /std:c++17 /utf-8 /EHsc /W3 /O2 /DUNICODE /D_UNICODE /Fo:build\ /Fe:build\firma.exe strumenti\firma.cpp || goto :fail
    echo Fatto: build\firma.exe
    exit /b 0
)

rem La cartella generata si rifa' a ogni compilazione: cio' che c'era prima non entra. E' l'unica
rem cartella di build\ tra le /I
if exist "%GEN%" rd /s /q "%GEN%"
if exist "%GEN%" goto :nogen
mkdir "%GEN%" || goto :fail
rem build_zig.bat prende da qui la cartella dell'ultima compilazione
> "build\gen\%APP%.ultima" echo %GEN%
rem Shader precompilati: avvio piu' rapido. Senza fxc si compilano a runtime. Con fxc, SHADERS dice a
rem core\base.h che ci devono essere: se un'altra compilazione li toglie nel frattempo, e' un errore e
rem non un exe senza
set "SHADERS="
if not exist "%T_FXC%" goto :nofxc
"%T_FXC%" /nologo /T vs_4_0 /E vs /O3 /Fh %GEN%\shader_vs.h /Vn g_vs core\shader.hlsl >nul || goto :fail
"%T_FXC%" /nologo /T ps_4_0 /E ps /O3 /Fh %GEN%\shader_ps.h /Vn g_ps core\shader.hlsl >nul || goto :fail
set "SHADERS=/DZF_SHADERS_FXC"
goto :compile
:nofxc
echo [avviso] fxc non trovato: gli shader saranno compilati all'avvio.

:compile
if /i "%MODE%"=="prova" goto :prova
rem Il programma minimo non ha risorse: va a :motore con gli shader di build\gen\motore
if /i "%MODE%"=="motore" goto :motore
rem Risorse dell'exe (l'icona): rc e' nel Windows SDK, come fxc, ma non e' facoltativo: senza, la
rem compilazione si ferma (l'exe resterebbe senza icona)
"%T_RC%" /nologo /fo %GEN%\%APP%.res app\%APP%\%APP%.rc || goto :fail
rem shell32 e ole32 si caricano solo al primo uso (icone, menu, appunti), winhttp e bcrypt al primo
rem controllo degli aggiornamenti: avvio piu' leggero. d3d11.dll (e con lei dxgi.dll) si carica alla
rem prima finestra: il processo con la sola icona (--icona) non le carica mai
set "DELAY=delayimp.lib /DELAYLOAD:shell32.dll /DELAYLOAD:ole32.dll /DELAYLOAD:winhttp.dll /DELAYLOAD:bcrypt.dll /DELAYLOAD:d3d11.dll"
rem La build di prova (dev) e' quella di rilascio con ZF_DEV, che non si aggiorna da sola, scritta
rem in <app>-dev.exe: si compila anche mentre Zyruel usa <app>.exe
set "OUT=build\%APP%.exe"
set "DEV="
if /i "%MODE%"=="dev" set "OUT=build\%APP%-dev.exe"
if /i "%MODE%"=="dev" set "DEV=/DZF_DEV"
set "COMMON=/nologo /std:c++17 /utf-8 /EHsc /W3 /DUNICODE /D_UNICODE %SHADERS% /I%GEN% /Fo:%GEN%\ /Fe:%OUT%"
set "MAPF="
if /i "%~3"=="map" set "MAPF=/MAP:%OUT:~0,-4%.map"
if /i "%MODE%"=="debug" (
    "%T_CL%" %COMMON% /Od /Zi /MTd /Fd:build\ app\%APP%\%APP%.cpp %GEN%\%APP%.res /link /SUBSYSTEM:WINDOWS /DEBUG /INCREMENTAL:NO %DELAY% %MAPF% || goto :fail
) else (
    "%T_CL%" %COMMON% %DEV% /O2 /Oi /GS- /Gy /MT /DNDEBUG app\%APP%\%APP%.cpp %GEN%\%APP%.res /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF %DELAY% %MAPF% || goto :fail
)
echo.
echo Fatto: %OUT%  [%MODE%]
exit /b 0

:prova
rem Gli argomenti dopo "prova": il sorgente e cio' che gli serve (librerie, /Icore...). Oggetti ed
rem exe vanno in build\ (escluso da git), con le stesse opzioni per tutti i programmi di prova
set "ARGS=%*"
call set "ARGS=%%ARGS:*prova=%%"
rem "if not defined": un confronto fra virgolette si rompe con un argomento fra virgolette e spazi
if not defined ARGS (
    echo Uso: build.bat prova prove\x.cpp [librerie e opzioni di cl]
    exit /b 1
)
"%T_CL%" %PROVA% %SHADERS% %ARGS% || goto :fail
echo.
echo Fatto: programma di prova in build\
exit /b 0

:motore
rem Su dev-core le app possono non compilare: il motore si prova con il programma minimo, che
rem include solo core\. Zero avvisi con tutti e due i compilatori; l'uscita di cl si tiene per
rem cercarli (cl non cambia l'esito per un avviso)
set "ERR=0"
set "OUTM=build\motore-msvc.txt"
echo MSVC
"%T_CL%" %PROVA% %SHADERS% prove\motore-minimo.cpp /link /SUBSYSTEM:WINDOWS > "%OUTM%" 2>&1 || set "ERR=1"
type "%OUTM%"
findstr /c:": warning " "%OUTM%" >nul && set "ERR=1"
del /q "%OUTM%" 2>nul
echo zig
rem zig sta fuori dal PATH del sistema: gli si ridanno il PATH di prima, solo qui
setlocal EnableDelayedExpansion
set "PATH=!PATH0!"
setlocal DisableDelayedExpansion
rem where per percorso: con il PATH di chi lancia un where.exe qualsiasi farebbe saltare zig
"%SystemRoot%\System32\where.exe" zig >nul 2>nul
if %errorlevel%==0 (
    rem "call" raddoppia i "^" di un percorso intero: la cartella e' gia' quella corrente
    call .\build_zig.bat motore || set "ERR=1"
) else (
    echo [avviso] zig non trovato: controllati solo gli avvisi di MSVC. winget install zig.zig
)
endlocal & endlocal & set "ERR=%ERR%"
if not "%ERR%"=="0" (
    echo.
    echo Motore: avvisi o errori, sopra.
    exit /b 1
)
echo.
echo Motore: zero avvisi. build\motore-minimo.exe
if /i not "%AVVIO%"=="avvio" exit /b 0
rem La prova apre una finestra per qualche secondo e si chiude da sola (PROBE_FRAME_WAIT al piu'):
rem le misure sono le ultime righe "prova avvio" del registro
start "" /wait build\motore-minimo.exe --prova-avvio
set "ESITO=%errorlevel%"
powershell -NoProfile -Command "Select-String -Path build\z-motore-minimo-log.txt -Pattern 'prova avvio' | Select-Object -Last 2 | ForEach-Object { $_.Line }"
rem Un programma che cade lascia nel registro le righe di una prova vecchia: non e' riuscita
if not "%ESITO%"=="0" (
    echo La prova d'avvio e' fallita ^(uscita %ESITO%^).
    exit /b 1
)
exit /b 0

:uso
echo Uso: build.bat ^<app^> [dev^|debug [map]]  ^|  build.bat firma  ^|  build.bat prova prove\x.cpp [...]  ^|  build.bat motore [avvio]
echo      ^<app^> e' una cartella di app\ con ^<app^>.cpp:
for /d %%d in (app\*) do if exist "%%d\%%~nxd.cpp" echo        %%~nxd
exit /b 1

:novs
echo Visual Studio non trovato.
echo Installa "Build Tools per Visual Studio 2022" con "Sviluppo di applicazioni desktop con C++",
echo oppure usa build_zig.bat.
exit /b 1

:nocpp
echo Visual Studio c'e', ma senza il compilatore C++ (cl.exe).
echo Apri "Visual Studio Installer" ^> Modifica ^> spunta "Sviluppo di applicazioni desktop con C++".
echo In alternativa: build_zig.bat.
for /f "usebackq tokens=*" %%i in (`call "%VSWHERE%" -products * -property displayName`) do echo   trovato: %%i
exit /b 1

:librerie
echo Nella cartella del progetto ci sono librerie ^(*.lib^): il link le prenderebbe al posto di quelle
echo del Windows SDK. Spostale o cancellale:
dir /b /a "*.lib"
goto :fail

:nopf
echo Cartella Program Files non trovata nel registro.
goto :fail

:nosdk
echo Windows SDK non trovato ^(rc.exe^): in "Visual Studio Installer" aggiungi un SDK di Windows.
goto :fail

:nogen
echo %GEN% non si puo' svuotare ^(un file aperto?^): chiudi chi la usa e riprova.
goto :fail

:nocomspec
echo COMSPEC non e' il cmd di Windows ^("!ComSpec!"^): la build non parte.
goto :fail

:fail
echo.
echo Compilazione fallita.
exit /b 1

rem call :sotto "percorso": esce con 1, e lo dice, se non sta sotto Program Files. %~f1 scioglie i
rem ".." prima del confronto, e si legge prima dell'espansione ritardata, che toglierebbe i "!";
rem l'espansione ritardata tiene le parentesi di "(x86)" fuori dai blocchi
:sotto
setlocal
set "P=%~f1"
setlocal EnableDelayedExpansion
for %%r in ("%PF%" "%PF86%") do (
    set "T=!P:*%%~r\=!"
    if /i "%%~r\!T!"=="!P!" exit /b 0
)
echo.
echo Fuori da Program Files: !P!
echo Visual Studio e il Windows SDK vanno installati sotto Program Files.
exit /b 1

rem call :cartelle NOME: ogni cartella della variabile sotto Program Files (vuota: niente). Senza
rem espansione ritardata, che toglierebbe i "!"
:cartelle
setlocal
set "L="
for /f "tokens=1,* delims==" %%a in ('set %~1 2^>nul') do if /i "%%a"=="%~1" set "L=%%b"
if not defined L exit /b 0
for %%d in ("%L:;=" "%") do if not "%%~d"=="" call :sotto "%%~d" || exit /b 1
exit /b 0
