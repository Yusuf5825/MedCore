@echo off
setlocal
cd /d "%~dp0"
set "MC_PY=python"
if exist ".venv\Scripts\python.exe" set "MC_PY=.venv\Scripts\python.exe"
"%MC_PY%" -c "import flask" >nul 2>&1
if errorlevel 1 (
    "%MC_PY%" -m pip install -r requirements-web.txt
    if errorlevel 1 goto fail
)
if not exist "c_engine\build\hospital.dll" goto build
if exist "c_engine\build\indoor.dll" goto launch
:build
"%MC_PY%" build_windows.py
if errorlevel 1 goto fail
:launch
 "%MC_PY%" app.py --demo --open
:fail
pause
