@echo off
setlocal
set "PORT=%~1"
set "TARGET=%~2"
if "%PORT%"=="" goto usage
if "%TARGET%"=="" set "TARGET=full"
if /i "%TARGET%"=="full" goto target_full
if /i "%TARGET%"=="stage5" goto target_stage5
if "%TARGET%"=="5" goto target_stage5
goto usage

:target_full
set "BUILD_DIR=build-full"
set "FIRMWARE_DIR=firmware\full"
set "CMAKE_ARG=LIGHTGW_VARIANT=FULL"
goto flash_target

:target_stage5
set "BUILD_DIR=build-stage5"
set "FIRMWARE_DIR=firmware\stage5"
set "CMAKE_ARG=LIGHTGW_STAGE=5"

:flash_target
call "%~dp0load-idf-env.bat" || goto no_idf
:have_idf
echo Flashing esp32lightctl %TARGET% to %PORT%...
if exist "%BUILD_DIR%\esp32c6_light_gateway.bin" (
  idf.py -B "%BUILD_DIR%" -D "%CMAKE_ARG%" -p %PORT% flash
) else if exist "%FIRMWARE_DIR%\esp32c6_light_gateway.bin" (
  python -m esptool --chip esp32c6 -p %PORT% -b 460800 --before default_reset --after hard_reset write_flash --flash_mode dio --flash_size 8MB --flash_freq 80m 0x0 "%FIRMWARE_DIR%\bootloader.bin" 0x8000 "%FIRMWARE_DIR%\partition-table.bin" 0x10000 "%FIRMWARE_DIR%\esp32c6_light_gateway.bin"
) else (
  goto no_build
)
exit /b %errorlevel%
:usage
echo Usage: flash.bat ^<COM port^> [full^|stage5]
echo Example: flash.bat COM9 full
exit /b 2
:no_idf
echo ERROR: idf.py was not found. Install ESP-IDF under ESP32\tools or run export.bat first.
exit /b 3
:no_build
echo ERROR: neither %BUILD_DIR% nor %FIRMWARE_DIR% contains a complete image.
exit /b 4
