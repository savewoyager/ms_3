echo off
chcp 65001 > nul
setlocal

set "EXE=%~dp0x64\Debug\prog.exe"
set "TESTS=%~dp0tests"
echo
if not exist "%EXE%" (
    echo ERROR: Executable not found!
    echo Build the project in Visual Studio first.
    pause
    exit /b 1
)

set /a PASSED=0
set /a TOTAL=5

call :run_test "PUSH" "push.csv"
if errorlevel 1 goto failed

call :run_test "LOAD" "load.csv"
if errorlevel 1 goto failed

call :run_test "STORE" "store.csv"
if errorlevel 1 goto failed

call :run_test "BSWAP" "bswap.csv"
if errorlevel 1 goto failed

call :run_test "FULL PROGRAM" "program.csv"
if errorlevel 1 goto failed

pause
exit /b 0

:run_test
echo.
echo ------------------------------------------
echo TEST: %~1
echo ------------------------------------------

"%EXE%" "%TESTS%\%~2" "%TESTS%\output.bin" --test
