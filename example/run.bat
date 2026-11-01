@echo off
setlocal
cd /d "%~dp0"
rem Coordinates are approximate XYZ from the observation headers, not truth.
call "..\lscmm.bat" solve ^
  --obs "./data/obs" ^
  --rover MATE --reference MAT1 ^
  --map-dates 2025-01-10 ^
  --evaluation-dates 2025-01-11,2025-01-12,2025-01-13 ^
  --systems G --frequency 0 --methods LSC ^
  --rover-xyz 4641949.8142 1393045.1637 4133287.2808 ^
  --reference-xyz 4641951.7049 1393053.3980 4133280.6780 ^
  --sp3-dir "./data/sp3" --ant-file "./data/ant/igs20.atx" ^
  --offline --output "./output" --product-dir "./product" --jobs 2
exit /b %errorlevel%
