@echo off
setlocal
set "BUILD_JOBS=4"
:parse
if "%~1"=="" goto parsed
if /i "%~1"=="--help" goto help
if /i "%~1"=="-h" goto help
if /i "%~1"=="--jobs" goto jobs
if /i "%~1"=="-j" goto jobs
rem Accept the previous positional count for compatibility.
if not "%~2"=="" goto invalid
set "BUILD_JOBS=%~1"
shift
goto parsed
:jobs
if "%~2"=="" goto invalid
set "BUILD_JOBS=%~2"
shift
shift
goto parse
:parsed
echo(%BUILD_JOBS%| findstr /r /x "[1-9][0-9]*" >nul
if errorlevel 1 goto invalid
echo Parallel build jobs: %BUILD_JOBS%
if not defined LSCMM_PYTHON set "LSCMM_PYTHON=python"
rem Use the user's selected Python; never create or force-modify a system environment.
"%LSCMM_PYTHON%" -c "import sys; assert sys.version_info >= (3,10), 'Python 3.10 or newer is required'"
if errorlevel 1 exit /b 1
for %%T in (cmake ninja g++) do (
  where %%T >nul 2>&1
  if errorlevel 1 (
    echo Missing build tool: %%T. Install it and add it to PATH.
    exit /b 1
  )
)
"%LSCMM_PYTHON%" -m pip install -e "%~dp0python"
if errorlevel 1 (
  echo Dependency installation failed. Select a writable Python with LSCMM_PYTHON.
  exit /b 1
)
call "%~dp0scripts\build.bat" %BUILD_JOBS%
if errorlevel 1 exit /b 1
call "%~dp0lscmm.bat" --help
exit /b %errorlevel%
:invalid
echo Invalid arguments. Use setup.bat --help.
exit /b 2
:help
echo Usage: setup.bat [--jobs NUMBER]
echo.
echo --jobs, -j NUMBER  Maximum parallel C++ build tasks. Default: 4.
echo --help, -h        Show this help without installing or building.
echo Example: setup.bat --jobs 4
echo Uses existing Python 3.10+. Optional interpreter: LSCMM_PYTHON.
exit /b 0
