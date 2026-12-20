@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist build mkdir build
where g++ >nul 2>&1
if errorlevel 1 if exist "C:\mingw64\bin\g++.exe" set "PATH=C:\mingw64\bin;%PATH%"
echo Building chess-gui.exe ...
g++ -std=c++11 -Wall -Wextra -pedantic -O2 -static -Iinclude -DCHESS_GUI src\main.cpp src\gui.cpp src\board.cpp src\pieces.cpp src\rules.cpp src\game.cpp src\save.cpp src\cpu.cpp -mwindows -lgdiplus -lgdi32 -o build\chess-gui.exe
if errorlevel 1 (
    echo Build failed. Check your MinGW-w64 installation.
    pause
    exit /b 1
)
if /i "%~1"=="compile" exit /b 0
start "" "build\chess-gui.exe"
