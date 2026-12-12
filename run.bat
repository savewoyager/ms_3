@echo off
chcp 65001 > nul
setlocal

set "EXE=%~dp0x64\Debug\prog.exe"
set "INTERP=%~dp0x64\Interpreter\interpreter.exe"
set "TESTS=%~dp0tests"

if not exist "%EXE%" (
    echo ERROR: Assembler executable not found!
    echo Build the Debug configuration in Visual Studio first.
    pause
    exit /b 1
)

if not exist "%INTERP%" (
    echo ERROR: Interpreter executable not found!
    echo Build the Interpreter configuration in Visual Studio first.
    pause
    exit /b 1
)

set /a PASSED=0
set /a TOTAL=7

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

call :run_interpreter_test
if errorlevel 1 goto failed
call :run_bswap_test
if errorlevel 1 goto failed
echo.
echo ==========================================
echo ALL TESTS PASSED: %PASSED%/%TOTAL%
echo ==========================================
pause
exit /b 0

:run_test
echo.
echo ------------------------------------------
echo TEST: %~1
echo ------------------------------------------

"%EXE%" "%TESTS%\%~2" "%TESTS%\output.bin" --test

if errorlevel 1 (
    echo TEST FAILED: %~1
    exit /b 1
)

set /a PASSED+=1
echo TEST PASSED: %~1
exit /b 0

:run_interpreter_test
echo.
echo ------------------------------------------
echo TEST: INTERPRETER - ARRAY COPY
echo ------------------------------------------

"%EXE%" "%TESTS%\copy.csv" "%TESTS%\copy.bin" --test
if errorlevel 1 (
    echo ASSEMBLY FAILED!
    exit /b 1
)

"%INTERP%" "%TESTS%\copy.bin" "%TESTS%\memory.xml" 100 201
if errorlevel 1 (
    echo INTERPRETER FAILED!
    exit /b 1
)

findstr /R /C:address.*100.*11 "%TESTS%\memory.xml" > nul
if errorlevel 1 goto xml_failed

findstr /R /C:address.*101.*22 "%TESTS%\memory.xml" > nul
if errorlevel 1 goto xml_failed

findstr /R /C:address.*200.*11 "%TESTS%\memory.xml" > nul
if errorlevel 1 goto xml_failed

findstr /R /C:address.*201.*22 "%TESTS%\memory.xml" > nul
if errorlevel 1 goto xml_failed

set /a PASSED+=1
echo INTERPRETER TEST PASSED!
exit /b 0

:xml_failed
echo XML MEMORY CHECK FAILED!
exit /b 1
:run_bswap_test
echo.
echo ------------------------------------------
echo TEST: BSWAP - MEMORY SWAP
echo ------------------------------------------

"%EXE%" "%TESTS%\bswap_test.csv" "%TESTS%\bswap_test.bin" --test
if errorlevel 1 (
    echo ASSEMBLY FAILED!
    exit /b 1
)

"%INTERP%" "%TESTS%\bswap_test.bin" "%TESTS%\bswap_memory.xml" 318 360
if errorlevel 1 (
    echo INTERPRETER FAILED!
    exit /b 1
)

findstr /R /C:address.*318.*222 "%TESTS%\bswap_memory.xml" > nul
if errorlevel 1 goto bswap_xml_failed

findstr /R /C:address.*360.*111 "%TESTS%\bswap_memory.xml" > nul
if errorlevel 1 goto bswap_xml_failed

set /a PASSED+=1
echo BSWAP TEST PASSED!
exit /b 0

:bswap_xml_failed
echo BSWAP XML CHECK FAILED!
exit /b 1
:failed
echo.
echo ==========================================
echo TESTS FAILED: %PASSED%/%TOTAL%
echo ==========================================
pause
exit /b 1