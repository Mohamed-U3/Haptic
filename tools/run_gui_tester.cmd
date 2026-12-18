@echo off
setlocal
title Haptic ESP32-S3 GUI Tester

set "SCRIPT_DIR=%~dp0"
set "APP_PY=%SCRIPT_DIR%gui_tester\haptic_tester.py"
set "REQ_TXT=%SCRIPT_DIR%gui_tester\requirements.txt"

where python >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Python is not found on PATH.
    echo Please install Python 3 or run tools\release\HapticTester.exe instead.
    pause
    exit /b 1
)

python -c "import serial" >nul 2>&1
if errorlevel 1 (
    echo [INFO] Installing pyserial...
    python -m pip install -r "%REQ_TXT%"
    if errorlevel 1 (
        echo [ERROR] Failed to install pyserial.
        pause
        exit /b 1
    )
)

echo [INFO] Launching Haptic ESP32-S3 Hardware Tester GUI...
python "%APP_PY%"
if errorlevel 1 (
    echo [ERROR] GUI exited with an error.
    pause
)
endlocal
