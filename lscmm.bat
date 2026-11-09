@echo off
setlocal
if not defined LSCMM_PYTHON set "LSCMM_PYTHON=python"
set "PYTHONPATH=%~dp0python"
"%LSCMM_PYTHON%" -m lscmm %*
exit /b %errorlevel%
