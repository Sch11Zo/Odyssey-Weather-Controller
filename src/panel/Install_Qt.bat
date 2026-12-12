@echo off
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (python -m pip install PySide6) else (py -3 -m pip install PySide6)
pause
