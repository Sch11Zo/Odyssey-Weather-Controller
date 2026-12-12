@echo off
setlocal
cd /d "%~dp0"
echo Odyssey Weather Controller - Sch11Zo - build v1.0
py -3.11 -c "import struct; assert struct.calcsize('P') == 8; import sys; assert sys.version_info[:3] == (3,11,9), sys.version" > build.log 2>&1
if errorlevel 1 goto fail
py -3.11 -m venv .owc-build >> build.log 2>&1
if errorlevel 1 goto fail
".owc-build\Scripts\python.exe" -m pip install -r Build_Requirements.txt >> build.log 2>&1
if errorlevel 1 goto fail
".owc-build\Scripts\python.exe" -m pip freeze > build-dependencies.txt
".owc-build\Scripts\python.exe" -m PyInstaller --noconfirm --clean --onedir --noupx --windowed --name OdysseyWeatherController --icon Odyssey.ico --add-data "OdysseyBanner.png;." --add-data "OdysseySidebar.png;." --add-data "Odyssey.ico;." WeatherPanel.pyw >> build.log 2>&1
if errorlevel 1 goto fail
".owc-build\Scripts\python.exe" Collect_Licenses.py >> build.log 2>&1
if errorlevel 1 goto fail
".owc-build\Scripts\python.exe" Package_Validation.py >> build.log 2>&1
if errorlevel 1 goto fail
echo Validation bundle created in dist\OdysseyWeatherController. Keep the entire folder contents together.
pause
exit /b 0
:fail
echo Build failed. Send build.log for troubleshooting.
pause
exit /b 1
