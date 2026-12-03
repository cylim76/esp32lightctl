@echo off
setlocal
set "TARGET=%~1"
if "%TARGET%"=="" set "TARGET=full"
if /i "%TARGET%"=="full" set "BUILD_DIR=build-full"
if /i "%TARGET%"=="stage5" set "BUILD_DIR=build-stage5"
if "%TARGET%"=="5" set "BUILD_DIR=build-stage5"
if not defined BUILD_DIR goto usage
call "%~dp0load-idf-env.bat" || goto no_idf
if not exist "%BUILD_DIR%\esp32c6_light_gateway.map" goto no_build
echo === esp32lightctl %TARGET%: idf.py size ===
idf.py -B "%BUILD_DIR%" size || exit /b %errorlevel%
echo === esp32lightctl %TARGET%: idf.py size-components ===
idf.py -B "%BUILD_DIR%" size-components
exit /b %errorlevel%
:usage
echo Usage: memory-report.bat [full^|stage5]
exit /b 2
:no_idf
echo ERROR: idf.py was not found. Install ESP-IDF 5.5.4 under ESP32\tools or run export.bat first.
exit /b 3
:no_build
echo ERROR: %BUILD_DIR% does not contain a completed build. Build %TARGET% first.
exit /b 4
