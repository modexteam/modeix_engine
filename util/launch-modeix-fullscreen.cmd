@echo off
cd /d "%~dp0" || exit /b 1
start "" "%~dp0bin\xrEngine.exe" -fullscreen %*
