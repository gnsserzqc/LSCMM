@echo off
setlocal
cd /d "%~dp0"
rem Edit dates, stations and input path before running.
call ".\lscmm.bat" solve ^
  --obs "./data" ^
  --rover MATE --reference MAT1 ^
  --map-dates 2024-01-02,2024-01-03 ^
  --evaluation-dates 2024-01-04 ^
  --systems G --frequency 0 --methods LSC ^
  --output "./output" --product-dir "./product" --jobs 2
set "RESULT=%errorlevel%"
pause
exit /b %RESULT%
