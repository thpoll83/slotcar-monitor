@echo off
rem Builds the firmware and flashes it to the board over USB.
rem   install.bat          build and flash, port found automatically
rem   install.bat COM5     build and flash through this port
rem PlatformIO goes into .venv inside this folder.
setlocal
cd /d "%~dp0"

set PY=py -3
%PY% --version >nul 2>&1 || set PY=python
%PY% -c "import sys; sys.exit(sys.version_info < (3, 8))" >nul 2>&1 || (
  echo Python 3.8 or newer is missing. Install it from https://www.python.org/downloads/
  echo Tick "Add python.exe to PATH" in the installer, then run this script again.
  exit /b 1
)

if not exist .venv\Scripts\pio.exe (
  echo Installing PlatformIO into .venv ...
  %PY% -m venv .venv || exit /b 1
  .venv\Scripts\python -m pip install --quiet --upgrade pip platformio || exit /b 1
)

set PORT=
if not "%~1"=="" set PORT=--upload-port %~1

echo Connect the board with a USB-C data cable now.
echo The first build downloads the ESP32 toolchain (about 1 GB) and takes several minutes.
.venv\Scripts\pio run -e esp32s3 -t upload %PORT%
if errorlevel 1 (
  echo.
  echo Upload failed. Put the board into download mode and run the script again:
  echo   1. Hold the BOOT button.  2. Press and release RESET.  3. Release BOOT.
  echo After the upload, press RESET once to start the firmware.
  exit /b 1
)
echo Done. The board restarts and shows the home screen.
