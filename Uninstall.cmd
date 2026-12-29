@echo off
rem Removes the faithful mood again and puts the old files back.
setlocal
if not exist "%~dp0install.ps1" (
    echo Unpack the whole ZIP file first, and then run Uninstall.cmd from the unpacked folder.
    pause
    exit /b 1
)
set "GAME="
if not "%~1"=="" set "GAME=-Game "%~1""
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %GAME% -Uninstall
pause
