@echo off
rem Alternativa senza Visual Studio: zig come compilatore C++ (winget install zig.zig)
rem Scrive la build di prova (z-f-dev.exe), non z-f.exe: quella è la build MSVC, con shell32 e ole32
rem a caricamento ritardato, che zig non fa. Gli shader precompilati da build.bat (build\shader_*.h)
rem si usano se ci sono; altrimenti si compilano all'avvio. src\z-f.rc (l'icona) lo compila zig stesso
rem (dalla 0.12).
rem Uso:  build_zig.bat                        build\z-f-dev.exe, con ZF_DEV
rem       build_zig.bat <file.exe> [senza-dev]  un'uscita a scelta (lo scratchpad, per non
rem                                             sostituire l'exe MSVC da misurare), con o senza ZF_DEV
rem       build_zig.bat verifica                le due varianti (con e senza ZF_DEV) solo compilate,
rem                                             senza exe: dice gli avvisi ed esce con 1 se ce ne sono
rem Gli avvisi sono quelli della skill /prova (-Wall -Wextra): zero, come con MSVC.
rem -Wno-missing-field-initializers perché il codice inizializza le strutture solo in parte apposta
rem ({ L"Shift+F10", M_MORE } in kShortcuts). La verifica compila con -O0: gli avvisi di clang
rem vengono dall'analisi del codice, non dall'ottimizzazione, e così costa meno della metà.
setlocal
cd /d "%~dp0"
where zig >nul 2>nul
if not %errorlevel%==0 (
    echo zig non trovato. Installalo con:  winget install zig.zig
    exit /b 1
)
if not exist build mkdir build
set "OPZ=-target x86_64-windows-gnu -std=c++17 -municode -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-date-time -DUNICODE -D_UNICODE -Ibuild"
set "LIBS=-Wl,--subsystem,windows -luser32 -lgdi32 -ld3d11 -lshell32 -lole32 -luuid -ladvapi32 -lwinhttp -lbcrypt"
if /i "%~1"=="verifica" goto :verifica
if /i "%~1"=="senza-dev" goto :uso

set "OUT=%~1"
if "%OUT%"=="" set "OUT=build\z-f-dev.exe"
rem build\z-f.exe e' la build MSVC che Zyruel usa: zig non la riscrive mai
if /i "%~nx1"=="z-f.exe" goto :uso
set "DEV=-DZF_DEV"
if /i "%~2"=="senza-dev" set "DEV="
rem senza ZF_DEV col nome della build di prova: prove\dev.bat la avvierebbe sui dati veri
if /i "%~2"=="senza-dev" if /i "%~nx1"=="z-f-dev.exe" goto :uso
zig c++ %OPZ% -O2 %DEV% src\z-f.cpp src\z-f.rc -o "%OUT%" %LIBS% || exit /b 1
echo Fatto: %OUT%
exit /b 0

:verifica
set "TMPV=%TEMP%\z-f-verifica-%RANDOM%"
set "ERR=0"
echo con ZF_DEV
zig c++ %OPZ% -O0 -DZF_DEV -c src\z-f.cpp -o "%TMPV%-dev.obj" 2> "%TMPV%-dev.txt" || set "ERR=1"
type "%TMPV%-dev.txt"
echo senza ZF_DEV
zig c++ %OPZ% -O0 -c src\z-f.cpp -o "%TMPV%.obj" 2> "%TMPV%.txt" || set "ERR=1"
type "%TMPV%.txt"
findstr /c:"warning:" "%TMPV%-dev.txt" "%TMPV%.txt" >nul && set "ERR=1"
del /q "%TMPV%-dev.obj" "%TMPV%.obj" "%TMPV%-dev.txt" "%TMPV%.txt" 2>nul
if "%ERR%"=="1" (
    echo Verifica: avvisi o errori, sopra.
    exit /b 1
)
echo Verifica: zero avvisi, con e senza ZF_DEV.
exit /b 0

:uso
echo uso: build_zig.bat ^| build_zig.bat ^<file.exe^> [senza-dev] ^| build_zig.bat verifica
echo      (mai z-f.exe: e' la build MSVC; senza-dev mai su z-f-dev.exe; un percorso relativo
echo      vale dalla cartella del progetto)
exit /b 1
