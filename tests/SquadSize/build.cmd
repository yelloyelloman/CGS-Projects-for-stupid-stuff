@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig"
set "dir=..\..\staging\Phase10B"
if not exist "%dir%" mkdir "%dir%"
set "dest=%dir%\candidate2"
if not exist "%dest%" mkdir "%dest%"
set "out=%dest%\CGSSquadMenu.asi"
if exist "%out%" exit /b 1
set "flags=-target x86-windows-gnu -march=pentium4 -std=c11 -O2 -Wall -Wextra -Werror -s"
set "tmp=%TEMP%\CGSSize-%RANDOM%-%RANDOM%"
mkdir "%tmp%" || exit /b 1
echo Test directory %tmp%
for %%I in ("%dir%\CGSSquadSize") do set "archives=%%~fI"
"%ZIG%" cc %flags% -municode test.c -ld3d9 -luser32 -lbcrypt -lshell32 -o "%tmp%\test.exe" || exit /b 1
pushd "%tmp%" || exit /b 1
test.exe "%archives%" || exit /b 1
popd
"%ZIG%" cc %flags% -shared menu.c -luser32 -lbcrypt -lshell32 -o "%out%" || exit /b 1
echo Built %out%
