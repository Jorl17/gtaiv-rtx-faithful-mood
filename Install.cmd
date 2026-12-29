@echo off
rem Adds the faithful mood to GTA IV RTX. You can also drop the folder of the game on this file.
setlocal
if not exist "%~dp0install.ps1" (
    echo Unpack the whole ZIP file first, and then run Install.cmd from the unpacked folder.
    pause
    exit /b 1
)
set "GAME="
if not "%~1"=="" set "GAME=-Game "%~1""
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %GAME%
pause
