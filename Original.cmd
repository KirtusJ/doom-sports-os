@echo off
setlocal
cd /d "%~dp0"
if not exist out\os.img (
 py -3 restore.py
 if errorlevel 1 (
  pause
  exit /b 1
 )
)
if not "%~1"=="" (
 py -3 install_wad.py "%~f1" --replace
 if errorlevel 1 (
  echo See README.md for Python and original DOOM1.WAD requirements.
  pause
  exit /b 1
 )
)
if not exist out\shareware.img (
 echo Drop your original Doom shareware 1.9 DOOM1.WAD on Original.cmd.
 pause
 exit /b 1
)
call Play.cmd shareware
