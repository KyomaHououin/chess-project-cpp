@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist build mkdir build
if not exist build exit /b 1

rem The final build must use the team's sources, even if old demo files exist.
set "FLAGS=-std=c++11 -Wall -Wextra -pedantic -O2 -static -Iinclude"
set "CORE=src\board.cpp src\pieces.cpp src\rules.cpp src\game.cpp src\save.cpp src\console.cpp"
echo [Rules] src\rules.cpp
echo [Build] build\chess.exe
g++ %FLAGS% %CORE% src\main.cpp -o build\chess.exe
if not "%errorlevel%"=="0" exit /b 1
if /i "%~1"=="run" goto play

rem Both the default and test commands rebuild the game for the restart checks.
echo [Build] build\test_chess.exe
g++ %FLAGS% %CORE% tests\test_main.cpp -o build\test_chess.exe
if not "%errorlevel%"=="0" exit /b 1
build\test_chess.exe
if not "%errorlevel%"=="0" exit /b 1
call tests\test_restart.cmd
if not "%errorlevel%"=="0" exit /b 1
echo [OK] All test groups passed.
exit /b 0

:play
build\chess.exe
exit /b %errorlevel%
