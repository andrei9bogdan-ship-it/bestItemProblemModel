@echo off
setlocal ENABLEDELAYEDEXPANSION
REM =============================================
REM build.bat — Interactive CMake helper (VS 2019 x64, Release only)
REM =============================================

REM --- Paths ---
set "SCRIPT_DIR=%~dp0"
set "SRC_DIR=%SCRIPT_DIR%"
set "BUILD_DIR=%SRC_DIR%build"
set "GENERATOR=Visual Studio 16 2019"
set "ARCH=-A x64"
set "CFG=Release"

REM --- Interactive menu ---
:MENU
cls
echo ============================================
echo   BestItemProblem - Build Menu (Release)
echo ============================================
echo   [1] Generate solution (CMake)
echo   [2] Build (Release)
echo   [3] Run ALL tests (Release)
echo   [4] Run TESTS with filter (Release)
echo   [5] List test names (Release)
echo   [6] Open solution in Visual Studio
echo   [7] Clean build folder
echo   [8] Exit
echo ============================================
choice /C 12345678 /N /M "Select an option: "
set "SEL=%ERRORLEVEL%"
echo.

if "%SEL%"=="1" call :GENERATE
if "%SEL%"=="2" call :BUILD
if "%SEL%"=="3" call :RUN_ALL_TESTS
if "%SEL%"=="4" call :RUN_FILTERED_TESTS
if "%SEL%"=="5" call :LIST_TESTS
if "%SEL%"=="6" call :OPEN
if "%SEL%"=="7" call :CLEAN
if "%SEL%"=="8" goto :END

echo.
pause
goto :MENU

REM ================== ACTIONS ====================

:ENSURE_BUILD_DIR
  if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
  goto :EOF

:GENERATE
  call :ENSURE_BUILD_DIR
  for %%I in ("%SRC_DIR%.") do set "SRC_DIR=%%~fI"
  echo [*] Generating Visual Studio solution with CMake...
  pushd "%BUILD_DIR%"
  cmake -S "%SRC_DIR%" -B "%BUILD_DIR%" -G "%GENERATOR%" %ARCH%
  popd
  echo [*] Generation complete.
  goto :EOF

:BUILD
  echo [*] Building configuration: %CFG%
  cmake --build "%BUILD_DIR%" --config %CFG%
  if errorlevel 1 echo [!] Build failed. & goto :EOF
  echo [*] Build successful.
  goto :EOF

:RUN_ALL_TESTS
  call :BUILD
  call :RUN_TESTS
  goto :EOF

:RUN_FILTERED_TESTS
  set "FILTER="
  set /P FILTER="Enter Catch2 filter/tag (e.g. [best] or ""Deterministic selection""): "
  call :BUILD
  call :RUN_TESTS %FILTER%
  goto :EOF

:LIST_TESTS
  call :BUILD
  set "TEST_EXE=%BUILD_DIR%\%CFG%\BestItemProblem.exe"
  if not exist "%TEST_EXE%" (
    echo [!] Test executable not found: %TEST_EXE%
    goto :EOF
  )
  "%TEST_EXE%" --list-test-names-only
  goto :EOF

:RUN_TESTS
  set "ARGS=%*"
  set "TEST_EXE=%BUILD_DIR%\%CFG%\BestItemProblem.exe"
  if not exist "%TEST_EXE%" (
    echo [!] Test executable not found: %TEST_EXE%
    goto :EOF
  )
  echo [*] Running tests: %TEST_EXE% %ARGS%
  "%TEST_EXE%" %ARGS%
  goto :EOF

:OPEN
  set "SLN="
  for %%F in ("%BUILD_DIR%\*.sln") do (
    set "SLN=%%F"
    goto :FOUND_SOLUTION
  )
:FOUND_SOLUTION
  if "%SLN%"=="" (
    echo [!] No .sln found. Run Generate first.
    goto :EOF
  )
  echo [*] Opening: %SLN%
  start "" "%SLN%"
  goto :EOF

:CLEAN
  if exist "%BUILD_DIR%" (
    echo [*] Deleting "%BUILD_DIR%"
    rmdir /S /Q "%BUILD_DIR%"
  ) else (
    echo [i] Nothing to clean.
  )
  goto :EOF

:END
  echo [i] Done.
  exit /b 0