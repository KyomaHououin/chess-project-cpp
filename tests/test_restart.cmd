@echo off
setlocal
rem Use a new directory so the player's chess.sav is never read or replaced.
pushd "%~dp0..\build" || exit /b 1
set "WORK=restart-%RANDOM%-%RANDOM%"
mkdir "%WORK%" || exit /b 1
pushd "%WORK%" || exit /b 1
rem Saves are relative to the executable. Isolate the test from player files.
copy /y ..\chess.exe chess.exe >nul || goto failed

rem Each invocation is a separate game process. The fifth move needs the saved
rem en passant target, and both affected ranks must be correct afterwards.
rem Redirect a file so mode selection receives exactly "1" without trailing spaces.
(
    echo 1
    echo e2e4
    echo a7a6
    echo e4e5
    echo d7d5
    echo save live
    echo quit
) >input.txt
chess.exe <input.txt >first.txt
if errorlevel 1 goto failed
if not exist saves\chess_live.sav goto failed
(
    echo 1
    echo load live
    echo e5d6
    echo history
    echo quit
) >input.txt
chess.exe <input.txt >resumed.txt
if errorlevel 1 goto failed
for %%L in ("> 1. e2e4" "2. a7a6" "3. e4e5" "4. d7d5" "5. e5d6" "6 | p . . P . . . . | 6" "5 | . . . . . . . . | 5") do (
    findstr /L /X /C:%%L resumed.txt >nul || goto failed
)
echo [PASS] 28 restart and continue a named save (en passant)

rem After the same position occurs three times, a fresh process must reject e2e4.
(
    echo 1
    echo g1f3
    echo g8f6
    echo f3g1
    echo f6g8
    echo g1f3
    echo g8f6
    echo f3g1
    echo f6g8
    echo save
    echo quit
) >input.txt
chess.exe <input.txt >draw.txt
if errorlevel 1 goto failed
if not exist saves\chess.sav goto failed
(
    echo 1
    echo load
    echo e2e4
    echo history
    echo quit
) >input.txt
chess.exe <input.txt >locked.txt
if errorlevel 1 goto failed
for %%L in ("> 1. g1f3" "2. g8f6" "3. f3g1" "4. f6g8" "5. g1f3" "6. g8f6" "7. f3g1" "8. f6g8") do (
    findstr /L /X /C:%%L locked.txt >nul || goto failed
)
findstr /L /B /C:"9. " locked.txt >nul
if not "%errorlevel%"=="1" goto failed
echo [PASS] 29 restart and reject a ninth move after threefold repetition
echo 2/2 process restart tests passed.
del input.txt first.txt resumed.txt draw.txt locked.txt saves\chess_live.sav saves\chess.sav chess.exe
rmdir saves || goto failed
popd
rmdir "%WORK%"
popd
exit /b 0

:failed
echo [FAIL] Restart test. See the session logs in "%CD%"
popd
popd
exit /b 1
