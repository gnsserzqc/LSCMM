@echo off
setlocal
rem CMake, Ninja and MinGW-w64 must be on PATH.
set "ROOT=%~dp0.."
where cmake >nul 2>&1 || exit /b 1
where ninja >nul 2>&1 || exit /b 1
where g++ >nul 2>&1 || exit /b 1
set "COMPILER="
for /f "delims=" %%C in ('where g++') do if not defined COMPILER set "COMPILER=%%C"
for %%C in ("%COMPILER%") do set "COMPILER_DIR=%%~dpC"
set "JOBS=%~1"
if not defined JOBS set "JOBS=4"
cmake -S "%ROOT%" -B "%ROOT%\build\windows" -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
cmake --build "%ROOT%\build\windows" --parallel %JOBS%
if errorlevel 1 exit /b 1
cmake --install "%ROOT%\build\windows" --prefix "%ROOT%"
if errorlevel 1 exit /b 1
for %%D in (libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll) do (
  copy /y "%COMPILER_DIR%%%D" "%ROOT%\bin\%%D" >nul
  if errorlevel 1 exit /b 1
)
"%ROOT%\bin\LSCMM.exe" --capabilities
exit /b %errorlevel%
