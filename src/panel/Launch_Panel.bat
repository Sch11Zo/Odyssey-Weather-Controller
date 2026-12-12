@echo off
cd /d "%~dp0"
where py >nul 2>nul
if %errorlevel%==0 (
  py -3 "%~dp0WeatherPanel.pyw"
) else (
  python "%~dp0WeatherPanel.pyw"
)
if errorlevel 1 pause
