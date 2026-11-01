@echo off
setlocal
set "PYTHONHOME="
set "PYTHONPATH=%~dp0python"
"%~dp0.venv\Scripts\python.exe" -m lscmm %*
exit /b %errorlevel%
