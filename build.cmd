@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1

rem Keep the original default: build the game and run all tests.
set "MODE=%~1"
if not defined MODE set "MODE=test"
if not "%~2"=="" goto usage
if /i "%MODE%"=="build" goto compile
if /i "%MODE%"=="run" goto compile
if /i "%MODE%"=="test" goto compile

:usage
echo Usage: build.cmd [build^|run^|test] 1>&2
exit /b 2

:compile
where.exe g++.exe >nul 2>&1 || (
    echo [Error] g++ not found. Add the MinGW-w64 bin directory to PATH. 1>&2
    exit /b 1
)
if not exist "build\" mkdir "build"
if not exist "build\" exit /b 1

rem The game and test suite share the same sources but have separate main functions.
set "FLAGS=-std=c++11 -Wall -Wextra -pedantic -O2 -static -Iinclude"
set "CORE=src\board.cpp src\pieces.cpp src\rules.cpp src\game.cpp src\save.cpp src\console.cpp src\cpu.cpp"
echo [Build] build\chess.exe
g++.exe %FLAGS% %CORE% src\main.cpp -o build\chess.exe || exit /b 1
if /i "%MODE%"=="build" exit /b 0
if /i "%MODE%"=="run" goto play

echo [Build] build\test_chess.exe
g++.exe %FLAGS% %CORE% tests\test_main.cpp -o build\test_chess.exe || exit /b 1
build\test_chess.exe || exit /b 1
call tests\test_restart.cmd || exit /b 1
echo [OK] All test groups passed.
exit /b 0

:play
build\chess.exe
exit /b %errorlevel%
