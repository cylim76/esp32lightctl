@echo off
setlocal
set "PORT=%~1"
set "TARGET=%~2"
if "%PORT%"=="" goto usage
if "%TARGET%"=="" set "TARGET=full"
if /i "%TARGET%"=="full" set "BUILD_DIR=build-full"
if /i "%TARGET%"=="stage5" set "BUILD_DIR=build-stage5"
if "%TARGET%"=="5" set "BUILD_DIR=build-stage5"
if not defined BUILD_DIR goto usage
call "%~dp0load-idf-env.bat" || goto no_idf
:have_idf
if exist "%BUILD_DIR%\esp32c6_light_gateway.elf" (
  idf.py -B "%BUILD_DIR%" -p %PORT% monitor
) else (
  echo No ELF build directory found; starting plain 115200-baud serial monitor.
  echo Press Ctrl+] to exit.
  python -m serial.tools.miniterm %PORT% 115200
)
exit /b %errorlevel%
:usage
echo Usage: monitor.bat ^<COM port^> [full^|stage5]
echo Example: monitor.bat COM9 full
exit /b 2
:no_idf
echo ERROR: idf.py was not found. Install ESP-IDF under ESP32\tools or run export.bat first.
exit /b 3
