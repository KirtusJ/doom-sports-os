@echo off
setlocal
cd /d "%~dp0"
echo Starting the RGBA16 monitor inside Linux via WSLg.
echo For the Windows VGA fallback launch Play.cmd instead.
if /I "%~1"=="shareware" (
 wsl.exe sh ./run.sh shareware
) else (
 wsl.exe sh ./run.sh
)
if errorlevel 1 pause
