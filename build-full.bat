@echo off
setlocal
cd /d "%~dp0"

call "%~dp0load-idf-env.bat" || goto no_idf

:have_idf
for /f "delims=" %%I in ('where ninja.exe') do if not defined NINJA_EXE set "NINJA_EXE=%%I"
if not defined NINJA_EXE goto no_ninja
for /f "delims=" %%I in ('where riscv32-esp-elf-gcc.exe') do if not defined RISCV_GCC set "RISCV_GCC=%%I"
if not defined RISCV_GCC goto no_toolchain
for %%I in ("%RISCV_GCC%") do set "RISCV_BIN=%%~dpI"
set "RISCV_BIN=%RISCV_BIN:~0,-1%"

echo Building the canonical FULL firmware in build-full...
idf.py --no-ccache -D "CMAKE_MAKE_PROGRAM=%NINJA_EXE%" -D "LIGHTGW_TOOLCHAIN_BIN=%RISCV_BIN%" -B build-full -D LIGHTGW_VARIANT=FULL build
exit /b %errorlevel%

:no_idf
echo ERROR: idf.py was not found. Install ESP-IDF under ESP32\tools or run export.bat first.
exit /b 3

:no_ninja
echo ERROR: ninja.exe was not found in the ESP-IDF environment.
exit /b 4

:no_toolchain
echo ERROR: ESP32-C6 RISC-V compiler was not found in the ESP-IDF environment.
exit /b 5
