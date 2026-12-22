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
set "DISK=out\os.img"
if /I "%~1"=="shareware" set "DISK=out\shareware.img"
if not exist "%DISK%" (
 echo Cannot find %DISK%. See README.md.
 pause
 exit /b 1
)
if not defined QEMU if exist "%ProgramFiles%\qemu\qemu-system-x86_64.exe" set "QEMU=%ProgramFiles%\qemu\qemu-system-x86_64.exe"
if not defined QEMU set "QEMU=qemu-system-x86_64.exe"
if not defined SPORTS_AUDIO set "SPORTS_AUDIO=dsound"
echo Starting the VGA compatibility display. For DS64, see README.md.
"%QEMU%" -machine pc -accel tcg -smp 1 -m 256 -vga std -drive "file=%DISK%,format=raw,if=ide" -boot c -snapshot -nic none -serial none -audiodev "%SPORTS_AUDIO%,id=music" -device AC97,audiodev=music -no-reboot
if errorlevel 1 (
 echo Verify your QEMU installation. For silent mode set SPORTS_AUDIO=none
 pause
 exit /b 1
)
