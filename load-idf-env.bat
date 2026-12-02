@echo off

where idf.py >nul 2>nul && exit /b 0

if exist "%~dp0..\..\tools\esp-idf-5.5.4\export.bat" (
  call "%~dp0..\..\tools\esp-idf-5.5.4\export.bat"
  goto verify
)
if exist "%~dp0..\..\tools\esp-idf-5.5.1\export.bat" (
  call "%~dp0..\..\tools\esp-idf-5.5.1\export.bat"
  goto verify
)
if exist "%~dp0..\ESP32\tools\esp-idf-5.5.4\export.bat" (
  call "%~dp0..\ESP32\tools\esp-idf-5.5.4\export.bat"
  goto verify
)
if exist "%~dp0..\ESP32\tools\esp-idf-5.5.1\export.bat" (
  call "%~dp0..\ESP32\tools\esp-idf-5.5.1\export.bat"
  goto verify
)
if exist "%~dp0..\esp-idf-5.5.4\export.bat" (
  call "%~dp0..\esp-idf-5.5.4\export.bat"
  goto verify
)
if exist "%~dp0..\esp-idf-5.5.1\export.bat" (
  call "%~dp0..\esp-idf-5.5.1\export.bat"
)

:verify
where idf.py >nul 2>nul
exit /b %errorlevel%
