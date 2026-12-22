@echo off
setlocal
cd /d "%~dp0.." || exit /b 1
if not exist "build\chess.exe" call build.cmd build || exit /b 1
chcp 65001 >nul
where python >nul 2>&1
if errorlevel 1 (
    echo [Error] python not found. Use build\chess.exe ^< tests\demos\castling.txt instead.
    exit /b 1
)
python "%~dp0run_demo.py" %*
set "RC=%errorlevel%"
if "%~1"=="" pause
exit /b %RC%