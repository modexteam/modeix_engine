@echo off
setlocal
cd /d "%~dp0" || exit /b 1
title FLUCTUATION - Mode-IX launcher
if not exist "bin\xrEngine.exe" (
    echo Missing bin\xrEngine.exe. Run FLUCTUATION from the packaged game directory.
    pause
    exit /b 1
)
echo FLUCTUATION - Mode-IX
echo [1] Launch with saved settings
echo [2] Launch windowed
echo [3] Exit
choice /c 123 /n /m "Select: "
if errorlevel 3 exit /b 0
if errorlevel 2 (
    start "" "bin\xrEngine.exe" -windowed
    exit /b
)
start "" "bin\xrEngine.exe"
