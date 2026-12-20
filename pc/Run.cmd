@echo off
setlocal
cd /d "%~dp0"
set "Q=qemu-system-i386.exe"
where "%Q%" >nul 2>&1
if %errorlevel% equ 0 goto boot
set "Q=%ProgramFiles%\qemu\qemu-system-i386.exe"
if exist "%Q%" goto boot
set "Q=%ProgramFiles%\qemu\qemu-system-x86_64.exe"
if exist "%Q%" goto boot
set "Q=qemu-system-x86_64.exe"
:boot
if not exist "build\YenOS.rom" (
 echo Extract the entire ZIP and keep the build folder.
 pause
 exit /b 1
)
"%Q%" -machine pc,accel=tcg -cpu 486 -m 16M -nodefaults -nic none -no-reboot -name "YenOS 0.5" -device VGA,romfile= -bios build/YenOS.rom -drive file=build/YenData.img,format=raw,if=ide,index=0
if errorlevel 1 (
 echo Check that QEMU for Windows is installed.
 pause
)
