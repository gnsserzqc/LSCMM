@echo off
rem Forward analysis options, e.g. analyze.bat --input .\output\RUN --output .\comparison
call "%~dp0lscmm.bat" analyze %*
exit /b %errorlevel%
